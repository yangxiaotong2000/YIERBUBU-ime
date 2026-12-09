# YIERBUBU 桌宠（输入法联动副本）

本目录是 **桌宠源码的快照副本**，供 YIERBUBU IME 安装与联动使用。

- **不要**把这里的改动当成主桌宠仓库；主工程仍在 [YIERBUBU](https://github.com/yangxiaotong2000/YIERBUBU)。
- 打包/安装时若缺少 `pet/bin/yierbubu.exe`，会运行 `scripts/fetch_pet.ps1`，从 YIERBUBU 的 GitHub Release（`*-setup.exe`）里解出 exe。
- 安装后联动桌宠在 `%LOCALAPPDATA%\YIERBUBU-ime\pet\`（不修改原桌宠）。
- 若需从本副本重新打包桌宠，在本目录按原桌宠 README 执行 `npm` / `tauri build`（与主仓互不影响）。
