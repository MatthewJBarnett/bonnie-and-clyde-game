#!/bin/bash
# editor_until.sh <file> <editor> <arguments...>: runs the Unreal editor until it ends, or until <file> is there and two more minutes have gone by.
# Seen on 5.8.2: after the step for people everything is saved, then the editor crashes while it closes and its process never ends.
# An import that takes long is done by several editors, one after the other: each ends by itself before it needs too much memory and leaves again.json (Content/Python/bc/parts.py). That is no crash.
. "$(dirname "$0")/reporters.sh"
file="$1"; shift
again="$(dirname "$file")/again.json"; rm -f "$again"; export BC_RESTART=1
editor=""; log=""; trap '[ -n "$editor" ] && kill "$editor" 2>/dev/null; sleep 5; kill -9 "$editor" 2>/dev/null; wait "$editor" 2>/dev/null; crc_after "$editor" "$log"; exit 130' INT TERM
# An editor that hangs writes nothing any more: after an hour without a new line in its log it is stopped, and whoever called this can start again.
for a in "$@"; do case "$a" in -abslog=*) log="${a#-abslog=}";; esac; done
told=60; shown=""
# How far it is, for the person in front of the computer: one line a minute, written by Content/Python/bc/keep.py. SHOW=0 for none.
far="$(dirname "$file")/progress.txt"; rm -f "$far"
tell() {
	told=$((told + 5)); [ "${SHOW:-1}" != 0 ] && [ "$told" -ge 60 ] || return 0
	if [ -s "$far" ]; then line="$(head -n 1 "$far")"; else line="Unreal is starting"; fi
	[ "$line" = "$shown" ] && more="   (still at it)" || more=""
	echo "$(date +%H:%M)  $line$more"; shown="$line"; told=0
}
while :; do
[ -f "$again" ] && echo "$(date +%H:%M)  Unreal is closed and opened again now and then, so that it does not fill the memory. It goes on where it was"
"$@" >/dev/null 2>&1 &
editor=$!; seen=0; size=-1; quiet=0; asked="$(cksum "$again" 2>/dev/null)"
while kill -0 "$editor" 2>/dev/null; do
	sleep 5
	# There, and not the one this editor was started with.
	ends=0; [ -f "$again" ] && [ "$(cksum "$again" 2>/dev/null)" != "$asked" ] && ends=1
	if [ -n "$log" ] && [ ! -f "$file" ] && [ "$ends" = 0 ] && [ -z "${KEEP:-}" ]; then
		now=$(wc -c <"$log" 2>/dev/null || echo 0)
		if [ "$now" = "$size" ]; then quiet=$((quiet + 5)); else quiet=0; size=$now; fi
		if [ "$quiet" -ge "${QUIET:-3600}" ]; then echo "The editor has written nothing for an hour. Stopping it"; kill -9 "$editor" 2>/dev/null; break; fi
	fi
	{ [ -f "$file" ] || [ "$ends" = 1 ]; } && [ -z "${KEEP:-}" ] || { tell; continue; }
	seen=$((seen + 5))
	if [ "$seen" -ge "${CLOSING:-120}" ]; then echo "The editor has finished its work but does not close. Closing it"; kill -9 "$editor" 2>/dev/null; break; fi
done
wait "$editor" 2>/dev/null
# The helper for reports of this very editor does not always end by itself.
crc_after "$editor" "$log"
[ ! -f "$file" ] && [ -f "$again" ] && [ "$(cksum "$again" 2>/dev/null)" != "$asked" ] || break
done
rm -f "$again"
exit 0
