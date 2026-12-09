// Historical native FRIENDLY spawn locations, separated by attack objective.
// Never derive fallback coordinates from enemy spawns or live combat positions.
#define SPAWN_HISTORY 12
ConVar spawnSafety,spawnSafetyMetres;
float spawnHistoryPos[STAGES][SPAWN_HISTORY][3],spawnHistoryAngles[STAGES][SPAWN_HISTORY][3];
int spawnHistoryCount[STAGES];
void SpawnSafetyInit(){spawnSafety=CreateConVar("sm_tactical_spawn_safe","1","Use an earlier friendly spawn if enemies camp the current respawn");spawnSafetyMetres=CreateConVar("sm_tactical_spawn_radius","50","Enemy-bot exclusion radius, approximate map metres",0,true,10.0,true,100.0);}
void SpawnHistoryReset(){for(int point=0;point<STAGES;point++)spawnHistoryCount[point]=0;}
void SpawnHistoryAdd(int point,const float pos[3],const float angles[3]){
    if(point<0||point>=STAGES||spawnHistoryCount[point]>=SPAWN_HISTORY)return;
    for(int n=0;n<spawnHistoryCount[point];n++)if(GetVectorDistance(pos,spawnHistoryPos[point][n])<24.0)return;
    int slot=spawnHistoryCount[point]++;spawnHistoryPos[point][slot]=pos;spawnHistoryAngles[point][slot]=angles;
}
bool SpawnFriendlyZone(int zone){return HasEntProp(zone,Prop_Data,"m_iTeamNum")&&GetEntProp(zone,Prop_Data,"m_iTeamNum")==2&&HasEntProp(zone,Prop_Data,"m_bDisabled")&&!GetEntProp(zone,Prop_Data,"m_bDisabled");}
void SpawnRememberNative(int client){
    if(stage<0||recovering||waitingRetry||defending)return;int zone=-1;
    while((zone=FindEntityByClassname(zone,"ins_spawnzone"))!=-1)if(SpawnFriendlyZone(zone)&&HoldBodyInZone(client,zone)){float pos[3],angles[3];GetClientAbsOrigin(client,pos);GetClientEyeAngles(client,angles);SpawnHistoryAdd(stage,pos,angles);return;}
}
public void SpawnCaptureStage(any point){
    if(point!=stage||point<0||point>=STAGES||!active||recovering||waitingRetry||defending||GameRules_GetProp("m_bCounterAttack"))return;
    int actor;for(int client=1;client<=MaxClients;client++)if(Human(client)&&IsPlayerAlive(client)){actor=client;break;}if(actor==0)return;
    int zone=-1;while((zone=FindEntityByClassname(zone,"ins_spawnzone"))!=-1)if(SpawnFriendlyZone(zone)){
        float origin[3],mins[3],maxs[3],angles[3];GetEntPropVector(zone,Prop_Data,"m_vecAbsOrigin",origin);GetEntPropVector(zone,Prop_Send,"m_vecMins",mins);GetEntPropVector(zone,Prop_Send,"m_vecMaxs",maxs);
        float fractions[3]={0.5,0.25,0.75};
        for(int x=0;x<3;x++)for(int y=0;y<3;y++){
            float top[3],bottom[3],floor[3],safe[3],body[3];top=origin;top[0]+=mins[0]+(maxs[0]-mins[0])*fractions[x];top[1]+=mins[1]+(maxs[1]-mins[1])*fractions[y];top[2]+=maxs[2]-2.0;bottom=top;bottom[2]=origin[2]+mins[2]-72.0;
            Handle trace=TR_TraceRayFilterEx(top,bottom,MASK_PLAYERSOLID,RayType_EndPoint,FloorFilter,actor);bool hit=TR_DidHit(trace)&&!TR_StartSolid(trace);if(hit)TR_GetEndPosition(floor,trace);delete trace;if(!hit)continue;floor[2]+=2.0;
            if(!SafePosition(floor,actor,safe))continue;body=safe;body[2]+=36.0;if(TR_GetPointContentsEnt(zone,body)==0)continue;SpawnHistoryAdd(point,safe,angles);
        }
    }
    LogMessage("SPAWN_HISTORY point=%d native_friendly_locations=%d",point,spawnHistoryCount[point]);
}
public Action SpawnCaptureLater(Handle timer,any point){SpawnCaptureStage(point);return Plugin_Stop;}
float SpawnEnemyDistance(const float pos[3]){
    float nearest=999999.0;for(int bot=1;bot<=MaxClients;bot++)if(AiEnemy(bot)&&IsPlayerAlive(bot)){float enemy[3];GetClientAbsOrigin(bot,enemy);float distance=GetVectorDistance(pos,enemy);if(distance<nearest)nearest=distance;}return nearest;
}
bool SpawnChoosePosition(int client,const float desired[3],float angles[3],float chosen[3]){
    bool current=SafePosition(desired,client,chosen);if(!spawnSafety.BoolValue)return current;
    float radius=spawnSafetyMetres.FloatValue*52.5,bestDistance=current?SpawnEnemyDistance(chosen):-1.0;
    if(current&&bestDistance>=radius)return true;
    float best[3],bestAngles[3];if(current){best=chosen;bestAngles=angles;}bool found=current;int selected=-1;
    for(int point=stage-1;point>=0;point--){
        for(int n=0;n<spawnHistoryCount[point];n++){
            float safe[3];if(!SafePosition(spawnHistoryPos[point][n],client,safe))continue;float distance=SpawnEnemyDistance(safe);
            if(distance>=radius){chosen=safe;angles=spawnHistoryAngles[point][n];LogMessage("SPAWN_FALLBACK userid=%d current=%d earlier=%d radius_m=%.0f enemy_m=%.1f",GetClientUserId(client),stage,point,spawnSafetyMetres.FloatValue,distance/52.5);return true;}
            if(!found||distance>bestDistance){found=true;best=safe;bestAngles=spawnHistoryAngles[point][n];bestDistance=distance;selected=point;}
        }
    }
    if(found){chosen=best;angles=bestAngles;LogMessage("SPAWN_FALLBACK_LIMIT userid=%d stage=%d earlier=%d nearest_enemy_m=%.1f reason=no_clear_known_spawn",GetClientUserId(client),stage,selected,bestDistance/52.5);}
    return found;
}
