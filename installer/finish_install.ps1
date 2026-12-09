#Requires -Version 5.1
# Post-Inno steps: IME tip + companion pet link (does not touch original YIERBUBU).
$ErrorActionPreference = "Stop"
$App = Split-Path -Parent $MyInvocation.MyCommand.Path
$Dll = Join-Path $App "yierbubu_ime.dll"
$PetExe = Join-Path $App "pet\yierbubu.exe"
$LinkFile = Join-Path $env:APPDATA "YIERBUBU-ime\linked_pet.txt"
$Tip = '0804:{7E8B9C0D-1A2B-4C5D-9E8F-0A1B2C3D4E5F}{F1E2D3C4-B5A6-9788-7654-3210FEDCBA98}'

New-Item -ItemType Directory -Force -Path (Split-Path $LinkFile) | Out-Null

if (Test-Path $PetExe) {
  [System.IO.File]::WriteAllText($LinkFile, $PetExe)
  [Environment]::SetEnvironmentVariable("YIERBUBU_PET_EXE", $PetExe, "User")
  $env:YIERBUBU_PET_EXE = $PetExe
}

try {
  $list = Get-WinUserLanguageList
  $zh = $list | Where-Object { $_.LanguageTag -eq 'zh-Hans-CN' } | Select-Object -First 1
  if ($zh -and -not ($zh.InputMethodTips -contains $Tip)) {
    $zh.InputMethodTips.Add($Tip) | Out-Null
    Set-WinUserLanguageList -LanguageList $list -Force
  }
} catch {
  Write-Warning "Could not add IME tip: $_"
}

Write-Host "finish_install ok dll=$Dll pet=$PetExe"
