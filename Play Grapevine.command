#!/bin/bash
# Double click in the Finder: plays Grapevine from the project, before there is an app. Works as soon as second_mac.sh or by_time.sh has made the assets, also while they go on.
cd "$(dirname "$0")/unreal/BonnieClyde" || exit 1
UE_ROOT="${UE_ROOT:-$(for u in "/Users/Shared/Epic Games"/UE_5.[89]; do [ -x "$u/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor" ] && { echo "$u"; break; }; done)}"
EDITOR="$UE_ROOT/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor"
[ -x "$EDITOR" ] || { echo "Unreal was not found."; exit 1; }
MAP=Content/Generated/Slice/L_Grapevine.umap
if [ ! -f "$MAP" ]; then echo; echo "The town is not built yet. I will wait and start the game as soon as it is there. You can leave this window open."; fi
while [ ! -f "$MAP" ]; do
	pgrep -f 'second_mac.sh|by_time.sh' >/dev/null || { echo; echo "Nothing is building the town at the moment, so waiting does not help. Please tell Claude: \"nothing is building the town\"."; exit 1; }
	sleep 10
done
# The town first, then the ten main characters. After twenty minutes without them it starts all the same, with plain figures.
FIRST=1
for _ in $(seq 120); do
	pgrep -f 'second_mac.sh|by_time.sh' >/dev/null || break
	ls Content/Generated/Characters/DA_Body_clyde* >/dev/null 2>&1 && break
	[ "$FIRST" = 1 ] && { FIRST=0; echo "The town stands. Waiting for Bonnie and Clyde..."; }
	sleep 10
done
if ! grep -q '^done:' Saved/BCImport/result.txt 2>/dev/null; then echo; echo "DEMO: your Mac is still importing, so some people, cars or sounds can be missing or plain."; fi
mkdir -p Saved/Logs
echo; echo "Starting the game. The first time takes a few minutes, because the graphics are prepared: a black or grey picture and stutters are normal at first. What your Mac finishes later appears when you start the game again."
"$EDITOR" "$PWD/BonnieClyde.uproject" -game -windowed -ResX=1440 -ResY=810 -BCAppSaves -SaveToUserDir -abslog="$PWD/Saved/Logs/play.log" >/dev/null 2>&1
echo; echo "The game has ended."
grep -E 'Fatal error|Assertion failed|Unhandled Exception' Saved/Logs/play.log | head -5
