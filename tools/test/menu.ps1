# From the main menu into a mission of "The Three Races": Single Player, Three Races, the mission, OK.
#   -Mission romans1 | vikings1 | mayans1
#   -Original  the original code writes no log lines: use fixed waits instead of -WaitFor
#   -Brief / -Shot  screenshots of the briefing / of the game start (build\test). Note: in runs with
#              screenshots in the menus the landscape textures turned pink; leave them out when judging the game.
param([string]$Mission = "romans1", [switch]$Original, [string]$Brief = "", [string]$Shot = "")
. "$PSScriptRoot\common.ps1"
if ((Test-GameRunning) -and -not (Test-Path "$Repo\build\test\session.txt")) { Write-Output "S4_Main is already running and not started by run.ps1 (another session or a player): not sending clicks"; exit 3 }
$m = $Buttons[$Mission]
if (-not $m) { Write-Output "unknown mission '$Mission' (known: romans1, vikings1, mayans1)"; exit 2 }
$steps = @(
    @{ At = $Buttons.singleplayer; WaitFor = "single player state created"; Shot = "" },
    @{ At = $Buttons.threeraces;   WaitFor = "three races campaign state created"; Shot = "" },
    @{ At = $m;                    WaitFor = "briefing state created"; Shot = $Brief },
    @{ At = $Buttons.ok;           WaitFor = "starting the game"; Shot = $Shot }
)
foreach ($s in $steps) {
    if ($Original) {
        & "$PSScriptRoot\click.ps1" -X $s.At[0] -Y $s.At[1] -WaitMs 500 -Shot $s.Shot | Out-Null
    } else {
        $settle = if ($s.WaitFor -eq "starting the game") { 1500 } elseif ($s.Shot) { 800 } else { 300 }
        & "$PSScriptRoot\click.ps1" -X $s.At[0] -Y $s.At[1] -WaitFor $s.WaitFor -SettleMs $settle -Shot $s.Shot |
            Select-String TIMEOUT
    }
}
