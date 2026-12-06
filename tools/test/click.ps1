# One click (or Esc) in the running game, then a wait and an optional screenshot (build\test\<Shot>).
#   -WaitFor text  wait until S4Rebuild.log gets a new line with this text (the next screen), then -SettleMs;
#                  without it, wait -WaitMs. Prefer -WaitFor: the original (S4REBUILD=0) is the only case
#                  that needs fixed waits.
param(
    [int]$X = -1,
    [int]$Y = -1,
    [string]$Shot = "",
    [int]$WaitMs = 2500,
    [string]$Key = "",      # "esc" sends the Escape key instead of a click
    [int]$HoldMs = 80,
    [string]$WaitFor = "",
    [int]$SettleMs = 300    # extra wait after that line, until the new screen takes clicks
)
$ErrorActionPreference = "Stop"
. "$PSScriptRoot\common.ps1"
if ($WaitFor) { $before = Count-LogLines $WaitFor }
Get-GameProcess | Out-Null
if ($Key -eq "esc") {
    [S4Test.User32]::keybd_event(0x1B, 1, 0, [IntPtr]::Zero); Start-Sleep -Milliseconds 80
    [S4Test.User32]::keybd_event(0x1B, 1, 2, [IntPtr]::Zero)
} elseif ($X -ge 0) {
    [S4Test.User32]::SetCursorPos($X, $Y) | Out-Null
    Start-Sleep -Milliseconds 100
    [S4Test.User32]::mouse_event(2, 0, 0, 0, [IntPtr]::Zero); Start-Sleep -Milliseconds $HoldMs
    [S4Test.User32]::mouse_event(4, 0, 0, 0, [IntPtr]::Zero)
}
if ($WaitFor) {
    $deadline = (Get-Date).AddSeconds(15)
    while ((Count-LogLines $WaitFor) -le $before -and (Get-Date) -lt $deadline) { Start-Sleep -Milliseconds 100 }
    if ((Count-LogLines $WaitFor) -le $before) { Write-Output "TIMEOUT waiting for '$WaitFor'" }
    Start-Sleep -Milliseconds $SettleMs
} else {
    Start-Sleep -Milliseconds $WaitMs
}
Save-Screenshot $Shot
if (Test-Path $Log) { Get-Content $Log -Tail 4 }
