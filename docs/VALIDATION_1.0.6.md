# 1.0.6 验证记录

日期：2026-12-11（UTC+8）。本版验证重点是首次安装、双语启动器和难度拆分。未操控真人客户端开局，未修改游戏显示设置。

## 首次安装

- 从 GitHub 重新下载实际发布的 1.0.5 Windows ZIP，核对发布哈希，并在独立目录测试原始 CMD。
- 复现了 PowerShell 7 父进程经 CMD 调用 Windows PowerShell 时找不到 `Get-FileHash` 的问题；原脚本失败后经过 `pause` 返回 0。修复后测试确认失败保持非零退出码。
- 全新匿名 SteamCMD 首次遇到 `Missing configuration`；刷新应用元数据后，完成实际 App 237410 下载及校验。安装的 Valve 数据约 9.5 GB，不是占位文件测试。
- 用固定哈希的官方 Metamod 1.12 / SourceMod 1.11 档案完成部署；检查真实服务器 DLL、DHooks、SDKTools、SDKHooks、地图及 Steam 安装清单。
- 在独立的本机回环地址启动 Contact Checkpoint，确认 SourceMod、DHooks、SuicideBomber 与 Local Tactical Assist 加载。导航、拾取保护、姿态限制和难度拆分接口正常。SourceMod 自带的 `nextmap` 报告不支持此游戏并停用；本项目使用游戏原生 Checkpoint 地图循环。
- 此干净目录没有安装外部医疗包；安装器明确报告 `NOT READY TO PLAY`，没有把运行时完成说成已可正常游玩。原有个人服务器未被此次安装审计覆盖。

自动脚本回归另外覆盖：取消时不写文件、含空格与 `&` 的路径、PowerShell 7 模块路径继承、不完整发布包、只读验证前后文件哈希不变、相对 `server-path.txt`、缺失 DHooks、离线项目插件部署及 Checkpoint-only 地图循环。文件布局用例使用惰性占位文件，不替代上面的真实下载／启动检查。

## 总体与战术难度

- 60 组允许的总体／战术组合通过预设保存／加载、旧 schema 14 迁移和规则生成检查。较低战术值及无独立意义的原版跨档组合被拒绝。
- 隔离服务端执行同样的 60 组组合，逐组比较 **23 项实际原生射击 cvar**。提高战术时，枪法、反应、跟踪、噪声与点射相关参数没有随之升档：`failed=0 pairs=60 gun_cvars=23`。
- 临时创建敌方与友方 Bot，检查逐 Bot 的枪法／战术选择器分别读取正确档位；结束后移除测试角色。
- 调用与投票相同的应用函数，验证“总体 4 → 战术 10”保持枪法 4，两个值都写入当前房间配置；重新应用地图配置后仍保留；再选择总体 6 时恢复 6／6，过时的降档请求被拒绝。结果：`AI_QA_SPLIT_VOTE_RESULT failed=0`。此项不是多人投票画面的人工验收。
- 执行实际 SourcePawn 的纯策略函数，既有射击误差、反应、点射、投掷误差、推进等待的排序及友军映射检查通过。默认同步档位保留原有公式。

以上确认的是配置分离和控制器接线；没有重新测量全部混合档位的真人 TTK。更准确的投掷和更快的推进可能改变整体遭遇难度，射击参数相同不等于最终 TTK 相同。QA 指令只编译在测试插件中，发布插件不包含测试命令。

## 双语界面与打包

- 四个页面及可见选项、依赖状态、下拉框文字和生成的复盘摘要通过中英文检查；查看生成的布局图并修正截断文字。
- 中英文往返切换前后，预设 JSON 和生成规则完全一致；用户自定义名称不改写。总体变化会同步战术，战术单独上调保留总体，最高档只允许匹配的战术值。
- 语言入口始终用另一种语言标注：中文界面显示 `Language:`，英文界面显示 `语言：`；往返切换及标签不与下拉框重叠的检查通过。
- 发布默认预设与本次确认的保存文件逐字节一致：Contact、20 敌／2 友、总体 4／战术 7、5 次开局复活、沿用最高额度、重试加 1，友伤／虚拟局域网／日志开启；其余模块设置完整保留。
- 修复原生下拉框缓存旧语言显示的问题。语言偏好与玩法预设分开保存，已有摘要由原始日志只读重排，不因查看而覆盖导出文件。
- 真实桌面检查期间，屏幕操控被 Esc 中止，未继续注入键鼠。最终检查以自动控件测试和布局图为主，不能代替所有 DPI、字体和 Windows 语言环境的人工验收。
- 构建可用 `-OutputDirectory` 指定独立输出；打包相应使用 `-BuildDirectory`，避免覆盖正在查看的测试启动器。默认构建命令不变。

发布包只含项目程序、生产插件、预设模板、源码与说明；不包含审计服务器、个人预设、实战日志、RCON 信息、游戏／工坊资源或未获确认重分发许可的医疗插件。包内有逐文件 SHA-256 清单，ZIP 另附 `SHA256SUMS.txt`。

## 未覆盖范围

**友军 AI 仍未完成。** 本版没有重新验证所有地图的跟随、掩护、回滚和长期真人战斗，也没有完成第二台客户端的资源分发验收。游戏内 HUD／聊天未完整英文化。既有游戏验证见 [1.0.5 记录](VALIDATION_1.0.5.md)，不能把本版安装检查当成新的全地图游戏成绩。

## English

The actual published 1.0.5 ZIP was re-downloaded and audited. Its inherited PowerShell module-path failure and false zero exit status were reproduced. The corrected installer completed a real Valve App 237410 download/validation plus pinned official Metamod/SourceMod deployment. An isolated loopback Contact server loaded the project plugin and reported working navigation, pickup, stance and split-difficulty interfaces. Stock SourceMod Nextmap self-disables as unsupported. Medical support was deliberately absent and reported as `NOT READY TO PLAY`.

All 60 supported tier pairs passed profile/upgrade/config checks and a live-server comparison of 23 native shooting cvars, with no shooting-parameter change when tactics alone increased. Temporary bot selectors and the actual vote-application/persistence path passed. This is configuration/controller validation, not new TTK measurement or human multiplayer vote acceptance.

Four-tab localization, native control text, profile preservation, selector synchronization and generated review text passed automated checks; layout images were inspected. Desktop input was stopped after Escape interrupted Computer Use. No game display settings changed. QA commands and private test files are excluded from the production package. **Friendly AI, complete in-game localization, all-map human play and second-client delivery remain unfinished or unverified.**
