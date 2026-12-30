# Records the mouse clicks and key presses of the person playing while the game runs, with time stamps and the
# cursor position (screen and client coordinates of the game window). Polls every 10 ms; stops when S4Rebuild exits.
#   -Out  the log file (default build\test\record.log)
# Output lines: "<seconds since start> <event> x=<screen x> y=<screen y> cx=<client x> cy=<client y>"
param([string]$Out = "")
. "$PSScriptRoot\common.ps1"
if (-not $Out) { $Out = Join-Path $OutDir "record.log" }

Add-Type -Namespace S4Rec -Name Native -MemberDefinition @'
[System.Runtime.InteropServices.DllImport("user32.dll")] public static extern short GetAsyncKeyState(int vKey);
[System.Runtime.InteropServices.DllImport("user32.dll")] public static extern bool GetCursorPos(out POINT p);
[System.Runtime.InteropServices.DllImport("user32.dll")] public static extern bool ScreenToClient(IntPtr hWnd, ref POINT p);
[System.Runtime.InteropServices.DllImport("user32.dll")] public static extern IntPtr FindWindow(string cls, string title);
[System.Runtime.InteropServices.DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
[System.Runtime.InteropServices.StructLayout(System.Runtime.InteropServices.LayoutKind.Sequential)] public struct POINT { public int X; public int Y; }
'@

$names = @{ 0x01 = "lclick"; 0x02 = "rclick"; 0x04 = "mclick"; 0x0D = "enter"; 0x1B = "esc"; 0x20 = "space"; 0x09 = "tab" }
$watch = @(0x01, 0x02, 0x04, 0x0D, 0x1B, 0x20, 0x09)
$prev = @{}
foreach ($k in $watch) { $prev[$k] = $false }

$start = [Diagnostics.Stopwatch]::StartNew()
"# recording started, play; close the game to stop" | Out-File -FilePath $Out -Encoding utf8
while ($true) {
    $proc = Get-Process S4Rebuild -ErrorAction SilentlyContinue
    if (-not $proc) { break }
    $hwnd = $proc | Select-Object -First 1 | ForEach-Object { $_.MainWindowHandle }
    $pt = New-Object S4Rec.Native+POINT
    [void][S4Rec.Native]::GetCursorPos([ref]$pt)
    $cp = $pt
    if ($hwnd -ne [IntPtr]::Zero) { [void][S4Rec.Native]::ScreenToClient($hwnd, [ref]$cp) }
    foreach ($k in $watch) {
        $down = ([S4Rec.Native]::GetAsyncKeyState($k) -band 0x8000) -ne 0
        if ($down -and -not $prev[$k]) {
            $t = "{0:N2}" -f ($start.Elapsed.TotalSeconds)
            "$t $($names[$k]) x=$($pt.X) y=$($pt.Y) cx=$($cp.X) cy=$($cp.Y)" | Out-File -FilePath $Out -Append -Encoding utf8
        }
        $prev[$k] = $down
    }
    Start-Sleep -Milliseconds 10
}
"$("{0:N2}" -f ($start.Elapsed.TotalSeconds)) game closed, recording stopped" | Out-File -FilePath $Out -Append -Encoding utf8

