// Isolated, headless tests only. No real clients accepted; never in production.
void AiBuddyQaRequests(){
    if(!buddyNativeReady)return;
    for(int bot=1;bot<=MaxClients;bot++)if(AiBuddy(bot)&&!Human(bot)&&IsPlayerAlive(bot)){
        Address nextbot=view_as<Address>(SDKCall(buddyNextBotCall,bot)),loco=view_as<Address>(SDKCall(buddyLocomotionCall,nextbot));
        int count=LoadFromAddress(loco+view_as<Address>(0x4928),NumberType_Int32);Address list=view_as<Address>(LoadFromAddress(loco+view_as<Address>(0x491c),NumberType_Int32));
        PrintToServer("QA_REQUESTS bot=%d count=%d",bot,count);if(count<0||count>128||list==Address_Null)continue;
        for(int i=0;i<count;i++){Address row=list+view_as<Address>(36*i);float pos[3];for(int n=0;n<3;n++)pos[n]=view_as<float>(LoadFromAddress(row+view_as<Address>(4*n),NumberType_Int32));PrintToServer("QA_REQUEST index=%d goal=%.1f %.1f %.1f active=%d done=%d priority=%d type=%d expires=%.2f",i,pos[0],pos[1],pos[2],LoadFromAddress(row+view_as<Address>(12),NumberType_Int8),LoadFromAddress(row+view_as<Address>(13),NumberType_Int8),LoadFromAddress(row+view_as<Address>(28),NumberType_Int32),LoadFromAddress(row+view_as<Address>(24),NumberType_Int32),view_as<float>(LoadFromAddress(row+view_as<Address>(20),NumberType_Int32))-GetGameTime());}
    }
}
float buddyQaUntil,buddyQaStarted,buddyQaSampleAt,buddyQaPoints[192][3],buddyQaInitial[MAXPLAYERS+1][3],buddyQaView[3];
int buddyQaLegs=3;float buddyQaPauseUntil;bool buddyQaReachedFloor[MAXPLAYERS+1];int buddyQaLeftFloor;
float buddyQaRecorded[192][3];int buddyQaRecordedCount;bool buddyQaRecording,buddyQaRecordComplete;
void AiBuddyQaSaveRoute(){
    char path[PLATFORM_MAX_PATH];BuildPath(Path_SM,path,sizeof(path),"data/lan-replays/buddy-qa-contact.route");File file=OpenFile(path,"w");if(file==null)return;
    file.WriteLine("%d",buddyQaRecordedCount);for(int n=0;n<buddyQaRecordedCount;n++)file.WriteLine("%.3f %.3f %.3f",buddyQaRecorded[n][0],buddyQaRecorded[n][1],buddyQaRecorded[n][2]);delete file;
}
bool AiBuddyQaLoadRoute(){
    if(buddyQaRecordComplete)return true;char path[PLATFORM_MAX_PATH],line[128];BuildPath(Path_SM,path,sizeof(path),"data/lan-replays/buddy-qa-contact.route");File file=OpenFile(path,"r");if(file==null)return false;
    if(!file.ReadLine(line,sizeof(line))){delete file;return false;}int count=StringToInt(line);if(count<8||count>192){delete file;return false;}
    for(int n=0;n<count;n++){char parts[3][32];if(!file.ReadLine(line,sizeof(line))||ExplodeString(line," ",parts,sizeof(parts),sizeof(parts[]))!=3){delete file;return false;}for(int axis=0;axis<3;axis++)buddyQaRecorded[n][axis]=StringToFloat(parts[axis]);}
    delete file;buddyQaRecordedCount=count;buddyQaRecordComplete=true;return true;
}
int buddyQaStep,buddyQaSamples,buddyQaMoving,buddyQaFar,buddyQaCrouched,buddyQaProne;bool buddyQaCorner;
int buddyQaUsers[MAXPLAYERS+1];bool buddyQaInterrupted;
bool buddyQaStall;int buddyQaBackoffBase;
int buddyQaThrowBot,buddyQaThrowBase,buddyQaWarnBase;float buddyQaThrowUntil;
float buddyQaHoldLeaderUntil;
bool buddyQaElevated;int buddyQaExpected;char buddyQaScenario[24];
float buddyQaLastPos[MAXPLAYERS+1][3],buddyQaTravel[MAXPLAYERS+1];
bool AiBuddyQaInput(int client,int &buttons,float velocity[3],float angles[3]){
    if(Human(client)&&GetGameTime()<buddyQaHoldLeaderUntil){buttons=0;velocity[0]=0.0;velocity[1]=0.0;return true;}
    if(GetGameTime()<buddyQaThrowUntil&&client!=buddyQaThrowBot){buttons=0;velocity[0]=0.0;velocity[1]=0.0;return true;}
    if(buddyQaUntil<=0.0||GetGameTime()>=buddyQaUntil)return false;
    if(client==buddyQaLeader&&GetClientUserId(client)!=buddyQaUsers[client]){buddyQaInterrupted=true;return false;}
    if(AiEnemy(client)){buttons=0;velocity[0]=0.0;velocity[1]=0.0;return true;}
    if(client!=buddyQaLeader)return false;
    buttons=0;velocity[0]=0.0;velocity[1]=0.0;angles=buddyQaView;
    if(buddyQaStep<buddyQaLegs&&GetGameTime()>=buddyQaPauseUntil){float pos[3];GetClientAbsOrigin(client,pos);float dx=buddyQaPoints[buddyQaStep][0]-pos[0],dy=buddyQaPoints[buddyQaStep][1]-pos[1],distance=SquareRoot(dx*dx+dy*dy);
        if(distance<(buddyQaLegs>8?9.0:28.0)){buddyQaStep++;if(buddyQaLegs>8&&buddyQaStep==buddyQaLegs-4)buddyQaPauseUntil=GetGameTime()+2.0;}
        else{angles[0]=0.0;angles[1]=RadToDeg(ArcTangent2(dy,dx));velocity[0]=buddyQaLegs>8?160.0:180.0;buttons=IN_FORWARD;buddyQaView=angles;}
    }
    // A fake client's native look controller otherwise replaces its view
    // between usercmds. Match the scripted human view, without moving it.
    TeleportEntity(client,NULL_VECTOR,angles,NULL_VECTOR);
    if(GetGameTime()>=buddyQaSampleAt){buddyQaSampleAt=GetGameTime()+0.25;
        for(int bot=1;bot<=MaxClients;bot++)if(AiBuddy(bot)&&bot!=client&&IsPlayerAlive(bot)){
            float distance;AiBuddyOwner(bot,distance);float speed[3];GetEntPropVector(bot,Prop_Data,"m_vecAbsVelocity",speed);buddyQaSamples++;if(GetVectorLength(speed)>30.0)buddyQaMoving++;if(distance>650.0)buddyQaFar++;
            int stance=AiStance(bot);if(stance==1)buddyQaCrouched++;if(stance==2){buddyQaProne++;LogMessage("AI_QA_BUDDY_PRONE actor=%d elapsed=%.3f desired=%d grounded=%d",bot,GetGameTime()-buddyQaStarted,AiStance(bot,true),(GetEntityFlags(bot)&FL_ONGROUND)!=0);}
            float pos[3];GetClientAbsOrigin(bot,pos);float step=GetVectorDistance(pos,buddyQaLastPos[bot]);if(step<150.0)buddyQaTravel[bot]+=step;else buddyQaInterrupted=true;buddyQaLastPos[bot]=pos;
            if(buddyQaElevated&&buddyQaStep==buddyQaLegs){float leader[3];GetClientAbsOrigin(client,leader);bool arrived=GetVectorDistance(pos,leader)<380.0&&AiBuddyNearConnected(bot,client,pos,leader);if(buddyQaReachedFloor[bot]&&!arrived)buddyQaLeftFloor++;buddyQaReachedFloor[bot]=arrived;}
            if(buddyQaRecording&&AiBuddyRank(bot)==1&&(GetEntityFlags(bot)&FL_ONGROUND)!=0&&buddyQaRecordedCount<192){
                if(buddyQaRecordedCount==0||GetVectorDistance(pos,buddyQaRecorded[buddyQaRecordedCount-1])>=12.0){buddyQaRecorded[buddyQaRecordedCount++]=pos;}
                float leader[3];GetClientAbsOrigin(client,leader);if(FloatAbs(pos[2]-leader[2])<24.0&&GetVectorDistance(pos,leader)<155.0){buddyQaRecording=false;buddyQaRecordComplete=true;AiBuddyQaSaveRoute();LogMessage("AI_QA_RECORDED_ROUTE count=%d",buddyQaRecordedCount);}
            }
        }
    }
    return false;
}
public Action AiBuddyQaEnd(Handle timer){
    if(buddyQaUntil==0.0)return Plugin_Stop;buddyQaUntil=0.0;buddyQaRecording=false;int failed,observed;float leaderPos[3];GetClientAbsOrigin(buddyQaLeader,leaderPos);
    AiQaCheck(!buddyQaInterrupted&&buddyQaStep==buddyQaLegs,"same scripted leader physically completed the route",failed);
    for(int bot=1;bot<=MaxClients;bot++)if(AiBuddy(bot)&&bot!=buddyQaLeader&&IsPlayerAlive(bot)){
        observed++;
        float pos[3],distance;GetClientAbsOrigin(bot,pos);AiBuddyOwner(bot,distance);float moved=GetVectorDistance(pos,buddyQaInitial[bot]);
        PrintToServer("AI_QA_BUDDY actor=%d distance=%.1f travelled=%.1f cursor=%d",bot,distance,moved,buddyRouteCursor[bot]);
        LogMessage("AI_QA_BUDDY_ACTOR actor=%d distance=%.1f displacement=%.1f cumulative=%.1f cursor=%d same_actor=%d",bot,distance,moved,buddyQaTravel[bot],buddyRouteCursor[bot],GetClientUserId(bot)==buddyQaUsers[bot]);
        AiQaCheck(GetClientUserId(bot)==buddyQaUsers[bot]&&distance<(buddyQaElevated?380.0:450.0)&&buddyQaTravel[bot]>300.0,"same follower physically travelled and caught the leader",failed);
        if(buddyQaElevated)AiQaCheck(AiBuddyNearConnected(bot,buddyQaLeader,pos,leaderPos),"follower reached a physically connected position near the leader",failed);
    }
    AiQaCheck(observed==buddyQaExpected&&observed>0,"all expected followers stayed alive and in the fixture",failed);
    AiQaCheck(buddyQaProne==0,"follow route never used prone",failed);
    if(buddyQaElevated)AiQaCheck(buddyQaLeftFloor==0,"settled followers did not leave the reachable nearby area",failed);
    if(buddyQaStall)AiQaCheck(buddyBackoffs>buddyQaBackoffBase,"injected physical stall caused bounded backoff",failed);
    PrintToServer("AI_QA_BUDDY_RESULT failed=%d corner=%d samples=%d moving=%d far=%d crouched=%d prone=%d",failed,buddyQaCorner,buddyQaSamples,buddyQaMoving,buddyQaFar,buddyQaCrouched,buddyQaProne);
    LogMessage("AI_QA_BUDDY_RESULT scenario=%s failed=%d corner=%d samples=%d moving=%d far=%d crouched=%d prone=%d left_floor=%d leader_step=%d/%d",buddyQaScenario,failed,buddyQaCorner,buddyQaSamples,buddyQaMoving,buddyQaFar,buddyQaCrouched,buddyQaProne,buddyQaLeftFloor,buddyQaStep,buddyQaLegs);
    return Plugin_Stop;
}
void AiBuddyQaStart(bool stall=false){
    if(FindConVar("hostport").IntValue!=27046)return;
    if(buddyQaUntil>GetGameTime()||GameRules_GetProp("m_iGameState")!=4){PrintToServer("AI_QA_BUDDY requires running round and no overlapping test");return;}
    buddyQaElevated=false;buddyQaExpected=0;buddyQaLegs=3;buddyQaPauseUntil=0.0;buddyQaLeftFloor=0;strcopy(buddyQaScenario,sizeof(buddyQaScenario),stall?"corner_stall":"corner");
    int leader;for(int i=1;i<=MaxClients;i++)if(Human(i)&&IsFakeClient(i)&&IsPlayerAlive(i))leader=i;
    if(leader==0){PrintToServer("AI_QA_BUDDY requires the isolated friendly fixture");return;}
    buddyQaLeader=leader;float start[3],pivot[3],end[3],original[3];GetClientAbsOrigin(leader,original);bool found;
    char map[64];GetCurrentMap(map,sizeof(map));
    if(StrEqual(map,"contact_coop")){original[0]=1586.0;original[1]=945.0;original[2]=12.0;}
    if(StrEqual(map,"ministry_coop")){original[0]=3256.0;original[1]=-604.0;original[2]=4.0;}
    float firstLength=StrEqual(map,"ministry_coop")?420.0:600.0;
    float secondLength=StrEqual(map,"ministry_coop")?350.0:450.0;
    // Prefer a genuine occluded L-shaped route; retain an explicitly labelled
    // open route if this spawn cannot provide one within the bounded search.
    int objectives=FindEntityByClassname(-1,"ins_objective_resource"),pointCount=objectives>0?GetEntProp(objectives,Prop_Send,"m_iNumControlPoints"):0;
    for(int source=0;source<=MaxClients+pointCount*9&&!found;source++){
    if(source>MaxClients){
        int sample=source-MaxClients-1,point=sample/9,offset=sample%9;GetEntPropVector(objectives,Prop_Send,"m_vCPPositions",original,point);
        if(offset>0){float yaw=float(offset-1)*FLOAT_PI/4.0;original[0]+=Cosine(yaw)*180.0;original[1]+=Sine(yaw)*180.0;}
        float top[3],bottom[3];top=original;bottom=original;top[2]+=64.0;bottom[2]-=192.0;
        Handle floor=TR_TraceRayFilterEx(top,bottom,MASK_PLAYERSOLID,RayType_EndPoint,AiSoundTrace);bool ground=TR_DidHit(floor)&&!TR_StartSolid(floor);if(ground)TR_GetEndPosition(original,floor);delete floor;if(!ground)continue;original[2]+=1.0;
    }else if(source>0){if(!AiEnemy(source)||!IsPlayerAlive(source))continue;GetClientAbsOrigin(source,original);}
    for(int pass=0;pass<2&&!found;pass++)for(int n=0;n<16&&!found;n++)for(int side=-1;side<=1&&!found;side+=2){
        start=original;float angle=float(n)*FLOAT_PI/8.0;float fx=Cosine(angle),fy=Sine(angle);pivot=start;pivot[0]+=fx*firstLength;pivot[1]+=fy*firstLength;
        aiGeometryPlanning=true;bool first=AiBuddyPath(leader,start,pivot);aiGeometryPlanning=false;if(!first)continue;
        end=pivot;end[0]-=fy*float(side)*secondLength;end[1]+=fx*float(side)*secondLength;aiGeometryPlanning=true;bool second=AiBuddyPath(leader,pivot,end);aiGeometryPlanning=false;if(!second)continue;
        float direct[3];direct=end;aiGeometryPlanning=true;bool shortcut=AiBuddyPath(leader,start,direct);aiGeometryPlanning=false;if(pass==0&&shortcut)continue;
        buddyQaCorner=!shortcut;buddyQaPoints[0]=start;buddyQaPoints[1]=pivot;buddyQaPoints[2]=end;found=true;
    }
    }
    if(!found){PrintToServer("AI_QA_BUDDY no safe two-leg route at this spawn");return;}
    float zero[3];buddyQaView[0]=0.0;buddyQaView[1]=RadToDeg(ArcTangent2(pivot[1]-start[1],pivot[0]-start[0]));TeleportEntity(leader,start,buddyQaView,zero);
    buddyQaInterrupted=false;
    for(int i=1;i<=MaxClients;i++)if(AiCombatBot(i)){AiClientReset(i);SetEntityHealth(i,10000);if(AiBuddy(i)&&i!=leader){
        buddyQaExpected++;
        float candidate[3],safe[3];bool placed;
        for(int attempt=0;attempt<8&&!placed;attempt++){
            float part=0.12+float((attempt+buddySlot[i]*2)%8)*0.07;candidate=start;candidate[0]+=(pivot[0]-start[0])*part;candidate[1]+=(pivot[1]-start[1])*part;
            aiGeometryPlanning=true;bool supported=AiBuddyPath(i,start,candidate);aiGeometryPlanning=false;candidate[2]+=2.0;
            placed=supported&&SafePosition(candidate,i,safe);
        }
        if(!placed){PrintToServer("AI_QA_BUDDY fixture placement rejected actor=%d",i);return;}TeleportEntity(i,safe,NULL_VECTOR,zero);
    }if(AiBuddy(i)){GetClientAbsOrigin(i,buddyQaInitial[i]);buddyQaUsers[i]=GetClientUserId(i);buddyQaLastPos[i]=buddyQaInitial[i];buddyQaTravel[i]=0.0;}}
    buddyQaStarted=GetGameTime();buddyQaUntil=buddyQaStarted+18.0;buddyQaStep=1;buddyQaSampleAt=0.0;buddyQaSamples=0;buddyQaMoving=0;buddyQaFar=0;buddyQaCrouched=0;buddyQaProne=0;
    buddyQaStall=stall;buddyQaBackoffBase=buddyBackoffs;
    aiTier.IntValue=7;AiApply();PrintToServer("AI_QA_BUDDY_START corner=%d leader=%d first=%.0f %.0f second=%.0f %.0f",buddyQaCorner,leader,pivot[0],pivot[1],end[0],end[1]);CreateTimer(18.0,AiBuddyQaEnd,_,TIMER_FLAG_NO_MAPCHANGE);
}
void AiBuddyQaRegroup(bool elevated,float yaw=180.0){
    if(FindConVar("hostport").IntValue!=27046||buddyQaUntil>GetGameTime()||GameRules_GetProp("m_iGameState")!=4)return;
    char map[64];GetCurrentMap(map,sizeof(map));if(!StrEqual(map,"contact_coop"))return;
    int leader;for(int i=1;i<=MaxClients;i++)if(Human(i)&&IsFakeClient(i)&&IsPlayerAlive(i))leader=i;if(leader==0)return;
    buddyQaLeader=leader;buddyQaElevated=elevated;buddyQaExpected=0;buddyQaInterrupted=false;buddyQaStall=false;buddyQaCorner=false;buddyQaLegs=3;buddyQaPauseUntil=0.0;buddyQaLeftFloor=0;
    strcopy(buddyQaScenario,sizeof(buddyQaScenario),elevated?"stairs":"distant_respawn");
    float target[3],zero[3],face[3];target[0]=elevated?-1158.0:-2174.0;target[1]=elevated?2357.0:3778.0;target[2]=elevated?202.0:2.0;face[1]=yaw;buddyQaView=face;
    TeleportEntity(leader,target,face,zero);AiClientReset(leader);
    for(int i=1;i<=MaxClients;i++)if(AiBuddy(i)&&i!=leader&&IsPlayerAlive(i)){
        AiClientReset(i);float pos[3];pos[0]=-1513.0;pos[1]=2848.0+float(buddyQaExpected)*90.0;pos[2]=2.0;
        TeleportEntity(i,pos,NULL_VECTOR,zero);buddyQaExpected++;
    }
    for(int i=1;i<=MaxClients;i++)if(AiBuddy(i)){GetClientAbsOrigin(i,buddyQaInitial[i]);buddyQaUsers[i]=GetClientUserId(i);buddyQaLastPos[i]=buddyQaInitial[i];buddyQaTravel[i]=0.0;buddyQaReachedFloor[i]=false;}
    buddyQaStarted=GetGameTime();buddyQaUntil=buddyQaStarted+25.0;buddyQaStep=3;buddyQaSampleAt=0.0;buddyQaSamples=0;buddyQaMoving=0;buddyQaFar=0;buddyQaCrouched=0;buddyQaProne=0;
    PrintToServer("AI_QA_BUDDY_REGROUP scenario=%s",buddyQaScenario);CreateTimer(25.0,AiBuddyQaEnd,_,TIMER_FLAG_NO_MAPCHANGE);
}
void AiBuddyQaTraverse(bool reverse=false){
    if(FindConVar("hostport").IntValue!=27046||buddyQaUntil>GetGameTime()||GameRules_GetProp("m_iGameState")!=4)return;
    char map[64];GetCurrentMap(map,sizeof(map));if(!StrEqual(map,"contact_coop"))return;
    int leader;for(int i=1;i<=MaxClients;i++)if(Human(i)&&IsFakeClient(i)&&IsPlayerAlive(i))leader=i;if(leader==0)return;
    if(!AiBuddyQaLoadRoute()||buddyQaRecordedCount<8){PrintToServer("AI_QA_BUDDY requires a completed physical stair trace");return;}buddyQaRecording=false;
    buddyQaLeader=leader;buddyQaLegs=buddyQaRecordedCount;buddyQaPauseUntil=0.0;buddyQaLeftFloor=0;buddyQaElevated=true;buddyQaExpected=0;buddyQaInterrupted=false;buddyQaStall=false;buddyQaCorner=true;
    strcopy(buddyQaScenario,sizeof(buddyQaScenario),reverse?"moving_stairs_down":"moving_stairs_up");for(int n=0;n<buddyQaLegs;n++)buddyQaPoints[n]=buddyQaRecorded[reverse?buddyQaLegs-1-n:n];float zero[3];buddyQaView[0]=0.0;buddyQaView[1]=-90.0;
    TeleportEntity(leader,buddyQaPoints[0],buddyQaView,zero);AiClientReset(leader);
    for(int i=1;i<=MaxClients;i++)if(AiBuddy(i)&&i!=leader&&IsPlayerAlive(i)){
        AiClientReset(i);float safe[3];bool placed;
        float heading=RadToDeg(ArcTangent2(buddyQaPoints[1][1]-buddyQaPoints[0][1],buddyQaPoints[1][0]-buddyQaPoints[0][0]));
        for(int ring=0;ring<3&&!placed;ring++)for(int n=0;n<8&&!placed;n++){
            float yaw=DegToRad(heading+180.0+float(n+buddyQaExpected*2)*45.0),pos[3];pos=buddyQaPoints[0];float radius=130.0+float(ring)*80.0;pos[0]+=Cosine(yaw)*radius;pos[1]+=Sine(yaw)*radius;
            placed=AiBuddyConnected(i,buddyQaPoints[0],pos)&&SafePosition(pos,i,safe);
        }
        if(!placed){PrintToServer("AI_QA_BUDDY moving stair placement rejected");return;}TeleportEntity(i,safe,NULL_VECTOR,zero);buddyQaExpected++;
    }
    for(int i=1;i<=MaxClients;i++)if(AiBuddy(i)){GetClientAbsOrigin(i,buddyQaInitial[i]);buddyQaUsers[i]=GetClientUserId(i);buddyQaLastPos[i]=buddyQaInitial[i];buddyQaTravel[i]=0.0;buddyQaReachedFloor[i]=false;}
    buddyQaStarted=GetGameTime();buddyQaUntil=buddyQaStarted+45.0;buddyQaStep=1;buddyQaSampleAt=0.0;buddyQaSamples=0;buddyQaMoving=0;buddyQaFar=0;buddyQaCrouched=0;buddyQaProne=0;
    PrintToServer("AI_QA_BUDDY_REGROUP scenario=%s points=%d",buddyQaScenario,buddyQaLegs);CreateTimer(45.0,AiBuddyQaEnd,_,TIMER_FLAG_NO_MAPCHANGE);
}
bool AiBuddyQaPost(int bot,int &buttons,float velocity[3]){
    float elapsed=GetGameTime()-buddyQaStarted;
    if(buddyQaUntil<=0.0||!buddyQaStall||!AiBuddy(bot)||bot==buddyQaLeader||elapsed<3.0||elapsed>6.5)return false;
    velocity[0]=0.0;velocity[1]=0.0;buttons&=~(IN_FORWARD|IN_BACK|IN_MOVELEFT|IN_MOVERIGHT|IN_SPEED|IN_RUN);return true;
}
void AiBuddyQaStations(){
    char map[64];GetCurrentMap(map,sizeof(map));if(!StrEqual(map,"contact_coop")||buddyQaUntil>GetGameTime())return;
    int leader,front,rear,failed;for(int i=1;i<=MaxClients;i++)if(IsClientInGame(i)&&IsPlayerAlive(i)){if(Human(i))leader=i;else if(AiBuddy(i)){if(front==0)front=i;else rear=i;}}
    if(leader==0||front==0||rear==0){PrintToServer("AI_QA_STATIONS missing leader or two followers");return;}
    float at[3]={-1507.442,2423.704,81.813},ahead[3]={-1423.194,2413.646,123.937},end[3]={-1158.0,2357.0,202.0},zero[3],goal[3],saved[3];
    TeleportEntity(leader,end,NULL_VECTOR,zero);TeleportEntity(front,ahead,NULL_VECTOR,zero);TeleportEntity(rear,at,NULL_VECTOR,zero);AiClientReset(front);AiClientReset(rear);AiClientReset(leader);
    buddyRegrouping[front]=true;buddyProgressAt[front]=GetGameTime();
    AiQaCheck(AiBuddyStation(rear,leader,at,end,end,goal),"narrow stair follower selects a waiting position",failed);saved=goal;
    end[0]+=20.0;AiQaCheck(AiBuddyStation(rear,leader,at,end,end,goal)&&GetVectorDistance(goal,saved)<0.1,"small leader motion does not move the reserved station",failed);
    buddyStationUntil[rear]=GetGameTime()-0.1;AiQaCheck(!AiBuddyStation(rear,leader,at,end,end,goal)&&!buddyStationActive[rear],"station wait expires instead of deadlocking follow",failed);
    AiBuddyStationReset(rear);buddyRegrouping[front]=false;AiQaCheck(!AiBuddyStation(rear,leader,at,end,end,goal),"settled forward guard cannot cause repeated waiting retreats",failed);
    buddyRouteGoal[rear]=end;AiBuddyNativeStop(rear);AiQaCheck(GetVectorDistance(buddyRouteGoal[rear],end)<0.01,"stopping native movement does not retire an unreached waypoint",failed);
    AiQaCheck(friendlyTarget.IntValue<=2&&FriendlyBots()==2,"runtime cap counts two followers without the simulated human",failed);
    AiBuddyStationReset(rear);LogMessage("AI_QA_STATIONS_RESULT failed=%d",failed);PrintToServer("AI_QA_STATIONS_RESULT failed=%d",failed);
}
void AiBuddyQaContracts(){
    int failed,bot;for(int i=1;i<=MaxClients;i++)if(AiBuddy(i)&&!Human(i)&&IsPlayerAlive(i)){bot=i;break;}
    if(bot==0){PrintToServer("AI_QA_BUDDY no non-leader friend");return;}
    int before=aiTier.IntValue;for(int level=4;level<=10;level++){aiTier.IntValue=level;AiQaCheck(AiLevel(bot)==AiBuddyTier(level),"runtime friendly tier mapping",failed);}aiTier.IntValue=before;
    float ownerDistance;int owner=AiBuddyOwner(bot,ownerDistance);
    if(owner>0){
        int held=GetEntPropEnt(owner,Prop_Send,"m_hActiveWeapon"),utility=AiFindGrenade(owner,700.0);
        if(utility>MaxClients){SetEntPropEnt(owner,Prop_Send,"m_hActiveWeapon",utility);AiQaCheck(!AiBuddyCanThrow(bot),"utility-in-hands player forces gun cover",failed);SetEntPropEnt(owner,Prop_Send,"m_hActiveWeapon",held);}
        buddyMovingUntil[owner]=GetGameTime()+0.3;AiQaCheck(!AiBuddyCanThrow(bot),"moving player forbids a new friendly throw",failed);buddyMovingUntil[owner]=0.0;
        if(buddyNativeReady&&ownerDistance>=135.0&&ownerDistance<=380.0&&AiBuddyRank(bot)<AiBuddyCount(owner)){
            bool local=buddyLocal[bot],regroup=buddyRegrouping[bot];float goal[3],plan=buddyLocalPlanAt[bot];goal=buddyRouteGoal[bot];
            buddyLocal[bot]=true;buddyRegrouping[bot]=false;GetClientAbsOrigin(bot,buddyRouteGoal[bot]);buddyLocalPlanAt[bot]=GetGameTime()+0.35;
            int gun=AiBestGun(owner);if(gun>MaxClients)SetEntPropEnt(owner,Prop_Send,"m_hActiveWeapon",gun);
            AiQaCheck(AiBuddyCanThrow(bot),"resolved nearby cover can throw outside the ideal formation slot",failed);
            SetEntPropEnt(owner,Prop_Send,"m_hActiveWeapon",held);buddyLocal[bot]=local;buddyRegrouping[bot]=regroup;buddyRouteGoal[bot]=goal;buddyLocalPlanAt[bot]=plan;
        }
        int rear;for(int i=1;i<=MaxClients;i++)if(AiBuddy(i)&&!Human(i)&&AiBuddyRank(i)==AiBuddyCount(owner))rear=i;
        float face[3];GetClientEyeAngles(owner,face);if(rear>0)AiQaCheck(FloatAbs(AiYawDelta(AiBuddySector(rear,owner),face[1]))>170.0,"assigned rear guard watches behind player",failed);
        float vel[3],angles[3],wx,wy;GetClientEyeAngles(bot,angles);vel[0]=150.0;AiSliceWishWorld(angles[1],vel[0],vel[1],wx,wy);int fireButtons;
        AiBuddyCoverFire(bot,fireButtons,vel,angles,owner);float afterX,afterY;AiSliceWishWorld(angles[1],vel[0],vel[1],afterX,afterY);
        AiQaCheck(FloatAbs(afterX-wx)<0.1&&FloatAbs(afterY-wy)<0.1,"gun-cover turning preserves the world movement vector",failed);
    }else AiQaCheck(false,"squad contract has leader",failed);
    int grenade=AiFindGrenade(bot,700.0);if(grenade>MaxClients){AiQaCheck(AiBuddyWarningAvailable(grenade),"stock voice available before planning",failed);AiQaCheck(!AiBuddyWarningReady(0.099,true)&&AiBuddyWarningReady(0.10,true)&&!AiBuddyWarningReady(1.0,false),"actual release lead requires a delivered warning",failed);}else AiQaCheck(false,"friend grenade inventory",failed);
    for(int i=0;i<4;i++)AiQaCheck(buddyVoiceReady[i],"stock warning asset resolves in server filesystem",failed);
    int buttons=IN_DUCK;AiCoverReset(bot);int stance=AiStance(bot);AiSetDesiredStance(bot,2);AiPostureCommand(bot,buttons);AiQaCheck(AiStance(bot,true)!=2&&AiStance(bot)==stance,"32-bit prone request rejected without modifying current stance",failed);
    PrintToServer("AI_QA_BUDDY_CONTRACT_RESULT failed=%d",failed);
}
void AiBuddyQaThrow(){
    if(buddyQaUntil>GetGameTime()||GameRules_GetProp("m_iGameState")!=4)return;
    // Stop only the simulated leader before selecting a stationary thrower.
    // Native fake-client drift between fixtures is not a moving human order.
    float zero[3];for(int i=1;i<=MaxClients;i++)if(Human(i)&&IsFakeClient(i)){TeleportEntity(i,NULL_VECTOR,NULL_VECTOR,zero);buddyMovingUntil[i]=0.0;int gun=AiBestGun(i);if(gun>MaxClients)SetEntPropEnt(i,Prop_Send,"m_hActiveWeapon",gun);}
    buddyQaThrowBot=0;buddyQaThrowUntil=GetGameTime()+1.0;CreateTimer(0.5,AiBuddyQaThrowBegin,_,TIMER_FLAG_NO_MAPCHANGE);
}
void AiBuddyQaThrowHome(){
    char map[64];GetCurrentMap(map,sizeof(map));if(!StrEqual(map,"district_coop")||GameRules_GetProp("m_iGameState")!=4)return;
    int leader,front,rear;for(int i=1;i<=MaxClients;i++)if(IsClientInGame(i)&&IsPlayerAlive(i)){if(Human(i))leader=i;else if(AiBuddy(i)){if(front==0)front=i;else rear=i;}}
    if(leader==0||front==0||rear==0)return;
    float positions[3][3]={{-9316.8,5438.3,6.8},{-9289.6,5298.0,14.8},{-9470.2,5443.9,14.6}},safe[3],zero[3];int actors[3];actors[0]=leader;actors[1]=front;actors[2]=rear;
    for(int n=0;n<3;n++){if(!SafePosition(positions[n],actors[n],safe)){PrintToServer("QA throw home blocked");return;}}
    for(int n=0;n<3;n++){AiClientReset(actors[n]);TeleportEntity(actors[n],positions[n],zero,zero);int gun=AiBestGun(actors[n]);if(gun>MaxClients)SetEntPropEnt(actors[n],Prop_Send,"m_hActiveWeapon",gun);}
    buddyMovingUntil[leader]=0.0;buddyQaHoldLeaderUntil=GetGameTime()+12.0;CreateTimer(1.2,AiBuddyQaThrowHomeReady,_,TIMER_FLAG_NO_MAPCHANGE);
}
public Action AiBuddyQaThrowHomeReady(Handle timer){AiBuddyQaThrow();return Plugin_Stop;}
public Action AiBuddyQaThrowBegin(Handle timer){
    int bot;for(int i=1;i<=MaxClients;i++)if(AiBuddy(i)&&!Human(i)&&IsPlayerAlive(i)&&AiBuddyCanThrow(i)){bot=i;break;}
    if(bot==0){buddyQaThrowUntil=0.0;PrintToServer("AI_QA_BUDDY_THROW no stationary non-rear thrower available");return Plugin_Stop;}
    AiCoverReset(bot);aiAimedUntil[bot]=0.0;float feet[3],target[3],landing[3],aim[3];GetClientAbsOrigin(bot,feet);bool found;
    for(int n=0;n<16&&!found;n++){target=feet;target[0]+=Cosine(float(n)*FLOAT_PI/8.0)*700.0;target[1]+=Sine(float(n)*FLOAT_PI/8.0)*700.0;found=AiSelectThrow(bot,target,landing,aim,450.0,false);}
    if(!found){buddyQaThrowUntil=0.0;PrintToServer("AI_QA_BUDDY_THROW no safe real arc");return Plugin_Stop;}
    int grenade=AiFindGrenade(bot,700.0),gun=AiBestGun(bot);if(grenade<=MaxClients||gun<=MaxClients){buddyQaThrowUntil=0.0;return Plugin_Stop;}
    aiThrowTarget[bot]=landing;aiThrowAim[bot]=aim;aiThrowRef[bot]=EntIndexToEntRef(grenade);aiReturnRef[bot]=EntIndexToEntRef(gun);aiThrowStarted[bot]=GetGameTime();aiThrowPhaseAt[bot]=0.0;aiThrowState[bot]=1;
    buddyQaThrowBot=bot;buddyQaThrowBase=aiThrowsConfirmed;buddyQaWarnBase=buddyWarnings;buddyQaThrowUntil=GetGameTime()+8.0;buddyWarningDelivered[bot]=false;buddyWarningRef[bot]=INVALID_ENT_REFERENCE;
    CreateTimer(8.0,AiBuddyQaThrowEnd,_,TIMER_FLAG_NO_MAPCHANGE);PrintToServer("AI_QA_BUDDY_THROW_START bot=%d native_state=%d",bot,GameRules_GetProp("m_iGameState"));
    CreateTimer(1.8,AiBuddyQaThrowInspect,GetClientUserId(bot),TIMER_FLAG_NO_MAPCHANGE);
    CreateTimer(2.5,AiBuddyQaThrowInspect,GetClientUserId(bot),TIMER_FLAG_NO_MAPCHANGE);
    CreateTimer(2.75,AiBuddyQaThrowInspect,GetClientUserId(bot),TIMER_FLAG_NO_MAPCHANGE);
    return Plugin_Stop;
}
public Action AiBuddyQaThrowInspect(Handle timer,any userid){
    int bot=GetClientOfUserId(userid);if(bot==0)return Plugin_Stop;int item=GetEntPropEnt(bot,Prop_Send,"m_hActiveWeapon");
    LogMessage("AI_QA_THROW_NATIVE_SWITCH blocked=%d",aiThrowSwitchBlocks);
    if(item>MaxClients&&HasEntProp(item,Prop_Send,"m_fThrowTime"))LogMessage("AI_QA_THROW_DEADLINE phase=%d remaining=%.3f",aiThrowState[bot],GetEntPropFloat(item,Prop_Send,"m_fThrowTime")-GetGameTime());
    LogMessage("AI_QA_BUDDY_THROW_DETAIL phase=%d ready_in=%.3f weapon_in=%.3f pin=%d posture=%d/%d native_state=%d can_throw=%d",aiThrowState[bot],GetEntPropFloat(bot,Prop_Data,"m_flNextAttack")-GetGameTime(),item>MaxClients?GetEntPropFloat(item,Prop_Send,"m_flNextPrimaryAttack")-GetGameTime():-1.0,AiGrenadePinned(item),AiStance(bot),AiStance(bot,true),GameRules_GetProp("m_iGameState"),AiBuddyCanThrow(bot));return Plugin_Stop;
}
public Action AiBuddyQaThrowEnd(Handle timer){
    buddyQaThrowUntil=0.0;LogMessage("AI_QA_BUDDY_THROW_RESULT confirmed=%d warnings=%d late=%d",aiThrowsConfirmed-buddyQaThrowBase,buddyWarnings-buddyQaWarnBase,buddyWarningLate);return Plugin_Stop;
}
void AiBuddyQaGeometry(){
    int leader;for(int i=1;i<=MaxClients;i++)if(Human(i)&&IsFakeClient(i)&&IsPlayerAlive(i))leader=i;if(leader==0)return;
    float feet[3],mins[3],maxs[3];GetClientAbsOrigin(leader,feet);GetClientMins(leader,mins);GetClientMaxs(leader,maxs);
    PrintToServer("AI_QA_GEOMETRY feet=%.2f %.2f %.2f mins=%.0f %.0f %.0f maxs=%.0f %.0f %.0f flags=%d stance=%d",feet[0],feet[1],feet[2],mins[0],mins[1],mins[2],maxs[0],maxs[1],maxs[2],GetEntityFlags(leader),AiStance(leader));
    PrintToServer("AI_QA_STANCE current=%d desired=%d last=%d offset_current=%d offset_desired=%d",AiStance(leader),AiStance(leader,true),GetEntProp(leader,Prop_Send,"m_iLastStance"),GetEntSendPropOffs(leader,"m_iCurrentStance"),GetEntSendPropOffs(leader,"m_iDesiredStance"));
    PrintToServer("AI_QA_STANCE actual_offset=%d raw_current=%d",GetEntSendPropOffs(leader,"m_iCurrentStance",true),GetEntData(leader,GetEntSendPropOffs(leader,"m_iCurrentStance",true),4));
    for(int n=0;n<8;n++){float angle=float(n)*FLOAT_PI/4.0;for(int length=16;length<=256;length*=4){float goal[3];goal=feet;goal[0]+=Cosine(angle)*float(length);goal[1]+=Sine(angle)*float(length);aiGeometryPlanning=true;bool ok=AiBuddyPath(leader,feet,goal);aiGeometryPlanning=false;PrintToServer("AI_QA_GEOMETRY yaw=%d length=%d clear=%d floor_delta=%.1f reject=%d",n*45,length,ok,goal[2]-feet[2],aiWalkReject);}}
}
