// Short local recovery uses only self, map geometry and existing contact snapshots.
void AiMotionReset(int bot){aiMoveSince[bot]=0.0;aiMoveRecoverUntil[bot]=0.0;aiMoveNextRecover[bot]=0.0;aiMovePlanned[bot]=false;aiMoveHasGoal[bot]=false;}
void AiMotionButtons(int &buttons,const float velocity[3]){
    buttons&=~(IN_FORWARD|IN_BACK|IN_MOVELEFT|IN_MOVERIGHT);
    if(velocity[0]>5.0)buttons|=IN_FORWARD;else if(velocity[0]<-5.0)buttons|=IN_BACK;
    if(velocity[1]>5.0)buttons|=IN_MOVERIGHT;else if(velocity[1]<-5.0)buttons|=IN_MOVELEFT;
    if(FloatAbs(velocity[0])+FloatAbs(velocity[1])<10.0)buttons&=~(IN_SPEED|IN_RUN);
}
bool AiMotionThreat(int bot,float threat[3]){
    if(GetGameTime()<aiCoverUntil[bot]){threat=aiCoverThreat[bot];return true;}
    if(GetGameTime()<aiIntelUntil[bot]){threat=aiIntelPos[bot];return true;}return false;
}
bool AiMotionSafeStep(int bot,const float feet[3],float goal[3],bool retreat=false){
    if(!AiSliceWalk(bot,feet,goal))return false;
    float threat[3];if(!AiMotionThreat(bot,threat))return true;bool duck;
    // A helper must not walk out of known cover merely to follow or unstick.
    if(AiCoverBlocked(bot,feet,threat,duck)&&!AiCoverBlocked(bot,goal,threat,duck))return false;
    if(retreat&&AiCoverRange(goal,threat)+8.0<AiCoverRange(feet,threat))return false;
    return true;
}
void AiMotionBlocked(int bot,const float blockedGoal[3]){
    float now=GetGameTime();if(now<aiMoveNextRecover[bot]||aiThrowState[bot]!=0)return;
    float feet[3];GetClientAbsOrigin(bot,feet);aiMoveDirection[bot][0]=blockedGoal[0]-feet[0];aiMoveDirection[bot][1]=blockedGoal[1]-feet[1];
    aiMoveRecoverUntil[bot]=now+1.2;aiMoveNextRecover[bot]=now+3.0;aiMoveSince[bot]=0.0;aiMovePlanned[bot]=false;aiMoveHasGoal[bot]=false;
    aiCoverBadPos[bot]=blockedGoal;aiCoverBadUntil[bot]=now+4.0;if(aiCoverState[bot]!=2)aiCoverState[bot]=0;
    aiFlankCount[bot]=0;aiFlankPending[bot]=false;aiRushUntil[bot]=0.0;if(aiSliceState[bot]>0)AiSliceEnd(bot,false);
    aiMoveRecoveries++;ReplayDecision(bot,"move_blocked");LogMessage("AI_MOVE_RECOVERY bot=%d team=%d blocked=%.0f %.0f %.0f",bot,GetClientTeam(bot),blockedGoal[0],blockedGoal[1],blockedGoal[2]);
}
bool AiRecoveryCommand(int bot,int &buttons,float velocity[3],float angles[3]){
    float now=GetGameTime();if(now>=aiMoveRecoverUntil[bot]||aiThrowState[bot]!=0)return false;
    if((GetEntityFlags(bot)&FL_ONGROUND)==0||GetEntityMoveType(bot)!=MOVETYPE_WALK)return false;
    float feet[3];GetClientAbsOrigin(bot,feet);
    if(!aiMovePlanned[bot]){
        aiMovePlanned[bot]=true;float dx=aiMoveDirection[bot][0],dy=aiMoveDirection[bot][1],length=SquareRoot(dx*dx+dy*dy);
        if(length<1.0){dx=Cosine(DegToRad(angles[1]));dy=Sine(DegToRad(angles[1]));length=1.0;}dx/=length;dy/=length;
        for(int attempt=0;attempt<3;attempt++){float side=(attempt==0?1.0:-1.0)*(bot%2==0?1.0:-1.0),goal[3];goal=feet;
            if(attempt==2){goal[0]-=dx*56.0;goal[1]-=dy*56.0;}else{goal[0]+=-dy*side*56.0-dx*24.0;goal[1]+=dx*side*56.0-dy*24.0;}
            if(!AiCoverReserved(bot,goal)&&AiMotionSafeStep(bot,feet,goal,true)){aiMoveGoal[bot]=goal;aiMoveHasGoal[bot]=true;break;}
        }
    }
    buttons&=~(IN_SPEED|IN_RUN|IN_JUMP);velocity[0]=0.0;velocity[1]=0.0;
    if(aiMoveHasGoal[bot]){
        float dx=aiMoveGoal[bot][0]-feet[0],dy=aiMoveGoal[bot][1]-feet[1],distance=SquareRoot(dx*dx+dy*dy),next[3];next=feet;
        if(distance<12.0){aiMoveRecoverUntil[bot]=0.0;aiMoveSafeSteps++;}
        else{float step=120.0*GetTickInterval()*2.0;if(step>distance)step=distance;next[0]+=dx/distance*step;next[1]+=dy/distance*step;
            if(AiMotionSafeStep(bot,feet,next,true)){AiSliceWishLocal(angles[1],dx/distance*120.0,dy/distance*120.0,velocity[0],velocity[1]);if(GetEntityFlags(bot)&FL_DUCKING)buttons|=IN_DUCK;}
            else aiMoveHasGoal[bot]=false;
        }
    }
    if(!aiMoveHasGoal[bot]){aiMoveHeld++;}
    AiCoverMovingFire(bot,buttons,velocity,angles);return true;
}
void AiMovementPost(int bot,const float velocity[3],const float angles[3]){
    if(AiBuddy(bot)){aiMoveSince[bot]=0.0;return;}
    if(!AiCombatBot(bot)||!IsPlayerAlive(bot)||!aiOn.BoolValue||AiTacticalLevel(bot)<4||AiBomber(bot)){if(bot>0&&bot<=MaxClients)aiMoveSince[bot]=0.0;return;}
    float now=GetGameTime(),speed=SquareRoot(velocity[0]*velocity[0]+velocity[1]*velocity[1]);
    if(speed<60.0||(GetEntityFlags(bot)&FL_ONGROUND)==0||GetEntityMoveType(bot)!=MOVETYPE_WALK||aiThrowState[bot]!=0||aiCoverState[bot]==2||now<aiMoveRecoverUntil[bot]){aiMoveSince[bot]=0.0;return;}
    float feet[3];GetClientAbsOrigin(bot,feet);
    if(aiMoveSince[bot]==0.0||GetVectorDistance(feet,aiMoveAnchor[bot])>=20.0){aiMoveSince[bot]=now;aiMoveAnchor[bot]=feet;return;}
    if(now-aiMoveSince[bot]<0.85||now<aiMoveNextRecover[bot])return;
    float wx,wy,goal[3];AiSliceWishWorld(angles[1],velocity[0],velocity[1],wx,wy);goal=feet;goal[0]+=wx/speed*64.0;goal[1]+=wy/speed*64.0;AiMotionBlocked(bot,goal);
}
