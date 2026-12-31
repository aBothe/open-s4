# lobby.ps1 [-Name n] - the LAN lobby as far as one PC gets: the Connect screen, hosting, the map settings (sort
# headers, custom maps, random map), the game settings (selectors, chat) and the ready button. A game needs a second
# player, so none is started. Screenshots build\test\<Name>-*.png, log build\test\<Name>.log. The first time a build
# hosts, Windows asks a firewall question that a person has to answer.
param([string]$Name = "lobby")
. "$PSScriptRoot\common.ps1"
if (Test-GameRunning) { Write-Output "the game is already running"; exit 3 }
$video = "$Game\Config\Video.cfg"
$videoSaved = Get-Content $video -Raw
(Get-Content $video) -replace '^(\s*ShowVideos\s*=\s*)1', '${1}0' | Set-Content $video -Encoding ascii
function Step($x, $y, $wait, $shot) {
    $file = if ($shot) { "$Name-$shot.png" } else { "" }
    & "$PSScriptRoot\click.ps1" -X $x -Y $y -WaitMs $wait -Shot $file | Out-Null
}
function Keys($sequence, $shot) { & "$PSScriptRoot\input.ps1" -Seq $sequence -WaitMs 800 -Shot "$Name-$shot.png" | Out-Null }
try {
    & "$PSScriptRoot\run.ps1" -KeepRunning | Out-Null
    Step 630 288 2000 ""                  # main menu: Multiplayer
    Step 610 170 3000 "connect"           # LAN
    Step 610 545 3000 "maps"              # Create
    Keys "lclick:265,113;sleep:400;lclick:420,113;sleep:400;lclick:462,113;sleep:400;lclick:609,325;sleep:400;lclick:609,170" "sorted"
    Step 690 330 2000 "custom"
    Step 690 275 2000 "random"
    foreach ($point in @(@(328,156), @(328,201), @(540,156), @(540,201), @(362,243))) { Step $point[0] $point[1] 700 "" }
    Step 700 545 4000 "settings-random"   # confirm: game settings
    Step 532 550 3000 ""                  # back to the map settings
    Step 690 218 2000 ""                  # multiplayer maps
    Step 700 545 4000 "settings"
    Keys "lclick:385,390;sleep:400;lclick:492,390;sleep:400;lclick:598,390;sleep:400;lclick:703,390;sleep:400;lclick:411,516;sleep:300;key:41;key:42;key:0D" "chat"
    Step 612 548 2000 "ready"
}
finally {
    Stop-Game
    Restore-Config | Out-Null
    Set-Content $video $videoSaved -NoNewline -Encoding ascii
    Copy-Item $Log "$OutDir\$Name.log" -Force
}
Select-String "$OutDir\$Name.log" -Pattern "CRASH|normal exit|random map parameters state|game setup dialog" | ForEach-Object Line
