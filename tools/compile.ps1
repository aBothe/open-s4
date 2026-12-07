# Compiles every .cpp under main\src (and main\test with -Tests 1) with zig's clang, several at a time (one per
# processor). Called by build.cmd, which passes the zig command and has set CXXFLAGS in the environment.
#   -Zig    the zig command, e.g. "zig" or "python -m ziglang"
#   -Tests  1 also compiles main\test
# Writes the object files to build\main\obj\<name>.o and their list, one per line, to build\objs.rsp (a response
# file for the link: a long list does not fit into a cmd variable).
# Exit code 1 if a compilation failed; the output of every compilation goes to the console.
param([string]$Zig = "zig", [int]$Tests = 0)
$ErrorActionPreference = "Stop"
Set-Location (Split-Path -Parent $PSScriptRoot)

$files = @(Get-ChildItem -Path "main\src" -Recurse -Filter *.cpp | ForEach-Object { $_.FullName })
if ($Tests -eq 1) { $files += @(Get-ChildItem -Path "main\test" -Recurse -Filter *.cpp | ForEach-Object { $_.FullName }) }

$flags = $env:CXXFLAGS
$max = [Math]::Max(1, [Environment]::ProcessorCount)
$running = New-Object System.Collections.ArrayList
$objs = New-Object System.Collections.ArrayList
$failed = New-Object System.Collections.ArrayList

foreach ($f in $files) {
    $name = [IO.Path]::GetFileNameWithoutExtension($f)
    $obj = "build\main\obj\$name.o"
    [void]$objs.Add($obj)
    while (@($running | Where-Object { -not $_.Process.HasExited }).Count -ge $max) { Start-Sleep -Milliseconds 30 }
    $cmd = "$Zig clang $flags -c `"$f`" -o `"$obj`""
    $psi = New-Object System.Diagnostics.ProcessStartInfo
    $psi.FileName = "cmd.exe"
    $psi.Arguments = "/d /c " + $cmd
    $psi.UseShellExecute = $false
    $p = [System.Diagnostics.Process]::Start($psi)
    $p.PriorityClass = [System.Diagnostics.ProcessPriorityClass]::Idle
    [void]$running.Add([pscustomobject]@{ Process = $p; File = $f })
}
foreach ($r in $running) {
    $r.Process.WaitForExit()
    if ($r.Process.ExitCode -ne 0) { [void]$failed.Add($r.File) }
}
if ($failed.Count -gt 0) {
    Write-Output "compilation failed:"
    $failed | ForEach-Object { Write-Output "  $_" }
    exit 1
}
Set-Content -Path "build\objs.rsp" -Value $objs -Encoding ascii
exit 0
