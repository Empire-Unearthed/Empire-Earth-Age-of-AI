# Keeps the repository's local\work\ from growing without end: the test server calls it after archiving a log (at most
# once an hour, -Quiet), by hand: powershell -File scripts/test/work_prune.ps1 [-WhatIf]. Parallel A/B runs wrote 30 GB
# of logs a day (2026-10-23: 54,000 logs, 77 GB, none ever deleted); with only the logs pruned the rest grew to about
# 100 GB (2026-12-09: 66 GB of a slot's picture dumps, 1,264 test DLLs, 47 crash dumps, 292 scratch builds - the
# player: "work is a giant mess").
#   the test logs (autotest_*.csv.gz - older ones plain -, slot<n>_left_*.csv): older than -Days (env
#     EEAIMOD_KEEP_DAYS, default 7) deleted, then the oldest until they hold less than -GB together (env
#     EEAIMOD_KEEP_GB, default 10; gzipped, a day of parallel A/Bs is ~4.4 GB) - an A/B is scored right after its
#     runs, a week is history enough; a log to keep for longer goes into local\keep\ (beside local\work\, which is
#     temporary - the releases are in local\release\, the player 2026-12-09: "keeping work as a pure temp folder")
#   a slot's dumps (local\work\slot<n>\ageofai_dumps\*, the tests' only - the player's game folder keeps its own): the
#     pictures (.bmp, .depth, .png - frames of a renderer test, 10 MB each) older than -PictureDays (env
#     EEAIMOD_KEEP_PICTURE_DAYS, default 2), the rest older than -Days
#   SCRATCH - everything else at local\work\'s top that is no standing part of the tools (KEEP below): a file older
#     than -Days, a folder whose newest file is (test DLLs, crash dumps, build_* and the sessions' other A/B builds,
#     their notes and outputs). A folder goes by cmd's rmdir, which takes a junction away without following it.
# Never touched: KEEP - the release's build folder, the install's and the test server's own files, the game copies of
# the Wine and NeoEE tests, code_same's git worktree, the slots (but their dumps), play_*.csv (the player's own games'
# logs) - and nothing newer than -Days: a session's build of this week stays.
param([double]$Days = $(if ($env:EEAIMOD_KEEP_DAYS) { [double]$env:EEAIMOD_KEEP_DAYS } else { 7 }),
      [double]$GB = $(if ($env:EEAIMOD_KEEP_GB) { [double]$env:EEAIMOD_KEEP_GB } else { 10 }),
      [double]$PictureDays = $(if ($env:EEAIMOD_KEEP_PICTURE_DAYS) { [double]$env:EEAIMOD_KEEP_PICTURE_DAYS } else { 2 }),
      [switch]$Hourly, [switch]$Quiet, [switch]$WhatIf)
$work = Join-Path (Resolve-Path "$PSScriptRoot\..\..").Path "local\work"
if (-not (Test-Path $work)) { exit 0 }
$stamp = "$work\prune.stamp"
if ($Hourly -and (Test-Path $stamp) -and ((Get-Date) - (Get-Item $stamp).LastWriteTime).TotalHours -lt 1) { exit 0 }
if (-not $WhatIf) { Set-Content $stamp (Get-Date -Format s) }   # first: runners finishing together prune once
$before = (Get-Date).AddDays(-$Days)
$pictures = (Get-Date).AddDays(-$PictureDays)
# KEEP: what the tools use again (scripts/build/install.sh, install_latest.sh, install_wait.sh, pack_release.py,
# code_same.py, testd.py, reserve.sh, wine.sh, the NeoEE test, render_compare.ps1, the Ghidra setup of docs/development.md)
$keepDirs = 'release_build', 'install_build', 'code_same', 'wine_game', 'wine_shots', 'neoee_game',
            'slot*', '__pycache__', 'stage_gen'
$keepFiles = 'install*', 'installed.txt*', 'testd.log*', 'prune.*', 'reserved_by.txt', 'play_*.csv', 'EE.exe', 'spec_*.json',
             'names.tsv', 'ddraw.dll.ddrawcompat', 'wine_game.reg', 'wine_log.csv*', 'autotest_*', 'slot*_left_*'
function Test-Kept([string]$name, $patterns) { foreach ($p in $patterns) { if ($name -like $p) { return $true } }; return $false }
$gone = @(); $goneDirs = @(); $size = 0
# a log a running game still writes is in its slot's folder, never here: everything here is finished
$logs = @(Get-ChildItem $work -File -Filter *.csv* | Where-Object { $_.Name -like 'autotest_*' -or $_.Name -like 'slot*_left_*' } |
          Sort-Object LastWriteTime)
$old = @($logs | Where-Object { $_.LastWriteTime -lt $before })
$gone += $old
$left = @($logs | Where-Object { $_.LastWriteTime -ge $before })
$sum = ($left | Measure-Object Length -Sum).Sum
foreach ($f in $left) {   # oldest first
    if ($sum -le $GB * 1GB) { break }
    $gone += $f; $sum -= $f.Length
}
foreach ($d in Get-ChildItem $work -Directory -Filter 'slot*') {
    if (Test-Path "$($d.FullName)\ageofai_dumps") {
        $gone += @(Get-ChildItem "$($d.FullName)\ageofai_dumps" -File | Where-Object {
            $_.LastWriteTime -lt $(if ($_.Extension -in '.bmp', '.depth', '.png') { $pictures } else { $before }) })
    }
}
# SCRATCH: the top's files, then its folders by their newest file
$gone += @(Get-ChildItem $work -File -Force | Where-Object { $_.LastWriteTime -lt $before -and -not (Test-Kept $_.Name $keepFiles) })
$size = ($gone | Measure-Object Length -Sum).Sum
foreach ($d in Get-ChildItem $work -Directory -Force) {
    if (Test-Kept $d.Name $keepDirs) { continue }
    if ($d.LastWriteTime -ge $before) { continue }   # an entry added or taken away this week: in use
    $new = $false; $bytes = 0
    foreach ($f in [System.IO.Directory]::EnumerateFiles($d.FullName, '*', [System.IO.SearchOption]::AllDirectories)) {
        $i = [System.IO.FileInfo]$f
        if ($i.LastWriteTime -ge $before) { $new = $true; break }
        $bytes += $i.Length
    }
    if (-not $new) { $goneDirs += $d; $size += $bytes }
}
$line = "{0} {1} files and {2} folders, {3:N1} GB: logs and scratch older than {4} days, test pictures older than {5}, logs over {6} GB{7}" -f
        (Get-Date -Format 'yyyy-MM-dd HH:mm'), $gone.Count, $goneDirs.Count, ($size / 1GB), $Days, $PictureDays, $GB,
        $(if ($WhatIf) { " (would be deleted)" } else { " deleted" })
if (-not $WhatIf) {
    foreach ($f in $gone) { Remove-Item -LiteralPath $f.FullName -Force -Confirm:$false -ErrorAction SilentlyContinue }
    foreach ($d in $goneDirs) { cmd /c "rmdir /s /q `"$($d.FullName)`"" 2>$null }
    if ($gone -or $goneDirs) { Add-Content "$work\prune.log" $line }
}
if (-not $Quiet) { $line; if ($WhatIf) { $goneDirs | ForEach-Object { "  folder " + $_.Name } | Select-Object -First 400 } }
