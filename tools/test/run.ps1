# Starts the game with the freshly built DLL and waits for a log line (default: the main menu).
#   -Original      S4REBUILD=0: nothing is hooked, the original code runs (it writes no state lines,
#                  so the script only waits for the process plus a few seconds)
#   -KeepRunning   leave the game running for further scripts; call Stop-Game and Restore-Config
#                  (common.ps1) or mission.ps1 / seedrun.ps1 afterwards
#   -Shot name     screenshot into build\test
#   -Map file      start this map without the menus: an absolute path, or one relative to the game's Map folder
#                  ("Campaign\roman01.map"); wait for "starting the game". The original code ignores it.
# Backs up Config\*.cfg first (build\test\cfgbak_HHmmss); restores it when it closes the game itself.
param(
    [string]$WaitFor = "main menu state created",
    [int]$TimeoutSec = 10,   # menu path (main menu); the direct env-var loads pass -TimeoutSec 5
    [string]$Shot = "",
    [string]$Map = "",
    [switch]$Original,
    [switch]$KeepRunning
)
$ErrorActionPreference = "Stop"
. "$PSScriptRoot\common.ps1"
if (Test-GameRunning) { Write-Output "S4_Main is running - not starting a test"; exit 2 }

$bak = Backup-Config
Copy-Item "$Repo\build\S4Rebuild.dll" $Exe -Force
Copy-Item "$Repo\build\S4Rebuild.exe" $Exe -Force
if (Test-Path $Log) { Remove-Item $Log }
if ($Original) { $env:S4REBUILD = "0" } else { Remove-Item Env:S4REBUILD -ErrorAction SilentlyContinue }

$env:S4REBUILD_QUIET = "1"   # fatal errors go to the log only (no message box to confirm)
$launch = @{ FilePath = "$Exe\S4Rebuild.exe"; WorkingDirectory = $Exe }
if ($Map) { $launch.ArgumentList = "`"$Map`"" }
Start-Process @launch
New-Item -ItemType Directory -Force "$Repo\build\test" | Out-Null; Set-Content -Path "$Repo\build\test\session.txt" -Value (Get-Date)
$start = Get-Date
$found = $false
while (((Get-Date) - $start).TotalSeconds -lt $TimeoutSec) {
    Start-Sleep -Milliseconds 300
    if ($Original) {
        if (Test-GameRunning) { Start-Sleep -Seconds 3; $found = $true; break }
    } elseif ((Count-LogLines $WaitFor) -gt 0) { $found = $true; break }
}
Remove-Item Env:S4REBUILD -ErrorAction SilentlyContinue
Write-Output ("wait for '" + $(if ($Original) { "game process" } else { $WaitFor }) + "': " + $(if ($found) { "seen" } else { "TIMEOUT" }))
Start-Sleep -Milliseconds 800
Save-Screenshot $Shot
if (-not $KeepRunning) {
    Stop-Game
    Copy-Item "$bak\*.cfg" "$Game\Config" -Force
    Write-Output "config restored from $bak"
    if (Test-Path $Log) { Get-Content $Log }
}
