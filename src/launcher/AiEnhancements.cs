using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Text;

// Ordered KeyValues nodes: loadouts and squads deliberately contain repeated keys.
public sealed class TheaterNode {
    public string Name, Value;
    public List<TheaterNode> Children;
    public TheaterNode(string name,string value){Name=name;Value=value;}
    public TheaterNode(string name,params TheaterNode[] children){Name=name;Children=children.ToList();}
    public TheaterNode Child(string name){return Children==null?null:Children.FirstOrDefault(n=>String.Equals(n.Name,name,StringComparison.OrdinalIgnoreCase));}
    public TheaterNode Copy(){return Children==null?new TheaterNode(Name,Value):new TheaterNode(Name,Children.Select(n=>n.Copy()).ToArray());}
    public void Put(TheaterNode node){Children.RemoveAll(n=>String.Equals(n.Name,node.Name,StringComparison.OrdinalIgnoreCase));Children.Add(node);}
    public static TheaterNode Parse(string text){return new Reader(text).Read();}
    private sealed class Reader {
        readonly string text;int pos;
        public Reader(string value){if(value==null||value.Length>4194304)throw new InvalidDataException("Theater text too large");text=value;}
        string Token(){
            while(pos<text.Length){if(Char.IsWhiteSpace(text[pos])||text[pos]=='\ufeff'){pos++;continue;}
                if(pos+1<text.Length&&text[pos]=='/'&&text[pos+1]=='/'){while(pos<text.Length&&text[pos]!='\n')pos++;continue;}
                if(pos+1<text.Length&&text[pos]=='/'&&text[pos+1]=='*'){int end=text.IndexOf("*/",pos+2,StringComparison.Ordinal);if(end<0)throw new InvalidDataException("Unclosed theater comment");pos=end+2;continue;}break;}
            if(pos==text.Length)return null;char c=text[pos++];if(c=='{'||c=='}')return c.ToString();var b=new StringBuilder();
            if(c=='\"'){while(pos<text.Length){c=text[pos++];if(c=='\"')return b.ToString();if(c=='\\'&&pos<text.Length&&(text[pos]=='\"'||text[pos]=='\\'))c=text[pos++];b.Append(c);}throw new InvalidDataException("Unclosed theater string");}
            b.Append(c);while(pos<text.Length&&!Char.IsWhiteSpace(text[pos])&&text[pos]!='{'&&text[pos]!='}')b.Append(text[pos++]);return b.ToString();
        }
        List<TheaterNode> Nodes(bool nested,int depth){if(depth>48)throw new InvalidDataException("Theater nesting too deep");var list=new List<TheaterNode>();string name;
            while((name=Token())!=null){if(name=="}"){if(!nested)throw new InvalidDataException("Unexpected theater brace");return list;}string value=Token();if(value==null||value=="}")throw new InvalidDataException("Missing theater value");list.Add(value=="{"?new TheaterNode(name,Nodes(true,depth+1).ToArray()):new TheaterNode(name,value));}
            if(nested)throw new InvalidDataException("Unclosed theater block");return list;
        }
        public TheaterNode Read(){return new TheaterNode("",Nodes(false,0).ToArray());}
    }
    static string Q(string s){return "\""+s.Replace("\\","\\\\").Replace("\"","\\\"")+"\"";}
    void Write(StringBuilder b,int depth){string pad=new string('\t',depth);if(Children==null){b.AppendLine(pad+Q(Name)+" "+Q(Value));return;}if(Name.Length>0)b.AppendLine(pad+Q(Name)+"\n"+pad+"{");foreach(var n in Children)n.Write(b,Name.Length==0?depth:depth+1);if(Name.Length>0)b.AppendLine(pad+"}");}
    public override string ToString(){var b=new StringBuilder();Write(b,0);return b.ToString();}
}

public static class AiEnhancements {
    public static readonly string[] Names={"0 · 原版 AB 简单","1 · 原版 AB 普通","2 · 原版 AB 困难","3 · 原版 AB 极难","4 · 宽容枪法","5 · 轻压枪法","6 · 标准枪法","7 · 熟练枪法","8 · 精准枪法","9 · 高压枪法","10 · impossible"};
    public static readonly string[] Ids={"aiperception","br1loadout","tcebehavior"};
    public static bool TheaterEnabled(SessionProfile p){return p.Enabled("armory35")&&(p.Enabled("br1loadout")||(p.Enabled("tcebehavior")&&(p.Toggle("tcebehavior","closeSmg")||p.Toggle("tcebehavior","marksman"))));}
    public static readonly string[] TacticalNames={"0 · 新手","1 · 入门","2 · 简单","3 · 正常","4 · 略好","5 · 稍难","6 · 高级配合"};
    public static int[] TacticalChoices(int overall){return Enumerable.Range(4,7).ToArray();}
    public static string TacticalName(int internalLevel){return TacticalNames[Math.Max(0,Math.Min(6,internalLevel-4))];}
    public static int BotSupply(SessionProfile p){return p.EffectiveTacticalDifficulty>=4&&p.Enabled("br1loadout")?p.Number("br1loadout","supply"):p.Number("armory35","botSupply");}
    public static string Rules(SessionProfile p){var b=new StringBuilder();if(p.Enabled("armory35"))b.AppendLine("mp_theater_override codex_native");if(p.EffectiveTacticalDifficulty>=4&&TheaterEnabled(p))b.AppendLine("mp_theater_override codex_ai");
        b.AppendLine("mp_supply_token_bot_base "+BotSupply(p));
        if(!p.NeedsServer)return b.ToString();
        b.AppendLine("sv_cheats 0");
        b.AppendLine("sm_tactical_ai "+(p.Enabled("aiperception")?"1":"0"));
        b.AppendLine("sm_tactical_ai_preset "+p.Difficulty);b.AppendLine("sm_tactical_ai_tactics "+p.EffectiveTacticalDifficulty);b.AppendLine("ins_bot_difficulty "+Math.Min(p.Difficulty,3));
        b.AppendLine("sm_tactical_ai_original_theater \""+(p.Enabled("armory35")?"codex_native":p.Theater().Theater)+"\"");b.AppendLine("sm_tactical_ai_layer "+(TheaterEnabled(p)?"1":"0"));
        b.AppendLine("sm_tactical_ai_supply_base "+p.Value("armory35","botSupply"));b.AppendLine("sm_tactical_ai_supply_enhanced "+(p.Enabled("br1loadout")?p.Value("br1loadout","supply"):p.Value("armory35","botSupply")));b.AppendLine("sm_tactical_ai_supply_player "+p.Value("armory35","supply"));
        string[] mix=p.Value("br1loadout","grenadeMix").Split(':');
        b.AppendLine("sm_tactical_ai_flash_weight "+mix[0]);b.AppendLine("sm_tactical_ai_frag_weight "+mix[1]);
        b.AppendLine("sm_tactical_enemy_bullet_damage "+(p.Number("br1loadout","bulletDamage")/100.0).ToString("0.##",CultureInfo.InvariantCulture));
        b.AppendLine("sm_tactical_enemy_grenade_damage "+(p.Number("br1loadout","grenadeDamage")/100.0).ToString("0.##",CultureInfo.InvariantCulture));
        foreach(string key in new[]{"vision","hearing","communication","reaction","aim"})b.AppendLine("sm_tactical_ai_"+key+" "+p.Value("aiperception",key));
        b.AppendLine("sm_tactical_ai_fov_limit "+p.Value("aiperception","fov"));
        b.AppendLine("sm_tactical_tce "+(p.Enabled("tcebehavior")?"1":"0"));b.AppendLine("sm_tactical_ai_reload "+p.Value("tcebehavior","reload"));
        b.AppendLine("sm_tactical_ai_no_friendly_damage "+(p.Enabled("tcebehavior")&&p.Toggle("tcebehavior","noFriendlyDamage")?"1":"0"));b.AppendLine("sm_tactical_ai_protect_cache "+(p.Enabled("tcebehavior")&&p.Toggle("tcebehavior","protectCache")?"1":"0"));
        b.AppendLine("sm_tactical_ai_grenades "+(p.Enabled("tcebehavior")&&p.Toggle("tcebehavior","grenades")?"1":"0"));
        b.AppendLine("sm_tactical_ai_counterclear "+(p.Enabled("tcebehavior")&&p.Toggle("tcebehavior","counterclear")?"1":"0"));b.AppendLine("sm_tactical_ai_corner "+(p.Enabled("tcebehavior")&&p.Toggle("tcebehavior","corner")?"1":"0"));
        b.AppendLine("sm_tactical_ai_death_notice "+(p.Enabled("tcebehavior")&&p.Toggle("tcebehavior","deathNotice")?"1":"0"));b.AppendLine("sm_tactical_ai_flank "+(p.Enabled("tcebehavior")&&p.Toggle("tcebehavior","deathNotice")&&p.Toggle("tcebehavior","flank")?"1":"0"));b.AppendLine("sm_tactical_ai_death_radius "+p.Value("tcebehavior","deathRadius"));
        b.AppendLine("sm_tactical_ai_intel "+(p.Enabled("tcebehavior")&&p.Toggle("tcebehavior","awareness")?"1":"0"));b.AppendLine("sm_tactical_ai_intel_metres "+p.Value("tcebehavior","shareMetres"));b.AppendLine("sm_tactical_ai_shot_metres "+p.Value("tcebehavior","shotMetres"));b.AppendLine("sm_tactical_ai_intel_seconds "+p.Value("tcebehavior","intelSeconds"));
        b.AppendLine("sm_tactical_ai_prediction "+(p.Enabled("tcebehavior")&&p.Toggle("tcebehavior","prediction")?"1":"0"));b.AppendLine("sm_tactical_ai_prediction_seconds "+(p.Number("tcebehavior","predictionMs")/1000.0).ToString("0.###",CultureInfo.InvariantCulture));b.AppendLine("sm_tactical_ai_elite_aim "+(p.Enabled("tcebehavior")&&p.Toggle("tcebehavior","eliteAim")?"1":"0"));
        b.AppendLine("sm_tactical_ai_near_clear "+(p.Enabled("tcebehavior")&&p.Toggle("tcebehavior","nearClear")?"1":"0"));b.AppendLine("sm_tactical_ai_footstep_metres "+p.Value("tcebehavior","footstepMetres"));b.AppendLine("sm_tactical_ai_memory_seconds "+p.Value("tcebehavior","memorySeconds"));
        b.AppendLine("sm_tactical_ai_defensive_cover "+(p.Enabled("tcebehavior")&&p.Toggle("tcebehavior","defensiveCover")?"1":"0"));b.AppendLine("sm_tactical_ai_cover_radius "+p.Value("tcebehavior","coverRadius"));b.AppendLine("sm_tactical_ai_cover_hold "+(p.Number("tcebehavior","coverHoldMs")/1000.0).ToString("0.###",CultureInfo.InvariantCulture));b.AppendLine("sm_tactical_ai_no_sprint "+(p.Enabled("tcebehavior")&&p.Toggle("tcebehavior","noSprint")?"1":"0"));b.AppendLine("sm_tactical_ai_fast_vision "+(p.Enabled("tcebehavior")&&p.Toggle("tcebehavior","fastVision")?"1":"0"));
        foreach(string key in new[]{"closeExact","teamExposure","teamNades"}){string suffix=key=="closeExact"?"close_exact":key=="teamExposure"?"team_exposure":"team_nades";b.AppendLine("sm_tactical_ai_"+suffix+" "+(p.Enabled("tcebehavior")&&p.Toggle("tcebehavior",key)?"1":"0"));}
        b.AppendLine("sm_tactical_ai_close_exact_metres "+p.Value("tcebehavior","closeExactMetres"));
        b.AppendLine("exec codex_ai_sources.cfg\nexec codex_live_ai.cfg");return b.ToString();
    }
    static string PublicTheater(SessionProfile p){return p.Theater().Theater;}
    public static void Install(string root,SessionProfile p,LocalContent content){
        string dir=LanSession.SessionDir(root),owner=Path.Combine(dir,"owner.txt");
        if(!File.Exists(owner)||File.ReadAllText(owner)!="InsurgencyLocalLan-v1")throw new IOException("AI 配置目录不属于本启动器。");
        var sources=AiWorkshopSources.Load(p,content);File.WriteAllText(Path.Combine(dir,@"cfg\codex_ai_sources.cfg"),sources.Rules(),Encoding.ASCII);File.WriteAllText(Path.Combine(dir,@"cfg\codex_live_ai.cfg"),"// Current room vote overrides; cleared by the launcher.\n",Encoding.ASCII);
        if(!p.Enabled("armory35"))return;
        List<string> paths;if(!content.Packages.TryGetValue("859127166",out paths))throw new IOException("AI 配装需要 35AB 公开资源。");
        var entries=new Dictionary<string,VpkEntry>(StringComparer.OrdinalIgnoreCase);
        foreach(string file in paths.Where(s=>s.EndsWith("_dir.vpk",StringComparison.OrdinalIgnoreCase)||(!s.EndsWith("_dir.vpk",StringComparison.OrdinalIgnoreCase)&&!System.Text.RegularExpressions.Regex.IsMatch(s,@"_\d{3}\.vpk$"))))foreach(var e in Vpk.Read(file))if(e.Path.StartsWith("scripts/theaters/",StringComparison.OrdinalIgnoreCase)&&e.Path.EndsWith(".theater",StringComparison.OrdinalIgnoreCase))entries[Path.GetFileName(e.Path)]=e;
        var archive=new PublicTheaters(entries);string original=PublicTheater(p);var body=archive.Read(original+".theater").Child("theater");var checkpoint=archive.Read(original+"_checkpoint.theater").Child("theater");
        if(body==null||body.Child("player_templates")==null||checkpoint==null||checkpoint.Child("teams")==null)throw new IOException("35AB 剧本结构不符合预期，未生成不完整的 AI 配装。");
        body=body.Copy();checkpoint=checkpoint.Copy();
        // Start from the non-medical Workshop theater. Copy only the bomber and
        // enemy squad selection; never import the medical security roster.
        if(p.Enabled("bomber")){
            string bomber=original.Replace("_modern_default","_modern_medicbomber_default");
            var bomberBody=archive.Read(bomber+".theater").Child("theater");var bomberCheckpoint=archive.Read(bomber+"_checkpoint.theater").Child("theater");
            var roles=bomberBody==null?null:bomberBody.Child("player_templates");var enemyTeams=bomberCheckpoint==null?null:bomberCheckpoint.Child("teams");
            var role=roles==null?null:roles.Child("template_coop_bomber");var enemy=enemyTeams==null?null:enemyTeams.Child("insurgents");
            if(role==null||enemy==null)throw new IOException("35AB 缺少自爆兵模板。");
            body.Child("player_templates").Put(role.Copy());
            checkpoint.Child("teams").Put(enemy.Copy());
        }
        string folder=Path.Combine(dir,@"scripts\theaters");if(Directory.Exists(folder)&&(File.GetAttributes(folder)&FileAttributes.ReparsePoint)!=0)throw new IOException("AI 剧本目录不能是链接。");Directory.CreateDirectory(folder);
        var nativeTemplates=new TheaterNode("player_templates",body.Child("player_templates").Children.Where(n=>n.Name=="template_coop_bomber").Select(n=>n.Copy()).ToArray());
        string native="// Non-medical 35AB baseline; original AI behavior and optional bomber.\n\"#base\" \""+original+"_checkpoint.theater\"\n"+new TheaterNode("theater",nativeTemplates,new TheaterNode("teams",checkpoint.Child("teams").Child("insurgents").Copy()));
        foreach(string name in new[]{"codex_native.theater","codex_native_checkpoint.theater","codex_native_coop_shared.theater"})File.WriteAllText(Path.Combine(folder,name),native,new UTF8Encoding(false));
        if(TheaterEnabled(p)){string text=BuildTheater(p,original,body,checkpoint,archive.Weapons(),sources,archive.Equipment());foreach(string name in new[]{"codex_ai.theater","codex_ai_checkpoint.theater","codex_ai_coop_shared.theater"})File.WriteAllText(Path.Combine(folder,name),text,new UTF8Encoding(false));}
    }
    sealed class PublicTheaters {
        readonly Dictionary<string,VpkEntry> entries;readonly Dictionary<string,TheaterNode> parsed=new Dictionary<string,TheaterNode>(StringComparer.OrdinalIgnoreCase);
        public PublicTheaters(Dictionary<string,VpkEntry> value){entries=value;}
        public TheaterNode Read(string name){TheaterNode node;if(parsed.TryGetValue(name,out node))return node;VpkEntry e;if(!entries.TryGetValue(name,out e))throw new IOException("35AB 缺少剧本文件："+name);node=TheaterNode.Parse(Vpk.ReadText(e));parsed[name]=node;return node;}
        public Dictionary<string,TheaterNode> Weapons(){var list=new Dictionary<string,TheaterNode>(StringComparer.OrdinalIgnoreCase);foreach(string name in new[]{"theater_35angrybots_default_weapon.theater","theater_35angrybots_modern_custom_weapon.theater"}){var t=Read(name).Child("theater");var weapons=t==null?null:t.Child("weapons");if(weapons!=null)foreach(var n in weapons.Children)list[n.Name]=n;}return list;}
        public Dictionary<string,TheaterNode> Equipment(){var list=new Dictionary<string,TheaterNode>(StringComparer.OrdinalIgnoreCase);foreach(string file in new[]{"base_weapon","default_weapon","custom_weapon","modern_custom_weapon","base_weapon_upgrades","default_weapon_upgrades","modern_default_weapon_upgrades","default_gear"}){var theater=Read("theater_35angrybots_"+file+".theater").Child("theater");foreach(string category in new[]{"weapons","weapon_upgrades","player_gear"}){var group=theater.Child(category);if(group!=null)foreach(var item in group.Children)list[(category=="weapons"?"weapon":category=="weapon_upgrades"?"weapon_upgrade":"gear")+"/"+item.Name]=item;}}return list;}
    }
    static bool Throwable(string name){return new[]{"weapon_f1","weapon_m67","weapon_m84","weapon_m18","weapon_molotov","weapon_anm14","weapon_m18_impact"}.Contains(name);}
    static bool Primary(string name){return name.StartsWith("weapon_",StringComparison.Ordinal)&&!Throwable(name)&&!new[]{"weapon_kabar","weapon_defib","weapon_makarov","weapon_1911","weapon_deagle","weapon_c4_ied","weapon_rpg7"}.Contains(name);}
    // Native loadouts keep only two grenade types. A third type silently replaces
    // the frag slot; keep flash + frag and spend extra slots on their ammunition.
    internal static IEnumerable<string> Grenades(string name,int total,string ratio){
        if(name.Contains("bomber")||total<=0)yield break;
        string[] parts=ratio.Split(':');int flash=Int32.Parse(parts[0],CultureInfo.InvariantCulture),frag=Int32.Parse(parts[1],CultureInfo.InvariantCulture);
        // Finite slots round to the nearest attainable mix, retaining both types
        // when at least two slots are available. Purchase the preferred type first.
        int flashes=(int)Math.Round(total*(double)flash/(flash+frag),MidpointRounding.AwayFromZero);
        if(total>=2)flashes=Math.Max(1,Math.Min(total-1,flashes));
        int frags=total-flashes;
        for(int n=0;n<total;n++){
            bool chooseFlash=flash>frag?flashes>0:(frags==0);
            // After the first preferred item, secure the other inventory slot.
            if(n==1)chooseFlash=flash<=frag&&flashes>0;
            if(chooseFlash){flashes--;yield return "weapon_m84";}else{frags--;yield return "weapon_f1";}
        }
    }
    static int EquipmentCost(string kind,string name,Dictionary<string,TheaterNode> equipment,int depth=0){
        TheaterNode item;if(depth>16||!equipment.TryGetValue(kind+"/"+name,out item))throw new InvalidDataException("35AB 装备点数定义缺失："+name);
        var cost=item.Child(kind=="weapon_upgrade"?"upgrade_cost":kind=="gear"?"gear_cost":"weapon_cost");int value;
        if(cost!=null&&Int32.TryParse(cost.Value,out value)&&value>=0&&value<=100)return value;
        var parent=item.Child("import");if(parent!=null)return EquipmentCost(kind,parent.Value,equipment,depth+1);
        throw new InvalidDataException("35AB 装备点数无法确认："+name);
    }
    static List<TheaterNode> BudgetOrder(List<TheaterNode> order,int budget,Dictionary<string,TheaterNode> equipment){
        var result=new List<TheaterNode>();bool gun=false,carrier=false;
        foreach(var item in order){if(item.Name=="weapon_upgrade"&&!gun)continue;if(item.Name=="weapon"&&Throwable(item.Value)&&!carrier)continue;int cost=EquipmentCost(item.Name,item.Value,equipment);if(cost>budget)continue;budget-=cost;result.Add(item);if(item.Name=="gear"&&item.Value.Contains("carrier"))carrier=true;if(item.Name=="weapon"&&Primary(item.Value))gun=true;}return result;
    }
    static TheaterNode BuddyTeam(SessionProfile p,TheaterNode originalTemplates,TheaterNode checkpoint,TheaterNode generated,Dictionary<string,TheaterNode> equipment){
        var security=checkpoint.Child("teams").Child("security").Copy();var squads=security.Child("squads");
        if(squads==null)throw new InvalidDataException("35AB security squad list missing");
        var names=new Dictionary<string,string>(StringComparer.OrdinalIgnoreCase);
        foreach(var squad in squads.Children)foreach(var slot in squad.Children){
            if(slot.Value==null||names.ContainsKey(slot.Value))continue;
            var original=originalTemplates.Child(slot.Value);if(original==null)throw new InvalidDataException("35AB security template missing: "+slot.Value);
            var role=original.Copy();role.Name="codex_buddy_"+original.Name;var buy=role.Child("buy_order");var allowed=role.Child("allowed_items");
            if(buy==null||allowed==null)throw new InvalidDataException("35AB security loadout incomplete: "+slot.Value);
            var carrier=buy.Children.FirstOrDefault(n=>n.Name=="gear"&&n.Value.Contains("carrier"));
            var armor=buy.Children.FirstOrDefault(n=>n.Name=="gear"&&n.Value.Contains("armor"));
            if(carrier==null||armor==null)throw new InvalidDataException("35AB security carrier or armor missing: "+slot.Value);
            var ordered=new List<TheaterNode>{carrier.Copy()};
            foreach(string grenade in new[]{"weapon_m67","weapon_m84","weapon_m67","weapon_m67"})ordered.Add(new TheaterNode("weapon",grenade));
            ordered.Add(armor.Copy());
            foreach(var item in buy.Children)if(item!=carrier&&item!=armor&&!(item.Name=="weapon"&&(Throwable(item.Value)||item.Value=="weapon_defib"||item.Value=="weapon_healthkit")))ordered.Add(item.Copy());
            buy.Children=BudgetOrder(ordered,p.Number("armory35","supply"),equipment);allowed.Children.RemoveAll(n=>n.Name=="weapon"&&(n.Value=="weapon_defib"||n.Value=="weapon_m18_impact"||n.Value=="weapon_healthkit"));
            foreach(string grenade in new[]{"weapon_m84","weapon_m67"})if(!allowed.Children.Any(n=>n.Name=="weapon"&&n.Value==grenade))allowed.Children.Add(new TheaterNode("weapon",grenade));
            names[slot.Value]=role.Name;generated.Children.Add(role);
        }
        foreach(var squad in squads.Children)foreach(var slot in squad.Children)if(slot.Value!=null&&names.ContainsKey(slot.Value))slot.Value=names[slot.Value];
        return security;
    }
    public static string BuildTheater(SessionProfile p,string original,TheaterNode body,TheaterNode checkpoint,Dictionary<string,TheaterNode> weapons,AiWorkshopSources sources,Dictionary<string,TheaterNode> equipment){
        var templates=new TheaterNode("player_templates");var addedWeapons=new TheaterNode("weapons");var originalTemplates=body.Child("player_templates");
        var selected=originalTemplates.Children.Where(n=>n.Name.StartsWith("template_coop_",StringComparison.Ordinal)).Select(n=>n.Copy()).ToList();
        if(p.Enabled("br1loadout")){var shotgun=selected.Single(n=>n.Name=="template_coop_submachinegunner").Copy();shotgun.Name="template_coop_shotgunner";shotgun.Put(new TheaterNode("print_name","#Squad_Cell_Shotgunner"));selected.Add(shotgun);}
        var names=new Dictionary<string,string>();
        foreach(var n in selected){string old=n.Name;n.Name="codex_"+old;names[old]=n.Name;n.Put(new TheaterNode("team","insurgents"));var buy=n.Child("buy_order");if(buy==null)throw new InvalidDataException("Enemy loadout missing");
            if(p.Enabled("br1loadout")){
                string gun=sources.Primary(old);if(gun!=null&&!weapons.ContainsKey(gun))throw new IOException("35AB 缺少配装武器："+gun);
                var items=buy.Children.Where(x=>x.Name=="gear").Select(x=>x.Copy()).ToList();
                if(gun==null){var item=buy.Children.FirstOrDefault(x=>x.Name=="weapon"&&Primary(x.Value));if(item!=null)gun=item.Value;}
                if(gun!=null)items.Add(new TheaterNode("weapon",gun));
                // Prioritize finite native grenade supply before optional upgrades.
                foreach(string grenade in Grenades(old,p.Number("br1loadout","grenades"),p.Value("br1loadout","grenadeMix")))items.Add(new TheaterNode("weapon",grenade));
                if(p.Toggle("br1loadout","quickReload")&&gun!=null)items.Add(new TheaterNode("weapon_upgrade","perk_quick_reload"));
                if(p.Toggle("br1loadout","sling")&&gun!=null)items.Add(new TheaterNode("weapon_upgrade","perk_tactical_sling"));
                items.Add(new TheaterNode("weapon","weapon_kabar"));
                foreach(var item in buy.Children.Where(x=>x.Name=="weapon"&&(x.Value=="weapon_rpg7"||x.Value=="weapon_c4_ied"||x.Value=="weapon_deagle")))items.Add(item.Copy());
                buy.Children=items;n.Put(new TheaterNode("allowed_items",items.Where(x=>x.Name=="weapon"||x.Name=="weapon_upgrade").Select(x=>x.Copy()).ToArray()));
            }
            if(p.Enabled("tcebehavior")){
                foreach(var item in buy.Children.Where(x=>x.Name=="weapon").ToArray()){
                    bool close=p.Toggle("tcebehavior","closeSmg")&&new[]{"weapon_mac10","weapon_spectre","weapon_mp40","weapon_mp5k","weapon_mp5"}.Contains(item.Value);
                    bool sniper=p.Toggle("tcebehavior","marksman")&&old=="template_coop_sharpshooter"&&Primary(item.Value);if(!close&&!sniper)continue;
                    string originalGun=item.Value,copyName="weapon_codex_ai_"+originalGun.Substring(7);TheaterNode definition;
                    if(!weapons.TryGetValue(originalGun,out definition))throw new IOException("35AB 缺少 AI 行为武器："+originalGun);
                    if(addedWeapons.Child(copyName)==null){var copy=definition.Copy();copy.Name=copyName;copy.Put(new TheaterNode("weapon_class",close?sources.SmgClass:sources.MarksmanClass));addedWeapons.Children.Add(copy);}
                    item.Value=copyName;foreach(var allowed in n.Child("allowed_items").Children.Where(x=>x.Name=="weapon"&&x.Value==originalGun))allowed.Value=copyName;
                }
            }
            templates.Children.Add(n);
        }
        var insurgents=checkpoint.Child("teams").Child("insurgents").Copy();var squads=insurgents.Child("squads");int cell=0;
        foreach(var squad in squads.Children){bool shotgun=false;foreach(var slot in squad.Children){if(slot.Value!=null&&names.ContainsKey(slot.Value)){if(p.Enabled("br1loadout")&&!shotgun&&slot.Value=="template_coop_fighter"&&cell%2==1){slot.Value=names["template_coop_shotgunner"];shotgun=true;}else slot.Value=names[slot.Value];}}cell++;}
        var security=BuddyTeam(p,originalTemplates,checkpoint,templates,equipment);
        var patch=new TheaterNode("theater",templates,new TheaterNode("teams",security,insurgents));if(addedWeapons.Children.Count>0)patch.Children.Insert(0,addedWeapons);
        return "// Generated local AI layer; public 35AB assets only. BR.1 loadout / TCE classification references.\n\"#base\" \""+original+"_checkpoint.theater\"\n"+patch;
    }
}



