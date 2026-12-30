# Simulation check: two short runs of a mission without input, with S4REBUILD_TRACESEED, one with all
# hooks and one with the hooks named in -Skip left out (the original code runs for them). A mission
# without input is deterministic, so the "tick N: seed ..." lines must be identical.
#   -Skip   names of engine DLL hooks (S4REBUILD_SKIP), comma-separated; empty = only one run (-Out). The kHooks entries
#           cannot be left out: the program calls the rebuilt functions directly
#   -Every  ticks between trace lines (default 10), -PlaySec seconds in the mission (keep it short)
# The logs are copied to build\test\seed-<map name>-all.log and seed-<map name>-skip.log.
#   -Map    the map to run, started without the menus: an absolute path, or one relative to the game's Map folder
#   -Menu romans1|vikings1|mayans1  instead of -Map: click into that mission through the main menu (menu.ps1). Checked:
#          the direct and the menu start give identical traces (romans1).
# Example: seedrun.ps1 -Map "Campaign\viking01.map" -Skip "CLogic::Update,CLogic::SpreadLevels"
#          seedrun.ps1 -Map "User\1-dark-test.map"
[CmdletBinding()] # an unknown parameter is an error, not silently the default map
param([string]$Map = "Campaign\roman01.map", [string]$Skip = "", [int]$PlaySec = 5, [int]$Every = 10, [string]$Menu = "")
. "$PSScriptRoot\common.ps1"
if (Test-GameRunning) { Write-Output "the game is running - not starting a test"; exit 2 }
$name = if ($Menu) { $Menu } else { [System.IO.Path]::GetFileNameWithoutExtension($Map) }

function Invoke-SeedRun([string]$SkipList, [string]$Out) {
    $env:S4REBUILD_TRACESEED = "$Every"
    if ($SkipList) { $env:S4REBUILD_SKIP = $SkipList } else { Remove-Item Env:S4REBUILD_SKIP -ErrorAction SilentlyContinue }
    try {
        if ($Menu) {
            & "$PSScriptRoot\run.ps1" -KeepRunning | Out-Null
            & "$PSScriptRoot\menu.ps1" -Mission $Menu
        } else {
            & "$PSScriptRoot\run.ps1" -KeepRunning -Map $Map -WaitFor "starting the game" -TimeoutSec 5 | Out-Null
        }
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

$tag = if ($Menu) { "-menu" } else { "" }
$all = Invoke-SeedRun "" "seed-$name$tag-all.log"
$all | Where-Object { $_ -notlike "tick *" }
if (-not $Skip) { $all | Where-Object { $_ -like "tick *" }; return }
$skipped = Invoke-SeedRun $Skip "seed-$name$tag-skip.log"
$skipped | Where-Object { $_ -notlike "tick *" }
$a = @($all | Where-Object { $_ -like "tick *" }); $b = @($skipped | Where-Object { $_ -like "tick *" })
$n = [Math]::Min($a.Count, $b.Count); $diff = 0
for ($i = 0; $i -lt $n; $i++) { if ($a[$i] -ne $b[$i]) { if ($diff -eq 0) { "first difference:`n  all:  $($a[$i])`n  skip: $($b[$i])" }; $diff++ } }
"$name`: $($a.Count) / $($b.Count) trace lines, $n compared, $diff different" + $(if ($n -and -not $diff) { " - IDENTICAL" } else { "" })
