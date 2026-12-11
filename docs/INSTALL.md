# 安装 / Installation

## 中文

### 从旧版升级

结束旧房间后再打开新版。将旧版本的 `presets/` 复制到新版本可保留公开的玩法设置；本版会统一开启必需依赖并重置隐藏 AI 参数。1.0.7 重发版已移除医疗模块，旧预设会自动迁移。若使用自定义服务端目录，确认新版旁的 `server-path.txt` 仍指向正确位置。不要公开这些个人文件。

1.0.7 起，首页文件只保存开局设置，第二页文件位于 `presets/gameplay/`。升级时复制整个目录树。旧整套文件可在首页提取开局设置，也可在第二页导入玩法设置。内置 `Default` 是只读基线；点“新建副本”后修改并保存。默认伤害为敌方子弹 100%、手雷 50%（可填 0–100），投掷比例为闪光弹 : 手雷 3:4。

### 只开服、不启动游戏

准备依赖并选择两页配置后，打开“仅开服 / 服务器状态”，点击“仅启动服务器”。等待状态变为运行中即可分享房间地址；无需先启动游戏。状态页显示地图、人数、进程、FPS、内存和运行时间，约每五秒更新。

关闭窗口会将启动器留在托盘继续监控。结束房间用“停止服务器”，或托盘中的“停止房间并退出”。需要本机加入时可点“启动游戏并加入”，退出该客户端不会结束独立房间。首页“开始本地游戏 / 开局域网房”仍在游戏退出后自动关服。开服期间设置锁定，需要停止后再调整。

### 新机器

下载并完整解压 Windows 发布 ZIP，双击 `SetupServer.cmd`。这个命令窗口只负责首次准备，确认后下载官方 SteamCMD、专用服务器 App 237410、Metamod 和 SourceMod，并复制本项目的生产插件及 gamedata。它不启动游戏，不配置公网访问，也不替你订阅工坊。

默认服务端目录：`%LOCALAPPDATA%\InsurgencyLAN\server`。安装器依次采用显式 `-ServerRoot`、`INSURGENCY_LAN_SERVER_ROOT` 环境变量、同目录已有的 `server-path.txt`，最后才使用默认目录；路径文件中的相对路径按启动器目录解析。成功后将实际目录写回 `server-path.txt`。不要分享这个本机配置文件。

安装器保留完整的既有 SourceMod / Metamod 运行时；检查实际 DLL、SDKTools、SDKHooks、DHooks 和已安装地图，不能只靠目录存在判定成功。检测到残缺运行时会报告缺失文件，避免覆盖原有配置。替换本项目插件和 gamedata 前保存备份；该目录的服务器运行时中止安装。

1.0.6 会先更新 Steam 应用元数据，再下载／校验专用服务器。失败最多重试三次，保留已有下载进度，并显示 SteamCMD 日志位置；失败时不改启动器的服务器路径。CMD 使用系统 Windows PowerShell，清除从 PowerShell 7 继承的不兼容模块搜索路径。结束时窗口保留，错误退出码不会被暂停命令覆盖。

1.0.7 重发版不再要求医疗插件。若旧安装器已经报告 `App '237410' fully installed`，随后只提示缺少 Lua Health Kit，服务端下载已成功；换用本次发布包即可复用已安装目录，不需要重新下载 Valve 文件。使用新版只读检查确认运行时，再在启动器刷新四项工坊及自爆兵状态。医护职业、医疗包及除颤器已从开局装备列表移除；已有的 `healthkit.smx` 文件不删除，本启动器房间会将它卸载。

### 已有服务端 / 自定义目录

已有 `srcds.exe`、Insurgency 数据、Metamod 和 SourceMod 时，只需在启动器旁创建 `server-path.txt`，填写服务端根目录的一行路径，再重开启动器。

支持绝对路径，也支持相对于启动器目录的路径，例如 `server`。高级用法可设置环境变量 `INSURGENCY_LAN_SERVER_ROOT`；它优先于路径文件。没有显式设置时，兼容既有 `D:\InsurgencyLAN-ManagedServer` 安装，否则回到 LocalAppData 默认目录。

复制 `server-plugins/gamedata/insurgency.games.txt` 到服务端 `insurgency/addons/sourcemod/gamedata/`；首次安装时还要把发布包的两个 `.smx` 放到 `insurgency/addons/sourcemod/plugins/`。初始化脚本会做这些步骤。后续启动器会在房间未运行时备份并同步核心插件。

也可从终端执行以下可选命令：

```powershell
# CMD 也支持将参数传给安装器：
.\SetupServer.cmd -ServerRoot 'E:\Games\InsurgencyServer'
# 已下载服务端，只安装缺少的运行时与项目插件：
.\scripts\setup-server.ps1 -ServerRoot 'E:\Games\InsurgencyServer' -SkipServerDownload
# 只读检查，不下载、不复制、不写路径文件：
.\scripts\setup-server.ps1 -ServerRoot 'E:\Games\InsurgencyServer' -ValidateOnly
```

`SetupServer.cmd` 中的 PowerShell 执行策略参数仅用于这个脚本进程，不持久修改系统策略。脚本下载源和哈希均可在 `dependencies.json` 审阅；不要求关闭防病毒。若官方归档发生变化导致哈希不符，请检查官方来源并等待维护者更新固定版本，不要直接绕过哈希检查。

### 启动器语言与难度

右上角选择简体中文或 English，立即切换，语言偏好单独保存在 `%LOCALAPPDATA%\InsurgencyLAN\ui-language.txt`。也可用 `InsurgencyLAN.exe --language en` 或 `--language zh-CN` 临时指定本次语言。没有已保存选择时按 Windows 界面语言选择。

总体难度负责枪法和开火反应；选择总体时右侧战术值自动同步，随后可以单独调高战术。`TacticalDifficulty: null` 表示跟随总体；具体数字表示更高战术档位。旧预设自动迁移，不改变原档位。1.0.7 的分离预设使用各自的 `Kind` 和 schema 1；内部完整配置迁移至 schema 17。切换界面语言不会修改这些值，也不改游戏分辨率。

### 工坊、地图与联机

工坊由游戏 Steam 账号订阅，启动器只读下载目录。先等 Steam 下载完再刷新。服务端需要地图和导航资源，单有客户端能显示地图名称不代表服务端已准备好。

物理 LAN 使用游戏 LAN 列表。Tailscale 用户应选虚拟局域网兼容模式，分享朋友能访问的网卡地址与端口 `27016`；RCON 仅由本机启动器使用。游戏客户端使用独立端口，避免与专用服务器冲突。

跨客户端适配层 / 资源传递还没有完整双端回归。本项目既不分发游戏，也不替代游戏所有权或 Steam 订阅。

## English

When upgrading, close the old room first. Copy your previous `presets/` folder to retain exposed gameplay settings. This version normalizes required dependencies and hidden AI parameters; the 1.0.7 reissue removes the medical module and migrates old profiles. Verify any custom `server-path.txt` locally; do not publish it.

From 1.0.7, home presets contain opening settings only. Gameplay configurations live in `presets/gameplay/`; copy the whole tree when upgrading. Import legacy files on the appropriate page to extract that scope. `Default` is immutable; use **New Copy** before editing. Default enemy bullet/frag damage is 100/50 percent (integer inputs 0–100), with flash:frag weight 3:4.

For hosting without playing, choose **Server only / Status → Start Server Only** after preparing dependencies and selecting both configurations. Closing the window keeps monitoring in the system tray; use **Stop Server** or the tray stop-and-exit action to end the room. Launching a client later is optional, and exiting that client leaves the independent room running. Home-page one-click play still stops its server on client exit. Settings are locked while hosting.

Extract the complete Windows release. `SetupServer.cmd` prompts before downloading official server/runtime files, verifies pinned archive hashes and installs the project plugins. Default server folder: `%LOCALAPPDATA%\InsurgencyLAN\server`. It starts no game or server process and does not modify antivirus/firewall settings.

For an existing server, put its root directory in a one-line `server-path.txt` next to the launcher. Relative paths are resolved against the launcher folder. `INSURGENCY_LAN_SERVER_ROOT` overrides that file; a recognized legacy D-drive installation is used only when no explicit setting exists. Restart the launcher after changing its location.

The setup script uses an explicit `-ServerRoot`, then the environment override, then an existing `server-path.txt`, otherwise LocalAppData. It preserves complete runtimes, checks real DLLs/extensions/maps, backs up replaced project plugins/gamedata and refuses to update a running server. Partial runtimes fail with the missing file identified. Advanced options: `-SkipServerDownload` for an installed Valve server; `-ValidateOnly` for a read-only file prerequisite check, not a gameplay test. Arguments can also be passed through `SetupServer.cmd`.

In 1.0.6, Steam application metadata is refreshed before validation; up to three attempts retain downloaded data and report the log path. The CMD wrapper isolates system Windows PowerShell from inherited PowerShell 7 module paths, keeps the result visible and preserves failure exit codes.

The 1.0.7 reissue no longer requires a medical plugin. If the earlier installer reported `App '237410' fully installed` followed only by a missing Lua Health Kit warning, keep that server installation; no Valve redownload is needed. Use the updated package and read-only prerequisite check, then refresh Workshop and bomber status. Medic roles, kits and defibrillators are removed from loadouts. An existing `healthkit.smx` is unloaded in launcher rooms, not deleted.

The CMD wrapper's execution-policy argument is process-local. Review its source and the official URLs/hashes in `dependencies.json`. Do not bypass a failed hash check or disable antivirus to install it.

Subscribe to the Workshop dependencies through Steam, wait for download completion, then refresh the launcher. Selected maps must also have server/navigation resources. Native LAN discovery and direct Tailscale IP/link joining are separate mechanisms. Full second-client adapter/resource delivery remains unverified.

Switch Chinese/English at the launcher's top right, or use `InsurgencyLAN.exe --language en` / `--language zh-CN` for a one-run override. The UI preference is stored separately in `%LOCALAPPDATA%\InsurgencyLAN\ui-language.txt`. Changing overall difficulty synchronizes tactics; the adjacent selector can then raise tactics independently. `TacticalDifficulty: null` means coupled behavior, with a higher explicit tier allowed. Scoped presets have their own `Kind` and schema 1; the internal full profile migrates to schema 17. Language switching does not change profiles or game display settings.
