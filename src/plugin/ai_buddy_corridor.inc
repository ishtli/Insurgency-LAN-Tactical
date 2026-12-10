// A trail defines a traversable corridor, not a list of footsteps to copy.
// Local side lanes and safe shortcuts are allowed; recovery uses ordinary
// movement back to a recent safe anchor, never a teleport or enemy lookup.
#define BUDDY_SAFE_ANCHORS 8
float buddySafeAnchor[MAXPLAYERS+1][BUDDY_SAFE_ANCHORS][3];
int buddySafeCount[MAXPLAYERS+1],buddyRouteVariant[MAXPLAYERS+1];
float buddyProgressAt[MAXPLAYERS+1],buddyProgressPos[MAXPLAYERS+1][3];
float buddyBackoffUntil[MAXPLAYERS+1],buddyBackoffAfter[MAXPLAYERS+1],buddyBackoffGoal[MAXPLAYERS+1][3];
int buddyBackoffs,buddyDetours,buddyYields,buddySeparationFrames;

bool AiBuddyWalkStep(int bot,const float feet[3],float goal[3]){
    // Validate static geometry first. A body trace that starts inside another
    // friendly hull otherwise rejects every escape direction forever.
    aiGeometryPlanning=true;bool clear=AiBuddyGroundStep(bot,feet,goal);aiGeometryPlanning=false;if(!clear)return false;
    for(int other=1;other<=MaxClients;other++)if(other!=bot&&IsClientInGame(other)&&IsPlayerAlive(other)){
        float pos[3];GetClientAbsOrigin(other,pos);if(FloatAbs(pos[2]-feet[2])>72.0)continue;
        // Only the approximate native body width is a hard limit. Comfort
        // spacing is steering below, and can compress in a narrow passage.
        float before=AiCoverRange(feet,pos),after=AiCoverRange(goal,pos),spacing=32.0;
        if(before<spacing){if(after<=before+0.15)return false;}
        else if(after<spacing)return false;
    }
    return true;
}
bool AiBuddySeparate(int bot,int owner,const float feet[3],float dx,float dy,float &sx,float &sy,float &speed){
    float length=SquareRoot(dx*dx+dy*dy);if(length<1.0)return false;sx=dx/length;sy=dy/length;
    float sideX=-sy,sideY=sx,steer;bool adjusted;float leader[3];GetClientAbsOrigin(owner,leader);float ownDistance=AiCoverRange(feet,leader);
    for(int other=1;other<=MaxClients;other++)if(other!=bot&&IsClientInGame(other)&&IsPlayerAlive(other)&&GetClientTeam(other)==GetClientTeam(bot)){
        float pos[3],motion[3];GetClientAbsOrigin(other,pos);if(FloatAbs(pos[2]-feet[2])>72.0)continue;GetEntPropVector(other,Prop_Data,"m_vecAbsVelocity",motion);
        float comfort=Human(other)?150.0:110.0,range=AiCoverRange(feet,pos);if(range>comfort+90.0)continue;
        pos[0]+=motion[0]*0.25;pos[1]+=motion[1]*0.25;float ox=pos[0]-feet[0],oy=pos[1]-feet[1];float predicted=SquareRoot(ox*ox+oy*oy);
        if(predicted<1.0)predicted=1.0;float ahead=(ox*sx+oy*sy)/predicted;if(predicted>=comfort||ahead< -0.30)continue;
        float lateral=ox*sideX+oy*sideY;float sign=FloatAbs(lateral)>5.0?(lateral>0.0?-1.0:1.0):(AiBuddyRank(bot)%2==0?1.0:-1.0);
        steer+=sign*(1.0-predicted/comfort)*(Human(other)?1.6:1.2);adjusted=true;
        bool yieldTo=Human(other)||AiBuddy(other)&&(AiCoverRange(pos,leader)<ownDistance-45.0||(FloatAbs(AiCoverRange(pos,leader)-ownDistance)<=45.0&&buddySlot[other]<buddySlot[bot]));
        if(yieldTo&&ahead>0.65&&range<95.0&&speed>85.0){speed=85.0;buddyYields++;}
    }
    if(!adjusted)return false;sx+=sideX*steer;sy+=sideY*steer;length=SquareRoot(sx*sx+sy*sy);sx/=length;sy/=length;buddySeparationFrames++;return true;
}

void AiBuddyCorridorReset(int bot){
    buddySafeCount[bot]=0;buddyRouteVariant[bot]=0;buddyProgressAt[bot]=0.0;
    buddyBackoffUntil[bot]=0.0;buddyBackoffAfter[bot]=0.0;
}
float AiBuddyCorridorDistance(int owner,const float point[3]){
    float leader[3];GetClientAbsOrigin(owner,leader);float best=GetVectorDistance(point,leader);
    int serial=buddyTrailSerial[owner],oldest=serial-63;if(oldest<1)oldest=1;
    for(int n=serial;n>=oldest;n--){
        float a[3],b[3],closest[3];a=buddyTrail[owner][n%BUDDY_TRAIL];b=n==serial?leader:buddyTrail[owner][(n+1)%BUDDY_TRAIL];
        float dx=b[0]-a[0],dy=b[1]-a[1],length=dx*dx+dy*dy;
        float part=length>1.0?((point[0]-a[0])*dx+(point[1]-a[1])*dy)/length:0.0;
        if(part<0.0)part=0.0;if(part>1.0)part=1.0;
        for(int axis=0;axis<3;axis++)closest[axis]=a[axis]+(b[axis]-a[axis])*part;
        float distance=GetVectorDistance(point,closest);if(distance<best)best=distance;
    }
    return best;
}
bool AiBuddyCorridorPath(int bot,int owner,const float feet[3],float goal[3]){
    float distance=GetVectorDistance(feet,goal),initial=AiBuddyCorridorDistance(owner,feet);
    int parts=RoundToCeil(distance/64.0);if(parts<1)parts=1;
    for(int n=1;n<=parts;n++){
        float sample[3];for(int axis=0;axis<3;axis++)sample[axis]=feet[axis]+(goal[axis]-feet[axis])*float(n)/float(parts);
        // A separated bot may rejoin the corridor, but not wander farther away.
        float allowance=initial>260.0?initial+16.0:260.0;
        if(AiBuddyCorridorDistance(owner,sample)>allowance)return false;
    }
    aiGeometryPlanning=true;bool clear=AiBuddyPath(bot,feet,goal);aiGeometryPlanning=false;return clear;
}
bool AiBuddyLaneGoal(int bot,int owner,int serial,const float feet[3],float goal[3]){
    float anchor[3],direction[3];anchor=buddyTrail[owner][serial%BUDDY_TRAIL];
    if(serial<buddyTrailSerial[owner]){float next[3];next=buddyTrail[owner][(serial+1)%BUDDY_TRAIL];MakeVectorFromPoints(anchor,next,direction);}
    else{direction[0]=buddyHeading[owner][0];direction[1]=buddyHeading[owner][1];}
    float length=SquareRoot(direction[0]*direction[0]+direction[1]*direction[1]);if(length<0.1){direction[0]=1.0;direction[1]=0.0;length=1.0;}
    float side=(AiBuddyRank(bot)%2==0?1.0:-1.0)*(buddyRouteVariant[bot]%2==0?1.0:-1.0);
    for(int attempt=0;attempt<5;attempt++){
        float offset=attempt==0?72.0:attempt==1?-72.0:attempt==2?128.0:attempt==3?-128.0:0.0;
        goal=anchor;goal[0]-=direction[1]/length*offset*side;goal[1]+=direction[0]/length*offset*side;
        if(AiCoverRange(feet,goal)<20.0)continue;
        if(AiBuddyCorridorPath(bot,owner,feet,goal)){if(offset!=0.0)buddyDetours++;return true;}
    }
    return false;
}
bool AiBuddyBackoff(int bot,int owner,const float feet[3],float goal[3],float minimumStall=1.15){
    float now=GetGameTime();
    if(buddyBackoffUntil[bot]>0.0){
        if(now<buddyBackoffUntil[bot]&&AiCoverRange(feet,buddyBackoffGoal[bot])>24.0){goal=buddyBackoffGoal[bot];return true;}
        buddyBackoffUntil[bot]=0.0;buddyRouteCursor[bot]=0;buddyRouteNext[bot]=0.0;buddyRouteValid[bot]=false;
        buddyProgressAt[bot]=now;buddyProgressPos[bot]=feet;ReplayDecision(bot,"buddy_backoff_end");
    }
    if(buddyProgressAt[bot]==0.0||GetVectorDistance(feet,buddyProgressPos[bot])>=24.0){
        buddyProgressAt[bot]=now;buddyProgressPos[bot]=feet;
        int count=buddySafeCount[bot];if(count==0||GetVectorDistance(feet,buddySafeAnchor[bot][(count-1)%BUDDY_SAFE_ANCHORS])>=64.0){buddySafeAnchor[bot][count%BUDDY_SAFE_ANCHORS]=feet;buddySafeCount[bot]++;}
        return false;
    }
    if(now-buddyProgressAt[bot]<minimumStall||!AiBuddyShouldBackoff(now-buddyProgressAt[bot],now>=buddyBackoffAfter[bot]))return false;
    buddyBackoffAfter[bot]=now+2.5;buddyRouteVariant[bot]++;buddyRouteNext[bot]=0.0;buddyRouteValid[bot]=false;
    bool found;int count=buddySafeCount[bot],oldest=count-BUDDY_SAFE_ANCHORS;if(oldest<0)oldest=0;
    for(int n=count-1;n>=oldest;n--){goal=buddySafeAnchor[bot][n%BUDDY_SAFE_ANCHORS];float distance=GetVectorDistance(feet,goal);if(distance<55.0||distance>220.0)continue;if(AiBuddyCorridorPath(bot,owner,feet,goal)){found=true;break;}}
    if(!found){
        float heading=RadToDeg(ArcTangent2(buddyHeading[owner][1],buddyHeading[owner][0]));
        for(int n=0;n<4;n++){
            float yaw=DegToRad(heading+(n==0?90.0:n==1?-90.0:n==2?150.0:-150.0)*(buddyRouteVariant[bot]%2==0?1.0:-1.0));
            goal=feet;goal[0]+=Cosine(yaw)*100.0;goal[1]+=Sine(yaw)*100.0;
            if(AiBuddyCorridorPath(bot,owner,feet,goal)){found=true;break;}
        }
    }
    if(found){buddyBackoffGoal[bot]=goal;buddyBackoffUntil[bot]=now+1.25;buddyBackoffs++;ReplayDecision(bot,"buddy_backoff_start");return true;}
    ReplayDecision(bot,"buddy_route_wait");return false;
}
