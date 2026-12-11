// Hearing is a noisy event snapshot, separate from precise visual/gunshot
// tracking. No enemy handle is stored or resolved while guarding a sound.
ConVar aiNearClear,aiFootstepMetres,aiMemorySeconds;
float aiAudiblePos[MAXPLAYERS+1][3],aiAudibleUntil[MAXPLAYERS+1],aiNearStarted[MAXPLAYERS+1],aiNearAttempt[MAXPLAYERS+1],aiNearNext[MAXPLAYERS+1];
int aiNearFrames,aiNearPlans;
void AiNearInit(){
    aiNearClear=CreateConVar("sm_tactical_ai_near_clear","1","Enhanced 4-10: guard close sounds and prefer owned grenades before advancing");
    aiFootstepMetres=CreateConVar("sm_tactical_ai_footstep_metres","30","Enhanced approximate loud-footstep range; volume and obstruction reduce it",0,true,17.0,true,50.0);
    aiMemorySeconds=CreateConVar("sm_tactical_ai_memory_seconds","6","Enhanced visual/acoustic memory target; does not shorten a longer base memory",0,true,3.0,true,12.0);
}
void AiNearReset(int bot){aiAudibleUntil[bot]=0.0;aiNearStarted[bot]=0.0;aiNearAttempt[bot]=0.0;aiNearNext[bot]=0.0;}
void AiNearHear(int bot,const float position[3],float seconds){
    if(AiTacticsTier(AiTacticalLevel(bot))<=0.0)return;
    aiAudiblePos[bot]=position;aiAudibleUntil[bot]=GetGameTime()+seconds;
}
bool AiNearClearCommand(int bot,int &buttons,float velocity[3],float angles[3],int &weapon){
    float now=GetGameTime(),elite=AiTacticsTier(AiTacticalLevel(bot));
    if(elite<=0.0||!aiNearClear.BoolValue||!aiTce.BoolValue||!aiHearing.BoolValue||now>=aiAudibleUntil[bot]){aiNearStarted[bot]=0.0;aiNearAttempt[bot]=0.0;return false;}
    if(buttons&(IN_RELOAD|IN_JUMP))return false;
    if((GetEntityFlags(bot)&FL_ONGROUND)==0||GetEntityMoveType(bot)!=MOVETYPE_WALK)return false;
    float eyes[3];GetClientEyePosition(bot,eyes);float distance=GetVectorDistance(eyes,aiAudiblePos[bot]);if(distance>1155.0)return false;
    if(aiNearStarted[bot]==0.0)aiNearStarted[bot]=now;
    if(aiThrowState[bot]>0){velocity[0]=0.0;velocity[1]=0.0;return AiGrenadeCommand(bot,buttons,velocity,angles,weapon);}
    Handle cover=TR_TraceRayFilterEx(eyes,aiAudiblePos[bot],MASK_SOLID,RayType_EndPoint,AiSoundTrace);bool occluded=TR_DidHit(cover);delete cover;
    if((buttons&IN_ATTACK)&&!occluded)return false;
    if(!occluded&&now<aiCombatUntil[bot])return false;
    bool canTry=(occluded||distance>=550.0)&&aiGrenades.BoolValue&&aiCounterclear.BoolValue&&AiFindGrenade(bot,distance)!=-1&&now>=aiThrowAfter[bot]&&now>=aiNearNext[bot];
    if(canTry){
        if(aiNearAttempt[bot]==0.0)aiNearAttempt[bot]=now;
        AiRememberContact(bot,aiAudiblePos[bot],aiAudibleUntil[bot]-now);
        if(AiGrenadeCommand(bot,buttons,velocity,angles,weapon)){aiNearPlans++;aiNearNext[bot]=now+1.5;aiNearAttempt[bot]=0.0;return true;}
        // Invalid arc, an ally at the impact point or competing grenade must
        // not trap this bot forever. Retry briefly, then advance cautiously.
        if(now-aiNearAttempt[bot]>AiNearPlanSeconds(elite)){aiNearAttempt[bot]=0.0;aiNearNext[bot]=now+2.0;}
    }
    if(!occluded)return false; // leave a visible gunfight to the aiming controller
    float point[3],direction[3],aim[3],wx,wy;point=aiAudiblePos[bot];MakeVectorFromPoints(eyes,point,direction);GetVectorAngles(direction,aim);
    AiSliceWishWorld(angles[1],velocity[0],velocity[1],wx,wy);AiTurnTo(bot,angles,aim,300.0+180.0*elite);AiSliceWishLocal(angles[1],wx,wy,velocity[0],velocity[1]);
    float scale=AiNearMoveScale(now-aiNearStarted[bot],elite);velocity[0]*=scale;velocity[1]*=scale;aiNearFrames++;return true;
}

