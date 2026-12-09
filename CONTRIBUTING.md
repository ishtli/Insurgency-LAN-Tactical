# 参与贡献 / Contributing

## 中文

先说明问题、游戏版本、地图、难度及必要模组，再提供小范围修改。尽量保留复现步骤和可离线分析的最小日志片段；删除身份、网络地址、密码和无关个人信息。

修改后运行 `scripts/build.ps1 -SelfTest`。涉及服务端行为时，说明是否做过真实游戏测试，不要把数学测试、替身测试或 GUI 布局测试写成实战验证。修改第三方内容必须保留出处和允许再分发的许可。

不要提交生成的 EXE/SMX、个人预设、服务端文件、游戏 / 工坊素材、完整实战日志或私有缓存包。发布成品用 `scripts/package.ps1` 从指定构建产物生成。

## English

Describe the issue, game version, map, difficulty and required modules before proposing a focused change. Share minimal reproducible data, removing identities, addresses, secrets and unrelated private information.

Run `scripts/build.ps1 -SelfTest`. Clearly distinguish actual in-game verification from arithmetic, stand-in and layout tests. Retain provenance and redistribution permissions for upstream work.

Do not commit generated binaries, personal profiles, server files, game/Workshop assets, full gameplay logs or private cache packs. Build release assets through `scripts/package.ps1`.
