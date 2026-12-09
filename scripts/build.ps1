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

$cmake = Find-CMake
if (-not $cmake) {
  Write-Error "CMake not found. Install VS 2022 C++ workload."
}

New-Item -ItemType Directory -Force -Path $Build | Out-Null
Push-Location $Build
try {
  & $cmake -G "Visual Studio 17 2022" -A x64 $Root
  if ($LASTEXITCODE -ne 0) { throw "cmake configure failed: $LASTEXITCODE" }
  & $cmake --build . --config Release
  if ($LASTEXITCODE -ne 0) {
    Write-Warning "Build failed. If LNK1104 (DLL locked): close Notepad / apps using YIERBUBU IME, then retry."
    throw "cmake build failed: $LASTEXITCODE"
  }

  $dll = Join-Path $Dist "yierbubu_ime.dll"
  if (-not (Test-Path $dll)) {
    $dll = Get-ChildItem -Recurse -Filter yierbubu_ime.dll | Sort-Object LastWriteTime -Descending |
      Select-Object -First 1 -ExpandProperty FullName
  }
  Write-Host "Built: $dll"

  $smoke = Join-Path $Dist "rime_smoke.exe"
  if (Test-Path $smoke) {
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
