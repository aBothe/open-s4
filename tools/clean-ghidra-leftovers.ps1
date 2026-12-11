# usage: clean-ghidra-leftovers.ps1 [-WhatIf]
# Removes the empty files named 0x<hex> from the repo root. A Ghidra call with a wrong argument order (an address
# passed as the output file of Decomp.java, for example) creates such a file and then fails, which leaves it empty.
# Only zero-byte files are removed; a non-empty file with that name is reported and kept, since it may hold output.
# ghidra.ps1 runs this after every Ghidra run.
param([switch]$WhatIf)
$ErrorActionPreference = "Stop"
$root = Resolve-Path "$PSScriptRoot\.."
$removed = 0
foreach ($f in Get-ChildItem -LiteralPath $root -File -Filter "0x*") {
    if ($f.Name -notmatch '^0x[0-9A-Fa-f]+$') { continue }
    if ($f.Length -ne 0) { Write-Output "kept (not empty): $($f.Name)"; continue }
    if ($WhatIf) { Write-Output "would remove: $($f.Name)"; continue }
    Remove-Item -LiteralPath $f.FullName
    $removed++
}
if (-not $WhatIf) { Write-Output "removed $removed empty Ghidra leftover file(s) from the repo root" }
