# Makes a restored build\main\obj usable after a fresh checkout (the nightly workflow's cache).
# tools\compile.ps1 reuses an object only when it is newer than every file it was compiled from, but a checkout and a
# new ziglang install give all files the current time. This gives them an old time again, except the files that differ
# from the commit the objects were built from (build\main\obj\commit.txt, written by the workflow after a build).
# Without that file, or with a commit git does not know, nothing is changed and everything is compiled again.
#   -ZigLib  zig's lib folder (its headers are dependencies too); the cache key must name the zig version
param([string]$ZigLib = "")
$ErrorActionPreference = "Stop"
Set-Location (Split-Path -Parent $PSScriptRoot)
$root = (Get-Location).Path

$stampPath = Join-Path $root "build\main\obj\commit.txt"
if (-not [IO.File]::Exists($stampPath)) { Write-Host "no cached objects"; exit 0 }
$commit = [IO.File]::ReadAllText($stampPath).Trim()
# not through cmd /c: cmd takes the ^ as its escape character
git rev-parse -q --verify "$commit^{commit}" | Out-Null
if ($LASTEXITCODE -ne 0) { Write-Host "cached objects are from the unknown commit $commit"; exit 0 }
# Both sides of a rename are listed; a deleted file makes its objects stale by being missing.
$changed = @(git diff --name-only --no-renames $commit HEAD -- main dependencies)
if ($LASTEXITCODE -ne 0) { throw "git diff failed" }

$old = [datetime]::new(2000, 1, 1, 0, 0, 0, [DateTimeKind]::Utc)
$folders = @("main", "common", "dependencies")
if ($ZigLib) { $folders += $ZigLib }
foreach ($folder in $folders) {
    foreach ($file in (Get-ChildItem -LiteralPath $folder -Recurse -File)) { [IO.File]::SetLastWriteTimeUtc($file.FullName, $old) }
}
$now = [datetime]::UtcNow
foreach ($name in $changed) {
    $path = Join-Path $root $name
    if ([IO.File]::Exists($path)) { [IO.File]::SetLastWriteTimeUtc($path, $now) }
}
Write-Host "cached objects are from $commit; $($changed.Count) source file(s) differ"
exit 0
