// Checkpoint::Think uses a private absolute end time and can also finish early
// when the last enemy dies. The general round-pause flag covers neither branch.
// These signatures and the end-time offset are verified against both binaries.
DynamicDetour holdThinkHook,holdFinishHook;
Handle holdFinishCall;
Address holdRules;
int holdEndOffset,holdClockPoint=-1,holdEarlyBlocked;
float holdControlSeconds,holdControlElapsed,holdControlLast,holdClockLogAt;
bool holdNativeReady,holdControlPresent,holdClockFault;

void HoldNativeInit(){
    GameData data=new GameData("insurgency.games");if(data==null)return;
    holdEndOffset=data.GetOffset("Tactical_CounterEndTime");
    holdThinkHook=new DynamicDetour(Address_Null,CallConv_THISCALL,ReturnType_Void,ThisPointer_Address);
    bool ready=holdEndOffset>0&&holdThinkHook.SetFromConf(data,SDKConf_Signature,"Tactical_CheckpointThink")&&holdThinkHook.Enable(Hook_Pre,HoldNativeThink);
    holdFinishHook=new DynamicDetour(Address_Null,CallConv_THISCALL,ReturnType_Void,ThisPointer_Address);
    ready=ready&&holdFinishHook.SetFromConf(data,SDKConf_Signature,"Tactical_CounterWaveFinished")&&holdFinishHook.Enable(Hook_Pre,HoldNativeFinish);
    StartPrepSDKCall(SDKCall_Raw);bool found=PrepSDKCall_SetFromConf(data,SDKConf_Signature,"Tactical_CounterWaveFinished");holdFinishCall=EndPrepSDKCall();delete data;
    holdNativeReady=ready&&found&&holdFinishCall!=null;
    if(!holdNativeReady){delete holdThinkHook;delete holdFinishHook;delete holdFinishCall;LogError("HOLD_NATIVE unavailable: checkpoint clock/finish guard");}
    else LogMessage("HOLD_NATIVE ready: living Security control clock and early-finish guard");
}
void HoldNativeReset(){holdRules=Address_Null;holdClockPoint=-1;holdControlSeconds=0.0;holdControlElapsed=0.0;holdControlLast=0.0;holdClockLogAt=0.0;holdControlPresent=false;holdClockFault=false;}
bool HoldNativeEnabled(){return stageOn!=null&&stageOn.BoolValue&&active&&stage>=0&&GameRules_GetProp("m_iGameState")==4&&GameRules_GetProp("m_bCounterAttack")!=0;}
void HoldNativeTick(Address rules){
    if(!holdNativeReady||!HoldNativeEnabled()){HoldNativeReset();return;}
    float now=GetGameTime();
    if(holdClockPoint!=stage||holdRules!=rules){
        holdRules=rules;holdClockPoint=stage;holdControlElapsed=0.0;holdControlLast=now;
        float nativeEnd=view_as<float>(LoadFromAddress(rules+view_as<Address>(holdEndOffset),NumberType_Int32));
        // SetRoundTime extends RoundLength by the attack time already elapsed;
        // that field is not the length of this counterattack. Its private end
        // deadline is authoritative for the actual defense duration.
        holdControlSeconds=nativeEnd-now;
        // A mismatched game binary must never make us write an unverified
        // private field or manufacture a completion deadline. Comparisons also
        // reject NaN. Keep the finish guard closed until this stage is reset.
        if(!(holdControlSeconds>0.0&&holdControlSeconds<=3600.0)){holdClockFault=true;holdControlPresent=false;LogError("HOLD_NATIVE invalid native deadline; clock write and automatic completion blocked");return;}
        LogMessage("HOLD_CONTROL_BEGIN point=%d required=%.3f native_remaining=%.3f",stage,holdControlSeconds,nativeEnd-now);
    }
    if(holdClockFault)return;
    bool controlled=!recovering&&!waitingRetry&&!holdFailureLock&&holdPoint==stage&&HoldZonesValid()&&HoldDefendersPresent()&&!holdEnemyPresent;
    float delta=now-holdControlLast;if(delta<0.0)delta=0.0;
    // Attribute the interval to the occupancy measured at its beginning.
    if(holdControlPresent)holdControlElapsed+=delta;
    if(holdControlElapsed>holdControlSeconds)holdControlElapsed=holdControlSeconds;
    holdControlLast=now;bool changed=controlled!=holdControlPresent;holdControlPresent=controlled;
    float remaining=holdControlSeconds-holdControlElapsed;
    StoreToAddress(rules+view_as<Address>(holdEndOffset),view_as<int>(now+remaining),NumberType_Int32);
    // Keep the native HUD on the same clock; its paused display uses LastPauseTime.
    float displayNow=GameRules_GetProp("m_bTimerPaused")?GameRules_GetPropFloat("m_flLastPauseTime"):now;
    GameRules_SetPropFloat("m_flRoundStartTime",displayNow-(GameRules_GetPropFloat("m_flRoundLength")-remaining));
    if(changed||now>=holdClockLogAt){
        holdClockLogAt=now+5.0;char row[384];FormatEx(row,sizeof(row),",\"point\":%d,\"required\":%.3f,\"controlled\":%.3f,\"remaining\":%.3f,\"running\":%d,\"human_inside\":%d,\"friendly_inside\":%d,\"defenders_inside\":%d,\"enemy_inside\":%d",stage,holdControlSeconds,holdControlElapsed,remaining,controlled,holdHumanPresent,holdBuddyPresent,HoldDefendersPresent(),holdEnemyPresent);ReplayRow("defense_control_clock",row);
        LogMessage("HOLD_CONTROL_CLOCK point=%d controlled=%.3f required=%.3f running=%d human=%d buddy=%d enemy=%d",stage,holdControlElapsed,holdControlSeconds,controlled,holdHumanPresent,holdBuddyPresent,holdEnemyPresent);
    }
}
public MRESReturn HoldNativeThink(Address rules){
    if(HoldNativeEnabled()){HoldUpdate();HoldNativeTick(rules);}
    else HoldNativeReset();
    return MRES_Ignored;
}
public MRESReturn HoldNativeFinish(Address rules){
    if(!HoldNativeEnabled())return MRES_Ignored;
    HoldUpdate();HoldNativeTick(rules);
    if(holdClockFault||!holdControlPresent||holdControlElapsed+0.001<holdControlSeconds){
        holdEarlyBlocked++;if(holdEarlyBlocked%100==1)LogMessage("HOLD_NATIVE_EARLY_FINISH_BLOCKED point=%d controlled=%.3f required=%.3f",stage,holdControlElapsed,holdControlSeconds);
        return MRES_Supercede;
    }
    LogMessage("HOLD_CONTROL_COMPLETE point=%d controlled=%.3f required=%.3f",stage,holdControlElapsed,holdControlSeconds);
    ReplayEvent("defense_control_complete",0);return MRES_Ignored;
}
