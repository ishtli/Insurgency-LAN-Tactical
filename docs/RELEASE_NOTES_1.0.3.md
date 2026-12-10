# 1.0.3：队友跟随与难度调整

## 创意工坊支持

继续读取已订阅的 35AB、Realistic bots、BR.1 和 TCE 原作者内容；[订阅及来源](DEPENDENCIES.md)。新增投掷提醒使用游戏本体语音，没有新增音效 Mod 或重分发游戏资源。医疗包行为保持原作者实现。

## 本版变化

- 旧 4 档枪法 / 反应移到新 7 档，新 4–6 更宽容，10 保持原有顶档射击参数；保留战术和感知能力。
- 友军等级：敌 4/5/6 → 友 4；敌 7/8/9/10 → 友 5/6/7/8。
- 跟随优先于旧掩体停留；路线走廊内自由选位、提前避让、窄路让行，卡住后有限回退和重规划，不扩大碰撞体、不瞬移。
- 分配侧面与后方射界；移动接敌保留持枪压制，玩家持投掷物或其他道具时优先架枪掩护。友军不执行敌军的主动侧绕和爆炸后突击。
- 投掷前本体语音加中文提醒，至少 0.8 秒后才能拉环；缺音效时不启动受控投掷。保留库存、弹道与友方安全检查。
- 双方增强 AI 减少蹲姿并取消常规趴伏。复盘新增跟随归属、射界、路线目标、避让回退和提醒提前量。

本版未启动客户端、未改显示设置。实际测试范围与限制见 [验证记录](VALIDATION_1.0.3.md)；真人跟随手感、听感和新版 TTK 仍需实战确认。

## English

Workshop support remains first: use the original subscriptions listed in [dependencies](DEPENDENCIES.md). No extra sound mod is needed; warnings use shipped game audio, without redistribution.

Old level-4 shooting moves to new level 7; soften new 4–6 and preserve level 10. Friendly grades map 4/5/6 → 4 and 7/8/9/10 → 5/6/7/8. Prioritize corridor-based following, soft separation, yielding, bounded backtracking and gun cover. Assign side/rear sectors; maintain gun cover while moving or while the player handles utility. Require voice/text warning at least 0.8 seconds before priming a new controlled throw. Reduce habitual crouching and prone on both enhanced teams. Extend replay telemetry. No display changes; see validation limits.
