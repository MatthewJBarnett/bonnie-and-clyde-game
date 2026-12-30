"""tools/blender.sh assets-src/furniture/build.py [--nopreview] [--noexport] [name ...]   Builds every asset, or those named (* allowed). Needs surf.py and art.py to have run once."""
import sys, os, glob, importlib, traceback, fnmatch, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import fx
for f in sorted(glob.glob(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'set_*.py'))): importlib.import_module(os.path.basename(f)[:-3])
a = [x for x in sys.argv[1:] if not x.startswith('--')]
if '--line' in sys.argv:  # --line title name ... + title name ...   several assets in one picture, several pictures in one go
    g = [[]]
    for q in a: g.append([]) if q == '+' else g[-1].append(q)
    for q in g:
        c = next((int(x[1:]) for x in q if x[0] == '%'), None); q = [x for x in q if x[0] != '%']
        try: fx.lineup([n for x in q[1:] for n in fx.ASSETS if fnmatch.fnmatch(n, x)], q[0], '--noexport' not in sys.argv, cols=c)
        except Exception: print('FAILED line', q[0]); traceback.print_exc()
    sys.exit()
for n in [n for n in fx.ASSETS if not a or any(fnmatch.fnmatch(n, p) for p in a)]:
    t = time.time()
    try: fx.build(n, '--nopreview' not in sys.argv, '--noexport' not in sys.argv); print(f'  {time.time() - t:.1f}s', flush=True)
    except Exception: print('FAILED', n); traceback.print_exc()
