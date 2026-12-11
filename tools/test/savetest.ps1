# Quick save test: start a mission, press ctrl+S after a few seconds, copy Save\QuickSave.exe to
# build\test\<Name>.exe and delete it from the game's Save folder again. An existing QuickSave.exe is
# overwritten (the user allowed this). Closes the game and restores the config even when something fails.
#   -Mission romans1 | vikings1 | mayans1   -Original  S4REBUILD=0   -PlaySec  seconds before ctrl+S
# Example: savetest.ps1 -Name saveR; savetest.ps1 -Name saveO -Original
param([string]$Mission = "romans1", [string]$Name = "", [switch]$Original, [int]$PlaySec = 3)
. "$PSScriptRoot\common.ps1"
if (Test-GameRunning) { Write-Output "S4_Main is running - not starting a test"; exit 2 }
if (-not $Name) { $Name = "save-" + $Mission + $(if ($Original) { "-orig" } else { "" }) }
$save = Join-Path $Game "Save\QuickSave.exe"
if (Test-Path $save) { Write-Output "note: $save exists and will be overwritten (allowed by the user's standing instruction)" }
$started = Get-Date
try {
    & "$PSScriptRoot\run.ps1" -KeepRunning -Original:$Original | Select-String "wait for"
    & "$PSScriptRoot\menu.ps1" -Mission $Mission -Original:$Original
    Start-Sleep -Seconds $PlaySec
    & "$PSScriptRoot\input.ps1" -Seq "down:11;key:53;up:11" -WaitMs 3000
} finally {
    Stop-Game
    Restore-Config
    # only a file written by this run is copied and removed; an older QuickSave.exe that the game did
    # not rewrite stays where it is
    if ((Test-Path $save) -and (Get-Item $save).LastWriteTime -ge $started) {
        Copy-Item $save (Join-Path $OutDir "$Name.exe") -Force
        Remove-Item $save
        "saved: $OutDir\$Name.exe ($((Get-Item (Join-Path $OutDir "$Name.exe")).Length) bytes)"
    } else {
        "no new QuickSave.exe written"
    }
}
