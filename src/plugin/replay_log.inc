// Observational JSONL recorder. No input, entity property or AI-intel writes.
// Shot rays are fairly sampled; damage/stage records are not sampled.
ConVar replayOn,replayDamage,replayShots,replayRate;
File replayFile;
ArrayList replayCvars;
StringMap replayValues;
char replayPath[PLATFORM_MAX_PATH];
int replayBytes,replaySeq,replayCaptured,replayReplaced,replaySampled,replayCursor;
float replayConfigAt,replayFlushAt,replayStateAt,replayCredit,replayClock;
bool replayMapReady;
int replayLife[MAXPLAYERS+1],replayBeforeHP[MAXPLAYERS+1],replayBeforeArmor[MAXPLAYERS+1];
int replayTraceBy[MAXPLAYERS+1],replayTraceGroup[MAXPLAYERS+1],replayTraceCount[MAXPLAYERS+1];
float replayTraceAt[MAXPLAYERS+1];
bool replayPending[MAXPLAYERS+1],replayBeforeValid[MAXPLAYERS+1];
bool replayHasCommand[MAXPLAYERS+1];
float replayCommandAt[MAXPLAYERS+1],replayShotCommandAge[MAXPLAYERS+1];
int replayShotUser[MAXPLAYERS+1],replayShotTarget[MAXPLAYERS+1],replayShotTick[MAXPLAYERS+1],replayShotLevel[MAXPLAYERS+1];
int replayShotIntel[MAXPLAYERS+1],replayShotThrow[MAXPLAYERS+1];
float replayShotAt[MAXPLAYERS+1],replayShotIntelAge[MAXPLAYERS+1],replayCommand[MAXPLAYERS+1][3];
float replayShotOrigin[MAXPLAYERS+1][3],replayShotDir[MAXPLAYERS+1][3],replayShotEye[MAXPLAYERS+1][3],replayShotCmd[MAXPLAYERS+1][3],replayShotPunch[MAXPLAYERS+1][3],replayShotBody[MAXPLAYERS+1][3];
char replayShotWeapon[MAXPLAYERS+1][64];
#include "replay_actions.inc"

void ReplayEscape(const char[] input,char[] output,int length){
    int n;for(int i=0;input[i]!=0&&n<length-1;i++){int ch=input[i];if(ch=='"'||ch=='\\'){if(n>=length-2)break;output[n++]='\\';output[n++]=ch;}else if(ch>=0&&ch<32)output[n++]=' ';else output[n++]=ch;}output[n]=0;
}
int ReplayUser(int client){return client>0&&client<=MaxClients&&IsClientInGame(client)?GetClientUserId(client):0;}
// LOCAL_LAN_TESTING can classify the existing isolated buddy fixture as human;
// release builds use Human()'s normal non-fake-client test.
bool ReplayHuman(int client){return Human(client);}
void ReplayRow(const char[] eventName,const char[] fields=""){
    if(replayFile==null)return;
    char row[4096];FormatEx(row,sizeof(row),"{\"schema\":1,\"event\":\"%s\",\"wall_unix\":%d,\"time\":%.4f,\"tick\":%d,\"stage\":%d,\"defense\":%d%s}",eventName,GetTime(),GetGameTime(),GetGameTickCount(),stage,defending,fields);
    if(replayBytes>268430000){replayFile.WriteLine("{\"schema\":1,\"event\":\"record_limit\",\"limit_bytes\":268435456}");replayFile.Flush();delete replayFile;LogError("Replay file reached 256 MiB limit; remaining map is not recorded: %s",replayPath);return;}
    if(!replayFile.WriteLine("%s",row)){delete replayFile;LogError("Replay write failed; recording stopped: %s",replayPath);return;}replayBytes+=strlen(row)+1;
}
void ReplayEvent(const char[] eventName,int client=0){
    char fields[512];int retriesNow=stage>=0&&stage<STAGES?retries[stage]:0;
    FormatEx(fields,sizeof(fields),",\"userid\":%d,\"budget\":%d,\"used\":%d,\"retry\":%d,\"peak_budget\":%d,\"waiting\":%d,\"restoring\":%d",ReplayUser(client),Budget(),client>0&&client<=MaxClients?spent[client]:0,retriesNow,maximumBudgetSeen,waitingRetry,recovering);ReplayRow(eventName,fields);
}
void ReplayFailure(bool pointLost,bool wasDefense){char fields[256];FormatEx(fields,sizeof(fields),",\"retry\":%d,\"budget\":%d,\"point_lost\":%d,\"from_defense\":%d,\"target\":\"attack\"",retries[stage],Budget(),pointLost,wasDefense);ReplayRow("stage_failed",fields);}
void ReplayRoundEnd(Event event){char fields[256];FormatEx(fields,sizeof(fields),",\"winner\":%d,\"reason\":%d,\"waiting\":%d,\"restoring\":%d",event.GetInt("winner"),event.GetInt("reason"),waitingRetry,recovering);ReplayRow("round_end",fields);}
void ReplayPlacement(int client){if(!ReplayHuman(client))return;float pos[3];GetClientAbsOrigin(client,pos);char fields[384];FormatEx(fields,sizeof(fields),",\"userid\":%d,\"life\":%d,\"x\":%.2f,\"y\":%.2f,\"z\":%.2f,\"nearest_enemy_m\":%.2f,\"observer_mode\":%d",GetClientUserId(client),replayLife[client],pos[0],pos[1],pos[2],SpawnEnemyDistance(pos)/52.5,GetEntProp(client,Prop_Send,"m_iObserverMode"));ReplayRow("respawn_placement",fields);}
void ReplayCounters(){char fields[1800];FormatEx(fields,sizeof(fields),",\"captured\":%d,\"replaced\":%d,\"sampled\":%d,\"rifle_pass\":%d,\"rifle_fail\":%d,\"far_aimed_shots\":%d,\"exact_hearing\":%d,\"team_reports\":%d,\"support_orders\":%d,\"support_plans\":%d,\"throws\":%d,\"throws_aborted\":%d,\"throw_no_ammo\":%d,\"throw_no_arc\":%d,\"throw_ally_blocked\":%d,\"throw_queued\":%d,\"throw_self_defense\":%d,\"throw_safety_recheck\":%d,\"aim_threats\":%d,\"move_recoveries\":%d,\"move_safe_steps\":%d,\"move_hold_frames\":%d,\"rush_plans\":%d,\"rush_frames\":%d,\"rush_aborts\":%d,\"buddy_warnings\":%d,\"human_sight_reports\":%d,\"human_sound_reports\":%d,\"decisions_recorded\":%d,\"grenade_events\":%d,\"human_shots\":%d",replayCaptured,replayReplaced,replaySampled,aiBenchPass,aiBenchFail,aiBenchFarShots,aiExactReports,aiTeamReports,aiSupportOrders,aiSupportPlans,aiThrowsConfirmed,aiThrowsAborted,aiThrowNoAmmo,aiThrowNoArc,aiThrowAllyBlocked,aiThrowQueued,aiThrowSelfDefense,aiThrowSafetyRechecks,aiAimThreatReports,aiMoveRecoveries,aiMoveSafeSteps,aiMoveHeld,aiRushPlans,aiRushFrames,aiRushAborts,buddyWarnings,buddySightReports,buddySoundReports,replayDecisionCount,replayGrenadeCount,replayHumanShots);ReplayRow("counters",fields);ReplayBuddyCounters();}
void ReplayClose(const char[] reason){if(replayFile==null)return;ReplayCounters();char safe[80],fields[128];ReplayEscape(reason,safe,sizeof(safe));FormatEx(fields,sizeof(fields),",\"reason\":\"%s\"",safe);ReplayRow("session_end",fields);if(replayFile!=null){replayFile.Flush();delete replayFile;}}
bool ReplayConfigAllowed(const char[] name){return StrContains(name,"sm_tactical_")==0&&StrContains(name,"steamid",false)==-1&&StrContains(name,"host_ip",false)==-1&&StrContains(name,"password",false)==-1&&StrContains(name,"secret",false)==-1;}
void ReplayConfigValue(const char[] name,bool force){
    ConVar cv=FindConVar(name);if(cv==null)return;char value[512],old[512];cv.GetString(value,sizeof(value));if(!force&&replayValues.GetString(name,old,sizeof(old))&&StrEqual(value,old))return;
    replayValues.SetString(name,value);char key[160],safe[1024],fields[1400];ReplayEscape(name,key,sizeof(key));ReplayEscape(value,safe,sizeof(safe));FormatEx(fields,sizeof(fields),",\"name\":\"%s\",\"value\":\"%s\",\"flags\":%d",key,safe,cv.Flags);ReplayRow("config",fields);
}
void ReplayConfig(bool force=false){
    if(replayFile==null)return;char name[128];for(int i=0;i<replayCvars.Length;i++){replayCvars.GetString(i,name,sizeof(name));ReplayConfigValue(name,force);}for(int i=0;i<sizeof(aiNames);i++)ReplayConfigValue(aiNames[i],force);
    char nativeNames[][64]={"ins_bot_difficulty","ins_bot_count_checkpoint","ins_bot_count_checkpoint_min","ins_bot_count_checkpoint_max","ins_cache_health","mp_checkpoint_counterattack_disable","mp_checkpoint_disable_victory","sv_cheats","mp_theater_override"};for(int i=0;i<sizeof(nativeNames);i++)ReplayConfigValue(nativeNames[i],force);
}
void ReplayOpen(bool continuation=false){
    if(!replayMapReady||!replayOn.BoolValue||replayFile!=null)return;
    char folder[PLATFORM_MAX_PATH],map[128],safeMap[128],stamp[40];BuildPath(Path_SM,folder,sizeof(folder),"data/lan-replays");if(!DirExists(folder)&&!CreateDirectory(folder,511)){LogError("Cannot create replay directory");return;}
    GetCurrentMap(map,sizeof(map));int at;for(int i=0;map[i]&&at<sizeof(safeMap)-1;i++)safeMap[at++]=(IsCharAlpha(map[i])||IsCharNumeric(map[i])||map[i]=='_'||map[i]=='-')?map[i]:'_';safeMap[at]=0;FormatTime(stamp,sizeof(stamp),"%Y%m%d-%H%M%S");
    do{FormatEx(replayPath,sizeof(replayPath),"%s/%s-%s-%d-%d.jsonl",folder,stamp,safeMap,GetGameTickCount(),++replaySeq);}while(FileExists(replayPath));
    replayFile=OpenFile(replayPath,"w");if(replayFile==null){LogError("Cannot open replay file: %s",replayPath);return;}
    if(!continuation){FormatEx(replaySession,sizeof(replaySession),"%s-%d",stamp,GetGameTickCount());replayPart=0;}replayPart++;replayActorsAt=0.0;replayActorPass=0;replayDecisionCount=0;replayGrenadeCount=0;replayHumanShots=0;
    replayBytes=0;replayCaptured=0;replayReplaced=0;replaySampled=0;replayCursor=0;replayCredit=0.0;replayClock=GetEngineTime();replayConfigAt=replayFlushAt=replayStateAt=0.0;replayValues.Clear();
    for(int i=1;i<=MaxClients;i++){replayPending[i]=false;replayBeforeValid[i]=false;}
    int testing;
    #if defined LOCAL_LAN_TESTING
    testing=1;
    #endif
    char safe[256],fields[640];ReplayEscape(map,safe,sizeof(safe));FormatEx(fields,sizeof(fields),",\"build\":\"%s\",\"session\":\"%s\",\"part\":%d,\"continuation\":%d,\"actor_interval\":1,\"bot_interval\":2,\"map\":\"%s\",\"tick_interval\":%.6f,\"units_per_metre\":52.5,\"anonymous\":1,\"testing\":%d,\"shot_sampling\":\"latest_per_bot_round_robin\"",TACTICAL_VERSION,replaySession,replayPart,continuation,safe,GetTickInterval(),testing);ReplayRow("session_start",fields);ReplayConfig(true);ReplayEvent("recording_started");if(replayFile!=null)replayFile.Flush();LogMessage("REPLAY_STARTED file=%s",replayPath);
}
public void ReplayModeChanged(ConVar cv,const char[] oldValue,const char[] newValue){if(replayOn.BoolValue)ReplayOpen();else ReplayClose("disabled");}
void ReplayInit(){
    replayOn=CreateConVar("sm_tactical_replay","1","Anonymous per-map JSONL replay records",0,true,0.0,true,1.0);replayDamage=CreateConVar("sm_tactical_replay_damage","1");replayShots=CreateConVar("sm_tactical_replay_shots","1");replayRate=CreateConVar("sm_tactical_replay_samples","8","Global fair shot samples per second",0,true,1.0,true,20.0);
    replayCvars=new ArrayList(ByteCountToCells(128));replayValues=new StringMap();char name[128];bool command;Handle iterator=FindFirstConCommand(name,sizeof(name),command);if(iterator!=null){do{if(!command&&ReplayConfigAllowed(name))replayCvars.PushString(name);}while(FindNextConCommand(iterator,name,sizeof(name),command));delete iterator;}
    HookEvent("weapon_fire",ReplayWeaponFire);HookEvent("grenade_thrown",ReplayGrenade);HookEvent("grenade_detonate",ReplayGrenade);
    replayOn.AddChangeHook(ReplayModeChanged);AddTempEntHook("FireBullets",ReplayShot);CreateTimer(0.05,ReplayPulse,_,TIMER_REPEAT);RegServerCmd("sm_tactical_replay_status",ReplayStatus);
    #if defined LOCAL_LAN_TESTING
    RegServerCmd("sm_tactical_test_replay",ReplayTestCapture);
    RegServerCmd("sm_tactical_test_replay_rotate",ReplayTestRotate);
    #endif
}
public Action ReplayStatus(int args){PrintToServer("REPLAY recording=%d captured=%d sampled=%d replaced=%d bytes=%d file=%s",replayFile!=null,replayCaptured,replaySampled,replayReplaced,replayBytes,replayPath);return Plugin_Handled;}
void ReplayClientReset(int client){replayPending[client]=false;replayBeforeValid[client]=false;replayLife[client]=0;replayHasCommand[client]=false;replayTraceAt[client]=-100.0;replayTraceCount[client]=0;for(int a=0;a<3;a++)replayCommand[client][a]=0.0;}
void ReplaySpawn(int client){
    if(!ReplayHuman(client))return;replayLife[client]++;replayBeforeValid[client]=false;replayTraceCount[client]=0;char fields[256];FormatEx(fields,sizeof(fields),",\"userid\":%d,\"life\":%d,\"hp\":%d,\"max_hp\":%d,\"budget\":%d,\"used\":%d,\"remaining\":%d",GetClientUserId(client),replayLife[client],GetClientHealth(client),GetEntProp(client,Prop_Data,"m_iMaxHealth"),Budget(),spent[client],Budget()-spent[client]);ReplayRow("player_spawn",fields);
}
int ReplayArmor(int client){int type;for(int a=0;a<7;a++){int gear=GetEntProp(client,Prop_Send,"m_iMyGear",_,a);if(GearIn(gear,armorHeavy))return 2;if(GearIn(gear,armorLight))type=1;}return type;}
void ReplayBeforeDamage(int victim){replayBeforeValid[victim]=replayFile!=null&&replayDamage.BoolValue&&ReplayHuman(victim);if(!replayBeforeValid[victim])return;replayBeforeHP[victim]=GetClientHealth(victim);replayBeforeArmor[victim]=GetEntProp(victim,Prop_Data,"m_ArmorValue");}
public void ReplayTraced(int victim,int attacker,int inflictor,float damage,int type,int ammo,int hitbox,int group){if(replayFile==null||!replayDamage.BoolValue||!ReplayHuman(victim))return;float now=GetGameTime();if(now-replayTraceAt[victim]>GetTickInterval()*1.5||replayTraceBy[victim]!=attacker)replayTraceCount[victim]=0;replayTraceAt[victim]=now;replayTraceBy[victim]=attacker;replayTraceGroup[victim]=group;replayTraceCount[victim]++;}
public void ReplayDamagePost(int victim,int attacker,int inflictor,float damage,int type){
    if(!replayBeforeValid[victim]||replayFile==null||!replayDamage.BoolValue||!ReplayHuman(victim))return;replayBeforeValid[victim]=false;
    int hp=GetClientHealth(victim),armor=GetEntProp(victim,Prop_Data,"m_ArmorValue"),loss=replayBeforeHP[victim]-(hp>0?hp:0);if(loss<=0&&armor>=replayBeforeArmor[victim])return;
    char weapon[64]="world",source[64]="world",safeGun[128],safeSource[128];float metres=-1.0;int bot;
    if(ReplayUser(attacker)>0){GetClientWeapon(attacker,weapon,sizeof(weapon));bot=IsFakeClient(attacker)?1:0;float from[3],to[3];GetClientAbsOrigin(attacker,from);GetClientAbsOrigin(victim,to);metres=GetVectorDistance(from,to)/52.5;}
    if(inflictor>0&&IsValidEntity(inflictor)){GetEntityClassname(inflictor,source,sizeof(source));if(inflictor!=attacker)strcopy(weapon,sizeof(weapon),source);}ReplayEscape(weapon,safeGun,sizeof(safeGun));ReplayEscape(source,safeSource,sizeof(safeSource));
    bool traced=(type&DMG_BULLET)!=0&&replayTraceBy[victim]==attacker&&GetGameTime()-replayTraceAt[victim]<=0.05;char fields[1400];FormatEx(fields,sizeof(fields),",\"userid\":%d,\"life\":%d,\"attacker\":%d,\"bot\":%d,\"weapon\":\"%s\",\"source\":\"%s\",\"metres\":%.2f,\"damage_type\":%d,\"raw\":%.3f,\"hp_before\":%d,\"hp_after\":%d,\"hp_loss\":%d,\"armor_before\":%d,\"armor_after\":%d,\"armor_gear\":%d,\"trace_group_last\":%d,\"trace_count\":%d",GetClientUserId(victim),replayLife[victim],ReplayUser(attacker),bot,safeGun,safeSource,metres,type,damage,replayBeforeHP[victim],hp,loss,replayBeforeArmor[victim],armor,ReplayArmor(victim),traced?replayTraceGroup[victim]:-1,traced?replayTraceCount[victim]:0);ReplayRow("damage",fields);replayTraceCount[victim]=0;
}
void ReplayDeath(Event event){
    int victim=GetClientOfUserId(event.GetInt("userid")),attacker=GetClientOfUserId(event.GetInt("attacker"));if(ReplayUser(victim)==0)return;
    char weapon[64],safe[128],fields[384];event.GetString("weapon",weapon,sizeof(weapon));ReplayEscape(weapon,safe,sizeof(safe));FormatEx(fields,sizeof(fields),",\"userid\":%d,\"attacker\":%d,\"human_victim\":%d,\"human_attacker\":%d,\"victim_team\":%d,\"attacker_team\":%d,\"life\":%d,\"weapon\":\"%s\",\"budget\":%d,\"used\":%d",event.GetInt("userid"),event.GetInt("attacker"),ReplayHuman(victim),ReplayHuman(attacker),GetClientTeam(victim),ReplayUser(attacker)>0?GetClientTeam(attacker):0,victim>0?replayLife[victim]:0,safe,Budget(),victim>0?spent[victim]:0);ReplayRow("death",fields);
}
public void OnPlayerRunCmdPost(int client,int buttons,int impulse,const float vel[3],const float angles[3],int weapon,int subtype,int cmdnum,int tickcount,int seed,const int mouse[2]){AiMovementPost(client,vel,angles);if(replayFile!=null&&replayShots.BoolValue&&AiEnemy(client)){replayCommand[client]=angles;replayCommandAt[client]=GetGameTime();replayHasCommand[client]=true;}}
float ReplayAngleError(const float a[3],const float b[3]){float x[3],y[3];x=a;y=b;NormalizeVector(x,x);NormalizeVector(y,y);float dot=GetVectorDotProduct(x,y);if(dot>1.0)dot=1.0;if(dot< -1.0)dot=-1.0;return RadToDeg(ArcCosine(dot));}
public Action ReplayShot(const char[] name,const int[] players,int count,float delay){
    int bot=TE_ReadNum("m_iEntity");if(replayFile==null||!replayShots.BoolValue||!AiEnemy(bot)||!IsPlayerAlive(bot))return Plugin_Continue;
    float origin[3],direction[3];TE_ReadVector("m_vecOrigin",origin);TE_ReadVector("m_vecDirection",direction);int target;float best=361.0,body[3],head[3],ray[3],chosen[3];
    for(int i=1;i<=MaxClients;i++)if(ReplayHuman(i)&&IsPlayerAlive(i)){GetClientAbsOrigin(i,body);GetClientEyePosition(i,head);body[2]+=(head[2]-body[2])*0.6;MakeVectorFromPoints(origin,body,ray);float error=ReplayAngleError(direction,ray);if(error<best){best=error;target=i;chosen=body;}}
    replayCaptured++;if(replayPending[bot])replayReplaced++;replayPending[bot]=true;replayShotUser[bot]=GetClientUserId(bot);replayShotTarget[bot]=ReplayUser(target);replayShotOrigin[bot]=origin;replayShotDir[bot]=direction;replayShotBody[bot]=chosen;replayShotAt[bot]=GetGameTime();replayShotTick[bot]=GetGameTickCount();replayShotLevel[bot]=aiTier.IntValue;GetClientEyeAngles(bot,replayShotEye[bot]);replayShotCmd[bot]=replayCommand[bot];replayShotCommandAge[bot]=replayHasCommand[bot]?GetGameTime()-replayCommandAt[bot]:-1.0;GetEntPropVector(bot,Prop_Send,"m_aimPunchAngle",replayShotPunch[bot]);GetClientWeapon(bot,replayShotWeapon[bot],sizeof(replayShotWeapon[]));replayShotIntel[bot]=aiIntelSubject[bot];replayShotIntelAge[bot]=aiIntelUntil[bot]>GetGameTime()?GetGameTime()-aiIntelReportAt[bot]:-1.0;replayShotThrow[bot]=aiThrowState[bot];return Plugin_Continue;
}
public bool ReplayWorld(int entity,int mask,any ignored){return entity==0||entity>MaxClients;}
void ReplayEmitShot(int bot){
    replayPending[bot]=false;replaySampled++;float origin[3],direction[3],desired[3],angles[3],desiredAngles[3],eyeDir[3],cmdDir[3];origin=replayShotOrigin[bot];direction=replayShotDir[bot];MakeVectorFromPoints(origin,replayShotBody[bot],desired);float distance=GetVectorLength(desired),age=GetGameTime()-replayShotAt[bot];GetVectorAngles(direction,angles);GetVectorAngles(desired,desiredAngles);GetAngleVectors(replayShotEye[bot],eyeDir,NULL_VECTOR,NULL_VECTOR);GetAngleVectors(replayShotCmd[bot],cmdDir,NULL_VECTOR,NULL_VECTOR);
    int visible=-1,floor=-1;float worldMetres=-1.0;bool traceFresh=age>=0.0&&age<=0.25&&replayShotTarget[bot]>0;
    if(traceFresh){Handle trace=TR_TraceRayFilterEx(origin,replayShotBody[bot],MASK_SHOT,RayType_EndPoint,ReplayWorld);visible=TR_DidHit(trace)?0:1;delete trace;float end[3],impact[3],normal[3];end=direction;ScaleVector(end,16384.0);AddVectors(origin,end,end);trace=TR_TraceRayFilterEx(origin,end,MASK_SHOT,RayType_EndPoint,ReplayWorld);floor=0;if(TR_DidHit(trace)){TR_GetEndPosition(impact,trace);TR_GetPlaneNormal(trace,normal);float worldDist=GetVectorDistance(origin,impact);worldMetres=worldDist/52.5;if(normal[2]>0.65&&worldDist<distance-64.0)floor=1;}delete trace;}
    char gun[128],fields[2000];ReplayEscape(replayShotWeapon[bot],gun,sizeof(gun));FormatEx(fields,sizeof(fields),",\"shot_time\":%.4f,\"shot_tick\":%d,\"bot\":%d,\"candidate\":%d,\"candidate_kind\":\"closest_angle_human_snapshot\",\"level\":%d,\"weapon\":\"%s\",\"metres\":%.2f,\"trace_delay\":%.4f,\"visible\":%d,\"floor_before_candidate\":%d,\"world_hit_m\":%.2f,\"bullet_error\":%.3f,\"eye_error\":%.3f,\"command_error\":%.3f,\"command_age\":%.4f,\"bullet_pitch\":%.3f,\"desired_pitch\":%.3f,\"eye_pitch\":%.3f,\"command_pitch\":%.3f,\"punch_pitch\":%.3f,\"punch_yaw\":%.3f,\"intel_subject\":%d,\"intel_age\":%.3f,\"throw_state\":%d",replayShotAt[bot],replayShotTick[bot],replayShotUser[bot],replayShotTarget[bot],replayShotLevel[bot],gun,replayShotTarget[bot]>0?distance/52.5:-1.0,age,visible,floor,worldMetres,replayShotTarget[bot]>0?ReplayAngleError(direction,desired):-1.0,replayShotTarget[bot]>0?ReplayAngleError(eyeDir,desired):-1.0,replayShotTarget[bot]>0&&replayShotCommandAge[bot]>=0.0?ReplayAngleError(cmdDir,desired):-1.0,replayShotCommandAge[bot],AiYawDelta(angles[0],0.0),AiYawDelta(desiredAngles[0],0.0),AiYawDelta(replayShotEye[bot][0],0.0),AiYawDelta(replayShotCmd[bot][0],0.0),replayShotPunch[bot][0],replayShotPunch[bot][1],replayShotIntel[bot],replayShotIntelAge[bot],replayShotThrow[bot]);ReplayRow("shot_sample",fields);
}
public Action ReplayPulse(Handle timer){
    if(replayFile==null)return Plugin_Continue;if(replayBytes>=67108864){ReplayClose("rotation");ReplayOpen(true);if(replayFile==null)return Plugin_Continue;}float now=GetEngineTime();if(now>=replayActorsAt){ReplayActors();replayActorsAt=now+1.0;}if(now>=replayConfigAt){ReplayConfig();ReplayCounters();replayConfigAt=now+5.0;}
    if(now>=replayStateAt){char fields[384];int enemies;for(int i=1;i<=MaxClients;i++)if(AiEnemy(i)&&IsPlayerAlive(i))enemies++;FormatEx(fields,sizeof(fields),",\"enemies\":%d,\"budget\":%d,\"hold_remaining\":%.3f,\"hold_human\":%d,\"hold_buddy\":%d,\"hold_defenders\":%d,\"hold_enemies\":%d,\"waiting\":%d,\"restoring\":%d",enemies,Budget(),enemyHoldSeconds.FloatValue-holdElapsed,holdHumanPresent,holdBuddyPresent,HoldDefendersPresent(),holdEnemyPresent,waitingRetry,recovering);ReplayRow("state",fields);replayStateAt=now+1.0;}
    float dt=now-replayClock;replayClock=now;if(dt<0.0)dt=0.0;if(dt>0.25)dt=0.25;replayCredit+=dt*replayRate.FloatValue;if(replayCredit>2.0)replayCredit=2.0;
    if(replayCredit>=1.0&&replayShots.BoolValue){replayCredit-=1.0;for(int j=0;j<MaxClients;j++){replayCursor=replayCursor%MaxClients+1;if(replayPending[replayCursor]){ReplayEmitShot(replayCursor);break;}}}
    if(replayFile!=null&&now>=replayFlushAt){replayFile.Flush();replayFlushAt=now+2.0;}return Plugin_Continue;
}
#if defined LOCAL_LAN_TESTING
public Action ReplayTestRotate(int args){for(int i=1;i<=MaxClients;i++)if(IsClientInGame(i)&&!IsFakeClient(i)){PrintToServer("REPLAY_TEST refused while a real client is present");return Plugin_Handled;}if(replayFile!=null){replayBytes=67108864;ReplayPulse(null);PrintToServer("REPLAY_TEST_ROTATE session=%s part=%d",replaySession,replayPart);}return Plugin_Handled;}
// Isolated engine smoke test. Never registered in release builds.
public Action ReplayTestCapture(int args){
    for(int i=1;i<=MaxClients;i++)if(IsClientInGame(i)&&!IsFakeClient(i)){PrintToServer("REPLAY_TEST refused while a real client is present");return Plugin_Handled;}
    bool previous=fixtureMode;fixtureMode=true;int actor=CreateFakeClient("Replay QA");if(actor==0){fixtureMode=previous;PrintToServer("REPLAY_TEST no free slot");return Plugin_Handled;}buddySlot[actor]=1;ChangeClientTeam(actor,2);SDKCall(forceRespawn,actor);
    int before=GetClientHealth(actor);SDKHooks_TakeDamage(actor,actor,actor,25.0,DMG_BULLET,-1,NULL_VECTOR,NULL_VECTOR,false);int after=GetClientHealth(actor);
    int enemy=CreateFakeClient("Replay ray QA");if(enemy>0){ChangeClientTeam(enemy,3);SDKCall(forceRespawn,enemy);float body[3],head[3],direction[3],angles[3];GetClientEyePosition(enemy,replayShotOrigin[enemy]);GetClientAbsOrigin(actor,body);GetClientEyePosition(actor,head);body[2]+=(head[2]-body[2])*0.6;MakeVectorFromPoints(replayShotOrigin[enemy],body,direction);NormalizeVector(direction,direction);GetVectorAngles(direction,angles);replayShotBody[enemy]=body;replayShotDir[enemy]=direction;replayShotEye[enemy]=angles;replayShotCmd[enemy]=angles;replayShotUser[enemy]=GetClientUserId(enemy);replayShotTarget[enemy]=GetClientUserId(actor);replayShotAt[enemy]=GetGameTime();replayShotTick[enemy]=GetGameTickCount();replayShotLevel[enemy]=aiTier.IntValue;replayShotIntel[enemy]=0;replayShotIntelAge[enemy]=-1.0;strcopy(replayShotWeapon[enemy],sizeof(replayShotWeapon[]),"qa_synthetic_rifle_ray");replayCaptured++;ReplayEmitShot(enemy);KickClientEx(enemy,"Replay smoke test complete");}
    ForcePlayerSuicide(actor);KickClientEx(actor,"Replay smoke test complete");fixtureMode=previous;PrintToServer("REPLAY_TEST native_hp_before=%d after_bullet=%d recorded_synthetic_ray=1",before,after);if(replayFile!=null)replayFile.Flush();return Plugin_Handled;
}
#endif
