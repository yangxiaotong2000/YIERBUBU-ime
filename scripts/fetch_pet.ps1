#Requires -Version 5.1
# Download companion pet exe from yangxiaotong2000/YIERBUBU releases (7z extracts NSIS).
param(
  [string]$OutFile = ""
)
$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $PSScriptRoot
if (-not $OutFile) {
  $OutFile = Join-Path $Root "pet\bin\yierbubu.exe"
}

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

if (Test-Path $OutFile) {
  Write-Host "Pet exe already present: $OutFile"
  return
}

$seven = Find-7z
if (-not $seven) { throw "7-Zip (7z.exe) required to extract pet from YIERBUBU release" }

$api = "https://api.github.com/repos/yangxiaotong2000/YIERBUBU/releases/latest"
Write-Host "Fetching latest YIERBUBU release..."
$rel = Invoke-RestMethod -Uri $api -Headers @{ "User-Agent" = "YIERBUBU-ime-pack" }
$asset = $rel.assets | Where-Object { $_.name -like "*-setup.exe" } | Select-Object -First 1
if (-not $asset) { throw "No Windows setup.exe asset on YIERBUBU latest release" }

$tmp = Join-Path $env:TEMP ("yierbubu-setup-" + [guid]::NewGuid().ToString("N"))
New-Item -ItemType Directory -Force -Path $tmp | Out-Null
try {
  $setupPath = Join-Path $tmp $asset.name
  Write-Host "Downloading $($asset.browser_download_url)"
  Invoke-WebRequest -Uri $asset.browser_download_url -OutFile $setupPath -UseBasicParsing

  Write-Host "Extracting yierbubu.exe via 7z..."
  & $seven e -y "-o$tmp" $setupPath "yierbubu.exe" | Out-Null
  $extracted = Join-Path $tmp "yierbubu.exe"
  if (-not (Test-Path $extracted)) { throw "yierbubu.exe not found inside $($asset.name)" }

  New-Item -ItemType Directory -Force -Path (Split-Path $OutFile) | Out-Null
  Copy-Item -Force $extracted $OutFile
  Write-Host "Wrote $OutFile"
} finally {
  Remove-Item -Recurse -Force $tmp -ErrorAction SilentlyContinue
}
