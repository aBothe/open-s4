# Shared by the test scripts (dot-source it: . "$PSScriptRoot\common.ps1").
# Paths come from this file's location: tools\test -> repository; the game folder is the nearest folder above it with
# Exe\S4_Main.exe (the repository is Exe\decomp\rebuild in it, a git worktree may lie deeper).
# All output (screenshots, config backups, copied logs) goes to build\test, which git ignores.
$Repo   = (Resolve-Path "$PSScriptRoot\..\..").Path
$Game   = $Repo
while ($Game -and -not (Test-Path "$Game\Exe\S4_Main.exe")) { $Game = Split-Path $Game -Parent }
# S4REBUILD_GAMEDIR: test another installation; with S4REBUILD_EXE=<exe name> another exe in its Exe folder (Gold+)
if ($env:S4REBUILD_GAMEDIR) { $Game = $env:S4REBUILD_GAMEDIR }
if (-not $Game) { throw "no game folder (Exe\S4_Main.exe) above $Repo" }
$Exe    = "$Game\Exe"
$Log    = "$Exe\S4Rebuild.log"
$OutDir = "$Repo\build\test"
# its own output folder, so that Restore-Config never copies the config of one installation into the other
if ($env:S4REBUILD_GAMEDIR) { $OutDir = "$Repo\build\test\other-game" }

if (-not (Test-Path $OutDir)) { New-Item -ItemType Directory $OutDir -Force | Out-Null }

# buttons of the menus (800x600)
$Buttons = @{
    singleplayer = @(630, 254); threeraces = @(440, 170); ok = @(700, 548)
    romans1 = @(297, 164); vikings1 = @(507, 124); mayans1 = @(257, 404)
}

Add-Type -AssemblyName System.Drawing
if (-not ("S4Test.User32" -as [type])) {
    Add-Type @"
using System;
using System.Runtime.InteropServices;
namespace S4Test {
public static class User32 {
    [DllImport("user32.dll")] public static extern bool SetCursorPos(int x, int y);
    [DllImport("user32.dll")] public static extern void mouse_event(uint f, uint dx, uint dy, int d, IntPtr e);
    [DllImport("user32.dll")] public static extern void keybd_event(byte vk, byte scan, uint f, IntPtr e);
    [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
    [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
    [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr h, out uint pid);
    [DllImport("user32.dll")] public static extern uint MapVirtualKey(uint c, uint t);
    [DllImport("user32.dll")] public static extern int GetSystemMetrics(int i);
    [DllImport("user32.dll")] public static extern bool PostMessage(IntPtr h, uint m, IntPtr w, IntPtr l);
}
}
"@
}

# the original game (S4_Main) counts too: no test starts while one is running
function Test-GameRunning { [bool](Get-Process S4_Main*,S4Rebuild* -ErrorAction SilentlyContinue) }

# S4TEST_POSTINPUT=1: clicks and keys are posted to the game's window as messages. The mouse, the keyboard and the focus
# stay with the user; there are no screenshots unless the game is in front anyway.
$PostInput = [bool]$env:S4TEST_POSTINPUT
$script:Pointer = [IntPtr]::Zero

# Fullscreen is borderless: the game's screen (800x600 in the menus) is scaled into the desktop. The scripts keep
# speaking of the game's pixels; this is where its picture lies, from the game's last log line, or $null in a window.
function Get-Picture {
    if (-not (Test-Path $Log)) { return $null }
    $line = Select-String -Path $Log -Pattern 'virtual screen (off|(\d+) x (\d+) shown at (\d+),(\d+) size (\d+) x (\d+))' | Select-Object -Last 1
    if (-not $line -or $line.Matches[0].Groups[1].Value -eq "off") { return $null }
    $n = $line.Matches[0].Groups[2..7] | ForEach-Object { [int]$_.Value }
    @{ Width = $n[0]; Height = $n[1]; Left = $n[2]; Top = $n[3]; ShownWidth = $n[4]; ShownHeight = $n[5] }
}
function Send-Posted([uint32]$Message, [int]$W, [IntPtr]$L) {
    $p = Get-Process S4Rebuild* -ErrorAction SilentlyContinue | Select-Object -First 1
    if ($p) { [void][S4Test.User32]::PostMessage($p.MainWindowHandle, $Message, [IntPtr]$W, $L) }
}
function Move-Pointer([int]$X, [int]$Y) {
    $p = Get-Picture
    if ($p) {   # the middle of the game's pixel on the desktop
        $X = $p.Left + [math]::Floor((2 * $X + 1) * $p.ShownWidth / (2 * $p.Width))
        $Y = $p.Top + [math]::Floor((2 * $Y + 1) * $p.ShownHeight / (2 * $p.Height))
    }
    if (-not $PostInput) { [S4Test.User32]::SetCursorPos($X, $Y) | Out-Null; return }
    $script:Pointer = [IntPtr](($Y -shl 16) -bor $X)
    Send-Posted 0x200 0 $script:Pointer
}
function Set-Button([string]$Button, [bool]$Down) {
    if (-not $PostInput) {
        $flag = if ($Button -eq "right") { 8 } else { 2 }
        if (-not $Down) { $flag *= 2 }
        [S4Test.User32]::mouse_event($flag, 0, 0, 0, [IntPtr]::Zero); return
    }
    $message = if ($Button -eq "right") { 0x204 } else { 0x201 }
    if (-not $Down) { $message++ }
    Send-Posted $message $(if ($Down) { if ($Button -eq "right") { 2 } else { 1 } } else { 0 }) $script:Pointer
}
function Set-Key([byte]$Key, [bool]$Down) {
    $scan = [byte][S4Test.User32]::MapVirtualKey($Key, 0)
    if (-not $PostInput) { [S4Test.User32]::keybd_event($Key, $scan, $(if ($Down) { 0 } else { 2 }), [IntPtr]::Zero); return }
    $l = 1 -bor ([int64]$scan -shl 16)
    if (-not $Down) { $l = $l -bor 0xC0000000L }
    Send-Posted $(if ($Down) { 0x100 } else { 0x101 }) $Key ([IntPtr][int]($l -band 0x7FFFFFFF))
}

# The running game, brought to the front. Exits the calling script when the game is not running or not in front, so
# that no click or key ever reaches the user's own windows.
function Get-GameProcess {
    $p = Get-Process S4Rebuild* -ErrorAction SilentlyContinue |
        Where-Object { -not $_.HasExited -and $_.MainWindowHandle -ne 0 } | Select-Object -First 1
    if (-not $p) { Write-Host "S4Rebuild is not running"; exit 2 }
    if ($PostInput) { return $p }
    [S4Test.User32]::SetForegroundWindow($p.MainWindowHandle) | Out-Null
    Start-Sleep -Milliseconds 200
    $front = [S4Test.User32]::GetForegroundWindow()
    [uint32]$owner = 0
    [S4Test.User32]::GetWindowThreadProcessId($front, [ref]$owner) | Out-Null
    if ($owner -ne $p.Id) { Write-Host "the game window is not in front: no input sent"; exit 3 }
    $p
}

# Screenshot of the whole screen to build\test\<name>. The size is read on every call
# (System.Windows.Forms.Screen keeps the size of its first use, e.g. the 800x600 menu).
function Save-Screenshot([string]$Name) {
    if (-not $Name) { return }
    # the whole screen is captured, so only while the game is in front: never the user's desktop
    [uint32]$owner = 0
    [S4Test.User32]::GetWindowThreadProcessId([S4Test.User32]::GetForegroundWindow(), [ref]$owner) | Out-Null
    $front = Get-Process -Id $owner -ErrorAction SilentlyContinue
    if (-not $front -or $front.ProcessName -notlike "S4Rebuild*") { Write-Host "the game window is not in front: no screenshot"; return }
    $w = [S4Test.User32]::GetSystemMetrics(0); $h = [S4Test.User32]::GetSystemMetrics(1)
    $bmp = New-Object System.Drawing.Bitmap $w, $h
    $g = [System.Drawing.Graphics]::FromImage($bmp)
    $g.CopyFromScreen(0, 0, 0, 0, (New-Object System.Drawing.Size $w, $h))
    $p = Get-Picture
    if ($p) {   # the picture alone, in the game's size, so that positions read from it can be clicked
        $small = New-Object System.Drawing.Bitmap $p.Width, $p.Height
        $sg = [System.Drawing.Graphics]::FromImage($small)
        $sg.InterpolationMode = "HighQualityBilinear"; $sg.PixelOffsetMode = "Half"
        $to = New-Object System.Drawing.Rectangle 0, 0, $p.Width, $p.Height
        $from = New-Object System.Drawing.Rectangle $p.Left, $p.Top, $p.ShownWidth, $p.ShownHeight
        $sg.DrawImage($bmp, $to, $from, [System.Drawing.GraphicsUnit]::Pixel)
        $sg.Dispose(); $g.Dispose(); $bmp.Dispose()
        $small.Save((Join-Path $OutDir $Name)); $small.Dispose()
        return
    }
    $bmp.Save((Join-Path $OutDir $Name))
    $g.Dispose(); $bmp.Dispose()
}

# Config files: run.ps1 backs them up into build\test\cfgbak_HHmmss; restore the newest backup.
function Backup-Config {
    $bak = Join-Path $OutDir ("cfgbak_" + (Get-Date -Format "HHmmss"))
    New-Item -ItemType Directory $bak -Force | Out-Null
    Copy-Item "$Game\Config\*.cfg" $bak
    $bak
}
function Restore-Config {
    $bak = Get-ChildItem $OutDir -Directory -Filter "cfgbak_*" | Sort-Object LastWriteTime | Select-Object -Last 1
    if ($bak) { Copy-Item "$($bak.FullName)\*.cfg" "$Game\Config" -Force; "config restored from $($bak.Name)" }
}

# Close the game as a user would; kill only as a last resort.
function Stop-Game {
    $p = Get-Process S4Rebuild* -ErrorAction SilentlyContinue
    if (-not $p) { return }
    $p.CloseMainWindow() | Out-Null
    if (-not $p.WaitForExit(20000)) { $p.Kill(); "game killed (did not close within 20 s)" } else { "game closed" }
}

function Count-LogLines([string]$Text) {
    if (Test-Path $Log) { @(Select-String -Path $Log -SimpleMatch $Text).Count } else { 0 }
}
