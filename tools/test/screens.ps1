# screens.ps1 [-Name n] - screens no other route reaches: the credits, Romans 1 won by the chat cheats, the end
# statistic, a player's details (scrolled) and back. Screenshots build\test\<Name>-*.png, log build\test\<Name>.log.
# Compare them with a run of the build before the change.
param([string]$Name = "screens")
. "$PSScriptRoot\common.ps1"
if (Test-GameRunning) { Write-Output "the game is already running"; exit 3 }
$video = "$Game\Config\Video.cfg"
$videoSaved = Get-Content $video -Raw
(Get-Content $video) -replace '^(\s*ShowVideos\s*=\s*)1', '${1}0' | Set-Content $video -Encoding ascii
function Step($x, $y, $wait, $shot) { & "$PSScriptRoot\click.ps1" -X $x -Y $y -WaitMs $wait -Shot "$Name-$shot.png" | Out-String }
try {
    & "$PSScriptRoot\run.ps1" -KeepRunning -Shot 2 | Out-Null
    Start-Sleep -Seconds 1
    Step 630 429 6000 "credits"
    & "$PSScriptRoot\input.ps1" -Seq "key:1B" -WaitMs 1500 -Shot "$Name-menu.png" | Out-String
    & "$PSScriptRoot\menu.ps1" -Mission romans1 | Out-String
    # in the chat: !incubation2, then !win
    $cheats = "key:0D;down:10;key:31;up:10;key:49;key:4E;key:43;key:55;key:42;key:41;key:54;key:49;key:4F;key:4E;key:32;key:0D;sleep:500;key:0D;down:10;key:31;up:10;key:57;key:49;key:4E;key:0D"
    & "$PSScriptRoot\input.ps1" -Seq $cheats -WaitMs 2000 | Out-String
    Step 58 437 5000 "statistic"
    Step 185 234 3000 "details"
    Step 659 452 1000 "scrolled"
    Step 533 550 2000 "back"
    Step 612 545 3000 "after"
}
finally {
    Stop-Game
    Restore-Config | Out-Null
    Set-Content $video $videoSaved -NoNewline -Encoding ascii
    Copy-Item $Log "$OutDir\$Name.log" -Force
}
