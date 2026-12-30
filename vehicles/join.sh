#!/bin/bash
# Joins the files that were too large for GitHub (100 MB). Run in SourceArt/vehicles after fetching art-vehicles-damage-1 and -2; checks each, then removes the pieces.
cd "$(dirname "$0")" || exit 1
for first in *.glb.part_aa; do
	[ -f "$first" ] || continue
	f="${first%.part_aa}"; cat "$f".part_* > "$f.new" || exit 1
	if [ "$(shasum -a 256 "$f.new" | cut -d' ' -f1)" = "$(cat "$f.sha256")" ]; then mv -f "$f.new" "$f"; rm -f "$f".part_* "$f.sha256"; echo "$f"; else rm -f "$f.new"; echo "$f IS BROKEN, fetch again" >&2; fi
done
