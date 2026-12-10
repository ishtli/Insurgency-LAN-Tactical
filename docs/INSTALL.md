# 安装 / Installation

## 中文

### 从旧版升级

结束旧房间后再打开新版。将旧版本的 `presets/` 复制到新版本可保留公开的玩法设置；本版会统一开启必需依赖并重置隐藏 AI 参数。医疗包不再单独关闭。若使用自定义服务端目录，确认新版旁的 `server-path.txt` 仍指向正确位置。不要公开这些个人文件。

### 新机器

下载并完整解压 Windows 发布 ZIP，双击 `SetupServer.cmd`。这个命令窗口只负责首次准备，确认后下载官方 SteamCMD、专用服务器 App 237410、Metamod 和 SourceMod，并复制本项目的生产插件及 gamedata。它不启动游戏，不配置公网访问，也不替你订阅工坊。

默认服务端目录：`%LOCALAPPDATA%\InsurgencyLAN\server`。安装器把实际目录写入启动器同目录的 `server-path.txt`。不要分享这个本机配置文件。

安装器跳过已经存在的 SourceMod / Metamod 运行时；替换本项目插件和 gamedata 前会保存备份。若该目录的服务器正在运行，会中止安装。缺件、下载校验失败或 SteamCMD 未完成时不会报告安装成功。

另须安装 [兼容的 Lua Health Kit](DEPENDENCIES.md) 到服务端插件目录。本版将医疗包设为必需项，但首次安装器和公开 ZIP 不包含该外部插件。完成运行时安装后，还应在启动器确认四项工坊及医疗依赖齐备。

### 已有服务端 / 自定义目录

已有 `srcds.exe`、Insurgency 数据、Metamod 和 SourceMod 时，只需在启动器旁创建 `server-path.txt`，填写服务端根目录的一行路径，再重开启动器。

支持绝对路径，也支持相对于启动器目录的路径，例如 `server`。高级用法可设置环境变量 `INSURGENCY_LAN_SERVER_ROOT`；它优先于路径文件。没有显式设置时，兼容既有 `D:\InsurgencyLAN-ManagedServer` 安装，否则回到 LocalAppData 默认目录。

复制 `server-plugins/gamedata/insurgency.games.txt` 到服务端 `insurgency/addons/sourcemod/gamedata/`；首次安装时还要把发布包的两个 `.smx` 放到 `insurgency/addons/sourcemod/plugins/`。初始化脚本会做这些步骤。后续启动器会在房间未运行时备份并同步核心插件。

也可从终端执行以下可选命令：

```powershell
# 已下载服务端，只安装缺少的运行时与项目插件：
.\scripts\setup-server.ps1 -ServerRoot 'E:\Games\InsurgencyServer' -SkipServerDownload
# 只读检查，不下载、不复制、不写路径文件：
.\scripts\setup-server.ps1 -ServerRoot 'E:\Games\InsurgencyServer' -ValidateOnly
```

`SetupServer.cmd` 中的 PowerShell 执行策略参数仅用于这个脚本进程，不持久修改系统策略。脚本下载源和哈希均可在 `dependencies.json` 审阅；不要求关闭防病毒。若官方归档发生变化导致哈希不符，请检查官方来源并等待维护者更新固定版本，不要直接绕过哈希检查。

### 工坊、地图与联机

工坊由游戏 Steam 账号订阅，启动器只读下载目录。先等 Steam 下载完再刷新。服务端需要地图和导航资源，单有客户端能显示地图名称不代表服务端已准备好。

物理 LAN 使用游戏 LAN 列表。Tailscale 用户应选虚拟局域网兼容模式，分享朋友能访问的网卡地址与端口 `27016`；RCON 仅由本机启动器使用。游戏客户端使用独立端口，避免与专用服务器冲突。

跨客户端适配层 / 资源传递还没有完整双端回归。本项目既不分发游戏，也不替代游戏所有权或 Steam 订阅。

## English

When upgrading, close the old room first. Copy your previous `presets/` folder to retain exposed gameplay settings. This version normalizes required dependencies and hidden AI parameters; medical support stays enabled. Verify any custom `server-path.txt` locally; do not publish it.

Extract the complete Windows release. `SetupServer.cmd` prompts before downloading official server/runtime files, verifies pinned archive hashes and installs the project plugins. Default server folder: `%LOCALAPPDATA%\InsurgencyLAN\server`. It starts no game or server process and does not modify antivirus/firewall settings.

For an existing server, put its root directory in a one-line `server-path.txt` next to the launcher. Relative paths are resolved against the launcher folder. `INSURGENCY_LAN_SERVER_ROOT` overrides that file; a recognized legacy D-drive installation is used only when no explicit setting exists. Restart the launcher after changing its location.

The setup script preserves existing runtimes, backs up replaced project plugins/gamedata and refuses to update a running server. Advanced options: `-SkipServerDownload` for an installed Valve server; `-ValidateOnly` for a read-only prerequisite check.

Install the compatible external Lua Health Kit separately as described in [DEPENDENCIES.md](DEPENDENCIES.md). It is mandatory but not fetched or bundled. Check Workshop and medical readiness in the launcher after runtime setup.

The CMD wrapper's execution-policy argument is process-local. Review its source and the official URLs/hashes in `dependencies.json`. Do not bypass a failed hash check or disable antivirus to install it.

Subscribe to the Workshop dependencies through Steam, wait for download completion, then refresh the launcher. Selected maps must also have server/navigation resources. Native LAN discovery and direct Tailscale IP/link joining are separate mechanisms. Full second-client adapter/resource delivery remains unverified.
