// Compiled only into the isolated QA plugin. Never ship this file's commands.
#include "ai_target_qa.inc"
#include "ai_buddy_qa.inc"
#include "ai_posture_qa.inc"
#include "ai_squad_fight_qa.inc"
#include "ai_split_qa.inc"

public Action AiQa(int args){
    for(int i=1;i<=MaxClients;i++)if(IsClientInGame(i)&&!IsFakeClient(i)){PrintToServer("AI_QA refused: real player connected");return Plugin_Handled;}
    char mode[24];GetCmdArg(1,mode,sizeof(mode));int enemy[2],count,ally;
    for(int i=1;i<=MaxClients;i++)if(IsClientInGame(i)&&IsPlayerAlive(i)){if(GetClientTeam(i)==2)ally=i;else if(AiEnemy(i)&&count<2)enemy[count++]=i;}
    PrintToServer("AI_QA state=%d enemies=%d ally=%d",GameRules_GetProp("m_iGameState"),count,ally);
    if(StrEqual(mode,"join107")){Room107QaJoin();return Plugin_Handled;}
    if(StrEqual(mode,"damage107")){Room107QaDamage();return Plugin_Handled;}
    if(StrEqual(mode,"frag107")){Room107QaThrow(false);return Plugin_Handled;}
    if(StrEqual(mode,"flash107")){Room107QaThrow(true);return Plugin_Handled;}
    if(StrEqual(mode,"split")){AiQaSplit();return Plugin_Handled;}
    if(StrEqual(mode,"split_vote")){AiQaSplitVote();return Plugin_Handled;}
    if(StrEqual(mode,"squad_fight")){char option[16],level[16];GetCmdArg(2,option,sizeof(option));GetCmdArg(3,level,sizeof(level));AiQaFightStart(StringToInt(option),args>=3?StringToInt(level):7);return Plugin_Handled;}
    if(StrEqual(mode,"posture")){char level[16];GetCmdArg(2,level,sizeof(level));AiPostureQaStart(args>=2?StringToInt(level):7);return Plugin_Handled;}
    if(StrEqual(mode,"control")){AiQaControl();return Plugin_Handled;}
    if(StrEqual(mode,"buddy_ready")){fixtureMode=true;testGuard=true;ledger.Clear();for(int i=1;i<=MaxClients;i++)if(Unit(i)||AiEnemy(i)){spent[i]=0;if(!IsPlayerAlive(i))SDKCall(forceRespawn,i);if(IsPlayerAlive(i))SetEntityHealth(i,10000);}PrintToServer("AI_QA fixture revived; damage guard enabled");return Plugin_Handled;}
    if(StrEqual(mode,"buddy_resupply")){AiQaFightResupply();return Plugin_Handled;}
    if(StrEqual(mode,"pickup")){PickupQa();return Plugin_Handled;}
    if(StrEqual(mode,"buddy_player")){for(int i=1;i<=MaxClients;i++)if(Human(i)&&IsFakeClient(i)){SetEntityFlags(i,GetEntityFlags(i)&~FL_FAKECLIENT);PrintToServer("QA native-player flag cleared on fixture %d",i);}return Plugin_Handled;}
    if(StrEqual(mode,"hold")){ConVar pre=FindConVar("mp_timer_preround"),game=FindConVar("mp_timer_pregame");pre.SetBounds(ConVarBound_Upper,false);game.SetBounds(ConVarBound_Upper,false);pre.FloatValue=3600.0;game.FloatValue=3600.0;PrintToServer("AI_QA isolated preround timers extended without changing native game state");return Plugin_Handled;}
    if(StrEqual(mode,"buddy")){AiBuddyQaStart();return Plugin_Handled;}
    if(StrEqual(mode,"buddy_recovery")){AiBuddyQaStart(true);return Plugin_Handled;}
    if(StrEqual(mode,"buddy_stairs")){char yaw[24];GetCmdArg(2,yaw,sizeof(yaw));AiBuddyQaRegroup(true,args>=2?StringToFloat(yaw):180.0);return Plugin_Handled;}
    if(StrEqual(mode,"buddy_traverse")){AiBuddyQaTraverse();return Plugin_Handled;}
    if(StrEqual(mode,"buddy_descend")){AiBuddyQaTraverse(true);return Plugin_Handled;}
    if(StrEqual(mode,"buddy_record")){AiBuddyQaRegroup(true);buddyQaRecordedCount=0;buddyQaRecordComplete=false;buddyQaRecording=true;return Plugin_Handled;}
    if(StrEqual(mode,"buddy_path")&&args==7){int actor=ally;float from[3],to[3];char number[24];for(int axis=0;axis<3;axis++){GetCmdArg(2+axis,number,sizeof(number));from[axis]=StringToFloat(number);GetCmdArg(5+axis,number,sizeof(number));to[axis]=StringToFloat(number);}PrintToServer("QA_PATH pass=%d",AiBuddyConnected(actor,from,to));return Plugin_Handled;}
    if(StrEqual(mode,"buddy_requests")){AiBuddyQaRequests();return Plugin_Handled;}
    if(StrEqual(mode,"buddy_respawn")){AiBuddyQaRegroup(false);return Plugin_Handled;}
    if(StrEqual(mode,"buddy_rules")){AiBuddyQaContracts();return Plugin_Handled;}
    if(StrEqual(mode,"buddy_stations")){AiBuddyQaStations();return Plugin_Handled;}
    if(StrEqual(mode,"buddy_throw")){if(!fightQaRunning)AiBuddyQaThrow();return Plugin_Handled;}
    if(StrEqual(mode,"buddy_throw_home")){if(!fightQaRunning&&buddyQaUntil<=GetGameTime())AiBuddyQaThrowHome();return Plugin_Handled;}
    if(StrEqual(mode,"buddy_geometry")){AiBuddyQaGeometry();return Plugin_Handled;}
    if(StrEqual(mode,"perception")&&count>0&&ally>0){AiQaPerception(enemy[0],ally);return Plugin_Handled;}
    if(StrEqual(mode,"supply")){for(int bot=1;bot<=MaxClients;bot++)if(AiCombatBot(bot)&&IsPlayerAlive(bot)){PrintToServer("AI_QA supply bot=%d team=%d received=%d available=%d role=%s",bot,GetClientTeam(bot),GetEntProp(bot,Prop_Send,"m_nRecievedTokens"),GetEntProp(bot,Prop_Send,"m_nAvailableTokens"),aiRole[bot]);for(int slot=0;slot<GetEntPropArraySize(bot,Prop_Send,"m_hMyWeapons");slot++){int item=GetEntPropEnt(bot,Prop_Send,"m_hMyWeapons",slot);if(!AiThrowable(item))continue;char itemName[64];GetEntityClassname(item,itemName,sizeof(itemName));int ammo=GetEntProp(item,Prop_Send,"m_iPrimaryAmmoType"),reserve=ammo>=0?GetEntProp(bot,Prop_Send,"m_iAmmo",4,ammo):0;PrintToServer("AI_QA grenade bot=%d name=%s clip=%d reserve=%d",bot,itemName,GetEntProp(item,Prop_Send,"m_iClip1"),reserve);}}return Plugin_Handled;}
    if(StrEqual(mode,"inventory")){
        char classname[80];for(int i=1;i<=MaxClients;i++)if(IsClientInGame(i)&&IsPlayerAlive(i)){PrintToServer("AI_QA unit=%d team=%d hp=%d",i,GetClientTeam(i),GetClientHealth(i));int size=GetEntPropArraySize(i,Prop_Send,"m_hMyWeapons");for(int a=0;a<size;a++){int w=GetEntPropEnt(i,Prop_Send,"m_hMyWeapons",a);if(w>MaxClients&&IsValidEntity(w)){GetEntityClassname(w,classname,sizeof(classname));int clip=HasEntProp(w,Prop_Send,"m_iClip1")?GetEntProp(w,Prop_Send,"m_iClip1"):-1;PrintToServer("AI_QA weapon unit=%d class=%s clip=%d",i,classname,clip);}}}return Plugin_Handled;
    }
    if(count==0)return Plugin_Handled;
    if(StrEqual(mode,"damage")&&count==2&&ally>0){
        int before=GetClientHealth(enemy[1]);SDKHooks_TakeDamage(enemy[1],enemy[0],enemy[0],10.0,DMG_BULLET);PrintToServer("AI_QA enemy_friendly before=%d after=%d",before,GetClientHealth(enemy[1]));
        before=GetClientHealth(enemy[1]);SDKHooks_TakeDamage(enemy[1],ally,ally,10.0,DMG_BULLET);PrintToServer("AI_QA security_hits_enemy before=%d after=%d",before,GetClientHealth(enemy[1]));
        before=GetClientHealth(ally);SDKHooks_TakeDamage(ally,enemy[0],enemy[0],10.0,DMG_BULLET);PrintToServer("AI_QA enemy_hits_security before=%d after=%d",before,GetClientHealth(ally));
        int cache=-1;while((cache=FindEntityByClassname(cache,"obj_weapon_cache"))!=-1){if(GetEntProp(cache,Prop_Data,"m_iHealth")<=0)continue;before=GetEntProp(cache,Prop_Data,"m_iHealth");SDKHooks_TakeDamage(cache,enemy[0],enemy[0],4.0,DMG_BLAST);int after=GetEntProp(cache,Prop_Data,"m_iHealth");PrintToServer("AI_QA enemy_hits_cache before=%d after=%d",before,after);SDKHooks_TakeDamage(cache,ally,ally,4.0,DMG_BLAST);PrintToServer("AI_QA security_hits_cache before=%d after=%d",after,GetEntProp(cache,Prop_Data,"m_iHealth"));break;}
    }else if(StrEqual(mode,"sound")&&ally>0){
        float pos[3],safe[3],face[3];GetClientAbsOrigin(ally,pos);pos[0]+=160.0;if(SafePosition(pos,enemy[0],safe)){face[1]=0.0;TeleportEntity(enemy[0],safe,face,NULL_VECTOR);aiCombatUntil[enemy[0]]=0.0;PrecacheSound("player/footsteps/concrete1.wav",true);EmitSoundToAll("player/footsteps/concrete1.wav",ally,SNDCHAN_BODY,SNDLEVEL_NORMAL);PrintToServer("AI_QA sound emitted nearby; heard=%d",aiHeardEvents);}
    }
    return Plugin_Handled;
}
void AiQaCheck(bool passed,const char[] label,int &failed){PrintToServer("AI_QA_CONTROL %s %s",passed?"PASS":"FAIL",label);if(!passed){failed++;LogMessage("AI_QA_FAIL %s",label);}}
void AiQaControl(){
    int bots[4],count,failed;for(int i=1;i<=MaxClients&&count<4;i++)if(AiEnemy(i)&&IsPlayerAlive(i)&&!AiBomber(i))bots[count++]=i;
    if(count<4){PrintToServer("AI_QA_CONTROL needs four live enemy bots");return;}
    for(int i=1;i<=MaxClients;i++)if(AiCombatBot(i))AiClientReset(i);
    int bot=bots[0],a=bots[1],b=bots[2];float now=GetGameTime();
    aiThrowState[a]=1;aiThrowState[b]=2;AiQaCheck(!AiThrowSlotFree(bot,false),"two preparing bots retain gun cover",failed);
    aiThrowState[a]=4;AiQaCheck(AiThrowSlotFree(bot,false),"actual release immediately frees a slot",failed);
    int released=AiFindGrenade(a,700.0);if(released>MaxClients&&HasEntProp(released,Prop_Send,"m_bPinPulled")){int held=GetEntPropEnt(a,Prop_Send,"m_hActiveWeapon"),pin=GetEntProp(released,Prop_Send,"m_bPinPulled");SetEntPropEnt(a,Prop_Send,"m_hActiveWeapon",released);SetEntProp(released,Prop_Send,"m_bPinPulled",1);AiQaCheck(AiThrowSlotFree(bot,false),"release event overrides a lingering pin animation",failed);SetEntProp(released,Prop_Send,"m_bPinPulled",pin);SetEntPropEnt(a,Prop_Send,"m_hActiveWeapon",held);}
    aiThrowState[a]=0;aiThrowState[b]=0;aiThrowWaitAt[bot]=now;aiThrowWaitAt[a]=now-0.2;aiThrowWaitAt[b]=now-0.1;aiThrowReadyUntil[a]=now+1.0;aiThrowReadyUntil[b]=now+1.0;
    float cooldown=aiThrowAfter[bot];AiQaCheck(!AiThrowSlotFree(bot)&&aiThrowAfter[bot]==cooldown,"queued bots keep their cooldown and oldest gets priority",failed);
    AiQaCheck(AiThrowTeamLimit(true,3)==1&&AiThrowTeamLimit(false,35)==2&&AiThrowTeamLimit(false,3)==1,"team throw limits leave available gun users",failed);
    for(int i=0;i<4;i++)AiClientReset(bots[i]);
    float velocity[3],angles[3];int buttons=IN_FORWARD|IN_MOVELEFT|IN_SPEED|IN_ATTACK;AiMotionButtons(buttons,velocity);
    AiQaCheck((buttons&(IN_FORWARD|IN_MOVELEFT|IN_SPEED))==0&&(buttons&IN_ATTACK)!=0,"stationary command clears running animation but keeps gun fire",failed);
    velocity[1]=120.0;AiMotionButtons(buttons,velocity);AiQaCheck((buttons&IN_MOVERIGHT)!=0&&(buttons&IN_MOVELEFT)==0,"strafe buttons follow the actual movement vector",failed);
    aiCoverUntil[bot]=now+2.0;aiCoverNext[bot]=now+1.0;aiCoverState[bot]=0;velocity[0]=200.0;velocity[1]=0.0;int weapon;GetClientEyeAngles(bot,angles);
    bool owned=AiCoverCommand(bot,buttons,velocity,angles,weapon);AiQaCheck(owned&&velocity[0]==0.0&&velocity[1]==0.0,"failed cover search cooldown cannot leak native forward movement",failed);
    AiClientReset(bot);int grenade=AiFindGrenade(bot,700.0),gun=AiBestGun(bot);
    if(grenade>MaxClients&&gun>MaxClients){
        int ammo=GetEntProp(grenade,Prop_Send,"m_iPrimaryAmmoType"),reserve=GetEntProp(bot,Prop_Send,"m_iAmmo",4,ammo);SetEntProp(bot,Prop_Send,"m_iAmmo",0,4,ammo);AiQaCheck(!AiGrenadeAmmo(bot,grenade),"empty reserve is empty despite clip=255 sentinel",failed);SetEntProp(bot,Prop_Send,"m_iAmmo",reserve,4,ammo);
        aiThrowState[bot]=2;aiThrowRef[bot]=EntIndexToEntRef(grenade);aiReturnRef[bot]=EntIndexToEntRef(gun);aiThrowAim[bot]=angles;aiThrowPhaseAt[bot]=now;aiThrowStarted[bot]=now;aiMoveRecoverUntil[bot]=now+1.0;aiAimedUntil[bot]=now+1.0;
        velocity[0]=240.0;buttons=IN_FORWARD|IN_SPEED;int impulse;OnPlayerRunCmd(bot,buttons,impulse,velocity,angles,weapon);
        AiQaCheck(aiThrowState[bot]==2&&weapon==grenade&&velocity[0]==0.0&&(buttons&IN_ATTACK)!=0&&(buttons&IN_SPEED)==0,"primed throw owns aim/weapon/motion despite recovery and aim threat",failed);
        AiQaCheck(AiThrowWeaponSwitch(bot,gun)==Plugin_Handled&&AiThrowWeaponSwitch(bot,grenade)==Plugin_Continue,"native gun selection cannot holster an owned primed grenade",failed);
        aiThrowState[bot]=4;AiQaCheck(AiThrowWeaponSwitch(bot,gun)==Plugin_Continue,"actual release returns native weapon switching",failed);
        aiThrowState[bot]=1;AiQaCheck(AiThrowWeaponSwitch(bot,gun)==Plugin_Continue,"unprimed self-defense permits native gun switching",failed);
        aiThrowState[bot]=1;AiGrenadeCommand(bot,buttons,velocity,angles,weapon);AiQaCheck(aiThrowState[bot]==0&&weapon==gun,"unprimed throw switches to gun when directly aimed at",failed);
    }else AiQaCheck(false,"grenade inventory needed for throw arbitration",failed);
    for(int i=1;i<=MaxClients;i++)if(AiCombatBot(i))AiClientReset(i);
    PrintToServer("AI_QA_CONTROL_RESULT failed=%d",failed);
}
void AiQaPerception(int bot,int target){
    if(!AiIntelGun(target)){PrintToServer("AI_QA_PERCEPTION requires an armed security fixture");return;}
    float original[3],view[3],velocity[3],feet[3],body[3],eyes[3];GetClientAbsOrigin(target,original);GetClientEyeAngles(target,view);GetEntPropVector(target,Prop_Data,"m_vecAbsVelocity",velocity);GetClientAbsOrigin(bot,feet);GetClientEyePosition(bot,body);body[2]=feet[2]+(body[2]-feet[2])*0.86;
    int clear,blocked,failed;float oldBlind=aiBlindUntil[target];
    for(int radius=160;radius<=1120&&(!clear||!blocked);radius+=160)for(int n=0;n<16&&(!clear||!blocked);n++){
        float candidate[3],safe[3],direction[3],angles[3],seen[3],source[3];candidate=feet;candidate[0]+=Cosine(float(n)*FLOAT_PI/8.0)*float(radius);candidate[1]+=Sine(float(n)*FLOAT_PI/8.0)*float(radius);
        if(!SafePosition(candidate,target,safe))continue;TeleportEntity(target,safe,NULL_VECTOR,NULL_VECTOR);GetClientEyePosition(target,eyes);MakeVectorFromPoints(eyes,body,direction);GetVectorAngles(direction,angles);angles[0]=AiYawDelta(angles[0],0.0);angles[1]=AiYawDelta(angles[1],0.0);TeleportEntity(target,NULL_VECTOR,angles,NULL_VECTOR);
        Handle trace=TR_TraceRayFilterEx(eyes,body,MASK_SHOT,RayType_EndPoint,AiShotTrace,target);bool visible=TR_GetEntityIndex(trace)==bot;delete trace;
        bool acquired=AiAimedBy(bot,target,seen,source);
        if(visible&&acquired&&!clear){clear=1;AiQaCheck(true,"clear sight and gun aim acquire a threat",failed);angles[1]+=90.0;TeleportEntity(target,NULL_VECTOR,angles,NULL_VECTOR);AiQaCheck(!AiAimedBy(bot,target,seen,source),"looking away is not direct-aim detection",failed);angles[1]-=90.0;TeleportEntity(target,NULL_VECTOR,angles,NULL_VECTOR);aiBlindUntil[target]=GetGameTime()+1.0;AiQaCheck(!AiAimedBy(bot,target,seen,source),"blinded shooter does not generate direct-aim alarm",failed);aiBlindUntil[target]=oldBlind;}
        if(!visible&&!blocked){blocked=1;AiQaCheck(!acquired,"physical occlusion blocks direct-aim detection",failed);}
    }
    TeleportEntity(target,original,view,velocity);aiBlindUntil[target]=oldBlind;
    AiQaCheck(clear==1&&blocked==1,"map supplied both visible and occluded test positions",failed);PrintToServer("AI_QA_PERCEPTION_RESULT failed=%d visible=%d occluded=%d",failed,clear,blocked);
}
