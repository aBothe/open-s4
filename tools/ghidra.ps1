# usage: ghidra.ps1 <script> <log> [args...]   (headless, read-only, no analysis; project decomp\S4.gpr)
# JAVA_HOME and GHIDRA_HOME override the default install locations.
param([string]$Script, [string]$Log, [Parameter(ValueFromRemainingArguments=$true)][string[]]$Rest)
if (-not $env:JAVA_HOME) { $env:JAVA_HOME = "A:\Programs\jdk-27.0.1.1" }
$env:PATH = "$env:JAVA_HOME\bin;$env:PATH"
$ghidra = if ($env:GHIDRA_HOME) { $env:GHIDRA_HOME } else { "A:\Programs\ghidra_12.2_PUBLIC" }
$s = Split-Path $MyInvocation.MyCommand.Path
$decomp = Resolve-Path "$s\..\.."
& "$ghidra\support\analyzeHeadless.bat" "$decomp" S4 -process S4_Main.exe -noanalysis -readOnly -scriptPath "$s\gscripts" -postScript $Script @Rest *> $Log
Select-String -Path $Log -Pattern "\.java> |ERROR|Exception" | Select-Object -Last 15 | ForEach-Object Line
& "$s\clean-ghidra-leftovers.ps1"
