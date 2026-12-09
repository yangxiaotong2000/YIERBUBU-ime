#Requires -Version 5.1
# One-shot: build IME + register + install companion pet (original YIERBUBU-src untouched).
$ErrorActionPreference = "Stop"
$here = $PSScriptRoot
Write-Host "=== YIERBUBU IME + companion pet install ==="
& (Join-Path $here "build.ps1")
& (Join-Path $here "register.ps1")
& (Join-Path $here "install_pet.ps1")
Write-Host ""
Write-Host "Install done."
Write-Host "  IME: Win+Space → YIERBUBU"
Write-Host "  Pet: Start Menu → YIERBUBU-ime → YIERBUBU-ime Companion Pet"
Write-Host "  Doctor: scripts\doctor.ps1"
Write-Host "Original pet install (if any) was not modified."
