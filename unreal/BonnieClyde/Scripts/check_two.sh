#!/bin/bash
# Two players on one computer, without a person: do both see the same? At most 10 minutes. Two windows open and close by themselves; hands off.
#   Scripts/check_two.sh               everything
#   Scripts/check_two.sh see shot      only these: see time shot ride bank arrest again. "join" always comes first
#   LAG=0 Scripts/check_two.sh         as in one house. Without it 40 ms each way, as between two houses
#   MINUTES=15 Scripts/check_two.sh    more time, for a computer that starts slowly
#   SCREEN=0 Scripts/check_two.sh      without windows and pictures
# Before: compile (Scripts/build_mac.sh) and build L_Grapevine (Scripts/build.sh assets). What is compared: Source/BCMissions/Private/BCPairCheck.h
# Result: Saved/CheckTwo/send_back.txt, and pictures of both screens beside it (see_friend_walks_host.png, shot_by_host_guest.png). Exit code 0: all yes. 1: something not. 2: it could not begin.
set -uo pipefail
cd "$(dirname "$0")/.." || exit 2
. Scripts/reporters.sh
EDITOR=""
for place in "${UE_ROOT:-}" "/Users/Shared/Epic Games/UE_5.8" "/Users/Shared/Epic Games/UE_5.9" "/Volumes"/*"/Epic Games/UE_5.8" "/Volumes"/*"/Epic Games/UE_5.9" "$HOME/UnrealEngine" "/opt/UnrealEngine"; do
	for binary in "Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor" "Linux/UnrealEditor"; do
		if [ -z "$EDITOR" ] && [ -n "$place" ] && [ -x "$place/Engine/Binaries/$binary" ]; then EDITOR="$place/Engine/Binaries/$binary"; fi
	done
done
[ -n "$EDITOR" ] || { echo "Unreal Engine 5.8 or 5.9 was not found. Set UE_ROOT to its folder." >&2; exit 2; }
[ -f Content/Generated/Slice/L_Grapevine.umap ] || { echo "The map L_Grapevine has not been built: Scripts/build.sh assets" >&2; exit 2; }
if command -v lsof >/dev/null && lsof -nP -iUDP:7777 >/dev/null 2>&1; then echo "A game is already open to friends on this computer (port 7777). Close it first." >&2; exit 2; fi

ALL="see time shot ride bank arrest again"
WANTED="${*:-$ALL}"; WANTED="$(echo " $WANTED " | sed 's/ join / /; s/^ *//; s/ *$//')"
for name in $WANTED; do case " $ALL " in *" $name "*) ;; *) echo "No such step: $name. There are: join $ALL" >&2; exit 2 ;; esac; done
TODO="join"; for name in $ALL; do case " $WANTED " in *" $name "*) TODO="$TODO $name" ;; esac; done
OUT="$PWD/Saved/CheckTwo"; STEPS="$OUT/steps.txt"; RESULTS="$OUT/results.txt"
mkdir -p "$OUT"
BEGAN=$(date +%s); END=$((BEGAN + ${MINUTES:-10} * 60)); LAG="${LAG:-40}"
# The results of the last time go into a folder of their own. Nothing is deleted.
if [ -n "$(find "$OUT" -maxdepth 1 -type f | head -n 1)" ]; then mkdir -p "$OUT/before_$BEGAN"; find "$OUT" -maxdepth 1 -type f -exec mv {} "$OUT/before_$BEGAN/" \;; fi
: >"$RESULTS"; : >"$STEPS"
HOST=""; GUEST=""
stop_games() { # only the two that this script has started
	local one
	for one in $GUEST $HOST; do kill "$one" 2>/dev/null; done
	for _ in 1 2 3 4 5 6; do { [ -n "$HOST" ] && kill -0 "$HOST" 2>/dev/null; } || { [ -n "$GUEST" ] && kill -0 "$GUEST" 2>/dev/null; } || break; sleep "${NAP:-1}"; done
	for one in $GUEST $HOST; do kill -9 "$one" 2>/dev/null; wait "$one" 2>/dev/null; done
	[ -z "$GUEST" ] || crc_after "$GUEST" "$OUT/guest.log"
	[ -z "$HOST" ] || crc_after "$HOST" "$OUT/host.log"
	HOST=""; GUEST=""
}
trap stop_games EXIT; trap 'exit 130' INT TERM
if command -v caffeinate >/dev/null; then caffeinate -dims -w $$ & fi
result() { printf '%s\t%s\t%s\n' "$1" "$2" "$3" >>"$RESULTS"; printf '%-8s %-7s %s\n' "$1" "$2" "$3"; }
first_error() { # the first line of a log that says what went wrong
	local line
	[ -f "$1" ] || { echo "no log was written"; return; }
	line="$(grep -m1 -E "Fatal error|Assertion failed|Unhandled Exception|Critical error: *[^ =]" "$1")"
	[ -n "$line" ] || line="$(grep -m1 -E "PreLogin failure|Ensure condition failed|: Error: " "$1")"
	[ -n "$line" ] || line="no error in the log. Its last line: $(tail -n 1 "$1")"
	printf '%s' "$line" | tr '\t\r\n' '   ' | sed 's/^\[[^]]*\]\[[^]]*\]//' | cut -c1-220
}

if [ "${SCREEN:-1}" = 0 ]; then ONE=(-nullrhi); TWO=(-nullrhi)
else ONE=(-windowed -ResX=960 -ResY=540 -WinX=20 -WinY=60); TWO=(-windowed -ResX=640 -ResY=360 -WinX=1000 -WinY=60); fi
COMMON=(-game -unattended -nosound -nosplash -BCSkipTitle -BCNoOpening)
"$EDITOR" "$PWD/BonnieClyde.uproject" "${COMMON[@]}" -BCSecond -BCPair=host -BCPairSteps="$(echo "$TODO" | tr ' ' ',')" -BCUser="two${BEGAN}a" "${ONE[@]}" -abslog="$OUT/host.log" >/dev/null 2>&1 &
HOST=$!
# The second one starts when the first has its game open: two that load at the same time are slower than one after the other.
while kill -0 "$HOST" 2>/dev/null && ! grep -q '^code=.' "$OUT/host.txt" 2>/dev/null && [ "$(date +%s)" -lt "$END" ] && ! grep -q '^NO ' "$STEPS"; do sleep "${NAP:-1}"; done
if kill -0 "$HOST" 2>/dev/null && ! grep -q '^NO ' "$STEPS"; then
	"$EDITOR" "$PWD/BonnieClyde.uproject" "${COMMON[@]}" -BCGuest -BCPair=guest -BCUser="two${BEGAN}b" -PktLag="$LAG" -PktIncomingLagMin="$LAG" -PktIncomingLagMax="$LAG" "${TWO[@]}" -ExecCmds="Scalability 0" -abslog="$OUT/guest.log" >/dev/null 2>&1 &
	GUEST=$!
fi

SEEN=0; NOW_STEP=""; WHY=""; FINISHED=0; NEWS=$(date +%s)
without() { echo " $TODO " | sed "s/ $1 / /; s/^ *//; s/ *$//"; }
while :; do
	ALIVE=1; kill -0 "$HOST" 2>/dev/null || ALIVE=0
	LINES=$(wc -l <"$STEPS")
	while [ "$SEEN" -lt "$LINES" ]; do
		SEEN=$((SEEN + 1)); NEWS=$(date +%s); LINE="$(sed -n "${SEEN}p" "$STEPS")"
		case "$LINE" in
			"begin "*) NOW_STEP="${LINE#begin }" ;;
			"yes "*|"NO "*)
				REST="${LINE#* }"; NAME="${REST%%:*}"; NOW_STEP=""
				if [ "${LINE%% *}" = yes ]; then result yes "$NAME" "${REST#*: }"; else result NO "$NAME" "${REST#*: }"; fi
				TODO="$(without "$NAME")" ;;
			finished) FINISHED=1 ;;
		esac
	done
	[ "$FINISHED" = 0 ] || break
	[ "$ALIVE" = 1 ] || { WHY="the first game ended: $(first_error "$OUT/host.log")"; break; }
	[ "$(date +%s)" -lt "$END" ] || { WHY="the time was over"; break; }
	[ $(($(date +%s) - NEWS)) -lt "${HANG:-330}" ] || { WHY="it hung"; break; }
	sleep "${NAP:-1}"
done
[ "$FINISHED" = 0 ] || sleep "${NAP:-5}"
stop_games
if [ -n "$NOW_STEP" ]; then result NO "$NOW_STEP" "$WHY"; TODO="$(without "$NOW_STEP")"; fi
for name in $TODO; do result "not run" "$name" "${WHY:-the two were not together}"; done

count() { awk -F'\t' -v what="$1" '$1 == what {n++} END {print n + 0}' "$RESULTS"; }
{
	echo "check_two.sh, $(date -u '+%Y-%m-%d %H:%M') UTC, version $(git rev-parse --short HEAD 2>/dev/null || echo unknown), $(basename "${EDITOR%%/Engine/Binaries/*}"), $LAG ms added each way, $((($(date +%s) - BEGAN + 59) / 60)) minutes"
	echo "$(count yes) yes, $(count NO) NO, $(count 'not run') not run"; echo
	awk -F'\t' '{printf "  %-8s %-7s %s\n", $1, $2, $3}' "$RESULTS"
	if [ "$(count NO)" != 0 ]; then echo; echo "First error of the host:  $(first_error "$OUT/host.log")"; echo "First error of the guest: $(first_error "$OUT/guest.log")"; fi
	echo; echo "Pictures: $(find "$OUT" -maxdepth 1 -name '*.png' | wc -l | tr -d ' ') in Saved/CheckTwo, _host and _guest for the two screens. Logs: host.log, guest.log"
} | sed "s#$HOME#~#g" >"$OUT/send_back.txt"
echo; cat "$OUT/send_back.txt"
[ "$(count NO)" = 0 ] && [ "$(count 'not run')" = 0 ]
