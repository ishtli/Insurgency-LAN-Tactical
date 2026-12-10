# 1.0.2 发布说明 / Release notes

## 创意工坊支持

先订阅并等待 Steam 下载：[35 Angry Bots](https://steamcommunity.com/sharedfiles/filedetails/?id=859127166)、[Realistic bots](https://steamcommunity.com/sharedfiles/filedetails/?id=3754471128)、[BR.1 – 35 Angry Bots Patch](https://steamcommunity.com/sharedfiles/filedetails/?id=1494536195)、[TCE – The Co-Op Experience](https://steamcommunity.com/sharedfiles/filedetails/?id=2752265980)。启动器读取原作者的订阅资源并生成本地适配剧本；发布包不包含游戏或工坊资产。

医疗行为使用原版 **Lua Health Kit 1.6**。它是必需的服务端插件，工坊医疗物品资源不能代替它。由于未确认再分发许可，发布包和自动安装脚本不附带该插件；首次安装请按 [依赖说明](DEPENDENCIES.md) 单独准备。已安装的兼容原版插件会保留。

## 本次变化

- 敌方 4–10 档共用感知与协作能力，按枪法、短暂反应等待、投掷误差及爆炸后前压延迟分档。4 档给快速探头留出空间，持续暴露会逐渐收敛瞄准；10 档名称为 `impossible`。0–3 保留原版难度控制。[设计与验证方法](AI_BALANCE.md)
- 修正移动速度与跑步按键不同步、寻找掩体失败时残留前进命令的问题；受阻时尝试有碰撞检查的短距离退让，避免为脱困离开已知掩体。
- 敌人被实际直视时，尚未拉环可切枪自保。准备投掷采用队列和有限名额，等待不消耗投掷冷却；已拉环的动作优先完成。每颗投掷物独立跟踪，支持连续投掷后的爆炸响应。
- 友军使用 4 档逐 Bot 控制，跟随冲刺、留出移动空间，保守守掩体。共享玩家实际看见和近距听见的敌人快照，不在玩家 HUD 显示敌人标记。
- 友军装备预算与玩家一致，默认 25 点；先保证投掷物，再考虑护甲和枪。敌人使用 BR 适配的独立预算，默认 32 点。库存按实际预备弹药检查，避免把 `clip=255` 当成无限手雷。
- 启动器左侧集中展示工坊依赖与状态，右侧按玩法功能连续滚动；隐藏会破坏预设 AI 行为的细项，固定启用核心依赖和医疗。玩家页只保留一个敌方补给接口。
- 首页的两种新阶段复活分配方式均可直接点击切换；日志开关移至虚拟局域网兼容选项右侧。
- 增加删除预设和可读 JSON 文件名；默认预设为 `TacticalRehearsal-Main`，迁移时保留用户已有设置。
- 复盘记录人物位置、朝向、弹药、实际受击、战术状态转换和投掷事件；支持分段、同局导出及离线摘要，无需实时盯日志。[日志口径](REPLAY.md)

## 验证范围

使用隔离服务端、正常客户端和保留真实伤害的高血量移动靶进行枪法检查；另有地图感知、投掷仲裁、实际库存、日志分段导出和启动器自检。具体样本、异常和未覆盖项目见 [验证记录](VALIDATION_1.0.2.md)。设计延迟不等于每次遭遇的实测 TTK，也不代表已经证明与某个人类段位等价。

客户端摄像机、投掷语音听感以及第二台电脑的自动资源下载仍需真人／双端验收。不会修改游戏显示设置。

## Steam Workshop support

Subscribe to the four original Workshop items above and wait for Steam downloads. The launcher reads subscriptions and builds local adapters without redistributing Workshop assets. Original **Lua Health Kit 1.6** is a required separate server dependency; its unconfirmed redistribution license keeps it out of the package and setup script. Existing compatible installations are preserved. See [Dependencies](DEPENDENCIES.md).

## Changes

Levels 4–10 share perception/teamwork while grading aim, reaction waits, grenade error and post-blast timing. Level 4 rewards quick peeks but converges during continued exposure; level 10 is named `impossible`. Movement recovery and cover waits no longer retain incompatible running commands. Grenade preparation uses fair queues, immediate gun self-defense before priming, protected primed actions and per-projectile explosion tracking.

Conservative friendly Bots follow at a distance, share observed/heard snapshots and use the player's equipment budget, prioritizing throwables and armor. The launcher presents dependency status beside a single functional settings page, hides AI implementation controls and requires core dependencies including medical behavior. Presets have readable filenames, deletion and the `TacticalRehearsal-Main` default.

The home logging checkbox enables structured state/damage/decision/projectile records with rotation and same-session export. [Validation](VALIDATION_1.0.2.md) distinguishes measured results from tuning goals; camera/audio presentation and second-client downloads remain manual acceptance items. Game display settings are unchanged.
