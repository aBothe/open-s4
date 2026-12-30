# Starts the game with the freshly built S4Rebuild.exe and waits for a log line (default: the main menu).
#   -KeepRunning   leave the game running for further scripts; call Stop-Game and Restore-Config
#                  (common.ps1) or mission.ps1 / seedrun.ps1 afterwards
#   -Shot name     screenshot into build\test
#   -Map file      start this map without the menus: an absolute path, or one relative to the game's Map folder
#                  ("Campaign\roman01.map"); wait for "starting the game".
# Backs up Config\*.cfg first (build\test\cfgbak_HHmmss); restores it when it closes the game itself.
param(
    [string]$WaitFor = "main menu state created",
    [int]$TimeoutSec = 10,   # menu path (main menu); the direct env-var loads pass -TimeoutSec 5
    [string]$Shot = "",
    [string]$Map = "",
    [switch]$KeepRunning
)
$ErrorActionPreference = "Stop"
. "$PSScriptRoot\common.ps1"
if (Test-GameRunning) { Write-Output "the game is running - not starting a test"; exit 2 }

$bak = Backup-Config
# a virus scan can hold the copy of the last run for a moment
foreach ($try in 1..20) {
    try { Copy-Item "$Repo\build\S4Rebuild.exe" $Exe -Force; break }
    catch { if ($try -eq 20) { throw }; Start-Sleep -Milliseconds 500 }
}
if (Test-Path $Log) { Remove-Item $Log }

$env:S4REBUILD_QUIET = "1"   # fatal errors go to the log only (no message box to confirm)
$launch = @{ FilePath = "$Exe\S4Rebuild.exe"; WorkingDirectory = $Exe }
if ($Map) { $launch.ArgumentList = "`"$Map`"" }
Start-Process @launch
New-Item -ItemType Directory -Force "$Repo\build\test" | Out-Null; Set-Content -Path "$Repo\build\test\session.txt" -Value (Get-Date)
$start = Get-Date
$found = $false
while (((Get-Date) - $start).TotalSeconds -lt $TimeoutSec) {
    Start-Sleep -Milliseconds 300
    if ((Count-LogLines $WaitFor) -gt 0) { $found = $true; break }
}
Write-Output ("wait for '" + $WaitFor + "': " + $(if ($found) { "seen" } else { "TIMEOUT" }))
Start-Sleep -Milliseconds 800
Save-Screenshot $Shot
if (-not $KeepRunning) {
    Stop-Game
    Copy-Item "$bak\*.cfg" "$Game\Config" -Force
    Write-Output "config restored from $bak"
    if (Test-Path $Log) { Get-Content $Log }
}
