# 复盘日志 / Replay logs

## 中文

每张地图 / 每次重新开启记录器创建独立 JSONL，位于服务端 `insurgency/addons/sourcemod/data/lan-replays/`。`wall_unix` 为 Unix 秒，`time` 为引擎时间，`tick` 为游戏 tick。正常关闭有 `session_end`；损坏、过长或未完成的行会跳过并警告。

包括实际配置变化、阶段推进与失败来源、个人额度及复活、每秒守点状态、玩家实际扣血 / 扣甲、AI 诊断计数与限速出枪采样。每 2 秒刷新；异常退出可能丢失末尾缓冲。单文件 256 MiB 到达上限后注明并停止记录该段，不自动删除历史日志。

计数口径：

- 受击开关开启时记录经过 SDKHook 的实际损失；霰弹可能产生多个事件。事件数不能当作子弹数，致死扣血被剩余 HP 截断。
- `armor_gear` 表示装备等级 0/1/2；`m_ArmorValue` 不是护甲等级。
- 首次受击到死亡的时间不等于暴露到首次命中的时间；多个攻击者之间的事件间隔不等于某把枪的射速。
- 出枪默认全服最多 8 样本/秒，菜单可选 1–20。每个 Bot 保存最新出枪、轮流采样，不是完整命中率统计。
- 候选目标是当时夹角最近的真人快照，不一定是原生目标。世界射线最多延后 0.25 秒复查；`-1` 表示未复查。
- `command_age` 表示最近完成的 usercmd 距开枪的时间；`-1` 表示无可用指令。朝地、角度和守点计时告警都是排查线索，不能单独证明故障。
- `testing=1` 是隔离替身 / 人工样本，不是玩家战绩。

记录不含昵称、SteamID、IP、聊天或 RCON 密码，不自动上传；摘要 JSON 也不携带构建电脑的绝对用户路径。手动分享前仍请检查文件，不要把原始控制台日志或整个服务端目录直接上传到公开 Issue。

界面可生成摘要，或选用离线命令：

```text
InsurgencyLAN.exe --analyze-log "path\to\session.jsonl"
```

## English

Per-map JSONL files reside in `insurgency/addons/sourcemod/data/lan-replays/`. Normal completion writes `session_end`. The reader tolerates incomplete/invalid/overlong lines, reports missing closure and writes adjacent `.review.txt` / `.review.json` summaries.

Logs include configuration changes, stages/retries/respawns, personal quotas, defense state, SDKHook-observed damage, diagnostic counters and throttled shot samples. Flush interval: 2 seconds. Per-file cap: 256 MiB; no automatic history deletion.

Damage events are not bullet counts, particularly for shotguns; lethal HP loss is capped by remaining health. Armor gear tier differs from `m_ArmorValue`. Time from first damage to death is not exposure-to-first-hit latency.

Shots are fairly sampled across bots, default 8/s globally, configurable 1–20/s. A candidate is the closest-angle human snapshot, not a confirmed native target. World traces can be delayed up to 0.25 s. Negative trace/command-age fields mean unavailable data. Anomaly warnings are investigative clues, not proof. `testing=1` identifies synthetic/stand-in testing.

No player names, SteamIDs, IPs, chat, RCON passwords or automatic uploads. Inspect logs before sharing; avoid publishing raw console logs or server folders. Offline analysis starts no game process.
