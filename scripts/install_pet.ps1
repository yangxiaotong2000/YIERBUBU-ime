#Requires -Version 5.1
# Install the companion pet bundled under YIERBUBU-ime\pet (does NOT modify YIERBUBU-src).
$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $PSScriptRoot
$PetSrc = Join-Path $Root "pet"
$BundledExe = Join-Path $PetSrc "bin\yierbubu.exe"
$InstallDir = Join-Path $env:LOCALAPPDATA "YIERBUBU-ime\pet"
$InstalledExe = Join-Path $InstallDir "yierbubu.exe"
$LinkFile = Join-Path $env:APPDATA "YIERBUBU-ime\linked_pet.txt"

Write-Host "=== YIERBUBU companion pet ==="

function Find-ExistingPetProcess {
  Get-Process -Name "yierbubu" -ErrorAction SilentlyContinue | Select-Object -First 1
}

if (-not (Test-Path $BundledExe)) {
  try {
    & (Join-Path $PSScriptRoot "fetch_pet.ps1") -OutFile $BundledExe
  } catch {
    Write-Warning "fetch_pet.ps1 failed: $_"
  }
}

if (-not (Test-Path $BundledExe)) {
  # Fallback: already-installed classic pet locations (read-only use).
  $fallbacks = @(
    "D:\YIERBUBU\yierbubu.exe",
    (Join-Path $env:LOCALAPPDATA "YIERBUBU\yierbubu.exe"),
    (Join-Path $env:LOCALAPPDATA "Programs\YIERBUBU\yierbubu.exe")
  )
  foreach ($f in $fallbacks) {
    if (Test-Path $f) {
      $BundledExe = $f
      Write-Host "Using fallback pet exe: $f"
      break
    }
  }
}

if (-not (Test-Path $BundledExe)) {
  Write-Warning "No pet exe found. Run scripts\fetch_pet.ps1 or install YIERBUBU."
  Write-Warning "IME will still install; pet linkage skipped."
  return
}

New-Item -ItemType Directory -Force -Path $InstallDir | Out-Null
New-Item -ItemType Directory -Force -Path (Split-Path $LinkFile) | Out-Null

Copy-Item -Force $BundledExe $InstalledExe
# ASCII path, no BOM — PetBridge reads this file.
[System.IO.File]::WriteAllText($LinkFile, $InstalledExe)
$env:YIERBUBU_PET_EXE = $InstalledExe
[Environment]::SetEnvironmentVariable("YIERBUBU_PET_EXE", $InstalledExe, "User")

Write-Host "Installed companion pet: $InstalledExe"
Write-Host "Link file: $LinkFile"

# Start menu shortcut (IME companion — separate from original YIERBUBU install)
$programs = [Environment]::GetFolderPath("Programs")
$shortcutDir = Join-Path $programs "YIERBUBU-ime"
New-Item -ItemType Directory -Force -Path $shortcutDir | Out-Null
$shell = New-Object -ComObject WScript.Shell
# ASCII-only .lnk name — avoids encoding issues under some shells.
$lnkPath = Join-Path $shortcutDir "YIERBUBU-ime Companion Pet.lnk"
$lnk = $shell.CreateShortcut($lnkPath)
$lnk.TargetPath = $InstalledExe
$lnk.WorkingDirectory = $InstallDir
$lnk.Description = "YIERBUBU companion pet for IME (does not replace original pet)"
$lnk.Save()
Write-Host "Start menu shortcut: $lnkPath"

$proc = Find-ExistingPetProcess
if ($proc) {
  Write-Host "Pet already running (pid=$($proc.Id))."
} else {
  Write-Host "Starting companion pet..."
  Start-Process -FilePath $InstalledExe -WorkingDirectory $InstallDir
}

Write-Host "Companion pet ready."
