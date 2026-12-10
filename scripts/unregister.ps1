#Requires -Version 5.1
$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $PSScriptRoot
$Dll = Join-Path $Root "build\dist6\yierbubu_ime.dll"
$HostExe = Join-Path $Root "build\dist6\register_host.exe"
if (-not (Test-Path $HostExe)) {
  $HostExe = Join-Path $Root "build\Release\register_host.exe"
}
if (-not (Test-Path $Dll)) {
  $Dll = Get-ChildItem (Join-Path $Root "build") -Recurse -Filter yierbubu_ime.dll -ErrorAction SilentlyContinue |
    Sort-Object LastWriteTime -Descending |
    Select-Object -First 1 -ExpandProperty FullName
}
if (-not $Dll) { Write-Error "yierbubu_ime.dll not found. Build first." }
if (-not (Test-Path $HostExe)) { Write-Error "register_host.exe not found." }

$tip = '0804:{7E8B9C0D-1A2B-4C5D-9E8F-0A1B2C3D4E5F}{F1E2D3C4-B5A6-9788-7654-3210FEDCBA98}'
try {
  $list = Get-WinUserLanguageList
  $zh = $list | Where-Object { $_.LanguageTag -eq 'zh-Hans-CN' } | Select-Object -First 1
  if ($zh -and ($zh.InputMethodTips -contains $tip)) {
    [void]$zh.InputMethodTips.Remove($tip)
    Set-WinUserLanguageList -LanguageList $list -Force
    Write-Host "Removed tip from zh-Hans-CN"
  }
} catch {
  Write-Warning "Could not update WinUserLanguageList: $_"
}

Write-Host "Unregistering (elevated): $Dll"
$p = Start-Process -FilePath $HostExe -ArgumentList "`"$Dll`"","--unregister" -Verb RunAs -Wait -PassThru
Write-Host "Unregistered exit=$($p.ExitCode)"
