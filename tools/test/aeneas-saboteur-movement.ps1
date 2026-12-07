# Records the left and right mouse clicks (screen position, time) of the person playing, until the game log
# reports "starting the game" (the mission is loaded) or the game has closed. Writes build\test\clicks.txt.
#   -Timeout  seconds to wait at most (default 900)
param([int]$Timeout = 900, [switch]$NoMapStop)
$ErrorActionPreference = "Stop"
. "$PSScriptRoot\common.ps1"
Add-Type -Namespace S4Rec -Name Input -MemberDefinition @'
[System.Runtime.InteropServices.DllImport("user32.dll")] public static extern short GetAsyncKeyState(int vKey);
[System.Runtime.InteropServices.DllImport("user32.dll")] public static extern bool GetCursorPos(out POINT p);
[System.Runtime.InteropServices.StructLayout(System.Runtime.InteropServices.LayoutKind.Sequential)] public struct POINT { public int X; public int Y; }
'@
$out = Join-Path $OutDir "clicks.txt"
$logPath = $Log
$logLines0 = if (Test-Path $logPath) { @(Get-Content $logPath).Count } else { 0 }
$start = Get-Date
$prevL = $false; $prevR = $false
Set-Content -Path $out -Value "# click recording started $(Get-Date -Format HH:mm:ss)" -Encoding ascii
while (((Get-Date) - $start).TotalSeconds -lt $Timeout) {
    if (-not (Test-GameRunning)) { Add-Content $out "# game closed"; break }
    if (-not $NoMapStop -and (Test-Path $logPath) -and (@(Get-Content $logPath | Select-Object -Skip $logLines0) -match "starting the game").Count -gt 0) { Add-Content $out "# map loaded: starting the game"; break }
    $p = New-Object S4Rec.Input+POINT
    [void][S4Rec.Input]::GetCursorPos([ref]$p)
    $l = ([S4Rec.Input]::GetAsyncKeyState(1) -band 0x8000) -ne 0
    $r = ([S4Rec.Input]::GetAsyncKeyState(2) -band 0x8000) -ne 0
    if ($l -and -not $prevL) { Add-Content $out ("{0} left {1},{2}" -f (Get-Date -Format HH:mm:ss.fff), $p.X, $p.Y) }
    if ($r -and -not $prevR) { Add-Content $out ("{0} right {1},{2}" -f (Get-Date -Format HH:mm:ss.fff), $p.X, $p.Y) }
    if (-not $l -and $prevL) { Add-Content $out ("{0} left-up {1},{2}" -f (Get-Date -Format HH:mm:ss.fff), $p.X, $p.Y) }
    if (-not $r -and $prevR) { Add-Content $out ("{0} right-up {1},{2}" -f (Get-Date -Format HH:mm:ss.fff), $p.X, $p.Y) }
    $prevL = $l; $prevR = $r
    Start-Sleep -Milliseconds 15
}
Write-Output "recording finished"
