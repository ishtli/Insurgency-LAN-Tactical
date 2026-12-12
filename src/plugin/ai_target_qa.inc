// Isolated QA only. A single real loopback client starts the native round.
// Never force the engine's game-state netprop; it does not initialize a round.
int qaTacticsChoice=-1;
int qaTargetUser,qaShooterUser,qaBeforeHP,qaHits,qaHeadChest,qaShots,qaDamage,qaSerial,qaTraceGroup;
bool qaRunning,qaPending,qaMoving,qaSavedGrenades,qaSavedClear,qaSavedCover,qaSavedCorner,qaSavedNear;
int qaCaptureZones[128],qaCaptureZoneCount;
void AiQaCaptureLock(){
    if(qaCaptureZoneCount>0)return;int zone=-1;
    while((zone=FindEntityByClassname(zone,"trigger_capture_zone"))!=-1)if(!GetEntProp(zone,Prop_Data,"m_bDisabled")&&qaCaptureZoneCount<sizeof(qaCaptureZones)){
        qaCaptureZones[qaCaptureZoneCount++]=EntIndexToEntRef(zone);AcceptEntityInput(zone,"Disable");
    }
}
void AiQaCaptureRestore(){for(int n=0;n<qaCaptureZoneCount;n++){int zone=EntRefToEntIndex(qaCaptureZones[n]);if(zone>MaxClients&&IsValidEntity(zone))AcceptEntityInput(zone,"Enable");}qaCaptureZoneCount=0;}
float qaStarted,qaUntil,qaFirstSight,qaFirstReport,qaFirstShot,qaFirstHit,qaTtk,qaSampleAt,qaDistance;
float qaBotOrigin[3],qaBotAngles[3],qaTargetOrigin[3],qaSide[2],qaMoveSign;
int qaVisibleSamples,qaMovingSamples,qaCoverSamples,qaBadAimSamples;
float qaDebugAt;
float qaGrenadeUntil,qaGrenadeStart;int qaGrenadeThrownBase,qaGrenadeRushBase,qaGrenadeQueueBase;
bool AiQaTargetPost(int client,int &buttons,float velocity[3],int &weapon,const float command[3]){if(!qaRunning||GetClientUserId(client)!=qaShooterUser)return false;AiQaTargetGate(client,buttons,command);AiSetDesiredStance(client,0);velocity[0]=0.0;velocity[1]=0.0;buttons&=~(IN_SPEED|IN_RUN|IN_DUCK|IN_JUMP);AiMotionButtons(buttons,velocity);int gun=AiBestGun(client);if(gun>MaxClients)weapon=GetEntPropEnt(client,Prop_Send,"m_hActiveWeapon")==gun?0:gun;return true;}
void AiQaTargetGate(int bot,int buttons,const float command[3]){
    float now=GetGameTime();if(now<qaDebugAt)return;qaDebugAt=now+(qaShots>0?1.0:0.20);
    int gun=GetEntPropEnt(bot,Prop_Send,"m_hActiveWeapon");if(gun<=MaxClients||!IsValidEntity(gun))return;
    float eyes[3],point[3],dir[3],aim[3],actual[3],punch[3];GetClientEyePosition(bot,eyes);AiIntelPoint(bot,point);GetClientEyeAngles(bot,actual);MakeVectorFromPoints(eyes,point,dir);GetVectorAngles(dir,aim);if(HasEntProp(bot,Prop_Send,"m_aimPunchAngle"))GetEntPropVector(bot,Prop_Send,"m_aimPunchAngle",punch);
    Handle ray=TR_TraceRayFilterEx(eyes,point,MASK_SHOT,RayType_EndPoint,AiShotTrace,bot);int hit=TR_GetEntityIndex(ray);float fraction=TR_GetFraction(ray);delete ray;char name[64];GetEntityClassname(gun,name,sizeof(name));
    LogMessage("QA_TARGET_GATE dt=%.3f attack=%d gun=%s clip=%d reload=%d attack_delay=%.3f player_delay=%.3f intel_age=%.3f sight_age=%.3f yaw_error=%.2f pitch_error=%.2f punch=%.2f/%.2f ray=%d fraction=%.3f stance=%d desired=%d cmd_error=%.2f nativefocus=%.3f recover=%.3f throw=%d",now-qaStarted,(buttons&IN_ATTACK)!=0,name,GetEntProp(gun,Prop_Send,"m_iClip1"),HasEntProp(gun,Prop_Send,"m_iReloadState")?GetEntProp(gun,Prop_Send,"m_iReloadState"):-1,GetEntPropFloat(gun,Prop_Send,"m_flNextPrimaryAttack")-now,GetEntPropFloat(bot,Prop_Data,"m_flNextAttack")-now,now-aiIntelReportAt[bot],now-aiLastSightAt[bot],AiYawDelta(aim[1],actual[1]),AiYawDelta(aim[0],actual[0]),punch[0],punch[1],hit,fraction,AiStance(bot),AiStance(bot,true),AiYawDelta(aim[1],command[1]),aiNativeFocusUntil[bot]-now,aiMoveRecoverUntil[bot]-now,aiThrowState[bot]);
    int target=GetClientOfUserId(qaTargetUser);if(target>0){float targetEyes[3];GetClientEyePosition(target,targetEyes);LogMessage("QA_AIM_POSITION shooter=%.1f %.1f %.1f target=%.1f %.1f %.1f point=%.1f %.1f %.1f seen_for=%.3f bias=%.2f/%.2f/%.2f",eyes[0],eyes[1],eyes[2],targetEyes[0],targetEyes[1],targetEyes[2],point[0],point[1],point[2],now-aiSightSince[bot],aiIntelBias[bot][0],aiIntelBias[bot][1],aiIntelBias[bot][2]);}
}
bool AiQaTargetCommand(int client,int &buttons,float velocity[3],float angles[3],int &weapon){
    if(qaTargetUser!=0&&GetClientOfUserId(qaTargetUser)==0){AiQaTargetStop();qaTargetUser=0;qaGrenadeUntil=0.0;}
    if(qaGrenadeUntil>0.0){if(GetClientUserId(client)==qaTargetUser){AiSetDesiredStance(client,0);velocity[0]=0.0;velocity[1]=0.0;buttons=GetGameTime()-qaGrenadeStart>0.4&&GetGameTime()-qaGrenadeStart<1.4?IN_ATTACK:0;return true;}return false;}
    if(qaPending){buttons=0;velocity[0]=0.0;velocity[1]=0.0;return true;}
    if(!qaRunning){if(qaTargetUser!=0&&GetClientUserId(client)==qaTargetUser){buttons=0;velocity[0]=0.0;velocity[1]=0.0;return true;}if(qaTargetUser!=0&&(AiEnemy(client)||GetClientUserId(client)==qaTargetUser))AiSetDesiredStance(client,0);if(qaTargetUser!=0&&AiEnemy(client)){buttons=0;velocity[0]=0.0;velocity[1]=0.0;return true;}return false;}
    int target=GetClientOfUserId(qaTargetUser),bot=GetClientOfUserId(qaShooterUser);
    if(target==0||bot==0||!IsPlayerAlive(target)||!IsPlayerAlive(bot)||GetGameTime()>=qaUntil){AiQaTargetStop();return false;}
    if(AiEnemy(client)&&client!=bot){buttons=0;velocity[0]=0.0;velocity[1]=0.0;return true;}
    if(client==bot&&GetGameTime()-qaStarted<0.15){float from[3],to[3],dir[3];GetClientEyePosition(bot,from);GetClientEyePosition(target,to);to[2]-=16.0;MakeVectorFromPoints(from,to,dir);GetVectorAngles(dir,angles);angles[0]=AiYawDelta(angles[0],0.0);angles[1]=AiYawDelta(angles[1],0.0);TeleportEntity(bot,NULL_VECTOR,angles,NULL_VECTOR);}
    if(client!=target)return false;
    AiSetDesiredStance(target,0);
    buttons=0;velocity[0]=0.0;velocity[1]=0.0;weapon=0;
    float feet[3],eyes[3],enemy[3],direction[3];GetClientAbsOrigin(target,feet);GetClientEyePosition(target,eyes);GetClientEyePosition(bot,enemy);enemy[2]-=18.0;MakeVectorFromPoints(eyes,enemy,direction);GetVectorAngles(direction,angles);angles[0]=AiYawDelta(angles[0],0.0);angles[1]=AiYawDelta(angles[1]+20.0,0.0);TeleportEntity(target,NULL_VECTOR,angles,NULL_VECTOR);
    if(qaMoving){float along=(feet[0]-qaTargetOrigin[0])*qaSide[0]+(feet[1]-qaTargetOrigin[1])*qaSide[1];if(along>140.0)qaMoveSign=-1.0;else if(along< -140.0)qaMoveSign=1.0;float next[3];next=feet;next[0]+=qaSide[0]*qaMoveSign*24.0;next[1]+=qaSide[1]*qaMoveSign*24.0;if(!AiSliceWalk(target,feet,next))qaMoveSign=-qaMoveSign;AiSliceWishLocal(angles[1],qaSide[0]*qaMoveSign*140.0,qaSide[1]*qaMoveSign*140.0,velocity[0],velocity[1]);AiMotionButtons(buttons,velocity);}
    float now=GetGameTime();if(now>=qaSampleAt){qaSampleAt=now+0.05;AiQaTargetSample(target,bot,now);}return true;
}
void AiQaTargetSample(int target,int bot,float now){
    float eyes[3],body[3],head[3],face[3],heading[3],direction[3],speed[3];GetClientEyePosition(bot,eyes);GetClientAbsOrigin(target,body);GetClientEyePosition(target,head);body[2]+=(head[2]-body[2])*0.6;GetClientEyeAngles(bot,face);GetAngleVectors(face,heading,NULL_VECTOR,NULL_VECTOR);MakeVectorFromPoints(eyes,body,direction);NormalizeVector(direction,direction);
    Handle ray=TR_TraceRayFilterEx(eyes,body,MASK_SHOT,RayType_EndPoint,AiShotTrace,bot);bool clear=TR_GetEntityIndex(ray)==target;delete ray;if(!clear){ray=TR_TraceRayFilterEx(eyes,head,MASK_SHOT,RayType_EndPoint,AiShotTrace,bot);clear=TR_GetEntityIndex(ray)==target;delete ray;}bool seen=clear&&GetVectorDotProduct(heading,direction)>0.5&&!AiVisionBlocked(bot,eyes,head);
    if(seen&&qaFirstSight==0.0)qaFirstSight=now;if(aiIntelSubject[bot]==qaTargetUser&&now<aiIntelUntil[bot]&&qaFirstReport==0.0)qaFirstReport=now;
    // This read-only player view never feeds AI intel.
    GetClientEyePosition(target,eyes);GetClientEyePosition(bot,head);GetClientAbsOrigin(bot,body);body[2]+=(head[2]-body[2])*0.6;
    ray=TR_TraceRayFilterEx(eyes,body,MASK_SHOT,RayType_EndPoint,AiShotTrace,target);clear=TR_GetEntityIndex(ray)==bot;delete ray;if(!clear){ray=TR_TraceRayFilterEx(eyes,head,MASK_SHOT,RayType_EndPoint,AiShotTrace,target);clear=TR_GetEntityIndex(ray)==bot;delete ray;}bool visible=clear&&!AiVisionBlocked(target,eyes,head);
    GetEntPropVector(bot,Prop_Data,"m_vecAbsVelocity",speed);if(visible){qaVisibleSamples++;if(GetVectorLength(speed)>30.0)qaMovingSamples++;if(aiCoverState[bot]>0)qaCoverSamples++;if(seen&&FloatAbs(face[0])>65.0)qaBadAimSamples++;}
}
void AiQaTargetBefore(int victim){if(qaRunning&&GetClientUserId(victim)==qaTargetUser)qaBeforeHP=GetClientHealth(victim);}
public void AiQaTargetDamage(int victim,int attacker,int inflictor,float damage,int type){
    if(GetClientUserId(victim)!=qaTargetUser)return;if(!qaRunning){if(IsPlayerAlive(victim))RequestFrame(AiQaTargetRefill,qaTargetUser);return;}int loss=qaBeforeHP-GetClientHealth(victim);
    if(loss>0&&attacker>0&&attacker<=MaxClients&&IsClientInGame(attacker)&&GetClientUserId(attacker)==qaShooterUser&&(type&DMG_BULLET)){qaHits++;qaDamage+=loss;if(qaFirstHit==0.0)qaFirstHit=GetGameTime();if(qaTraceGroup==1||qaTraceGroup==2)qaHeadChest++;if(qaDamage>=100&&qaTtk==0.0)qaTtk=GetGameTime();}qaTraceGroup=0;
    if(IsPlayerAlive(victim))RequestFrame(AiQaTargetRefill,qaTargetUser);
}
public void AiQaTargetRefill(any userid){int target=GetClientOfUserId(userid);if(userid==qaTargetUser&&target>0&&IsPlayerAlive(target))SetEntityHealth(target,10000);}
public void AiQaTargetTrace(int victim,int attacker,int inflictor,float damage,int type,int ammo,int hitbox,int group){if(qaRunning&&GetClientUserId(victim)==qaTargetUser)qaTraceGroup=group;}
void AiQaTargetShot(int bot){if(qaRunning&&GetClientUserId(bot)==qaShooterUser&&AiIntelGun(bot)){qaShots++;if(qaFirstShot==0.0)qaFirstShot=GetGameTime();}}
void AiQaTargetContact(int bot){if(qaRunning&&GetClientUserId(bot)==qaShooterUser&&qaFirstReport==0.0)qaFirstReport=GetGameTime();}
void AiQaTargetStop(){
    qaPending=false;if(!qaRunning)return;qaRunning=false;aiGrenades.BoolValue=qaSavedGrenades;aiCounterclear.BoolValue=qaSavedClear;aiCoverOn.BoolValue=qaSavedCover;aiCorner.BoolValue=qaSavedCorner;aiNearClear.BoolValue=qaSavedNear;float start=qaStarted;
    char row[1200];FormatEx(row,sizeof(row),",\"tier\":%d,\"moving\":%d,\"metres\":%.2f,\"duration\":%.3f,\"sight\":%.3f,\"report\":%.3f,\"first_shot\":%.3f,\"first_hit\":%.3f,\"ttk100\":%.3f,\"shots\":%d,\"hits\":%d,\"head_chest\":%d,\"damage\":%d,\"visible_samples\":%d,\"moving_samples\":%d,\"cover_samples\":%d,\"bad_pitch_samples\":%d",aiTier.IntValue,qaMoving,qaDistance,GetGameTime()-qaStarted,qaFirstSight>0.0?qaFirstSight-qaStarted:-1.0,qaFirstReport>0.0?qaFirstReport-qaStarted:-1.0,qaFirstShot>0.0?qaFirstShot-start:-1.0,qaFirstHit>0.0?qaFirstHit-start:-1.0,qaTtk>0.0?qaTtk-start:-1.0,qaShots,qaHits,qaHeadChest,qaDamage,qaVisibleSamples,qaMovingSamples,qaCoverSamples,qaBadAimSamples);ReplayRow("qa_target_result",row);LogMessage("QA_TARGET_RESULT %s",row);PrintToServer("QA_TARGET_RESULT %s",row);
    int target=GetClientOfUserId(qaTargetUser);if(target>0&&IsPlayerAlive(target)){float zero[3];TeleportEntity(target,NULL_VECTOR,NULL_VECTOR,zero);}
}
public Action AiQaTargetTimeout(Handle timer,any serial){if(qaRunning&&serial==qaSerial)AiQaTargetStop();return Plugin_Stop;}
bool AiQaLane(int bot,int target,const float feet[3],float rad,bool moving){
    float eyes[3];GetClientAbsOrigin(bot,eyes);eyes[2]+=69.0;
    for(int side=moving?-1:0;side<=(moving?1:0);side++){
        float spot[3];spot=feet;spot[0]-=Sine(rad)*float(side)*140.0;spot[1]+=Cosine(rad)*float(side)*140.0;if(side!=0&&!AiSliceWalk(target,feet,spot))return false;
        for(int part=0;part<2;part++){float body[3];body=spot;body[2]+=part==0?54.0:69.0;Handle ray=TR_TraceRayFilterEx(eyes,body,MASK_SHOT,RayType_EndPoint,AiSoundTrace);bool blocked=TR_DidHit(ray)&&TR_GetFraction(ray)<0.98;delete ray;if(blocked)return false;}
    }return true;
}
bool AiQaTargetStart(int target,int level,float metres,bool moving){
    if(qaGrenadeUntil>0.0)return false;
    AiQaTargetStop();int bot,previous=GetClientOfUserId(qaShooterUser);float zero[3];bool found;float candidate[3],safe[3],eyes[3],body[3];
    for(int pass=0;pass<=MaxClients&&!found;pass++){
    bot=pass==0?previous:pass;if(!AiEnemy(bot)||!IsPlayerAlive(bot)||!AiBenchmarkRifle(bot)||AiBomber(bot))continue;
    if(pass==0)TeleportEntity(bot,qaBotOrigin,qaBotAngles,zero);else{GetClientAbsOrigin(bot,qaBotOrigin);GetClientEyeAngles(bot,qaBotAngles);}GetClientEyePosition(bot,eyes);
    for(int n=0;n<32&&!found;n++){
        float rad=DegToRad(qaBotAngles[1])+float(n)*FLOAT_PI/16.0;candidate=qaBotOrigin;candidate[0]+=Cosine(rad)*metres*52.5;candidate[1]+=Sine(rad)*metres*52.5;
        float top[3],bottom[3];top=candidate;bottom=candidate;top[2]+=128.0;bottom[2]-=256.0;Handle floor=TR_TraceRayFilterEx(top,bottom,MASK_PLAYERSOLID,RayType_EndPoint,FloorFilter,target);bool ground=TR_DidHit(floor);if(ground){TR_GetEndPosition(candidate,floor);candidate[2]+=1.0;}delete floor;if(!ground)continue;
        if(!SafePosition(candidate,target,safe)||FloatAbs(safe[2]-qaBotOrigin[2])>140.0||!AiQaLane(bot,target,safe,rad,moving))continue;TeleportEntity(target,safe,NULL_VECTOR,zero);GetClientEyePosition(target,body);body[2]-=20.0;
        // Human hitbox bones can still be at the old position within this
        // teleport frame. Check world clearance here; measure actual visibility
        // and damage only after normal client/server ticks resume.
        Handle ray=TR_TraceRayFilterEx(eyes,body,MASK_SHOT,RayType_EndPoint,AiShotTrace,bot);found=TR_GetEntityIndex(ray)==target||TR_GetFraction(ray)>0.98;delete ray;if(found){qaTargetOrigin=safe;qaSide[0]=-Sine(rad);qaSide[1]=Cosine(rad);}
    }}
    if(!found)return false;qaShooterUser=GetClientUserId(bot);float direction[3],face[3];MakeVectorFromPoints(eyes,body,direction);GetVectorAngles(direction,face);face[0]=AiYawDelta(face[0],0.0);face[1]=AiYawDelta(face[1],0.0);qaDistance=GetVectorLength(direction)/52.5;
    // Each trial starts a fresh native bot life, not a cached engagement from
    // the previous target. Keep one real rifle/loadout across difficulty grades.
    SDKCall(forceRespawn,bot);
    for(int slot=0;slot<2;slot++){int old=GetPlayerWeaponSlot(bot,slot);if(old>MaxClients){RemovePlayerItem(bot,old);RemoveEntity(old);}}
    int rifle=GivePlayerItem(bot,"weapon_akm");if(rifle>MaxClients)EquipPlayerWeapon(bot,rifle);
    TeleportEntity(bot,qaBotOrigin,face,zero);AiSetDesiredStance(bot,0);
    aiTier.IntValue=level;aiTacticalTier.IntValue=qaTacticsChoice>=4?qaTacticsChoice:(level==3?3:8);AiApply();for(int i=1;i<=MaxClients;i++)if(AiCombatBot(i))AiClientReset(i);
    int gun=GetEntPropEnt(bot,Prop_Send,"m_hActiveWeapon");if(gun>MaxClients&&HasEntProp(gun,Prop_Send,"m_iClip1")){SetEntProp(gun,Prop_Send,"m_iClip1",30);if(HasEntProp(gun,Prop_Send,"m_bInReload"))SetEntProp(gun,Prop_Send,"m_bInReload",0);SetEntPropFloat(gun,Prop_Send,"m_flNextPrimaryAttack",GetGameTime()+0.10);}SetEntPropFloat(bot,Prop_Data,"m_flNextAttack",GetGameTime()+0.10);
    qaMoving=moving;qaMoveSign=1.0;qaSavedGrenades=aiGrenades.BoolValue;qaSavedClear=aiCounterclear.BoolValue;qaSavedCover=aiCoverOn.BoolValue;qaSavedCorner=aiCorner.BoolValue;qaSavedNear=aiNearClear.BoolValue;aiGrenades.BoolValue=false;aiCounterclear.BoolValue=false;aiCoverOn.BoolValue=false;aiCorner.BoolValue=false;aiNearClear.BoolValue=false;
    qaStarted=GetGameTime();qaUntil=qaStarted+10.0;qaFirstSight=0.0;qaFirstReport=0.0;qaFirstShot=0.0;qaFirstHit=0.0;qaTtk=0.0;qaSampleAt=0.0;qaHits=0;qaHeadChest=0;qaShots=0;qaDamage=0;qaVisibleSamples=0;qaMovingSamples=0;qaCoverSamples=0;qaBadAimSamples=0;SetEntityHealth(target,10000);qaPending=true;qaSerial++;CreateTimer(0.25,AiQaTargetSettled,qaSerial,TIMER_FLAG_NO_MAPCHANGE);
    LogMessage("QA_TARGET_START tier=%d moving=%d metres=%.2f bot=%d native_state=%d armor=%d",level,moving,qaDistance,bot,GameRules_GetProp("m_iGameState"),ReplayArmor(target));return true;
}
public Action AiQaTargetSettled(Handle timer,any serial){
    if(!qaPending||serial!=qaSerial)return Plugin_Stop;
    int bot=GetClientOfUserId(qaShooterUser),target=GetClientOfUserId(qaTargetUser);
    if(bot==0||target==0||!IsPlayerAlive(bot)||!IsPlayerAlive(target)){qaPending=false;PrintToServer("QA_TARGET_INVALID spawn failed");return Plugin_Stop;}
    float zero[3],eyes[3],body[3],dir[3],face[3];TeleportEntity(target,qaTargetOrigin,NULL_VECTOR,zero);TeleportEntity(bot,qaBotOrigin,NULL_VECTOR,zero);GetClientEyePosition(bot,eyes);GetClientEyePosition(target,body);body[2]-=16.0;MakeVectorFromPoints(eyes,body,dir);GetVectorAngles(dir,face);TeleportEntity(bot,NULL_VECTOR,face,zero);
    qaStarted=GetGameTime();qaUntil=qaStarted+10.0;qaPending=false;qaRunning=true;qaDebugAt=0.0;CreateTimer(10.1,AiQaTargetTimeout,serial,TIMER_FLAG_NO_MAPCHANGE);
    LogMessage("QA_TARGET_SETTLED bot=%d target=%d from=%.1f/%.1f/%.1f to=%.1f/%.1f/%.1f",bot,target,qaBotOrigin[0],qaBotOrigin[1],qaBotOrigin[2],qaTargetOrigin[0],qaTargetOrigin[1],qaTargetOrigin[2]);return Plugin_Stop;
}
// Search real map objective/spawn anchors for a long, unobstructed firing lane.
// Positions are traced against map floors and player hulls; no synthetic arena.
bool AiQaFindRange(int target,float metres){
    int bot;for(int n=1;n<=MaxClients;n++)if(AiEnemy(n)&&IsPlayerAlive(n)&&AiBenchmarkRifle(n)&&!AiBomber(n)){bot=n;break;}
    if(bot==0)return false;float original[3],zero[3];GetClientAbsOrigin(bot,original);
    for(int entity=MaxClients+1;entity<GetMaxEntities();entity++)if(IsValidEntity(entity)){
        char name[96];GetEntityClassname(entity,name,sizeof(name));
        if(StrContains(name,"spawn")<0&&!StrEqual(name,"point_controlpoint"))continue;
        if(!HasEntProp(entity,Prop_Data,"m_vecAbsOrigin"))continue;
        float anchor[3];GetEntPropVector(entity,Prop_Data,"m_vecAbsOrigin",anchor);
        for(int sample=0;sample<9;sample++){
            float candidate[3],top[3],bottom[3],safe[3];candidate=anchor;
            if(sample>0){float angle=float(sample-1)*FLOAT_PI/4.0;candidate[0]+=Cosine(angle)*400.0;candidate[1]+=Sine(angle)*400.0;}
            top=candidate;bottom=candidate;top[2]+=128.0;bottom[2]-=256.0;
            Handle floor=TR_TraceRayFilterEx(top,bottom,MASK_PLAYERSOLID,RayType_EndPoint,FloorFilter,bot);bool ground=TR_DidHit(floor)&&!TR_StartSolid(floor);if(ground){TR_GetEndPosition(candidate,floor);candidate[2]+=1.0;}delete floor;
            if(!ground||!SafePosition(candidate,bot,safe))continue;
            TeleportEntity(bot,safe,NULL_VECTOR,zero);qaShooterUser=GetClientUserId(bot);qaBotOrigin=safe;GetClientEyeAngles(bot,qaBotAngles);
            if(AiQaTargetStart(target,3,metres,false)){LogMessage("QA_RANGE_FOUND anchor=%s pos=%.1f %.1f %.1f",name,safe[0],safe[1],safe[2]);return true;}
        }
    }
    TeleportEntity(bot,original,NULL_VECTOR,zero);return false;
}
bool AiQaGrenadeStart(int target){
    AiQaTargetStop();float chosen[3],face[3];bool found;
    for(int bot=1;bot<=MaxClients&&!found;bot++)if(AiEnemy(bot)&&IsPlayerAlive(bot)&&AiFindGrenade(bot,700.0)>MaxClients){
        float origin[3],eyes[3];GetClientAbsOrigin(bot,origin);GetClientEyePosition(bot,eyes);
        for(int radius=525;radius<=1050&&!found;radius+=175)for(int n=0;n<24&&!found;n++){
            float candidate[3],top[3],bottom[3],safe[3],body[3],aim[3];candidate=origin;float rad=float(n)*FLOAT_PI/12.0;candidate[0]+=Cosine(rad)*float(radius);candidate[1]+=Sine(rad)*float(radius);top=candidate;bottom=candidate;top[2]+=120.0;bottom[2]-=180.0;
            Handle floor=TR_TraceRayFilterEx(top,bottom,MASK_PLAYERSOLID,RayType_EndPoint,FloorFilter,target);bool ground=TR_DidHit(floor);if(ground){TR_GetEndPosition(candidate,floor);candidate[2]+=1.0;}delete floor;if(!ground||!SafePosition(candidate,target,safe))continue;
            body=safe;body[2]+=54.0;Handle ray=TR_TraceRayFilterEx(eyes,body,MASK_SHOT,RayType_EndPoint,AiSoundTrace);bool blocked=TR_DidHit(ray)&&TR_GetFraction(ray)<0.98;delete ray;
            if(!blocked||!AiThrowLaneFree(bot,body)||!AiPlanThrow(bot,body,aim))continue;chosen=safe;face[0]=0.0;face[1]=RadToDeg(rad);face[2]=0.0;found=true;
        }
    }
    if(!found){PrintToServer("QA_GRENADE no safe occluded target with a valid arc");return false;}
    float zero[3];TeleportEntity(target,chosen,face,zero);SetEntityHealth(target,10000);aiTier.IntValue=10;AiApply();aiGrenades.BoolValue=true;aiCounterclear.BoolValue=true;aiCoverOn.BoolValue=true;aiCorner.BoolValue=true;aiNearClear.BoolValue=true;for(int i=1;i<=MaxClients;i++)if(AiCombatBot(i))AiClientReset(i);
    int gun=GetEntPropEnt(target,Prop_Send,"m_hActiveWeapon");if(gun>MaxClients&&HasEntProp(gun,Prop_Send,"m_iClip1"))SetEntProp(gun,Prop_Send,"m_iClip1",30);
    qaGrenadeStart=GetGameTime();qaGrenadeUntil=qaGrenadeStart+30.0;qaGrenadeThrownBase=aiThrowsConfirmed;qaGrenadeRushBase=aiRushPlans;qaGrenadeQueueBase=aiThrowQueued;CreateTimer(30.0,AiQaGrenadeEnd,_,TIMER_FLAG_NO_MAPCHANGE);LogMessage("QA_GRENADE_START actual human gunshot; no injected target report");return true;
}
public Action AiQaGrenadeEnd(Handle timer){
    bool primed;for(int bot=1;bot<=MaxClients;bot++)if(aiThrowState[bot]==2||aiThrowState[bot]==3||aiThrowState[bot]==5)primed=true;
    if(primed&&GetGameTime()-qaGrenadeStart<36.0){CreateTimer(0.25,AiQaGrenadeEnd,_,TIMER_FLAG_NO_MAPCHANGE);return Plugin_Stop;}
    qaGrenadeUntil=0.0;LogMessage("QA_GRENADE_RESULT confirmed=%d queued=%d rush_plans=%d primed_at_stop=%d",aiThrowsConfirmed-qaGrenadeThrownBase,aiThrowQueued-qaGrenadeQueueBase,aiRushPlans-qaGrenadeRushBase,primed);return Plugin_Stop;
}
public Action AiQaTarget(int args){
    int target,count;for(int i=1;i<=MaxClients;i++)if(IsClientInGame(i)&&!IsFakeClient(i)){target=i;count++;}
    bool botFixture=count==0&&fixtureMode;
    if(botFixture)for(int i=1;i<=MaxClients;i++)if(Human(i)&&IsFakeClient(i)){target=i;count++;}
    char ip[64],approved[64];GetCmdArg(2,approved,sizeof(approved));
    if(count!=1||(!botFixture&&!GetClientIP(target,ip,sizeof(ip),true))||FindConVar("hostport").IntValue!=27046){PrintToServer("AI_TARGET refused: requires one approved client or the isolated bot fixture");return Plugin_Handled;}
    if(botFixture)strcopy(ip,sizeof(ip),"127.0.0.1");
    char mode[32];GetCmdArg(1,mode,sizeof(mode));
    if(StrEqual(mode,"prepare")&&!StrEqual(ip,"127.0.0.1")&&!StrEqual(ip,approved)){PrintToServer("AI_TARGET refused: approve the local test client address explicitly");return Plugin_Handled;}
    if(StrEqual(mode,"prepare")){
        fixtureMode=botFixture;testGuard=false;stageOn.BoolValue=false;disableVictory.IntValue=1;friendlyTarget.IntValue=0;SyncBuddies(true);AiQaCaptureLock();
        if(GetClientTeam(target)!=2)ChangeClientTeam(target,2);FakeClientCommand(target,"joinsquad 0 0");FakeClientCommand(target,"inventory_confirm");SDKCall(forceRespawn,target);
        char current[128];GetClientModel(target,current,sizeof(current));if(StrEqual(current,"models/player.mdl")){for(int actor=1;actor<=MaxClients;actor++)if(AiEnemy(actor)&&IsPlayerAlive(actor)){GetClientModel(actor,current,sizeof(current));if(!StrEqual(current,"models/player.mdl")&&current[0]!=0){SetEntityModel(target,current);PrintToServer("AI_TARGET assigned actual combat hitbox model %s",current);break;}}}
        if(GetPlayerWeaponSlot(target,0)<1){int rifle=GivePlayerItem(target,"weapon_m4a1");if(rifle>MaxClients)EquipPlayerWeapon(target,rifle);}
        if(IsPlayerAlive(target)){qaTargetUser=GetClientUserId(target);SetEntityHealth(target,10000);SetEntProp(target,Prop_Data,"m_iMaxHealth",10000);SetEntProp(target,Prop_Data,"m_takedamage",2);SetClientViewEntity(target,target);SetEntProp(target,Prop_Send,"m_iObserverMode",0);SDKUnhook(target,SDKHook_OnTakeDamagePost,AiQaTargetDamage);SDKHook(target,SDKHook_OnTakeDamagePost,AiQaTargetDamage);SDKUnhook(target,SDKHook_TraceAttackPost,AiQaTargetTrace);SDKHook(target,SDKHook_TraceAttackPost,AiQaTargetTrace);}
    }
    else if(GetClientUserId(target)==qaTargetUser&&StrEqual(mode,"run")){char a[16],b[16],c[16],d[16];GetCmdArg(2,a,sizeof(a));GetCmdArg(3,b,sizeof(b));GetCmdArg(4,c,sizeof(c));GetCmdArg(5,d,sizeof(d));qaTacticsChoice=args>=5?StringToInt(d):-1;int level=StringToInt(a);float metres=StringToFloat(b);if(qaTacticsChoice>10||level<3||level>10||metres<5.0||metres>80.0||GameRules_GetProp("m_iGameState")!=4)PrintToServer("AI_TARGET refused: require tier 3..10, distance 5..80, native active round");else PrintToServer("AI_TARGET started=%d",AiQaTargetStart(target,level,metres,StringToInt(c)!=0));}
    else if(GetClientUserId(target)==qaTargetUser&&StrEqual(mode,"range")){qaTacticsChoice=-1;float metres=StringToFloat(approved);if(metres>=5.0&&metres<=80.0)PrintToServer("QA_RANGE found=%d",AiQaFindRange(target,metres));}
    else if(GetClientUserId(target)==qaTargetUser&&StrEqual(mode,"isolate")){FindConVar("ins_bot_count_checkpoint").IntValue=1;for(int i=1;i<=MaxClients;i++)if(AiEnemy(i)&&GetClientUserId(i)!=qaShooterUser)KickClient(i,"Isolated shooting benchmark");}
    else if(GetClientUserId(target)==qaTargetUser&&StrEqual(mode,"stop"))AiQaTargetStop();
    else if(GetClientUserId(target)==qaTargetUser&&StrEqual(mode,"grenades"))PrintToServer("AI_TARGET grenade_scene=%d",AiQaGrenadeStart(target));
    char model[128];GetClientModel(target,model,sizeof(model));PrintToServer("AI_TARGET userid=%d alive=%d team=%d hp=%d state=%d stance=%d desired=%d model=%s",GetClientUserId(target),IsPlayerAlive(target),GetClientTeam(target),GetClientHealth(target),GameRules_GetProp("m_iGameState"),AiStance(target),AiStance(target,true),model);return Plugin_Handled;
}
