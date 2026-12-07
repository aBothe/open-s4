# Viking mission 1 (Add On / Wikingerkampagne / 1. Wikingermission): select the battleship at the start and move
# it by right-click, with the clicks of the recording in build\test\clicks.txt. The ship is a walker (game/movement).
# The Add On campaign writes no log lines for its screens, so every click waits a fixed time. The game is closed
# a couple of seconds after the right-click.
#   -Shot n    screenshot in the game after the move (build\test\n)
param([string]$Shot = "")
$ErrorActionPreference = "Stop"
. "$PSScriptRoot\common.ps1"

function Click([int]$X, [int]$Y, [int]$WaitMs) {
    & "$PSScriptRoot\click.ps1" -X $X -Y $Y -WaitMs $WaitMs | Out-Null
}

& "$PSScriptRoot\run.ps1" -KeepRunning | Out-Null
try {
    Click 630 183 1500    # main menu: Add On
    Click 650 170 2000    # Add On: the Vikings icon
    Click 588 138 2500    # Wikingerkampagne: 1. Wikingermission (briefing)
    Click 700 548 3000    # briefing: OK, the mission starts
    Click 296 1021 800    # select the battleship (left click on it)
    # right-click the water point of the recording (the move order)
    & "$PSScriptRoot\input.ps1" -Seq "rdrag:528,1024,528,1024;sleep:2000" | Out-Null
    if ($Shot) { Save-Screenshot $Shot }
} finally {
    Stop-Game
    Restore-Config
}
