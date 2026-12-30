"""tools/blender.sh assets-src/furniture/build.py [--quick] [name ...]   Builds every asset, or those named (prefix* allowed)."""
import sys, os, glob, importlib, traceback, fnmatch, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fk
for f in sorted(glob.glob(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'set_*.py'))): importlib.import_module(os.path.basename(f)[:-3])
a = [x for x in sys.argv[1:] if not x.startswith('--')]; names = [n for n in fk.ASSETS if not a or any(fnmatch.fnmatch(n, p) for p in a)]
for n in names:
    t = time.time()
    try: fk.build(n, views=fk.ASSETS[n][3].get('views', ((-.7, -1.6, .55),)), do_preview='--nopreview' not in sys.argv); print(f'  {time.time() - t:.1f}s', flush=True)
    except Exception: print('FAILED', n); traceback.print_exc()
