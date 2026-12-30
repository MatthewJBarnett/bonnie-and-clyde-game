#!/bin/bash
# From a fresh copy of the repository to the game as an app, on any Mac with Apple chips. One command, safe to run again: finished parts are skipped.
#   unreal/BonnieClyde/Scripts/second_mac.sh check     only looks whether this Mac is ready, changes nothing
#   unreal/BonnieClyde/Scripts/second_mac.sh           art, compile, assets, Grapevine as an app
#   unreal/BonnieClyde/Scripts/second_mac.sh world     the whole map as well, then the app again
# It installs nothing, uses no account and uploads nothing. Everything stays inside this folder.
set -uo pipefail
cd "$(dirname "$0")/.." || exit 1
WHAT="${1:-grapevine}"; BAD=0
export UE_ROOT="${UE_ROOT:-/Users/Shared/Epic Games/UE_5.8}"
say() { printf '\n== %s  (%s)\n' "$*" "$(date +%H:%M)"; }
need() { if [ "$1" = yes ]; then echo "ok       $2"; else echo "MISSING  $2"; BAD=1; fi; }
yes_if() { if "$@" >/dev/null 2>&1; then echo yes; else echo no; fi; }

say "Is this Mac ready?"
need "$(yes_if test "$(uname -m)" = arm64)" "a Mac with an Apple chip"
need "$(yes_if test -d "$UE_ROOT/Engine/Build/BatchFiles")" "Unreal Engine 5.8 in $UE_ROOT (Epic Games Launcher, Library; elsewhere: set UE_ROOT)"
[ -d /Applications/Xcode.app ] && export DEVELOPER_DIR=/Applications/Xcode.app/Contents/Developer
need "$(yes_if xcodebuild -version)" "Xcode from the App Store, opened once so that it could finish installing"
FREE=$(df -g . | awk 'NR==2 {print $4}')
need "$(yes_if test "${FREE:-0}" -ge 120)" "120 GB of free space (there are ${FREE:-0} GB)"
[ "$BAD" = 0 ] || { echo; echo "Please add what is missing, then run this again."; exit 2; }
[ "$WHAT" = check ] && { echo; echo "This Mac can build the game."; exit 0; }

ART="core surfaces buildings furniture nature props rail brands audio weapons vehicles cars-1920s cast clips people people-2 people-3 vehicles-light vehicles-burnt vehicles-damage-1 vehicles-damage-2 cars-light cars-damage-1 cars-damage-2"
mkdir -p SourceArt Saved/Logs
for name in $ART; do
	mark="SourceArt/.fetched-$name"
	now=$(git ls-remote origin "refs/heads/art-$name" | cut -f1)
	[ -n "$now" ] || { echo "art-$name is not on GitHub, going on without it"; continue; }
	[ -f "$mark" ] && [ "$(cat "$mark")" = "$now" ] && continue
	say "Fetching the art: $name"
	if git fetch -q --depth 1 origin "refs/heads/art-$name" && git -C "$(git rev-parse --show-toplevel)" archive FETCH_HEAD | tar -x -C SourceArt; then echo "$now" > "$mark"; else echo "art-$name did not arrive, going on without it" >&2; fi
done

# Some files were too large for GitHub and come in pieces.
[ -f SourceArt/vehicles/join.sh ] && bash SourceArt/vehicles/join.sh

Scripts/build.sh code || exit 1
if [ "${ASSETS:-}" = again ] || [ ! -f Content/Generated/Slice/L_Grapevine.umap ]; then
	# A step that fails is named in Saved/BCImport/result.txt; the game goes on without it.
	Scripts/build.sh assets || echo "Some asset steps failed, see above. Going on."
fi
[ -f Content/Generated/Slice/L_Grapevine.umap ] || { echo "Grapevine was not built. See Saved/Logs/bc_assets.log" >&2; exit 1; }
if [ "$WHAT" = world ]; then say "The whole map"; Scripts/world.sh everything || echo "The map stopped early. The same command goes on where it stopped." >&2; fi
say "The app"
Scripts/package_mac.sh
