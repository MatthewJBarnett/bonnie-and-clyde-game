#!/bin/bash
# From a fresh copy of the repository to the whole game as an app, on any Mac with an Apple chip. One command; the same command again goes on where it stopped.
#   unreal/BonnieClyde/Scripts/second_mac.sh check     only looks whether this Mac is ready, changes nothing
#   unreal/BonnieClyde/Scripts/second_mac.sh           art, compile, assets, then by_time.sh: Grapevine as an app, the whole map, the whole game as an app
#   FOR=grapevine unreal/BonnieClyde/Scripts/second_mac.sh   makes only what Grapevine needs (PART=all: all assets) and stops then; "Update and Play.command" in the top folder does this
# It ends with 0 when everything is there. 1 the code or the town, 2 this Mac, 3 the art, 4 Unreal stopped, 5 a step failed: the last lines say which.
# It installs nothing, uses no account and uploads nothing. Everything stays inside this folder.
set -uo pipefail
cd "$(dirname "$0")/.." || exit 1
. Scripts/reporters.sh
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
need "$(yes_if xcrun metal --version)" "Apple's Metal Toolchain. If it is missing: open Xcode, Settings, Components, and click Get beside Metal Toolchain. Or paste: sudo xcode-select -s /Applications/Xcode.app/Contents/Developer && xcodebuild -downloadComponent MetalToolchain"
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
# Those that lie over older ones, in this order: their files replace files of the same name, and their rows rows of the same name in the catalogs (art_rows.py).
OVER="$(sed -nE 's/^ *"over": "([a-z0-9 -]*)",?$/\1/p' "$ART_LIST")"
mkdir -p SourceArt Saved/Logs; NEW=0; LOST=""
# Only files that are really different take the place of the old ones. The others keep their date, and Unreal does not import them again.
unpack() { # commit, name
	local from=SourceArt/.new one; rm -rf "$from"; mkdir -p "$from"
	git -C "$(git rev-parse --show-toplevel)" archive "$1" | tar -x -C "$from" || return 1
	case " $OVER " in *" $2 "*) python3 Scripts/art_rows.py "$from" SourceArt || return 1 ;; esac
	# A file in pieces replaces all pieces of the old one, also when that had more.
	(cd "$from" && find . -name '*.part_aa') | while IFS= read -r one; do rm -f "SourceArt/${one%.part_aa}".part_*; done
	(cd "$from" && find . -type f) | while IFS= read -r one; do
		cmp -s "$from/$one" "SourceArt/$one" && continue
		mkdir -p "SourceArt/$(dirname "$one")" && mv -f "$from/$one" "SourceArt/$one" || exit 1
	done || return 1
	rm -rf "$from"
}
# For whoever makes art on this computer: SKIP_ART=1 takes what is there.
[ -z "${SKIP_ART:-}" ] || ART=""
# The ground first, then what lies over it, whatever the order in the list.
# (Bash 3.2 of the Mac takes the bracket after a pattern of `case` for the end of $( ), so there is none in here.)
# After the lid was open again, a connection from before is dead: it is given up after a minute and tried again.
export GIT_TERMINAL_PROMPT=0 GIT_HTTP_LOW_SPEED_LIMIT=1000 GIT_HTTP_LOW_SPEED_TIME=60
get() { git fetch -q --depth 1 origin "$1" < /dev/null || { sleep "${PAUSE:-15}"; git fetch -q --depth 1 origin "$1" < /dev/null; }; }
SORTED="$(echo "$ART" | while read -r name now; do echo " $OVER " | grep -qF " $name " || echo "$name $now"; done
for one in $OVER; do echo "$ART" | grep "^$one "; done)"
while read -r name now; do
	[ -n "$name" ] || continue
	mark="SourceArt/.fetched-$name"
	[ -f "$mark" ] && [ "$(cat "$mark")" = "$now" ] && continue
	say "Fetching the art: $name"
	# Whatever lies over this one has to be laid again afterwards, also when this is interrupted: so their marks go first.
	AFTER=no; case " $OVER " in *" $name "*) ;; *) AFTER=yes ;; esac
	for one in $OVER; do [ "$AFTER" = no ] || rm -f "SourceArt/.fetched-$one"; [ "$one" != "$name" ] || AFTER=yes; done
	got="$now"
	if git cat-file -e "$now^{tree}" 2>/dev/null; then
		: # It has been fetched before.
	elif ! get "$now"; then
		# The branch was written over since, or there is no network. Its newest version is better than none.
		get "refs/heads/art-$name" || { LOST="$LOST $name"; continue; }
		got="$(git rev-parse FETCH_HEAD)"
		echo "The version of art-$name that belongs to this code is not on GitHub any more, so the newest one is taken"
	fi
	if unpack "$got" "$name" < /dev/null; then echo "$now" > "$mark"; NEW=1; else LOST="$LOST $name"; fi
done <<< "$SORTED"
if [ -n "$LOST" ]; then
	# Code without its art shows boxes and plain people. What has arrived is kept.
	echo "ART MISSING:$LOST. Please check the internet connection and the free space, then run this again."; exit 3
fi

# Some files were too large for GitHub and come in pieces.
for one in SourceArt/vehicles/*.glb.sha256; do [ ! -f "$one" ] || [ -f "${one%.sha256}" ] || NEW=1; done
[ "$NEW" = 1 ] && [ -f SourceArt/vehicles/join.sh ] && bash SourceArt/vehicles/join.sh
for one in SourceArt/vehicles/*.glb.sha256; do
	[ -f "$one" ] || continue
	# The pieces did not fit together. Without the marks they are fetched again.
	rm -f SourceArt/.fetched-*damage*; for name in $OVER; do rm -f "SourceArt/.fetched-$name"; done
	echo "ART MISSING: $(basename "$one" .sha256) did not arrive whole. Please run this again."; exit 3
done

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
FROM="$(bash Scripts/complete.sh from)"
# The log says when each step ran, which build_inputs.py asks for on a Mac without a list of its own. Unreal begins a new one.
[ -f Saved/BCImport/steps.json ] || [ ! -f Saved/Logs/bc_assets.log ] || cp -p Saved/Logs/bc_assets.log "Saved/Logs/bc_assets-before-$(date +%s).log"
WHOLE=1
# Only the town, for whoever wants to play. The file town_only says that the rest is still to be made, for the day when somebody wants the whole map or an app.
[ -n "${PART:-}" ] || { [ "${FOR:-everything}" = grapevine ] && PART=town || PART=all; }
if [ "$(cat "$DONE" 2>/dev/null)" != "$FROM" ] || [ "${ASSETS:-}" = again ] || { [ "$PART" != town ] && [ -f Saved/BCImport/town_only ]; }; then
	[ "$PART" = town ] && mkdir -p Saved/BCImport && touch Saved/BCImport/town_only
	WHOLE=0
	for try in 1 2 3; do
		say "Making the assets, start $try. The Unreal editor opens by itself and closes again; please leave its window alone. Every minute a line here says how far it is. The game can be played when everything is there"
		mkdir -p Saved/BCImport; rm -f Saved/BCImport/result.txt
		BC_AGAIN="$([ "${ASSETS:-}" = again ] && [ "$try" = 1 ] && echo 1)" BC_PART="$PART" BC_STEPS="" bash Scripts/editor_until.sh Saved/BCImport/result.txt "$EDITOR" "$PWD/BonnieClyde.uproject" -nosplash -unattended -abslog="$PWD/Saved/Logs/bc_assets.log" -ExecCmds="py build_steps.py"
		if [ -f Saved/BCImport/result.txt ]; then WHOLE=1; cat Saved/BCImport/result.txt; grep -q "^failed: none" Saved/BCImport/result.txt && { echo "$FROM" > "$DONE"; [ "$PART" = town ] || rm -f Saved/BCImport/town_only; }; break; fi
		echo "The editor stopped early. The end of its log:"; tail -n 8 Saved/Logs/bc_assets.log 2>/dev/null
	done
fi
[ -f Content/Generated/Slice/L_Grapevine.umap ] || { echo "Grapevine was not built. Please send the lines above, and Saved/Logs/bc_assets.log" >&2; exit 1; }
# Also when there was nothing to import: the code is compiled, one can play.
if [ ! -f Saved/BCImport/grapevine_ready ]; then
	# A town that could not be made, or an Unreal that fell over three times: the new program with the old town is no game.
	if [ "$WHOLE" = 0 ] || grep -qE '^failed:.*slice' Saved/BCImport/result.txt 2>/dev/null; then
		echo "What Grapevine needs could not be made. Please send the lines above, and Saved/Logs/bc_assets.log" >&2; exit 1
	fi
	date +%H:%M > Saved/BCImport/grapevine_ready
fi
[ "${FOR:-everything}" = grapevine ] && [ "$WHOLE" = 0 ] && { say "Unreal stopped before everything was made"; exit 4; }
# A step that failed, or something that has to be there and is not. In the words of Content/Data/complete.txt.
LACK="$(bash Scripts/complete.sh | cut -d'|' -f1 | paste -sd, - | sed 's/,/, /g')"
if [ -n "$LACK" ]; then
	# Empty: the next start looks at every step again.
	: > "$DONE"
	say "Not everything could be made. Missing: $LACK. The same command again makes only what is missing"
fi
if [ "${FOR:-everything}" = grapevine ]; then
	[ -z "$LACK" ] || exit 5
	# The shaders for the chip of this Mac, or the first game would wait for them. The game opens, looks at every corner of the town behind its first picture, and closes.
	# When somebody closes it, or it hangs, that is no fault: then the first start does the rest.
	MADE="$FROM $(cksum < "$UE_ROOT/Engine/Build/Build.version")"
	if [ "$(cat Saved/BCImport/shaders_made 2>/dev/null)" != "$MADE" ]; then
		say "Making the shaders. The game opens and closes once by itself; please leave its window alone"
		"$EDITOR" "$PWD/BonnieClyde.uproject" -game -BCPrepareOnly -BCAppSaves -SaveToUserDir -nosplash -abslog="$PWD/Saved/Logs/prepare.log" >/dev/null 2>&1 &
		GAME=$!; BEGAN=$(date +%s)
		while kill -0 "$GAME" 2>/dev/null; do sleep "${BEAT:-5}"; [ $(($(date +%s) - BEGAN)) -lt 2400 ] || kill "$GAME" 2>/dev/null; done
		wait "$GAME" 2>/dev/null; crc_after "$GAME" "$PWD/Saved/Logs/prepare.log"
		if grep -q "Preparing: done, and that was all" Saved/Logs/prepare.log 2>/dev/null; then echo "$MADE" > Saved/BCImport/shaders_made; fi
	fi
	say "Grapevine and everything for it is made"; exit 0
fi
[ -n "$LACK" ] || STEPS=none exec Scripts/by_time.sh
STEPS=none Scripts/by_time.sh; code=$?
[ "$code" = 0 ] && code=5
exit "$code"
