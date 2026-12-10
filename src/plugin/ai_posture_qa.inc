// Actual engine movement sampling, isolated server only; excluded from release.
float postureQaStart,postureQaUntil,postureQaChangedAt[2],postureQaIntentAt[2];
int postureQaActor[2],postureQaUserid[2],postureQaLast[2],postureQaIntent[2],postureQaChanges[2],postureQaFailed;
int postureQaOldTier;bool postureQaDuck[2],postureQaStand[2];
void AiPostureQaStart(int level){
    if(FindConVar("hostport").IntValue!=27046||buddyQaUntil>GetGameTime()||postureQaUntil>GetGameTime())return;
    int friend,enemy;for(int i=1;i<=MaxClients;i++)if(IsClientInGame(i)&&!Human(i)){if(AiBuddy(i)&&IsPlayerAlive(i))friend=i;else if(AiEnemy(i)&&!AiBomber(i))enemy=i;}
    if(friend==0||enemy==0){PrintToServer("AI_QA_POSTURE needs one friendly and one ordinary enemy");return;}
    if(!IsPlayerAlive(enemy))SDKCall(forceRespawn,enemy);
    if(!IsPlayerAlive(enemy)){PrintToServer("AI_QA_POSTURE enemy respawn failed");return;}
    postureQaActor[0]=friend;postureQaActor[1]=enemy;postureQaFailed=0;postureQaOldTier=aiTier.IntValue;aiTier.IntValue=level;
    for(int n=0;n<2;n++){
        int bot=postureQaActor[n];postureQaUserid[n]=GetClientUserId(bot);AiClientReset(bot);SetEntityHealth(bot,10000);
        char map[64];GetCurrentMap(map,sizeof(map));if(StrEqual(map,"contact_coop")){float pos[3]={-1513.0,2848.0,2.0},safe[3],zero[3];pos[1]+=float(n)*100.0;if(!SafePosition(pos,bot,safe)){PrintToServer("AI_QA_POSTURE open-ground placement failed");aiTier.IntValue=postureQaOldTier;return;}TeleportEntity(bot,safe,NULL_VECTOR,zero);}
        postureQaLast[n]=AiStance(bot);postureQaChangedAt[n]=0.0;postureQaIntentAt[n]=0.0;postureQaIntent[n]=0;postureQaChanges[n]=0;postureQaDuck[n]=false;postureQaStand[n]=false;
        PrintToServer("AI_QA_POSTURE_BIND actor=%d bound=%d shared_offset=%d current_offset=%d",bot,aiPostureShared[bot]!=Address_Null,GetEntSendPropOffs(bot,"m_Shared",true),GetEntSendPropOffs(bot,"m_iCurrentStance",true));
    }
    postureQaStart=GetGameTime();postureQaUntil=postureQaStart+7.0;CreateTimer(7.0,AiPostureQaEnd,_,TIMER_FLAG_NO_MAPCHANGE);
    PrintToServer("AI_QA_POSTURE_START level=%d friend=%d enemy=%d",level,friend,enemy);
}
bool AiPostureQaInput(int client,int &buttons,float velocity[3]){
    if(postureQaUntil<=GetGameTime())return false;
    buttons=0;velocity[0]=0.0;velocity[1]=0.0;int slot=-1;for(int n=0;n<2;n++)if(client==postureQaActor[n])slot=n;
    if(slot<0)return true;
    float now=GetGameTime(),elapsed=now-postureQaStart;
    int request=elapsed<1.0?0:elapsed<3.0?(RoundToFloor((elapsed-1.0)/0.10)%2):elapsed<4.2?1:elapsed<5.4?0:1;
    if(request!=postureQaIntent[slot]){postureQaIntent[slot]=request;postureQaIntentAt[slot]=now;}
    int current=AiStance(client);
    if(current!=postureQaLast[slot]){
        float gap=now-postureQaChangedAt[slot],delay=now-postureQaIntentAt[slot];
        int timerOffset=GetEntSendPropOffs(client,"m_StanceTransitionTimer",true);float duration=timerOffset>0?GetEntDataFloat(client,timerOffset+4):-1.0;
        // Original-tier native AI may also request a different stance during
        // this sequence. Measure physical cadence/duration, not just our input.
        if(elapsed>1.0){if(current==2||duration<0.249||postureQaChanges[slot]>0&&gap<0.77)postureQaFailed++;postureQaChanges[slot]++;}
        LogMessage("AI_QA_POSTURE_CHANGE level=%d team=%d t=%.3f from=%d to=%d request=%d delay=%.3f gap=%.3f duration=%.3f",aiTier.IntValue,GetClientTeam(client),elapsed,postureQaLast[slot],current,request,delay,gap,duration);
        postureQaLast[slot]=current;postureQaChangedAt[slot]=now;
    }
    if(elapsed>=3.0&&current==1)postureQaDuck[slot]=true;
    if(elapsed>=4.2&&current==0)postureQaStand[slot]=true;
    AiSetDesiredStance(client,request);if(request==1)buttons|=IN_DUCK;
    aiCoverState[client]=request==1?2:0;aiCoverDuck[client]=request==1;aiDuckUntil[client]=0.0;buddyRegrouping[client]=false;
    AiPostureCommand(client,buttons);return true;
}
public Action AiPostureQaEnd(Handle timer){
    postureQaUntil=0.0;
    for(int n=0;n<2;n++){
        int bot=postureQaActor[n];if(!IsClientInGame(bot)||GetClientUserId(bot)!=postureQaUserid[n]||!IsPlayerAlive(bot)||!postureQaDuck[n]||!postureQaStand[n]||aiLowCeiling[bot])postureQaFailed++;
        LogMessage("AI_QA_POSTURE_ACTOR team=%d changes=%d crouched=%d stood=%d ceiling=%d",GetClientTeam(bot),postureQaChanges[n],postureQaDuck[n],postureQaStand[n],aiLowCeiling[bot]);AiClientReset(bot);
    }
    LogMessage("AI_QA_POSTURE_RESULT level=%d failed=%d",aiTier.IntValue,postureQaFailed);PrintToServer("AI_QA_POSTURE_RESULT failed=%d",postureQaFailed);aiTier.IntValue=postureQaOldTier;return Plugin_Stop;
}
