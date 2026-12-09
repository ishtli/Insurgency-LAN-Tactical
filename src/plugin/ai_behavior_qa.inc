// Compiled only into the isolated QA plugin. Never ship this file's commands.
public Action AiQa(int args){
    for(int i=1;i<=MaxClients;i++)if(IsClientInGame(i)&&!IsFakeClient(i)){PrintToServer("AI_QA refused: real player connected");return Plugin_Handled;}
    char mode[24];GetCmdArg(1,mode,sizeof(mode));int enemy[2],count,ally;
    for(int i=1;i<=MaxClients;i++)if(IsClientInGame(i)&&IsPlayerAlive(i)){if(GetClientTeam(i)==2)ally=i;else if(AiEnemy(i)&&count<2)enemy[count++]=i;}
    PrintToServer("AI_QA state=%d enemies=%d ally=%d",GameRules_GetProp("m_iGameState"),count,ally);
    if(StrEqual(mode,"inventory")){
        char classname[80];for(int i=1;i<=MaxClients;i++)if(IsClientInGame(i)&&IsPlayerAlive(i)){PrintToServer("AI_QA unit=%d team=%d hp=%d",i,GetClientTeam(i),GetClientHealth(i));int size=GetEntPropArraySize(i,Prop_Send,"m_hMyWeapons");for(int a=0;a<size;a++){int w=GetEntPropEnt(i,Prop_Send,"m_hMyWeapons",a);if(w>MaxClients&&IsValidEntity(w)){GetEntityClassname(w,classname,sizeof(classname));int clip=HasEntProp(w,Prop_Send,"m_iClip1")?GetEntProp(w,Prop_Send,"m_iClip1"):-1;PrintToServer("AI_QA weapon unit=%d class=%s clip=%d",i,classname,clip);}}}return Plugin_Handled;
    }
    if(count==0)return Plugin_Handled;
    if(StrEqual(mode,"damage")&&count==2&&ally>0){
        int before=GetClientHealth(enemy[1]);SDKHooks_TakeDamage(enemy[1],enemy[0],enemy[0],10.0,DMG_BULLET);PrintToServer("AI_QA enemy_friendly before=%d after=%d",before,GetClientHealth(enemy[1]));
        before=GetClientHealth(enemy[1]);SDKHooks_TakeDamage(enemy[1],ally,ally,10.0,DMG_BULLET);PrintToServer("AI_QA security_hits_enemy before=%d after=%d",before,GetClientHealth(enemy[1]));
        before=GetClientHealth(ally);SDKHooks_TakeDamage(ally,enemy[0],enemy[0],10.0,DMG_BULLET);PrintToServer("AI_QA enemy_hits_security before=%d after=%d",before,GetClientHealth(ally));
        int cache=-1;while((cache=FindEntityByClassname(cache,"obj_weapon_cache"))!=-1){if(GetEntProp(cache,Prop_Data,"m_iHealth")<=0)continue;before=GetEntProp(cache,Prop_Data,"m_iHealth");SDKHooks_TakeDamage(cache,enemy[0],enemy[0],4.0,DMG_BLAST);int after=GetEntProp(cache,Prop_Data,"m_iHealth");PrintToServer("AI_QA enemy_hits_cache before=%d after=%d",before,after);SDKHooks_TakeDamage(cache,ally,ally,4.0,DMG_BLAST);PrintToServer("AI_QA security_hits_cache before=%d after=%d",after,GetEntProp(cache,Prop_Data,"m_iHealth"));break;}
    }else if(StrEqual(mode,"sound")&&ally>0){
        float pos[3],safe[3],face[3];GetClientAbsOrigin(ally,pos);pos[0]+=160.0;if(SafePosition(pos,enemy[0],safe)){face[1]=0.0;TeleportEntity(enemy[0],safe,face,NULL_VECTOR);aiCombatUntil[enemy[0]]=0.0;PrecacheSound("player/footsteps/concrete1.wav",true);EmitSoundToAll("player/footsteps/concrete1.wav",ally,SNDCHAN_BODY,SNDLEVEL_NORMAL);PrintToServer("AI_QA sound emitted nearby; heard=%d",aiHeardEvents);}
    }
    return Plugin_Handled;
}
