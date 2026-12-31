#!/bin/bash
# An automatic player for half an hour or longer: looks for crashes, leaks and long frames, and leaves one text to send back.
#   Scripts/soak.sh                30 minutes in Grapevine, from the editor's program
#   Scripts/soak.sh 60             longer
#   MAP=/Game/Generated/World/BC_World Scripts/soak.sh 60      the whole map
#   APP=/path/BonnieClyde.app Scripts/soak.sh 30               the packaged app, with the map that is in it. When macOS asks whether the terminal may see data of other apps: Allow
#   Scripts/soak.sh together 2                                 two players on this computer who join, lose the line and change the host (or 6); see net_soak.py
# Hands off, window in front, charger in. In a running game: BC.Perf.Soak 30, and BC.Perf.Soak stop.
set -uo pipefail
cd "$(dirname "$0")/.."
if [ "${1:-}" = together ]; then
	exec python3 Scripts/net_soak.py --players "${2:-2}"
fi
MINUTES="${1:-30}"
OUT="$PWD/Saved/Profiling/BCPerf/soak_send_back.txt"; LOG="$PWD/Saved/Logs/Soak.log"
if [ -n "${APP:-}" ]; then . Scripts/app_box.sh; LOG="$(app_log "$APP" "$LOG")"; fi
mkdir -p Saved/Logs Saved/Profiling/BCPerf
rm -f "$LOG" "$OUT"
MARK="$PWD/Saved/Profiling/BCPerf/.soak"; touch "$MARK"; sleep 1
COMMON=(-BCSkipTitle -BCNoOpening -nosplash -windowed -ResX="${WIDE:-2560}" -ResY="${HIGH:-1440}" -abslog="$LOG" -ExecCmds="BC.Perf.Soak $MINUTES quit")
if [ -n "${APP:-}" ]; then
	PROGRAM="$(find "$APP/Contents/MacOS" -maxdepth 1 -type f -perm -u+x 2>/dev/null | head -n 1)"
	[ -n "$PROGRAM" ] || { echo "No program inside $APP" >&2; exit 2; }
	"$PROGRAM" "${COMMON[@]}" >/dev/null 2>&1
else
	EDITOR=""
	for place in "${UE_ROOT:-}" "/Users/Shared/Epic Games/UE_5.8" "/Users/Shared/Epic Games/UE_5.9" "/Volumes"/*"/Epic Games/UE_5.8" "/Volumes"/*"/Epic Games/UE_5.9" "$HOME/UnrealEngine" "/opt/UnrealEngine"; do
		for binary in "Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor" "Linux/UnrealEditor"; do
			if [ -z "$EDITOR" ] && [ -n "$place" ] && [ -x "$place/Engine/Binaries/$binary" ]; then EDITOR="$place/Engine/Binaries/$binary"; fi
		done
	done
	[ -n "$EDITOR" ] || { echo "Unreal Engine 5.8 or 5.9 was not found. Set UE_ROOT to its folder." >&2; exit 2; }
	"$EDITOR" "$PWD/BonnieClyde.uproject" "${MAP:-/Game/Generated/Slice/L_Grapevine}" -game "${COMMON[@]}" >/dev/null 2>&1
fi
CODE=$?
# The game says where it writes; the app has its own folder.
WHERE="$(grep -o 'BC.Perf.Soak: .* written to .* after every place' "$LOG" 2>/dev/null | tail -n 1 | sed 's/.*written to //; s/ after every place$//')"
{
	echo "exit code $CODE"
	if [ -n "$WHERE" ] && [ "$WHERE" -nt "$MARK" ]; then cat "$WHERE"; else echo "No report was written: it stopped before the end of the first place."; fi
	if ! grep -q "BC.Perf.Soak: finished" "$LOG" 2>/dev/null; then
		echo; echo "# It did not reach its end. What the log says about it"
		grep -n -A45 -m1 -E "=== Critical error|Fatal error|Assertion failed|Unhandled Exception" "$LOG" 2>/dev/null | cut -c1-300
		echo "# Last lines"; tail -n 40 "$LOG" 2>/dev/null | cut -c1-300
	fi
} | sed "s#$HOME#~#g" > "$OUT"
sed -n '1,/^# Places/p' "$OUT"
echo "Written to $OUT"
grep -q "BC.Perf.Soak: finished" "$LOG" 2>/dev/null
