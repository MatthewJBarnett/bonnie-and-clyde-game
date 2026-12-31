#!/usr/bin/env python3
"""Nobody comes out of the import as a hat only. The first person that an editor replaces arrives as one mesh, without an error (Unreal 5.8.2).
Runs the real step of bc/characters.py with a stand-in for Unreal that has this fault."""
import json, os, struct, sys, tempfile
from unittest.mock import MagicMock
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(ROOT, 'unreal/BonnieClyde/Content/Python'))
box = tempfile.TemporaryDirectory()
art = os.path.join(box.name, 'SourceArt')
unreal = sys.modules['unreal'] = MagicMock()
unreal.Paths.convert_relative_path_to_full.side_effect = lambda p: p
unreal.Paths.project_saved_dir.return_value = unreal.Paths.project_dir.return_value = box.name
for kind in ('Skeleton', 'SkeletalMesh', 'Texture2D', 'StaticMesh', 'AnimSequence'):
    setattr(unreal, kind, type(kind, (), {}))
import build_inputs
from bc import characters as c, keep, parts

store = {}                   # path -> class: what lies in Content
state = dict(deleted=set(), used=False, always=False, imports=[])


def glb(path, meshes, images, stamp=''):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    text = json.dumps(dict(nodes=[dict(mesh=k, skin=0) for k in range(meshes)], images=[{}] * images, extras=stamp)).encode()
    with open(path, 'wb') as f:
        f.write(struct.pack('<4sIII4s', b'glTF', 2, 20 + len(text), len(text), b'JSON') + text)


def bring(path, folder, pipe):
    """Unreal: replacing somebody for the first time in an editor makes one mesh."""
    name = os.path.basename(path)
    state['imports'].append(os.path.basename(folder) + '/' + name)
    if name.startswith('hat_'):
        store.update({folder + '/' + name[:-4]: 'StaticMesh', folder + '/' + name[:-4] + '_base': 'Texture2D'})
        return True
    meshes, images = c.contents(path) if hasattr(c, 'contents') else (8, 5)
    if folder in state['deleted'] and (not state['used'] or state['always']):
        state['used'] = True
        store[folder + '/body'] = 'SkeletalMesh'
        return True
    if folder + '/body' in store:
        return True          # over the old mesh only that mesh is made anew
    store.update({folder + '/' + ('body' if k == 0 else 'part%d' % k): 'SkeletalMesh' for k in range(1 if 'town' in folder else meshes)})
    store.update({folder + '/pic%d' % k: 'Texture2D' for k in range(images)})
    store.setdefault(folder + '/skel', 'Skeleton')
    return True


def delete(path):
    state['deleted'].add(os.path.dirname(path))
    return store.pop(path, None) is not None


lib = c.LIB = MagicMock()
lib.list_assets.side_effect = lambda folder, **k: [p for p in sorted(store) if p.startswith(folder + '/')]
lib.does_directory_exist.side_effect = lambda folder: any(p.startswith(folder + '/') for p in store)
lib.does_asset_exist.return_value = True
lib.delete_asset.side_effect = delete
c.class_of = lambda path: store.get(str(path), '')
c.assets_in = lambda folder, cls: [MagicMock() for p in store if p.startswith(folder + '/') and store[p] == cls.__name__]
c.source_root = lambda: art
c._run_import = bring
c.prepared = lambda path, folder, cast: path
c.people_glb = MagicMock(VERSION=6)
c.people_glb.joined.side_effect = lambda source, target, **k: (glb(target, 1, 5), 3)[1]
c.build_body = lambda *a: MagicMock()
c.whole_physics = lambda: c.ROOT + '/default/pic0' in store
c.lend_physics = lambda everybody: 0
c.square_up = c.keep_sizes = c.build_anim_set = c.Masters = MagicMock()
c.get_or_create = MagicMock()
build_inputs.dress_key = lambda read: 'look'
build_inputs.load = lambda root: {}
keep._ours = lambda name: (lambda *a: [])
said = []
c.log = lambda text: said.append(text)
c.warn = lambda text: said.append(text)


def editor(always=False):
    """One start of the editor, with the step for people. What it raises, or ''."""
    state.update(deleted=set(), used=False, always=always, imports=[])
    parts._before, parts._now = {}, dict(counts={}, failed={}, seen=[])
    said.clear()
    try:
        c.build()
        return ''
    except RuntimeError as error:
        return str(error)


def broken():
    need = dict(default=1, bonnie=8, kelly=8, town=1)
    return [who for who, count in need.items() if sum(store[p] == 'SkeletalMesh' for p in store if p.startswith(c.ROOT + '/' + who + '/')) < count
            or not any(store[p] == 'Texture2D' and '/hat_' not in p for p in store if p.startswith(c.ROOT + '/' + who + '/'))]


wrong = 0
def check(text, ok):
    global wrong
    wrong += not ok
    print(('yes ' if ok else 'NO  ') + text + ('' if ok else ' | not whole: %s | imports: %s | said: %s' % (broken(), state['imports'], said[-3:])))


def files(stamp=''):
    glb(art + '/cast/default.glb', 1, 5, stamp)
    for who in ('bonnie', 'kelly'):
        glb(art + '/cast/%s/body.glb' % who, 8, 5, stamp)
        glb(art + '/cast/%s/hat_x.glb' % who, 1, 1, stamp)
    glb(art + '/characters/town/body.glb', 8, 5, stamp)
    for level in (1, 2):
        glb(art + '/characters_lod/town/lod%d.glb' % level, 1, 0, stamp)


files()
check('a first import: everybody is whole', editor() == '' and not broken())
check('nothing new: nobody is imported', editor() == '' and not state['imports'])
files('new')
check('new files for everybody: the first one replaced is whole as well, also the stand-in', editor() == '' and not broken())
for who in ('bonnie', 'town', 'default'):  # as last night's import left them, and noted as done
    for path in [p for p in store if p.startswith(c.ROOT + '/' + who + '/') and store[p] != 'Skeleton' and not p.endswith('/body') and '/hat_' not in p]:
        del store[path]
check('three are broken already', broken() == ['default', 'bonnie', 'town'])
check('the next import mends them, and nobody else is made again', editor() == '' and not broken() and not any(i.startswith('kelly') for i in state['imports']))
check('the hat is there again', c.ROOT + '/bonnie/hat_x' in store)
glb(art + '/cast/kelly/body.glb', 8, 5, 'newer')
check('one new file in one more editor', editor() == '' and not broken())
glb(art + '/cast/default.glb', 1, 0, 'without pictures')
c.whole_physics = lambda: True
check('a stand-in without pictures is made once and is no fault', editor() == '' and state['imports'] == ['default/default.glb'] * len(state['imports']) and len(state['imports']) == 1 and editor() == '' and not state['imports'])
glb(art + '/cast/bonnie/body.glb', 8, 5, 'never whole')
text = editor(always=True)
check('who cannot be made is tried four times, named, and is not done', 'bonnie' in text and state['imports'].count('bonnie/body.glb') == 4 and any('not whole: bonnie.' in line for line in said))
check('and the next editor makes them', editor() == '' and 'bonnie' not in broken())
print('%d wrong' % wrong)
sys.exit(bool(wrong))
