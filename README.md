# YIERBUBU IME

一二和布布的 **Windows 拼音输入法**。  
与桌宠仓库 [YIERBUBU](https://github.com/yangxiaotong2000/YIERBUBU) 同级独立；可联动桌宠，但安装/更新**不会修改**原桌宠。

## 安装

1. 打开 [Releases](https://github.com/yangxiaotong2000/YIERBUBU-ime/releases)，下载最新的 `YIERBUBU-ime-Setup-*.exe`
2. 双击安装（装到 `%LOCALAPPDATA%\YIERBUBU-ime\`，含联动桌宠副本）
3. 关掉正在用的旧窗口 → Win+Space 选 **YIERBUBU** → 输入 `nihao` + 空格

安装包由 GitHub Actions 在 **push `v*` tag** 时自动打包上传，仓库里不提交 exe。

## 功能

- TSF + **librime** + 雾凇词库（schema `yierbubu`）
- 横向候选条（贴光标，类似微软拼音）
- Shift 中英；Shift+字母 / Caps 临时英文大小写
- 按键手感对齐微软拼音：Space 上屏候选，Enter 上屏原文，↑↓ 换候选，←→ 移光标，-/= 翻页
- 中文标点；小键盘数字/运算符
- 用户词库记频（`%APPDATA%\YIERBUBU-ime`）

## 发版 / 打包

### 发 Release（推荐）

```bash
git tag v0.1.1
git push origin v0.1.1
```

会触发 Actions：编译 IME → 打 Setup EXE → 发布到该 tag 的 Release。  
联动用的桌宠 exe 在打包时从 [YIERBUBU Releases](https://github.com/yangxiaotong2000/YIERBUBU/releases) 拉取，不进本仓库。

### 本机打包（开发用）

需要：VS 2022 C++、CMake、7-Zip、Inno Setup 6（`winget install JRSoftware.InnoSetup`）

```powershell
cd YIERBUBU-ime
powershell -ExecutionPolicy Bypass -File .\scripts\pack_installer.ps1
# 可选：-Version 0.1.1
```

产物在 `installer\output\`（已 gitignore）。

### 本机直接注册（不打安装包）

```powershell
powershell -ExecutionPolicy Bypass -File .\scripts\install.ps1
```

自检：`.\scripts\doctor.ps1` · 卸载：`.\scripts\unregister.ps1` · 仅联动桌宠：`.\scripts\install_pet.ps1`

## 目录

| 路径 | 说明 |
|------|------|
| `engine/` | RimeEngine / PetBridge |
| `tsf/` | Text Service DLL |
| `ui/` | 候选窗 |
| `rime_data/` | schema + 雾凇词库 |
| `pet/` | 桌宠源码快照（见 `pet/COMPANION.md`） |
| `installer/` | Inno Setup 脚本 |
| `scripts/` | build / pack / register / fetch_pet / doctor |
| `tools/` | register_host / rime_smoke |

## 与桌宠

| 位置 | 角色 |
|------|------|
| [YIERBUBU](https://github.com/yangxiaotong2000/YIERBUBU) | 原桌宠主仓库，IME **不会改它** |
| 本仓库 `pet\` | 联动用源码快照；exe 打包时从桌宠 Release 获取 |
| `%LOCALAPPDATA%\YIERBUBU-ime\pet` | 安装后的联动运行目录 |

词库来自 [雾凇拼音](https://github.com/iDvel/rime-ice)（GPL-3.0）。
