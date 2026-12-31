"""Is a picture imported again when only what is in it has changed: same name, same size, no model and no table new? Also in the short import of Grapevine (BC_PART=town)?
Without Unreal: bc/import_art.py, bc/materials.py, bc/keep.py and the material of a house are the real ones; the editor is this file with a hollow "unreal". python3 tools/changed-pictures-check.py"""
import json
import os
import shutil
import struct
import subprocess
import sys
import tempfile
import types
from unittest.mock import MagicMock

HERE = os.path.dirname(os.path.abspath(__file__))
PYTHON = os.path.join(HERE, '..', 'unreal', 'BonnieClyde', 'Content', 'Python')
# Where a picture can lie, and what leads to it.
PICTURES = {
    'buildings/textures/T_ceiling_BC.png': 'a slot of the table of the houses',
    'props/textures/T_wood_BC.png': 'a slot of the table of the things',
    'props/crate_label.png': 'a picture beside a model',
    'vehicles/ford_mask.png': 'the mask of a car',
    'materials/plaster/plaster_bc.png': 'a surface that only models use',
    'brands/signs/T_boards_01_BC.jpg': 'a page with the names of shops',
}
LATER = 'furniture/textures/T_velvet_BC.png'


def editor(root, first):
    """One round of the import. Writes which pictures were imported."""
    state = os.path.join(root, 'assets.json')
    assets = set(json.load(open(state))) if os.path.exists(state) else set()
    imported = []

    class Asset:
        def __init__(self, path): self.path = path
        def get_path_name(self): return self.path
        def blueprint_get_size_x(self): return 1024

    class Task:
        def __init__(self, *a): pass
        def __enter__(self): return self
        def __exit__(self, *a): return False
        def enter_progress_frame(self, *a): pass
    u = MagicMock(name='unreal')
    u.ScopedSlowTask, u.BCEditorLibrary = Task, None
    u.Paths.project_dir.return_value, u.Paths.project_saved_dir.return_value, u.Paths.project_content_dir.return_value = root + '/', root + '/Saved/', root + '/Content/'
    u.Paths.convert_relative_path_to_full.side_effect = lambda p: p
    u.EditorAssetLibrary.does_asset_exist.side_effect = lambda p: p in assets
    u.EditorAssetLibrary.does_directory_exist.side_effect = lambda p: False
    u.EditorAssetLibrary.save_loaded_asset.return_value = True
    u.log = lambda t: None
    u.log_warning = u.log_error = lambda t: print(t, file=sys.stderr)
    sys.modules['unreal'] = u
    sys.path.insert(0, PYTHON)
    from bc import import_art as art
    mat = art.mat
    mat.SOURCE = os.path.join(root, 'SourceArt')

    def make(path):
        assets.add(path)
        return Asset(path)

    def picture(file, folder, name, use, **_):
        imported.append(os.path.relpath(file, mat.SOURCE).replace(os.sep, '/'))
        return make(folder + '/' + name)

    def model(area, row, file):
        glb = art.Glb(file)
        for g in glb.list('materials'):
            art.material(area, glb, g, row)
        make(f"{area.assets}/DA_{art.safe(row['name'])}")
    mat.load = lambda path: Asset(path) if path in assets else None
    mat.import_texture, mat.instance, mat.core = picture, lambda path, *a, **k: make(path), lambda name: Asset('/core/' + name)
    art.only_known, art.build_landscape, art.import_model, art.let_stream = lambda master, *a: a, lambda: None, model, lambda t: None
    art.slot_values = lambda *a: None
    art.build(first={'crate', 'ceiling'} if first else None)
    # The step slice: a house asks for the page with its name.
    from bc import brands, world_buildings
    brands._data = dict(pages={}, art={}, fleet={})
    world_buildings.Assets.tiled(types.SimpleNamespace(made={}, slots={}, lost={}, instance_box=lambda *a: False), 'atlas:boards_01')
    mat.save_stamps()
    json.dump(sorted(assets), open(state, 'w'))
    json.dump(sorted(imported), open(os.path.join(root, 'imported.json'), 'w'))


def glb(path, name, picture=None):
    data = dict(asset=dict(version='2.0'), materials=[dict(name=name)], meshes=[dict(primitives=[dict(attributes={}, material=0)])])
    if picture:
        data.update(images=[dict(uri=picture)], textures=[dict(source=0)])
        data['materials'][0]['pbrMetallicRoughness'] = dict(baseColorTexture=dict(index=0))
    text = json.dumps(data).encode()
    text += b' ' * (-len(text) % 4)
    write(path, b'glTF' + struct.pack('<II', 2, 20 + len(text)) + struct.pack('<I', len(text)) + b'JSON' + text)


def write(path, data):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, 'wb') as f:
        f.write(data if isinstance(data, bytes) else json.dumps(data).encode())


def main():
    root = tempfile.mkdtemp(prefix='pictures')
    art = os.path.join(root, 'SourceArt')
    bad = 0

    def paint(names, what):
        for name in names:
            write(os.path.join(art, name), b'%-40s' % (name[-20:] + what).encode())

    def round_(what, wanted, first):
        nonlocal bad
        r = subprocess.run([sys.executable, os.path.abspath(__file__), 'editor', root, 'first' if first else 'all'], capture_output=True, text=True, timeout=120)
        have = set(json.load(open(os.path.join(root, 'imported.json')))) if r.returncode == 0 else None
        ok = have == set(wanted)
        bad += not ok
        print(('yes ' if ok else 'NO  ') + what)
        if have is None:
            print(r.stderr[-1500:])
        elif not ok:
            for name in sorted(set(wanted) - have):
                print('    NOT imported again: %s (%s)' % (name, PICTURES.get(name, 'not needed in Grapevine')))
            for name in sorted(have - set(wanted)):
                print('    imported for nothing: ' + name)
    try:
        slot = lambda file: dict(slots=dict(own=dict(base_color='textures/' + file)))
        write(art + '/buildings/materials.json', dict(slots=dict(ceiling=dict(base_color='textures/T_ceiling_BC.png'))))
        write(art + '/props/materials.json', slot('T_wood_BC.png'))
        write(art + '/furniture/materials.json', slot('T_velvet_BC.png'))
        write(art + '/materials/plaster/plaster.json', dict(name='plaster', maps=dict(basecolor='plaster/plaster_bc.png')))
        write(art + '/buildings/catalog.json', [dict(name='ceiling')])
        write(art + '/props/catalog.json', [dict(name=n) for n in ('crate', 'chest', 'wall')])
        write(art + '/furniture/catalog.json', [dict(name='sofa')])
        write(art + '/vehicles/catalog.json', [dict(name='ford', paint_mask='SourceArt/vehicles/ford_mask.png')])
        glb(art + '/buildings/ceiling.glb', 'ceiling')
        glb(art + '/props/crate.glb', 'label', 'crate_label.png')
        glb(art + '/props/chest.glb', 'own')
        glb(art + '/props/wall.glb', 'plaster')
        glb(art + '/furniture/sofa.glb', 'own')
        glb(art + '/vehicles/ford.glb', 'paint')
        every = [*PICTURES, LATER]
        paint(every, ' one')
        round_('the first import takes every picture', every, False)
        round_('nothing new: nothing is imported', [], False)
        paint(every, ' two')
        round_('painted again: the short import takes what Grapevine needs', PICTURES, True)
        round_('the short import once more: nothing', [], True)
        round_('the whole import takes the rest', [LATER], False)
        paint(every, ' tri')
        round_('painted again: the whole import takes all', every, False)
        round_('then the short import has nothing to do', [], True)
    finally:
        shutil.rmtree(root, ignore_errors=True)
    print('%d wrong' % bad)
    return 1 if bad else 0


if __name__ == '__main__':
    if sys.argv[1:2] == ['editor']:
        editor(sys.argv[2], sys.argv[3] == 'first')
        sys.exit()
    sys.exit(main())
