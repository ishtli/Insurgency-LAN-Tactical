// Original server-side helpers. Only sound snapshots and the native bot's own
// view/firing ray can create contacts. No scan of hidden player positions or targets.
#include "ai_throw_math.inc"
ConVar aiCounterclear,aiCorner,aiThrowSpeed;
float aiContactPos[MAXPLAYERS+1][3],aiContactUntil[MAXPLAYERS+1],aiContactSince[MAXPLAYERS+1];
float aiThrowTarget[MAXPLAYERS+1][3],aiThrowAfter[MAXPLAYERS+1],aiThrowStarted[MAXPLAYERS+1],aiThrowPhaseAt[MAXPLAYERS+1];
int aiThrowState[MAXPLAYERS+1],aiThrowRef[MAXPLAYERS+1],aiReturnRef[MAXPLAYERS+1];
float aiThrowGravity=1.0;
float aiThrowPlanAfter[MAXPLAYERS+1],aiLastDirectHit[MAXPLAYERS+1];
int aiThrowsConfirmed,aiThrowsAborted,aiCornerFrames,aiThrowNoAmmo,aiThrowNoArc,aiThrowAllyBlocked,aiThrowDrawCancelled;
float aiThrownAt[MAXPLAYERS+1],aiRushUntil[MAXPLAYERS+1],aiRushPoint[MAXPLAYERS+1][3];
int aiThrownEntity[MAXPLAYERS+1],aiThrownKind[MAXPLAYERS+1],aiRushPlans,aiRushFrames,aiRushAborts;
#include "ai_slice.inc"
#include "ai_squad.inc"
#include "ai_near_clear.inc"
#include "ai_intel.inc"
#include "ai_cover.inc"
#include "ai_perception.inc"
#include "ai_teamwork.inc"

void AiTacticsInit(){
    AiSquadInit();AiNearInit();AiIntelInit();AiCoverInit();AiPerceptionInit();AiTeamInit();
    aiCounterclear=CreateConVar("sm_tactical_ai_counterclear","1","Actively use owned flash/frag grenades against fresh perceived contacts",0,true,0.0,true,1.0);
    aiCorner=CreateConVar("sm_tactical_ai_corner","1","Geometric pie slicing: short lateral steps, scan pauses and safe return to native navigation",0,true,0.0,true,1.0);
    aiThrowSpeed=CreateConVar("sm_tactical_ai_throw_speed","1000","Read from the subscribed 35AB grenade base",0,true,600.0,true,1200.0);
    HookEvent("grenade_thrown",AiGrenadeThrown);
    HookEvent("grenade_detonate",AiGrenadeDetonate);
}
void AiTacticsReset(int client){
    AiSliceReset(client);
    AiSquadReset(client);
    AiIntelReset(client);
    AiNearReset(client);
    AiCoverReset(client);AiPerceptionReset(client);AiTeamReset(client);
    aiContactUntil[client]=0.0;aiContactSince[client]=0.0;aiThrowState[client]=0;
    aiThrowRef[client]=INVALID_ENT_REFERENCE;aiReturnRef[client]=INVALID_ENT_REFERENCE;
    aiThrowAfter[client]=GetGameTime()+2.0;aiThrowStarted[client]=0.0;aiThrowPhaseAt[client]=0.0;
    aiThrowPlanAfter[client]=0.0;aiLastDirectHit[client]=-100.0;
    aiThrownAt[client]=0.0;aiThrownEntity[client]=0;aiThrownKind[client]=0;aiRushUntil[client]=0.0;
}
void AiRememberContact(int bot,const float pos[3],float memory){
    if(!aiOn.BoolValue||AiLevel(bot)<4)return;
    float now=GetGameTime();if(now>aiContactUntil[bot]||GetVectorDistance(pos,aiContactPos[bot])>180.0)aiContactSince[bot]=now;
    aiContactPos[bot]=pos;aiContactUntil[bot]=now+memory;
}
public bool AiShotTrace(int entity,int mask,any bot){return entity!=bot;}
bool AiObserveNativeShot(int bot,int buttons,const float angles[3]){
    int held=GetEntPropEnt(bot,Prop_Send,"m_hActiveWeapon");if(held<=MaxClients||!IsValidEntity(held))return false;
    char name[64];GetEntityClassname(held,name,sizeof(name));
    bool gun=StrContains(name,"grenade",false)==-1&&!StrEqual(name,"weapon_f1")&&!StrEqual(name,"weapon_m67")&&!StrEqual(name,"weapon_m84")&&!StrEqual(name,"weapon_molotov")&&!StrEqual(name,"weapon_rpg7")&&!StrEqual(name,"weapon_c4_ied")&&!StrEqual(name,"weapon_m18")&&!StrEqual(name,"weapon_anm14")&&!StrEqual(name,"weapon_kabar");
    if(!gun&&aiThrowState[bot]!=1)return false;
    float start[3],heading[3],end[3];GetClientEyePosition(bot,start);GetAngleVectors(angles,heading,NULL_VECTOR,NULL_VECTOR);ScaleVector(heading,5000.0);AddVectors(start,heading,end);
    Handle trace=TR_TraceRayFilterEx(start,end,MASK_SHOT,RayType_EndPoint,AiShotTrace,bot);int target=TR_GetEntityIndex(trace);
    bool focus=AiOpponent(bot,target)&&IsPlayerAlive(target);
    if(focus&&AiLevel(bot)>=4&&aiFastVision.BoolValue){float visibleEye[3];GetClientEyePosition(target,visibleEye);if(AiVisionBlocked(bot,start,visibleEye))focus=false;}
    // A real opponent intersecting the native view ray is an observed sighting,
    // even before the engine chooses to fire. Share only that visible snapshot.
    if(focus){
        aiNativeFocusUntil[bot]=GetGameTime()+0.15;
        if(gun){
            float observed[3],body[3],eye[3];TR_GetEndPosition(observed,trace);GetClientAbsOrigin(target,body);GetClientEyePosition(target,eye);body[2]+=(eye[2]-body[2])*0.6;
            AiCoverReport(bot,eye,false);
            // Aim at the torso only when it is actually exposed. A head-only
            // peek must not turn a visible ray into knowledge behind cover.
            Handle bodyTrace=TR_TraceRayFilterEx(start,body,MASK_SHOT,RayType_EndPoint,AiShotTrace,bot);if(TR_GetEntityIndex(bodyTrace)==target)observed=body;delete bodyTrace;
            AiIntelSpot(bot,target,observed);if(buttons&IN_ATTACK)AiRememberContact(bot,observed,2.5);
        }
    }
    delete trace;return focus;
}
bool AiGrenadeAmmo(int bot,int item){
    if(HasEntProp(item,Prop_Send,"m_iClip1")&&GetEntProp(item,Prop_Send,"m_iClip1")>0)return true;
    if(!HasEntProp(item,Prop_Send,"m_iPrimaryAmmoType")||!HasEntProp(bot,Prop_Send,"m_iAmmo"))return false;
    int ammo=GetEntProp(item,Prop_Send,"m_iPrimaryAmmoType");return ammo>=0&&ammo<GetEntPropArraySize(bot,Prop_Send,"m_iAmmo")&&GetEntProp(bot,Prop_Send,"m_iAmmo",4,ammo)>0;
}
int AiFindGrenade(int bot,float distance){
    int frag=-1,flash=-1;char name[64];
    for(int i=0;i<GetEntPropArraySize(bot,Prop_Send,"m_hMyWeapons");i++){
        int item=GetEntPropEnt(bot,Prop_Send,"m_hMyWeapons",i);if(item<=MaxClients||!IsValidEntity(item)||!AiGrenadeAmmo(bot,item))continue;
        GetEntityClassname(item,name,sizeof(name));if(StrEqual(name,"weapon_m84"))flash=item;else if(StrEqual(name,"weapon_f1")||StrEqual(name,"weapon_m67"))frag=item;
    }
    if(flash!=-1&&distance>=260.0&&distance<=1350.0)return flash;
    return distance>=450.0?frag:-1;
}
bool AiAllyNear(int bot,const float target[3]){
    for(int i=1;i<=MaxClients;i++)if(i!=bot&&IsClientInGame(i)&&GetClientTeam(i)==GetClientTeam(bot)&&IsPlayerAlive(i)){float pos[3];GetClientAbsOrigin(i,pos);pos[2]+=24.0;if(GetVectorDistance(pos,target)<200.0)return true;}
    return false;
}
// Solve a normal throw at the Workshop weapon speed. Test the curved path with
// a small hull: do not lob through solid walls, low roofs or a blocked doorway.
bool AiThrowArc(const float start[3],const float target[3],float speed,float gravity,float aim[3]){
    float delta[3];SubtractVectors(target,start,delta);float flat=SquareRoot(delta[0]*delta[0]+delta[1]*delta[1]);float yaw=ArcTangent2(delta[1],delta[0]);
    for(int high=0;high<2;high++){
        float elevation,flight;if(!AiSolveThrow(flat,delta[2],speed,gravity,high!=0,elevation,flight))continue;
        float previous[3],next[3],mins[3]={-4.0,-4.0,-4.0},maxs[3]={4.0,4.0,4.0};previous=start;bool clear=true;
        for(int step=1;step<=16;step++){
            float time=flight*float(step)/16.0;next[0]=start[0]+speed*Cosine(elevation)*Cosine(yaw)*time;next[1]=start[1]+speed*Cosine(elevation)*Sine(yaw)*time;next[2]=start[2]+speed*Sine(elevation)*time-0.5*gravity*time*time;
            Handle trace=TR_TraceHullFilterEx(previous,next,mins,maxs,MASK_SOLID,AiSoundTrace);
            bool hit=TR_DidHit(trace);delete trace;if(hit){clear=false;break;}previous=next;
        }
        if(clear){aim[0]=-RadToDeg(elevation);aim[1]=RadToDeg(yaw);aim[2]=0.0;return true;}
    }
    return false;
}
bool AiPlanThrow(int bot,const float target[3],float aim[3]){
    float eyes[3];GetClientEyePosition(bot,eyes);float gravity=FindConVar("sv_gravity").FloatValue*aiThrowGravity;
    return AiThrowArc(eyes,target,aiThrowSpeed.FloatValue,gravity,aim);
}
bool AiThrowLaneFree(int bot,const float landing[3]){
    if(AiAllyNear(bot,landing)){aiThrowAllyBlocked++;return false;}
    for(int other=1;other<=MaxClients;other++)if(other!=bot&&AiCombatBot(other)&&GetClientTeam(other)==GetClientTeam(bot)&&IsPlayerAlive(other)&&aiThrowState[other]>0&&GetVectorDistance(aiThrowTarget[other],landing)<220.0)return false;
    return true;
}
bool AiSelectThrow(int bot,const float report[3],float landing[3],float aim[3],float minimum=260.0){
    float eyes[3];GetClientEyePosition(bot,eyes);float dx=report[0]-eyes[0],dy=report[1]-eyes[1],length=SquareRoot(dx*dx+dy*dy);if(length<1.0)return false;
    // Alternate landing points must have a clear arc AND a clear line to the
    // frozen report. This does not trace or follow a hidden player's entity.
    for(int n=0;n<7;n++){
        float back=n==0?0.0:(n<=3?96.0:176.0),side=(n==2||n==5)?96.0:((n==3||n==6)?-96.0:0.0);
        landing=report;landing[0]-=dx/length*back+dy/length*side;landing[1]-=dy/length*back-dx/length*side;
        if(n>0){Handle visible=TR_TraceRayFilterEx(landing,report,MASK_SOLID,RayType_EndPoint,AiSoundTrace);bool blocked=TR_DidHit(visible);delete visible;if(blocked)continue;}
        float distance=GetVectorDistance(eyes,landing);if(distance<minimum||distance>1350.0||!AiThrowLaneFree(bot,landing))continue;
        if(AiPlanThrow(bot,landing,aim))return true;
    }aiThrowNoArc++;return false;
}
bool AiThrowMayCancel(int bot){
    if(AiLevel(bot)<4)return GetGameTime()<aiNativeFocusUntil[bot]||GetGameTime()<aiCoverPressure[bot];
    if(GetGameTime()-aiLastDirectHit[bot]<0.30)return true;
    float eyes[3];GetClientEyePosition(bot,eyes);return GetGameTime()<aiContactUntil[bot]&&GetVectorDistance(eyes,aiContactPos[bot])<260.0;
}
// Insurgency gunfire uses the real eye angles, not only modified command angles.
// Commit the smooth turn to enemy bot eyes with no origin or velocity change.
bool AiTurnTo(int bot,float angles[3],const float target[3],float speed){
    float current[3];GetClientEyeAngles(bot,current);float step=speed*GetTickInterval();
    for(int axis=0;axis<2;axis++){float delta=AiYawDelta(target[axis],current[axis]);if(delta>step)delta=step;else if(delta< -step)delta=-step;angles[axis]=current[axis]+delta;}
    if(AiLevel(bot)>=4&&AiCombatBot(bot)&&IsPlayerAlive(bot)&&!AiBomber(bot))TeleportEntity(bot,NULL_VECTOR,angles,NULL_VECTOR);
    return FloatAbs(AiYawDelta(target[0],angles[0]))<5.0&&FloatAbs(AiYawDelta(target[1],angles[1]))<6.0;
}
public Action AiGrenadeThrown(Event event,const char[] name,bool dontBroadcast){
    int bot=GetClientOfUserId(event.GetInt("userid"));if(!AiCombatBot(bot))return Plugin_Continue;
    float tier=AiTacticsTier(AiLevel(bot));aiThrowAfter[bot]=GetGameTime()+16.0-11.0*tier-2.5*tier;
    if(aiThrowState[bot]>0){aiThrowsConfirmed++;aiThrowState[bot]=4;aiThrowPhaseAt[bot]=GetGameTime();LogMessage("AI_COUNTERCLEAR_THROW bot=%d tier=%d",bot,AiLevel(bot));}
    int entity=event.GetInt("entityid");if(entity>MaxClients&&IsValidEntity(entity)){char classname[64];GetEntityClassname(entity,classname,sizeof(classname));aiThrownKind[bot]=(StrEqual(classname,"grenade_f1")||StrEqual(classname,"grenade_m67")||StrEqual(classname,"grenade_m84"))?1:0;aiThrownAt[bot]=GetGameTime();aiThrownEntity[bot]=entity;if(HasEntProp(entity,Prop_Data,"m_flGravity")&&aiThrownKind[bot]){float scale=GetEntPropFloat(entity,Prop_Data,"m_flGravity");if(scale>0.05&&scale<=2.0)aiThrowGravity=scale;}}
    return Plugin_Continue;
}
public Action AiGrenadeDetonate(Event event,const char[] name,bool dontBroadcast){
    int bot=GetClientOfUserId(event.GetInt("userid")),entity=event.GetInt("entityid");
    if(!AiEnemy(bot)||!aiOn.BoolValue||AiLevel(bot)<4||!aiTce.BoolValue||!aiThrownKind[bot]||GetGameTime()-aiThrownAt[bot]>6.0||entity>0&&entity!=aiThrownEntity[bot])return Plugin_Continue;
    aiThrownKind[bot]=0;
    float blast[3];blast[0]=event.GetFloat("x");blast[1]=event.GetFloat("y");blast[2]=event.GetFloat("z");
    if(blast[0]==0.0&&blast[1]==0.0&&blast[2]==0.0&&entity>MaxClients&&IsValidEntity(entity))GetEntPropVector(entity,Prop_Send,"m_vecOrigin",blast);
    if(blast[0]==0.0&&blast[1]==0.0&&blast[2]==0.0)return Plugin_Continue;
    float now=GetGameTime();int assigned;
    for(int mate=1;mate<=MaxClients&&assigned<2;mate++)if(AiEnemy(mate)&&IsPlayerAlive(mate)&&!AiBomber(mate)&&aiThrowState[mate]==0&&now<aiContactUntil[mate]&&GetVectorDistance(aiContactPos[mate],blast)<420.0){
        float feet[3];GetClientAbsOrigin(mate,feet);float range=GetVectorDistance(feet,blast);if(range<180.0||range>900.0||now<aiCoverPressure[mate])continue;
        aiRushPoint[mate]=blast;aiRushUntil[mate]=now+1.5;aiRushPlans++;assigned++;
    }
    if(assigned>0)LogMessage("AI_GRENADE_RUSH thrower=%d assigned=%d",bot,assigned);
    return Plugin_Continue;
}
bool AiRushCommand(int bot,int &buttons,float velocity[3],float angles[3]){
    float now=GetGameTime();if(now>=aiRushUntil[bot])return false;
    if((buttons&(IN_ATTACK|IN_RELOAD|IN_JUMP))||now<aiCoverPressure[bot]||now-aiLastDirectHit[bot]<0.35||aiThrowState[bot]!=0||(GetEntityFlags(bot)&FL_ONGROUND)==0){aiRushUntil[bot]=0.0;aiRushAborts++;return false;}
    float feet[3],next[3];GetClientAbsOrigin(bot,feet);float dx=aiRushPoint[bot][0]-feet[0],dy=aiRushPoint[bot][1]-feet[1],distance=SquareRoot(dx*dx+dy*dy);
    if(distance<120.0){aiRushUntil[bot]=0.0;return false;}
    next=feet;float stride=200.0*GetTickInterval()*2.0;if(stride>distance-96.0)stride=distance-96.0;next[0]+=dx/distance*stride;next[1]+=dy/distance*stride;
    if(!AiSliceWalk(bot,feet,next)){aiRushUntil[bot]=0.0;aiRushAborts++;return false;}
    buttons&=~(IN_SPEED|IN_RUN);AiSliceWishLocal(angles[1],dx/distance*200.0,dy/distance*200.0,velocity[0],velocity[1]);aiRushFrames++;return true;
}
Action AiCancelThrow(int bot,int &buttons,int &weapon){
    // If already primed, release in place before holstering. Disabling a module
    // or changing difficulty must not leave a bot holding a live grenade.
    if(aiThrowState[bot]==1)aiThrowDrawCancelled++;
    if(aiThrowState[bot]==2||aiThrowState[bot]==3){aiThrowState[bot]=5;aiThrowPhaseAt[bot]=GetGameTime();}
    if(aiThrowState[bot]==5&&GetGameTime()-aiThrowPhaseAt[bot]<1.25){buttons&=~(IN_ATTACK|IN_ATTACK2);int item=EntRefToEntIndex(aiThrowRef[bot]);if(item>MaxClients&&IsValidEntity(item))weapon=item;return Plugin_Changed;}
    int restore=EntRefToEntIndex(aiReturnRef[bot]);if(restore>MaxClients&&IsValidEntity(restore))weapon=restore;
    buttons&=~(IN_ATTACK|IN_ATTACK2);aiThrowState[bot]=0;aiThrowAfter[bot]=GetGameTime()+3.0;aiThrowsAborted++;return Plugin_Changed;
}
bool AiGrenadeCommand(int bot,int &buttons,float velocity[3],float angles[3],int &weapon){
    float now=GetGameTime(),tier=AiTacticsTier(AiLevel(bot));
    if(AiBuddy(bot)&&AiBuddyMode(bot)!=1){if(aiThrowState[bot]>0){AiCancelThrow(bot,buttons,weapon);return true;}return false;}
    if(!aiTce.BoolValue||!aiGrenades.BoolValue||!aiCounterclear.BoolValue){if(aiThrowState[bot]>0){AiCancelThrow(bot,buttons,weapon);return true;}return false;}
    int phase=aiThrowState[bot];if(phase==5){AiCancelThrow(bot,buttons,weapon);return true;}
    if(phase==0){
        if(now<aiThrowAfter[bot]||now<aiThrowPlanAfter[bot]||now>aiContactUntil[bot]||now-aiContactSince[bot]<1.05-0.70*tier-0.15*tier||(buttons&IN_JUMP))return false;
        aiThrowPlanAfter[bot]=now+0.12;
        int held=GetEntPropEnt(bot,Prop_Send,"m_hActiveWeapon");if(held<=MaxClients||!IsValidEntity(held))return false;
        char name[64];GetEntityClassname(held,name,sizeof(name));
        if(StrEqual(name,"weapon_f1")||StrEqual(name,"weapon_m67")||StrEqual(name,"weapon_m84")||StrEqual(name,"weapon_molotov")||StrEqual(name,"weapon_m18")||StrEqual(name,"weapon_anm14")||StrEqual(name,"weapon_c4_ied"))return false;
        float eyes[3],hull[3];GetClientEyePosition(bot,eyes);GetClientMaxs(bot,hull);if(hull[2]<42.0)return false; // exclude the prone hull, not a crouched bot's lower eyes
        float distance=GetVectorDistance(eyes,aiContactPos[bot]);if(distance>1050.0+300.0*tier)return false;
        // Give native close-range gunfighting priority over drawing a grenade.
        if((buttons&IN_ATTACK)&&distance<(AiTeamAssigned(bot)?260.0:550.0))return false;
        int grenade=AiFindGrenade(bot,distance);if(grenade==-1){aiThrowNoAmmo++;return false;}
        if(!HasEntProp(grenade,Prop_Send,"m_flNextPrimaryAttack")||!HasEntProp(bot,Prop_Data,"m_flNextAttack"))return false;
        GetEntityClassname(grenade,name,sizeof(name));float minimum=StrEqual(name,"weapon_m84")?260.0:450.0;
        float aim[3],landing[3];if(!AiSelectThrow(bot,aiContactPos[bot],landing,aim,minimum))return false;
        aiThrowTarget[bot]=landing;aiThrowRef[bot]=EntIndexToEntRef(grenade);aiReturnRef[bot]=EntIndexToEntRef(held);aiThrowStarted[bot]=now;aiThrowPhaseAt[bot]=0.0;aiThrowState[bot]=1;phase=1;
    }
    if(phase==4){int restore=EntRefToEntIndex(aiReturnRef[bot]);if(restore>MaxClients&&IsValidEntity(restore))weapon=restore;buttons&=~(IN_ATTACK|IN_ATTACK2);if(now-aiThrowPhaseAt[bot]>0.45)aiThrowState[bot]=0;return true;}
    int grenade=EntRefToEntIndex(aiThrowRef[bot]);
    if(grenade<=MaxClients||!IsValidEntity(grenade)||now-aiThrowStarted[bot]>5.0){AiCancelThrow(bot,buttons,weapon);return true;}
    float aim[3];if(phase<3&&!AiPlanThrow(bot,aiThrowTarget[bot],aim)){AiCancelThrow(bot,buttons,weapon);return true;}
    // Stop voluntarily while drawing / throwing, without teleporting or changing
    // entity velocity. Native collision, grenade animations, ammo and fuse apply.
    velocity[0]=0.0;velocity[1]=0.0;buttons&=~(IN_ATTACK|IN_ATTACK2|IN_RELOAD|IN_JUMP);weapon=grenade;
    if(phase<3){bool aligned=AiTurnTo(bot,angles,aim,110.0+50.0*tier);
        if(phase==1){if(GetEntPropEnt(bot,Prop_Send,"m_hActiveWeapon")==grenade&&aligned&&GetEntPropFloat(grenade,Prop_Send,"m_flNextPrimaryAttack")<=now&&GetEntPropFloat(bot,Prop_Data,"m_flNextAttack")<=now){aiThrowState[bot]=2;aiThrowPhaseAt[bot]=now;}else if(now-aiThrowStarted[bot]>2.8){AiCancelThrow(bot,buttons,weapon);}return true;}
        buttons|=IN_ATTACK;if(now-aiThrowPhaseAt[bot]>=0.85){buttons&=~IN_ATTACK;aiThrowState[bot]=3;aiThrowPhaseAt[bot]=now;}
    }else if(now-aiThrowPhaseAt[bot]>1.25){AiCancelThrow(bot,buttons,weapon);}
    return true;
}


