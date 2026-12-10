## 创意工坊支持

先在 Steam 订阅以下四项，等待下载完成，再在启动器点“刷新下载”：

- [35 Angry Bots（35ABMAIN）](https://steamcommunity.com/sharedfiles/filedetails/?id=859127166)：基础玩法与素材。
- [Realistic bots](https://steamcommunity.com/sharedfiles/filedetails/?id=3754471128)：感知参数来源。
- [BR.1 – 35 Angry Bots Patch](https://steamcommunity.com/sharedfiles/filedetails/?id=1494536195)：敌方配装来源。
- [TCE – The Co-Op Experience](https://steamcommunity.com/sharedfiles/filedetails/?id=2752265980)：武器分类与行为定义来源。

启动器读取本机已下载的工坊内容并生成运行时适配设置，不改动订阅原文件。发布 ZIP 不包含游戏或工坊素材。本项目尚无独立工坊 ID，生成适配内容的跨客户端自动分发尚未完成双端验证。

## 1.0.1 更新

- Bot 有移动意图却卡住约 1 秒时，短暂交还游戏原生寻路。敌军默认不冲刺；友军只在离存活玩家超过约 1200 游戏单位时允许原生冲刺追赶。
- 敌军的破片雷或闪光弹实际爆炸后，最多两名掌握附近目标情报的队员尝试约 1.5 秒推进；遭受火力、正在射击或前路受阻时中止。
- 加入的友军 Bot 固定使用本插件的 4 档逐 Bot 战术控制。玩家持主副武器时，友军可考虑用自带投掷物反清；玩家使用其他物品时，友军持枪掩护。两方的情报共享与投掷安全检查按阵营隔离。

安装包包含启动器、服务端插件及源码，不包含游戏或创意工坊资源。已通过 Windows 编译、自检和独立测试服加载检查；上述战斗行为仍需在实际游戏中验证。游戏原生 AI cvar 为全局设置，友军固定 4 档只适用于本插件的逐 Bot 控制。

## English

### Steam Workshop support

Subscribe to [35 Angry Bots](https://steamcommunity.com/sharedfiles/filedetails/?id=859127166), [Realistic bots](https://steamcommunity.com/sharedfiles/filedetails/?id=3754471128), [BR.1 – 35 Angry Bots Patch](https://steamcommunity.com/sharedfiles/filedetails/?id=1494536195), and [TCE – The Co-Op Experience](https://steamcommunity.com/sharedfiles/filedetails/?id=2752265980). Wait for Steam downloads, then use **Refresh Downloads** in the launcher. It reads local Workshop files and generates adapter settings without modifying subscribed files. The ZIP contains no game or Workshop assets. Automatic distribution of the generated adapter to another client has not passed two-client testing.

### v1.0.1 changes

- Bots that try to move without making progress briefly return to native navigation. Enemy sprint stays disabled by default; friendly bots may use native sprint only when more than about 1,200 game units from a living player.
- After an enemy frag or flash actually detonates, up to two informed teammates attempt a roughly 1.5-second push. Fire, incoming pressure, or blocked geometry cancels it.
- Friendly bots use fixed level-4 per-bot tactical control. They may consider carried grenades while a player holds a primary or secondary weapon, and cover with guns while the player uses another item. Intelligence sharing and grenade safety remain team-specific.

The package includes the launcher, server plugins, and source, but no game or Workshop assets. Windows compilation, self-tests, and isolated server loading passed. In-game combat behavior still needs playtesting. The game's native AI cvars are global; the friendly level-4 setting applies to this plugin's per-bot control.
