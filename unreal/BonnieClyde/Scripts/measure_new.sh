#!/bin/bash
# One command that measures everything new on the branch "next" in Grapevine and leaves one short text to send back. About 20 minutes, never more than 31. Beginning with the question which thread is behind.
#   Scripts/measure_new.sh
# Build the game and the map first. Then: charger in, other programs closed, the window in front, hands off. The game opens three times and closes by itself.
#   MINUTES=30 Scripts/measure_new.sh      more time, for a computer that starts slowly
set -uo pipefail
cd "$(dirname "$0")/.." || exit 1
. Scripts/reporters.sh
EDITOR=""
for place in "${UE_ROOT:-}" "/Users/Shared/Epic Games/UE_5.8" "/Users/Shared/Epic Games/UE_5.9" "/Volumes"/*"/Epic Games/UE_5.8" "/Volumes"/*"/Epic Games/UE_5.9" "$HOME/UnrealEngine" "/opt/UnrealEngine"; do
	for binary in "Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor" "Linux/UnrealEditor"; do
		if [ -z "$EDITOR" ] && [ -n "$place" ] && [ -x "$place/Engine/Binaries/$binary" ]; then EDITOR="$place/Engine/Binaries/$binary"; fi
	done
done
[ -n "$EDITOR" ] || { echo "Unreal Engine 5.8 or 5.9 was not found. Set UE_ROOT to its folder." >&2; exit 2; }
MAP="${MAP:-/Game/Generated/Slice/L_Grapevine}"
OUT="$PWD/Saved/Profiling/BCPerf/new_send_back.txt"
mkdir -p Saved/Logs Saved/Profiling/BCPerf Saved/Profiling/CSV
END=$(( $(date +%s) + ${MINUTES:-30} * 60 ))
MARK="$PWD/Saved/Profiling/BCPerf/.new"; touch "$MARK"; sleep 1
if command -v caffeinate >/dev/null; then caffeinate -dims -w $$ & fi

# Plays one measurement. Stops only the game that it has started itself, and only when the time is over.
play() {
	local log="$1" commands="$2"; shift 2
	rm -f "$log"
	"$EDITOR" "$PWD/BonnieClyde.uproject" "$MAP" -game -nosplash -windowed -ResX="${WIDE:-2560}" -ResY="${HIGH:-1440}" "$@" -abslog="$log" -ExecCmds="$commands" >/dev/null 2>&1 &
	local game=$!
	while kill -0 "$game" 2>/dev/null; do
		if [ "$(date +%s)" -ge "$END" ]; then
			echo "The time is over: closing the game."
			kill "$game" 2>/dev/null; sleep 5; kill -9 "$game" 2>/dev/null
			break
		fi
		sleep 2
	done
	wait "$game" 2>/dev/null; crc_after "$game" "$log"
}
FIRST="$PWD/Saved/Logs/MeasureNew.log"; SECOND="$PWD/Saved/Logs/MeasureTitle.log"; THREADS="$PWD/Saved/Logs/MeasureThreads.log"
echo "First: which thread is behind, about 6 minutes."
play "$THREADS" "BC.Perf.Passes noon sunset cpu quit" -BCSkipTitle -BCNoOpening
echo "Measuring six places, about 12 minutes. The window opens by itself; please leave it in front."
play "$FIRST" "BC.Perf.Passes noon sunset bank west dallas lamps new quit" -BCSkipTitle -BCNoOpening
echo "And the picture behind the title page, about 2 minutes."
play "$SECOND" "BC.Perf.Passes here quick quit"

lines() { grep -o "BC.Perf: .*" "$1" 2>/dev/null | grep -vE "PROFILE|written to" | sed 's/^BC.Perf: //'; }
{
	echo "# measure_new.sh, $(date -u '+%Y-%m-%d %H:%M') UTC, $(git rev-parse --short HEAD 2>/dev/null), $(basename "${EDITOR%%/Engine/Binaries/*}")"
	lines "$THREADS" | awk '/^    / {if (++kinds > 5) next} !/^    / {kinds = 0} {print}'
	# Of what is drawn only the sums and the five largest kinds.
	lines "$FIRST" | awk '/^    / {if (++kinds > 5) next} !/^    / {kinds = 0} {print}'
	lines "$SECOND" | awk '/^== / || /^threads/ || /^memory/ {print "title: " $0}'
	grep -o "Graphics: .*" "$FIRST" 2>/dev/null | awk '!seen[$0]++'
	find Saved/Profiling/CSV -name '*.csv*' -newer "$MARK" -print0 | python3 -c '
import csv, gzip, os, sys
files = sorted((f for f in sys.stdin.read().split("\0") if f), key=os.path.getmtime)
for number, name in enumerate(files, 1):
    with (gzip.open if name.endswith(".gz") else open)(name, "rt", errors="replace") as file:
        rows = list(csv.reader(file))
    values = {}
    for row in rows[1:]:
        for key, cell in zip(rows[0], row):
            try:
                values.setdefault(key, []).append(float(cell))
            except ValueError:
                pass
    middle = {k: sorted(v)[len(v) // 2] for k, v in values.items() if v and k}
    for start in ("Exclusive/GameThread/", "Exclusive/RenderThread/", "BC/", "GPU/"):
        top = sorted(((v, k[len(start):]) for k, v in middle.items() if k.startswith(start)), reverse=True)[:10]
        if top:
            print("place %d, %s %s" % (number, start.rstrip("/"), ", ".join("%s %.1f" % (k, v) for v, k in top)))
'
	for log in "$THREADS" "$FIRST" "$SECOND"; do
		if ! grep -q "BC.Perf: finished" "$log" 2>/dev/null; then
			echo "# $(basename "$log") did not reach its end. The last lines:"
			grep -m 5 -E "Fatal error|Assertion failed|=== Critical error" "$log" 2>/dev/null | cut -c1-250
			tail -n 8 "$log" 2>/dev/null | cut -c1-250
		fi
	done
} | sed "s#$HOME#~#g" > "$OUT"
cat "$OUT"
echo; echo "Please send this one file back: $OUT"
command -v pbcopy >/dev/null && pbcopy < "$OUT" && echo "It is also on the clipboard."
grep -q "BC.Perf: finished" "$FIRST" 2>/dev/null
