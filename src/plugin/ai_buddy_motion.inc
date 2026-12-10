// Follow the leader's real, grounded route. No teleport, hidden enemy position,
// or unconstrained native objective advance is used to close a formation gap.
#define BUDDY_TRAIL 192
float buddyTrail[MAXPLAYERS+1][BUDDY_TRAIL][3],buddyTrailNext[MAXPLAYERS+1];
int buddyTrailSerial[MAXPLAYERS+1],buddyTrailEpoch[MAXPLAYERS+1];
int buddyRouteOwner[MAXPLAYERS+1],buddyRouteEpoch[MAXPLAYERS+1],buddyRouteCursor[MAXPLAYERS+1];
float buddyRouteNext[MAXPLAYERS+1],buddyRouteGoal[MAXPLAYERS+1][3],buddyMovingUntil[MAXPLAYERS+1];
bool buddyRouteValid[MAXPLAYERS+1],buddyRegrouping[MAXPLAYERS+1];
int buddyRoutePlans,buddyRouteBlocked,buddyMovingFire,buddyRearFrames;
#include "ai_buddy_corridor.inc"
#include "ai_buddy_native.inc"

bool AiBuddyLeader(int client){
    #if defined LOCAL_LAN_TESTING
    if(client>0&&client==buddyQaLeader&&IsClientInGame(client)&&IsPlayerAlive(client))return true;
    #endif
    return Human(client)&&IsPlayerAlive(client);
}
void AiBuddyRouteReset(int client){
    AiBuddyCorridorReset(client);
    buddyTrailSerial[client]=0;buddyTrailEpoch[client]++;buddyTrailNext[client]=0.0;buddyMovingUntil[client]=0.0;
    buddyRouteOwner[client]=0;buddyRouteEpoch[client]=0;buddyRouteCursor[client]=0;buddyRouteNext[client]=0.0;buddyRouteValid[client]=false;buddyRegrouping[client]=false;
}
void AiBuddyTrailRecord(int player,float speed){
    float now=GetGameTime();if(speed>35.0)buddyMovingUntil[player]=now+0.35;
    if(now<buddyTrailNext[player]||(GetEntityFlags(player)&FL_ONGROUND)==0||GetEntityMoveType(player)!=MOVETYPE_WALK)return;
    buddyTrailNext[player]=now+0.10;float feet[3];GetClientAbsOrigin(player,feet);int serial=buddyTrailSerial[player];
    if(serial>0){float distance=GetVectorDistance(feet,buddyTrail[player][serial%BUDDY_TRAIL]);
        if(distance>512.0){buddyTrailEpoch[player]++;buddyTrailSerial[player]=0;serial=0;}
        else if(distance<48.0&&FloatAbs(feet[2]-buddyTrail[player][serial%BUDDY_TRAIL][2])<12.0)return;
    }
    serial++;buddyTrailSerial[player]=serial;buddyTrail[player][serial%BUDDY_TRAIL]=feet;
}
bool AiBuddyPath(int bot,const float from[3],float goal[3]){
    float dx=goal[0]-from[0],dy=goal[1]-from[1],length=SquareRoot(dx*dx+dy*dy);
    if(length>1024.0)return false;int steps=RoundToCeil(length/16.0);if(steps<1)steps=1;
    float last[3],next[3];last=from;
    for(int n=1;n<=steps;n++){next=last;next[0]=from[0]+dx*float(n)/float(steps);next[1]=from[1]+dy*float(n)/float(steps);if(!AiSliceWalk(bot,last,next))return false;last=next;}
    if(FloatAbs(last[2]-goal[2])>28.0)return false;goal=last;return true;
}
void AiBuddyFormation(int bot,int owner,float target[3],float &gap,bool &lane){
    float feet[3],leader[3];GetClientAbsOrigin(bot,feet);GetClientAbsOrigin(owner,leader);
    float distance=GetVectorDistance(feet,leader);lane=AiBuddyBlocksOwner(bot,owner,distance);
    float fx=buddyHeading[owner][0],fy=buddyHeading[owner][1];
    if(fx*fx+fy*fy<0.5){float face[3];GetClientEyeAngles(owner,face);fx=Cosine(DegToRad(face[1]));fy=Sine(DegToRad(face[1]));}
    int rank=AiBuddyRank(bot);float side=rank==1?-145.0:rank==2?145.0:0.0,back=rank>=3?290.0:195.0;
    target=leader;target[0]-=fx*back+fy*side;target[1]-=fy*back-fx*side;
    if(distance<145.0){float dx=feet[0]-leader[0],dy=feet[1]-leader[1],away=SquareRoot(dx*dx+dy*dy);if(away<1.0){dx=-fx;dy=-fy;away=1.0;}target=feet;target[0]+=dx/away*145.0;target[1]+=dy/away*145.0;}
    // Floors matter: a guard directly below the formation has not arrived.
    gap=GetVectorDistance(feet,target);
}
bool AiBuddyRoute(int bot,int owner,const float feet[3],const float formation[3],float goal[3]){
    int serial=buddyTrailSerial[owner],oldest=serial-BUDDY_TRAIL+1;if(oldest<1)oldest=1;
    if(buddyRouteOwner[bot]!=GetClientUserId(owner)||buddyRouteEpoch[bot]!=buddyTrailEpoch[owner]){buddyRouteOwner[bot]=GetClientUserId(owner);buddyRouteEpoch[bot]=buddyTrailEpoch[owner];buddyRouteCursor[bot]=0;buddyRouteNext[bot]=0.0;buddyRouteValid[bot]=false;}
    float now=GetGameTime();
    if(now<buddyRouteNext[bot]&&buddyRouteValid[bot]&&AiCoverRange(feet,buddyRouteGoal[bot])>24.0){goal=buddyRouteGoal[bot];return true;}
    buddyRouteNext[bot]=now+0.35;buddyRouteValid[bot]=false;
    goal=formation;bool direct=AiBuddyCorridorPath(bot,owner,feet,goal);
    if(direct){buddyRouteCursor[bot]=0;buddyRouteGoal[bot]=goal;buddyRouteValid[bot]=true;return true;}
    int cursor=buddyRouteCursor[bot];
    if(cursor>=oldest&&cursor<=serial){
        if(AiCoverRange(feet,buddyTrail[owner][cursor%BUDDY_TRAIL])<120.0)cursor++;
        for(int n=cursor+4;n>=cursor;n--){if(n>serial||n<oldest)continue;if(AiBuddyLaneGoal(bot,owner,n,feet,goal)){buddyRouteCursor[bot]=n;buddyRouteGoal[bot]=goal;buddyRouteValid[bot]=true;return true;}}
    }
    // Reattach to the nearest reachable breadcrumb, preferring later points
    // only when similarly close; this avoids walking backwards along a loop.
    int chosen,attempts;
    for(int n=serial;n>=oldest;n--){float distance=GetVectorDistance(feet,buddyTrail[owner][n%BUDDY_TRAIL]);if(distance>500.0||distance<24.0)continue;
        bool clear=AiBuddyLaneGoal(bot,owner,n,feet,goal);attempts++;
        if(clear){chosen=n;buddyRouteGoal[bot]=goal;break;}if(attempts>=12)break;
    }
    if(chosen>0){buddyRouteCursor[bot]=chosen;buddyRouteValid[bot]=true;goal=buddyRouteGoal[bot];buddyRoutePlans++;return true;}
    buddyRouteBlocked++;return false;
}
bool AiBuddyFollow(int bot,int &buttons,float velocity[3],float angles[3],bool onlyLane=false){
    if(buddyNativeReady)return AiBuddyNativeFollow(bot,buttons,velocity,angles,onlyLane);
    float distance;int owner=AiBuddyOwner(bot,distance);if(owner==0)return false;
    if((GetEntityFlags(bot)&FL_ONGROUND)==0||GetEntityMoveType(bot)!=MOVETYPE_WALK)return false;
    float feet[3],formation[3],gap;bool lane;GetClientAbsOrigin(bot,feet);AiBuddyFormation(bot,owner,formation,gap,lane);
    if(onlyLane&&!lane)return false;bool moving=GetGameTime()<buddyMovingUntil[owner];
    bool regroup=AiBuddyRegroup(distance,gap,moving,lane)||GetGameTime()<buddyBackoffUntil[bot];if(regroup!=buddyRegrouping[bot])ReplayDecision(bot,regroup?"buddy_regroup":"buddy_hold");buddyRegrouping[bot]=regroup;
    if(!regroup){buddyProgressAt[bot]=0.0;return false;}
    // A stale/shared contact cannot pin a friend to an obsolete cover anchor.
    aiCoverState[bot]=0;aiMoveRecoverUntil[bot]=0.0;buttons&=~(IN_SPEED|IN_RUN|IN_JUMP|IN_DUCK);velocity[0]=0.0;velocity[1]=0.0;
    float goal[3];bool backing=AiBuddyBackoff(bot,owner,feet,goal);if(!backing&&!AiBuddyRoute(bot,owner,feet,formation,goal)){AiBuddyCoverFire(bot,buttons,velocity,angles,owner);return true;}
    float dx=goal[0]-feet[0],dy=goal[1]-feet[1],length=SquareRoot(dx*dx+dy*dy);if(length<5.0)return true;
    bool contact=GetGameTime()-aiLastSightAt[bot]<0.5||GetGameTime()<aiCoverPressure[bot];
    bool sprint=!backing&&!contact&&(distance>1200.0||(GetGameTime()<buddySprintUntil[owner]&&distance>260.0));float speed=backing?120.0:(sprint?270.0:(distance>600.0?200.0:170.0));
    float steerX,steerY;bool separate=!backing&&AiBuddySeparate(bot,owner,feet,dx,dy,steerX,steerY,speed);
    if(separate){float candidate[3];candidate=feet;candidate[0]+=steerX*speed*GetTickInterval()*2.0;candidate[1]+=steerY*speed*GetTickInterval()*2.0;
        if(AiBuddyWalkStep(bot,feet,candidate)){dx=steerX*length;dy=steerY*length;}
    }
    if(speed<200.0)sprint=false;
    float next[3];next=feet;float stride=speed*GetTickInterval()*2.0;if(stride>length)stride=length;next[0]+=dx/length*stride;next[1]+=dy/length*stride;
    if(!AiBuddyWalkStep(bot,feet,next)){
        bool found;for(int attempt=0;attempt<8;attempt++){float turn=DegToRad(float(attempt/2+1)*30.0*(attempt%2==0?1.0:-1.0));float sx=dx/length*Cosine(turn)-dy/length*Sine(turn),sy=dx/length*Sine(turn)+dy/length*Cosine(turn);next=feet;next[0]+=sx*stride;next[1]+=sy*stride;if(AiBuddyWalkStep(bot,feet,next)){dx=sx;dy=sy;length=1.0;found=true;break;}}
        if(!found){buddyRouteNext[bot]=0.0;AiBuddyCoverFire(bot,buttons,velocity,angles,owner);return true;}
    }
    if(sprint)buttons|=IN_SPEED;AiSliceWishLocal(angles[1],dx/length*speed,dy/length*speed,velocity[0],velocity[1]);
    AiBuddyCoverFire(bot,buttons,velocity,angles,owner);buddyFollowFrames++;if(lane)buddyLaneClears++;return true;
}
