#Requires -Version 5.1
$ErrorActionPreference = "Continue"
$Root = Split-Path -Parent $PSScriptRoot
$exe = Join-Path $Root "build\dist6\rime_smoke.exe"
if (-not (Test-Path $exe)) { Write-Error "rime_smoke.exe not found. Run scripts\build.ps1 first." }

$tmpUser = Join-Path $env:TEMP ("YIERBUBU-ime-smoke-" + [guid]::NewGuid().ToString("N"))
New-Item -ItemType Directory -Force -Path $tmpUser | Out-Null
$env:YIERBUBU_IME_USER_DIR = $tmpUser
try {
  $p = Start-Process -FilePath $exe -Wait -PassThru -NoNewWindow `
    -RedirectStandardOutput (Join-Path $Root "build\smoke_stdout.txt") `
    -RedirectStandardError (Join-Path $Root "build\smoke_stderr.txt")
  Write-Host "exit=$($p.ExitCode)"
  Get-Content (Join-Path $Root "build\smoke_stdout.txt") -Encoding UTF8 -ErrorAction SilentlyContinue
  Write-Host "==== stderr (tail) ===="
  Get-Content (Join-Path $Root "build\smoke_stderr.txt") -Encoding UTF8 -Tail 30 -ErrorAction SilentlyContinue
} finally {
  Remove-Item Env:YIERBUBU_IME_USER_DIR -ErrorAction SilentlyContinue
}
