// Explicit information advantage requested for 4-10: confirmed sightings share
// a position snapshot; real gunshots reveal their origin to nearby listeners.
// No recipient follows an enemy handle. Fresh reports are the only position updates.
ConVar aiIntelOn,aiIntelMetres,aiShotMetres,aiIntelSeconds,aiPredictOn,aiPredictLimit,aiEliteAim;
float aiIntelPos[MAXPLAYERS+1][3],aiIntelBias[MAXPLAYERS+1][3],aiIntelUntil[MAXPLAYERS+1],aiIntelSince[MAXPLAYERS+1],aiIntelReportAt[MAXPLAYERS+1];
float aiIntelBurstUntil[MAXPLAYERS+1],aiIntelNextBurst[MAXPLAYERS+1],aiSpotSentAt[MAXPLAYERS+1];
// Subject IDs identify report continuity and telemetry; they are never resolved
// to an entity by the aiming or prediction controller.
int aiIntelSubject[MAXPLAYERS+1];
bool aiGunOwned[MAXPLAYERS+1];
float aiIntelSamplePos[MAXPLAYERS+1][3],aiIntelVelocity[MAXPLAYERS+1][3],aiIntelSampleAt[MAXPLAYERS+1];
bool aiIntelHasVelocity[MAXPLAYERS+1];
int aiPredictionFrames,aiEliteFrames,aiBrakeFrames;
#include "ai_prediction.inc"
float aiShotPos[MAXPLAYERS+1][3],aiAudioAt[MAXPLAYERS+1],aiAudioVolume[MAXPLAYERS+1];
int aiAudioLevel[MAXPLAYERS+1],aiShotSerial[MAXPLAYERS+1],aiShotSent[MAXPLAYERS+1];bool aiAudioSilent[MAXPLAYERS+1];
int aiIntelSightReports,aiIntelShotReports,aiIntelAimFrames,aiIntelFireFrames,aiIntelAudioFallbacks;
#include "ai_benchmark.inc"
void AiIntelInit(){
    aiIntelOn=CreateConVar("sm_tactical_ai_intel","1");aiIntelMetres=CreateConVar("sm_tactical_ai_intel_metres","30","Approximate sighting-share radius in map-scale metres",0,true,20.0,true,30.0);aiShotMetres=CreateConVar("sm_tactical_ai_shot_metres","150","Maximum approximate gunshot hearing range, reduced by sound level/suppression/occlusion",0,true,50.0,true,300.0);aiIntelSeconds=CreateConVar("sm_tactical_ai_intel_seconds","3","Snapshot memory, not continuous hidden tracking",0,true,1.0,true,6.0);
    HookEvent("weapon_fire",AiIntelWeaponFire);
    aiPredictOn=CreateConVar("sm_tactical_ai_prediction","1","Enhanced 4-10 graded report-only motion prediction");aiPredictLimit=CreateConVar("sm_tactical_ai_prediction_seconds","0.35","Maximum dead-reckoning time; displacement is independently capped",0,true,0.1,true,0.7);aiEliteAim=CreateConVar("sm_tactical_ai_elite_aim","1","Enhanced 4-10 graded fresh-contact fire control, partial recoil compensation and firing brake");
}
void AiIntelReset(int client){aiIntelUntil[client]=0.0;aiIntelSince[client]=0.0;aiIntelSubject[client]=0;aiIntelBurstUntil[client]=0.0;aiIntelNextBurst[client]=0.0;aiIntelHasVelocity[client]=false;aiIntelSampleAt[client]=0.0;for(int axis=0;axis<3;axis++)aiIntelVelocity[client][axis]=0.0;aiSpotSentAt[client]=-100.0;aiAudioAt[client]=-100.0;aiShotSerial[client]=0;aiShotSent[client]=0;AiBenchmarkReset(client);aiBenchNextAt[client]=0.0;aiBenchSubject[client]=0;}
bool AiIntelEnabled(){return aiOn.BoolValue&&aiTce.BoolValue&&aiIntelOn.BoolValue;}
bool AiIntelGun(int client){
    int held=GetEntPropEnt(client,Prop_Send,"m_hActiveWeapon");if(held<=MaxClients||!IsValidEntity(held))return false;char name[64];GetEntityClassname(held,name,sizeof(name));
    return StrContains(name,"grenade",false)==-1&&!StrEqual(name,"weapon_f1")&&!StrEqual(name,"weapon_m67")&&!StrEqual(name,"weapon_m84")&&!StrEqual(name,"weapon_m18")&&!StrEqual(name,"weapon_anm14")&&!StrEqual(name,"weapon_molotov")&&!StrEqual(name,"weapon_c4_ied")&&!StrEqual(name,"weapon_kabar")&&!StrEqual(name,"weapon_rpg7")&&!StrEqual(name,"weapon_healthkit")&&!StrEqual(name,"weapon_defib");
}
void AiIntelGive(int bot,const float pos[3],int subject){
    float now=GetGameTime();bool fresh=now>=aiIntelUntil[bot]||subject!=aiIntelSubject[bot];
    if(fresh){aiIntelSince[bot]=now;aiIntelBias[bot][0]=GetRandomFloat(-4.0,4.0);aiIntelBias[bot][1]=GetRandomFloat(-4.0,4.0);aiIntelBias[bot][2]=GetRandomFloat(-5.0,5.0);aiIntelHasVelocity[bot]=false;for(int axis=0;axis<3;axis++)aiIntelVelocity[bot][axis]=0.0;}
    float dt=now-aiIntelSampleAt[bot];
    if(!fresh&&dt>=0.04)aiIntelHasVelocity[bot]=AiVelocityEstimate(aiIntelSamplePos[bot],pos,dt,aiIntelVelocity[bot],aiIntelHasVelocity[bot]);
    if(fresh||dt>=0.04){aiIntelSamplePos[bot]=pos;aiIntelSampleAt[bot]=now;}
    float memory=AiMemoryDuration(aiIntelSeconds.FloatValue,AiTacticsTier(AiTacticalLevel(bot)),aiMemorySeconds.FloatValue);
    aiIntelPos[bot]=pos;aiIntelUntil[bot]=now+memory;aiIntelReportAt[bot]=now;aiIntelSubject[bot]=subject;AiRememberContact(bot,pos,memory);
    if(fresh)ReplayDecision(bot,"contact_acquired");
    #if defined LOCAL_LAN_TESTING
    AiQaTargetContact(bot);
    #endif
}
void AiIntelSpot(int observer,int target,const float position[3]){
    if(!AiIntelEnabled()||AiTacticalLevel(observer)<4||!AiOpponent(observer,target))return;int subject=GetClientUserId(target);AiIntelGive(observer,position,subject);
    aiIntelSightReports+=AiShareReport(observer,subject,position);
}
void AiIntelSound(int entity,const char[] sample,const char[] entry,float volume,int level){
    if(!AiIntelEnabled()||!aiHearing.BoolValue)return;int client=entity;
    if(!(Human(client)||AiCombatBot(client))&&entity>MaxClients&&IsValidEntity(entity)){if(HasEntProp(entity,Prop_Send,"m_hOwnerEntity"))client=GetEntPropEnt(entity,Prop_Send,"m_hOwnerEntity");else if(HasEntProp(entity,Prop_Data,"m_hOwnerEntity"))client=GetEntPropEnt(entity,Prop_Data,"m_hOwnerEntity");}
    if(!(Human(client)||AiCombatBot(client)))return;
    bool weapon=StrContains(sample,"weapons",false)>=0||StrContains(entry,"weapon",false)>=0;
    bool shot=StrContains(entry,"single",false)>=0||StrContains(entry,".fire",false)>=0||StrContains(sample,"_fire",false)>=0||StrContains(sample,"/fire_",false)>=0||StrContains(sample,"shoot",false)>=0;
    if(!weapon||!shot)return;bool silent=StrContains(sample,"silenc",false)>=0||StrContains(entry,"silenc",false)>=0||StrContains(sample,"suppress",false)>=0||StrContains(entry,"suppress",false)>=0;
    if(level<=50&&aiAudioLevel[client]>50&&GetGameTime()-aiAudioAt[client]<0.03){aiAudioSilent[client]=aiAudioSilent[client]||silent;return;}
    aiAudioAt[client]=GetGameTime();aiAudioSilent[client]=silent;
    aiAudioVolume[client]=volume;aiAudioLevel[client]=level;
}
public void AiIntelWeaponFire(Event event,const char[] name,bool dontBroadcast){
    #if defined LOCAL_LAN_TESTING
    int qaShooter=GetClientOfUserId(event.GetInt("userid"));if(qaShooter>0&&IsClientInGame(qaShooter)){AiQaTargetShot(qaShooter);AiQaFightShot(qaShooter);}
    #endif
    int client=GetClientOfUserId(event.GetInt("userid"));if(AiCombatBot(client)){if(AiIntelGun(client))aiGunFiredAt[client]=GetGameTime();AiTeamFire(client);if(AiEnemy(client))AiBenchmarkShot(client);}
    if((Unit(client)||AiEnemy(client))&&AiIntelGun(client))AiCoverShot(client);
    if(!AiIntelEnabled()||!aiHearing.BoolValue||!(Human(client)||AiCombatBot(client))||!AiIntelGun(client))return;
    float feet[3],eyes[3];GetClientAbsOrigin(client,feet);GetClientEyePosition(client,eyes);aiShotPos[client]=feet;aiShotPos[client][2]+=(eyes[2]-feet[2])*0.86;aiShotSerial[client]++;RequestFrame(AiIntelShotDeferred,GetClientUserId(client));
}
public void AiIntelShotDeferred(any userid){
    int client=GetClientOfUserId(userid);if(!(Human(client)||AiCombatBot(client))||!AiIntelEnabled()||aiShotSent[client]==aiShotSerial[client])return;aiShotSent[client]=aiShotSerial[client];
    bool audio=GetGameTime()-aiAudioAt[client]<0.12;float volume=audio?aiAudioVolume[client]:1.0;int level=audio?aiAudioLevel[client]:140;bool silent=audio&&aiAudioSilent[client];if(!audio)aiIntelAudioFallbacks++;
    float range=AiShotRadius(aiShotMetres.FloatValue,volume,level,silent,false);int firstEnemy,firstBuddy;
    for(int bot=1;bot<=MaxClients;bot++)if(AiCombatBot(bot)&&AiOpponent(bot,client)&&IsPlayerAlive(bot)&&AiTacticalLevel(bot)>=4){
        float eyes[3];GetClientEyePosition(bot,eyes);float distance=GetVectorDistance(eyes,aiShotPos[client]);if(distance>range)continue;
        Handle trace=TR_TraceRayFilterEx(eyes,aiShotPos[client],MASK_SOLID,RayType_EndPoint,AiSoundTrace);bool blocked=TR_DidHit(trace);delete trace;
        if(distance>AiShotRadius(aiShotMetres.FloatValue,volume,level,silent,blocked))continue;
        AiIntelGive(bot,aiShotPos[client],userid);AiNearHear(bot,aiShotPos[client],AiMemoryDuration(1.5,AiTacticsTier(AiTacticalLevel(bot)),aiMemorySeconds.FloatValue));aiIntelShotReports++;
        if(AiEnemy(bot)&&firstEnemy==0)firstEnemy=bot;if(AiBuddy(bot)&&firstBuddy==0)firstBuddy=bot;
    }
    if(firstEnemy>0&&AiTeamWide())AiShareReport(firstEnemy,userid,aiShotPos[client]);
    if(firstBuddy>0&&AiTeamWide())AiShareReport(firstBuddy,userid,aiShotPos[client]);
    if(AiEnemy(client))AiBuddyHumanGunshot(client,aiShotPos[client],volume,level,silent);
}
void AiIntelPoint(int bot,float point[3]){
    point=aiIntelPos[bot];float elite=AiBaseTier(AiLevel(bot));
    if(elite<=0.0||!aiPredictOn.BoolValue||!aiIntelHasVelocity[bot])return;
    AiPredictionPoint(aiIntelPos[bot],aiIntelVelocity[bot],GetGameTime()-aiIntelReportAt[bot],elite,aiPredictLimit.FloatValue,point);
    // Clip the prediction to the known map, not to a hidden actor. Stop just
    // short of an obstruction; do not infer a route through a wall.
    Handle trace=TR_TraceRayFilterEx(aiIntelPos[bot],point,MASK_SOLID,RayType_EndPoint,AiSoundTrace);if(TR_DidHit(trace)){float fraction=TR_GetFraction(trace)*0.90;for(int axis=0;axis<3;axis++)point[axis]=aiIntelPos[bot][axis]+(point[axis]-aiIntelPos[bot][axis])*fraction;}delete trace;aiPredictionFrames++;
}
float AiIntelElite(int bot){return aiEliteAim.BoolValue?AiBaseTier(AiLevel(bot)):0.0;}
bool AiEliteCommand(int bot,float velocity[3],float angles[3],int &buttons){
    if(AiLevel(bot)<4||!AiIntelEnabled()||!aiEliteAim.BoolValue||GetGameTime()>=aiIntelUntil[bot]||GetGameTime()-aiIntelReportAt[bot]>0.12+0.13*AiIntelElite(bot)||aiThrowState[bot]!=0||!AiIntelGun(bot))return false;
    float point[3],eyes[3],direction[3],aim[3];point=aiIntelPos[bot];GetClientEyePosition(bot,eyes);MakeVectorFromPoints(eyes,point,direction);GetVectorAngles(direction,aim);
    if(FloatAbs(AiYawDelta(aim[0],angles[0]))>30.0||FloatAbs(AiYawDelta(aim[1],angles[1]))>30.0)return false;
    buttons&=~IN_ATTACK;aiEliteFrames++;return AiIntelAim(bot,velocity,angles,buttons);
}
bool AiIntelAim(int bot,float velocity[3],float angles[3],int &buttons){
    if(AiLevel(bot)<4||!AiIntelEnabled()||GetGameTime()>=aiIntelUntil[bot]||aiThrowState[bot]!=0||!AiIntelGun(bot))return false;
    // The controller owns the trigger as well as aim. Native IN_ATTACK must
    // not leak through its reaction, reload, obstruction or burst-gap gates.
    aiGunOwned[bot]=true;buttons&=~IN_ATTACK;
    float eyes[3],point[3],direction[3],aim[3],wx,wy;float elite=AiIntelElite(bot);GetClientEyePosition(bot,eyes);AiIntelPoint(bot,point);MakeVectorFromPoints(eyes,point,direction);float metres=GetVectorLength(direction)/52.5;
    float seenSeconds=GetGameTime()-aiLastSightAt[bot]<0.15&&aiSightSubject[bot]==aiIntelSubject[bot]?GetGameTime()-aiSightSince[bot]:0.0;
    for(int i=0;i<2;i++)point[i]+=aiIntelBias[bot][i]*AiGunHorizontalError(metres,AiLevel(bot),seenSeconds);point[2]+=aiIntelBias[bot][2]*AiGunVerticalError(AiLevel(bot),seenSeconds);MakeVectorFromPoints(eyes,point,direction);metres=GetVectorLength(direction)/52.5;GetVectorAngles(direction,aim);float tier=AiBaseTier(AiLevel(bot));
    if(elite>0.0&&HasEntProp(bot,Prop_Send,"m_aimPunchAngle")){float punch[3];GetEntPropVector(bot,Prop_Send,"m_aimPunchAngle",punch);AiCompensatePunch(aim,punch,elite);}
    AiSliceWishWorld(angles[1],velocity[0],velocity[1],wx,wy);AiTurnTo(bot,angles,aim,AiEliteTurnRate(metres,tier,elite));AiSliceWishLocal(angles[1],wx,wy,velocity[0],velocity[1]);aiIntelAimFrames++;
    float tolerance=AiAimTolerance(metres,elite);if(FloatAbs(AiYawDelta(aim[1],angles[1]))>tolerance||FloatAbs(AiYawDelta(aim[0],angles[0]))>tolerance||GetGameTime()-aiIntelSince[bot]<AiGunReaction(metres,AiLevel(bot)))return true;
    int held=GetEntPropEnt(bot,Prop_Send,"m_hActiveWeapon");if(!HasEntProp(held,Prop_Send,"m_iClip1")||GetEntProp(held,Prop_Send,"m_iClip1")<=0)return true;
    if(HasEntProp(held,Prop_Send,"m_bInReload")&&GetEntProp(held,Prop_Send,"m_bInReload"))return true;
    if(GetEntPropFloat(held,Prop_Send,"m_flNextPrimaryAttack")>GetGameTime()||GetEntPropFloat(bot,Prop_Data,"m_flNextAttack")>GetGameTime())return true;
    Handle trace=TR_TraceRayFilterEx(eyes,point,MASK_SHOT,RayType_EndPoint,AiShotTrace,bot);int hit=TR_GetEntityIndex(trace);bool enemy=AiOpponent(bot,hit);bool blocked=!enemy&&TR_DidHit(trace)&&GetVectorDistance(eyes,point)*(1.0-TR_GetFraction(trace))>16.0;delete trace;
    if(hit>0&&hit<=MaxClients&&!enemy)return true;
    if(metres>50.0&&!AiBenchmarkRifle(bot))return true;
    if(blocked&&metres<=50.0)return true;
    if(blocked&&GetGameTime()-aiIntelReportAt[bot]>0.75)return true;
    float now=GetGameTime();if(now>=aiIntelBurstUntil[bot]){if(now<aiIntelNextBurst[bot])return true;aiIntelBurstUntil[bot]=now+AiEliteBurst(metres,elite);aiIntelNextBurst[bot]=aiIntelBurstUntil[bot]+AiGunBurstGap(metres,AiLevel(bot));}
    if(elite>0.0&&now-aiIntelReportAt[bot]<0.25){velocity[0]*=AiEliteBrake(elite);velocity[1]*=AiEliteBrake(elite);aiBrakeFrames++;}
    // Release periodically for semiautomatic rifles; native weapon cadence,
    // ammo, reload, recoil, ballistics, armor and damage remain authoritative.
    if(GetGameTickCount()%8!=0){buttons|=IN_ATTACK;aiIntelFireFrames++;}return true;
}
bool AiIntelTriggerOnNativeAim(int bot,int &buttons){
    // Called only when the native aim ray is already intersecting an opponent.
    // Keep that aim intact; do not drag it back to a stale shared position.
    if(AiLevel(bot)<4||!AiIntelEnabled()||GetGameTime()>=aiIntelUntil[bot]||!AiIntelGun(bot))return false;
    float eyes[3];GetClientEyePosition(bot,eyes);float metres=GetVectorDistance(eyes,aiIntelPos[bot])/52.5;
    if(GetGameTime()-aiIntelSince[bot]<AiGunReaction(metres,AiLevel(bot)))return false;
    int held=GetEntPropEnt(bot,Prop_Send,"m_hActiveWeapon");if(GetEntProp(held,Prop_Send,"m_iClip1")<=0||(HasEntProp(held,Prop_Send,"m_bInReload")&&GetEntProp(held,Prop_Send,"m_bInReload"))||GetEntPropFloat(held,Prop_Send,"m_flNextPrimaryAttack")>GetGameTime()||GetEntPropFloat(bot,Prop_Data,"m_flNextAttack")>GetGameTime())return false;
    buttons|=IN_ATTACK;aiIntelFireFrames++;return true;
}


