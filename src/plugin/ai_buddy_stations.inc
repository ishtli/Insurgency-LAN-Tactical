// Short-lived world-space waiting positions at stairs and narrow passages.
// Candidate offsets are fixed; geometry selects one once, rather than making
// both followers chase a new formation point every player footstep.
bool buddyStationActive[MAXPLAYERS+1];
float buddyStationGoal[MAXPLAYERS+1][3],buddyStationEntry[MAXPLAYERS+1][3];
float buddyStationUntil[MAXPLAYERS+1],buddyStationAfter[MAXPLAYERS+1];
int buddyStationFront[MAXPLAYERS+1],buddyStationOwner[MAXPLAYERS+1];
void AiBuddyStationReset(int bot){buddyStationActive[bot]=false;buddyStationUntil[bot]=0.0;buddyStationAfter[bot]=0.0;buddyStationFront[bot]=0;buddyStationOwner[bot]=0;}
void AiBuddyStationRelease(int bot){if(buddyStationActive[bot])ReplayDecision(bot,"buddy_station_release");buddyStationActive[bot]=false;buddyStationAfter[bot]=GetGameTime()+1.0;}
bool AiBuddyStation(int bot,int owner,const float feet[3],const float leader[3],const float route[3],float goal[3]){
    float now=GetGameTime(),ownDistance=GetVectorDistance(feet,leader);
    if(buddyStationActive[bot]){
        int front=GetClientOfUserId(buddyStationFront[bot]);float pos[3];if(front>0&&IsClientInGame(front))GetClientAbsOrigin(front,pos);
        bool keep=front>0&&IsPlayerAlive(front)&&buddyRegrouping[front]&&buddyStationOwner[bot]==GetClientUserId(owner)&&now<buddyStationUntil[bot]&&ownDistance<650.0
            &&GetVectorDistance(pos,buddyStationEntry[bot])<300.0&&!AiBuddyStandingLane(bot,owner,feet,leader,now<buddyMovingUntil[owner])
            &&AiBuddyConnected(bot,feet,buddyStationGoal[bot])&&AiBuddyPositionFree(bot,owner,buddyStationGoal[bot],45.0);
        if(keep){goal=buddyStationGoal[bot];return true;}AiBuddyStationRelease(bot);
    }
    if(now<buddyStationAfter[bot]||ownDistance<150.0||ownDistance>650.0||AiBuddyCount(owner)<2)return false;
    float dx=route[0]-feet[0],dy=route[1]-feet[1],length=SquareRoot(dx*dx+dy*dy);if(length<50.0)return false;dx/=length;dy/=length;
    int front;float nearest=99999.0;
    for(int mate=1;mate<=MaxClients;mate++)if(mate!=bot&&AiBuddy(mate)&&!Human(mate)&&IsPlayerAlive(mate)){
        float motion[3];GetEntPropVector(mate,Prop_Data,"m_vecAbsVelocity",motion);
        // A settled guard is not a queue leader. Waiting behind it repeatedly
        // would send the rear bot back and forth forever at a doorway.
        if(!buddyRegrouping[mate]||(GetVectorLength(motion)<30.0&&now-buddyProgressAt[mate]>0.6))continue;
        float distance;int mateOwner=AiBuddyOwner(mate,distance);if(mateOwner!=owner)continue;
        float pos[3];GetClientAbsOrigin(mate,pos);float ox=pos[0]-feet[0],oy=pos[1]-feet[1],ahead=ox*dx+oy*dy,side=FloatAbs(ox*dy-oy*dx);
        // The forward bot has priority; an exact tie is broken by slot. A
        // player on a disconnected floor must never create a phantom queue.
        if(ahead<35.0||ahead>260.0||side>65.0||distance>ownDistance-30.0&&buddySlot[mate]>buddySlot[bot]||!AiBuddyConnected(bot,feet,pos))continue;
        if(ahead<nearest){front=mate;nearest=ahead;}
    }
    if(front==0)return false;
    float left[3],right[3],ground[3];left=feet;right=feet;left[0]-=dy*70.0;left[1]+=dx*70.0;right[0]+=dy*70.0;right[1]-=dx*70.0;
    bool stairs=FloatAbs(route[2]-feet[2])>24.0;
    bool narrow=!AiBuddyGroundedLine(bot,feet,left,ground)&&!AiBuddyGroundedLine(bot,feet,right,ground);
    if(!stairs&&!narrow)return false;
    // Two side-back choices, then a rear fallback. Never enlarge collision or
    // force a different floor; the candidate follows the supporting surface.
    bool found;float sideSign=AiBuddyRank(bot)%2==0?1.0:-1.0;
    for(int n=0;n<3&&!found;n++){
        float side=n==0?65.0*sideSign:n==1?-65.0*sideSign:0.0,back=n==2?145.0:100.0,candidate[3];candidate=feet;
        candidate[0]-=dx*back+dy*side;candidate[1]-=dy*back-dx*side;
        if(!AiBuddyGroundedLine(bot,feet,candidate,ground)||GetVectorDistance(ground,leader)<125.0||!AiBuddyPositionFree(bot,owner,ground,65.0))continue;
        goal=ground;found=true;
    }
    if(!found){if(AiBuddyStandingLane(bot,owner,feet,leader,now<buddyMovingUntil[owner]))return false;goal=feet;}
    buddyStationActive[bot]=true;buddyStationGoal[bot]=goal;buddyStationEntry[bot]=feet;buddyStationFront[bot]=GetClientUserId(front);buddyStationOwner[bot]=GetClientUserId(owner);buddyStationUntil[bot]=now+2.2;
    ReplayDecision(bot,"buddy_passage_wait");return true;
}
