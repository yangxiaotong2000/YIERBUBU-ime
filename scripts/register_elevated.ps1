#Requires -Version 5.1
# Launches register_host elevated (UAC prompt).
$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $PSScriptRoot
$Dll = Join-Path $Root "build\Release\yierbubu_ime.dll"
$HostExe = Join-Path $Root "build\Release\register_host.exe"
if (-not (Test-Path $Dll)) { Write-Error "dll missing: $Dll" }
if (-not (Test-Path $HostExe)) { Write-Error "register_host missing: $HostExe" }

$arg = "`"$Dll`""
Write-Host "Requesting elevation for register_host..."
$p = Start-Process -FilePath $HostExe -ArgumentList $arg -Verb RunAs -Wait -PassThru
Write-Host "elevated exit: $($p.ExitCode)"
exit $p.ExitCode
