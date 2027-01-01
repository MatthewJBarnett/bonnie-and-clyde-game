#!/bin/bash
# Double click in the Finder: brings the newest version of the game, builds what is new and starts Grapevine. To play without looking for anything new: Play Grapevine.command.
# It takes nothing away that Git does not know: SourceArt, Saved, Binaries and everything in Content/Generated stay as they are. Files of the project that were changed here are copied
# to unreal/BonnieClyde/Saved/Put aside before the newer ones take their place, and the version that was here stays in Git as refs/before-update/<time>.
# It follows the branch play, which the lead moves only to versions that have been compiled and tried (docs/unreal/second-mac.md), so that friends have the same one. FOLLOW=main takes
# another branch. When a version does not compile here all the same, everything goes back to the one that ran before. Everything stands in functions, because this file is one of those that are replaced while it runs.

GAME=unreal/BonnieClyde; LOG=Saved/Logs/update.txt
# Only bash that runs one of the two: not an editor, a search or a chat that has the name of the file in its command.
BUILDERS='^[^ ]*bash ([^-].*/)?Scripts/(second_mac|by_time)\.sh'
# LINE: the last line on the screen is the one that tell() writes over, so that the window stays calm.
LINE=""
say() { [ -z "$LINE" ] || echo; LINE=""; echo; echo "$*"; }
# The last line of every run: what the person has to do.
finish() { say "$1"; echo; exit "${2:-0}"; }
busy() { running "$BUILDERS"; }
# The game as it was before the update, complete and by itself. Play Grapevine.command starts it when the new one could not be made.
OLD="$GAME/Saved/Old game"
old_game() { [ -f "$OLD/BonnieClyde.uproject" ] && [ "$(cat "$OLD/engine" 2>/dev/null)" = "$(engine)" ]; }
playable() { [ -f "$GAME/Content/Generated/Slice/L_Grapevine.umap" ] && ls "$GAME"/Binaries/Mac/*UnrealEditor-BCLaw.dylib >/dev/null 2>&1; }

# Without anything new: what is here, if there is something.
play_old() {
	# What came before the first released version is the game that did not work. Nobody is led back to that.
	if [ -z "$(ref refs/play/taken)" ] && ! old_game; then finish "$1 $2" 1; fi
	playable || old_game || finish "$1 There is no finished game on this Mac yet, so there is nothing to start. $2" 1
	say "$1 I start the version that is on this Mac."
	bash "Play Grapevine.command"
	finish "$2"
}

# One line a minute at most from a build that is running, whoever has started it.
SAID=""; WHEN=0
tell() {
	local line="" now; now=$(date +%s)
	[ $((now - WHEN)) -ge 60 ] || return 0
	WHEN=$now
	[ -s "$GAME/Saved/BCImport/progress.txt" ] && pgrep -f 'build_steps.py' >/dev/null 2>&1 && line="$(head -n 1 "$GAME/Saved/BCImport/progress.txt")"
	if [ -z "$line" ]; then
		case "$(grep '^== ' "$GAME/$LOG" 2>/dev/null | tail -n 1)" in
			"== Fetching the art"*) line="Fetching new pictures, models and sounds" ;;
			"== Making the assets"*) line="Unreal is starting" ;;
			"== Making the shaders"*) line="Making the picture ready for this Mac. The game opens and closes once by itself" ;;
			"== Is this Mac"*) line="Checking this Mac, then building the program (5 to 20 minutes)" ;;
			*) line="Your Mac is building the program (5 to 20 minutes)" ;;
		esac
	fi
	if [ -t 1 ]; then
		# One line that is written over. Longer than the window it would become two.
		printf '\r\033[K%s' "$(echo "$(date +%H:%M)  $line" | cut -c1-$(($(tput cols 2>/dev/null || echo 80) - 1)))"; LINE=yes
	elif [ "$line" = "$SAID" ]; then echo "$(date +%H:%M)  $line (still at it)"; else echo "$(date +%H:%M)  $line"; fi
	SAID="$line"
}

# This process and everything it has started.
STOPPED=""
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
	if [[ "$what" =~ ^/[^-]*/UnrealEditor(-Cmd)?\  ]]; then case "$what" in *"$PWD/$GAME/"*BonnieClyde.uproject*|*"$(pwd -P)/$GAME/"*BonnieClyde.uproject*) return 0 ;; *) return 1 ;; esac; fi
	[[ "$what" =~ ^[^\ ]*bash\  ]] && [ "$(lsof -a -p "$1" -d cwd -Fn 2>/dev/null | sed -n 's/^n//p')" = "$(pwd -P)/$GAME" ]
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

# An Unreal of ours: the editor, an import or the game.
OURS='UnrealEditor.*BonnieClyde\.uproject'
IMPORT='UnrealEditor.*BonnieClyde\.uproject.*build_(steps|world)\.py'

# Waits until nothing matches $1 any more. The person can press Return to have it closed, because an Unreal that hangs has no window to close.
wait_or_close() {
	local answer
	while read -r -t 1 answer; do :; done
	local one
	while running "$1"; do
		if read -r -t 5 answer; then
			for one in $(mine "$1"); do stop_tree "$one"; done
			end_stopped; sleep 1
		fi
		[ -t 0 ] || sleep 5
	done
}

# What an update before the first released version has left running: it makes the old game, which nobody waits for any more. Only on the Mac of a player, whose copy is cut short.
stop_old_work() {
	local one ours
	[ -z "$(ref refs/play/taken)" ] && [ "$(git rev-parse --is-shallow-repository)" = true ] || return 0
	ours="$(mine "$BUILDERS") $(mine "$IMPORT")"
	[ "$ours" != " " ] || return 0
	say "Your Mac is still working on the old version. I stop that, because the new one replaces it."
	for one in $ours; do stop_tree "$one"; done
	end_stopped; sleep 1
}

# Whole gigabytes that are free.
room() { df -g . 2>/dev/null | awk 'NR==2 {print $4 + 0}'; }

wait_for_others() {
	local answer said="" size now still=0
	stop_old_work
	RESUME=0; [ -f "$GAME/Saved/BCImport/map_stopped" ] && RESUME=1
	while busy; do
		# Only the large map and the apps may be interrupted: they go on afterwards. What Grapevine needs is waited for.
		if pgrep -f 'Scripts/by_time\.sh' >/dev/null 2>&1 && ! pgrep -f 'build_steps.py|build_mac.sh' >/dev/null 2>&1; then
			if [ "$said" != map ]; then
				# A Return from before is no answer to this.
				while read -r -t 1 answer; do :; done
				say "Your Mac is still making the large map and the app; press Return to interrupt that for the update (it goes on afterwards), or just wait."; said=map
			fi
			if read -r -t 10 answer; then
				for one in $(mine "$BUILDERS"); do stop_tree "$one"; done
				# An Unreal without a window that does not end by itself: nobody could close it by hand.
				RESUME=1; end_stopped
				break
			fi
			[ -t 0 ] || sleep 5
		else
			[ "$said" = build ] || say "Your Mac is still building the game from last time, so I wait until that is done and then go on by myself."
			said=build; sleep "${BEAT:-10}"
		fi
		tell
	done
	# An import whose window in Terminal was closed goes on by itself, or hangs after its work. When its log has not grown for ten minutes of being awake, the person is asked; nothing is closed without a Return.
	if running "$IMPORT"; then
		say "Unreal is still importing from last time, so I wait until that is done and then go on by myself."
		size=-1
		while running "$IMPORT"; do
			now="$(cat "$GAME"/Saved/Logs/bc_assets.log "$GAME"/Saved/Logs/by_time_*.log 2>/dev/null | wc -c)"
			if [ "$now" = "$size" ]; then still=$((still + 1)); else still=0; size="$now"; fi
			if [ "$still" -ge 60 ]; then
				say "Unreal has not written anything for ten minutes, so it probably hangs. Press Return and I close it; what it has finished is kept. Or close it yourself."
				wait_or_close "$IMPORT"; break
			fi
			tell; sleep "${BEAT:-10}"
		done
	fi
	if running "$OURS"; then
		say "The game or Unreal is open: please close it, then I go on by myself. If you see no such window, press Return and I close it for you (what is not saved in Unreal is lost)."
		wait_or_close "$OURS"
	fi
	# Windows of Play Grapevine that still wait for the last import would start a second game later.
	for one in $(mine '^[^ ]*bash ([^-].*)?Play Grapevine\.command'); do kill "$one" 2>/dev/null; done
	# What Unreal has left running after an earlier import takes a whole core each.
	if [ -f "$GAME/Scripts/reporters.sh" ]; then
		. "$GAME/Scripts/reporters.sh"; one="$(crc_sweep)"
		[ "$one" = 0 ] || say "I closed $one leftover helper program$([ "$one" = 1 ] || echo s) of Unreal that slowed your Mac down."
	fi
	return 0
}

# What Git calls $1, or nothing.
ref() { git rev-parse -q --verify "$1^{commit}" 2>/dev/null; }

# Everything the game was made of until now: the files of the project, as a commit of their own that belongs to no branch, and the compiled program. On a Mac's disk the copy takes no room.
keep_old() {
	local index tree now
	rm -rf "$GAME/Saved/Before update"; mkdir -p "$GAME/Saved/Before update" || return 1
	index="$(mktemp)"; cp .git/index "$index"
	now="$(GIT_INDEX_FILE="$index" git add -u -- . ":(exclude)$GAME/Content/Generated" 2>/dev/null; GIT_INDEX_FILE="$index" git write-tree)" || { rm -f "$index"; return 1; }
	rm -f "$index"
	tree="$(GIT_AUTHOR_NAME=game GIT_AUTHOR_EMAIL=game@localhost GIT_COMMITTER_NAME=game GIT_COMMITTER_EMAIL=game@localhost git commit-tree "$now" -p HEAD -m "What was here before the update")" || return 1
	git update-ref refs/play/before "$tree" || return 1
	cp -p "$GAME/Content/Data/build.txt" "$GAME/Saved/Before update/" 2>/dev/null
	cp -p "$GAME/Saved/BCImport/engine" "$GAME/Saved/Before update/" 2>/dev/null
	cp -cRp "$GAME/Binaries/Mac" "$GAME/Saved/Before update/Mac" 2>/dev/null || { rm -rf "$GAME/Saved/Before update/Mac"; cp -Rp "$GAME/Binaries/Mac" "$GAME/Saved/Before update/Mac"; }
}

# A copy of what one needs to play. On a Mac's disk it takes no room until the new version writes something else; where that is not possible, there is none.
save_game() {
	local one
	rm -rf "$OLD" "$OLD.new"; mkdir -p "$OLD.new/Binaries" || return 1
	for one in BonnieClyde.uproject Config Content Binaries/Mac; do
		cp -cRp "$GAME/$one" "$OLD.new/$one" 2>/dev/null || { rm -rf "$OLD.new"; return 1; }
	done
	engine > "$OLD.new/engine" && mv "$OLD.new" "$OLD"
}

# Back to it. Nothing has been imported by then: that comes after the program.
go_back() {
	local broken made; broken="$(git rev-parse HEAD)"
	[ -n "$(ref refs/play/before)" ] && ls "$GAME/Saved/Before update/Mac"/*UnrealEditor-BCLaw.dylib >/dev/null 2>&1 || return 1
	# A program made with another Unreal does not start in this one.
	made="$(cat "$GAME/Saved/Before update/engine" 2>/dev/null)"; [ -z "$made" ] || [ "$made" = "$(engine)" ] || return 1
	echo "$broken $(engine)" > "$GAME/Saved/BCImport/does_not_compile"
	take "$(ref refs/play/before)" quiet || return 1
	# This file itself stays new.
	git checkout -q "$broken" -- "Update and Play.command" 2>/dev/null
	rm -rf "$GAME/Binaries/Mac.new" && mv "$GAME/Binaries/Mac" "$GAME/Binaries/Mac.new" && mv "$GAME/Saved/Before update/Mac" "$GAME/Binaries/Mac" || return 1
	rm -rf "$GAME/Binaries/Mac.new"
	rm -f "$GAME/Content/Data/build.txt"; cp -p "$GAME/Saved/Before update/build.txt" "$GAME/Content/Data/" 2>/dev/null
	# The old files have just been written again; the program is made from exactly these.
	find "$GAME/Binaries/Mac" -name '*.dylib' -exec touch {} +
	git rev-parse HEAD > "$GAME/Saved/BCImport/ran"
	# It was complete, or there would be no copy of it.
	if [ -s "$GAME/Saved/BCImport/second_mac_done" ]; then bash "$GAME/Scripts/complete.sh" from > "$GAME/Saved/BCImport/second_mac_done"; fi
	return 0
}

# Copies a file to the folder of things put aside.
aside() { mkdir -p "$ASIDE/$(dirname "$1")" && cp -p "$1" "$ASIDE/$1" && KEPT=$((KEPT + 1)); }

# Makes the files of the project those of commit $1, "quiet" without a word about files put aside. HEAD moves last, so that an interruption does no harm: the next run does it all again.
take() {
	local new="$1" list stamp file one
	list="$(mktemp -d)" || return 1
	stamp="$(date +%Y-%m-%d_%H-%M-%S)"; ASIDE="$GAME/Saved/Put aside/$stamp"; KEPT=0
	export GIT_LFS_SKIP_SMUDGE=1
	git() { command git -c core.quotepath=false "$@"; }
	# What Unreal has made in Content/Generated is newer than the small beginnings in Git.
	{ git ls-tree -r --name-only HEAD; git ls-files; } | grep -v "^$GAME/Content/Generated/" | LC_ALL=C sort -u > "$list/was" || return 1
	git ls-tree -r --name-only "$new" | grep -v "^$GAME/Content/Generated/" | LC_ALL=C sort -u > "$list/will" || return 1
	[ -s "$list/will" ] || return 1
	# Changed here since the version that was fetched last, or here without Git knowing it although the new version brings a file of that name.
	git diff --name-only HEAD | grep -v "^$GAME/Content/Generated/" > "$list/changed"
	LC_ALL=C comm -13 "$list/was" "$list/will" >> "$list/changed"
	while IFS= read -r file; do
		# A folder of somebody's own where the new version has a file, or the other way round: Git would remove it. Then nothing is done at all.
		if [ -d "$file" ] && [ ! -L "$file" ]; then return 1; fi
		one="$(dirname "$file")"
		while [ "$one" != . ]; do
			if [ -e "$one" ] && [ ! -d "$one" ] && ! grep -qxF -- "$one" "$list/was"; then return 1; fi
			one="$(dirname "$one")"
		done
		[ -f "$file" ] || [ -L "$file" ] || continue
		# The same as in the new version: nothing is lost.
		[ "$(git hash-object -- "$file")" = "$(git rev-parse -q --verify "$new:$file" 2>/dev/null)" ] || aside "$file" || return 1
	done < <(LC_ALL=C sort -u "$list/changed")
	git update-ref "refs/before-update/$stamp" HEAD || return 1
	# Files of the project that no longer exist. Old ones would still be compiled.
	while IFS= read -r file; do
		if [ -f "$file" ] || [ -L "$file" ]; then rm -f -- "$file" && rmdir -p -- "$(dirname "$file")" 2>/dev/null; fi
	done < <(LC_ALL=C comm -23 "$list/was" "$list/will")
	git read-tree "$new" || return 1
	git update-index -q --refresh >/dev/null 2>&1
	# Only what is different is written, so that everything else keeps its date and is not compiled again.
	git diff-files --name-only -z -- . ":(exclude)$GAME/Content/Generated" | git checkout-index -q -f -u -z --stdin || return 1
	git update-index -q --refresh >/dev/null 2>&1
	[ -z "$(git diff-files --name-only -- . ":(exclude)$GAME/Content/Generated")" ] || return 1
	git update-ref -m "update and play" HEAD "$new" || return 1
	rm -rf "$list"
	unset -f git
	[ "$KEPT" = 0 ] || [ "${2:-}" = quiet ] || echo "$KEPT files here were different from the version before; copies of them are in $ASIDE" >&2
}

update() {
	local new free here old one tools none depth="--depth 1"
	git --version >/dev/null 2>&1 || finish "Apple's tools need your consent: please open Xcode once, agree to what it asks, and then double-click this file again." 1
	here="$(git symbolic-ref -q --short HEAD)"
	[ "$here" = main ] || play_old "This copy of the game is on \"${here:-no branch}\" and not on \"main\", so I leave its files alone." "If you did not expect that, please tell Claude this sentence."
	free=$(df -g . 2>/dev/null | awk 'NR==2 {print $4}')
	[ "${free:-0}" -ge 30 ] || play_old "The disk has only ${free:-0} GB left and an update needs 30." "Please empty the Trash or delete something large, and then double-click this file again."
	say "Looking for a newer version."
	# A copy with the whole history keeps it. Cut short, the next `git pull` of a contributor would not find what both sides have in common.
	[ "$(git rev-list --count HEAD 2>/dev/null || echo 0)" -gt 100 ] && depth=""
	# A Mac that has just woken up has no network for some seconds.
	for one in $(seq 60); do
		git fetch -q $depth origin "refs/heads/$FOLLOW" 2>"$GAME/$LOG.git" && break
		if grep -q "couldn't find remote ref" "$GAME/$LOG.git" || [ "$one" = 60 ]; then one=failed; break; fi
		[ "$one" != 3 ] || say "There is no internet connection. I keep trying for ten minutes."
		sleep "${PAUSE:-10}"
	done
	if [ "$one" = failed ]; then
		grep -q "couldn't find remote ref" "$GAME/$LOG.git" && play_old "No version has been released for playing yet." "Please tell Claude: \"the branch $FOLLOW is missing\"."
		play_old "I could not reach GitHub." "To get the newest version, please check the internet connection and double-click this file again."
	fi
	new="$(git rev-parse FETCH_HEAD)"; old="$(ref refs/play/taken)"
	if [ "$(cat "$GAME/Saved/BCImport/does_not_compile" 2>/dev/null)" = "$new $(engine)" ]; then
		play_old "The newest version did not compile on this Mac last time, and there is none after it yet." "There is nothing you have to do; Claude has to mend it first."
	fi
	# A contributor, who has the whole history, has brought this Mac further than what is released. Once this file has taken a released version it follows, also back.
	# A copy cut short is that of a player: it always follows, or a `main` of this morning would keep it from every version released from an older commit.
	if [ "$(git rev-parse --is-shallow-repository)" = false ] && [ "$(git rev-parse HEAD)" != "$new" ] && [ "$(git rev-parse HEAD)" != "$old" ] && [ "$(git rev-parse HEAD)" != "$(ref refs/play/before)" ] && [ "$(git log -1 --format=%ct HEAD)" -gt "$(git log -1 --format=%ct "$new")" ]; then
		say "The version on this Mac is newer than the released one, so I keep it."
		return
	fi
	if [ "$(git rev-parse HEAD)" = "$new" ] && [ -z "$(git diff --name-only HEAD -- . ":(exclude)$GAME/Content/Generated" 2>/dev/null)" ]; then
		git update-ref refs/play/taken "$new"
		say "You have the newest version already, so I only check that everything is built."
		return
	fi
	# Left behind by a Git that was interrupted.
	if [ -f .git/index.lock ] && ! pgrep -x git >/dev/null 2>&1; then mv -f .git/index.lock "$GAME/Saved/index.lock.old"; fi
	# Only what has run is worth going back to, and not a mixture that an interrupted update has left (the file taking).
	mkdir -p "$GAME/Saved/BCImport"
	if playable; then
		[ -s "$GAME/Saved/BCImport/ran" ] || git rev-parse HEAD > "$GAME/Saved/BCImport/ran"
		if [ ! -f "$GAME/Saved/BCImport/taking" ] && [ "$(cat "$GAME/Saved/BCImport/ran")" = "$(git rev-parse HEAD)" ]; then
			# Asked with the list of the new version, because older ones have none. Half a game is not kept: it would only be taken for the game.
			tools="$(mktemp -d)"
			git show "$new:$GAME/Scripts/complete.sh" > "$tools/complete.sh" 2>/dev/null; git show "$new:$GAME/Content/Data/complete.txt" > "$tools/list" 2>/dev/null
			none="$(PROJECT="$GAME" LIST="$tools/list" bash "$tools/complete.sh")"; rm -rf "$tools"
			if [ -z "$none" ]; then
				say "Putting a copy of the present game aside, in case something goes wrong with the new one."
				keep_old || git update-ref -d refs/play/before 2>/dev/null
				save_game || echo "That was not possible. If the new one fails, there is no game to play until it is mended."
			else
				# Half a game: no copy of it.
				rm -rf "$OLD"; git update-ref -d refs/play/before 2>/dev/null
			fi
		fi
	fi
	date > "$GAME/Saved/BCImport/taking"
	if ! take "$new"; then
		if old_game; then say "The new files could not be put in place, so only the older version can be played for now."; bash "Play Grapevine.command"; fi
		finish "Nothing of yours is lost; please tell Claude: \"Update and Play stopped at the files\"." 1
	fi
	rm -f "$GAME/Saved/BCImport/taking"
	git update-ref refs/play/taken "$new"
	say "The newest version is here."
}

# What is missing in this copy, or nothing: Scripts/complete.sh. in_words makes "People, Sounds (about 64 minutes)" of it.
lack() { bash "$GAME/Scripts/complete.sh"; }
in_words() { echo "$1" | awk -F'|' '{a = a (NR > 1 ? ", " : "") $1; m += $2} END {print a (m ? " (about " m " minutes)" : "")}'; }

names() { echo "${1:-the end of the import}" | cut -d'|' -f1 | paste -sd, - | sed 's/,/, /g'; }

# Runs second_mac.sh for $1 until it ends.
work() {
	local job
	rm -f "$GAME/Saved/BCImport/progress.txt"
	(cd "$GAME" && FOR="$1" exec nohup bash Scripts/second_mac.sh) > "$GAME/$LOG" 2>&1 < /dev/null &
	job=$!
	while kill -0 "$job" 2>/dev/null; do tell; sleep "${BEAT:-5}"; done
	wait "$job"
}

# The version that ran before, complete, and no build beside it.
play_before() {
	old_game || return 0
	say "$1 You can play the older version until then."
	if [ -n "${2:-}" ] && go_back; then :; fi
	bash "Play Grapevine.command"
}

build() {
	local was now line result none one
	# The files of the game open only in this version of Unreal or a newer one.
	was="$(cat "$GAME/Saved/BCImport/engine" 2>/dev/null)"; now="$(engine)"
	if [ -z "$now" ]; then finish "Unreal was not found: please install Unreal Engine 5.9 in the Epic Games Launcher, and then double-click this file again." 1; fi
	if [ -n "$was" ] && [ "$was" != "$now" ]; then
		if [ "$(printf '%s\n%s\n' "$was" "$now" | sort -t . -k1,1n -k2,2n -k3,3n | tail -n 1)" = "$was" ]; then
			finish "The game was made with Unreal $was, but this Mac now has $now: please install $was in the Epic Games Launcher, and then double-click this file again." 1
		fi
		say "Unreal was updated from $was to $now, so the whole game is compiled again, which can take 40 minutes."
	fi
	mkdir -p "$GAME/Saved/Logs" "$GAME/Saved/BCImport"
	none="$(lack)"
	if [ -s "$GAME/Saved/BCImport/engine" ]; then say "Your Mac now builds what is new, and then the game opens by itself."
	else say "Your Mac now builds the game, which takes 1 to 1 1/2 hours, and then the game opens by itself. Unreal opens and closes in between; please leave its window alone."; fi
	for one in 1 2 3 4 5 6; do
		work grapevine; result=$?
		# Pictures or models that did not arrive: the connection may come back while nobody sits here.
		[ "$result" = 3 ] && [ "$one" != 6 ] && [ "$(room)" -ge 5 ] || break
		say "Some files did not arrive. I try again in five minutes; what is here already is kept."
		sleep "${AGAIN:-300}"
	done
	none="$(lack)"
	if [ "$result" != 0 ] && [ "$(room)" -lt 5 ]; then
		finish "The disk is full. Please empty the Trash or delete something large, and then double-click this file again; what is done is kept." 1
	fi
	if [ "$result" = 0 ] && [ -z "$none" ]; then
		echo "$now" > "$GAME/Saved/BCImport/engine"; git rev-parse HEAD > "$GAME/Saved/BCImport/ran"
		say "Everything is there."
		bash "Play Grapevine.command"
		if [ "$RESUME" = 1 ]; then
			rm -f "$GAME/Saved/BCImport/map_stopped"
			say "Now your Mac goes on with the large map and the app, which takes hours. You can close this window; a double click on Play Grapevine.command interrupts it when you want to play."
			work everything
		fi
		finish "Everything is up to date, and there is nothing you have to do."
	fi
	if [ "$result" = 2 ]; then
		grep '^MISSING' "$GAME/$LOG" | sed 's/^MISSING  /This Mac still needs: /; s/ Or paste: .*$//'
		old_game && echo "Until then you can play the older version with Play Grapevine.command."
		finish "Please add that, and then double-click this file again." 2
	fi
	if [ "$result" = 3 ]; then
		# Nothing has been compiled yet, so the old program is still there and goes with the old files.
		play_before "Some pictures and models of the new version did not arrive." back
		rm -f "$GAME/Saved/BCImport/does_not_compile"
		finish "Please check the internet connection, and then double-click this file again: $(sed -n 's/^ART MISSING:/missing:/p' "$GAME/$LOG" | cut -d. -f1)." 3
	fi
	if grep -q 'does not compile yet' "$GAME/$LOG"; then
		play_before "The newest version does not compile on this Mac." back
		# Something else may have been copied while the game was played.
		command -v pbcopy >/dev/null && pbcopy < "$GAME/Saved/Logs/for_claude.txt"
		finish "The newest version does not compile on this Mac yet: please go to the chat with Claude and press Command + V." 1
	fi
	play_before "The new version is not finished, because this is missing: $(names "$none")."
	command -v pbcopy >/dev/null && { echo "Missing: $(in_words "$none")"; cat "$GAME/Saved/BCImport/result.txt" 2>/dev/null; tail -n 60 "$GAME/$LOG"; } | pbcopy
	if old_game; then line="You can play the version from before with Play Grapevine.command."; else line="There is no older version on this Mac, so you cannot play yet."; fi
	finish "The new version is not finished, because this is missing: $(names "$none"). $line Please double-click this file again: it makes only what is missing. If that does not help, go to the chat with Claude and press Command + V." 1
}

engine() {
	local root
	root="${UE_ROOT:-$(for u in "/Users/Shared/Epic Games"/UE_5.[89]; do [ -x "$u/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor" ] && { echo "$u"; break; }; done)}"
	[ -n "$root" ] && grep -E '"(MajorVersion|MinorVersion|PatchVersion)"' "$root/Engine/Build/Build.version" 2>/dev/null | tr -cd '0-9\n' | paste -sd . -
}

main() {
	local other
	cd "$(dirname "$0")" 2>/dev/null || finish "I cannot open the game's folder. Please tell Claude this sentence." 1
	mkdir -p "$GAME/Saved/Logs" 2>/dev/null
	# What the tools say in their own words is for Claude. In this window stand only sentences for the person.
	if : 2>/dev/null >> "$GAME/Saved/Logs/update_tools.txt"; then exec 2>> "$GAME/Saved/Logs/update_tools.txt"; else exec 2>/dev/null; fi
	FOLLOW="${FOLLOW:-play}"; RESUME="${RESUME:-0}"
	# Git never asks for a name in this window, and gives up a connection that has died, such as one from before the lid was closed.
	export GIT_TERMINAL_PROMPT=0 GIT_HTTP_LOW_SPEED_LIMIT=1000 GIT_HTTP_LOW_SPEED_TIME=60
	if [ "${UPDATED:-}" != 1 ]; then
		# One window. The number stays the same when this file starts itself anew.
		other="$(cat "$GAME/Saved/update_window" 2>/dev/null)"
		if [ -n "$other" ] && [ "$other" != "$$" ] && ps -o command= -p "$other" 2>/dev/null | grep -qE 'Update and Play|Get the game'; then
			finish "Another window is getting the game already, and it opens the game by itself. You can close this one."
		fi
		echo $$ > "$GAME/Saved/update_window"
		# The Mac stays awake while this window works, as long as its lid is open.
		command -v caffeinate >/dev/null && { caffeinate -ims -w $$ & }
		wait_for_others
		update
		# The new version of this file knows how the new version of the game is built.
		export UPDATED=1 FOLLOW RESUME
		exec bash "Update and Play.command"
	fi
	build
}
main "$@"
exit
