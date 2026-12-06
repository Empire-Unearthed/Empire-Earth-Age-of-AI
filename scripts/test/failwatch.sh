#!/bin/sh
# Ends at the first game of a batch that did not end well (its line in the batch's output starts with CRASHED, HUNG,
# TIMEOUT or ABORTED - testd.py), printing that line, or when the batch is over: jobs.sh's last line ("jobs: ...") or a
# batch script's own "ALL DONE": run in the background beside a batch, its end is the news (a session is told when a
# background command ends; a batch of hours told nothing until all its games were done, a hung one included). Lines
# already there count too. A file not written for FW_IDLE minutes (default 180) ends it too: a batch without either last
# line, or one killed, left its watcher looking forever - 2026-12-06, 25 of them, some 3 weeks old, started some 12
# processes a second between them, each start leaking a kernel token (9 GB of the PC's 32 after 14 days up).
# usage: sh scripts/test/failwatch.sh <the batch's output file> [seconds between looks, default 5]
out=$1; every=${2:-5}; idle=${FW_IDLE:-180}
[ -n "$out" ] || { echo "usage: failwatch.sh <batch output file>"; exit 2; }
start=$(date +%s)
while :; do
    if [ -f "$out" ]; then
        # one grep a look (each process start costs: see above)
        hit=$(grep -E -m1 '^(CRASHED|HUNG|TIMEOUT|ABORTED|jobs: |ALL DONE)' "$out")
        case "$hit" in
            jobs:*|"ALL DONE"*) echo "the batch is over - $hit"; exit 0 ;;
            ?*) echo "a game failed: $hit"; exit 1 ;;
        esac
        [ -n "$(find "$out" -mmin -"$idle")" ] || { echo "the batch's file unchanged for $idle minutes - watching no longer"; exit 3; }
    elif [ $(( $(date +%s) - start )) -ge $(( idle * 60 )) ]; then
        echo "no $out for $idle minutes - watching no longer"; exit 3
    fi
    sleep "$every"
done
