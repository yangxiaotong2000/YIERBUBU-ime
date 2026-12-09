#Requires -Version 5.1
# Diagnose YIERBUBU IME install / switch issues.
$ErrorActionPreference = "Continue"
$Root = Split-Path -Parent $PSScriptRoot
$Dll = Join-Path $Root "build\dist5\yierbubu_ime.dll"
$Clsid = 'HKCU:\SOFTWARE\Classes\CLSID\{7E8B9C0D-1A2B-4C5D-9E8F-0A1B2C3D4E5F}'
$Tip = '0804:{7E8B9C0D-1A2B-4C5D-9E8F-0A1B2C3D4E5F}{F1E2D3C4-B5A6-9788-7654-3210FEDCBA98}'
$UserDir = Join-Path $env:APPDATA 'YIERBUBU-ime'
$Lock = Join-Path $UserDir 'yierbubu.userdb\LOCK'

Write-Host "=== YIERBUBU IME doctor ==="
Write-Host ""

# 1) DLL
if (Test-Path $Dll) {
  $info = Get-Item $Dll
  Write-Host "[ok] DLL: $Dll"
  Write-Host "     size=$($info.Length)  mtime=$($info.LastWriteTime)"
} else {
  Write-Host "[!!] DLL missing: $Dll"
  Write-Host "     Fix: scripts\build.ps1"
}

# 2) CLSID registration
if (Test-Path $Clsid) {
  $server = (Get-ItemProperty (Join-Path $Clsid 'InProcServer32') -ErrorAction SilentlyContinue).'(default)'
  Write-Host "[ok] CLSID registered"
  Write-Host "     InProcServer32=$server"
  if ($server -and (Test-Path $Dll) -and ([IO.Path]::GetFullPath($server) -ne [IO.Path]::GetFullPath($Dll))) {
    Write-Host "[!!] Registered DLL != build\dist — re-run scripts\register.ps1"
  }
} else {
  Write-Host "[!!] CLSID not in HKCU — run scripts\register.ps1"
}

# 3) Language tip
try {
  $list = Get-WinUserLanguageList
  $zh = $list | Where-Object { $_.LanguageTag -eq 'zh-Hans-CN' } | Select-Object -First 1
  if (-not $zh) {
    Write-Host "[!!] zh-Hans-CN language not installed"
    Write-Host "     Fix: Settings → Time & Language → add Chinese (Simplified)"
  } elseif ($zh.InputMethodTips -contains $Tip) {
    Write-Host "[ok] Input tip on zh-Hans-CN"
  } else {
    Write-Host "[!!] Tip missing on zh-Hans-CN — run scripts\register.ps1"
  }
} catch {
  Write-Host "[!!] Cannot read WinUserLanguageList: $_"
}

# 4) User dict lock
if (Test-Path $Lock) {
  Write-Host "[!!] userdb LOCK present: $Lock"
  Write-Host "     Usually means Notepad/IME still loaded. Close those apps, then retry."
} else {
  Write-Host "[ok] No userdb LOCK (or user dir not created yet)"
}

# 5) Companion pet
$petExe = Join-Path $env:LOCALAPPDATA 'YIERBUBU-ime\pet\yierbubu.exe'
$link = Join-Path $env:APPDATA 'YIERBUBU-ime\linked_pet.txt'
if (Test-Path $petExe) {
  Write-Host "[ok] Companion pet: $petExe"
} else {
  Write-Host "[!!] Companion pet missing — run scripts\install_pet.ps1"
}
if (Test-Path $link) {
  Write-Host "[ok] linked_pet.txt -> $((Get-Content $link -Raw).Trim())"
} else {
  Write-Host "[!!] linked_pet.txt missing"
}
$orig = "D:\YIERBUBU\yierbubu.exe"
if (Test-Path $orig) {
  Write-Host "[ok] Original pet present (untouched): $orig"
}

# 6) Quick tips
Write-Host ""
Write-Host "Manual check:"
Write-Host "  1. Close Notepad / apps using the IME"
Write-Host "  2. Win+Space → YIERBUBU"
Write-Host "  3. Type nihao + Space"
Write-Host "  4. If build LNK1104: close apps holding the DLL, rebuild"
Write-Host ""
Write-Host "Reinstall:  powershell -ExecutionPolicy Bypass -File .\scripts\install.ps1"
