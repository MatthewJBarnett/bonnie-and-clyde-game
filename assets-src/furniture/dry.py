"""Emits geometry only (no bake, no render) to catch mistakes: python dry.py [name ...]"""
import sys, os, traceback, fnmatch, glob, importlib, time
H = os.path.dirname(os.path.abspath(__file__)); sys.path[:0] = [H, os.path.join(H, '..', 'lib')]
import fx, kit
from fx import np
for f in sorted(glob.glob(H + '/set_*.py')): importlib.import_module(os.path.basename(f)[:-3])
kit.reset()
for n, (fn, *_) in fx.ASSETS.items():
    if sys.argv[1:] and not any(fnmatch.fnmatch(n, p) for p in sys.argv[1:]): continue
    t = time.time()
    try: fx.begin(n); fn(); P = fx.S.parts; V = np.concatenate([p['V'] for p in P]); bad = [p['mat'] for p in P if not (p['mat'] in fx.MATS or p['mat'] in fx.FLAT)]; print(n, sum(len(p['T']) for p in P), np.round(V.min(0), 2), np.round(V.max(0), 2), 'NAN' if np.isnan(V).any() else '', set(bad) or '', f'{time.time() - t:.1f}s')
    except Exception: print('FAILED', n, ' '.join(traceback.format_exc().splitlines()[-5:]))
