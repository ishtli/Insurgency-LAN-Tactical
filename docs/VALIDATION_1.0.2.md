# 1.0.2 验证记录 / Validation

日期：2026-12-10。以下区分实际游戏数据、规则检查与尚待验收的表现。

## 已通过

- Windows 启动器及生产插件编译；SourcePawn 无警告。启动器自检、个人复活额度、AI 分档规则、预设迁移、日志读取／导出检查通过。
- District 的 11 项控制仲裁检查通过：投掷名额与排队、实际投出后释放名额、残留拉环动画、弹药库存、自保切枪、已拉环动作优先、静止与移动按键同步、寻找掩体失败时停止前进。
- District、Ministry、Contact 的末版控制仲裁与实际地图可见／遮挡、转身与致盲检查均通过。
- 日志真实分段导出：同一 session 的 2 段，660 条人物状态，坏行 0，分段正常关闭；没有将控制台日志或配置混入复盘包。

## 枪法实际样本

正常客户端、正常重甲角色、原生回合与子弹伤害；10000 HP 靶子受伤后补血。等效 TTK 是累计真实 HP 损失达到 100 的时间。它不等于无甲玩家 TTK。枪法测试固定射手移动、关闭投掷与掩体干扰；移动靶按正常速度横移，路径先做碰撞和可见性检查。

末版枪法共保留 24 个十秒样本：8 个约 10 m 静止样本，16 个约 30 m 横移样本。早期调整过程另有样本，不合并为末版统计。原生 3 档也使用测试配装，不能作为整个原版 AB 3 的等价基准。

| 档位 | 10 m 首次命中 / 等效 TTK（秒） | 30 m 两次首次命中（秒） | 30 m 两次等效 TTK（秒） |
| --- | --- | --- | --- |
| 3（原生对照） | 1.656 / 1.843 | 1.875 / 0.484 | 3.375 / 1.609 |
| 4 | 0.531 / 0.531 | 0.546 / 3.750 | 0.546 / 3.750 |
| 5 | 2.953 / 2.953 | 1.109 / 0.484 | 1.734 / 1.734 |
| 6 | 0.421 / 0.546 | 1.750 / 3.015 | 1.875 / 3.015 |
| 7 | 1.171 / 1.171 | 1.718 / 1.531 | 1.718 / 1.531 |
| 8 | 0.593 / 0.593 | 0.734 / 0.500 | 0.734 / 0.500 |
| 9 | 1.515 / 1.765 | 0.296 / 0.421 | 0.765 / 0.421 |
| 10 | 0.484 / 0.984 | 0.250 / 0.687 | 0.687 / 0.687 |

30 m 的 10 档两轮分别命中 30/30、26/30，头胸命中事件分别为 16、12；其他命中仍可能是四肢。这里没有通过修改伤害或强制命中达成结果。

**这些样本没有证明所有档位实测 TTK 严格排序。** 例如某次 4 档命中早于中档；原生转向、姿态、散布、命中部位和不同场景的射手／步枪仍影响结果。实际被看见、报告、首枪、首个命中分别记录，不把反应等待当成完整 TTK。设计参数的递增／递减及持续目视收敛另由规则检查保证。4 档接近 AB 3 的可玩性、10 档等价高水平真人，仍需真人体验验收。

尝试的两项 50 m 场景未找到满足碰撞与视线条件的站位，跳过而非算作命中通过。因此不能宣称“所有 50 m 内暴露均一秒命中”已达标。有效样本未记录到可见射手持续朝地的采样，但不能据此排除所有间歇视角问题。

## 投掷与前压

实际游戏事件暴露并修正了：重复选择已持有手雷、转向被原生导航覆盖、单 Bot 多颗手雷互相覆盖跟踪，以及以胸口当弹道终点导致继续飞行／反弹过远的问题。现在保留原生投掷物物理，按地面反弹估算爆炸区域，逐颗记录出手与爆炸。

两个末版场景分别记录到：

- 5 次计划投掷实际出手、7 次爆炸后前压分配。
- 2 次实际出手、2 次前压分配、22 帧前压移动指令，2 次因后续条件中止；结束时没有尚未完成的拉环动作。

分配不等于成功突进；再次接敌、受到压制或路径受阻会中止。实际爆炸位置到计划点仍有约 1–10 m 的样本偏差，包含高度、碰撞及引信时机影响。相比此前明显偏离方向和过远投掷已有改善，但不能宣称每颗雷达到高水平玩家落点精度。日志已包含计划位置、实际速度、爆炸位置与未前压原因，便于继续校准。

## 尚待真人／双端验收

快速 peek 与连续暴露的实际手感；自由战斗的掩体、脱困和友军让路；投掷语音是否清晰；重生摄像机与 HUD 视觉；35 Bot 长局性能；第二台电脑的工坊资源获取。这些没有用服务端状态检查冒充画面／音频验收。

高血量、移动靶、试验命令与 QA 标记均只在测试构建中；公开生产插件不包含这些命令。测试结束关闭隔离游戏进程并恢复临时挂载。

## English

Production compilation and launcher/life-budget/balance/replay checks passed. The rifle table contains 24 ten-second native-damage trials with a normal heavily armored, refilled high-HP target. Shooter movement and competing tactics were constrained. The native level-3 control used test equipment, not a complete stock-AB installation. Results show strong top-tier firing but do not establish strict empirical ordering or human-skill equivalence. Two 50 m cases were skipped for invalid geometry.

Real projectile events verified release and post-blast movement after fixing weapon-selection, turn ownership, tracking and ground-bounce planning. Remaining landing outliers are explicitly retained. Client presentation/audio, free combat, long 35-Bot sessions and second-client downloads still require acceptance testing. QA commands are excluded from production.
