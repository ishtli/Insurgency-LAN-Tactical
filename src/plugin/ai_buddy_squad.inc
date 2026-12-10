#include "ai_buddy_policy.inc"
int AiBuddyCount(int owner=0){int count;for(int i=1;i<=MaxClients;i++)if(AiBuddy(i)&&!AiBuddyLeader(i)&&IsPlayerAlive(i)){float distance;if(owner==0||AiBuddyOwner(i,distance)==owner)count++;}return count;}
int AiBuddyRank(int bot){int rank=1;float distance;int owner=AiBuddyOwner(bot,distance);for(int i=1;i<=MaxClients;i++)if(AiBuddy(i)&&!AiBuddyLeader(i)&&IsPlayerAlive(i)&&buddySlot[i]<buddySlot[bot]&&AiBuddyOwner(i,distance)==owner)rank++;return rank;}
float AiBuddySector(int bot,int owner){
    float face[3];GetClientEyeAngles(owner,face);float heading=face[1];
    if(GetGameTime()<buddyMovingUntil[owner])heading=RadToDeg(ArcTangent2(buddyHeading[owner][1],buddyHeading[owner][0]));
    return heading+AiBuddySectorOffset(AiBuddyRank(bot),AiBuddyCount(owner),AiBuddyMode(bot)==2);
}
bool AiBuddyCanThrow(int bot){
    float distance;int owner=AiBuddyOwner(bot,distance);if(owner==0)return false;
    float target[3],gap;bool lane;AiBuddyFormation(bot,owner,target,gap,lane);bool moving=GetGameTime()<buddyMovingUntil[owner];
    bool regroup=AiBuddyRegroup(distance,gap,moving,lane);
    if(buddyNativeReady){
        // The nearby planner may deliberately hold a reachable stair/cover
        // position away from the ideal formation. Use that resolved station,
        // not the obsolete formation gap, when allowing a stationary throw.
        float feet[3],leader[3];GetClientAbsOrigin(bot,feet);GetClientAbsOrigin(owner,leader);
        regroup=!buddyLocal[bot]||buddyRegrouping[bot]||distance>380.0||GetVectorDistance(feet,buddyRouteGoal[bot])>35.0||GetVectorDistance(leader,buddyLocalOwnerPos[bot])>80.0||AiBuddyStandingLane(bot,owner,feet,leader,moving);
    }
    int count=AiBuddyCount(owner);return AiBuddyThrowAllowed(AiBuddyMode(bot)==1,moving,regroup,AiBuddyRank(bot)==count,count);
}
void AiBuddyCoverFire(int bot,int &buttons,float velocity[3],float angles[3],int owner){
    float wx,wy;AiSliceWishWorld(angles[1],velocity[0],velocity[1],wx,wy);float still[3];
    // A stale report must not cancel catch-up sprint. Fresh visual contact or
    // incoming fire immediately returns control to the gun-cover branch.
    if((buttons&IN_SPEED)&&GetGameTime()-aiLastSightAt[bot]>0.5&&GetGameTime()>=aiCoverPressure[bot]){
        buttons&=~IN_ATTACK;float travel[3];travel[1]=RadToDeg(ArcTangent2(wy,wx));AiTurnTo(bot,angles,travel,240.0);AiSliceWishLocal(angles[1],wx,wy,velocity[0],velocity[1]);return;
    }
    bool rear=AiBuddyCount(owner)>1&&AiBuddyRank(bot)==AiBuddyCount(owner),watchRear=false;
    if(rear&&GetGameTime()-aiLastSightAt[bot]>0.40&&GetGameTime()<aiIntelUntil[bot]){
        float eyes[3],direction[3],look[3];GetClientEyePosition(bot,eyes);MakeVectorFromPoints(eyes,aiIntelPos[bot],direction);GetVectorAngles(direction,look);
        watchRear=FloatAbs(AiYawDelta(look[1],AiBuddySector(bot,owner)))>105.0;
        // A fresh rear-side threat always overrides the watch assignment.
    }
    bool aimed=!watchRear&&AiIntelAim(bot,still,angles,buttons);
    if(aimed){buttons&=~(IN_SPEED|IN_RUN);if(buttons&IN_ATTACK)buddyMovingFire++;}
    else{buttons&=~IN_ATTACK;float watch[3];watch[0]=0.0;watch[1]=AiBuddySector(bot,owner);AiTurnTo(bot,angles,watch,160.0);if(AiBuddyRank(bot)==AiBuddyCount(owner))buddyRearFrames++;}
    AiSliceWishLocal(angles[1],wx,wy,velocity[0],velocity[1]);
}
bool AiBuddyCommand(int bot,int &buttons,float velocity[3],float angles[3],int &weapon){
    float distance;int owner=AiBuddyOwner(bot,distance);if(owner==0){buttons&=~(IN_ATTACK|IN_SPEED|IN_RUN);velocity[0]=0.0;velocity[1]=0.0;return true;}
    if(aiSliceState[bot]>0)AiSliceEnd(bot,false);AiSquadReset(bot);
    int gun=AiBestGun(bot),held=GetEntPropEnt(bot,Prop_Send,"m_hActiveWeapon");
    if(!AiIntelGun(bot)&&gun>MaxClients&&held!=gun){weapon=gun;buttons&=~(IN_ATTACK|IN_ATTACK2);}
    if(AiBuddyFollow(bot,buttons,velocity,angles))return true;
    buddyRegrouping[bot]=false;
    // Only actual recent pressure gets a stationary safety pause. Movement of
    // the leader has already won over old cover and unstick state above.
    if(GetGameTime()>=buddyMovingUntil[owner]&&AiCoverCommand(bot,buttons,velocity,angles,weapon))return true;
    if(AiBuddyCanThrow(bot)){if(AiTeamSupportCommand(bot,buttons,velocity,angles,weapon))return true;if(AiGrenadeCommand(bot,buttons,velocity,angles,weapon))return true;}
    velocity[0]=0.0;velocity[1]=0.0;buttons&=~(IN_SPEED|IN_RUN|IN_JUMP);AiBuddyCoverFire(bot,buttons,velocity,angles,owner);return true;
}
