# 安装 / Installation

## 中文

### 第一次使用

1. 完整解压 Windows 发布 ZIP，保留 `InsurgencyLAN.exe` 旁的 `server-plugins/` 和 `presets/`。
2. 通过 Steam 安装 Insurgency 2014，订阅 [README](../README.md#创意工坊支持) 中的四项工坊依赖，等待下载完成。
3. 打开启动器，点击语言选择上方的 **安装 / 修复**，或直接进入同名标签页。
4. 确认服务端目录。默认是 `%LOCALAPPDATA%\InsurgencyLAN\server`；已有服务端可通过“选择目录…”复用。不要选择游戏客户端目录。
5. 点击“检查环境”，缺文件或版本不匹配时点击“一键安装 / 修复”。安装记录、进度与取消按钮都在此页。
6. 完成后回首页“刷新下载”，选择预设与 Checkpoint 地图，再开始本地游戏或开局域网房。

不需要运行 CMD、PowerShell 安装脚本或输入游戏控制台命令。安装只准备服务端，不会自动开始房间。

### 检查与修复

“检查环境”只读检查 Valve 服务端文件、地图、Metamod / SourceMod、SDKTools / SDKHooks / DHooks、配套插件与 gamedata，不启动游戏或服务端，也不代表所有地图已通过实战验证。

“一键安装 / 修复”直接运行官方 SteamCMD，匿名下载或验证专用服务器 App 237410，再安装官方 Metamod / SourceMod 和配套插件。首次需要下载数 GB 数据。外部归档按内置依赖清单校验 SHA-256；服务端文件由 SteamCMD 验证。下载缓存位于 `%LOCALAPPDATA%\InsurgencyLAN\downloads`。

“同时校验 Valve 服务端文件”默认开启。取消勾选后复用完整的既有 Valve 安装；基础文件或安装清单不完整时仍会下载／校验。运行时与插件仍会修复。

修复保留服务端配置与预设，替换文件备份到服务端的 `launcher-backups/`。运行中的服务端须先停止。取消会终止本次 SteamCMD 操作，保留已下载的服务端数据；之后可再次修复。已完成的文件替换不会撤销，取消后应重新检查环境。

### 目录与跨盘资源

安装页与开服使用同一个目录设置。“选择目录…”立即保存到启动器旁的 `server-path.txt`，无需重开。优先级为 `INSURGENCY_LAN_SERVER_ROOT` 环境变量 → `server-path.txt` → 已识别的旧安装 → LocalAppData 默认目录。环境变量已指定时，界面不允许另选目录。

服务端和游戏／工坊资源可以在不同磁盘。同盘优先使用硬链接；跨盘首次开局将所需 VPK 缓存到服务端的 `launcher-resource-cache/`，再建立房间使用的文件。本机测试的 35AB 约需额外 1.8 GB，实际空间随订阅内容变化。

后续复用未变化的缓存，Steam 更新后刷新变化文件。退出房间只清理临时挂载、保留缓存；不修改工坊原文件。请让 Steam 下载完成后再开局。

### 地图与局域网

地图订阅、下载、取消订阅交给游戏与 Steam 工坊管理。首页“刷新下载”读取已下载的合作地图；旧预设缺少的地图会在启动检查中提示。地图还需可用的服务端与导航资源，不保证所有工坊地图兼容阶段重试。

“局域网服务器设置”提供网卡、端口和复制地址／加入链接。真实局域网使用游戏 LAN 列表；Tailscale 等虚拟局域网需在首页启用兼容选项，再使用好友可访问的地址或链接。Tailscale 不自动传递 LAN 广播。

朋友不需要本启动器，但需要游戏与所需资源。生成适配内容的跨客户端分发尚未完成双端验证，不能保证进入房间就会完整自动下载。

### 独立开服与升级

选好两页配置后，到“仅开服 / 服务器状态”点击“仅启动服务器”。关闭窗口转到托盘继续监控；“停止服务器”或托盘“停止房间并退出”结束房间。可稍后启动客户端加入，退出该客户端不会结束独立房间。首页一键开局仍在游戏退出后自动关服。

升级前结束旧房间并关闭旧启动器，将整个 `presets/`（含 `gameplay/`）及自定义 `server-path.txt` 复制到新版。首页与第二页配置独立，内置 `Default` 不可覆盖，需“新建副本”后修改。安装页检查和修复已有目录即可，不必另建服务端。

语言选择即时生效，单独保存到 `%LOCALAPPDATA%\InsurgencyLAN\ui-language.txt`。切换语言、安装或修复不会修改游戏显示设置。

## English

### First run

1. Extract the complete Windows release ZIP, keeping `server-plugins/` and `presets/` beside `InsurgencyLAN.exe`.
2. Install Insurgency 2014 through Steam, subscribe to the four items in the [README](../README.md#steam-workshop-support), and finish downloading.
3. Open **Install / Repair**, either above the language selector or in the tabs.
4. Confirm the server folder. The default is `%LOCALAPPDATA%\InsurgencyLAN\server`. Use **Browse…** to reuse an existing dedicated server, not the game-client folder.
5. Choose **Check environment**, then **Install / Repair Server** if files are missing or outdated. Progress, output and cancellation remain in that tab.
6. Return home, refresh downloads, select a preset and Checkpoint map, then start a room.

No CMD/PowerShell setup script or game-console command is required. Installation prepares files without starting a room.

### Checks and repair

The read-only check covers Valve files/maps, Metamod/SourceMod, SDKTools/SDKHooks/DHooks, bundled plugins and gamedata. It does not start processes or establish full gameplay compatibility.

Repair runs official SteamCMD anonymously for App 237410, verifies pinned official runtime archives, and deploys bundled plugins. A new server requires several GB. Downloads are cached in `%LOCALAPPDATA%\InsurgencyLAN\downloads`.

**Also validate Valve server files** is enabled by default. Disable it to reuse a complete Valve installation; missing base files or an incomplete manifest still trigger validation. Runtime/plugin repair still runs. Settings are preserved, and replaced files are backed up under the server's `launcher-backups/`.

Stop the server before repairing. Cancellation stops the installer-owned SteamCMD process and retains downloaded server data. Completed file replacements are not rolled back; check and repair again as needed.

### Location, maps and networking

Installation and hosting share one location. **Browse…** saves it immediately to `server-path.txt`. Resolution order: `INSURGENCY_LAN_SERVER_ROOT`, local path file, recognized legacy installation, then LocalAppData. Browsing is disabled when the environment override is set.

The server and game/Workshop may be on different drives. Same-drive mounts prefer hard links; cross-drive mounts cache VPKs under `launcher-resource-cache/` and reuse unchanged files. The tested 35AB download needs roughly 1.8 GB of extra cache space. Steam updates invalidate changed files. Room cleanup removes temporary mounts but retains the cache and leaves Workshop originals unchanged.

Manage maps in the game or Steam Workshop, then refresh downloaded maps on the home tab. Missing preset maps are flagged before starting. Maps also need usable server/navigation data; all Workshop maps have not been tested for stage retries.

**LAN server settings** provides interfaces, the port and address/join-link copying. A physical LAN uses the game's LAN browser. Tailscale needs virtual-LAN compatibility plus a reachable address/link; it does not carry LAN broadcasts. Friends need the game and resources, but not this launcher. Full second-client adapter distribution remains unverified.

### Independent hosting and upgrades

Select both configurations and use **Host only / server → Start Server Only**. Closing the window retains monitoring in the tray; stop the room explicitly when finished. A client may join later and exit without stopping this independent room. Home-page one-click play still stops its room when the client exits.

Stop the old room and launcher before upgrading. Copy the entire `presets/` tree, including `gameplay/`, and any custom `server-path.txt`. Opening/gameplay profiles remain separate; `Default` is read-only and edited by creating a copy. Check and repair the existing server.

Language switches immediately and is stored separately in `%LOCALAPPDATA%\InsurgencyLAN\ui-language.txt`. Language, installation and repair do not change game display settings.
