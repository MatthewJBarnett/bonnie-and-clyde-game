"""tools/blender.sh assets-src/furniture/build.py [--nopreview] [--noexport] [name ...]   Builds every asset, or those named (* allowed). Needs surf.py and art.py to have run once."""
import sys, os, glob, importlib, traceback, fnmatch, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fx
for f in sorted(glob.glob(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'set_*.py'))): importlib.import_module(os.path.basename(f)[:-3])
a = [x for x in sys.argv[1:] if not x.startswith('--')]
for n in [n for n in fx.ASSETS if not a or any(fnmatch.fnmatch(n, p) for p in a)]:
    t = time.time()
    try: fx.build(n, '--nopreview' not in sys.argv, '--noexport' not in sys.argv); print(f'  {time.time() - t:.1f}s', flush=True)
    except Exception: print('FAILED', n); traceback.print_exc()
