#!/bin/bash
# Does Scripts/reporters.sh end the helper of our own editor, and no other one? With stand-ins: small scripts called UnrealEditor and CrashReportClient. Needs no Unreal; 30 seconds.
#   tools/reporters-check.sh             BASH_OLD=<path> runs the scripts with another Bash, such as 3.2
cd "$(dirname "$0")/../unreal/BonnieClyde" || exit 2
SH="${BASH_OLD:-bash}"; W="$(mktemp -d "${TMPDIR:-/tmp}/bc helpers.XXXXXX")" || exit 2; BAD=0; N=0
trap 'for one in $(cat "$W"/*.pid 2>/dev/null); do kill -9 "$one" 2>/dev/null; done; rm -rf "$W"' EXIT
mkdir -p "$W/MacOS" "$W/Saved"
# The helper: takes a whole core for ever. Or, when its folder says so, writes its report and ends.
cat > "$W/MacOS/CrashReportClient" <<'S'
#!/bin/bash
[ ! -f "$1/short" ] || { sleep 3; echo sent > "$1/sent"; exit 0; }
while :; do :; done
S
# The editor: leaves a helper behind and ends with the code 3.
cat > "$W/MacOS/UnrealEditor" <<'S'
#!/bin/bash
W="$(cd "$(dirname "$0")/.." && pwd)"; folder="$W/Saved/EnsureReport-UnrealEditor-pid-$$-A1"; mkdir -p "$folder"
echo "<GameName>UE-BonnieClyde</GameName>" > "$folder/CrashContext.runtime-xml"
for a in "$@"; do case "$a" in -abslog=*) log="${a#-abslog=}" ;; -crash) touch "$folder/short"; echo "Fatal error" > "$log" ;; -result=*) echo done > "${a#-result=}" ;; esac; done
"$W/MacOS/CrashReportClient" "$folder" -Unattended > /dev/null 2>&1 &
echo $! > "$W/own.pid"; echo "$folder" > "$W/folder"; sleep 1
exit 3
S
chmod +x "$W"/MacOS/*
says() { N=$((N + 1)); if [ "$2" = "$3" ]; then echo "yes  $1"; else echo "NO   $1: $2 instead of $3"; BAD=$((BAD + 1)); fi; }
runs() { if kill -0 "$(cat "$W/$1.pid")" 2>/dev/null; then echo runs; else echo ended; fi; }
helper() { # name, number of its editor, what its report says
	local folder="$W/Saved/$1 CrashReport-UnrealEditor${2:+-pid-$2}-B2"; mkdir -p "$folder"; echo "$3" > "$folder/CrashContext.runtime-xml"
	"$W/MacOS/CrashReportClient" "$folder" -Unattended > /dev/null 2>&1 & echo $! > "$W/$1.pid"; disown
}
sh -c : & GONE=$!; wait "$GONE"
( exec -a "/x/UnrealEditor /y/BonnieClyde.uproject" sleep 300 ) & echo $! > "$W/editor.pid"; disown
helper ours "$GONE" "<GameName>UE-BonnieClyde</GameName>"
helper other "$GONE" "<GameName>UE-Somebody</GameName>"
helper open "$(cat "$W/editor.pid")" "<GameName>UE-BonnieClyde</GameName>"
helper nameless "" "<GameName>UE-BonnieClyde</GameName>"
export CRC_ENSURE=2
$SH -c '. Scripts/reporters.sh; crc_run "$@"' x "$W/MacOS/UnrealEditor" -abslog="$W/log"
says "the code of the editor comes back" $? 3
says "its helper is ended" "$(runs own)" ended
says "one of an earlier editor is left to the next start" "$(runs ours)" runs
$SH -euo pipefail -c '. Scripts/reporters.sh; crc_run "$@" || true; crc_after ""; crc_after 999999; echo through > "$0"' "$W/through" "$W/MacOS/UnrealEditor" -abslog="$W/log"
says "also in a script that ends at the first fault" "$(cat "$W/through" 2>/dev/null)" through
$SH -c '. Scripts/reporters.sh; crc_run "$@"' x "$W/MacOS/UnrealEditor" -abslog="$W/log" -crash
says "after a real crash the helper finishes its report" "$(cat "$(cat "$W/folder")/sent" 2>/dev/null)" sent
SHOW=0 $SH Scripts/editor_until.sh "$W/result.txt" "$W/MacOS/UnrealEditor" -abslog="$W/log2" -result="$W/result.txt"
says "after an import the helper is ended" "$(runs own)" ended
# shellcheck disable=SC2016
says "a helper that is not busy is left alone" "$(CRC_BUSY=100000 $SH -c '. Scripts/reporters.sh; crc_sweep')" 0
says "one is swept away" "$(CRC_BUSY=1 $SH -c '. Scripts/reporters.sh; crc_sweep')" 1
says "and that is ours" "$(runs ours)" ended
says "not the one of another project" "$(runs other)" runs
says "not the one of an editor that is open" "$(runs open)" runs
says "not one without the number of its editor" "$(runs nameless)" runs
BEGAN=$(date +%s); helper cook "$GONE" "<GameName>UE-BonnieClyde</GameName>"
$SH -c '. Scripts/reporters.sh; crc_since "$1"' x "$BEGAN"
says "after packaging the new one is ended" "$(runs cook) $(runs other)" "ended runs"
says "the times of ps are read" "$(printf '540:12.34\n' | $SH -c '. Scripts/reporters.sh; crc_seconds') $(printf '2-01:02:03\n' | $SH -c '. Scripts/reporters.sh; crc_seconds')" "32412 176523"
echo "$N looked at, $BAD wrong"; [ "$BAD" = 0 ]
