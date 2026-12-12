// Local, bounded adaptation of Realistic bots and TCE native parameter ideas.
// Contacts come from emitted sound or native attacks; no hidden-player tracking.
ConVar aiOn,aiTier,aiTacticalTier,aiVision,aiHearing,aiCommunication,aiReaction,aiAim,aiTce,aiReload,aiGrenades;
ConVar aiFovLimit,aiNoFriendly,aiProtectCache;
ConVar aiLayer,aiOriginalTheater,aiBaseSupply,aiEnhancedSupply,aiPlayerSupply,aiSourceIdle,aiSourceHearing,aiSourceRadio,aiSourceReaction,aiSourceAimSpeed;
bool aiFovBounded;float aiFovOriginalBound;
float aiCombatUntil[MAXPLAYERS+1];
float aiNativeFocusUntil[MAXPLAYERS+1];
int aiNativeFocusFrames;
int aiBuddyLastMode[MAXPLAYERS+1];
int aiProjectileTeam[2049],aiHeardEvents,aiFriendlyBlocked,aiCacheBlocked;
bool aiQueued;
int aiVotedTier=-1;
int aiVotedTactics=-1;
char aiVoteLabels[11][64]={"原版简单 / AB Easy","原版普通 / AB Normal","原版困难 / AB Hard","原版极难 / AB Brutal","宽容 / Practice","轻压 / Relaxed","标准 / Standard","熟练 / Trained","精准 / Accurate","高压 / Severe","impossible"};
char aiLabels[11][40]={"Original AB / Easy","Original AB / Normal","Original AB / Hard","Original AB / Brutal","Practice","Relaxed","Standard","Trained","Accurate","Severe","impossible"};
char aiNames[][64]={
    "bot_vis_fov_attack_base","bot_vis_fov_idle_base","bot_silhouette_readtime_fuzzy","bot_silhouette_readtime_dark",
    "bot_hearing_grenade_hearing_range","bot_hearing_silenced_weapon_sound_reduction",
    "ins_bot_radio_range","ins_bot_radio_range_blocked_fraction","ins_bot_enemy_seen_notify_distance","ins_bot_friendly_death_hearing_distance",
    "bot_attackdelay_base","bot_aim_angularvelocity_base","bot_aim_aimtracking_base","bot_aim_attack_aimtolerance_frac_normal","bot_recoil_multiplier",
    "bot_attack_burst_maxtime","bot_attack_retarget_maxtime","ins_bot_suppressing_fire_duration",
    "ins_bot_attack_reload_ratio","ins_bot_retreat_to_cover_range","bot_grenade_think_time","ins_bot_max_grenade_range",
    "bot_attackdelay_frac_difficulty_impossible","bot_attackdelay_frac_hipfirerange","bot_attackdelay_frac_desiredrange",
    "bot_attackdelay_frac_maxrange","bot_attackdelay_frac_outofrange","bot_attackdelay_frac_outsidefov","bot_attack_retarget_mintime","bot_silhouette_scan_frequency",
    "bot_targeting_noise_x_base","bot_targeting_noise_y_base","bot_targeting_noise_z_base","bot_targeting_noise_x_base_solo","bot_targeting_noise_y_base_solo","bot_targeting_noise_z_base_solo","bot_targeting_noise_x_frac_maxrange","bot_targeting_noise_y_frac_maxrange","bot_targeting_noise_z_frac_maxrange"
};
ConVar aiNative[sizeof(aiNames)];
char aiSaved[sizeof(aiNames)][64];
#include "ai_response_policy.inc"
#include "ai_tactics.inc"
#include "ai_buddy.inc"
#include "ai_posture.inc"
void AiInit(){
    AiBuddyNativeInit();
    AiPostureNativeInit();
    aiOn=CreateConVar("sm_tactical_ai","0","Bounded AI perception and response presets",0,true,0.0,true,1.0);
    aiTier=CreateConVar("sm_tactical_ai_preset","3","Shooting difficulty: original AB 0-3; enhanced 4-10; independent of tactical tier",0,true,0.0,true,10.0);aiTier.SetBounds(ConVarBound_Lower,true,0.0);aiTier.SetBounds(ConVarBound_Upper,true,10.0);
    aiTacticalTier=CreateConVar("sm_tactical_ai_tactics","8","Tactical execution tier: -1 follows overall; internal 4-10 displayed as independent 0-6",0,true,-1.0,true,10.0);
    aiLayer=CreateConVar("sm_tactical_ai_layer","0");aiOriginalTheater=CreateConVar("sm_tactical_ai_original_theater","");aiBaseSupply=CreateConVar("sm_tactical_ai_supply_base","18");aiEnhancedSupply=CreateConVar("sm_tactical_ai_supply_enhanced","32");aiPlayerSupply=CreateConVar("sm_tactical_ai_supply_player","25");
    aiSourceIdle=CreateConVar("sm_tactical_ai_source_idle","180","Bounded Workshop source value",0,true,160.0,true,180.0);aiSourceHearing=CreateConVar("sm_tactical_ai_source_hearing","4000","Bounded Workshop source value",0,true,3200.0,true,4000.0);aiSourceRadio=CreateConVar("sm_tactical_ai_source_radio","3200","Bounded Workshop source value",0,true,2300.0,true,3200.0);aiSourceReaction=CreateConVar("sm_tactical_ai_source_reaction","0.4","Workshop attack delay base; separate native multipliers apply",0,true,0.35,true,0.50);aiSourceAimSpeed=CreateConVar("sm_tactical_ai_source_aimspeed","1000","Bounded Workshop source value",0,true,945.0,true,1000.0);
    aiVision=CreateConVar("sm_tactical_ai_vision","1");aiHearing=CreateConVar("sm_tactical_ai_hearing","1");aiCommunication=CreateConVar("sm_tactical_ai_communication","1");aiReaction=CreateConVar("sm_tactical_ai_reaction","1");aiAim=CreateConVar("sm_tactical_ai_aim","1");
    aiTce=CreateConVar("sm_tactical_tce","0");aiReload=CreateConVar("sm_tactical_ai_reload","30","Reload when magazine remaining percentage falls below this",0,true,10.0,true,40.0);aiGrenades=CreateConVar("sm_tactical_ai_grenades","1");
    aiFovLimit=CreateConVar("sm_tactical_ai_fov_limit","120","Tier-10 combat FOV; only this specific bound can be extended",0,true,100.0,true,120.0);aiNoFriendly=CreateConVar("sm_tactical_ai_no_friendly_damage","1");aiProtectCache=CreateConVar("sm_tactical_ai_protect_cache","1");
    ConVar options[17];options[0]=aiOn;options[1]=aiTier;options[2]=aiVision;options[3]=aiHearing;options[4]=aiCommunication;options[5]=aiReaction;options[6]=aiAim;options[7]=aiTce;options[8]=aiReload;options[9]=aiGrenades;options[10]=aiFovLimit;options[11]=aiSourceIdle;options[12]=aiSourceHearing;options[13]=aiSourceRadio;options[14]=aiSourceReaction;options[15]=aiSourceAimSpeed;options[16]=aiTacticalTier;
    for(int i=0;i<sizeof(options);i++)options[i].AddChangeHook(AiChanged);
    for(int i=0;i<sizeof(aiNames);i++){aiNative[i]=FindConVar(aiNames[i]);if(aiNative[i]==null)SetFailState("Required AI cvar missing: %s",aiNames[i]);aiNative[i].GetString(aiSaved[i],sizeof(aiSaved[]));}
    aiFovBounded=aiNative[0].GetBounds(ConVarBound_Upper,aiFovOriginalBound);AddNormalSoundHook(AiSound);
    int entity=-1;while((entity=FindEntityByClassname(entity,"obj_weapon_cache"))!=-1)SDKHook(entity,SDKHook_OnTakeDamage,AiCacheDamage);
    AiTacticsInit();RegAdminCmd("sm_tactical_ai_status",AiStatus,ADMFLAG_ROOT,"Report effective local AI configuration");
    #if defined LOCAL_LAN_TESTING
    RegServerCmd("sm_tactical_test_ai",AiQa);
    RegServerCmd("sm_tactical_test_checkpoint",CheckpointQa);
    RegServerCmd("sm_tactical_test_target",AiQaTarget);
    #endif
}
void AiRestore(){
    for(int i=0;i<sizeof(aiNames);i++)if(aiNative[i]!=null){
        // Some engine defaults sit outside their published bounds (hipfire
        // delay is 0.07 with min 0.1). Restore the exact original, not a clamp.
        float low,high,value=StringToFloat(aiSaved[i]);bool lower=aiNative[i].GetBounds(ConVarBound_Lower,low),upper=aiNative[i].GetBounds(ConVarBound_Upper,high);
        bool openLow=lower&&value<low,openHigh=upper&&value>high;
        if(openLow)aiNative[i].SetBounds(ConVarBound_Lower,false);if(openHigh)aiNative[i].SetBounds(ConVarBound_Upper,false);
        aiNative[i].SetString(aiSaved[i],false,false);
        if(openLow)aiNative[i].SetBounds(ConVarBound_Lower,true,low);if(openHigh)aiNative[i].SetBounds(ConVarBound_Upper,true,high);
    }
    if(aiNative[0]!=null)aiNative[0].SetBounds(ConVarBound_Upper,aiFovBounded,aiFovOriginalBound);
}
void AiSet(const char[] name,float value){for(int i=0;i<sizeof(aiNames);i++)if(StrEqual(aiNames[i],name)){aiNative[i].SetFloat(value,false,false);return;}}
public void AiChanged(ConVar c,const char[] oldValue,const char[] newValue){if(!aiQueued){aiQueued=true;RequestFrame(AiDeferred);}}
public void AiDeferred(any unused){aiQueued=false;AiApply();}
void AiApply(){
    AiRestore();int level=aiTier.IntValue,tactics=AiTacticalDifficulty();FindConVar("ins_bot_difficulty").IntValue=level>3?3:level;float tier=AiBaseTier(level),elite=tier,soft=AiGunSoftness(level),sense=AiTacticsTier(tactics);bool enhanced=tactics>=4;
    if(aiOn.BoolValue&&enhanced){
        if(aiVision.BoolValue){aiNative[0].SetBounds(ConVarBound_Upper,true,aiFovLimit.FloatValue);AiSet("bot_vis_fov_attack_base",100.0+(aiFovLimit.FloatValue-100.0)*sense);AiSet("bot_vis_fov_idle_base",160.0+(aiSourceIdle.FloatValue-160.0)*sense);AiSet("bot_silhouette_scan_frequency",AiResponseScan(sense)-0.025*sense);AiSet("bot_silhouette_readtime_fuzzy",AiResponseFuzzy(sense)-0.07*sense);AiSet("bot_silhouette_readtime_dark",AiResponseDark(sense)-0.30*sense);}
        if(aiHearing.BoolValue){AiSet("bot_hearing_grenade_hearing_range",3200.0+(aiSourceHearing.FloatValue-3200.0)*sense);}
        if(aiCommunication.BoolValue){AiSet("ins_bot_radio_range",2300.0+(aiSourceRadio.FloatValue-2300.0)*sense);AiSet("ins_bot_radio_range_blocked_fraction",0.35);AiSet("ins_bot_enemy_seen_notify_distance",800.0+1200.0*sense);AiSet("ins_bot_friendly_death_hearing_distance",150.0+150.0*sense);}
        if(aiReaction.BoolValue&&level>=4){
            AiSet("bot_attackdelay_base",AiResponseShotBase(tier,aiSourceReaction.FloatValue)-0.13*elite+0.30*(soft>0.666667?0.666667:soft));
            AiSet("bot_attackdelay_frac_difficulty_impossible",0.60);AiSet("bot_attackdelay_frac_hipfirerange",1.0-0.35*tier-0.15*elite);AiSet("bot_attackdelay_frac_desiredrange",1.0-0.15*elite);
            AiSet("bot_attackdelay_frac_maxrange",1.50);AiSet("bot_attackdelay_frac_outofrange",3.0);AiSet("bot_attackdelay_frac_outsidefov",2.0);
            AiSet("bot_attack_retarget_maxtime",0.55-0.35*tier-0.10*elite);AiSet("bot_attack_retarget_mintime",0.35-0.25*tier-0.05*elite);AiSet("bot_attack_burst_maxtime",0.9+0.35*tier+0.25*elite);AiSet("ins_bot_suppressing_fire_duration",2.2+0.8*tier+elite);
        }
        if(aiAim.BoolValue&&level>=4){AiSet("bot_aim_angularvelocity_base",945.0+(aiSourceAimSpeed.FloatValue-945.0)*tier+200.0*elite);AiSet("bot_aim_aimtracking_base",AiResponseTracking(tier)-0.14*elite);AiSet("bot_aim_attack_aimtolerance_frac_normal",0.98-0.06*tier-0.04*elite);AiSet("bot_recoil_multiplier",0.795-0.015*tier-0.08*elite);
            float accuracy=AiAccuracyTier(level),accuracySoft=AiAccuracySoftness(level);AiSet("bot_targeting_noise_x_base",48.0-42.0*accuracy+24.0*accuracySoft);AiSet("bot_targeting_noise_y_base",48.0-42.0*accuracy+24.0*accuracySoft);AiSet("bot_targeting_noise_z_base",64.0-54.0*accuracy);AiSet("bot_targeting_noise_x_base_solo",14.0-11.0*accuracy+12.0*accuracySoft);AiSet("bot_targeting_noise_y_base_solo",14.0-11.0*accuracy+12.0*accuracySoft);AiSet("bot_targeting_noise_z_base_solo",18.0-13.0*accuracy);if(accuracy>0.0){AiSet("bot_targeting_noise_x_frac_maxrange",2.0-1.25*accuracy);AiSet("bot_targeting_noise_y_frac_maxrange",2.0-1.25*accuracy);AiSet("bot_targeting_noise_z_frac_maxrange",2.0-1.25*accuracy);}
        }
    }
    if(aiTce.BoolValue&&enhanced){AiSet("ins_bot_attack_reload_ratio",aiReload.FloatValue/100.0);AiSet("ins_bot_retreat_to_cover_range",300.0+100.0*sense);
        if(aiGrenades.BoolValue){AiSet("bot_grenade_think_time",0.16-0.12*sense);AiSet("ins_bot_max_grenade_range",1050.0+300.0*sense);}}
    LogMessage("AI_PRESET_APPLIED enabled=%d tier=%d tactics=%d nativeDifficulty=%d tce=%d cheats=%d",aiOn.BoolValue,level,tactics,FindConVar("ins_bot_difficulty").IntValue,aiTce.BoolValue,FindConVar("sv_cheats").IntValue);
    if(level>=4)LogMessage("AI_GUN_GRADE level=%d strength=%.3f shared_tactics=1 reaction_10m_ms=%.0f reaction_30m_ms=%.0f burst_gap_30m_ms=%.0f",level,elite,AiGunReaction(10.0,level)*1000.0,AiGunReaction(30.0,level)*1000.0,AiGunBurstGap(30.0,level)*1000.0);
    LogMessage("AI_RESPONSE_EFFECTIVE tier=%d scan=%.3f fuzzy=%.3f dark=%.3f tracking=%.3f shot_base=%.3f",aiTier.IntValue,FindConVar("bot_silhouette_scan_frequency").FloatValue,FindConVar("bot_silhouette_readtime_fuzzy").FloatValue,FindConVar("bot_silhouette_readtime_dark").FloatValue,FindConVar("bot_aim_aimtracking_base").FloatValue,FindConVar("bot_attackdelay_base").FloatValue);
}
void AiKeepVote(){if(aiVotedTier>=0){aiTier.IntValue=aiVotedTier;aiTacticalTier.IntValue=aiVotedTactics;}}
bool AiWriteVote(int level,int tactics){
    char owner[PLATFORM_MAX_PATH],path[PLATFORM_MAX_PATH],marker[64],theater[128];BuildPath(Path_SM,owner,sizeof(owner),"../../custom/zz_codex_lan/owner.txt");File check=OpenFile(owner,"r");if(check==null)return false;check.ReadLine(marker,sizeof(marker));delete check;TrimString(marker);if(!StrEqual(marker,"InsurgencyLocalLan-v1"))return false;
    if(tactics>=4&&aiLayer.BoolValue)strcopy(theater,sizeof(theater),"codex_ai");else aiOriginalTheater.GetString(theater,sizeof(theater));
    for(int i=0;theater[i]!=0;i++)if(!IsCharAlpha(theater[i])&&!IsCharNumeric(theater[i])&&theater[i]!='_'&&theater[i]!='.'&&theater[i]!='-')return false;
    BuildPath(Path_SM,path,sizeof(path),"../../custom/zz_codex_lan/cfg/codex_live_ai.cfg");File file=OpenFile(path,"w");if(file==null)return false;file.WriteLine("// Current room shooting and tactical difficulty votes");file.WriteLine("sm_tactical_ai_preset %d",level);file.WriteLine("sm_tactical_ai_tactics %d",tactics);file.WriteLine("ins_bot_difficulty %d",level>3?3:level);file.WriteLine("mp_theater_override \"%s\"",theater);file.WriteLine("mp_supply_token_bot_base %d",tactics>=4?aiEnhancedSupply.IntValue:aiBaseSupply.IntValue);delete file;FindConVar("mp_theater_override").SetString(theater);return true;
}
void AiVoteDifficulty(int level,bool tacticsOnly=false){
    int overall=tacticsOnly?aiTier.IntValue:level,tactics=tacticsOnly?AiResolveTactics(overall,level):AiTacticalDifficulty();
    if(level<0||level>10||(tacticsOnly&&tactics!=level)){PrintToChatAll("[AI] 难度无效 / Invalid difficulty.");return;}
    bool reload=aiLayer.BoolValue&&((AiTacticalDifficulty()>=4)!=(tactics>=4));
    if(!AiWriteVote(overall,tactics)){PrintToChatAll("[AI] 配置写入失败，难度未变 / Save failed; difficulty unchanged. Restart the room.");return;}
    aiVotedTier=overall;aiVotedTactics=tactics;AiKeepVote();AiApply();ReplayConfig();
    PrintToChatAll("[通过 / Passed] 枪法 / Shooting %d, 战术 / Tactics %d.",overall,tactics-4);
    if(reload){PrintToChatAll("[AI] 配装切换 / Loadout changed: 2 秒后重载 / map reload in 2s.");CreateTimer(2.0,AiReloadMap,_,TIMER_FLAG_NO_MAPCHANGE);}
}
public Action AiReloadMap(Handle timer){char map[128];GetCurrentMap(map,sizeof(map));ServerCommand("changelevel %s checkpoint",map);return Plugin_Stop;}
public Action AiStatus(int client,int args){
    int tactics=AiTacticalDifficulty();
    ReplyToCommand(client,"AI enabled=%d tier=%d/%s tactics=%d nativeDifficulty=%d tce=%d cheats=%d",aiOn.BoolValue&&tactics>=4,aiTier.IntValue,aiLabels[aiTier.IntValue],tactics,FindConVar("ins_bot_difficulty").IntValue,aiTce.BoolValue&&tactics>=4,FindConVar("sv_cheats").IntValue);
    ReplyToCommand(client,"shared_tactics=%d gun_strength=%.3f control_reaction_30m_ms=%.0f friendly_tier=%d last_walk_reject=%d",tactics>=4,AiBaseTier(aiTier.IntValue),aiTier.IntValue>=4?AiGunReaction(30.0,aiTier.IntValue)*1000.0:-1.0,AiBuddyTier(aiTier.IntValue),aiWalkReject);
    ReplyToCommand(client,"tactical_execution=%d throw_error_20m=%.3f post_blast_delay_ms=%.0f custom_gun=%d",tactics,AiThrowErrorUnits(20.0,AiEliteTier(tactics)),AiRushDelay(AiEliteTier(tactics))*1000.0,aiTier.IntValue>=4);
    float cap;aiNative[0].GetBounds(ConVarBound_Upper,cap);ReplyToCommand(client,"combat_fov_bound=%.1f sound_events=%d native_focus_frames=%d friendly_blocked=%d cache_blocked=%d",cap,aiHeardEvents,aiNativeFocusFrames,aiFriendlyBlocked,aiCacheBlocked);
    ReplyToCommand(client,"exact_hearing=%d team_reports=%d support_orders=%d support_plans=%d no_ammo=%d no_arc=%d ally_block=%d draw_cancel=%d",aiExactReports,aiTeamReports,aiSupportOrders,aiSupportPlans,aiThrowNoAmmo,aiThrowNoArc,aiThrowAllyBlocked,aiThrowDrawCancelled);
    ReplyToCommand(client,"active_counterclear=%d confirmed_throws=%d aborted_plans=%d corner_preaim=%d corner_frames=%d hearing_motion_throttle=none",aiCounterclear.BoolValue,aiThrowsConfirmed,aiThrowsAborted,aiCorner.BoolValue,aiCornerFrames);
    ReplyToCommand(client,"buddy_tactics_tier=%d move_recoveries=%d grenade_rush=%d/%d/%d buddy_reports=%d/%d follow=%d lane_clear=%d warning=%d",AiBuddyTier(tactics),aiMoveRecoveries,aiRushPlans,aiRushFrames,aiRushAborts,buddySightReports,buddySoundReports,buddyFollowFrames,buddyLaneClears,buddyWarnings);
    ReplyToCommand(client,"buddy_route_plans=%d blocked=%d detours=%d backoffs=%d moving_fire=%d rear_watch=%d warning_late=%d posture_changes=%d",buddyRoutePlans,buddyRouteBlocked,buddyDetours,buddyBackoffs,buddyMovingFire,buddyRearFrames,buddyWarningLate,aiPostureChanges);
    ReplyToCommand(client,"slice_plans=%d slice_completed=%d slice_aborted=%d",aiSlicePlans,aiSliceCompleted,aiSliceAborted);
    ReplyToCommand(client,"death_reports=%d flank_plans=%d flank_completed=%d",aiDeathReports,aiFlankPlans,aiFlankCompleted);
    char value[64];for(int i=0;i<sizeof(aiNames);i++){aiNative[i].GetString(value,sizeof(value));ReplyToCommand(client,"%s=%s",aiNames[i],value);}return Plugin_Handled;
}

void AiClientReset(int client){aiNativeFocusUntil[client]=0.0;aiCombatUntil[client]=0.0;aiBuddyLastMode[client]=-1;AiTacticsReset(client);AiBuddyReset(client);AiPostureReset(client);}
void AiMapReset(){AiPerceptionMapReset();aiGeometryPlanning=false;for(int i=0;i<sizeof(aiProjectileTeam);i++){aiProjectileTeam[i]=0;aiGrenadeOwner[i]=0;aiGrenadeRef[i]=INVALID_ENT_REFERENCE;aiGrenadeAt[i]=0.0;}for(int i=1;i<=MaxClients;i++)AiClientReset(i);}
public void OnClientPostAdminCheck(int client){AiClientReset(client);JoinAuthorized(client);}
public void OnEntityCreated(int entity,const char[] classname){AiEntityCreated(entity,classname);}
bool AiEnemy(int client){return client>0&&client<=MaxClients&&IsClientInGame(client)&&IsFakeClient(client)&&GetClientTeam(client)==3;}
bool AiBuddy(int client){return client>0&&client<=MaxClients&&IsClientInGame(client)&&IsFakeClient(client)&&GetClientTeam(client)==2&&buddySlot[client]>0;}
bool AiCombatBot(int client){return AiEnemy(client)||AiBuddy(client);}
int AiLevel(int bot){return AiBuddy(bot)?AiBuddyTier(aiTier.IntValue):aiTier.IntValue;}
int AiTacticalDifficulty(){return AiResolveTactics(aiTier.IntValue,aiTacticalTier.IntValue);}
int AiTacticalLevel(int bot){int level=AiTacticalDifficulty();return AiBuddy(bot)?AiBuddyTier(level):level;}
bool AiOpponent(int bot,int target){return AiCombatBot(bot)&&target>0&&target<=MaxClients&&IsClientInGame(target)&&GetClientTeam(target)==(GetClientTeam(bot)==2?3:2);}
bool AiEnemySource(int entity,int depth=0){
    if(entity>0&&entity<=MaxClients)return AiEnemy(entity);if(entity<=MaxClients||!IsValidEntity(entity)||depth>3)return false;
    if(entity<sizeof(aiProjectileTeam)&&aiProjectileTeam[entity]==3)return true;
    int owner=-1;if(HasEntProp(entity,Prop_Send,"m_hThrower"))owner=GetEntPropEnt(entity,Prop_Send,"m_hThrower");if(owner==-1&&HasEntProp(entity,Prop_Data,"m_hOwnerEntity"))owner=GetEntPropEnt(entity,Prop_Data,"m_hOwnerEntity");return owner>0&&owner!=entity&&AiEnemySource(owner,depth+1);
}
void AiEntityCreated(int entity,const char[] classname){
    if(StrEqual(classname,"env_particlesmokegrenade"))SDKHook(entity,SDKHook_SpawnPost,AiSmokeSpawned);
    if(entity>0&&entity<sizeof(aiProjectileTeam)){aiProjectileTeam[entity]=0;aiGrenadeOwner[entity]=0;}
    if(StrEqual(classname,"obj_weapon_cache"))SDKHook(entity,SDKHook_OnTakeDamage,AiCacheDamage);
    if(StrContains(classname,"grenade",false)!=-1||StrContains(classname,"projectile",false)!=-1||StrEqual(classname,"env_explosion"))SDKHook(entity,SDKHook_SpawnPost,AiProjectileSpawned);
}
public void AiProjectileSpawned(int entity){if(entity>MaxClients&&entity<sizeof(aiProjectileTeam)&&AiEnemySource(entity))aiProjectileTeam[entity]=3;}
bool AiPlayerDamage(int victim,int attacker,int inflictor){
    float now=GetGameTime();if(AiCombatBot(victim))aiCombatUntil[victim]=now+2.0;if(AiCombatBot(attacker))aiCombatUntil[attacker]=now+2.0;
    if(aiNoFriendly.BoolValue&&AiEnemy(victim)&&(AiEnemySource(attacker)||AiEnemySource(inflictor))){aiFriendlyBlocked++;return true;}return false;
}
public Action AiCacheDamage(int entity,int &attacker,int &inflictor,float &damage,int &type){if(aiProtectCache.BoolValue&&(AiEnemySource(attacker)||AiEnemySource(inflictor))){damage=0.0;aiCacheBlocked++;return Plugin_Handled;}return Plugin_Continue;}
public bool AiSoundTrace(int entity,int mask,any ignored){return entity==0||entity>MaxClients;}
void AiHearFootstep(int source,float volume){
    if(!aiOn.BoolValue||!aiHearing.BoolValue||source<1||source>MaxClients||!IsClientInGame(source)||!IsPlayerAlive(source)||volume<=0.05)return;
    float soundPos[3],exact[3],sourceEye[3];GetClientAbsOrigin(source,soundPos);exact=soundPos;GetClientEyePosition(source,sourceEye);exact[2]+=(sourceEye[2]-soundPos[2])*0.6;soundPos[2]+=32.0;int firstEnemy,firstBuddy;
    AiBuddyHumanFootstep(source,soundPos,exact,volume);
    for(int bot=1;bot<=MaxClients;bot++)if(AiCombatBot(bot)&&AiOpponent(bot,source)&&IsPlayerAlive(bot)&&AiTacticalLevel(bot)>=4){
        float tier=AiTacticsTier(AiTacticalLevel(bot)),elite=tier,range=AiFootstepRange(550.0+350.0*tier,elite,aiFootstepMetres.FloatValue,volume);
        float eyes[3];GetClientEyePosition(bot,eyes);float distance=GetVectorDistance(eyes,soundPos);if(distance>range)continue;
        Handle trace=TR_TraceRayFilterEx(eyes,soundPos,MASK_SOLID,RayType_EndPoint,AiSoundTrace);bool blocked=TR_DidHit(trace);delete trace;
        if(blocked&&distance>range*AiSoundOcclusion(elite))continue;
        float heard[3];heard=soundPos;float uncertainty=blocked?90.0:20.0;heard[0]+=GetRandomFloat(-uncertainty,uncertainty);heard[1]+=GetRandomFloat(-uncertainty,uncertainty);aiHeardEvents++;
        float memory=AiMemoryDuration(1.5,elite,aiMemorySeconds.FloatValue);AiRememberContact(bot,heard,memory);AiNearHear(bot,heard,memory);
        if(AiExactHearing(distance)){AiIntelGive(bot,exact,GetClientUserId(source));AiNearHear(bot,exact,memory);aiExactReports++;if(AiEnemy(bot)&&firstEnemy==0)firstEnemy=bot;if(AiBuddy(bot)&&firstBuddy==0)firstBuddy=bot;}
    }
    if(firstEnemy>0)AiShareReport(firstEnemy,GetClientUserId(source),exact);
    if(firstBuddy>0)AiShareReport(firstBuddy,GetClientUserId(source),exact);
}
public Action AiSound(int clients[MAXPLAYERS],int &numClients,char sample[PLATFORM_MAX_PATH],int &entity,int &channel,float &volume,int &level,int &pitch,int &flags,char entry[PLATFORM_MAX_PATH],int &seed){
    AiIntelSound(entity,sample,entry,volume,level);
    if(StrContains(sample,"footstep",false)!=-1||StrContains(entry,"footstep",false)!=-1)AiHearFootstep(entity,volume);return Plugin_Continue;
}
float AiYawDelta(float target,float current){float delta=target-current;while(delta>180.0)delta-=360.0;while(delta< -180.0)delta+=360.0;return delta;}
public Action OnPlayerRunCmd(int client,int &buttons,int &impulse,float velocity[3],float angles[3],int &weapon){
    #if defined LOCAL_LAN_TESTING
    if(AiQaFightInput(client,buttons,velocity,angles,weapon))return Plugin_Changed;
    if(AiPostureQaInput(client,buttons,velocity))return Plugin_Changed;
    if(AiBuddyQaInput(client,buttons,velocity,angles))return Plugin_Changed;
    if(CheckpointQaCommand(client,buttons,velocity))return Plugin_Changed;
    if(AiQaTargetCommand(client,buttons,velocity,angles,weapon))return Plugin_Changed;
    #endif
    aiGunOwned[client]=false;
    Action result=AiRunCommand(client,buttons,impulse,velocity,angles,weapon);
    if(AiCombatBot(client)&&IsPlayerAlive(client)&&aiOn.BoolValue&&AiLevel(client)>=4&&!AiBomber(client)){
        if(aiThrowState[client]==0&&AiIntelGun(client)&&(buttons&IN_ATTACK)&&!aiGunOwned[client]){if(!AiIntelAim(client,velocity,angles,buttons))buttons&=~IN_ATTACK;result=Plugin_Changed;}
    }
    if(client>0&&IsClientInGame(client)&&IsFakeClient(client)&&!Human(client)&&GetClientTeam(client)>=2&&IsPlayerAlive(client)&&AiPostureCommand(client,buttons))result=Plugin_Changed;
    #if defined LOCAL_LAN_TESTING
    if(AiBuddyQaPost(client,buttons,velocity))result=Plugin_Changed;
    if(AiQaTargetPost(client,buttons,velocity,weapon,angles))return Plugin_Changed;
    #endif
    if(result==Plugin_Changed&&AiCombatBot(client)&&IsPlayerAlive(client)&&GetEntityMoveType(client)==MOVETYPE_WALK)AiMotionButtons(buttons,velocity);
    if(AiBuddy(client)&&!Human(client)&&IsPlayerAlive(client))ReplayMovement(client,velocity,angles[1]);
    return result;
}
Action AiRunCommand(int client,int &buttons,int &impulse,float velocity[3],float angles[3],int &weapon){
    if(Human(client)){AiBuddyHumanCommand(client,buttons,velocity,angles);return Plugin_Continue;}
    if(!AiCombatBot(client)||!IsPlayerAlive(client))return Plugin_Continue;
    if(aiThrowState[client]>=2){AiGrenadeCommand(client,buttons,velocity,angles,weapon);return Plugin_Changed;}
    if(!aiOn.BoolValue||AiTacticalLevel(client)<4){AiSquadReset(client);if(aiSliceState[client]>0)AiSliceEnd(client,false);if(aiThrowState[client]!=0)return AiCancelThrow(client,buttons,weapon);return Plugin_Continue;}
    if(AiBomber(client))return Plugin_Continue;
    int buddyMode=AiBuddyMode(client);
    if(AiBuddy(client)&&buddyMode!=aiBuddyLastMode[client]){LogMessage("AI_BUDDY_MODE bot=%d mode=%d tier=%d",client,buddyMode,AiLevel(client));aiBuddyLastMode[client]=buddyMode;}
    bool normalChanged=AiNormalMove(client,buttons,velocity);AiVisionProbe(client,angles);AiAimThreatProbe(client);
    float now=GetGameTime();bool focus=AiObserveNativeShot(client,buttons,angles);if(AiEnemy(client))AiBenchmarkFrame(client);
    if(aiThrowState[client]==1){AiGrenadeCommand(client,buttons,velocity,angles,weapon);return Plugin_Changed;}
    if(AiNativeGrenadeCommand(client,buttons,velocity,angles,weapon))return Plugin_Changed;
    if(AiBuddy(client)){AiBuddyCommand(client,buttons,velocity,angles,weapon);return Plugin_Changed;}
    if(AiRecoveryCommand(client,buttons,velocity,angles))return Plugin_Changed;
    if(AiEnemy(client)&&AiRushCommand(client,buttons,velocity,angles)){if(aiSliceState[client]>0)AiSliceEnd(client,false);AiIntelAim(client,velocity,angles,buttons);return Plugin_Changed;}
    if(AiCoverCommand(client,buttons,velocity,angles,weapon)){if(aiSliceState[client]>0)AiSliceEnd(client,false);aiFlankCount[client]=0;aiFlankPending[client]=false;return Plugin_Changed;}
    if(aiThrowState[client]>0){if(aiThrowState[client]==1&&AiThrowMayCancel(client))return AiCancelThrow(client,buttons,weapon);if(AiGrenadeCommand(client,buttons,velocity,angles,weapon))return Plugin_Changed;}
    if(AiTeamSupportCommand(client,buttons,velocity,angles,weapon)){if(aiSliceState[client]>0)AiSliceEnd(client,false);return Plugin_Changed;}
    if(AiTacticalLevel(client)>=4&&AiNearClearCommand(client,buttons,velocity,angles,weapon)){if(aiSliceState[client]>0)AiSliceEnd(client,false);return Plugin_Changed;}
    if(AiCoverSteadyCommand(client,buttons,velocity,angles))return Plugin_Changed;
    if(AiNativePriority(aiThrowState[client],(buttons&IN_ATTACK)!=0,now<aiNativeFocusUntil[client])){
        if(aiSliceState[client]>0)AiSliceEnd(client,false);aiFlankCount[client]=0;aiFlankPending[client]=false;aiNativeFocusFrames++;if(AiEliteCommand(client,velocity,angles,buttons))return Plugin_Changed;if(focus&&!(buttons&IN_ATTACK)&&AiIntelTriggerOnNativeAim(client,buttons))return Plugin_Changed;return normalChanged?Plugin_Changed:Plugin_Continue;
    }
    // Receiving fire suppresses movement tricks, but must not prevent a fresh
    // report from helping a bot turn and return fire for the next two seconds.
    if(aiThrowState[client]==0&&now<aiCombatUntil[client]){if(aiSliceState[client]>0)AiSliceEnd(client,false);if(AiNearClearCommand(client,buttons,velocity,angles,weapon))return Plugin_Changed;return AiIntelAim(client,velocity,angles,buttons)?Plugin_Changed:(normalChanged?Plugin_Changed:Plugin_Continue);}
    if(AiNearClearCommand(client,buttons,velocity,angles,weapon)){if(aiSliceState[client]>0)AiSliceEnd(client,false);return Plugin_Changed;}
    // Leave the assigned flankers moving while the other recipients clear with
    // grenades. Never interrupt an already primed throw to start a flank.
    if((aiThrowState[client]>0||(!aiFlankPending[client]&&aiFlankCount[client]==0))&&AiGrenadeCommand(client,buttons,velocity,angles,weapon)){if(aiSliceState[client]>0)AiSliceEnd(client,false);return Plugin_Changed;}
    if(AiSquadCommand(client,velocity,angles,buttons)){if(aiSliceState[client]>0)AiSliceEnd(client,false);AiIntelAim(client,velocity,angles,buttons);return Plugin_Changed;}
    if(AiCornerCommand(client,velocity,angles,buttons)){AiIntelAim(client,velocity,angles,buttons);return Plugin_Changed;}
    if(AiIntelAim(client,velocity,angles,buttons))return Plugin_Changed;return normalChanged?Plugin_Changed:Plugin_Continue;
}
void AiLogStats(){LogMessage("AI_COORD_TOTALS exact_hearing=%d team_reports=%d support_orders=%d support_plans=%d no_ammo=%d no_arc=%d ally_block=%d draw_cancel=%d",aiExactReports,aiTeamReports,aiSupportOrders,aiSupportPlans,aiThrowNoAmmo,aiThrowNoArc,aiThrowAllyBlocked,aiThrowDrawCancelled);LogMessage("AI_DEFENSE_TOTALS cover_plans=%d arrived=%d evades=%d peeks=%d aborts=%d ray_alerts=%d hits=%d fast_sights=%d sprint_blocks=%d",aiCoverPlans,aiCoverArrived,aiCoverEvades,aiCoverPeeks,aiCoverAborts,aiCoverShotAlerts,aiCoverHitAlerts,aiVisionReports,aiSprintBlocked);LogMessage("AI_ELITE_TOTALS prediction_frames=%d controlled_frames=%d brake_frames=%d near_frames=%d near_plans=%d",aiPredictionFrames,aiEliteFrames,aiBrakeFrames,aiNearFrames,aiNearPlans);LogMessage("AI_HELPER_TOTALS native_focus_frames=%d hearing=%d forced_look=off slice=%d/%d/%d flank=%d/%d death_reports=%d throws=%d aborted_throws=%d",aiNativeFocusFrames,aiHeardEvents,aiSlicePlans,aiSliceCompleted,aiSliceAborted,aiFlankPlans,aiFlankCompleted,aiDeathReports,aiThrowsConfirmed,aiThrowsAborted);LogMessage("AI_INTEL_TOTALS sight=%d gunshot=%d aim_frames=%d fire_frames=%d audio_fallback=%d rifle_pass=%d rifle_fail=%d distant_aimed_shots=%d",aiIntelSightReports,aiIntelShotReports,aiIntelAimFrames,aiIntelFireFrames,aiIntelAudioFallbacks,aiBenchPass,aiBenchFail,aiBenchFarShots);LogMessage("AI_BUDDY_TOTALS human_sight=%d human_sound=%d follow_frames=%d lane_clear=%d grenade_warning=%d",buddySightReports,buddySoundReports,buddyFollowFrames,buddyLaneClears,buddyWarnings);}
#if defined LOCAL_LAN_TESTING
#include "ai_behavior_qa.inc"
#endif









