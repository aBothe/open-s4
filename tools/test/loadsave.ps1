# Instant load of a save: starts the game with S4REBUILD_LOAD=<name>, which loads Save\<name>.exe at the start (SaveLoader.cpp),
# without any menu clicks. Waits for the load line of the log, plays -PlaySec seconds, takes a screenshot (build\test\<Shot>)
# and closes the game. The save is read in place (it is not copied, changed or removed).
#   -Save  the save's name as the load list gives it (the file Save\<Save>.exe), default 0-trade-test
#   -Shot  screenshot name in build\test (default loadsave.png), -PlaySec seconds in the loaded game (default 3)
#   -Original  start the original game (S4REBUILD=0): the variable is then ignored by the game
param([string]$Save = "0-trade-test", [string]$Shot = "loadsave.png", [int]$PlaySec = 3, [switch]$Original)
$ErrorActionPreference = "Stop"
. "$PSScriptRoot\common.ps1"
if (Test-GameRunning) { Write-Output "S4_Main is running - not starting a test"; exit 2 }
$savePath = Join-Path $Game "Save\$Save.exe"   # not $save: PowerShell names ignore case and would overwrite -Save
if (-not (Test-Path $savePath)) { Write-Output "$savePath not found"; exit 2 }
$env:S4REBUILD_LOAD = $Save
try {
    & "$PSScriptRoot\run.ps1" -KeepRunning -Original:$Original -WaitFor "S4REBUILD_LOAD" -TimeoutSec 5 | Out-Null
    Start-Sleep -Seconds $PlaySec
    Save-Screenshot $Shot
} finally {
    Remove-Item Env:S4REBUILD_LOAD -ErrorAction SilentlyContinue
    Stop-Game | Out-Null
    Restore-Config | Out-Null
}
if (Test-Path $Log) { Select-String -Path $Log -Pattern "S4REBUILD_LOAD|loading|CRASH|main loop left|installed" | ForEach-Object { $_.Line } }
