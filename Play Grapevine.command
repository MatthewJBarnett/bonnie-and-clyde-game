#!/bin/bash
# Double click in the Finder: plays Grapevine from the project, before there is an app. Works as soon as second_mac.sh or by_time.sh has made the assets, also while they go on.
cd "$(dirname "$0")/unreal/BonnieClyde" || exit 1
UE_ROOT="${UE_ROOT:-$(ls -d "/Users/Shared/Epic Games"/UE_5.[89] 2>/dev/null | head -1)}"
EDITOR="$UE_ROOT/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor"
[ -x "$EDITOR" ] || { echo "Unreal was not found."; exit 1; }
if [ ! -f Content/Generated/Slice/L_Grapevine.umap ] || ! grep -q '^done:' Saved/BCImport/result.txt 2>/dev/null; then
	echo; echo "Not ready yet: your Mac is still importing the art. Please try again a little later."
	echo "Finished so far: $(ls Content/Generated 2>/dev/null | tr '\n' ' ')"; exit 1
fi
mkdir -p Saved/Logs
echo; echo "Starting the game. The first time takes a few minutes, because the graphics are prepared: a black or grey picture and stutters are normal at first."
"$EDITOR" "$PWD/BonnieClyde.uproject" -game -windowed -ResX=1920 -ResY=1080 -nosplash -SaveToUserDir -abslog="$PWD/Saved/Logs/play.log" >/dev/null 2>&1
echo; echo "The game has ended."
grep -E 'Fatal error|Assertion failed|Unhandled Exception' Saved/Logs/play.log | head -5
