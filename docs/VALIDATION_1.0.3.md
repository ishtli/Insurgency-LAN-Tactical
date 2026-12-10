# 1.0.3 验证记录

验证日期：2026-12-11（UTC+8）。本次没有启动游戏客户端，也没有改分辨率、窗口模式或玩家显示设置。隔离服务器只监听本机，进程优先级 BelowNormal；没有使用正常游玩房间。

## 构建与离线检查

- C# 启动器、SourcePawn 生产插件编译通过，无编译警告。
- 启动器、预设、依赖预检、个人复活额度、离线复盘及同局分段导出检查通过。
- 从实际 SourcePawn 策略函数执行的自动检查通过：新 7 档枪法 / 反应等于旧 4 档，新 10 档枪法保持原值，4–10 反应与精度顺序一致；友军映射、后方射界、移动 / 道具状态下的投掷限制、提醒门控与回退冷却符合规则。
- 复盘检查覆盖预警、正常出手、提醒迟到和回退 / 让行累计字段。记录下发不代表声音已被真人听见。

## 实际引擎移动

使用一个假客户端扮演队长、两名友军 Bot。队长通过正常移动指令走完两段有遮挡的转角路线，友军使用本版控制器；仅布置场景时摆放角色，测试中不瞬移。回退场景在第 3–4.8 秒阻断友军移动指令，检查持续无进展后是否触发有期限的回退，并继续跟上队长。

| 地图 | 场景 | 结束时两名友军距队长 | 蹲姿采样 / 总采样 | 趴伏采样 | 结果 |
| --- | --- | --- | --- | --- | --- |
| Contact | 拐角 + 中途阻断 | 6.36 m / 4.34 m | 5 / 144 | 0 | 通过 |
| District | 拐角 + 中途阻断 | 2.11 m / 4.55 m | 10 / 144 | 0 | 通过 |
| Ministry | 拐角 + 中途阻断 | 3.08 m / 5.36 m | 11 / 144 | 0 | 通过 |

通过要求包括：同一个队长确实走完两段路线、同一批跟随者有足够的实际行程并追近队长、没有用原地刷新替代移动、阻断后触发回退、没有趴伏。Contact 另有正常不阻断场景通过。每张地图只验证选定路线，不能据此认定全图所有楼梯、门口或多人混战均无卡住。

开发中排除了准备回合自动重置 / 换 Bot 导致的无效样本；早期真正未跟上的样本用于修正间距、路径、重叠脱离与回退。它们未计作通过。

## 小队控制与回归

引擎内 19 项小队检查通过：7 档等级映射、玩家持道具时禁止新投掷、移动时持枪、后方射界、转向瞄准不改变原本世界移动方向、提前提醒门控、四类音效可加载、姿态请求正确转换且不直接修改当前姿态。

另有 11 项投掷 / 移动控制回归与 5 项直视检查通过，包括准备人数上限、投出后释放名额、真实库存判断、拉环后的控制权、未拉环时切枪自保，以及遮挡 / 背向 / 致盲时不制造直视威胁。

姿态属性的网络位数较小，但本机服务端保存的是带 -1 哨兵的 32 位枚举。实现核对相邻字段布局后完整写入“期望姿态”，避免按字节写入把 -1 留成错误负值；不写当前姿态、摄像机、角色位置或碰撞体。

## 投掷喊话核查

本体已有 Security 提醒，不需要额外音效 Mod。以下资源从本机游戏档案读取并成功解码，均有非静音音频；隔离服务端四项预缓存均成功。

| 本体文件 | 时长 |
| --- | --- |
| `frag1.ogg` | 1.280 s |
| `flash1.ogg` | 1.367 s |
| `smoke1.ogg` | 1.467 s |
| `incendiarythrow1.ogg` | 2.206 s |

新受控投掷开始时向玩家发送本体语音与中文文字；至少经过 0.8 秒才允许进入拉环。检查确认：刚提醒时被阻止、超过提前量后放行、没有成功发出提醒时即使计时已到也被阻止。缺少资源时不启动对应受控投掷。

本次实际投掷尝试在原生准备状态 2 中进入控制器拉环阶段，但引擎没有拉环或产生出手事件（confirmed=0）。因此本次没有验证真人听感或完整实际出手提前量，不能把这次尝试记作投掷成功。热重载前已经拉环的原生手雷也无法补足事先提醒，只能立即补报并记录迟到。

## 保留的限制

- 新 4–6 档只完成策略和控制器验证，没有重新测真人目标 TTK；旧版实测不能替代新版数据。
- 三名友军的射界分配有策略检查；本次物理跟随场景是队长加两名友军，并非三名友军全部实战验收。
- 人类移动手感、听感、混战中的掩护与投掷、长局 35 Bot 性能、双端资源下载仍待实战确认。
- 高血量、场景布置、移动阻断和试验命令仅在隔离 QA 构建中；生产包检查不包含这些命令。

## English

Production compilation and offline launcher, life-budget, balance and replay checks passed. Headless engine tests passed one occluded two-leg following/recovery route on Contact, District and Ministry with a scripted fake leader and two followers. No mid-test teleport or respawn counted as progress. Nineteen squad-controller checks, eleven command-arbitration checks and five direct-sight checks passed.

Four shipped voice assets decode and precache successfully. The warning gate requires delivery and an 800 ms lead. Native pre-round state prevented an actual projectile release, so in-client audibility and release timing remain unverified. New low-tier TTK, three-follower free combat, long sessions and second-client delivery also remain open. No client or display changes were made; production excludes QA commands.
