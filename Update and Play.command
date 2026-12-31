#!/bin/bash
# Double click in the Finder: brings the newest version of the game, builds what is new and starts Grapevine. To play without looking for anything new: Play Grapevine.command.
# It takes nothing away that Git does not know: SourceArt, Saved, Binaries and everything in Content/Generated stay as they are. Files of the project that were changed here are copied
# to unreal/BonnieClyde/Saved/Put aside before the newer ones take their place, and the version that was here stays in Git as refs/before-update/<time>.
# BRANCH=next takes another branch than main. Everything stands in functions, because this file is one of those that are replaced while it runs.

GAME=unreal/BonnieClyde; LOG=Saved/Logs/update.txt
BUILDERS='Scripts/(second_mac|by_time)\.sh'
say() { echo; echo "$*"; }
# The last line of every run: what the person has to do.
finish() { say "$1"; echo; exit "${2:-0}"; }
busy() { pgrep -f "$BUILDERS" >/dev/null 2>&1; }
playable() { [ -f "$GAME/Content/Generated/Slice/L_Grapevine.umap" ] && ls "$GAME"/Binaries/Mac/*UnrealEditor-BCLaw.dylib >/dev/null 2>&1; }

# Without anything new: what is here, if there is something.
play_old() {
	playable || finish "$1 There is no finished game on this Mac yet, so there is nothing to start. $2" 1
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
	[ -n "$line" ] || line="$(grep '^== ' "$GAME/$LOG" 2>/dev/null | tail -n 1 | sed -E 's/^== //; s/  \([0-9:]+\)$//; s/\. .*$//')"
	[ -n "$line" ] || line="Your Mac is building"
	if [ "$line" = "$SAID" ]; then echo "$(date +%H:%M)  $line (still at it)"; else echo "$(date +%H:%M)  $line"; fi
	SAID="$line"
}

# This process and everything it has started.
STOPPED=""
stop_tree() { local one; for one in $(pgrep -P "$1" 2>/dev/null); do stop_tree "$one"; done; kill "$1" 2>/dev/null; STOPPED="$STOPPED $1"; }

wait_for_others() {
	local answer
	RESUME=0
	if busy; then
		if pgrep -f 'build_steps.py|build_mac.sh' >/dev/null 2>&1; then
			say "Your Mac is still building the game from last time, so I wait until that is done and then go on by myself."
			while busy && pgrep -f 'build_steps.py|build_mac.sh' >/dev/null 2>&1; do tell; sleep 10; done
			sleep "${PAUSE:-20}"
		fi
		if busy; then
			say "Your Mac is still making the large map and the app; press Return to interrupt that for the update (it goes on afterwards), or just wait."
			while busy; do
				if read -r -t 10 answer; then
					for one in $(pgrep -f "$BUILDERS"); do stop_tree "$one"; done
					RESUME=1; sleep "${PAUSE:-20}"
					# An Unreal without a window that does not end by itself: nobody could close it by hand.
					for one in $STOPPED; do kill -9 "$one" 2>/dev/null; done
					break
				fi
				[ -t 0 ] || sleep 5
				tell
			done
		fi
	fi
	if pgrep -f 'UnrealEditor.*BonnieClyde.uproject' >/dev/null 2>&1; then
		say "Unreal or the game is open: please save there and close it, then I go on by myself."
		while pgrep -f 'UnrealEditor.*BonnieClyde.uproject' >/dev/null 2>&1; do sleep 5; done
	fi
}

# Copies a file to the folder of things put aside.
aside() { mkdir -p "$ASIDE/$(dirname "$1")" && cp -p "$1" "$ASIDE/$1" && KEPT=$((KEPT + 1)); }

# Makes the files of the project those of commit $1. HEAD moves last, so that an interruption does no harm: the next run does it all again.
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
	[ "$KEPT" = 0 ] || say "$KEPT files here were different from the version before; copies of them are in $ASIDE, and you can ignore them."
}

update() {
	local new free here depth="--depth 1"
	git --version >/dev/null 2>&1 || finish "Apple's tools need your consent: please open Xcode once, agree to what it asks, and then double-click this file again." 1
	here="$(git symbolic-ref -q --short HEAD)"
	[ "$here" = "$BRANCH" ] || play_old "This copy of the game is on \"${here:-no branch}\" and not on \"$BRANCH\", so I leave its files alone." "If you did not expect that, please tell Claude this sentence."
	free=$(df -g . 2>/dev/null | awk 'NR==2 {print $4}')
	[ "${free:-0}" -ge 30 ] || play_old "The disk has only ${free:-0} GB left and an update needs 30." "Please empty the Trash or delete something large, and then double-click this file again."
	say "Looking for a newer version."
	# A copy with the whole history keeps it. Cut short, the next `git pull` of a contributor would not find what both sides have in common.
	[ "$(git rev-list --count HEAD 2>/dev/null || echo 0)" -gt 100 ] && depth=""
	if ! git fetch -q $depth origin "$BRANCH" 2>"$GAME/$LOG.git"; then
		play_old "I could not reach GitHub." "To get the newest version, please check the internet connection and double-click this file again."
	fi
	new="$(git rev-parse FETCH_HEAD)"
	if [ "$(git rev-parse HEAD)" = "$new" ] && [ -z "$(git diff --name-only HEAD -- . ":(exclude)$GAME/Content/Generated" 2>/dev/null)" ]; then
		say "You have the newest version already, so I only check that everything is built."
		return
	fi
	# Left behind by a Git that was interrupted.
	if [ -f .git/index.lock ] && ! pgrep -x git >/dev/null 2>&1; then mv -f .git/index.lock "$GAME/Saved/index.lock.old"; fi
	take "$new" || finish "The new files could not be put in place, nothing of yours is lost; please tell Claude: \"Update and Play stopped at the files\"." 1
	say "The newest version is here."
}

build() {
	local was now line job result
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
	rm -f "$GAME/Saved/BCImport/grapevine_ready" "$GAME/Saved/BCImport/progress.txt"
	say "Building what is new; the game starts by itself when it is ready, and Unreal may open and close in between."
	if [ "$RESUME" = 1 ]; then line=everything; else line=grapevine; fi
	(cd "$GAME" && FOR="$line" exec nohup bash Scripts/second_mac.sh) > "$GAME/$LOG" 2>&1 < /dev/null &
	job=$!
	while kill -0 "$job" 2>/dev/null && [ ! -f "$GAME/Saved/BCImport/grapevine_ready" ]; do tell; sleep "${BEAT:-5}"; done
	if [ -f "$GAME/Saved/BCImport/grapevine_ready" ]; then
		echo "$now" > "$GAME/Saved/BCImport/engine"
		say "Grapevine is ready."
		bash "Play Grapevine.command"
	fi
	if kill -0 "$job" 2>/dev/null; then
		say "Your Mac is still building the rest; you can leave this window open and use the Mac, or play again with Play Grapevine.command."
		while kill -0 "$job" 2>/dev/null; do tell; sleep "${BEAT:-5}"; done
	fi
	wait "$job"; result=$?
	if [ "$result" = 2 ]; then
		grep '^MISSING' "$GAME/$LOG" | sed 's/^MISSING  /This Mac still needs: /'
		finish "Please add that, and then double-click this file again." 2
	elif [ "$result" != 0 ]; then
		if grep -q 'does not compile yet' "$GAME/$LOG"; then finish "The newest version does not compile on this Mac yet: please go to the chat with Claude and press Command + V." 1; fi
		command -v pbcopy >/dev/null && tail -n 60 "$GAME/$LOG" | pbcopy
		finish "The newest version could not be built: please go to the chat with Claude and press Command + V." 1
	fi
	line="$(sed -n 's/^failed: //p' "$GAME/Saved/BCImport/result.txt" 2>/dev/null)"
	[ -z "$line" ] || [ "$line" = none ] || finish "The game works, but some parts could not be made: please tell Claude \"failed: $line\"." 0
	finish "Everything is up to date, and there is nothing you have to do."
}

engine() {
	local root
	root="${UE_ROOT:-$(for u in "/Users/Shared/Epic Games"/UE_5.[89]; do [ -x "$u/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor" ] && { echo "$u"; break; }; done)}"
	[ -n "$root" ] && grep -E '"(MajorVersion|MinorVersion|PatchVersion)"' "$root/Engine/Build/Build.version" 2>/dev/null | tr -cd '0-9\n' | paste -sd . -
}

main() {
	cd "$(dirname "$0")" || exit 1
	BRANCH="${BRANCH:-main}"; RESUME="${RESUME:-0}"
	mkdir -p "$GAME/Saved/Logs"
	if [ "${UPDATED:-}" != 1 ]; then
		wait_for_others
		update
		# The new version of this file knows how the new version of the game is built.
		export UPDATED=1 BRANCH RESUME
		exec bash "Update and Play.command"
	fi
	build
}
main "$@"
exit
