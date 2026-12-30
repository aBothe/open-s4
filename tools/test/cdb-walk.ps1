# Debug run of a save under cdb: starts the game through run.ps1 (which backs up Config\*.cfg), attaches the Windows
# debugger cdb to the running S4Rebuild process, logs every access violation with the registers and the stack, plays
# -PlaySec seconds, closes cdb and the game, and restores the config.
#   -Save     the save's name (Save\<Save>.exe), default 1-walk-test
#   -PlaySec  seconds played after the load, default 8
#   -Cdb      path of cdb.exe, default the Windows Kits x86 debugger
#   -CdbLog   cdb log file, default build\test\cdb-walk.log
#   -Commands extra cdb commands run before "g" (default: none)
param(
    [string]$Save = "1-walk-test",
    [int]$PlaySec = 8,
    [string]$Cdb = "C:\Program Files (x86)\Windows Kits\10\Debuggers\x86\cdb.exe",
    [string]$CdbLog = "",
    [string]$Commands = ""
)
$ErrorActionPreference = "Stop"
. "$PSScriptRoot\common.ps1"
if (Test-GameRunning) { Write-Output "the game is running - not starting a test"; exit 2 }
if (-not (Test-Path $Cdb)) { Write-Output "cdb not found: $Cdb"; exit 2 }
$savePath = Join-Path $Game "Save\$Save.exe"
if (-not (Test-Path $savePath)) { Write-Output "$savePath not found"; exit 2 }
if (-not $CdbLog) { $CdbLog = "$Repo\build\test\cdb-walk.log" }
New-Item -ItemType Directory -Force "$Repo\build\test" | Out-Null
$cmdFile = "$Repo\build\test\cdb-walk.cmd"
# cdb: log every first-chance access violation with the registers and the stack, then continue. Extra commands first.
$cdbLines = @(
    "sxe -c `".echo FIRST-CHANCE AV; r; kb 12; gn`" av",
    "sxe -c `".echo FIRST-CHANCE C++ EXCEPTION OR OTHER; gn`" eh",
    $Commands,
    "g"
) | Where-Object { $_ -ne "" }
Set-Content -Path $cmdFile -Value $cdbLines -Encoding ascii

$env:S4REBUILD_LOAD = $Save
$bak = $null
try {
    & "$PSScriptRoot\run.ps1" -KeepRunning -WaitFor "S4REBUILD_LOAD" -TimeoutSec 5 | Out-Null
    $bak = Get-ChildItem "$Repo\build\test" -Directory -Filter "cfgbak_*" | Sort-Object LastWriteTime | Select-Object -Last 1
    $proc = Get-Process -Name "S4Rebuild" -ErrorAction SilentlyContinue | Select-Object -First 1
    if (-not $proc) { Write-Output "S4Rebuild process not found"; exit 3 }
    Write-Output ("attaching cdb to S4Rebuild pid " + $proc.Id)
    $cdbProc = Start-Process -FilePath $Cdb -ArgumentList @("-logo", "`"$CdbLog`"", "-p", $proc.Id, "-cf", "`"$cmdFile`"", "-QY") -PassThru -WindowStyle Hidden
    Start-Sleep -Seconds $PlaySec
} finally {
    Remove-Item Env:S4REBUILD_LOAD -ErrorAction SilentlyContinue
    if ($cdbProc -and -not $cdbProc.HasExited) { Stop-Process -Id $cdbProc.Id -Force -ErrorAction SilentlyContinue }
    Stop-Game | Out-Null
    Restore-Config | Out-Null
}
Write-Output "cdb log: $CdbLog"
if (Test-Path $CdbLog) { Select-String -Path $CdbLog -Pattern "FIRST-CHANCE|ntdll|S4Rebuild|dll|^ *[0-9a-f]{8} " | Select-Object -First 80 | ForEach-Object { $_.Line } }
