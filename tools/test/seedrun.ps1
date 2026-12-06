# Simulation check: two short runs of a mission without input, with S4REBUILD_TRACESEED, one with all
# hooks and one with the hooks named in -Skip left out (the original code runs for them). A mission
# without input is deterministic, so the "tick N: seed ..." lines must be identical.
#   -Skip   hook names as in kHooks (src\dllmain.cpp), comma-separated; empty = only one run (-Out)
#   -Every  ticks between trace lines (default 10), -PlaySec seconds in the mission (keep it short)
# The logs are copied to build\test\seed-<Mission>-all.log and seed-<Mission>-skip.log.
# Example: seedrun.ps1 -Mission vikings1 -Skip "CLogic::Update,CLogic::SpreadLevels"
param([string]$Mission = "romans1", [string]$Skip = "", [int]$PlaySec = 5, [int]$Every = 10)
. "$PSScriptRoot\common.ps1"
if (Test-GameRunning) { Write-Output "S4_Main is running - not starting a test"; exit 2 }

function Invoke-SeedRun([string]$SkipList, [string]$Out) {
    $env:S4REBUILD_TRACESEED = "$Every"
    if ($SkipList) { $env:S4REBUILD_SKIP = $SkipList } else { Remove-Item Env:S4REBUILD_SKIP -ErrorAction SilentlyContinue }
    try {
        & "$PSScriptRoot\run.ps1" -KeepRunning | Out-Null
        & "$PSScriptRoot\menu.ps1" -Mission $Mission
        Start-Sleep -Seconds $PlaySec
    } finally {
        Stop-Game | Out-Null
        Restore-Config | Out-Null
        Remove-Item Env:S4REBUILD_TRACESEED, Env:S4REBUILD_SKIP -ErrorAction SilentlyContinue
    }
    Copy-Item $Log (Join-Path $OutDir $Out)
    Select-String -Path (Join-Path $OutDir $Out) -Pattern "installed|left out|main loop left" | ForEach-Object { $_.Line }
    # the trace lines without their time stamps
    @(Select-String -Path (Join-Path $OutDir $Out) -Pattern "tick \d+:" | ForEach-Object { $_.Line.Substring(14) })
}

$all = Invoke-SeedRun "" "seed-$Mission-all.log"
$all | Where-Object { $_ -notlike "tick *" }
if (-not $Skip) { $all | Where-Object { $_ -like "tick *" }; return }
$skipped = Invoke-SeedRun $Skip "seed-$Mission-skip.log"
$skipped | Where-Object { $_ -notlike "tick *" }
$a = @($all | Where-Object { $_ -like "tick *" }); $b = @($skipped | Where-Object { $_ -like "tick *" })
$n = [Math]::Min($a.Count, $b.Count); $diff = 0
for ($i = 0; $i -lt $n; $i++) { if ($a[$i] -ne $b[$i]) { if ($diff -eq 0) { "first difference:`n  all:  $($a[$i])`n  skip: $($b[$i])" }; $diff++ } }
"$Mission`: $($a.Count) / $($b.Count) trace lines, $n compared, $diff different" + $(if ($n -and -not $diff) { " - IDENTICAL" } else { "" })
