# Insurgency LAN Tactical / 叛乱局域网战术版

[中文说明](#中文说明) · [English](#english) · [下载 / Releases](https://github.com/ishtli/Insurgency-LAN-Tactical/releases)

1.0.8：[本版变化](docs/RELEASE_NOTES_1.0.8.md) · [AI 难度设计](docs/AI_BALANCE.md) · [实际验证与限制](docs/VALIDATION_1.0.8.md)

## 中文说明

### 创意工坊支持

先在 Steam 订阅下列四项，并等待游戏下载完成。启动器点“刷新下载”后读取本机已下载的工坊内容，生成运行时适配设置；不会执行订阅包里的 CFG，也不会改动订阅原文件。

| 创意工坊内容 | 订阅链接 | 本项目中的用途 |
| --- | --- | --- |
| 35 Angry Bots | [Steam 工坊 859127166](https://steamcommunity.com/sharedfiles/filedetails/?id=859127166) | 基础玩法、装备和素材 |
| Realistic bots | [Steam 工坊 3754471128](https://steamcommunity.com/sharedfiles/filedetails/?id=3754471128) | 读取感知配置中的受限参数 |
| BR.1 – 35 Angry Bots Patch | [Steam 工坊 1494536195](https://steamcommunity.com/sharedfiles/filedetails/?id=1494536195) | 读取敌方配装定义 |
| TCE – The Co-Op Experience | [Steam 工坊 2752265980](https://steamcommunity.com/sharedfiles/filedetails/?id=2752265980) | 读取武器分类和行为定义 |

游戏与工坊资源不随本项目的 ZIP 重分发。本项目尚无独立工坊 ID；生成适配内容的跨客户端自动分发尚未完成双端验证。各项来源与许可见 [依赖说明](docs/DEPENDENCIES.md)。

### 项目与功能

Windows 上的 **Insurgency 2014** 本地合作启动器与 SourceMod 战术辅助插件。以公开版 **35 Angry Bots** 为基础，提供 AI 难度、个人复活、阶段失败重试、状态显示和离线复盘。

**1.0.8：在启动器内检查、安装或修复服务端，支持服务端与工坊资源跨盘存放。** 右上角“安装 / 修复”按钮位于语言选择上方，点击进入同名页面。地图订阅交给游戏和 Steam 管理；“局域网服务器设置”集中显示 LAN / Tailscale 连接信息。保留独立开服、两页预设、枪法／战术难度、中英文切换和离线复盘。

发布默认配置：Contact、20 名敌军、2 名友军、总体／枪法 4、战术 7、整图 10 轮；开局 5 次额外复活，新目标沿用本图最高额度，每次失败重试加 1。友军伤害、虚拟局域网兼容与游玩日志默认开启。

第二页 `Default`：我方 25 点、增强敌方 32 点；**闪光弹 : 手雷 = 3 : 4，子弹伤害 100%，手雷伤害 50%**。点“新建副本”后可编辑。伤害数字框允许输入 0–100；只影响敌方 Bot 对玩家及友军的相应伤害，不改变枪法、反应或射速。投掷比例在两种弹药和安全投掷条件均满足时生效，友军出手策略保持不变。

**截至本版本，友军 AI 尚未完成，跟随与掩护仍在改进中。**

支持游戏 Steam App **222880**，不是《Insurgency: Sandstorm》。项目优先验证单人本地体验，1–4 人合作是目标；跨电脑资源下载与所有地图的回滚仍需要更多实测。没有宣称取得或完整复刻某个私人服务器的配置。

| 模块 | 行为 |
| --- | --- |
| 开局与预设 | 首页保存、加载、导入、导出只作用于首页选项；第二页玩法配置单独管理，Default 不可覆盖。JSON 含明文名称 |
| 仅开服 | 不启动游戏；显示进程、地图、真人／队友／敌军人数、内存、服务端 FPS 和运行时间。关闭窗口转到托盘；可停止服务器或稍后启动客户端加入 |
| 难度 0–3 | 原版 AB 难度 |
| 难度 4–9 | 共用感知和协作能力，逐档调整瞄准误差、反应、点射间隔、投掷落点与爆炸后推进延迟；4 档为快速探头保留反击窗口 |
| 难度 10 | `impossible`，以快速而准确的头胸射击与及时反清为调校目标；不宣称已等同某个人类段位 |
| 独立战术难度 | 选择总体档位时自动同步；右侧可额外上调战术。例：总体 4、战术 10 保留 4 档枪法／反应，使用 10 档投掷精度及爆炸后推进时机。局内投票也分开，两项都写入复盘 |
| 敌人数 | 5 / 10 / 15 / 20 / 25 / 30 / 35，可独立于难度选择 |
| 个人复活 | 每人独立额度；开局额外复活可选 0–10 次，首次部署免费 |
| 中途加入 | 新玩家确认职业与装备后直接部署，继承其他真人当前剩余复活次数的最大值；重连保留自身额度。真人与 AI 队友合计最多 4 人，真人加入时优先移除 AI 队友 |
| 新目标额度 | 固定次数，或沿用本图曾分配的最高额度；攻转守不补满 |
| 失败重试 | 进攻、守点失败均恢复到该点的进攻开始；按设置增加并补满额度 |
| 状态显示 | 常驻显示 HP、护甲等级、敌人数、剩余复活及目标进度；只提示击杀 |
| 守点 | 敌方独占计时默认 180 秒；真人进入点内暂停；归零后失败重试 |
| 局内投票 | AI 难度、数量、队友增删；房主可免投票冷却 |
| 移动与协同 | 敌军保留有地面和碰撞检查的脱困、爆炸后短时推进；友军用原生导航追随玩家附近的位置，保留卡住后的有限回退。真实接敌时持枪掩护，不主动侧绕突击 |
| 玩家拾取 | 保留现有主、副武器，按原生规则补充投掷物；配装菜单确认仍允许换装 |
| 友军 Bot（未完成） | 跟随与掩护优先，分配侧面与后方射界；移动时持枪接敌，玩家持投掷物等道具时掩护来敌方向。路线有自由度，提前避让，窄路缩队让行，不扩大碰撞体。投掷前语音加文字提醒，至少等 0.8 秒才允许拉环 |
| 复盘 | 首页勾选记录；保存真人与 Bot 状态、接敌决策、投掷出手和爆炸、实际受击及射击抽样；日志页一键导出同局各分段和摘要 ZIP |

增强 AI 包含听觉、记忆、共享情报、预瞄、投掷、切角、局部侧路和掩体辅助。目视和直视威胁须通过实际射线、烟雾、闪光检查；声音和共享情报保留位置快照，不持续读取躲藏者坐标。未拉环的 Bot 被直视时可切枪；已拉环的投掷保持对视角和武器的控制直至出手。敌方同时准备投掷最多两人，其余持枪或排队；出手即释放名额，等待不消耗投掷冷却。

友军逐 Bot 射击档位随敌方变化：敌 4/5/6 → 友 4，敌 7/8/9/10 → 友 5/6/7/8。友军行为仍以跟随、掩护和保守反清为先；原生 AI cvar 仍是全局设置，映射针对本插件的逐 Bot 控制。友军购买计划先按 25 点预算裁剪，再由原生系统购买，出生后校准个人补给计数；敌方加强配装默认 32 点，设置页只保留这一处敌方点数入口。隔离测试实际读到友军 2 闪光 + 2 破片、总点数 25；敌军数量随原生职业和携行具变化，不承诺所有职业携弹一致。真人仍可手动改装。隔离测试的范围及未完成的真人听感、复杂交战验证见本版验证记录。投掷提醒使用本体 Security 语音，无需额外音效订阅。

“玩法设置 / 依赖状态”左侧显示来源与安装状态，点击打开原作者页面；右侧按功能连续滚动。四项工坊与自爆兵固定启用，AI 内部调参不向玩家开放。加载旧预设时会统一必需依赖和隐藏参数，保留公开的玩法设置。

### 下载与第一次安装

1. 从 [Releases](https://github.com/ishtli/Insurgency-LAN-Tactical/releases) 下载 **Windows 发布 ZIP**，完整解压。不要只取出 EXE，也不要把 GitHub 的 `Source code.zip` 当成成品。
2. 安装正版游戏与 Steam，订阅下表的工坊内容，等待下载完成。
3. 运行 `InsurgencyLAN.exe`，点击右上角 **安装 / 修复**，先“检查环境”，需要时点击“一键安装 / 修复”。首次会从 Valve 下载数 GB 的服务端文件，再安装官方 Metamod / SourceMod 和配套插件。进度、结果与取消按钮都在页面内，无需运行安装脚本。
4. 回到首页，点“刷新下载”，确认依赖齐备，加载 `TacticalRehearsal-Main`，选择 Checkpoint 地图，再点“开始本地游戏 / 开局域网房”。日常开局不需要游戏控制台。

已有服务端可在安装页选择原目录，修复复用下载、保留配置并备份替换文件。服务端和游戏可以在不同磁盘：首次跨盘开局建立资源缓存，之后复用，Steam 更新后按文件刷新。详见 [安装说明](docs/INSTALL.md)。环境检查验证文件，不替代实际开局验证。

右上角选择 **简体中文 / English**，无需重启启动器；语言选择单独保存，不改变预设或游戏显示设置。英文覆盖启动器页面、选项、提示和新生成的复盘摘要；游戏内 HUD／聊天文本不在本次完整英文化范围内。

战术只允许与总体相同或更高。原版 AB 0–3 的原生行为没有独立战术档位，因此这些总体档位提供“同步原版”及额外的 4–10 增强战术。首次跨入增强战术会使用现有 BR/TCE 配装层；局内跨越原版／增强边界会提示并重载当前地图。两项相同时保持旧版对应档位；视听、记忆、协作与安全检查在增强档位均保留，战术上调不会变成实时透墙跟踪。

### 其他外部依赖

| 内容 | 来源 | 用途 |
| --- | --- | --- |
| SuicideBomber | [rrrfffrrr / vulpes33](https://github.com/vulpes33/Insurgency-server-plugins) | 固定启用的自爆兵，MIT 来源，包含源码与编译插件 |

地图、SteamCMD、Metamod 和 SourceMod 运行时也不随本项目发布包重分发。

本版使用无医护装备列表并保留自爆兵，无需额外医疗插件。旧预设自动迁移；不删除用户插件文件或修改工坊原文件。详见 [依赖说明](docs/DEPENDENCIES.md)。

### 复活设置与局域网

首页只保留开局次数、每次重试增量、固定 / 沿用最大额度；两个互斥选项都可直接点击切换。重生等待、重试上限、重生点后退、守点计时等在“玩法设置 / 依赖状态”的对应功能区调整；关闭阶段模块后首页对应区域变灰，已有数值保留。

开局预设保存在启动器旁的 `presets/`，第二页玩法配置在 `presets/gameplay/`，两者互不覆盖。内置 `Default` 只读；修改前点“新建副本”，保存后可单独选择、导入或导出。首页日志开关仍属于开局预设。文件名与 JSON 都包含明文名称。旧整套预设在首页加载时只提取首页选项；在第二页导入时只提取玩法设置。启动时会将旧 Main 的非默认玩法保存为独立迁移配置。升级时先关闭旧房间及启动器，再复制整个旧 `presets/` 文件夹（含子目录）到新版。

只开房间：先选好首页和第二页配置，再到“仅开服 / 服务器状态”点“仅启动服务器”。就绪后可以分享地址；房主不必进入游戏。关闭启动器窗口会进入托盘继续监控，点击“停止服务器”或托盘“停止房间并退出”才结束独立房间。以后点“启动游戏并加入”也可以，退出该客户端不会关服。首页原有一键开局仍在退出游戏后自动关服。

“沿用最大额度”指本图曾分配的最高额外复活额度，包含失败重试增加的额度，**不是剩余未用次数**。默认个人复活等待 7 秒；AI 队友的生死和额度不参与真人失败判断。

“局域网服务器设置”提供网卡选择、刷新与地址 / 加入链接复制。普通 LAN 使用游戏服务器浏览器；Tailscale 使用好友可访问的地址或链接，不会自动转发 LAN 广播。朋友无需启动器，但跨客户端适配内容的传递尚未完成双端回归，不保证仅订阅就能完整自动配置。不要向公网开放 RCON 端口。

地图在游戏或 Steam 工坊中订阅、下载；首页“刷新下载”读取已下载的合作地图，不再提供固定推荐清单。旧预设指定但未下载的地图保留名称，并在开局检查中提示补齐资源。

### 离线复盘

首页“虚拟局域网兼容”右侧的“记录游玩日志”控制开关。日志位于服务端 `insurgency/addons/sourcemod/data/lan-replays`；“日志 / 复盘”可读取摘要、导出同局复盘包。导出的 ZIP 包含同一局的所有分段、文本和 JSON 摘要，不包含预设、RCON 配置或原始服务器日志。

保存配置、阶段、复活与实际受击；真人状态每秒一次、Bot 每两秒一次，关键 AI 决策和投掷事件单独记录，敌方子弹仍限速抽样。64 MiB 自动续写下一段，不删除旧记录。不记录昵称、SteamID、IP、聊天或 RCON 密码，不自动上传。受击事件数不等于子弹数，射击采样不能计算完整命中率；日志也不能代替客户端画面验证。详见 [日志口径](docs/REPLAY.md)。

### 从源码构建与发布

需要 Windows、系统 .NET Framework 4.x 编译器和 PowerShell。构建脚本可从官方地址下载并校验固定版本 SourceMod SDK，也可传入已有 `scripting` 目录：

```powershell
.\scripts\build.ps1 -SelfTest
# 使用已有 SDK：
.\scripts\build.ps1 -SourceModScripting 'C:\SDK\sourcemod\scripting' -SelfTest
.\scripts\package.ps1 -Version 1.0.8
```

输出在 `dist/`：完整 Windows ZIP 与 `SHA256SUMS.txt`。只上传这些公开成品；不要上传自己的 `presets/`、`server-path.txt`、实战日志、服务端目录、RCON 配置或游戏资源。源码授权文件与对应 SourcePawn 源码随包提供。

CI 执行 Windows 构建、自测与干净打包。数学、模拟与界面自测不替代真人客户端、各地图出生点、阶段恢复和多机联机验证。

### 问题反馈与许可

在 [Issues](https://github.com/ishtli/Insurgency-LAN-Tactical/issues) 提供版本、地图、难度、模组开关、复现步骤。先查看日志内容再决定是否公开附上；不要提交密码、身份信息或未经检查的完整控制台日志。

本项目代码采用 [GPL-3.0-or-later](LICENSE)。SuicideBomber 保留 [MIT 许可](LICENSES/SuicideBomber-MIT.txt)，gamedata 和 SourceMod 相关声明见 [依赖说明](docs/DEPENDENCIES.md)。工坊内容、游戏和其他外部项目保留各自权利；本仓库不是它们的官方发布渠道。

---

## English

### Steam Workshop support

Subscribe to these four Steam Workshop items and let Steam finish downloading them. The launcher reads the local subscriptions after **Refresh Downloads** and generates runtime adapter settings; it does not execute subscribed CFG files or modify the downloaded items.

| Workshop item | Subscribe | Used for |
| --- | --- | --- |
| 35 Angry Bots | [Steam Workshop 859127166](https://steamcommunity.com/sharedfiles/filedetails/?id=859127166) | Base gameplay, equipment and assets |
| Realistic bots | [Steam Workshop 3754471128](https://steamcommunity.com/sharedfiles/filedetails/?id=3754471128) | Bounded perception parameters |
| BR.1 – 35 Angry Bots Patch | [Steam Workshop 1494536195](https://steamcommunity.com/sharedfiles/filedetails/?id=1494536195) | Enemy loadout definitions |
| TCE – The Co-Op Experience | [Steam Workshop 2752265980](https://steamcommunity.com/sharedfiles/filedetails/?id=2752265980) | Weapon categories and behavior definitions |

The ZIP does not redistribute game or Workshop assets. This project has no separate Workshop ID, and automatic distribution of its generated adapter to another client has not passed two-client testing. See [DEPENDENCIES.md](docs/DEPENDENCIES.md) for sources and licenses.

### Project and features

**Insurgency LAN Tactical 1.0.8** is a Windows launcher and SourceMod gameplay helper for **Insurgency (2014), Steam App 222880**. It builds on the public 35 Angry Bots Workshop package. This is not a Sandstorm mod or an exact reproduction of a private server.

The project prioritizes locally tested single-player co-op. A 1–4 player LAN workflow is intended, but multi-client resource distribution and every map's restart/spawn behavior are not fully validated.

New in 1.0.8: **Install / Repair** checks and installs the server inside the launcher, with progress and cancellation. The button above the language selector opens the same tab. Cross-drive Workshop mounts use a reusable cache; **LAN server settings** replaces the map recommendation/sharing page. Retained features include **Server only / Status**, separate opening and gameplay presets, and a read-only gameplay `Default`. Its defaults are friendly supply 25, enhanced enemy supply 32, **flash : frag 3 : 4, bullet damage 100%, frag damage 50%**. Create a copy to edit; damage inputs accept integers from 0 to 100. The ratio choices are 1:1, 3:4, 4:3, 1:2 and 2:1, applied when both types have ammo and a safe throwing opportunity. Friendly throwing policy stays unchanged. Scaling affects enemy Bot bullets and M67/F1 blasts against security players/Bots only; it does not alter accuracy, reaction, flash effects, rockets, suicide bombers or objectives.

New human arrivals deploy after choosing a class/loadout, inheriting the highest remaining quota among existing humans. Reconnecting identities retain their own quota. Humans plus friendly Bots are capped at four; human arrivals displace Bots. Friendly Bots remain capped at two.

- Checkpoint map selection, saved profiles with readable JSON filenames, load/save/import/export/delete, independent AI difficulty, enemy count and friendly bots. The default profile is `TacticalRehearsal-Main`: Contact, 20 enemies, 2 friendlies, overall/shooting 4, tactics 7, 10 rounds, 5 extra starting lives, carry the highest allowance, and +1 life per retry. Friendly fire, virtual LAN compatibility and logs are on.
- Original AB levels 0–3; shared perception/teamwork at 4–10 with graded aim, reaction, burst gaps, grenade error and post-blast timing. Level 4 rewards quick peeks but corrects its aim during sustained exposure. **`impossible`** targets strong human-like execution; equivalence to a human skill rank is not established.
- Separate **Overall / shooting** and **AI tactics** selectors. Choosing overall resets tactics to match; tactics can then be raised independently. Overall 4 / tactics 10 retains tier-4 aim and reaction with tier-10 grenade accuracy and post-blast timing. Native tiers 0–3 offer their matching native behavior or enhanced tactics 4–10. Crossing into enhanced tactics also selects the existing BR/TCE loadout layer. In-room votes retain both values; crossing the native/enhanced boundary reloads the map with a warning.
- Individual extra-respawn quotas, opening allowance 0–10, fixed or highest-allocated quota at the next objective.
- Failed attacks and defenses restart the attack on that objective, add the configured allowance and refill personal quotas. Attack-to-defense preserves remaining lives.
- Persistent HP, armor tier, enemy count, lives and objective status; kill confirmation only.
- Enemy-exclusive defense timer, votes, friendly-bot management and safer fallback spawn locations.
- Collision/ground-checked local recovery for blocked bots, preserving known cover. At most two informed enemies attempt a short post-blast push, with difficulty-dependent delay and aborts for blocked routes or incoming fire.
- Friendly shooting grades map enemy 4/5/6 to friend 4, then enemy 7/8/9/10 to friend 5/6/7/8. Follow and gun cover take priority. A route corridor permits side lanes and shortcuts; predictive spacing, yielding and bounded backtracking avoid crowding without larger collision hulls. Rear/side sectors retain coverage. New throws require stock voice plus text warning, followed by at least 0.8 seconds before priming.
- A home-page logging switch, actor states and AI decision/grenade events, automatic 64 MiB rotation and one ZIP export containing all same-session parts and offline summaries. No automatic uploads.

Friendly and enemy reports stay within their teams. Sight and direct-aim detection honor physical obstruction, smoke and flash; shared positions are snapshots. Unprimed throws can switch to self-defense; primed throws keep command ownership through release. Enemy preparation is queued with two slots, released at actual throw, preserving gun cover without consuming cooldown while waiting.

**Friendly AI remains unfinished; following and cover are still under development.** Ground-loot protection preserves a human player’s current firearms while native grenade pickup remains available. Friendly following combines engine navigation, physically connected points from the leader’s grounded route and reachable nearby positions on the correct floor.

Friendly per-bot shooting follows the grade mapping above; native cvars remain global. Buy plans are clipped to the selected friendly budget before native purchase, then per-client totals are normalized; defaults are 25 for friendlies and 32 for enhanced enemies. Earlier isolated-server inventory checks found two flashes/two frags and 25 supply for friends. Enemy capacity varies by role/carrier. Human players can edit their kits. Follow feel, audible warnings and complex multi-map engagements still require human checks; see the 1.0.5 validation record.

The settings tab shows required dependency status/source links on the left and functional sections in one scrollable right pane. Required modules stay enabled; hidden AI knobs are normalized on profile load. Only one enhanced-enemy supply control is exposed.

### Installation

1. Download the **Windows release ZIP** from [Releases](https://github.com/ishtli/Insurgency-LAN-Tactical/releases) and extract the entire folder. GitHub's source ZIP is not a ready-to-run build.
2. Install the original game and subscribe to the four Workshop items linked above.
3. Open `InsurgencyLAN.exe`, choose **Install / Repair → Check environment**, then **Install / Repair Server** if needed. The launcher downloads Valve server files and verified official Metamod/SourceMod archives, then deploys bundled plugins. Progress and cancellation are in the same tab; no setup script is required.
4. Return home, refresh downloads, confirm dependencies, choose a Checkpoint map and start a local room. Routine play requires no game-console commands.

Existing servers can be selected on the installation tab. Repair reuses downloads, preserves settings and backs up replaced files. Cross-drive mounts use a persistent server-side cache, refreshed when Steam updates the source files. File checks do not replace an actual launch test.

See [INSTALL.md](docs/INSTALL.md) for an existing server or custom path. Select **English** at the top right to switch the launcher immediately; the preference is stored separately from gameplay profiles. Pages, settings, messages and newly generated review summaries are localized. In-game HUD/chat strings are not fully translated by this release. Display settings remain untouched.

### Dependencies

Server runtime archives are not redistributed. SuicideBomber is included with its MIT source and notice.

No external medical plugin is required. Native and enhanced theaters use non-medical equipment and retain suicide bombers. Legacy profiles migrate without deleting owner plugin files or modifying Workshop originals.

### Profiles, networking and logs

The home page contains only opening lives, retry increment and fixed/highest quota selection. Advanced options and the module toggle remain under module settings; disabling the module grays out the home controls without erasing values.

Opening presets live in `presets/`; gameplay configurations live in `presets/gameplay/`. Loading either leaves the other page unchanged. `Default` is embedded and read-only; use **New Copy** to edit it. The logging switch belongs to opening presets. Legacy whole-profile files can be loaded on the home page for opening settings or imported on page two for gameplay settings. Existing non-default Main gameplay is preserved as a separate migrated configuration at startup. Close the old room and launcher, then copy the entire old `presets/` tree into the new folder when upgrading.

Choose **Server only / Status → Start Server Only** to host without starting a client. It uses both pages' current settings and monitors process health, map, population, FPS, memory and uptime. Closing the launcher window hides it to the tray and keeps monitoring. Use **Stop Server** or the tray's stop-and-exit action to end the room. You can launch a client and join later; exiting it leaves this independent server running. The original home-page one-click mode still stops its server when its client exits.

The highest quota is the largest **allocated** allowance reached on this map, including retry bonuses, not the unused remainder. Personal respawn defaults to 7 seconds; friendly bots do not determine human-team retry eligibility.

**LAN server settings** provides interface selection and address/join-link copying. Use the game's LAN browser on a physical LAN, or a reachable IP/link over Tailscale, which does not carry LAN broadcasts automatically. Friends do not need the launcher, but complete second-client adapter distribution remains unverified. Do not expose RCON publicly.

Manage map subscriptions/downloads in the game or Steam Workshop, then refresh downloads on the home tab. There is no fixed recommendation list. Missing maps from old presets retain their name and are flagged before launch.

Per-map logs are under `insurgency/addons/sourcemod/data/lan-replays` in the server directory. The launcher can generate/read offline summaries. Logs avoid player names, SteamIDs, IPs, chat and RCON passwords. Damage events, shotgun pellets and sampled shots have different counting semantics; see [REPLAY.md](docs/REPLAY.md).

### Build, package and license

On Windows with .NET Framework 4.x and PowerShell:

```powershell
.\scripts\build.ps1 -SelfTest
.\scripts\package.ps1 -Version 1.0.8
```

The build downloads a pinned official SourceMod SDK when no local scripting path is provided. `dist/` contains the complete Windows ZIP and SHA-256 checksum. The release omits personal profiles, server paths, logs, credentials and game/Workshop assets.

CI builds, self-tests and packages on Windows. Automated checks do not establish real in-game balance, full-map correctness or multi-client compatibility. Report reproducible issues without exposing private logs or credentials.

Project code: [GPL-3.0-or-later](LICENSE). SuicideBomber: [MIT](LICENSES/SuicideBomber-MIT.txt). Upstream gamedata, SourceMod notices and all external dependencies are listed in [DEPENDENCIES.md](docs/DEPENDENCIES.md).
