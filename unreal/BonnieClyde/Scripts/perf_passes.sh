#!/bin/bash
# What each part of a picture costs: starts the game in a window of 2560 x 1440, stands at noon, at sunset and in the bank of Grapevine, switches one thing off
# after the other, and puts everything worth sending back into one text. About 12 minutes. Hands off, charger in, other programs closed, window visible.
#   Scripts/perf_passes.sh                     noon, sunset, bank
#   Scripts/perf_passes.sh noon night          only these
#   Scripts/perf_passes.sh noon sunset next    only the savings that are prepared for 60 pictures a second (docs/unreal/performance.md, section 13)
#   Scripts/perf_passes.sh noon sunset cpu     which thread is behind, and because of what (section 18). About six minutes
#   MAP=/Game/Generated/Sandbox/L_Sandbox Scripts/perf_passes.sh here      the empty yard, from where the player stands
#   SET="r.Name 1, r.Other 2" Scripts/perf_passes.sh noon quick   with these settings (Scripts/choose.sh uses it)
#   TRACE=1 Scripts/perf_passes.sh noon quick  a recording for Unreal Insights as well (Saved/Profiling/passes.utrace)
set -uo pipefail
cd "$(dirname "$0")/.."
. Scripts/reporters.sh
EDITOR=""
for place in "${UE_ROOT:-}" "/Users/Shared/Epic Games/UE_5.8" "/Users/Shared/Epic Games/UE_5.9" "/Volumes"/*"/Epic Games/UE_5.8" "/Volumes"/*"/Epic Games/UE_5.9" "$HOME/UnrealEngine" "/opt/UnrealEngine"; do
	for binary in "Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor" "Linux/UnrealEditor"; do
		if [ -z "$EDITOR" ] && [ -n "$place" ] && [ -x "$place/Engine/Binaries/$binary" ]; then EDITOR="$place/Engine/Binaries/$binary"; fi
	done
done
[ -n "$EDITOR" ] || { echo "Unreal Engine 5.8 or 5.9 was not found. Set UE_ROOT to its folder." >&2; exit 2; }
MAP="${MAP:-/Game/Generated/Slice/L_Grapevine}"
LOG="$PWD/Saved/Logs/PerfPasses.log"; OUT="$PWD/Saved/Profiling/BCPerf/send_back.txt"
mkdir -p Saved/Logs Saved/Profiling/BCPerf Saved/Profiling/CSV
rm -f "$LOG"; touch Saved/Profiling/BCPerf/.start; sleep 1
MORE=(); if [ -n "${TRACE:-}" ]; then MORE=(-trace=cpu,gpu,frame,bookmark "-tracefile=$PWD/Saved/Profiling/passes.utrace"); fi
crc_run "$EDITOR" "$PWD/BonnieClyde.uproject" "$MAP" -game -BCSkipTitle -BCNoOpening -nosplash -windowed -ResX="${WIDE:-2560}" -ResY="${HIGH:-1440}" ${MORE[@]+"${MORE[@]}"} -abslog="$LOG" -ExecCmds="${SET:+$SET, }BC.Perf.Passes $* quit" >/dev/null 2>&1
{
	echo "# BC.Perf.Passes, $(date -u '+%Y-%m-%d %H:%M') UTC, map $MAP"
	grep -o "BC.Perf: .*" "$LOG" | grep -v "PROFILE" | sed 's/^BC.Perf: //'
	echo; echo "# Graphics settings"; grep -o "Graphics: .*" "$LOG" | awk '!seen[$0]++'
	find Saved/Profiling/CSV -name '*.csv*' -newer Saved/Profiling/BCPerf/.start -print0 | python3 -c '
import csv, gzip, os, sys
files = sorted((f for f in sys.stdin.read().split("\0") if f), key=os.path.getmtime)
for number, name in enumerate(files, 1):
    with (gzip.open if name.endswith(".gz") else open)(name, "rt", errors="replace") as file:
        rows = list(csv.reader(file))
    head, values = rows[0] if rows else [], {}
    for row in rows[1:]:
        for key, cell in zip(head, row):
            try:
                values.setdefault(key, []).append(float(cell))
            except ValueError:
                pass
    middle = lambda list: sorted(list)[len(list) // 2]
    costs = sorted(((middle(v), k) for k, v in values.items() if v and k), reverse=True)
    times = [(v, k) for v, k in costs if k in ("FrameTime", "GameThreadTime", "RenderThreadTime", "RHIThreadTime", "GPUTime") or k.endswith("CriticalPath")]
    parts = [(v, k) for v, k in costs if k.startswith(("GPU/", "Exclusive/", "BC/")) and (.03 if k.startswith("BC/") else .15) <= v < 200]
    counts = [(v, k) for v, k in costs if k.startswith(("RHI/DrawCalls", "RHI/Primitives", "DrawCalls", "RayTracing"))]
    print("\n# Place %d in the order above, medians in ms (%s)" % (number, os.path.basename(name)))
    for v, k in times + parts[:60] + counts[:8]:
        print("%10.2f  %s" % (v, k))
if not files:
    print("\n# No csv was written")
'
	echo; echo "# ProfileGPU and what ticks"
	awk '/PROFILE BEGIN/ {show = 1} show {print} /PROFILE END/ {show = 0}' "$LOG" | sed 's/^\[[^]]*\]\[[^]]*\]//' | head -n 900
} > "$OUT"
sed -n '1,/^# ProfileGPU/p' "$OUT"
echo "Written to $OUT"
grep -q "BC.Perf: finished" "$LOG" || { echo "The measurement did not reach its end. See $LOG" >&2; exit 1; }
