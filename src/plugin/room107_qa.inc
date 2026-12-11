// Test-only room controls, refused by AiQa when a real player is present.
void Room107QaJoin(){
    int actors[5],failed;bool oldFixture=fixtureMode;fixtureMode=true;
    for(int n=0;n<5;n++){actors[n]=CreateFakeClient("Join contract QA");if(actors[n]<=0){PrintToServer("ROOM107_QA no free fixture slot");return;}ChangeClientTeam(actors[n],2);joinQaHuman[actors[n]]=true;joinPending[actors[n]]=false;joinAdmitted[actors[n]]=false;}
    for(int i=1;i<=MaxClients;i++)if(Human(i)){spent[i]=Budget();seenSpawn[i]=true;}
    int budget=Budget();spent[actors[0]]=budget-1;spent[actors[1]]=budget-3;joinPending[actors[2]]=true;seenSpawn[actors[2]]=false;
    AiQaCheck(JoinAssignQuota(actors[2])&&budget-spent[actors[2]]==3,"new join borrows maximum HUMAN remaining",failed);
    Remember(actors[2]);joinPending[actors[2]]=true;spent[actors[1]]=0;
    AiQaCheck(!JoinAssignQuota(actors[2])&&budget-spent[actors[2]]==3&&!joinPending[actors[2]],"rejoin cannot borrow a larger quota",failed);
    for(int n=0;n<4;n++)JoinAuthorized(actors[n]);
    AiQaCheck(SquadHumans()==5&&SquadBuddyAllowance(2,SquadHumans())==0,"four humans displace all AI slots",failed);
    JoinAuthorized(actors[4]);AiQaCheck(IsClientInKickQueue(actors[4])&&!joinAdmitted[actors[4]],"fifth human rejected after four admissions",failed);
    for(int n=0;n<5;n++)if(IsClientInGame(actors[n])){joinQaHuman[actors[n]]=false;joinAdmitted[actors[n]]=false;joinPending[actors[n]]=false;if(!IsClientInKickQueue(actors[n]))KickClientEx(actors[n],"Join fixture complete");}
    fixtureMode=oldFixture;PrintToServer("ROOM107_JOIN_RESULT failed=%d",failed);
}
bool room107QaHooked;
void Room107QaCompareDamage(int ally,int enemy,int entity,int type,bool bullet){
    bool oldGuard=testGuard;testGuard=false;ConVar scale=bullet?enemyBulletDamage:enemyGrenadeDamage;float oldScale=scale.FloatValue;int hp=GetClientHealth(ally),take=GetEntProp(ally,Prop_Data,"m_takedamage");SetEntProp(ally,Prop_Data,"m_takedamage",2);
    SetEntityHealth(ally,100);scale.FloatValue=0.5;SDKHooks_TakeDamage(ally,entity,enemy,40.0,type,-1,NULL_VECTOR,NULL_VECTOR,false);int half=100-GetClientHealth(ally);
    SetEntityHealth(ally,100);scale.FloatValue=1.0;SDKHooks_TakeDamage(ally,entity,enemy,40.0,type,-1,NULL_VECTOR,NULL_VECTOR,false);int full=100-GetClientHealth(ally);
    SetEntityHealth(ally,100);scale.FloatValue=0.0;SDKHooks_TakeDamage(ally,entity,enemy,40.0,type,-1,NULL_VECTOR,NULL_VECTOR,false);int zero=100-GetClientHealth(ally);
    scale.FloatValue=oldScale;SetEntityHealth(ally,hp);SetEntProp(ally,Prop_Data,"m_takedamage",take);testGuard=oldGuard;
    int failed;AiQaCheck(full>0&&FloatAbs(float(half*2-full))<=2.0&&zero==0,"actual SDK damage honors 0/50/100 percent",failed);PrintToServer("ROOM107_DAMAGE_RESULT type=%s failed=%d full=%d half=%d zero=%d",bullet?"bullet":"frag",failed,full,half,zero);LogMessage("ROOM107_DAMAGE_RESULT type=%s failed=%d full=%d half=%d zero=%d",bullet?"bullet":"frag",failed,full,half,zero);
}
void Room107QaDamage(){
    if(GameRules_GetProp("m_iGameState")!=4){PrintToServer("ROOM107_DAMAGE wait for native active round");return;}
    int enemy,ally,failed;for(int i=1;i<=MaxClients;i++)if(IsClientInGame(i)&&IsPlayerAlive(i)){if(AiEnemy(i))enemy=i;else if(GetClientTeam(i)==2)ally=i;}
    if(enemy==0||ally==0){PrintToServer("ROOM107_DAMAGE needs alive fixtures");return;}
    Room107QaCompareDamage(ally,enemy,enemy,DMG_BULLET,true);
    AiQaCheck(EnemyDamageMultiplier(ally,ally,ally,DMG_BLAST)==1.0,"player explosions unaffected",failed);
}
public void Room107QaProjectile(Event event,const char[] name,bool dontBroadcast){
    int bot=GetClientOfUserId(event.GetInt("userid")),entity=event.GetInt("entityid");if(bot!=buddyQaThrowBot||GetGameTime()>buddyQaThrowUntil||entity<=MaxClients||!IsValidEntity(entity))return;
    char kind[64];GetEntityClassname(entity,kind,sizeof(kind));LogMessage("ROOM107_PROJECTILE type=%s",kind);
    if(!StrEqual(kind,"grenade_f1")&&!StrEqual(kind,"grenade_m67"))return;
    for(int i=1;i<=MaxClients;i++)if(Unit(i)&&IsPlayerAlive(i)){Room107QaCompareDamage(i,bot,entity,DMG_BLAST,false);break;}
}
void Room107QaThrow(bool flash){
    if(!room107QaHooked){HookEvent("grenade_thrown",Room107QaProjectile);room107QaHooked=true;}
    int bot;for(int i=1;i<=MaxClients;i++)if(AiEnemy(i)&&IsPlayerAlive(i)&&!AiBomber(i)){aiEnemyGrenadeRoll[i]=flash?0.99:0.01;int item=AiFindGrenade(i,700.0);if(item<=MaxClients)continue;char name[64];GetEntityClassname(item,name,sizeof(name));if(StrEqual(name,"weapon_m84")==flash){bot=i;break;}}
    if(bot==0){PrintToServer("ROOM107_THROW no inventory for selected type");return;}
    AiCoverReset(bot);aiAimedUntil[bot]=0.0;aiLastDirectHit[bot]=-100.0;float feet[3],target[3],landing[3],aim[3];GetClientAbsOrigin(bot,feet);bool found;
    for(int n=0;n<32&&!found;n++){target=feet;target[0]+=Cosine(float(n)*FLOAT_PI/16.0)*800.0;target[1]+=Sine(float(n)*FLOAT_PI/16.0)*800.0;found=AiSelectThrow(bot,target,landing,aim,flash?260.0:450.0,false);}
    if(!found){PrintToServer("ROOM107_THROW no safe arc");return;}
    int grenade=AiFindGrenade(bot,800.0),gun=AiBestGun(bot);if(grenade<=MaxClients||gun<=MaxClients)return;
    aiThrowTarget[bot]=landing;aiThrowAim[bot]=aim;aiThrowRef[bot]=EntIndexToEntRef(grenade);aiReturnRef[bot]=EntIndexToEntRef(gun);aiThrowStarted[bot]=GetGameTime();aiThrowPhaseAt[bot]=0.0;aiThrowState[bot]=1;
    buddyQaThrowBot=bot;buddyQaThrowBase=aiThrowsConfirmed;buddyQaThrowUntil=GetGameTime()+8.0;CreateTimer(8.0,Room107QaThrowEnd,flash?1:0,TIMER_FLAG_NO_MAPCHANGE);PrintToServer("ROOM107_THROW_START bot=%d type=%s",bot,flash?"flash":"frag");
}
public Action Room107QaThrowEnd(Handle timer,any flash){buddyQaThrowUntil=0.0;LogMessage("ROOM107_THROW_RESULT type=%s actual_releases=%d",flash?"flash":"frag",aiThrowsConfirmed-buddyQaThrowBase);return Plugin_Stop;}
