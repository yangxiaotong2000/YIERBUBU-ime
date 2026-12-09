#Requires -Version 5.1
$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $PSScriptRoot
$Tp = Join-Path $Root "third_party"
New-Item -ItemType Directory -Force -Path $Tp | Out-Null

function Find-7z {
  if (Get-Command 7z -ErrorAction SilentlyContinue) { return (Get-Command 7z).Source }
  foreach ($p in @(
      "${env:ProgramFiles}\7-Zip\7z.exe",
      "${env:ProgramFiles(x86)}\7-Zip\7z.exe"
    )) {
    if (Test-Path $p) { return $p }
  }
  return $null
}

$rimeHeader = Join-Path $Tp "librime\dist\include\rime_api.h"
if (-not (Test-Path $rimeHeader)) {
  $asset = "rime-1.18.0-Windows-msvc-x64.7z"
  $url = "https://github.com/rime/librime/releases/download/1.18.0/$asset"
  $out = Join-Path $Tp $asset
  Write-Host "Downloading $url"
  Invoke-WebRequest -Uri $url -OutFile $out -UseBasicParsing
  $seven = Find-7z
  if (-not $seven) { throw "7-Zip (7z.exe) required to extract librime" }
  $dest = Join-Path $Tp "librime"
  if (Test-Path $dest) { Remove-Item -Recurse -Force $dest }
  New-Item -ItemType Directory -Force -Path $dest | Out-Null
  & $seven x -y "-o$dest" $out
  Write-Host "Extracted librime -> $dest"
} else {
  Write-Host "librime already present"
}

$schema = Join-Path $Root "rime_data\yierbubu.schema.yaml"
$dicts = Join-Path $Root "rime_data\cn_dicts\base.dict.yaml"
if (-not (Test-Path $schema) -or -not (Test-Path $dicts)) {
  Write-Warning "rime_data incomplete. Copy fogsong (rime-ice) cn_dicts into rime_data\cn_dicts"
  Write-Warning "From WSL: git clone https://github.com/iDvel/rime-ice && rsync cn_dicts + write yierbubu.* schemas"
} else {
  Write-Host "rime_data ok"
}

