# 1.0.4：原生导航跟随与玩家拾取修复

## 创意工坊支持

继续通过 Steam 订阅并读取 **35AB、Realistic bots、BR.1、TCE** 的原作者内容；[订阅链接、医疗包来源与依赖说明](DEPENDENCIES.md)。医疗包沿用原作者行为，投掷提醒使用游戏本体语音。本版没有新增工坊依赖，不重分发游戏或工坊资源。

## 本版变化

- **玩家拾取地上装备时保留已装备的主、副武器，正常拾取投掷物。** 在原生拾取丢弃旧枪之前拦截替换；投掷物仍受原生库存与携行容量限制。配装菜单确认仍能正常换装。本项仅作用于真人玩家。
- 友军跟随接入游戏原生接近目标的移动请求与导航网格，追随玩家附近的队形位置；不会把玩家设成敌人。保留持枪掩护、侧后方射界、软避让和有限卡住回退。
- 复盘记录加入原生导航是否启用、跟随请求状态与时间，以及拾取保枪事件；日志版本号与插件版本统一，修复旧版本号残留。
- 延续 1.0.3 的敌方难度分档与友军等级映射。保存的预设保持兼容，不改动游戏分辨率或显示设置。

**截至本版本，友军 AI 尚未完成，跟随与掩护仍在改进中。跨楼层、复杂路径仍可能掉队，本轮跨楼层测试未通过。** 测试范围与已知限制见 [验证记录](VALIDATION_1.0.4.md)。

## 安装

完整解压 `Insurgency-LAN-Tactical-1.0.4-windows.zip`，保留同目录的 `server-plugins`。升级前退出旧启动器和它启动的本地房间；将旧目录的 `presets` 复制到新目录即可保留个人预设。首次使用按 README 完成服务端和外部医疗包安装。

## English

Workshop support: keep the original Steam subscriptions listed in [dependencies](DEPENDENCIES.md). No new Workshop dependency is introduced. Original medical behavior and stock game grenade warnings are retained; game and Workshop assets are not redistributed.

- Preserve a human player's equipped primary/secondary when looting ground weapons; native grenade pickup and capacity rules remain in effect. Inventory confirmation still permits intentional loadout changes. Bot pickup is unaffected.
- Use the engine's approach movement requests and navigation mesh for friendly formation following, without assigning the human as a combat target. Retain gun cover, sectors, soft separation and bounded recovery.
- Record native-follow status and firearm-preservation events; derive replay build metadata from the plugin version.
- Preserve 1.0.3 difficulty tuning, profile compatibility and display settings.

**Friendly AI is unfinished in this release. Following and cover remain under development; the different-floor test failed.** Complex routes may still leave teammates behind. See the [validation record](VALIDATION_1.0.4.md) for measured cases and limitations. Extract the entire ZIP and keep `server-plugins` beside the launcher. Copy your previous `presets` directory to retain personal profiles.
