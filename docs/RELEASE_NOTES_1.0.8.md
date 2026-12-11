# 1.0.8 / v1.0.8

## 中文

### 创意工坊支持

通过 Steam 订阅 [35AB](https://steamcommunity.com/sharedfiles/filedetails/?id=859127166)、[Realistic bots](https://steamcommunity.com/sharedfiles/filedetails/?id=3754471128)、[BR.1](https://steamcommunity.com/sharedfiles/filedetails/?id=1494536195) 和 [TCE](https://steamcommunity.com/sharedfiles/filedetails/?id=2752265980)。地图订阅和下载交给游戏与 Steam 管理；启动器首页刷新本机已下载的合作地图，移除固定的工坊地图推荐清单。

### 安装、修复与跨盘开服

- 新增“安装 / 修复”标签页，右上角同名按钮放在语言选择上方，点击进入该页。
- 页面内完成环境检查、一键安装／修复、进度查看和取消，不再需要单独运行安装 CMD 或 PowerShell 脚本。
- 安装页与开服共用服务端目录；可选择已有安装。官方归档校验 SHA-256，复用已下载数据，保留配置并备份替换文件。
- 修复服务端位于 C 盘、工坊资源位于 D 盘等跨盘组合无法挂载 VPK 的错误。首次缓存资源，后续复用；Steam 更新后刷新变化文件。原订阅文件保持只读。
- “地图与房间分享”改为“局域网服务器设置”，集中显示网卡地址、端口、LAN / Tailscale 加入说明及复制按钮。
- 清理界面中的开发历史说明，保留直接对应操作的帮助文字。

升级时结束旧房间与启动器，复制完整 `presets/` 和自定义 `server-path.txt` 到新版。进入安装页检查、修复已有目录即可。两页预设、AI 分档、复活规则和游戏显示设置沿用原配置。

**友军 AI 尚未完成。** 本版不宣称改善其跟随或掩护；跨电脑自动资源分发仍未完成双端验证。参见 [安装说明](INSTALL.md) 与 [验证记录](VALIDATION_1.0.8.md)。

## English

### Steam Workshop support

Subscribe through Steam to [35AB](https://steamcommunity.com/sharedfiles/filedetails/?id=859127166), [Realistic bots](https://steamcommunity.com/sharedfiles/filedetails/?id=3754471128), [BR.1](https://steamcommunity.com/sharedfiles/filedetails/?id=1494536195), and [TCE](https://steamcommunity.com/sharedfiles/filedetails/?id=2752265980). Manage maps in the game or Steam, then refresh downloaded cooperative maps on the home tab. The fixed Workshop map recommendation list is removed.

### Installation, repair and cross-drive hosting

- Add an **Install / Repair** tab and a prominent entry button above the language selector.
- Check, install, repair, follow progress and cancel inside the launcher; no separate setup script is required.
- Installation and hosting share the selected server directory. Verify official archive hashes, reuse downloads, preserve settings and back up replaced files.
- Fix VPK mount failures when the server and Workshop are on different drives. Cache resources once, reuse unchanged files and refresh after Steam updates, leaving subscribed originals untouched.
- Replace the map/sharing page with **LAN server settings**, including interfaces, port, LAN/Tailscale instructions and copy controls.
- Replace development-history UI text with current operating instructions.

Stop the old room and launcher before upgrading; copy the complete `presets/` folder and custom `server-path.txt`. Check and repair the existing server. Gameplay profiles, AI tiers, respawn rules and game display settings remain unchanged.

**Friendly AI remains unfinished.** This release makes no new follow/cover claim. Complete cross-client resource distribution is still unverified. See [installation](INSTALL.md) and [validation](VALIDATION_1.0.8.md).
