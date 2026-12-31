#!/usr/bin/env python3
"""Every file of SourceArt that the import reads lies in a branch of docs/unreal/art.json. Reads only lists of names (git ls-tree), no pictures and models, and never downloads.
    python3 tools/art-files-check.py              the list of this checkout
    python3 tools/art-files-check.py <commit>     the list of another version of the code
On 31 December 2026 art-audio was made anew without the sky and the minigames. Computers that had fetched the older one kept the files, so only an empty copy showed it.
Two ways to find that: what the scripts name must be there; and what an earlier version of the list brought, and no version brings now, must not be named in scripts, C++ or data.
BC_ART_REPO: the repository with the art, when this folder has none."""
import ast
import json
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GAME = os.path.join(ROOT, 'unreal', 'BonnieClyde')
REPO = os.environ.get('BC_ART_REPO') or ROOT
LIST = 'docs/unreal/art.json'


def git(*words):
    done = subprocess.run(['git', '-C', REPO, *words], capture_output=True, text=True, env=dict(os.environ, GIT_NO_LAZY_FETCH='1'))
    return done.stdout if done.returncode == 0 else None


def text(path):
    with open(os.path.join(GAME, path), encoding='utf-8') as file:
        return file.read()


def named():
    """What the steps ask for by name: file -> step."""
    out = {'audio/manifest.json': 'audio', 'characters/catalog.json': 'ai', 'cast/default.glb': 'characters'}
    scripts = 'Content/Python/bc/'
    out.update({'environment/%s.png' % name: 'environment' for name in re.findall(r"\btexture\('(\w+)'", text(scripts + 'environment.py'))})
    out.update({'effects/%s.png' % name: 'fire' for name in re.findall(r'\b(T_FX_\w+)\.png', text(scripts + 'fire.py'))})
    for node in ast.parse(text(scripts + 'materials.py')).body:
        if isinstance(node, ast.Assign) and getattr(node.targets[0], 'id', '') == 'TEXTURES':
            keys = [k.value for k in node.value.keys] if isinstance(node.value, ast.Dict) else [k.arg for k in node.value.keywords]
            out.update({'core/T_BC_%s.png' % {'WhiteMask': 'White'}.get(name, name): 'materials' for name in keys})
    for node in ast.parse(text(scripts + 'minigames.py')).body:
        if isinstance(node, ast.Assign) and getattr(node.targets[0], 'id', '') == 'NEEDED':
            out.update({key.value + '.glb': 'minigames' for key in node.value.keys})
    out.update({'cast/%s/body.glb' % row['id']: 'characters' for row in json.loads(text('Content/Data/cast.json'))})
    return out


def words():
    """Every name in quotes in scripts and C++, and every word in the data."""
    found = set()
    for folder, ends in (('Content/Python', ('.py',)), ('Source', ('.cpp', '.h')), ('Config', ('.ini',)), ('Content/Data', ('.json',))):
        for here, _, files in os.walk(os.path.join(GAME, folder)):
            for name in files:
                if name.endswith(ends):
                    with open(os.path.join(here, name), encoding='utf-8', errors='replace') as file:
                        found.update(re.findall(r'\w+', file.read()))
    return found


def branches(commit):
    found = git('show', '%s:%s' % (commit, LIST))
    return json.loads(found)['branches'] if found else {}


def main():
    if len(sys.argv) > 1:
        rows = branches(sys.argv[1])
        if not rows:
            sys.exit('%s has no %s' % (sys.argv[1], LIST))
    else:
        with open(os.path.join(ROOT, LIST), encoding='utf-8') as file:
            rows = json.load(file)['branches']
    now, unknown = {}, []
    for name, commit in rows.items():
        listing = git('ls-tree', '-r', '--name-only', commit)
        if listing is None:
            unknown.append(name)
        else:
            now.update(dict.fromkeys(listing.splitlines(), name))
    if unknown:
        print('needs the art in Git (or BC_ART_REPO): ' + ' '.join(unknown))
        return 99
    need = named()
    # A folder of models needs one list of them. The voices have a list of their own.
    need.update({'%s/catalog.json' % os.path.dirname(file): step for file, step in list(need.items()) if file.endswith('.glb') and file.count('/') == 1 and step == 'minigames'})
    lost = {file: step for file, step in need.items() if file not in now}

    # What only older computers still have.
    before = {}
    seen = set(rows.values())
    for commit in (git('log', '--format=%H', '--all', '--', LIST) or '').split():
        for name, art in branches(commit).items():
            if art not in seen:
                seen.add(art)
                for file in (git('ls-tree', '-r', '--name-only', art) or '').splitlines():
                    before.setdefault(file, name)
    old = sorted(file for file in before if file not in now and file not in lost)
    known = words() if old else set()
    for file in old:
        folder, stem = os.path.dirname(file), os.path.splitext(os.path.basename(file))[0]
        if stem in known and not stem.startswith('catalog'):
            lost[file] = 'named in the code or the data'
    for file, step in sorted(lost.items()):
        print('in no branch of the list: %s (%s)%s' % (file, step, ', art-%s had it' % before[file] if file in before else ''))
    print('%d files in %d branches, %d asked for by name, %d older ones that nothing names, %d missing' % (len(now), len(rows), len(need), len(old) - len(set(old) & set(lost)), len(lost)))
    return 1 if lost else 0


if __name__ == '__main__':
    sys.exit(main())
