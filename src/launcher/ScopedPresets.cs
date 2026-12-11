using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Text;
using System.Web.Script.Serialization;

// Files contain only the settings owned by their page. A complete SessionProfile
// remains the runtime format; applying one scope cannot replace the other scope.
public static class PresetScopes {
    public static readonly string[] HomeStageKeys={"lives","retryBonus","carryFixed","carryLives"};
    public static bool GameplayOption(string id,string key){return PlayerOptions.Editable(id,key)&&!(id=="stage"&&HomeStageKeys.Contains(key));}
    public static bool GameplayToggle(string id){return !PlayerOptions.Mandatory(id)&&id!="replay";}
    public static JavaScriptSerializer Json(){return new JavaScriptSerializer{MaxJsonLength=131072,RecursionLimit=20};}
    public static void CheckText(string text){if(text==null||text.Length>131072)throw new InvalidDataException("预设文件过大。");}
    public static void CheckName(string name){if(String.IsNullOrWhiteSpace(name)||name.Length>60||name!=name.Trim()||name.Any(Char.IsControl))throw new InvalidDataException("预设名称必须为 1–60 个字符。");}
    public static string Kind(string text){CheckText(text);var obj=Json().DeserializeObject(text) as Dictionary<string,object>;object kind;return obj!=null&&obj.TryGetValue("Kind",out kind)?Convert.ToString(kind):"";}
    public static void Write(string path,string text){string dir=Path.GetDirectoryName(Path.GetFullPath(path));Directory.CreateDirectory(dir);string temp=Path.Combine(dir,".preset-"+Guid.NewGuid().ToString("N")+".tmp");try{File.WriteAllText(temp,text,new UTF8Encoding(false));if(File.Exists(path))File.Replace(temp,path,null);else File.Move(temp,path);}finally{if(File.Exists(temp))File.Delete(temp);}}
}

public sealed class OpeningPreset {
    public string Kind {get;set;}
    public int Schema {get;set;}
    public string Name {get;set;}
    public string Map {get;set;}
    public int Enemies {get;set;}
    public int Difficulty {get;set;}
    public int? TacticalDifficulty {get;set;}
    public int FriendlyBots {get;set;}
    public int MaxRounds {get;set;}
    public bool FriendlyFire {get;set;}
    public bool VirtualLan {get;set;}
    public bool RecordLog {get;set;}
    public Dictionary<string,string> Respawn {get;set;}
    public static OpeningPreset Capture(SessionProfile p){p.Validate();return new OpeningPreset{Kind="opening",Schema=1,Name=p.Name,Map=p.Map,Enemies=p.Enemies,Difficulty=p.Difficulty,TacticalDifficulty=p.TacticalDifficulty,FriendlyBots=p.FriendlyBots,MaxRounds=p.MaxRounds,FriendlyFire=p.FriendlyFire,VirtualLan=p.VirtualLan,RecordLog=p.Enabled("replay"),Respawn=PresetScopes.HomeStageKeys.ToDictionary(k=>k,k=>p.Value("stage",k))};}
    private void CopyTo(SessionProfile p){p.Name=Name;p.Map=Map;p.Enemies=Enemies;p.Difficulty=Difficulty;p.TacticalDifficulty=TacticalDifficulty;p.FriendlyBots=FriendlyBots;p.MaxRounds=MaxRounds;p.FriendlyFire=FriendlyFire;p.VirtualLan=VirtualLan;p.Module("replay").Enabled=RecordLog;foreach(var entry in Respawn)p.Module("stage").Options[entry.Key]=entry.Value;}
    public void Validate(){PresetScopes.CheckName(Name);if(Kind!="opening"||Schema!=1||Respawn==null||Respawn.Count!=PresetScopes.HomeStageKeys.Length||PresetScopes.HomeStageKeys.Any(k=>!Respawn.ContainsKey(k)))throw new InvalidDataException("开局预设格式无效。");var p=SessionProfile.CreateMain(true);CopyTo(p);p.Validate();}
    public void Apply(SessionProfile p){Validate();var check=p.Clone();CopyTo(check);check.Validate();CopyTo(p);}
}

public static class OpeningPresetStore {
    public static string Encode(OpeningPreset p){p.Validate();return PresetScopes.Json().Serialize(p);}
    public static OpeningPreset Decode(string text){string kind=PresetScopes.Kind(text);if(kind.Length==0)return OpeningPreset.Capture(ProfileStore.Decode(text));if(kind!="opening")throw new InvalidDataException("此文件是玩法配置，请在第二页导入。");var p=PresetScopes.Json().Deserialize<OpeningPreset>(text);p.Validate();return p;}
    public static OpeningPreset Load(string path){return Decode(File.ReadAllText(path,Encoding.UTF8));}
    public static void Save(string path,OpeningPreset p){PresetScopes.Write(path,Encode(p));}
}

public sealed class GameplayModule {
    public string Id {get;set;}
    public bool? Enabled {get;set;}
    public Dictionary<string,string> Options {get;set;}
}
public sealed class GameplayPreset {
    public string Kind {get;set;}
    public int Schema {get;set;}
    public string Name {get;set;}
    public List<GameplayModule> Modules {get;set;}
    public static GameplayPreset Capture(SessionProfile p,string name){p.Validate();return new GameplayPreset{Kind="gameplay",Schema=1,Name=name,Modules=ModuleSpec.All.Where(s=>PresetScopes.GameplayToggle(s.Id)||s.Settings.Any(o=>PresetScopes.GameplayOption(s.Id,o.Key))).Select(s=>new GameplayModule{Id=s.Id,Enabled=PresetScopes.GameplayToggle(s.Id)?(bool?)p.Enabled(s.Id):null,Options=s.Settings.Where(o=>PresetScopes.GameplayOption(s.Id,o.Key)).ToDictionary(o=>o.Key,o=>p.Value(s.Id,o.Key))}).ToList()};}
    public void Validate(){
        PresetScopes.CheckName(Name);var expected=Capture(SessionProfile.CreateMain(true),Name);
        if(Kind!="gameplay"||Schema!=1||Modules==null||Modules.Count!=expected.Modules.Count||Modules.Any(m=>m==null)||Modules.Select(m=>m.Id).Distinct().Count()!=Modules.Count)throw new InvalidDataException("玩法配置格式无效。");
        foreach(var want in expected.Modules){var actual=Modules.SingleOrDefault(m=>m.Id==want.Id);if(actual==null||actual.Options==null||actual.Enabled.HasValue!=want.Enabled.HasValue||actual.Options.Count!=want.Options.Count)throw new InvalidDataException("玩法配置选项不完整。");foreach(var key in want.Options.Keys){string value;if(!actual.Options.TryGetValue(key,out value)||!ModuleSpec.Find(want.Id).Settings.Single(s=>s.Key==key).Valid(value))throw new InvalidDataException("玩法配置选项无效："+key);}}
        var check=SessionProfile.CreateMain(true);CopyTo(check);check.Validate();
    }
    private void CopyTo(SessionProfile p){foreach(var m in Modules){if(m.Enabled.HasValue)p.Module(m.Id).Enabled=m.Enabled.Value;foreach(var o in m.Options)p.Module(m.Id).Options[o.Key]=o.Value;}}
    public void Apply(SessionProfile p){Validate();var check=p.Clone();CopyTo(check);check.Validate();CopyTo(p);}
}
public static class GameplayPresetStore {
    public const string DefaultName="Default";
    public static bool IsDefault(string name){return String.Equals((name??"").Trim(),DefaultName,StringComparison.OrdinalIgnoreCase);}
    // Embedded baseline: no user-editable JSON can overwrite Default.
    public static GameplayPreset Default(){return GameplayPreset.Capture(SessionProfile.CreateMain(true),DefaultName);}
    public static string Encode(GameplayPreset p){p.Validate();return PresetScopes.Json().Serialize(p);}
    public static GameplayPreset Decode(string text){string kind=PresetScopes.Kind(text);GameplayPreset p;if(kind.Length==0){var old=ProfileStore.Decode(text);PlayerOptions.Normalize(old);p=GameplayPreset.Capture(old,old.Name);}else{if(kind!="gameplay")throw new InvalidDataException("此文件是开局预设，请在首页导入。");p=PresetScopes.Json().Deserialize<GameplayPreset>(text);}p.Validate();if(IsDefault(p.Name)&&!MatchesDefault(p))throw new InvalidDataException("Default 是内置只读配置，请使用其他名称。");return p;}
    public static bool MatchesDefault(GameplayPreset p){p.Validate();string before=p.Name;try{p.Name=DefaultName;return Encode(p)==Encode(Default());}finally{p.Name=before;}}
    public static GameplayPreset Load(string path){return Decode(File.ReadAllText(path,Encoding.UTF8));}
    public static void Save(string path,GameplayPreset p){if(IsDefault(p.Name))throw new InvalidDataException("Default 是内置只读配置，请先新建副本。");PresetScopes.Write(path,Encode(p));}
}
