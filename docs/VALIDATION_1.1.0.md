# 1.1.0 验证记录 / Validation

2026-12-12，Windows 隔离服务端。测试没有启动真人游戏客户端或修改用户的显示设置。

## 守点判定与两套计时

Ministry 的实际占领点 C，使用原生反攻入口，将本轮要求时长设为 30 秒；插件首次读取为 29.984 秒，相差一个 64 tick 服务器帧。真人分支由受限的测试替身模拟，友军与敌人为原生 Bot；位置通过地图实际占领刷体检查。

| 占领区域内的存活单位 | 成功计时 | 敌方独占计时 | 实测 |
| --- | --- | --- | --- |
| 无人 | 暂停 | 暂停 | 通过 |
| 只有敌军 | 暂停 | 累计 | 通过 |
| 只有友军 Bot | 累计 | 暂停 | 通过 |
| 友军 Bot 与敌军 | 暂停 | 暂停 | 通过 |
| 只有真人替身 | 累计 | 暂停 | 通过 |
| 友军阵亡，尸体仍在区域内 | 暂停 | 无敌军时暂停 | 通过 |

最后由友军单独守点，真人替身在区域外，敌人清空；守满原生要求时长后由引擎推进到 D，插件与原生活跃目标均为 D，`counter=0`。敌人全灭没有跳过剩余守点时间。期间未改变真人额度耗尽后的重试判定。

敌方独占失败阈值保持 180 秒。本轮验证累计与暂停条件，未重复等待完整 180 秒失败流程；此前覆盖范围见 [1.0.9 验证记录](VALIDATION_1.0.9.md)。

## 状态栏与原生长度限制

核查本机原版 `client.dll`：`HintText` 注册回调位于 `0x10144700`，向字符串读取函数传入长度 255，因此状态文本按最多 254 个 UTF-8 字节保护。文件 SHA-256：`10358B7B98D66ED42C37DDFC7C2BDD96894FAFFCF9DF0F634F733445E0FA0A80`。

完整状态格式由实际 SourcePawn 函数生成并在服务端检查。普通空点示例为 234 字节；极大复活额度、百万次重试的测试覆盖自动紧凑排版，最长记录为 252 字节。两条计时和最后的失败重试行均完整保留。进攻阶段不显示守点时钟。紧凑排版省略 HP 字符条，保留数值；计时仍分别标明计时或暂停。

核对了无人、争夺、友军守点和敌军独占时的状态文字。没有把文本检查写成真人客户端截图验证；不同分辨率下的最终视觉布局仍需玩家观察。

## 构建与复盘

Windows 编译、启动器自检、个人复活额度检查、AI 数值契约和生产 SMX 检查通过。新增日志字段区分真人、友军和任一我方防守者；离线复盘能发现友军在点时敌方计时继续减少的可疑区间，正常暂停不会误报；旧日志使用原真人字段。

生产插件不包含 QA 命令和退役医疗接口。发布包只包含启动器、配套插件、源码、文档和许可证，不包含游戏资源或测试日志。

友军复杂路线跟随与掩护仍未完成；本轮不代表全部地图、双端联机或真人界面表现均已验证。

## English

An isolated native Ministry C counterattack verified empty, enemy-only, friendly-only, contested, simulated-human-only and dead-friendly occupancy. A living friendly Bot completed the remaining native defense duration with no human in the point, advancing the engine to D. Enemy annihilation did not bypass the clock.

Native `HintText` has a 255-byte string-read limit including termination. Runtime-generated full status text stayed within 254 UTF-8 bytes, including very large life/retry counters; compact formatting preserved both clocks and the final retry row. This is a text/engine test, not a client screenshot or an all-maps claim. Build, replay compatibility and production-binary checks passed. Friendly following/cover remains unfinished.
