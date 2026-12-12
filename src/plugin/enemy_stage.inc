// Redeploy through the game's own spawn system after objective spawn I/O settles.
// Never use friendly spawn history, guessed teleport coordinates or extra bots.
int enemyStageEpoch,enemyStagePending=-1;
float enemyStageIdleAt,enemyStageOrderAt[MAXPLAYERS+1];
void EnemyStageQueue(int point){
    enemyStagePending=point;enemyStageEpoch++;
    DataPack data;CreateDataTimer(0.75,EnemyStageDeploy,data,TIMER_FLAG_NO_MAPCHANGE);data.WriteCell(enemyStageEpoch);data.WriteCell(generation);data.WriteCell(point);
}
public Action EnemyStageDeploy(Handle timer,DataPack data){
    data.Reset();int epoch=data.ReadCell(),round=data.ReadCell(),point=data.ReadCell();
    if(epoch!=enemyStageEpoch)return Plugin_Stop;enemyStagePending=-1;
    if(round!=generation||point!=stage||point!=CurrentStage()||!active||recovering||waitingRetry||GameRules_GetProp("m_iGameState")!=4||GameRules_GetProp("m_bCounterAttack"))return Plugin_Stop;
    int count;
    for(int bot=1;bot<=MaxClients;bot++)if(AiEnemy(bot)&&IsPlayerAlive(bot)){
        float before[3],after[3];GetClientAbsOrigin(bot,before);
        // ForceRespawn runs native loadout/spawn selection and resets stale bot
        // objectives. It does not emit a player kill or consume a human life.
        SDKCall(forceRespawn,bot);if(!IsPlayerAlive(bot))continue;
        GetClientAbsOrigin(bot,after);enemyStageOrderAt[bot]=0.0;count++;
        char row[320];FormatEx(row,sizeof(row),",\"userid\":%d,\"point\":%d,\"before\":[%.1f,%.1f,%.1f],\"after\":[%.1f,%.1f,%.1f],\"native_spawn\":1",GetClientUserId(bot),point,before[0],before[1],before[2],after[0],after[1],after[2]);ReplayRow("enemy_stage_redeploy",row);
    }
    LogMessage("ENEMY_STAGE_DEPLOY point=%d bots=%d method=native_spawn",point,count);return Plugin_Stop;
}
bool EnemyStageGoal(int bot,float goal[3]){
    int cp=PointFor(stage);if(cp==-1)return false;
    char name[128],linked[128];GetEntPropString(cp,Prop_Data,"m_iName",name,sizeof(name));int zone=-1;
    while((zone=FindEntityByClassname(zone,"trigger_capture_zone"))!=-1){GetEntPropString(zone,Prop_Data,"m_iszCapPointName",linked,sizeof(linked));if(StrEqual(name,linked,false)&&CapturePosition(zone,cp,bot,goal))return true;}
    // Destruction objectives have no capture brush. Native navigation resolves
    // the approach to their marker; do not teleport into/onto the cache itself.
    GetEntPropVector(cp,Prop_Data,"m_vecAbsOrigin",goal);return true;
}
void EnemyStagePulse(){
    if(!buddyNativeReady||!stageOn.BoolValue||!active||recovering||waitingRetry||stage<0||stage!=CurrentStage()||enemyStagePending==stage||GameRules_GetProp("m_iGameState")!=4||GameRules_GetProp("m_bCounterAttack"))return;
    float now=GetGameTime();if(now<enemyStageIdleAt)return;enemyStageIdleAt=now+1.0;
    for(int bot=1;bot<=MaxClients;bot++)if(AiEnemy(bot)&&IsPlayerAlive(bot)&&!AiBomber(bot)&&aiThrowState[bot]==0&&now>=aiContactUntil[bot]&&now>=aiCoverPressure[bot]&&now-aiGunFiredAt[bot]>3.0&&now>=enemyStageOrderAt[bot]){
        float goal[3],feet[3];if(!EnemyStageGoal(bot,goal))continue;GetClientAbsOrigin(bot,feet);if(GetVectorDistance(feet,goal)<320.0)continue;
        Address next=view_as<Address>(SDKCall(buddyNextBotCall,bot));if(next==Address_Null)continue;
        Address move=view_as<Address>(SDKCall(buddyLocomotionCall,next));if(move==Address_Null)continue;
        // Objective priority 3 yields to cover/combat/committed grenade requests.
        SDKCall(buddyClearCall,move,3);SDKCall(buddyApproachCall,move,goal[0],goal[1],goal[2],6,3,3.0);SDKCall(buddyWakeCall,bot);enemyStageOrderAt[bot]=now+2.0;
        ReplayDecision(bot,"enemy_idle_return_to_objective");
    }
}
