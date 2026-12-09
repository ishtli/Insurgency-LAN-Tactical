using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Text;
using System.Text.RegularExpressions;

public sealed class AiWorkshopSources {
    public TheaterNode Br1Templates;
    public string SmgClass="pistol",MarksmanClass="sniper_rifle";
    public double Idle=180,Hearing=4000,Radio=3000,Reaction=0.4,AimSpeed=1000,ThrowSpeed=1000;
    public static readonly string[] AllIds={"3754471128","1494536195","2752265980"};
    public static IEnumerable<string> Required(SessionProfile p){if(p.Enabled("aiperception"))yield return AllIds[0];if(p.Enabled("br1loadout"))yield return AllIds[1];if(p.Enabled("tcebehavior"))yield return AllIds[2];}
    public static string[] Missing(SessionProfile p,LocalContent content){return Required(p).Where(id=>!content.WorkshopIds.Contains(id)||!content.Packages.ContainsKey(id)).ToArray();}
    static string Read(LocalContent content,string id,string path){
        List<string> files;if(!content.Packages.TryGetValue(id,out files))throw new IOException("请订阅并等待 Steam 下载完成："+id);
        foreach(string file in files.Where(s=>!Regex.IsMatch(s,@"_\d{3}\.vpk$",RegexOptions.IgnoreCase)))foreach(var entry in Vpk.Read(file))if(String.Equals(entry.Path.Replace('\\','/'),path,StringComparison.OrdinalIgnoreCase))return Vpk.ReadText(entry);
        throw new IOException("工坊文件缺少预期配置，请刷新下载或检查原作者更新："+id+" / "+path);
    }
    static double Clamp(double value,double low,double high){return Math.Max(low,Math.Min(high,value));}
    static double Number(Dictionary<string,double> values,string key){double value;if(!values.TryGetValue(key,out value)||Double.IsNaN(value)||Double.IsInfinity(value))throw new IOException("原作者配置中缺少预期 AI 参数："+key);return value;}
    public static AiWorkshopSources Load(SessionProfile p,LocalContent content){
        var missing=Missing(p,content);if(missing.Length>0)throw new IOException("请在 Steam 完成工坊订阅下载，再点击刷新下载："+String.Join("、",missing));var result=new AiWorkshopSources();
        if(p.Enabled("aiperception")){
            string text=Read(content,AllIds[0],"cfg/bots_hardcore.cfg");var values=new Dictionary<string,double>();foreach(Match m in Regex.Matches(text,@"(?m)^\s*([A-Za-z0-9_]+)\s+([-+]?[0-9.]+)\s*(?://.*)?$")){double value;if(Double.TryParse(m.Groups[2].Value,NumberStyles.Float,CultureInfo.InvariantCulture,out value))values[m.Groups[1].Value]=value;}
            result.Idle=Clamp(Number(values,"bot_vis_fov_idle_base"),160,180);result.Hearing=Clamp(Number(values,"bot_hearing_grenade_hearing_range"),3200,4000);result.Radio=Clamp(Number(values,"ins_bot_radio_range"),2300,3200);result.Reaction=Clamp(Number(values,"bot_attackdelay_base"),0.35,0.50);result.AimSpeed=Clamp(Number(values,"bot_aim_angularvelocity_base"),945,1000);
        }
        if(p.Enabled("armory35")){
            var explosives=TheaterNode.Parse(Read(content,"859127166","scripts/theaters/theater_35angrybots_base_weapon.theater")).Child("theater").Child("weapons").Child("weapon_grenade_base").Child("explosives");double speed;
            if(explosives==null||explosives.Child("GrenadeThrowSpeed")==null||!Double.TryParse(explosives.Child("GrenadeThrowSpeed").Value,NumberStyles.Float,CultureInfo.InvariantCulture,out speed)||Double.IsNaN(speed)||Double.IsInfinity(speed)||speed<600||speed>1200)throw new IOException("35AB 投掷初速定义已变化，需要核查适配。");result.ThrowSpeed=speed;
        }
        if(p.Enabled("br1loadout")){result.Br1Templates=TheaterNode.Parse(Read(content,AllIds[1],"scripts/theaters/theater_35angrybotsbr110p_modern_default.theater")).Child("theater").Child("player_templates");if(result.Br1Templates==null)throw new IOException("BR.1 工坊配装结构已变化，未使用不完整数据。");}
        if(p.Enabled("tcebehavior")){
            var weapons=TheaterNode.Parse(Read(content,AllIds[2],"scripts/theaters/act/act_weapons_insurgent.theater")).Child("theater").Child("weapons");result.SmgClass=weapons.Child("weapon_mp40").Child("weapon_class").Value;result.MarksmanClass=weapons.Child("weapon_mosin").Child("weapon_class").Value;
            if(result.SmgClass!="pistol"||result.MarksmanClass!="sniper_rifle")throw new IOException("TCE 原作者的武器分类已变化，需要重新核查适配。");
            if(!Read(content,AllIds[2],"scripts/playlists/tce/coop.playlist").Contains("ins_bot_attack_reload_ratio"))throw new IOException("TCE 缺少预期行为参数。");
        }return result;
    }
    public string Rules(){var b=new StringBuilder("// Numeric allowlist adapted from subscribed Workshop source files; no raw exec.\n");var values=new Dictionary<string,double>{{"idle",Idle},{"hearing",Hearing},{"radio",Radio},{"reaction",Reaction},{"aimspeed",AimSpeed}};foreach(var pair in values)b.AppendLine("sm_tactical_ai_source_"+pair.Key+" "+pair.Value.ToString("0.###",CultureInfo.InvariantCulture));b.AppendLine("sm_tactical_ai_throw_speed "+ThrowSpeed.ToString("0.###",CultureInfo.InvariantCulture));return b.ToString();}
    public string Primary(string template){var role=Br1Templates==null?null:Br1Templates.Child(template);var buy=role==null?null:role.Child("buy_order");if(buy==null)return null;string[] skip={"weapon_defib","weapon_kabar","weapon_makarov","weapon_1911","weapon_deagle","weapon_c4_ied","weapon_rpg7","weapon_f1","weapon_m67","weapon_m84","weapon_m18","weapon_molotov","weapon_anm14"};var gun=buy.Children.FirstOrDefault(n=>n.Name=="weapon"&&!skip.Contains(n.Value));return gun==null?null:gun.Value;}
}
