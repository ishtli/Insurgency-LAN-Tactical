# 1.0.5：跟随路线、Bot 姿态与升级修复

## 创意工坊支持

继续通过 Steam 订阅并读取 **35AB、Realistic bots、BR.1、TCE** 的原作者内容；[订阅链接、医疗包来源与依赖说明](DEPENDENCIES.md)。医疗包沿用原作者行为，投掷提醒使用游戏本体语音。本版没有新增工坊依赖，不重分发游戏或工坊资源。

## 本版变化

- **改善队友跨楼层、转角和受阻后的归队。** 原生导航负责无法直接连通的区域；有玩家实际走过、且角色能够通行的路段时，队友可以沿路接近或安全抄近路。
- 接近玩家后选择可通行的侧后方位置，不要求与玩家同楼层或站在同一级台阶上。修复队形目标落到墙后、楼梯边缘落脚检查过严、下楼入口被较新的路点挤掉等问题。
- **本机友军上限统一为 2 名。** 启动器、局内增减和预设校验保持一致，旧预设的 3 名自动迁移为 2 名。窄门、楼梯增加固定位置、有限等待时间的让行站位；已经站稳掩护的前卫不会让后卫反复后退。
- 限制旧跟随目标的保留时间；连续受阻不会不断推迟重新规划。保留普通移动、软避让和有限回退，不靠瞬移归队，也不扩大碰撞体。
- 跟随与持枪掩护继续优先：移动时兼顾已知威胁，玩家持道具时不新开投掷动作，后卫保留后方射界；瞄准转向与行进方向分别处理。
- 修复低掩体探头窗口被蹲起过渡耗尽的问题；实际起身后才计算射击窗口。按落脚高度检查遮挡，探头选位要求通向已知威胁的实际开口，避免把露出肩膀误当成能越过窗台开火。
- 已在合法附近掩护位置站稳的前卫可准备安全投掷，不再被旧理想队形的位置误差永久拦住。移动归队、玩家持道具和后卫留枪的优先级保持不变。
- 修复原生选枪反复打断投掷、重置掏出计时直至超时的问题。投掷动作接管期间保留正确的武器；未拔销时仍可因自保或归队取消，出手后正常切回枪。复盘增加具体取消原因。
- **双方 Bot 蹲起限速，友军始终禁止趴下。** 普通蹲起意图需持续 0.25 秒才能执行，切换后至少保留 0.8 秒，动作仍使用原生过渡。低矮通道和退出被禁止的趴伏属于安全例外。敌方仅在停稳、能看见敌人且所有对手均在约 40 米外时允许原生趴伏；进入约 30 米内或离开稳定交火条件就退出。不会让所有远处敌人强制趴下。
- **修复旧安装只更新插件、漏更新接口配置的问题。** 启动时成套同步生产插件与 `gamedata`，保留备份，失败恢复原文件；开服还要核对导航和拾取保枪接口是否实际加载，避免静默运行缺功能的版本。
- 复盘记录新增目标高度、附近选位、路线衔接、让行站位和移动指令方向，便于区分附近可达、隔层错位和路径受阻。延续 1.0.4 的玩家拾取保枪修复、既有射击分档及预设兼容性，不改显示设置。

**截至本版本，友军 AI 尚未完成，跟随与掩护仍在改进中。** 本次使用隔离服务端的受控路线和真实 Bot 武器对战验证；不能代表全部地图、真人完整战斗和长局表现。测量结果与未覆盖范围见 [验证记录](VALIDATION_1.0.5.md)。

## 安装

完整解压 `Insurgency-LAN-Tactical-1.0.5-windows.zip`，保留同目录的 `server-plugins`。升级前退出旧启动器和它启动的本地房间；将旧目录的 `presets` 复制到新目录即可保留个人预设。首次使用按 README 完成工坊订阅、服务端和外部医疗包安装。

## English

Workshop support: retain the original subscriptions listed in [dependencies](DEPENDENCIES.md). No new Workshop dependency is introduced; game and Workshop assets are not redistributed.

- Improve friendly regrouping across floors and obstructed corners. Use native navigation where needed, and physically connected points from the leader's grounded route where available. Safe shortcuts are allowed.
- Choose physically reachable nearby positions without requiring equal floors or stair elevations. Avoid offsets behind walls, stale destinations, overly strict stair-edge checks and starving a reachable stair entrance behind newer waypoints.
- Cap friendlies at two across the launcher, votes and profile validation; migrate legacy three-bot profiles. Use fixed, bounded passage-waiting positions without repeatedly retreating behind a settled guard.
- Keep replanning deadlines bounded during continuous obstruction. Preserve soft separation, normal movement and bounded recovery without teleporting or enlarging collision hulls.
- Retain follow and gun-cover priority, utility-in-hands cover, rear sectors and independent aiming/movement directions. Add target elevation and route-mode diagnostics to replay logs.
- Start cover-peek firing windows after the body finishes standing. Evaluate cover at the grounded height and require a real opening toward the remembered threat, rather than treating an exposed shoulder as a clear firing lane.
- Permit safe throws from an already-resolved nearby cover position instead of rejecting it for an obsolete ideal-formation offset. Regrouping, utility cover and rear-guard gun priority still take precedence.
- Prevent native weapon selection from repeatedly holstering an owned grenade and restarting its draw timer. Preserve unprimed self-defense cancellation and restore gun switching after release; log specific cancellation reasons.
- Rate-limit crouch/stand requests for both teams: 0.25 s confirmation and a minimum 0.8 s hold, with native animation and safety exceptions. Friendlies never use prone. Enemies may retain native prone only in a stationary visible firefight beyond approximately 40 m, exiting below 30 m or when that condition ends.
- Upgrade the production plugin and gamedata together with backups and rollback on failure. Verify that navigation and firearm pickup hooks actually initialized before opening a playable room.
- Preserve difficulty tuning, personal profiles, display settings and the 1.0.4 human firearm pickup protection.

**Friendly AI remains unfinished.** Isolated route and real-weapon Bot combat tests are not a complete human combat or all-map acceptance test; see the [validation record](VALIDATION_1.0.5.md). Extract the entire ZIP and retain `server-plugins`; copy the previous `presets` directory to keep personal profiles.
