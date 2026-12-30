"""Builds every generated asset. Safe to run again: only what changed is made anew.
In the editor: Tools, Execute Python Script. Without the editor: Scripts/build.sh assets.
In the Python console, one step:  import build_all; build_all.run(['materials', 'import_art'])
Result: Saved/BCImport/result.txt"""
import importlib
import os
import sys
import time
import traceback

import unreal

HERE = os.path.dirname(os.path.abspath(__file__))
if HERE not in sys.path:
    sys.path.insert(0, HERE)

# Materials first, because imported models need them. The map comes after everything that is placed on it.
ORDER = ['sandbox', 'materials', 'import_art', 'stage', 'environment', 'slice', 'characters', 'vehicles', 'combat', 'interaction', 'economy', 'law', 'ai', 'life', 'minigames', 'online', 'audio', 'ui', 'brands', 'world', 'missions']


def steps():
    """The known order, then any other module in bc/ that has a build(). Modules that only help others have none."""
    folder = os.path.join(HERE, 'bc')
    there = sorted(f[:-3] for f in os.listdir(folder) if f.endswith('.py') and not f.startswith('_'))
    extra = []
    for name in there:
        if name not in ORDER:
            with open(os.path.join(folder, name + '.py'), encoding='utf-8') as f:
                if any(line.startswith('def build(') for line in f) and not name.startswith('world_'):
                    extra.append(name)
    return [n for n in ORDER if n in there] + extra


def run(names=None):
    names = list(names) if names else steps()
    done, failed = [], []
    with unreal.ScopedSlowTask(len(names), 'Building the game') as task:
        task.make_dialog(False)
        for name in names:
            task.enter_progress_frame(1, name)
            start = time.time()
            try:
                module = importlib.reload(importlib.import_module('bc.' + name))
                module.build()
                done.append(f'{name} {time.time() - start:.0f} s')
                unreal.log(f'build_all: finished {done[-1]}')
            except Exception:
                failed.append(name)
                unreal.log_error('build_all: ' + name + '\n' + traceback.format_exc())
    folder = os.path.join(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()), 'BCImport')
    os.makedirs(folder, exist_ok=True)
    with open(os.path.join(folder, 'result.txt'), 'w', encoding='utf-8') as f:
        f.write('done: ' + ', '.join(done) + '\nfailed: ' + (', '.join(failed) or 'none') + '\n')
    unreal.log('build_all: done' + (', failed: ' + ', '.join(failed) if failed else ''))
    return failed


if __name__ == '__main__':
    run()
