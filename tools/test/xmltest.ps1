# Runs the XML parser self-test of the test build (main\test\io\XmlParserTest.cpp; build first with
# "build.cmd test" and copy the DLL to Exe\S4Rebuild.dll). The game only has to start: the test runs before the
# main menu. Prints the failed checks and the summary line; the whole log is kept as build\test\<name>.log.
#   -Original   skips every XML hook, so the original code parses; compare the "xml dump" lines of both runs
param([string]$Name = "xmltest", [switch]$Original)
. "$PSScriptRoot\common.ps1"
if (Test-GameRunning) { Write-Output "S4_Main is running - not starting a test"; exit 2 }
try {
    $env:S4REBUILD_XMLTEST = "1"
    if ($Original) {
        $names = Select-String -Path "$PSScriptRoot\..\..\main\src\dllmain.cpp" -Pattern '"([^"]*)"\},' |
            ForEach-Object { $_.Matches[0].Groups[1].Value } |
            Where-Object { $_ -match 'xml|TextLineReader|COwnedObjectList|CUnnamedVptr' }
        $env:S4REBUILD_SKIP = $names -join ','
    }
    & "$PSScriptRoot\run.ps1" | Out-Null
} finally {
    Remove-Item Env:S4REBUILD_XMLTEST, Env:S4REBUILD_SKIP -ErrorAction SilentlyContinue
}
if (-not (Test-Path $Log)) { Write-Output "no log"; exit 1 }
Copy-Item $Log (Join-Path $OutDir "$Name.log") -Force
Get-Content $Log | Select-String "xml test FAIL|xml test: |0xC0000005| rebuilt functions installed" | ForEach-Object Line
if (-not (Get-Content $Log | Select-String "xml test: \d+ checks, 0 failed")) { exit 1 }
