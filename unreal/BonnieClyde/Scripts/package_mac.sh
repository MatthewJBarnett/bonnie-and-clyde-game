#!/bin/bash
# Makes the game of docs/unreal/V1.md as an app: only Grapevine and what it needs, Development, for Macs with Apple chips.
#   Scripts/package_mac.sh              build, cook, make the app
#   SKIP_BUILD=1 Scripts/package_mac.sh the program is built already
#   AGAIN=1 Scripts/package_mac.sh      cook only what changed since the last time
#   STRICT=1 Scripts/package_mac.sh     stop at an asset that does not cook, instead of leaving it out
#   ZIP=1 Scripts/package_mac.sh        also a zip beside the app, ready for AirDrop or a drive (needs as much room again)
# Before: compile the editor, import the art, build L_Grapevine (bc/slice.py). Close the Unreal editor. Nothing is uploaded, no account is used.
# How to open the app on another Mac: docs/unreal/packaging.md
set -uo pipefail

UE_ROOT="${UE_ROOT:-$(for u in "/Users/Shared/Epic Games"/UE_5.[89]; do [ -x "$u/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor" ] && { echo "$u"; break; }; done)}"
PROJECT="$(cd "$(dirname "$0")/.." && pwd)"
MAP=/Game/Generated/Slice/L_Grapevine
# The large map as well only with WORLD=1, and when bc/world.py has said that it is ready. That app opens it by itself. That the map lies there is no reason.
OPEN=""
if [ "${WORLD:-0}" = 1 ] && [ -f "$PROJECT/Content/Data/world_ready.txt" ] && [ -f "$PROJECT/Content/Generated/World/BC_World.umap" ]; then
	MAPS="$MAP+/Game/Generated/World/BC_World"; OPEN=" -BCWholeMap"
else
	MAPS="$MAP"
fi
OUT="${OUT:-$PROJECT/Saved/Package}"
LOG="$PROJECT/Saved/Logs/package_mac.log"
NAME=BonnieClyde

stop() { echo "PACKAGE: FAILED. $1" >&2; exit 1; }
first_errors() {
	echo "The first errors (all of them: $1):"
	grep -E "(^|[^a-zA-Z])(Error|ERROR|error):|Fatal error|Assertion failed|AutomationException|BUILD FAILED|PackagingResults: Error" "$1" | grep -v "0 error" | awk '!seen[$0]++' | head -25
}

[ -x "$UE_ROOT/Engine/Build/BatchFiles/RunUAT.sh" ] || stop "No Unreal Engine at $UE_ROOT. Set UE_ROOT."
[ -f "$PROJECT/Content${MAP#/Game}.umap" ] || stop "$MAP does not exist yet. Build it with bc/slice.py."
if [ -z "${DEVELOPER_DIR:-}" ] && [ -d /Applications/Xcode.app ]; then
	export DEVELOPER_DIR=/Applications/Xcode.app/Contents/Developer
fi
mkdir -p "$PROJECT/Saved/Logs" "$OUT"

# The program first and by itself: build_mac.sh knows how to get past the last step that fails inside Unreal Build Accelerator.
if [ -z "${SKIP_BUILD:-}" ]; then
	"$PROJECT/Scripts/build_mac.sh" game || stop "The program does not compile, see above."
fi
[ -f "$PROJECT/Binaries/Mac/$NAME.target" ] || stop "There is no built program. Run without SKIP_BUILD."

# An app of an earlier run must not pass for a new one.
OLD="$OUT/before"
rm -rf "$OLD"
[ -d "$OUT/Mac" ] && mv "$OUT/Mac" "$OLD"

EXTRA=()
[ -n "${AGAIN:-}" ] && EXTRA+=(-iterativecooking)
[ -n "${STRICT:-}" ] || EXTRA+=(-ignorecookerrors)
# -SaveToUserDir: saved games go to the home folder and not into the app, which would spoil its signature.
echo "Cooking $MAPS. The first time compiles all shaders and can take an hour or more. Log: $LOG"
START=$(date +%s)
"$UE_ROOT/Engine/Build/BatchFiles/RunUAT.sh" BuildCookRun -project="$PROJECT/$NAME.uproject" -target="$NAME" -platform=Mac -clientconfig=Development \
	-nop4 -unattended -utf8output -nocompileeditor -skipbuild -cook -map="$MAPS" -stage -pak -iostore -compressed -package \
	-archive -archivedirectory="$OUT" -cmdline="-SaveToUserDir$OPEN" ${EXTRA[@]+"${EXTRA[@]}"} > "$LOG" 2>&1 &
UAT=$!
trap 'kill "$UAT" 2>/dev/null' INT TERM
while kill -0 "$UAT" 2>/dev/null; do
	sleep 30
	tail -n 1 "$LOG" | cut -c1-160
done
wait "$UAT"
RESULT=$?
# The editor that cooks is started by RunUAT, so its number is not known here.
. "$PROJECT/Scripts/reporters.sh"; crc_since "$START" "$LOG"
MINUTES=$(( ($(date +%s) - START) / 60 ))

APP="$(find "$OUT/Mac" -maxdepth 3 -name '*.app' -type d 2>/dev/null | head -1)"
if [ "$RESULT" -ne 0 ] || [ -z "$APP" ]; then
	first_errors "$LOG"
	[ -d "$OLD" ] && echo "The app of the run before is still in $OLD."
	stop "RunUAT ended with $RESULT after $MINUTES minutes."
fi
rm -rf "$OLD"

# An app without its data starts and shows nothing, so look before calling it done.
if ! find "$APP" "$(dirname "$APP")" \( -name '*.utoc' -o -name '*.pak' \) -size +1M 2>/dev/null | grep -q .; then
	stop "$APP was made, but the game data is not in it."
fi
find "$APP" \( -name '*.utoc' -o -name '*.pak' \) -size +1M 2>/dev/null | grep -q . || echo "NOTE: the game data lies beside the app and not in it. Give away the whole folder $(dirname "$APP"), never the app alone."
BINARY="$(find "$APP/Contents/MacOS" -type f -perm -u+x | head -1)"
lipo -archs "$BINARY" 2>/dev/null | grep -q arm64 || stop "$BINARY is not for Apple chips."
# What Finder and the internet hang on files does not belong into a signature.
xattr -cr "$APP" 2>/dev/null
# Apple chips start only signed programs. "-" signs for nobody: no account, no certificate.
if ! codesign --verify --deep "$APP" 2>/dev/null; then
	echo "Signing without an account"
	# With its rights: without the file it would lose the network and its box.
	codesign --force --deep --entitlements "$PROJECT/Build/Mac/Resources/Sandbox.Server.entitlements" --sign - "$APP" || stop "$APP could not be signed."
fi
# One rule for all apps: in a box, with a right to the one folder of the saved games. Otherwise a game begun in one is missing in the other.
RIGHTS="$(codesign -d --entitlements - "$APP" 2>/dev/null)"
case "$RIGHTS" in
	*app-sandbox*"Application Support/BonnieClyde"*|*"Application Support/BonnieClyde"*app-sandbox*) ;;
	*) echo "The app has other rights than Build/Mac/Resources/Sandbox.Server.entitlements: signing it with them"
		codesign --force --entitlements "$PROJECT/Build/Mac/Resources/Sandbox.Server.entitlements" --sign - "$APP" || stop "$APP could not be signed." ;;
esac

# After the last signing. A seal that is broken here says "is damaged" on the other Mac, and there is no Open Anyway for that.
codesign --verify --deep "$APP" || stop "The signature of $APP is not whole, so another Mac would call it damaged."
# Stricter rules, for example about where files lie: worth knowing, but no reason to throw away an hour of cooking.
codesign --verify --deep --strict "$APP" || echo "NOTE: the strict check of the signature complains, see above. Try the app on the other Mac before you rely on it."
if [ -n "${ZIP:-}" ]; then
	# As the Finder packs it: links and rights inside of the app stay as they are signed.
	rm -f "$OUT/Grapevine.zip"
	ditto -c -k --sequesterRsrc --keepParent "$APP" "$OUT/Grapevine.zip" || stop "The zip could not be made. Is there enough room?"
	echo "For the other Mac: $OUT/Grapevine.zip, $(du -sh "$OUT/Grapevine.zip" | cut -f1)"
fi

COOK_ERRORS=$(grep -cE "Log[A-Za-z]+: Error:" "$LOG" || true)
if [ "$COOK_ERRORS" -gt 0 ]; then
	echo "$COOK_ERRORS errors while cooking; what they name may be missing in the app."
	first_errors "$LOG"
fi
echo "PACKAGE: DONE in $MINUTES minutes, $(du -sh "$APP" | cut -f1)"
echo "$APP"
. "$PROJECT/Scripts/app_box.sh"; BOX="$(app_box "$APP")"
echo "Saved games: ~/Library/Application Support/BonnieClyde/Online. Logs and pictures, once it has been started: ${BOX:-~/Library/Application Support/Epic/$NAME}" | sed "s#$HOME#~#"
