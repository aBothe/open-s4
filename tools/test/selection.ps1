# Mouse test of the in-game input handlers (CInputProcessor) on romans1 1: box select, store and recall a
# group, move order, building select, working area markers, building placement, demolish. Each stage takes
# a screenshot build\test\selection-<n>-<stage>.png: look at them, the script only checks that the game
# stays alive and leaves its main loop normally.
#   -Skip   hook names as in kHooks (src\dllmain.cpp), comma-separated: the original code runs for them
# The click positions are for the in-game screen size 1280x1024 and the camera at the mission start.
param([string]$Skip = "")
. "$PSScriptRoot\common.ps1"
if (Test-GameRunning) { Write-Output "S4_Main is running - not starting a test"; exit 2 }

# stage name, input.ps1 sequence
$Stages = @(
    @("box-select",   "ldrag:215,400,560,710"),
    @("group-move",   "down:11;key:31;up:11;rclick:800,650;sleep:1500"),
    @("group-recall", "key:31"),
    @("building",     "lclick:925,215"),
    @("work-area",    "lclick:32,352"),
    @("site-scan",    "lclick:760,330;sleep:200;lclick:27,192;sleep:200;lclick:66,288;sleep:200;move:800,750;sleep:500"),
    @("place",        "lclick:800,750;sleep:500;rclick:600,850;sleep:300;lclick:800,750"),
    @("demolish",     "lclick:178,268;sleep:400;lclick:43,485;sleep:800")
)

$failed = ""
$env:S4REBUILD_MAP = "1,1"
if ($Skip) { $env:S4REBUILD_SKIP = $Skip }
try {
    & "$PSScriptRoot\run.ps1" -KeepRunning -WaitFor "S4REBUILD_MAP: briefing OK sent" -TimeoutSec 5 | Select-String "wait for"
    Start-Sleep -Seconds 3
    $n = 0
    foreach ($s in $Stages) {
        $n++
        if (-not (Test-GameRunning)) { $failed = "the game is gone before stage $($s[0])"; break }
        & "$PSScriptRoot\input.ps1" -Seq $s[1] -Shot "selection-$n-$($s[0]).png" -WaitMs 500
    }
    if (-not $failed -and -not (Test-GameRunning)) { $failed = "the game is gone after the last stage" }
} finally {
    Stop-Game
    Restore-Config
    Remove-Item Env:S4REBUILD_MAP, Env:S4REBUILD_SKIP -ErrorAction SilentlyContinue
}
if ($Skip) { Select-String -Path $Log -Pattern "left out" | ForEach-Object { ($_.Line -split "=")[0] } }
if (-not $failed -and (Count-LogLines "main loop left, normal exit") -eq 0) { $failed = "no normal exit of the main loop" }
if ($failed) { Write-Output "selection: FAILED - $failed"; exit 1 }
"selection: passed ($($Stages.Count) stages; check build\test\selection-*.png)"
