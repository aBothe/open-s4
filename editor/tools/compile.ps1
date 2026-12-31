# Compiles the editor DLL's sources (editor\src) common\ and expat with zig's clang, several at a time, only what changed
# (tools\incremental.ps1). Called by editor\build.cmd, which has set FLAGS and EXPATFLAGS in the environment.
# Writes the object lists build\editor\objs.rsp (DLL), common.rsp and expat.rsp (the static libraries).
param([string]$Zig = "zig", [string]$Standalone = "")   # nonempty: without the hybrid's EditorDllMain.cpp
$ErrorActionPreference = "Stop"
Set-Location (Split-Path -Parent (Split-Path -Parent $PSScriptRoot))
. ".\tools\incremental.ps1"

$outDir = "build\editor\obj"
$items = New-Object System.Collections.ArrayList
foreach ($group in @(@{ Folder = "editor\src"; List = "objs.rsp" }, @{ Folder = "common"; List = "common.rsp" })) {
    $objs = New-Object System.Collections.ArrayList
    foreach ($f in Get-ChildItem -Path $group.Folder -Recurse -Filter *.cpp) {
        if ($Standalone -and $f.Name -eq "EditorDllMain.cpp") { continue }
        $obj = "$outDir\" + ($f.FullName.Substring($root.Length + 1) -replace '\.cpp$', '.o')
        [void]$objs.Add($obj.Replace("\", "/"))
        [void]$items.Add([pscustomobject]@{ Source = $f.FullName; Object = $obj; Command = "$Zig clang $env:FLAGS" })
    }
    Set-Content -Path ("build\editor\" + $group.List) -Value $objs -Encoding ascii
}

# expat (C); xmltok_impl.c and xmltok_ns.c are parts that xmltok.c includes
$expat = "dependencies\expat-2.11.0"
$objs = New-Object System.Collections.ArrayList
foreach ($f in Get-ChildItem -Path "$expat\lib" -Filter *.c | Where-Object { $_.Name -notin "xmltok_impl.c", "xmltok_ns.c" }) {
    $obj = "$outDir\" + ($f.FullName.Substring($root.Length + 1) -replace '\.c$', '.o')
    [void]$objs.Add($obj.Replace("\", "/"))
    [void]$items.Add([pscustomobject]@{ Source = $f.FullName; Object = $obj; Command = "$Zig clang $env:EXPATFLAGS -I $expat\config -I $expat\lib" })
}
Set-Content -Path "build\editor\expat.rsp" -Value $objs -Encoding ascii
if ((Invoke-IncrementalCompile $items $outDir "$Zig`n$env:FLAGS`n$env:EXPATFLAGS") -ne 0) { exit 1 }
exit 0
