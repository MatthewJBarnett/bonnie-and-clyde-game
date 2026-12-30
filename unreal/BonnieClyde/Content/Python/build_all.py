"""Builds every generated asset. Safe to run again. In the editor: Tools, Execute Python Script."""
import importlib
import os
import sys
import traceback
import unreal

sys.path.insert(0, os.path.dirname(__file__))
ORDER = ['sandbox', 'import_art', 'materials', 'environment', 'characters', 'vehicles', 'combat', 'interaction', 'ai', 'audio', 'ui', 'world', 'missions']

failed = []
for name in ORDER:
    if not os.path.exists(os.path.join(os.path.dirname(__file__), 'bc', name + '.py')):
        unreal.log_warning('build_all: no step called ' + name)
        continue
    try:
        module = importlib.reload(importlib.import_module('bc.' + name))
        module.build()
        unreal.log('build_all: finished ' + name)
    except Exception:
        failed.append(name)
        unreal.log_error('build_all: ' + name + '\n' + traceback.format_exc())
unreal.log('build_all: done' + (', failed: ' + ', '.join(failed) if failed else ''))
