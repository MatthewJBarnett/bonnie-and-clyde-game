#!/bin/bash
# Dallas at noon and at dusk, and what a friend costs the host: two games on this one computer, of which only one ever has a picture. At most 24 minutes, ends by itself.
#   Scripts/measure_friends.sh               charger in, other programs closed, the window in front, hands off
#   MINUTES=40 Scripts/measure_friends.sh    more time
# Result: Saved/Profiling/BCPerf/friends_send_back.txt. What may be concluded from it and what not: docs/unreal/performance.md, section 21.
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
[ -f "Content${MAP#/Game}.umap" ] || { echo "No map has been built here" >&2; exit 2; }
OUT="$PWD/Saved/Profiling/BCPerf/friends_send_back.txt"; LOGS="$PWD/Saved/Logs"; PORT="${PORT:-7797}"
mkdir -p "$LOGS" Saved/Profiling/BCPerf Saved/Profiling/CSV; rm -f "$OUT"
MARK="$PWD/Saved/Profiling/BCPerf/.friends"; touch "$MARK"; sleep 1
END=$(($(date +%s) + ${MINUTES:-24} * ${MINUTE:-60})); LATE=""; HOST=""; GUEST=""
command -v caffeinate >/dev/null && caffeinate -dims -w $$ &
stop() { # only what was started here
	local one; for one in $HOST $GUEST; do kill "$one" 2>/dev/null; done
	[ -z "$HOST$GUEST" ] || sleep "${PAUSE:-8}"
	for one in $HOST $GUEST; do kill -9 "$one" 2>/dev/null; wait "$one" 2>/dev/null; done
	for one in $HOST $GUEST; do crc_after "$one"; done; HOST=""; GUEST=""
}
trap stop EXIT; trap 'exit 130' INT TERM
SCREEN=(-windowed -ResX="${WIDE:-2560}" -ResY="${HIGH:-1440}")
COMMON=(-game -unattended -nosound -nosplash -BCSkipTitle -BCNoOpening)
host() { # name, picture or -nullrhi...
	local name="$1"; shift; : > "$LOGS/friends_$name.orders"; rm -f "$LOGS/friends_$name.log"
	"$EDITOR" "$PWD/BonnieClyde.uproject" "$MAP?listen?game=/Script/BCOnline.BCOnlineGameMode?Cast=clyde" "${COMMON[@]}" "$@" -port="$PORT" -BCUser=friends_host -BCOrders="$LOGS/friends_$name.orders" -abslog="$LOGS/friends_$name.log" >/dev/null 2>&1 &
	HOST=$!
}
guest() {
	local name="$1"; shift; : > "$LOGS/friends_$name.orders"; rm -f "$LOGS/friends_$name.log"
	"$EDITOR" "$PWD/BonnieClyde.uproject" "127.0.0.1:$PORT?Cast=bonnie" "${COMMON[@]}" -BCGuest "$@" -BCUser=friends_guest -BCOrders="$LOGS/friends_$name.orders" -abslog="$LOGS/friends_$name.log" >/dev/null 2>&1 &
	GUEST=$!
}
order() { echo "$2" >> "$LOGS/friends_$1.orders"; }
# until <words for people> <process> <test...>: false when the time is over or the program has gone
until_true() {
	local what="$1" process="$2"; shift 2
	while ! "$@"; do
		if [ "$(date +%s)" -ge "$END" ]; then LATE="the time was over while waiting for: $what"; return 1; fi
		kill -0 "$process" 2>/dev/null || { LATE="the program ended while waiting for: $what"; return 1; }
		sleep "${BEAT:-2}"
	done
}
bodies() { grep -o '"bodies":[0-9]*' "$LOGS/friends_$1.log" 2>/dev/null | tail -n 1 | grep -q ":$2\$"; }
finished() { [ "$(grep -c 'BC.Perf: written to' "$LOGS/friends_$1.log" 2>/dev/null)" -ge "$2" ]; }
said() { grep -o "BC.Perf: .*" "$LOGS/friends_$1.log" 2>/dev/null | grep -vE "PROFILE|written to" | sed 's/^BC.Perf: //' | awk '/^    / {next} {print}'; }

all_of_it() {
	echo "$(date +%H:%M)  The host opens the map, alone"
	host host "${SCREEN[@]}"
	until_true "the host's map" "$HOST" bodies host 1 || return 1
	order host "BC.Perf.Passes dallas dallasdusk bank noon quick"
	until_true "Dallas and Grapevine alone" "$HOST" finished host 1 || return 1
	echo "$(date +%H:%M)  A friend joins, without a picture"
	guest guest -nullrhi
	until_true "the friend" "$HOST" bodies host 2 || return 1
	order host "BC.Perf.Passes bank noon dallas dallasdusk quick friendnear"
	until_true "the places with a friend" "$HOST" finished host 2 || return 1
	echo "$(date +%H:%M)  The friend goes to another town"
	order host "BC.Perf.Passes bank host friendfar"
	until_true "the bank with a friend far away" "$HOST" finished host 3 || return 1
	stop
	echo "$(date +%H:%M)  The friend's own picture; now the host has none"
	host blind -nullrhi
	until_true "the second host's map" "$HOST" bodies blind 1 || return 1
	order blind "BC.Goto grapevine_bank"; order blind "BC.Time 13 75"
	guest seeing "${SCREEN[@]}"
	until_true "the friend, the second time" "$HOST" bodies blind 2 || return 1
	order seeing "BC.Perf.Passes here quick"
	until_true "the friend's picture" "$GUEST" finished seeing 1
}
all_of_it; CODE=$?
stop
{
	echo "# measure_friends.sh, $(date -u '+%Y-%m-%d %H:%M') UTC, $(git rev-parse --short HEAD 2>/dev/null), $(basename "${EDITOR%%/Engine/Binaries/*}"), $MAP"
	echo "TWO GAMES ON ONE COMPUTER, only one of them with a picture. Times of the graphics chip and the render thread count as on two computers; the game thread is somewhat too slow, perhaps a tenth; long frames say nothing."
	[ -z "$LATE" ] || echo "IT DID NOT REACH ITS END: $LATE"
	echo; echo "## The host: alone, with a friend beside them, with the friend in another town"; said host
	echo; echo "## The friend's own numbers"; said seeing
	find Saved/Profiling/CSV -name '*.csv*' -newer "$MARK" -print0 | python3 -c '
import csv, gzip, os, sys
print("\n## Medians in ms, in the order above")
for number, name in enumerate(sorted((f for f in sys.stdin.read().split("\0") if f), key=os.path.getmtime), 1):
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
    middle = {k: sorted(v)[len(v) // 2] for k, v in values.items() if v and k}
    for start in ("BC/", "Exclusive/GameThread/", "Exclusive/RenderThread/"):
        top = sorted(((v, k[len(start):]) for k, v in middle.items() if k.startswith(start)), reverse=True)[:9]
        if top:
            print("place %d, %s %s" % (number, start.rstrip("/"), ", ".join("%s %.2f" % (k, v) for v, k in top)))
'
	for name in host guest blind seeing; do
		[ ! -f "$LOGS/friends_$name.log" ] || grep -m 3 -E "Fatal error|Assertion failed|=== Critical error|Online: .*refused|PreLogin failure" "$LOGS/friends_$name.log" | sed "s/^/$name: /" | cut -c1-250
	done
} | sed -e "s#$HOME#~#g" > "$OUT"
cat "$OUT"; echo; echo "Written to $OUT"
exit "$CODE"
