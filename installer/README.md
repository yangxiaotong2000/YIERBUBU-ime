# YIERBUBU IME 安装包

## 一键安装（推荐）

双击运行打包产物：

`installer\output\YIERBUBU-ime-Setup-0.1.0.exe`

会安装到 `%LOCALAPPDATA%\YIERBUBU-ime\`：

- 注册输入法（HKCU，一般无需管理员）
- 联动桌宠副本到 `{app}\pet\`（**不修改**原 `YIERBUBU` / `YIERBUBU-src`）

装完后：关掉旧窗口 → Win+Space → **YIERBUBU** → 输入 `nihao`。

卸载：开始菜单 → YIERBUBU-ime → 卸载，或「应用和功能」。

## 重新打包

前置：已 `scripts\build.ps1`，且安装了 [Inno Setup 6](https://jrsoftware.org/isinfo.php)（`winget install JRSoftware.InnoSetup`）。

```powershell
cd D:\YIERBUBU-ime
powershell -ExecutionPolicy Bypass -File .\scripts\pack_installer.ps1
```

## 开发用脚本安装（不打包）

```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\install.ps1
```
