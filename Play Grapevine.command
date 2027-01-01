#!/bin/bash
# Double click in the Finder: plays Grapevine from the project, before there is an app. The game starts only when this copy is complete (Scripts/complete.sh), never beside an import
# or a compile, and never twice. When something is missing and nothing is being built, it is built first. For developers: INCOMPLETE=1 starts what is there.
cd "$(dirname "$0")/unreal/BonnieClyde" || exit 1
UE_ROOT="${UE_ROOT:-$(for u in "/Users/Shared/Epic Games"/UE_5.[89]; do [ -x "$u/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor" ] && { echo "$u"; break; }; done)}"
EDITOR="$UE_ROOT/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor"
[ -x "$EDITOR" ] || { echo; echo "Unreal was not found: please install Unreal Engine 5.9 in the Epic Games Launcher, and then double-click this file again."; exit 1; }
# Only bash that runs one of the two, see Update and Play.command, from where the functions that stop something are.
SCRIPTS='^[^ ]*bash ([^-].*/)?Scripts/(second_mac|by_time)\.sh'
IMPORT='UnrealEditor.*BonnieClyde\.uproject.*build_steps\.py'
WORK="Scripts/(second_mac|by_time)\\.sh|build_mac\\.sh|build_(steps|world)\\.py|UnrealBuildTool|WorldPartitionBuilder|RunUAT|BuildCookRun"
GAMES='UnrealEditor.*BonnieClyde\.uproject.* -game'
# What the import is doing, in one line a minute, read from its log. The bar in Unreal counts steps and can stand still for half an hour.
STEPS_ALL="sandbox materials import_art stage environment slice characters vehicles combat interaction ai life minigames audio ui brands world missions"
SAID=0
tell() {
	local log=Saved/Logs/bc_assets.log done now left more total quiet
	[ $(($(date +%s) - SAID)) -ge 60 ] || return 0
	SAID=$(date +%s)
	if ! pgrep -f 'build_steps\.py' >/dev/null; then
		if pgrep -f 'build_mac\.sh|UnrealBuildTool' >/dev/null; then echo "$(date +%H:%M)  Compiling the program, 5 to 20 minutes."; else echo "$(date +%H:%M)  Preparing."; fi
		return 0
	fi
	# The import says itself how far it is (Content/Python/bc/keep.py). What follows below is for one that was started before it could.
	if [ -s Saved/BCImport/progress.txt ]; then echo "$(date +%H:%M)  $(head -n 1 Saved/BCImport/progress.txt)"; return 0; fi
	[ -f "$log" ] || return 0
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
# "People, Sounds (about 64 minutes)" from the lines of complete.sh.
in_words() { echo "$1" | awk -F'|' '{a = a (NR > 1 ? ", " : "") $1; m += $2} END {print a (m ? " (about " m " minutes)" : "")}'; }
# Not Unreal's store of finished shaders and its recorder, which serve every Unreal project of this Mac.
stop_tree() {
	local one
	case "$(ps -ww -o command= -p "$1" 2>/dev/null | sed 's/ -.*//')" in *[Zz]en[Ss]erver*|*UnrealTraceServer*) return 0 ;; esac
	for one in $(pgrep -P "$1" 2>/dev/null); do stop_tree "$one"; done
	kill "$1" 2>/dev/null; STOPPED="$STOPPED $1"
}
# Is process $1 at work in this copy of the game, and not in another one?
in_this_copy() {
	local what; what="$(ps -ww -o command= -p "$1" 2>/dev/null)"
	if [[ "$what" =~ ^/[^-]*/UnrealEditor(-Cmd)?\  ]]; then case "$what" in *"$PWD/"*BonnieClyde.uproject*|*"$(pwd -P)/"*BonnieClyde.uproject*) return 0 ;; *) return 1 ;; esac; fi
	[[ "$what" =~ ^[^\ ]*bash\  ]] && [ "$(lsof -a -p "$1" -d cwd -Fn 2>/dev/null | sed -n 's/^n//p')" = "$(pwd -P)" ]
}
# The numbers of what matches $1 and belongs to this copy.
mine() { local one; for one in $(pgrep -f "$1" 2>/dev/null); do ! in_this_copy "$one" || echo "$one"; done; }
running() { [ -n "$(mine "$1")" ]; }
# Number and birth of what stop_tree has asked to end, as far as it still runs. After a while a number can belong to somebody else.
alive() { [ -z "$STOPPED" ] || ps -o pid= -o lstart= -p "$(echo $STOPPED | tr ' ' ',')" 2>/dev/null; }
# Gives them 20 seconds to end by themselves.
end_stopped() {
	local was; was="$(alive)"
	sleep "${PAUSE:-20}"
	alive | while IFS= read -r one; do if echo "$was" | grep -qxF -- "$one"; then kill -9 ${one%%[!0-9 ]*} 2>/dev/null; fi; done
	STOPPED=""
}

# One window and one game.
mkdir -p Saved/Logs Saved/BCImport 2>/dev/null
# The words of the tools are for Claude, not for this window.
if : 2>/dev/null >> Saved/Logs/play_tools.txt; then exec 2>> Saved/Logs/play_tools.txt; else exec 2>/dev/null; fi
ME=Saved/play_window
if [ -f "$ME" ] && [ "$(cat "$ME")" != "$$" ] && kill -0 "$(cat "$ME")" 2>/dev/null && ps -o command= -p "$(cat "$ME")" | grep -q 'Play Grapevine'; then
	echo; echo "Another window of Play Grapevine is open already and starts the game as soon as it can. You can close this one."; exit 0
fi
echo $$ > "$ME"; trap 'rm -f "$ME" Saved/play_first' EXIT
if running "$GAMES"; then
	echo; echo "The game is open already. If you see no game, press Return and I close it for you."
	STOPPED=""
	while running "$GAMES"; do
		if read -r -t 5 answer; then for one in $(mine "$GAMES"); do stop_tree "$one"; done; end_stopped; sleep 1; fi
		[ -t 0 ] || sleep 5
	done
fi

# What Unreal has left running after an earlier import: it took a whole core for hours, and the game stuttered beside it.
. Scripts/reporters.sh; CRC_LATER=1
LEFT="$(crc_sweep)"
[ "$LEFT" = 0 ] || { echo; echo "I closed $LEFT leftover helper program$([ "$LEFT" = 1 ] || echo s) of Unreal that slowed your Mac down."; }

# The complete game from before the last update, which "Update and Play.command" puts aside. It counts only with the Unreal it was made with.
OLD="$PWD/Saved/Old game"
old_game() { [ -f "$OLD/BonnieClyde.uproject" ] && [ "$(cat "$OLD/engine" 2>/dev/null)" = "$(grep -E '"(MajorVersion|MinorVersion|PatchVersion)"' "$UE_ROOT/Engine/Build/Build.version" 2>/dev/null | tr -cd '0-9\n' | paste -sd . -)" ]; }
# Asks before the game from before the update is started: nobody is to take it for the newest one.
ask_old() {
	local answer
	while read -r -t 1 answer; do :; done
	echo "$1 To play the OLDER version instead, press Return. Otherwise close this window."
	read -r answer
}
start() { # project, log
	# What happened the last time stays: after a crash the next start must not take its report away. The five newest.
	if [ -s "$2" ]; then mv -f "$2" "${2%.log}_before_$(date +%Y%m%d_%H%M%S).log"; ls -t "${2%.log}"_before_*.log | tail -n +6 | while IFS= read -r one; do rm -f "$one"; done; fi
	rm -f "$2"; BEGAN=$(date +%s)
	# The whole screen, as in the app: letters are sharp then. WINDOW=1 for a window, in pixels of the screen.
	crc_run "$EDITOR" "$1" -game ${WINDOW:+-windowed -ResX=2880 -ResY=1620} -BCAppSaves -SaveToUserDir ${INCOMPLETE:+-BCIncomplete} -abslog="$2" >/dev/null 2>&1
}

BUILT=no; SHOWN=""; ASKED=no; STOPPED=""
while :; do
	LACK="$(bash Scripts/complete.sh)"
	if [ -n "$LACK" ] && [ -n "${INCOMPLETE:-}" ]; then echo; echo "Not complete, started all the same: $(in_words "$LACK")"; LACK=""; fi
	if pgrep -f "$WORK" >/dev/null 2>&1; then
		if [ -z "$LACK" ] && pgrep -f 'Scripts/by_time\.sh' >/dev/null 2>&1 && ! pgrep -f 'build_mac\.sh|build_steps\.py' >/dev/null 2>&1; then
			if [ "$ASKED" = no ]; then
				ASKED=yes; while read -r -t 1 answer; do :; done
				echo; echo "Grapevine is complete, but your Mac is still making the large map and the app, and the game would stutter beside that. Press Return to stop that and play now, or just wait."
			fi
			if read -r -t 10 answer; then
				for one in $(mine "$SCRIPTS"); do stop_tree "$one"; done
				end_stopped
				# "Update and Play.command" goes on with it.
				touch Saved/BCImport/map_stopped
			fi
			[ -t 0 ] || sleep 5
		else
			[ "$SHOWN" = building ] || { SHOWN=building; echo; echo "Your Mac is still building the game. It starts by itself when everything is there; you can leave this window open.${LACK:+ Still missing: $(in_words "$LACK").}"; }
			# The import is done and written down, but Unreal does not close by itself: seen before. Three minutes, then it is closed, so that the rest can go on.
			if [ -n "$(find Saved/BCImport/result.txt -mmin +3 2>/dev/null)" ] && running "$IMPORT"; then echo "The import is finished. Closing Unreal, which did not close by itself."; for one in $(mine "$IMPORT"); do kill -9 "$one" 2>/dev/null; done; fi
			tell; sleep "${BEAT:-10}"
		fi
		continue
	fi
	[ -n "$LACK" ] || break
	if old_game; then
		echo; echo "The newest version is not complete: $(in_words "$LACK") missing. To finish it, double-click Update and Play.command."
		ask_old "" || exit 1
		start "$OLD/BonnieClyde.uproject" "$PWD/Saved/Logs/play_old.log"
		echo; echo "The game has ended."; exit 0
	fi
	if [ "$BUILT" = yes ] || [ "${BUILD:-1}" = 0 ]; then
		command -v pbcopy >/dev/null && { echo "Missing: $(in_words "$LACK")"; cat Saved/BCImport/result.txt 2>/dev/null; tail -n 40 Saved/Logs/play_build.txt 2>/dev/null; } | pbcopy
		echo; echo "This copy of the game is not complete, so I do not start it. Missing: $(in_words "$LACK"). Please go to the chat with Claude and press Command + V."; exit 1
	fi
	echo; echo "This copy of the game is not complete. Missing: $(in_words "$LACK"). I make that now, and the game starts by itself afterwards. Unreal opens and closes in between; please leave its window alone."
	BUILT=yes; SHOWN=building; rm -f Saved/BCImport/second_mac_done Saved/BCImport/progress.txt
	FOR=grapevine nohup bash Scripts/second_mac.sh > Saved/Logs/play_build.txt 2>&1 < /dev/null &
	sleep "${BEAT:-10}"
done

# by_time.sh sees this and leaves the computer to the game until it has ended.
echo $$ > Saved/play_first
echo; echo "Starting the game. The first time takes a few minutes: the game prepares the town and shows how long it still needs. If something is wrong while you play, press fn and F9: a report then lies on your desktop, in the folder Grapevine notes."
start "$PWD/BonnieClyde.uproject" "$PWD/Saved/Logs/play.log"
echo; echo "The game has ended."
CRASH='Fatal error|Assertion failed|Unhandled Exception|Critical error'
if [ ! -s Saved/Logs/play.log ] || grep -qE "$CRASH" Saved/Logs/play.log; then
	# The report: what went wrong, and the last lines before it.
	command -v pbcopy >/dev/null && { grep -E "$CRASH|out of memory|Picture:" Saved/Logs/play.log 2>/dev/null | head -n 20; echo ...; tail -n 150 Saved/Logs/play.log 2>/dev/null; } | pbcopy
	echo; echo "The game stopped because of a fault. Please go to the chat with Claude and press Command + V: that is the report. To play on, double-click Play Grapevine.command again."
	# A new version that falls over at the start.
	if [ $(($(date +%s) - BEGAN)) -lt 300 ] && old_game && ask_old "The version from before the update is still here."; then start "$OLD/BonnieClyde.uproject" "$PWD/Saved/Logs/play_old.log"; fi
fi
exit 0
