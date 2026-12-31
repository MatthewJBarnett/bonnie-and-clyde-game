"""Does an import go on in the next editor where the last one stopped? Without Unreal: Scripts/editor_until.sh is the real one, and so are build_all.py, bc/parts.py, bc/keep.py and the loop of
bc/import_art.py; the editor is this file with a hollow "unreal". python3 tools/import-parts-check.py"""
import json
import os
import shutil
import subprocess
import sys
import tempfile
import time
import types
from unittest.mock import MagicMock

HERE = os.path.dirname(os.path.abspath(__file__))
GAME = os.path.join(HERE, '..', 'unreal', 'BonnieClyde')
MODELS = 700
BROKEN = {'m003', 'm350', 'm351'}


def editor(root):
    """One start of the editor: what py build_steps.py does."""
    work = os.path.join(root, 'Saved', 'BCImport')
    log = open(os.path.join(root, 'made.txt'), 'a', encoding='utf-8')
    log.write('start\n')

    class Task:
        def __init__(self, *a): pass
        def __enter__(self): return self
        def __exit__(self, *a): return False
        def make_dialog(self, *a): pass
        def enter_progress_frame(self, *a): pass
    u = MagicMock(name='unreal')
    u.ScopedSlowTask = Task
    u.Paths.project_dir.return_value = root + '/'
    u.Paths.project_saved_dir.return_value = root + '/Saved/'
    u.Paths.project_content_dir.return_value = root + '/Content/'
    u.Paths.convert_relative_path_to_full.side_effect = lambda p: p
    u.BCEditorLibrary = None
    u.EditorAssetLibrary.save_loaded_asset.return_value = True
    u.EditorAssetLibrary.does_asset_exist.return_value = True
    u.log = u.log_warning = lambda t: None
    u.log_error = lambda t: log.write('error ' + t.replace('\n', ' ')[:200] + '\n')
    sys.modules['unreal'] = u
    sys.path.insert(0, os.path.join(GAME, 'Content', 'Python'))
    import build_all
    import build_inputs
    from bc import import_art as art, keep, parts
    if os.environ.get('HEAVY'):
        parts.memory_gb = lambda: 30.0
    made = [0]
    area = types.SimpleNamespace(name='props', dir=os.path.join(root, 'art'), assets='/x', catalog=[dict(name='m%03d' % i) for i in range(MODELS)], tables={})

    def one(a, row, file):
        log.write('model ' + row['name'] + '\n')
        log.flush()
        made[0] += 1
        if row['name'] in BROKEN:
            raise RuntimeError('broken')
        if os.environ.get('CRASH') and not os.path.exists(root + '/crashed') and made[0] == 100:
            open(root + '/crashed', 'w').close()
            os._exit(1)
    os.makedirs(area.dir, exist_ok=True)
    art.mat.SOURCE = area.dir
    art.areas, art.import_model, art.build_surfaces, art.whole_table = lambda s: [area], one, lambda *a: [], lambda *a: []
    art.signature = lambda a, row, *r: 'v1'
    art.pictures = lambda a: 'p1'
    art.refresh_materials = lambda a, row, f: log.write('look ' + row['name'] + '\n')
    for i in range(MODELS):
        open(os.path.join(area.dir, 'm%03d.glb' % i), 'a').close()
    # Two steps, one before the long one and one after it.
    for name in ('early', 'late'):
        m = types.ModuleType('bc.' + name)
        m.build = lambda name=name: log.write('step ' + name + '\n')
        sys.modules['bc.' + name] = m
    build_all.importlib = types.SimpleNamespace(reload=lambda m: m, import_module=lambda n: sys.modules[n])
    build_all.Known = lambda: types.SimpleNamespace(same=lambda n: False, again=lambda n: False, done=lambda *a: None)
    build_all.build_inputs = build_inputs
    try:
        build_all.run(['early', 'import_art', 'late'])
    except BaseException as stop:  # noqa: BLE001
        if type(stop).__name__ != 'Again':
            raise
    log.close()
    if os.environ.get('HANGS') and not os.path.exists(work + '/result.txt'):
        time.sleep(3600)


def case(what, starts, **env):
    root = tempfile.mkdtemp(prefix='parts')
    try:
        work = os.path.join(root, 'Saved', 'BCImport')
        os.makedirs(work)
        # A list of an import that somebody has broken off must not count.
        with open(work + '/again.json', 'w', encoding='utf-8') as f:
            json.dump(dict(done=['early', 'import_art', 'late']), f)
        e = dict(os.environ, BC_ROOT=root, **env)
        for _ in range(3):
            shown = subprocess.run(['bash', os.path.join(GAME, 'Scripts', 'editor_until.sh'), work + '/result.txt', sys.executable, os.path.abspath(__file__), 'editor', root], env=e, capture_output=True, text=True, timeout=400).stdout
            if os.path.exists(work + '/result.txt'):
                break
        lines = open(root + '/made.txt', encoding='utf-8').read().split('\n')
        result = open(work + '/result.txt', encoding='utf-8').read()
        models = [q[6:] for q in lines if q.startswith('model ')]
        twice = len(models) - len(set(models))
        far = open(work + '/progress.txt', encoding='utf-8').read()
        most = 100 if env.get('CRASH') else 0
        checks = {
            'every model': set(models) == {'m%03d' % i for i in range(MODELS)},
            'none twice': twice <= most,
            'steps once': env.get('CRASH') is not None or lines.count('step early') == 1 and lines.count('step late') == 1,
            '%d editors, wanted %s' % (lines.count('start'), starts): lines.count('start') in starts,
            'broken ones named': all(q in result for q in BROKEN) or 'import_art' in result.split('failed:')[1],
            'nothing left behind': not os.path.exists(work + '/again.json'),
            'says the end': 'Everything is made' in far,
        }
        bad = [k for k, ok in checks.items() if not ok]
        print(('NO  ' if bad else 'yes ') + what + (': ' + '; '.join(bad) if bad else '') + ' (%d editors, %d models twice)' % (lines.count('start'), twice), flush=True)
        if bad:
            print(result, shown[-600:], [q for q in lines if q.startswith('error')][:4])
        return not bad
    finally:
        shutil.rmtree(root, ignore_errors=True)


if __name__ == '__main__':
    if sys.argv[1:2] == ['editor']:
        editor(sys.argv[2])
        sys.exit()
    os.environ.pop('BC_RESTART', None)
    ok = [case('after 280 models', {3}), case('too much memory', {24, 35, 36}, HEAVY='1', BC_EDITOR_GB='24'), case('an editor that falls over', {3, 4}, CRASH='1'),
          case('an editor that does not close', {3}, HANGS='1', CLOSING='5'), case('one editor is enough', {1}, BC_EDITOR_MODELS='5000')]
    sys.exit(0 if all(ok) else 1)
