# Starts a map and records the mouse buttons and keys pressed while the game window is in front, until the game is
# closed. Writes build\test\<Name>.txt (ms since "starting the game", event, x, y) and a screenshot <Name>-<n>.png
# about 0.8 s after each button release. The mouse wheel is not recorded. Restores the config afterwards.
#   record-map.ps1 -Map "Map\User\2-building-test.map" -Name priest
param([string]$Map = "Map\User\2-building-test.map", [string]$Name = "record")
$ErrorActionPreference = "Stop"
. "$PSScriptRoot\common.ps1"
if (Test-GameRunning) { Write-Output "S4_Main is running - not starting a test"; exit 2 }
if (-not ("S4Test.Recorder" -as [type])) {
    Add-Type @"
using System;
using System.Runtime.InteropServices;
namespace S4Test {
public static class Recorder {
    public struct Point { public int X, Y; }
    [DllImport("user32.dll")] public static extern short GetAsyncKeyState(int vk);
    [DllImport("user32.dll")] public static extern bool GetCursorPos(out Point p);
    [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
    [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
}
}
"@
}

$env:S4REBUILD_MAP = $Map
try {
    & "$PSScriptRoot\run.ps1" -KeepRunning -WaitFor "starting the game" -TimeoutSec 5
    $gamePid = (Get-Process S4_Main -ErrorAction SilentlyContinue).Id
    $file = Join-Path $OutDir "$Name.txt"
    Set-Content $file "# map $Map" -Encoding ascii
    $clock = [System.Diagnostics.Stopwatch]::StartNew()
    $down = @{}; $due = @(); $shots = @(); $point = New-Object S4Test.Recorder+Point
    while (Test-GameRunning) {
        $owner = [uint32]0
        [S4Test.Recorder]::GetWindowThreadProcessId([S4Test.Recorder]::GetForegroundWindow(), [ref]$owner) | Out-Null
        if ($owner -eq $gamePid) {
            foreach ($vk in 1..254) {
                if ($vk -ge 160 -and $vk -le 165) { continue }   # left/right copies of shift, ctrl, alt
                $pressed = ([S4Test.Recorder]::GetAsyncKeyState($vk) -band 0x8000) -ne 0
                if ($pressed -eq [bool]$down[$vk]) { continue }
                $down[$vk] = $pressed
                [S4Test.Recorder]::GetCursorPos([ref]$point) | Out-Null
                $kind = if ($vk -eq 1) { "left" } elseif ($vk -eq 2) { "right" } elseif ($vk -eq 4) { "middle" } else { "key{0:X2}" -f $vk }
                $edge = if ($pressed) { "down" } else { "up" }
                Add-Content $file ("{0} {1}-{2} {3} {4}" -f $clock.ElapsedMilliseconds, $kind, $edge, $point.X, $point.Y)
                if ($vk -le 4 -and -not $pressed) { $due += $clock.ElapsedMilliseconds + 800 }
            }
        }
        if ($due.Count -and $clock.ElapsedMilliseconds -ge $due[0]) {
            # kept in memory and saved at the end, so that the polling is not held up
            $w = [S4Test.User32]::GetSystemMetrics(0); $h = [S4Test.User32]::GetSystemMetrics(1)
            $bmp = New-Object System.Drawing.Bitmap $w, $h
            $g = [System.Drawing.Graphics]::FromImage($bmp)
            $g.CopyFromScreen(0, 0, 0, 0, (New-Object System.Drawing.Size $w, $h)); $g.Dispose()
            $shots += $bmp
            $due = @($due | Select-Object -Skip 1)
        }
        Start-Sleep -Milliseconds 10
    }
    for ($i = 0; $i -lt $shots.Count; $i++) { $shots[$i].Save((Join-Path $OutDir "$Name-$($i + 1).png")) }
    Write-Output "recorded $((Get-Content $file).Count - 1) events, $($shots.Count) screenshots: $file"
} finally {
    Remove-Item Env:S4REBUILD_MAP -ErrorAction SilentlyContinue
    if (-not (Test-GameRunning)) { Restore-Config }
}
