// Original server-side helpers. Only sound snapshots and the native bot's own
// view/firing ray can create contacts. No scan of hidden player positions or targets.
#include "ai_throw_math.inc"
ConVar aiCounterclear,aiCorner,aiThrowSpeed;
float aiContactPos[MAXPLAYERS+1][3],aiContactUntil[MAXPLAYERS+1],aiContactSince[MAXPLAYERS+1];
float aiThrowTarget[MAXPLAYERS+1][3],aiThrowAfter[MAXPLAYERS+1],aiThrowStarted[MAXPLAYERS+1],aiThrowPhaseAt[MAXPLAYERS+1];
int aiThrowState[MAXPLAYERS+1],aiThrowRef[MAXPLAYERS+1],aiReturnRef[MAXPLAYERS+1];
float aiEnemyGrenadeRoll[MAXPLAYERS+1];
ConVar aiFragWeight,aiFlashWeight;
bool buddyWarningDelivered[MAXPLAYERS+1];int buddyWarningRef[MAXPLAYERS+1];float buddyWarningDue[MAXPLAYERS+1];
float aiThrowAim[MAXPLAYERS+1][3],aiThrowWaitAt[MAXPLAYERS+1],aiThrowReadyUntil[MAXPLAYERS+1],aiGunFiredAt[MAXPLAYERS+1];
float aiThrowFacing[MAXPLAYERS+1][3],aiThrowFaceAt[MAXPLAYERS+1];
float aiArcUntil[MAXPLAYERS+1],aiArcStart[MAXPLAYERS+1][3],aiArcTarget[MAXPLAYERS+1][3],aiArcAim[MAXPLAYERS+1][3];int aiArcWeapon[MAXPLAYERS+1];bool aiArcValid[MAXPLAYERS+1];
int aiThrowQueued,aiThrowSelfDefense,aiThrowSafetyRechecks;
float aiThrowGravity=1.0;
float aiThrowPlanAfter[MAXPLAYERS+1],aiLastDirectHit[MAXPLAYERS+1];
float aiLastSightAt[MAXPLAYERS+1],aiSightSince[MAXPLAYERS+1];int aiSightSubject[MAXPLAYERS+1];
float aiThrowErrorAt[MAXPLAYERS+1],aiThrowErrorAngle[MAXPLAYERS+1],aiThrowErrorRadius[MAXPLAYERS+1];
int aiThrowsConfirmed,aiThrowsAborted,aiCornerFrames,aiThrowNoAmmo,aiThrowNoArc,aiThrowAllyBlocked,aiThrowDrawCancelled;
float aiRushUntil[MAXPLAYERS+1],aiRushStart[MAXPLAYERS+1],aiRushPoint[MAXPLAYERS+1][3];
int aiGrenadeOwner[2049],aiGrenadeRef[2049];float aiGrenadeAt[2049],aiGrenadeGoal[2049][3];bool aiGrenadePlanned[2049];
int aiRushPlans,aiRushFrames,aiRushAborts;
float aiMoveAnchor[MAXPLAYERS+1][3],aiMoveSince[MAXPLAYERS+1],aiMoveRecoverUntil[MAXPLAYERS+1],aiMoveNextRecover[MAXPLAYERS+1];
float aiMoveDirection[MAXPLAYERS+1][2],aiMoveGoal[MAXPLAYERS+1][3];
bool aiMovePlanned[MAXPLAYERS+1],aiMoveHasGoal[MAXPLAYERS+1];
int aiMoveRecoveries,aiMoveSafeSteps,aiMoveHeld;
#include "ai_slice.inc"
#include "ai_squad.inc"
#include "ai_near_clear.inc"
#include "ai_intel.inc"
#include "ai_cover.inc"
#include "ai_perception.inc"
#include "ai_teamwork.inc"
#include "ai_motion.inc"

void AiTacticsInit(){
    AiSquadInit();AiNearInit();AiIntelInit();AiCoverInit();AiPerceptionInit();AiTeamInit();
    aiCounterclear=CreateConVar("sm_tactical_ai_counterclear","1","Actively use owned flash/frag grenades against fresh perceived contacts",0,true,0.0,true,1.0);
    aiCorner=CreateConVar("sm_tactical_ai_corner","1","Geometric pie slicing: short lateral steps, scan pauses and safe return to native navigation",0,true,0.0,true,1.0);
    aiThrowSpeed=CreateConVar("sm_tactical_ai_throw_speed","1000","Read from the subscribed 35AB grenade base",0,true,600.0,true,1200.0);
    aiFragWeight=CreateConVar("sm_tactical_ai_frag_weight","2","Enemy frag selection weight when both grenades are usable",0,true,0.0,true,10.0);aiFlashWeight=CreateConVar("sm_tactical_ai_flash_weight","1","Enemy flash selection weight; friend behavior is unchanged",0,true,0.0,true,10.0);
    HookEvent("grenade_thrown",AiGrenadeThrown);
    HookEvent("grenade_detonate",AiGrenadeDetonate);
}
void AiTacticsReset(int client){
    AiSliceReset(client);
    AiSquadReset(client);
    AiIntelReset(client);
    AiNearReset(client);
    AiCoverReset(client);AiPerceptionReset(client);AiTeamReset(client);
    aiContactUntil[client]=0.0;aiContactSince[client]=0.0;aiThrowState[client]=0;aiThrowFaceAt[client]=-1.0;aiArcUntil[client]=0.0;
    aiThrowRef[client]=INVALID_ENT_REFERENCE;aiReturnRef[client]=INVALID_ENT_REFERENCE;
    aiEnemyGrenadeRoll[client]=GetRandomFloat(0.0,0.999999);
    aiThrowAfter[client]=GetGameTime()+2.0;aiThrowStarted[client]=0.0;aiThrowPhaseAt[client]=0.0;
    aiThrowPlanAfter[client]=0.0;aiLastDirectHit[client]=-100.0;
    aiThrowWaitAt[client]=0.0;aiThrowReadyUntil[client]=0.0;aiGunFiredAt[client]=-100.0;
    aiRushUntil[client]=0.0;aiRushStart[client]=0.0;aiThrowErrorAt[client]=0.0;
}
void AiRememberContact(int bot,const float pos[3],float memory){
    if(!aiOn.BoolValue||AiTacticalLevel(bot)<4)return;
    float now=GetGameTime();if(now>aiContactUntil[bot]||GetVectorDistance(pos,aiContactPos[bot])>180.0)aiContactSince[bot]=now;
    aiContactPos[bot]=pos;aiContactUntil[bot]=now+memory;
}
public bool AiShotTrace(int entity,int mask,any bot){return entity!=bot;}
bool AiObserveNativeShot(int bot,int buttons,const float angles[3]){
    int held=GetEntPropEnt(bot,Prop_Send,"m_hActiveWeapon");if(held<=MaxClients||!IsValidEntity(held))return false;
    char name[64];GetEntityClassname(held,name,sizeof(name));
    bool gun=AiIntelGun(bot);
    if(!gun&&aiThrowState[bot]!=1)return false;
    float start[3],heading[3],end[3];GetClientEyePosition(bot,start);GetAngleVectors(angles,heading,NULL_VECTOR,NULL_VECTOR);ScaleVector(heading,5000.0);AddVectors(start,heading,end);
    Handle trace=TR_TraceRayFilterEx(start,end,MASK_SHOT,RayType_EndPoint,AiShotTrace,bot);int target=TR_GetEntityIndex(trace);
    bool focus=AiOpponent(bot,target)&&IsPlayerAlive(target);
    if(focus&&AiTacticalLevel(bot)>=4&&aiFastVision.BoolValue){float visibleEye[3];GetClientEyePosition(target,visibleEye);if(AiVisionBlocked(bot,start,visibleEye))focus=false;}
    // A real opponent intersecting the native view ray is an observed sighting,
    // even before the engine chooses to fire. Share only that visible snapshot.
    if(focus){
        aiNativeFocusUntil[bot]=GetGameTime()+0.15;AiRecordSight(bot,target);
        if(gun){
            float observed[3],body[3],eye[3];TR_GetEndPosition(observed,trace);GetClientAbsOrigin(target,body);GetClientEyePosition(target,eye);body[2]+=(eye[2]-body[2])*0.86;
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
    // Insurgency grenades report clip=255 (the no-magazine sentinel). Their
    // finite inventory lives in the player's ammo array, not in that clip.
    if(HasEntProp(item,Prop_Send,"m_iPrimaryAmmoType")&&HasEntProp(bot,Prop_Send,"m_iAmmo")){int ammo=GetEntProp(item,Prop_Send,"m_iPrimaryAmmoType");if(ammo>=0&&ammo<GetEntPropArraySize(bot,Prop_Send,"m_iAmmo"))return GetEntProp(bot,Prop_Send,"m_iAmmo",4,ammo)>0;}
    int clip=HasEntProp(item,Prop_Send,"m_iClip1")?GetEntProp(item,Prop_Send,"m_iClip1"):0;return clip>0&&clip<255;
}
int AiFindGrenade(int bot,float distance){
    int frag=-1,flash=-1;char name[64];
    for(int i=0;i<GetEntPropArraySize(bot,Prop_Send,"m_hMyWeapons");i++){
        int item=GetEntPropEnt(bot,Prop_Send,"m_hMyWeapons",i);if(item<=MaxClients||!IsValidEntity(item)||!AiGrenadeAmmo(bot,item))continue;
        GetEntityClassname(item,name,sizeof(name));if(StrEqual(name,"weapon_m84"))flash=item;else if(StrEqual(name,"weapon_f1")||StrEqual(name,"weapon_m67"))frag=item;
    }
    if(AiEnemy(bot)){int kind=AiEnemyGrenadeKind(frag!=-1,flash!=-1,distance,aiEnemyGrenadeRoll[bot],aiFragWeight.IntValue,aiFlashWeight.IntValue);return kind==1?frag:(kind==2?flash:-1);}
    int kind=AiBuddyGrenadeKind(frag!=-1,flash!=-1,distance);return kind==1?frag:(kind==2?flash:-1);
}
bool AiThrowable(int item){
    if(item<=MaxClients||!IsValidEntity(item))return false;char name[64];GetEntityClassname(item,name,sizeof(name));
    return StrEqual(name,"weapon_m84")||StrEqual(name,"weapon_m67")||StrEqual(name,"weapon_f1")||StrEqual(name,"weapon_m18")||StrEqual(name,"weapon_molotov")||StrEqual(name,"weapon_anm14");
}
bool AiGrenadePinned(int item){return AiThrowable(item)&&((HasEntProp(item,Prop_Send,"m_bPinPulled")&&GetEntProp(item,Prop_Send,"m_bPinPulled")!=0)||(HasEntProp(item,Prop_Send,"m_fThrowTime")&&GetEntPropFloat(item,Prop_Send,"m_fThrowTime")>0.0&&GetEntPropFloat(item,Prop_Send,"m_fThrowTime")>GetGameTime()-0.2));}
int AiBestGun(int bot){for(int slot=0;slot<2;slot++){int item=GetPlayerWeaponSlot(bot,slot);if(item>MaxClients&&IsValidEntity(item))return item;}return -1;}
bool AiGunCover(int bot){
    float feet[3];GetClientAbsOrigin(bot,feet);
    for(int mate=1;mate<=MaxClients;mate++)if(mate!=bot&&AiCombatBot(mate)&&GetClientTeam(mate)==GetClientTeam(bot)&&IsPlayerAlive(mate)&&aiThrowState[mate]==0&&AiIntelGun(mate)&&GetGameTime()-aiGunFiredAt[mate]<1.2&&aiIntelSubject[mate]==aiIntelSubject[bot]){float pos[3];GetClientAbsOrigin(mate,pos);if(GetVectorDistance(feet,pos)<1200.0)return true;}return false;
}
bool AiThrowNeedsGun(int bot){
    float now=GetGameTime();if(now-aiLastDirectHit[bot]<0.6||now<aiAimedUntil[bot])return true;
    if(now>=aiContactUntil[bot])return false;float eyes[3];GetClientEyePosition(bot,eyes);
    bool exposed=!AiTeamProtected(bot,aiContactPos[bot]);
    if(AiBuddy(bot))return exposed&&(now<aiCoverPressure[bot]||(now-aiLastSightAt[bot]<0.35&&GetVectorDistance(eyes,aiContactPos[bot])<450.0));
    return exposed&&(now<aiCoverPressure[bot]||(now-aiLastSightAt[bot]<0.35&&(GetVectorDistance(eyes,aiContactPos[bot])<550.0||!AiGunCover(bot))));
}
int AiThrowTeamLimit(bool friendly,int alive){return friendly||alive<4?1:2;}
bool AiThrowSlotFree(int bot,bool queued=true){
    int activeThrowers,alive;float now=GetGameTime();
    for(int mate=1;mate<=MaxClients;mate++)if(AiCombatBot(mate)&&GetClientTeam(mate)==GetClientTeam(bot)&&IsPlayerAlive(mate)){
        alive++;if(mate==bot)continue;
        // Release event (state 4) wins over a lingering native pin/animation flag.
        if((aiThrowState[mate]>=1&&aiThrowState[mate]<=3)||aiThrowState[mate]==5||(aiThrowState[mate]==0&&AiGrenadePinned(GetEntPropEnt(mate,Prop_Send,"m_hActiveWeapon"))))activeThrowers++;
    }
    int capacity=AiThrowTeamLimit(AiBuddy(bot),alive);if(activeThrowers>=capacity)return false;
    if(queued)for(int mate=1;mate<=MaxClients;mate++)if(mate!=bot&&AiCombatBot(mate)&&GetClientTeam(mate)==GetClientTeam(bot)&&IsPlayerAlive(mate)&&aiThrowState[mate]==0&&now<aiThrowReadyUntil[mate]&&aiThrowWaitAt[mate]>0.0&&(aiThrowWaitAt[mate]<aiThrowWaitAt[bot]||(aiThrowWaitAt[mate]==aiThrowWaitAt[bot]&&mate<bot)))activeThrowers++;
    return activeThrowers<capacity;
}
bool AiAllyNear(int bot,const float target[3]){
    for(int i=1;i<=MaxClients;i++)if(i!=bot&&IsClientInGame(i)&&GetClientTeam(i)==GetClientTeam(bot)&&IsPlayerAlive(i)){
        float pos[3];GetClientAbsOrigin(i,pos);
        if(AiBuddy(bot)){
            // Only the teammate's current body at the landing point matters.
            // This is collision clearance, not a blast radius or predicted movement.
            float mins[3],maxs[3];GetClientMins(i,mins);GetClientMaxs(i,maxs);bool overlap=true;
            for(int a=0;a<3;a++)if(target[a]<pos[a]+mins[a]-8.0||target[a]>pos[a]+maxs[a]+8.0)overlap=false;
            if(overlap)return true;
        }else{pos[2]+=24.0;if(GetVectorDistance(pos,target)<200.0)return true;}
    }
    return false;
}
// Solve a normal throw at the Workshop weapon speed. Test the curved path with
// a small hull: do not lob through solid walls, low roofs or a blocked doorway.
stock bool AiThrowArc(const float start[3],const float target[3],float speed,float gravity,float aim[3]){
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
#include "ai_throw_ground.inc"
bool AiPlanThrow(int bot,const float target[3],float aim[3]){
    float eyes[3];GetClientEyePosition(bot,eyes);float now=GetGameTime();int grenade=aiThrowState[bot]>0?EntRefToEntIndex(aiThrowRef[bot]):AiFindGrenade(bot,GetVectorDistance(eyes,target));
    if(now<aiArcUntil[bot]&&grenade==aiArcWeapon[bot]&&GetVectorDistance(eyes,aiArcStart[bot])<8.0&&GetVectorDistance(target,aiArcTarget[bot])<8.0){aim=aiArcAim[bot];return aiArcValid[bot];}
    float gravity=FindConVar("sv_gravity").FloatValue*aiThrowGravity;
    bool valid=AiPlanGroundThrow(bot,target,aiThrowSpeed.FloatValue,gravity,aim);aiArcUntil[bot]=now+0.25;aiArcStart[bot]=eyes;aiArcTarget[bot]=target;aiArcAim[bot]=aim;aiArcWeapon[bot]=grenade;aiArcValid[bot]=valid;return valid;
}
bool AiThrowLaneFree(int bot,const float landing[3]){
    if(AiAllyNear(bot,landing)){aiThrowAllyBlocked++;return false;}
    for(int other=1;other<=MaxClients;other++)if(other!=bot&&AiCombatBot(other)&&GetClientTeam(other)==GetClientTeam(bot)&&IsPlayerAlive(other)&&aiThrowState[other]>=1&&aiThrowState[other]<=3&&GetVectorDistance(aiThrowTarget[other],landing)<220.0)return false;
    return true;
}
bool AiSelectThrow(int bot,const float report[3],float landing[3],float aim[3],float minimum=260.0,bool graded=true){
    float eyes[3];GetClientEyePosition(bot,eyes);float dx=report[0]-eyes[0],dy=report[1]-eyes[1],length=SquareRoot(dx*dx+dy*dy);if(length<1.0)return false;
    float desired[3];desired=report;
    if(graded){
        if(GetGameTime()>=aiThrowErrorAt[bot]){aiThrowErrorAt[bot]=GetGameTime()+2.0;aiThrowErrorAngle[bot]=GetRandomFloat(-FLOAT_PI,FLOAT_PI);aiThrowErrorRadius[bot]=SquareRoot(GetRandomFloat(0.0,1.0));}
        float error=AiThrowErrorUnits(length/52.5,AiEliteTier(AiTacticalLevel(bot)))*aiThrowErrorRadius[bot];desired[0]+=Cosine(aiThrowErrorAngle[bot])*error;desired[1]+=Sine(aiThrowErrorAngle[bot])*error;
    }
    // Alternate landing points must have a clear arc AND a clear line to the
    // frozen report. This does not trace or follow a hidden player's entity.
    for(int n=0;n<7;n++){
        float back=n==0?0.0:(n<=3?96.0:176.0),side=(n==2||n==5)?96.0:((n==3||n==6)?-96.0:0.0);
        landing=desired;landing[0]-=dx/length*back+dy/length*side;landing[1]-=dy/length*back-dx/length*side;
        if(n>0||graded){Handle visible=TR_TraceRayFilterEx(landing,report,MASK_SOLID,RayType_EndPoint,AiSoundTrace);bool blocked=TR_DidHit(visible);delete visible;if(blocked)continue;}
        float distance=GetVectorDistance(eyes,landing);if(distance<minimum||distance>1350.0||!AiThrowLaneFree(bot,landing))continue;
        if(AiPlanThrow(bot,landing,aim))return true;
    }aiThrowNoArc++;return false;
}
bool AiThrowMayCancel(int bot){
    if(AiTacticalLevel(bot)<4)return GetGameTime()<aiNativeFocusUntil[bot]||GetGameTime()<aiCoverPressure[bot];
    if(AiThrowNeedsGun(bot))return true;
    float eyes[3];GetClientEyePosition(bot,eyes);return GetGameTime()<aiContactUntil[bot]&&GetVectorDistance(eyes,aiContactPos[bot])<260.0;
}
// Insurgency gunfire uses the real eye angles, not only modified command angles.
// Commit the smooth turn to enemy bot eyes with no origin or velocity change.
bool AiTurnTo(int bot,float angles[3],const float target[3],float speed){
    float current[3];GetClientEyeAngles(bot,current);float now=GetGameTime(),dt=GetTickInterval();
    // Native navigation can overwrite eye angles between usercmds. An owned
    // throw must advance from its last command instead of restarting each turn.
    bool own=aiThrowState[bot]>=1&&aiThrowState[bot]<=5;
    if(own&&now-aiThrowFaceAt[bot]>=0.0&&now-aiThrowFaceAt[bot]<0.10){current=aiThrowFacing[bot];dt=now-aiThrowFaceAt[bot];}
    float step=speed*dt;
    for(int axis=0;axis<2;axis++){float delta=AiYawDelta(target[axis],current[axis]);if(delta>step)delta=step;else if(delta< -step)delta=-step;angles[axis]=AiYawDelta(current[axis]+delta,0.0);}
    if(own){aiThrowFacing[bot]=angles;aiThrowFaceAt[bot]=now;}
    if((AiTacticalLevel(bot)>=4||aiThrowState[bot]>=2)&&AiCombatBot(bot)&&IsPlayerAlive(bot)&&!AiBomber(bot))TeleportEntity(bot,NULL_VECTOR,angles,NULL_VECTOR);
    return FloatAbs(AiYawDelta(target[0],angles[0]))<5.0&&FloatAbs(AiYawDelta(target[1],angles[1]))<6.0;
}
public Action AiGrenadeThrown(Event event,const char[] name,bool dontBroadcast){
    int bot=GetClientOfUserId(event.GetInt("userid"));if(!AiCombatBot(bot))return Plugin_Continue;
    int entity=event.GetInt("entityid");if(entity>MaxClients&&entity<sizeof(aiGrenadeOwner)&&IsValidEntity(entity)){aiGrenadePlanned[entity]=aiThrowState[bot]>0;aiGrenadeGoal[entity]=aiThrowTarget[bot];RequestFrame(AiLogGrenadeLaunch,EntIndexToEntRef(entity));}
    aiThrowWaitAt[bot]=0.0;aiThrowReadyUntil[bot]=0.0;
    if(AiBuddy(bot))AiBuddyWarningAudit(bot);
    float tier=AiTacticsTier(AiTacticalLevel(bot));aiThrowAfter[bot]=GetGameTime()+16.0-11.0*tier-2.5*tier;
    if(aiThrowState[bot]>0){aiThrowsConfirmed++;aiThrowState[bot]=4;aiThrowPhaseAt[bot]=GetGameTime();LogMessage("AI_COUNTERCLEAR_THROW bot=%d tier=%d",bot,AiTacticalLevel(bot));}
    // Multiple live grenades from one thrower must not overwrite one another.
    if(entity>MaxClients&&entity<sizeof(aiGrenadeOwner)&&IsValidEntity(entity)){char classname[64];GetEntityClassname(entity,classname,sizeof(classname));bool supported=StrEqual(classname,"grenade_f1")||StrEqual(classname,"grenade_m67")||StrEqual(classname,"grenade_m84");if(supported){if(AiEnemy(bot))aiEnemyGrenadeRoll[bot]=GetRandomFloat(0.0,0.999999);aiGrenadeOwner[entity]=GetClientUserId(bot);aiGrenadeRef[entity]=EntIndexToEntRef(entity);aiGrenadeAt[entity]=GetGameTime();if(HasEntProp(entity,Prop_Data,"m_flGravity")){float scale=GetEntPropFloat(entity,Prop_Data,"m_flGravity");if(scale>0.05&&scale<=2.0)aiThrowGravity=scale;}}}
    return Plugin_Continue;
}
public void AiLogGrenadeLaunch(any ref){
    int entity=EntRefToEntIndex(ref);if(entity<=MaxClients||entity>=sizeof(aiGrenadeOwner)||!IsValidEntity(entity)||aiGrenadeOwner[entity]==0)return;
    float pos[3],speed[3];GetEntPropVector(entity,Prop_Send,"m_vecOrigin",pos);GetEntPropVector(entity,Prop_Data,"m_vecAbsVelocity",speed);
    char row[512];FormatEx(row,sizeof(row),",\"userid\":%d,\"entity\":%d,\"planned\":%d,\"goal_x\":%.1f,\"goal_y\":%.1f,\"goal_z\":%.1f,\"x\":%.1f,\"y\":%.1f,\"z\":%.1f,\"vx\":%.1f,\"vy\":%.1f,\"vz\":%.1f,\"gravity\":%.3f",aiGrenadeOwner[entity],entity,aiGrenadePlanned[entity],aiGrenadeGoal[entity][0],aiGrenadeGoal[entity][1],aiGrenadeGoal[entity][2],pos[0],pos[1],pos[2],speed[0],speed[1],speed[2],aiThrowGravity);ReplayRow("ai_throw_launch",row);
}
public Action AiGrenadeDetonate(Event event,const char[] name,bool dontBroadcast){
    int entity=event.GetInt("entityid");if(entity<=MaxClients||entity>=sizeof(aiGrenadeOwner)||aiGrenadeOwner[entity]==0)return Plugin_Continue;
    int bot=GetClientOfUserId(aiGrenadeOwner[entity]);float age=GetGameTime()-aiGrenadeAt[entity];bool reused=IsValidEntity(entity)&&EntIndexToEntRef(entity)!=aiGrenadeRef[entity];aiGrenadeOwner[entity]=0;
    if(reused||age<0.0||age>10.0||!AiEnemy(bot)||!aiOn.BoolValue||AiTacticalLevel(bot)<4||!aiTce.BoolValue)return Plugin_Continue;
    float blast[3];blast[0]=event.GetFloat("x");blast[1]=event.GetFloat("y");blast[2]=event.GetFloat("z");
    if(blast[0]==0.0&&blast[1]==0.0&&blast[2]==0.0&&entity>MaxClients&&IsValidEntity(entity))GetEntPropVector(entity,Prop_Send,"m_vecOrigin",blast);
    if(blast[0]==0.0&&blast[1]==0.0&&blast[2]==0.0)return Plugin_Continue;
    float now=GetGameTime();int assigned,nearContact,rangeRejected,pressureRejected;
    for(int mate=1;mate<=MaxClients&&assigned<2;mate++)if(AiEnemy(mate)&&IsPlayerAlive(mate)&&!AiBomber(mate)&&aiThrowState[mate]==0&&now<aiContactUntil[mate]&&GetVectorDistance(aiContactPos[mate],blast)<420.0){
        nearContact++;float feet[3];GetClientAbsOrigin(mate,feet);float range=GetVectorDistance(feet,blast);if(range<180.0||range>900.0){rangeRejected++;continue;}if(now<aiCoverPressure[mate]){pressureRejected++;continue;}
        aiRushPoint[mate]=blast;aiRushStart[mate]=now+AiRushDelay(AiEliteTier(AiTacticalLevel(mate)));aiRushUntil[mate]=now+1.8;aiRushPlans++;assigned++;ReplayDecision(mate,"rush_after_blast");
    }
    char row[384];FormatEx(row,sizeof(row),",\"userid\":%d,\"entity\":%d,\"planned\":%d,\"landing_error\":%.1f,\"near_contact\":%d,\"range_rejected\":%d,\"pressure_rejected\":%d,\"assigned\":%d",GetClientUserId(bot),entity,aiGrenadePlanned[entity],aiGrenadePlanned[entity]?GetVectorDistance(blast,aiGrenadeGoal[entity]):-1.0,nearContact,rangeRejected,pressureRejected,assigned);ReplayRow("ai_blast_response",row);
    if(assigned>0)LogMessage("AI_GRENADE_RUSH thrower=%d assigned=%d",bot,assigned);
    return Plugin_Continue;
}
bool AiRushCommand(int bot,int &buttons,float velocity[3],float angles[3]){
    float now=GetGameTime();if(now>=aiRushUntil[bot])return false;
    if((buttons&(IN_ATTACK|IN_RELOAD|IN_JUMP))||now<aiCoverPressure[bot]||now-aiLastDirectHit[bot]<0.6||now-aiLastSightAt[bot]<0.35||now<aiMoveRecoverUntil[bot]||aiThrowState[bot]!=0||(GetEntityFlags(bot)&FL_ONGROUND)==0){aiRushUntil[bot]=0.0;aiRushAborts++;return false;}
    if(now<aiRushStart[bot]){velocity[0]=0.0;velocity[1]=0.0;buttons&=~(IN_SPEED|IN_RUN);return true;}
    float feet[3],next[3];GetClientAbsOrigin(bot,feet);float dx=aiRushPoint[bot][0]-feet[0],dy=aiRushPoint[bot][1]-feet[1],distance=SquareRoot(dx*dx+dy*dy);
    if(distance<120.0){aiRushUntil[bot]=0.0;return false;}
    next=feet;float stride=200.0*GetTickInterval()*2.0;if(stride>distance-96.0)stride=distance-96.0;next[0]+=dx/distance*stride;next[1]+=dy/distance*stride;
    if(!AiSliceWalk(bot,feet,next)){aiRushUntil[bot]=0.0;aiRushAborts++;return false;}
    buttons&=~(IN_SPEED|IN_RUN);AiSliceWishLocal(angles[1],dx/distance*200.0,dy/distance*200.0,velocity[0],velocity[1]);aiRushFrames++;return true;
}
Action AiCancelThrow(int bot,int &buttons,int &weapon){
    int grenade=EntRefToEntIndex(aiThrowRef[bot]);
    if(aiThrowState[bot]==2||aiThrowState[bot]==3||AiGrenadePinned(grenade)){aiThrowState[bot]=5;buttons&=~(IN_ATTACK|IN_ATTACK2);return Plugin_Changed;}
    if(aiThrowState[bot]==1){aiThrowDrawCancelled++;char row[256];FormatEx(row,sizeof(row),",\"userid\":%d,\"elapsed\":%.3f,\"held\":%d,\"planned_weapon\":%d",GetClientUserId(bot),GetGameTime()-aiThrowStarted[bot],GetEntPropEnt(bot,Prop_Send,"m_hActiveWeapon"),grenade);ReplayRow("ai_throw_draw_cancel",row);}
    int restore=EntRefToEntIndex(aiReturnRef[bot]);if(restore<=MaxClients||!IsValidEntity(restore))restore=AiBestGun(bot);if(restore>MaxClients)weapon=restore;
    buttons&=~(IN_ATTACK|IN_ATTACK2);aiThrowState[bot]=0;aiThrowAfter[bot]=GetGameTime()+0.6;aiThrowWaitAt[bot]=0.0;aiThrowReadyUntil[bot]=0.0;aiThrowsAborted++;return Plugin_Changed;
}
int aiThrowSwitchBlocks;
public Action AiThrowWeaponSwitch(int bot,int requested){
    if(!AiCombatBot(bot)||Human(bot)||!IsPlayerAlive(bot))return Plugin_Continue;
    int phase=aiThrowState[bot];if(phase!=1&&phase!=2&&phase!=3&&phase!=5)return Plugin_Continue;
    int grenade=EntRefToEntIndex(aiThrowRef[bot]);
    if(grenade<=MaxClients||!IsValidEntity(grenade)||requested==grenade||!AiGrenadeAmmo(bot,grenade)&&!AiGrenadePinned(grenade))return Plugin_Continue;
    // Native weapon selection runs between usercmds. Repeatedly holstering an
    // owned grenade restarts m_flNextAttack and can exhaust the draw timeout.
    // Unprimed self-defense/follow cancellation still releases this ownership.
    if(phase==1&&(AiThrowNeedsGun(bot)||AiBuddy(bot)&&!AiBuddyCanThrow(bot)))return Plugin_Continue;
    aiThrowSwitchBlocks++;return Plugin_Handled;
}
// A primed grenade owns the command until release/animation completion. No
// cover, follow, weapon switch or difficulty change can rotate/drop it mid-throw.
bool AiFinishThrow(int bot,int &buttons,float velocity[3],float angles[3],int &weapon){
    float now=GetGameTime();int phase=aiThrowState[bot],grenade=EntRefToEntIndex(aiThrowRef[bot]);
    velocity[0]=0.0;velocity[1]=0.0;buttons&=~(IN_ATTACK|IN_ATTACK2|IN_RELOAD|IN_JUMP|IN_SPEED|IN_RUN);
    if(grenade<=MaxClients||!IsValidEntity(grenade)){aiThrowState[bot]=0;int gun=AiBestGun(bot);if(gun>MaxClients)weapon=gun;return true;}
    weapon=GetEntPropEnt(bot,Prop_Send,"m_hActiveWeapon")==grenade?0:grenade;AiTurnTo(bot,angles,aiThrowAim[bot],720.0);
    if(phase==2){
        float elapsed=now-aiThrowPhaseAt[bot];bool release=(elapsed>=0.18&&AiGrenadePinned(grenade))||elapsed>=0.85;
        if(release){
            // Recheck people and the arc immediately before release, not only
            // when the gun was first holstered. Alternate targets stay near the report.
            float aim[3];bool safe=AiThrowLaneFree(bot,aiThrowTarget[bot])&&AiPlanThrow(bot,aiThrowTarget[bot],aim);
            if(!safe){aiThrowSafetyRechecks++;ReplayDecision(bot,"throw_recheck_unsafe");float landing[3],report[3];report=aiThrowTarget[bot];if(AiSelectThrow(bot,report,landing,aim,450.0,false)){aiThrowTarget[bot]=landing;safe=true;}}
            if(safe){aiThrowAim[bot]=aim;if(!AiTurnTo(bot,angles,aim,720.0)&&elapsed<1.15){buttons|=IN_ATTACK;return true;}}
            // If no safe alternative remains after priming, keep the last
            // validated outward aim and release; never switch to a gun/drop at feet.
            aiThrowState[bot]=3;aiThrowPhaseAt[bot]=now;
            if(AiBuddy(bot))ReplayDecision(bot,"buddy_throw_release_commit");
        }else buttons|=IN_ATTACK;
    }else if(now-aiThrowPhaseAt[bot]>1.6&&!AiGrenadePinned(grenade)){
        aiThrowState[bot]=0;int gun=AiBestGun(bot);if(gun>MaxClients)weapon=gun;aiThrowAfter[bot]=now+0.6;aiThrowsAborted++;
    }
    if(aiThrowState[bot]==3||aiThrowState[bot]==5)AiBuddyWarnRelease(bot,grenade);
    return true;
}
bool AiGrenadeCommand(int bot,int &buttons,float velocity[3],float angles[3],int &weapon){
    float now=GetGameTime(),tier=AiTacticsTier(AiTacticalLevel(bot));int phase=aiThrowState[bot];
    if(phase==2||phase==3||phase==5)return AiFinishThrow(bot,buttons,velocity,angles,weapon);
    if(phase==4){int restore=EntRefToEntIndex(aiReturnRef[bot]);if(restore<=MaxClients||!IsValidEntity(restore))restore=AiBestGun(bot);if(restore>MaxClients)weapon=restore;buttons&=~(IN_ATTACK|IN_ATTACK2);if(now-aiThrowPhaseAt[bot]>0.30)aiThrowState[bot]=0;return true;}
    if(!aiOn.BoolValue||AiTacticalLevel(bot)<4||!aiTce.BoolValue||!aiGrenades.BoolValue||!aiCounterclear.BoolValue||AiBuddy(bot)&&!AiBuddyCanThrow(bot)){if(phase>0){ReplayDecision(bot,"throw_cancel_policy_or_follow");AiCancelThrow(bot,buttons,weapon);return true;}return false;}
    if(AiThrowNeedsGun(bot)){aiThrowReadyUntil[bot]=0.0;aiThrowWaitAt[bot]=0.0;if(phase==1){aiThrowSelfDefense++;ReplayDecision(bot,"throw_cancel_self_defense");AiCancelThrow(bot,buttons,weapon);return true;}return false;}
    if(phase==0){
        if(now<aiThrowAfter[bot]||now<aiThrowPlanAfter[bot]||now>=aiContactUntil[bot]||now-aiContactSince[bot]<0.20||(buttons&(IN_JUMP|IN_RELOAD)))return false;
        aiThrowPlanAfter[bot]=now+0.12;
        int held=GetEntPropEnt(bot,Prop_Send,"m_hActiveWeapon");if(held<=MaxClients||!IsValidEntity(held))return false;
        float eyes[3],hull[3];GetClientEyePosition(bot,eyes);GetClientMaxs(bot,hull);if(hull[2]<42.0)return false;
        float distance=GetVectorDistance(eyes,aiContactPos[bot]);if(distance>1050.0+300.0*tier)return false;
        if((buttons&IN_ATTACK)&&distance<550.0)return false;
        // An unprimed native flash must not bypass either team's selection.
        int grenade=AiThrowable(held)&&AiGrenadeAmmo(bot,held)&&AiGrenadePinned(held)?held:AiFindGrenade(bot,distance);if(grenade==-1){aiThrowNoAmmo++;return false;}
        if(AiBuddy(bot)&&!AiBuddyWarningAvailable(grenade))return false;
        if(!HasEntProp(grenade,Prop_Send,"m_flNextPrimaryAttack")||!HasEntProp(bot,Prop_Data,"m_flNextAttack"))return false;
        char name[64];GetEntityClassname(grenade,name,sizeof(name));float minimum=StrEqual(name,"weapon_m84")?260.0:450.0;
        float aim[3],landing[3];if(!AiSelectThrow(bot,aiContactPos[bot],landing,aim,minimum))return false;
        if(aiThrowWaitAt[bot]==0.0){aiThrowWaitAt[bot]=now;aiThrowQueued++;ReplayDecision(bot,"throw_queued");}aiThrowReadyUntil[bot]=now+0.3;
        if(!AiThrowSlotFree(bot))return false;
        int restore=AiThrowable(held)?AiBestGun(bot):held;
        aiThrowTarget[bot]=landing;aiThrowAim[bot]=aim;aiThrowRef[bot]=EntIndexToEntRef(grenade);aiReturnRef[bot]=restore>MaxClients?EntIndexToEntRef(restore):INVALID_ENT_REFERENCE;
        aiThrowStarted[bot]=now;aiThrowPhaseAt[bot]=0.0;aiThrowState[bot]=1;
        if(AiBuddy(bot)){buddyWarningDelivered[bot]=false;buddyWarningRef[bot]=INVALID_ENT_REFERENCE;}
        phase=1;ReplayDecision(bot,"throw_prepare");aiThrowReadyUntil[bot]=0.0;aiThrowWaitAt[bot]=0.0;
        aiFlankCount[bot]=0;aiFlankPending[bot]=false;aiRushUntil[bot]=0.0;if(aiSliceState[bot]>0)AiSliceEnd(bot,false);
    }
    int grenade=EntRefToEntIndex(aiThrowRef[bot]);
    if(grenade<=MaxClients||!IsValidEntity(grenade)||now-aiThrowStarted[bot]>2.8){ReplayDecision(bot,now-aiThrowStarted[bot]>2.8?"throw_cancel_timeout":"throw_cancel_missing_item");AiCancelThrow(bot,buttons,weapon);if(aiThrowState[bot]==5)return AiFinishThrow(bot,buttons,velocity,angles,weapon);return true;}
    float aim[3];if(!AiThrowLaneFree(bot,aiThrowTarget[bot])||!AiPlanThrow(bot,aiThrowTarget[bot],aim)){ReplayDecision(bot,"throw_cancel_blocked_arc");AiCancelThrow(bot,buttons,weapon);if(aiThrowState[bot]==5)return AiFinishThrow(bot,buttons,velocity,angles,weapon);return true;}
    aiThrowAim[bot]=aim;velocity[0]=0.0;velocity[1]=0.0;buttons&=~(IN_ATTACK|IN_ATTACK2|IN_RELOAD|IN_JUMP|IN_SPEED|IN_RUN);weapon=GetEntPropEnt(bot,Prop_Send,"m_hActiveWeapon")==grenade?0:grenade;
    bool aligned=AiTurnTo(bot,angles,aim,300.0);
    if(GetEntPropEnt(bot,Prop_Send,"m_hActiveWeapon")==grenade&&aligned&&GetEntPropFloat(grenade,Prop_Send,"m_flNextPrimaryAttack")<=now&&GetEntPropFloat(bot,Prop_Data,"m_flNextAttack")<=now){
        aiThrowState[bot]=2;aiThrowPhaseAt[bot]=now;ReplayDecision(bot,"throw_prime");
    }
    return true;
}
bool AiNativeGrenadeCommand(int bot,int &buttons,float velocity[3],float angles[3],int &weapon){
    int held=GetEntPropEnt(bot,Prop_Send,"m_hActiveWeapon");if(!AiThrowable(held))return false;
    // Native throws already primed before our first command/hot reload finish
    // normally and occupy a shared slot. New native draws use the same arbiter.
    if(AiGrenadePinned(held)){if(AiBuddy(bot)){buttons&=~(IN_ATTACK|IN_ATTACK2);aiThrowRef[bot]=EntIndexToEntRef(held);aiThrowState[bot]=3;aiThrowPhaseAt[bot]=GetGameTime();aiThrowAim[bot]=angles;AiBuddyWarnRelease(bot,held);}return true;}
    if(AiGrenadeCommand(bot,buttons,velocity,angles,weapon))return true;
    int gun=AiBestGun(bot);if(gun<=MaxClients)return false;weapon=gun;buttons&=~(IN_ATTACK|IN_ATTACK2);return true;
}
