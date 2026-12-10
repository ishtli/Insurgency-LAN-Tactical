// Observational only. Actual target positions are read here to measure visible
// exposure; none of this data is returned to the aiming/intelligence controllers.
float aiBenchAt[MAXPLAYERS+1],aiBenchFirstShot[MAXPLAYERS+1],aiBenchMetres[MAXPLAYERS+1];
bool aiBenchDone[MAXPLAYERS+1],aiBenchHit[MAXPLAYERS+1];
int aiBenchHealth[MAXPLAYERS+1],aiBenchArmor[MAXPLAYERS+1],aiBenchPass,aiBenchFail,aiBenchFarShots;
int aiBenchSubject[MAXPLAYERS+1],aiBenchLevel[MAXPLAYERS+1];float aiBenchNextAt[MAXPLAYERS+1];
void AiBenchmarkReset(int bot){aiBenchAt[bot]=0.0;aiBenchFirstShot[bot]=0.0;aiBenchDone[bot]=false;aiBenchHit[bot]=false;}
bool AiBenchmarkRifle(int bot){int held=GetEntPropEnt(bot,Prop_Send,"m_hActiveWeapon");if(held<=MaxClients||!IsValidEntity(held))return false;char name[64];GetEntityClassname(held,name,sizeof(name));return StrContains(name,"akm",false)>=0||StrContains(name,"ak74",false)>=0||StrContains(name,"aks74",false)>=0||StrContains(name,"m16",false)>=0||StrContains(name,"m4a1",false)>=0||StrContains(name,"mk18",false)>=0||StrContains(name,"l1a1",false)>=0||StrContains(name,"fal",false)>=0||StrContains(name,"galil",false)>=0||StrContains(name,"sks",false)>=0||StrContains(name,"g3",false)>=0||StrContains(name,"ac556",false)>=0||StrContains(name,"an94",false)>=0||StrContains(name,"m14",false)>=0;}
void AiBenchmarkFrame(int bot){
    if(GameRules_GetProp("m_iGameState")!=4){AiBenchmarkReset(bot);return;}
    // Diagnostic sampling is independent of the intel controller: a bot cannot
    // hide slow recognition by starting this clock only after it has fired.
    if(GetGameTime()<aiBenchNextAt[bot])return;aiBenchNextAt[bot]=GetGameTime()+0.05;
    if(aiBenchLevel[bot]!=aiTier.IntValue){AiBenchmarkReset(bot);aiBenchLevel[bot]=aiTier.IntValue;}
    if(aiTier.IntValue<4||!AiBenchmarkRifle(bot)||AiCoverBenchSuppressed(bot)){AiBenchmarkReset(bot);return;}
    float eyes[3],face[3],heading[3];GetClientEyePosition(bot,eyes);GetClientEyeAngles(bot,face);GetAngleVectors(face,heading,NULL_VECTOR,NULL_VECTOR);int target=0;float metres=0.0;
    for(int candidate=1;candidate<=MaxClients;candidate++)if(Human(candidate)&&IsPlayerAlive(candidate)){
        float body[3],targetEye[3],direction[3];GetClientAbsOrigin(candidate,body);GetClientEyePosition(candidate,targetEye);body[2]+=(targetEye[2]-body[2])*0.6;MakeVectorFromPoints(eyes,body,direction);float range=GetVectorLength(direction)/52.5;if(range>50.0)continue;NormalizeVector(direction,direction);if(GetVectorDotProduct(heading,direction)<Cosine(DegToRad(60.0)))continue;
        Handle trace=TR_TraceRayFilterEx(eyes,body,MASK_SHOT,RayType_EndPoint,AiShotTrace,bot);bool visible=TR_GetEntityIndex(trace)==candidate;delete trace;
        if(!visible){trace=TR_TraceRayFilterEx(eyes,targetEye,MASK_SHOT,RayType_EndPoint,AiShotTrace,bot);visible=TR_GetEntityIndex(trace)==candidate;delete trace;}
        if(visible){target=candidate;metres=range;break;}
    }
    if(target==0){AiBenchmarkReset(bot);return;}
    if(aiBenchAt[bot]==0.0||GetClientUserId(target)!=aiBenchSubject[bot]||(metres<=10.0)!=(aiBenchMetres[bot]<=10.0)){AiBenchmarkReset(bot);aiBenchAt[bot]=GetGameTime();aiBenchMetres[bot]=metres;aiBenchSubject[bot]=GetClientUserId(target);}
    if(!aiBenchDone[bot]&&GetGameTime()-aiBenchAt[bot]>AiHitDeadline(aiBenchMetres[bot],aiTier.IntValue)){aiBenchDone[bot]=true;aiBenchFail++;int w=GetEntPropEnt(bot,Prop_Send,"m_hActiveWeapon");LogMessage("RIFLE_BENCH_FAIL bot=%d tier=%d metres=%.1f visible=%.3f first_shot=%.3f clip=%d",bot,aiTier.IntValue,aiBenchMetres[bot],GetGameTime()-aiBenchAt[bot],aiBenchFirstShot[bot]>0.0?aiBenchFirstShot[bot]-aiBenchAt[bot]:-1.0,GetEntProp(w,Prop_Send,"m_iClip1"));}
}
void AiBenchmarkShot(int bot){
    if(aiBenchAt[bot]>0.0&&aiBenchFirstShot[bot]==0.0)aiBenchFirstShot[bot]=GetGameTime();
    if(!AiBenchmarkRifle(bot)||GetGameTime()>=aiIntelUntil[bot])return;
    float eyes[3],direction[3],face[3],heading[3];GetClientEyePosition(bot,eyes);MakeVectorFromPoints(eyes,aiIntelPos[bot],direction);float metres=GetVectorLength(direction)/52.5;if(metres<=50.0)return;NormalizeVector(direction,direction);GetClientEyeAngles(bot,face);GetAngleVectors(face,heading,NULL_VECTOR,NULL_VECTOR);if(GetVectorDotProduct(heading,direction)>0.985)aiBenchFarShots++;
}
void AiBenchmarkBeforeDamage(int victim,int attacker,int type){if(Human(victim)&&AiEnemy(attacker)&&(type&DMG_BULLET)){aiBenchHealth[victim]=GetClientHealth(victim);aiBenchArmor[victim]=GetEntProp(victim,Prop_Data,"m_ArmorValue");}}
public void AiBenchmarkDamagePost(int victim,int attacker,int inflictor,float damage,int type){
    if(!(type&DMG_BULLET)||damage<=0.0||!Human(victim)||!AiEnemy(attacker)||!AiBenchmarkRifle(attacker)||aiBenchAt[attacker]==0.0||aiBenchHit[attacker]||aiBenchLevel[attacker]!=aiTier.IntValue||GetClientUserId(victim)!=aiBenchSubject[attacker])return;
    if(GetClientHealth(victim)>=aiBenchHealth[victim]&&GetEntProp(victim,Prop_Data,"m_ArmorValue")>=aiBenchArmor[victim])return;
    aiBenchHit[attacker]=true;float elapsed=GetGameTime()-aiBenchAt[attacker];bool passed=elapsed<=AiHitDeadline(aiBenchMetres[attacker],aiTier.IntValue);if(passed){aiBenchPass++;aiBenchDone[attacker]=true;}
    LogMessage("RIFLE_BENCH_HIT bot=%d tier=%d metres=%.1f elapsed=%.3f budget=%.2f pass=%d",attacker,aiTier.IntValue,aiBenchMetres[attacker],elapsed,AiHitDeadline(aiBenchMetres[attacker],aiTier.IntValue),passed);
}

