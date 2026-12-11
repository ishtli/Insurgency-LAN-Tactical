using System;
using System.Linq;

// Player-facing policy sits above the complete developer configuration model.
// Hidden knobs remain available to source/test tools; launcher profiles always
// normalize them together so they cannot silently undermine difficulty presets.
public static class PlayerOptions {
    public static readonly string[] Required={"armory35","aiperception","br1loadout","tcebehavior","healthkit","bomber"};
    public static bool Mandatory(string id){return Required.Contains(id);}
    public static bool Editable(string id,string key){
        if(id=="armory35")return key=="supply";
        if(id=="br1loadout")return key=="supply"||key=="grenadeMix"||key=="bulletDamage"||key=="grenadeDamage";
        if(id=="hud")return key!="refreshMs";
        if(id=="feedback"||id=="stage"||id=="objectives")return true;
        if(id=="botvote")return key!="autoMenu";
        return false;
    }
    public static void Normalize(SessionProfile profile){
        foreach(var spec in ModuleSpec.All){var state=profile.Module(spec.Id);if(Mandatory(spec.Id))state.Enabled=true;
            foreach(var setting in spec.Settings)if(!Editable(spec.Id,setting.Key))state.Options[setting.Key]=setting.Default;
        }
    }
    public static string Overview(string id){
        if(id=="armory35")return "固定使用 35AB 现代装备。玩家与友军共用我方装备点数，默认 25 点，可在玩法配置中调整；敌军使用独立装备预算。人数与难度在首页选择。";
        if(id=="healthkit")return "必需医疗支持：正常投掷或近投后，在范围内治疗自己和队友。使用原作者行为；不含除颤器，也没有右键瞬间自疗。";
        if(id=="bomber")return "自爆兵是固定玩法的一部分。其配装和行为由整套规则控制，无需单独调整。";
        if(AiEnhancements.Ids.Contains(id))return "战术 AI 的必需依赖。视野、听觉、记忆、协作、投掷和补给统一配置，避免单独开关导致冲突。\r\n\r\n首页难度 0–3 使用原版 AB；4–10 使用完整战术体系，本版只重新调整枪法和反应，保留战术能力。敌方 4–6 档对应友军 4 档，7–10 档对应友军 5–8 档。友军优先跟随、看守后方和持枪掩护。";
        if(id=="replay")return "在首页打开“记录游玩日志”即可。记录受击、复活与失败重试、角色状态、AI 决策、投掷出手和爆炸，以及敌方射击抽样。\r\n\r\n打完后到“日志 / 复盘”导出同局复盘包，无需实时监控。";
        return ModuleSpec.Find(id).Description;
    }
}
