# 1.0.9 更新 / Release notes

## 创意工坊支持

继续通过 Steam 订阅并下载 [35AB](https://steamcommunity.com/sharedfiles/filedetails/?id=859127166)、[Realistic bots](https://steamcommunity.com/sharedfiles/filedetails/?id=3754471128)、[BR.1](https://steamcommunity.com/sharedfiles/filedetails/?id=1494536195)、[TCE](https://steamcommunity.com/sharedfiles/filedetails/?id=2752265980)。本版不增加依赖；游戏、工坊资源与 SourceMod 运行时不随 ZIP 重分发。首次使用请完整解压 Windows ZIP，在启动器右上角“安装 / 修复”完成检查。

## 中文

- 枪法 **0–10**、战术 **0–6** 独立选择，修改其中一个不会覆盖另一个。默认 **枪法 3 / 战术 4**；原版枪法 0–3 可正常搭配增强战术，无需删除这些档位。战术 0 也有战术行为，表示最低执行档。
- 低档主要削弱瞄准：旧枪法 4 移到新 6，旧 5–7 移到新 7–9，10 保持 `impossible`。新 4、5 位于旧 4 以下；新增强档开火等待不慢于旧 5 档。掩体和战术不随枪法重排。
- 局内枪法、战术、敌人数及队友增减投票使用中英双语；战术显示改为新手、入门、简单、正常、略好、稍难、高级配合。修复切换语言后禁用下拉框残留旧语言的问题。
- 友军优先破片雷，购买计划倾向 **3 破片 + 1 闪光**。提醒移到已提交的原生释放动画中、实际出手前约 **0.1 秒**。保留游戏语音和文字提醒，避免提前喊话后长时间准备或取消。落点避让只看当前队友位置；玩家随后进入爆炸区域仍可能被炸伤。
- 每次推进新目标，存活敌人通过游戏原生出生系统重新部署；闲置敌人用原生导航回防当前目标，不复用玩家或友军的重生位置。
- 修复反攻时空点、真人全灭后赶路期间仍自动结算的问题。原生反攻结束时钟只累计**真人在点内且无敌人争夺**的时间；同时拦截敌人全灭导致的提前结束。敌方独占 180 秒失败计时仍独立存在，真人入点暂停，超时恢复该点进攻。
- 第二页默认敌方 **闪光 : 手雷 = 1:2**，增加 **1:3、3:1**；同时影响配装倾向和出手选择。子弹 100%、破片 50% 的默认伤害不变。
- 复盘识别新版战术编号、100 ms 提醒、实际守点计时和新目标敌人部署。生产插件构建检查排除测试命令、测试回调和退役医疗接口；保留必要的旧预设迁移。

升级请关闭旧房间和启动器后完整解压新版，将旧 `presets/` 复制到新目录以保留自己的配置。自定义预设不会被新默认覆盖；需要新默认时重新选择或保存相应参数。游戏分辨率和显示设置不变。

**友军 AI 尚未完成，复杂路线的跟随与掩护仍需要更多实战验证。** 本机隔离测试不等于全部工坊地图、真人听感或双端资源分发验证。具体范围见 [验证记录](VALIDATION_1.0.9.md)，控制器设计值见 [AI 难度说明](AI_BALANCE.md)。

## English

Subscribe to the four original Workshop items linked above and finish Steam downloads. No new dependency is added; game/Workshop/runtime assets are not redistributed. Extract the complete Windows ZIP and use **Install / Repair**.

- Independent **Shooting 0–10 / Tactics 0–6**, default **3 / 4**. Native shooting 0–3 works with every enhanced tactical grade. Tactical 0 is the lowest enhanced grade, not disabled.
- Remap lower-tier accuracy: old 4/5/6/7 becomes new 6/7/8/9; 10 stays `impossible`. Fill 4/5 below old 4 while keeping reaction no slower than old grade 5. Preserve cover/tactical scales.
- Bilingual in-game settings votes and consistent tactical numbering. Fix stale language in a disabled launcher selector.
- Friendlies prioritize frags, with a three-frag/one-flash purchase plan. Stock voice/text warnings occur about 0.1 seconds before committed native release. Landing safety uses current teammate positions rather than a blast exclusion radius or predicted player movement.
- Redeploy surviving enemies through native spawn selection at each new objective; idle enemies navigate back to defend.
- Counterattack success requires the native duration of actual uncontested human control. Empty points, dead players and friendly Bots alone pause it; killing the last enemy cannot finish early. The separate 180-second enemy-occupation failure clock remains paused by human presence and retries the current attack on expiry.
- Enemy flash:frag default **1:2**; add **1:3 and 3:1**. Weights affect loadouts and throw selection. Default damage remains bullet 100%, frag 50%.
- Extend offline review and verify production binaries exclude QA commands/callbacks and the retired medical API. Preserve compatibility migrations and game display settings.

**Friendly AI remains unfinished.** Existing custom profiles are preserved; copy the full `presets/` folder only after closing the old launcher/server. See the validation report for measured scope and untested cases.
