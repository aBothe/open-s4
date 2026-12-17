# Simulation check: two short runs of a mission without input, with S4REBUILD_TRACESEED, one with all
# hooks and one with the hooks named in -Skip left out (the original code runs for them). A mission
# without input is deterministic, so the "tick N: seed ..." lines must be identical.
#   -Skip   hook names as in kHooks (src\dllmain.cpp), comma-separated; empty = only one run (-Out)
#   -Every  ticks between trace lines (default 10), -PlaySec seconds in the mission (keep it short)
# The logs are copied to build\test\seed-<Mission>-all.log and seed-<Mission>-skip.log.
# Example: seedrun.ps1 -Mission vikings1 -Skip "CLogic::Update,CLogic::SpreadLevels"
#   -Menu  click into the mission through the main menu (menu.ps1) instead of the default
#          S4REBUILD_MAP (campaign,mission) start. Checked: the fast and the menu traces are identical (romans1 6/6).
param([string]$Mission = "romans1", [string]$Skip = "", [int]$PlaySec = 5, [int]$Every = 10, [switch]$Menu)
$Fast = -not $Menu
. "$PSScriptRoot\common.ps1"
if (Test-GameRunning) { Write-Output "S4_Main is running - not starting a test"; exit 2 }
# S4REBUILD_MAP values: "campaign,mission" of the Three Races menu buttons, or a map file in Map\Campaign (ao_maya1 is
# the add-on's "1. Mayamission"; there is no menu route for it in menu.ps1, so use -Fast for it)
$MissionMap = @{ romans1 = "1,1"; vikings1 = "2,1"; mayans1 = "3,1"; ao_maya1 = "AO_maya1"; dark01 = "dark01"; hunt = "Map\User\0-hunt-test.map"; tutorial12 = "Map\Tutorial\Tutorial12.map"; 'dark-test' = "Map\User\1-dark-test.map"; 'building-test' = "Map\User\2-building-test.map" }

function Invoke-SeedRun([string]$SkipList, [string]$Out) {
    $env:S4REBUILD_TRACESEED = "$Every"
    if ($SkipList) { $env:S4REBUILD_SKIP = $SkipList } else { Remove-Item Env:S4REBUILD_SKIP -ErrorAction SilentlyContinue }
    try {
        if ($Fast) {
            $env:S4REBUILD_MAP = $MissionMap[$Mission]
            & "$PSScriptRoot\run.ps1" -KeepRunning -WaitFor "starting the game" -TimeoutSec 5 | Out-Null
        } else {
            & "$PSScriptRoot\run.ps1" -KeepRunning | Out-Null
            & "$PSScriptRoot\menu.ps1" -Mission $Mission
        }
        Start-Sleep -Seconds $PlaySec
    } finally {
        Stop-Game | Out-Null
        Restore-Config | Out-Null
        Remove-Item Env:S4REBUILD_TRACESEED, Env:S4REBUILD_SKIP, Env:S4REBUILD_MAP -ErrorAction SilentlyContinue
    }
    Copy-Item $Log (Join-Path $OutDir $Out)
    Select-String -Path (Join-Path $OutDir $Out) -Pattern "installed|left out|main loop left" | ForEach-Object { $_.Line }
    # the trace lines without their time stamps
    @(Select-String -Path (Join-Path $OutDir $Out) -Pattern "tick \d+:" | ForEach-Object { $_.Line.Substring(14) })
}

$tag = if ($Fast) { "-fast" } else { "" }
$all = Invoke-SeedRun "" "seed-$Mission$tag-all.log"
$all | Where-Object { $_ -notlike "tick *" }
if (-not $Skip) { $all | Where-Object { $_ -like "tick *" }; return }
$skipped = Invoke-SeedRun $Skip "seed-$Mission$tag-skip.log"
$skipped | Where-Object { $_ -notlike "tick *" }
$a = @($all | Where-Object { $_ -like "tick *" }); $b = @($skipped | Where-Object { $_ -like "tick *" })
$n = [Math]::Min($a.Count, $b.Count); $diff = 0
for ($i = 0; $i -lt $n; $i++) { if ($a[$i] -ne $b[$i]) { if ($diff -eq 0) { "first difference:`n  all:  $($a[$i])`n  skip: $($b[$i])" }; $diff++ } }
"$Mission`: $($a.Count) / $($b.Count) trace lines, $n compared, $diff different" + $(if ($n -and -not $diff) { " - IDENTICAL" } else { "" })
