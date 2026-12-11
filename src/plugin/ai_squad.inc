#include "ai_flank_geometry.inc"
ConVar aiDeathOn,aiFlankOn,aiDeathRadius;
float aiDeathPos[MAXPLAYERS+1][3],aiDeathUntil[MAXPLAYERS+1],aiDeathBearing[MAXPLAYERS+1],aiLaneBlocked[MAXPLAYERS+1];
float aiFlankPoints[MAXPLAYERS+1][AI_FLANK_POINTS][3],aiFlankUntil[MAXPLAYERS+1],aiFlankProgress[MAXPLAYERS+1],aiFlankDistance[MAXPLAYERS+1];
int aiFlankCount[MAXPLAYERS+1],aiFlankStep[MAXPLAYERS+1];bool aiFlankPending[MAXPLAYERS+1];
int aiDeathReports,aiFlankPlans,aiFlankCompleted;
void AiSquadInit(){aiDeathOn=CreateConVar("sm_tactical_ai_death_notice","1");aiFlankOn=CreateConVar("sm_tactical_ai_flank","1");aiDeathRadius=CreateConVar("sm_tactical_ai_death_radius","650","Nearby death-report radius",0,true,300.0,true,1200.0);}
void AiSquadReset(int bot){aiDeathUntil[bot]=0.0;aiLaneBlocked[bot]=0.0;aiFlankCount[bot]=0;aiFlankPending[bot]=false;}
bool AiFlankWalk(int bot,const float from[3],float target[3]){return AiSliceWalk(bot,from,target);}
void AiDeathNotice(int victim,int attacker){
    if(!aiOn.BoolValue||AiTacticalLevel(victim)<4||!aiTce.BoolValue||!aiDeathOn.BoolValue||!AiCombatBot(victim)||!AiOpponent(victim,attacker))return;
    // The sole attacker-position read is at the death event. Immediately reduce
    // it to a direction per nearby recipient; retain no player handle or range.
    float fallen[3],shotAtDeath[3];GetClientAbsOrigin(victim,fallen);GetClientEyePosition(attacker,shotAtDeath);float now=GetGameTime();int assigned;
    for(int bot=1;bot<=MaxClients;bot++)if(bot!=victim&&AiCombatBot(bot)&&GetClientTeam(bot)==GetClientTeam(victim)&&IsPlayerAlive(bot)){
        float feet[3],eyes[3];GetClientAbsOrigin(bot,feet);if(GetVectorDistance(feet,fallen)>aiDeathRadius.FloatValue)continue;GetClientEyePosition(bot,eyes);
        float direction[3];MakeVectorFromPoints(eyes,shotAtDeath,direction);NormalizeVector(direction,direction);float bearing=RadToDeg(ArcTangent2(direction[1],direction[0]));
        aiDeathPos[bot]=fallen;aiDeathUntil[bot]=now+12.0;aiDeathBearing[bot]=bearing;aiLaneBlocked[bot]=0.0;aiDeathReports++;
        // Infer a clearing location from the reported bearing and solid terrain,
        // not the hidden shooter's exact distance. Existing real contact memory
        // remains preferable while it is still fresh and matches the bearing.
        float projected[3],offset[3];offset=direction;ScaleVector(offset,850.0);AddVectors(eyes,offset,projected);
        Handle trace=TR_TraceRayFilterEx(eyes,projected,MASK_SOLID,RayType_EndPoint,AiSoundTrace);if(TR_DidHit(trace)){TR_GetEndPosition(projected,trace);float distance=GetVectorDistance(eyes,projected),padding=distance>48.0?24.0:distance*0.25;for(int a=0;a<3;a++)projected[a]-=direction[a]*padding;}delete trace;
        float knownBearing=RadToDeg(ArcTangent2(aiContactPos[bot][1]-eyes[1],aiContactPos[bot][0]-eyes[0]));
        if(now>=aiContactUntil[bot]||FloatAbs(AiSliceWrap(knownBearing-bearing))>15.0)AiRememberContact(bot,projected,1.5);

        if(aiFlankOn.BoolValue&&assigned<2&&aiThrowState[bot]==0&&aiFlankCount[bot]==0&&!aiFlankPending[bot]&&GetVectorDistance(feet,fallen)>96.0&&!(GetClientButtons(bot)&IN_ATTACK)&&now>=aiCombatUntil[bot]){aiFlankPending[bot]=true;assigned++;}
    }
}
bool AiSquadCommand(int bot,float velocity[3],float angles[3],int buttons){
    float now=GetGameTime();if(!aiTce.BoolValue||!aiDeathOn.BoolValue||now>aiDeathUntil[bot]||!(GetEntityFlags(bot)&FL_ONGROUND)||GetEntityMoveType(bot)!=MOVETYPE_WALK){aiFlankCount[bot]=0;aiFlankPending[bot]=false;return false;}
    if((buttons&(IN_ATTACK|IN_ATTACK2|IN_RELOAD|IN_JUMP))||now<aiCombatUntil[bot]){aiFlankCount[bot]=0;aiFlankPending[bot]=false;return false;}
    float feet[3];GetClientAbsOrigin(bot,feet);
    if(!aiFlankOn.BoolValue){aiFlankPending[bot]=false;aiFlankCount[bot]=0;}
    if(aiFlankPending[bot]){
        aiFlankPending[bot]=false;float side=bot%2==0?288.0:-288.0;aiGeometryPlanning=true;int count=AiFlankPlan(bot,feet,aiDeathBearing[bot],side,480.0,aiDeathPos[bot],aiFlankPoints[bot]);
        if(count==0)count=AiFlankPlan(bot,feet,aiDeathBearing[bot],-side,480.0,aiDeathPos[bot],aiFlankPoints[bot]);
        aiGeometryPlanning=false;
        if(count>0){aiFlankCount[bot]=count;aiFlankStep[bot]=0;aiFlankUntil[bot]=now+10.0;aiFlankProgress[bot]=now;aiFlankDistance[bot]=99999.0;aiFlankPlans++;}
    }
    if(aiFlankCount[bot]>0){
        int step=aiFlankStep[bot];float dx=aiFlankPoints[bot][step][0]-feet[0],dy=aiFlankPoints[bot][step][1]-feet[1],distance=SquareRoot(dx*dx+dy*dy);
        if(distance<12.0){aiFlankStep[bot]++;if(aiFlankStep[bot]>=aiFlankCount[bot]){aiFlankCount[bot]=0;aiFlankCompleted++;return false;}aiFlankDistance[bot]=99999.0;aiFlankProgress[bot]=now;velocity[0]=0.0;velocity[1]=0.0;return true;}
        if(distance+2.0<aiFlankDistance[bot]){aiFlankDistance[bot]=distance;aiFlankProgress[bot]=now;}
        if(now>aiFlankUntil[bot]||now-aiFlankProgress[bot]>1.0){aiFlankCount[bot]=0;return false;}
        float speed=120.0+30.0*AiTacticsTier(AiTacticalLevel(bot));float next[3];next=feet;float stride=speed*GetTickInterval()*2.0;if(stride>distance)stride=distance;next[0]+=dx/distance*stride;next[1]+=dy/distance*stride;
        if(!AiFlankWalk(bot,feet,next)){aiFlankCount[bot]=0;return false;}AiSliceWishLocal(angles[1],dx/distance*speed,dy/distance*speed,velocity[0],velocity[1]);return true;
    }
    // A teammate's death creates a short-lived danger lane. Avoid marching
    // directly into that same body position; try either physically safe side.
    float wx,wy;AiSliceWishWorld(angles[1],velocity[0],velocity[1],wx,wy);float speed=SquareRoot(wx*wx+wy*wy);if(speed<40.0)return false;
    float dx=aiDeathPos[bot][0]-feet[0],dy=aiDeathPos[bot][1]-feet[1];float ahead=(dx*wx+dy*wy)/speed,lateral=FloatAbs(dx*wy-dy*wx)/speed;if(ahead<0.0||ahead>220.0||lateral>100.0)return false;
    float bearing=DegToRad(aiDeathBearing[bot]),side=bot%2==0?1.0:-1.0;
    for(int attempt=0;attempt<2;attempt++){float target[3];target=feet;target[0]+=Sine(bearing)*side*80.0;target[1]-=Cosine(bearing)*side*80.0;if(AiFlankWalk(bot,feet,target)){AiSliceWishLocal(angles[1],Sine(bearing)*side*90.0,-Cosine(bearing)*side*90.0,velocity[0],velocity[1]);return true;}side=-side;}
    if(aiLaneBlocked[bot]==0.0)aiLaneBlocked[bot]=now;if(now-aiLaneBlocked[bot]<1.0){velocity[0]=0.0;velocity[1]=0.0;return true;}return false;
}

