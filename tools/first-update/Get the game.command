#!/bin/bash
# Double click once, on a Mac that has the game's folder but no "Update and Play.command" yet: fetches that one file from the game's page on GitHub and starts it.
# Nothing else is changed, nothing is installed, no password is asked. The game's folder is looked for in the home folder.
PAGE='github.com/MatthewJBarnett/bonnie-and-clyde-game'; FILE='Update and Play.command'
end() { echo; echo "$1"; echo; exit "${2:-1}"; }
ours() { [ -d "$1/.git" ] && git -C "$1" remote -v 2>/dev/null | grep -qi "$PAGE"; }
echo; echo "Looking for the game's folder."
git --version >/dev/null 2>&1 || end "Please open Xcode once and agree to what it asks. Then double-click this file again."
HERE=""
for one in "$HOME/bonnie-and-clyde-game" "$HOME"/*/; do
	# macOS would ask for permission to look into these.
	case "${one%/}" in "$HOME/Desktop"|"$HOME/Documents"|"$HOME/Downloads"|"$HOME/Library"|"$HOME/Pictures"|"$HOME/Music"|"$HOME/Movies"|"$HOME/Public"|"$HOME/Applications") continue ;; esac
	if ours "${one%/}"; then HERE="${one%/}"; break; fi
done
[ -n "$HERE" ] || end "I did not find the game's folder in your home folder. Please tell Claude this sentence."
cd "$HERE" || exit 1
if [ ! -f "$FILE" ]; then
	echo "Found it: $HERE. Fetching \"$FILE\"."
	export GIT_TERMINAL_PROMPT=0 GIT_LFS_SKIP_SMUDGE=1 GIT_HTTP_LOW_SPEED_LIMIT=1000 GIT_HTTP_LOW_SPEED_TIME=60
	# The released version; until there is one, what is in main.
	NEW=""; REACHED=no
	for branch in play main; do
		said="$(git fetch -q --depth 1 origin "refs/heads/$branch" 2>&1)" || { echo "$said" | grep -q "couldn't find remote ref" && REACHED=yes; continue; }
		REACHED=yes
		if git cat-file -e "FETCH_HEAD:$FILE" 2>/dev/null; then NEW="$(git rev-parse FETCH_HEAD)"; break; fi
	done
	[ "$REACHED" = yes ] || end "I could not reach GitHub. Please check the internet connection, and then double-click this file again."
	[ -n "$NEW" ] || end "The new version has not been released yet. Please tell Claude this sentence."
	# Only this file. It is written beside its place first, so that half of it never stands there.
	git cat-file blob "$NEW:$FILE" > "$FILE.new" && chmod +x "$FILE.new" && mv "$FILE.new" "$FILE" || { rm -f "$FILE.new"; end "The file could not be written. Please tell Claude this sentence."; }
fi
echo
echo "What happens now, by itself: the new version is fetched, built, and only what has changed is imported. Then Grapevine starts."
echo "It takes about 1 to 1 1/2 hours; up to 2 1/2 when the people were not finished last time. Leave this window open, the lid open and the Mac plugged in."
echo "Nothing of yours is closed: if the game or Unreal is open, this window asks you to close it. If the Mac is switched off in between, double-click again; what is done stays done."
echo "Starting it. From now on double-click \"$FILE\" in the folder $HERE; you can throw this file away."
exec bash "$FILE"
