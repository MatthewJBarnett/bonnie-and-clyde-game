#!/bin/bash
# Double click once, on a Mac that has the game's folder but no "Update and Play.command" yet: fetches that one file from the game's page on GitHub and starts it.
# Nothing else is changed, nothing is installed, no password is asked. The game's folder is looked for in the home folder, and with Spotlight when it is not there.
PAGE='github\.com[:/][^/ ]*/bonnie-and-clyde-game'; FILE='Update and Play.command'
end() { echo; echo "$1"; echo; exit "${2:-1}"; }
ours() { [ -d "$1/.git" ] && git -C "$1" remote -v 2>/dev/null | grep -qi "$PAGE"; }
# Only sentences for the person stand in this window.
exec 2>/dev/null
echo; echo "Looking for the game's folder."
git --version >/dev/null 2>&1 || end "Please open Xcode once and agree to what it asks. Then double-click this file again."
HERE=""
for one in "$HOME/bonnie-and-clyde-game" "$HOME"/*/; do
	# macOS would ask for permission to look into these.
	case "${one%/}" in "$HOME/Desktop"|"$HOME/Documents"|"$HOME/Downloads"|"$HOME/Library"|"$HOME/Pictures"|"$HOME/Music"|"$HOME/Movies"|"$HOME/Public"|"$HOME/Applications") continue ;; esac
	if ours "${one%/}"; then HERE="${one%/}"; break; fi
done
if [ -z "$HERE" ]; then
	# Somewhere else: Spotlight knows. If it lies on the desktop or in Documents, macOS asks whether Terminal may look there.
	while IFS= read -r one; do
		[ -n "$one" ] || continue
		one="$(dirname "$one")"; case "$one" in "$HOME/.Trash"*|*"/Saved/"*) continue ;; esac
		if ours "$one"; then HERE="$one"; break; fi
	done < <(mdfind "kMDItemFSName == 'Play Grapevine.command'" 2>/dev/null)
fi
[ -n "$HERE" ] || end "I did not find the game's folder on this Mac. Please tell Claude this sentence."
cd "$HERE" || end "macOS did not let me open the folder $HERE. Please double-click this file again and click Allow."
if [ ! -f "$FILE" ]; then
	echo "Found it: $HERE. Fetching \"$FILE\"."
	export GIT_TERMINAL_PROMPT=0 GIT_LFS_SKIP_SMUDGE=1 GIT_HTTP_LOW_SPEED_LIMIT=1000 GIT_HTTP_LOW_SPEED_TIME=60
	# Only the released version, never what is being worked on.
	NEW=""; REACHED=no
	if said="$(git fetch -q --depth 1 origin refs/heads/play 2>&1)"; then
		REACHED=yes; git cat-file -e "FETCH_HEAD:$FILE" 2>/dev/null && NEW="$(git rev-parse FETCH_HEAD)"
	elif echo "$said" | grep -q "couldn't find remote ref"; then REACHED=yes; fi
	[ "$REACHED" = yes ] || end "I could not reach GitHub. Please check the internet connection, and then double-click this file again."
	[ -n "$NEW" ] || end "The new version isn't ready yet. Nothing on this Mac was changed. Please tell Claude this sentence, and try again later."
	# Only this file. It is written beside its place first, so that half of it never stands there.
	git cat-file blob "$NEW:$FILE" > "$FILE.new" && chmod +x "$FILE.new" && mv "$FILE.new" "$FILE" || { rm -f "$FILE.new"; end "The file could not be written. Please tell Claude this sentence."; }
fi
echo
echo "Your Mac now gets the new game, and the game opens by itself at the end. Please plug the Mac in and leave its lid open."
echo "Next time, double-click \"$FILE\" in the folder $HERE."
exec bash "$FILE"
