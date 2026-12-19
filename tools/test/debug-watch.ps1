# Starts the game (current build\S4Rebuild.dll), attaches cdb and leaves both running, so a crash can be reproduced by hand.
# cdb logs every first-chance access violation (registers, 14 frames), every C++ throw (one line) and the AI event
# handler (0x515490) when its argument is above 0xFFFF. cdb keeps running after each log, so the game still crashes as normal.
#   -Build        run build.cmd first (needs $env:PYTHON, see the s4-rebuild skill)
#   -Stop         stop cdb, close the game and restore Config\*.cfg (use this when done)
#   -LoadSave     S4REBUILD_LOAD path: load a save instead of stopping at the main menu (as cdb-walk.ps1)
param(
    [switch]$Build,
    [switch]$Stop,
    [string]$LoadSave = ""
)
$ErrorActionPreference = "Stop"
. "$PSScriptRoot\common.ps1"

$cdb     = "C:\Program Files (x86)\Windows Kits\10\Debuggers\x86\cdb.exe"
$cmdFile = "$OutDir\debug-watch.cmd"
$cdbOut  = "$OutDir\debug-watch.out"

function Get-CdbProcess { Get-Process cdb -ErrorAction SilentlyContinue | Where-Object { $_.Path -like "*Debuggers*" } }

if ($Stop) {
    Get-CdbProcess | Stop-Process -Force
    Write-Output "cdb stopped"
    Stop-Game
    Restore-Config
    exit 0
}

if ($Build) {
    Push-Location $Repo
    try {
        cmd /c .\build.cmd 2>&1 | Select-Object -Last 3
        if ($LASTEXITCODE -ne 0) { Write-Output "build failed"; exit 1 }
    } finally { Pop-Location }
}

if (Test-GameRunning) { Write-Output "S4_Main is already running; run debug-watch.ps1 -Stop first"; exit 2 }

if ($LoadSave) {
    $env:S4REBUILD_LOAD = $LoadSave
    & "$PSScriptRoot\run.ps1" -KeepRunning -WaitFor "S4REBUILD_LOAD" -TimeoutSec 10
    Remove-Item Env:S4REBUILD_LOAD -ErrorAction SilentlyContinue
} else {
    & "$PSScriptRoot\run.ps1" -KeepRunning -TimeoutSec 15
}
$game = Get-Process S4_Main -ErrorAction SilentlyContinue | Select-Object -First 1
if (-not $game) { Write-Output "game did not start"; exit 3 }

$lines = @(
    'sxe -c ".echo FIRST-CHANCE AV; r; kb 14; gn" av',
    'sxe -c ".echo FIRST-CHANCE CPP-EXCEPTION; gn" eh',
    'bp 00515490 ".if (poi(@esp+4) > 0xffff) { .echo BADB-AI-EVENT-HANDLER; r; kb 10 }; g"',
    'g'
)
Set-Content -Path $cmdFile -Value $lines -Encoding ascii
Get-CdbProcess | Stop-Process -Force -ErrorAction SilentlyContinue
$cdbProc = Start-Process -FilePath $cdb -ArgumentList @("-p", "$($game.Id)", "-cf", "`"$cmdFile`"") `
    -RedirectStandardOutput $cdbOut -PassThru -WindowStyle Hidden
Start-Sleep -Seconds 5
Write-Output ("game pid " + $game.Id + ", cdb pid " + $cdbProc.Id + " (exited: " + $cdbProc.HasExited + ")")
Write-Output "cdb output: $cdbOut"
Write-Output "game log:   $Log"
Write-Output "Stop with: tools\test\debug-watch.ps1 -Stop"
