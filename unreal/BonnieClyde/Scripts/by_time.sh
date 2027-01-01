#!/bin/bash
# The whole game as an app by a given hour, without anybody watching. Compile, assets, Grapevine as a first app, the whole map for as long as there is time, then the app again with it.
#   Scripts/by_time.sh                  the first app as early as possible, everything within four and a half hours from now
#   UNTIL=1798700000 Scripts/by_time.sh a fixed end, in seconds since 1970
# Every line that matters goes to Saved/Logs/by_time.txt. Safe to run again: finished parts are skipped. It installs nothing and uploads nothing.
#   STEPS=vehicles,slice                  only these steps of build_all.py, whether they are new or not. Without STEPS: every step whose sources have changed. STEPS=none for none
#   TOGETHER=0                            does not build the map while the first app is cooked (needs 64 GB of memory)
set -uo pipefail
cd "$(dirname "$0")/.." || exit 1
UNTIL="${UNTIL:-$(($(date +%s) + 270 * 60))}"; STEPS="${STEPS:-}"
export UE_ROOT="${UE_ROOT:-$(for u in "/Users/Shared/Epic Games"/UE_5.[89]; do [ -x "$u/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor" ] && { echo "$u"; break; }; done)}"
EDITOR="$UE_ROOT/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor"
[ -d /Applications/Xcode.app ] && export DEVELOPER_DIR=/Applications/Xcode.app/Contents/Developer
mkdir -p Saved/Logs Saved/Package/Grapevine Saved/Package/Whole; NOTE="$PWD/Saved/Logs/by_time.txt"
say() { echo "$(date +%H:%M) $*" | tee -a "$NOTE"; }
left() { echo $(((UNTIL - $(date +%s)) / 60)); }
command -v caffeinate >/dev/null && caffeinate -dims -w $$ &
say "==== start, $(left) minutes left, $(git rev-parse --short HEAD)"

Scripts/build_mac.sh editor >Saved/Logs/by_time_editor.log 2>&1 || { say "THE EDITOR DOES NOT COMPILE:"; grep -E 'error:' Saved/Logs/by_time_editor.log | head -40 | tee -a "$NOTE"; exit 1; }
# "Play Grapevine.command" is waiting or somebody plays: they go first and have the computer for themselves, for an hour at most.
PLAY=Saved/play_first; HELD=0
while [ -f "$PLAY" ] && kill -0 "$(cat "$PLAY")" 2>/dev/null && [ "$HELD" -lt 3600 ]; do [ "$HELD" = 0 ] && say "Grapevine is being played, the rest waits"; sleep 5; HELD=$((HELD + 5)); done
UNTIL=$((UNTIL + HELD))
Scripts/build_mac.sh game >Saved/Logs/by_time_game.log 2>&1 || { say "THE GAME DOES NOT COMPILE:"; grep -E 'error:' Saved/Logs/by_time_game.log | head -40 | tee -a "$NOTE"; exit 1; }
say "compiled, $(left) minutes left"

if [ "$STEPS" != none ]; then
	rm -f Saved/BCImport/result.txt
	BC_STEPS="$STEPS" bash Scripts/editor_until.sh Saved/BCImport/result.txt "$EDITOR" "$PWD/BonnieClyde.uproject" -nosplash -unattended -abslog="$PWD/Saved/Logs/by_time_steps.log" -ExecCmds="py build_steps.py" &
	E=$!; END=$(($(date +%s) + 60 * 60))
	while kill -0 "$E" 2>/dev/null; do sleep 5; if [ "$(date +%s)" -gt "$END" ]; then say "the assets take longer than 60 minutes, stopped"; kill "$E" 2>/dev/null; fi; done
	wait "$E" 2>/dev/null
	say "assets: $(tr '\n' ' ' <Saved/BCImport/result.txt 2>/dev/null || echo 'the editor stopped, see Saved/Logs/by_time_steps.log')"
fi

first_app() {
	if OUT="$PWD/Saved/Package/Grapevine" WORLD=0 SKIP_BUILD=1 Scripts/package_mac.sh >Saved/Logs/by_time_app1.log 2>&1; then say "APP 1, Grapevine: $(grep -E '\.app$' Saved/Logs/by_time_app1.log | tail -1), $(left) minutes left"
	else say "app 1 failed:"; tail -n 30 Saved/Logs/by_time_app1.log | tee -a "$NOTE"; fi
}
# The last cooking needs time of its own; the shaders of the first one are kept.
export BC_WORLD_UNTIL=$((UNTIL - 80 * 60))
the_map() { say "the whole map, no new step after $(date -r "$BC_WORLD_UNTIL" +%H:%M 2>/dev/null)"; 
	Scripts/world.sh everything >Saved/Logs/by_time_world.log 2>&1 & W=$!
	while kill -0 "$W" 2>/dev/null; do
		sleep 10
		if [ "$(date +%s)" -gt $((UNTIL - 70 * 60)) ]; then
			# One step does not end. The script first, or it would start the editor again.
			say "the map is stopped in the middle of a step"; K="$(pgrep -P "$W" -f editor_until)"; kill "$W" 2>/dev/null; [ -n "$K" ] && kill $K 2>/dev/null; sleep 12; break
		fi
	done
	wait "$W" 2>/dev/null
	say "map: $(tr '\n' ' ' <Content/Data/world_ready.txt 2>/dev/null || echo 'cannot be played yet, see Saved/BCImport/world_report.txt'), $(left) minutes left"; }

# The large map, and an app with it, only for whoever asks for them: WHOLE=1. It is closed in the game (bWholeMap in Config/DefaultBCOnline.ini).
WHOLE="${WHOLE:-0}"
MEMORY=$(($(sysctl -n hw.memsize 2>/dev/null || echo 0) / 1073741824))
if [ "$WHOLE" != 1 ]; then
	first_app
elif [ "${TOGETHER:-1}" != 0 ] && [ "$MEMORY" -ge 64 ]; then
	say "first app and map side by side ($MEMORY GB)"
	first_app & A=$!
	the_map; wait "$A"
else
	first_app; the_map
fi
has_first() { [ -n "$(find Saved/Package/Grapevine/Mac -name '*.app' -type d 2>/dev/null | head -1)" ]; }
has_first || { say "app 1 once more"; first_app; }

if [ "$WHOLE" = 1 ] && [ -f Content/Data/world_ready.txt ]; then
	if OUT="$PWD/Saved/Package/Whole" WORLD=1 SKIP_BUILD=1 Scripts/package_mac.sh >Saved/Logs/by_time_app2.log 2>&1; then
		APP="$(grep -E '\.app$' Saved/Logs/by_time_app2.log | tail -1)"; say "APP 2, THE WHOLE GAME: $APP, $(left) minutes left"
		# Does it stand on its feet? A tour through every place, at most six minutes.
		BIN="$(find "$APP/Contents/MacOS" -type f -perm -u+x | head -1)"; . Scripts/app_box.sh; TOURLOG="$(app_log "$APP" "$PWD/Saved/Logs/by_time_tour.log")"; rm -f "$TOURLOG"; "$BIN" /Game/Generated/World/BC_World -bcplay -BCWorldTour -log -abslog="$TOURLOG" >/dev/null 2>&1 & P=$!
		for _ in $(seq 72); do sleep 5; kill -0 "$P" 2>/dev/null || break; done
		kill -0 "$P" 2>/dev/null && { say "the app still runs after the tour's time, closed"; kill "$P" 2>/dev/null; }
		grep -E 'TOUR|Fatal error|Assertion failed|usage flag' "$TOURLOG" 2>/dev/null | cut -c1-220 | sort -u | head -40 | tee -a "$NOTE"
	else say "app 2 failed, app 1 stays the game:"; tail -n 30 Saved/Logs/by_time_app2.log | tee -a "$NOTE"; has_first || { say "app 1 once more"; first_app; }; fi
fi
say "==== end, $(left) minutes left"
