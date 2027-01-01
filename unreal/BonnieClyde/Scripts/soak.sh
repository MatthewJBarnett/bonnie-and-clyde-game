#!/bin/bash
# An automatic player for half an hour or longer: looks for crashes, for what grows without an end, and for long frames. Leaves one text to send back.
#   Scripts/soak.sh                30 minutes in Grapevine, from the editor's program
#   Scripts/soak.sh 120            two hours, as V1.md wants it
#   Scripts/soak.sh friend 120     the same with a friend who walks about: a second game on this computer, without a picture
#   MAP=/Game/Generated/World/BC_World Scripts/soak.sh 120     the whole map
#   APP=/path/BonnieClyde.app Scripts/soak.sh 120              the packaged app, with the map that is in it. When macOS asks whether the terminal may see data of other apps: Allow
#   Scripts/soak.sh together 2                                 two players on this computer who join, lose the line and change the host (or 6); see net_soak.py
# One line a minute, a verdict at the end: FLAT, or GROWING and what. Ends by itself, 20 minutes after its time at the latest (LATE=20), or when the game writes nothing for 10 minutes.
# Hands off, window in front, charger in. In a running game: BC.Perf.Soak 30, and BC.Perf.Soak stop.
set -uo pipefail
cd "$(dirname "$0")/.." || exit 1
. Scripts/reporters.sh
if [ "${1:-}" = together ]; then
	exec python3 Scripts/net_soak.py --players "${2:-2}"
fi
FRIEND=""; if [ "${1:-}" = friend ]; then FRIEND=yes; shift; fi
MINUTES="${1:-30}"
case "$MINUTES" in ''|*[!0-9]*) echo "How many minutes? For example: Scripts/soak.sh 120" >&2; exit 2 ;; esac
OUT="$PWD/Saved/Profiling/BCPerf/soak_send_back.txt"; LOG="$PWD/Saved/Logs/Soak.log"; FRIENDLOG="$PWD/Saved/Logs/SoakFriend.log"
if [ -n "${APP:-}" ]; then . Scripts/app_box.sh; LOG="$(app_log "$APP" "$LOG")"; FRIENDLOG="$(app_log "$APP" "$FRIENDLOG")"; fi
mkdir -p Saved/Logs Saved/Profiling/BCPerf
rm -f "$LOG" "$FRIENDLOG" "$OUT"
MARK="$PWD/Saved/Profiling/BCPerf/.soak"; touch "$MARK"; sleep 1
if [ -n "${APP:-}" ]; then
	PROGRAM="$(find "$APP/Contents/MacOS" -maxdepth 1 -type f -perm -u+x 2>/dev/null | head -n 1)"
	[ -n "$PROGRAM" ] || { echo "No program inside $APP" >&2; exit 2; }
	START=("$PROGRAM"); WORLD="${MAP:-}"
	if [ -n "$FRIEND" ] && [ -z "$WORLD" ]; then echo "With a friend the app needs MAP=, the map that is in it, for example MAP=/Game/Generated/World/BC_World" >&2; exit 2; fi
else
	EDITOR=""
	for place in "${UE_ROOT:-}" "/Users/Shared/Epic Games/UE_5.8" "/Users/Shared/Epic Games/UE_5.9" "/Volumes"/*"/Epic Games/UE_5.8" "/Volumes"/*"/Epic Games/UE_5.9" "$HOME/UnrealEngine" "/opt/UnrealEngine"; do
		for binary in "Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor" "Linux/UnrealEditor"; do
			if [ -z "$EDITOR" ] && [ -n "$place" ] && [ -x "$place/Engine/Binaries/$binary" ]; then EDITOR="$place/Engine/Binaries/$binary"; fi
		done
	done
	[ -n "$EDITOR" ] || { echo "Unreal Engine 5.8 or 5.9 was not found. Set UE_ROOT to its folder." >&2; exit 2; }
	START=("$EDITOR" "$PWD/BonnieClyde.uproject"); WORLD="${MAP:-/Game/Generated/Slice/L_Grapevine}"
fi
PORT="${PORT:-7798}"; GAME=""; GUEST=""; WHY=""
stop() { # only what was started here
	local one; for one in $GAME $GUEST; do kill "$one" 2>/dev/null; done
	[ -z "$GAME$GUEST" ] || sleep "${PAUSE:-8}"
	for one in $GAME $GUEST; do kill -9 "$one" 2>/dev/null; wait "$one" 2>/dev/null; done
	for one in $GAME $GUEST; do crc_after "$one" "$LOG"; done; GAME=""; GUEST=""
}
trap stop EXIT; trap 'exit 130' INT TERM
command -v caffeinate >/dev/null && caffeinate -dims -w $$ &
COMMON=(-BCSkipTitle -BCNoOpening -nosplash)
[ -n "${APP:-}" ] || COMMON+=(-game)
RUN=("${START[@]}")
if [ -n "$FRIEND" ]; then
	RUN+=("$WORLD?listen?game=/Script/BCOnline.BCOnlineGameMode?Cast=clyde" -port="$PORT" -BCUser=soak_host -BCOrders="$LOG.orders"); : > "$LOG.orders"
elif [ -n "$WORLD" ]; then RUN+=("$WORLD")
fi
"${RUN[@]}" "${COMMON[@]}" -windowed -ResX="${WIDE:-2560}" -ResY="${HIGH:-1440}" -abslog="$LOG" -ExecCmds="BC.Perf.Soak $MINUTES quit" >/dev/null 2>&1 &
GAME=$!
MINUTE="${MINUTE:-60}"; END=$(($(date +%s) + (MINUTES + ${LATE:-20}) * MINUTE)); SHOWN=0; SIZE=0; MOVED=$(date +%s); FRIENDCODE=""
show() { # the lines of the minutes that are new
	local all; all="$(grep -o 'BC.Perf.Soak: minute .*' "$LOG" 2>/dev/null | sed 's/^BC.Perf.Soak: //')"
	[ -n "$all" ] || return 0
	echo "$all" | tail -n +$((SHOWN + 1)); SHOWN="$(echo "$all" | wc -l | tr -d ' ')"
}
while kill -0 "$GAME" 2>/dev/null; do
	sleep "${BEAT:-5}"
	show
	NOW=$(date +%s); NEW="$(wc -c < "$LOG" 2>/dev/null | tr -d ' ')"
	if [ "${NEW:-0}" != "$SIZE" ]; then SIZE="${NEW:-0}"; MOVED=$NOW; fi
	# The friend comes when the host stands in the town.
	if [ -n "$FRIEND" ] && [ -z "$GUEST" ] && [ -z "$FRIENDCODE" ] && grep -q '"bodies":1' "$LOG" 2>/dev/null; then
		"${START[@]}" "127.0.0.1:$PORT?Cast=bonnie" "${COMMON[@]}" -unattended -nosound -nullrhi -BCGuest -BCBot -BCUser=soak_friend -abslog="$FRIENDLOG" >/dev/null 2>&1 &
		GUEST=$!; echo "$(date +%H:%M)  The friend joins"
	fi
	if [ -n "$GUEST" ] && ! kill -0 "$GUEST" 2>/dev/null; then
		wait "$GUEST"; FRIENDCODE=$?; crc_after "$GUEST" "$FRIENDLOG"; GUEST=""; echo "$(date +%H:%M)  THE FRIEND'S GAME ENDED, code $FRIENDCODE"
	fi
	if [ "$NOW" -ge "$END" ]; then WHY="its time was over"; break; fi
	if [ $((NOW - MOVED)) -ge $((${SILENT:-10} * MINUTE)) ]; then WHY="the game wrote nothing for ${SILENT:-10} minutes: it hangs"; break; fi
done
if [ -n "$WHY" ]; then CODE="stopped by this script, because $WHY"; else wait "$GAME"; CODE=$?; crc_after "$GAME" "$LOG"; GAME=""; fi
show; stop
DONE=1; if grep -q "BC.Perf.Soak: finished" "$LOG" 2>/dev/null; then DONE=0; fi
# The game says where it writes; the app has its own folder.
WHERE="$(grep -o 'BC.Perf.Soak: .* written to .* after every place' "$LOG" 2>/dev/null | tail -n 1 | sed 's/.*written to //; s/ after every place$//')"
{
	echo "exit code $CODE"
	echo "# What works at the end, and what was missing on the way"
	grep -oE 'READY: .*after [0-9]+ minutes.*' "$LOG" 2>/dev/null | tail -n 1 | tr ',' '\n' || true
	grep -oE 'SILENT: .*' "$LOG" 2>/dev/null | sort -u | head -n 30 || true
	if [ -n "$WHERE" ] && [ "$WHERE" -nt "$MARK" ]; then cat "$WHERE"; else echo "No report was written: it stopped before the end of the first place."; fi
	if [ -n "$FRIEND" ]; then
		echo; echo "# The friend's game${FRIENDCODE:+: IT ENDED EARLY, code $FRIENDCODE}"
		if [ -f "$FRIENDLOG" ]; then
			grep -o 'BCSOAK2 .*' "$FRIENDLOG" | sed -n 's/.*"t":\([0-9.]*\).*"objects":\([0-9]*\),"actors":\([0-9]*\),"gb":\([0-9.]*\).*/\1 \2 \3 \4/p' | awk '$1 >= next_one { printf "  second %6d: %s GB, %s objects, %s actors\n", $1, $4, $2, $3; next_one = $1 + 600 }'
			grep -n -A30 -m1 -E "=== Critical error|Fatal error|Assertion failed|Unhandled Exception" "$FRIENDLOG" | cut -c1-300
		else echo "It never came."; fi
	fi
	if [ "$DONE" != 0 ]; then
		echo; echo "# It did not reach its end. What the log says about it"
		grep -o 'BC.Perf.Soak: minute .*' "$LOG" 2>/dev/null | tail -n 3
		grep -n -A45 -m1 -E "=== Critical error|Fatal error|Assertion failed|Unhandled Exception" "$LOG" 2>/dev/null | cut -c1-300
		echo "# Last lines"; tail -n 40 "$LOG" 2>/dev/null | cut -c1-300
	fi
} | sed "s#$HOME#~#g" > "$OUT"
sed -n '1,/^# Minutes/p' "$OUT" | sed '$d'
[ "$DONE" = 0 ] || echo "IT DID NOT REACH ITS END: $CODE"
echo "Written to $OUT"
# A friend who fell out of the game is no success.
[ "$DONE" = 0 ] && [ -z "$FRIENDCODE" ]
