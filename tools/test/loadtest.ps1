# Load test: put a save of build\test (from savetest.ps1) into Save\ as S4RLoadTest.exe, start the game,
# "Load Game" -> single player saves -> first entry -> OK, screenshots of both lists and of the loaded
# game (<Name>-type.png, <Name>-list.png, <Name>-game.png) and the log (<Name>.log), then close the game
# and remove the save again.
# Stops if Save\S4RLoadTest.exe exists already. With -Original or -FixedWaits (for runs with S4REBUILD_SKIP
# of these states) the clicks use fixed waits.
#   -DeleteBeforeOk  remove the save after it was chosen, to test the error path of the loader
#   -Save saveR   the file build\test\<Save>.exe   -PlaySec  seconds in the loaded game before the screenshot
param([string]$Save = "saveR", [string]$Name = "", [switch]$Original, [switch]$FixedWaits, [switch]$DeleteBeforeOk, [int]$PlaySec = 4,
      [switch]$FreeMaps, [int]$Row = 1)   # -Row n: the n-th entry of the list (1 = top; rows are 20 px apart from y 120)   # -FreeMaps: single player (Free Maps) saves, the map icon on the load-type screen instead of the campaign soldiers
. "$PSScriptRoot\common.ps1"
if (Test-GameRunning) { Write-Output "S4_Main is running - not starting a test"; exit 2 }
if (-not $Name) { $Name = "load" + $(if ($Original) { "-orig" } else { "" }) }
$src = Join-Path $OutDir "$Save.exe"
if (-not (Test-Path $src)) { Write-Output "$src not found (make one with savetest.ps1)"; exit 2 }
$dst = Join-Path $Game "Save\S4RLoadTest.exe"
if (Test-Path $dst) { Write-Output "$dst exists - not overwriting it"; exit 2 }
Copy-Item $src $dst
function Step($x, $y, $waitFor, $shot) {
    if ($Original -or $FixedWaits -or -not $waitFor) { & "$PSScriptRoot\click.ps1" -X $x -Y $y -WaitMs 500 -Shot $shot | Out-Null }
    else { & "$PSScriptRoot\click.ps1" -X $x -Y $y -WaitFor $waitFor -Shot $shot | Select-String "TIMEOUT" }
}
try {
    & "$PSScriptRoot\run.ps1" -KeepRunning -Original:$Original | Select-String "wait for"
    Step 630 394 "load type state created" "$Name-type.png"     # "Load Game"
    if ($FreeMaps) { Step 360 345 "load game state created" "$Name-list.png" }   # Free Maps saves (single player)
    else           { Step 555 190 "load game state created" "$Name-list.png" }   # campaign saves
    Step 360 (120 + 20 * ($Row - 1)) "" ""                     # the entry in row $Row
    if ($DeleteBeforeOk) { Remove-Item $dst }                  # OK on a save that is gone: "could not be opened"
    & "$PSScriptRoot\click.ps1" -X 700 -Y 548 -WaitMs ($PlaySec * 1000) -Shot "$Name-game.png" | Out-Null  # OK
} finally {
    Stop-Game
    Restore-Config
    Remove-Item $dst -ErrorAction SilentlyContinue
    if (Test-Path $Log) {
        Copy-Item $Log (Join-Path $OutDir "$Name.log") -Force   # with S4REBUILD_TRACESEED: the seed lines
        Get-Content $Log | Select-String "load|loading|save|installed"
    }
}
