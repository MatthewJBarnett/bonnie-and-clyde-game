#!/bin/bash
# Compiles the project on a Mac.  Usage: build_mac.sh [editor|game]   (default: editor)
# Set UE_ROOT if Unreal is not in the launcher's usual place.
set -uo pipefail

UE_ROOT="${UE_ROOT:-$(ls -d "/Users/Shared/Epic Games"/UE_5.[89] 2>/dev/null | head -1)}"
PROJECT="$(cd "$(dirname "$0")/.." && pwd)"
case "${1:-editor}" in
	editor) TARGET=BonnieClydeEditor ;;
	game) TARGET=BonnieClyde ;;
	*) echo "Usage: $0 [editor|game]" >&2; exit 2 ;;
esac

# Installing Homebrew or the command line tools can switch the active developer folder away from Xcode, and Unreal then finds no SDK.
if [ -z "${DEVELOPER_DIR:-}" ] && [ -d /Applications/Xcode.app ]; then
	export DEVELOPER_DIR=/Applications/Xcode.app/Contents/Developer
fi

LOG="$(mktemp -t bcbuild)"
trap 'rm -f "$LOG"' EXIT
"$UE_ROOT/Engine/Build/BatchFiles/Mac/Build.sh" "$TARGET" Mac Development -Project="$PROJECT/BonnieClyde.uproject" -WaitMutex -NoHotReload 2>&1 | tee "$LOG"
RESULT=${PIPESTATUS[0]}

# Unreal 5.8.2 with Xcode 27.3: the code compiles, but xcodebuild fails when Unreal Build Accelerator runs it (making the .app), and 5.8 has no
# switch that really turns the accelerator off. The build then stops one step before its end, and that last step writes Binaries/Mac/BonnieClyde.target,
# without which nothing can be packaged. Both steps work by hand, so run them here. Any other failure is reported as it is.
if [ "$RESULT" -ne 0 ] && [ "$TARGET" = BonnieClyde ] && grep -q "Failed to finalize the .app with Xcode" "$LOG"; then
	echo "Making the .app again outside Unreal Build Accelerator..."
	WORK="$PROJECT/Intermediate/Build/Mac/arm64/$TARGET/Development"
	META="$(grep -hoE 'CurrentVersionNumber = [0-9]+' "$UE_ROOT/Engine/Source/Programs/UnrealBuildTool/Modes/WriteMetadataMode.cs" 2>/dev/null | grep -oE '[0-9]+$')"
	ubt() { "$(ls -d "$UE_ROOT"/Engine/Binaries/ThirdParty/DotNet/*/mac-arm64/dotnet | tail -1)" "$UE_ROOT/Engine/Binaries/DotNET/UnrealBuildTool/UnrealBuildTool.dll" "$@"; }
	{ ubt -Mode=ApplePostBuildSync -Input="$WORK/PostBuildSync_$TARGET.json" && ubt -Mode=WriteMetadata -Input="$WORK/TargetMetadata.json" -Version="${META:-2}"; } > "$LOG" 2>&1
	RESULT=$?
	[ "$RESULT" -eq 0 ] || cat "$LOG"
fi
if [ "$RESULT" -eq 0 ] && [ ! -f "$PROJECT/Binaries/Mac/$TARGET.target" ]; then
	echo "Compiled, but Binaries/Mac/$TARGET.target is missing, so no app can be made from it." >&2; RESULT=1
fi

[ "$RESULT" -eq 0 ] && echo "$TARGET: BUILT" || echo "$TARGET: FAILED ($RESULT)"
exit "$RESULT"
