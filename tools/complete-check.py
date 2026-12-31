#!/usr/bin/env python3
"""Content/Data/complete.txt says what must exist before anybody may play. A wrong name in it would lock everybody out, so this reads the import scripts and says which row none of them makes.
    python3 tools/complete-check.py      exit code 1 when a row is wrong
For every row: the step exists in build_all.py, its script (or one it uses) names the folder, and it makes a file of that name: written out in the script, or as 'T_UI_' + something where the something
is a word of the script, one of the ten or a picture of the interface. Rows with * need enough of them. The first page of the game reads only rows without *."""
import ast
import glob
import json
import os
import re
import sys

GAME = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'unreal', 'BonnieClyde')
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(GAME, 'Content', 'Python'))
import build_inputs  # noqa: E402


def words_of(texts):
    """Every piece of text in the scripts, also those inside of f'...' and 'a b c'.split()."""
    out = set()
    for text in texts:
        for node in ast.walk(ast.parse(text)):
            if isinstance(node, ast.Constant) and isinstance(node.value, str) and len(node.value) < 4000:
                out.add(node.value)
                out.update(node.value.split())
    return out


def main():
    read = build_inputs.reader(GAME)
    steps = {name.split('.')[0] for name in re.findall(r"'([\w.]+)'", ' '.join(re.findall(r'^(?:FIRST|REST) = (\[.*?\])', read('Content/Python/build_all.py').decode(), re.M | re.S)))}
    cast = {row['id'] for row in json.loads(read('Content/Data/cast.json'))}
    bad, rows, seen = [], 0, set()
    for number, line in enumerate(read('Content/Data/complete.txt').decode().split('\n'), 1):
        if not line or line.startswith('#'):
            continue
        rows += 1
        wrong = lambda text: bad.append('complete.txt:%d: %s: %s' % (number, line, text))  # noqa: E731
        part = line.split('|')
        if len(part) != 5 or not part[1].isdigit() or not part[4].isdigit() or not part[2]:
            wrong('needs step|minutes|words|file|how many')
            continue
        step, _, words, file, least = part
        seen.add(step)
        if ',' in words:
            wrong('no comma in the words: the player reads them in a row')
        folder, name = os.path.split(file)
        stem, end = os.path.splitext(name)
        if step not in steps:
            wrong('build_all.py has no step ' + step)
            continue
        if end not in ('.uasset', '.umap') or (end == '.umap') != name.startswith('L_'):
            wrong('maps end with .umap, everything else with .uasset')
        if int(least) < 1 or ('*' not in file and int(least) != 1):
            wrong('one file is one')
        known = words_of(build_inputs.modules(step, read).values())
        top = '/Game/Generated/' + folder.split('/*')[0]
        parents = [top[:i] for i in range(len('/Game/Generated/') + 1, len(top) + 1) if top[i:i + 1] in ('/', '')]
        tail = top[len(parents[0]):] if parents else ''
        # import_art makes one folder for each folder of the art.
        areas = {f for wanted in build_inputs.ART.values() for f in wanted or ()} | {f for several in build_inputs.BRANCH.values() for f in several}
        if step == 'import_art' and folder.startswith('Art/') and folder.split('/')[1] in areas:
            top = '/Game/Generated/Art'
        if not any(w.rstrip('/') == top or w.startswith(top + '/') for w in known) and not (any(w.rstrip('/') == parents[0] for w in known) and any(tail in w for w in known)):
            wrong('no script of this step writes to ' + top)
        # The longest beginning that stands in a script; the rest has to be a word it can be put together with.
        front = max((w.rsplit('/', 1)[-1] for w in known if w.rsplit('/', 1)[-1] and stem.startswith(re.split(r'[%{*.]', w.rsplit('/', 1)[-1])[0]) and len(re.split(r'[%{*.]', w.rsplit('/', 1)[-1])[0]) > 1), key=lambda w: len(re.split(r'[%{*.]', w)[0]), default='')
        front = re.split(r'[%{*.]', front)[0]
        rest = stem[len(front):]
        if '*' in stem:
            if not front or front != stem.split('*')[0]:
                wrong('no script of this step makes names that begin with ' + stem.split('*')[0])
            if step == 'ui' and len(glob.glob(os.path.join(GAME, 'Content/Data/UI/*.png'))) < int(least):
                wrong('there are fewer pictures')
        elif rest and not (front.endswith('_') and (rest in known or rest in cast)):
            wrong('no script of this step makes ' + stem + (', only ' + front + '...' if front else ''))
    for step in ('materials', 'import_art', 'slice', 'characters', 'combat', 'ai', 'audio', 'interaction'):
        if step not in seen:
            bad.append('complete.txt has no row for %s, and half a game would start' % step)
    # Whoever shortens the C++ or the script finds the other half here.
    for place in ('Source/BCCore/Private/BCComplete.cpp', 'Scripts/complete.sh'):
        if b'complete.txt' not in (read(place) or b''):
            bad.append(place + ' does not read complete.txt any more')
    print('\n'.join(bad) if bad else '%d rows, all made by the import' % rows)
    return bool(bad)


if __name__ == '__main__':
    sys.exit(main())
