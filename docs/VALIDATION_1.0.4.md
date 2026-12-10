# 1.0.4 验证记录

验证日期：2026-12-11（UTC+8）。本次使用只监听本机的独立 Windows 服务端，没有启动或操控游戏客户端，没有替换用户的 1.0.3 房间，也没有改显示设置。

## 玩家拾取

在已正常进入运行回合的 Contact 测试房间，用假客户端作为真人代码路径的替身，调用实际 `CINSPlayer::BumpWeapon`。五项检查通过：主武器槽识别正确；地面步枪不会丢弃或替换现有步枪；投掷物不属于保护的枪械槽；实际拾取增加投掷物库存且原枪仍在；配装确认的换装窗口不被保护逻辑拦截。

这验证了服务器拾取接口和实际库存变化，尚未代替真人按键拾取、所有武器种类、库存满载及客户端自动切枪表现的实测。主副武器使用同一槽位保护规则；本轮实际替换样本为步枪。没有增加投掷物容量或凭空补充弹药。

## 原生跟随

核对本机 Windows 32 位 `server.dll` 的接口布局、调用参数和五项唯一签名，实际加载并调用原生移动请求。被核对的游戏模块 SHA-256：`490c8c6dd6334fa196110c2b9e4a98e696f40e17904b11a721b6a23cbc91a5aa`。Linux 只定位了同版符号，未做运行验证。

最终移动实现的 Contact 样本如下。1 m 按日志的 52.5 游戏单位换算；距离阈值只是受控跟随检查，不代表贴身间距和手感已合格。

| 场景 | 时长 | 两名友军结束距队长 | 结果 |
| --- | --- | --- | --- |
| 远处重新归队位置 | 25 s | 1.54 m / 6.04 m | 通过；同一批角色实际移动，行程约 64.38 m / 16.28 m |
| 有遮挡拐角，中途阻断移动 3.5 s | 18 s | 10.12 m / 5.12 m | 通过；触发有限回退，实际行程约 9.80 m / 9.02 m |
| 不同楼层重新归队 | 25 s | 3.94 m / 4.79 m | **未通过**；两名友军虽然接近，但仍未到队长所在高度 |

拐角样本要求同一个队长实际走完两段路线、同一批友军行程超过 300 单位、结束距离小于 600 单位、无人被刷新替换以及没有趴伏；阻断样本还要求回退确实触发。不同楼层额外要求高度差小于 48 单位。远处归队样本只是模拟复活后的位置，不是一次完整的死亡复活验收。各样本只在布置时放置角色，测试过程不靠瞬移赶路。

早期有等待阶段或回合重置的无效样本，未计入通过。Ministry 本轮尝试未离开等待状态，未计作导航验证。原生回合启动前的行为不能替代正式运行回合。强制写回合状态的辅助实验已弃用，未进入正式代码与发行包。

## 控制规则与日志

引擎内小队规则检查通过，覆盖友军等级映射、玩家持道具和移动时优先持枪、后方射界、转向掩护不改变世界移动方向、投掷提前提醒门控、四类本体语音资源可用和禁止趴伏请求。没有新增音效依赖。

热重载测试记录到已开始的原生投掷提醒迟到警告；这不能算作提前提醒成功。真人听感、完整投掷出手时序和混战配合仍需验证。正式新投掷继续要求成功发送提醒后至少 0.8 秒才允许拉环。

新增友军原生导航启用状态、请求状态和请求时间；拾取拦截与拾取后保枪写入复盘事件。日志构建版本改为引用实际插件版本，避免旧版本号残留。日志仅记录，不参与 AI 决策。

## 构建与发布检查

C# / SourcePawn 生产编译、启动器自检、复活额度检查及 AI 策略检查通过，无编译警告。生产插件另在隔离服务端实际加载为 1.0.4，原生导航与拾取接口均就绪，DHooks 已加载；隔离测试命令被确认为不存在。

发行包附完整源码和文件哈希；发布流程检查 SMX 的测试标记、打包源码一致性及私人数据。测试程序、实战日志、个人预设和游戏资源不进入公共发行包。

敌方枪法、反应和战术数值沿用 1.0.3，没有用本轮跟随测试冒充新的难度平衡或 TTK 测试。

## 已知限制

**截至本版本，友军 AI 尚未完成，跟随与掩护仍在改进中。** 跨楼层、复杂路径仍可能掉队或反复移动；受控样本通过不能代表所有地图与真人跑动方式。三名队友同时跟随、长局表现、客户端拾取手感、双端下载均未在本轮完整验收。

## English

Five native pickup checks passed in a running Contact round using a fake-client fixture through the human code path. Actual grenade inventory increased while the rifle was preserved; the inventory-confirm window remained exempt. Human input, all weapon types and client auto-switch presentation still require playtesting.

Final native-follow tests passed a distant regroup and an obstructed corner/recovery case on Contact. The different-floor case **failed** its elevation requirement. Ministry remained in the waiting state and was not counted as a navigation pass. Fixture placement, damage protection and diagnostic commands are QA-only. Friendly AI remains unfinished; complex routes, in-combat cover and audible throw timing remain open. Enemy difficulty values and display settings are unchanged from 1.0.3.
