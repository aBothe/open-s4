# Gives S4Rebuild.exe the process properties of S4_Main.exe, which zig's linker cannot all set: DllCharacteristics 0 (no
# DEP, no dynamic base), a 1 MB stack reserve with 4 KB committed, not large-address-aware, OS and subsystem version 4.0
# (a newer subsystem version changes the window border metrics). Called by build.cmd and CMakeLists.txt after the link.
param([Parameter(Mandatory = $true)][string]$Path)
$ErrorActionPreference = "Stop"

$file = (Resolve-Path $Path).Path
$bytes = [IO.File]::ReadAllBytes($file)
$header = [BitConverter]::ToInt32($bytes, 0x3C)
if ([BitConverter]::ToUInt32($bytes, $header) -ne 0x4550) { throw "$file is no PE file" }
$optional = $header + 24
if ([BitConverter]::ToUInt16($bytes, $optional) -ne 0x10B) { throw "$file is no 32-bit PE file" }

function Set-Word([int]$offset, [uint16]$value) { [BitConverter]::GetBytes($value).CopyTo($bytes, $offset) }
function Set-Dword([int]$offset, [uint32]$value) { [BitConverter]::GetBytes($value).CopyTo($bytes, $offset) }

$characteristics = [BitConverter]::ToUInt16($bytes, $header + 22)
Set-Word ($header + 22) ($characteristics -band 0xFFDF)   # IMAGE_FILE_LARGE_ADDRESS_AWARE
Set-Word ($optional + 40) 4   # operating system version 4.0
Set-Word ($optional + 42) 0
Set-Word ($optional + 48) 4   # subsystem version 4.0
Set-Word ($optional + 50) 0
Set-Dword ($optional + 64) 0  # checksum
Set-Word ($optional + 70) 0   # DllCharacteristics
Set-Dword ($optional + 72) 0x100000   # stack reserve
Set-Dword ($optional + 76) 0x1000     # stack commit
[IO.File]::WriteAllBytes($file, $bytes)
