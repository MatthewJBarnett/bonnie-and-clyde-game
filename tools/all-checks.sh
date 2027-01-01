#!/bin/bash
# Every check that needs no Unreal, all at the same time, one line each. Under a minute with four cores.
#   tools/all-checks.sh                 everything; exit code 0 when nothing failed
#   tools/all-checks.sh lint missions   only these
#   tools/all-checks.sh setup           once: makes .tmp/checks (about 700 MB, not in git) with what `places` and `shaders` need, from PyPI
# "--" means that a check could not run here; that is no failure, but no proof either. The whole text of each check: .tmp/checks-out/<run>/<name>.txt
cd "$(dirname "$0")/.." || exit 2
GAME=unreal/BonnieClyde; BC=$GAME/Content/Python/bc; VENV="${CHECKS_PYTHON:-$PWD/.tmp/checks/bin/python}"
if [ "${1:-}" = setup ]; then
	python3 -m venv .tmp/checks && .tmp/checks/bin/pip install -q -r tools/worldgen/requirements.txt slangpy && echo "Ready."; exit
fi
export PYTHONDONTWRITEBYTECODE=1
# Several people may check at the same time.
mkdir -p .tmp/checks-out; find .tmp/checks-out -mindepth 1 -maxdepth 1 -mmin +600 -exec rm -rf {} +
OUT="$(mktemp -d "$PWD/.tmp/checks-out/XXXXXX")"
has() { [ -x "$VENV" ] && "$VENV" -c "import $1" 2>/dev/null; }

c_lint() { python3 tools/unreal-lint.py; }
c_pointers() { python3 tools/unreal-pointers.py; }              # pointers into lists that move, bare addresses of actors
c_keys() { python3 tools/keys-check.py; }                      # no bad key, no key by hand in a text
c_content() { node tools/check-content.mjs; }
c_missions() { node tools/lint-missions.mjs; }
c_fields() { python3 $BC/missions.py; }                      # the same missions as the game reads them
c_pressroom() { node tools/pressroom.mjs; }                   # newspapers, rumors, songs, police files, put together from pieces
c_people() { node tools/people-check.mjs; }                 # one spelling, one name, one work for everybody; choices are remembered
c_about() { node src/content/about/_check.mjs; }              # names of fonts, notice of the engine
c_timeline() { node tools/timeline-check.mjs; }
c_voices() { node assets-src/audio/voices-check.mjs; }
c_heard() { node tools/voice-check.mjs --must; }               # every line of a scene, a talk and a job has a recording; nobody murmurs
c_buildings() { python3 $BC/world_buildings_check.py; }
c_pierce() {                                                  # what goes through what in Grapevine: real models at their places; LIMIT is what is known and harmless
	local art="${BC_SOURCEART:-$PWD/$GAME/SourceArt}"; [ -x "${BLENDER_PY:-/opt/blender/bin/python}" ] || [ -x "${BLENDER_APP:-/Applications/Blender.app/Contents/MacOS/Blender}" ] || { echo "needs Blender, see tools/blender.sh"; return 99; }
	[ -d "$art/furniture" ] || { echo "needs the models: BC_SOURCEART"; return 99; }
	BC_SOURCEART="$art" tools/blender.sh tools/worldgen/pierce.py --limit 45
}
c_seats() { python3 tools/seats-check.py; }                  # whoever sits in Grapevine has something under them
c_words() { python3 tools/words.py; }                         # a limit for the words of each place in Grapevine
c_doors() { node tools/doors-check.mjs; }                     # what can be entered says so, what cannot has no open door
c_houses() { python3 tools/town-houses.py --check; }            # which houses belong to the small maps
c_towns() { python3 $BC/slice.py; }                          # the small maps
c_places() { has numba || { echo "needs: tools/all-checks.sh setup"; return 99; }; "$VENV" tools/worldgen/agree.py; }
c_shaders() { has slangpy || { echo "needs: tools/all-checks.sh setup"; return 99; }; BC_SLANG_CPU=1 "$VENV" $BC/check_hlsl.py || return 1; echo "all snippets compile"; }
c_python() { git ls-files -co --exclude-standard '*.py' | python3 -c "
import sys
names = [n.rstrip('\n') for n in sys.stdin]
bad = 0
for n in names:
    try: compile(open(n, encoding='utf-8').read(), n, 'exec')
    except FileNotFoundError: pass
    except (SyntaxError, ValueError) as e: bad += 1; print(n, e)
print(len(names), 'files,', bad, 'broken'); sys.exit(bool(bad))"; }
c_pictures() { python3 tools/changed-pictures-check.py; }        # a picture painted again under its old name is imported again, also in the short import of Grapevine
c_firstmodels() { python3 tools/first-models-check.py; }       # what stands in no plan of the town comes with the short import too: things one picks up, the train, names on vans
c_scripts() {
	local n=0 bad=0 file
	while IFS= read -r file; do
		[ -f "$file" ] || continue
		n=$((n + 1)); bash -n "$file" || bad=$((bad + 1))
		# A .command without this right does not open in the Finder.
		[ -x "$file" ] || { echo "$file may not be executed: chmod +x"; bad=$((bad + 1)); }
	done < <(git ls-files -co --exclude-standard '*.sh' '*.command')
	# bash -n of a new Bash sees nothing wrong with what the old one of a Mac cannot do.
	python3 tools/mac-scripts.py || bad=$((bad + 1))
	echo "$n scripts, $bad with a fault"; [ "$bad" = 0 ]
}
# Is Content/Data what tools/export-data.mjs would write now? Tried in a copy, so that nothing here changes.
c_data() {
	local copy name bad=0; copy="$(mktemp -d)"; mkdir -p "$copy/tools"; cp -R src "$copy/"; cp tools/export-data.mjs "$copy/tools/"; cp package.json "$copy/"
	node "$copy/tools/export-data.mjs" >/dev/null || { rm -rf "$copy"; return 1; }
	for name in "$copy/$GAME"/Content/Data/*.json; do cmp -s "$name" "$GAME/Content/Data/$(basename "$name")" || { bad=1; echo "$(basename "$name") is old: node tools/export-data.mjs"; }; done
	rm -rf "$copy"; [ "$bad" = 0 ] && echo "as exported"; return "$bad"
}
c_json() { git ls-files -co --exclude-standard "$GAME/Content/Data/*.json" 'docs/unreal/*.json' 'assets-src/**/*.json' | python3 -c "
import json, sys
bad = n = 0
for name in (l.rstrip('\n') for l in sys.stdin):
    try: json.load(open(name, encoding='utf-8')); n += 1
    except FileNotFoundError: pass
    except ValueError as e: bad += 1; print(name, e)
print(n, 'files,', bad, 'broken'); sys.exit(bool(bad))"; }
c_art() { tools/art-list.sh check; }
c_complete() { python3 tools/complete-check.py; }            # the list that decides whether somebody may play
c_hidden() { python3 tools/unreal-hidden.py; }                # a constant that a member of the same name hides stops it too
c_shadow() { python3 tools/unreal-shadow.py; }                # a local name that hides a member stops the compiler
c_stars() { python3 tools/goal-stars.py; }                   # the yellow word of a goal: nobody sees the stars round it
c_menu() { python3 tools/menu-check.py; }                    # nothing in the Esc menu that does not belong there
c_first() { python3 tools/first-people-check.py; }              # the short import brings a body for everybody who gives a job of the small game or speaks in it
c_artfiles() { python3 tools/art-files-check.py; }            # every file that the import reads under SourceArt lies in a branch of docs/unreal/art.json
c_helpers() { tools/reporters-check.sh; }                      # Unreal's helpers that stay behind are ended, and no others
c_whole() { python3 tools/whole-people-check.py; }              # nobody comes out of the import as a hat only: the first person that an editor replaces
c_weeds() { python3 tools/worldgen/weeds.py; }               # no weeds before doors, on steps or in a roadway
c_merge() { ! git grep -nE '^(<<<<<<<|>>>>>>>) ' -- . && echo "no marks of a conflict"; }

ALL="lint shadow hidden pointers keys menu stars content missions fields timeline people about pressroom voices heard buildings doors pierce weeds seats words towns houses places shaders data json art artfiles complete pictures firstmodels first whole python scripts helpers merge"
WANTED="${*:-$ALL}"
for name in $WANTED; do case " $ALL " in *" $name "*) ;; *) echo "There is no check $name. There are: $ALL"; exit 2 ;; esac; done
BEGAN=$(date +%s)
for name in $WANTED; do
	( began=$(date +%s); "c_$name" > "$OUT/$name.txt" 2>&1; code=$?; echo "$code $(($(date +%s) - began))" > "$OUT/$name.end" ) &
done
FAILED=0
for name in $WANTED; do
	while [ ! -s "$OUT/$name.end" ]; do sleep 0.2; done
	read -r code seconds < "$OUT/$name.end"
	case "$code" in 0) mark="ok  " ;; 99) mark="--  " ;; *) mark="FAIL"; FAILED=$((FAILED + 1)) ;; esac
	printf '%s %-10s %3s s  %s\n' "$mark" "$name" "$seconds" "$(grep -v '^[[:space:]]*$' "$OUT/$name.txt" | tail -n 1 | cut -c1-150)"
	case "$code" in 0|99) ;; *) grep -v '^[[:space:]]*$' "$OUT/$name.txt" | head -n 5 | cut -c1-200 | sed 's/^/       /' ;; esac
done
wait
echo "$FAILED failed, $(($(date +%s) - BEGAN)) s. Everything they said: ${OUT#"$PWD/"}"
[ "$FAILED" = 0 ]
