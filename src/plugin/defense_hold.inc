// Keep native ownership on Security while a takeover is pending. This avoids
// the irreversible native round-end caused by completing a normal short cap.
// Only uncontested enemy occupancy counts; leaving/contesting pauses the clock.
// A new point/retry resets it. Lock stays armed until controlled round restart.
ConVar enemyHoldSeconds;
int holdObjRef=INVALID_ENT_REFERENCE,holdPoint=-1;
float holdSavedCapture,holdElapsed,holdLastFrame,holdPauseStamp,holdRoundStartAtPause;
bool holdOwnPause,holdFailureLock;
bool holdSavedInsurgentLock,holdOwnCaptureLock;
#include "hold_zone.inc"
#include "hold_native.inc"
#include "hold_status.inc"
float HoldAdvance(float elapsed,float delta,bool enemies,bool defenders){if(!enemies||defenders)return elapsed;if(delta<0.0)delta=0.0;return elapsed+delta;}
void HoldInit(){enemyHoldSeconds=CreateConVar("sm_tactical_enemy_hold_seconds","180","Uncontested enemy control needed to lose a defended point",0,true,180.0,true,600.0);HoldNativeInit();}
void HoldResume(){
    if(!holdOwnPause)return;
    if(GameRules_GetProp("m_bTimerPaused")&&FloatAbs(GameRules_GetPropFloat("m_flLastPauseTime")-holdPauseStamp)<0.1){float start=GameRules_GetPropFloat("m_flRoundStartTime");if(FloatAbs(start-holdRoundStartAtPause)<0.1)GameRules_SetPropFloat("m_flRoundStartTime",start+GetGameTime()-holdPauseStamp);GameRules_SetProp("m_bTimerPaused",0);}
    holdOwnPause=false;
}
void HoldRestore(){
    HoldNativeReset();
    // During server shutdown the rules proxy may already have been destroyed.
    // Unarmed state owns nothing to resume and must not query gamerules at all.
    if(holdPoint<0){HoldZonesClear();holdOwnPause=false;holdFailureLock=false;holdOwnCaptureLock=false;holdObjRef=INVALID_ENT_REFERENCE;holdElapsed=0.0;holdLastFrame=0.0;return;}
    bool rulesAvailable=FindEntityByClassname(-1,"ins_rulesproxy")!=-1;
    bool advanced=rulesAvailable&&GameRules_GetProp("m_iGameState")==4&&!GameRules_GetProp("m_bCounterAttack")&&CurrentStage()!=holdPoint;
    int obj=EntRefToEntIndex(holdObjRef);if(obj>MaxClients&&IsValidEntity(obj)&&holdPoint>=0&&holdPoint<GetEntProp(obj,Prop_Send,"m_iNumControlPoints")){
        if(GetEntPropFloat(obj,Prop_Data,"m_flCaptureTime",holdPoint)>=999999.0)SetEntPropFloat(obj,Prop_Data,"m_flCaptureTime",holdSavedCapture,holdPoint);
        if(!advanced&&holdOwnCaptureLock&&HasEntProp(obj,Prop_Send,"m_bInsurgentsLocked")&&GetEntProp(obj,Prop_Send,"m_bInsurgentsLocked",_,holdPoint))SetEntProp(obj,Prop_Send,"m_bInsurgentsLocked",holdSavedInsurgentLock,_,holdPoint);
    }
    HoldZonesRestore(advanced);if(rulesAvailable)HoldResume();else holdOwnPause=false;HoldZonesClear();holdObjRef=INVALID_ENT_REFERENCE;holdPoint=-1;holdElapsed=0.0;holdLastFrame=0.0;holdFailureLock=false;holdOwnCaptureLock=false;
}
void HoldShield(int obj){
    HoldZonesShield();
    if(HasEntProp(obj,Prop_Send,"m_bInsurgentsLocked"))SetEntProp(obj,Prop_Send,"m_bInsurgentsLocked",1,_,holdPoint);
    SetEntPropFloat(obj,Prop_Data,"m_flCaptureTime",1000000.0,holdPoint);SetEntPropFloat(obj,Prop_Data,"m_flCapPercentages",0.0,holdPoint);
}
void HoldPause(){if(!GameRules_GetProp("m_bTimerPaused")){holdOwnPause=true;holdPauseStamp=GetGameTime();holdRoundStartAtPause=GameRules_GetPropFloat("m_flRoundStartTime");GameRules_SetPropFloat("m_flLastPauseTime",holdPauseStamp);GameRules_SetProp("m_bTimerPaused",1);}}
void HoldLock(){holdFailureLock=true;HoldPause();}
public void OnGameFrame(){
    AiBuddyWarningFrame();
    HoldUpdate();
    if(holdRules!=Address_Null&&HoldNativeEnabled()){
        HoldNativeTick(holdRules);
        if(holdControlPresent&&holdControlElapsed>=holdControlSeconds)SDKCall(holdFinishCall,holdRules);
    }
}
void HoldUpdate(){
    if(holdFailureLock&&(waitingRetry||recovering)&&GameRules_GetProp("m_iGameState")==4){int locked=EntRefToEntIndex(holdObjRef);if(locked>MaxClients&&IsValidEntity(locked))HoldShield(locked);HoldPause();return;}
    bool enabled=stageOn!=null&&stageOn.BoolValue&&active&&!recovering&&!waitingRetry&&stage>=0&&stage<STAGES&&GameRules_GetProp("m_iGameState")==4&&GameRules_GetProp("m_bCounterAttack")!=0;
    if(!enabled){if(holdPoint>=0)HoldRestore();return;}
    int obj=FindEntityByClassname(-1,"ins_objective_resource");if(obj==-1||stage>=GetEntProp(obj,Prop_Send,"m_iNumControlPoints"))return;
    float now=GetGameTime();if(holdPoint!=stage||EntRefToEntIndex(holdObjRef)!=obj){HoldRestore();RestoreCaptureTime(true);holdObjRef=EntIndexToEntRef(obj);holdPoint=stage;HoldZonesBind(stage);holdSavedCapture=GetEntPropFloat(obj,Prop_Data,"m_flCaptureTime",stage);holdOwnCaptureLock=HasEntProp(obj,Prop_Send,"m_bInsurgentsLocked");holdSavedInsurgentLock=holdOwnCaptureLock&&GetEntProp(obj,Prop_Send,"m_bInsurgentsLocked",_,stage)!=0;holdLastFrame=now;LogMessage("DEFENSE_HOLD_ARM point=%d seconds=%.0f shield=zones_and_team_lock",stage,enemyHoldSeconds.FloatValue);}
    // Extending capture time alone was bypassed by native takeover. Disable
    // only the linked capture triggers and lock enemy capture, then count actual
    // brush occupancy ourselves. The native attack/defense spawn I/O is untouched.
    HoldShield(obj);
    int enemies=HoldEnemiesInside();holdEnemyPresent=enemies>0;bool human,buddy;HoldDefendersInside(human,buddy);
    if(human!=holdHumanPresent)LogMessage("HOLD_HUMAN_PRESENCE point=%d inside=%d native_security=%d remaining=%.2f zones=%d",stage,human,GetEntProp(obj,Prop_Send,"m_nSecurityCount",_,stage),enemyHoldSeconds.FloatValue-holdElapsed,holdZoneCount);
    if(buddy!=holdBuddyPresent)LogMessage("HOLD_BUDDY_PRESENCE point=%d inside=%d remaining=%.2f zones=%d",stage,buddy,enemyHoldSeconds.FloatValue-holdElapsed,holdZoneCount);
    holdHumanPresent=human;holdBuddyPresent=buddy;
    // Unknown capture geometry pauses both clocks; never fake human presence.
    if(HoldZonesValid())holdElapsed=HoldAdvance(holdElapsed,now-holdLastFrame,enemies>0,HoldDefendersPresent());holdLastFrame=now;
    // Living Security humans or bots can defend. Empty/contested points pause.
    if(!HoldDefendersPresent()||enemies>0||!HoldZonesValid())HoldPause();
    else HoldResume();
    if(holdElapsed>=enemyHoldSeconds.FloatValue){LogMessage("DEFENSE_HOLD_EXPIRED point=%d elapsed=%.3f",stage,holdElapsed);HoldLock();FailStage(true);}
}
