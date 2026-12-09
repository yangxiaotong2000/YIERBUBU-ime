$ErrorActionPreference = "Continue"
Add-Type -AssemblyName UIAutomationClient
Add-Type -AssemblyName UIAutomationTypes

Add-Type @"
using System;
using System.Runtime.InteropServices;
public class Native {
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern IntPtr FindWindow(string c, string t);
}
"@

$tb = [Native]::FindWindow("Shell_TrayWnd", $null)
Write-Host "taskbar=$tb"
$root = [System.Windows.Automation.AutomationElement]::FromHandle($tb)
if (-not $root) { Write-Host "FromHandle failed"; exit 1 }

$trueCond = [System.Windows.Automation.Condition]::TrueCondition
$all = $root.FindAll([System.Windows.Automation.TreeScope]::Descendants, $trueCond)
Write-Host ("count=" + $all.Count)
$n = 0
foreach ($a in $all) {
  try {
    $name = $a.Current.Name
    $aid = $a.Current.AutomationId
    $r = $a.Current.BoundingRectangle
    if ($r.Width -lt 1 -or $r.Height -lt 1) { continue }
    $hit = $false
    if ($name -and ($name.Contains([char]0x7B80) -or $name.Contains("Chinese") -or $name.Contains("ENG") -or $name.Contains("Input") -or $name.Contains("Language"))) { $hit = $true }
    if ($aid -and ($aid -match "Input|Lang|SystemTray|Notify|Clock|Network|Audio")) { $hit = $true }
    if (-not $hit -and $name) { continue }
    if (-not $hit) { continue }
    Write-Host ("name=[{0}] id=[{1}] ({2:N0},{3:N0},{4:N0}x{5:N0})" -f $name,$aid,$r.X,$r.Y,$r.Width,$r.Height)
    $n++
    if ($n -gt 80) { break }
  } catch {}
}
Write-Host "printed=$n"

# specifically search 简体 char
$jian = [string]([char]0x7B80) + [string]([char]0x4F53)
Write-Host "looking for $jian"
foreach ($a in $all) {
  try {
    $name = $a.Current.Name
    if (-not $name) { continue }
    if ($name.Contains($jian) -or $name.Contains("Chinese")) {
      $r = $a.Current.BoundingRectangle
      Write-Host ("HIT name=[{0}] ({1:N0},{2:N0},{3:N0}x{4:N0})" -f $name,$r.X,$r.Y,$r.Width,$r.Height)
    }
  } catch {}
}
