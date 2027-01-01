#!/bin/bash
# Opens Grapevine as a player gets it and writes every picture over 40 ms, with what happened in it, while somebody plays. Close the game when done.
#   Scripts/hitches.sh        Scripts/hitches.sh 60      only over 60 ms
#   SET="bc.FrameKeeper 0, t.MaxFPS 40" Scripts/hitches.sh 27     with these settings, for instance steady 40 pictures a second
# In a game that runs already: BC.Perf.Hitches in the console, and once more at the end for the longest twenty. docs/unreal/performance.md, section 27.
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
LOG="$PWD/Saved/Logs/Hitches.log"; OUT="$PWD/Saved/Profiling/BCPerf/hitches.txt"
mkdir -p Saved/Logs Saved/Profiling/BCPerf; rm -f "$LOG" "$OUT"
crc_run "$EDITOR" "$PWD/BonnieClyde.uproject" "$MAP" -game -nosplash -abslog="$LOG" -ExecCmds="${SET:+$SET, }BC.Perf.Hitches ${1:-40}" >/dev/null 2>&1
[ -s "$OUT" ] || { echo "Nothing was written. Is this build older than BC.Perf.Hitches? See $LOG" >&2; exit 1; }
echo "The longest twenty:"; grep -E '^ +[0-9.]+ s +[0-9]+ ms' "$OUT" | sort -k3,3nr | awk '!seen[$0]++' | head -n 20
echo "Send $OUT"
