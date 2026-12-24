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
# Settings on the Random Maps screen (empty or 0 = leave the screen's value):
#   -Number n    6 digits (the screen showed the last one as 0), typed into "Random Number" (the generator's seed; the same number and settings give the same map,
#                also in the original)
#   -Size k      clicks on the right arrow of "Map Size"; a negative k clicks the left arrow
#   -Mirror k    clicks on the right arrow of "Mirror Axis" (from None)
#   -Land k      clicks on the right arrow of "Land Mass"; a negative k clicks the left arrow
#   -Minerals k  the same for "Mineral Resources"
#   -MapKey k    a map code, pasted with the button next to the treasure chest; it carries all the settings, so it
#                replaces the ones above. The clipboard's text is put back afterwards.
#   -ScreenShot name   screenshot of the Random Maps screen before OK
param([string]$Shot = "random-map.png", [ValidatePattern('^(\d{6})?$')][string]$Number = "", [int]$Mirror = 0, [int]$Land = 0, [int]$Minerals = 0,
      [string]$ScreenShot = "", [string]$MapKey = "", [int]$Size = 0)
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
    if ($Number) {
        Click 240 250 300    # the "Random Number" field
        # backspaces and deletes remove the old number wherever the click put the cursor, then the new digits (virtual key codes, hex)
        $keys = @("key:23") + @("key:08") * 12 + @("key:2E") * 12 + @($Number.ToCharArray() | ForEach-Object { "key:{0:X2}" -f [int]$_ })
        & "$PSScriptRoot\input.ps1" -Seq ($keys -join ";") | Out-Null
        Start-Sleep -Milliseconds 300
    }
    for ($i = 0; $i -lt [math]::Abs($Size); $i++) { Click $(if ($Size -gt 0) { 327 } else { 154 }) 156 300 }
    for ($i = 0; $i -lt $Mirror; $i++) { Click 327 204 300 }
    for ($i = 0; $i -lt [math]::Abs($Land); $i++) { Click $(if ($Land -gt 0) { 541 } else { 366 }) 157 300 }
    for ($i = 0; $i -lt [math]::Abs($Minerals); $i++) { Click $(if ($Minerals -gt 0) { 540 } else { 366 }) 202 300 }
    if ($MapKey) {
        $clip = Get-Clipboard -Raw
        Set-Clipboard -Value $MapKey
        try { Click 300 318 700 } finally { if ($clip) { Set-Clipboard -Value $clip } }
    }
    if ($ScreenShot) { Save-Screenshot $ScreenShot }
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
# The game log (run.ps1 starts it empty) decides the result: a fatal exception is a
# failure even when the window closed, and so is a game that did not exit normally.
$fatal = Count-LogLines "CRASH exception 0xC0000005"
if ($fatal -gt 0) { throw "the game crashed: $fatal fatal exception(s) (0xC0000005) in $Log" }
if ((Count-LogLines "normal exit") -eq 0) { throw "the game did not exit normally: no 'normal exit' in $Log" }
"random map: no fatal exception, normal exit"
