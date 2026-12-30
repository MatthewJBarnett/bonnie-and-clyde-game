"""Builds several assets in one Blender session: tools/blender.sh assets-src/weapons/batch.py handguns:revolver longguns:bar
Environment: SIZE=1024 for drafts, NOVIEW=1 to skip pictures, VIEWS=n to limit them. No names: everything."""
import sys, os, traceback, importlib, time
sys.path.insert(0, os.path.dirname(__file__)); args = sys.argv[1:]; sys.argv = [sys.argv[0], '-']
FILES = ['handguns', 'longguns', 'thrown', 'loot', 'machines']
if not args: args = [f'{f}:{n}' for f in FILES for n in importlib.import_module(f).ALL]
for a in args:
    f, n = a.split(':'); t = time.time(); print('==', a, flush=True)
    try: importlib.import_module(f).ALL[n]()
    except Exception: print('FAILED', a); traceback.print_exc()
    print('SECONDS', a, round(time.time() - t), flush=True)
