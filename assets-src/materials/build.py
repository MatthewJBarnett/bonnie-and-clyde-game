"""python assets-src/materials/build.py <res> <name>... | all | list   (run with /opt/blender/bin/python). Then `index` writes materials.json and catalog.json."""
import sys, os, json, importlib, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import mtl
MODS = [m for m in ('masonry', 'ground', 'wood', 'metal', 'interior', 'fabric', 'decals') if os.path.exists(os.path.join(os.path.dirname(os.path.abspath(__file__)), m + '.py'))]
R = {}
for m in MODS:
    M = importlib.import_module(m)
    for k, f in vars(M).items():
        if callable(f) and getattr(f, '__module__', '') == m and k[0] != '_': R[k] = f
if __name__ == '__main__':
    a = sys.argv[1:]
    if a[0] == 'list': print(' '.join(R)); sys.exit()
    mtl.N = int(a[0])
    for n in (R if a[1:] == ['all'] else a[1:]):
        t = time.time()
        try: R[n](); print(f'  {time.time() - t:.0f}s', flush=True)
        except Exception as e: import traceback; print('FAILED', n, e); traceback.print_exc()
