# 依赖、来源与许可 / Dependencies, provenance and licensing

## 中文

项目代码按根目录 GPL-3.0-or-later 发布；外部内容不因被本项目读取而改变许可。

| 组件 | 来源与版本 | 本仓库处理 |
| --- | --- | --- |
| SourceMod SDK / runtime | [官方 1.11 下载](https://sm.alliedmods.net/smdrop/1.11/)，固定 `1.11.0-git6970` | 构建 / 安装时从官方获取，归档 SHA-256 在 `dependencies.json`，不随发布 ZIP 重分发运行时 |
| Metamod:Source | [官方 1.12 下载](https://mms.alliedmods.net/mmsdrop/1.12/)，固定 `1.12.0-git1231` | 安装时从官方获取，校验 SHA-256 |
| SteamCMD | [Valve 官方下载](https://steamcdn-a.akamaihd.net/client/installer/steamcmd.zip) | 安装时从官方获取，校验快照哈希；服务端 App 237410 单独下载 |
| ForceRespawn gamedata | [jaredballou/insurgency-sourcemod](https://github.com/jaredballou/insurgency-sourcemod/tree/cbbe414fba67ab9193be416e3e54ad7df9ab2083/gamedata) | `gamedata/insurgency.games.txt` 来自既有兼容版本，保留 [上游声明](../LICENSES/insurgency-gamedata-notice.txt) 与 [SourceMod 例外说明](../LICENSES/SourceMod-exception.txt) |
| SuicideBomber 1.0.4 | rrrfffrrr / Chan-yeong Kang，[上游](https://github.com/vulpes33/Insurgency-server-plugins/tree/b75c055eb8c87f609f4f88ec32a96daab99bd226) | `vendor/suicide-bomber` 中保留原实现，仅增加来源注释；构建插件，附 [MIT 许可](../LICENSES/SuicideBomber-MIT.txt) |
| Lua Health Kit 1.6 | D.Freddo，[thecannons 镜像](https://github.com/thecannons/Insurgency-dy-sourcemod/tree/594f5d321010da16cc0ad78478921af4d80cfa80) | 必需外部依赖。未确认单独再分发许可，源码 / SMX 均不纳入公开仓库或发布 ZIP |

工坊四个来源见主 README。35AB、Realistic bots、BR.1 和 TCE 的 VPK、地图、材质、模型、音频、原始 CFG / theater 不提交到本仓库。使用者通过 Steam 订阅，本地适配器只读取所需定义生成临时适配层。

本版固定启用原作者医疗包：自行取得与本体、35AB 和当前 SourceMod 兼容的 `healthkit.smx`，放到服务端 `insurgency/addons/sourcemod/plugins/`，刷新依赖状态。启动器检查插件名 `Lua Health Kit`，不会使用旧的自制同名医疗实现替代。首次安装脚本不下载此插件，已有兼容插件会保留。原镜像可能需要兼容修正；旧源码能被新编译器编译不等于可在游戏中正常使用。

仓库不含 SourceMod / Metamod / SteamCMD / 游戏的完整运行时，不声称独立权利覆盖外部作品。贡献代码应具有可公开再分发的来源；不要提交来源不明的服务器缓存包。

1.0.4 的玩家拾取保护使用上述固定版本 SourceMod 随附的 DHooks 扩展（Windows 文件 `addons/sourcemod/extensions/dhooks.ext.dll`），无需新增工坊订阅。原生导航与拾取的本地 gamedata 增补见 [接口说明](NATIVE_NAVIGATION.md)；本版只验证 Windows 服务端。

## English

Project code is GPL-3.0-or-later. External components retain their own licenses. Version 1.0.4 uses the DHooks extension included in the pinned SourceMod distribution for ground-loot protection; no additional Workshop subscription is required. Native-interface runtime validation is Windows-only.

SourceMod `1.11.0-git6970`, Metamod `1.12.0-git1231` and a Valve SteamCMD snapshot are downloaded from the official URLs above; pinned SHA-256 hashes live in `dependencies.json`. They are not bundled as full runtimes.

The vendored SuicideBomber 1.0.4 source retains upstream author **rrrfffrrr**, copyright **2020 Chan-yeong Kang**, and the MIT notice. Only provenance comments are added. Gamedata retains the upstream SourceMod licensing notice and linking-exception information.

Lua Health Kit is required and always enabled in this launcher version. The cited mirror does not provide an independently confirmed redistribution license, so its source and binary are excluded. Obtain a compatible `healthkit.smx` separately and install it in the server's `insurgency/addons/sourcemod/plugins/`; it must expose the name `Lua Health Kit`. The first-run setup script does not fetch it. Existing compatible installations are preserved.

Workshop assets, raw configurations/theaters, maps and game files are not redistributed. Subscribe through Steam. Do not contribute private server cache bundles or code without a redistributable provenance.
