#!/bin/bash
# Can this copy of the game be played? Everything imported, no step failed, and the program newer than the code. Changes nothing.
#   Scripts/complete.sh         prints one line for each thing that is missing, "<what>|<minutes>", and ends with 1; prints nothing and ends with 0 when all is there
#   Scripts/complete.sh from    what the assets would be made from now: compared with Saved/BCImport/second_mac_done
#   PROJECT=<folder> LIST=<file>  looks at another copy, with another list
cd "${PROJECT:-$(dirname "$0")/..}" || exit 2
LIST="${LIST:-Content/Data/complete.txt}"; RESULT=Saved/BCImport/result.txt; DONE=Saved/BCImport/second_mac_done
from() { echo "$(git rev-parse HEAD:./Content/Python HEAD:./Content/Data 2>/dev/null | tr '\n' ' ')$(cat SourceArt/.fetched-* 2>/dev/null | cksum)"; }
[ "${1:-}" = from ] && { from; exit 0; }
[ -s "$LIST" ] || { echo "The list of what must be there ($LIST)|0"; exit 1; }
missing() {
	local step minutes words file least one n failed lib newer
	# second_mac.sh takes the result away before it begins, so without one an import was stopped in the middle.
	if [ ! -f "$RESULT" ]; then echo "The end of the import|10"; fi
	failed="$(sed -n 's/^failed: //p' "$RESULT" 2>/dev/null | tr -d ' ' | tr ',' '\n' | sed 's/\..*//' | grep -v '^none$' | sort -u)"
	for one in $failed; do
		words="$(grep "^$one|" "$LIST" | head -n 1 | cut -d'|' -f3)"; minutes="$(grep "^$one|" "$LIST" | head -n 1 | cut -d'|' -f2)"
		echo "${words:-$one}|${minutes:-3}"
	done
	if [ -s "$DONE" ] && [ -f "$RESULT" ] && [ -z "$failed" ] && [ "$(cat "$DONE")" != "$(from)" ]; then echo "What is new since the last import|20"; fi
	while IFS='|' read -r step minutes words file least; do
		case "$step" in ''|'#'*) continue ;; esac
		n=0
		for one in Content/Generated/$file; do [ -s "$one" ] && n=$((n + 1)); done
		[ "$n" -ge "$least" ] || echo "$words|$minutes"
	done < "$LIST"
	# The newest of what the last compile wrote. A compile without anything new writes only build.txt.
	lib="$(ls -t Binaries/Mac/*UnrealEditor-BC*.dylib Content/Data/build.txt 2>/dev/null | head -n 1)"
	if ! ls Binaries/Mac/*UnrealEditor-BCLaw.dylib >/dev/null 2>&1; then echo "The program|15"
	elif [ -d Source ]; then
		newer="$(find Source -type f \( -name '*.cpp' -o -name '*.h' -o -name '*.cs' \) -newer "$lib" 2>/dev/null | head -n 1)"
		[ -z "$newer" ] || echo "The newest program|10"
	fi
}
ALL="$(missing | awk -F'|' '!seen[$1]++')"
[ -z "$ALL" ] && exit 0
echo "$ALL"; exit 1
