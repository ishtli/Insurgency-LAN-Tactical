# 1.0.8 验证记录 / Validation

## 中文

本版验证集中于启动器安装流程、目录一致性与跨盘挂载，没有重新进行整局 AI 平衡测试。

### 自动检查

- Windows .NET 启动器和 SourcePawn 生产插件编译通过。
- 安装测试使用隔离文件及模拟 Steam 下载：空目录、完整安装、缺失 DHooks、过期插件、官方归档缓存复用、配置保留、替换备份、取消与路径越界检查。
- 模拟 Steam 在校验中修改配置后取消，确认原配置恢复；预先取消不会创建安装目录。
- 资源测试覆盖硬链接不可用时的缓存／复制、重复开局复用、工坊文件更新、取消与已有目标保护。
- 地图选择仅收录已下载合作地图，保留自定义合作图，不混入固定工坊推荐或 PVP 图。
- 检查六个页面的英文文案、切换语言后的预设不变，以及顶部安装按钮位置与跳转；实际渲染并检查中文安装页、局域网页和英文页面。
- 原有预设、两页配置隔离、日志、独立开服、个人复活、枪法／战术分档与显示设置保护检查通过。

### 本机真实运行

- 原生安装器调用官方 SteamCMD，对已有 C 盘服务端 App 237410 完成真实文件校验；安装／修复 Metamod、SourceMod 与配套插件后，环境检查通过。
- 运行日志发现官方 Nextmap 插件明确不支持 Insurgency；安装器将该插件保留在 `disabled/`，沿用游戏原生地图轮换。隔离测试覆盖安装与重复修复。
- 使用 C 盘服务端、D 盘游戏与 Steam 工坊 35AB 资源，在独立测试端口启动 District Checkpoint。没有启动游戏客户端。
- 首次跨盘启动约 28 秒就绪，产生约 1.78 GB 的资源缓存；服务端报告 `version=1.0.8`，导航、拾取、姿态与独立难度能力均为启用，加载 `codex_ai` 剧本。
- 无客户端的独立房间持续超过三分钟。主动停止后，房间临时目录完成清理。
- 第二次启动约 20 秒就绪，缓存文件数量、大小与时间戳保持不变；停止后再次正常清理。

时间仅是这台机器上的一次观测，不是首次下载或其他机器的速度保证。公开记录不包含个人路径、地址、身份标识或 RCON 凭据。

### 尚未覆盖

未重新执行空白新电脑数 GB 全量下载、每张工坊地图、真人游戏客户端完整一局或双电脑资源分发。文件检查通过不代表上述情况均已验证。友军 AI 的既有跟随／掩护限制仍然存在。

## English

Validation focuses on installation, shared paths and cross-drive resource mounts, not a new full-match AI balance pass.

Windows launcher and production SourcePawn compilation passed. Isolated tests cover native installation and repair, missing extensions/stale plugins, verified cached archives, settings preservation, backups, cancellation during Steam writes, unsafe archive paths, resource fallback/cache reuse/update and existing-file protection. Six-tab localization, installation navigation, downloaded-map filtering and existing profile/life/AI/logging/hosting/display contracts also pass.

The native installer actually validated App 237410 through official SteamCMD on an existing C-drive server and repaired its runtimes/plugins. That server hosted District Checkpoint using D-drive Workshop resources on isolated test ports, without a game client. First readiness took about 28 seconds and created roughly 1.78 GB of cache. Runtime reported version 1.0.8 with navigation, pickup, posture and split-difficulty capabilities enabled and the `codex_ai` theater loaded. The standalone room remained active beyond three minutes, then cleaned up normally. A second launch became ready in about 20 seconds; cache names, sizes and timestamps were unchanged, followed by successful shutdown cleanup.

These timings are single-machine observations. A blank-computer full download, every Workshop map, a complete human match and two-client distribution were not rerun. Friendly AI remains unfinished.
