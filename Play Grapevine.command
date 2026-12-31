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
# by_time.sh sees this and leaves the computer to the game until it has ended.
echo $$ > Saved/play_first; trap 'rm -f Saved/play_first' EXIT
# The code may be newer than what was compiled. The editor cannot be compiled while it imports, so by_time.sh does it right after that.
old() { local lib; lib="$(ls -t Binaries/Mac/*UnrealEditor-BCLaw.dylib 2>/dev/null | head -1)"; [ -z "$lib" ] || [ Source/BCLaw/Private/BCLawDirector.cpp -nt "$lib" ]; }
if old; then echo; echo "Waiting until your Mac has finished the import and built the newest version, with police that come in waves. Then the game starts by itself."; fi
while old || pgrep -f 'build_mac.sh|UnrealBuildTool' >/dev/null; do
	pgrep -f 'second_mac.sh|by_time.sh' >/dev/null || { echo; echo "The newest version was not built. Please tell Claude: \"the newest version was not built\"."; tail -n 5 Saved/Logs/by_time.txt 2>/dev/null; exit 1; }
	# The import is done and written down, but Unreal does not close by itself: seen before. Three minutes, then it is closed, so that the rest can go on.
	if [ -n "$(find Saved/BCImport/result.txt -mmin +3 2>/dev/null)" ] && pgrep -f 'UnrealEditor.*build_steps.py' >/dev/null; then echo "The import is finished. Closing Unreal, which did not close by itself."; pkill -9 -f 'UnrealEditor.*build_steps.py'; fi
	sleep 5
done
echo; echo "Starting the game. The first time takes a few minutes, because the graphics are prepared: a black or grey picture and stutters are normal at first. What your Mac finishes later appears when you start the game again."
"$EDITOR" "$PWD/BonnieClyde.uproject" -game -windowed -ResX=1440 -ResY=810 -BCAppSaves -SaveToUserDir -abslog="$PWD/Saved/Logs/play.log" >/dev/null 2>&1
echo; echo "The game has ended."
grep -E 'Fatal error|Assertion failed|Unhandled Exception' Saved/Logs/play.log | head -5
