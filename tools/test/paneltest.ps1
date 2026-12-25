# Panel test: load build\test\<Save>.exe (as loadtest.ps1 does), then click through the left in-game panel
# (main tabs, sub tabs, statistics, goods, settler, vehicle and trade panels, options and save dialogs) and
# close each one again. One screenshot per step: build\test\panel-NN.png (panel-orig-NN.png with -Original).
# Waits about 0.5 s between clicks (-WaitMs). Closes the game and restores Config\*.cfg in any case; removes
# its copy of the save from Save\ again. The log is copied to build\test\panel.log (panel-orig.log).
# Before every click the game window must be in front and no new 0xC0000005 may be in the log; otherwise the
# walk stops (a click on another window would act on that window, e.g. the editor).
# Safety: the clicks never hit a quit button, a save slot or a save/overwrite button, and no file is deleted
# except the test copy Save\S4RLoadTest.exe.
#   -Save w4       the file build\test\<Save>.exe (from savetest.ps1)
#   -FreeMaps      single player (Free Maps) saves: the map icon on the load-type screen
#   -Row n         the n-th entry of the save list (1 = top)
#   -Discover      load the save, take one screenshot (panel-00.png) and stop: to read the panel positions
#   -Probe "x,y;x,y"  clicks at these positions instead of the walk (a discovery run)
param([string]$Save = "w4", [switch]$Original, [switch]$FreeMaps, [int]$Row = 1, [int]$PlaySec = 4,
      [int]$WaitMs = 500, [switch]$Discover, [string]$Probe = "")
. "$PSScriptRoot\common.ps1"
if (Test-GameRunning) { Write-Output "S4_Main is running - not starting a test"; exit 2 }
$prefix = if ($Original) { "panel-orig-" } else { "panel-" }
$logName = if ($Original) { "panel-orig.log" } else { "panel.log" }
$src = Join-Path $OutDir "$Save.exe"
if (-not (Test-Path $src)) { Write-Output "$src not found (make one with savetest.ps1)"; exit 2 }
$dst = Join-Path $Game "Save\S4RLoadTest.exe"
if (Test-Path $dst) { Write-Output "$dst exists - not overwriting it"; exit 2 }

Add-Type @"
using System;
using System.Runtime.InteropServices;
namespace S4Test {
public static class Fg {
    [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
}
}
"@

Copy-Item $src $dst
$script:Step = 0
$script:Crash0 = 0

# the game must be in front and alive; otherwise the walk stops before the click
function Assert-GameInFront([string]$Before) {
    $p = Get-Process S4_Main -ErrorAction SilentlyContinue
    if (-not $p) { throw "game process gone $Before" }
    [S4Test.User32]::SetForegroundWindow($p.MainWindowHandle) | Out-Null
    Start-Sleep -Milliseconds 200
    if ([S4Test.Fg]::GetForegroundWindow().ToInt64() -ne $p.MainWindowHandle.ToInt64()) {
        throw "game window not in front $Before - no click sent"
    }
    if ((Count-LogLines "CRASH exception 0xC0000005") -gt $script:Crash0) { throw "access violation logged $Before" }
}
# one click; with -WaitFor (load screens) the test waits for that log line in the built DLL run
function Click([int]$X, [int]$Y, [string]$Shot, [string]$WaitFor = "") {
    Assert-GameInFront "before the click at $X,$Y ($Shot)"
    if ($WaitFor -and -not $Original) {
        & "$PSScriptRoot\click.ps1" -X $X -Y $Y -WaitFor $WaitFor -Shot $Shot | Select-String "TIMEOUT"
    } else {
        & "$PSScriptRoot\click.ps1" -X $X -Y $Y -WaitMs $WaitMs -Shot $Shot | Out-Null
    }
}
# one numbered step of the panel walk: a click, then panel-NN.png
function Panel([int]$X, [int]$Y, [string]$Label) {
    $script:Step++
    $shot = "{0}{1:D2}.png" -f $prefix, $script:Step
    if ($X -lt 0) {   # X -1: the Escape key (closes the open menu or dialog)
        Assert-GameInFront "before Escape (step $($script:Step))"
        & "$PSScriptRoot\click.ps1" -Key esc -WaitMs $WaitMs -Shot $shot | Out-Null
    } else { Click $X $Y $shot }
    "step {0:D2}: {1} ({2},{3}) -> {4}" -f $script:Step, $Label, $X, $Y, $shot
}

# the panel walk (1280x1024 in-game screen): x,y,label. Never clicked: the Extras icon 176,228 (quit, asks
# "This will end the game"), the quit confirmation thumbs, the Escape key (it opens the quit confirmation),
# the options fields (resolution, engines: they change Config) and the save list entries and buttons (they
# overwrite saves). The statistics tab (170,190) is last: the rebuilt DLL crashes there (see the report).
$PanelSteps = @(
    @(28, 190, "build tab"),        @(25, 230, "build group 1"), @(62, 230, "build group 2"),
    @(100, 230, "build group 3"),   @(138, 230, "build group 4"), @(176, 230, "build group 5 (military)"),
    @(75, 190, "settlers tab"),     @(20, 230, "settlers sub 1"), @(62, 230, "settlers sub 2"),
    @(100, 230, "settlers sub 3"),  @(138, 230, "settlers sub 4"), @(176, 230, "settlers sub 5"),
    @(122, 190, "production tab"),  @(20, 230, "production sub 1"), @(62, 230, "production sub 2"),
    @(100, 230, "production sub 3"), @(138, 230, "production sub 4"), @(176, 230, "production sub 5 (goods)"),
    @(20, 62, "extras (save list)"), @(120, 228, "extras: swap players view"), @(20, 62, "extras closed again?"),
    @(20, 20, "options"),           @(20, 20, "options closed again?"),
    @(170, 190, "statistics tab"),  @(28, 230, "statistics sub 1"), @(100, 230, "statistics sub 2"), @(170, 230, "statistics sub 3")
)
if ($Probe) { $PanelSteps = @($Probe -split ';' | ForEach-Object { $a = $_ -split ','; , @([int]$a[0], [int]$a[1], "probe") }) }

try {
    & "$PSScriptRoot\run.ps1" -KeepRunning -Original:$Original | Select-String "wait for"
    Click 630 394 "$($prefix)type.png" "load type state created"       # "Load Game"
    if ($FreeMaps) { Click 360 345 "$($prefix)list.png" "load game state created" }
    else           { Click 555 190 "$($prefix)list.png" "load game state created" }
    Click 360 (120 + 20 * ($Row - 1)) ""                                # the save in row $Row
    $script:Crash0 = Count-LogLines "CRASH exception 0xC0000005"
    & "$PSScriptRoot\click.ps1" -X 700 -Y 548 -WaitMs ($PlaySec * 1000) | Out-Null   # OK: the game starts
    Save-Screenshot "$($prefix)00.png"
    if ($Discover) { "discover: $($prefix)00.png taken, no panel clicks" }
    else {
        foreach ($p in $PanelSteps) { Panel $p[0] $p[1] $p[2] }
    }
} catch {
    "STOPPED: $($_.Exception.Message)"
} finally {
    Stop-Game
    Restore-Config
    Remove-Item $dst -ErrorAction SilentlyContinue
    if (Test-Path $Log) {
        Copy-Item $Log (Join-Path $OutDir $logName) -Force
        "log copied to $(Join-Path $OutDir $logName)"
        "0xC0000005 lines: $(Count-LogLines 'CRASH exception 0xC0000005')"
    }
}
