# Random map (recorded by the user): from the main menu to a generated 512x512 random map in the game.
# The clicks, in the order the user made them:
#   main menu: Single Player (630,254)
#   Single Player: the map preview (540,420) opens the Map Settings screen
#   Map Settings: the "?" icon (690,270) opens the Random Maps screen (it has no caption or tooltip)
#   Random Maps: OK (613,548) generates the map and opens the Game Settings screen
#   Game Settings: OK (700,548) starts the game
# The menus write no log line that is waited for here, so every click waits a fixed time (the generation of the
# map takes several seconds, hence the long wait after the first OK). The game is closed afterwards.
#   -Shot name   screenshot in the game after the start (build\test\name)
param([string]$Shot = "random-map.png")
$ErrorActionPreference = "Stop"
. "$PSScriptRoot\common.ps1"

function Click([int]$X, [int]$Y, [int]$WaitMs) {
    & "$PSScriptRoot\click.ps1" -X $X -Y $Y -WaitMs $WaitMs | Out-Null
}

& "$PSScriptRoot\run.ps1" -KeepRunning | Out-Null
try {
    Click 630 254 500    # main menu: Single Player
    Click 540 420 500    # Single Player: the map preview -> Map Settings
    Click 690 270 500    # Map Settings: the "?" icon -> Random Maps
    Click 700 548 500   # Random Maps: OK -> Game Settings
    Click 700 548 1500   # Game Settings: OK -> The game starts
    # The start is seen in the log ("script manager initialised", written
    # once the game world exists).
    $started = (Count-LogLines "script manager initialised") -gt 0
    if (-not $started) { throw "the game did not start after two OK clicks on Game Settings" }
    if ($Shot) { Save-Screenshot $Shot }
} finally {
    Stop-Game
    Restore-Config
}
