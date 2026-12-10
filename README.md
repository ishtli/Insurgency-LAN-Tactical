# 叛乱局域网战术版 / Insurgency LAN Tactical

[中文说明](#中文说明) · [English](#english) · [下载 / Releases](https://github.com/ishtli/Insurgency-LAN-Tactical/releases)

## 中文说明

### 创意工坊支持

先在 Steam 订阅下列四项，并等待游戏下载完成。启动器点“刷新下载”后读取本机已下载的工坊内容，生成运行时适配设置；不会执行订阅包里的 CFG，也不会改动订阅原文件。

| 创意工坊内容 | 订阅链接 | 本项目中的用途 |
| --- | --- | --- |
| 35 Angry Bots（35ABMAIN） | [Steam 工坊 859127166](https://steamcommunity.com/sharedfiles/filedetails/?id=859127166) | 基础玩法、装备和素材 |
| Realistic bots | [Steam 工坊 3754471128](https://steamcommunity.com/sharedfiles/filedetails/?id=3754471128) | 读取感知配置中的受限参数 |
| BR.1 – 35 Angry Bots Patch | [Steam 工坊 1494536195](https://steamcommunity.com/sharedfiles/filedetails/?id=1494536195) | 读取敌方配装定义 |
| TCE – The Co-Op Experience | [Steam 工坊 2752265980](https://steamcommunity.com/sharedfiles/filedetails/?id=2752265980) | 读取武器分类和行为定义 |

游戏与工坊资源不随本项目的 ZIP 重分发。本项目尚无独立工坊 ID；生成适配内容的跨客户端自动分发尚未完成双端验证。各项来源与许可见 [依赖说明](docs/DEPENDENCIES.md)。

### 项目与功能

Windows 上的 **Insurgency 2014** 本地合作启动器与 SourceMod 战术辅助插件。以公开版 **35 Angry Bots** 为基础，提供 AI 难度、个人复活、阶段失败重试、状态显示和离线复盘。

**1.0.1：改善卡住后的寻路恢复；投掷物爆炸后敌军可短暂推进；友军 Bot 接入固定 4 档战术辅助。** 10 档名称仍为 `impossible`。

支持游戏 Steam App **222880**，不是《Insurgency: Sandstorm》。项目优先验证单人本地体验，1–4 人合作是目标；跨电脑资源下载与所有地图的回滚仍需要更多实测。没有宣称取得或完整复刻某个私人服务器的配置。

| 模块 | 行为 |
| --- | --- |
| 开局与预设 | 选择 Checkpoint 地图、敌人数、友方 AI、独立难度，保存整套设置 |
| 难度 0–3 | 原版 AB 难度 |
| 难度 4–9 | 共用增强战术能力，逐档调整瞄准、反应和射击节奏 |
| 难度 10 | `impossible`，保留既有最高档参数 |
| 敌人数 | 5 / 10 / 15 / 20 / 25 / 30 / 35，可独立于难度选择 |
| 个人复活 | 每人独立额度；开局额外复活可选 0–10 次，首次部署免费 |
| 新目标额度 | 固定次数，或沿用本图曾分配的最高额度；攻转守不补满 |
| 失败重试 | 进攻、守点失败均恢复到该点的进攻开始；按设置增加并补满额度 |
| 状态显示 | 常驻显示 HP、护甲等级、敌人数、剩余复活及目标进度；只提示击杀 |
| 守点 | 敌方独占计时默认 180 秒；真人进入点内暂停；归零后失败重试 |
| 局内投票 | AI 难度、数量、队友增删；房主可免投票冷却 |
| 移动与协同 | 卡住约 1 秒后交还原生寻路 1.5 秒；敌人爆炸后最多两名知情队员尝试 1.5 秒推进，路径受阻即停止 |
| 友军 Bot | 固定使用 4 档战术控制；玩家持主副武器时可用库存投掷物反清；玩家使用其他物品时持枪掩护；落后于玩家约 1200 游戏单位时可用原生冲刺追赶 |
| 复盘 | 每张地图独立 JSONL；退出房间后自动生成文本与 JSON 摘要 |

增强 AI 包含听觉、记忆、共享情报、预瞄、投掷、切角、局部侧路和掩体辅助。友军与敌军各自共享本阵营情报，投掷前仍检查库存、弹道和己方安全。友军固定 4 档指本插件的逐 Bot 战术和射击控制；游戏原生 AI cvar 仍为全局设置。部分开启的听觉和共享功能会提供精确位置快照；这些是玩法辅助机制。投掷、绕行、重生位置等仍受原生导航和地图实体限制。

### 下载与第一次安装

1. 从 [Releases](https://github.com/ishtli/Insurgency-LAN-Tactical/releases) 下载 **Windows 发布 ZIP**，完整解压。不要只取出 EXE，也不要把 GitHub 的 `Source code.zip` 当成成品。
2. 安装正版游戏与 Steam，订阅下表的工坊内容，等待下载完成。
3. 新机器双击 `SetupServer.cmd`，确认后安装本地专用服务器及官方 Metamod / SourceMod。首次会从 Valve 下载数 GB 的服务端文件，需要网络和可用磁盘空间。安装器校验下载档案的 SHA-256，不启动游戏，不安装医疗包，不更改防病毒或防火墙设置。
4. 运行 `InsurgencyLAN.exe`，点“刷新下载”，加载 `35ABMAIN`，选择已下载的 Checkpoint 地图，再点“开始本地游戏 / 开局域网房”。日常开局不需要游戏控制台。

已有服务端可按 [安装说明](docs/INSTALL.md) 指向现有目录，不必重复下载。第一次装服不等于已完成一次游戏验证：SDK、Steam 或游戏更新可能需要调整运行时与 gamedata。

### 其他外部依赖

| 内容 | 来源 | 用途 |
| --- | --- | --- |
| SuicideBomber | [rrrfffrrr / vulpes33](https://github.com/vulpes33/Insurgency-server-plugins) | 可选自爆兵，MIT 来源，发布包含源码与编译插件 |
| Lua Health Kit 1.6 | [D.Freddo，上游镜像](https://github.com/thecannons/Insurgency-dy-sourcemod/blob/master/scripting/c_lua_healing_script.sp) | 可选医疗包，需自行取得兼容插件 |

地图、SteamCMD、Metamod 和 SourceMod 运行时也不随本项目发布包重分发。

**医疗包说明：** 公开包没有包含 Lua Health Kit 的源码或二进制，因为上述镜像未提供可确认的独立许可声明。工厂预设关闭医疗包；自行安装兼容的 `healthkit.smx` 后可在模组设置启用。已有用户安装不会被删除或替换。没有自制右键直接回血逻辑，没有除颤器。完整来源、许可与版本见 [依赖说明](docs/DEPENDENCIES.md)。

### 复活设置与局域网

首页只保留开局次数、每次重试增量、固定 / 沿用最大额度。重生等待、重试上限、重生点后退、守点计时等在“订阅 / 模组设置 → 复活点与重试设置”调整；关闭模块后首页对应区域变灰，已有数值保留。

“沿用最大额度”指本图曾分配的最高额外复活额度，包含失败重试增加的额度，**不是剩余未用次数**。默认个人复活等待 7 秒；AI 队友的生死和额度不参与真人失败判断。

普通 LAN 使用游戏服务器浏览器；Tailscale 等虚拟局域网使用房间分享页的地址 / 加入链接。Tailscale 不会自动转发原生 LAN 广播。本项目没有独立工坊 ID，生成适配定义的跨客户端传递尚未完成双端回归，不保证朋友仅订阅就能完整自动配置。不要向公网开放 RCON 端口。

### 离线复盘

日志位于服务端目录下 `insurgency/addons/sourcemod/data/lan-replays`。启动器“日志 / 复盘”页可以读取、生成摘要和打开文件夹；正常关闭本次房间后自动生成 `.review.txt` 与 `.review.json`。

保存配置变化、目标推进、失败重试、个人复活、实际受击，以及限速抽样的 Bot 出枪数据。不记录昵称、SteamID、IP、聊天或 RCON 密码，不自动上传。受击事件数不等于子弹数，射击采样不能用来计算完整命中率。详见 [日志口径](docs/REPLAY.md)。

### 从源码构建与发布

需要 Windows、系统 .NET Framework 4.x 编译器和 PowerShell。构建脚本可从官方地址下载并校验固定版本 SourceMod SDK，也可传入已有 `scripting` 目录：

```powershell
.\scripts\build.ps1 -SelfTest
# 使用已有 SDK：
.\scripts\build.ps1 -SourceModScripting 'C:\SDK\sourcemod\scripting' -SelfTest
.\scripts\package.ps1 -Version 1.0.1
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
| 35 Angry Bots (35ABMAIN) | [Steam Workshop 859127166](https://steamcommunity.com/sharedfiles/filedetails/?id=859127166) | Base gameplay, equipment and assets |
| Realistic bots | [Steam Workshop 3754471128](https://steamcommunity.com/sharedfiles/filedetails/?id=3754471128) | Bounded perception parameters |
| BR.1 – 35 Angry Bots Patch | [Steam Workshop 1494536195](https://steamcommunity.com/sharedfiles/filedetails/?id=1494536195) | Enemy loadout definitions |
| TCE – The Co-Op Experience | [Steam Workshop 2752265980](https://steamcommunity.com/sharedfiles/filedetails/?id=2752265980) | Weapon categories and behavior definitions |

The ZIP does not redistribute game or Workshop assets. This project has no separate Workshop ID, and automatic distribution of its generated adapter to another client has not passed two-client testing. See [DEPENDENCIES.md](docs/DEPENDENCIES.md) for sources and licenses.

### Project and features

**Insurgency LAN Tactical 1.0.1** is a Windows launcher and SourceMod gameplay helper for **Insurgency (2014), Steam App 222880**. It builds on the public 35 Angry Bots Workshop package. This is not a Sandstorm mod or an exact reproduction of a private server.

The project prioritizes locally tested single-player co-op. A 1–4 player LAN workflow is intended, but multi-client resource distribution and every map's restart/spawn behavior are not fully validated.

- Checkpoint map selection, saved profiles, independent AI difficulty, enemy count and friendly bots.
- Original AB levels 0–3; shared enhanced tactics with graded aiming/shooting at 4–9; level 10 named **`impossible`**. Renaming 10 does not raise its parameters.
- Individual extra-respawn quotas, opening allowance 0–10, fixed or highest-allocated quota at the next objective.
- Failed attacks and defenses restart the attack on that objective, add the configured allowance and refill personal quotas. Attack-to-defense preserves remaining lives.
- Persistent HP, armor tier, enemy count, lives and objective status; kill confirmation only.
- Enemy-exclusive defense timer, votes, friendly-bot management and safer fallback spawn locations.
- Brief native navigation recovery for blocked bots; up to two informed enemies may push for 1.5 seconds after their grenade detonates, stopping on blocked routes or incoming fire.
- Friendly bots use fixed level-4 per-bot tactical control. They may counterclear with carried grenades while a nearby player holds a primary or secondary, and cover with guns while that player uses another item. Native sprint is allowed to catch up beyond roughly 1,200 game units.
- Local JSONL logs and offline review summaries, with throttled shot samples and no automatic uploads.

AI helpers include hearing, remembered/shared contacts, pre-aim, grenades, corner checks, local flanking and cover. Friendly and enemy reports stay within their own teams. Fixed level 4 applies to this plugin's per-bot control; the game's native AI cvars remain global. Some enabled hearing/sharing mechanisms grant exact position snapshots. Navigation and native map behavior still limit results.

### Installation

1. Download the **Windows release ZIP** from [Releases](https://github.com/ishtli/Insurgency-LAN-Tactical/releases) and extract the entire folder. GitHub's source ZIP is not a ready-to-run build.
2. Install the original game and subscribe to the four Workshop items linked above.
3. On a fresh machine, run `SetupServer.cmd`. After confirmation it downloads several GB of Valve server files and official Metamod/SourceMod archives, verifying their pinned SHA-256 hashes. It does not start a room or change antivirus/firewall settings.
4. Open `InsurgencyLAN.exe`, refresh downloads, choose a Checkpoint map and start a local room. Routine play requires no game-console commands.

See [INSTALL.md](docs/INSTALL.md) for an existing server or custom path. The launcher is in Chinese; this README provides an English usage guide.

### Dependencies and medical support

Server runtime archives are not redistributed. SuicideBomber is included with its MIT source and notice.

**Lua Health Kit is an optional external dependency and is disabled in the public factory profile.** Its cited mirror has no independently confirmed license declaration, so neither its code nor binary is redistributed here. Obtain a compatible `healthkit.smx` yourself before enabling it. Existing local installations are not removed. No custom instant right-click heal or defibrillator is included.

### Profiles, networking and logs

The home page contains only opening lives, retry increment and fixed/highest quota selection. Advanced options and the module toggle remain under module settings; disabling the module grays out the home controls without erasing values.

The highest quota is the largest **allocated** allowance reached on this map, including retry bonuses, not the unused remainder. Personal respawn defaults to 7 seconds; friendly bots do not determine human-team retry eligibility.

Use native server browsing on a physical LAN or share an IP/join link over Tailscale. Tailscale does not automatically carry native LAN discovery broadcasts. This project has no Workshop ID for its generated adapter; complete second-client distribution is not guaranteed. Do not expose RCON publicly.

Per-map logs are under `insurgency/addons/sourcemod/data/lan-replays` in the server directory. The launcher can generate/read offline summaries. Logs avoid player names, SteamIDs, IPs, chat and RCON passwords. Damage events, shotgun pellets and sampled shots have different counting semantics; see [REPLAY.md](docs/REPLAY.md).

### Build, package and license

On Windows with .NET Framework 4.x and PowerShell:

```powershell
.\scripts\build.ps1 -SelfTest
.\scripts\package.ps1 -Version 1.0.1
```

The build downloads a pinned official SourceMod SDK when no local scripting path is provided. `dist/` contains the complete Windows ZIP and SHA-256 checksum. The release omits personal profiles, server paths, logs, credentials and game/Workshop assets.

CI builds, self-tests and packages on Windows. Automated checks do not establish real in-game balance, full-map correctness or multi-client compatibility. Report reproducible issues without exposing private logs or credentials.

Project code: [GPL-3.0-or-later](LICENSE). SuicideBomber: [MIT](LICENSES/SuicideBomber-MIT.txt). Upstream gamedata, SourceMod notices and all external dependencies are listed in [DEPENDENCIES.md](docs/DEPENDENCIES.md).
