// The bot body can change stance outside PlayerRunCmd. Gate the shared native
// setter too, so a rejected request cannot create a one-frame crouch/prone.
#include <dhooks>
DynamicDetour aiPostureHook,aiPostureResetHook;
Address aiPostureShared[MAXPLAYERS+1];
int aiPostureNativeBlocked,aiPostureNativeChanges;
void AiPostureNativeBind(int client){
    aiPostureShared[client]=Address_Null;
    if(!IsClientInGame(client)||!IsFakeClient(client))return;
    int shared=GetEntSendPropOffs(client,"m_Shared",true),current=GetEntSendPropOffs(client,"m_iCurrentStance",true);
    // Confirm the live send table against the layout used by the verified
    // Windows signature / Linux symbol; never infer an owner from raw memory.
    if(shared>0&&current-shared==656)aiPostureShared[client]=GetEntityAddress(client)+view_as<Address>(shared);
}
public Action AiPostureSpawn(int bot){aiPostureReady[bot]=false;aiPostureHoldUntil[bot]=0.0;return Plugin_Continue;}
void AiPostureNativeInit(){
    int shared=FindSendPropInfo("CINSPlayer","m_Shared"),current=FindSendPropInfo("CINSPlayer","m_iCurrentStance");
    if(shared<=0||current-shared!=656){LogError("AI_POSTURE unavailable: shared stance send-table layout");return;}
    GameData data=new GameData("insurgency.games");if(data==null)return;
    aiPostureHook=new DynamicDetour(Address_Null,CallConv_THISCALL,ReturnType_Void,ThisPointer_Address);
    aiPostureHook.AddParam(HookParamType_Int);aiPostureHook.AddParam(HookParamType_Float);aiPostureHook.AddParam(HookParamType_Float);
    bool ready=aiPostureHook.SetFromConf(data,SDKConf_Signature,"Tactical_SetCurrentStance")&&aiPostureHook.Enable(Hook_Pre,AiPostureNativeBefore);
    aiPostureResetHook=new DynamicDetour(Address_Null,CallConv_THISCALL,ReturnType_Void,ThisPointer_Address);
    ready=ready&&aiPostureResetHook.SetFromConf(data,SDKConf_Signature,"Tactical_ResetStance")&&aiPostureResetHook.Enable(Hook_Pre,AiPostureNativeReset);delete data;
    if(!ready){delete aiPostureHook;delete aiPostureResetHook;LogError("AI_POSTURE unavailable: native stance gate");}
    else LogMessage("AI_POSTURE ready: native setter gate, bot-only transition delay");
}
int AiPostureNativeOwner(Address shared){
    for(int i=1;i<=MaxClients;i++)if(aiPostureShared[i]==shared&&IsClientInGame(i)&&IsFakeClient(i)&&!Human(i)&&IsPlayerAlive(i))return i;return 0;
}
public MRESReturn AiPostureNativeReset(Address shared){
    int bot=AiPostureNativeOwner(shared);
    if(bot==0||!aiPostureReady[bot]||GameRules_GetProp("m_iGameState")!=4||GetEntityMoveType(bot)!=MOVETYPE_WALK)return MRES_Ignored;
    if(!aiOn.BoolValue||AiTacticalLevel(bot)<4||AiBomber(bot))AiPostureGate(bot,AiStance(bot),0,GetGameTime(),false);
    // ResetStance clears the transition timer and snaps current stance to 0.
    // In a live walking bot, route it through the desired stance instead so
    // normal game movement performs the approved transition. Spawn/death and
    // non-walking state resets still run untouched.
    AiSetDesiredStance(bot,aiPostureApplied[bot]);aiPostureNativeBlocked++;return MRES_Supercede;
}
public MRESReturn AiPostureNativeBefore(Address shared,DHookParam params){
    int bot=AiPostureNativeOwner(shared);
    if(bot==0||!aiPostureReady[bot])return MRES_Ignored;
    int requested=params.Get(1),current=AiStance(bot);
    if(requested<0||requested>2||current<0||current>2)return MRES_Ignored;
    if(requested!=current&&(requested!=aiPostureApplied[bot]||requested==2&&(GetClientTeam(bot)==2||!aiProneAllowed[bot]))){aiPostureNativeBlocked++;return MRES_Supercede;}
    if(requested==current)return MRES_Ignored;
    aiPostureNativeChanges++;aiPostureHoldUntil[bot]=GetGameTime()+AiPostureHold(requested);
    float minimum=AiPostureDelay(current,requested),duration=params.Get(2);
    if(duration<minimum){params.Set(2,minimum);return MRES_ChangedHandled;}
    return MRES_Ignored;
}
