// Isolated server only: real bot weapons, traces and damage; no combat intel
// injection. Fixtures choose starting positions, then leave squad decisions live.
bool fightQaRunning,fightQaGuard;
int fightQaMode,fightQaLeader,fightQaFront,fightQaRear,fightQaEnemy,fightQaSerial;
int fightQaShots[3],fightQaHits[3],fightQaDamage[3],fightQaMovingShots,fightQaFriendlyHits;
int fightQaSamples,fightQaVisible,fightQaDuckBlocked,fightQaRearWatch,fightQaBadThrows;
int fightQaUtilitySamples;float fightQaLeaderFarthest;
int fightQaBlindSamples,fightQaCrowded;
float fightQaStarted,fightQaSampleAt,fightQaStart[3],fightQaEnd[3],fightQaFacing[3];
float fightQaFirstShot[3],fightQaFirstHit[3];
int fightQaUtility,fightQaGun;
void AiQaFightResupply(){
    if(fightQaRunning||buddyQaUntil>GetGameTime()||FindConVar("hostport").IntValue!=27046)return;
    for(int client=1;client<=MaxClients;client++)if(IsClientInGame(client)&&IsPlayerAlive(client)){
        bool throwable;
        for(int slot=0;slot<GetEntPropArraySize(client,Prop_Send,"m_hMyWeapons");slot++){
            int item=GetEntPropEnt(client,Prop_Send,"m_hMyWeapons",slot);if(item<=MaxClients||!IsValidEntity(item))continue;
            if(AiThrowable(item)){int ammo=GetEntProp(item,Prop_Send,"m_iPrimaryAmmoType");if(ammo>=0&&ammo<GetEntPropArraySize(client,Prop_Send,"m_iAmmo")){SetEntProp(client,Prop_Send,"m_iAmmo",3,4,ammo);throwable=true;}}
            else if(item==AiBestGun(client)&&HasEntProp(item,Prop_Send,"m_iClip1"))SetEntProp(item,Prop_Send,"m_iClip1",30);
        }
        if(!throwable){int item=GivePlayerItem(client,GetClientTeam(client)==2?"weapon_m84":"weapon_f1");if(item>MaxClients){EquipPlayerWeapon(client,item);int ammo=GetEntProp(item,Prop_Send,"m_iPrimaryAmmoType");if(ammo>=0&&ammo<GetEntPropArraySize(client,Prop_Send,"m_iAmmo"))SetEntProp(client,Prop_Send,"m_iAmmo",3,4,ammo);}}
        if(Human(client)){int gun=AiBestGun(client);if(gun>MaxClients)SetEntPropEnt(client,Prop_Send,"m_hActiveWeapon",gun);}
    }
    PrintToServer("AI_QA isolated inventory replenished");
}
int AiQaFightRole(int client){if(client==fightQaFront)return 0;if(client==fightQaRear)return 1;if(client==fightQaEnemy)return 2;return -1;}
bool AiQaFightRay(const float start[3],const float end[3]){Handle ray=TR_TraceRayFilterEx(start,end,MASK_SHOT,RayType_EndPoint,AiSoundTrace);bool clear=!TR_DidHit(ray)||TR_GetFraction(ray)>0.98;delete ray;return clear;}
bool AiQaFightFloor(int actor,float point[3]){
    float top[3],bottom[3],safe[3];top=point;bottom=point;top[2]+=100.0;bottom[2]-=200.0;
    Handle ray=TR_TraceRayFilterEx(top,bottom,MASK_PLAYERSOLID,RayType_EndPoint,AiSoundTrace);bool found=TR_DidHit(ray)&&!TR_StartSolid(ray);
    if(found)TR_GetEndPosition(point,ray);delete ray;if(!found)return false;point[2]+=1.0;
    if(!SafePosition(point,actor,safe))return false;point=safe;return true;
}
bool AiQaFightInput(int client,int &buttons,float velocity[3],float angles[3],int &weapon){
    if(!fightQaRunning)return false;
    if(client==fightQaLeader){
        buttons=0;velocity[0]=0.0;velocity[1]=0.0;angles=fightQaFacing;
        int held=GetEntPropEnt(client,Prop_Send,"m_hActiveWeapon"),desired=fightQaMode==2?fightQaUtility:fightQaGun;
        if(desired>MaxClients&&IsValidEntity(desired)&&held!=desired)weapon=desired;
        if(fightQaMode==1){float pos[3];GetClientAbsOrigin(client,pos);float now=GetGameTime()-fightQaStarted,target[3];target=now<10.0?fightQaEnd:fightQaStart;float dx=target[0]-pos[0],dy=target[1]-pos[1],length=SquareRoot(dx*dx+dy*dy);if(length>12.0){AiSliceWishLocal(angles[1],dx/length*140.0,dy/length*140.0,velocity[0],velocity[1]);AiMotionButtons(buttons,velocity);}}
        TeleportEntity(client,NULL_VECTOR,angles,NULL_VECTOR);
        return false; // Continue human observations and the actual route recorder.
    }
    if(client==fightQaFront||client==fightQaRear||client==fightQaEnemy)return false;
    if(AiCombatBot(client)){buttons=0;velocity[0]=0.0;velocity[1]=0.0;return true;}return false;
}
void AiQaFightShot(int client){
    if(!fightQaRunning||!AiIntelGun(client))return;int role=AiQaFightRole(client);if(role<0)return;
    fightQaShots[role]++;if(fightQaFirstShot[role]==0.0)fightQaFirstShot[role]=GetGameTime()-fightQaStarted;
    float eyes[3],face[3],direction[3],end[3];GetClientEyePosition(client,eyes);GetClientEyeAngles(client,face);GetAngleVectors(face,direction,NULL_VECTOR,NULL_VECTOR);ScaleVector(direction,4096.0);AddVectors(eyes,direction,end);Handle ray=TR_TraceRayFilterEx(eyes,end,MASK_SHOT,RayType_EndPoint,AiShotTrace,client);int hit=TR_GetEntityIndex(ray);delete ray;
    LogMessage("AI_QA_FIGHT_SHOT role=%d bot=%d ray_entity=%d opponent=%d pitch=%.1f yaw=%.1f intel=%d",role,client,hit,AiOpponent(client,hit),face[0],face[1],aiIntelSubject[client]);
    if(role<2){float speed[3];GetEntPropVector(client,Prop_Data,"m_vecAbsVelocity",speed);if(GetVectorLength(speed)>35.0)fightQaMovingShots++;}
}
public void AiQaFightDamage(int victim,int attacker,int inflictor,float damage,int type){
    if(!fightQaRunning||damage<=0.0||!(type&DMG_BULLET))return;
    int role=AiQaFightRole(attacker),target=AiQaFightRole(victim);
    if(role>=0&&victim>0&&victim<=MaxClients&&IsClientInGame(victim)){
        if(GetClientTeam(attacker)==GetClientTeam(victim))fightQaFriendlyHits++;
        else{fightQaHits[role]++;fightQaDamage[role]+=RoundToNearest(damage);if(fightQaFirstHit[role]==0.0)fightQaFirstHit[role]=GetGameTime()-fightQaStarted;}
    }
    if(target>=0||victim==fightQaLeader)RequestFrame(AiQaFightRefill,GetClientUserId(victim));
}
public void AiQaFightRefill(any userid){int client=GetClientOfUserId(userid);if(fightQaRunning&&client>0&&IsPlayerAlive(client))SetEntityHealth(client,10000);}
public Action AiQaFightSample(Handle timer,any serial){
    if(!fightQaRunning||serial!=fightQaSerial)return Plugin_Stop;
    float now=GetGameTime();if(now-fightQaStarted>=22.0){AiQaFightEnd();return Plugin_Stop;}
    if(!IsPlayerAlive(fightQaLeader)||!IsPlayerAlive(fightQaFront)||!IsPlayerAlive(fightQaRear)||!IsPlayerAlive(fightQaEnemy)){LogMessage("AI_QA_FIGHT_INVALID actor died");AiQaFightEnd();return Plugin_Stop;}
    fightQaSamples++;
    float enemy[3],player[3];GetClientEyePosition(fightQaEnemy,enemy);GetClientAbsOrigin(fightQaLeader,player);
    float walked=GetVectorDistance(player,fightQaStart);if(walked>fightQaLeaderFarthest)fightQaLeaderFarthest=walked;
    if(AiBuddyMode(fightQaFront)==2)fightQaUtilitySamples++;
    for(int role=0;role<2;role++){
        int bot=role==0?fightQaFront:fightQaRear;float feet[3],eye[3],duck[3],face[3],direction[3],aim[3];GetClientAbsOrigin(bot,feet);GetClientEyePosition(bot,eye);duck=feet;duck[2]+=54.0;
        bool geometry=AiQaFightRay(eye,enemy),blind=AiVisionBlocked(bot,eye,enemy),visible=geometry&&!blind,crouchClear=AiQaFightRay(duck,enemy);if(visible)fightQaVisible++;if(blind)fightQaBlindSamples++;if(visible&&!crouchClear)fightQaDuckBlocked++;
        if(now-fightQaStarted>1.0&&GetVectorDistance(feet,player)<60.0)fightQaCrowded++;
        GetClientEyeAngles(bot,face);if(role==1&&FloatAbs(AiYawDelta(face[1],fightQaFacing[1]))>120.0)fightQaRearWatch++;
        if(fightQaMode==2&&aiThrowState[bot]>0)fightQaBadThrows++;
        MakeVectorFromPoints(eye,enemy,direction);GetVectorAngles(direction,aim);
        if(now>=fightQaSampleAt){char row[900];FormatEx(row,sizeof(row),",\"mode\":%d,\"role\":%d,\"userid\":%d,\"x\":%.1f,\"y\":%.1f,\"z\":%.1f,\"player_distance\":%.1f,\"visible\":%d,\"duck_clear\":%d,\"yaw_error\":%.1f,\"cover\":%d,\"regroup\":%d,\"throw_state\":%d",fightQaMode,role,GetClientUserId(bot),feet[0],feet[1],feet[2],GetVectorDistance(feet,player),visible,crouchClear,AiYawDelta(aim[1],face[1]),aiCoverState[bot],buddyRegrouping[bot],aiThrowState[bot]);ReplayRow("qa_squad_frame",row);}
    }
    if(now>=fightQaSampleAt)fightQaSampleAt=now+0.5;return Plugin_Continue;
}
void AiQaFightEnd(){
    if(!fightQaRunning)return;fightQaRunning=false;testGuard=fightQaGuard;int failed;
    AiQaCheck(fightQaSamples>=180,"combat fixture remained alive and sampled for the full run",failed);
    AiQaCheck(fightQaShots[0]+fightQaShots[1]>0&&fightQaHits[0]+fightQaHits[1]>0,"friendly cover used real gunfire and hit an opponent",failed);
    AiQaCheck(fightQaFriendlyHits==0,"friendly cover did not damage the simulated player or teammate",failed);
    if(fightQaMode==1)AiQaCheck(fightQaMovingShots>0&&fightQaLeaderFarthest>150.0,"moving leader and squad physically moved with real covering shots",failed);
    if(fightQaMode==2)AiQaCheck(fightQaBadThrows==0&&fightQaUtilitySamples>fightQaSamples*0.90,"utility was actually held and retained gun-cover priority",failed);
    if(fightQaMode==3)AiQaCheck(fightQaShots[1]>0&&fightQaHits[1]>0,"rear guard engaged and hit a real rear threat",failed);
    LogMessage("AI_QA_FIGHT_CONTEXT mode=%d utility_samples=%d leader_moved=%.1f blind_samples=%d crowd_samples=%d",fightQaMode,fightQaUtilitySamples,fightQaLeaderFarthest,fightQaBlindSamples,fightQaCrowded);
    char row[1100];FormatEx(row,sizeof(row),",\"mode\":%d,\"failed\":%d,\"samples\":%d,\"front_shots\":%d,\"front_hits\":%d,\"front_damage\":%d,\"rear_shots\":%d,\"rear_hits\":%d,\"rear_damage\":%d,\"enemy_shots\":%d,\"enemy_hits\":%d,\"moving_shots\":%d,\"friendly_hits\":%d,\"rear_watch\":%d,\"visible_samples\":%d,\"sill_blocks_duck\":%d,\"utility_throw_frames\":%d,\"front_first_shot\":%.3f,\"front_first_hit\":%.3f,\"rear_first_shot\":%.3f,\"rear_first_hit\":%.3f",fightQaMode,failed,fightQaSamples,fightQaShots[0],fightQaHits[0],fightQaDamage[0],fightQaShots[1],fightQaHits[1],fightQaDamage[1],fightQaShots[2],fightQaHits[2],fightQaMovingShots,fightQaFriendlyHits,fightQaRearWatch,fightQaVisible,fightQaDuckBlocked,fightQaBadThrows,fightQaFirstShot[0],fightQaFirstHit[0],fightQaFirstShot[1],fightQaFirstHit[1]);ReplayRow("qa_squad_result",row);LogMessage("AI_QA_FIGHT_RESULT %s",row);PrintToServer("AI_QA_FIGHT_RESULT %s",row);
}
void AiQaFightStart(int mode,int level){
    if(mode<0||mode>4||level<4||level>10||FindConVar("hostport").IntValue!=27046||GameRules_GetProp("m_iGameState")!=4||buddyQaUntil>GetGameTime()||fightQaRunning)return;
    int leader,front,rear,enemy;for(int i=1;i<=MaxClients;i++)if(IsClientInGame(i)&&IsPlayerAlive(i)){if(Human(i))leader=i;else if(AiBuddy(i)){if(front==0)front=i;else rear=i;}else if(AiEnemy(i)&&AiBenchmarkRifle(i)&&enemy==0)enemy=i;}
    if(leader==0||front==0||rear==0||enemy==0){PrintToServer("AI_QA_FIGHT requires isolated leader, two friends and a rifle enemy");return;}
    // Remove carry-over effects from previous isolated fixtures. Grenades and
    // vision effects generated during this fight remain completely live.
    int smoke=-1;while((smoke=FindEntityByClassname(smoke,"env_particlesmokegrenade"))!=-1)AcceptEntityInput(smoke,"Kill");AiPerceptionMapReset();
    for(int i=1;i<=MaxClients;i++)if(IsClientInGame(i)&&HasEntProp(i,Prop_Send,"m_flFlashDuration"))SetEntPropFloat(i,Prop_Send,"m_flFlashDuration",0.0);
    float origin[3],target[3],player[3],back[3],sideEnd[3],zero[3];bool found;float heading;
    for(int source=0;source<=MaxClients&&!found;source++){
        if(source==0){GetClientAbsOrigin(front,origin);char map[64];GetCurrentMap(map,sizeof(map));if(StrEqual(map,"contact_coop")){origin[0]=1586.0;origin[1]=945.0;origin[2]=12.0;}if(StrEqual(map,"ministry_coop")){origin[0]=3256.0;origin[1]=-604.0;origin[2]=4.0;}}
        else{if(!IsClientInGame(source)||!IsPlayerAlive(source))continue;GetClientAbsOrigin(source,origin);}
        if(!AiQaFightFloor(front,origin))continue;
        for(int n=0;n<16&&!found;n++){
            float yaw=float(n)*FLOAT_PI/8.0,fx=Cosine(yaw),fy=Sine(yaw);target=origin;target[0]+=fx*650.0;target[1]+=fy*650.0;
            player=origin;player[0]-=fx*170.0+fy*70.0;player[1]-=fy*170.0-fx*70.0;
            back=player;back[0]-=fx*150.0-fy*80.0;back[1]-=fy*150.0+fx*80.0;
            if(!AiQaFightFloor(enemy,target)||!AiQaFightFloor(leader,player)||!AiQaFightFloor(rear,back))continue;
            if(!AiBuddyConnected(front,origin,player)||!AiBuddyConnected(rear,back,player))continue;
            float eye[3],body[3],duck[3];eye=origin;eye[2]+=69.0;duck=origin;duck[2]+=54.0;body=target;body[2]+=60.0;
            if(!AiQaFightRay(eye,body))continue;if(mode==4&&AiQaFightRay(duck,body))continue;
            sideEnd=player;sideEnd[0]-=fy*220.0;sideEnd[1]+=fx*220.0;
            if(mode==1&&!AiBuddyConnected(leader,player,sideEnd))continue;
            if(mode==3){target=back;target[0]-=fx*600.0;target[1]-=fy*600.0;if(!AiQaFightFloor(enemy,target))continue;eye=back;eye[2]+=69.0;body=target;body[2]+=60.0;if(!AiQaFightRay(eye,body))continue;}
            heading=RadToDeg(yaw);found=true;
        }
    }
    if(!found){PrintToServer("AI_QA_FIGHT no valid map geometry for mode %d",mode);return;}
    fightQaLeader=leader;fightQaFront=front;fightQaRear=rear;fightQaEnemy=enemy;fightQaMode=mode;
    fightQaGun=AiBestGun(leader);fightQaUtility=AiFindGrenade(leader,700.0);if(mode==2&&fightQaUtility<=MaxClients){PrintToServer("AI_QA_FIGHT fixture needs a utility item");return;}
    for(int i=1;i<=MaxClients;i++)if(AiCombatBot(i))AiClientReset(i);
    float face[3];face[1]=heading;TeleportEntity(front,origin,face,zero);TeleportEntity(leader,player,face,zero);fightQaFacing=face;
    face[1]=heading+180.0;TeleportEntity(rear,back,face,zero);face[1]=mode==3?heading:heading+180.0;TeleportEntity(enemy,target,face,zero);
    int actors[4];actors[0]=leader;actors[1]=front;actors[2]=rear;actors[3]=enemy;
    for(int i=1;i<=MaxClients;i++)if(IsClientInGame(i)){SDKUnhook(i,SDKHook_OnTakeDamagePost,AiQaFightDamage);SDKHook(i,SDKHook_OnTakeDamagePost,AiQaFightDamage);}
    for(int n=0;n<4;n++){int client=actors[n];SetEntityHealth(client,10000);SDKUnhook(client,SDKHook_OnTakeDamagePost,AiQaFightDamage);SDKHook(client,SDKHook_OnTakeDamagePost,AiQaFightDamage);int gun=AiBestGun(client);if(gun>MaxClients){SetEntPropEnt(client,Prop_Send,"m_hActiveWeapon",gun);if(HasEntProp(gun,Prop_Send,"m_iClip1"))SetEntProp(gun,Prop_Send,"m_iClip1",30);}}
    for(int n=0;n<3;n++){fightQaShots[n]=0;fightQaHits[n]=0;fightQaDamage[n]=0;fightQaFirstShot[n]=0.0;fightQaFirstHit[n]=0.0;}
    fightQaSamples=0;fightQaVisible=0;fightQaDuckBlocked=0;fightQaRearWatch=0;fightQaBadThrows=0;fightQaMovingShots=0;fightQaFriendlyHits=0;fightQaUtilitySamples=0;fightQaLeaderFarthest=0.0;fightQaBlindSamples=0;fightQaCrowded=0;
    fightQaStart=player;fightQaEnd=sideEnd;fightQaStarted=GetGameTime();fightQaSampleAt=0.0;fightQaGuard=testGuard;testGuard=false;fightQaRunning=true;fightQaSerial++;aiTier.IntValue=level;AiApply();
    CreateTimer(0.10,AiQaFightSample,fightQaSerial,TIMER_REPEAT|TIMER_FLAG_NO_MAPCHANGE);
    LogMessage("AI_QA_FIGHT_START mode=%d level=%d leader=%d front=%d rear=%d enemy=%d friend=%.1f %.1f %.1f enemy=%.1f %.1f %.1f",mode,level,leader,front,rear,enemy,origin[0],origin[1],origin[2],target[0],target[1],target[2]);PrintToServer("AI_QA_FIGHT_START mode=%d level=%d",mode,level);
}
