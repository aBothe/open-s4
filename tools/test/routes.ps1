# The test routes of the independence work, one after the other: save, load, seed runs on Romans 1 and on the dark test
# map, a random map and the mouse test. S4REBUILD_WATCHMOVED=1 and the wipe (learn mode unless -Wipe 1) are on for every run.
# Stops at the first step whose log has a crash.
#   -Tag name   the logs go to build\test\<name>-<step>.log
#   -Wipe 1     the strict wipe in place of learn mode: a call into unlisted exe or engine DLL code is a crash (0x80000003)
# Passes when there is a "saved:" line, "loading save", a normal exit of every step, no C0000005, no "written at its
# old" line, and the tick 70 lines are those of docs\testing.md. "no new QuickSave.exe written" means the game window
# lost the focus: run again. ShowVideos is off during the runs; Config\Video.cfg is restored afterwards.
param([string]$Tag = "routes", [ValidateSet("learn", "1")][string]$Wipe = "learn")
. "$PSScriptRoot\common.ps1"
if (Test-GameRunning) { Write-Output "S4_Main is running - not starting a test"; exit 2 }
Set-Location $Repo
New-Item -ItemType Directory -Force "$Repo\build\test" | Out-Null

$video = "$Game\Config\Video.cfg"
$keep = "$Repo\build\test\Video.cfg.routes"
Copy-Item $video $keep -Force
(Get-Content $video) -replace '^(\s*ShowVideos\s*=\s*)1', '${1}0' | Set-Content $video -Encoding ascii
$env:S4REBUILD_COUNT = '1'
$env:S4REBUILD_WATCHMOVED = '1'
$env:S4REBUILD_WIPE = $Wipe

function Show-Step($step, $output) {
    Copy-Item $Log "$Repo\build\test\$Tag-$step.log" -Force
    "== $step"
    $output | Select-String 'saved:|no new|tick 70|identical|differ|TIMEOUT|did not start|fail' |
        Select-Object -Last 4 | ForEach-Object { "   $_" }
    Select-String -Path $Log -Pattern 'C0000005|0x80000003|WIPE reached|written at its old|accessed at its old|normal exit|^tick 70|loading save|loading failed' |
        Select-Object -First 6 | ForEach-Object { "   " + $_.Line }
    # one crash is enough: the later steps would only crash again in front of the user
    if (Select-String -Path $Log -Pattern 'C0000005|0x80000003' -Quiet) { $script:crashed = $step; throw "crash in step $step - the rest is not run" }
}

try {
    Show-Step save (.\tools\test\savetest.ps1 -Name "$Tag" *>&1 | Out-String -Stream)
    Show-Step load (.\tools\test\loadtest.ps1 -Save "$Tag" -Name "${Tag}load" *>&1 | Out-String -Stream)
    Show-Step romans (.\tools\test\seedrun.ps1 *>&1 | Out-String -Stream)
    Show-Step dark (.\tools\test\seedrun.ps1 -Map "User\1-dark-test.map" *>&1 | Out-String -Stream)
    try { Show-Step random (.\tools\test\random-map.ps1 *>&1 | Out-String -Stream) } catch { if ($script:crashed) { throw }; "random failed: $_" }
    Show-Step selection (.\tools\test\selection.ps1 *>&1 | Out-String -Stream)
} finally {
    Remove-Item Env:\S4REBUILD_COUNT, Env:\S4REBUILD_WATCHMOVED, Env:\S4REBUILD_WIPE -ErrorAction SilentlyContinue
    Copy-Item $keep $video -Force
}
