# 1.0.7 / 独立开服、分离配置与伤害设置

## 创意工坊支持

继续通过 Steam 订阅并下载四项原作者内容：[35AB](https://steamcommunity.com/sharedfiles/filedetails/?id=859127166)、[Realistic bots](https://steamcommunity.com/sharedfiles/filedetails/?id=3754471128)、[BR.1](https://steamcommunity.com/sharedfiles/filedetails/?id=1494536195)、[TCE](https://steamcommunity.com/sharedfiles/filedetails/?id=2752265980)。本包不重分发游戏或工坊资源。**本次重发移除医疗包，不再要求额外安装 Lua Health Kit；自爆兵保留。** 见 [依赖说明](DEPENDENCIES.md)。

## 本版变化

- **同版本修订：移除医疗包**。安装脚本、启动依赖检查及配置页不再要求医疗插件；原版与增强档位均移除医护职业、医疗包及除颤器选项。旧预设自动迁移，已有服务端无需重新下载。请重新下载本页 Windows ZIP，旧包的医疗依赖警告不会自行消失。
- **仅开服 / 服务器状态**：无需启动游戏。查看地图、真人／友军／敌军人数、内存、服务端 FPS、运行时间与异常状态；支持刷新、停止和稍后启动游戏加入。窗口关闭后转入托盘继续监控。独立房间不因本机客户端退出而停止；首页一键开局保持原有联动关闭方式。
- **两页配置互不覆盖**：首页预设只保存首页内容。第二页独立提供选择、保存、导入、导出、删除及新建副本；内置 `Default` 不可修改或覆盖。旧整套预设可以分别导入两页，旧 Main 的自定义玩法会迁移保留。
- **装备与伤害**：第二页可调我方装备点数（玩家与友军共用，默认 25）和增强敌方预算（默认 32）。子弹伤害默认 **100%**，手雷默认 **50%**，均为可输入的整数数字框，范围 **0–100%**。只缩放敌方 Bot 对安全阵营的子弹及 M67/F1 破片雷伤害；不改变枪法、反应、闪光效果、火箭、自爆兵或任务目标。
- **闪光弹 : 手雷使用比例**：提供 `1:1`、`3:4`、`4:3`、`1:2`、`2:1`，默认 **3:4（4 是手雷）**。两种投掷物均可用时按权重选择，继续检查弹药、距离、弹道与友伤风险；不改变投掷频率与友军投掷策略。实战次数还会受库存和安全距离影响，不保证每七次恰好三闪四雷。
- **中途加入**：新真人确认职业与装备后直接部署，不等占点；剩余额外复活取现有真人的最大剩余值，第一次部署不扣额度。重连保留自身额度，避免反复重连刷新次数。真人与 AI 队友合计上限 4，真人加入自动腾出 Bot 位置；友军 Bot 可选上限仍为 2，已有四名真人时拒绝第五人。
- 保留总体／枪法与战术分档、Checkpoint 地图池、阶段失败重试、拾取保护、中英文切换及游玩日志；不修改游戏显示设置。

发布开局预设仍为 `TacticalRehearsal-Main`：Contact，20 敌军、2 友军，总体 4／战术 7；开局 5 次额外复活、沿用最高额度、失败重试 +1。第二页默认配置为上述 `Default`。

## 安装与验证范围

下载 **Insurgency-LAN-Tactical-1.0.7-windows.zip**，完整解压后运行 `InsurgencyLAN.exe`。首次服务端安装运行同目录 `SetupServer.cmd`。升级前先停止旧房间并退出旧启动器；复制旧 `presets/`（含 `gameplay/` 子目录），自定义服务端用户还需保留自己的 `server-path.txt`。不要只替换 EXE 或单独复制插件。

已完成 Windows 构建、自测、界面与隔离服务端检查；详见 [验证记录](VALIDATION_1.0.7.md)。**友军 AI 尚未完成，跟随与掩护仍在改进。** 两台真实客户端的中途加入、资源自动分发及各地图的出生／重试仍待实测；不会将模拟测试写成双端验收。

---

## English

### Steam Workshop support

Keep subscribing to the four original Workshop items linked above. Game/Workshop assets are not bundled. **This reissue removes medical kits and the Lua Health Kit requirement; suicide bombers remain.** See [dependencies](DEPENDENCIES.md).

### Changes

- **Same-version reissue: medical kits removed.** Setup, launcher readiness and configuration no longer require a medical plugin. Native and enhanced theaters omit medic roles, kits and defibrillators. Existing profiles migrate and server downloads can be reused. Download the Windows ZIP again to replace the earlier medical-dependent build.
- **Server only / Status** runs without a game client, monitors map/population/FPS/memory/uptime/process health, and supports stop or joining later. Closing the window keeps the host in the tray. A later client exit does not stop this independent room; the original one-click mode still closes both together.
- **Separate presets**: home presets affect only home controls. Page-two gameplay configurations have independent load/save/import/export/delete and **New Copy**. Embedded `Default` cannot be overwritten. Legacy profiles can supply each scope separately.
- Friendly supply is editable (default 25), as is enhanced enemy supply (32). Enemy **bullet 100% / frag 50%** are integer inputs bounded to **0–100%**. Only enemy Bot bullets and M67/F1 blasts against security are scaled, without altering aim, reaction, flash effects, rockets, suicide bombers or objectives.
- **Flash : frag** choices are `1:1`, `3:4`, `4:3`, `1:2`, `2:1`; default **3:4, with 4 meaning frag**. Weighted selection retains stock, trajectory, range and safety checks. Throw frequency and friendly throwing policy are unchanged; actual usage depends on availability.
- New humans deploy after class/loadout confirmation with the highest remaining human quota. Initial deployment is free; reconnects preserve their own ledger. Humans plus friendly Bots are capped at four, with Bots yielding to human arrivals. Friendly Bots remain capped at two.
- Keep split difficulty, Checkpoint-only maps, retries, pickup protection, languages and replay logs. Display settings are untouched.

Extract the full Windows ZIP. Stop the old room before upgrading and copy the entire old `presets/` folder, plus your custom `server-path.txt` if applicable. The opening factory preset stays `TacticalRehearsal-Main`; gameplay defaults are listed above.

**Friendly AI remains unfinished.** Automated and isolated-server results do not replace two-real-client join/download testing or all-map spawn/retry validation. See [validation](VALIDATION_1.0.7.md).
