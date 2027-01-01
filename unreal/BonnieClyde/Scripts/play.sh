#!/bin/bash
# Starts several copies of the game on this computer and joins them together, over a deliberately bad line.
#   Scripts/play.sh 2             two players, 100 ms round trip, 2% loss
#   Scripts/play.sh 6 150 3       six players, 150 ms, 3%
#   Scripts/play.sh 2 0 0         two players, perfect line
#   LATE=60 Scripts/play.sh 3     the last player joins a minute after the others
#   SLICE=1 Scripts/play.sh 2     the Grapevine bank job on its own piece of the map (docs/unreal/slice.md)
#   SLICE=st_01_hot_chocolate Scripts/play.sh 2     the opening of the story
# Logs: Saved/Logs/bc_player_<n>.log. Close the first window, or press Ctrl+C here, to stop all of them.
set -euo pipefail
cd "$(dirname "$0")/.."
. Scripts/reporters.sh
PROJECT="$PWD/BonnieClyde.uproject"
PLAYERS="${1:-2}"; ROUNDTRIP="${2:-100}"; LOSS="${3:-2}"; LATE="${LATE:-0}"
PORT=7777
# Grapevine, else the test map. MAP=/Game/... chooses another.
EXTRA=""
if [ -n "${SLICE:-}" ]; then
	STAGE=L_Grapevine
	case "$SLICE" in st_06*) STAGE=L_Stringtown ;; st_04*|st_05_*) ;; st_*) STAGE=L_WestDallas ;; esac
	case "$SLICE" in *_*) EXTRA="-BCSliceMission=$SLICE" ;; esac
	MAP=/Game/Generated/Slice/$STAGE
	[ -f "Content/Generated/Slice/$STAGE.umap" ] || { echo "Build it first: BC.Slice $SLICE in the editor" >&2; exit 1; }
fi
if [ -z "${MAP:-}" ]; then
	if [ -f Content/Generated/Slice/L_Grapevine.umap ]; then MAP=/Game/Generated/Slice/L_Grapevine; else MAP=/Game/Generated/Sandbox/L_Sandbox; fi
fi
# The test map names the stand-in's game mode, so ours is asked for. BCSANDBOX=1 keeps the stand-in.
RULES=""
case "$MAP" in *L_Sandbox*) [ -n "${BCSANDBOX:-}" ] || RULES="?game=/Script/BCOnline.BCOnlineGameMode" ;; esac
[ "$PLAYERS" -ge 1 ] && [ "$PLAYERS" -le 6 ] || { echo "1 to 6 players" >&2; exit 2; }
EDITOR=""
for place in "${UE_ROOT:-}" "/Users/Shared/Epic Games/UE_5.8" "/Users/Shared/Epic Games/UE_5.9" "/Volumes"/*"/Epic Games/UE_5.8" "/Volumes"/*"/Epic Games/UE_5.9" "$HOME/UnrealEngine" "/opt/UnrealEngine"; do
	for binary in "Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor" "Linux/UnrealEditor"; do
		if [ -z "$EDITOR" ] && [ -n "$place" ] && [ -x "$place/Engine/Binaries/$binary" ]; then EDITOR="$place/Engine/Binaries/$binary"; fi
	done
done
[ -n "$EDITOR" ] || { echo "Unreal Engine 5.8 or 5.9 was not found. Set UE_ROOT to its folder." >&2; exit 1; }
mkdir -p Saved/Logs
CAST=(clyde bonnie buck blanche dillinger floyd)
PIDS=()
trap 'for p in "${PIDS[@]:-}"; do [ -n "$p" ] && kill "$p" 2>/dev/null || true; done; for p in "${PIDS[@]:-}"; do wait "$p" 2>/dev/null || true; crc_after "$p"; done' EXIT INT TERM

start() { # number, address and options
	local n=$1 address=$2 column=$(( ($1 - 1) % 3 )) row=$(( ($1 - 1) / 3 ))
	# Every machine delays what it sends by half the round trip. Smaller windows and low quality, so that several fit on one graphics card.
	"$EDITOR" "$PROJECT" "$address" -game -windowed -ResX=800 -ResY=450 -WinX=$((column * 810 + 10)) -WinY=$((row * 500 + 40)) \
		-PktLag=$((ROUNDTRIP / 2)) -PktLoss="$LOSS" -port=$PORT -nosplash -bcplay $EXTRA -log="bc_player_$n.log" -abslog="$PWD/Saved/Logs/bc_player_$n.log" \
		-ExecCmds="BC.Graphics 0,r.SetRes 800x450w,stat net" >/dev/null 2>&1 &
	PIDS+=($!)
	echo "player $n: process $!, ${CAST[$((n - 1))]}"
}

rm -f Saved/Logs/bc_player_1.log
start 1 "$MAP?listen$RULES?Cast=${CAST[0]}"
HOST=${PIDS[0]}
if [ "$PLAYERS" -gt 1 ]; then
	echo "Waiting for the host to open the map"
	for _ in $(seq 1 600); do
		grep -qE "IpNetDriver listening on port|listening on port $PORT" "Saved/Logs/bc_player_1.log" 2>/dev/null && break
		kill -0 "$HOST" 2>/dev/null || { echo "The host stopped. See Saved/Logs/bc_player_1.log" >&2; exit 1; }
		sleep 1
	done
	for n in $(seq 2 "$PLAYERS"); do
		if [ "$n" -eq "$PLAYERS" ] && [ "$LATE" -gt 0 ]; then echo "The last player joins in $LATE seconds"; sleep "$LATE"; fi
		start "$n" "127.0.0.1:$PORT?Cast=${CAST[$((n - 1))]}"
		sleep 4
	done
fi
wait "$HOST" || true
