# Compiles the editor DLL's sources (editor\src) and common\ with zig's clang, several at a time, only what changed
# (tools\incremental.ps1). Called by editor\build.cmd, which has set FLAGS in the environment.
# Writes the object lists build\editor\objs.rsp (DLL) and common.rsp (the static library).
param([string]$Zig = "zig")
$ErrorActionPreference = "Stop"
Set-Location (Split-Path -Parent (Split-Path -Parent $PSScriptRoot))
. ".\tools\incremental.ps1"

$outDir = "build\editor\obj"
$items = New-Object System.Collections.ArrayList
foreach ($group in @(@{ Folder = "editor\src"; List = "objs.rsp" }, @{ Folder = "common"; List = "common.rsp" })) {
    $objs = New-Object System.Collections.ArrayList
    foreach ($f in Get-ChildItem -Path $group.Folder -Recurse -Filter *.cpp) {
        $obj = "$outDir\" + ($f.FullName.Substring($root.Length + 1) -replace '\.cpp$', '.o')
        [void]$objs.Add($obj.Replace("\", "/"))
        [void]$items.Add([pscustomobject]@{ Source = $f.FullName; Object = $obj; Command = "$Zig clang $env:FLAGS" })
    }
    Set-Content -Path ("build\editor\" + $group.List) -Value $objs -Encoding ascii
}
if ((Invoke-IncrementalCompile $items $outDir "$Zig`n$env:FLAGS") -ne 0) { exit 1 }
exit 0
