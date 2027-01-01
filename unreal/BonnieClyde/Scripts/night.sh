#!/bin/bash
# One night on the build computer: compiles a branch, makes what is new, checks, photographs and measures it. In a folder of its own beside this checkout, which stays as it is.
#   Scripts/night.sh                     everything; started again it goes on where it stopped
#   BRANCH=next Scripts/night.sh         another branch than next-compile-1
#   Scripts/night.sh look measure        only these parts, again: get compile game assets import check look measure friends tour
#   NIGHT=/Volumes/Disk/night Scripts/night.sh   another folder; it has to be on the same APFS disk as this one
# Start it when nothing else builds and Unreal is closed. It needs the screen: hands off while it runs. Expected are two to three hours; every part has a limit of its own.
# The assets of this checkout are borrowed by copy-on-write (cp -c): no space, no time, and nothing done to them there is seen here. It installs nothing and uploads nothing.
# Folders that are in the way are moved to <folder>/aside, never removed.
# Result: <folder>/send_back, texts and at most 40 pictures, to be committed by whoever started it as docs/unreal/shots/night_<date>/. This repository is public: names of the user and the computer are taken out.
set -uo pipefail
cd "$(dirname "$0")/.." || exit 2
. Scripts/reporters.sh
MAIN="$PWD"; TOP="$(git rev-parse --show-toplevel)" || exit 2
BRANCH="${BRANCH:-next-compile-1}"; NIGHT="${NIGHT:-$(dirname "$TOP")/bonnie-night}"
GAME="$NIGHT/repo/unreal/BonnieClyde"; BACK="$NIGHT/send_back"; STATE="$NIGHT/state"; LOGS="$NIGHT/logs"
PARTS="get compile game assets import check look measure friends tour"
VIEWS="street_dawn street_noon street_sunset street_night street_dust street_rain bank_inside face hands_gun figure car_close crowd"
case "$MAIN" in "$NIGHT"/*) echo "Please start this from the ordinary checkout, not from the one of the night."; exit 2 ;; esac
WANTED="${*:-$PARTS}"
for part in $WANTED; do case " $PARTS " in *" $part "*) ;; *) echo "There is no part $part. There are: $PARTS"; exit 2 ;; esac; done
if [ -e "$NIGHT" ] && [ ! -f "$NIGHT/.bonnie-night" ]; then echo "$NIGHT is there already and was not made by this script. Set NIGHT to another folder."; exit 2; fi
# Only the programs themselves: not a shell in whose text one of these names stands, such as the one that started this.
OTHERS="$(pgrep -f '^([^ ]*/)?(ba)?sh [^ ]*(second_mac|by_time|world|check_next|measure_new|measure_friends|tour)\.sh|^/[^-]*/UnrealEditor .*BonnieClyde.uproject' | head -n 1)"
if [ -n "$OTHERS" ]; then
	echo "Something still builds, or Unreal is open: $(ps -o command= -p "$OTHERS" | cut -c1-120). Please start this again when it has ended."; exit 2
fi
export UE_ROOT="${UE_ROOT:-$(for u in "/Users/Shared/Epic Games"/UE_5.[89]; do [ -x "$u/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor" ] && { echo "$u"; break; }; done)}"
[ -d "$UE_ROOT" ] || { echo "Unreal was not found. Set UE_ROOT."; exit 2; }
[ -d /Applications/Xcode.app ] && export DEVELOPER_DIR=/Applications/Xcode.app/Contents/Developer
mkdir -p "$STATE" "$LOGS" "$BACK" || exit 2
if [ -f "$STATE/running" ] && kill -0 "$(cat "$STATE/running")" 2>/dev/null; then echo "A night is running already."; exit 2; fi
echo $$ > "$STATE/running"
touch "$NIGHT/.bonnie-night"; SUMMARY="$BACK/summary.txt"
command -v caffeinate >/dev/null && caffeinate -dims -w $$ &

# ---------------------------------------------------------------- helpers
clean() { sed -e "s#$NIGHT#night#g" -e "s#$HOME#~#g" -e "s#$(id -un)#user#g" -e "s#$(id -F 2>/dev/null | grep . || echo no-such-name)#user#g" -e "s#$(hostname -s 2>/dev/null || echo no-such-host)#computer#g"; }
free_gb() { df -g "$NIGHT" 2>/dev/null | awk 'NR==2 {print $4}'; }
aside() { [ ! -e "$1" ] || { mkdir -p "$NIGHT/aside" && mv "$1" "$NIGHT/aside/$(basename "$1")_$(date +%s)_$RANDOM"; }; }
tree_of() { local one; for one in $(pgrep -P "$1" 2>/dev/null); do tree_of "$one"; done; echo "$1"; }
# Whose parent has ended first belongs to nobody any more and would not be found a second time: so all numbers are taken before the first is stopped.
stop_tree() { local all; all="$(tree_of "$1")"; kill -TERM $all 2>/dev/null; sleep "${PAUSE:-10}"; kill -KILL $all 2>/dev/null; }
JOB=""; RAN=""
trap '[ -z "$JOB" ] || stop_tree "$JOB"' EXIT
trap 'exit 130' INT TERM
# limit <minutes> <log> <command...>: 124 when the time was over. Only what was started here is stopped.
limit() {
	local end log="$2" code; end=$(($(date +%s) + $1 * ${MINUTE:-60})); shift 2
	"$@" > "$log" 2>&1 < /dev/null &
	JOB=$!; RAN=$JOB
	while kill -0 "$JOB" 2>/dev/null; do
		if [ "$(date +%s)" -ge "$end" ]; then stop_tree "$JOB"; wait "$JOB" 2>/dev/null; JOB=""; return 124; fi
		sleep "${BEAT:-3}"
	done
	wait "$JOB"; code=$?; JOB=""; return "$code"
}
errors_of() { # every error once
	grep -hE '(error|Error)( [A-Z0-9]+)?:|Undefined symbols|referenced from|not found for architecture|Unable to find|Could not find' "$@" | sed "s#$GAME/##g" | awk '!seen[$0]++' | head -200
}
COMMIT="$(cat "$STATE/commit" 2>/dev/null)"
is_done() { [ "$(cat "$STATE/$1" 2>/dev/null)" = "$COMMIT" ] && [ -n "$COMMIT" ]; }
# line <part> <ok|FAILED|time over|left out> <words>: one line for each part, the last word counts
line() {
	touch "$STATE/lines"; grep -v "^$1	" "$STATE/lines" > "$STATE/lines.new"; printf '%s\t%s\t%s\n' "$1" "$2" "$3" >> "$STATE/lines.new"; mv "$STATE/lines.new" "$STATE/lines"
	echo "$(date +%H:%M)  $1: $2. $3"
	summary
}
summary() {
	{
		echo "night.sh, $(date -u '+%Y-%m-%d %H:%M') UTC, branch $BRANCH, commit ${COMMIT:0:12}, $(basename "$UE_ROOT")"
		for part in $PARTS; do awk -F'\t' -v p="$part" '$1 == p {printf "%-8s %-10s %s\n", $1, $2, $3}' "$STATE/lines" 2>/dev/null; done
	} | clean > "$SUMMARY"
}
took() { echo "$((($(date +%s) - BEGAN + 30) / 60)) minutes"; }

# ---------------------------------------------------------------- the parts. Each returns 0 when it is done for this commit
get() {
	local url new
	url="$(git -C "$TOP" remote get-url origin)" || return 1
	[ -d "$NIGHT/repo/.git" ] || { git init -q "$NIGHT/repo" && git -C "$NIGHT/repo" remote add origin "$url"; } || return 1
	limit 20 "$LOGS/get.txt" git -C "$NIGHT/repo" fetch -q --depth 1 origin "$BRANCH" || { line get FAILED "GitHub did not answer, or there is no branch $BRANCH"; return 1; }
	new="$(git -C "$NIGHT/repo" rev-parse FETCH_HEAD)"
	if [ "$new" != "$COMMIT" ]; then
		GIT_LFS_SKIP_SMUDGE=1 git -C "$NIGHT/repo" checkout -q -f -B night "$new" 2>"$LOGS/get.txt" || { line get FAILED "the files could not be written"; return 1; }
		# The few assets in git are notes for LFS; the real ones are borrowed, and git should not mind.
		(cd "$NIGHT/repo" && git ls-files -z "unreal/BonnieClyde/Content/Generated" | git update-index -z --skip-worktree --stdin)
		# Another commit: every part begins anew, and the results of the last one go aside.
		if [ -n "$COMMIT" ]; then aside "$BACK"; aside "$STATE/lines"; mkdir -p "$BACK"; fi
		for part in $PARTS; do echo new > "$STATE/$part"; done
		COMMIT="$new"; echo "$new" > "$STATE/commit"
	fi
	line get ok "$(git -C "$NIGHT/repo" log -1 --format='%h %s' | cut -c1-80)"
}
compile_target() { # part, target, words
	mkdir -p "$GAME/Saved/Logs"
	limit 90 "$LOGS/$1.txt" bash "$GAME/Scripts/build_mac.sh" "$2"; local code=$?
	aside "$BACK/errors_$1.txt"
	if [ "$code" = 0 ]; then line "$1" ok "the $3 compiles, $(took), $(grep -c 'warning:' "$LOGS/$1.txt") warnings"; return 0; fi
	{ echo "$3, $BRANCH ${COMMIT:0:12}, $(basename "$UE_ROOT"), $(xcodebuild -version 2>/dev/null | head -1)"; errors_of "$LOGS/$1.txt"; echo; tail -n 15 "$LOGS/$1.txt"; } | clean | cut -c1-400 > "$BACK/errors_$1.txt"
	if [ "$code" = 124 ]; then line "$1" "time over" "the $3 was not compiled in 90 minutes"; else line "$1" FAILED "the $3 does not compile, $(errors_of "$LOGS/$1.txt" | grep -c 'error') errors: errors_$1.txt"; fi
	return 1
}
compile() { compile_target compile editor "editor program"; }
game() { compile_target game game "game program"; }
assets() {
	local item mark before disk; before="$(free_gb)"; disk="$(df "$NIGHT" | awk 'NR==2 {print $1}')"
	[ -f "$MAIN/Content/Generated/Slice/L_Grapevine.umap" ] || { line assets FAILED "this checkout has no Grapevine to borrow"; return 1; }
	# cp -c copies in the ordinary way where it cannot clone, and that would fill the disk.
	if [ "$(df "$MAIN" | awk 'NR==2 {print $1}')" != "$disk" ] || ! mount | grep "^$disk " | grep -q apfs; then
		line assets FAILED "$NIGHT is not on the same APFS disk, so the assets cannot be borrowed without space"; return 1
	fi
	[ "${before:-0}" -ge 40 ] || { line assets FAILED "only ${before:-0} GB are free, 40 are needed"; return 1; }
	for item in SourceArt Content/Generated Saved/BCImport Saved/BCPeople Saved/bc_characters.json; do
		mark="$STATE/have_$(echo "$item" | tr '/' '_')"
		[ -e "$MAIN/$item" ] && [ ! -f "$mark" ] || continue
		# Through a link the copy would lead back to the files of this checkout.
		if [ -L "$MAIN/$item" ] || [ -n "$(find "$MAIN/$item" -type l -print 2>/dev/null | head -n 1)" ]; then line assets FAILED "$item is or holds a link to another place, so it cannot be borrowed safely"; return 1; fi
		# First under another name: a copy that was interrupted must not pass for a whole one.
		mkdir -p "$(dirname "$GAME/$item")"; aside "$GAME/$item.part"
		limit 30 "$LOGS/assets.txt" cp -cRp "$MAIN/$item" "$GAME/$item.part" || { line assets FAILED "$item could not be borrowed: $(tail -n 1 "$LOGS/assets.txt" | clean)"; return 1; }
		aside "$GAME/$item"; mv "$GAME/$item.part" "$GAME/$item" && touch "$mark"
		[ "$(free_gb)" -ge $((before - 15)) ] || { line assets FAILED "the copy takes space, which it should not: stopped"; return 1; }
	done
	# The logs say when each step ran, for build_inputs.py. What was finished there is not finished here.
	mkdir -p "$GAME/Saved/Logs"; cp -p "$MAIN"/Saved/Logs/bc_assets*.log "$MAIN"/Saved/Logs/by_time_steps*.log "$GAME/Saved/Logs/" 2>/dev/null
	for item in second_mac_done result.txt grapevine_ready; do aside "$GAME/Saved/BCImport/$item"; done
	line assets ok "borrowed, $((before - $(free_gb))) GB of space taken"
}
import() {
	local code people
	# BC_HISTORY: which commit the borrowed assets were made from stands in the git of the ordinary checkout. It is only read.
	limit 180 "$LOGS/import.txt" env FOR=grapevine PART=all BC_HISTORY="$MAIN" bash "$GAME/Scripts/second_mac.sh"; code=$?
	{ grep -E '^(done|failed):|^ART MISSING|^MISSING|^[0-9][0-9]:[0-9][0-9]  ' "$LOGS/import.txt"; echo; echo "Errors of the import, each once:"
		grep -hE 'LogPython: Error|: Error: ' "$GAME/Saved/Logs/bc_assets.log" 2>/dev/null | sed -E 's/^\[[^]]*\]\[[^]]*\]//' | awk '!seen[$0]++' | head -80; } | clean | cut -c1-400 > "$BACK/import.txt"
	people="$(grep -ho 'characters: [0-9]* people, .*' "$GAME/Saved/Logs/bc_assets.log" 2>/dev/null | tail -n 1)"
	case "$code" in
		0) line import ok "$(took). $(sed -n 's/^failed: /failed steps: /p' "$GAME/Saved/BCImport/result.txt" 2>/dev/null). $people" ;;
		5) line import "not complete" "$(took). $(sed -n 's/^failed: /failed steps: /p' "$GAME/Saved/BCImport/result.txt" 2>/dev/null). $people" ;;
		124) line import "time over" "not finished in three hours; started again it goes on"; return 1 ;;
		*) line import FAILED "code $code: import.txt"; return 1 ;;
	esac
}
playable() { [ -f "$GAME/Content/Generated/Slice/L_Grapevine.umap" ] || { line "$1" "left out" "Grapevine is not built"; return 1; }; }
check() {
	playable check || return 1
	limit 80 "$LOGS/check.txt" bash "$GAME/Scripts/check_next.sh"; local code=$?
	[ "$code" = 2 ] && { line check FAILED "it could not begin: $(tail -n 1 "$LOGS/check.txt" | clean)"; return 1; }
	clean < "$GAME/Saved/CheckNext/send_back.txt" 2>/dev/null | cut -c1-400 > "$BACK/check.txt"
	clean < "$GAME/Saved/CheckNext/bank_steps.txt" 2>/dev/null | cut -c1-300 | head -400 > "$BACK/check_bank_steps.txt"
	[ "$code" = 124 ] && { line check "time over" "$(sed -n 2p "$BACK/check.txt")"; return 1; }
	# What failed in it is a result as well, so the part is done.
	line check "$([ "$code" = 0 ] && echo ok || echo "ok, but")" "$(sed -n 2p "$BACK/check.txt"), $(took)"
}
look() {
	playable look || return 1
	local name="night_${COMMIT:0:8}" log="$GAME/Saved/Logs/bc_look.log" shots="$NIGHT/repo/docs/unreal/shots/look" n
	aside "$shots/$name"
	# shellcheck disable=SC2086
	limit 35 "$LOGS/look.txt" "$UE_ROOT/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor" "$GAME/BonnieClyde.uproject" "/Game/Generated/Slice/L_Grapevine?game=/Script/BCOnline.BCOnlineGameMode?Cast=clyde" \
		-game -windowed -ResX=2560 -ResY=1440 -ForceRes -nosplash -bcplay -unattended -BCUser=night -abslog="$log" -ExecCmds="BC.Look $name $VIEWS quit"
	crc_after "$RAN" "$log"
	n="$(find "$shots/$name" -name '*.jpg' ! -name 'sheet*' 2>/dev/null | wc -l | tr -d ' ')"
	[ "$n" -gt 0 ] || { line look FAILED "no picture: $(grep -m1 -E 'Fatal error|Assertion failed|Critical error' "$log" 2>/dev/null | cut -c1-200 | clean)"; return 1; }
	line look "$([ "$n" -ge 12 ] && echo ok || echo "ok, but")" "$n of 12 views, $(took)"
}
measure() {
	playable measure || return 1
	limit 35 "$LOGS/measure.txt" env MINUTES=30 bash "$GAME/Scripts/measure_new.sh"; local code=$?
	clean < "$GAME/Saved/Profiling/BCPerf/new_send_back.txt" 2>/dev/null > "$BACK/measure.txt"
	[ -s "$BACK/measure.txt" ] || { line measure FAILED "no numbers"; return 1; }
	line measure "$([ "$code" = 0 ] && echo ok || echo "ok, but")" "measure.txt, $(took)"
}
# Dallas, and what a friend costs the host.
friends() {
	playable friends || return 1
	limit 26 "$LOGS/friends.txt" env MINUTES=24 bash "$GAME/Scripts/measure_friends.sh"; local code=$?
	clean < "$GAME/Saved/Profiling/BCPerf/friends_send_back.txt" 2>/dev/null > "$BACK/friends.txt"
	[ -s "$BACK/friends.txt" ] || { line friends FAILED "no numbers"; return 1; }
	line friends "$([ "$code" = 0 ] && echo ok || echo "ok, but")" "friends.txt, $(took)"
}
# The whole map, when the ordinary checkout has built it: it is borrowed with the other assets, so new places of this branch are not in it.
tour() {
	[ "${WHOLE:-0}" = 1 ] && [ -f "$GAME/Content/Generated/World/BC_World.umap" ] || { line tour "left out" "the large map is closed; WHOLE=1 visits it"; return 0; }
	limit 25 "$LOGS/tour.txt" env MINUTES=24 bash "$GAME/Scripts/tour.sh"; local code=$? from="$GAME/Saved/Profiling/BCPerf/Tour"
	[ "$code" = 2 ] && { line tour FAILED "it could not begin: $(tail -n 1 "$LOGS/tour.txt" | clean)"; return 1; }
	if [ -f "$from/send_back/tour.txt" ]; then clean < "$from/send_back/tour.txt" > "$BACK/tour.txt"; else clean < "$from/tour.txt" 2>/dev/null > "$BACK/tour.txt"; fi
	[ -s "$BACK/tour.txt" ] || { line tour FAILED "no table"; return 1; }
	line tour "$([ "$code" = 0 ] && echo ok || echo "ok, but")" "tour.txt, the worst place first, $(took)"
}
# At most 40 pictures of 300 KB, the twelve views first, then those of the tour. Those of an earlier start are written over or go aside.
pictures() {
	local file to count=0 q new="$NIGHT/pictures.new"
	aside "$new"; mkdir -p "$new"
	while IFS= read -r file; do
		[ "$count" -lt 40 ] || break
		case "$file" in */look/*) to="look_$(basename "${file%.*}").jpg" ;; */Tour/*) to="$(basename "${file%.*}").jpg" ;; *) to="check_$(basename "${file%.*}").jpg" ;; esac
		for q in 75 60 45 30; do
			sips -s format jpeg -s formatOptions "$q" -Z 1600 "$file" --out "$new/$to" >/dev/null 2>&1 || break
			[ "$(wc -c < "$new/$to")" -gt 307200 ] || { count=$((count + 1)); break; }
		done
	done < <(find "$NIGHT/repo/docs/unreal/shots/look/night_${COMMIT:0:8}" -name '*.jpg' ! -name 'sheet*' 2>/dev/null | sort; find "$GAME/Saved/Profiling/BCPerf/Tour/send_back" -name '*.jpg' 2>/dev/null | sort; find "$GAME/Saved/CheckNext" -maxdepth 1 \( -name '*.png' -o -name '*.jpg' \) 2>/dev/null | sort)
	aside "$BACK/pictures"; mkdir -p "$BACK/pictures"
	find "$new" -name '*.jpg' -size -601 -exec mv {} "$BACK/pictures/" \;
	find "$BACK/pictures" -name '*.jpg' | wc -l | tr -d ' '
}

# ---------------------------------------------------------------- the night
echo "$(date +%H:%M)  The night begins: $BRANCH in $NIGHT"
BEGAN=$(date +%s); ALL=0
# Which commit it is has to be known before anything else.
if [ $# = 0 ]; then get || ALL=1; WANTED="${PARTS#get }"; fi
if [ "$ALL" = 0 ]; then
	[ -n "$COMMIT" ] || [ "$WANTED" = get ] || { echo "Nothing has been fetched yet: start this once without words."; exit 2; }
	for part in $WANTED; do
		if [ $# = 0 ] && is_done "$part"; then echo "$(date +%H:%M)  $part: done before"; continue; fi
		BEGAN=$(date +%s)
		if "$part"; then
			[ "$part" = get ] || echo "$COMMIT" > "$STATE/$part"
		else
			ALL=1; echo failed > "$STATE/$part"
			# Without a program or the assets nothing after it makes sense.
			case "$part" in get|compile|game|assets) echo "$(date +%H:%M)  The rest is left out."; break ;; esac
		fi
	done
fi
echo "$(date +%H:%M)  $(pictures) pictures, $(du -sh "$BACK" | cut -f1) in all"
echo; cat "$SUMMARY" 2>/dev/null
echo; echo "Please copy this folder to docs/unreal/shots/night_$(date +%Y-%m-%d)/ and commit it: $BACK"
exit "$ALL"
