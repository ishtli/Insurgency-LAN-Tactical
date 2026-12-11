using System;
using System.Collections.Generic;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Text;
using System.Web.Script.Serialization;

public sealed class SettingSpec {
    public string Key, Label, Description, Default;
    public string[] Values, Captions;
    public int Min, Max;
    public string Kind;
    public static SettingSpec Number(string key,string label,int value,int min,int max,string note) {
        return new SettingSpec {Key=key,Label=label,Default=value.ToString(CultureInfo.InvariantCulture),Min=min,Max=max,Kind="number",Description=note};
    }
    public static SettingSpec Choice(string key,string label,string value,string[] values,string[] captions,string note) {
        return new SettingSpec {Key=key,Label=label,Default=value,Values=values,Captions=captions,Kind="choice",Description=note};
    }
    public static SettingSpec Toggle(string key,string label,bool value,string note) {
        return new SettingSpec {Key=key,Label=label,Default=value?"1":"0",Kind="toggle",Description=note};
    }
    public static SettingSpec CountChoice(string key,string label,int value,int max,string note) {
        string[] values=Enumerable.Range(0,max+1).Select(n=>n.ToString(CultureInfo.InvariantCulture)).ToArray();
        return Choice(key,label,value.ToString(CultureInfo.InvariantCulture),values,values.Select(v=>v+" 次").ToArray(),note);
    }
    public bool Valid(string value) {
        if(Kind=="toggle")return value=="0"||value=="1";
        if(Kind=="choice")return Values.Contains(value);
        int n;return Int32.TryParse(value,NumberStyles.None,CultureInfo.InvariantCulture,out n)&&n>=Min&&n<=Max;
    }
}

public sealed class ModuleSpec {
    public string Id, Name, Version, Source, WorkshopId, Description, Evidence;
    public bool ServerPlugin, DefaultEnabled;
    public SettingSpec[] Settings;
    public override string ToString(){return Name;}
    public static readonly ModuleSpec[] All={
        new ModuleSpec {Id="armory35",Name="35AB · 现代武器",Version="工坊公开版 · 859127166",WorkshopId="859127166",Source="https://steamcommunity.com/sharedfiles/filedetails/?id=859127166",DefaultEnabled=true,
            Description="AgentDelta 的 The Armory: Expanded - 35 Angry Bots Version。公开资源包中含 CCSG 使用的 12 人现代医护／自爆兵剧本。本版固定启用并检测原作者依赖。",
            Evidence="剧本名称与 CCSG 公开查询一致；服务器私人插件配置未公开，不能视为完整克隆。",
            Settings=new[]{SettingSpec.Choice("slots","剧本人数容量","12",new[]{"8","12"},new[]{"8 人剧本","12 人剧本 · CCSG 同款容量"},"这是装备职业槽位容量；人类人数和敌人数在开局页独立设置。"),SettingSpec.Number("supply","玩家装备点数",25,0,100,"CCSG 实际加入时显示 25 点；玩家与友军 Bot 按这个数值配给。"),SettingSpec.Number("botSupply","敌人装备点数",18,0,100,"原版 0–3 档的敌人补给；友军出生后单独按玩家点数调整。")}},
        new ModuleSpec {Id="aiperception",Name="AI · 4–10 档感知增强",Version="读取工坊配置 · 0–3 保留原版",WorkshopId="3754471128",Source="https://steamcommunity.com/sharedfiles/filedetails/?id=3754471128",DefaultEnabled=true,ServerPlugin=true,
            Description="开局页与投票统一选择 0–10。0–3 使用原版 AB AI；4–10 以原版最高难度 3 为基础逐步增强，10 最强。敌人数独立；4–10 共用完整感知与战术能力，4–9 逐档放宽枪法、投掷精度和前压节奏；10 为 impossible。",
            Evidence="已读取原始配置并核对本机 cvar；保持原生视线、遮挡、伤害和血量，不打开 sv_cheats。通用感知参数也影响 AI 队友；友军还接收玩家实际视线与近距听声的短时位置快照。",
            Settings=new[]{SettingSpec.Toggle("vision","改善视野与辨认",true,"只在难度 4–10 启用；遵守原生遮挡检测，暗处识别仍需时间。"),SettingSpec.Choice("fov","加强档快速警戒视野","120",new[]{"100","110","120"},new[]{"100° · 快速警戒","110° · 较宽警戒","120° · 宽域警戒"},"4–10 使用相同角度快速识别实际可见的胸部或头部；受烟雾和闪光影响。0–3 保留原版。"),SettingSpec.Toggle("hearing","脚步感知 / 合理听声",true,"按实际声音、距离和遮挡估计位置；高档可朝声音方向预瞄，安静时不随机扫头。"),SettingSpec.Toggle("communication","队友通报 / 无线电",true,"原生无线电按距离和遮挡衰减；4–10 档可另开全队暴露情报共享。"),SettingSpec.Toggle("reaction","降低开火延迟 / 加强压制",true,"4–9 逐步放宽开火响应和压制节奏；10 使用本版最强执行档。发现、瞄准、掏枪和真实武器射速仍另计。"),SettingSpec.Toggle("aim","枪法与目标跟踪",true,"4–9 逐步增加瞄准误差与跟踪延迟；10 使用本版最强执行档，保留真实子弹与散布。")}},
        new ModuleSpec {Id="br1loadout",Name="BR.1 · 敌方战术配装",Version="读取工坊配装 · 本地适配",WorkshopId="1494536195",Source="https://steamcommunity.com/sharedfiles/filedetails/?id=1494536195",DefaultEnabled=true,
            Description="基于公开 35AB 的敌方配装层：补充霰弹枪兵、Spectre / Galil SAR / L1A1 等已有武器，并给突击角色配闪光和破片。安全阵营沿用原职业槽位，默认购买顺序优先投掷物与护甲。",
            Evidence="使用现有 35AB 素材；借鉴 BR.1 快速换弹、切枪及敌方配装。不引入其除颤器、护甲抗性或全局引信改动。切换配装需重新开局。",
            Settings=new[]{SettingSpec.Number("supply","敌人配装点数",32,24,60,"加强档敌人补给，默认 32；友军出生后单独调整为玩家点数。"),SettingSpec.Number("grenades","每名敌人投掷物目标上限",4,1,6,"普通敌人携带闪光与破片，避免第三种投掷物挤占原生装备槽。实际数量受装备容量和点数约束。"),SettingSpec.Number("flashes","敌人闪光弹目标数量",2,1,3,"给非自爆兵配两枚闪光，再保留破片等装备；受总投掷物上限、装备容量和点数约束。"),SettingSpec.Toggle("quickReload","敌人快速换弹配件",true,"复用 35AB 已有快速换弹升级。"),SettingSpec.Toggle("sling","敌人战术枪带",true,"复用 35AB 已有切枪升级。"),SettingSpec.Choice("grenadeMix","敌方闪光弹 : 手雷使用比例","3:4",new[]{"1:1","3:4","4:3","1:2","2:1"},new[]{"1 : 1 · 各半","3 : 4 · 默认，手雷略多","4 : 3 · 闪光略多","1 : 2 · 手雷更多","2 : 1 · 闪光更多"},"顺序为闪光弹 : 手雷。默认约 43% 闪光、57% 手雷；两种均有弹药且可安全投掷时按比例选择。否则回退可用种类，保留避伤、弹道与出手频率；友军不变。"),SettingSpec.Number("bulletDamage","敌方子弹伤害（%）",100,0,100,"100% 为原伤害，50% 为一半。只调整敌方 Bot 对玩家及友军的子弹伤害；不改变枪法、反应或射速。"),SettingSpec.Number("grenadeDamage","敌方手雷伤害（%）",50,0,100,"默认 50%；0% 无伤害，最高 100%。只调整敌方 M67 / F1 破片雷对玩家及友军的爆炸伤害；不影响闪光效果、火箭、自爆兵或任务目标。")}},
        new ModuleSpec {Id="tcebehavior",Name="TCE · 接敌与战斗行为",Version="读取工坊行为定义 · 本地适配",WorkshopId="2752265980",Source="https://steamcommunity.com/sharedfiles/filedetails/?id=2752265980",DefaultEnabled=true,ServerPlugin=true,
            Description="复用 TCE 的武器分类思路，让敌方冲锋枪更倾向近距接敌、精确射手使用狙击武器行为；调整换弹、寻找掩体和投掷节奏；加入本项目的暴露情报共享、投掷支援、分段侧移、阵亡通报和局部侧路规划。",
            Evidence="已读取 TCE 的 theater 和 playlist；仅迁移与当前 35AB 匹配的思路，不加载 TCE 整套玩家职业、武器或护甲。新增切角、阵亡学习和局部绕行为本项目源码；分类效果及实战配合仍需本机体验验证。",
            Settings=new[]{SettingSpec.Toggle("closeExact","加强档近距听声精确定位",true,"仅在 Bot 实际听到脚步后，记录该声音发生时的精确位置；停止出声后只保留快照。"),SettingSpec.Number("closeExactMetres","近距精确听声范围（约米）",20,5,30,"仍须通过音量、距离和遮挡的听觉检查；不会持续读取安静玩家的位置。"),SettingSpec.Toggle("teamExposure","加强档全队共享暴露位置",true,"目视、实际听到的枪声及近距脚步快照向敌方全队通报；需要感知模块的队友通报与情报预瞄。"),SettingSpec.Toggle("teamNades","加强档交火小组投掷支援",true,"一名队友目视并实际开枪后，最多安排两名有真实投掷物的队友支援；优先掩体后准备，保留弹道及友军安全检查。"),SettingSpec.Toggle("closeSmg","冲锋枪敌人近距离接敌",true,"为敌人生成独立武器定义，借用原生手枪类接敌距离；玩家同款武器保留。重新开局生效。"),SettingSpec.Toggle("marksman","精确射手使用狙击行为",true,"精确射手的独立武器定义采用 sniper_rifle 分类，沿用原生瞄准与交战逻辑。重新开局生效。"),SettingSpec.Number("reload","换弹时剩余弹药百分比",30,10,40,"借鉴 TCE 的 30% 换弹阈值。"),SettingSpec.Toggle("grenades","适度加强投掷物使用",true,"4–10 共用当前 10 档的投掷节奏和范围；弹药与引信沿用原生。"),SettingSpec.Toggle("counterclear","主动投掷反清",true,"仅对真实脚步和目视、枪声或脚步形成的近期快照使用已有闪光 / 破片雷；按距离、弹道、队友间隔判断，原生动画消耗弹药。"),SettingSpec.Toggle("corner","分段切角（原生朝向）",true,"保留分段侧移与停顿，朝向交给原生 AI；不再强制转向墙沿。碰撞、落差、战斗或超时交还原生寻路。"),SettingSpec.Toggle("awareness","暴露位置共享 / 情报预瞄",true,"确认目视后向发现者附近队友共享位置快照；枪声向合理听程传播。按报告预瞄及开火，安静隐蔽后不持续跟踪。"),SettingSpec.Number("shareMetres","目视共享范围上限（约米）",30,20,30,"4–10 均使用所设上限；关闭全队共享后按此半径通报。"),SettingSpec.Number("shotMetres","枪声听程上限（约米）",150,50,300,"再按实际声音音量、消音和遮挡减弱；缺少声音元数据时按所设最大听程回退，可缩小此上限。"),SettingSpec.Number("intelSeconds","基础位置快照保留（秒）",3,1,6,"4–10 统一采用基础值与高档记忆目标中的较大值。没有新报告就不更新真实位置，超时清除。"),SettingSpec.Toggle("prediction","4–10 档分档移动预判",true,"只根据两次以上目视 / 枪声快照估计横向移动；位置推算限时、限距并检查墙体，失去情报后不继续读玩家位置。"),SettingSpec.Number("predictionMs","预判时间上限（毫秒）",350,100,700,"4–9 逐档减小瞄准预判权重，10 保留现有预判；另受此时间上限和位移限制，没有新报告就不更新真实位置。"),SettingSpec.Toggle("eliteAim","4–10 档分档瞄准控制",true,"新鲜报告下对原生交火补充瞄准，同步真实开火视角、分档压枪、收步射击并加强短连发。4–9 逐档放宽瞄准误差、反应与连发间隔；10 保留 0.9.2 枪法参数，真实弹药、散布和伤害生效。"),SettingSpec.Toggle("nearClear","加强档近距听声先反清",true,"听到近处声音时先短暂停步、预瞄并优先尝试已有闪光 / 手雷，再谨慎推进；近处直接对视仍可自卫还击。投不出去会超时退回，不会凭空补雷。"),SettingSpec.Number("footstepMetres","高档响亮脚步听程（约米）",30,17,50,"4–10 使用同一听程；音量较低和墙体遮挡仍缩短范围，未启用近距精确定位时保留误差。"),SettingSpec.Number("memorySeconds","高档位置 / 听觉记忆目标（秒）",6,3,12,"4–10 统一保留目视 / 枪声和脚步记忆，默认 6 秒；不缩短更长的基础记忆。静音换位不会更新旧位置。"),SettingSpec.Toggle("defensiveCover","加强档掩体 / 避火优先",true,"受直射威胁时先找附近遮蔽物、侧移脱线；掩体后短暂探身或反清，移动中仍可还击。找不到安全路线时才就地稳枪。自爆兵不受此控制。"),SettingSpec.Number("coverRadius","附近掩体搜索范围",224,96,320,"Source 单位；只选可走、能挡住已知射线的近处位置，检查头部 / 胸部及肩部。保留原生碰撞和材质穿透。"),SettingSpec.Number("coverHoldMs","掩体后停留基准（毫秒）",1200,600,3000,"压制未结束时继续隐蔽；没有持续来火才短暂探身约 0.6 秒。"),SettingSpec.Toggle("noSprint","加强档禁用普通 AI 冲刺",true,"敌军及近处友军正常移动；友军在玩家冲刺且落后约 260 游戏单位，或远离约 1200 游戏单位时，可短暂冲刺跟上；敌军仍禁冲刺。自爆兵仍可冲刺。"),SettingSpec.Toggle("fastVision","加强档可见目标快速识别",true,"视野内胸部或头部无遮挡后快速建立目视报告，不必等枪口对准；烟雾与闪光保守阻挡，明暗识别仍需实测。"),SettingSpec.Toggle("deathNotice","队友阵亡通报 / 避免重复送死",true,"附近队友获得死亡瞬间的敌人方向；仅保留短时危险区域，不持续追踪玩家位置，并尝试投掷反清、避开阵亡路线。"),SettingSpec.Toggle("flank","阵亡后尝试侧翼 / 绕后",true,"至多两名附近未交火队友沿可走地形尝试侧路；路线受阻或交火时交还原生 AI。需要阵亡通报。"),SettingSpec.Number("deathRadius","附近阵亡通报范围",650,300,1200,"Source 单位；只通知范围内仍存活的敌方 bot。"),SettingSpec.Toggle("noFriendlyDamage","阻止敌方 AI 互伤",true,"只阻止敌方叛军 AI 对同阵营 AI 的伤害；玩家友伤设置另行保留。"),SettingSpec.Toggle("protectCache","阻止敌方 AI 炸毁任务目标",true,"按攻击者及投射物归属判断，保护弹药库不被敌方 AI 自己炸掉；玩家爆破照常。")}},
        new ModuleSpec {Id="objectives",Name="爆破目标 · 耐久",Version="本体规则调整",Source="",DefaultEnabled=true,
            Description="调整 Checkpoint 弹药库爆破目标的生命值；默认 30，本体 cvar 默认 200。",
            Evidence="使用本体 ins_cache_health 配置。具体地图可能另设初始耐久，需要实际验证。",
            Settings=new[]{SettingSpec.Number("health","弹药库目标生命值",30,1,1000,"在地图载入前设置，方便用少量爆炸物完成拆点。")}},
        new ModuleSpec {Id="healthkit",Name="医疗包 · Lua Health Kit 原版",Version="D.Freddo · 1.6 / 必需外部插件",Source="https://github.com/thecannons/Insurgency-dy-sourcemod/blob/master/scripting/c_lua_healing_script.sp",ServerPlugin=true,DefaultEnabled=true,
            Description="使用 35AB 医疗包物品和 D.Freddo 的 Lua Health Kit 1.6 原始治疗逻辑。正常投掷或近投后给附近己方单位回血，自己也能站在范围内恢复。",
            Evidence="保留原作者治疗、投掷与近投行为；只修正失效实体访问、旧显示标签及不存在的可选资源引用。不接管右键直接回血，不含除颤器。",
            Settings=new[]{SettingSpec.Choice("behavior","医疗包行为","original",new[]{"original"},new[]{"原版投掷 / 近投后范围治疗"},"使用原作者 1.6：350 半径、0.8 秒一跳、每跳随机 1–3 HP、持续 24 秒。没有自制右键直接回血钩子。")}},
        new ModuleSpec {Id="bomber",Name="自爆兵 · SuicideBomber",Version="rrrfffrrr · 1.0.4",Source="https://github.com/vulpes33/Insurgency-server-plugins",ServerPlugin=true,DefaultEnabled=true,
            Description="现有 SourceMod 自爆兵插件候选；识别 35AB 剧本的 bomber 敌人。独立开关，不添加玩家复杂职业系统。",
            Evidence="CCSG 医护与自爆兵由用户实测确认；插件名称和参数未由服主公开。",
            Settings=new[]{SettingSpec.Number("range","引爆探测距离（游戏单位）",180,50,800,"靠近玩家时引爆；过大会显著增加难度。"),SettingSpec.Number("resist","承伤抗性倍数",1,1,30,"1 为正常承伤；更高数值更耐打。"),SettingSpec.Number("delayMs","引爆延迟（毫秒）",500,10,3000,"进入探测距离后的引爆延迟。")}},
        new ModuleSpec {Id="hud",Name="常驻血量 / 护甲 / 敌人数",Version="本地辅助模块",Source="",ServerPlugin=true,DefaultEnabled=true,
            Description="持续显示每名玩家自己的 HP、装备护甲和当前存活敌人数。反击期间还会提示后续可能有增援。",
            Evidence="HUD 读取原生实体状态；护甲显示等级名称。任务进度与个人状态合并在屏幕中间同一个常驻提示框。",
            Settings=new[]{SettingSpec.Toggle("health","显示血量",true,"持续刷新个人 HP，条形图使用游戏字体支持的 ASCII 字符。"),SettingSpec.Toggle("armor","显示护甲名称",true,"仅显示无护甲、轻型护甲、重型护甲。"),SettingSpec.Toggle("enemies","显示存活敌人数",true,"统计目前已出生且存活的敌人；不包括尚未刷出的增援。"),SettingSpec.Toggle("progress","常驻任务进度",true,"接在个人状态下方，显示目标、阶段和失败重试次数。"),SettingSpec.Choice("position","合并信息显示区域","hint",new[]{"hint","center"},new[]{"屏幕中间常驻框","中央文字"},"按 HP、护甲、敌人数、个人剩余复活、任务进度顺序显示。"),SettingSpec.Number("refreshMs","刷新间隔（毫秒）",500,250,2000,"数值越小刷新越快。")}},
        new ModuleSpec {Id="botvote",Name="局内投票 · AI 设置",Version="本地辅助模块",Source="",ServerPlugin=true,DefaultEnabled=true,
            Description="原生投票面板提供 AI 队友增删（0–2 个）、难度 0–10 及七档敌人数（5–35）。0–3 与 4–10 之间切换会重新载入当前地图以切换配装；4–10 内部调档即时生效。",
            Evidence="通过 VoteSetup 补充面板条目；队友增删已由用户点选确认。敌人数按本体规则在下一回合生效；房主免冷却。",
            Settings=new[]{SettingSpec.Toggle("hostUnlimited","房主免投票冷却",true,"由本机 Steam 账号识别房主，原生投票和 AI 队友投票均生效。"),SettingSpec.Toggle("autoMenu","首次出生打开备用菜单",false,"默认使用原生投票面板；备用菜单也可通过聊天 !tactical 打开。"),SettingSpec.Number("seconds","投票持续时间（秒）",15,5,30,"赞成票须超过发起时真人队友总数的一半。"),SettingSpec.Number("cooldown","其他玩家投票间隔（秒）",30,0,300,"房主免冷却开启时，此数值只约束其他玩家。")}},
        new ModuleSpec {Id="feedback",Name="击杀提示",Version="原生播报 + 个人确认",Source="",ServerPlugin=true,DefaultEnabled=true,
            Description="命中提示固定关闭。可选择保留原生死亡播报，以及只在确认击杀时发出个人提示。",
            Evidence="不加载 hitmarker 插件，不对 player_hurt 生成命中图案或音效。",
            Settings=new[]{SettingSpec.Toggle("killText","个人击杀确认",true,"仅在敌人死亡且击杀者是自己时显示。"),SettingSpec.Toggle("deathFeed","原生死亡播报",true,"控制 sv_hud_deathmessages。"),SettingSpec.Toggle("killSound","个人击杀音效",false,"默认关闭，仅确认击杀时可发声。")}},
        new ModuleSpec {Id="stage",Name="复活点与重试设置",Version="阶段规则辅助模块",Source="",ServerPlugin=true,DefaultEnabled=true,
            Description="每单位独享额度；只根据真人判断失败重试。攻转守沿用剩余次数；进攻或守点失败均回到该点进攻开始。每次失败重试增加额度并补满。",
            Evidence="阶段规则仍在进行局内回归确认；安装文件齐全后可以直接开局测试。失败重试统计按每个目标记录。",
            Settings=new[]{SettingSpec.CountChoice("lives","开局每单位额外复活次数",1,10,"0–10 次；首次出生不占额度。AI 队友的存活和额度不影响失败重试条件。"),SettingSpec.Toggle("carryFixed","固定每阶段兜底次数",true,"进入下一目标时按固定次数重新分配；取消后沿用本图曾分配过的最高额度（含失败重试增加），不是剩余次数。攻转守均不补满。"),SettingSpec.CountChoice("carryLives","每阶段固定次数",2,20,"固定模式下新目标分配的个人额度，0 表示没有额外复活；开局仍使用上方开局次数。"),SettingSpec.Number("retryBonus","每次失败重试增加次数",1,1,10,"每次失败重试都增加该点额度，并给各单位补满；攻转守不补满。"),SettingSpec.Number("retryLimit","每点总失败重试上限（0 = 不限）",0,0,50,"默认不限次数；设为正数才会在达到上限后结束本局。"),SettingSpec.Number("respawnDelay","个人重生等待（秒）",7,1,60,"死亡后只消耗该单位自己的额度。"),SettingSpec.Number("retryDelay","阶段重试准备（秒）",8,3,60,"失败后恢复到当前点进攻开始；不等待 AI 队友阵亡。"),SettingSpec.Toggle("spawnSafe","复活点被压时后退",true,"当前复活位置附近有存活敌方 Bot 时，优先退到前一目标记录的原生己方出生区域。前一区域仍危险则继续向前查找；所有区域都危险时选择距离敌人最远的已知安全落脚点。"),SettingSpec.Number("spawnRadius","复活点敌情检测半径（约米）",50,10,100,"只检测存活敌方 Bot，忽略友军和尸体；保留地面、空间检查及 7 秒个人重生等待。首目标尚无历史点时无法继续后退。"),SettingSpec.Number("enemyHold","敌方独占据点至失败（秒）",180,180,600,"只在敌方独占点内时递减；玩家进入争夺或无敌人时暂停并保留余量。归零前锁住原生占领结算，回到进攻该点；下一目标或重试重新计时。"),SettingSpec.Toggle("summary","结算显示阶段重试统计",true,"记录每点失败重试次数和全图总次数。")}},
        new ModuleSpec {Id="replay",Name="日志 / 离线复盘",Version="本地结构化记录 · 1",Source="",ServerPlugin=true,DefaultEnabled=true,
            Description="每张地图自动保存 JSONL 文件。记录目标、失败重试、个人复活、玩家受击与抽样射击；游戏结束后可直接读取复盘，无需实时监控。",
            Evidence="只记录匿名局内编号，不记录昵称、SteamID、IP 或 RCON 密码。不改变 AI、血量或游戏显示设置；射击是采样，不能据此计算完整命中率。",
            Settings=new[]{SettingSpec.Toggle("damage","完整记录玩家受击",true,"记录原始伤害、实际扣血、护甲装备、距离、武器及最近命中部位。霰弹可产生多个伤害事件，不能直接当成子弹数。"),SettingSpec.Toggle("shots","抽样记录敌方实际出枪",true,"轮流采样各敌方 Bot 的实际子弹方向、视角与可见性，用于排查朝地开枪等问题。采样不向 AI 提供情报。"),SettingSpec.Number("samples","全服射击采样上限（次 / 秒）",8,1,20,"所有 Bot 共用此上限；受击和阶段事件不受此采样限制。每 2 秒刷新文件，异常退出最多丢失最后一小段记录。")}}
    };
    public static ModuleSpec Find(string id){return All.Single(m=>m.Id==id);}
}

public sealed class ModuleState {
    public string Id {get;set;}
    public bool Enabled {get;set;}
    public Dictionary<string,string> Options {get;set;}
    public ModuleState(){Options=new Dictionary<string,string>();}
}

public sealed class SessionProfile {
    public const string MainName="TacticalRehearsal-Main";
    public const int MaxFriendlyBots=2;
    public static readonly int[] EnemyChoices={5,10,15,20,25,30,35};
    public int Schema {get;set;}
    public string Name {get;set;}
    public string Map {get;set;}
    public int Enemies {get;set;}
    public int Difficulty {get;set;}
    // Null follows the overall tier. An explicit override may only raise tactics.
    public int? TacticalDifficulty {get;set;}
    [ScriptIgnore] public int EffectiveTacticalDifficulty {get{return TacticalDifficulty??Difficulty;}}
    public int FriendlyBots {get;set;}
    public int MaxRounds {get;set;}
    public bool FriendlyFire {get;set;}
    public bool VirtualLan {get;set;}
    public List<ModuleState> Modules {get;set;}
    public SessionProfile(){Modules=new List<ModuleState>();}
    public ModuleState Module(string id){return Modules.Single(m=>m.Id==id);}
    public bool Enabled(string id){return Module(id).Enabled;}
    public string Value(string id,string key){return Module(id).Options[key];}
    public int Number(string id,string key){return Int32.Parse(Value(id,key),CultureInfo.InvariantCulture);}
    public bool Toggle(string id,string key){return Value(id,key)=="1";}
    public bool RequiresPlugin(string id){return Enabled(id)&&ModuleSpec.Find(id).ServerPlugin&&(id!="feedback"||Toggle("feedback","killText")||Toggle("feedback","killSound"));}
    public bool NeedsServer {get{return Modules.Any(m=>RequiresPlugin(m.Id));}}
    public static SessionProfile Create(string name,bool assisted) {
        var p=new SessionProfile {Schema=16,Name=name,Map="ministry_coop",Enemies=15,Difficulty=assisted?6:1,FriendlyBots=0,MaxRounds=10,FriendlyFire=true};
        foreach(var spec in ModuleSpec.All){var state=new ModuleState {Id=spec.Id,Enabled=spec.DefaultEnabled&&(!spec.ServerPlugin||assisted)&&(!AiEnhancements.Ids.Contains(spec.Id)||assisted)};foreach(var s in spec.Settings)state.Options[s.Key]=s.Default;p.Modules.Add(state);}
        if(!assisted){p.Module("feedback").Enabled=true;p.Module("feedback").Options["killText"]="0";p.Module("feedback").Options["killSound"]="0";}
        return p;
    }
    // Matches the owner's saved 1.0.6 release preset; all other module settings retain
    // their validated defaults and continue to migrate through ProfileStore.
    public static SessionProfile CreateMain(bool assisted) {
        var p=Create(MainName,assisted);
        p.Map="contact_coop";p.Enemies=20;p.Difficulty=assisted?4:1;p.TacticalDifficulty=assisted?(int?)7:null;p.FriendlyBots=MaxFriendlyBots;p.VirtualLan=true;
        p.Module("stage").Options["lives"]="5";p.Module("stage").Options["carryFixed"]="0";
        p.Module("healthkit").Enabled=true;
        return p;
    }
    public SessionProfile Clone(){return ProfileStore.Decode(ProfileStore.Encode(this));}
    public void Validate() {
        if(Schema!=16)throw new InvalidDataException("不支持的预设版本。");
        if(String.IsNullOrWhiteSpace(Name)||Name.Length>60||Name.Any(Char.IsControl))throw new InvalidDataException("预设名称必须为 1–60 个字符。");
        if(!LocalContent.SafeToken(Map))throw new InvalidDataException("地图名称无效。");
        if(Enemies<1||Enemies>40||Difficulty<0||Difficulty>10||FriendlyBots<0||FriendlyBots>MaxFriendlyBots||MaxRounds<1||MaxRounds>100)throw new InvalidDataException("预设中的人数、难度或轮数超出范围。");
        if(EffectiveTacticalDifficulty<Difficulty||EffectiveTacticalDifficulty>10||(EffectiveTacticalDifficulty<4&&EffectiveTacticalDifficulty!=Difficulty))throw new InvalidDataException("战术难度须与总体相同，或上调到更高的 4–10 档。");
        if(Modules==null||Modules.Count!=ModuleSpec.All.Length||Modules.Select(m=>m.Id).Distinct().Count()!=Modules.Count)throw new InvalidDataException("预设的模组清单不完整或有重复。");
        foreach(var spec in ModuleSpec.All) {
            var state=Modules.SingleOrDefault(m=>m.Id==spec.Id);if(state==null||state.Options==null||state.Options.Count!=spec.Settings.Length)throw new InvalidDataException("预设模组选项不完整："+spec.Name);
            foreach(var s in spec.Settings){string v;if(!state.Options.TryGetValue(s.Key,out v)||!s.Valid(v))throw new InvalidDataException("预设选项无效："+spec.Name+" / "+s.Label);}
        }
        if(!Enabled("armory35")&&(Enabled("healthkit")||Enabled("bomber")))throw new InvalidDataException("医疗包和自爆兵需要启用 35AB。");
        if(!Enabled("armory35")&&(Enabled("br1loadout")||Enabled("tcebehavior")))throw new InvalidDataException("敌方配装和 TCE 行为适配需要启用 35AB。");
        if(EffectiveTacticalDifficulty>=4&&!Enabled("aiperception"))throw new InvalidDataException("难度 4–10 需要启用 AI 感知增强模块。");
    }
    public ModSpec Theater() {
        if(!Enabled("armory35"))return ModSpec.Create().Single(m=>m.Id=="");
        string kind=Enabled("bomber")?"medicbomber":Enabled("healthkit")?"medic":"";
        string t="theater_35angrybots"+Value("armory35","slots")+"p_modern_"+(kind.Length>0?kind+"_":"")+"default";
        return new ModSpec {Name="35AB · 现代武器",Id="859127166",Theater=t,Requirements=new[]{"859127166"},Description="35AB 公开工坊版本"};
    }
}

public static class ProfileStore {
    private static JavaScriptSerializer Json(){return new JavaScriptSerializer {MaxJsonLength=131072,RecursionLimit=20};}
    public static string Encode(SessionProfile p){p.Validate();return Json().Serialize(p);}
    public static SessionProfile Decode(string text){if(text==null||text.Length>131072)throw new InvalidDataException("预设文件过大。");var p=Json().Deserialize<SessionProfile>(text);if(p==null)throw new InvalidDataException("空预设。");Migrate(p);MigrateAi(p);MigrateUnified(p);MigrateTactics(p);MigrateSquad(p);MigrateIntel(p);MigrateElite(p);MigrateDefense(p);MigrateTeamwork(p);MigrateReplay(p);MigrateFriendlyLimit(p);MigrateDifficultySplit(p);MigrateCombatOptions(p);p.Validate();return p;}
    private static void MigrateCombatOptions(SessionProfile p){if(p.Schema!=15)return;var state=p.Module("br1loadout");foreach(var s in ModuleSpec.Find("br1loadout").Settings.Where(s=>s.Key=="grenadeMix"||s.Key=="bulletDamage"||s.Key=="grenadeDamage"))if(!state.Options.ContainsKey(s.Key))state.Options[s.Key]=s.Default;p.Schema=16;}
    private static void MigrateDifficultySplit(SessionProfile p){if(p.Schema!=14)return;p.TacticalDifficulty=null;p.Schema=15;}
    private static void MigrateFriendlyLimit(SessionProfile p){if(p.Schema!=13)return;if(p.FriendlyBots==3)p.FriendlyBots=SessionProfile.MaxFriendlyBots;p.Schema=14;}
    private static void MigrateReplay(SessionProfile p){
        if(p.Schema!=12)return;
        if(!p.Module("stage").Options.ContainsKey("carryFixed"))p.Module("stage").Options["carryFixed"]="1";
        int opening;if(Int32.TryParse(p.Value("stage","lives"),out opening)&&opening>10)p.Module("stage").Options["lives"]="10";
        if(!p.Modules.Any(m=>m.Id=="replay")){var spec=ModuleSpec.Find("replay");var state=new ModuleState{Id="replay",Enabled=p.NeedsServer};foreach(var s in spec.Settings)state.Options[s.Key]=s.Default;p.Modules.Add(state);}
        p.Schema=13;
    }
    private static void MigrateUnified(SessionProfile p){if(p.Schema!=5)return;string value;var ai=p.Module("aiperception");if(ai.Options.TryGetValue("preset",out value)){int old;if(ai.Enabled&&Int32.TryParse(value,out old))p.Difficulty=Math.Max(4,Math.Min(10,old));ai.Options.Remove("preset");}var kit=p.Module("healthkit");kit.Options.Clear();kit.Options["behavior"]="original";p.Schema=6;}
    private static void MigrateTeamwork(SessionProfile p){if(p.Schema!=11)return;foreach(var entry in new[]{new[]{"tcebehavior","closeExact","1"},new[]{"tcebehavior","closeExactMetres","20"},new[]{"tcebehavior","teamExposure","1"},new[]{"tcebehavior","teamNades","1"},new[]{"stage","spawnSafe","1"},new[]{"stage","spawnRadius","50"}})if(!p.Module(entry[0]).Options.ContainsKey(entry[1]))p.Module(entry[0]).Options[entry[1]]=entry[2];p.Schema=12;}
    private static void MigrateDefense(SessionProfile p){if(p.Schema!=10)return;foreach(var entry in new[]{new[]{"defensiveCover","1"},new[]{"coverRadius","224"},new[]{"coverHoldMs","1200"},new[]{"noSprint","1"},new[]{"fastVision","1"}})if(!p.Module("tcebehavior").Options.ContainsKey(entry[0]))p.Module("tcebehavior").Options[entry[0]]=entry[1];p.Schema=11;}
    private static void MigrateElite(SessionProfile p){if(p.Schema!=9)return;if(p.Difficulty==10)p.Difficulty=6;foreach(var entry in new[]{new[]{"prediction","1"},new[]{"predictionMs","350"},new[]{"eliteAim","1"},new[]{"nearClear","1"},new[]{"footstepMetres","30"},new[]{"memorySeconds","6"}})if(!p.Module("tcebehavior").Options.ContainsKey(entry[0]))p.Module("tcebehavior").Options[entry[0]]=entry[1];p.Schema=10;}
    private static void MigrateIntel(SessionProfile p){if(p.Schema!=8)return;p.Module("aiperception").Options.Remove("scan");foreach(var entry in new[]{new[]{"awareness","1"},new[]{"shareMetres","30"},new[]{"shotMetres","150"},new[]{"intelSeconds","3"}})if(!p.Module("tcebehavior").Options.ContainsKey(entry[0]))p.Module("tcebehavior").Options[entry[0]]=entry[1];p.Schema=9;}
    private static void MigrateSquad(SessionProfile p){if(p.Schema!=7)return;foreach(var entry in new[]{new[]{"tcebehavior","deathNotice","1"},new[]{"tcebehavior","flank","1"},new[]{"tcebehavior","deathRadius","650"},new[]{"br1loadout","flashes","2"},new[]{"stage","enemyHold","180"}}){var m=p.Module(entry[0]);if(m==null||m.Options==null)throw new InvalidDataException("旧预设模组选项不完整。");if(!m.Options.ContainsKey(entry[1]))m.Options[entry[1]]=entry[2];}if(p.Module("br1loadout").Options["grenades"]=="3")p.Module("br1loadout").Options["grenades"]="4";p.Schema=8;}
    private static void MigrateTactics(SessionProfile p){if(p.Schema!=6)return;var state=p.Module("tcebehavior");if(state==null||state.Options==null)throw new InvalidDataException("旧预设 TCE 设置无效。");foreach(string key in new[]{"counterclear","corner"})if(!state.Options.ContainsKey(key))state.Options[key]="1";p.Schema=7;}
    private static void MigrateAi(SessionProfile p){
        if(p.Schema!=4)return;string[] oldIds={"armory35","objectives","healthkit","bomber","hud","botvote","feedback","stage"};
        if(p.Modules==null||p.Modules.Count!=oldIds.Length||p.Modules.Any(m=>m==null||!oldIds.Contains(m.Id)||m.Options==null)||p.Modules.Select(m=>m.Id).Distinct().Count()!=oldIds.Length)throw new InvalidDataException("旧预设模组清单无效。");
        bool enabled=p.Enabled("armory35")&&(p.Enabled("stage")||p.Enabled("hud")||p.Enabled("botvote"));
        foreach(string id in AiEnhancements.Ids){var spec=ModuleSpec.Find(id);var state=new ModuleState{Id=id,Enabled=enabled};foreach(var s in spec.Settings)state.Options[s.Key]=s.Default;p.Modules.Add(state);}p.Schema=5;
    }
    private static void Migrate(SessionProfile p){
        if(p.Schema==3){RemoveDefenseRetries(p);return;}if(p.Schema!=2)return;
        string[] oldIds={"armory35","medic","bomber","hud","feedback","stage"};
        if(p.Modules==null||p.Modules.Count!=oldIds.Length||p.Modules.Any(m=>m==null||!oldIds.Contains(m.Id)||m.Options==null)||p.Modules.Select(m=>m.Id).Distinct().Count()!=oldIds.Length)throw new InvalidDataException("旧预设模组清单无效。");
        var old=p.Module("medic");var oldSettings=new[]{SettingSpec.Number("delay","",5,1,30,""),SettingSpec.Number("revives","",8,0,100,""),SettingSpec.Number("distance","",100,40,300,""),SettingSpec.Number("score","",50,0,500,"")};
        if(old.Options.Count!=oldSettings.Length||oldSettings.Any(s=>!old.Options.ContainsKey(s.Key)||!s.Valid(old.Options[s.Key])))throw new InvalidDataException("旧预设医护选项无效。");
        bool assisted=old.Enabled||p.Enabled("bomber")||p.Enabled("hud")||p.Enabled("stage")||(p.Enabled("feedback")&&(p.Value("feedback","killText")=="1"||p.Value("feedback","killSound")=="1"));
        p.Modules.Remove(old);
        foreach(string id in new[]{"healthkit","botvote","objectives"}){var spec=ModuleSpec.Find(id);var state=new ModuleState{Id=id,Enabled=id=="healthkit"?old.Enabled:id=="objectives"?true:assisted};foreach(var s in spec.Settings)state.Options[s.Key]=s.Default;p.Modules.Add(state);}
        if(p.Module("hud").Options.ContainsKey("enemies"))throw new InvalidDataException("旧预设包含未知 HUD 选项。");
        p.Module("hud").Options["enemies"]="1";p.Module("hud").Options["progress"]="1";
        foreach(string key in new[]{"carryLives","defenseRetries"}){if(p.Module("stage").Options.ContainsKey(key))throw new InvalidDataException("旧预设包含未知阶段选项。");p.Module("stage").Options[key]="2";}
        if(p.Module("stage").Options.ContainsKey("lives")&&p.Value("stage","lives")=="0")p.Module("stage").Options["lives"]="1";
        if(p.Module("stage").Options.ContainsKey("retryBonus")&&p.Value("stage","retryBonus")=="0")p.Module("stage").Options["retryBonus"]="1";
        p.Schema=3;RemoveDefenseRetries(p);
    }
    private static void RemoveDefenseRetries(SessionProfile p){
        var stage=p.Modules==null?null:p.Modules.SingleOrDefault(m=>m!=null&&m.Id=="stage");string value;
        if(stage==null||stage.Options==null||!stage.Options.TryGetValue("defenseRetries",out value)||!SettingSpec.Number("defenseRetries","",2,0,10,"").Valid(value))throw new InvalidDataException("旧预设的守点重试选项无效。");
        stage.Options.Remove("defenseRetries");p.Schema=4;
    }
    public static SessionProfile Load(string path){var info=new FileInfo(path);if(info.Length>131072)throw new InvalidDataException("预设文件过大。");return Decode(File.ReadAllText(path,Encoding.UTF8));}
    public static void Save(string path,SessionProfile p) {
        string text=Encode(p);string dir=Path.GetDirectoryName(Path.GetFullPath(path));Directory.CreateDirectory(dir);
        string temp=Path.Combine(dir,".preset-"+Guid.NewGuid().ToString("N")+".tmp");
        try{File.WriteAllText(temp,text,new UTF8Encoding(false));if(File.Exists(path))File.Replace(temp,path,null);else File.Move(temp,path);}finally{if(File.Exists(temp))File.Delete(temp);}
    }
    public static string FileName(string name){
        if(String.IsNullOrWhiteSpace(name))throw new InvalidDataException("预设名称不能为空。");
        var readable=new StringBuilder();foreach(char c in name.Trim())readable.Append(Char.IsControl(c)||Path.GetInvalidFileNameChars().Contains(c)?'_':c);
        string label=readable.ToString().TrimEnd(' ','.');if(label.Length==0)label="preset";
        string hash=BitConverter.ToString(System.Security.Cryptography.SHA256.Create().ComputeHash(Encoding.UTF8.GetBytes(name))).Replace("-","").Substring(0,8);
        return "preset-"+label+"-"+hash+".json";
    }
    public static string LegacyFileName(string name){return "preset-"+BitConverter.ToString(System.Security.Cryptography.SHA256.Create().ComputeHash(Encoding.UTF8.GetBytes(name))).Replace("-","").Substring(0,24)+".json";}
    public static void MigrateReadableNames(string dir){
        if(!Directory.Exists(dir))return;
        foreach(string file in Directory.GetFiles(dir,"preset-*.json")){
            SessionProfile saved;try{saved=Load(file);}catch{continue;}
            string target=Path.Combine(dir,FileName(saved.Name));
            if(String.Equals(Path.GetFullPath(file),Path.GetFullPath(target),StringComparison.OrdinalIgnoreCase))continue;
            if(!File.Exists(target)){File.Move(file,target);continue;}
            SessionProfile existing;try{existing=Load(target);}catch{existing=null;}
            if(existing!=null&&String.Equals(Encode(existing),Encode(saved),StringComparison.Ordinal)){File.Delete(file);continue;}
            if(existing!=null&&String.Equals(saved.Name,SessionProfile.MainName,StringComparison.OrdinalIgnoreCase)&&String.Equals(Encode(existing),Encode(SessionProfile.CreateMain(true)),StringComparison.Ordinal)){
                File.Replace(file,target,null);continue;
            }
            string stem=Path.GetFileNameWithoutExtension(target);
            if(Path.GetFileNameWithoutExtension(file).StartsWith(stem+"-legacy-",StringComparison.OrdinalIgnoreCase))continue;
            string fingerprint=BitConverter.ToString(System.Security.Cryptography.SHA256.Create().ComputeHash(Encoding.UTF8.GetBytes(Encode(saved)))).Replace("-","").Substring(0,8);
            string copy=Path.Combine(dir,stem+"-legacy-"+fingerprint+".json");
            if(File.Exists(copy)){
                SessionProfile prior;try{prior=Load(copy);}catch{prior=null;}
                if(prior!=null&&String.Equals(Encode(prior),Encode(saved),StringComparison.Ordinal)){File.Delete(file);continue;}
                copy=Path.Combine(dir,stem+"-legacy-"+Guid.NewGuid().ToString("N").Substring(0,8)+".json");
            }
            File.Move(file,copy);
        }
    }
    public static string Rules(SessionProfile p) {
        p.Validate();string rules=LanSession.Rules(p.Theater(),new PlayPreset {FriendlyBots=p.FriendlyBots},p.Enemies,Math.Min(p.Difficulty,3),p.MaxRounds,p.FriendlyFire,p.VirtualLan);
        var b=new StringBuilder(rules);
        b.AppendLine("sv_workshop_enabled 1\nsv_workshop_list_file codex_subscribed_file_ids.txt\nsv_workshop_mapcycle_start 0\nsv_workshop_mapcycle_random 0");
        b.AppendLine("ins_cache_health "+(p.Enabled("objectives")?p.Value("objectives","health"):"200"));
        b.AppendLine("ins_bot_count_checkpoint "+p.Enemies);
        b.AppendLine("mp_supply_token_base "+p.Number("armory35","supply"));
        b.AppendLine("mp_supply_token_bot_base "+p.Number("armory35","botSupply"));
        b.Append(AiEnhancements.Rules(p));
        b.AppendLine("sv_hud_deathmessages "+(p.Enabled("feedback")&&p.Toggle("feedback","deathFeed")?"1":"0"));
        b.AppendLine("// Hit markers are never enabled by this launcher.");
        if(!p.NeedsServer)return b.ToString();
        b.AppendLine("mp_coop_ai_teammates 0 // dedicated friendly units are managed individually");
        if(p.Enabled("stage"))b.AppendLine("mp_maxrounds 0 // stage retry limit is independent of whole-map rounds");
        foreach(var id in new[]{"hud","feedback","stage","botvote","replay"})b.AppendLine("sm_tactical_"+id+" "+(p.Enabled(id)?"1":"0"));
        foreach(var key in new[]{"shots","damage","samples"})b.AppendLine("sm_tactical_replay_"+key+" "+p.Value("replay",key));
        foreach(var key in new[]{"health","armor","enemies","progress","position","refreshMs"})b.AppendLine("sm_tactical_hud_"+key+" "+p.Value("hud",key));
        b.AppendLine("sm_tactical_friendly_target "+p.FriendlyBots);
        b.AppendLine("sm_tactical_host_steamid \""+GameInstall.ActiveSteamId()+"\"");
        b.AppendLine("sm_tactical_host_ip \""+LanSession.LocalAddress()+"\"");
        foreach(var key in new[]{"hostUnlimited","autoMenu","seconds","cooldown"})b.AppendLine("sm_tactical_vote_"+key+" "+p.Value("botvote",key));
        foreach(var key in new[]{"killText","killSound"})b.AppendLine("sm_tactical_"+key+" "+p.Value("feedback",key));
        b.AppendLine("sm_tactical_enemy_hold_seconds "+p.Value("stage","enemyHold"));
        b.AppendLine("sm_tactical_spawn_safe "+p.Value("stage","spawnSafe"));b.AppendLine("sm_tactical_spawn_radius "+p.Value("stage","spawnRadius"));
        foreach(var key in new[]{"lives","retryBonus","carryFixed","carryLives","retryLimit","respawnDelay","retryDelay","summary"})b.AppendLine("sm_tactical_"+key+" "+p.Value("stage",key));
        b.AppendLine(p.Enabled("healthkit")?"sm plugins load healthkit":"sm plugins unload healthkit");
        b.AppendLine("sm_suicide_enabled "+(p.Enabled("bomber")?"1":"0"));
        b.AppendLine("sm_suicide_bomber \"bomber\"");
        b.AppendLine("sm_suicide_detonate_range "+p.Value("bomber","range"));
        b.AppendLine("sm_suicide_resist "+p.Value("bomber","resist"));
        b.AppendLine("sm_suicide_delay "+(p.Number("bomber","delayMs")/1000.0).ToString("0.###",CultureInfo.InvariantCulture));
        return b.ToString();
    }
}





