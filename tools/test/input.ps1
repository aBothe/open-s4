# Sends a sequence of input to the running game, then waits and takes an optional screenshot (build\test\<Shot>).
# -Seq steps, separated by ';':  key:VK (hex)  down:VK / up:VK (hold a key, e.g. "down:11;key:53;up:11" = ctrl+S)  wheel:+120  move:x,y  lclick:x,y  rclick:x,y (short delays)  ldrag:x1,y1,x2,y2  rdrag:x1,y1,x2,y2  sleep:ms
# Example: -Seq "key:1B;wheel:-120;rdrag:700,500,500,400"
param([string]$Seq = "", [string]$Shot = "", [int]$WaitMs = 1500)
$ErrorActionPreference = "Stop"
. "$PSScriptRoot\common.ps1"
Get-GameProcess | Out-Null
foreach ($step in $Seq.Split(';')) {
    if (-not $step) { continue }
    $k, $v = $step.Split(':')
    switch ($k) {
        "key"   { $vk = [byte][Convert]::ToInt32($v, 16); $sc = [byte][S4Test.User32]::MapVirtualKey($vk, 0)
                  [S4Test.User32]::keybd_event($vk, $sc, 0, [IntPtr]::Zero); Start-Sleep -Milliseconds 60
                  [S4Test.User32]::keybd_event($vk, $sc, 2, [IntPtr]::Zero); Start-Sleep -Milliseconds 150 }
        { $_ -in "down", "up" } {
                  $vk = [byte][Convert]::ToInt32($v, 16); $sc = [byte][S4Test.User32]::MapVirtualKey($vk, 0)
                  [S4Test.User32]::keybd_event($vk, $sc, $(if ($k -eq "up") { 2 } else { 0 }), [IntPtr]::Zero); Start-Sleep -Milliseconds 60 }
        "wheel" { [S4Test.User32]::mouse_event(0x800, 0, 0, [int]$v, [IntPtr]::Zero); Start-Sleep -Milliseconds 200 }
        "move"  { $a = $v.Split(','); [S4Test.User32]::SetCursorPos([int]$a[0], [int]$a[1]) | Out-Null; Start-Sleep -Milliseconds 150 }
        { $_ -in "lclick", "rclick" } {
            $a = $v.Split(','); $dn = if ($k -eq "lclick") { 2 } else { 8 }
            [S4Test.User32]::SetCursorPos([int]$a[0], [int]$a[1]) | Out-Null; Start-Sleep -Milliseconds 60
            [S4Test.User32]::mouse_event($dn, 0, 0, 0, [IntPtr]::Zero); Start-Sleep -Milliseconds 60
            [S4Test.User32]::mouse_event($dn * 2, 0, 0, 0, [IntPtr]::Zero); Start-Sleep -Milliseconds 80 }
        "sleep" { Start-Sleep -Milliseconds ([int]$v) }
        { $_ -in "ldrag", "rdrag" } {
            $a = $v.Split(','); $dn = if ($k -eq "ldrag") { 2 } else { 8 }; $up = $dn * 2
            [S4Test.User32]::SetCursorPos([int]$a[0], [int]$a[1]) | Out-Null; Start-Sleep -Milliseconds 150
            [S4Test.User32]::mouse_event($dn, 0, 0, 0, [IntPtr]::Zero); Start-Sleep -Milliseconds 150
            for ($i = 1; $i -le 10; $i++) {
                $x = [int]$a[0] + ([int]$a[2] - [int]$a[0]) * $i / 10; $y = [int]$a[1] + ([int]$a[3] - [int]$a[1]) * $i / 10
                [S4Test.User32]::SetCursorPos($x, $y) | Out-Null; Start-Sleep -Milliseconds 40 }
            Start-Sleep -Milliseconds 150
            [S4Test.User32]::mouse_event($up, 0, 0, 0, [IntPtr]::Zero); Start-Sleep -Milliseconds 200 }
    }
}
Start-Sleep -Milliseconds $WaitMs
Save-Screenshot $Shot
if (-not (Test-GameRunning)) { Write-Output "S4Rebuild is gone" }
