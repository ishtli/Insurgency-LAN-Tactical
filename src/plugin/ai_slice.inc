#include "ai_slice_geometry.inc"
// No hostile-entity lookup: nearby wall silhouettes determine the peek arc.
// Native navigation resumes on completion, combat, crowding, unsafe ground,
// moving doors, ladder/jump/prone transitions, or lack of physical progress.
int aiSliceState[MAXPLAYERS+1],aiSliceStep[MAXPLAYERS+1],aiSliceCount[MAXPLAYERS+1];
float aiSlicePivot[MAXPLAYERS+1][3],aiSlicePoints[MAXPLAYERS+1][AI_SLICE_STEPS][3],aiSliceSign[MAXPLAYERS+1];
float aiSliceStarted[MAXPLAYERS+1],aiSliceHold[MAXPLAYERS+1],aiSliceProgressAt[MAXPLAYERS+1],aiSliceDistance[MAXPLAYERS+1];
float aiSliceProbeAt[MAXPLAYERS+1],aiSliceProbePos[MAXPLAYERS+1][3],aiSliceProbeHeading[MAXPLAYERS+1],aiSliceNext[MAXPLAYERS+1];
float aiSliceLastPivot[MAXPLAYERS+1][3],aiSliceLastUntil[MAXPLAYERS+1];
int aiSlicePlans,aiSliceCompleted,aiSliceAborted;
bool aiGeometryPlanning;
int aiWalkReject;
void AiSliceReset(int bot){aiSliceState[bot]=0;aiSliceNext[bot]=0.0;aiSliceProbeAt[bot]=0.0;aiSliceLastUntil[bot]=0.0;}
void AiSliceEnd(int bot,bool completed){
    if(aiSliceState[bot]>0){if(completed)aiSliceCompleted++;else aiSliceAborted++;aiSliceLastPivot[bot]=aiSlicePivot[bot];aiSliceLastUntil[bot]=GetGameTime()+8.0;}
    aiSliceState[bot]=0;aiSliceNext[bot]=GetGameTime()+(completed?2.0:0.8);
}
public bool AiSliceBodyTrace(int entity,int mask,any bot){if(entity>0&&entity<=MaxClients)return !aiGeometryPlanning&&entity!=bot&&IsClientInGame(entity)&&IsPlayerAlive(entity);return true;}
bool AiSliceWall(int bot,const float eyes[3],float yaw,float hit[3]){
    if(bot<1||bot>MaxClients)return false;
    float end[3];end=eyes;end[0]+=Cosine(DegToRad(yaw))*320.0;end[1]+=Sine(DegToRad(yaw))*320.0;
    Handle trace=TR_TraceRayFilterEx(eyes,end,MASK_SOLID,RayType_EndPoint,AiSoundTrace);bool wall=false;
    if(TR_DidHit(trace)&&!TR_StartSolid(trace)){float normal[3];TR_GetPlaneNormal(trace,normal);TR_GetEndPosition(hit,trace);wall=FloatAbs(normal[2])<0.25&&GetVectorDistance(eyes,hit)<220.0;}
    delete trace;return wall;
}
bool AiSliceWalk(int bot,const float from[3],float target[3]){
    aiWalkReject=1;
    float top[3],bottom[3],normal[3],floorPos[3];top=target;bottom=target;top[2]+=18.0;bottom[2]-=22.0;
    // A small footprint rather than a point detects ledges under either foot.
    float supportMins[3]={-10.0,-10.0,0.0},supportMaxs[3]={10.0,10.0,2.0};
    Handle floorTrace=TR_TraceHullFilterEx(top,bottom,supportMins,supportMaxs,MASK_PLAYERSOLID,AiSoundTrace);
    bool supported=TR_DidHit(floorTrace)&&!TR_StartSolid(floorTrace);if(supported){TR_GetPlaneNormal(floorTrace,normal);TR_GetEndPosition(floorPos,floorTrace);supported=normal[2]>=0.70&&FloatAbs(floorPos[2]-from[2])<=18.0;}delete floorTrace;if(!supported)return false;
    // Require support at all four footprint corners too; a hull alone can rest
    // on one sliver of a ledge while most of the player's body is over a drop.
    aiWalkReject=2;for(int x=-1;x<=1;x+=2)for(int y=-1;y<=1;y+=2){top=target;bottom=target;top[0]+=float(x)*10.0;top[1]+=float(y)*10.0;bottom[0]=top[0];bottom[1]=top[1];top[2]+=18.0;bottom[2]-=22.0;
        Handle foot=TR_TraceRayFilterEx(top,bottom,MASK_PLAYERSOLID,RayType_EndPoint,AiSoundTrace);bool ok=TR_DidHit(foot)&&!TR_StartSolid(foot);if(ok){TR_GetPlaneNormal(foot,normal);float pos[3];TR_GetEndPosition(pos,foot);ok=normal[2]>=0.70&&FloatAbs(pos[2]-floorPos[2])<=18.0;}delete foot;if(!ok)return false;
    }
    aiWalkReject=3;float legX=target[0]-from[0],legY=target[1]-from[1];int samples=RoundToCeil(SquareRoot(legX*legX+legY*legY)/8.0);
    for(int part=1;part<samples;part++){float fraction=float(part)/float(samples);top=from;top[0]+=legX*fraction;top[1]+=legY*fraction;bottom=top;top[2]+=18.0;bottom[2]-=22.0;
        Handle support=TR_TraceRayFilterEx(top,bottom,MASK_PLAYERSOLID,RayType_EndPoint,AiSoundTrace);bool ok=TR_DidHit(support)&&!TR_StartSolid(support);if(ok){TR_GetPlaneNormal(support,normal);float pos[3];TR_GetEndPosition(pos,support);ok=normal[2]>=0.70&&FloatAbs(pos[2]-from[2])<=18.0;}delete support;if(!ok)return false;
    }
    aiWalkReject=4;float start[3],end[3],mins[3],maxs[3];start=from;end=target;start[2]+=2.0;end[2]=floorPos[2]+2.0;GetClientMins(bot,mins);GetClientMaxs(bot,maxs);
    Handle body=TR_TraceHullFilterEx(start,end,mins,maxs,MASK_PLAYERSOLID,AiSliceBodyTrace,bot);bool clear=!TR_DidHit(body)&&!TR_StartSolid(body)&&!TR_AllSolid(body);delete body;
    // Match the engine's bounded step-up path at curbs/stairs. A direct hull
    // sweep into a 16-unit riser is not evidence that the route is impassable.
    if(!clear){
        float raisedStart[3],raisedEnd[3];raisedStart=start;raisedEnd=end;raisedStart[2]+=18.0;raisedEnd[2]=raisedStart[2];
        body=TR_TraceHullFilterEx(start,raisedStart,mins,maxs,MASK_PLAYERSOLID,AiSliceBodyTrace,bot);clear=!TR_DidHit(body)&&!TR_StartSolid(body)&&!TR_AllSolid(body);delete body;
        if(clear){body=TR_TraceHullFilterEx(raisedStart,raisedEnd,mins,maxs,MASK_PLAYERSOLID,AiSliceBodyTrace,bot);clear=!TR_DidHit(body)&&!TR_StartSolid(body)&&!TR_AllSolid(body);delete body;}
        if(clear){body=TR_TraceHullFilterEx(raisedEnd,end,mins,maxs,MASK_PLAYERSOLID,AiSliceBodyTrace,bot);clear=!TR_DidHit(body)&&!TR_StartSolid(body)&&!TR_AllSolid(body);delete body;}
    }
    if(clear){target[2]=floorPos[2];aiWalkReject=0;}return clear;
}
bool AiCornerCommand(int bot,float velocity[3],float angles[3],int buttons){
    float now=GetGameTime(),tier=AiTacticsTier(AiTacticalLevel(bot));
    bool usable=aiTce.BoolValue&&aiCorner.BoolValue&&(GetEntityFlags(bot)&FL_ONGROUND)!=0&&GetEntityMoveType(bot)==MOVETYPE_WALK&&!(buttons&(IN_ATTACK|IN_ATTACK2|IN_RELOAD|IN_JUMP))&&now>=aiCombatUntil[bot];
    if(!usable){if(aiSliceState[bot]>0)AiSliceEnd(bot,false);return false;}
    float feet[3],eyes[3];GetClientAbsOrigin(bot,feet);GetClientEyePosition(bot,eyes);if(eyes[2]-feet[2]<42.0){if(aiSliceState[bot]>0)AiSliceEnd(bot,false);return false;}
    float nativeX,nativeY;AiSliceWishWorld(angles[1],velocity[0],velocity[1],nativeX,nativeY);float nativeSpeed=SquareRoot(nativeX*nativeX+nativeY*nativeY);
    if(aiSliceState[bot]==0){
        if(now<aiSliceNext[bot]||nativeSpeed<60.0)return false;float heading=RadToDeg(ArcTangent2(nativeY,nativeX));
        float actual[3];GetClientEyeAngles(bot,actual);if(FloatAbs(AiSliceWrap(heading-actual[1]))>55.0)return false;
        // Replan after meaningful movement/route changes, or a door-state
        // refresh; this never delays hearing, native aiming or combat updates.
        if(now-aiSliceProbeAt[bot]<1.0&&GetVectorDistance(feet,aiSliceProbePos[bot])<24.0&&FloatAbs(AiSliceWrap(heading-aiSliceProbeHeading[bot]))<12.0)return false;
        aiSliceProbeAt[bot]=now;aiSliceProbePos[bot]=feet;aiSliceProbeHeading[bot]=heading;
        aiGeometryPlanning=true;int count=AiSlicePlan(bot,feet,eyes,heading,tier,aiSlicePivot[bot],aiSlicePoints[bot],aiSliceSign[bot]);aiGeometryPlanning=false;if(count==0)return false;
        if(now<aiSliceLastUntil[bot]&&GetVectorDistance(aiSlicePivot[bot],aiSliceLastPivot[bot])<100.0)return false;
        aiSliceCount[bot]=count;aiSliceStep[bot]=0;aiSliceState[bot]=1;aiSliceStarted[bot]=now;aiSliceHold[bot]=0.0;aiSliceProgressAt[bot]=now;aiSliceDistance[bot]=99999.0;aiSlicePlans++;
    }
    if(now-aiSliceStarted[bot]>6.0||(nativeSpeed>60.0&&FloatAbs(AiSliceWrap(RadToDeg(ArcTangent2(nativeY,nativeX))-aiSliceProbeHeading[bot]))>110.0)){AiSliceEnd(bot,false);return false;}
    int step=aiSliceStep[bot];float dx=aiSlicePoints[bot][step][0]-feet[0],dy=aiSlicePoints[bot][step][1]-feet[1];float distance=SquareRoot(dx*dx+dy*dy);
    if(distance+2.0<aiSliceDistance[bot]){aiSliceDistance[bot]=distance;aiSliceProgressAt[bot]=now;}
    if(aiSliceState[bot]==1&&now-aiSliceProgressAt[bot]>0.85){AiSliceEnd(bot,false);return false;}
    // Keep native aim. The motor keeps the small steps and observation pauses;
    // arbitrary wall-facing must not override a native target acquisition.
    if(aiSliceState[bot]==1&&distance<=5.0){aiSliceState[bot]=2;aiSliceHold[bot]=0.0;}
    velocity[0]=0.0;velocity[1]=0.0;
    if(aiSliceState[bot]==2){
        if(aiSliceHold[bot]==0.0)aiSliceHold[bot]=now;
        if(now-aiSliceHold[bot]>=0.30-0.15*tier){aiSliceStep[bot]++;if(aiSliceStep[bot]>=aiSliceCount[bot]){AiSliceEnd(bot,true);return true;}aiSliceState[bot]=1;aiSliceDistance[bot]=99999.0;aiSliceProgressAt[bot]=now;}
        aiCornerFrames++;return true;
    }
    float lookAhead=(72.0+28.0*tier)*GetTickInterval()*2.0;
    float horizon[3];horizon=aiSlicePoints[bot][step];if(distance>lookAhead){horizon[0]=feet[0]+dx*lookAhead/distance;horizon[1]=feet[1]+dy*lookAhead/distance;}
    if(!AiSliceWalk(bot,feet,horizon)){AiSliceEnd(bot,false);return true;}
    float speed=72.0+28.0*tier;if(speed>distance/GetTickInterval())speed=distance/GetTickInterval();
    if(distance>0.1)AiSliceWishLocal(angles[1],dx/distance*speed,dy/distance*speed,velocity[0],velocity[1]);aiCornerFrames++;return true;
}

