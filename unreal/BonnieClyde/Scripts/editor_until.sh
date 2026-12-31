#!/bin/bash
# editor_until.sh <file> <editor> <arguments...>: runs the Unreal editor until it ends, or until <file> is there and two more minutes have gone by.
# Seen on 5.8.2: after the step for people everything is saved, then the editor crashes while it closes and its process never ends.
file="$1"; shift
"$@" >/dev/null 2>&1 &
editor=$!; trap 'kill "$editor" 2>/dev/null; sleep 5; kill -9 "$editor" 2>/dev/null; exit 130' INT TERM
seen=0
while kill -0 "$editor" 2>/dev/null; do
	sleep 5
	[ -f "$file" ] && [ -z "${KEEP:-}" ] || continue
	seen=$((seen + 5))
	if [ "$seen" -ge 120 ]; then echo "The editor has finished its work but does not close. Closing it"; kill -9 "$editor" 2>/dev/null; break; fi
done
wait "$editor" 2>/dev/null
exit 0
