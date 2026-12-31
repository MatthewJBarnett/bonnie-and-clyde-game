#!/bin/bash
# editor_until.sh <file> <editor> <arguments...>: runs the Unreal editor until it ends, or until <file> is there and two more minutes have gone by.
# Seen on 5.8.2: after the step for people everything is saved, then the editor crashes while it closes and its process never ends.
file="$1"; shift
"$@" >/dev/null 2>&1 &
editor=$!; trap 'kill "$editor" 2>/dev/null; sleep 5; kill -9 "$editor" 2>/dev/null; exit 130' INT TERM
# An editor that hangs writes nothing any more: after an hour without a new line in its log it is stopped, and whoever called this can start again.
log=""; for a in "$@"; do case "$a" in -abslog=*) log="${a#-abslog=}";; esac; done
seen=0; size=-1; quiet=0
while kill -0 "$editor" 2>/dev/null; do
	sleep 5
	if [ -n "$log" ] && [ ! -f "$file" ] && [ -z "${KEEP:-}" ]; then
		now=$(wc -c <"$log" 2>/dev/null || echo 0)
		if [ "$now" = "$size" ]; then quiet=$((quiet + 5)); else quiet=0; size=$now; fi
		if [ "$quiet" -ge "${QUIET:-3600}" ]; then echo "The editor has written nothing for an hour. Stopping it"; kill -9 "$editor" 2>/dev/null; break; fi
	fi
	[ -f "$file" ] && [ -z "${KEEP:-}" ] || continue
	seen=$((seen + 5))
	if [ "$seen" -ge 120 ]; then echo "The editor has finished its work but does not close. Closing it"; kill -9 "$editor" 2>/dev/null; break; fi
done
wait "$editor" 2>/dev/null
exit 0
