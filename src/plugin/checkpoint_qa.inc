// Isolated real-engine tests. Excluded from the production plugin.
bool checkpointQaFrozen;
float checkpointQaHome[3];
bool CheckpointQaCommand(int client,int &buttons,float velocity[3]){
    if(!checkpointQaFrozen||!IsFakeClient(client))return false;
    buttons=0;velocity[0]=0.0;velocity[1]=0.0;return true;
}
public Action CheckpointQa(int args){
    if(FindConVar("hostport").IntValue!=27046)return Plugin_Handled;
    for(int i=1;i<=MaxClients;i++)if(IsClientInGame(i)&&!IsFakeClient(i))return Plugin_Handled;
    char mode[24];GetCmdArg(1,mode,sizeof(mode));int human;
    for(int i=1;i<=MaxClients;i++)if(Human(i)){human=i;break;}
    if(human==0){PrintToServer("CHECKPOINT_QA no fixture human");return Plugin_Handled;}
    float zero[3];
    if(StrEqual(mode,"setup")){
        AiQaTargetStop();qaTargetUser=0;AiQaCaptureRestore();fixtureMode=true;testGuard=true;stageOn.BoolValue=true;checkpointQaFrozen=true;
        GetClientAbsOrigin(human,checkpointQaHome);disableCA.IntValue=0;
        FindConVar("mp_checkpoint_counterattack_always").IntValue=1;
        char duration[16];GetCmdArg(2,duration,sizeof(duration));float seconds=StringToFloat(duration);if(seconds<10.0||seconds>120.0)seconds=10.0;
        FindConVar("mp_checkpoint_counterattack_duration").FloatValue=seconds;
        FindConVar("mp_checkpoint_counterattack_delay").FloatValue=1.0;
    }else if(StrEqual(mode,"clear")){checkpointQaFrozen=false;}
    else if(StrEqual(mode,"inside")||StrEqual(mode,"enemy_inside")||StrEqual(mode,"buddy_inside")){
        int actor=human;
        if(!StrEqual(mode,"inside")){actor=0;for(int i=1;i<=MaxClients;i++)if(StrEqual(mode,"enemy_inside")?AiEnemy(i):AiBuddy(i)&&!Human(i)){actor=i;break;}if(actor==0){PrintToServer("CHECKPOINT_QA actor missing");return Plugin_Handled;}if(!IsPlayerAlive(actor))SDKCall(forceRespawn,actor);TeleportEntity(human,checkpointQaHome,NULL_VECTOR,zero);}
        int cp=PointFor(stage);char name[128],linked[128];GetEntPropString(cp,Prop_Data,"m_iName",name,sizeof(name));int zone=-1;bool moved;
        while((zone=FindEntityByClassname(zone,"trigger_capture_zone"))!=-1){GetEntPropString(zone,Prop_Data,"m_iszCapPointName",linked,sizeof(linked));float pos[3];if(StrEqual(name,linked,false)&&CapturePosition(zone,cp,actor,pos)){TeleportEntity(actor,pos,NULL_VECTOR,zero);moved=true;break;}}
        PrintToServer("CHECKPOINT_QA placed_inside=%d actor=%d team=%d",moved,actor,GetClientTeam(actor));
    }else if(StrEqual(mode,"outside"))TeleportEntity(human,checkpointQaHome,NULL_VECTOR,zero);
    else if(StrEqual(mode,"buddy_outside")||StrEqual(mode,"enemy_outside")){
        for(int i=1;i<=MaxClients;i++)if((StrEqual(mode,"buddy_outside")?AiBuddy(i)&&!Human(i):AiEnemy(i))&&IsPlayerAlive(i))TeleportEntity(i,checkpointQaHome,NULL_VECTOR,zero);
    }else if(StrEqual(mode,"buddy_dead")){
        for(int i=1;i<=MaxClients;i++)if(AiBuddy(i)&&!Human(i)&&IsPlayerAlive(i)){spent[i]=Budget();ForcePlayerSuicide(i);}
    }else if(StrEqual(mode,"hud")){
        char status[512];HoldAppendStatus(status,sizeof(status));ReplaceString(status,sizeof(status),"\n"," | ");PrintToServer("CHECKPOINT_HUD%s",status);
    }else if(StrEqual(mode,"hud_full")||StrEqual(mode,"hud_stress")){
        bool stress=StrEqual(mode,"hud_stress");int beforeHealth=GetClientHealth(human),beforeBase=baseBudget[stage],beforeRetries=retries[stage];bool beforeSet=baseBudgetSet[stage];
        if(stress){SetEntityHealth(human,100000000);baseBudget[stage]=100000000;baseBudgetSet[stage]=true;retries[stage]=1000000;}
        char status[512];StatusText(human,status,sizeof(status));int length=strlen(status);bool complete=StrContains(status,"守点成功")>=0&&StrContains(status,"敌方控点")>=0&&StrContains(status,"失败重试")>=0;ReplaceString(status,sizeof(status),"\n"," | ");
        PrintToServer("CHECKPOINT_HUD_FULL bytes=%d complete=%d stress=%d text=%s",length,complete,stress,status);
        if(stress){SetEntityHealth(human,beforeHealth);baseBudget[stage]=beforeBase;baseBudgetSet[stage]=beforeSet;retries[stage]=beforeRetries;}
    }
    else if(StrEqual(mode,"empty")){for(int i=1;i<=MaxClients;i++)if(AiEnemy(i)&&IsPlayerAlive(i))ForcePlayerSuicide(i);TeleportEntity(human,checkpointQaHome,NULL_VECTOR,zero);}
    else if(StrEqual(mode,"native_end")&&holdRules!=Address_Null)SDKCall(holdFinishCall,holdRules);
    PrintToServer("CHECKPOINT_QA stage=%d native=%d counter=%d human_inside=%d buddy_inside=%d enemy_inside=%d controlled=%.3f duration=%.3f running=%d enemy_hold=%.3f early_blocked=%d",stage,CurrentStage(),GameRules_GetProp("m_bCounterAttack"),holdHumanPresent,holdBuddyPresent,holdEnemyPresent,holdControlElapsed,holdControlSeconds,holdControlPresent,holdElapsed,holdEarlyBlocked);
    return Plugin_Handled;
}
