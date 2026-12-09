#Requires -Version 5.1
# Download librime MSVC x64 prebuilts + iDvel/rime-ice schema/dicts into the repo.
$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $PSScriptRoot
$SevenZip = "C:\Program Files\7-Zip\7z.exe"
if (-not (Test-Path $SevenZip)) { Write-Error "7-Zip required at $SevenZip" }

$RimeVer = "1.13.1"
$Commit = "1c23358"
$RimeZip = "rime-$Commit-Windows-msvc-x64.7z"
$DepsZip = "rime-deps-$Commit-Windows-msvc-x64.7z"
$BaseUrl = "https://github.com/rime/librime/releases/download/$RimeVer"

$Tp = Join-Path $Root "third_party\rime"
$Cache = Join-Path $Tp "_cache"
$Dist = Join-Path $Tp "dist"
$Include = Join-Path $Tp "include"
$Data = Join-Path $Root "data\rime"
$IceDir = Join-Path $Tp "rime-ice"

New-Item -ItemType Directory -Force -Path $Cache, $Dist, $Include, $Data | Out-Null

function Download-File($Url, $Out) {
  if (Test-Path $Out) {
    Write-Host "cached: $Out"
    return
  }
  Write-Host "download: $Url"
  curl.exe -L --fail --retry 3 -o $Out $Url
  if ($LASTEXITCODE -ne 0) { throw "download failed: $Url" }
}

Download-File "$BaseUrl/$RimeZip" (Join-Path $Cache $RimeZip)
Download-File "$BaseUrl/$DepsZip" (Join-Path $Cache $DepsZip)

Write-Host "extract librime..."
& $SevenZip x (Join-Path $Cache $RimeZip) "-o$Dist" -y | Out-Null
& $SevenZip x (Join-Path $Cache $DepsZip) "-o$Dist" -y | Out-Null

# Headers: prefer package include/, else fetch rime_api.h from tag
$hdr = Get-ChildItem $Dist -Recurse -Filter "rime_api.h" -ErrorAction SilentlyContinue | Select-Object -First 1
if ($hdr) {
  Copy-Item $hdr.FullName (Join-Path $Include "rime_api.h") -Force
} else {
  Download-File "https://raw.githubusercontent.com/rime/librime/1.13.1/src/rime_api.h" (Join-Path $Include "rime_api.h")
}

# Flatten DLLs/LIBs to dist root for easy copy
Get-ChildItem $Dist -Recurse -Include *.dll,*.lib -ErrorAction SilentlyContinue | ForEach-Object {
  $dest = Join-Path $Dist $_.Name
  if ($_.FullName -ne $dest) { Copy-Item $_.FullName $dest -Force }
}

# Clone or update rime-ice
if (-not (Test-Path (Join-Path $IceDir ".git"))) {
  Write-Host "clone iDvel/rime-ice..."
  git clone --depth 1 https://github.com/iDvel/rime-ice.git $IceDir
} else {
  Write-Host "update rime-ice..."
  git -C $IceDir pull --ff-only
}

# Sync essential ice files into data/rime (shared data dir)
Write-Host "sync rime-ice -> data/rime"
$copyGlobs = @(
  "default.yaml",
  "rime_ice.schema.yaml",
  "rime_ice.dict.yaml",
  "symbols*.yaml",
  "radical*.yaml",
  "melt_eng*.yaml",
  "cn_dicts",
  "en_dicts",
  "opencc",
  "lua",
  "custom_phrase.txt"
)
foreach ($g in $copyGlobs) {
  $src = Join-Path $IceDir $g
  if (Test-Path $src) {
    if ((Get-Item $src).PSIsContainer) {
      $dest = Join-Path $Data (Split-Path $g -Leaf)
      if (Test-Path $dest) { Remove-Item $dest -Recurse -Force }
      Copy-Item $src $dest -Recurse -Force
    } else {
      Copy-Item $src $Data -Force
    }
  }
}

# Also copy any top-level *.yaml / *.txt / *.gram that ice ships
Get-ChildItem $IceDir -File | Where-Object {
  $_.Extension -in ".yaml",".txt",".gram",".lua" -or $_.Name -like "*.yaml"
} | ForEach-Object {
  Copy-Item $_.FullName $Data -Force
}

# Minimal installation.yaml pointing user dir beside shared
$userDir = Join-Path $Data "user"
New-Item -ItemType Directory -Force -Path $userDir | Out-Null
@"
distribution_code_name: "yierbubu-ime"
distribution_name: "YIERBUBU IME"
distribution_version: "0.1.0"
app_name: "YIERBUBU IME"
installation_id: "yierbubu-ime-local"
update_time: "2026-12-09"
"@ | Set-Content -Path (Join-Path $Data "installation.yaml") -Encoding UTF8

# Prefer rime_ice as only schema in default.yaml if missing patch
$defaultPath = Join-Path $Data "default.yaml"
if (-not (Test-Path $defaultPath)) {
  @"
schema_list:
  - schema: rime_ice
menu:
  page_size: 9
"@ | Set-Content -Path $defaultPath -Encoding UTF8
}

Write-Host "OK"
Write-Host "  dist:  $Dist"
Write-Host "  data:  $Data"
Get-ChildItem $Dist -Filter "*.dll" | Select-Object -ExpandProperty Name
