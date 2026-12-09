#Requires -Version 5.1
# Registers YIERBUBU IME from build\dist. Elevates only when HKCU write truly failed.
$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $PSScriptRoot
$Dll = Join-Path $Root "build\dist5\yierbubu_ime.dll"
$HostExe = Join-Path $Root "build\dist5\register_host.exe"
if (-not (Test-Path $HostExe)) {
  $HostExe = Join-Path $Root "build\Release\register_host.exe"
}
if (-not (Test-Path $Dll)) {
  $Dll = Get-ChildItem (Join-Path $Root "build") -Recurse -Filter yierbubu_ime.dll |
    Sort-Object LastWriteTime -Descending |
    Select-Object -First 1 -ExpandProperty FullName
}
if (-not $Dll) { Write-Error "yierbubu_ime.dll not found. Run scripts/build.ps1 first." }
if (-not (Test-Path $HostExe)) {
  Write-Error "register_host.exe not found. Run scripts/build.ps1 first."
}

$ClsidPath = 'HKCU:\SOFTWARE\Classes\CLSID\{7E8B9C0D-1A2B-4C5D-9E8F-0A1B2C3D4E5F}\InProcServer32'
$Tip = '0804:{7E8B9C0D-1A2B-4C5D-9E8F-0A1B2C3D4E5F}{F1E2D3C4-B5A6-9788-7654-3210FEDCBA98}'

function Get-RegisteredDll {
  if (-not (Test-Path $ClsidPath)) { return $null }
  try {
    return (Get-ItemProperty $ClsidPath).'(default)'
  } catch { return $null }
}

function Test-TipPresent {
  try {
    $list = Get-WinUserLanguageList
    $zh = $list | Where-Object { $_.LanguageTag -eq 'zh-Hans-CN' } | Select-Object -First 1
    return [bool]($zh -and ($zh.InputMethodTips -contains $Tip))
  } catch { return $false }
}

function Invoke-Register([switch]$Elevated) {
  $dllDir = Split-Path -Parent $Dll
  if ($Elevated) {
    Write-Host "Registering (elevated / UAC): $Dll"
    $p = Start-Process -FilePath $HostExe -ArgumentList "`"$Dll`"" -WorkingDirectory $dllDir -Verb RunAs -Wait -PassThru
    if (-not $p) { return 1223 } # user cancelled UAC
    return $p.ExitCode
  }
  Write-Host "Registering: $Dll"
  $p = Start-Process -FilePath $HostExe -ArgumentList "`"$Dll`"" -WorkingDirectory $dllDir -Wait -PassThru -NoNewWindow
  return $p.ExitCode
}

$code = Invoke-Register
$regDll = Get-RegisteredDll
$dllOk = $regDll -and (([string]$regDll).TrimEnd('\') -ieq $Dll)

# Exit 2 often means "already registered" (E_FAIL) while HKCU path was updated — treat as OK.
if (($code -ne 0) -and -not $dllOk) {
  Write-Warning "Non-elevated register incomplete (exit=$code). Retrying with Administrator..."
  try {
    $code = Invoke-Register -Elevated
  } catch {
    Write-Warning "UAC cancelled or elevation failed: $_"
    $code = 1223
  }
  $regDll = Get-RegisteredDll
  $dllOk = $regDll -and (([string]$regDll).TrimEnd('\') -ieq $Dll)
}

if (-not $dllOk) {
  Write-Error "Registration failed (exit=$code). CLSID=$regDll expected=$Dll. See scripts\doctor.ps1"
}

Write-Host "CLSID ok -> $regDll"

try {
  $list = Get-WinUserLanguageList
  $zh = $list | Where-Object { $_.LanguageTag -eq 'zh-Hans-CN' } | Select-Object -First 1
  if ($zh -and -not ($zh.InputMethodTips -contains $Tip)) {
    $zh.InputMethodTips.Add($Tip) | Out-Null
    Set-WinUserLanguageList -LanguageList $list -Force
    Write-Host "Added input method tip to zh-Hans-CN"
  } elseif ($zh) {
    Write-Host "Input method tip already on zh-Hans-CN"
  } else {
    Write-Warning "zh-Hans-CN not installed. Add Chinese (Simplified) language, then re-run."
  }
} catch {
  Write-Warning "Could not update WinUserLanguageList: $_"
}

Write-Host ""
Write-Host "Registered YIERBUBU IME."
Write-Host "1) Close Notepad / browser tabs that were using the old DLL"
Write-Host "2) Win+Space → choose YIERBUBU"
Write-Host "3) Type: nihao + Space"
