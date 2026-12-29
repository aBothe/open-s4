# The vendored XML parser (with its C interface) and the sound output (miniaudio), called by build.cmd.
# Their objects are kept in a folder of the user, outside the working tree, so a new worktree or clone does not compile
# them again: zig's own cache does not find them from another path. The folder's name is a hash of the zig version, the
# flags and the contents of the sources and headers. It reads XMLFLAGS and LDFLAGS from the environment (build.cmd).
param([Parameter(Mandatory)][string]$Zig)
$ErrorActionPreference = "Stop"
Set-Location (Split-Path $PSScriptRoot -Parent)

$xml = "dependencies\advxmlparser-1.1.4"
$zigVersion = (cmd /c "$Zig version") -join " "

function Get-Key([string[]]$Files, [string]$Flags) {
    $text = "$zigVersion|$Flags"
    $sha = [System.Security.Cryptography.SHA256]::Create()
    # not Get-FileHash: started from PowerShell 7 (the nightly workflow), Windows PowerShell cannot load it
    foreach ($file in ($Files | Sort-Object)) {
        $content = [IO.File]::ReadAllBytes((Resolve-Path -LiteralPath $file).ProviderPath)
        $text += "|$file=" + [BitConverter]::ToString($sha.ComputeHash($content)).Replace("-", "")
    }
    $bytes = $sha.ComputeHash([System.Text.Encoding]::UTF8.GetBytes($text))
    return (-join ($bytes | ForEach-Object { $_.ToString("x2") })).Substring(0, 24)
}

# Copies the objects from the cache, or compiles them (source -> object, "cc" or "c++") and puts them there.
function Build-Cached([string]$Name, [string]$Key, [object[]]$Units, [string]$Flags) {
    $cache = Join-Path $env:LOCALAPPDATA "S4Rebuild\objects\$Name-$Key"
    $cached = @($Units | ForEach-Object { Join-Path $cache (Split-Path $_.Object -Leaf) })
    $missing = @($cached | Where-Object { -not (Test-Path -LiteralPath $_) })
    foreach ($unit in $Units) { New-Item -ItemType Directory -Force (Split-Path $unit.Object) | Out-Null }
    if ($missing.Count -eq 0) {
        for ($i = 0; $i -lt $Units.Count; $i++) { Copy-Item -LiteralPath $cached[$i] -Destination $Units[$i].Object -Force }
        Write-Host "${Name}: from the object cache"
        return
    }
    foreach ($unit in $Units) {
        cmd /c "$Zig $($unit.Compiler) $Flags -c $($unit.Source) -o $($unit.Object)"
        if ($LASTEXITCODE -ne 0) { throw "$Name failed to compile: $($unit.Source)" }
    }
    New-Item -ItemType Directory -Force $cache | Out-Null
    for ($i = 0; $i -lt $Units.Count; $i++) {
        # under a temporary name first, so a build running at the same time never reads half an object
        $temporary = "$($cached[$i]).$PID"
        Copy-Item -LiteralPath $Units[$i].Object -Destination $temporary -Force
        Move-Item -LiteralPath $temporary -Destination $cached[$i] -Force
    }
}

function New-Unit($Source, $Object, $Compiler) { [pscustomobject]@{ Source = $Source; Object = $Object; Compiler = $Compiler } }

$xmlSources = @("$xml\src\Elements.cpp", "$xml\src\Reader.cpp", "$xml\src\Utils.cpp", "$xml\src\Writer.cpp", "$xml\bridge\AdvXmlBridge.cpp")
$xmlInputs = @(Get-ChildItem "$xml\src", "$xml\bridge" -File | ForEach-Object { Resolve-Path -Relative $_.FullName }) + ".\main\src\io\xml\AdvXmlBridge.h"
$xmlUnits = $xmlSources | ForEach-Object { New-Unit $_ ("build\xml\" + [IO.Path]::GetFileNameWithoutExtension($_) + ".o") "c++" }
Build-Cached "xml" (Get-Key $xmlInputs $env:XMLFLAGS) $xmlUnits $env:XMLFLAGS

# the GNU ABI as well; the launcher links it too (it tries the sound device)
$mixerFlags = "$env:LDFLAGS -O2 -g0 -w -I dependencies\miniaudio"
$mixerInputs = @(Get-ChildItem "main\src\engine\audio" -Filter "Mixer*" -File | ForEach-Object { Resolve-Path -Relative $_.FullName }) + ".\dependencies\miniaudio\miniaudio.h"
Build-Cached "mixer" (Get-Key $mixerInputs $mixerFlags) @(New-Unit "main\src\engine\audio\Mixer.c" "build\audio\Mixer.o" "cc") $mixerFlags
