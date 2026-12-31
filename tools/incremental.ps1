# The incremental, parallel compilation that tools\compile.ps1 (game) and editor\tools\compile.ps1 share.
# Dot-sourced; the caller's current directory is the repository root.
# Each compilation writes a dependency file (clang -MD) listing the source and every header it used. An object is reused
# when it is newer than all of those, and the compiler and flags are the same as when it was built (kept in
# <OutDir>\flags.txt; a change of either rebuilds everything).
$root = (Get-Location).Path

# Items: objects with Source (full path), Object (relative path) and Command (the compile command without -MD, -c, -o).
# Returns the number of failures after printing what was compiled.
function Invoke-IncrementalCompile($Items, [string]$OutDir, [string]$Stamp) {
    if (-not (Test-Path $OutDir)) { New-Item -ItemType Directory -Path $OutDir | Out-Null }

    # A different compiler or flag set invalidates every object.
    $stampPath = Join-Path $OutDir "flags.txt"
    $oldStamp = if (Test-Path $stampPath) { [IO.File]::ReadAllText((Join-Path $root $stampPath)) } else { "" }
    if ($oldStamp -ne $Stamp) {
        Get-ChildItem -Path $OutDir -Include *.o, *.d -Recurse | Remove-Item -Force
        [IO.File]::WriteAllText((Join-Path $root $stampPath), $Stamp)
    }

    # The paths a clang depfile lists after its "target:" token. Line continuations are joined; "\ " is a space in a path.
    # Plain string calls: this runs for every object, and a regex split with a pipeline per path took half a minute.
    $separators = [char[]]" `t`r`n"
    $escapedSpace = [string][char]1
    function Read-DepFile([string]$path) {
        $text = [IO.File]::ReadAllText($path).Replace("\`r`n", " ").Replace("\`n", " ").Replace("\ ", $escapedSpace)
        return $text.Split($separators, [StringSplitOptions]::RemoveEmptyEntries)
    }

    # The write time of each dependency, asked for once: most headers are listed by many objects. A missing file counts as
    # newer than everything.
    $writeTimes = New-Object 'System.Collections.Generic.Dictionary[string,datetime]' ([StringComparer]::OrdinalIgnoreCase)

    # True when the object exists and no file it was compiled from is newer than it. The .NET file calls are used
    # because Get-Item and Test-Path cost milliseconds each, and a depfile lists a hundred headers or more.
    function Test-ObjectCurrent([string]$obj) {
        $objPath = Join-Path $root $obj
        $depPath = "$objPath.d"
        if (-not ([IO.File]::Exists($objPath) -and [IO.File]::Exists($depPath))) { return $false }
        $built = [IO.File]::GetLastWriteTimeUtc($objPath)
        $first = $true
        foreach ($token in (Read-DepFile $depPath)) {
            if ($first) { $first = $false; if ($token.EndsWith(':')) { continue } }
            $time = [datetime]::MinValue
            if (-not $writeTimes.TryGetValue($token, [ref]$time)) {
                $path = [IO.Path]::Combine($root, $token.Replace($escapedSpace, " "))
                $time = if ([IO.File]::Exists($path)) { [IO.File]::GetLastWriteTimeUtc($path) } else { [datetime]::MaxValue }
                $writeTimes[$token] = $time
            }
            if ($time -gt $built) { return $false }
        }
        return $true
    }

    $max = [Math]::Max(1, [Environment]::ProcessorCount)
    $running = New-Object System.Collections.ArrayList
    $failed = New-Object System.Collections.ArrayList
    $skipped = 0
    foreach ($item in $Items) {
        $obj = $item.Object
        if (Test-ObjectCurrent $obj) { $skipped++; continue }
        $objDir = Split-Path -Parent $obj
        if (-not (Test-Path $objDir)) { New-Item -ItemType Directory -Path $objDir | Out-Null }
        # Remove the old object first: a failed compilation must not leave it looking current.
        Remove-Item -LiteralPath $obj, "$obj.d" -Force -ErrorAction SilentlyContinue
        while (@($running | Where-Object { -not $_.Process.HasExited }).Count -ge $max) { Start-Sleep -Milliseconds 30 }
        $cmd = "$($item.Command) -MD -MF `"$obj.d`" -c `"$($item.Source)`" -o `"$obj`""
        $psi = New-Object System.Diagnostics.ProcessStartInfo
        $psi.FileName = "cmd.exe"
        $psi.Arguments = "/d /c " + $cmd
        $psi.UseShellExecute = $false
        $p = [System.Diagnostics.Process]::Start($psi)
        $p.PriorityClass = [System.Diagnostics.ProcessPriorityClass]::Idle
        [void]$running.Add([pscustomobject]@{ Process = $p; File = $item.Source })
    }
    foreach ($r in $running) {
        $r.Process.WaitForExit()
        if ($r.Process.ExitCode -ne 0) { [void]$failed.Add($r.File) }
    }
    Write-Host ("compiled " + $running.Count + ", up to date " + $skipped)
    if ($failed.Count -gt 0) {
        Write-Host "compilation failed:"
        $failed | ForEach-Object { Write-Host "  $_" }
    }
    return $failed.Count
}
