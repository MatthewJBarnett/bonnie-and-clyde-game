#!/bin/bash
# Builds the game on a Mac (or Linux). Usage:
#   Scripts/build.sh              build the editor and make every generated asset
#   Scripts/build.sh code         only compile
#   Scripts/build.sh assets       only run Content/Python/build_all.py
#   Scripts/build.sh editor       compile, then open the editor
#   Scripts/build.sh package      make the finished game in Saved/Package
# Set UE_ROOT if Unreal is not in the usual place.
set -euo pipefail
cd "$(dirname "$0")/.."
. Scripts/reporters.sh
PROJECT="$PWD/BonnieClyde.uproject"
STEP="${1:-all}"

say() { printf '\n== %s\n' "$*"; }
fail() { printf '\nERROR: %s\n' "$*" >&2; exit 1; }

find_unreal() {
	local place
	for place in "${UE_ROOT:-}" "/Users/Shared/Epic Games/UE_5.8" "/Users/Shared/Epic Games/UE_5.9" "/Volumes"/*"/Epic Games/UE_5.8" "/Volumes"/*"/Epic Games/UE_5.9" "$HOME/UnrealEngine" "/opt/UnrealEngine"; do
		if [ -n "$place" ] && [ -d "$place/Engine/Build/BatchFiles" ]; then echo "$place"; return; fi
	done
	fail "Unreal Engine 5.8 or 5.9 was not found. Install it in the Epic Games Launcher, or set UE_ROOT to its folder."
}

UE="$(find_unreal)"
if [ "$(uname)" = Darwin ]; then
	PLATFORM=Mac
	EDITOR="$UE/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor"
	EDITOR_CMD="$UE/Engine/Binaries/Mac/UnrealEditor-Cmd"
	BUILD="$UE/Engine/Build/BatchFiles/Mac/Build.sh"
	xcodebuild -version >/dev/null 2>&1 || fail "Xcode is missing or has not been opened yet. Unreal 5.8 needs Xcode 26. Then run: sudo xcode-select -s /Applications/Xcode.app"
else
	PLATFORM=Linux
	EDITOR="$UE/Engine/Binaries/Linux/UnrealEditor"
	EDITOR_CMD="$UE/Engine/Binaries/Linux/UnrealEditor-Cmd"
	BUILD="$UE/Engine/Build/BatchFiles/Linux/Build.sh"
fi
[ -x "$EDITOR_CMD" ] || EDITOR_CMD="$EDITOR"

check_files() {
	# Without Git LFS the models are small text files that name the real ones.
	if grep -rlE '^version https://git-lfs' --include='*.glb' --include='*.png' --include='*.jpg' SourceArt 2>/dev/null | head -1 | grep -q .; then
		fail "The models have not been downloaded. Run: git lfs install && git lfs pull"
	fi
	if ! grep -q '"Name": "Iris"' BonnieClyde.uproject; then
		echo "WARNING: BonnieClyde.uproject does not enable the Iris plugin, but Config/DefaultEngine.ini turns Iris on. See docs/unreal/core.md."
	fi
	mkdir -p Saved/Logs
}

compile() {
	say "Compiling the editor. The first time takes 10 to 40 minutes"
	if [ "$PLATFORM" = Mac ]; then
		# Knows the faults of Xcode with this engine version.
		UE_ROOT="$UE" Scripts/build_mac.sh editor 2>&1 | tee Saved/Logs/bc_build.log || fail "Compiling failed. The whole text is in Saved/Logs/bc_build.log"
	else
		"$BUILD" BonnieClydeEditor "$PLATFORM" Development -Project="$PROJECT" -WaitMutex 2>&1 | tee Saved/Logs/bc_build.log || fail "Compiling failed. The whole text is in Saved/Logs/bc_build.log"
	fi
}

assets() {
	say "Making the generated assets. The first time takes hours; later only what changed is made again"
	# Several editors one after the other, so that none fills the memory: Content/Python/bc/parts.py.
	local again=Saved/BCImport/again.json asked=""; rm -f "$again"
	while :; do
		asked="$(cksum "$again" 2>/dev/null || true)"
		BC_RESTART=1 crc_run "$EDITOR_CMD" "$PROJECT" -run=pythonscript -script="$PWD/Content/Python/build_all.py" -unattended -nosplash -stdout -AllowCommandletRendering -abslog="$PWD/Saved/Logs/bc_assets.log" || true
		[ ! -f Saved/BCImport/result.txt ] && [ -f "$again" ] && [ "$(cksum "$again")" != "$asked" ] || break
	done
	if [ ! -f Saved/BCImport/result.txt ]; then fail "The asset build stopped early. See Saved/Logs/bc_assets.log"; fi
	cat Saved/BCImport/result.txt
	grep -q '^failed: none' Saved/BCImport/result.txt || fail "Some steps failed. See Saved/Logs/bc_assets.log"
}

package() {
	say "Packaging. This takes a while"
	local began code=0; began=$(date +%s)
	"$UE/Engine/Build/BatchFiles/RunUAT.sh" BuildCookRun -project="$PROJECT" -platform="$PLATFORM" -clientconfig=Development \
		-build -cook -stage -pak -iostore -compressed -archive -archivedirectory="$PWD/Saved/Package" -unattended -nop4 -utf8output || code=$?
	crc_since "$began"; [ "$code" = 0 ] || return "$code"
	say "The game is in $PWD/Saved/Package"
}

check_files
case "$STEP" in
	all) compile; rm -f Saved/BCImport/result.txt; assets ;;
	code) compile ;;
	assets) rm -f Saved/BCImport/result.txt; assets ;;
	editor) compile; crc_run "$EDITOR" "$PROJECT" & ;;
	package) compile; package ;;
	*) sed -n '2,9p' "$0"; exit 2 ;;
esac
