# 依赖、来源与许可 / Dependencies, provenance and licensing

## 中文

项目代码按根目录 GPL-3.0-or-later 发布；外部内容不因被本项目读取而改变许可。

运行时通过启动器“安装 / 修复”页面获取，使用编译进启动器的官方 URL 与 SHA-256 清单。根目录 `dependencies.json` 提供相同的可审查清单；不要求玩家运行独立安装脚本。

| 组件 | 来源与版本 | 本仓库处理 |
| --- | --- | --- |
| SourceMod SDK / runtime | [官方 1.11 下载](https://sm.alliedmods.net/smdrop/1.11/)，固定 `1.11.0-git6970` | 构建 / 安装时从官方获取，归档 SHA-256 在 `dependencies.json`，不随发布 ZIP 重分发运行时 |
| Metamod:Source | [官方 1.12 下载](https://mms.alliedmods.net/mmsdrop/1.12/)，固定 `1.12.0-git1231` | 安装时从官方获取，校验 SHA-256 |
| SteamCMD | [Valve 官方下载](https://steamcdn-a.akamaihd.net/client/installer/steamcmd.zip) | 安装时从官方获取，校验快照哈希；服务端 App 237410 单独下载 |
| ForceRespawn gamedata | [jaredballou/insurgency-sourcemod](https://github.com/jaredballou/insurgency-sourcemod/tree/cbbe414fba67ab9193be416e3e54ad7df9ab2083/gamedata) | `gamedata/insurgency.games.txt` 来自既有兼容版本，保留 [上游声明](../LICENSES/insurgency-gamedata-notice.txt) 与 [SourceMod 例外说明](../LICENSES/SourceMod-exception.txt) |
| SuicideBomber 1.0.4 | rrrfffrrr / Chan-yeong Kang，[上游](https://github.com/vulpes33/Insurgency-server-plugins/tree/b75c055eb8c87f609f4f88ec32a96daab99bd226) | `vendor/suicide-bomber` 中保留原实现，仅增加来源注释；构建插件，附 [MIT 许可](../LICENSES/SuicideBomber-MIT.txt) |

工坊四个来源见主 README。35AB、Realistic bots、BR.1 和 TCE 的 VPK、地图、材质、模型、音频、原始 CFG / theater 不提交到本仓库。使用者通过 Steam 订阅，本地适配器只读取所需定义生成临时适配层。

1.0.7 重发版移除医疗包及 Lua Health Kit 依赖：不再下载、要求或加载医疗插件，也不包含其源码或二进制。原版 0–3 档及增强档位从 35AB 非医护剧本生成装备列表，只单独保留自爆兵模板及敌方编组；不提供医护职业、医疗包或除颤器。旧预设自动删除医疗模块设置；房间配置卸载既有 `healthkit` 插件，但不删除用户原文件。工坊订阅文件保持只读。

仓库不含 SourceMod / Metamod / SteamCMD / 游戏的完整运行时，不声称独立权利覆盖外部作品。贡献代码应具有可公开再分发的来源；不要提交来源不明的服务器缓存包。

1.0.4 的玩家拾取保护使用上述固定版本 SourceMod 随附的 DHooks 扩展（Windows 文件 `addons/sourcemod/extensions/dhooks.ext.dll`），无需新增工坊订阅。原生导航与拾取的本地 gamedata 增补见 [接口说明](NATIVE_NAVIGATION.md)；本版只验证 Windows 服务端。

## English

Project code is GPL-3.0-or-later. External components retain their own licenses. Version 1.0.4 uses the DHooks extension included in the pinned SourceMod distribution for ground-loot protection; no additional Workshop subscription is required. Native-interface runtime validation is Windows-only.

SourceMod `1.11.0-git6970`, Metamod `1.12.0-git1231` and a Valve SteamCMD snapshot are downloaded from the official URLs above; pinned SHA-256 hashes live in `dependencies.json`. They are not bundled as full runtimes.

The launcher Install / Repair page uses an embedded copy of this URL/hash manifest. Players do not need a separate setup script.

The vendored SuicideBomber 1.0.4 source retains upstream author **rrrfffrrr**, copyright **2020 Chan-yeong Kang**, and the MIT notice. Only provenance comments are added. Gamedata retains the upstream SourceMod licensing notice and linking-exception information.

The 1.0.7 reissue removes medical kits and the Lua Health Kit dependency. Native 0–3 and enhanced tiers derive from non-medical 35AB theaters, adding only the bomber template and enemy roster from the bomber variant. No medic role, kit or defibrillator is selectable. Legacy profiles drop medical settings, and launcher rooms unload an existing `healthkit` plugin without deleting its file. Workshop files remain read-only; no medical source or binary is bundled or downloaded.

Workshop assets, raw configurations/theaters, maps and game files are not redistributed. Subscribe through Steam. Do not contribute private server cache bundles or code without a redistributable provenance.
