# 1.0.7 验证记录 / Validation

日期：2026-12-11。运行环境为 Windows、Insurgency 2014 专用服务器与 SourceMod 1.11。实际服务端检查在独立目录、测试端口进行，没有启动真人游戏客户端。

## 自动构建与界面

执行 `scripts/build.ps1 -SelfTest`，重发版最终本地结果目录标识：`20261211-093345-c5fc7080`（首发版为 `20261211-090145-9d9079c9`）。生产 SourcePawn 编译通过；以下检查通过：

- 首页／玩法文件分别序列化、独立加载，旧整套预设分别提取对应范围；只读 Default 与大小写绕过保护；隐藏 AI 参数不能经玩法导入开放。
- 子弹 100%、手雷 50%，数字框限制 0–100 整数；五组闪光弹／手雷比例和正确的默认方向。自定义我方装备点数及伤害值可保存、加载并生成服务端配置。
- 对实际 SourcePawn 策略函数进行权重归一化、弹药／距离回退与伤害作用对象检查。此项验证选择策略，不宣称实战投掷数量严格符合比例。
- 真人／友军合计四席、友军最多两名、加入额度与个人复活预算边界。
- 独立开服控制器：没有客户端时持续运行、重复启动拒绝、查询失败恢复、启动取消、取消与启动完成的竞态、进程退出、清理失败后重试。
- 五页中英文界面与状态解析；切换语言不改变配置、用户名称和 AI 规则。已查看第二页默认／自定义设置及服务器页渲染图。
- 原有难度组合、游玩日志、插件升级／回退与显示设置保留测试。
- `SetupServer.cmd` 真实 CMD 路径／取消／退出码检查，PowerShell 模块路径隔离、已有服务端只读校验、DHooks 缺失检测、离线安装及 Checkpoint 地图池。没有在本轮重新通过网络下载全部 Valve 内容。

## 医疗包移除修订

- 完整旧预设由 schema 16 迁移至 17，只删除医疗模块，其余保存值逐项序列化比较保持一致；更早的医护、医疗包及难度预设迁移检查也通过。
- 读取实际订阅的 35AB，检查 8／12 人剧本与 0／3／4／10 档：生成的原版及增强适配层均不含医疗装备或医护职业，保留自爆兵模板与敌方编组；切回原版难度指向非医护适配层。安装后清理生成文件通过。
- 依赖列表已移除医疗包，查看了中文页面渲染图；中英文界面检查通过。真实 CMD 与离线安装测试不再要求医疗文件或发出旧的缺失警告。
- 在移走医疗插件的隔离服务端上分别启动增强配置及原版 3 档；两次都进入运行状态，生产战术插件与 SuicideBomber 正常加载，插件列表没有 Lua Health Kit。实际读取剧本分别为 `codex_ai` 与 `codex_native`，自爆兵开关为 1。结束后检查受管理目录清理。
- 对用户已由旧安装器完成的服务端执行新版 `-ValidateOnly`，文件与运行时检查通过，没有下载或改写该目录。此项是只读就绪检查，不代表真人游玩验收。

以下原有伤害、加入和进程生命周期验证来自首发 1.0.7；医疗移除没有修改这些插件逻辑。本次没有重新进行双端或真人装备菜单操作。

## 隔离专用服务器

生产插件启动报告 `version=1.0.7 native_navigation=1 pickup_guard=1 posture_gate=1 split_difficulty=1`。

- 在没有 `insurgency.exe` 的情况下启动 District Checkpoint，RCON 与游戏 UDP 查询通过；读取地图、人口统计、服务端 FPS。无客户端持续运行超过三分钟，不触发客户端启动超时关服。
- 正常停止和启动取消均结束受管理进程并清理本次临时配置。另一次生产插件启动后主动终止受管理测试进程，控制器检测到异常退出并完成清理。没有把非本启动器拥有的进程作为停止目标。
- 在另行编译、仅测试用的 QA 插件中，用原生假客户端验证新身份继承最高真人剩余值、重连保留自身额度、四席限制及第五名真人身份被拒绝。假客户端身份替身不等同于两台真实 Steam 客户端验收。
- 在原生活动回合、明确开启 SDKHooks 伤害回调的条件下，对同一笔 40 点伤害测试 100%、50%、0%：子弹分别扣 **40 / 20 / 0 HP**；使用实际投出的 F1 实体作为伤害来源时同样扣 **40 / 20 / 0 HP**。玩家自身爆炸的分类不受敌方倍率影响。
- 实际观察到一次受控 F1 及一次 M84 投出，确认两种投掷物均能通过现有切换、瞄准和出手流程；不是长局使用频率统计。

早期 QA 尝试使用未完成生成的手雷实体，测试报错后服务端退出；后续删除了这种构造方式，改用正常投出的实体。早期伤害注入还默认绕过 SDKHooks，后来显式开启回调重新验证。上述通过结果来自修正后的测试，不能把早期失败当作已验证结果。QA 命令不编译进生产插件，测试 SMX 不进入发布包。

## 尚待真人验证

- 两台真实客户端的中途加入、职业／装备确认时序、联机资源下载，以及真人进入后 Bot 腾位的实际体验。
- 托盘操作、独立开服后本机客户端加入／退出的完整真人操作流程；本轮验证了控制器与界面代码，未自动操作游戏。
- 所有地图的出生位置、阶段失败恢复、投掷落点与长局闪／雷使用分布。
- **友军 AI 尚未完成**；本轮保留其投掷策略，没有提高友军出手次数。

本版没有重新调校 4–10 枪法或承诺达到新的 TTK 指标，也不修改游戏分辨率。

---

## English

Windows build/self-tests passed, including scoped presets, immutable Default, integer damage bounds, five weighted grenade choices, squad/quota contracts, host lifecycle, bilingual UI, installer CMD behavior, split difficulty, replay and display preservation.

The medical-removal reissue passed the complete suite again (`20261211-093345-c5fc7080`). Schema-16 migration retains unrelated settings; actual subscribed 8/12-slot theaters at tiers 0/3/4/10 omit medical roles/items and preserve bombers. Both enhanced and native-tier-3 isolated servers started with no medical plugin, selected the intended theater and loaded SuicideBomber and the production tactical plugin. The existing user server also passed the updated read-only prerequisite check without redownloading files. Actual human loadout-menu interaction and two-client gameplay were not repeated.

An isolated native server loaded production 1.0.7 without a client, answered RCON/UDP queries and survived over three minutes of no-client idle. Normal stop, startup cancellation and intentional process termination were detected and cleaned up.

A separately compiled QA plugin checked identity/quota/admission contracts using native fake clients. With SDKHooks enabled, 40-point injected bullet and actual-F1-source blast damage produced **40 / 20 / 0 HP** at 100/50/0 percent. One controlled F1 and one M84 were actually released. Initial QA mistakes involving an unspawned grenade and hook-bypassing damage injection were corrected before these results; no QA binary or commands ship in production.

Real two-client joining/download behavior, full tray/client operation, all-map spawn/retry behavior and long-session grenade distributions remain unverified. **Friendly AI remains unfinished.** Friendly throwing policy, shooting tiers and game display settings are unchanged by this release.
