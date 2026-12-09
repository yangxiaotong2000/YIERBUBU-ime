# YIERBUBU IME

Windows 拼音输入法，与桌宠仓库 [YIERBUBU](https://github.com/yangxiaotong2000/YIERBUBU) **同级独立仓库**；可联动桌宠，但安装/更新**不会修改**原桌宠。

## 功能

- TSF + **librime** + 雾凇词库（schema `yierbubu`）
- 横向候选条（贴光标，类似微软拼音）
- Shift 中英；Shift+字母 / Caps 临时英文大小写
- 中文标点；小键盘数字/运算符
- 用户词库记频（`%APPDATA%\YIERBUBU-ime`）

## 直接安装

从 [Releases](https://github.com/yangxiaotong2000/YIERBUBU-ime/releases) 下载 `YIERBUBU-ime-Setup-*.exe`（由 GitHub Actions 打包，仓库内不提交 exe）。

双击即可安装输入法 + 联动桌宠副本到 `%LOCALAPPDATA%\YIERBUBU-ime\`。

装完后：关掉旧窗口 → Win+Space → **YIERBUBU** → 输入 `nihao` + 空格。

## 自己打包 EXE

### GitHub Actions（推荐，和桌宠一样）

与 [YIERBUBU](https://github.com/yangxiaotong2000/YIERBUBU) 相同：在云端打 Windows 安装包。

- **打 tag 发 Release：**

```bash
git tag v0.1.1
git push origin v0.1.1
```

Actions 会编译并上传 `YIERBUBU-ime-Setup-*.exe` 到该 tag 的 Release。

- **手动跑一次：** 仓库 → Actions → **Release Installer** → Run workflow

### 本机打包

1. 安装 VS 2022 C++、CMake、7-Zip、Inno Setup 6（`winget install JRSoftware.InnoSetup`）
2. 执行：

```powershell
cd YIERBUBU-ime
powershell -ExecutionPolicy Bypass -File .\scripts\pack_installer.ps1
# 可选指定版本：
# powershell -ExecutionPolicy Bypass -File .\scripts\pack_installer.ps1 -Version 0.1.1
```

产物：`installer\output\YIERBUBU-ime-Setup-*.exe`

## 开发机脚本安装（不打包）

```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\install.ps1
```

自检：`.\scripts\doctor.ps1`  
卸载：`.\scripts\unregister.ps1`  
仅重装联动桌宠：`.\scripts\install_pet.ps1`

## 目录

| 路径 | 说明 |
|------|------|
| `engine/` | RimeEngine / PetBridge |
| `tsf/` | Text Service DLL |
| `ui/` | 候选窗 |
| `rime_data/` | schema + 雾凇 cn_dicts |
| `pet/` | 桌宠源码快照（exe 打包时从 YIERBUBU Release 拉取，见 `pet/COMPANION.md`） |
| `installer/` | Inno Setup 脚本；产物在 `installer\output\` |
| `scripts/` | install / build / register / pack_installer / doctor |
| `tools/` | register_host / rime_smoke |

## 与桌宠

| 位置 | 角色 |
|------|------|
| [YIERBUBU](https://github.com/yangxiaotong2000/YIERBUBU) | **原桌宠**主仓库，IME 不会改它 |
| 本仓库 `pet\` | 联动用副本（源码 + 预置 exe） |
| `%LOCALAPPDATA%\YIERBUBU-ime\pet` | 安装后的联动运行目录 |

词库来自 [雾凇拼音](https://github.com/iDvel/rime-ice)（GPL-3.0）。
