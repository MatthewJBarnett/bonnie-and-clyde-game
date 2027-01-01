#!/bin/bash
# The first drive through a town stutters because the graphics chip gets each shader the first time it is seen. This plays the app once, notes them all and
# packs the list into the next app, which prepares them during the title page.
#   Scripts/package_mac.sh                      1. an app, as usual
#   Scripts/pso_cache.sh record 30              2. the automatic player for 30 minutes, noting every shader. Window in front, hands off
#   Scripts/pso_cache.sh bundle                 3. makes Build/Mac/PipelineCaches/<name>.spc
#   AGAIN=1 Scripts/package_mac.sh              4. the app again, now with the list
# Again after new materials: step 2 adds to what was noted before. APP=/path/BonnieClyde.app if it is not in Saved/Package. CLEAR=1 record starts anew.
set -uo pipefail
cd "$(dirname "$0")/.." || exit 1
. Scripts/reporters.sh
PROJECT="$PWD"; NAME=BonnieClyde; KEEP="$PROJECT/Saved/PSO"; FORMAT="${FORMAT:-SF_METAL_SM6}"
stop() { echo "PSO: $1" >&2; exit 1; }
mkdir -p "$KEEP" Saved/Logs
case "${1:-}" in
record)
	APP="${APP:-$(find "$PROJECT/Saved/Package" -maxdepth 4 -name "$NAME*.app" -type d 2>/dev/null | head -n 1)}"
	[ -d "$APP" ] || stop "no app. Run Scripts/package_mac.sh first, or set APP."
	PROGRAM="$(find "$APP/Contents/MacOS" -maxdepth 1 -type f -perm -u+x | head -n 1)"
	[ -n "$PROGRAM" ] || stop "no program inside $APP"
	[ -n "${CLEAR:-}" ] && rm -f "$KEEP"/*.rec.upipelinecache
	touch "$KEEP/.start"; sleep 1
	. Scripts/app_box.sh; LOG="$(app_log "$APP" "$PROJECT/Saved/Logs/PsoRecord.log")"; rm -f "$LOG"
	"$PROGRAM" -logPSO -BCSkipTitle -SaveToUserDir -windowed -ResX=1920 -ResY=1080 -abslog="$LOG" -ExecCmds="BC.Perf.Soak ${2:-30} quit" >/dev/null 2>&1
	COUNT=0
	for folder in "$HOME/Library/Application Support/Epic/$NAME" "$HOME/Library/Application Support/$NAME" "$HOME/Library/Containers" "$APP" "$PROJECT/Saved/CollectedPSOs"; do
		[ -e "$folder" ] || continue
		while IFS= read -r -d '' file; do cp "$file" "$KEEP/" && COUNT=$((COUNT + 1)); done < <(find "$folder" -name '*.rec.upipelinecache' -newer "$KEEP/.start" -print0 2>/dev/null)
	done
	echo "New shader states met: $(grep -c "Encountered a new" "$LOG" 2>/dev/null)"
	[ "$COUNT" -gt 0 ] || stop "the game wrote no list (*.rec.upipelinecache). Is r.ShaderPipelineCache.Enabled=1 in the app? Log: $LOG"
	echo "PSO: $COUNT new list(s) in $KEEP. Next: Scripts/pso_cache.sh bundle"
	;;
bundle)
	EDITOR=""
	for place in "${UE_ROOT:-}" "/Users/Shared/Epic Games"/UE_5.[89] "/Volumes"/*"/Epic Games"/UE_5.[89]; do
		for binary in UnrealEditor-Cmd UnrealEditor.app/Contents/MacOS/UnrealEditor; do
			if [ -z "$EDITOR" ] && [ -n "$place" ] && [ -x "$place/Engine/Binaries/Mac/$binary" ]; then EDITOR="$place/Engine/Binaries/Mac/$binary"; fi
		done
	done
	[ -n "$EDITOR" ] || stop "Unreal was not found. Set UE_ROOT to its folder."
	KEYS="$(find "$PROJECT/Saved/Cooked" -type d -path '*Metadata/PipelineCaches' 2>/dev/null | head -n 1)"
	[ -n "$KEYS" ] && ls "$KEYS"/*.shk >/dev/null 2>&1 || stop "no *.shk from the last cook. Package once with NeedsShaderStableKeys=true (it is in DefaultEngine.ini)."
	ls "$KEEP"/*.rec.upipelinecache >/dev/null 2>&1 || stop "nothing noted yet. Scripts/pso_cache.sh record 30"
	OUT="$PROJECT/Build/Mac/PipelineCaches/BC_${NAME}_$FORMAT.spc"; mkdir -p "$(dirname "$OUT")"; rm -f "$OUT"
	crc_run "$EDITOR" "$PROJECT/$NAME.uproject" -run=ShaderPipelineCacheTools expand "$KEEP/*.rec.upipelinecache" "$KEYS/*.shk" "$OUT" -unattended -nosplash -abslog="$PROJECT/Saved/Logs/PsoBundle.log" >/dev/null 2>&1
	[ -s "$OUT" ] || stop "no file was made. See Saved/Logs/PsoBundle.log"
	echo "PSO: $OUT, $(wc -c <"$OUT") bytes. Next: AGAIN=1 Scripts/package_mac.sh; its log should name this file."
	;;
*) sed -n '2,8p' "$0"; exit 2 ;;
esac
