# YIERBUBU Windows 输入法 — 设计说明

日期：2026-12-09  
状态：已确认（新开项目，与桌宠仓分离）

## 背景与目标

用户需要**可切换使用的系统输入法**，候选/组字为真实内容，并在旁展示类似系统输入法的横向候选框。  
现有桌宠仓库 `YIERBUBU-src` **保持独立**；输入法在同级目录 `YIERBUBU-ime` 新开项目。

## 成功标准（MVP）

1. Windows 设置中可添加并切换到「YIERBUBU 输入法」
2. 在记事本等应用中可用拼音打出汉字并上屏
3. 显示横向候选框（组字行 + 编号候选）
4. 能打出可安装包（MSI/独立 installer）

## 非目标（首版）

- macOS / Linux
- 与桌宠进程联动跟敲（二期）
- 云词库、搜狗词库一键导入
- 完整皮肤商城

## 架构

```
应用焦点窗口
    ↓ 按键
YIERBUBU TSF Text Service (tsf/)
    ↓ 组字请求
librime 封装 (engine/)
    ↓ 候选 / 上屏
候选窗 UI (ui/)
    ↓
安装与注册 (installer/)
```

| 模块 | 职责 |
|------|------|
| `engine/` | 封装 librime：schema、候选、选词、清空 |
| `tsf/` | Windows Text Services Framework：激活、按键、composition、commit |
| `ui/` | 候选横条窗口（置顶、跟光标或固定位置） |
| `installer/` | 注册 CLSID / 输入法配置、打包 |

## 技术选型

- **引擎**：Rime / librime + 基础拼音 schema（如 luna_pinyin 或简化定制）
- **壳**：C++/Rust 实现 TSF（优先与 librime 绑定成本低的方案；可用 C++ TSF + FFI 调 engine）
- **UI**：轻量 Win32/WinUI 候选窗；首版不强制 WebView
- **安装**：注册 Text Service + 复制 Rime 数据目录

## 里程碑

1. **M1**：空 TSF 可安装、可切换（尚不能打字）
2. **M2**：接入 Rime，记事本可上屏
3. **M3**：候选横条 UI + 数字键选词
4. **M4**：正式安装包与基础设置（开/关候选框位置等）

## 与桌宠的关系（二期）

输入法通过本地 IPC（命名管道 / UDP localhost）把 `preedit` / `commit` 推给已安装的桌宠；桌宠仓无需并入本仓库。

## 风险

- TSF 文档与兼容性成本高（各应用表现不一）
- librime 原生构建与 Windows 打包体积
- 需管理员权限注册输入法
