# Compiles every .cpp under main\src and common (and main\test with -Tests 1) with zig's clang, several at a time (one per
# processor). Called by build.cmd, which passes the zig command and has set CXXFLAGS in the environment.
#   -Zig    the zig command, e.g. "zig" or "python -m ziglang"
#   -Tests  1 also compiles main\test
#   -Checks 1 compiles GameStart.cpp with the table of rebuilt functions (S4R_HOOK_TABLE), to an object of its own
# Incremental (tools\incremental.ps1): each compilation writes a dependency file (clang -MD) listing the source and every header it used.
# An object is reused when it is newer than all of those, and the compiler and flags are the same as when it was
# built (kept in build\main\obj\flags.txt; a change of either rebuilds everything).
# Objects mirror the source tree: main\src\addons\CAddOn.cpp becomes build\main\obj\main\src\addons\CAddOn.o, so
# sources with the same file name in different folders do not collide.
# Writes the list of all objects, one per line, to build\objs.rsp (a response file for the link: a long list does
# not fit into a cmd variable).
# Exit code 1 if a compilation failed; the output of every compilation goes to the console.
param([string]$Zig = "zig", [int]$Tests = 0, [int]$Checks = 0)
$ErrorActionPreference = "Stop"
Set-Location (Split-Path -Parent $PSScriptRoot)
. "$PSScriptRoot\incremental.ps1"

$files = @(Get-ChildItem -Path "main\src", "common" -Recurse -Filter *.cpp | ForEach-Object { $_.FullName })
if ($Tests -eq 1) { $files += @(Get-ChildItem -Path "main\test" -Recurse -Filter *.cpp | ForEach-Object { $_.FullName }) }

$flags = $env:CXXFLAGS
$cFlags = $env:CFLAGS
$files += @(Get-ChildItem -Path "dependencies\lua-3.2.1\src" -Recurse -Filter *.c | ForEach-Object { $_.FullName })
$outDir = "build\main\obj"

# The commit of this build, included by CStateMainMenu.cpp.
& "$PSScriptRoot\gen_build_info.ps1" -OutDir (Join-Path $root "build\generated")

$items = New-Object System.Collections.ArrayList
$objs = New-Object System.Collections.ArrayList
foreach ($f in $files) {
    $rel = $f.Substring($root.Length + 1)
    # The object mirrors the source's folder: main\src\addons\CAddOn.cpp -> build\main\obj\main\src\addons\CAddOn.o
    $obj = "$outDir\" + ($rel -replace '\.c(pp)?$', '.o')
    $table = $Checks -eq 1 -and $rel -eq "main\src\GameStart.cpp"
    if ($table) { $obj = $obj -replace '\.o$', '.checks.o' }
    [void]$objs.Add($obj)
    # The test sources get the test switches and their include folder here, not in the flags, so main\src objects are
    # the same in both builds and switching between them recompiles nothing.
    $extra = if ($rel.StartsWith("main\test\")) { " -DS4R_TESTS -I main\test" } else { "" }
    if ($table) { $extra += " -DS4R_HOOK_TABLE" }
    # Not part of the flags stamp: a new commit recompiles only the file that includes the generated header.
    $extra += " -I build\generated"
    $use = if ($rel.EndsWith(".c")) { $cFlags } else { $flags }
    [void]$items.Add([pscustomobject]@{ Source = $f; Object = $obj; Command = "$Zig clang $use$extra" })
}
if ((Invoke-IncrementalCompile $items $outDir "$Zig`n$flags`n$cFlags") -ne 0) { exit 1 }
Set-Content -Path "build\objs.rsp" -Value $objs -Encoding ascii
exit 0
