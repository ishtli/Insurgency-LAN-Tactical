#include "ai_cover_geometry.inc"
ConVar aiCoverOn,aiCoverRadius,aiCoverHold;
// 0 native, 1 moving to cover, 2 guarded, 3 brief peek, 4 evasive step.
int aiCoverState[MAXPLAYERS+1];bool aiCoverDuck[MAXPLAYERS+1];
float aiCoverPeekReadyAt[MAXPLAYERS+1];
float aiCoverThreat[MAXPLAYERS+1][3],aiCoverHome[MAXPLAYERS+1][3],aiCoverPeek[MAXPLAYERS+1][3],aiCoverAnchor[MAXPLAYERS+1][3];
float aiCoverUntil[MAXPLAYERS+1],aiCoverPressure[MAXPLAYERS+1],aiCoverHoldUntil[MAXPLAYERS+1],aiCoverNext[MAXPLAYERS+1],aiCoverStateAt[MAXPLAYERS+1],aiCoverProgress[MAXPLAYERS+1],aiCoverDistance[MAXPLAYERS+1];
float aiCoverBadPos[MAXPLAYERS+1][3],aiCoverBadUntil[MAXPLAYERS+1];
int aiCoverPlans,aiCoverEvades,aiCoverArrived,aiCoverPeeks,aiCoverAborts,aiCoverShotAlerts,aiCoverHitAlerts;
void AiCoverInit(){aiCoverOn=CreateConVar("sm_tactical_ai_defensive_cover","1","Enhanced 4-10: cover/evasion before stationary gunfights");aiCoverRadius=CreateConVar("sm_tactical_ai_cover_radius","224","Local cover search radius, Source units",0,true,96.0,true,320.0);aiCoverHold=CreateConVar("sm_tactical_ai_cover_hold","1.2","Minimum guarded pause before a brief peek; suppression extends it",0,true,0.6,true,3.0);}
bool AiCoverEnabled(int bot){return aiOn.BoolValue&&aiTce.BoolValue&&AiTacticalLevel(bot)>=4&&aiCoverOn.BoolValue;}
void AiCoverReset(int bot){aiCoverState[bot]=0;aiCoverUntil[bot]=0.0;aiCoverPressure[bot]=0.0;aiCoverNext[bot]=0.0;aiCoverBadUntil[bot]=0.0;}
void AiCoverReport(int bot,const float threat[3],bool pressure){
    if(!AiCoverEnabled(bot)||AiBomber(bot))return;float now=GetGameTime();
    if(now>=aiCoverUntil[bot]){GetClientAbsOrigin(bot,aiCoverAnchor[bot]);aiCoverNext[bot]=0.0;}
    aiCoverThreat[bot]=threat;aiCoverUntil[bot]=now+AiMemoryDuration(3.0,1.0,aiMemorySeconds.FloatValue);
    if(pressure){aiCoverPressure[bot]=now+0.9;if(aiCoverState[bot]==3){aiCoverState[bot]=1;aiCoverStateAt[bot]=now;aiCoverProgress[bot]=now;aiCoverDistance[bot]=99999.0;}}
}
void AiCoverHit(int bot,int attacker,int type){
    if(AiCombatBot(bot)&&AiOpponent(bot,attacker)&&(type&DMG_BULLET))aiLastDirectHit[bot]=GetGameTime();
    if(!AiCoverEnabled(bot)||!AiCombatBot(bot)||!AiOpponent(bot,attacker)||!(type&DMG_BULLET))return;
    float source[3];GetClientEyePosition(attacker,source);AiCoverReport(bot,source,true);GetClientAbsOrigin(bot,aiCoverBadPos[bot]);aiCoverBadUntil[bot]=GetGameTime()+3.0;aiCoverState[bot]=0;aiCoverNext[bot]=0.0;aiCoverHitAlerts++;
}
void AiCoverShot(int shooter){
    if(!(AiCombatBot(shooter)||Human(shooter))||!IsPlayerAlive(shooter))return;
    float source[3],angles[3],heading[3],end[3];GetClientEyePosition(shooter,source);GetClientEyeAngles(shooter,angles);GetAngleVectors(angles,heading,NULL_VECTOR,NULL_VECTOR);ScaleVector(heading,8192.0);AddVectors(source,heading,end);
    // A central firing-ray estimate, clipped to the map. It is not an exact
    // pellet trajectory or a sound-only claim that every listener is targeted.
    Handle trace=TR_TraceRayFilterEx(source,end,MASK_SHOT,RayType_EndPoint,AiSoundTrace);if(TR_DidHit(trace))TR_GetEndPosition(end,trace);delete trace;
    for(int bot=1;bot<=MaxClients;bot++)if(AiCombatBot(bot)&&AiCoverEnabled(bot)&&AiOpponent(bot,shooter)&&IsPlayerAlive(bot)){float feet[3],body[3],eyes[3];GetClientAbsOrigin(bot,feet);GetClientEyePosition(bot,eyes);body=feet;body[2]+=(eyes[2]-feet[2])*0.6;bool closeImpact=aiCoverState[bot]>0&&GetVectorDistance(end,body)<96.0;if(AiCoverRayNear(source,end,body,72.0)||closeImpact){AiCoverReport(bot,source,true);aiCoverShotAlerts++;}}
}
bool AiCoverReserved(int bot,const float point[3]){
    if(GetGameTime()<aiCoverBadUntil[bot]&&AiCoverRange(point,aiCoverBadPos[bot])<48.0)return true;
    for(int other=1;other<=MaxClients;other++)if(other!=bot&&AiCombatBot(other)&&GetClientTeam(other)==GetClientTeam(bot)&&IsPlayerAlive(other)&&aiCoverState[other]>0&&AiCoverRange(point,aiCoverHome[other])<48.0)return true;return false;
}
bool AiCoverWalk(int bot,const float start[3],float goal[3]){return AiSliceWalk(bot,start,goal);}
bool AiCoverStanceBlocked(int bot,const float feet[3],const float threat[3],bool duck){
    float dx=threat[0]-feet[0],dy=threat[1]-feet[1],length=SquareRoot(dx*dx+dy*dy);if(length<1.0)return false;
    float hull[3];GetClientMaxs(bot,hull);float shoulder=hull[0]*0.7;if(shoulder<8.0)shoulder=8.0;if(shoulder>12.0)shoulder=12.0;
    for(int part=0;part<4;part++){float point[3];point=feet;point[2]+=part==0?(duck?24.0:38.0):(duck?54.0:72.0);float side=part==2?-shoulder:(part==3?shoulder:0.0);point[0]+=-dy/length*side;point[1]+=dx/length*side;
        Handle trace=TR_TraceRayFilterEx(threat,point,MASK_SHOT,RayType_EndPoint,AiSoundTrace);bool blocks=TR_DidHit(trace)&&TR_GetFraction(trace)<0.98;delete trace;if(!blocks)return false;
    }return true;
}
bool AiCoverBlocked(int bot,const float feet[3],const float threat[3],bool &duck){if(AiCoverStanceBlocked(bot,feet,threat,false)){duck=false;return true;}if(AiCoverStanceBlocked(bot,feet,threat,true)){duck=true;return true;}return false;}
void AiCoverStart(int bot,int state){if(aiCoverState[bot]!=state){aiCoverState[bot]=state;ReplayDecision(bot,"cover_transition");}aiCoverStateAt[bot]=GetGameTime();aiCoverPeekReadyAt[bot]=0.0;aiCoverProgress[bot]=GetGameTime();aiCoverDistance[bot]=99999.0;}
void AiCoverEnd(int bot){aiCoverState[bot]=0;aiCoverNext[bot]=GetGameTime()+0.45;}
bool AiCoverMotor(int bot,const float feet[3],const float goal[3],float velocity[3],const float angles[3]){
    float dx=goal[0]-feet[0],dy=goal[1]-feet[1],distance=SquareRoot(dx*dx+dy*dy);if(distance<10.0){velocity[0]=0.0;velocity[1]=0.0;return true;}
    if(distance+2.0<aiCoverDistance[bot]){aiCoverDistance[bot]=distance;aiCoverProgress[bot]=GetGameTime();}
    if(GetGameTime()-aiCoverProgress[bot]>0.7||GetGameTime()-aiCoverStateAt[bot]>3.2){aiCoverAborts++;AiMotionBlocked(bot,goal);AiCoverEnd(bot);velocity[0]=0.0;velocity[1]=0.0;return false;}
    float next[3];next=feet;float step=200.0*GetTickInterval()*2.0;if(step>distance)step=distance;next[0]+=dx/distance*step;next[1]+=dy/distance*step;
    if(!AiCoverWalk(bot,feet,next)){aiCoverAborts++;AiMotionBlocked(bot,goal);AiCoverEnd(bot);velocity[0]=0.0;velocity[1]=0.0;return false;}
    AiSliceWishLocal(angles[1],dx/distance*200.0,dy/distance*200.0,velocity[0],velocity[1]);return false;
}
bool AiCoverChoosePeek(int bot,const float feet[3]){
    // An exposed shoulder is not a firing aperture. Use the remembered
    // threat point and a real standing-eye ray through the map opening.
    if(aiCoverDuck[bot]&&AiCoverPeekLane(feet,aiCoverThreat[bot])){aiCoverPeek[bot]=feet;return true;}
    float dx=aiCoverThreat[bot][0]-feet[0],dy=aiCoverThreat[bot][1]-feet[1],length=SquareRoot(dx*dx+dy*dy);if(length<1.0)return false;
    for(int attempt=0;attempt<2;attempt++){float side=(attempt==0?1.0:-1.0)*(bot%2==0?1.0:-1.0);float point[3];point=feet;point[0]-=dy/length*side*32.0;point[1]+=dx/length*side*32.0;bool duck;
        if(!AiCoverReserved(bot,point)&&AiCoverWalk(bot,feet,point)&&AiCoverPeekLane(point,aiCoverThreat[bot])&&!AiCoverBlocked(bot,point,aiCoverThreat[bot],duck)){aiCoverPeek[bot]=point;return true;}}
    return false;
}
bool AiCoverPeekLane(const float feet[3],const float threat[3]){
    float eye[3];eye=feet;eye[2]+=69.0;
    Handle ray=TR_TraceRayFilterEx(eye,threat,MASK_SHOT,RayType_EndPoint,AiSoundTrace);
    bool clear=!TR_StartSolid(ray)&&(!TR_DidHit(ray)||TR_GetFraction(ray)>0.98);delete ray;return clear;
}
bool AiCoverCommand(int bot,int &buttons,float velocity[3],float angles[3],int &weapon){
    float now=GetGameTime();if(!AiCoverEnabled(bot)||AiBomber(bot)){aiCoverState[bot]=0;return false;}
    if(aiThrowState[bot]==1&&AiThrowMayCancel(bot)){AiCancelThrow(bot,buttons,weapon);return true;}if(aiThrowState[bot]!=0)return false;
    if((GetEntityFlags(bot)&FL_ONGROUND)==0||GetEntityMoveType(bot)!=MOVETYPE_WALK){aiCoverState[bot]=0;return false;}
    float feet[3],eyes[3];GetClientAbsOrigin(bot,feet);GetClientEyePosition(bot,eyes);if(eyes[2]-feet[2]<30.0)return false;
    if(now>=aiCoverUntil[bot]){AiCoverEnd(bot);return false;}
    if(aiCoverState[bot]==0){
        if(now<aiMoveRecoverUntil[bot])return false;
        if(now<aiCoverNext[bot]){velocity[0]=0.0;velocity[1]=0.0;buttons&=~(IN_SPEED|IN_RUN|IN_JUMP);AiIntelAim(bot,velocity,angles,buttons);return true;}
        bool duck=false;aiGeometryPlanning=false;
        if(!AiCoverReserved(bot,feet)&&AiCoverBlocked(bot,feet,aiCoverThreat[bot],duck)){aiCoverHome[bot]=feet;aiCoverDuck[bot]=duck;AiCoverStart(bot,2);aiCoverHoldUntil[bot]=now+aiCoverHold.FloatValue;}
        else if(AiCoverPlan(bot,feet,aiCoverThreat[bot],aiCoverAnchor[bot],aiCoverRadius.FloatValue,aiCoverHome[bot],duck)){aiCoverDuck[bot]=duck;AiCoverStart(bot,1);aiCoverPlans++;LogMessage("AI_COVER_PLAN bot=%d duck=%d goal=%.0f %.0f %.0f",bot,duck,aiCoverHome[bot][0],aiCoverHome[bot][1],aiCoverHome[bot][2]);}
        else if(now<aiCoverPressure[bot]&&AiCoverEvade(bot,feet,aiCoverThreat[bot],aiCoverAnchor[bot],aiCoverHome[bot])){aiCoverDuck[bot]=false;AiCoverStart(bot,4);aiCoverEvades++;}
        else{int nativeFire=buttons&IN_ATTACK;buttons&=~IN_ATTACK;velocity[0]=0.0;velocity[1]=0.0;if(!AiIntelAim(bot,velocity,angles,buttons))buttons|=nativeFire;aiCoverNext[bot]=now+0.3;return true;}
    }
    int state=aiCoverState[bot];
    if(state==1||state==4){buttons&=~(IN_ATTACK2|IN_JUMP);if(GetEntityFlags(bot)&FL_DUCKING)buttons|=IN_DUCK;bool arrived=AiCoverMotor(bot,feet,aiCoverHome[bot],velocity,angles);
        if(state==1&&aiCoverDuck[bot]&&AiCoverRange(feet,aiCoverHome[bot])<48.0)buttons|=IN_DUCK;
        if(arrived){buttons&=~IN_ATTACK;if(state==4){AiCoverEnd(bot);}else{AiCoverStart(bot,2);aiCoverHoldUntil[bot]=now+aiCoverHold.FloatValue;aiCoverArrived++;}}else if(aiCoverState[bot]!=0)AiCoverMovingFire(bot,buttons,velocity,angles);return true;}
    if(state==3){
        // Start the firing window only after the body actually clears its
        // crouch/stand transition. A 0.6 s timer from the request alone ended
        // before the new posture gate could raise eyes above a window sill.
        bool finished=aiCoverPeekReadyAt[bot]>0.0&&now-aiCoverPeekReadyAt[bot]>0.6;
        if(now<aiCoverPressure[bot]||finished||now-aiCoverStateAt[bot]>3.0){AiCoverStart(bot,1);buttons&=~IN_ATTACK;velocity[0]=0.0;velocity[1]=0.0;return true;}
        int nativeFire=buttons&IN_ATTACK;buttons&=~(IN_DUCK|IN_ATTACK);
        if(AiCoverMotor(bot,feet,aiCoverPeek[bot],velocity,angles)){
            velocity[0]=0.0;velocity[1]=0.0;
            bool ready=AiStance(bot)==0&&eyes[2]-feet[2]>=64.0;
            if(ready){if(aiCoverPeekReadyAt[bot]==0.0){aiCoverPeekReadyAt[bot]=now;ReplayDecision(bot,"cover_peek_ready");}if(!AiIntelAim(bot,velocity,angles,buttons))buttons|=nativeFire;}
        }
        return true;
    }
    // Stay behind the actual protected stance. Opening doors or a changed
    // threat angle invalidates it; an actual hit also marks this spot unsafe.
    if(!AiCoverStanceBlocked(bot,feet,aiCoverThreat[bot],aiCoverDuck[bot])){AiCoverStart(bot,0);buttons&=~IN_ATTACK;velocity[0]=0.0;velocity[1]=0.0;return true;}
    velocity[0]=0.0;velocity[1]=0.0;if(aiCoverDuck[bot])buttons|=IN_DUCK;buttons&=~(IN_ATTACK|IN_ATTACK2|IN_JUMP);
    // A protected bot can prepare its throw under suppression; do this before
    // spending the entire safe window on a peek and holstering the grenade again.
    if(AiTeamSupportCommand(bot,buttons,velocity,angles,weapon))return true;
    if(now-aiLastDirectHit[bot]>=0.3&&AiGrenadeCommand(bot,buttons,velocity,angles,weapon))return true;
    if(AiCoverGuardAction(now,aiCoverHoldUntil[bot],aiCoverPressure[bot],aiCoverUntil[bot])==3){if(AiCoverChoosePeek(bot,feet)){AiCoverStart(bot,3);aiCoverPeeks++;}else aiCoverHoldUntil[bot]=now+0.8;}
    AiIntelAim(bot,velocity,angles,buttons);buttons&=~IN_ATTACK;velocity[0]=0.0;velocity[1]=0.0;
    return true;
}
bool AiCoverBenchSuppressed(int bot){return AiCoverEnabled(bot)&&(aiCoverState[bot]==1||aiCoverState[bot]==2||aiCoverState[bot]==4);}
void AiCoverMovingFire(int bot,int &buttons,float velocity[3],float angles[3]){
    float wx,wy;AiSliceWishWorld(angles[1],velocity[0],velocity[1],wx,wy);float still[3];int nativeFire=buttons&IN_ATTACK;buttons&=~IN_ATTACK;if(!AiIntelAim(bot,still,angles,buttons))buttons|=nativeFire;AiSliceWishLocal(angles[1],wx,wy,velocity[0],velocity[1]);
}
bool AiCoverSteadyCommand(int bot,int &buttons,float velocity[3],float angles[3]){
    if(!AiCoverEnabled(bot)||AiBomber(bot)||aiThrowState[bot]!=0||!AiIntelEnabled()||GetGameTime()>=aiIntelUntil[bot]||GetGameTime()-aiIntelReportAt[bot]>0.35)return false;
    float eyes[3];GetClientEyePosition(bot,eyes);if(GetVectorDistance(eyes,aiIntelPos[bot])<787.5)return false;
    buttons&=~(IN_ATTACK|IN_SPEED|IN_RUN|IN_JUMP);AiIntelAim(bot,velocity,angles,buttons);velocity[0]=0.0;velocity[1]=0.0;return true;
}
