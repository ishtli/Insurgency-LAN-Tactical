using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Web.Script.Serialization;

public static class TacticalDifficultyTests {
    private static void Check(bool ok,string message){if(!ok)throw new Exception(message);}
    public static void Run(List<string> log){
        int pairs=0;
        for(int gun=0;gun<=10;gun++){
            var baseline=SessionProfile.Create("Tier pair",true);baseline.Difficulty=gun;
            Check(baseline.EffectiveTacticalDifficulty==gun,"New profile does not follow overall");
            var legacy=baseline.Clone();legacy.Schema=14;
            var migrated=ProfileStore.Decode(new JavaScriptSerializer().Serialize(legacy));
            Check(migrated.Schema==17&&!migrated.TacticalDifficulty.HasValue&&migrated.EffectiveTacticalDifficulty==gun,"Legacy preset did not retain its former coupled difficulty");
            foreach(int tactics in AiEnhancements.TacticalChoices(gun)){
                var selected=baseline.Clone();selected.TacticalDifficulty=tactics==gun?(int?)null:tactics;
                var loaded=ProfileStore.Decode(ProfileStore.Encode(selected));string rules=ProfileStore.Rules(loaded);
                Check(loaded.Difficulty==gun&&loaded.EffectiveTacticalDifficulty==tactics,"Saved tier pair changed on reload");
                Check(rules.Contains("sm_tactical_ai_preset "+gun+"\r\n")&&rules.Contains("sm_tactical_ai_tactics "+tactics+"\r\n"),"Tier pair is not emitted to the server");
                Check(rules.Contains("ins_bot_difficulty "+Math.Min(gun,3)+"\r\n"),"Tactical override changes native shooting grade");
                Check(rules.Contains("mp_theater_override codex_ai")== (tactics>=4),"Tactical upgrade selects the wrong loadout layer");
                Check(!rules.Contains("sv_cheats 1"),"Tier split enabled engine cheats");pairs++;
            }
        }
        foreach(int invalid in new[]{-1,3,11}){var p=SessionProfile.Create("Invalid",true);p.Difficulty=4;p.TacticalDifficulty=invalid;bool rejected=false;try{p.Validate();}catch(InvalidDataException){rejected=true;}Check(rejected,"Invalid tactical tier accepted");}
        var unsupported=SessionProfile.Create("Native split",true);unsupported.Difficulty=1;unsupported.TacticalDifficulty=3;
        bool nativeRejected=false;try{unsupported.Validate();}catch(InvalidDataException){nativeRejected=true;}Check(nativeRejected,"Non-independent native tactics exposed as a separate option");
        var defaults=SessionProfile.CreateMain(true);Check(defaults.Difficulty==3&&defaults.EffectiveTacticalDifficulty==8,"Default must be shooting 3 / displayed tactics 4");
        for(int level=4;level<=10;level++)Check(AiEnhancements.TacticalName(level).StartsWith((level-4).ToString()),"Tactical display renumbering changed");
        log.Add("PASS: "+pairs+" independent shooting/tactics pairs survive serialization; legacy internal values retained; tactical display is 0-6; default is shooting 3 / tactics 4");
    }
}
