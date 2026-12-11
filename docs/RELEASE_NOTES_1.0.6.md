# Insurgency LAN Tactical 1.0.6 · 独立战术难度、双语界面与安装修复

## 创意工坊支持

继续通过 Steam 订阅原作者的 [35AB](https://steamcommunity.com/sharedfiles/filedetails/?id=859127166)、[Realistic bots](https://steamcommunity.com/sharedfiles/filedetails/?id=3754471128)、[BR.1](https://steamcommunity.com/sharedfiles/filedetails/?id=1494536195)、[TCE](https://steamcommunity.com/sharedfiles/filedetails/?id=2752265980)。**本版不增加工坊依赖，不重分发游戏或工坊资源。** 医疗包沿用原作者行为，仍需按[依赖说明](https://github.com/ishtli/Insurgency-LAN-Tactical/blob/v1.0.6/docs/DEPENDENCIES.md)单独安装。

## 本版变化

- **发布默认预设更新为当前保存的 `TacticalRehearsal-Main`。** Contact、20 名敌军、2 名友军、总体 4／战术 7、整图 10 轮；开局 5 次复活，后续沿用最高额度，每次失败重试加 1。开启友军伤害、虚拟局域网兼容和游玩日志。全部模组选项也按该预设保留。
- **枪法与战术分开。** 首页保留总体难度，右侧新增战术下拉框。选择总体时战术同步；随后可单独上调。例如总体 4／战术 10，保留 4 档瞄准、反应与点射，使用 10 档投掷精度及爆炸后推进时机。
- 原版 0–3 保留同步行为，也可叠加 4–10 增强战术；战术不能低于总体。两项相同时保持旧版对应档位。友军分别沿用既有降档映射，跟随、掩护和投掷提醒优先级不变。
- 预设保存两项选择，旧预设自动迁移为同步。局内增加独立战术投票；总体投票会同步战术。原版／增强层切换会提示并重载当前地图。复盘记录两项配置及每名 Bot 的对应档位。
- **启动器支持简体中文／English 即时切换。** 中文界面的切换入口标注 `Language:`，英文界面标注 `语言：`，方便不懂当前语言的玩家找到。四个页面、选项、依赖状态、主要提示和复盘摘要已英文化。语言选择单独保存，不改变预设和游戏显示设置。游戏内 HUD／聊天尚未完整英文化。
- **修复首次运行的 `SetupServer.cmd`。** 修复 PowerShell 模块路径继承导致找不到校验命令，以及失败被暂停命令覆盖成成功退出码的问题；结束后保留窗口供阅读。
- 安装器遵守已有服务端目录选择，刷新 Steam 元数据并最多重试三次、保留下载进度；核对服务器清单、地图、实际 DLL 和 DHooks。医疗包缺失时明确显示 `NOT READY TO PLAY`，给出目标路径和来源说明。

**截至本版本，友军 AI 尚未完成，跟随与掩护仍在改进。** 本版未重新宣称全部地图、真人完整对局或双端资源分发已经验证。安装、难度分离与界面检查范围见[验证记录](https://github.com/ishtli/Insurgency-LAN-Tactical/blob/v1.0.6/docs/VALIDATION_1.0.6.md)。

## 安装与升级

下载并完整解压 `Insurgency-LAN-Tactical-1.0.6-windows.zip`，保留同目录的 `server-plugins`。不要使用 GitHub 自动生成的 Source code ZIP 直接开玩。升级前结束旧房间，将旧 `presets` 文件夹复制到新目录；有自定义服务器时同时保留自己的 `server-path.txt`。新机器先运行 `SetupServer.cmd`，再完成四项工坊和外部医疗包安装。右上角可选择 English。

## English

### Workshop support

Keep the four original Workshop subscriptions linked above. No new Workshop dependency is introduced and game/Workshop assets are not redistributed. The compatible external Lua Health Kit remains a separate mandatory installation; see [dependencies](https://github.com/ishtli/Insurgency-LAN-Tactical/blob/v1.0.6/docs/DEPENDENCIES.md).

- **Separate shooting and tactics.** Choosing overall difficulty synchronizes tactics; the adjacent selector can then raise tactics independently. Overall 4 / tactics 10 retains tier-4 gun execution with tier-10 grenade accuracy and post-blast timing. Equal tiers retain prior behavior. Native shooting 0–3 can also use enhanced tactics 4–10.
- **Updated factory preset.** `TacticalRehearsal-Main` now uses Contact, 20 enemies, 2 friendlies, overall 4 / tactics 7, 10 rounds, 5 starting respawns, the highest previous life allowance, and +1 life per retry. Friendly fire, virtual LAN compatibility and gameplay logs are enabled. Existing saved profiles remain intact.
- Persist both values in profiles and in-room votes; migrate old profiles to coupled behavior. Overall votes reset tactics to match. Crossing the native/enhanced loadout boundary reloads the map with a warning. Replays record both global and per-bot grades; friendly grades retain their separate conservative mapping.
- **Live Chinese/English launcher switching.** The selector is labelled `Language:` in Chinese mode and `语言：` in English mode so users can find it without understanding the current language. Localize pages, options, dependency status, messages and review summaries without changing gameplay profiles or display settings. In-game HUD/chat localization is not complete.
- **Reliable first-run setup.** Fix inherited PowerShell module paths and failure exit codes; retain the result window, honor the selected server directory, refresh Steam metadata, retry up to three times and validate actual binaries/extensions/maps. Missing medical support produces an explicit `NOT READY TO PLAY` notice.

**Friendly AI remains unfinished.** This release validates installation and the split controls; it does not establish complete human-combat, all-map or second-client acceptance. Extract the full Windows ZIP, keep `server-plugins`, and copy your old `presets` and custom `server-path.txt` after closing the old room. See the [validation record](https://github.com/ishtli/Insurgency-LAN-Tactical/blob/v1.0.6/docs/VALIDATION_1.0.6.md) for scope and limitations.
