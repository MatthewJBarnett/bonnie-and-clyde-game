#!/bin/bash
# Plays the Grapevine bank job by itself, alone and then with two players, and prints one line per step with yes or NO.
#   Scripts/test_slice.sh            all eight, one after the other
#   Scripts/test_slice.sh Alone      one of: Alone TwoPlayers (the bank), Drive (no teleport), Cell (an arrest, two players), Opening (the first chapter), StoryTwo (the same, a friend joins in the middle)
#   SCREEN=1 Scripts/test_slice.sh Alone      with a window, and a picture of every NO in Saved/Screenshots
# The map has to exist: BC.Slice in the editor builds it once. Exit code 1 when a line says NO.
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
if [ -n "${SCREEN:-}" ]; then LOOK=(-windowed -ResX=1280 -ResY=720); else LOOK=(-nullrhi); fi
mkdir -p Saved/Logs
BAD=0
for name in ${*:-Alone TwoPlayers Drive Cell Opening StoryTwo}; do
	LOG="$PWD/Saved/Logs/Slice$name.log"
	rm -f "$LOG" Saved/Logs/SliceGuest.log
	crc_run "$EDITOR" "$PWD/BonnieClyde.uproject" -game -BCSkipTitle -unattended -nosound -nosplash "${LOOK[@]}" -abslog="$LOG" -ExecCmds="Automation RunTests BC.Slice.$name;Quit" >/dev/null 2>&1
	echo "== $name"
	LOGS=("$LOG")
	if { [ "$name" = TwoPlayers ] || [ "$name" = Cell ] || [ "$name" = StoryTwo ]; } && [ -f Saved/Logs/SliceGuest.log ]; then LOGS+=("$PWD/Saved/Logs/SliceGuest.log"); fi
	# The automation report repeats each NO as an error: only the first copy is shown.
	for file in "${LOGS[@]}"; do grep -o "SLICE .*" "$file" 2>/dev/null | awk '!seen[$0]++'; done
	if ! grep -q "SLICE .* result: .* 0 NO" "$LOG" 2>/dev/null; then BAD=1; fi
done
exit $BAD
