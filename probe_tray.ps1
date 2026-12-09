$ErrorActionPreference = "Continue"
$regPath = "HKCU:\SOFTWARE\Classes\CLSID\{7E8B9C0D-1A2B-4C5D-9E8F-0A1B2C3D4E5F}\InProcServer32"
$reg = (Get-ItemProperty $regPath -ErrorAction SilentlyContinue)."(default)"
Write-Host "REG=$reg"
if ($reg) { Write-Host "EXISTS=$((Test-Path -LiteralPath $reg))" }

Add-Type -TypeDefinition @"
using System;
using System.Text;
using System.Runtime.InteropServices;
public class TrayProbe {
  public delegate bool EnumProc(IntPtr h, IntPtr l);
  [DllImport("user32.dll")] public static extern bool EnumWindows(EnumProc p, IntPtr l);
  [DllImport("user32.dll")] public static extern bool EnumChildWindows(IntPtr h, EnumProc p, IntPtr l);
  [DllImport("user32.dll")] public static extern IntPtr FindWindow(string c, string t);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern int GetClassName(IntPtr h, StringBuilder s, int n);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern int GetWindowText(IntPtr h, StringBuilder s, int n);
  [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out RECT r);
  [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr h);
  public struct RECT { public int L,T,R,B; }
  public static string Cls(IntPtr h) {
    var s = new StringBuilder(512);
    GetClassName(h, s, 512);
    return s.ToString();
  }
  public static string Txt(IntPtr h) {
    var s = new StringBuilder(512);
    GetWindowText(h, s, 512);
    return s.ToString();
  }
}
"@

function Show-Win($h, $prefix) {
  $r = New-Object TrayProbe+RECT
  [void][TrayProbe]::GetWindowRect($h, [ref]$r)
  $vis = [TrayProbe]::IsWindowVisible($h)
  $c = [TrayProbe]::Cls($h)
  $t = [TrayProbe]::Txt($h)
  if ($c -match "Tray|Input|IME|Lang|Indicator|Notify|Clock|SystemTray|DesktopWindowContentBridge|Windows.UI" -or $t -match "简|中|英|ENG|CHI|Input") {
    Write-Host ("{0}vis={1} class={2} text=[{3}] ({4},{5})-({6},{7})" -f $prefix,$vis,$c,$t,$r.L,$r.T,$r.R,$r.B)
  }
}

$tb = [TrayProbe]::FindWindow("Shell_TrayWnd", $null)
Write-Host "TASKBAR=$tb"
if ($tb -ne [IntPtr]::Zero) {
  Show-Win $tb ""
  $cb = [TrayProbe+EnumProc]{
    param($h, $l)
    Show-Win $h "  "
    $cb2 = [TrayProbe+EnumProc]{
      param($h2, $l2)
      Show-Win $h2 "    "
      return $true
    }
    [void][TrayProbe]::EnumChildWindows($h, $cb2, [IntPtr]::Zero)
    return $true
  }
  [void][TrayProbe]::EnumChildWindows($tb, $cb, [IntPtr]::Zero)
}

Write-Host "--- loaded yierbubu_ime ---"
Get-Process | ForEach-Object {
  try {
    foreach ($m in $_.Modules) {
      if ($m.ModuleName -eq "yierbubu_ime.dll") {
        Write-Host ("LOADED {0} pid={1} {2}" -f $_.ProcessName, $_.Id, $m.FileName)
      }
    }
  } catch {}
}

Write-Host "--- our mode hwnd ---"
$cb3 = [TrayProbe+EnumProc]{
  param($h, $l)
  if ([TrayProbe]::Cls($h) -eq "YierbubuImeModeIndicator") {
    Show-Win $h ""
  }
  return $true
}
[void][TrayProbe]::EnumWindows($cb3, [IntPtr]::Zero)
