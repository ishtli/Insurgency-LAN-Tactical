// Tier-10 advantages are explicit: confirmed exposures can be radioed to the
// whole team. Reports are frozen event snapshots, never hidden target handles.
ConVar aiCloseExact,aiCloseExactMetres,aiTeamExposure,aiTeamNades;
float aiSupportPos[MAXPLAYERS+1][3],aiSupportUntil[MAXPLAYERS+1],aiSupportStarted[MAXPLAYERS+1],aiSupportAfter[MAXPLAYERS+1];
int aiSupportSubject[MAXPLAYERS+1],aiExactReports,aiTeamReports,aiSupportOrders,aiSupportPlans;
void AiTeamInit(){
    aiCloseExact=CreateConVar("sm_tactical_ai_close_exact","1","Enhanced 4-10: precise snapshots only after a footstep is actually heard");
    aiCloseExactMetres=CreateConVar("sm_tactical_ai_close_exact_metres","20","Close exact-hearing distance, approximate map metres",0,true,5.0,true,30.0);
    aiTeamExposure=CreateConVar("sm_tactical_ai_team_exposure","1","Enhanced 4-10: team-wide confirmed exposure reports; communication switch still applies");
    aiTeamNades=CreateConVar("sm_tactical_ai_team_nades","1","Enhanced 4-10: at most two grenade supports when a teammate sees AND actually fires");
}
void AiTeamReset(int bot){aiSupportUntil[bot]=0.0;aiSupportSubject[bot]=0;aiSupportStarted[bot]=0.0;aiSupportAfter[bot]=0.0;}
bool AiTeamWide(){return AiIntelEnabled()&&aiTeamExposure.BoolValue&&aiCommunication.BoolValue;}
int AiShareReport(int observer,int subject,const float position[3]){
    if(!AiIntelEnabled()||AiTacticalLevel(observer)<4||!aiCommunication.BoolValue||GetGameTime()-aiSpotSentAt[observer]<0.15)return 0;
    if(AiBuddy(observer)){int enemy=GetClientOfUserId(subject);if(AiEnemy(enemy))AiBuddyRemember(enemy,position,aiIntelSeconds.FloatValue,2);AiBuddyDeliver();}
    aiSpotSentAt[observer]=GetGameTime();float source[3];GetClientEyePosition(observer,source);float radius=AiIntelRadius(AiTacticsTier(AiTacticalLevel(observer)),aiIntelMetres.FloatValue);bool wide=AiTeamWide();int reports;
    for(int bot=1;bot<=MaxClients;bot++)if(bot!=observer&&!AiBuddy(bot)&&AiCombatBot(bot)&&GetClientTeam(bot)==GetClientTeam(observer)&&IsPlayerAlive(bot)&&AiTacticalLevel(bot)>=4){
        float eyes[3];GetClientEyePosition(bot,eyes);if(wide||GetVectorDistance(eyes,source)<=radius){AiIntelGive(bot,position,subject);reports++;if(wide)aiTeamReports++;}
    }return reports;
}
bool AiExactHearing(float distance){return AiIntelEnabled()&&aiCloseExact.BoolValue&&distance<=aiCloseExactMetres.FloatValue*52.5;}
bool AiTeamAssigned(int bot){return AiIntelEnabled()&&AiTacticalLevel(bot)>=4&&aiTeamNades.BoolValue&&aiCommunication.BoolValue&&GetGameTime()<aiSupportUntil[bot];}
bool AiTeamProtected(int bot,const float threat[3]){float feet[3];GetClientAbsOrigin(bot,feet);bool duck;return AiCoverBlocked(bot,feet,threat,duck);}
void AiTeamFire(int observer){
    if(!AiIntelEnabled()||AiTacticalLevel(observer)<4||!aiTeamNades.BoolValue||!aiCommunication.BoolValue||!AiCombatBot(observer)||!IsPlayerAlive(observer)||AiBomber(observer)||!AiIntelGun(observer)||GetGameTime()>=aiIntelUntil[observer])return;
    // Only this actual weapon_fire event may resolve the reported subject.
    // A real visible target and a roughly aligned firing view are required.
    int target=GetClientOfUserId(aiIntelSubject[observer]);if(!AiOpponent(observer,target)||!IsPlayerAlive(target))return;
    float eyes[3],targetEye[3],body[3],point[3],direction[3],aim[3],view[3];GetClientEyePosition(observer,eyes);GetClientEyePosition(target,targetEye);GetClientAbsOrigin(target,body);body[2]+=(targetEye[2]-body[2])*0.6;
    if(AiVisionBlocked(observer,eyes,targetEye))return;
    bool seen=false;for(int part=0;part<2;part++){point=part==0?body:targetEye;Handle trace=TR_TraceRayFilterEx(eyes,point,MASK_SHOT,RayType_EndPoint,AiShotTrace,observer);seen=TR_GetEntityIndex(trace)==target;delete trace;if(seen)break;}if(!seen)return;
    MakeVectorFromPoints(eyes,point,direction);GetVectorAngles(direction,aim);GetClientEyeAngles(observer,view);if(FloatAbs(AiYawDelta(aim[0],view[0]))>15.0||FloatAbs(AiYawDelta(aim[1],view[1]))>15.0)return;
    int subject=GetClientUserId(target);AiIntelGive(observer,point,subject);AiShareReport(observer,subject,point);
    float now=GetGameTime();int assigned;
    for(int bot=1;bot<=MaxClients;bot++)if(AiCombatBot(bot)&&GetClientTeam(bot)==GetClientTeam(observer)&&IsPlayerAlive(bot)){
        if(AiTeamAssigned(bot)&&aiSupportSubject[bot]==subject){assigned++;if(aiThrowState[bot]==0)aiSupportPos[bot]=point;}
        else if(aiThrowState[bot]>0&&aiThrowState[bot]<4&&GetVectorDistance(aiThrowTarget[bot],point)<220.0)assigned++;
    }
    // Protected support gets first choice. Keep the firing observer covering;
    // do not ask every bot to holster its gun at the same time.
    for(int pass=0;pass<2&&assigned<2;pass++)for(int bot=1;bot<=MaxClients&&assigned<2;bot++){
        if(bot==observer||!AiCombatBot(bot)||GetClientTeam(bot)!=GetClientTeam(observer)||!IsPlayerAlive(bot)||AiBomber(bot)||AiBuddy(bot)&&!AiBuddyCanThrow(bot)||AiTeamAssigned(bot)||aiThrowState[bot]!=0||now<aiThrowAfter[bot]||now<aiSupportAfter[bot])continue;
        float start[3];GetClientEyePosition(bot,start);float distance=GetVectorDistance(start,point);if(distance<260.0||distance>1350.0||AiFindGrenade(bot,distance)==-1)continue;
        bool covered=AiTeamProtected(bot,targetEye);if((pass==0&&!covered)||(pass==1&&covered))continue;
        if(now-aiLastDirectHit[bot]<0.3||(!covered&&now<aiCoverPressure[bot]))continue;
        aiSupportPos[bot]=point;aiSupportSubject[bot]=subject;aiSupportUntil[bot]=now+6.0;aiSupportStarted[bot]=now;aiSupportOrders++;assigned++;
    }
}
bool AiTeamSupportCommand(int bot,int &buttons,float velocity[3],float angles[3],int &weapon){
    if(!AiTeamAssigned(bot)||AiBuddy(bot)&&!AiBuddyCanThrow(bot))return false;float now=GetGameTime();
    if(aiThrowState[bot]>0)return AiGrenadeCommand(bot,buttons,velocity,angles,weapon);
    if(now-aiSupportStarted[bot]>3.0){aiSupportUntil[bot]=0.0;aiSupportAfter[bot]=now+1.5;return false;}
    float eyes[3];GetClientEyePosition(bot,eyes);float distance=GetVectorDistance(eyes,aiSupportPos[bot]);
    if(distance<260.0||now-aiLastDirectHit[bot]<0.3||(!AiTeamProtected(bot,aiSupportPos[bot])&&now<aiCoverPressure[bot]))return false;
    if(AiFindGrenade(bot,distance)==-1){aiSupportUntil[bot]=0.0;return false;}
    AiRememberContact(bot,aiSupportPos[bot],aiSupportUntil[bot]-now);
    if(AiGrenadeCommand(bot,buttons,velocity,angles,weapon)){aiSupportPlans++;return true;}
    return false;
}
