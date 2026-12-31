#!/bin/bash
# docs/unreal/art.json: which commit of each art branch belongs to this version of the code. unreal/BonnieClyde/Scripts/second_mac.sh fetches exactly these.
#   tools/art-list.sh                   compares the list with GitHub, changes nothing
#   tools/art-list.sh take cast people  writes the newest commit of art-cast and art-people into it; without names: of all that are in it
#   tools/art-list.sh check             without network: is the list well formed?
#   tools/art-list.sh over cast-new     the same as take, for a branch that lies over older ones: its files and the rows of its catalog_<name>.json replace those of the same name. The last one wins
# Whoever pushes new art that the code needs takes it into the list in the same commit as the code.
cd "$(dirname "$0")/.." || exit 2
LIST=docs/unreal/art.json
rows() { sed -nE 's/^ *"([a-z0-9-]+)": "([0-9a-f]{40})",?$/\1 \2/p' "$LIST"; }
case "${1:-look}" in
check)
	python3 - "$LIST" <<'P' || exit 1
import json, re, sys
rows = json.load(open(sys.argv[1]))['branches']
bad = [k for k, v in rows.items() if not re.fullmatch('[0-9a-f]{40}', v)]
over = json.load(open(sys.argv[1])).get('over', '').split()
lost = [n for n in over if n not in rows]
print('not a commit:', bad) if bad else print('"over" names what is not in the list:', lost) if lost else print(len(rows), 'art branches,', len(over), 'of them over others')
sys.exit(bool(bad or lost))
P
	[ "$(rows | wc -l)" -eq "$(python3 -c "import json;print(len(json.load(open('$LIST'))['branches']))")" ] || { echo "$LIST must have one branch a line, or the shell cannot read it"; exit 1; } ;;
look)
	heads="$(git ls-remote origin 'refs/heads/art-*')" || exit 1
	rows | while read -r name have; do
		now="$(echo "$heads" | awk -v r="refs/heads/art-$name" '$2 == r {print $1}')"
		if [ -z "$now" ]; then echo "GONE  art-$name"; elif [ "$now" != "$have" ]; then echo "newer art-$name ${now:0:8}, the list has ${have:0:8}"; fi
	done
	echo "$heads" | sed -n 's#.*refs/heads/art-##p' | while read -r name; do rows | grep -q "^$name " || echo "not in the list: art-$name"; done ;;
take|over)
	MODE="$1"; shift; heads="$(git ls-remote origin 'refs/heads/art-*')" || exit 1
	MODE="$MODE" HEADS="$heads" python3 - "$LIST" "$@" <<'P'
import json, os, sys
path, names = sys.argv[1], sys.argv[2:]
heads = {line.split('refs/heads/art-')[1]: line.split()[0] for line in os.environ['HEADS'].splitlines()}
data = json.load(open(path))
for name in names or list(data['branches']):
    if name not in heads: sys.exit('There is no branch art-' + name)
    if data['branches'].get(name) != heads[name]: print('art-%s: %s' % (name, heads[name][:8]))
    data['branches'][name] = heads[name]
    if os.environ['MODE'] == 'over':
        data['over'] = ' '.join([n for n in data.get('over', '').split() if n != name] + [name])
json.dump(data, open(path, 'w'), indent=1); open(path, 'a').write('\n')
P
	;;
*) sed -n '2,7p' "$0"; exit 2 ;;
esac
