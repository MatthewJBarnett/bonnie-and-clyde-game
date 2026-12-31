#!/bin/bash
# From a fresh copy of the repository to the whole game as an app, on any Mac with an Apple chip. One command; the same command again goes on where it stopped.
#   unreal/BonnieClyde/Scripts/second_mac.sh check     only looks whether this Mac is ready, changes nothing
#   unreal/BonnieClyde/Scripts/second_mac.sh           art, compile, assets, then by_time.sh: Grapevine as an app, the whole map, the whole game as an app
#   FOR=grapevine unreal/BonnieClyde/Scripts/second_mac.sh   stops when the assets are made; "Update and Play.command" in the top folder does this
# It installs nothing, uses no account and uploads nothing. Everything stays inside this folder.
set -uo pipefail
cd "$(dirname "$0")/.." || exit 1
WHAT="${1:-everything}"; BAD=0
export UE_ROOT="${UE_ROOT:-$(for u in "/Users/Shared/Epic Games"/UE_5.[89]; do [ -x "$u/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor" ] && { echo "$u"; break; }; done)}"
say() { printf '\n== %s  (%s)\n' "$*" "$(date +%H:%M)"; }
need() { if [ "$1" = yes ]; then echo "ok       $2"; else echo "MISSING  $2"; BAD=1; fi; }
yes_if() { if "$@" >/dev/null 2>&1; then echo yes; else echo no; fi; }

# A Mac that falls asleep stops building.
[ "$WHAT" != check ] && command -v caffeinate >/dev/null && caffeinate -dims -w $$ &
say "Is this Mac ready?"
need "$(yes_if test "$(uname -m)" = arm64)" "a Mac with an Apple chip"
need "$(yes_if test -x "$UE_ROOT/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor")" "Unreal Engine 5.9 or 5.8, completely installed (found: ${UE_ROOT:-none}). Epic Games Launcher, Library: wait until it says Launch"
need "$(yes_if test -d "$UE_ROOT/Engine/Source/Runtime/Engine/Public")" "the Engine Source part of it. Missing: Epic Games Launcher, Library, the arrow beside Launch, Manage modules and plugins (or Options): tick Engine Source, Apply"
[ -d /Applications/Xcode.app ] && export DEVELOPER_DIR=/Applications/Xcode.app/Contents/Developer
need "$(yes_if xcodebuild -version)" "Xcode from the App Store, opened once so that it could finish installing"
need "$(yes_if xcrun metal --version)" "Apple's Metal Toolchain. If it is missing, paste: sudo xcode-select -s /Applications/Xcode.app/Contents/Developer && xcodebuild -downloadComponent MetalToolchain"
echo "         $(xcodebuild -version 2>/dev/null | head -1), Unreal $(grep -E '"(MajorVersion|MinorVersion|PatchVersion)"' "$UE_ROOT/Engine/Build/Build.version" 2>/dev/null | tr -cd '0-9\n' | paste -sd . -) (seen to work: Xcode 27.3 with Unreal 5.8.2; 5.9 is new for us)"
FREE=$(df -g . | awk 'NR==2 {print $4}')
# Whoever has everything already needs room only for what is new.
ROOM=120; [ -f Content/Generated/Slice/L_Grapevine.umap ] && [ -d Content/Generated/Characters ] && ROOM=30
need "$(yes_if test "${FREE:-0}" -ge "$ROOM")" "$ROOM GB of free space (there are ${FREE:-0} GB)"
[ "$BAD" = 0 ] || { echo; echo "Please add what is missing, then run this again."; exit 2; }
[ "$WHAT" = check ] && { echo; echo "This Mac can build the game."; exit 0; }

# Which art belongs to this version of the code: name and commit of each branch art-<name> (tools/art-list.sh).
ART_LIST=../../docs/unreal/art.json
ART="$(sed -nE 's/^ *"([a-z0-9-]+)": "([0-9a-f]{40})",?$/\1 \2/p' "$ART_LIST" 2>/dev/null)"
[ -n "$ART" ] || { echo "ART MISSING: $ART_LIST cannot be read"; exit 3; }
mkdir -p SourceArt Saved/Logs; NEW=0; LOST=""
# Only files that are really different take the place of the old ones. The others keep their date, and Unreal does not import them again.
unpack() {
	local from=SourceArt/.new; rm -rf "$from"; mkdir -p "$from"
	git -C "$(git rev-parse --show-toplevel)" archive FETCH_HEAD | tar -x -C "$from" || return 1
	(cd "$from" && find . -type f) | while IFS= read -r one; do
		cmp -s "$from/$one" "SourceArt/$one" && continue
		mkdir -p "SourceArt/$(dirname "$one")" && mv -f "$from/$one" "SourceArt/$one" || exit 1
	done || return 1
	rm -rf "$from"
}
# For whoever makes art on this computer: SKIP_ART=1 takes what is there.
[ -z "${SKIP_ART:-}" ] || ART=""
while read -r name now; do
	[ -n "$name" ] || continue
	mark="SourceArt/.fetched-$name"
	[ -f "$mark" ] && [ "$(cat "$mark")" = "$now" ] && continue
	say "Fetching the art: $name"
	if ! git fetch -q --depth 1 origin "$now" < /dev/null; then
		# The branch was written over since, or there is no network. Its newest version is better than none.
		git fetch -q --depth 1 origin "refs/heads/art-$name" < /dev/null || { LOST="$LOST $name"; continue; }
		echo "The version of art-$name that belongs to this code is not on GitHub any more, so the newest one is taken"
	fi
	if unpack < /dev/null; then echo "$now" > "$mark"; NEW=1; else LOST="$LOST $name"; fi
done <<< "$ART"
if [ -n "$LOST" ]; then
	# Code without its art shows boxes and plain people. What has arrived is kept.
	echo "ART MISSING:$LOST. Please check the internet connection and the free space, then run this again."; exit 3
fi

# Some files were too large for GitHub and come in pieces.
for one in SourceArt/vehicles/*.glb.sha256; do [ ! -f "$one" ] || [ -f "${one%.sha256}" ] || NEW=1; done
[ "$NEW" = 1 ] && [ -f SourceArt/vehicles/join.sh ] && bash SourceArt/vehicles/join.sh

# The small test map lies in Git LFS. Without LFS there is only a note in its place, which Unreal cannot open; the first asset step makes the map anew.
find Content/Generated -type f \( -name '*.umap' -o -name '*.uasset' \) -size -2k 2>/dev/null | while read -r file; do
	head -c 40 "$file" | grep -q '^version https://git-lfs' && rm -f "$file"
done

if ! Scripts/build.sh code; then
	# What the people who write the code need: every error once, on the clipboard.
	{ echo "Compile errors, $(xcodebuild -version | head -1), $(basename "$UE_ROOT"), $(git rev-parse --short HEAD)"; grep -E '(error|Error)( [A-Z0-9]+)?:|Undefined symbols|referenced from|not found for architecture|Unable to find|Could not find' Saved/Logs/bc_build.log | sed "s#$PWD/##g" | awk '!seen[$0]++' | head -120; tail -n 12 Saved/Logs/bc_build.log | sed "s#$PWD/##g"; } > Saved/Logs/for_claude.txt
	command -v pbcopy >/dev/null && pbcopy < Saved/Logs/for_claude.txt
	say "The code does not compile yet. The errors are on your clipboard: go to the chat with Claude and press Command + V"
	exit 1
fi
# In the full editor and not as a commandlet: the step for people and traffic needs it. A crash costs one start; finished pieces are kept.
EDITOR="$UE_ROOT/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor"; DONE=Saved/BCImport/second_mac_done
# What the assets were made from: the steps and the art. After a `git pull` with something new they are made again; what did not change is kept.
FROM="$(git rev-parse HEAD:./Content/Python HEAD:./Content/Data 2>/dev/null | tr '\n' ' ')$(cat SourceArt/.fetched-* 2>/dev/null | cksum)"
# The log says when each step ran, which build_inputs.py asks for on a Mac without a list of its own. Unreal begins a new one.
[ -f Saved/BCImport/steps.json ] || [ ! -f Saved/Logs/bc_assets.log ] || cp -p Saved/Logs/bc_assets.log "Saved/Logs/bc_assets-before-$(date +%s).log"
if [ "$(cat "$DONE" 2>/dev/null)" != "$FROM" ] || [ "${ASSETS:-}" = again ]; then
	for try in 1 2 3; do
		say "Making the assets, start $try. The Unreal editor opens by itself and closes again; please leave its window alone. Every minute a line here says how far it is. What Grapevine needs comes first: double-click Play Grapevine.command whenever you like, it starts the game as soon as it can"
		mkdir -p Saved/BCImport; rm -f Saved/BCImport/result.txt
		BC_AGAIN="$([ "${ASSETS:-}" = again ] && [ "$try" = 1 ] && echo 1)" BC_STEPS="" bash Scripts/editor_until.sh Saved/BCImport/result.txt "$EDITOR" "$PWD/BonnieClyde.uproject" -nosplash -unattended -abslog="$PWD/Saved/Logs/bc_assets.log" -ExecCmds="py build_steps.py"
		if [ -f Saved/BCImport/result.txt ]; then cat Saved/BCImport/result.txt; grep -q "^failed: none" Saved/BCImport/result.txt && echo "$FROM" > "$DONE"; break; fi
		echo "The editor stopped early. The end of its log:"; tail -n 8 Saved/Logs/bc_assets.log 2>/dev/null
	done
fi
[ -f Content/Generated/Slice/L_Grapevine.umap ] || { echo "Grapevine was not built. Please send the lines above, and Saved/Logs/bc_assets.log" >&2; exit 1; }
# Also when there was nothing to import: the code is compiled, one can play.
[ -f Saved/BCImport/grapevine_ready ] || date +%H:%M > Saved/BCImport/grapevine_ready
[ "${FOR:-everything}" = grapevine ] && { say "Grapevine and everything for it is made"; exit 0; }
STEPS=none exec Scripts/by_time.sh
