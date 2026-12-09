#Requires -Version 5.1
# Stage payload from latest build dist* + pet, then compile Inno Setup installer EXE.
param(
  [string]$Version = ""
)
$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $PSScriptRoot
$InstallerDir = Join-Path $Root "installer"
$Payload = Join-Path $InstallerDir "payload"
$Output = Join-Path $InstallerDir "output"

function Find-ISCC {
  $candidates = @(
    (Join-Path $env:LOCALAPPDATA "Programs\Inno Setup 6\ISCC.exe"),
    "${env:ProgramFiles(x86)}\Inno Setup 6\ISCC.exe",
    "${env:ProgramFiles}\Inno Setup 6\ISCC.exe"
  )
  foreach ($c in $candidates) {
    if ($c -and (Test-Path $c)) { return $c }
  }
  $cmd = Get-Command ISCC.exe -ErrorAction SilentlyContinue
  if ($cmd) { return $cmd.Source }
  return $null
}

function Find-LatestDist {
  $build = Join-Path $Root "build"
  $dll = Get-ChildItem $build -Recurse -Filter yierbubu_ime.dll -ErrorAction SilentlyContinue |
    Sort-Object LastWriteTime -Descending |
    Select-Object -First 1
  if (-not $dll) { return $null }
  return $dll.Directory.FullName
}

Write-Host "=== Pack YIERBUBU-ime Setup EXE ==="

$iscc = Find-ISCC
if (-not $iscc) {
  Write-Error "Inno Setup 6 (ISCC.exe) not found. Install: winget install JRSoftware.InnoSetup"
}

$dist = Find-LatestDist
if (-not $dist) {
  Write-Host "No build found - running build.ps1..."
  & (Join-Path $PSScriptRoot "build.ps1")
  $dist = Find-LatestDist
}
if (-not $dist) { Write-Error "yierbubu_ime.dll not found after build." }

$petSrc = Join-Path $Root "pet\bin\yierbubu.exe"
if (-not (Test-Path $petSrc)) {
  & (Join-Path $PSScriptRoot "fetch_pet.ps1") -OutFile $petSrc
}
if (-not (Test-Path $petSrc)) {
  $fallbacks = @(
    "D:\YIERBUBU\yierbubu.exe",
    (Join-Path $env:LOCALAPPDATA "YIERBUBU\yierbubu.exe")
  )
  foreach ($f in $fallbacks) {
    if (Test-Path $f) { $petSrc = $f; break }
  }
}
if (-not (Test-Path $petSrc)) {
  Write-Error "Companion pet exe missing. Run scripts\fetch_pet.ps1 or install YIERBUBU."
}

Write-Host "Dist: $dist"
Write-Host "Pet:  $petSrc"
Write-Host "ISCC: $iscc"

# Fresh payload
if (Test-Path $Payload) { Remove-Item -Recurse -Force $Payload }
New-Item -ItemType Directory -Force -Path $Payload | Out-Null
New-Item -ItemType Directory -Force -Path (Join-Path $Payload "pet") | Out-Null
New-Item -ItemType Directory -Force -Path $Output | Out-Null

Copy-Item -Force (Join-Path $dist "yierbubu_ime.dll") $Payload
Copy-Item -Force (Join-Path $dist "rime.dll") $Payload
Copy-Item -Force (Join-Path $dist "register_host.exe") $Payload
Copy-Item -Recurse -Force (Join-Path $dist "rime_data") (Join-Path $Payload "rime_data")
Copy-Item -Force $petSrc (Join-Path $Payload "pet\yierbubu.exe")
Copy-Item -Force (Join-Path $InstallerDir "finish_install.ps1") $Payload
Copy-Item -Force (Join-Path $InstallerDir "finish_uninstall.ps1") $Payload

$iconSrc = Join-Path $Root "pet\src-tauri\icons\icon.ico"
$iconDst = Join-Path $InstallerDir "icon.ico"
if (Test-Path $iconSrc) { Copy-Item -Force $iconSrc $iconDst }

Write-Host "Compiling installer..."
Push-Location $InstallerDir
try {
  $isccArgs = @("YIERBUBU-ime.iss")
  if ($Version) {
    $ver = $Version.Trim().TrimStart('v', 'V')
    $isccArgs += "/DMyAppVersion=$ver"
    Write-Host "Version override: $ver"
  }
  & $iscc @isccArgs
  if ($LASTEXITCODE -ne 0) { throw "ISCC failed: $LASTEXITCODE" }
} finally {
  Pop-Location
}

$setup = Get-ChildItem $Output -Filter "YIERBUBU-ime-Setup-*.exe" |
  Sort-Object LastWriteTime -Descending |
  Select-Object -First 1

if (-not $setup) { Write-Error "Setup EXE not produced in $Output" }

Write-Host ""
Write-Host "OK: $($setup.FullName)"
Write-Host ("Size: {0:N1} MB" -f ($setup.Length / 1MB))
Write-Host "Run that EXE to install IME + companion pet (original YIERBUBU untouched)."
