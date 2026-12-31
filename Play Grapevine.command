#!/bin/bash
# Double click in the Finder: plays Grapevine from the project, before there is an app. Works as soon as second_mac.sh or by_time.sh has made the assets, also while they go on.
cd "$(dirname "$0")/unreal/BonnieClyde" || exit 1
UE_ROOT="${UE_ROOT:-$(for u in "/Users/Shared/Epic Games"/UE_5.[89]; do [ -x "$u/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor" ] && { echo "$u"; break; }; done)}"
EDITOR="$UE_ROOT/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor"
[ -x "$EDITOR" ] || { echo "Unreal was not found."; exit 1; }
MAP=Content/Generated/Slice/L_Grapevine.umap; READY=Saved/BCImport/grapevine_ready
# The game from before the last update, which "Update and Play.command" puts aside. It counts only with the Unreal it was made with.
OLD="$PWD/Saved/Old game"
old_game() { [ -f "$OLD/BonnieClyde.uproject" ] && [ "$(cat "$OLD/engine" 2>/dev/null)" = "$(grep -E '"(MajorVersion|MinorVersion|PatchVersion)"' "$UE_ROOT/Engine/Build/Build.version" 2>/dev/null | tr -cd '0-9\n' | paste -sd . -)" ]; }
GAMES='UnrealEditor.*BonnieClyde\.uproject -game'
# start <project> <log>: one game at a time.
start() {
	local answer
	if pgrep -f "$GAMES" >/dev/null 2>&1; then
		echo; echo "The game is still open. Close it, and this one starts by itself. If you see no game, press Return and I close it for you."
		while pgrep -f "$GAMES" >/dev/null 2>&1; do
			if read -r -t 5 answer; then pkill -f "$GAMES"; sleep 10; pkill -9 -f "$GAMES"; sleep 1; fi
			[ -t 0 ] || sleep 5
		done
	fi
	rm -f "$2"; BEGAN=$(date +%s)
	"$EDITOR" "$1" -game -windowed -ResX=1440 -ResY=810 -BCAppSaves -SaveToUserDir -abslog="$2" >/dev/null 2>&1
}
if [ ! -f "$READY" ] && old_game; then
	echo; echo "The newest version is not ready, so I start the one from before."
	start "$OLD/BonnieClyde.uproject" "$PWD/Saved/Logs/play_old.log"
	echo; echo "The game has ended."; exit 0
fi
# What the import is doing, in one line a minute, read from its log. The bar in Unreal counts steps and can stand still for half an hour.
STEPS_ALL="sandbox materials import_art stage environment slice characters vehicles combat interaction ai life minigames audio ui brands world missions"
SAID=0
tell() {
	local log=Saved/Logs/bc_assets.log done now left more total quiet
	[ $(($(date +%s) - SAID)) -ge 60 ] || return 0
	# The import says itself how far it is (Content/Python/bc/keep.py). What follows below is for one that was started before it could.
	if [ -s Saved/BCImport/progress.txt ]; then SAID=$(date +%s); echo "$(date +%H:%M)  $(head -n 1 Saved/BCImport/progress.txt)"; return 0; fi
	[ -f "$log" ] || return 0
	SAID=$(date +%s)
	done=$(grep -c 'build_all: finished' "$log"); left=""
	now=$(for s in $STEPS_ALL; do grep -q "build_all: finished $s " "$log" || { echo "$s"; break; }; done)
	if [ "$now" = characters ]; then
		total=$(($(ls SourceArt/characters 2>/dev/null | grep -vc '^anim') + $(ls SourceArt/cast 2>/dev/null | grep -vc '^anim')))
		more=$(grep 'Moving output files for package: /Game/Generated/Characters/' "$log" | sed -E 's/.*Characters\/([^\/]*)\/.*/\1/' | uniq | awk '{n++; if (seen[$0]++) twice++} END {print n + 0, twice + 0, $0}')
		set -- $more; if [ "$2" -gt 0 ]; then left=", second round, person $2 of $total ($3)"; else left=", person $1 of $total ($3)"; fi
	fi
	quiet=$(($(date +%s) - $(date -r "$log" +%s)))
	if [ -z "$now" ]; then echo "$(date +%H:%M)  The import is finished."
	elif [ "$quiet" -gt 600 ]; then echo "$(date +%H:%M)  Step $((done + 1)) of 18: $now$left. No sign of life for $((quiet / 60)) minutes. Please tell Claude."
	else echo "$(date +%H:%M)  Step $((done + 1)) of 18: $now$left. It is working (last sign of life $quiet seconds ago)."; fi
}
if [ ! -f "$MAP" ]; then echo; echo "The town is not built yet. I will wait and start the game as soon as it is there. You can leave this window open."; fi
while [ ! -f "$MAP" ]; do
	pgrep -f 'second_mac.sh|by_time.sh' >/dev/null || { echo; echo "Nothing is building the town at the moment, so waiting does not help. Please tell Claude: \"nothing is building the town\"."; exit 1; }
	tell; sleep 10
done
# Everything that Grapevine needs is made first; then this file appears, and the rest follows while you play.
FIRST=1
while [ ! -f "$READY" ] && pgrep -f 'second_mac.sh|by_time.sh' >/dev/null; do
	# A list of results means that the import is over, also one from before that file existed.
	grep -q '^done:' Saved/BCImport/result.txt 2>/dev/null && break
	[ "$FIRST" = 1 ] && { FIRST=0; echo; echo "Your Mac is making what Grapevine needs. The game starts by itself when it is ready."; }
	tell; sleep 10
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
	tell; sleep 5
done
echo; echo "Starting the game. The first time takes a few minutes, because the graphics are prepared: a black or grey picture and stutters are normal at first. What your Mac finishes later appears when you start the game again."
start "$PWD/BonnieClyde.uproject" "$PWD/Saved/Logs/play.log"
echo; echo "The game has ended."
grep -E 'Fatal error|Assertion failed|Unhandled Exception' Saved/Logs/play.log 2>/dev/null | head -5
# A new version that falls over at the start: the one from before instead.
if [ $(($(date +%s) - BEGAN)) -lt 300 ] && old_game && { [ ! -s Saved/Logs/play.log ] || grep -qE 'Fatal error|Assertion failed|Unhandled Exception' Saved/Logs/play.log; }; then
	echo; echo "The newest version stopped right after its start, so I start the one from before."
	start "$OLD/BonnieClyde.uproject" "$PWD/Saved/Logs/play_old.log"
	command -v pbcopy >/dev/null && tail -n 60 Saved/Logs/play.log 2>/dev/null | pbcopy
	echo; echo "Please go to the chat with Claude and press Command + V, so that the newest version can be mended."
fi
