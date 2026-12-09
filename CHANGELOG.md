# 更新记录 / Changelog

## 1.0.1 / v1.0.1

- AI 有移动意图却卡住约 1 秒时，短暂交还原生寻路；敌军仍禁冲刺，友军只有远离存活玩家时可用原生冲刺追赶。
- 敌军自己的破片雷或闪光弹爆炸后，最多两名掌握附近目标情报的队员尝试约 1.5 秒推进；受击、射击或路径受阻则中止。
- 加入的友军 Bot 使用固定 4 档逐 Bot 战术控制，复用目视、听声、队内通报、掩体、反清和侧路；玩家持主副武器时可考虑现有投掷物，换其他物品时负责持枪掩护。
- 阵营隔离情报和投掷安全检查；游戏原生 AI cvar 是全局设置，不能给友军单独设一套原生参数。

### English

- Return blocked bots to native navigation briefly after about a second without progress. Enemy sprint remains disabled; distant friendly bots may use native sprint to catch up with a living player.
- After an enemy frag or flash detonates, at most two informed teammates attempt a roughly 1.5-second push, stopping on fire or unsafe geometry.
- Friendly bots use fixed level-4 per-bot tactics, sharing sight, hearing, team reports, cover, counterclear and local flanking. They consider carried grenades while a player holds a primary or secondary, and provide gun cover while the player uses another item.
- Team reports and grenade safety are isolated by side. Native AI cvars remain global rather than per-bot.

## 1.00 / v1.0.0

- 首次公开源码与可重现的 Windows 构建、干净打包脚本。
- 10 档名称改为 `impossible`，枪法与战术参数不增加。
- 首页只保留复活额度选项；开关和高级选项仍在模组设置，关闭时首页置灰。
- 补充配套 SMX 启动前检查，保留预设迁移与离线日志。
- 服务端位置支持环境变量、相对 / 绝对路径文件，兼容原有安装。
- 提供官方服务端安装脚本、依赖哈希、原作者署名和许可文件。
- 公开包不包含个人配置、实战日志、游戏 / 工坊素材或许可未确认的医疗包。

### English

- First public source release with reproducible Windows build and clean packaging scripts.
- Rename difficulty 10 to `impossible` without raising its parameters.
- Keep only primary respawn quotas on the home page; advanced options and enable toggle remain in module settings.
- Check the bundled plugin before launch; retain profile migration and offline logs.
- Add portable server location configuration, an official-runtime setup script and pinned archive hashes.
- Include attribution/licenses; omit private data, game/Workshop assets and the unconfirmed-license medical dependency.
