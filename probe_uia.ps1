$ErrorActionPreference = "Stop"
Add-Type -AssemblyName UIAutomationClient
Add-Type -AssemblyName UIAutomationTypes

$root = [System.Windows.Automation.AutomationElement]::RootElement
$cond = New-Object System.Windows.Automation.PropertyCondition(
  [System.Windows.Automation.AutomationElement]::NameProperty, "简体")
$el = $root.FindFirst([System.Windows.Automation.TreeScope]::Descendants, $cond)
if (-not $el) {
  Write-Host "not found by name 简体, scanning taskbar-like names..."
  $trueCond = [System.Windows.Automation.Condition]::TrueCondition
  $all = $root.FindAll([System.Windows.Automation.TreeScope]::Descendants, $trueCond)
  $n = 0
  foreach ($a in $all) {
    $name = $a.Current.Name
    if ($name -and ($name -match "简体|中文|English|ENG|输入|语言|IME|YIERBUBU|中|英")) {
      $r = $a.Current.BoundingRectangle
      Write-Host ("name=[{0}] type={1} rect=({2},{3},{4},{5})" -f $name, $a.Current.ControlType.ProgrammaticName, $r.X, $r.Y, $r.Width, $r.Height)
      $n++
      if ($n -gt 40) { break }
    }
  }
  Write-Host "done scan count printed=$n"
} else {
  $r = $el.Current.BoundingRectangle
  Write-Host ("FOUND 简体 type={0} rect=({1},{2},{3},{4})" -f $el.Current.ControlType.ProgrammaticName, $r.X, $r.Y, $r.Width, $r.Height)
}
