Add-Type -TypeDefinition @"
using System;
using System.Text;
using System.Runtime.InteropServices;
public class TrayProbe2 {
  public delegate bool EnumProc(IntPtr h, IntPtr l);
  [DllImport("user32.dll")] public static extern bool EnumChildWindows(IntPtr h, EnumProc p, IntPtr l);
  [DllImport("user32.dll")] public static extern IntPtr FindWindow(string c, string t);
  [DllImport("user32.dll")] public static extern IntPtr FindWindowEx(IntPtr p, IntPtr c, string cls, string title);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern int GetClassName(IntPtr h, StringBuilder s, int n);
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern int GetWindowText(IntPtr h, StringBuilder s, int n);
  [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out RECT r);
  [DllImport("user32.dll")] public static extern bool IsWindowVisible(IntPtr h);
  [DllImport("user32.dll")] public static extern IntPtr GetParent(IntPtr h);
  public struct RECT { public int L,T,R,B; }
  public static string Cls(IntPtr h) {
    var s = new StringBuilder(512); GetClassName(h, s, 512); return s.ToString();
  }
  public static string Txt(IntPtr h) {
    var s = new StringBuilder(512); GetWindowText(h, s, 512); return s.ToString();
  }
}
"@

function Dump($h, $depth) {
  $pad = "  " * $depth
  $r = New-Object TrayProbe2+RECT
  [void][TrayProbe2]::GetWindowRect($h, [ref]$r)
  $w = $r.R - $r.L; $ht = $r.B - $r.T
  if ($w -le 0 -and $ht -le 0) { return }
  $vis = [TrayProbe2]::IsWindowVisible($h)
  $c = [TrayProbe2]::Cls($h)
  $t = [TrayProbe2]::Txt($h)
  Write-Host ("{0}vis={1} {2}x{3} class={4} text=[{5}] ({6},{7})-({8},{9}) hwnd={10}" -f $pad,$vis,$w,$ht,$c,$t,$r.L,$r.T,$r.R,$r.B,$h)
  if ($depth -ge 6) { return }
  $cb = [TrayProbe2+EnumProc]{
    param($ch, $l)
    Dump $ch ($depth + 1)
    return $true
  }
  [void][TrayProbe2]::EnumChildWindows($h, $cb, [IntPtr]::Zero)
}

$tb = [TrayProbe2]::FindWindow("Shell_TrayWnd", $null)
Write-Host "=== Shell_TrayWnd tree ==="
Dump $tb 0

Write-Host "`n=== search YierbubuImeModeIndicator under taskbar ==="
$found = $false
$cbFind = [TrayProbe2+EnumProc]{
  param($h, $l)
  if ([TrayProbe2]::Cls($h) -eq "YierbubuImeModeIndicator") {
    $found = $true
    Dump $h 0
    Write-Host ("parent=" + [TrayProbe2]::GetParent($h))
  }
  return $true
}
# recursive via Dump already; also FindWindowEx scan
function Scan($h) {
  $cb = [TrayProbe2+EnumProc]{
    param($ch, $l)
    if ([TrayProbe2]::Cls($ch) -eq "YierbubuImeModeIndicator") {
      Write-Host "FOUND mode indicator"
      Dump $ch 0
      Write-Host ("parent=" + [TrayProbe2]::GetParent($ch))
    }
    Scan $ch
    return $true
  }
  [void][TrayProbe2]::EnumChildWindows($h, $cb, [IntPtr]::Zero)
}
Scan $tb

$tray = [TrayProbe2]::FindWindowEx($tb, [IntPtr]::Zero, "TrayNotifyWnd", $null)
Write-Host "`n=== TrayNotifyWnd only ==="
if ($tray -ne [IntPtr]::Zero) { Dump $tray 0 }
