# 1.1.0 更新 / Release notes

## 创意工坊支持

继续通过 Steam 订阅并下载 [35AB](https://steamcommunity.com/sharedfiles/filedetails/?id=859127166)、[Realistic bots](https://steamcommunity.com/sharedfiles/filedetails/?id=3754471128)、[BR.1](https://steamcommunity.com/sharedfiles/filedetails/?id=1494536195)、[TCE](https://steamcommunity.com/sharedfiles/filedetails/?id=2752265980)。本版不增加依赖。首次安装请完整解压 Windows ZIP，在启动器右上角“安装 / 修复”检查环境。

## 中文

- 状态栏新增 **守点成功剩余时间**，与 **敌方控点倒计时** 分行显示；两行分别标注进行中或暂停原因。
- 适配游戏提示的文本长度限制。内容过长时自动使用紧凑排版，保留 HP 数值、两条计时与重试统计，避免末行截断。
- **存活真人或友军 Bot 在占领区内都算我方防守者**。只有我方在点时累计成功时间；只有敌方在点时累计敌方独占时间；双方争夺或空点时两边暂停。死亡单位不计入。
- 成功时长沿用该次原生反攻的时长，敌方独占失败阈值仍为 180 秒。离点后累计值保留，重新入点继续。
- 友军单独守满时可推进到下一目标。个人复活额度和真人额度耗尽后的失败重试规则不变。
- 复盘增加友军／我方在点字段，并区分成功计时与敌方控点计时；旧版日志继续兼容。

升级请先关闭旧房间和启动器，完整解压 1.1.0；复制旧 `presets/` 可保留自己的设置。分辨率和游戏显示设置不变。友军复杂路线跟随与掩护仍未完成，详见 [验证记录](VALIDATION_1.1.0.md)。

## English

Subscribe to the four original Workshop items above and finish Steam downloads. No new dependency is added. Extract the full Windows ZIP and use **Install / Repair** for first-time setup.

- The status panel now separates **defense-success time remaining** from **enemy-occupation time remaining**, each with its own running/paused reason.
- Long status messages use a compact layout to fit the native text limit while retaining HP, both timers and the retry totals.
- Living human players and friendly Bots both count as defenders. Friendly-only control earns success time; enemy-only control earns enemy-occupation time. Contested or empty points pause both clocks. Dead bodies do not count.
- Success uses the native duration for that counterattack; enemy-exclusive occupation retains its separate 180-second failure threshold. Pausing retains accumulated progress.
- Friendly Bots can finish a defense without a human in the point. Personal respawn budgets and the human-exhaustion retry rule are unchanged.
- Replay records friendly/team presence explicitly while retaining compatibility with older logs.

Close the old room and launcher before upgrading. Copy your old `presets/` folder to preserve custom settings. Game display settings remain untouched. **Friendly following and cover are still unfinished.** See the validation record for the tested scope.
