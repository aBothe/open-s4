# One test run: start the game, enter a mission, take screenshots, close the game, restore the config.
#   -Mission romans1 | vikings1 | mayans1
#   -Shots   seconds after the game start, one screenshot each (build\test\<Name>-<sec>.png); keep them short
#   -Original  S4REBUILD=0 (the original code), same clicks and same timing, for comparison
#   -MenuShots also take screenshots of the briefing and the game start
# Example: mission.ps1 -Mission vikings1 -Name vikR; mission.ps1 -Mission vikings1 -Name vikO -Original
param([string]$Mission = "romans1", [string]$Name = "", [int[]]$Shots = @(4), [switch]$Original, [switch]$MenuShots)
. "$PSScriptRoot\common.ps1"
if (Test-GameRunning) { Write-Output "S4_Main is running - not starting a test"; exit 2 }
if (-not $Name) { $Name = $Mission + $(if ($Original) { "-orig" } else { "" }) }
try {
    & "$PSScriptRoot\run.ps1" -KeepRunning -Original:$Original | Select-String "wait for"
    $bs = ""; $ss = ""
    if ($MenuShots) { $bs = "$Name-brief.png"; $ss = "$Name-start.png" }
    & "$PSScriptRoot\menu.ps1" -Mission $Mission -Original:$Original -Brief $bs -Shot $ss
    # time 0 = the map is loaded, about 1.5 s ago in both cases: the rebuild waited 1.5 s after
    # "starting the game"; the original waited 2.5 s after the OK click and loads the map in about 1 s
    $t0 = (Get-Date).AddMilliseconds(-1500)
    foreach ($sec in $Shots) {
        $w = ($t0.AddSeconds($sec) - (Get-Date)).TotalMilliseconds
        if ($w -gt 0) { Start-Sleep -Milliseconds $w }
        Save-Screenshot "$Name-$sec.png"
    }
} finally {
    Stop-Game
    Restore-Config
}
if (Test-Path $Log) {
    Get-Content $Log | Select-String "installed|nothing installed|chosen|loaded, starting|main loop left|FAILED" |
        ForEach-Object { $_.Line }
}
"screenshots: $OutDir\$Name-*.png"
