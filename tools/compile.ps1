# Compiles every .cpp under main\src (and main\test with -Tests 1) with zig's clang, several at a time (one per
# processor). Called by build.cmd, which passes the zig command and has set CXXFLAGS in the environment.
#   -Zig    the zig command, e.g. "zig" or "python -m ziglang"
#   -Tests  1 also compiles main\test
# Incremental: each compilation writes a dependency file (clang -MD) listing the source and every header it used.
# An object is reused when it is newer than all of those, and the compiler and flags are the same as when it was
# built (kept in build\main\obj\flags.txt; a change of either rebuilds everything).
# Objects mirror the source tree: main\src\addons\CAddOn.cpp becomes build\main\obj\main\src\addons\CAddOn.o, so
# sources with the same file name in different folders do not collide.
# Writes the list of all objects, one per line, to build\objs.rsp (a response file for the link: a long list does
# not fit into a cmd variable).
# Exit code 1 if a compilation failed; the output of every compilation goes to the console.
param([string]$Zig = "zig", [int]$Tests = 0)
$ErrorActionPreference = "Stop"
Set-Location (Split-Path -Parent $PSScriptRoot)
$root = (Get-Location).Path

$files = @(Get-ChildItem -Path "main\src" -Recurse -Filter *.cpp | ForEach-Object { $_.FullName })
if ($Tests -eq 1) { $files += @(Get-ChildItem -Path "main\test" -Recurse -Filter *.cpp | ForEach-Object { $_.FullName }) }

$flags = $env:CXXFLAGS
$cFlags = $env:CFLAGS
$files += @(Get-ChildItem -Path "dependencies\lua-3.2.1\src" -Recurse -Filter *.c | ForEach-Object { $_.FullName })
$outDir = "build\main\obj"
if (-not (Test-Path $outDir)) { New-Item -ItemType Directory -Path $outDir | Out-Null }

# The commit of this build, included by CStateMainMenu.cpp.
& "$PSScriptRoot\gen_build_info.ps1" -OutDir (Join-Path $root "build\generated")

# A different compiler or flag set invalidates every object.
$stampPath = Join-Path $outDir "flags.txt"
$stamp = "$Zig`n$flags`n$cFlags"
$oldStamp = if (Test-Path $stampPath) { [IO.File]::ReadAllText((Join-Path $root $stampPath)) } else { "" }
if ($oldStamp -ne $stamp) {
    Get-ChildItem -Path $outDir -Include *.o, *.d -Recurse | Remove-Item -Force
    [IO.File]::WriteAllText((Join-Path $root $stampPath), $stamp)
}

# The paths a clang depfile lists after its "target:" token. Line continuations are joined; "\ " is a space in a path.
function Read-DepFile([string]$path) {
    $full = if ([IO.Path]::IsPathRooted($path)) { $path } else { Join-Path $root $path }
    $text = [IO.File]::ReadAllText($full) -replace '\\\r?\n', ' '
    $tokens = @([regex]::Split($text, '(?<!\\)\s+') | Where-Object { $_ -ne '' })
    if ($tokens.Count -gt 0 -and $tokens[0].EndsWith(':')) { $tokens = $tokens[1..($tokens.Count - 1)] }
    return @($tokens | ForEach-Object { $_ -replace '\\ ', ' ' })
}

# True when the object exists and no file it was compiled from is newer than it. The .NET file calls are used
# because Get-Item and Test-Path cost milliseconds each, and a depfile lists a hundred headers or more.
function Test-ObjectCurrent([string]$obj) {
    $objPath = Join-Path $root $obj
    $depPath = "$objPath.d"
    if (-not ([IO.File]::Exists($objPath) -and [IO.File]::Exists($depPath))) { return $false }
    $built = [IO.File]::GetLastWriteTimeUtc($objPath)
    foreach ($d in (Read-DepFile $depPath)) {
        $dPath = if ([IO.Path]::IsPathRooted($d)) { $d } else { Join-Path $root $d }
        if (-not [IO.File]::Exists($dPath)) { return $false }
        if ([IO.File]::GetLastWriteTimeUtc($dPath) -gt $built) { return $false }
    }
    return $true
}

$max = [Math]::Max(1, [Environment]::ProcessorCount)
$running = New-Object System.Collections.ArrayList
$objs = New-Object System.Collections.ArrayList
$failed = New-Object System.Collections.ArrayList
$skipped = 0

foreach ($f in $files) {
    $rel = $f.Substring($root.Length + 1)
    # The object mirrors the source's folder: main\src\addons\CAddOn.cpp -> build\main\obj\main\src\addons\CAddOn.o
    $obj = "$outDir\" + ($rel -replace '\.c(pp)?$', '.o')
    [void]$objs.Add($obj)
    if (Test-ObjectCurrent $obj) { $skipped++; continue }
    $objDir = Split-Path -Parent $obj
    if (-not (Test-Path $objDir)) { New-Item -ItemType Directory -Path $objDir | Out-Null }
    # Remove the old object first: a failed compilation must not leave it looking current.
    Remove-Item -LiteralPath $obj, "$obj.d" -Force -ErrorAction SilentlyContinue
    while (@($running | Where-Object { -not $_.Process.HasExited }).Count -ge $max) { Start-Sleep -Milliseconds 30 }
    # The test sources get the test switches and their include folder here, not in the flags, so main\src objects are
    # the same in both builds and switching between them recompiles nothing.
    $extra = if ($rel.StartsWith("main\test\")) { " -DS4R_TESTS -I main\test" } else { "" }
    # Not part of the flags stamp: a new commit recompiles only the file that includes the generated header.
    $extra += " -I build\generated"
    $use = if ($rel.EndsWith(".c")) { $cFlags } else { $flags }
    $cmd = "$Zig clang $use$extra -MD -MF `"$obj.d`" -c `"$f`" -o `"$obj`""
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
Write-Output ("compiled " + $running.Count + ", up to date " + $skipped)
if ($failed.Count -gt 0) {
    Write-Output "compilation failed:"
    $failed | ForEach-Object { Write-Output "  $_" }
    exit 1
}
Set-Content -Path "build\objs.rsp" -Value $objs -Encoding ascii
exit 0
