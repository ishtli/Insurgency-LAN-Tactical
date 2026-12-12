/* Original LAN gameplay glue. Uses the public ForceRespawn gamedata from
 * jaredballou/insurgency-sourcemod. Licensed GPL-3.0-or-later. */
#pragma semicolon 1
#pragma newdecls required
#pragma tabsize 0
#include <sourcemod>
#include <sdktools>
#include <sdkhooks>
#define STAGES 16
#define MAX_FRIENDLY_BOTS 2
#define TACTICAL_VERSION "1.1.0"
public Plugin myinfo={name="Local Tactical Assist",author="Local LAN project",description="Individual lives, attack restart, persistent status and separate shooting/tactical difficulty",version=TACTICAL_VERSION};
ConVar hudOn,healthOn,armorOn,enemiesOn,hudPosition,hudRefresh,feedbackOn,killText,killSound,stageOn,lives,bonus,retryLimit,respawnDelay,retryDelay,summaryOn,disableVictory,disableCA;
ConVar voteOn,voteAuto,voteSeconds,voteCooldown,friendlyTarget;
ConVar progressOn,carryLives,carryFixed,preround;
ConVar hostSteam,hostIp,hostUnlimited;
StringMap originalVoteTimers;
float clientVoteAfter[MAXPLAYERS+1];
bool attachingExisting;
ConVar armorLight,armorHeavy;
Handle forceRespawn;
int stage=-1,retries[STAGES],spent[MAXPLAYERS+1],generation,roundBefore;
bool active,recovering,waitingRetry,roundInitialized,restoreScheduled,seenSpawn[MAXPLAYERS+1],hasPosition[MAXPLAYERS+1],menuShown[MAXPLAYERS+1];
float savedPos[MAXPLAYERS+1][3],savedAngles[MAXPLAYERS+1][3],lastHud;
Handle spawnTimer[MAXPLAYERS+1];
StringMap ledger;
int savedCA;
int buddySlot[MAXPLAYERS+1],respawnFailures[MAXPLAYERS+1],voteTarget,voteEligible,pendingBuddySlot,voteKind;
float lastBuddySync;
bool fixtureMode,testGuard;
int boostedPoint=-1;
float originalCaptureTime;
int baseBudget[STAGES],savedPreround,restoreEpoch;
bool baseBudgetSet[STAGES];int maximumBudgetSeen;
#include "life_budget.inc"
bool defending,retryRoundSeen,nativeRoundEnded;
float restoreDeadline,restoreStableSince;
#include "ai_behavior.inc"
#include "defense_hold.inc"
#include "spawn_safety.inc"
#include "enemy_stage.inc"
float defendPos[MAXPLAYERS+1][3],defendAngles[MAXPLAYERS+1][3];
bool hasDefendPos[MAXPLAYERS+1];
float buddyAttackPos[4][3],buddyAttackAngles[4][3],buddyDefensePos[4][3],buddyDefenseAngles[4][3];
bool buddyHasAttack[4],buddyHasDefense[4];
#include "replay_log.inc"
#include "player_pickup.inc"
#include "enemy_damage.inc"
#include "late_join.inc"
#if defined LOCAL_LAN_TESTING
#include "room107_qa.inc"
#include "checkpoint_qa.inc"
#endif

public void OnPluginStart(){
    AiInit();HoldInit();SpawnSafetyInit();PickupInit();EnemyDamageInit();JoinInit();RegServerCmd("sm_tactical_room_status",RoomStatus);
    hudOn=CreateConVar("sm_tactical_hud","1");healthOn=CreateConVar("sm_tactical_hud_health","1");armorOn=CreateConVar("sm_tactical_hud_armor","1");enemiesOn=CreateConVar("sm_tactical_hud_enemies","1");hudPosition=CreateConVar("sm_tactical_hud_position","hint");hudRefresh=CreateConVar("sm_tactical_hud_refreshMs","500", "HUD refresh milliseconds",0,true,250.0,true,2000.0);
    voteOn=CreateConVar("sm_tactical_botvote","1");voteAuto=CreateConVar("sm_tactical_vote_autoMenu","0");voteSeconds=CreateConVar("sm_tactical_vote_seconds","15","Vote duration",0,true,5.0,true,30.0);voteCooldown=CreateConVar("sm_tactical_vote_cooldown","30","Vote cooldown",0,true,0.0,true,300.0);friendlyTarget=CreateConVar("sm_tactical_friendly_target","0","Desired friendly AI units; humans plus friendlies are capped at four",0,true,0.0,true,2.0);friendlyTarget.SetBounds(ConVarBound_Upper,true,2.0);if(friendlyTarget.IntValue>MAX_FRIENDLY_BOTS)friendlyTarget.IntValue=MAX_FRIENDLY_BOTS;
    progressOn=CreateConVar("sm_tactical_hud_progress","1","Mission progress in the same persistent status panel");carryLives=CreateConVar("sm_tactical_carryLives","2","Fixed personal extra-respawn allocation at each new objective",0,true,0.0,true,20.0);carryFixed=CreateConVar("sm_tactical_carryFixed","1","1=fixed allocation; 0=highest allocation previously reached this map",0,true,0.0,true,1.0);
    hostSteam=CreateConVar("sm_tactical_host_steamid","","Private local host SteamID64; generated per session");hostIp=CreateConVar("sm_tactical_host_ip","127.0.0.1","Local host address");hostUnlimited=CreateConVar("sm_tactical_vote_hostUnlimited","1","The local host bypasses vote cooldowns");hostUnlimited.AddChangeHook(VoteModeChanged);
    armorLight=CreateConVar("sm_tactical_armor_light","0,1","Gear IDs from the current theater");armorHeavy=CreateConVar("sm_tactical_armor_heavy","2,3","Gear IDs from the current theater");
    feedbackOn=CreateConVar("sm_tactical_feedback","1");killText=CreateConVar("sm_tactical_killText","1");killSound=CreateConVar("sm_tactical_killSound","0");
    stageOn=CreateConVar("sm_tactical_stage","0");lives=CreateConVar("sm_tactical_lives","1","Opening personal extra respawns; first deployment is not counted",0,true,0.0,true,10.0);bonus=CreateConVar("sm_tactical_retryBonus","1","Extra lives for each retry",0,true,1.0,true,10.0);retryLimit=CreateConVar("sm_tactical_retryLimit","0","Retries per stage; 0 is unlimited",0,true,0.0,true,50.0);
    respawnDelay=CreateConVar("sm_tactical_respawnDelay","7","Seconds before personal respawn",0,true,1.0,true,60.0);retryDelay=CreateConVar("sm_tactical_retryDelay","8","Preparation before stage retry",0,true,3.0,true,60.0);summaryOn=CreateConVar("sm_tactical_summary","1");
    disableVictory=FindConVar("mp_checkpoint_disable_victory");disableCA=FindConVar("mp_checkpoint_counterattack_disable");
    preround=FindConVar("mp_timer_preround");
    GameData data=new GameData("insurgency.games");if(data==null)SetFailState("Missing public Insurgency gamedata");StartPrepSDKCall(SDKCall_Player);if(!PrepSDKCall_SetFromConf(data,SDKConf_Signature,"ForceRespawn"))SetFailState("ForceRespawn signature unavailable");forceRespawn=EndPrepSDKCall();delete data;if(forceRespawn==null)SetFailState("ForceRespawn unavailable");
    HookEvent("round_start",RoundStart);HookEvent("round_begin",RoundBegin);HookEvent("round_end",RoundEnd,EventHookMode_Pre);HookEvent("player_death",Death,EventHookMode_Pre);HookEvent("player_spawn",Spawn,EventHookMode_Post);
    HookEvent("controlpoint_captured",PointCaptured,EventHookMode_Post);
    UserMsg setup=GetUserMessageId("VoteSetup");if(setup!=INVALID_MESSAGE_ID&&GetUserMessageType()==UM_BitBuf)HookUserMessage(setup,VoteSetup,true);else LogError("Native VoteSetup message unavailable; native teammate entries cannot be added");
    AddCommandListener(CallVote,"callvote");
    RegConsoleCmd("sm_tactical",ShowMenu);RegServerCmd("sm_tactical_diagnostics",Diagnostics);RegServerCmd("sm_tactical_runtime_status",RuntimeStatus);RegServerCmd("sm_tactical_set_friendly",SetFriendly);RegServerCmd("sm_tactical_geometry",Geometry);RegServerCmd("sm_tactical_spawns",SpawnGeometry);
    #if defined LOCAL_LAN_TESTING
    RegServerCmd("sm_tactical_test_wipe",TestWipe);RegServerCmd("sm_tactical_test_human_death",TestHumanDeath);RegServerCmd("sm_tactical_test_lost",TestLost);RegServerCmd("sm_tactical_test_advance",TestAdvance);RegServerCmd("sm_tactical_test_fixture",TestFixture);RegServerCmd("sm_tactical_test_guard",TestGuard);RegServerCmd("sm_tactical_test_fail",TestFailure);RegServerCmd("sm_tactical_test_native_end",TestNativeEnd);RegServerCmd("sm_tactical_test_openvote",TestOpenVote);RegServerCmd("sm_tactical_test_vote",TestVote);RegServerCmd("sm_tactical_test_yes",TestYes);RegServerCmd("sm_tactical_test_host",TestHost);RegServerCmd("sm_tactical_test_attack_anchor",TestAttackAnchor);
    #endif
    ledger=new StringMap();originalVoteTimers=new StringMap();ApplyVoteTimers();CreateTimer(0.25,Pulse,_,TIMER_REPEAT);attachingExisting=true;for(int i=1;i<=MaxClients;i++)if(IsClientInGame(i))OnClientPutInServer(i);attachingExisting=false;
    ReplayInit();LogMessage("Tactical runtime loaded; no player_hurt hit-marker handler is installed.");
}
public Action RuntimeStatus(int args){PrintToServer("TACTICAL_RUNTIME version=%s native_navigation=%d pickup_guard=%d posture_gate=%d split_difficulty=1 native_hold=%d",TACTICAL_VERSION,buddyNativeReady,pickupHook!=null&&pickupSlotCall!=null,aiPostureHook!=null,holdNativeReady);return Plugin_Handled;}
public void OnMapStart(){HoldNativeReset();enemyStageEpoch++;enemyStagePending=-1;enemyStageIdleAt=0.0;replayMapReady=false;SpawnHistoryReset();stage=-1;active=false;recovering=false;waitingRetry=false;roundInitialized=false;restoreScheduled=false;defending=false;retryRoundSeen=false;nativeRoundEnded=false;restoreStableSince=0.0;restoreEpoch++;boostedPoint=-1;pendingBuddySlot=0;lastHud=0.0;lastBuddySync=0.0;fixtureMode=false;testGuard=false;generation++;ledger.Clear();maximumBudgetSeen=0;for(int a=0;a<STAGES;a++){retries[a]=0;baseBudget[a]=0;baseBudgetSet[a]=false;}for(int a=1;a<=3;a++){buddyHasAttack[a]=false;buddyHasDefense[a]=false;}for(int i=1;i<=MaxClients;i++){AiBuddyReset(i);ReplayClientReset(i);hasPosition[i]=false;hasDefendPos[i]=false;seenSpawn[i]=false;spawnTimer[i]=null;menuShown[i]=false;clientVoteAfter[i]=0.0;}PrecacheSound("buttons/button14.wav",true);AiBuddyPrecache();}
public void OnPluginEnd(){
#if defined LOCAL_LAN_TESTING
AiQaCaptureRestore();
#endif
ReplayClose("plugin_end");AiLogStats();HoldRestore();AiRestore();RestoreCaptureTime(true);RestoreVoteTimers();if(disableVictory!=null)disableVictory.IntValue=0;if(recovering)RestoreTemporaryRules();}
public void OnMapEnd(){replayMapReady=false;ReplayClose("map_end");HoldRestore();}
public void OnConfigsExecuted(){ApplyVoteTimers();AiKeepVote();AiApply();AiMapReset();replayMapReady=true;ReplayOpen();ReplayConfig();ReplayEvent("configs_executed");}
public void OnClientPutInServer(int client){JoinClient(client);PickupClient(client);ReplayClientReset(client);aiRole[client][0]=0;spent[client]=0;seenSpawn[client]=attachingExisting&&IsPlayerAlive(client);hasPosition[client]=false;spawnTimer[client]=null;buddySlot[client]=0;respawnFailures[client]=0;menuShown[client]=false;clientVoteAfter[client]=0.0;SDKHook(client,SDKHook_Spawn,AiPostureSpawn);SDKHook(client,SDKHook_WeaponSwitch,AiThrowWeaponSwitch);SDKHook(client,SDKHook_OnTakeDamage,Damage);SDKHook(client,SDKHook_OnTakeDamagePost,AiBenchmarkDamagePost);SDKHook(client,SDKHook_OnTakeDamagePost,ReplayDamagePost);SDKHook(client,SDKHook_TraceAttackPost,ReplayTraced);if(IsFakeClient(client)&&pendingBuddySlot>0){buddySlot[client]=pendingBuddySlot;pendingBuddySlot=0;RequestFrame(ClaimBuddy,GetClientUserId(client));}}
public void OnClientDisconnect(int client){ReplayEvent("disconnect",client);joinAdmitted[client]=false;joinPending[client]=false;replayPending[client]=false;Remember(client);if(spawnTimer[client]!=null){delete spawnTimer[client];spawnTimer[client]=null;}hasPosition[client]=false;hasDefendPos[client]=false;RequestFrame(CheckEmpty);}
public void CheckEmpty(any unused){if(Humans()==0&&!fixtureMode){generation++;CancelSpawns();if(recovering)RestoreTemporaryRules();recovering=false;waitingRetry=false;active=false;roundInitialized=false;disableVictory.IntValue=0;}}
bool Human(int client){if(client<1||client>MaxClients||!IsClientInGame(client)||GetClientTeam(client)!=2)return false;
    #if defined LOCAL_LAN_TESTING
    if(joinQaHuman[client]||fixtureMode&&IsFakeClient(client)&&buddySlot[client]==1)return true;
    #endif
    return !IsFakeClient(client);}
bool Unit(int client){return client>0&&client<=MaxClients&&IsClientInGame(client)&&GetClientTeam(client)==2&&(Human(client)||buddySlot[client]>0);}
int CurrentStage(){int obj=FindEntityByClassname(-1,"ins_objective_resource");if(obj==-1)return -1;return GetEntProp(obj,Prop_Send,"m_nActivePushPointIndex");}
void PlayerIdentity(int client,char[] key,int size){if(JoinHumanClient(client)&&JoinIdentity(client,key,size))return;if(IsFakeClient(client))Format(key,size,"buddy_%d",buddySlot[client]);else if(!GetClientAuthId(client,AuthId_SteamID64,key,size))Format(key,size,"pending_%d",GetClientUserId(client));}
void Remember(int client){if(!Unit(client))return;char key[64];PlayerIdentity(client,key,sizeof(key));ledger.SetValue(key,spent[client]);}
int Budget(){return stage>=0&&stage<STAGES?LifeAccruedAllocation(baseBudgetSet[stage]?baseBudget[stage]:lives.IntValue,retries[stage],bonus.IntValue):lives.IntValue;}
void CancelSpawns(){for(int i=1;i<=MaxClients;i++)if(spawnTimer[i]!=null){delete spawnTimer[i];spawnTimer[i]=null;}}
void ResetBudget(){ledger.Clear();for(int i=1;i<=MaxClients;i++)spent[i]=0;CancelSpawns();}
void RememberBuddyPosition(int client,bool defense){int slot=buddySlot[client];if(slot<1||slot>3)return;if(defense){buddyDefensePos[slot]=defendPos[client];buddyDefenseAngles[slot]=defendAngles[client];buddyHasDefense[slot]=true;}else{buddyAttackPos[slot]=savedPos[client];buddyAttackAngles[slot]=savedAngles[client];buddyHasAttack[slot]=true;}}
void LoadBuddyPositions(int client){int slot=buddySlot[client];if(slot<1||slot>3)return;if(buddyHasAttack[slot]){savedPos[client]=buddyAttackPos[slot];savedAngles[client]=buddyAttackAngles[slot];hasPosition[client]=true;}if(buddyHasDefense[slot]){defendPos[client]=buddyDefensePos[slot];defendAngles[client]=buddyDefenseAngles[slot];hasDefendPos[client]=true;}}
void SavePositions(){for(int i=1;i<=MaxClients;i++)if(Unit(i)&&seenSpawn[i]&&IsPlayerAlive(i)){GetClientAbsOrigin(i,savedPos[i]);GetClientEyeAngles(i,savedAngles[i]);hasPosition[i]=true;RememberBuddyPosition(i,false);}}
void NewStage(int next){int obj=FindEntityByClassname(-1,"ins_objective_resource");if(next<0||next>=STAGES||obj==-1||next>=GetEntProp(obj,Prop_Send,"m_iNumControlPoints"))return;bool opening=stage<0;maximumBudgetSeen=LifePeakAllocation(maximumBudgetSeen,Budget());int nextBudget=LifeNextAllocation(opening,lives.IntValue,carryFixed.BoolValue,carryLives.IntValue,maximumBudgetSeen);stage=next;if(!baseBudgetSet[stage]){baseBudget[stage]=nextBudget;baseBudgetSet[stage]=true;}maximumBudgetSeen=LifePeakAllocation(maximumBudgetSeen,Budget());defending=false;for(int a=1;a<=3;a++){buddyHasAttack[a]=false;buddyHasDefense[a]=false;}for(int i=1;i<=MaxClients;i++){hasPosition[i]=false;hasDefendPos[i]=false;}ResetBudget();SavePositions();RequestFrame(SpawnCaptureStage,stage);CreateTimer(0.5,SpawnCaptureLater,stage,TIMER_FLAG_NO_MAPCHANGE);PrintToChatAll("[战术] 进攻 %c：每单位独享 %d 次额外复活。",'A'+stage,Budget());LogMessage("STAGE_ENTER stage=%d budget=%d",stage,Budget());ReplayEvent("stage_enter");if(!opening)EnemyStageQueue(stage);else enemyStagePending=-1;}
int PointOwner(){int obj=FindEntityByClassname(-1,"ins_objective_resource");return obj!=-1&&stage>=0&&stage<STAGES?GetEntProp(obj,Prop_Data,"m_iOwningTeam",_,stage):0;}
void TrackPhase(){if(!active||recovering||waitingRetry||stage<0)return;bool counter=GameRules_GetProp("m_bCounterAttack")!=0;if(counter&&!defending){defending=true;for(int i=1;i<=MaxClients;i++)if(Unit(i)&&IsPlayerAlive(i)){GetClientAbsOrigin(i,defendPos[i]);GetClientEyeAngles(i,defendAngles[i]);hasDefendPos[i]=true;RememberBuddyPosition(i,true);}PrintToChatAll("[战术] 守住 %c；沿用各自剩余复活次数。",'A'+stage);LogMessage("DEFENSE_ENTER stage=%d budget=%d",stage,Budget());ReplayEvent("defense_enter");}if(defending&&PointOwner()==3){FailStage(true);return;}int next=CurrentStage();if(!counter&&next>=0&&next!=stage)NewStage(next);}
public void PointCaptured(Event e,const char[] name,bool dont){if(stageOn.BoolValue&&active&&!recovering&&!waitingRetry&&defending&&e.GetInt("team")==3&&e.GetInt("cp")==stage)FailStage(true);}
void EnsureRound(){int state=GameRules_GetProp("m_iGameState");if(stageOn.BoolValue&&!recovering&&!waitingRetry&&(state==3||state==4)&&CurrentStage()>=0){if(!roundInitialized)StartRound();else if(active&&stage<0)NewStage(CurrentStage());}}
public void RoundStart(Event e,const char[] name,bool dont){ReplayEvent("round_start");HoldRestore();LogMessage("ROUND_START state=%d target=%d restoring=%d waiting=%d",GameRules_GetProp("m_iGameState"),stage,recovering,waitingRetry);if(recovering||waitingRetry){retryRoundSeen=true;if(recovering){RestoreCaptureTime(true);restoreEpoch++;restoreScheduled=false;restoreStableSince=0.0;}}else{roundInitialized=false;active=false;for(int i=1;i<=MaxClients;i++)seenSpawn[i]=false;}StartRound();}
public void RoundBegin(Event e,const char[] name,bool dont){
    StartRound();
}
void StartRound(){
    if(recovering){active=true;disableVictory.IntValue=1;disableCA.IntValue=1;if(!restoreScheduled){restoreScheduled=true;CreateTimer(0.4,RestoreStep,restoreEpoch,TIMER_FLAG_NO_MAPCHANGE);}return;}
    if(roundInitialized||waitingRetry)return;
    SpawnHistoryReset();roundInitialized=true;active=true;waitingRetry=false;defending=false;roundBefore=GameRules_GetProp("m_iRoundPlayedCount");generation++;maximumBudgetSeen=0;for(int a=0;a<STAGES;a++){retries[a]=0;baseBudget[a]=0;baseBudgetSet[a]=false;}stage=-1;ResetBudget();for(int i=1;i<=MaxClients;i++){hasPosition[i]=false;hasDefendPos[i]=false;}if(stageOn.BoolValue)NewStage(CurrentStage());LogMessage("ROUND_INITIALIZED state=%d stage=%d",GameRules_GetProp("m_iGameState"),stage);
    #if defined LOCAL_LAN_TESTING
    if(fixtureMode)disableVictory.IntValue=1;
    #endif
}
public Action Damage(int victim,int &attacker,int &inflictor,float &damage,int &type){
    #if defined LOCAL_LAN_TESTING
    AiQaTargetBefore(victim);
    #endif
    ReplayBeforeDamage(victim);AiBenchmarkBeforeDamage(victim,attacker,type);
    AiCoverHit(victim,attacker,type);
    if(AiPlayerDamage(victim,attacker,inflictor)){damage=0.0;return Plugin_Handled;}
    #if defined LOCAL_LAN_TESTING
    if(testGuard&&Unit(victim)){damage=0.0;return Plugin_Changed;}
    #endif
    float multiplier=EnemyDamageMultiplier(victim,attacker,inflictor,type);Action changed=Plugin_Continue;if(multiplier!=1.0){damage*=multiplier;changed=Plugin_Changed;}
    EnsureRound();if(!stageOn.BoolValue||!active)return changed;
    if(recovering||waitingRetry){damage=0.0;return Plugin_Changed;}
    if(Unit(victim)&&damage>=float(GetClientHealth(victim)))disableVictory.IntValue=1;
    return changed;
}
public void Spawn(Event e,const char[] name,bool dont){int client=GetClientOfUserId(e.GetInt("userid"));if(client>0&&IsClientInGame(client)){AiClientReset(client);if(IsFakeClient(client))RequestFrame(LogBotSpawn,GetClientUserId(client));if(AiBuddy(client))AiBuddyQueueSupply(client);}if(!Unit(client))return;EnsureRound();JoinSpawn(client);seenSpawn[client]=true;respawnFailures[client]=0;char key[64];PlayerIdentity(client,key,sizeof(key));int count;if(ledger.GetValue(key,count))spent[client]=count;
    if(stageOn.BoolValue&&active&&!recovering&&!waitingRetry&&!GameRules_GetProp("m_bCounterAttack")&&CurrentStage()!=stage)NewStage(CurrentStage());
    if(!hasPosition[client]&&!recovering&&!waitingRetry)RequestFrame(SaveSpawn,GetClientUserId(client));
    if(Human(client)&&voteOn.BoolValue&&voteAuto.BoolValue&&!menuShown[client]){menuShown[client]=true;CreateTimer(2.0,WelcomeMenu,GetClientUserId(client),TIMER_FLAG_NO_MAPCHANGE);}ReplaySpawn(client);
}
public void SaveSpawn(any userid){int client=GetClientOfUserId(userid);if(Unit(client)&&IsPlayerAlive(client)&&!hasPosition[client]&&!recovering&&!waitingRetry){GetClientAbsOrigin(client,savedPos[client]);GetClientEyeAngles(client,savedAngles[client]);hasPosition[client]=true;SpawnRememberNative(client);RememberBuddyPosition(client,false);}}
public void Death(Event e,const char[] name,bool dont){int client=GetClientOfUserId(e.GetInt("userid")),attacker=GetClientOfUserId(e.GetInt("attacker"));
    ReplayDeath(e);AiDeathNotice(client,attacker);
    if(feedbackOn.BoolValue&&Human(attacker)&&client>0&&IsClientInGame(client)&&GetClientTeam(client)!=GetClientTeam(attacker)){
        if(killText.BoolValue)PrintToChat(attacker,"[击杀确认] %N",client);if(killSound.BoolValue)EmitSoundToClient(attacker,"buttons/button14.wav");
    }
    EnsureRound();if(!stageOn.BoolValue||!active||recovering||waitingRetry||!Unit(client))return;disableVictory.IntValue=1;
    if(spent[client]<Budget()&&spawnTimer[client]==null)spawnTimer[client]=CreateTimer(respawnDelay.FloatValue,AutoRespawn,GetClientUserId(client),TIMER_FLAG_NO_MAPCHANGE);
}
bool Spend(int client){if(!stageOn.BoolValue||!active)return true;if(!Unit(client)||recovering||waitingRetry||spent[client]>=Budget())return false;spent[client]++;Remember(client);LogMessage("LIFE_USED userid=%d stage=%d used=%d budget=%d",GetClientUserId(client),stage,spent[client],Budget());ReplayEvent("life_used",client);return true;}

public Action AutoRespawn(Handle timer,any userid){int client=GetClientOfUserId(userid);if(client==0)return Plugin_Stop;spawnTimer[client]=null;if(!Unit(client)||IsPlayerAlive(client)||!stageOn.BoolValue||!active||recovering||waitingRetry||spent[client]>=Budget())return Plugin_Stop;
    SDKCall(forceRespawn,client);
    if(IsPlayerAlive(client)){Spend(client);respawnFailures[client]=0;QueuePlacement(client);LogMessage("PERSONAL_RESPAWN userid=%d stage=%d remaining=%d",userid,stage,Budget()-spent[client]);ReplayEvent("personal_respawn",client);}
    else{respawnFailures[client]++;LogError("ForceRespawn did not spawn userid=%d attempt=%d",userid,respawnFailures[client]);if(respawnFailures[client]>=3)FailStage();}
    return Plugin_Stop;
}
void QueuePlacement(int client){DataPack data;CreateDataTimer(0.15,FinishPlacement,data,TIMER_FLAG_NO_MAPCHANGE);data.WriteCell(GetClientUserId(client));data.WriteCell(generation);}
public Action FinishPlacement(Handle timer,DataPack data){data.Reset();int client=GetClientOfUserId(data.ReadCell()),gen=data.ReadCell();if(gen!=generation||!Unit(client)||!IsPlayerAlive(client)||recovering||waitingRetry)return Plugin_Stop;ReturnToPosition(client);if(Human(client)){if(GetEntProp(client,Prop_Send,"m_iObserverMode")!=0)SetEntProp(client,Prop_Send,"m_iObserverMode",0);if(GetEntPropEnt(client,Prop_Send,"m_hObserverTarget")!=-1)SetEntPropEnt(client,Prop_Send,"m_hObserverTarget",-1);SetEntProp(client,Prop_Send,"m_bShouldDrawPlayerWhileUsingViewEntity",0);SetClientViewEntity(client,client);LogMessage("RESPAWN_VIEW_RESET userid=%d stage=%d",GetClientUserId(client),stage);ReplayPlacement(client);}return Plugin_Stop;}
public bool PositionFilter(int entity,int mask,any client){if(entity==client)return false;if(entity>0&&entity<=MaxClients)return IsClientInGame(entity)&&IsPlayerAlive(entity);return true;}
public bool FloorFilter(int entity,int mask,any client){return entity==0||entity>MaxClients;}
bool SafePosition(const float anchor[3],int client,float out[3]){float offsets[9][2]={{0.0,0.0},{48.0,0.0},{-48.0,0.0},{0.0,48.0},{0.0,-48.0},{48.0,48.0},{-48.0,48.0},{48.0,-48.0},{-48.0,-48.0}};float mins[3]={-14.0,-14.0,0.0},maxs[3]={14.0,14.0,72.0};for(int n=0;n<9;n++){out=anchor;out[0]+=offsets[n][0];out[1]+=offsets[n][1];if(n>0){float top[3],bottom[3],ground[3];top=out;bottom=out;top[2]+=24.0;bottom[2]-=64.0;Handle floor=TR_TraceRayFilterEx(top,bottom,MASK_PLAYERSOLID,RayType_EndPoint,FloorFilter,client);bool hit=TR_DidHit(floor);if(hit)TR_GetEndPosition(ground,floor);delete floor;if(!hit||FloatAbs(ground[2]-anchor[2])>32.0)continue;out[2]=ground[2]+1.0;}Handle hull=TR_TraceHullFilterEx(out,out,mins,maxs,MASK_PLAYERSOLID,PositionFilter,client);bool blocked=TR_DidHit(hull);delete hull;if(!blocked)return true;}return false;}
void ReturnToPosition(int client){if(IsFakeClient(client))LoadBuddyPositions(client);float pos[3],angles[3];bool found;if(defending&&hasDefendPos[client]){pos=defendPos[client];angles=defendAngles[client];found=true;}else if(hasPosition[client]){pos=savedPos[client];angles=savedAngles[client];found=true;}
    if(!found&&IsFakeClient(client))for(int i=1;i<=MaxClients;i++)if(Human(i)&&(defending?hasDefendPos[i]:hasPosition[i])){if(defending){pos=defendPos[i];angles=defendAngles[i];}else{pos=savedPos[i];angles=savedAngles[i];}found=true;break;}if(!found){LogMessage("SPAWN_POSITION_MISSING userid=%d stage=%d defense=%d",GetClientUserId(client),stage,defending);return;}
    float safe[3],velocity[3];if(SpawnChoosePosition(client,pos,angles,safe)){TeleportEntity(client,safe,angles,velocity);LogMessage("SPAWN_RETURN userid=%d fake=%d slot=%d stage=%d defense=%d pos=%.0f %.0f %.0f",GetClientUserId(client),IsFakeClient(client),buddySlot[client],stage,defending,safe[0],safe[1],safe[2]);}else LogMessage("SPAWN_POSITION_BLOCKED userid=%d stage=%d defense=%d",GetClientUserId(client),stage,defending);}
public Action Pulse(Handle timer){
    RestoreCaptureTime(false);
    EnsureRound();JoinPulse();EnemyStagePulse();
    if(GetGameTime()-lastBuddySync>=1.0){lastBuddySync=GetGameTime();SyncBuddies(false);}
    if(stageOn.BoolValue&&active&&!recovering&&!waitingRetry){TrackPhase();
        int humans,alive,canReturn;for(int i=1;i<=MaxClients;i++)if(Unit(i)&&seenSpawn[i]){if(Human(i)){humans++;if(IsPlayerAlive(i))alive++;else if(spawnTimer[i]!=null||spent[i]<Budget())canReturn++;}if(!IsPlayerAlive(i)&&spawnTimer[i]==null&&spent[i]<Budget()&&respawnFailures[i]<3)spawnTimer[i]=CreateTimer(respawnDelay.FloatValue,AutoRespawn,GetClientUserId(i),TIMER_FLAG_NO_MAPCHANGE);}
        if(humans>0&&alive==0){disableVictory.IntValue=1;if(canReturn==0)FailStage();}else if(alive>0)disableVictory.IntValue=0;
    }
    if(GetGameTime()-lastHud>=hudRefresh.FloatValue/1000.0){lastHud=GetGameTime();if(hudOn.BoolValue)for(int i=1;i<=MaxClients;i++)if(Human(i))DrawStatus(i);}
    #if defined LOCAL_LAN_TESTING
    if(fixtureMode&&active)disableVictory.IntValue=1;
    #endif
    return Plugin_Continue;
}
void FailStage(bool pointLost=false){if(stage<0||stage>=STAGES||recovering||waitingRetry||Humans()==0)return;CancelSpawns();if(retryLimit.IntValue>0&&retries[stage]>=retryLimit.IntValue){active=false;disableVictory.IntValue=0;int rules=FindEntityByClassname(-1,"ins_rulesproxy");if(rules!=-1){SetVariantInt(3);AcceptEntityInput(rules,"EndRound");}return;}
    bool wasDefense=defending||GameRules_GetProp("m_bCounterAttack")!=0;pointLost=pointLost||(wasDefense&&PointOwner()==3);if(wasDefense&&holdPoint>=0)HoldLock();
    waitingRetry=true;retryRoundSeen=false;nativeRoundEnded=false;retries[stage]++;maximumBudgetSeen=LifePeakAllocation(maximumBudgetSeen,Budget());disableVictory.IntValue=1;PrintToChatAll("[失败重试] %c 点第 %d 次失败重试：回到进攻开始；每单位补满 %d 次额外复活。",'A'+stage,retries[stage],Budget());LogMessage("STAGE_FAILED stage=%d retries=%d next_budget=%d target=attack point_lost=%d from_defense=%d",stage,retries[stage],Budget(),pointLost,wasDefense);ReplayFailure(pointLost,wasDefense);CreateTimer(retryDelay.FloatValue,RestartStage,generation,TIMER_FLAG_NO_MAPCHANGE);
}
void RestoreTemporaryRules(){disableCA.IntValue=savedCA;preround.IntValue=savedPreround;}
public Action RestartStage(Handle timer,any gen){if(gen!=generation||!waitingRetry)return Plugin_Stop;waitingRetry=false;recovering=true;restoreScheduled=false;restoreStableSince=0.0;restoreEpoch++;restoreDeadline=GetGameTime()+90.0;savedCA=disableCA.IntValue;savedPreround=preround.IntValue;disableCA.IntValue=1;preround.IntValue=0;
    // A native round_end already schedules its own next round. Do not queue a second restart.
    bool requestRestart=!retryRoundSeen&&!nativeRoundEnded&&GameRules_GetProp("m_iGameState")==4;
    LogMessage("STAGE_RESTART target=%d native_end=%d round_seen=%d request_restart=%d state=%d",stage,nativeRoundEnded,retryRoundSeen,requestRestart,GameRules_GetProp("m_iGameState"));if(requestRestart)ServerCommand("mp_restartround 1");ReplayEvent("stage_restart");StartRound();return Plugin_Stop;}
int PointFor(int idx){int obj=FindEntityByClassname(-1,"ins_objective_resource");if(obj==-1)return -1;float pos[3],at[3];GetEntPropVector(obj,Prop_Send,"m_vCPPositions",pos,idx);int ent=-1,best=-1;float dist=99999999.0;
    while((ent=FindEntityByClassname(ent,"point_controlpoint"))!=-1){GetEntPropVector(ent,Prop_Send,"m_vecOrigin",at);float d=GetVectorDistance(pos,at,true);if(d<dist){dist=d;best=ent;}}return dist<262144.0?best:-1;
}
void RestoreCaptureTime(bool force){if(boostedPoint<0)return;if(force||CurrentStage()!=boostedPoint||GameRules_GetProp("m_bCounterAttack")){int obj=FindEntityByClassname(-1,"ins_objective_resource");if(obj!=-1)SetEntPropFloat(obj,Prop_Data,"m_flCaptureTime",originalCaptureTime,boostedPoint);boostedPoint=-1;
    #if defined LOCAL_LAN_TESTING
    if(fixtureMode){FindConVar("simulate_capturezone_pointindex").IntValue=-1;FindConVar("simulate_capturezone_team0").IntValue=0;FindConVar("simulate_capturezone_team1").IntValue=0;}
    #endif
}}
bool CapturePosition(int zone,int cp,int actor,float out[3]){
    float origin[3],mins[3],maxs[3],marker[3],low[3],high[3];GetEntPropVector(zone,Prop_Send,"m_vecOrigin",origin);GetEntPropVector(zone,Prop_Send,"m_vecMins",mins);GetEntPropVector(zone,Prop_Send,"m_vecMaxs",maxs);GetEntPropVector(cp,Prop_Send,"m_vecOrigin",marker);for(int a=0;a<3;a++){low[a]=origin[a]+mins[a];high[a]=origin[a]+maxs[a];}
    // A brush's bounding-box centre can be inside a wall or outside its actual capture room.
    // Prefer the linked point marker, then search nearby floors within the zone bounds.
    float offsets[9][2]={{0.0,0.0},{48.0,0.0},{-48.0,0.0},{0.0,48.0},{0.0,-48.0},{96.0,0.0},{-96.0,0.0},{0.0,96.0},{0.0,-96.0}};
    for(int height=0;height<3;height++)for(int n=0;n<10;n++){float top[3],bottom[3],ground[3],safe[3];top=marker;if(n==9){top[0]=(low[0]+high[0])*0.5;top[1]=(low[1]+high[1])*0.5;}else{top[0]+=offsets[n][0];top[1]+=offsets[n][1];}for(int a=0;a<2;a++){if(top[a]<low[a]+16.0)top[a]=low[a]+16.0;if(top[a]>high[a]-16.0)top[a]=high[a]-16.0;}top[2]=height==0?marker[2]+32.0:(height==1?high[2]-2.0:marker[2]-32.0);if(top[2]>high[2]-2.0)top[2]=high[2]-2.0;if(top[2]<low[2]+2.0)top[2]=low[2]+2.0;bottom=top;bottom[2]=low[2]-72.0;
        Handle floor=TR_TraceRayFilterEx(top,bottom,MASK_PLAYERSOLID,RayType_EndPoint,FloorFilter,actor);bool hit=TR_DidHit(floor)&&!TR_StartSolid(floor);if(hit)TR_GetEndPosition(ground,floor);delete floor;if(!hit)continue;ground[2]+=2.0;if(!SafePosition(ground,actor,safe))continue;if(safe[0]<low[0]||safe[0]>high[0]||safe[1]<low[1]||safe[1]>high[1]||safe[2]+36.0<low[2]||safe[2]>high[2])continue;out=safe;return true;
    }return false;
}
bool AdvanceObjective(){
    if(GameRules_GetProp("m_iGameState")!=4||GameRules_GetProp("m_bCounterAttack"))return false;
    int next=CurrentStage();if(next<0||next>=STAGES)return false;int cp=PointFor(next),obj=FindEntityByClassname(-1,"ins_objective_resource");if(cp==-1||obj==-1)return false;
    int actor;for(int i=1;i<=MaxClients;i++)if(Unit(i)){if(!IsPlayerAlive(i))SDKCall(forceRespawn,i);if(IsPlayerAlive(i)){actor=i;break;}}if(actor==0)return false;
    for(int i=1;i<=MaxClients;i++)if(IsClientInGame(i)&&IsFakeClient(i)&&GetClientTeam(i)==3&&IsPlayerAlive(i))ForcePlayerSuicide(i);
    char cpName[128],linked[128];GetEntPropString(cp,Prop_Data,"m_iName",cpName,sizeof(cpName));int entity=-1;
    while((entity=FindEntityByClassname(entity,"obj_weapon_cache"))!=-1){GetEntPropString(entity,Prop_Data,"m_iszControlPoint",linked,sizeof(linked));if(StrEqual(linked,cpName,false)){SDKHooks_TakeDamage(entity,actor,actor,100000.0,DMG_BLAST);LogMessage("RESTORE_CACHE point=%d entity=%d",next,entity);return true;}}
    entity=-1;
    while((entity=FindEntityByClassname(entity,"trigger_capture_zone"))!=-1){GetEntPropString(entity,Prop_Data,"m_iszCapPointName",linked,sizeof(linked));if(!StrEqual(linked,cpName,false))continue;
        if(boostedPoint!=next){RestoreCaptureTime(true);boostedPoint=next;originalCaptureTime=GetEntPropFloat(obj,Prop_Data,"m_flCaptureTime",next);SetEntPropFloat(obj,Prop_Data,"m_flCaptureTime",0.1,next);}
        SetEntProp(obj,Prop_Send,"m_bSecurityLocked",0,1,next);AcceptEntityInput(entity,"Enable");
        if(GetEntProp(obj,Prop_Data,"m_iOwningTeam",_,next)==2){SetVariantInt(3);AcceptEntityInput(cp,"SetOwner");}
        float pos[3];if(!CapturePosition(entity,cp,actor,pos)){LogError("RESTORE_CAPTURE_POSITION_MISSING point=%d zone=%d",next,entity);return false;}
        TeleportEntity(actor,pos,NULL_VECTOR,NULL_VECTOR);
        #if defined LOCAL_LAN_TESTING
        // The engine excludes Security bots from human capture counts. Simulate only occupancy,
        // retaining native capture events, objective IO and spawn-zone transitions in headless QA.
        if(fixtureMode){FindConVar("simulate_capturezone_pointindex").IntValue=next;FindConVar("simulate_capturezone_team0").IntValue=1;FindConVar("simulate_capturezone_team1").IntValue=0;}
        #endif
        LogMessage("RESTORE_CAPTURE point=%d zone=%d owner=%d at=%.0f %.0f %.0f",next,entity,GetEntProp(obj,Prop_Data,"m_iOwningTeam",_,next),pos[0],pos[1],pos[2]);return true;
    }
    return false;
}
public Action RestoreStep(Handle timer,any epoch){if(!recovering||epoch!=restoreEpoch)return Plugin_Stop;int next=CurrentStage();bool counter=GameRules_GetProp("m_bCounterAttack")!=0;
    if((!retryRoundSeen||GameRules_GetProp("m_iGameState")!=4)&&GetGameTime()<restoreDeadline){restoreStableSince=0.0;CreateTimer(0.25,RestoreStep,epoch,TIMER_FLAG_NO_MAPCHANGE);return Plugin_Stop;}
    if(retryRoundSeen&&GameRules_GetProp("m_iGameState")==4&&next==stage&&!counter&&PointOwner()!=2){
        // Allow native objective/spawn-zone changes to finish before returning players.
        if(restoreStableSince==0.0)restoreStableSince=GetGameTime();if(GetGameTime()-restoreStableSince<1.0){CreateTimer(0.25,RestoreStep,epoch,TIMER_FLAG_NO_MAPCHANGE);return Plugin_Stop;}
        RestoreCaptureTime(true);recovering=false;restoreScheduled=false;roundInitialized=true;defending=false;RestoreTemporaryRules();GameRules_SetProp("m_iRoundPlayedCount",roundBefore);ResetBudget();
        for(int i=1;i<=MaxClients;i++)if(Unit(i)){if(!IsPlayerAlive(i))SDKCall(forceRespawn,i);if(IsPlayerAlive(i))QueuePlacement(i);}
        disableVictory.IntValue=0;ReplayEvent("stage_restored");LogMessage("STAGE_RESTORED stage=%d phase=attack retries=%d budget=%d",stage,retries[stage],Budget());PrintToChatAll("[阶段重试] 已回到 %c 点进攻开始；每单位 %d 次额外复活。",'A'+stage,Budget());return Plugin_Stop;
    }
    restoreStableSince=0.0;if(GetGameTime()>=restoreDeadline||next>stage){RestoreCaptureTime(true);recovering=false;active=false;RestoreTemporaryRules();disableVictory.IntValue=0;LogError("STAGE_RESTORE_FAILED target=%d actual=%d phase=attack",stage,next);PrintToChatAll("[战术] 当前地图阶段恢复失败，本次未计为成功恢复。请退出本局查看诊断记录。");return Plugin_Stop;}
    if(next>=0&&!counter)AdvanceObjective();CreateTimer(0.25,RestoreStep,epoch,TIMER_FLAG_NO_MAPCHANGE);return Plugin_Stop;
}
void Bar(int current,int maximum,char[] buffer,int size){strcopy(buffer,size,"[");int count=maximum>0?RoundToNearest(float(current)*10.0/float(maximum)):0;if(count<0)count=0;if(count>10)count=10;for(int i=0;i<10;i++)StrCat(buffer,size,i<count?"=":".");StrCat(buffer,size,"]");}
bool GearIn(int id,ConVar list){char csv[512],value[20];list.GetString(csv,sizeof(csv));Format(csv,sizeof(csv),",%s,",csv);Format(value,sizeof(value),",%d,",id);return StrContains(csv,value)!=-1;}
void BuildStatus(int client,char[] text,int size,bool compact=false){text[0]=0;char bar[64];if(healthOn.BoolValue){int hp=IsPlayerAlive(client)?GetClientHealth(client):0;int maximum=GetEntProp(client,Prop_Data,"m_iMaxHealth");Bar(hp,maximum,bar,sizeof(bar));if(compact)Format(text,size,"HP %d\n",hp);else Format(text,size,"HP %s %d\n",bar,hp);}
    if(armorOn.BoolValue){char type[32]="无护甲";for(int a=0;a<7;a++){int gear=GetEntProp(client,Prop_Send,"m_iMyGear",_,a);if(GearIn(gear,armorHeavy)){strcopy(type,sizeof(type),"重型护甲");break;}if(GearIn(gear,armorLight))strcopy(type,sizeof(type),"轻型护甲");}Format(text,size,"%s护甲：%s\n",text,type);}
    if(enemiesOn.BoolValue){int count;for(int i=1;i<=MaxClients;i++)if(IsClientInGame(i)&&GetClientTeam(i)==3&&IsPlayerAlive(i))count++;Format(text,size,"%s存活敌人：%d%s\n",text,count,!compact&&GameRules_GetProp("m_bCounterAttack")?"（反击中）":"");}
    if(stageOn.BoolValue&&stage>=0){int remaining=Budget()-spent[client];if(remaining<0)remaining=0;Format(text,size,"%s剩余复活：%d / %d%s",text,remaining,Budget(),spawnTimer[client]!=null?"（等待重生）":"");}else Format(text,size,"%s剩余复活：%s",text,stageOn.BoolValue?"等待阶段开始":"未启用");
    if(progressOn.BoolValue){int current=stageOn.BoolValue?stage:CurrentStage();if(current>=0&&current<STAGES){int total;for(int a=0;a<STAGES;a++)total+=retries[a];Format(text,size,"%s\n目标 %c：%s",text,'A'+current,waitingRetry||recovering?"回退进攻":(defending||GameRules_GetProp("m_bCounterAttack")?"守点":"进攻"));if(stageOn.BoolValue&&holdPoint==current)HoldAppendStatus(text,size,compact);if(stageOn.BoolValue)Format(text,size,"%s\n失败重试 本点%d / 全图%d",text,retries[current],total);}else StrCat(text,size,"\n等待任务开始");}
}
// The native HintText reader accepts at most 254 UTF-8 payload bytes.
void StatusText(int client,char[] text,int size){BuildStatus(client,text,size);if(strlen(text)>254)BuildStatus(client,text,size,true);}
void DrawStatus(int client){char text[512];StatusText(client,text,sizeof(text));char position[16];hudPosition.GetString(position,sizeof(position));if(StrEqual(position,"center"))PrintCenterText(client,"%s",text);else PrintHintText(client,"%s",text);}
public Action ShowStatus(int client,int args){if(client>0&&Human(client))DrawStatus(client);return Plugin_Handled;}
public void RoundEnd(Event e,const char[] name,bool dont){ReplayRoundEnd(e);AiLogStats();LogMessage("ROUND_END event_winner=%d native_winner=%d reason=%d stage=%d active=%d restoring=%d waiting=%d defense=%d owner=%d humans=%d",e.GetInt("winner"),GameRules_GetProp("m_iWinningTeam"),e.GetInt("reason"),stage,active,recovering,waitingRetry,defending,PointOwner(),Humans());if(recovering||waitingRetry){nativeRoundEnded=true;return;}bool won=e.GetInt("winner")==2||GameRules_GetProp("m_iWinningTeam")==2;if(stageOn.BoolValue&&active&&stage>=0&&!won&&Humans()>0&&(retryLimit.IntValue==0||retries[stage]<retryLimit.IntValue)){FailStage(defending&&PointOwner()==3);nativeRoundEnded=true;return;}active=false;CancelSpawns();disableVictory.IntValue=0;if(!stageOn.BoolValue||!summaryOn.BoolValue)return;
    char line[256],map[128],path[PLATFORM_MAX_PATH],time[40];GetCurrentMap(map,sizeof(map));FormatTime(time,sizeof(time),"%Y%m%d-%H%M%S");BuildPath(Path_SM,path,sizeof(path),"data/tactical-reports");CreateDirectory(path,511);Format(path,sizeof(path),"%s/%s-%s.txt",path,time,map);File file=OpenFile(path,"w");int total;
    Panel panel=new Panel();panel.SetTitle("本局阶段重试统计");if(file!=null)file.WriteLine("地图 %s / 获胜方 %d",map,e.GetInt("winner"));
    for(int a=0;a<=stage&&a<STAGES;a++){Format(line,sizeof(line),"目标 %c：失败重试 %d 次",'A'+a,retries[a]);panel.DrawText(line);PrintToChatAll("[结算] %s",line);if(file!=null)file.WriteLine("%s",line);total+=retries[a];}
    Format(line,sizeof(line),"合计：%d 次阶段重试",total);panel.DrawText(line);panel.DrawItem("关闭");PrintToChatAll("[结算] %s",line);if(file!=null){file.WriteLine("%s",line);delete file;}for(int i=1;i<=MaxClients;i++)if(Human(i))panel.Send(i,ClosePanel,25);delete panel;LogMessage("MATCH_SUMMARY stage=%d total_retries=%d report=%s",stage,total,path);
}
public int ClosePanel(Menu menu,MenuAction action,int client,int selection){return 0;}
public Action Diagnostics(int args){char map[128];GetCurrentMap(map,sizeof(map));PrintToServer("TACTICAL map=%s stage=%d active=%d restoring=%d waiting=%d budget=%d retry=%d state=%d round=%d counter=%d native_point=%d hudmsg=%d guard=%d",map,stage,active,recovering,waitingRetry,Budget(),stage>=0?retries[stage]:0,GameRules_GetProp("m_iGameState"),GameRules_GetProp("m_iRoundPlayedCount"),GameRules_GetProp("m_bCounterAttack"),CurrentStage(),GetUserMessageId("HudMsg"),testGuard);for(int i=1;i<=MaxClients;i++)if(IsClientInGame(i))PrintToServer("PLAYER %d fake=%d team=%d alive=%d HP=%d armor=%d used=%d pending=%d",i,IsFakeClient(i),GetClientTeam(i),IsPlayerAlive(i),GetClientHealth(i),GetEntProp(i,Prop_Data,"m_ArmorValue"),spent[i],spawnTimer[i]!=null);int obj=FindEntityByClassname(-1,"ins_objective_resource");if(obj!=-1)for(int a=0;a<GetEntProp(obj,Prop_Send,"m_iNumControlPoints");a++)PrintToServer("POINT %d type=%d owner=%d capteam=%d percent=%.3f time=%.1f",a,GetEntProp(obj,Prop_Send,"m_iObjectType",_,a),GetEntProp(obj,Prop_Data,"m_iOwningTeam",_,a),GetEntProp(obj,Prop_Data,"m_iCappingTeam",_,a),GetEntPropFloat(obj,Prop_Data,"m_flCapPercentages",a),GetEntPropFloat(obj,Prop_Data,"m_flCaptureTime",a));return Plugin_Handled;}
#if defined LOCAL_LAN_TESTING
public Action TestWipe(int args){for(int i=1;i<=MaxClients;i++)if(Unit(i)&&IsPlayerAlive(i))ForcePlayerSuicide(i);return Plugin_Handled;}
public Action TestAdvance(int args){char value[16];int boundary=STAGES;if(args>0){GetCmdArg(1,value,sizeof(value));boundary=StringToInt(value);}int before=CurrentStage();bool advanced=before>=0&&before<boundary&&AdvanceObjective();PrintToServer("TEST advance=%d before=%d boundary=%d",advanced,before,boundary);return Plugin_Handled;}
public Action TestGuard(int args){char value[8];GetCmdArg(1,value,sizeof(value));testGuard=StringToInt(value)!=0;PrintToServer("TEST_GUARD enabled=%d",testGuard);return Plugin_Handled;}
public Action TestFailure(int args){char value[8];GetCmdArg(1,value,sizeof(value));FailStage(StringToInt(value)!=0);return Plugin_Handled;}
public Action TestNativeEnd(int args){int rules=FindEntityByClassname(-1,"ins_rulesproxy");if(rules!=-1){SetVariantInt(3);AcceptEntityInput(rules,"EndRound");}return Plugin_Handled;}
public Action TestOpenVote(int args){for(int i=1;i<=MaxClients;i++)if(Human(i))FakeClientCommand(i,"callvote");return Plugin_Handled;}
public Action TestHumanDeath(int args){for(int i=1;i<=MaxClients;i++)if(Human(i)&&IsPlayerAlive(i))ForcePlayerSuicide(i);return Plugin_Handled;}
public Action TestLost(int args){int cp=PointFor(stage);if(cp!=-1){SetVariantInt(3);AcceptEntityInput(cp,"SetOwner");}return Plugin_Handled;}
public Action TestVote(int args){char issue[64],value[64];GetCmdArg(1,issue,sizeof(issue));GetCmdArg(2,value,sizeof(value));for(int i=1;i<=MaxClients;i++)if(Human(i))FakeClientCommand(i,"callvote %s %s",issue,value);return Plugin_Handled;}
public Action TestYes(int args){for(int i=1;i<=MaxClients;i++)if(Human(i)){FakeClientCommand(i,"vote Yes");FakeClientCommand(i,"menuselect 1");}return Plugin_Handled;}
public Action TestHost(int args){for(int i=1;i<=MaxClients;i++)if(Human(i))PrintToServer("VOTEHOST client=%d recognized=%d unlimited=%d first=%d second=%d others_cooldown=%d",i,IsHost(i),hostUnlimited.BoolValue,AllowVoteRequest(i,true),AllowVoteRequest(i,true),voteCooldown.IntValue);return Plugin_Handled;}
public Action TestAttackAnchor(int args){if(args!=4)return Plugin_Handled;char value[48];GetCmdArg(1,value,sizeof(value));if(StringToInt(value)!=stage)return Plugin_Handled;float pos[3];for(int a=0;a<3;a++){GetCmdArg(a+2,value,sizeof(value));if(StringToFloatEx(value,pos[a])==0||FloatAbs(pos[a])>65536.0)return Plugin_Handled;}for(int i=1;i<=MaxClients;i++)if(Human(i)){savedPos[i]=pos;hasPosition[i]=true;}PrintToServer("TEST_ATTACK_ANCHOR stage=%d pos=%.0f %.0f %.0f",stage,pos[0],pos[1],pos[2]);return Plugin_Handled;}
#endif
public void LogBotSpawn(any userid){int client=GetClientOfUserId(userid);if(client>0&&IsClientInGame(client)&&IsPlayerAlive(client)){float pos[3];GetClientAbsOrigin(client,pos);LogMessage("BOT_SPAWN userid=%d team=%d slot=%d native_point=%d target=%d restoring=%d defense=%d pos=%.0f %.0f %.0f",userid,GetClientTeam(client),buddySlot[client],CurrentStage(),stage,recovering,GameRules_GetProp("m_bCounterAttack"),pos[0],pos[1],pos[2]);}}
public Action SpawnGeometry(int args){int entity=-1;float pos[3];char name[128];while((entity=FindEntityByClassname(entity,"ins_spawnzone"))!=-1){GetEntPropVector(entity,Prop_Data,"m_vecAbsOrigin",pos);GetEntPropString(entity,Prop_Data,"m_iName",name,sizeof(name));PrintToServer("SPAWNZONE entity=%d name=%s team=%d disabled=%d pos=%.0f %.0f %.0f",entity,name,GetEntProp(entity,Prop_Data,"m_iTeamNum"),GetEntProp(entity,Prop_Data,"m_bDisabled"),pos[0],pos[1],pos[2]);}for(int i=1;i<=MaxClients;i++)if(IsClientInGame(i)&&IsPlayerAlive(i)){GetClientAbsOrigin(i,pos);PrintToServer("UNIT_POSITION unit=%d team=%d fake=%d slot=%d pos=%.0f %.0f %.0f",i,GetClientTeam(i),IsFakeClient(i),buddySlot[i],pos[0],pos[1],pos[2]);}return Plugin_Handled;}
public Action Geometry(int args){char name[128],linked[128];float pos[3];int entity=-1;while((entity=FindEntityByClassname(entity,"point_controlpoint"))!=-1){GetEntPropString(entity,Prop_Data,"m_iName",name,sizeof(name));GetEntPropVector(entity,Prop_Send,"m_vecOrigin",pos);PrintToServer("GEOMETRY cp=%d name=%s pos=%.0f %.0f %.0f",entity,name,pos[0],pos[1],pos[2]);}entity=-1;while((entity=FindEntityByClassname(entity,"trigger_capture_zone"))!=-1){GetEntPropString(entity,Prop_Data,"m_iName",name,sizeof(name));GetEntPropString(entity,Prop_Data,"m_iszCapPointName",linked,sizeof(linked));PrintToServer("GEOMETRY zone=%d name=%s link=%s",entity,name,linked);}entity=-1;while((entity=FindEntityByClassname(entity,"obj_weapon_cache"))!=-1){GetEntPropString(entity,Prop_Data,"m_iszControlPoint",linked,sizeof(linked));PrintToServer("GEOMETRY cache=%d link=%s health=%d",entity,linked,GetEntProp(entity,Prop_Data,"m_iHealth"));}int obj=FindEntityByClassname(-1,"ins_objective_resource");for(int a=0;obj!=-1&&a<GetEntProp(obj,Prop_Send,"m_iNumControlPoints");a++){GetEntPropVector(obj,Prop_Send,"m_vCPPositions",pos,a);int cp=PointFor(a);if(cp!=-1)GetEntPropString(cp,Prop_Data,"m_iName",name,sizeof(name));PrintToServer("GEOMETRY resource=%d cp=%d name=%s pos=%.0f %.0f %.0f",a,cp,name,pos[0],pos[1],pos[2]);}return Plugin_Handled;}
int Humans(){int count;for(int i=1;i<=MaxClients;i++)if(Human(i))count++;return count;}
int FriendlyBots(){int count;for(int i=1;i<=MaxClients;i++)if(IsClientInGame(i)&&IsFakeClient(i)&&GetClientTeam(i)==2&&!Human(i))count++;return count;}
int FreeBuddySlot(){for(int id=1;id<=3;id++){bool used;for(int i=1;i<=MaxClients;i++)if(IsClientInGame(i)&&buddySlot[i]==id&&GetClientTeam(i)==2)used=true;if(!used)return id;}return 0;}
void SyncBuddies(bool force){
    if(!force&&Humans()==0){
        #if defined LOCAL_LAN_TESTING
        if(!fixtureMode)return;
        #else
        return;
        #endif
    }
    int target=SquadBuddyAllowance(friendlyTarget.IntValue,SquadHumans()),count=FriendlyBots();
    for(int i=1;i<=MaxClients;i++)if(IsClientInGame(i)&&IsFakeClient(i)&&GetClientTeam(i)==2&&!Human(i)&&buddySlot[i]==0){buddySlot[i]=FreeBuddySlot();if(buddySlot[i]>0)RequestFrame(ClaimBuddy,GetClientUserId(i));}
    for(int i=MaxClients;i>=1&&count>target;i--)if(IsClientInGame(i)&&IsFakeClient(i)&&GetClientTeam(i)==2&&!Human(i)){Remember(i);KickClientEx(i,"AI teammate yields a squad slot");count--;}
    if(count>=target||pendingBuddySlot>0)return;
    int slot=FreeBuddySlot();if(slot==0)return;
    pendingBuddySlot=slot;
    ServerCommand("ins_bot_add");ServerExecute();
}
public void ClaimBuddy(any userid){int client=GetClientOfUserId(userid);if(client==0||!IsClientInGame(client)||!IsFakeClient(client)||buddySlot[client]<1)return;if(FriendlyBots()+(GetClientTeam(client)==2?0:1)>SquadBuddyAllowance(friendlyTarget.IntValue,SquadHumans())){KickClient(client,"AI teammate yields a squad slot");return;}if(GetClientTeam(client)!=2)ChangeClientTeam(client,2);AiClientReset(client);LoadBuddyPositions(client);char key[32];PlayerIdentity(client,key,sizeof(key));int used;bool known=ledger.GetValue(key,used);if(known)spent[client]=used;if(!stageOn.BoolValue||!known||spent[client]<Budget()){if(!IsPlayerAlive(client))SDKCall(forceRespawn,client);seenSpawn[client]=IsPlayerAlive(client);if(seenSpawn[client]&&!recovering)ReturnToPosition(client);}AiBuddyQueueSupply(client);LogMessage("FRIENDLY_ADDED unit=%d slot=%d team=%d alive=%d used=%d",client,buddySlot[client],GetClientTeam(client),IsPlayerAlive(client),spent[client]);}
public Action SetFriendly(int args){char value[16];GetCmdArg(1,value,sizeof(value));int count=StringToInt(value);if(args!=1||count<0||count>MAX_FRIENDLY_BOTS){PrintToServer("Usage: sm_tactical_set_friendly 0..2");return Plugin_Handled;}friendlyTarget.IntValue=count;SyncBuddies(true);PrintToServer("FRIENDLY target=%d actual=%d",friendlyTarget.IntValue,FriendlyBots());return Plugin_Handled;}
#if defined LOCAL_LAN_TESTING
public Action TestFixture(int args){for(int i=1;i<=MaxClients;i++)if(IsClientInGame(i)&&!IsFakeClient(i)){PrintToServer("Test fixture refused while humans are connected");return Plugin_Handled;}char value[8];GetCmdArg(1,value,sizeof(value));fixtureMode=StringToInt(value)!=0;
    #if defined LOCAL_LAN_TESTING
    if(fixtureMode){friendlyTarget.IntValue=1;SyncBuddies(true);}
    #endif
    PrintToServer("TEST_FIXTURE enabled=%d native_state=%d",fixtureMode,GameRules_GetProp("m_iGameState"));return Plugin_Handled;}
#endif
public Action WelcomeMenu(Handle timer,any userid){int client=GetClientOfUserId(userid);if(Human(client)&&voteOn.BoolValue)OpenMenu(client);return Plugin_Stop;}
public Action ShowMenu(int client,int args){if(Human(client))OpenMenu(client);return Plugin_Handled;}
void OpenMenu(int client){
    Menu menu=new Menu(MainMenu);menu.SetTitle("战术设置 / Tactical settings\n友军 / Teammates: %d → %d",FriendlyBots(),friendlyTarget.IntValue);
    menu.AddItem("add","增加队友 / Add teammate",voteOn.BoolValue&&friendlyTarget.IntValue<MAX_FRIENDLY_BOTS?ITEMDRAW_DEFAULT:ITEMDRAW_DISABLED);
    menu.AddItem("remove","减少队友 / Remove teammate",voteOn.BoolValue&&friendlyTarget.IntValue>0?ITEMDRAW_DEFAULT:ITEMDRAW_DISABLED);
    menu.AddItem("difficulty","枪法 / Shooting (0–10)",voteOn.BoolValue?ITEMDRAW_DEFAULT:ITEMDRAW_DISABLED);
    menu.AddItem("tactics","战术 / Tactics (0–6)",voteOn.BoolValue?ITEMDRAW_DEFAULT:ITEMDRAW_DISABLED);
    menu.AddItem("count","敌人数 / Enemies (5–35)",voteOn.BoolValue?ITEMDRAW_DEFAULT:ITEMDRAW_DISABLED);
    menu.AddItem("lives","复活次数 / Remaining lives");menu.AddItem("close","关闭 / Close");menu.Display(client,30);
}
public int MainMenu(Menu menu,MenuAction action,int client,int selection){
    if(action==MenuAction_End)delete menu;
    else if(action==MenuAction_Select&&Human(client)){char item[32];menu.GetItem(selection,item,sizeof(item));if(StrEqual(item,"add"))StartVote(client,1);else if(StrEqual(item,"remove"))StartVote(client,-1);else if(StrEqual(item,"difficulty"))OpenAiChoices(client,true);else if(StrEqual(item,"tactics"))OpenTacticsChoices(client);else if(StrEqual(item,"count"))OpenAiChoices(client,false);else if(StrEqual(item,"lives")){for(int i=1;i<=MaxClients;i++)if(Unit(i))PrintToChat(client,"[复活 / Lives] %N: %d / %d",i,Budget()-spent[i],Budget());OpenMenu(client);}}
    return 0;
}
void StartVote(int client,int delta){
    if(delta>0&&FriendlyBots()>=SquadBuddyAllowance(MAX_FRIENDLY_BOTS,SquadHumans())){PrintToChat(client,"[小队 / Squad] 已满 / Full: 4 humans + bots maximum.");return;}
    BeginSettingVote(client,0,friendlyTarget.IntValue+delta);
}
void OpenAiChoices(int client,bool difficulty){
    if(!voteOn.BoolValue)return;Menu menu=new Menu(AiChoice);menu.SetTitle(difficulty?"枪法 / Shooting 0–10\n战术不变 / Tactics unchanged":"敌人数 / Enemy count\n下一回合生效 / Next round");char key[20],label[64];
    if(difficulty){for(int n=0;n<=10;n++){Format(key,sizeof(key),"difficulty:%d",n);Format(label,sizeof(label),"%d / %s",n,aiVoteLabels[n]);menu.AddItem(key,label);}}
    else for(int n=5;n<=35;n+=5){Format(key,sizeof(key),"count:%d",n);Format(label,sizeof(label),"%d 敌人 / enemies",n);menu.AddItem(key,label);}
    menu.Display(client,30);
}
void OpenTacticsChoices(int client){
    if(!voteOn.BoolValue)return;Menu menu=new Menu(AiChoice);menu.SetTitle("战术 / Tactics 0–6\n枪法不变 / Shooting stays %d",aiTier.IntValue);char key[20],label[64];
    char names[7][64]={"新手 / Beginner","入门 / Entry","简单 / Easy","正常 / Normal","略好 / Skilled","稍难 / Challenging","高级配合 / Advanced teamwork"};for(int n=4;n<=10;n++){Format(key,sizeof(key),"tactics:%d",n);Format(label,sizeof(label),"%d / %s",n-4,names[n-4]);menu.AddItem(key,label);}menu.Display(client,30);
}
public int AiChoice(Menu menu,MenuAction action,int client,int selection){
    if(action==MenuAction_End)delete menu;else if(action==MenuAction_Select&&Human(client)){char item[20],parts[2][20];menu.GetItem(selection,item,sizeof(item));if(ExplodeString(item,":",parts,2,20)==2)BeginSettingVote(client,StrEqual(parts[0],"difficulty")?1:StrEqual(parts[0],"tactics")?3:2,StringToInt(parts[1]));}return 0;
}
void BeginSettingVote(int client,int kind,int value){
    if(!voteOn.BoolValue)return;
    if(IsVoteInProgress()||NativeVoteBusy()){PrintToChat(client,"[投票 / Vote] 请等待当前投票 / Wait for the current vote.");return;}
    if(kind<0||kind>3||(kind==0&&(value<0||value>MAX_FRIENDLY_BOTS))||(kind==1&&(value<0||value>10))||(kind==2&&(value<5||value>35||value%5!=0))||(kind==3&&(value<4||value>10)))return;
    if(!AllowVoteRequest(client,true)){PrintToChat(client,"[投票 / Vote] 请稍候 / Cooldown active.");return;}
    voteKind=kind;voteTarget=value;
    int players[MAXPLAYERS];voteEligible=0;for(int i=1;i<=MaxClients;i++)if(Human(i))players[voteEligible++]=i;
    Menu menu=new Menu(BuddyVote);if(kind==0)menu.SetTitle("友军数量 / Teammates: %d?",voteTarget);else if(kind==1||kind==3){bool reload=kind==3&&aiLayer.BoolValue&&AiTacticalDifficulty()<4;menu.SetTitle("%s: %d?%s",kind==1?"枪法 / Shooting":"战术 / Tactics",kind==3?voteTarget-4:voteTarget,reload?"\n重新载入本图 / RELOAD MAP":"");}else menu.SetTitle("敌人数 / Enemies: %d?\n下一回合 / Next round",voteTarget);menu.AddItem("yes","赞成 / Yes");menu.AddItem("no","反对 / No");menu.ExitButton=false;
    if(menu.DisplayVote(players,voteEligible,voteSeconds.IntValue)){PrintToChatAll("[投票 / Vote] %N: %s → %d (真人计票 / humans only)",client,kind==0?"友军 / teammates":kind==1?"枪法 / shooting":kind==3?"战术 / tactics":"敌人 / enemies",kind==3?voteTarget-4:voteTarget);}else{delete menu;PrintToChat(client,"[投票 / Vote] 无法显示 / Could not open menu.");}
}
public int BuddyVote(Menu menu,MenuAction action,int param1,int param2){
    if(action==MenuAction_End)delete menu;
    else if(action==MenuAction_VoteEnd){int votes,total;GetMenuVoteInfo(param2,votes,total);if(param1==0&&votes>voteEligible/2){if(voteKind==0){friendlyTarget.IntValue=voteTarget;SyncBuddies(false);PrintToChatAll("[通过 / Passed] 友军 / Teammates: %d.",voteTarget);}else if(voteKind==1){AiVoteDifficulty(voteTarget);}else if(voteKind==3){AiVoteDifficulty(voteTarget,true);}else{char names[4][48]={"ins_bot_count_checkpoint","ins_bot_count_checkpoint_min","ins_bot_count_checkpoint_max","ins_bot_count_checkpoint_default"};for(int a=0;a<4;a++)FindConVar(names[a]).IntValue=voteTarget;PrintToChatAll("[通过 / Passed] 敌人 / Enemies: %d (下一回合 / next round).",voteTarget);}LogMessage("SETTING_VOTE_PASS kind=%d target=%d yes=%d eligible=%d",voteKind,voteTarget,votes,voteEligible);}else PrintToChatAll("[未通过 / Failed] 需要真人过半赞成 / Human majority required.");}
    else if(action==MenuAction_VoteCancel)PrintToChatAll("[投票 / Vote] 已取消或无人投票 / Cancelled or no votes.");
    return 0;
}
bool NativeVoteBusy(){int controller=FindEntityByClassname(-1,"vote_controller");return controller!=-1&&HasEntProp(controller,Prop_Send,"m_iActiveIssueIndex")&&GetEntProp(controller,Prop_Send,"m_iActiveIssueIndex")>=0;}
public Action CallVote(int client,const char[] command,int argc){if(client<1||argc==0)return Plugin_Continue;char issue[64];GetCmdArg(1,issue,sizeof(issue));if(StrEqual(issue,"LocalBotTactics",false)){if(Human(client))OpenTacticsChoices(client);return Plugin_Handled;}if(StrEqual(issue,"LocalAiPreset",false)){if(Human(client))OpenAiChoices(client,true);return Plugin_Handled;}if(StrEqual(issue,"LocalBotDifficulty",false)||StrEqual(issue,"LocalBotCount",false)){if(Human(client))OpenAiChoices(client,StrEqual(issue,"LocalBotDifficulty",false));return Plugin_Handled;}int delta=StrEqual(issue,"AddFriendlyAI",false)?1:StrEqual(issue,"RemoveFriendlyAI",false)?-1:0;if(delta==0){if(Human(client)&&!AllowVoteRequest(client,true)){PrintToChat(client,"[投票 / Vote] 请稍候 / Cooldown active.");return Plugin_Handled;}return Plugin_Continue;}if(Human(client)&&voteOn.BoolValue){LogMessage("NATIVE_FRIENDLY_REQUEST userid=%d delta=%d",GetClientUserId(client),delta);StartVote(client,delta);}return Plugin_Handled;}
bool IsHost(int client){if(!Human(client))return false;char expected[32],actual[32];hostSteam.GetString(expected,sizeof(expected));if(expected[0]!=0&&GetClientAuthId(client,AuthId_SteamID64,actual,sizeof(actual))&&StrEqual(actual,expected))return true;hostIp.GetString(expected,sizeof(expected));return GetClientIP(client,actual,sizeof(actual))&&(StrEqual(actual,expected)||StrEqual(actual,"127.0.0.1"));}
bool AllowVoteRequest(int client,bool consume){if(hostUnlimited.BoolValue&&IsHost(client))return true;if(GetGameTime()<clientVoteAfter[client])return false;if(consume)clientVoteAfter[client]=GetGameTime()+voteCooldown.FloatValue;return true;}
void ApplyVoteTimers(){if(originalVoteTimers==null)return;if(!hostUnlimited.BoolValue){RestoreVoteTimers();return;}char names[3][48]={"sv_vote_creation_timer","sv_vote_failure_timer","sm_vote_delay"};char value[64],saved[64];for(int i=0;i<3;i++){ConVar c=FindConVar(names[i]);if(c==null)continue;if(!originalVoteTimers.GetString(names[i],saved,sizeof(saved))){c.GetString(value,sizeof(value));originalVoteTimers.SetString(names[i],value);}c.FloatValue=0.0;}}
void RestoreVoteTimers(){if(originalVoteTimers==null)return;char names[3][48]={"sv_vote_creation_timer","sv_vote_failure_timer","sm_vote_delay"};char value[64];for(int i=0;i<3;i++){ConVar c=FindConVar(names[i]);if(c!=null&&originalVoteTimers.GetString(names[i],value,sizeof(value)))c.SetString(value);}originalVoteTimers.Clear();}
public void VoteModeChanged(ConVar c,const char[] oldValue,const char[] newValue){ApplyVoteTimers();}
public Action VoteSetup(UserMsg id,BfRead msg,const int[] players,int count,bool reliable,bool init){
    if(!voteOn.BoolValue)return Plugin_Continue;
    int issues=msg.ReadByte();if(issues<0||issues>64)return Plugin_Continue;
    DataPack data=new DataPack();data.WriteCell(count);for(int i=0;i<count;i++)data.WriteCell(GetClientUserId(players[i]));data.WriteCell(issues);
    char issue[128];for(int i=0;i<issues;i++){msg.ReadString(issue,sizeof(issue));data.WriteString(issue);LogMessage("VOTE_SETUP issue=%s",issue);}
    RequestFrame(SendVoteSetup,data);return Plugin_Handled;
}
public void SendVoteSetup(any value){
    DataPack data=view_as<DataPack>(value);data.Reset();int count=data.ReadCell(),clients[MAXPLAYERS],valid;for(int i=0;i<count;i++){int client=GetClientOfUserId(data.ReadCell());if(client>0&&IsClientInGame(client))clients[valid++]=client;}int issues=data.ReadCell();
    if(valid==0){delete data;return;}
    BfWrite msg=view_as<BfWrite>(StartMessage("VoteSetup",clients,valid,USERMSG_RELIABLE|USERMSG_BLOCKHOOKS));msg.WriteByte(issues+3);char issue[128];for(int i=0;i<issues;i++){data.ReadString(issue,sizeof(issue));if(StrEqual(issue,"BotDifficulty"))strcopy(issue,sizeof(issue),"LocalBotDifficulty");else if(StrEqual(issue,"BotCount"))strcopy(issue,sizeof(issue),"LocalBotCount");msg.WriteString(issue);}
    msg.WriteString("AddFriendlyAI");msg.WriteString("RemoveFriendlyAI");msg.WriteString("LocalBotTactics");EndMessage();delete data;
}



