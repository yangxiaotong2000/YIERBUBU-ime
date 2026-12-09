# YIERBUBU Windows IME Implementation Plan

> **For agentic workers:** Implement task-by-task. Steps use checkbox syntax.

**Goal:** Windows 可安装/可切换的拼音输入法，带横向候选框，能在记事本上屏。

**Architecture:** C++17 TSF Text Service DLL + 内置简易拼音引擎（接口预留替换 librime）+ Win32 候选窗 + 注册/安装脚本。

**Tech Stack:** C++17, CMake, Windows SDK (TSF), Win32 UI

## Global Constraints

- 仅 Windows 10/11 x64（另编 Win32 DLL 以支持 32 位进程可二期）
- 与 `YIERBUBU-src` 桌宠仓分离
- 未经用户明确要求不 commit/push

---

### Task 1: 工程与 GUID / 注册骨架

**Files:**
- Create: `CMakeLists.txt`
- Create: `tsf/Guid.h`, `tsf/dllmain.cpp`, `tsf/ClassFactory.cpp`, `tsf/Register.cpp`
- Create: `scripts/register.ps1`, `scripts/unregister.ps1`

- [ ] CMake 生成 `yierbubu_ime.dll`
- [ ] 实现 `DllGetClassObject` / `DllRegisterServer` / `DllUnregisterServer`
- [ ] PowerShell 调用 `regsvr32` 注册中文语言配置

### Task 2: TextService + 按键

**Files:**
- Create: `tsf/TextService.h`, `tsf/TextService.cpp`
- Create: `tsf/KeyEventSink.cpp`, `tsf/Composition.cpp`

- [ ] `ITfTextInputProcessorEx` Activate/Deactivate
- [ ] `ITfKeyEventSink` 吃字母/空格/数字/退格/Esc
- [ ] Edit session 写入 composition / commit

### Task 3: 拼音引擎

**Files:**
- Create: `engine/PinyinEngine.h`, `engine/PinyinEngine.cpp`
- Create: `engine/lexicon.inc`（演示词库）

- [ ] 组字缓冲、候选列表、选词上屏
- [ ] 引擎接口可后续换成 librime

### Task 4: 候选窗 UI

**Files:**
- Create: `ui/CandidateWindow.h`, `ui/CandidateWindow.cpp`

- [ ] 深色横向候选条（组字 + 编号候选）
- [ ] 跟随光标附近或屏幕下方

### Task 5: 本地构建验证

**Files:**
- Create: `scripts/build.ps1`
- Update: `README.md`

- [ ] 在 Windows 上 CMake + MSVC 编译
- [ ] 注册后在记事本试打 `nihao` + 空格
