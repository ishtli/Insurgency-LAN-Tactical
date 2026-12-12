// Use the shipped Security voice assets. No redistributed audio or extra mod.
char buddyVoice[4][128]={
    "player/voice/responses/security/subordinate/unsuppressed/frag1.ogg",
    "player/voice/responses/security/subordinate/unsuppressed/flash1.ogg",
    "player/voice/responses/security/subordinate/unsuppressed/smoke1.ogg",
    "player/voice/responses/security/subordinate/unsuppressed/incendiarythrow1.ogg"
};
bool buddyVoiceReady[4];int buddyWarningLate;
void AiBuddyPrecache(){
    for(int i=0;i<sizeof(buddyVoice);i++){
        char path[160];FormatEx(path,sizeof(path),"sound/%s",buddyVoice[i]);
        buddyVoiceReady[i]=FileExists(path,true)&&PrecacheSound(buddyVoice[i],true);
        LogMessage("AI_BUDDY_VOICE kind=%d available=%d path=%s",i,buddyVoiceReady[i],path);
        if(!buddyVoiceReady[i])LogError("Friendly grenade warning asset unavailable; affected friendly throws are disabled: %s",path);
    }
}
int AiBuddyWarningKind(int grenade){
    char name[64];GetEntityClassname(grenade,name,sizeof(name));
    if(StrContains(name,"m84")>=0)return 1;if(StrContains(name,"m18")>=0)return 2;
    if(StrContains(name,"molotov")>=0||StrContains(name,"anm14")>=0)return 3;return 0;
}
void AiBuddyWarningBegin(int bot,int grenade){
    buddyWarningDelivered[bot]=false;buddyWarningRef[bot]=EntIndexToEntRef(grenade);int kind=AiBuddyWarningKind(grenade);
    if(!buddyVoiceReady[kind])return;
    char caption[32];if(kind==1)strcopy(caption,sizeof(caption),"闪光弹，注意回避！");else if(kind==2)strcopy(caption,sizeof(caption),"准备投烟！");else if(kind==3)strcopy(caption,sizeof(caption),"燃烧弹，远离落点！");else strcopy(caption,sizeof(caption),"手雷，远离落点！");
    int listeners;
    for(int player=1;player<=MaxClients;player++)if(Human(player)){
        // Team radio mix is not attenuated by the distance to the thrower and
        // uses an independent channel rather than replacing native speech.
        EmitSoundToClient(player,buddyVoice[kind],bot,SNDCHAN_AUTO,SNDLEVEL_NONE,SND_NOFLAGS,1.0);
        PrintToChat(player,"[友军 %N] %s",bot,caption);listeners++;
    }
    buddyWarnAt[bot]=GetGameTime();buddyWarningDelivered[bot]=true;buddyWarnings++;
    char row[256];FormatEx(row,sizeof(row),",\"userid\":%d,\"kind\":%d,\"listeners\":%d,\"minimum_lead_ms\":100,\"sound_ready\":1,\"committed\":1",GetClientUserId(bot),kind,listeners);ReplayRow("buddy_grenade_warning",row);
    LogMessage("AI_BUDDY_GRENADE_WARNING bot=%d kind=%d listeners=%d minimum_lead_ms=100 committed=1",bot,kind,listeners);
}
bool AiBuddyWarningAvailable(int grenade){return buddyVoiceReady[AiBuddyWarningKind(grenade)];}
void AiBuddyWarningFrame(){
    // Bots submit user commands less often than simulation frames. Read the
    // committed native throw deadline each frame so the last 100 ms is not missed.
    for(int bot=1;bot<=MaxClients;bot++)if(AiBuddy(bot)&&IsPlayerAlive(bot)&&!buddyWarningDelivered[bot]&&(aiThrowState[bot]==3||aiThrowState[bot]==5)){
        int grenade=EntRefToEntIndex(aiThrowRef[bot]);if(grenade>MaxClients&&IsValidEntity(grenade))AiBuddyWarnRelease(bot,grenade);
    }
}
void AiBuddyWarnRelease(int bot,int grenade){
    if(!AiBuddy(bot)||buddyWarningDelivered[bot]||!HasEntProp(grenade,Prop_Send,"m_fThrowTime"))return;
    float now=GetGameTime();
    // BeginGrenadeThrow arms m_fThrowTime; the animation's release event may
    // shorten it later. Announce one tick into this committed release animation,
    // rather than reading NextPrimaryAttack (which also includes pin pulling).
    if(GetEntPropFloat(grenade,Prop_Send,"m_fThrowTime")<=now)return;
    int ref=EntIndexToEntRef(grenade);
    if(buddyWarningRef[bot]!=ref){
        buddyWarningRef[bot]=ref;buddyWarningDue[bot]=now+GetTickInterval();
        // Recheck present landing-point occupancy at the committed animation,
        // after the longer draw/pin sequence. No blast radius or future movement.
        if(!AiThrowLaneFree(bot,aiThrowTarget[bot])){
            float landing[3],aim[3],report[3];report=aiThrowTarget[bot];aiThrowSafetyRechecks++;
            if(AiSelectThrow(bot,report,landing,aim,450.0,false)){aiThrowTarget[bot]=landing;aiThrowAim[bot]=aim;ReplayDecision(bot,"buddy_release_reaim");}
            else ReplayDecision(bot,"buddy_release_keep_outward_aim");
        }
        return;
    }
    if(now>=buddyWarningDue[bot])AiBuddyWarningBegin(bot,grenade);
}
void AiBuddyWarningAudit(int bot){
    float lead=buddyWarningDelivered[bot]?GetGameTime()-buddyWarnAt[bot]:-1.0;
    if(!AiBuddyWarningReady(lead,buddyWarningDelivered[bot])){buddyWarningLate++;LogError("AI_BUDDY_WARNING_LATE bot=%d lead=%.3f; possible pre-existing native primed throw",bot,lead);}
    char row[192];FormatEx(row,sizeof(row),",\"userid\":%d,\"lead_ms\":%.1f,\"warned\":%d",GetClientUserId(bot),lead*1000.0,AiBuddyWarningReady(lead,buddyWarningDelivered[bot]));ReplayRow("buddy_grenade_release",row);
    buddyWarningDelivered[bot]=false;buddyWarningRef[bot]=INVALID_ENT_REFERENCE;buddyWarningDue[bot]=0.0;
}
