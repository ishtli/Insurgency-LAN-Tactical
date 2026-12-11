// First deployment is free. An existing identity keeps its own stage ledger;
// rejoining cannot borrow another player's larger remaining allocation.
bool joinPending[MAXPLAYERS+1],joinLoadout[MAXPLAYERS+1],joinAdmitted[MAXPLAYERS+1];
int joinAttempts[MAXPLAYERS+1];
float joinAfter[MAXPLAYERS+1];
#if defined LOCAL_LAN_TESTING
bool joinQaHuman[MAXPLAYERS+1];
#endif
bool JoinHumanClient(int client){
    if(client<1||client>MaxClients||!IsClientInGame(client))return false;
    #if defined LOCAL_LAN_TESTING
    if(joinQaHuman[client])return true;
    #endif
    return !IsFakeClient(client);
}
bool JoinIdentity(int client,char[] key,int size){
    #if defined LOCAL_LAN_TESTING
    if(joinQaHuman[client]){Format(key,size,"qa_join_%d",GetClientUserId(client));return true;}
    #endif
    return GetClientAuthId(client,AuthId_SteamID64,key,size);
}
void JoinInit(){AddCommandListener(JoinInventory,"inventory_confirm");HookEvent("player_team",JoinTeam,EventHookMode_Post);}
void JoinClient(int client){joinPending[client]=!IsFakeClient(client)&&!attachingExisting;joinLoadout[client]=false;joinAdmitted[client]=!IsFakeClient(client)&&attachingExisting;joinAttempts[client]=0;joinAfter[client]=0.0;}
public Action RoomStatus(int args){char map[128];GetCurrentMap(map,sizeof(map));int enemies;for(int i=1;i<=MaxClients;i++)if(AiEnemy(i)&&IsPlayerAlive(i))enemies++;PrintToServer("TACTICAL_ROOM map=%s humans=%d friendlies=%d enemies=%d capacity=4",map,SquadHumans(),FriendlyBots(),enemies);return Plugin_Handled;}
int SquadHumans(){int count;for(int i=1;i<=MaxClients;i++)if(JoinHumanClient(i)&&!IsClientInKickQueue(i))count++;return count;}
void JoinAuthorized(int client){
    if(!JoinHumanClient(client)||IsClientInKickQueue(client))return;
    int admitted;for(int i=1;i<=MaxClients;i++)if(i!=client&&JoinHumanClient(i)&&joinAdmitted[i]&&!IsClientInKickQueue(i))admitted++;
    if(admitted>=4){joinPending[client]=false;KickClient(client,"This co-op room supports 4 human players. / 真人已满 4 人。");return;}
    joinAdmitted[client]=true;SyncBuddies(false);
}
public Action JoinInventory(int client,const char[] command,int argc){if(client>0&&client<=MaxClients&&IsClientInGame(client)&&!IsFakeClient(client)&&joinPending[client]){joinLoadout[client]=true;joinAttempts[client]=0;joinAfter[client]=GetGameTime()+0.25;}return Plugin_Continue;}
public void JoinTeam(Event event,const char[] name,bool silent){int client=GetClientOfUserId(event.GetInt("userid"));if(client>0&&IsClientInGame(client)&&!IsFakeClient(client))RequestFrame(JoinTeamLater,GetClientUserId(client));}
public void JoinTeamLater(any userid){int client=GetClientOfUserId(userid);if(client>0&&IsClientInGame(client)&&!IsFakeClient(client)){if(!joinAdmitted[client])JoinAuthorized(client);SyncBuddies(false);}}
bool JoinAssignQuota(int client){
    if(!joinPending[client]||!Human(client))return false;
    char identity[64];if(!JoinIdentity(client,identity,sizeof(identity)))return false;
    int known;if(ledger.GetValue(identity,known)){spent[client]=known;seenSpawn[client]=true;joinPending[client]=false;
        // Some maps immediately deploy reconnecting clients natively. That is a
        // personal respawn, not another free first deployment.
        if(stageOn.BoolValue&&active&&IsPlayerAlive(client)){if(spent[client]<Budget())Spend(client);else ForcePlayerSuicide(client);}
        ReplayEvent("rejoin_preserved",client);return false;}
    int maximum;bool other;for(int i=1;i<=MaxClients;i++)if(i!=client&&Human(i)&&seenSpawn[i]){other=true;int remaining=Budget()-spent[i];if(remaining>maximum)maximum=remaining;}
    spent[client]=Budget()-LifeJoinRemaining(Budget(),maximum,other);return true;
}
void JoinComplete(int client){if(!joinPending[client]||!IsPlayerAlive(client))return;joinPending[client]=false;seenSpawn[client]=true;Remember(client);QueuePlacement(client);LogMessage("LATE_JOIN_DEPLOY userid=%d stage=%d remaining=%d budget=%d",GetClientUserId(client),stage,Budget()-spent[client],Budget());ReplayEvent("late_join_deploy",client);}
void JoinSpawn(int client){if(joinPending[client]&&Human(client)&&JoinAssignQuota(client))JoinComplete(client);}
void JoinPulse(){
    for(int client=1;client<=MaxClients;client++)if(joinPending[client]&&joinAdmitted[client]&&Human(client)&&!IsClientInKickQueue(client)){
        if(recovering||waitingRetry||GetGameTime()<joinAfter[client])continue;
        int state=GameRules_GetProp("m_iGameState");if(state!=3&&state!=4)continue;
        if(IsPlayerAlive(client)){if(JoinAssignQuota(client))JoinComplete(client);continue;}
        if(!joinLoadout[client]||joinAttempts[client]>=3)continue;
        if(HasEntProp(client,Prop_Send,"m_nClassTemplateHandle")&&GetEntProp(client,Prop_Send,"m_nClassTemplateHandle")==255)continue;
        // inventory_confirm is processed by the game before this later pulse.
        if(!JoinAssignQuota(client))continue;
        joinAttempts[client]++;joinAfter[client]=GetGameTime()+2.0;SDKCall(forceRespawn,client);
        if(IsPlayerAlive(client))JoinComplete(client);else LogError("LATE_JOIN_PENDING userid=%d attempt=%d; waiting for a valid class/loadout",GetClientUserId(client),joinAttempts[client]);
    }
}
