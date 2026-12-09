#Requires -Version 5.1
# Remove IME tip + companion link. Original YIERBUBU pet is never touched.
$ErrorActionPreference = "Continue"
$Tip = '0804:{7E8B9C0D-1A2B-4C5D-9E8F-0A1B2C3D4E5F}{F1E2D3C4-B5A6-9788-7654-3210FEDCBA98}'
$LinkFile = Join-Path $env:APPDATA "YIERBUBU-ime\linked_pet.txt"

try {
  $list = Get-WinUserLanguageList
  $zh = $list | Where-Object { $_.LanguageTag -eq 'zh-Hans-CN' } | Select-Object -First 1
  if ($zh -and ($zh.InputMethodTips -contains $Tip)) {
    [void]$zh.InputMethodTips.Remove($Tip)
    Set-WinUserLanguageList -LanguageList $list -Force
  }
} catch {}

if (Test-Path $LinkFile) { Remove-Item -Force $LinkFile -ErrorAction SilentlyContinue }
$cur = [Environment]::GetEnvironmentVariable("YIERBUBU_PET_EXE", "User")
if ($cur -and $cur -like "*YIERBUBU-ime*") {
  [Environment]::SetEnvironmentVariable("YIERBUBU_PET_EXE", $null, "User")
}
