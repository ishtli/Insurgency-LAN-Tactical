// Test-only: exercise the real native cvars in a server with no human clients.
void AiQaSplit(){
    int oldGun=aiTier.IntValue,oldTactics=aiTacticalTier.IntValue,failed,pairs;
    bool oldOn=aiOn.BoolValue,oldTce=aiTce.BoolValue;aiOn.BoolValue=true;aiTce.BoolValue=true;
    int actors[2];actors[0]=CreateFakeClient("Split enemy QA");actors[1]=CreateFakeClient("Split buddy QA");
    if(actors[0]>0)ChangeClientTeam(actors[0],3);if(actors[1]>0){ChangeClientTeam(actors[1],2);buddySlot[actors[1]]=1;}
    AiQaCheck(actors[0]>0&&actors[1]>0,"isolated bot selectors available",failed);
    char names[][64]={"bot_attackdelay_base","bot_aim_angularvelocity_base","bot_aim_aimtracking_base","bot_aim_attack_aimtolerance_frac_normal","bot_recoil_multiplier","bot_attack_burst_maxtime","bot_attack_retarget_maxtime","bot_attack_retarget_mintime","bot_targeting_noise_x_base","bot_targeting_noise_y_base","bot_targeting_noise_z_base","bot_targeting_noise_x_base_solo","bot_targeting_noise_y_base_solo","bot_targeting_noise_z_base_solo","bot_targeting_noise_x_frac_maxrange","bot_targeting_noise_y_frac_maxrange","bot_targeting_noise_z_frac_maxrange","bot_attackdelay_frac_difficulty_impossible","bot_attackdelay_frac_hipfirerange","bot_attackdelay_frac_desiredrange","bot_attackdelay_frac_maxrange","bot_attackdelay_frac_outofrange","bot_attackdelay_frac_outsidefov"};
    float original[sizeof(names)];
    for(int gun=0;gun<=10;gun++){
        aiTier.IntValue=gun;aiTacticalTier.IntValue=-1;AiApply();
        for(int i=0;i<sizeof(names);i++)original[i]=FindConVar(names[i]).FloatValue;
        for(int tactical=4;tactical<=10;tactical++){
            aiTacticalTier.IntValue=tactical;AiApply();pairs++;
            AiQaCheck(aiTier.IntValue==gun&&AiTacticalDifficulty()==tactical,"independent effective tier pair",failed);
            AiQaCheck(FindConVar("ins_bot_difficulty").IntValue==(gun>3?3:gun),"native shooting tier follows overall",failed);
            for(int i=0;i<sizeof(names);i++)if(FloatAbs(original[i]-FindConVar(names[i]).FloatValue)>0.00001){failed++;PrintToServer("AI_QA_SPLIT_MISMATCH gun=%d tactics=%d cvar=%s",gun,tactical,names[i]);}
            // Bot selectors are also used by throwing/movement and fire control.
            for(int bot=1;bot<=MaxClients;bot++)if(AiCombatBot(bot)){
                AiQaCheck(AiLevel(bot)==(AiBuddy(bot)?AiBuddyTier(gun):gun),"per-bot shooting grade remains independent",failed);
                AiQaCheck(AiTacticalLevel(bot)==(AiBuddy(bot)?AiBuddyTier(tactical):tactical),"per-bot tactics use tactical grade",failed);
            }
        }
    }
    aiTier.IntValue=4;aiTacticalTier.IntValue=10;aiTier.IntValue=5;
    AiQaCheck(AiTacticalDifficulty()==10,"shooting change preserves tactical override",failed);
    for(int n=0;n<2;n++)if(actors[n]>0&&IsClientInGame(actors[n])){buddySlot[actors[n]]=0;KickClientEx(actors[n],"Split difficulty check complete");}
    aiOn.BoolValue=oldOn;aiTce.BoolValue=oldTce;aiTier.IntValue=oldGun;aiTacticalTier.IntValue=oldTactics;AiApply();
    PrintToServer("AI_QA_SPLIT_RESULT failed=%d pairs=%d gun_cvars=%d",failed,pairs,sizeof(names));
}
void AiQaSplitVote(){
    char path[PLATFORM_MAX_PATH],backup[PLATFORM_MAX_PATH],oldTheater[128];BuildPath(Path_SM,path,sizeof(path),"../../custom/zz_codex_lan/cfg/codex_live_ai.cfg");FormatEx(backup,sizeof(backup),"%s.qa-backup",path);
    bool hadFile=FileExists(path);if(FileExists(backup)||(hadFile&&!RenameFile(backup,path))){PrintToServer("AI_QA_SPLIT_VOTE_RESULT skipped=1 backup_failed=1");return;}
    FindConVar("mp_theater_override").GetString(oldTheater,sizeof(oldTheater));int oldSupply=FindConVar("mp_supply_token_bot_base").IntValue;
    int failed,oldGun=aiTier.IntValue,oldTactical=aiTacticalTier.IntValue,oldVote=aiVotedTier,oldVoteTactics=aiVotedTactics;
    bool oldLayer=aiLayer.BoolValue;aiLayer.BoolValue=false;
    aiTacticalTier.IntValue=8;AiVoteDifficulty(4);AiQaCheck(aiTier.IntValue==4&&AiTacticalDifficulty()==8,"shooting vote preserves tactics",failed);
    AiVoteDifficulty(10,true);AiQaCheck(aiTier.IntValue==4&&AiTacticalDifficulty()==10,"tactical vote leaves shooting unchanged",failed);
    char text[1200],line[256];File file=OpenFile(path,"r");
    if(file!=null){while(file.ReadLine(line,sizeof(line)))StrCat(text,sizeof(text),line);delete file;}
    AiQaCheck(StrContains(text,"sm_tactical_ai_preset 4")>=0&&StrContains(text,"sm_tactical_ai_tactics 10")>=0,"vote override file persists both tiers",failed);
    aiTier.IntValue=1;AiKeepVote();AiQaCheck(aiTier.IntValue==4&&AiTacticalDifficulty()==10,"configuration reapply retains both voted tiers",failed);
    AiVoteDifficulty(6);AiQaCheck(aiTier.IntValue==6&&AiTacticalDifficulty()==10,"shooting vote keeps independent tactics",failed);
    AiVoteDifficulty(4,true);AiQaCheck(aiTier.IntValue==6&&AiTacticalDifficulty()==4,"lower independent tactics accepted",failed);
    aiVotedTier=oldVote;aiVotedTactics=oldVoteTactics;aiTier.IntValue=oldGun;aiTacticalTier.IntValue=oldTactical;aiLayer.BoolValue=oldLayer;AiApply();
    if(FileExists(path))DeleteFile(path);if(hadFile)AiQaCheck(RenameFile(path,backup),"vote override file restored",failed);
    FindConVar("mp_theater_override").SetString(oldTheater);FindConVar("mp_supply_token_bot_base").IntValue=oldSupply;
    PrintToServer("AI_QA_SPLIT_VOTE_RESULT failed=%d",failed);
}
