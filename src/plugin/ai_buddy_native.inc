// Reuse the engine locomotion requests used by approach/pursuit and its mesh. The
// destination is the leader's position; nearby formation is handled locally.
// Neither path assigns a friendly player as a combat target/handle.
Handle buddyNextBotCall,buddyLocomotionCall,buddyApproachCall,buddyWakeCall,buddyClearCall;
bool buddyNativeReady,buddyNativeQueued[MAXPLAYERS+1],buddyNativeActive[MAXPLAYERS+1];
float buddyNativeNext[MAXPLAYERS+1],buddyNativeSent[MAXPLAYERS+1],buddyNativeGoal[MAXPLAYERS+1][3];
float buddyNativeIssuedGoal[MAXPLAYERS+1][3];
float buddyNativeChangedAt[MAXPLAYERS+1];
int buddyNativeOrders,buddyNativeFailures;
#include "ai_buddy_position.inc"
#include "ai_buddy_stations.inc"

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
void AiBuddyNativeReset(int bot){buddyNativeQueued[bot]=false;buddyNativeActive[bot]=false;buddyNativeNext[bot]=0.0;buddyNativeSent[bot]=0.0;buddyNativeChangedAt[bot]=0.0;buddyLocal[bot]=false;buddyTrailLink[bot]=false;buddyLocalPlanAt[bot]=0.0;buddyTrailPassed[bot]=0;AiBuddyStationReset(bot);}
void AiBuddyNativeOrder(int bot,const float goal[3]){
    buddyNativeGoal[bot]=goal;buddyRouteGoal[bot]=goal;
    if(!buddyNativeQueued[bot]){buddyNativeQueued[bot]=true;RequestFrame(AiBuddyNativeIssue,GetClientUserId(bot));}
}
void AiBuddyNativeStop(int bot){
    // Stopping the engine request must not replace a pending trail waypoint
    // with current feet: that would falsely mark the waypoint as reached.
    buddyNativeActive[bot]=false;
    if(!buddyNativeQueued[bot]){buddyNativeQueued[bot]=true;RequestFrame(AiBuddyNativeIssue,GetClientUserId(bot));}
}
public void AiBuddyNativeIssue(any userid){
    int bot=GetClientOfUserId(userid);if(bot==0)return;
    bool pending=buddyNativeQueued[bot];buddyNativeQueued[bot]=false;
    if(!pending||!buddyNativeReady||!AiBuddy(bot)||!IsPlayerAlive(bot))return;
    Address nextbot=view_as<Address>(SDKCall(buddyNextBotCall,bot));
    if(nextbot==Address_Null){buddyNativeFailures++;ReplayDecision(bot,"buddy_native_unavailable");return;}
    Address locomotion=view_as<Address>(SDKCall(buddyLocomotionCall,nextbot));if(locomotion==Address_Null){buddyNativeFailures++;return;}
    if(!buddyNativeActive[bot]){SDKCall(buddyClearCall,locomotion,8);buddyNativeSent[bot]=0.0;ReplayDecision(bot,"buddy_native_stop");return;}
    // Type 6 / priority 8 / five-second lifetime match native approach. Replace
    // an outdated goal immediately, while renewing a stable path in place.
    // Cancel lower-priority autonomous objective pursuit while regrouping;
    // otherwise an already active priority-3 path can pull the guard away.
    bool changed=buddyNativeSent[bot]==0.0||GetVectorDistance(buddyNativeIssuedGoal[bot],buddyNativeGoal[bot])>48.0;
    if(changed)buddyNativeChangedAt[bot]=GetGameTime();
    SDKCall(buddyClearCall,locomotion,changed?8:7);
    SDKCall(buddyApproachCall,locomotion,buddyNativeGoal[bot][0],buddyNativeGoal[bot][1],buddyNativeGoal[bot][2],6,8,5.0);
    SDKCall(buddyWakeCall,bot);
    buddyNativeIssuedGoal[bot]=buddyNativeGoal[bot];
    buddyNativeSent[bot]=GetGameTime();buddyNativeOrders++;ReplayDecision(bot,"buddy_native_order");
}
void AiBuddyNativeGoal(int owner,float goal[3]){
    // Disconnected rooms/floors target the leader, never an arbitrary offset
    // across a wall. Airborne leaders retain their last grounded waypoint.
    GetClientAbsOrigin(owner,goal);int serial=buddyTrailSerial[owner];
    if((GetEntityFlags(owner)&FL_ONGROUND)==0&&serial>0&&GetVectorDistance(goal,buddyTrail[owner][serial%BUDDY_TRAIL])<512.0)goal=buddyTrail[owner][serial%BUDDY_TRAIL];
}
bool AiBuddyNativeFollow(int bot,int &buttons,float velocity[3],float angles[3],bool onlyLane){
    float distance;int owner=AiBuddyOwner(bot,distance);if(owner==0)return false;
    float now=GetGameTime(),feet[3],formation[3],gap;bool lane;
    GetClientAbsOrigin(bot,feet);AiBuddyFormation(bot,owner,formation,gap,lane);
    if(onlyLane&&!lane)return false;
    bool moving=now<buddyMovingUntil[owner];float leader[3];GetClientAbsOrigin(owner,leader);
    // Once physically reached, retire the waypoint. Otherwise a stair entrance
    // can be selected again whenever separation moves the bot a few units away.
    if(buddyTrailLink[bot]&&GetVectorDistance(feet,buddyRouteGoal[bot])<18.0&&buddyRouteCursor[bot]>buddyTrailPassed[bot]){buddyTrailPassed[bot]=buddyRouteCursor[bot];buddyLocalPlanAt[bot]=0.0;}
    if(now>=buddyLocalPlanAt[bot]){
        buddyLocalPlanAt[bot]=now+0.35;float localGoal[3];bool local=AiBuddyLocalGoal(bot,owner,feet,leader,formation,moving,localGoal);
        bool linked=!local&&AiBuddyTrailGoal(bot,owner,feet,localGoal);
        if(local||linked){
            if(buddyNativeActive[bot])AiBuddyNativeStop(bot);
            buddyRouteGoal[bot]=localGoal;buddyLocalOwnerPos[bot]=leader;
        }
        if(local!=buddyLocal[bot]||linked!=buddyTrailLink[bot]){ReplayDecision(bot,local?"buddy_local_position":linked?"buddy_trail_link":"buddy_native_regroup");buddyNativeNext[bot]=0.0;}
        buddyLocal[bot]=local;buddyTrailLink[bot]=linked;
    }
    bool regroup=!buddyLocal[bot]||GetVectorDistance(feet,buddyRouteGoal[bot])>35.0;
    if(regroup!=buddyRegrouping[bot])ReplayDecision(bot,regroup?"buddy_regroup":"buddy_hold");buddyRegrouping[bot]=regroup;
    if(!regroup){
        if(buddyStationActive[bot])AiBuddyStationRelease(bot);
        if(buddyNativeActive[bot])AiBuddyNativeStop(bot);
        buddyProgressAt[bot]=0.0;buddyBackoffUntil[bot]=0.0;
        return false;
    }
    aiCoverState[bot]=0;aiMoveRecoverUntil[bot]=0.0;buddyRouteValid[bot]=buddyTrailLink[bot];
    float station[3];bool staged=AiBuddyStation(bot,owner,feet,leader,buddyRouteGoal[bot],station);
    if(staged){buddyProgressAt[bot]=0.0;if(buddyNativeActive[bot])AiBuddyNativeStop(bot);buddyNativeNext[bot]=0.0;}
    // A bounded retreat uses already validated nearby ground; normal pursuit
    // remains the engine's route through the navigation mesh.
    float retreat[3];bool backing=!staged&&AiBuddyBackoff(bot,owner,feet,retreat,2.5);
    if(!staged&&!buddyLocal[bot]&&!buddyTrailLink[bot]&&now>=buddyNativeNext[bot]){
        buddyNativeNext[bot]=now+0.4;float goal[3];AiBuddyNativeGoal(owner,goal);
        // Finish the current short leg before replacing a moving leader's
        // goal. Recomputing every small footstep can repeatedly erase turns.
        if(!backing&&buddyNativeActive[bot]&&now-buddyNativeChangedAt[bot]<1.2&&GetVectorDistance(feet,buddyNativeGoal[bot])>160.0&&GetVectorDistance(goal,buddyNativeGoal[bot])<220.0&&FloatAbs(goal[2]-buddyNativeGoal[bot][2])<48.0)goal=buddyNativeGoal[bot];
        if(backing)goal=retreat;
        if(buddyNativeActive[bot]&&GetVectorDistance(goal,buddyNativeGoal[bot])<48.0)goal=buddyNativeGoal[bot];
        AiBuddyNativeOrder(bot,goal);buddyNativeActive[bot]=true;
    }
    // Keep the movement direction selected by native path following. Do not
    // gate it on the old four-footprint, straight-line breadcrumb validator.
    float wx,wy;AiSliceWishWorld(angles[1],velocity[0],velocity[1],wx,wy);
    float speed=SquareRoot(wx*wx+wy*wy);
    bool direct=staged||buddyLocal[bot]||buddyTrailLink[bot];
    if(direct){
        buttons&=~IN_JUMP;
        float goal[3];goal=staged?station:buddyRouteGoal[bot];if(backing)goal=retreat;
        float dx=goal[0]-feet[0],dy=goal[1]-feet[1],length=SquareRoot(dx*dx+dy*dy);
        speed=length>100.0?(buddyTrailLink[bot]?190.0:150.0):100.0;wx=0.0;wy=0.0;
        if((buddyTrailLink[bot]&&length<12.0)||(staged&&length<18.0))speed=0.0;
        if(length>1.0){wx=dx/length*speed;wy=dy/length*speed;}
    }
    if(backing){float dx=retreat[0]-feet[0],dy=retreat[1]-feet[1],length=SquareRoot(dx*dx+dy*dy);if(length>1.0){wx=dx/length*110.0;wy=dy/length*110.0;speed=110.0;}}
    bool contact=now-aiLastSightAt[bot]<0.5||now<aiCoverPressure[bot];
    bool sprint=!staged&&!backing&&!contact&&(distance>1200.0||(now<buddySprintUntil[owner]&&distance>260.0));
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
        if(direct){
            float next[3];next=feet;next[0]+=wx*GetTickInterval()*2.0;next[1]+=wy*GetTickInterval()*2.0;
            if(!AiBuddyWalkStep(bot,feet,next)){wx=0.0;wy=0.0;if(buddyLocalPlanAt[bot]>now+0.12)buddyLocalPlanAt[bot]=now+0.12;}
        }
    }
    AiSliceWishLocal(angles[1],wx,wy,velocity[0],velocity[1]);
    AiBuddyCoverFire(bot,buttons,velocity,angles,owner);buddyFollowFrames++;if(lane)buddyLaneClears++;return true;
}
