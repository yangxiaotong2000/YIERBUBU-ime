# scripts

| 脚本 | 用途 |
|------|------|
| `install.ps1` | 一键：构建 + 注册 + 联动桌宠（推荐） |
| `install_pet.ps1` | 仅安装 `pet\` 副本到 `%LOCALAPPDATA%\YIERBUBU-ime\pet`（不动原桌宠） |
| `pack_installer.ps1` | 本机打 Setup EXE；CI 见 `.github/workflows/release.yml` |
| `fetch_pet.ps1` | 从 YIERBUBU Release 下载并解出联动用 `yierbubu.exe`（不提交进仓库） |
| `build.ps1` | 仅编译到 `build\dist2` |
| `register.ps1` | 注册 `build\dist2\yierbubu_ime.dll`（可 UAC） |
| `unregister.ps1` | 卸载 |
| `doctor.ps1` | 检查 DLL / CLSID / 语言 tip / userdb LOCK |
| `fetch_deps.ps1` | 下载 librime 预编译包 |
| `run_smoke.ps1` | 单独跑引擎冒烟 |

产物固定在 **`build\dist2\`**（若 DLL 被占用会换目录；以 register 输出为准）。

## 3 分钟上手

```powershell
cd D:\YIERBUBU-ime
powershell -ExecutionPolicy Bypass -File .\scripts\install.ps1
```

然后关闭记事本 → Win+Space 选 YIERBUBU → 输入 `nihao` + 空格。

出问题先跑：`.\scripts\doctor.ps1`
