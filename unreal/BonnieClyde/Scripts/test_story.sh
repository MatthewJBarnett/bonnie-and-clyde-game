#!/bin/bash
# Plays the whole story by itself, every mission in its order and every stage by its real conditions, and prints one line per stage: yes, NO and the reason,
# HELP for what it cannot do by nature (games, drawers, shops, the police), or PLACE when this map does not have the place. No stage stops it: what does not
# work is done by command, and the story goes on. Long ways are skipped; one to three hours on BC_World. A crash or a hang costs one mission: the test starts again
# after it. At the end one line for each chapter: alone, with help, or stopped, at which step and why. The same in Saved/StoryChapters.txt.
#   Scripts/test_story.sh                 the story, both roads to its endings
#   Scripts/test_story.sh side            all side missions, some hours: MINUTES=240
#   Scripts/test_story.sh sm_robbery_     only those with this in their id; also st_07
#   MAP=/Game/... Scripts/test_story.sh   another map. Else the first of BC_World, BC_Grapevine and L_Grapevine that has been built
#   RESUME=1 Scripts/test_story.sh        goes on where the last one stopped
#   SPEED=2 MINUTES=300 ANSWER=0 SCREEN=1  speed of the clock, longest time, which answer to give at every choice, with a window
# All lines: Saved/StoryTest.txt. The program's own log: Saved/Logs/Story.log. Exit code 0: no NO. 1: some. 2: it could not run.
set -uo pipefail
cd "$(dirname "$0")/.."
. Scripts/reporters.sh
WHAT="${1:-story}"; MINUTES="${MINUTES:-300}"; SPEED="${SPEED:-2}"; ANSWER="${ANSWER:-0}"
EDITOR=""
for place in "${UE_ROOT:-}" "/Users/Shared/Epic Games/UE_5.8" "/Users/Shared/Epic Games/UE_5.9" "/Volumes"/*"/Epic Games/UE_5.8" "/Volumes"/*"/Epic Games/UE_5.9" "$HOME/UnrealEngine" "/opt/UnrealEngine"; do
	for binary in "Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor" "Linux/UnrealEditor"; do
		if [ -z "$EDITOR" ] && [ -n "$place" ] && [ -x "$place/Engine/Binaries/$binary" ]; then EDITOR="$place/Engine/Binaries/$binary"; fi
	done
done
[ -n "$EDITOR" ] || { echo "Unreal Engine 5.8 or 5.9 was not found. Set UE_ROOT to its folder." >&2; exit 2; }
if [ -z "${MAP:-}" ]; then
	for map in World/BC_World World/BC_Grapevine Slice/L_Grapevine; do
		if [ -z "${MAP:-}" ] && [ -f "Content/Generated/$map.umap" ]; then MAP="/Game/Generated/$map"; fi
	done
fi
[ -n "${MAP:-}" ] || { echo "No map has been built yet: BC.Slice in the editor builds L_Grapevine." >&2; exit 2; }
if [ -n "${SCREEN:-}" ]; then LOOK=(-windowed -ResX=1280 -ResY=720); else LOOK=(-nullrhi); fi
# A slice only runs the story when it was opened for a part of it.
SLICE=(); case "$MAP" in */Slice/*) SLICE=(-BCSliceMission=st_01_hot_chocolate) ;; esac
mkdir -p Saved/Logs
OUT=Saved/StoryTest.txt; LOG="$PWD/Saved/Logs/Story.log"
AGAIN=(); if [ -n "${RESUME:-}" ]; then
	# The last word of the run before is not the last word of this one.
	AGAIN=(-BCStoryResume); [ -f "$OUT" ] && { grep -v "^result:" "$OUT" >"$OUT.new"; mv -f "$OUT.new" "$OUT"; }
 else rm -f "$OUT" Saved/StoryTest.state; fi
chapters() { # one line for each chapter, also when this was stopped in the middle
	[ -f "$OUT" ] || return 0
	{
		grep "^CHAPTER " "$OUT" | sed 's/^CHAPTER //'
		if [ "$WHAT" = story ]; then
			grep -oE '"id": ?"st_[a-z0-9_]+"' Content/Data/missions.json | sed -E 's/.*"(st_[^"]*)"/\1/' | sort -u | while read -r id; do
				grep -q "^CHAPTER $id " "$OUT" || printf '%-28s not reached\n' "$id"
			done
		fi
	} >Saved/StoryChapters.txt
	echo; echo "The chapters"; cat Saved/StoryChapters.txt
	echo "$(grep -cE "^[a-z0-9_]+ +alone" Saved/StoryChapters.txt) alone, $(grep -cE "^[a-z0-9_]+ +with help" Saved/StoryChapters.txt) with help, $(grep -cE "^[a-z0-9_]+ +stopped" Saved/StoryChapters.txt) stopped, $(grep -c "not reached" Saved/StoryChapters.txt) not reached"
}
PID=""; trap '[ -n "$PID" ] && kill "$PID" 2>/dev/null; chapters' EXIT; trap 'exit 130' INT TERM
END=$((SECONDS + MINUTES * 60 + 300)); SHOWN=0; STARTS=0
[ -n "${RESUME:-}" ] && [ -f "$OUT" ] && SHOWN=$(wc -l <"$OUT")
show() { # what is new
	[ -f "$OUT" ] || return 0
	local now; now=$(wc -l <"$OUT")
	if [ "$now" -gt "$SHOWN" ]; then sed -n "$((SHOWN + 1)),${now}p" "$OUT"; SHOWN=$now; LAST=$SECONDS; fi
}
finished() { [ -f "$OUT" ] && tail -n 1 "$OUT" | grep -q "^result:"; }
echo "The story on $MAP"
while :; do
	STARTS=$((STARTS + 1)); BEFORE=$SHOWN; LEFT=$(((END - SECONDS - 300) / 60)); [ "$LEFT" -ge 1 ] || LEFT=1
	[ -f "$LOG" ] && [ "$STARTS" -gt 1 ] && mv -f "$LOG" "Saved/Logs/Story_$((STARTS - 1)).log"
	"$EDITOR" "$PWD/BonnieClyde.uproject" "$MAP?game=/Script/BCOnline.BCOnlineGameMode" -game -BCSkipTitle -unattended -nosound -nosplash "${LOOK[@]}" ${SLICE[@]+"${SLICE[@]}"} \
		-BCStoryTest="$WHAT" -BCStorySpeed="$SPEED" -BCStoryMinutes="$LEFT" -BCStoryAnswer="$ANSWER" ${AGAIN[@]+"${AGAIN[@]}"} -abslog="$LOG" >/dev/null 2>&1 &
	PID=$!; LAST=$SECONDS
	while kill -0 "$PID" 2>/dev/null; do
		sleep 2; show
		if finished; then sleep 15; kill "$PID" 2>/dev/null; break; fi
		# The first start compiles shaders and loads the country. After that a stage takes three minutes at the most.
		QUIET=420; [ "$SHOWN" -eq "$BEFORE" ] && QUIET=1200
		if [ $((SECONDS - LAST)) -gt "$QUIET" ] || [ "$SECONDS" -gt "$END" ]; then echo "It hangs. Stopped." >&2; kill -9 "$PID" 2>/dev/null; break; fi
	done
	wait "$PID" 2>/dev/null; crc_after "$PID" "$LOG"; PID=""; show
	finished && break
	if [ "$SHOWN" -eq "$BEFORE" ]; then echo "It ended without a line. See $LOG" >&2; grep -E "Fatal error|Assertion failed|Ensure condition" "$LOG" 2>/dev/null | head -5 >&2; exit 2; fi
	if [ "$SECONDS" -gt "$END" ] || [ "$STARTS" -ge 45 ]; then echo "Stopped after $STARTS starts. RESUME=1 goes on." >&2; exit 1; fi
	echo "-- the program ended in the middle; again, after that mission (start $((STARTS + 1)))"
	grep -E "Fatal error|Assertion failed" "$LOG" 2>/dev/null | head -3
	AGAIN=(-BCStoryResume)
done
if grep -q "^NO " "$OUT" || ! tail -n 1 "$OUT" | grep -q ", 0 NO in all"; then exit 1; fi
exit 0
