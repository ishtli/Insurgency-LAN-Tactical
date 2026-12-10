# 友军导航与拾取接口（1.0.4）

本项目只发布 Windows 版运行包。新增接口针对本次测试的 Insurgency 2014 服务端；签名及平台偏移集中在 `gamedata/insurgency.games.txt`。Linux 条目依据同版符号文件定位，尚未运行验证。

## 友军移动

`ai_buddy_native.inc` 通过 `MyNextBotPointer`、`GetLocomotionInterface` 取得当前 Bot 的移动接口，复用原生 `AddMovementRequest(Vector, type, priority, lifetime)`。使用原生接近行为的 type 6、priority 8 和 5 秒有效期，稳定目标续期，目标改变时替换旧的移动请求。只对正在归队的友军清理较低优先级的自主移动，不改敌方 Bot。

远离玩家或不在同层时，先走向玩家当前站立位置；接近后选择队形位置。队形误差包含高度，避免楼下误判到位。路径方向由原生导航产生，插件负责速度上限、掩护朝向、软避让和有限回退。原生签名不可用时记录错误并使用原有路线处理。

移动目的地是位置，不是敌人实体。没有把真人放进友军的敌人列表，也没有为跟随额外注入隐藏敌人的实时位置。既有感知、队内情报与射击分档不变。

## 玩家拾取

`player_pickup.inc` 使用 SourceMod 自带 DHooks 在 `CINSPlayer::BumpWeapon` 前拦截占用已有主、副武器槽的地面拾取，避免原生代码先丢旧枪再补救。已由当前玩家持有的物品不拦截；`inventory_confirm` 留出换装时间。投掷物沿用原生容量、弹药合并和实体处理；若原生自动抽出新拾取的投掷物，下一帧恢复原先仍持有的枪。

## 验证边界

隔离 QA 构建才包含人工路线、冻结敌人、伤害保护和读取移动请求的诊断入口。QA 用假客户端作为固定路线的玩家替身；只在该测试角色清除 `FL_FAKECLIENT` 实体标记，让原生回合正常启动。它仍由 SourceMod 识别为假客户端，测试命令拒绝真实客户端。正式构建不含这些命令和测试行为。

等待阶段不展开正常原生导航，不能作为跟随验收状态。另行强写回合状态或跳过原生初始化的实验曾导致测试服退出，已弃用；这些辅助程序不进入仓库或发行包。正式测试使用自然进入的 `GR_STATE_RND_RUNNING` 与真实目标初始化。

受控测试的结果见 [本版验证记录](VALIDATION_1.0.4.md)。友军 AI 仍未完成，不能据此宣称所有地图、楼层和实战掩护已可靠。

## English

Friendly formation movement uses native approach requests and the engine navigation mesh. It does not designate the human as an enemy. Ground-weapon protection hooks `BumpWeapon` before an occupied firearm slot is replaced; grenade pickup remains native. The pinned SourceMod distribution includes DHooks.

QA-only fixtures exercise movement and inventory on an isolated server, reject real clients, and are excluded from production binaries. Tests must run after native round initialization; forced state-transition experiments are not shipping code. Windows runtime results and outstanding limitations are documented separately; Linux signatures have not received runtime validation.
