using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Text;
using System.Web.Script.Serialization;

public static class ReplayTests {
    private static void Check(bool value,string message){if(!value)throw new Exception(message);}
    private static string E(string type,double time,params object[] fields){var row=new Dictionary<string,object>{{"schema",1},{"event",type},{"time",time},{"wall_unix",1796760000},{"stage",3},{"defense",0}};for(int i=0;i<fields.Length;i+=2)row[(string)fields[i]]=fields[i+1];return new JavaScriptSerializer().Serialize(row);}
    public static void Run(string target,List<string> log){
        var old=SessionProfile.Create("existing 0.9.3",true);old.Schema=12;old.Modules.RemoveAll(m=>m.Id=="replay");old.Module("stage").Options.Remove("carryFixed");old.Module("stage").Options["lives"]="20";old.Module("stage").Options["carryLives"]="7";old.Difficulty=10;old.Enemies=35;
        var migrated=ProfileStore.Decode(new JavaScriptSerializer().Serialize(old));Check(migrated.Schema==13&&migrated.Number("stage","lives")==10&&migrated.Number("stage","carryLives")==7&&migrated.Toggle("stage","carryFixed")&&migrated.Enabled("replay")&&migrated.Difficulty==10&&migrated.Enemies==35,"0.9.3 profile migration failed");
        var basic=SessionProfile.Create("basic",false);basic.Schema=12;basic.Modules.RemoveAll(m=>m.Id=="replay");basic.Module("stage").Options.Remove("carryFixed");var nextBasic=ProfileStore.Decode(new JavaScriptSerializer().Serialize(basic));Check(!nextBasic.Enabled("replay")&&!nextBasic.NeedsServer,"Logging migration changed original-only mode");
        foreach(int n in new[]{0,1,10}){var p=migrated.Clone();p.Module("stage").Options["lives"]=n.ToString();p.Module("stage").Options["carryFixed"]="0";p.Module("stage").Options["carryLives"]="0";var q=ProfileStore.Decode(ProfileStore.Encode(p));string rules=ProfileStore.Rules(q);Check(q.Number("stage","lives")==n&&!q.Toggle("stage","carryFixed")&&rules.Contains("sm_tactical_carryFixed 0")&&rules.Contains("sm_tactical_carryLives 0")&&rules.Contains("sm_tactical_replay 1")&&rules.Contains("sm_tactical_replay_samples 8"),"Zero/max/peak settings or logging rules lost");}
        log.Add("PASS: schema 12→13 retains tier 10 / 35 bots / fixed choice, clamps opening count to 10, adds logger only to assisted profiles; 0 opening and 0 fixed allocations persist");
        string path=Path.Combine(target,"replay-fixture.jsonl");var rows=new[]{
            E("session_start",100,"map","ministry_coop","build","0.9.4"),
            E("config",100,"name","sm_tactical_ai_preset","value","10"),E("config",101,"name","bot_attackdelay_base","value","0.1"),E("config",106,"name","bot_attackdelay_base","value","0.2"),
            E("config",106,"name","rcon_password","value","PRIVATE_DO_NOT_EXPORT"),E("config",106,"name","sm_tactical_host_steamid","value","PRIVATE_DO_NOT_EXPORT"),
            E("stage_enter",107,"budget",1),E("defense_enter",110,"budget",1),
            E("damage",111,"userid",2,"life",1,"attacker",6,"bot",1,"weapon","weapon_l1a1","metres",60,"hp_loss",30,"raw",119,"trace_group_last",4,"trace_count",1),
            E("death",111.125,"userid",2,"life",1,"human_victim",1,"used",1,"budget",1),
            E("damage",111.125,"userid",2,"life",1,"attacker",7,"bot",1,"weapon","weapon_ksg","metres",5,"hp_loss",70,"raw",240,"trace_group_last",1,"trace_count",8),
            E("death",112,"userid",7,"attacker",2,"human_victim",0),
            E("shot_sample",112,"candidate",2,"visible",1,"floor_before_candidate",1,"bullet_error",89,"command_error",2,"eye_error",87),
            E("shot_sample",112.1,"candidate",2,"visible",0,"floor_before_candidate",1,"bullet_error",30,"command_error",20,"eye_error",30),
            E("personal_respawn",120,"userid",2,"budget",2,"used",1),E("stage_failed",121,"retry",1,"budget",2,"from_defense",1,"point_lost",1),E("stage_restored",130,"budget",2),
            E("counters",135,"captured",350,"sampled",2,"replaced",348,"rifle_pass",4,"rifle_fail",1),E("session_end",140,"reason","map_end")};
        File.WriteAllLines(path,rows,new UTF8Encoding(false));var r=ReplayAnalysis.Analyze(path);Check(r.Closed&&r.Map=="ministry_coop"&&r.StageRetries==1&&r.PersonalRespawns==1&&r.DamageEvents==2&&r.HumanDeaths==1&&r.Kills==1&&r.ShotSamples==2&&r.FloorSamples==2&&r.VisibleFloorAnomalies==1&&r.AimMismatches==1,"Replay event classification incorrect");
        Check(r.Lives.Count==1&&r.Lives[0].Events==2&&r.Lives[0].HpLoss==100&&Math.Abs(r.Lives[0].FirstHitToDeath-0.125)<0.000001,"Fatal damage delivered after death callback was lost or TTK wrong");Check(r.Weapons.Count==2&&r.Weapons.Single(w=>w.Weapon=="weapon_ksg").AmbiguousTraces==1,"Pellet ambiguity or weapon/range grouping wrong");Check(r.ConfigurationChanges.Count==1&&r.Configuration["bot_attackdelay_base"]=="0.2"&&!ReplayAnalysis.Text(r).Contains("PRIVATE_DO_NOT_EXPORT")&&!File.ReadAllText(r.JsonPath).Contains("PRIVATE_DO_NOT_EXPORT"),"Config drift or privacy filter failed");Check(File.Exists(r.TextPath)&&File.Exists(r.JsonPath)&&r.Counters["captured"]==350,"Offline report not saved");
        var portable=new JavaScriptSerializer().Deserialize<Dictionary<string,object>>(File.ReadAllText(r.JsonPath));Check(!portable.ContainsKey("SourceFile")&&!portable.ContainsKey("TextPath")&&!portable.ContainsKey("JsonPath")&&(string)portable["LogFile"]==Path.GetFileName(path),"Review JSON exposed a local absolute user path");
        Check(ReplayAnalysis.AnalyzeFiles(new[]{path},DateTime.UtcNow.AddHours(-1))==0,"Unchanged logs were reanalyzed");File.Delete(r.JsonPath);Check(ReplayAnalysis.AnalyzeFiles(new[]{path},DateTime.UtcNow.AddHours(-1))==1,"Missing JSON review was not regenerated");
        string partial=Path.Combine(target,"partial.jsonl");File.WriteAllText(partial,String.Join("\n",rows.Take(rows.Length-1))+"\n"+new string('x',9000)+"\n{\"schema\":1,\"event\":",new UTF8Encoding(false));var pRead=ReplayAnalysis.Read(partial);Check(!pRead.Closed&&pRead.InvalidLines==2&&pRead.DamageEvents==2&&pRead.Warnings.Count>=2,"Partial or long lines prevented recovery");
        string bad=Path.Combine(target,"unrelated.jsonl");File.WriteAllText(bad,E("damage",0,"hp_loss",20));bool rejected=false;try{ReplayAnalysis.Read(bad);}catch(InvalidDataException){rejected=true;}Check(rejected,"Unrelated JSON was accepted as a replay");Check(ReplayAnalysis.AnalyzeFiles(new[]{bad,partial},DateTime.UtcNow.AddHours(-1))==1,"A bad log stopped review of subsequent files");
        log.Add("PASS: offline JSONL review separates damage/pellets/sampled shots, retains fatal post-death damage, groups range/weapons, flags floor/angle clues, records config drift, filters identity/secrets, recovers interrupted and overlong lines, and skips fresh reports");
    }
}
