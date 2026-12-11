# AI 难度与验证 / AI balance and validation

## 玩家预期

### 1.0.6：枪法与战术分开

首页选择“总体难度 / 枪法”时，“战术难度”自动同步；之后可以只提高战术。总体控制瞄准误差、开火等待、转向／跟踪、后坐力补偿、射击位置预测和点射间隔。战术控制既有战术体系的启用，以及投掷误差和爆炸后推进时机。4–10 共享的视听、记忆、掩体、切角、信息共享与安全检查继续保留，不靠隐藏信息增减来分档。

例如总体 4、战术 10：下表的开火等待取 4 档，投掷误差与爆炸后等待取 10 档。两项都为 4 则维持原 4 档；两项都为 10 则维持原顶档。上调战术会改变遭遇节奏，不能承诺整体战斗 TTK 不变，但不会顺带提高射击控制参数。

原版 0–3 的原生行为只支持同步。也可为这些枪法档位叠加增强战术 4–10，此时启用 BR/TCE 配装及战术控制，但保留原生枪法，不接管增强射击控制器。局内跨越原版／增强层会重载当前地图。战术值不能低于总体档位。

友军分别对两个数值使用下文的降档映射：总体 4／战术 10 对应友军枪法 4／战术 8。友军跟随、持枪掩护、后方射界、投掷预警和两名上限不因拆分取消。

0–3 保留原版 AB 难度。4–10 共用感知、听声快照、信息共享、掩体和小队配合；主要改变执行质量。4 档给快速探头、转移和准确射击留下空间，但持续站在敌人面前会被逐渐修正瞄准并受到压制。10 档以高水平玩家的快速头胸射击和及时反清为目标，不用直接修改命中结果或伤害来达成。

1.0.3 将 1.0.2 的 **4 档枪法与反应放到新 7 档**。新 4–6 增加瞄准误差、反应等待和短点射间隔；10 保留原有顶档射击参数。感知、信息共享和各档既有投掷 / 爆炸后推进参数保持原来的分档。以下是控制器设计值，不是实测 TTK。

| 档位 | 获得情报后近距开火等待 | 20 m 投掷落点最大额外误差 | 爆炸后开始推进的等待 |
| --- | --- | --- | --- |
| 4 | 750 ms | 约 1.98 m | 850 ms |
| 5 | 650 ms | 约 1.68 m | 728 ms |
| 6 | 550 ms | 约 1.37 m | 607 ms |
| 7 | 450 ms | 约 1.07 m | 485 ms |
| 8 | 360 ms | 约 0.76 m | 363 ms |
| 9 | 270 ms | 约 0.46 m | 242 ms |
| 10 | 180 ms | 约 0.15 m | 120 ms |

距离按 52.5 Source 单位 / 米估算。中距开火等待增加 20 ms，50 m 以外增加 60 ms；实际首枪还受发现、转向、武器部署、装填和原生射速限制。点射间隔只作小幅递增。投掷误差是对已获知位置快照的落点偏移上限，实际弹道、碰撞、目标移动仍可能造成更大偏差。任何档位都要重新检查友军安全，不通过让低档随意炸队友制造难度差异。

新 7–10 持续目视 0.45 秒后开始修正初始瞄准误差，约 1.6 秒完成原有收敛；新 4–6 推迟并放缓收敛，其中 4 档约 1.49 秒开始、约 4.02 秒完成主要收敛，长时间暴露会继续缩小额外偏差。各档误差的顺序有自动检查。丢失目视、目标变化或只保留听声快照时，不凭持续计时获得额外精度。高档瞄准上胸，可见头部而躯干被挡时使用实际可见的头部快照。

爆炸后的推进只分配给最多两名有相关情报的敌人；窗口结束、路径受阻、遭压制或重新直接接敌时退出推进。已拉环的投掷不能被移动、掩体或切枪控制抢走。未拉环时，被实际直视可切枪自保；名额用排队轮换，实际投出后立刻释放。

投掷规划以情报快照附近的地面为爆炸区域，估算落地反弹，并检查完整路径、友军位置和墙面。不会修改已飞出的投掷物位置、速度、伤害或引信。预测使用普通地面反弹系数 0.45，以及本机观测的闪光约 1.6 秒／破片约 3.6 秒飞行窗口；不同表面、提前拉环、碰撞和原生动画仍会产生偏差，数值不是游戏引擎的精确复刻。短时缓存减少重复轨迹检查；释放前仍检查友方安全。实际计划位置、出手速度、爆炸位置和前压分配均进入复盘日志。

## 友军与移动

| 敌方难度 | 4 | 5 | 6 | 7 | 8 | 9 | 10 |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 友军逐 Bot 射击难度 | 4 | 4 | 4 | 5 | 6 | 7 | 8 |

友军共享已观察 / 已听见的短时快照。分配侧面、后方射界；自身实际发现的威胁优先于固定射界。玩家移动时优先跟随并持枪压制；持非主副武器时取消尚未拉环的反清，保留持枪掩护。已拉环的手雷先安全完成出手。

玩家路线用作通行走廊参考，允许可通行的捷径、左右偏移和队形站位。移动前预估邻近队员约 0.25 秒的位置并软避让；窄路可缩小间距、让前方成员先行。碰撞体不扩大。连续受阻时，尝试短暂退回最近安全位置并改变局部路线；原生寻路留有更长的绕行窗口，不能仅凭短时间直线距离没有缩短就判为卡住。无可走方向时持枪等待，禁止瞬移。

双方增强 Bot 默认站立，只有实际低顶 / 低掩体才蹲。1.0.5 对所有难度增加普通蹲起的 0.25 秒确认和至少 0.8 秒保持时间，原生姿态接口也执行过渡限速。友军始终禁止趴下；敌方仅在停稳、实际可见交火且所有对手均在约 40 米外时允许原生趴伏，进入约 30 米内或离开稳定交火条件就退出。姿态写入只请求引擎转换，不直接修改当前姿态、碰撞体或摄像机。

友军新投掷需先发本体语音及中文聊天提醒，至少 0.8 秒后才可拉环；缺少对应音效则不启动这次受控投掷。插件热重载前已经拉环的原生投掷只能立即补提醒并安全完成，迟到会写入日志，不承诺该边界有完整提前量。

## 后台验证方法

隔离 QA 插件使用正常 Steam 客户端、正常角色模型和原生游戏回合。靶子保留重甲、真实碰撞和伤害，生命设为 10000，受伤后的下一帧补回；累计真实生命损失达到 100 时记为等效 100 HP TTK。没有无敌、修改弹道命中或给 AI 追加目标位置。

枪法对照暂时固定射手移动、关闭掩体和投掷，让靶子站立或横移；开始时统一射手朝向和枪械就绪状态，之后使用实际 AI、原生子弹和伤害。枪法试验不证明自由战斗中的掩体、投掷或完整 AB 模组难度。原生 3 档对照仍使用同一套测试武器，不能当成整个原版 AB 3 的复刻。

样本分别记录首次可见、情报获得、首枪、首发命中、TTK、命中部位、移动和可见状态。未看见、未命中的样本保留为未完成，不用零秒代替。场景需要验证整条横移路线的碰撞和可见性。少量随机样本不保证每一枪、每次遭遇都严格按档位排序。

这些命令只在 `LOCAL_LAN_TESTING` 构建存在；生产插件不包含高血量、移动靶或强制试验指令。服务端记录能核对逻辑状态，不能证明客户端摄像机、模型遮挡和声音表现正确。

旧版真人枪法样本见 [1.0.2 验证记录](VALIDATION_1.0.2.md)，不能当作新 4–6 档的实测结果。本次未启动游戏客户端；后台移动、控制器与音效检查见 [1.0.3 验证记录](VALIDATION_1.0.3.md)。

## English

Version 1.0.6 separates **Overall / shooting** from **AI tactics**. Changing overall synchronizes tactics; a separate override may then raise it. Aim error, response, tracking/turn rate, recoil compensation, firing prediction and burst gaps use the shooting tier. Grenade error and post-blast push timing use the tactical tier; enhanced perception/teamwork and safety remain shared. Overall 4 / tactics 10 takes its reaction from row 4 and grenade/push parameters from row 10. Equal tiers preserve the prior matching preset. Encounter-level TTK can still change with tactical behavior.

Native 0–3 has no independent tactical sub-grade. Those shooting levels can retain matching native behavior or add enhanced tactics 4–10, using the existing enhanced loadout layer while keeping native shooting control. Switching between native/enhanced layers reloads the current map. Friendly shooting and tactics each use the documented friendly mapping separately; follow, gun cover and warning priority remain in force.

In 1.0.3, old level-4 shooting becomes new level 7, new 4–6 soften shooting further, and level 10 retains its shooting parameters. Levels 4–10 share perception and teamwork, grading execution rather than hidden knowledge. The table specifies designed reaction waits, additional landing-error bounds and post-blast delays, not guaranteed TTK. Level 4 rewards quick peeks but converges during sustained visual contact; 10 targets strong human-like execution without forced hit registration. Human skill equivalence remains a tuning goal.

Isolated QA uses a normal client, combat model, heavy armor and real damage. A 10000-HP target is refilled after damage; cumulative loss of 100 yields equivalent TTK. Rifle tests constrain shooter movement and disable cover/grenades to isolate firing. The native level-3 comparison uses the same test loadout and is not a full original-AB comparison. Preserve missed/unseen trials, validate the lateral lane, and do not infer complete behavior or client rendering from these measurements. Test commands are excluded from production builds.
