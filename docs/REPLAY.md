# 复盘日志 / Replay logs

## 中文

每张地图 / 每次重新开启记录器创建独立 JSONL，位于服务端 `insurgency/addons/sourcemod/data/lan-replays/`。`wall_unix` 为 Unix 秒，`time` 为引擎时间，`tick` 为游戏 tick。正常关闭有 `session_end`；损坏、过长或未完成的行会跳过并警告。

首页“虚拟局域网兼容”右侧的记录开关控制整套记录。包括配置、阶段推进与失败来源、个人额度及复活、守点状态、实际受击，以及下列数据。每 2 秒刷新；异常退出可能丢失末尾缓冲。达到 64 MiB 后自动续写同局下一段；256 MiB 为单段兜底上限，不自动删除历史。

| 记录 | 内容与频率 |
| --- | --- |
| `actor_state` | 真人每秒、Bot 每两秒：位置、视角、速度、HP、护甲等级、持有武器、弹药、闪光 / 破片库存、补给、观察状态；Bot 还包含掩体 / 投掷 / 脱困状态和情报快照年龄 |
| `ai_decision` | 接敌、自保取消投掷、排队、拉环、出手前安全检查、掩体、脱困、爆炸后推进等状态转换；不是每帧重复写入 |
| 真人开枪、投掷、爆炸 | 真实游戏事件；可关联谁投掷、何时爆炸和后续决策 |
| `ai_throw_launch` / `ai_blast_response` | 计划落点、实际出手速度、计划与爆炸位置的距离、前压候选和未分配原因；可区分投掷偏差与安全中止 |
| `damage` | 实际生命损失、护甲、武器、距离、最近射线命中部位；不抽样 |
| 敌方出枪采样 | 默认全服最多 8 样本 / 秒；用于方向与命令核对，不能计算完整命中率 |

文件头的 `session` 与 `part` 关联同局分段。日志页“导出同局复盘包”会收集同一 session 的 JSONL，附各段文本 / JSON 摘要；运行中的日志按导出时长度制作快照。不会顺便打包服务器控制台日志、预设或 RCON 文件。

计数口径：

- 受击开关开启时记录经过 SDKHook 的实际损失；霰弹可能产生多个事件。事件数不能当作子弹数，致死扣血被剩余 HP 截断。
- `armor_gear` 表示装备等级 0/1/2；`m_ArmorValue` 不是护甲等级。
- 首次受击到死亡的时间不等于暴露到首次命中的时间；多个攻击者之间的事件间隔不等于某把枪的射速。
- 出枪默认全服最多 8 样本/秒。内部开发配置支持 1–20，但玩家页只保留整套记录开关。每个 Bot 保存最新出枪、轮流采样，不是完整命中率统计。
- 候选目标是当时夹角最近的真人快照，不一定是原生目标。世界射线最多延后 0.25 秒复查；`-1` 表示未复查。
- `command_age` 表示最近完成的 usercmd 距开枪的时间；`-1` 表示无可用指令。朝地、角度和守点计时告警都是排查线索，不能单独证明故障。
- `testing=1` 是隔离替身 / 人工样本，不是玩家战绩。
- AI 累计计数不能逐行相加；状态采样也无法证明采样间没有短暂异常。日志能核对服务端位置、姿态与武器，不能证明客户端模型、摄像机或音效显示正常。
- `rush_plans` 是前压分配数，`rush_frames` 才是下达前压移动的帧数，均不等于成功冲进目标区域；`landing_error` 是实际爆炸位置到计划位置的三维距离（Source 单位），包含高度差。

记录不含昵称、SteamID、IP、聊天或 RCON 密码，不自动上传；摘要 JSON 也不携带构建电脑的绝对用户路径。手动分享前仍请检查文件，不要把原始控制台日志或整个服务端目录直接上传到公开 Issue。

界面可生成摘要，或选用离线命令：

```text
InsurgencyLAN.exe --analyze-log "path\to\session.jsonl"
```

## English

Per-map JSONL files reside in `insurgency/addons/sourcemod/data/lan-replays/`. Normal completion writes `session_end`. The reader tolerates incomplete/invalid/overlong lines, reports missing closure and writes adjacent `.review.txt` / `.review.json` summaries.

The home-page logging checkbox controls configuration/stages/retries/respawns, SDKHook damage, human states every second, bot states every two seconds, decision transitions, actual player fire/grenade/explosion events and sampled enemy shots. States include weapon/ammo/throwables/supply, observer state and bot control/intel age. Flush interval: 2 seconds. Automatic rotation: 64 MiB with a 256 MiB fallback ceiling; no history deletion.

Headers associate parts with `session` and `part`. Export Same Session collects all adjacent same-session JSONL files with text/JSON summaries into one ZIP. Live files are copied only to their snapshot length. No presets, RCON data or raw server console logs are included.

Damage events are not bullet counts, particularly for shotguns; lethal HP loss is capped by remaining health. Armor gear tier differs from `m_ArmorValue`. Time from first damage to death is not exposure-to-first-hit latency.

Shots are fairly sampled across bots at 8/s globally; the 1–20 developer knob is hidden from the player UI. A candidate is the closest-angle human snapshot, not a confirmed native target. World traces can be delayed up to 0.25 s. Negative trace/command-age fields mean unavailable data. Cumulative counters must not be summed across rows. Anomaly warnings are clues, not proof; telemetry cannot certify client camera/model/audio rendering. `testing=1` identifies isolated QA builds.

No player names, SteamIDs, IPs, chat, RCON passwords or automatic uploads. Inspect logs before sharing; avoid publishing raw console logs or server folders. Offline analysis starts no game process.

## 1.0.3 小队记录

角色抽样增加姿态、跟随玩家、距离、分区射界、路线目标、是否回退与路线变体；`squad_counters` 汇总路线、侧道、回退、行进开火和后方警戒。新增 `buddy_grenade_warning` 与 `buddy_grenade_release`，可核对提醒接收人数、提前毫秒数和迟到边界。事件发送成功只证明服务端下发，不能证明用户音量设置下的实际可听性。

## 1.0.5 跟随记录

`buddy_native_active` 表示正在使用原生导航，`buddy_trail_link` 表示沿玩家真实落地路点衔接，`buddy_local_position` 表示正在附近选位；目标三维坐标为 `buddy_goal_x/y/z`。结合队友和玩家的位置、高度、速度及 `buddy_regroup`，可区分远处归队、跨层错位、路口受阻和已到位掩护。模式事件为 `buddy_native_regroup`、`buddy_trail_link`、`buddy_local_position`，停止原生请求记录 `buddy_native_stop`。这些字段只做诊断，不参与决策。

窄路等待记录 `buddy_passage_wait`、`buddy_station_release` 事件；状态行的 `buddy_station`、`buddy_station_x/y/z`、`buddy_station_seconds` 分别表示是否等待、固定位置与剩余秒数。`posture_transition` 记录通过姿态门控的请求；角色的 `stance` 与 `desired_stance` 可用于核对实际状态，但不能代替客户端动画观察。

`wish_x/y` 和 `command_yaw` 记录最终输入的世界移动方向与视角，帮助定位转向后跑偏。`cover_peek_ready` 表示已实际起身并开始探头射击窗口。隔离测试还会产生 `qa_squad_frame`、`qa_squad_result`；这些测试入口和事件不编入正式插件。

投掷取消新增明确原因：`throw_cancel_timeout`、`throw_cancel_missing_item`、`throw_cancel_blocked_arc`、`throw_cancel_policy_or_follow`，与已有的 `throw_cancel_self_defense` 区分。结合 `ai_throw_draw_cancel` 的准备时长和持有物，可以判断是否因换武器、路径安全或自保取消，而不把所有未出手都归为 AI 不积极。

English: follow telemetry distinguishes native navigation, grounded route links and local positioning, with 3D destination coordinates. Use these modes together with positions, elevation, movement and regroup status; sampled distance alone is not proof of successful cover.

## 1.0.9 守点与投掷记录

`defense_control_clock` 记录目标、原生要求时长、已累计真人控制秒数、剩余秒数、是否计时及双方实际在点状态；`defense_control_complete` 记录实际控制时间达标。它与敌方独占 180 秒的失败时钟不同，不能混为同一个倒计时。

`enemy_stage_redeploy` 记录通过原生出生系统重部署的敌人及目标；结合后续角色位置采样检查最终出生位置。`enemy_idle_return_to_objective` 表示下达回防请求，不代表已经抵达。

1.0.9 的复盘界面将内部战术 4–10 显示成 0–6，并按 100 ms 检查已提交投掷的提醒提前量。旧版本仍按旧编号和 800 ms 门槛读取，不把旧日志误判为新版行为。服务端能核对发送语音与真实出手时刻，无法证明客户端实际听清提醒。

English: `defense_control_clock` and `defense_control_complete` track the native duration of actual uncontested human control, independently of the enemy-occupation failure timer. `enemy_stage_redeploy` records native respawning; later actor samples show final positions. An idle-return event is an order, not arrival. Review uses displayed tactics 0–6 and a 100 ms warning threshold for 1.0.9, retaining legacy interpretation for older logs. Audio delivery is not a client audibility test.

## 1.1.0 友军守点

`state` 增加 `hold_buddy`、`hold_defenders`；`defense_control_clock` 增加 `friendly_inside`、`defenders_inside`。它们分别表示点内是否有存活友军 Bot、是否有任一我方防守者。原 `hold_human` / `human_inside` 仍只表示真人。

成功计时允许真人或友军独占据点；敌方计时只在没有我方防守者时累计。复盘优先读取 `hold_defenders`，旧日志缺少该字段时使用原 `hold_human`，保留当时的判定规则。

English: 1.1.0 adds explicit friendly/defender occupancy without relabeling Bots as humans. Both clocks use living team occupancy. Legacy logs fall back to their original human-presence field.
