// Reuse the engine locomotion requests used by approach/pursuit and its mesh. The
// destination is a friendly formation position, never a combat target/handle.
Handle buddyNextBotCall,buddyLocomotionCall,buddyApproachCall,buddyWakeCall,buddyClearCall;
bool buddyNativeReady,buddyNativeQueued[MAXPLAYERS+1],buddyNativeActive[MAXPLAYERS+1];
float buddyNativeNext[MAXPLAYERS+1],buddyNativeSent[MAXPLAYERS+1],buddyNativeGoal[MAXPLAYERS+1][3];
float buddyNativeIssuedGoal[MAXPLAYERS+1][3];
int buddyNativeOrders,buddyNativeFailures;

void AiBuddyNativeInit(){
    GameData data=new GameData("insurgency.games");if(data==null)return;
    StartPrepSDKCall(SDKCall_Player);
    bool found=PrepSDKCall_SetFromConf(data,SDKConf_Signature,"Tactical_MyNextBotPointer");
    PrepSDKCall_SetReturnInfo(SDKType_PlainOldData,SDKPass_Plain);
    buddyNextBotCall=EndPrepSDKCall();
    if(!found||buddyNextBotCall==null){delete buddyNextBotCall;delete data;LogError("AI_BUDDY_NATIVE unavailable: MyNextBotPointer; custom route fallback active");return;}
    StartPrepSDKCall(SDKCall_Raw);found=PrepSDKCall_SetFromConf(data,SDKConf_Signature,"Tactical_GetLocomotion");
    PrepSDKCall_SetReturnInfo(SDKType_PlainOldData,SDKPass_Plain);buddyLocomotionCall=EndPrepSDKCall();
    if(!found||buddyLocomotionCall==null){delete buddyLocomotionCall;delete buddyNextBotCall;delete data;LogError("AI_BUDDY_NATIVE unavailable: GetLocomotion; custom route fallback active");return;}
    StartPrepSDKCall(SDKCall_Raw);
    found=PrepSDKCall_SetFromConf(data,SDKConf_Signature,"Tactical_AddMovementRequest");
    // Vector is passed by value (three floats) on the verified 32-bit ABI.
    for(int axis=0;axis<3;axis++)PrepSDKCall_AddParameter(SDKType_Float,SDKPass_Plain);
    PrepSDKCall_AddParameter(SDKType_PlainOldData,SDKPass_Plain);
    PrepSDKCall_AddParameter(SDKType_PlainOldData,SDKPass_Plain);
    PrepSDKCall_AddParameter(SDKType_Float,SDKPass_Plain);
    buddyApproachCall=EndPrepSDKCall();bool movementFound=found;
    StartPrepSDKCall(SDKCall_Player);found=PrepSDKCall_SetFromConf(data,SDKConf_Signature,"Tactical_ResetIdleStatus");buddyWakeCall=EndPrepSDKCall();bool wakeFound=found;
    StartPrepSDKCall(SDKCall_Raw);found=PrepSDKCall_SetFromConf(data,SDKConf_Signature,"Tactical_ClearMovementRequests");PrepSDKCall_AddParameter(SDKType_PlainOldData,SDKPass_Plain);buddyClearCall=EndPrepSDKCall();delete data;
    buddyNativeReady=movementFound&&buddyApproachCall!=null&&wakeFound&&buddyWakeCall!=null&&found&&buddyClearCall!=null;
    if(!buddyNativeReady){delete buddyClearCall;delete buddyWakeCall;delete buddyApproachCall;delete buddyLocomotionCall;delete buddyNextBotCall;LogError("AI_BUDDY_NATIVE unavailable: movement/wake signatures; custom route fallback active");}
    else LogMessage("AI_BUDDY_NATIVE ready: positional approach, engine navmesh, no enemy reassignment");
}
void AiBuddyNativeReset(int bot){buddyNativeQueued[bot]=false;buddyNativeActive[bot]=false;buddyNativeNext[bot]=0.0;buddyNativeSent[bot]=0.0;}
void AiBuddyNativeOrder(int bot,const float goal[3]){
    buddyNativeGoal[bot]=goal;buddyRouteGoal[bot]=goal;
    if(!buddyNativeQueued[bot]){buddyNativeQueued[bot]=true;RequestFrame(AiBuddyNativeIssue,GetClientUserId(bot));}
}
public void AiBuddyNativeIssue(any userid){
    int bot=GetClientOfUserId(userid);if(bot==0)return;
    bool pending=buddyNativeQueued[bot];buddyNativeQueued[bot]=false;
    if(!pending||!buddyNativeReady||!AiBuddy(bot)||!IsPlayerAlive(bot))return;
    Address nextbot=view_as<Address>(SDKCall(buddyNextBotCall,bot));
    if(nextbot==Address_Null){buddyNativeFailures++;ReplayDecision(bot,"buddy_native_unavailable");return;}
    Address locomotion=view_as<Address>(SDKCall(buddyLocomotionCall,nextbot));if(locomotion==Address_Null){buddyNativeFailures++;return;}
    // Type 6 / priority 8 / five-second lifetime match native approach. Replace
    // an outdated goal immediately, while renewing a stable path in place.
    // Cancel lower-priority autonomous objective pursuit while regrouping;
    // otherwise an already active priority-3 path can pull the guard away.
    bool changed=buddyNativeSent[bot]==0.0||GetVectorDistance(buddyNativeIssuedGoal[bot],buddyNativeGoal[bot])>48.0;
    SDKCall(buddyClearCall,locomotion,changed?8:7);
    SDKCall(buddyApproachCall,locomotion,buddyNativeGoal[bot][0],buddyNativeGoal[bot][1],buddyNativeGoal[bot][2],6,8,5.0);
    SDKCall(buddyWakeCall,bot);
    buddyNativeIssuedGoal[bot]=buddyNativeGoal[bot];
    buddyNativeSent[bot]=GetGameTime();buddyNativeOrders++;ReplayDecision(bot,"buddy_native_order");
}
void AiBuddyNativeGoal(int bot,int owner,const float formation[3],float goal[3]){
    // A formation offset can fall inside a wall or off a balcony. Prefer a
    // supported endpoint; the native mesh computes the route to it. If there
    // is no valid offset, following the leader's actual feet is still valid.
    float feet[3],leader[3];GetClientAbsOrigin(bot,feet);GetClientAbsOrigin(owner,leader);
    if(GetVectorDistance(feet,leader)>380.0||FloatAbs(feet[2]-leader[2])>64.0){goal=leader;return;}
    goal=formation;float top[3],bottom[3],normal[3];top=goal;bottom=goal;top[2]+=18.0;bottom[2]-=72.0;
    Handle ground=TR_TraceRayFilterEx(top,bottom,MASK_PLAYERSOLID,RayType_EndPoint,AiSoundTrace);
    bool valid=TR_DidHit(ground)&&!TR_StartSolid(ground);
    if(valid){TR_GetEndPosition(goal,ground);TR_GetPlaneNormal(ground,normal);valid=normal[2]>=0.7;}delete ground;
    if(valid){float at[3],mins[3],maxs[3];at=goal;at[2]+=2.0;GetClientMins(bot,mins);GetClientMaxs(bot,maxs);
        aiGeometryPlanning=true;Handle body=TR_TraceHullFilterEx(at,at,mins,maxs,MASK_PLAYERSOLID,AiSliceBodyTrace,bot);aiGeometryPlanning=false;
        valid=!TR_StartSolid(body)&&!TR_AllSolid(body);delete body;
    }
    if(!valid)GetClientAbsOrigin(owner,goal);
}
bool AiBuddyNativeFollow(int bot,int &buttons,float velocity[3],float angles[3],bool onlyLane){
    float distance;int owner=AiBuddyOwner(bot,distance);if(owner==0)return false;
    float now=GetGameTime(),feet[3],formation[3],gap;bool lane;
    GetClientAbsOrigin(bot,feet);AiBuddyFormation(bot,owner,formation,gap,lane);
    if(onlyLane&&!lane)return false;
    bool moving=now<buddyMovingUntil[owner];
    bool regroup=AiBuddyRegroup(distance,gap,moving,lane);
    if(regroup!=buddyRegrouping[bot])ReplayDecision(bot,regroup?"buddy_regroup":"buddy_hold");buddyRegrouping[bot]=regroup;
    if(!regroup){
        if(buddyNativeActive[bot]){AiBuddyNativeOrder(bot,feet);buddyNativeActive[bot]=false;}
        return false;
    }
    aiCoverState[bot]=0;aiMoveRecoverUntil[bot]=0.0;buddyRouteValid[bot]=false;buddyRouteCursor[bot]=0;
    // A bounded retreat uses already validated nearby ground; normal pursuit
    // remains the engine's route through the navigation mesh.
    float retreat[3];bool backing=AiBuddyBackoff(bot,owner,feet,retreat,2.5);
    if(now>=buddyNativeNext[bot]){
        buddyNativeNext[bot]=now+0.4;float goal[3];AiBuddyNativeGoal(bot,owner,formation,goal);
        if(backing)goal=retreat;
        if(buddyNativeActive[bot]&&GetVectorDistance(goal,buddyNativeGoal[bot])<48.0)goal=buddyNativeGoal[bot];
        AiBuddyNativeOrder(bot,goal);buddyNativeActive[bot]=true;
    }
    // Keep the movement direction selected by native path following. Do not
    // gate it on the old four-footprint, straight-line breadcrumb validator.
    float wx,wy;AiSliceWishWorld(angles[1],velocity[0],velocity[1],wx,wy);
    float speed=SquareRoot(wx*wx+wy*wy);
    if(backing){float dx=retreat[0]-feet[0],dy=retreat[1]-feet[1],length=SquareRoot(dx*dx+dy*dy);if(length>1.0){wx=dx/length*110.0;wy=dy/length*110.0;speed=110.0;}}
    bool contact=now-aiLastSightAt[bot]<0.5||now<aiCoverPressure[bot];
    bool sprint=!backing&&!contact&&(distance>1200.0||(now<buddySprintUntil[owner]&&distance>260.0));
    buttons&=~(IN_SPEED|IN_RUN);
    if(speed>1.0){
        float cap=sprint?270.0:(distance>600.0?200.0:170.0),sx,sy;
        if(sprint){wx*=cap/speed;wy*=cap/speed;speed=cap;buttons|=IN_SPEED;}
        else if(speed>cap){wx*=cap/speed;wy*=cap/speed;speed=cap;}
        if(AiBuddySeparate(bot,owner,feet,wx,wy,sx,sy,speed)){
            float candidate[3];candidate=feet;candidate[0]+=sx*speed*GetTickInterval()*2.0;candidate[1]+=sy*speed*GetTickInterval()*2.0;
            // A rejected comfort steer must not cancel a valid native route.
            if(AiBuddyWalkStep(bot,feet,candidate)){wx=sx*speed;wy=sy*speed;}
        }
        AiSliceWishLocal(angles[1],wx,wy,velocity[0],velocity[1]);
    }
    AiBuddyCoverFire(bot,buttons,velocity,angles,owner);buddyFollowFrames++;if(lane)buddyLaneClears++;return true;
}
