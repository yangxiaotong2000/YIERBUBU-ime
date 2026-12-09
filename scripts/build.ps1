#Requires -Version 5.1
$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $PSScriptRoot
$Build = Join-Path $Root "build"
$Dist = Join-Path $Build "dist5"

& (Join-Path $PSScriptRoot "fetch_deps.ps1")

function Find-CMake {
  if (Get-Command cmake -ErrorAction SilentlyContinue) {
    return (Get-Command cmake).Source
  }
  $candidates = @(
    "${env:ProgramFiles}\CMake\bin\cmake.exe",
    "${env:ProgramFiles(x86)}\CMake\bin\cmake.exe",
    "${env:ProgramFiles(x86)}\Microsoft Visual Studio\2022\BuildTools\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe",
    "${env:ProgramFiles}\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe",
    "${env:ProgramFiles}\Microsoft Visual Studio\2022\Professional\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe",
    "${env:ProgramFiles}\Microsoft Visual Studio\2022\Enterprise\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe"
  )
  foreach ($c in $candidates) {
    if ($c -and (Test-Path $c)) { return $c }
  }
  return $null
}

function Find-VsInstallPath {
  $vswhere = Join-Path ${env:ProgramFiles(x86)} "Microsoft Visual Studio\Installer\vswhere.exe"
  if (-not (Test-Path $vswhere)) { return $null }
  $p = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
  if ($p) { return "$p".Trim() }
  $p = & $vswhere -latest -products * -property installationPath
  if ($p) { return "$p".Trim() }
  return $null
}

function Get-VsGenerators {
  # Prefer generators that match what vswhere / GHA images provide.
  $gens = [System.Collections.Generic.List[string]]::new()
  $vs = Find-VsInstallPath
  if ($vs) {
    Write-Host "Visual Studio: $vs"
    if ($vs -match '\\18\\|\\2026\\|\\2025\\') { $gens.Add("Visual Studio 18 2026") }
    if ($vs -match '\\17\\|\\2022\\') { $gens.Add("Visual Studio 17 2022") }
    if ($vs -match '\\16\\|\\2019\\') { $gens.Add("Visual Studio 16 2019") }
  }
  # Always try common ones as fallback (order matters).
  foreach ($g in @(
      "Visual Studio 17 2022",
      "Visual Studio 18 2026",
      "Visual Studio 16 2019"
    )) {
    if (-not $gens.Contains($g)) { $gens.Add($g) }
  }
  return $gens
}

$cmake = Find-CMake
if (-not $cmake) {
  Write-Error "CMake not found. Install VS C++ workload / CMake."
}

New-Item -ItemType Directory -Force -Path $Build | Out-Null
Push-Location $Build
try {
  $configured = $false
  foreach ($gen in (Get-VsGenerators)) {
    Write-Host "Trying cmake generator: $gen"
    & $cmake -G $gen -A x64 $Root
    if ($LASTEXITCODE -eq 0) {
      $configured = $true
      break
    }
    Write-Warning "Generator failed: $gen (exit=$LASTEXITCODE)"
  }
  if (-not $configured) { throw "cmake configure failed for all VS generators" }

  & $cmake --build . --config Release
  if ($LASTEXITCODE -ne 0) {
    Write-Warning "Build failed. If LNK1104 (DLL locked): close apps using YIERBUBU IME, then retry."
    throw "cmake build failed: $LASTEXITCODE"
  }

  $dll = Join-Path $Dist "yierbubu_ime.dll"
  if (-not (Test-Path $dll)) {
    $dll = Get-ChildItem -Recurse -Filter yierbubu_ime.dll | Sort-Object LastWriteTime -Descending |
      Select-Object -First 1 -ExpandProperty FullName
  }
  Write-Host "Built: $dll"

  $smoke = Join-Path $Dist "rime_smoke.exe"
  if (-not (Test-Path $smoke)) {
    $smoke = Get-ChildItem -Recurse -Filter rime_smoke.exe -ErrorAction SilentlyContinue |
      Sort-Object LastWriteTime -Descending |
      Select-Object -First 1 -ExpandProperty FullName
  }
  if ($smoke -and (Test-Path $smoke)) {
    Write-Host "Running rime_smoke..."
    $tmpUser = Join-Path $env:TEMP ("YIERBUBU-ime-smoke-" + [guid]::NewGuid().ToString("N"))
    New-Item -ItemType Directory -Force -Path $tmpUser | Out-Null
    $env:YIERBUBU_IME_USER_DIR = $tmpUser
    try {
      & $smoke
      if ($LASTEXITCODE -ne 0) { throw "rime_smoke failed: $LASTEXITCODE" }
    } finally {
      Remove-Item Env:YIERBUBU_IME_USER_DIR -ErrorAction SilentlyContinue
    }
  }
} finally {
  Pop-Location
}

Write-Host ""
Write-Host "Next: scripts\register.ps1   or   scripts\install.ps1"
