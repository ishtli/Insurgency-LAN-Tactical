// Native capture counts represent eligibility to cap/block, not physical team
// presence. Test the linked brush volume directly, even while capture is locked.
#define HOLD_ZONES 24
int holdZoneRefs[HOLD_ZONES],holdZoneCount;
bool holdZoneDisabledByUs[HOLD_ZONES];
bool holdHumanPresent,holdBuddyPresent,holdEnemyPresent;
void HoldZonesClear(){holdZoneCount=0;holdHumanPresent=false;holdBuddyPresent=false;holdEnemyPresent=false;for(int i=0;i<HOLD_ZONES;i++)holdZoneDisabledByUs[i]=false;}
void HoldZonesShield(){
    for(int i=0;i<holdZoneCount;i++){int zone=EntRefToEntIndex(holdZoneRefs[i]);if(zone>MaxClients&&IsValidEntity(zone)&&HasEntProp(zone,Prop_Data,"m_bDisabled")&&!GetEntProp(zone,Prop_Data,"m_bDisabled")){if(AcceptEntityInput(zone,"Disable"))holdZoneDisabledByUs[i]=true;}}
}
void HoldZonesRestore(bool advanced){
    // Successful native advancement owns the obsolete zone now. Re-enabling it
    // would reopen the previous objective; only undo our changes on retry/unload.
    if(advanced)return;
    for(int i=0;i<holdZoneCount;i++)if(holdZoneDisabledByUs[i]){int zone=EntRefToEntIndex(holdZoneRefs[i]);if(zone>MaxClients&&IsValidEntity(zone)&&HasEntProp(zone,Prop_Data,"m_bDisabled")&&GetEntProp(zone,Prop_Data,"m_bDisabled"))AcceptEntityInput(zone,"Enable");}
}
void HoldZonesBind(int point){
    HoldZonesClear();int cp=PointFor(point);if(cp==-1){LogError("Hold point %d marker unavailable; timer stays paused",point);return;}char name[128],linked[128];GetEntPropString(cp,Prop_Data,"m_iName",name,sizeof(name));int zone=-1;
    while((zone=FindEntityByClassname(zone,"trigger_capture_zone"))!=-1){GetEntPropString(zone,Prop_Data,"m_iszCapPointName",linked,sizeof(linked));if(StrEqual(name,linked,false)&&holdZoneCount<HOLD_ZONES)holdZoneRefs[holdZoneCount++]=EntIndexToEntRef(zone);}
    LogMessage("HOLD_ZONES_BOUND point=%d zones=%d",point,holdZoneCount);if(holdZoneCount==0)LogError("Hold point %d has no linked capture brush; timer stays paused",point);
}
bool HoldBodyInZone(int client,int zone){
    float origin[3];float mins[3];float maxs[3];GetClientAbsOrigin(client,origin);GetClientMins(client,mins);GetClientMaxs(client,maxs);
    Handle trace=TR_ClipRayHullToEntityEx(origin,origin,mins,maxs,MASK_ALL,zone);
    bool inside=TR_StartSolid(trace)||TR_AllSolid(trace)||TR_DidHit(trace);delete trace;if(inside)return true;
    // Direct point-contents queries also cover non-solid/disabled BSP triggers.
    float test[3];test=origin;test[2]+=2.0;if(TR_GetPointContentsEnt(zone,test)!=0)return true;
    test[2]=origin[2]+(mins[2]+maxs[2])*0.5;if(TR_GetPointContentsEnt(zone,test)!=0)return true;
    test[2]=origin[2]+maxs[2]-2.0;return TR_GetPointContentsEnt(zone,test)!=0;
}
bool HoldZonesValid(){for(int i=0;i<holdZoneCount;i++){int zone=EntRefToEntIndex(holdZoneRefs[i]);if(zone>MaxClients&&IsValidEntity(zone))return true;}return false;}
void HoldDefendersInside(bool &human,bool &buddy){
    human=false;buddy=false;
    for(int client=1;client<=MaxClients;client++)if(IsClientInGame(client)&&GetClientTeam(client)==2&&IsPlayerAlive(client))for(int i=0;i<holdZoneCount;i++){
        int zone=EntRefToEntIndex(holdZoneRefs[i]);if(zone>MaxClients&&IsValidEntity(zone)&&HoldBodyInZone(client,zone)){
            if(Human(client))human=true;else if(IsFakeClient(client))buddy=true;break;
        }
    }
}
bool HoldDefendersPresent(){return holdHumanPresent||holdBuddyPresent;}
int HoldEnemiesInside(){
    int count;for(int client=1;client<=MaxClients;client++)if(AiEnemy(client)&&IsPlayerAlive(client))for(int i=0;i<holdZoneCount;i++){int zone=EntRefToEntIndex(holdZoneRefs[i]);if(zone>MaxClients&&IsValidEntity(zone)&&HoldBodyInZone(client,zone)){count++;break;}}return count;
}
