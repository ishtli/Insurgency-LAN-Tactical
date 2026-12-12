# AI 难度与验证 / AI balance and validation

## 1.0.9 的选择方式

枪法 **0–10**，战术 **0–6**，两项独立。默认枪法 **3**、战术 **4**；切换枪法不会覆盖战术。局内设置投票使用同样的编号，并同时显示中文和英文。

枪法 0–3 保留原版 AB 射击控制，可叠加任意增强战术。战术 0 是增强战术的最低档，并非关闭；感知、听声快照、信息共享、掩体、切角和投掷仍然工作。战术不会把原版枪法自动升级为自定义瞄准。77 种组合的实际引擎参数检查覆盖了这一点。

战术旧 4–10 改为显示 0–6，内部配置仍保留旧值，以兼容已保存的增强战术预设。旧纯原版预设载入新版界面时启用最低战术 0，枪法值不变。增强战术执行质量没有随编号改变。枪法变化只重排瞄准：旧 4 → 新 6、旧 5 → 新 7、旧 6 → 新 8、旧 7 → 新 9；10 的瞄准参数不变。4、5 填在旧 4 以下。低档仍快速开火，主要通过相对较大的误差提供反击空间。

## 开火时机

下表是获得可用情报后的**控制器最低等待**，不是保证首枪时间，也不是 TTK。实际首枪还受发现、转向、枪械部署、装填、掩体和原生射速约束。0–3 使用游戏自己的射击决策，没有本插件的固定等待值。

| 枪法 | 1.0.8 ≤10 m / 10–50 m / >50 m | 1.0.9 ≤10 m / 10–50 m / >50 m |
| --- | --- | --- |
| 4 | 750 / 770 / 810 ms | 650 / 670 / 710 ms |
| 5 | 650 / 670 / 710 ms | 650 / 670 / 710 ms |
| 6 | 550 / 570 / 610 ms | 550 / 570 / 610 ms |
| 7 | 450 / 470 / 510 ms | 450 / 470 / 510 ms |
| 8 | 360 / 380 / 420 ms | 360 / 380 / 420 ms |
| 9 | 270 / 290 / 330 ms | 270 / 290 / 330 ms |
| 10 | 180 / 200 / 240 ms | 180 / 200 / 240 ms |

1.0.8 的 5 档开火时机作为新档位的下限，不通过进一步拖慢低档开火来降难度。其余转向、点射、掩体和战术分档保持各自原有参数。持续目视会逐渐收敛瞄准误差；只听到或通过队友获得的旧位置快照不会无限累积精度。顶档仍以准确、迅速的头胸射击为目标，不修改子弹命中结果，也不宣称已经等同某个人类段位。

## 战术执行

| 战术 | 名称 | 20 m 投掷落点最大额外误差 | 爆炸后前压等待 |
| --- | --- | --- | --- |
| 0 | 新手 | 约 1.98 m | 850 ms |
| 1 | 入门 | 约 1.68 m | 728 ms |
| 2 | 简单 | 约 1.37 m | 607 ms |
| 3 | 正常 | 约 1.07 m | 485 ms |
| 4 | 略好 | 约 0.76 m | 363 ms |
| 5 | 稍难 | 约 0.46 m | 242 ms |
| 6 | 高级配合 | 约 0.15 m | 120 ms |

距离按 52.5 Source 单位 / 米估算。投掷误差是对情报快照的额外落点偏移，实际弹道、地形反弹、目标移动和原生动画可能造成更大偏差。爆炸后前压最多分配给两名掌握相关情报的敌人，受路径、直接接敌和压制条件约束。修改战术会改变遭遇节奏，因此整场实战 TTK 可能变化，即使枪法参数完全相同。

敌方闪光 : 破片默认 **1:2**，提供 1:1、3:4、4:3、1:2、2:1、1:3、3:1。配装按有限装备槽取整；出手时只有两种都有库存且符合距离、弹道条件才按权重选择，否则选择可用种类。单局实际投出数量不保证严格符合该比例。破片伤害默认 50%，子弹默认 100%，均可单独设置为 0–100%。

## 友军与安全检查

友军枪法沿用映射：敌 4/5/6 → 友 4，敌 7/8/9/10 → 友 5/6/7/8；敌 0–3 使用对应原生枪法。战术同样独立降档，显示 0/1/2/3/4/5/6 对应友军 0/0/0/1/2/3/4。原生 cvar 仍是全局设置，逐 Bot 映射只适用于本插件接管的部分。

友军以跟随和持枪掩护为先；玩家持道具、正在移动或后卫需要看守射界时，不启动新的反清。已拉环的投掷先完成出手，不因跟随、掩体或切枪抢占而掉在脚下。购买计划优先 3 枚破片和 1 枚闪光，再考虑护甲及枪械，受玩家同等点数预算限制。出手优先破片，库存或距离不合适时使用闪光。

提醒使用游戏自带 Security 音效和聊天文字，在已提交的原生释放动画中、实际出手前约 **0.1 秒**发送；缺少对应音效时不启动受控投掷。热重载时已经在原生释放动画中的投掷可能来不及完整预警，会记入日志。服务端下发成功不等于客户端听感已验证。友军落点检查只考虑当下队友身体位置，不用爆炸半径或未来移动范围阻止投掷；玩家后来进入爆炸区域仍可能受伤。

友军始终禁止趴下。敌人仅在远距离、停稳且实际可见的交火中允许原生趴伏，近距离接敌退出。蹲起请求有过渡限速和保持时间，不直接修改当前姿态或碰撞体。复杂路线跟随和掩护仍在改进，**友军 AI 尚未完成**。

## 测量口径

隔离服务端使用原生回合、实际战斗模型和重甲靶子。目标生命设为 10000，受击后补回，累计真实生命损失达到 100 时记等效 TTK；不是无敌或强制判中。对照固定 AKM、射手位置与靶子距离，暂停掩体和投掷以单独检查射击。原生 3 档对照使用同一武器，不代表原版 AB 的全部职业与装备。

保留未发现、未命中、未在采样时间内击杀的样本。日志记录首次可见、首枪、首个命中、部位和实际伤害。少量随机样本不能保证相邻档位每次交战都严格排序。测试代码只在 `LOCAL_LAN_TESTING` 构建启用，成品插件检查禁止包含测试命令和回调。测试方法与本版有效结果见 [1.0.9 验证记录](VALIDATION_1.0.9.md)。

## English

Version 1.0.9 uses independent **Shooting 0–10 / Tactics 0–6**, default **3 / 4**, in both launcher and bilingual in-game votes. Native shooting 0–3 keeps native firing while every tactical selection enables enhanced perception, teamwork, cover and grenades. Tactical 0 is the lowest enhanced grade, not disabled. The displayed 0–6 corresponds to stored legacy 4–10 for compatibility.

Accuracy moves old 4/5/6/7 to new 6/7/8/9; new 4/5 are softer and 10 remains unchanged. The first table lists controller waits, not measured first shots or TTK. New enhanced grades never wait longer than the old grade-5 floor; other firing/cover parameters retain their scales. The second table lists tactical grenade error bounds and post-blast delays. Native cvars and per-Bot selectors were checked across all 77 combinations.

Enemy flash:frag weights default to 1:2 and affect both finite-slot loadout preference and throw selection; unavailable or unsafe types fall back. Friendly loadouts favor three frags and one flash within the player supply budget. Friendly stock-voice/text warnings occur about 0.1 seconds before committed native release. Current teammate bodies at the landing point are checked, without a blast exclusion radius or future movement prediction. In-flight explosives are not teleported or redirected. Friendly AI remains unfinished.

The isolated rifle fixture uses real models, heavy armor, native bullets and damage; a refilled 10000-HP target measures cumulative 100-HP-equivalent TTK. Fixed AKM, positions and temporarily disabled cover/grenades isolate shooting. Preserve missed and incomplete trials; this is not human-client audio/render validation or proof of human skill equivalence. See the linked version validation report for results and limits.
