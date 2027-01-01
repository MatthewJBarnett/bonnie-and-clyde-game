#!/bin/bash
# The whole map in one round: fifteen places at noon and at sunset, then the main roads between the towns once at 80 km/h. At most 25 minutes; hands off, the window opens and closes by itself.
#   Scripts/tour.sh                 the finished map of this checkout, from the editor's program
#   MINUTES=40 Scripts/tour.sh      more time, for a slower computer
# Needs: the map (Scripts/world.sh) and an editor that was compiled with Source/BCCore/Private/BCPerfTour.cpp. That file uses nothing that `main` of 31 December 2026 does not have.
# Result: Saved/Profiling/BCPerf/Tour/send_back with tour.txt (one table, the worst place first) and one small picture for each place. Nothing is uploaded.
set -uo pipefail
cd "$(dirname "$0")/.." || exit 2
. Scripts/reporters.sh
MINUTES="${MINUTES:-25}"; MAP=/Game/Generated/World/BC_World
OUT="$PWD/Saved/Profiling/BCPerf/Tour"; BACK="$OUT/send_back"; LOG="$PWD/Saved/Logs/Tour.log"
EDITOR=""
for place in "${UE_ROOT:-}" "/Users/Shared/Epic Games/UE_5.8" "/Users/Shared/Epic Games/UE_5.9" "/Volumes"/*"/Epic Games/UE_5.8" "/Volumes"/*"/Epic Games/UE_5.9" "$HOME/UnrealEngine" "/opt/UnrealEngine"; do
	for binary in "Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor" "Linux/UnrealEditor"; do
		if [ -z "$EDITOR" ] && [ -n "$place" ] && [ -x "$place/Engine/Binaries/$binary" ]; then EDITOR="$place/Engine/Binaries/$binary"; fi
	done
done
[ -n "$EDITOR" ] || { echo "Unreal Engine 5.8 or 5.9 was not found. Set UE_ROOT to its folder." >&2; exit 2; }
[ -f "Content${MAP#/Game}.umap" ] || { echo "The whole map has not been built here: Scripts/world.sh" >&2; exit 2; }
[ -f Source/BCCore/Private/BCPerfTour.cpp ] || { echo "Source/BCCore/Private/BCPerfTour.cpp is missing: take it from the branch next and compile" >&2; exit 2; }
# The results of the last time stay, under another name.
[ ! -d "$OUT" ] || mv "$OUT" "${OUT}_before_$(date +%s)"
mkdir -p "$BACK" Saved/Logs; rm -f "$LOG"
command -v caffeinate >/dev/null && caffeinate -dims -w $$ &

GAME=""; WHY=""; mkdir -p Saved/Profiling/CSV; touch "$OUT/.start"; sleep 1
trap '[ -z "$GAME" ] || kill "$GAME" 2>/dev/null; exit 130' INT TERM
play() { # log, minutes, orders: only the program that is started here is ever stopped
	local end; end=$(($(date +%s) + $2 * ${MINUTE:-60})); WHY=""
	"$EDITOR" "$PWD/BonnieClyde.uproject" "$MAP" -game -BCSkipTitle -BCNoOpening -unattended -nosound -nosplash -windowed -ResX="${WIDE:-2560}" -ResY="${HIGH:-1440}" -abslog="$1" -ExecCmds="$3" >/dev/null 2>&1 &
	GAME=$!
	while kill -0 "$GAME" 2>/dev/null; do
		if [ "$(date +%s)" -ge "$end" ]; then WHY="the time was over, and the game was closed"; kill "$GAME" 2>/dev/null; sleep "${PAUSE:-10}"; kill -9 "$GAME" 2>/dev/null; break; fi
		sleep "${BEAT:-3}"
	done
	wait "$GAME" 2>/dev/null; crc_after "$GAME" "$1"; GAME=""
}
# Why the whole map costs the graphics chip more than Grapevine by itself: six switches at two places. SWITCHES=0 leaves them out.
FIRST=0; SWITCHLOG="$PWD/Saved/Logs/TourSwitches.log"; rm -f "$SWITCHLOG"
if [ "${SWITCHES:-1}" != 0 ] && [ "$MINUTES" -ge 15 ]; then
	FIRST=6; echo "$(date +%H:%M)  What the land costs, at most $FIRST minutes"
	play "$SWITCHLOG" "$FIRST" "BC.Perf.Passes noon field map quit"
fi
# Two minutes for starting and closing.
echo "$(date +%H:%M)  The round over the whole map, at most $((MINUTES - FIRST)) minutes"
play "$LOG" $((MINUTES - FIRST)) "BC.Perf.Tour $((MINUTES - FIRST - 2)) quit"

for picture in "$OUT"/tour_*.png; do
	[ -f "$picture" ] || continue
	small="$BACK/$(basename "${picture%.png}").jpg"
	for quality in 70 55 40 25; do
		sips -s format jpeg -s formatOptions "$quality" -Z 1280 "$picture" --out "$small" >/dev/null 2>&1 || break
		[ "$(wc -c < "$small")" -gt 200000 ] || break
	done
done
{
	echo "tour.sh, $(date -u '+%Y-%m-%d %H:%M') UTC, $(git rev-parse --short HEAD 2>/dev/null), $(basename "${EDITOR%%/Engine/Binaries/*}")"
	if [ -f "$OUT/tour.txt" ]; then cat "$OUT/tour.txt"; else echo "No table was written."; fi
	if ! grep -q "BC.Perf.Tour: finished" "$LOG" 2>/dev/null; then
		echo; echo "It did not reach its end. ${WHY}"
		grep -q "BC.Perf.Tour:" "$LOG" 2>/dev/null || echo "The game does not know the command BC.Perf.Tour, or did not start: was it compiled with BCPerfTour.cpp?"
		grep -m 5 -A12 -E "=== Critical error|Fatal error|Assertion failed|Unhandled Exception" "$LOG" 2>/dev/null
		echo "Last lines:"; tail -n 15 "$LOG" 2>/dev/null
	fi
	if [ -f "$SWITCHLOG" ]; then echo; echo "# Switches at noon and on the country road"; grep -o "BC.Perf: .*" "$SWITCHLOG" | grep -vE "PROFILE|written to" | sed 's/^BC.Perf: //' | awk '/^    / {if (++kinds > 5) next} !/^    / {kinds = 0} {print}'; fi
	echo; echo "# Where the time goes, medians in ms: first the places of the switches, then the roads (20 seconds each, at speed). BC is our own work, on the game thread"
	grep -o "csv of .*" "$LOG" 2>/dev/null
	find Saved/Profiling/CSV -name '*.csv*' -newer "$OUT/.start" -print0 | python3 -c '
import csv, gzip, os, sys
files = sorted((f for f in sys.stdin.read().split("\0") if f), key=os.path.getmtime)
for number, name in enumerate(files, 1):
    try:
        with (gzip.open if name.endswith(".gz") else open)(name, "rt", errors="replace") as file:
            rows = list(csv.reader(file))
    except OSError:
        continue
    values = {}
    for row in rows[1:]:
        for key, cell in zip(rows[0], row):
            try:
                values.setdefault(key, []).append(float(cell))
            except ValueError:
                pass
    middle = {k: (sorted(v)[len(v) // 2], sorted(v)[int(len(v) * .99)]) for k, v in values.items() if v and k}
    print("recording %d: %s" % (number, ", ".join("%s %.1f" % (k, middle[k][0]) for k in ("FrameTime", "GameThreadTime", "GameThreadTime_CriticalPath", "RenderThreadTime", "RenderThreadTime_CriticalPath", "RHIThreadTime", "GPUTime") if k in middle)))
    for start in ("BC/", "Exclusive/GameThread/", "Exclusive/RenderThread/", "GPU/"):
        top = sorted(((v, k[len(start):]) for k, v in middle.items() if k.startswith(start)), reverse=True)[:9]
        if top:
            print("  %-24s %s" % (start.rstrip("/"), ", ".join("%s %.2f (worst %.1f)" % (k, *v) for v, k in top)))
'
	echo; echo "Errors in the log, each kind once:"
	grep -oE "Log[A-Za-z]+: Error: .*" "$LOG" 2>/dev/null | sort | uniq -c | sort -rn | head -25
} | sed -e "s#$HOME#~#g" -e "s#$(id -un)#user#g" | cut -c1-420 > "$BACK/tour.txt"
sed -n 1,16p "$BACK/tour.txt" | cut -c1-200
echo "$(find "$BACK" -name '*.jpg' | wc -l | tr -d ' ') pictures and the whole table: $BACK"
grep -q "BC.Perf.Tour: finished" "$LOG" 2>/dev/null
