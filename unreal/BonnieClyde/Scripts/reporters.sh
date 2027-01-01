#!/bin/bash
# Unreal's helper for crash reports, CrashReportClient, can stay behind when an editor or a game has closed, and then uses a whole core for hours: six of them on one Mac, 1 January 2027.
# It comes after a crash, and also after a fault that Unreal only writes down while it closes. To be read into other scripts:  . Scripts/reporters.sh
#   crc_after <number> [log]     a program that we started has closed: its helper gets a moment to finish, 90 seconds after a real crash and 15 otherwise, and is then ended. No other one is
#   crc_run <program> [words...] starts a program, waits for it, does the same and gives back its code. CRC_LATER=1: the helper is waited for in the background
#   crc_since <time> [log]       for a program that starts its editors by itself (RunUAT): the helpers of this game that came since then and whose editor has closed
#   crc_sweep                    those of this game that were left over earlier and have used two minutes of the processor or more. Says how many it has ended
# Which editor a helper belongs to stands in the name of the folder it was given: ...pid-<number>... A helper without that is left alone.
# Never with a code of its own: some who read this in end at the first one that is not 0.
crc_text() { ps -ww -o command= -p "$1" 2>/dev/null || true; }
crc_born() { ps -o lstart= -p "$1" 2>/dev/null || true; }
crc_all() {
	local one
	for one in $(pgrep -f 'CrashReportClie' 2>/dev/null); do case "$(ps -ww -o comm= -p "$one" 2>/dev/null)" in *CrashReportClie*) echo "$one" ;; esac; done
}
crc_editor() { crc_text "$1" | sed -n 's/.*pid-\([0-9][0-9]*\).*/\1/p'; }
crc_gone() { # has that editor closed? After a while its number can belong to something else.
	case "$(crc_text "$1")" in *UnrealEditor*|*BonnieClyde*) return 1 ;; esac
}
crc_ours() { # by its own words, or by the report in its folder
	local what number folder rest
	what="$(crc_text "$1")"; number="$(crc_editor "$1")"
	case "$what" in *BonnieClyde*) return 0 ;; esac
	folder="${what#*/CrashReportClient }"; folder="/${folder#*/}"; rest="${folder#*pid-$number}"
	folder="${folder%%pid-$number*}pid-$number${rest%%[ /]*}"
	grep -q 'BonnieClyde' "$folder/CrashContext.runtime-xml" 2>/dev/null
}
# Seconds from what ps writes: 540:12.34, 01:02:03 or 2-01:02:03.
crc_seconds() { awk '{d = 0; t = $1; if ((i = index(t, "-")) > 0) {d = substr(t, 1, i - 1); t = substr(t, i + 1)} n = split(t, p, ":"); for (i = 1; i <= n; i++) s = s * 60 + p[i]; printf "%d\n", d * 86400 + s}'; }
crc_end() {
	local one born n
	for one in "$@"; do
		born="$(crc_born "$one")"; [ -n "$born" ] || continue
		kill "$one" 2>/dev/null
		for n in 1 2 3 4 5; do [ "$(crc_born "$one")" = "$born" ] || break; sleep 1; done
		if [ "$(crc_born "$one")" = "$born" ]; then kill -9 "$one" 2>/dev/null; fi
	done
	return 0
}
crc_of() { local one; for one in $(crc_all); do [ "$(crc_editor "$one")" != "$1" ] || echo "$one"; done; }
crc_new() { # since this time
	local one age number
	for one in $(crc_all); do
		number="$(crc_editor "$one")"; age="$(ps -o etime= -p "$one" 2>/dev/null | crc_seconds || true)"
		if [ -n "$number" ] && [ -n "$age" ] && [ "$age" -le $(($(date +%s) - $1 + 2)) ] && crc_gone "$number" && crc_ours "$one"; then echo "$one"; fi
	done
}
crc_wait() { # which ones, of what, log
	local left="${CRC_ENSURE:-15}" found="" looks=0
	if [ -n "$3" ] && grep -qE 'Fatal error|Assertion failed|Unhandled Exception|Critical error' "$3" 2>/dev/null; then left="${CRC_CRASH:-90}"; fi
	while :; do
		found="$("$1" "$2")"; looks=$((looks + 1))
		# It can come a moment after the editor has gone.
		if [ -z "$found" ] && [ "$looks" -ge 3 ]; then return 0; fi
		[ "$left" -gt 0 ] || break
		sleep 1; left=$((left - 1))
	done
	crc_end $found
}
crc_after() {
	local n
	[ -n "${1:-}" ] || return 0
	for n in 1 2 3 4 5; do kill -0 "$1" 2>/dev/null || break; sleep 1; done
	if kill -0 "$1" 2>/dev/null; then return 0; fi
	crc_wait crc_of "$1" "${2:-}"
}
crc_since() { crc_wait crc_new "$1" "${2:-}"; }
crc_run() {
	local file code=0 log="" one number
	for one in "$@"; do case "$one" in -abslog=*) log="${one#-abslog=}" ;; esac; done
	file="$(mktemp "${TMPDIR:-/tmp}/bc_number.XXXXXX")" || { "$@"; return; }
	# The program takes the place of this shell and keeps its number. In front, so that Control and C reach it.
	( sh -c 'echo $PPID' > "$file"; exec "$@" ) || code=$?
	number="$(cat "$file" 2>/dev/null)"; rm -f "$file"
	if [ -n "${CRC_LATER:-}" ]; then ( crc_after "$number" "$log" ) < /dev/null > /dev/null 2>&1 &
	else crc_after "$number" "$log"; fi
	return "$code"
}
crc_sweep() {
	local one number list="" n=0
	for one in $(crc_all); do
		number="$(crc_editor "$one")"
		if [ -n "$number" ] && crc_gone "$number" && [ "$(ps -o time= -p "$one" 2>/dev/null | crc_seconds)" -ge "${CRC_BUSY:-120}" ] 2>/dev/null && crc_ours "$one"; then list="$list $one"; n=$((n + 1)); fi
	done
	crc_end $list
	echo "$n"
}
