// Human observations become short-lived team reports. A report stores only a
// position snapshot; aiming never reads a hidden target's current position.
float buddySightNext[MAXPLAYERS+1],buddySprintUntil[MAXPLAYERS+1],buddyHeading[MAXPLAYERS+1][2];
float buddyKnownPos[MAXPLAYERS+1][3],buddyKnownAt[MAXPLAYERS+1],buddyKnownUntil[MAXPLAYERS+1],buddyWarnAt[MAXPLAYERS+1];
int buddyKnownUserid[MAXPLAYERS+1],buddyKnownKind[MAXPLAYERS+1];
int buddyOwnerUser[MAXPLAYERS+1];
int buddySightReports,buddySoundReports,buddyFollowFrames,buddyLaneClears,buddyWarnings;

// The engine has a global bot supply cvar, but each player's inventory has
// writable token counters. Correct the friendly inventory after native
// auto-buy so insurgents keep their configured enhanced supply.
void AiBuddyQueueSupply(int bot){if(AiBuddy(bot)){CreateTimer(0.2,AiBuddySupplyLater,GetClientUserId(bot),TIMER_FLAG_NO_MAPCHANGE);CreateTimer(1.0,AiBuddySupplyLater,GetClientUserId(bot),TIMER_FLAG_NO_MAPCHANGE);}}
public Action AiBuddySupplyLater(Handle timer,any userid){
    int bot=GetClientOfUserId(userid);if(!AiBuddy(bot)||!IsPlayerAlive(bot))return Plugin_Stop;
    if(!HasEntProp(bot,Prop_Send,"m_nAvailableTokens")||!HasEntProp(bot,Prop_Send,"m_nRecievedTokens")){LogError("AI_BUDDY_SUPPLY missing inventory token properties bot=%d",bot);return Plugin_Stop;}
    int received=GetEntProp(bot,Prop_Send,"m_nRecievedTokens"),available=GetEntProp(bot,Prop_Send,"m_nAvailableTokens"),desired=aiPlayerSupply.IntValue;
    if(received<0||available<0||available>received){LogError("AI_BUDDY_SUPPLY invalid inventory bot=%d received=%d available=%d",bot,received,available);return Plugin_Stop;}
    int spentTokens=received-available,newAvailable=desired-spentTokens;if(newAvailable<0)newAvailable=0;
    if(spentTokens>desired&&received!=desired)LogError("AI_BUDDY_SUPPLY loadout exceeds configured budget bot=%d spent=%d budget=%d; regenerate the local theater",bot,spentTokens,desired);
    if(received!=desired||available!=newAvailable){SetEntProp(bot,Prop_Send,"m_nRecievedTokens",desired);SetEntProp(bot,Prop_Send,"m_nAvailableTokens",newAvailable);LogMessage("AI_BUDDY_SUPPLY bot=%d received=%d available=%d spent=%d",bot,desired,newAvailable,spentTokens);}
    return Plugin_Stop;
}

void AiBuddyReset(int client){
    AiBuddyNativeReset(client);
    AiBuddyRouteReset(client);buddyWarningRef[client]=INVALID_ENT_REFERENCE;buddyWarningDelivered[client]=false;
    buddySightNext[client]=0.0;buddySprintUntil[client]=0.0;buddyWarnAt[client]=-100.0;
    buddyKnownUserid[client]=0;buddyKnownUntil[client]=0.0;buddyKnownKind[client]=0;buddyOwnerUser[client]=0;
    buddyHeading[client][0]=0.0;buddyHeading[client][1]=0.0;
}
int AiBuddyOwner(int bot,float &distance){
    int owner;distance=999999.0;float feet[3];GetClientAbsOrigin(bot,feet);
    for(int player=1;player<=MaxClients;player++)if(AiBuddyLeader(player)){
        float pos[3];GetClientAbsOrigin(player,pos);float current=GetVectorDistance(feet,pos);
        if(current<distance){distance=current;owner=player;}
    }
    int previous=GetClientOfUserId(buddyOwnerUser[bot]);
    if(previous>0&&AiBuddyLeader(previous)){float pos[3];GetClientAbsOrigin(previous,pos);float oldDistance=GetVectorDistance(feet,pos);if(oldDistance<=distance*1.35+150.0){owner=previous;distance=oldDistance;}}
    if(owner>0)buddyOwnerUser[bot]=GetClientUserId(owner);return owner;
}
int AiBuddyMode(int bot){
    if(!AiBuddy(bot))return 0;float distance;int owner=AiBuddyOwner(bot,distance);
    if(owner==0)return 0;if(distance>1200.0)return 3;
    int held=GetEntPropEnt(owner,Prop_Send,"m_hActiveWeapon");
    return held>MaxClients&&IsValidEntity(held)&&(held==GetPlayerWeaponSlot(owner,0)||held==GetPlayerWeaponSlot(owner,1))?1:2;
}
void AiBuddyRemember(int enemy,const float position[3],float duration,int kind){
    if(!AiEnemy(enemy)||!IsPlayerAlive(enemy)||!AiIntelEnabled()||!aiCommunication.BoolValue)return;
    float now=GetGameTime();
    if(kind<buddyKnownKind[enemy]&&now-buddyKnownAt[enemy]<0.35&&now<buddyKnownUntil[enemy])return;
    buddyKnownPos[enemy]=position;buddyKnownAt[enemy]=now;buddyKnownUntil[enemy]=now+duration;
    buddyKnownUserid[enemy]=GetClientUserId(enemy);buddyKnownKind[enemy]=kind;
}
void AiBuddyDeliver(){
    if(!AiIntelEnabled()||!aiCommunication.BoolValue)return;float now=GetGameTime();
    for(int bot=1;bot<=MaxClients;bot++)if(AiBuddy(bot)&&IsPlayerAlive(bot)){
        float feet[3];GetClientAbsOrigin(bot,feet);int chosen;float score=999999.0;
        float ownerDistance;int owner=AiBuddyOwner(bot,ownerDistance);float sector=owner>0?AiBuddySector(bot,owner):0.0;
        for(int enemy=1;enemy<=MaxClients;enemy++)if(now<buddyKnownUntil[enemy]&&AiEnemy(enemy)&&IsPlayerAlive(enemy)&&GetClientUserId(enemy)==buddyKnownUserid[enemy]){
            float candidate=GetVectorDistance(feet,buddyKnownPos[enemy])+(now-buddyKnownAt[enemy])*100.0-(buddyKnownKind[enemy]==2?80.0:0.0);
            float direction[3],look[3];MakeVectorFromPoints(feet,buddyKnownPos[enemy],direction);GetVectorAngles(direction,look);if(owner>0)candidate+=FloatAbs(AiYawDelta(look[1],sector))*4.0;
            if(candidate<score){score=candidate;chosen=enemy;}
        }
        if(chosen==0)continue;
        if(now-aiLastSightAt[bot]<0.30&&aiSightSubject[bot]!=buddyKnownUserid[chosen])continue;
        if(aiIntelUntil[bot]>now&&aiIntelSubject[bot]!=buddyKnownUserid[chosen]&&aiIntelReportAt[bot]>buddyKnownAt[chosen]+0.05)continue;
        if(aiIntelSubject[bot]==buddyKnownUserid[chosen]&&aiIntelReportAt[bot]>=buddyKnownAt[chosen])continue;
        AiIntelGive(bot,buddyKnownPos[chosen],buddyKnownUserid[chosen]);
        if(buddyKnownKind[chosen]==2)AiCoverReport(bot,buddyKnownPos[chosen],false);
        else AiNearHear(bot,buddyKnownPos[chosen],buddyKnownUntil[chosen]-now);
    }
}
void AiBuddyHumanCommand(int player,int buttons,const float wish[3],const float angles[3]){
    if(!AiBuddyLeader(player))return;
    float wx,wy;AiSliceWishWorld(angles[1],wish[0],wish[1],wx,wy);float speed=SquareRoot(wx*wx+wy*wy);AiBuddyTrailRecord(player,speed);
    if(speed>60.0){buddyHeading[player][0]=wx/speed;buddyHeading[player][1]=wy/speed;}
    else if(SquareRoot(buddyHeading[player][0]*buddyHeading[player][0]+buddyHeading[player][1]*buddyHeading[player][1])<0.5){buddyHeading[player][0]=Cosine(DegToRad(angles[1]));buddyHeading[player][1]=Sine(DegToRad(angles[1]));}
    if((buttons&IN_SPEED)&&speed>100.0)buddySprintUntil[player]=GetGameTime()+0.25;
    if(!AiIntelEnabled()||!aiVision.BoolValue||!aiCommunication.BoolValue||GetGameTime()<buddySightNext[player])return;
    buddySightNext[player]=GetGameTime()+0.12;
    float eyes[3],facing[3];GetClientEyePosition(player,eyes);GetAngleVectors(angles,facing,NULL_VECTOR,NULL_VECTOR);
    float fov=90.0;if(HasEntProp(player,Prop_Send,"m_iFOV")){int actual=GetEntProp(player,Prop_Send,"m_iFOV");if(actual>=40&&actual<=150)fov=float(actual);}
    float cone=Cosine(DegToRad(fov*0.5));int seen;
    for(int enemy=1;enemy<=MaxClients;enemy++)if(AiEnemy(enemy)&&IsPlayerAlive(enemy)){
        float body[3],eye[3],direction[3];GetClientAbsOrigin(enemy,body);GetClientEyePosition(enemy,eye);
        body[2]+=(eye[2]-body[2])*0.86;MakeVectorFromPoints(eyes,body,direction);float distance=GetVectorLength(direction);
        if(distance<1.0||distance>8192.0||AiVisionBlocked(player,eyes,eye))continue;
        NormalizeVector(direction,direction);if(GetVectorDotProduct(facing,direction)<cone)continue;
        Handle trace=TR_TraceRayFilterEx(eyes,body,MASK_SHOT,RayType_EndPoint,AiShotTrace,player);bool visible=TR_GetEntityIndex(trace)==enemy;delete trace;
        if(!visible){trace=TR_TraceRayFilterEx(eyes,eye,MASK_SHOT,RayType_EndPoint,AiShotTrace,player);visible=TR_GetEntityIndex(trace)==enemy;delete trace;if(visible)body=eye;}
        if(visible){AiBuddyRemember(enemy,body,aiIntelSeconds.FloatValue,2);buddySightReports++;seen++;}
    }
    if(seen>0)AiBuddyDeliver();
}
void AiBuddyHumanFootstep(int enemy,const float soundPos[3],const float exact[3],float volume){
    if(!AiEnemy(enemy)||!AiIntelEnabled()||!aiHearing.BoolValue)return;
    int heard;float range=AiFootstepRange(900.0,1.0,aiFootstepMetres.FloatValue,volume);
    for(int player=1;player<=MaxClients;player++)if(Human(player)&&IsPlayerAlive(player)){
        float eyes[3];GetClientEyePosition(player,eyes);float distance=GetVectorDistance(eyes,soundPos);if(distance>range)continue;
        Handle trace=TR_TraceRayFilterEx(eyes,soundPos,MASK_SOLID,RayType_EndPoint,AiSoundTrace);bool blocked=TR_DidHit(trace);delete trace;
        if(blocked&&distance>range*AiSoundOcclusion(1.0))continue;
        float report[3];report=soundPos;
        if(AiExactHearing(distance))report=exact;
        else{float error=blocked?90.0:25.0;report[0]+=GetRandomFloat(-error,error);report[1]+=GetRandomFloat(-error,error);}
        AiBuddyRemember(enemy,report,1.5,1);buddySoundReports++;heard++;
    }
    if(heard>0)AiBuddyDeliver();
}
void AiBuddyHumanGunshot(int enemy,const float source[3],float volume,int level,bool silenced){
    if(!AiEnemy(enemy)||!AiIntelEnabled()||!aiHearing.BoolValue)return;int heard;
    for(int player=1;player<=MaxClients;player++)if(Human(player)&&IsPlayerAlive(player)){
        float eyes[3];GetClientEyePosition(player,eyes);float distance=GetVectorDistance(eyes,source);
        if(distance>2200.0||distance>AiShotRadius(aiShotMetres.FloatValue,volume,level,silenced,false))continue;
        Handle trace=TR_TraceRayFilterEx(eyes,source,MASK_SOLID,RayType_EndPoint,AiSoundTrace);bool blocked=TR_DidHit(trace);delete trace;
        if(distance>AiShotRadius(aiShotMetres.FloatValue,volume,level,silenced,blocked))continue;
        float report[3];report=source;if(blocked){report[0]+=GetRandomFloat(-75.0,75.0);report[1]+=GetRandomFloat(-75.0,75.0);}
        AiBuddyRemember(enemy,report,2.0,1);buddySoundReports++;heard++;
    }
    if(heard>0)AiBuddyDeliver();
}
bool AiBuddyBlocksOwner(int bot,int owner,float distance){
    if(distance>330.0)return false;float feet[3],player[3];GetClientAbsOrigin(bot,feet);GetClientAbsOrigin(owner,player);
    float ahead=(feet[0]-player[0])*buddyHeading[owner][0]+(feet[1]-player[1])*buddyHeading[owner][1];
    float side=FloatAbs((feet[0]-player[0])*buddyHeading[owner][1]-(feet[1]-player[1])*buddyHeading[owner][0]);
    return distance<145.0||(ahead>25.0&&side<110.0);
}

#if defined LOCAL_LAN_TESTING
int buddyQaLeader;
#endif
#include "ai_buddy_motion.inc"
#include "ai_buddy_squad.inc"
#include "ai_buddy_warning.inc"
