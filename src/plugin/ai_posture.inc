// Apply to bots on both teams and every difficulty, never to human input. Engine stance
// transitions remain responsible for collision and animation (0 stand, 1 duck,
// 2 prone); do not teleport the camera or force the current stance property.
float aiDuckUntil[MAXPLAYERS+1],aiPostureNext[MAXPLAYERS+1];bool aiLowCeiling[MAXPLAYERS+1];
float aiPostureRequestAt[MAXPLAYERS+1],aiPostureHoldUntil[MAXPLAYERS+1],aiPostureStillAt[MAXPLAYERS+1];
int aiPostureRequest[MAXPLAYERS+1],aiPostureApplied[MAXPLAYERS+1];bool aiPostureReady[MAXPLAYERS+1],aiProneAllowed[MAXPLAYERS+1];
int aiPostureChanges;
#include "ai_posture_policy.inc"
#include "ai_posture_native.inc"
int AiStance(int bot,bool desired=false){
    int offset=GetEntSendPropOffs(bot,desired?"m_iDesiredStance":"m_iCurrentStance",true);
    return offset>0?GetEntData(bot,offset,4):-99;
}
bool AiSetDesiredStance(int bot,int stance){
    int offset=GetEntSendPropOffs(bot,"m_iDesiredStance",true),current=GetEntSendPropOffs(bot,"m_iCurrentStance",true),last=GetEntSendPropOffs(bot,"m_iLastStance",true);
    // The network field has only 3 bits, but the server stores a signed 32-bit
    // enum (-1 = no request), with neighbouring enums 4 bytes apart. A byte
    // SetEntProp write would turn -1 into -256 instead of setting stand (0).
    if(offset<=0||current-offset!=4||last-current!=4||stance<0||stance>2)return false;
    SetEntData(bot,offset,stance,4,true);return true;
}
void AiPostureReset(int bot){aiDuckUntil[bot]=0.0;aiPostureNext[bot]=0.0;aiLowCeiling[bot]=false;aiPostureReady[bot]=false;aiProneAllowed[bot]=false;aiPostureStillAt[bot]=0.0;aiPostureHoldUntil[bot]=0.0;AiPostureNativeBind(bot);}
bool AiPostureFarFight(int bot,bool stationary,int current){
    if(GetClientTeam(bot)!=3||!stationary||!AiIntelGun(bot)||AiBomber(bot)||aiThrowState[bot]!=0)return false;
    float feet[3],eyes[3],angles[3],facing[3],nearest=99999.0;bool visible;
    GetClientAbsOrigin(bot,feet);GetClientEyePosition(bot,eyes);GetClientEyeAngles(bot,angles);GetAngleVectors(angles,facing,NULL_VECTOR,NULL_VECTOR);
    for(int other=1;other<=MaxClients;other++)if(AiOpponent(bot,other)&&IsPlayerAlive(other)){
        float pos[3],eye[3],direction[3];GetClientAbsOrigin(other,pos);float range=GetVectorDistance(feet,pos)/52.5;if(range<nearest)nearest=range;
        // Proximity only vetoes prone; it never provides an aim point or intel.
        if(range<(current==2?30.0:40.0))return false;
        if(visible)continue;GetClientEyePosition(other,eye);MakeVectorFromPoints(eyes,eye,direction);NormalizeVector(direction,direction);
        if(GetVectorDotProduct(facing,direction)<0.5||AiVisionBlocked(bot,eyes,eye))continue;
        Handle ray=TR_TraceRayFilterEx(eyes,eye,MASK_SHOT,RayType_EndPoint,AiShotTrace,bot);visible=TR_GetEntityIndex(ray)==other;delete ray;
    }
    return AiPronePolicy(false,stationary,visible,nearest,current==2);
}
int AiPostureGate(int bot,int current,int requested,float now,bool safety){
    if(!aiPostureReady[bot]){aiPostureReady[bot]=true;aiPostureApplied[bot]=current;aiPostureRequest[bot]=current;aiPostureRequestAt[bot]=now;aiPostureHoldUntil[bot]=now;}
    if(requested!=aiPostureRequest[bot]){aiPostureRequest[bot]=requested;aiPostureRequestAt[bot]=now;}
    if(safety){aiPostureApplied[bot]=requested;aiPostureHoldUntil[bot]=now+AiPostureHold(requested);return requested;}
    if(requested!=aiPostureApplied[bot]&&now>=aiPostureHoldUntil[bot]&&now-aiPostureRequestAt[bot]>=AiPostureDelay(aiPostureApplied[bot],requested)){
        aiPostureApplied[bot]=requested;aiPostureHoldUntil[bot]=now+AiPostureHold(requested);ReplayDecision(bot,"posture_transition");
    }
    return aiPostureApplied[bot];
}
bool AiPostureCommand(int bot,int &buttons){
    if(GetEntityMoveType(bot)!=MOVETYPE_WALK)return false;
    int pending=AiStance(bot,true),current=AiStance(bot);if(current<0||current>2||pending< -1||pending>2)return false;
    float now=GetGameTime(),feet[3],motion[3];GetClientAbsOrigin(bot,feet);GetEntPropVector(bot,Prop_Data,"m_vecAbsVelocity",motion);
    if(GetVectorLength(motion)>35.0||aiPostureStillAt[bot]==0.0)aiPostureStillAt[bot]=now;
    if(now>=aiPostureNext[bot]){
        aiPostureNext[bot]=now+0.20;float pos[3],mins[3]={-17.0,-17.0,0.0},maxs[3]={17.0,17.0,75.0};pos=feet;pos[2]+=1.0;
        Handle ceiling=TR_TraceHullFilterEx(pos,pos,mins,maxs,MASK_PLAYERSOLID,AiSoundTrace);aiLowCeiling[bot]=TR_StartSolid(ceiling)||TR_AllSolid(ceiling);delete ceiling;
        aiProneAllowed[bot]=AiPostureFarFight(bot,now-aiPostureStillAt[bot]>=0.60,current);
    }
    bool enhanced=aiOn.BoolValue&&AiTacticalLevel(bot)>=4&&!AiBomber(bot),friendly=GetClientTeam(bot)==2;
    bool cover=aiCoverDuck[bot]&&(aiCoverState[bot]==2||(aiCoverState[bot]==1&&AiCoverRange(feet,aiCoverHome[bot])<48.0));
    if(AiBuddy(bot)&&buddyRegrouping[bot])cover=false;
    if(cover)aiDuckUntil[bot]=now+0.30;
    bool duck=aiLowCeiling[bot]||cover||(now<aiDuckUntil[bot]&&aiCoverState[bot]!=3);
    // Our held request may still occupy the network field on the next tick.
    // Preserve the pending native intent until it is applied; otherwise a
    // 250 ms delay would erase itself every frame and never finish.
    int nativeIntent=pending;
    if(aiPostureReady[bot]&&pending==aiPostureApplied[bot])nativeIntent=aiPostureRequest[bot];
    int requested=enhanced?(duck?1:0):(nativeIntent>=0?nativeIntent:((buttons&IN_DUCK)?1:current));
    bool prone=aiProneAllowed[bot]&&!friendly;
    if(prone&&(nativeIntent==2||current==2)&&!duck)requested=2;
    if(requested==2&&!prone)requested=duck?1:0;
    if(aiLowCeiling[bot]&&requested==0)requested=1;
    // Reject a forbidden prone request immediately (also while stepping off a
    // stair). All allowed transitions still use the engine's normal animation.
    bool safety=(current==2||aiPostureReady[bot]&&aiPostureApplied[bot]==2)&&!prone||aiLowCeiling[bot]&&current==0;
    int desired=AiPostureGate(bot,current,requested,now,safety),before=buttons;
    if(desired==1)buttons|=IN_DUCK;else buttons&=~IN_DUCK;
    bool changed=before!=buttons;
    if((pending!=desired||current!=desired)&&AiSetDesiredStance(bot,desired)){aiPostureChanges++;changed=true;}
    return changed;
}
