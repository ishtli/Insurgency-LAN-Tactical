ConVar aiNoSprint,aiFastVision;
char aiRole[MAXPLAYERS+1][64];float aiVisionNext[MAXPLAYERS+1],aiFlashLast[MAXPLAYERS+1],aiBlindUntil[MAXPLAYERS+1];
float aiAimThreatNext[MAXPLAYERS+1],aiAimedUntil[MAXPLAYERS+1];int aiAimThreatReports;

int aiSmokeRef[64];float aiSmokeAt[64],aiSmokeOverflowUntil;
int aiVisionReports,aiSprintBlocked;
void AiPerceptionInit(){
    aiNoSprint=CreateConVar("sm_tactical_ai_no_sprint","1","Normal movement except bomber and friendly catch-up beyond 1200 units");aiFastVision=CreateConVar("sm_tactical_ai_fast_vision","1","Enhanced geometric visibility acquisition before native gun alignment");
    HookEvent("player_pick_squad",AiRolePicked);
    for(int bot=1;bot<=MaxClients;bot++){aiRole[bot][0]=0;aiVisionNext[bot]=0.0;}
    int ent=-1;while((ent=FindEntityByClassname(ent,"env_particlesmokegrenade"))!=-1)AiSmokeRegister(ent);
}
public void AiRolePicked(Event event,const char[] name,bool dont){int bot=GetClientOfUserId(event.GetInt("userid"));if(bot>0&&bot<=MaxClients){event.GetString("class_template",aiRole[bot],sizeof(aiRole[]));AiBuddyQueueSupply(bot);}}
bool AiBomber(int bot){
    ConVar enabled=FindConVar("sm_suicide_enabled"),kind=FindConVar("sm_suicide_bomber");if(enabled==null||!enabled.BoolValue||kind==null)return false;
    char role[64];kind.GetString(role,sizeof(role));return role[0]!=0&&StrContains(aiRole[bot],role,false)!=-1;
}
bool AiNormalMove(int bot,int &buttons,float velocity[3]){
    if(!aiNoSprint.BoolValue||AiTacticalLevel(bot)<4||AiBomber(bot))return false;
    int old=buttons;buttons&=~(IN_SPEED|IN_RUN);float speed=SquareRoot(velocity[0]*velocity[0]+velocity[1]*velocity[1]);bool capped=speed>200.0;
    if(capped){velocity[0]*=200.0/speed;velocity[1]*=200.0/speed;}if(old!=buttons||capped){aiSprintBlocked++;return true;}return false;
}
void AiPerceptionReset(int bot){aiVisionNext[bot]=0.0;aiFlashLast[bot]=0.0;aiBlindUntil[bot]=0.0;aiLastSightAt[bot]=-100.0;aiSightSince[bot]=0.0;aiSightSubject[bot]=0;aiAimThreatNext[bot]=0.0;aiAimedUntil[bot]=0.0;AiMotionReset(bot);}
void AiRecordSight(int bot,int target){float now=GetGameTime();int subject=GetClientUserId(target);if(now-aiLastSightAt[bot]>0.25||aiSightSubject[bot]!=subject)aiSightSince[bot]=now;aiLastSightAt[bot]=now;aiSightSubject[bot]=subject;}
bool AiAimedBy(int bot,int target,float seen[3],float source[3]){
    if(!AiOpponent(bot,target)||!IsPlayerAlive(target)||!AiIntelGun(target))return false;
    float eyes[3],body[3];GetClientEyePosition(bot,eyes);GetClientAbsOrigin(bot,body);body[2]+=(eyes[2]-body[2])*0.86;
        float view[3],facing[3],direction[3];GetClientEyePosition(target,source);MakeVectorFromPoints(source,body,direction);float distance=GetVectorLength(direction);if(distance<1.0||distance>4200.0)return false;
        NormalizeVector(direction,direction);GetClientEyeAngles(target,view);GetAngleVectors(view,facing,NULL_VECTOR,NULL_VECTOR);
        if(GetVectorDotProduct(facing,direction)<Cosine(DegToRad(distance<525.0?12.0:6.0))||AiVisionBlocked(bot,eyes,source)||AiVisionBlocked(target,source,eyes))return false;
        Handle toward=TR_TraceRayFilterEx(source,body,MASK_SHOT,RayType_EndPoint,AiShotTrace,target);bool visible=TR_GetEntityIndex(toward)==bot;delete toward;if(!visible)return false;
        Handle back=TR_TraceRayFilterEx(eyes,source,MASK_SHOT,RayType_EndPoint,AiShotTrace,bot);visible=TR_GetEntityIndex(back)==target;delete back;if(!visible)return false;
        GetClientAbsOrigin(target,seen);seen[2]+=(source[2]-seen[2])*0.86;
        back=TR_TraceRayFilterEx(eyes,seen,MASK_SHOT,RayType_EndPoint,AiShotTrace,bot);visible=TR_GetEntityIndex(back)==target;delete back;if(!visible)seen=source;
        return true;
}
void AiAimThreatProbe(int bot){
    float now=GetGameTime();if(!AiIntelEnabled()||!aiVision.BoolValue||!aiFastVision.BoolValue||now<aiAimThreatNext[bot])return;aiAimThreatNext[bot]=now+0.08;
    for(int target=1;target<=MaxClients;target++){
        float seen[3],source[3];if(!AiAimedBy(bot,target,seen,source))continue;
        bool fresh=now>=aiAimedUntil[bot];aiAimedUntil[bot]=now+0.4;AiRecordSight(bot,target);AiCoverReport(bot,source,true);AiIntelSpot(bot,target,seen);if(fresh){aiAimThreatReports++;ReplayDecision(bot,"aim_threat");}break;
    }
}
void AiPerceptionMapReset(){aiSmokeOverflowUntil=0.0;for(int i=0;i<sizeof(aiSmokeRef);i++)aiSmokeRef[i]=INVALID_ENT_REFERENCE;int ent=-1;while((ent=FindEntityByClassname(ent,"env_particlesmokegrenade"))!=-1)AiSmokeRegister(ent);}
public void AiSmokeSpawned(int entity){AiSmokeRegister(entity);}
void AiSmokeRegister(int entity){
    for(int i=0;i<sizeof(aiSmokeRef);i++){int old=EntRefToEntIndex(aiSmokeRef[i]);if(old==entity)return;if(old<=MaxClients||!IsValidEntity(old)){aiSmokeRef[i]=EntIndexToEntRef(entity);aiSmokeAt[i]=GetGameTime();return;}}aiSmokeOverflowUntil=GetGameTime()+40.0;
}
bool AiSmokeCrosses(const float start[3],const float end[3],const float center[3],float radius){
    float length=0.0,along=0.0;for(int a=0;a<3;a++){float d=end[a]-start[a];length+=d*d;along+=(center[a]-start[a])*d;}float fraction=length>0.0?along/length:0.0;if(fraction<0.0)fraction=0.0;if(fraction>1.0)fraction=1.0;
    float distance=0.0;for(int a=0;a<3;a++){float d=center[a]-(start[a]+(end[a]-start[a])*fraction);distance+=d*d;}return distance<radius*radius;
}
bool AiVisionBlocked(int bot,const float start[3],const float end[3]){
    if(GetGameTime()<aiSmokeOverflowUntil)return true;
    if(HasEntProp(bot,Prop_Send,"m_flFlashDuration")){float duration=GetEntPropFloat(bot,Prop_Send,"m_flFlashDuration");if(duration>aiFlashLast[bot]+0.05){aiBlindUntil[bot]=GetGameTime()+(duration>10.0?10.0:duration);}aiFlashLast[bot]=duration;}
    if(GetGameTime()<aiBlindUntil[bot])return true;
    for(int i=0;i<sizeof(aiSmokeRef);i++){int smoke=EntRefToEntIndex(aiSmokeRef[i]);if(smoke<=MaxClients||!IsValidEntity(smoke)||GetGameTime()-aiSmokeAt[i]>40.0)continue;float pos[3];GetEntPropVector(smoke,Prop_Send,"m_vecOrigin",pos);if(AiSmokeCrosses(start,end,pos,200.0))return true;}
    return false;
}
void AiVisionProbe(int bot,const float facing[3]){
    if(AiTacticalLevel(bot)<4||!aiFastVision.BoolValue||!aiVision.BoolValue||!AiIntelEnabled()||AiBomber(bot)||GetGameTime()<aiVisionNext[bot])return;aiVisionNext[bot]=GetGameTime()+0.05;
    float eyes[3],heading[3];GetClientEyePosition(bot,eyes);GetAngleVectors(facing,heading,NULL_VECTOR,NULL_VECTOR);float cone=Cosine(DegToRad(aiFovLimit.FloatValue*0.5));
    int found=0;float nearest=99999999.0;float seen[3],seenEye[3];
    for(int target=1;target<=MaxClients;target++)if(AiOpponent(bot,target)&&IsPlayerAlive(target)){
        float body[3],eye[3],direction[3];GetClientAbsOrigin(target,body);GetClientEyePosition(target,eye);body[2]+=(eye[2]-body[2])*0.86;MakeVectorFromPoints(eyes,body,direction);float range=GetVectorLength(direction);if(range>=nearest||range<1.0)continue;NormalizeVector(direction,direction);if(GetVectorDotProduct(heading,direction)<cone||AiVisionBlocked(bot,eyes,eye))continue;
        Handle trace=TR_TraceRayFilterEx(eyes,body,MASK_SHOT,RayType_EndPoint,AiShotTrace,bot);bool visible=TR_GetEntityIndex(trace)==target;delete trace;
        if(!visible){trace=TR_TraceRayFilterEx(eyes,eye,MASK_SHOT,RayType_EndPoint,AiShotTrace,bot);visible=TR_GetEntityIndex(trace)==target;delete trace;if(visible)body=eye;}
        if(visible){nearest=range;found=target;seen=body;seenEye=eye;}
    }
    if(found>0){AiRecordSight(bot,found);AiIntelSpot(bot,found,seen);AiCoverReport(bot,seenEye,false);aiVisionReports++;}
}

