# 友军导航与拾取接口（1.0.5）

本项目只发布 Windows 版运行包。新增接口针对本次测试的 Insurgency 2014 服务端；签名及平台偏移集中在 `gamedata/insurgency.games.txt`。Linux 条目依据同版符号文件定位，尚未运行验证。

## 友军移动

`ai_buddy_native.inc` 通过 `MyNextBotPointer`、`GetLocomotionInterface` 取得当前 Bot 的移动接口，复用原生 `AddMovementRequest(Vector, type, priority, lifetime)`。使用原生接近行为的 type 6、priority 8 和 5 秒有效期，稳定目标续期，目标改变时替换旧的移动请求。只对正在归队的友军清理较低优先级的自主移动，不改敌方 Bot。

无法直接连通时，原生导航请求以玩家的站立位置为终点，不把未经验证的队形偏移交给导航。玩家移动时记录真实落地路点；若能通过角色碰撞体、地面支撑和台阶检查连接到其中的前进路点，就沿该段普通移动，可安全跳过中间路点。没有连通路点时继续使用原生导航。移动目标的小幅变化只短暂合并，最多保留 1.2 秒，避免一直追逐过时的楼梯目标。

接近后单独选择双方均可通行的侧后方位置；已有合适站位就停下掩护，狭小平台不强求理想队形。没有要求玩家和队友同层或等高，候选位置沿地面逐步投影，可以落在台阶或相邻平台。位置规划检查实体碰撞体和每步最多 18 单位台阶，局部移动仍逐步复查；终点高度检查用于排除隔着楼板的假连接，不用于强求与玩家同层。连续受阻会提前重新规划，而不是每帧延后截止时间。玩家转向后，旧位置若挡在前进方向上会重新选择。

原生路线、沿真实路点的移动和附近选位均保留速度上限、掩护朝向、软避让和有限回退。瞄准时旋转视角后重新投影移动指令，保持原来的世界行进方向；没有扩大角色碰撞体或瞬移追赶。插件仍保留接口不可用时的防错路径，但启动器会阻止这样的房间作为完整版本交付。

两名友军通过楼梯或窄路时，后方单位可在侧后或后方候选点暂时等待，让前方单位先行。候选点沿实际地面投影，选定后保存世界坐标，最多保留 2.2 秒；前方通过、玩家走远、位置受阻或挡住玩家时提前释放。它是基于现场几何的有限站位模板，不是为全部地图手写的掩体列表；等待时继续执行射界掩护，不扩大碰撞体。启动器、局内增减与服务器配置的友军上限均为 2，schema 13 的旧 3 人预设迁移为 schema 14 的 2 人预设。

## 成套升级与姿态

启动器先检查配套 SMX 和接口配置，再备份并同步到已停止的服务端。第二个文件写入失败时恢复第一个文件；启动后读取 `sm_tactical_runtime_status`，导航、拾取或姿态接口未初始化则关闭本次房间。旧服务器目录不再依赖首次安装时复制的 gamedata。

`ai_posture.inc` 对所有难度的双方 Bot 延迟普通蹲起请求并限制连续切换；只写经过校验的 32 位 `m_iDesiredStance`，不强改当前姿态、碰撞体或相机。普通蹲起意图确认 0.25 秒、姿态保持至少 0.8 秒；趴伏转换确认 0.45 秒、保持 1.2 秒，低矮通道与禁止趴伏的退出有安全例外。

仅修改输入不足以约束原生 Bot 动作，因此 `ai_posture_native.inc` 同时使用 DHooks 拦截 `CINSPlayerShared::SetCurrentStance` 和 `ResetStance`。活着且正常步行的 Bot 重置姿态时转交给期望姿态流程，避免清空过渡计时器后瞬间蹲起；允许的转换保留原生动作，原生过渡时长不得短于 0.25 秒（涉及趴伏为 0.45 秒）。出生前清除门控状态；真人、死亡及非步行状态的重置仍由原生处理。以经过布局校验的网络字段定位 shared 对象，不猜测对象内的 owner 指针。

友军始终禁趴。敌方趴伏还要求停稳、实际可视交火和远距离；近距离扫描只取消趴伏，不向瞄准或情报系统注入目标位置。该限制不能改变客户端动画素材本身。

移动目的地是位置，不是敌人实体。没有把真人放进友军的敌人列表，也没有为跟随额外注入隐藏敌人的实时位置。既有感知、队内情报与射击分档不变。

## 门窗、掩体与射界

站位首先要有实际落脚面和可通行路径，再判断它能否提供掩护。队友不必与玩家处于同一级台阶，但不能因为平面距离接近就隔着楼板或墙停下。窄门、楼梯入口使用有限时的让行位置；前方成员已经停稳时，不再循环把后卫向后赶。

掩体判断从已知威胁方向检查胸口、头部和两侧肩部的地图射线，分别评估站立和下蹲。落脚高度投影完成后才判断遮挡。探头位置还必须有站立眼高通向已知威胁点的开口，不能只凭肩膀露出就认为可以射击；实际扣扳机仍由当前眼位、枪械状态、瞄准误差和射线阻挡控制。新的探头计时从姿态实际站起后开始，避免 0.6 秒窗口被蹲起过渡完全耗尽。

门框、窗台和可碰撞玻璃按游戏碰撞几何处理。这里没有给所有窗户标注人工战术位置，也没有完整模拟材质穿透价值；地图视觉模型与碰撞模型不一致时仍可能出现限制。后卫优先看后方，明确的近处威胁可以打断分工。队员移动与瞄准方向分别计算，不因为转枪而改变原定行进方向。

## 玩家拾取

`player_pickup.inc` 使用 SourceMod 自带 DHooks 在 `CINSPlayer::BumpWeapon` 前拦截占用已有主、副武器槽的地面拾取，避免原生代码先丢旧枪再补救。已由当前玩家持有的物品不拦截；`inventory_confirm` 留出换装时间。投掷物沿用原生容量、弹药合并和实体处理；若原生自动抽出新拾取的投掷物，下一帧恢复原先仍持有的枪。

## 验证边界

隔离 QA 构建才包含人工路线、冻结敌人、伤害保护和读取移动请求的诊断入口。QA 用假客户端作为固定路线的玩家替身；只在该测试角色清除 `FL_FAKECLIENT` 实体标记，让原生回合正常启动。它仍由 SourceMod 识别为假客户端，测试命令拒绝真实客户端。正式构建不含这些命令和测试行为。

等待阶段不展开正常原生导航，不能作为跟随验收状态。另行强写回合状态或跳过原生初始化的实验曾导致测试服退出，已弃用；这些辅助程序不进入仓库或发行包。正式测试使用自然进入的 `GR_STATE_RND_RUNNING` 与真实目标初始化。

受控测试的结果见 [本版验证记录](VALIDATION_1.0.5.md)。友军 AI 仍未完成，不能据此宣称所有地图、楼层和实战掩护已可靠。

## English

Friendly movement combines native approach requests, physically connected points from the leader's grounded route, and reachable local formation positions. Stale goals and replanning delays are bounded. It does not designate the human as an enemy. Ground-weapon protection hooks `BumpWeapon` before an occupied firearm slot is replaced; grenade pickup remains native. The pinned SourceMod distribution includes DHooks.

QA-only fixtures exercise movement and inventory on an isolated server, reject real clients, and are excluded from production binaries. Tests must run after native round initialization; forced state-transition experiments are not shipping code. Windows runtime results and outstanding limitations are documented separately; Linux signatures have not received runtime validation.
