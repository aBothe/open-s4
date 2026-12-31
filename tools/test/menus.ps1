# menus.ps1 [-Name n] - opens every menu screen below the main menu and goes back: the Add On and Mission CD menus with
# their campaigns, Tutorial, the Load Game lists, Single Player with the Dark Tribe and Free Maps, and at the end the
# briefing of the first Dark Tribe mission. Manual and Tips are left out (they open a browser). Screenshots
# build\test\<Name>-NN.png in the order below, log build\test\<Name>.log.
param([string]$Name = "menus")
. "$PSScriptRoot\common.ps1"
if (Test-GameRunning) { Write-Output "the game is already running"; exit 3 }
$video = "$Game\Config\Video.cfg"
$videoSaved = Get-Content $video -Raw
(Get-Content $video) -replace '^(\s*ShowVideos\s*=\s*)1', '${1}0' | Set-Content $video -Encoding ascii
$script:number = 0
# click a button and take the next screenshot
function Open($x, $y) {
    $script:number++
    & "$PSScriptRoot\click.ps1" -X $x -Y $y -WaitMs 2500 -Shot ("{0}-{1:D2}.png" -f $Name, $script:number) | Out-Null
}
function Back { & "$PSScriptRoot\click.ps1" -X 532 -Y 550 -WaitMs 1800 | Out-Null }
# a screen of the main menu, then each of its buttons and back
function Walk($row, $points) {
    Open 630 $row
    foreach ($point in $points) { Open $point[0] $point[1]; Back }
    Back
}
try {
    & "$PSScriptRoot\run.ps1" -KeepRunning | Out-Null
    Walk 184 @(@(310,165), @(415,165), @(525,165), @(655,165), @(545,420))    # Add On: four campaigns, settlement
    Walk 219 @(@(340,170), @(462,170), @(578,170), @(530,430))                # Mission CD
    Walk 149 @()                                                              # Tutorial
    Walk 394 @(@(470,180), @(560,180), @(360,350), @(590,400))                # Load Game: the four lists
    Walk 254 @(@(640,165), @(540,420))                                        # Single Player: Dark Tribe, Free Maps
    Open 630 254
    Open 640 165
    Open 586 116                                                              # the briefing of mission 1
}
finally {
    Stop-Game
    Restore-Config | Out-Null
    Set-Content $video $videoSaved -NoNewline -Encoding ascii
    Copy-Item $Log "$OutDir\$Name.log" -Force
}
"$($script:number) screenshots: $OutDir\$Name-*.png"
Select-String "$OutDir\$Name.log" -Pattern "CRASH|normal exit|briefing state" | ForEach-Object Line
