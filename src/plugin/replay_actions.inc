// Diagnostic snapshots never feed positions, traces or decisions back to AI.
float replayActorsAt;
float replayWishX[MAXPLAYERS+1],replayWishY[MAXPLAYERS+1],replayCommandYaw[MAXPLAYERS+1];
void ReplayMovement(int bot,const float velocity[3],float yaw){AiSliceWishWorld(yaw,velocity[0],velocity[1],replayWishX[bot],replayWishY[bot]);replayCommandYaw[bot]=yaw;}
int replayActorPass,replayDecisionCount,replayGrenadeCount,replayHumanShots;
char replaySession[64];int replayPart;

void ReplayDecision(int bot,const char[] action){
    if(replayFile==null||!AiCombatBot(bot))return;
    char fields[768];float now=GetGameTime();replayDecisionCount++;
    FormatEx(fields,sizeof(fields),",\"userid\":%d,\"team\":%d,\"action\":\"%s\",\"gun_tier\":%d,\"tactics_tier\":%d,\"throw_state\":%d,\"cover_state\":%d,\"intel_subject\":%d,\"intel_age\":%.3f,\"contact_x\":%.1f,\"contact_y\":%.1f,\"contact_z\":%.1f,\"aimed\":%d,\"under_fire\":%d,\"recovering_move\":%d",ReplayUser(bot),GetClientTeam(bot),action,AiLevel(bot),AiTacticalLevel(bot),aiThrowState[bot],aiCoverState[bot],aiIntelSubject[bot],now<aiIntelUntil[bot]?now-aiIntelReportAt[bot]:-1.0,aiContactPos[bot][0],aiContactPos[bot][1],aiContactPos[bot][2],now<aiAimedUntil[bot],now<aiCoverPressure[bot],now<aiMoveRecoverUntil[bot]);ReplayRow("ai_decision",fields);
}
int ReplayReserve(int client,int item){
    if(item<=MaxClients||!IsValidEntity(item)||!HasEntProp(item,Prop_Send,"m_iPrimaryAmmoType"))return -1;
    int ammo=GetEntProp(item,Prop_Send,"m_iPrimaryAmmoType");return ammo>=0&&ammo<GetEntPropArraySize(client,Prop_Send,"m_iAmmo")?GetEntProp(client,Prop_Send,"m_iAmmo",4,ammo):-1;
}
void ReplayActors(){
    bool playing;for(int i=1;i<=MaxClients;i++)if(ReplayHuman(i)){playing=true;break;}if(!playing)return;
    float now=GetGameTime();replayActorPass++;
    for(int client=1;client<=MaxClients;client++)if(ReplayHuman(client)||(AiCombatBot(client)&&replayActorPass%2==0)){
        bool human=ReplayHuman(client),alive=IsPlayerAlive(client);float pos[3],eyes[3],angles[3],velocity[3];GetClientAbsOrigin(client,pos);GetClientEyePosition(client,eyes);GetClientEyeAngles(client,angles);GetEntPropVector(client,Prop_Data,"m_vecAbsVelocity",velocity);
        int held=GetEntPropEnt(client,Prop_Send,"m_hActiveWeapon"),clip=-1,flash,frag;char weapon[64]="none",safe[128];
        if(held>MaxClients&&IsValidEntity(held)){GetEntityClassname(held,weapon,sizeof(weapon));if(HasEntProp(held,Prop_Send,"m_iClip1"))clip=GetEntProp(held,Prop_Send,"m_iClip1");}
        for(int slot=0;slot<GetEntPropArraySize(client,Prop_Send,"m_hMyWeapons");slot++){int item=GetEntPropEnt(client,Prop_Send,"m_hMyWeapons",slot);if(!AiThrowable(item))continue;char kind[64];GetEntityClassname(item,kind,sizeof(kind));int reserve=ReplayReserve(client,item);if(reserve<0)continue;if(StrEqual(kind,"weapon_m84"))flash+=reserve;else if(StrEqual(kind,"weapon_m67")||StrEqual(kind,"weapon_f1"))frag+=reserve;}
        ReplayEscape(weapon,safe,sizeof(safe));char fields[2400];
        FormatEx(fields,sizeof(fields),",\"userid\":%d,\"human\":%d,\"team\":%d,\"life\":%d,\"alive\":%d,\"hp\":%d,\"armor_gear\":%d,\"x\":%.1f,\"y\":%.1f,\"z\":%.1f,\"eye_z\":%.1f,\"pitch\":%.1f,\"yaw\":%.1f,\"vx\":%.1f,\"vy\":%.1f,\"vz\":%.1f,\"weapon\":\"%s\",\"clip\":%d,\"reserve\":%d,\"flashes\":%d,\"frags\":%d,\"buttons\":%d,\"observer_mode\":%d,\"observer_target\":%d,\"budget\":%d,\"used\":%d,\"supply\":%d,\"supply_left\":%d",ReplayUser(client),human,GetClientTeam(client),replayLife[client],alive,GetClientHealth(client),ReplayArmor(client),pos[0],pos[1],pos[2],eyes[2],angles[0],angles[1],velocity[0],velocity[1],velocity[2],safe,clip,ReplayReserve(client,held),flash,frag,GetClientButtons(client),GetEntProp(client,Prop_Send,"m_iObserverMode"),ReplayUser(GetEntPropEnt(client,Prop_Send,"m_hObserverTarget")),Budget(),spent[client],GetEntProp(client,Prop_Send,"m_nRecievedTokens"),GetEntProp(client,Prop_Send,"m_nAvailableTokens"));
        if(!human)Format(fields,sizeof(fields),"%s,\"tier\":%d,\"tactics_tier\":%d,\"throw_state\":%d,\"cover_state\":%d,\"slice_state\":%d,\"rush\":%d,\"move_recovery\":%d,\"queued_throw\":%d,\"aimed\":%d,\"under_fire\":%d,\"intel_subject\":%d,\"intel_age\":%.3f,\"intel_x\":%.1f,\"intel_y\":%.1f,\"intel_z\":%.1f,\"throw_x\":%.1f,\"throw_y\":%.1f,\"throw_z\":%.1f",fields,AiLevel(client),AiTacticalLevel(client),aiThrowState[client],aiCoverState[client],aiSliceState[client],now<aiRushUntil[client],now<aiMoveRecoverUntil[client],now<aiThrowReadyUntil[client],now<aiAimedUntil[client],now<aiCoverPressure[client],aiIntelSubject[client],now<aiIntelUntil[client]?now-aiIntelReportAt[client]:-1.0,aiIntelPos[client][0],aiIntelPos[client][1],aiIntelPos[client][2],aiThrowTarget[client][0],aiThrowTarget[client][1],aiThrowTarget[client][2]);
        Format(fields,sizeof(fields),"%s,\"stance\":%d,\"desired_stance\":%d",fields,AiStance(client),AiStance(client,true));
        if(AiBuddy(client)&&!human){float distance;int owner=AiBuddyOwner(client,distance);Format(fields,sizeof(fields),"%s,\"buddy_owner\":%d,\"buddy_distance_m\":%.2f,\"buddy_rank\":%d,\"buddy_sector\":%.1f,\"buddy_regroup\":%d,\"buddy_route_cursor\":%d,\"buddy_route_valid\":%d",fields,ReplayUser(owner),distance/52.5,AiBuddyRank(client),owner>0?AiBuddySector(client,owner):0.0,buddyRegrouping[client],buddyRouteCursor[client],buddyRouteValid[client]);}
        if(AiBuddy(client)&&!human)Format(fields,sizeof(fields),"%s,\"buddy_backoff\":%d,\"buddy_route_variant\":%d,\"buddy_goal_x\":%.1f,\"buddy_goal_y\":%.1f",fields,now<buddyBackoffUntil[client],buddyRouteVariant[client],buddyRouteGoal[client][0],buddyRouteGoal[client][1]);
        if(AiBuddy(client)&&!human)Format(fields,sizeof(fields),"%s,\"buddy_native_ready\":%d,\"buddy_native_active\":%d,\"buddy_native_order_age\":%.2f,\"buddy_local_position\":%d,\"buddy_trail_link\":%d,\"buddy_goal_z\":%.1f",fields,buddyNativeReady,buddyNativeActive[client],buddyNativeSent[client]>0.0?now-buddyNativeSent[client]:-1.0,buddyLocal[client],buddyTrailLink[client],buddyRouteGoal[client][2]);
        if(AiBuddy(client)&&!human)Format(fields,sizeof(fields),"%s,\"buddy_station\":%d,\"buddy_station_x\":%.1f,\"buddy_station_y\":%.1f,\"buddy_station_z\":%.1f,\"buddy_station_seconds\":%.2f",fields,buddyStationActive[client],buddyStationGoal[client][0],buddyStationGoal[client][1],buddyStationGoal[client][2],buddyStationActive[client]?buddyStationUntil[client]-now:0.0);
        if(AiBuddy(client)&&!human)Format(fields,sizeof(fields),"%s,\"wish_x\":%.1f,\"wish_y\":%.1f,\"command_yaw\":%.1f",fields,replayWishX[client],replayWishY[client],replayCommandYaw[client]);
        ReplayRow("actor_state",fields);
    }
}
public void ReplayWeaponFire(Event event,const char[] name,bool dont){
    int client=GetClientOfUserId(event.GetInt("userid"));if(replayFile==null||!ReplayHuman(client))return;
    float pos[3],angles[3];GetClientEyePosition(client,pos);GetClientEyeAngles(client,angles);char weapon[64],safe[128],fields[512];GetClientWeapon(client,weapon,sizeof(weapon));ReplayEscape(weapon,safe,sizeof(safe));replayHumanShots++;
    FormatEx(fields,sizeof(fields),",\"userid\":%d,\"life\":%d,\"weapon\":\"%s\",\"x\":%.1f,\"y\":%.1f,\"z\":%.1f,\"pitch\":%.2f,\"yaw\":%.2f",ReplayUser(client),replayLife[client],safe,pos[0],pos[1],pos[2],angles[0],angles[1]);ReplayRow("player_fire",fields);
}
public void ReplayGrenade(Event event,const char[] name,bool dont){
    if(replayFile==null)return;int client=GetClientOfUserId(event.GetInt("userid")),entity=event.GetInt("entityid");float pos[3];pos[0]=event.GetFloat("x");pos[1]=event.GetFloat("y");pos[2]=event.GetFloat("z");char kind[64]="unknown",safe[128],fields[640];
    if(entity>MaxClients&&IsValidEntity(entity)){GetEntityClassname(entity,kind,sizeof(kind));GetEntPropVector(entity,Prop_Send,"m_vecOrigin",pos);}else event.GetString("weapon",kind,sizeof(kind),"unknown");
    ReplayEscape(kind,safe,sizeof(safe));replayGrenadeCount++;FormatEx(fields,sizeof(fields),",\"userid\":%d,\"team\":%d,\"entity\":%d,\"kind\":\"%s\",\"x\":%.1f,\"y\":%.1f,\"z\":%.1f",ReplayUser(client),ReplayUser(client)>0?GetClientTeam(client):0,entity,safe,pos[0],pos[1],pos[2]);ReplayRow(name,fields);
}

void ReplayBuddyCounters(){
    char row[640];FormatEx(row,sizeof(row),",\"route_plans\":%d,\"route_blocked\":%d,\"side_lanes\":%d,\"backoffs\":%d,\"moving_fire_frames\":%d,\"rear_watch_frames\":%d,\"warning_late\":%d,\"posture_changes\":%d,\"yield_frames\":%d,\"separation_frames\":%d",buddyRoutePlans,buddyRouteBlocked,buddyDetours,buddyBackoffs,buddyMovingFire,buddyRearFrames,buddyWarningLate,aiPostureChanges,buddyYields,buddySeparationFrames);ReplayRow("squad_counters",row);
}
