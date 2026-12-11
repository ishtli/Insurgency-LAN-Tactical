using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;

static class MedicalRemovalTests {
    static void Check(bool ok,string message){if(!ok)throw new Exception(message);}
    public static void Migration(List<string> log){
        var old=SessionProfile.CreateMain(true);old.Schema=16;old.Name="Existing personal profile";
        old.Module("stage").Options["retryBonus"]="2";
        old.Modules.Add(new ModuleState{Id="healthkit",Enabled=true,Options=new Dictionary<string,string>{{"behavior","original"}}});
        string saved=new System.Web.Script.Serialization.JavaScriptSerializer().Serialize(old);
        var migrated=ProfileStore.Decode(saved);
        Check(migrated.Schema==17&&!migrated.Modules.Any(m=>m.Id=="healthkit"),"Medical dependency survived migration");
        old.Schema=17;old.Modules.RemoveAll(m=>m.Id=="healthkit");
        Check(ProfileStore.Encode(migrated)==ProfileStore.Encode(old),"Removing medical dependency changed unrelated saved settings");
        Check(!PlayerOptions.Required.Contains("healthkit")&&ProfileStore.Rules(migrated).Contains("sm plugins unload healthkit")&&!ProfileStore.Rules(migrated).Contains("sm plugins load healthkit"),"Retired healthkit can still be required or loaded");
        log.Add("PASS: schema-16 medical removal preserves all unrelated personal settings and retires the previous plugin without requiring its file");
    }
    public static void Theaters(string fixture,LocalContent content,List<string> log){
        foreach(string slots in new[]{"8","12"})foreach(int tier in new[]{0,3,4,10}){
            var p=SessionProfile.CreateMain(true);p.Difficulty=tier;p.TacticalDifficulty=null;p.Module("armory35").Options["slots"]=slots;
            LanSession.Install(fixture,"ministry_coop",p.Theater(),new PlayPreset{FriendlyBots=2},15,Math.Min(tier,3),10,true);
            try{
                AiEnhancements.Install(fixture,p,content);
                string folder=Path.Combine(LanSession.SessionDir(fixture),@"scripts\theaters");
                string native=File.ReadAllText(Path.Combine(folder,"codex_native_checkpoint.theater"));
                Check(native.Contains("theater_35angrybots"+slots+"p_modern_default_checkpoint.theater")&&!native.Contains("_medic")&&!native.Contains("healthkit")&&!native.Contains("defib"),"Native theater imports medical content");
                var t=TheaterNode.Parse(native).Child("theater");
                Check(t.Child("player_templates").Children.Count==1&&t.Child("player_templates").Child("template_coop_bomber")!=null&&t.Child("teams").Child("insurgents").ToString().Contains("template_coop_bomber"),"Native bomber was removed with medical roles");
                string enhanced=Path.Combine(folder,"codex_ai_checkpoint.theater");
                Check(File.Exists(enhanced)&&ProfileStore.Rules(p).Contains("mp_theater_override codex_ai")== (tier>=4),"Difficulty selects the wrong theater or the voting alternative is missing");
                string text=File.ReadAllText(enhanced);Check(!text.Contains("_medic")&&!text.Contains("healthkit")&&!text.Contains("defib")&&text.Contains("codex_template_coop_bomber"),"Enhanced theater lost bomber or retained medical roles");
                Check(ProfileStore.Rules(p).Contains("sm_tactical_ai_original_theater \"codex_native\""),"Voting back to native AI can restore the medical theater");
            }finally{LanSession.Cleanup(fixture);}
        }
        log.Add("PASS: actual subscribed 8/12-slot 35AB theaters at tiers 0/3/4/10 omit medical roles/items, retain bombers, and preserve the non-medical vote fallback");
    }
}
