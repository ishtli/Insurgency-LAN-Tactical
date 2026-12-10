// Native navigation handles disconnected rooms and floors. A nearby squad
// position must also have a walkable connection, not just a floor under it.
bool buddyLocal[MAXPLAYERS+1],buddyTrailLink[MAXPLAYERS+1];
int buddyTrailPassed[MAXPLAYERS+1];
float buddyLocalOwnerPos[MAXPLAYERS+1][3],buddyLocalPlanAt[MAXPLAYERS+1];

bool AiBuddyGroundStep(int bot,const float from[3],float destination[3]){
    // Find the highest support beneath the actual hull. A center-only probe
    // drops the predicted feet too early while the rear still rests on the
    // previous stair; requiring all four corners also rejects stair edges.
    float top[3],bottom[3],ground[3],normal[3],footMin[3],footMax[3],mins[3],maxs[3];
    GetClientMins(bot,mins);GetClientMaxs(bot,maxs);footMin=mins;footMax=maxs;footMin[2]=0.0;footMax[2]=2.0;
    top=destination;bottom=destination;top[2]=from[2]+18.0;bottom[2]=from[2]-22.0;
    Handle trace=TR_TraceHullFilterEx(top,bottom,footMin,footMax,MASK_PLAYERSOLID,AiSoundTrace);
    bool valid=TR_DidHit(trace)&&!TR_StartSolid(trace);
    if(valid){TR_GetEndPosition(ground,trace);TR_GetPlaneNormal(trace,normal);valid=normal[2]>=0.7&&FloatAbs(ground[2]-from[2])<=18.0;}delete trace;if(!valid)return false;
    float start[3],end[3];start=from;end=destination;start[2]+=2.0;end[2]=ground[2]+2.0;
    trace=TR_TraceHullFilterEx(start,end,mins,maxs,MASK_PLAYERSOLID,AiSliceBodyTrace,bot);valid=!TR_DidHit(trace)&&!TR_StartSolid(trace)&&!TR_AllSolid(trace);delete trace;
    if(!valid){
        float up[3],across[3];up=start;up[2]+=18.0;across=end;across[2]=up[2];
        trace=TR_TraceHullFilterEx(start,up,mins,maxs,MASK_PLAYERSOLID,AiSliceBodyTrace,bot);valid=!TR_DidHit(trace)&&!TR_StartSolid(trace)&&!TR_AllSolid(trace);delete trace;
        if(valid){trace=TR_TraceHullFilterEx(up,across,mins,maxs,MASK_PLAYERSOLID,AiSliceBodyTrace,bot);valid=!TR_DidHit(trace)&&!TR_StartSolid(trace)&&!TR_AllSolid(trace);delete trace;}
        if(valid){trace=TR_TraceHullFilterEx(across,end,mins,maxs,MASK_PLAYERSOLID,AiSliceBodyTrace,bot);valid=!TR_StartSolid(trace)&&!TR_AllSolid(trace)&&TR_GetFraction(trace)>0.90;delete trace;}
    }
    if(valid)destination[2]=ground[2];return valid;
}
bool AiBuddyGroundedLine(int bot,const float from[3],const float destination[3],float at[3]){
    float length=AiCoverRange(from,destination);if(length>600.0)return false;
    int steps=RoundToCeil(length/12.0);if(steps<1)steps=1;at=from;
    for(int n=1;n<=steps;n++){
        float next[3];next=at;next[0]=from[0]+(destination[0]-from[0])*float(n)/float(steps);next[1]=from[1]+(destination[1]-from[1])*float(n)/float(steps);
        aiGeometryPlanning=true;bool valid=AiBuddyGroundStep(bot,at,next);aiGeometryPlanning=false;if(!valid)return false;at=next;
    }
    return true;
}
bool AiBuddyConnected(int bot,const float from[3],const float destination[3]){
    float at[3];
    // This compares the traced endpoint with a real destination, not the
    // leader's elevation with the follower's. Stairs may change height freely.
    return AiBuddyGroundedLine(bot,from,destination,at)&&FloatAbs(at[2]-destination[2])<=28.0;
}
bool AiBuddyNearConnected(int bot,int owner,const float feet[3],const float leader[3]){
    if(AiBuddyConnected(bot,feet,leader))return true;
    // A useful nearby position may be around a doorway or stair turn. Admit
    // one bend only when both grounded legs really connect, never from XY
    // proximity across a wall/floor. Bound work and total walking distance.
    int serial=buddyTrailSerial[owner],oldest=serial-23;if(oldest<1)oldest=1;
    for(int n=serial;n>=oldest;n-=3){
        float pivot[3];pivot=buddyTrail[owner][n%BUDDY_TRAIL];
        if(GetVectorDistance(feet,pivot)+GetVectorDistance(pivot,leader)>480.0)continue;
        if(AiBuddyConnected(bot,feet,pivot)&&AiBuddyConnected(bot,pivot,leader))return true;
    }
    return false;
}
bool AiBuddyTrailGoal(int bot,int owner,const float feet[3],float goal[3]){
    // The leader has actually traversed these points. Choose the furthest
    // reachable one, allowing safe shortcuts without cutting across walls or
    // choosing a different floor merely because its nav area is nearer.
    int serial=buddyTrailSerial[owner],oldest=serial-BUDDY_TRAIL+1;if(oldest<1)oldest=1;
    if(buddyRouteOwner[bot]!=GetClientUserId(owner)||buddyRouteEpoch[bot]!=buddyTrailEpoch[owner]){
        buddyRouteOwner[bot]=GetClientUserId(owner);buddyRouteEpoch[bot]=buddyTrailEpoch[owner];buddyRouteCursor[bot]=0;
        buddyTrailPassed[bot]=0;
    }
    int cursor=buddyRouteCursor[bot];if(cursor>oldest)oldest=cursor;
    if(buddyTrailPassed[bot]>=oldest)oldest=buddyTrailPassed[bot]+1;
    int candidates[12],count;float scores[12];
    for(int n=serial;n>=oldest;n--){
        float point[3];point=buddyTrail[owner][n%BUDDY_TRAIL];float distance=GetVectorDistance(feet,point);
        if(distance<18.0||distance>550.0)continue;
        // Recent lower-floor points can be close in XY but unreachable. Give
        // the nearby entrance to the real staircase a chance as well.
        float score=distance+FloatAbs(point[2]-feet[2])*1.5;int at=count;
        if(at>11)at=11;if(count==12&&score>=scores[11])continue;
        while(at>0&&score<scores[at-1]){if(at<12){scores[at]=scores[at-1];candidates[at]=candidates[at-1];}at--;}
        scores[at]=score;candidates[at]=n;if(count<12)count++;
    }
    int best;
    for(int n=0;n<count;n++)if(candidates[n]>best){float point[3];point=buddyTrail[owner][candidates[n]%BUDDY_TRAIL];if(AiBuddyConnected(bot,feet,point)){goal=point;best=candidates[n];}}
    if(best>0){buddyRouteCursor[bot]=best;return true;}return false;
}
bool AiBuddyStandingLane(int bot,int owner,const float feet[3],const float leader[3],bool moving){
    float distance=GetVectorDistance(feet,leader);
    if(distance<90.0)return true;
    // Standing near a friend is not itself a request to keep shuffling. When
    // the player moves, their projected walking lane retains priority.
    return moving&&AiBuddyBlocksOwner(bot,owner,distance);
}
bool AiBuddyPositionFree(int bot,int owner,const float goal[3],float spacing=85.0){
    for(int other=1;other<=MaxClients;other++)if(other!=bot&&other!=owner&&IsClientInGame(other)&&IsPlayerAlive(other)&&GetClientTeam(other)==GetClientTeam(bot)){
        float pos[3];GetClientAbsOrigin(other,pos);
        if(FloatAbs(pos[2]-goal[2])<50.0&&AiCoverRange(pos,goal)<spacing)return false;
        if(AiBuddy(other)&&buddyLocal[other]&&buddyRegrouping[other]&&FloatAbs(buddyRouteGoal[other][2]-goal[2])<50.0&&AiCoverRange(buddyRouteGoal[other],goal)<spacing)return false;
    }
    return true;
}
bool AiBuddyLocalGoal(int bot,int owner,const float feet[3],const float leader[3],const float formation[3],bool moving,float goal[3]){
    float distance=GetVectorDistance(feet,leader);
    if(distance>440.0||!AiBuddyNearConnected(bot,owner,feet,leader))return false;
    bool lane=AiBuddyStandingLane(bot,owner,feet,leader,moving);
    // A reachable stair or landing is also a valid firing position. Formation
    // slots need neither equal elevation nor an exact copy of leader footsteps.
    if(!moving&&distance>=135.0&&distance<=330.0&&!lane&&AiBuddyPositionFree(bot,owner,feet,60.0)){goal=feet;return true;}
    if(buddyLocal[bot]&&GetVectorDistance(leader,buddyLocalOwnerPos[bot])<80.0){
        goal=buddyRouteGoal[bot];float range=GetVectorDistance(goal,leader);
        float ahead=(goal[0]-leader[0])*buddyHeading[owner][0]+(goal[1]-leader[1])*buddyHeading[owner][1];
        if((!moving||ahead<=50.0)&&range>=135.0&&range<=350.0&&AiBuddyPositionFree(bot,owner,goal)&&AiBuddyConnected(bot,feet,goal)&&AiBuddyConnected(bot,leader,goal))return true;
    }
    float base=RadToDeg(ArcTangent2(formation[1]-leader[1],formation[0]-leader[0]));
    bool found;float best=999999.0;
    for(int ring=0;ring<2;ring++)for(int n=0;n<8;n++){
        float turn=float((n+1)/2)*45.0*(n%2==0?-1.0:1.0),yaw=DegToRad(base+turn),candidate[3];
        candidate=leader;float radius=ring==0?210.0:150.0;candidate[0]+=Cosine(yaw)*radius;candidate[1]+=Sine(yaw)*radius;
        float grounded[3];if(!AiBuddyGroundedLine(bot,leader,candidate,grounded))continue;candidate=grounded;
        float score=GetVectorDistance(candidate,formation)+GetVectorDistance(candidate,feet)*0.30;
        if(found&&score>=best)continue;
        if(!AiBuddyPositionFree(bot,owner,candidate)||!AiBuddyConnected(bot,feet,candidate))continue;
        if(moving){float ahead=(candidate[0]-leader[0])*buddyHeading[owner][0]+(candidate[1]-leader[1])*buddyHeading[owner][1];if(ahead>50.0)continue;}
        goal=candidate;best=score;found=true;
    }
    if(found)return true;
    // A cramped landing may have no perfect slot. Hold clear of the body
    // instead of repeatedly asking the navmesh to walk through the leader.
    if(!lane&&distance>=90.0){goal=feet;return true;}
    float dx=feet[0]-leader[0],dy=feet[1]-leader[1],length=SquareRoot(dx*dx+dy*dy);
    if(length<1.0){dx=-buddyHeading[owner][0];dy=-buddyHeading[owner][1];length=1.0;}
    goal=feet;goal[0]+=dx/length*70.0;goal[1]+=dy/length*70.0;
    float grounded[3];if(AiBuddyGroundedLine(bot,feet,goal,grounded))goal=grounded;else goal=feet;
    return true;
}
