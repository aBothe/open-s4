# Loads a save directly at the start of the game, through the environment variable S4REBUILD_LOAD=<name>
# (SaveLoader.cpp, S4R_LoadSaveFromEnv): no menus and no clicks. The save must already be in Save\<name>.exe;
# this script only reads it, it does not copy or remove it.
#   -Save name     the save in Save\ without ".exe" (default 5-load-settlers)
#   -Name n        screenshot and log names in build\test (n-game.png, n.log)
#   -PlaySec s     seconds in the loaded game before the screenshot
param([string]$Save = "5-load-settlers", [string]$Name = "envload", [int]$PlaySec = 6)
. "$PSScriptRoot\common.ps1"
if (Test-GameRunning) { Write-Output "the game is running - not starting a test"; exit 2 }
if (-not (Test-Path (Join-Path $Game "Save\$Save.exe"))) { Write-Output "Save\$Save.exe not found"; exit 2 }
try {
    $env:S4REBUILD_LOAD = $Save
    & "$PSScriptRoot\run.ps1" -KeepRunning -WaitFor "loading the save" -TimeoutSec 5 | Select-String "wait for"
    Remove-Item Env:S4REBUILD_LOAD -ErrorAction SilentlyContinue
    Start-Sleep -Seconds $PlaySec
    Save-Screenshot "$Name-game.png"
} finally {
    Remove-Item Env:S4REBUILD_LOAD -ErrorAction SilentlyContinue
    Stop-Game
    Restore-Config
    if (Test-Path $Log) {
        Copy-Item $Log (Join-Path $OutDir "$Name.log") -Force
        Get-Content $Log | Select-String "S4REBUILD_LOAD|load|loading|save|exception|crash|fatal|installed"
    }
}

