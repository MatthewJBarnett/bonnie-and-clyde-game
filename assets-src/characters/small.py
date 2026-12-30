"""The few helpers that the skeleton, the clips and the file writer share. Needs numpy only, so plain Blender can load it."""
import os, sys, math
H_ = os.path.dirname(os.path.abspath(__file__)); sys.path[:0] = [q for q in (H_, os.path.join(H_, '..', 'cast'), os.path.join(H_, '..', 'lib')) if q not in sys.path]
import numpy as np
import base
ROOT = os.path.abspath(os.path.join(H_, '..', '..')); TMP = os.path.join(ROOT, '.tmp', 'people'); os.makedirs(TMP, exist_ok=True)
A = lambda *a: np.array(a if len(a) > 1 else a[0], 'f8')
def nrm(v): return v / np.maximum(np.linalg.norm(v, axis=-1, keepdims=True), 1e-9)
_c = {}
def once(f):
    """remembers the answer for the same arguments"""
    def g(*a, **kw):
        k = (f.__name__, *a, *sorted(kw.items()))
        if k not in _c: _c[k] = _kept(f, k, a, kw) if f.__module__ in ('garments', 'shoes', 'hats') and f.__name__[0] != '_' else f(*a, **kw)
        return _c[k]
    return g
def _kept(f, k, a, kw):
    """a garment that was cut and hung before is read from .tmp/people/cut, as long as no source of clothes has changed"""
    import hashlib, pickle
    src = b''.join(open(os.path.join(H_, n), 'rb').read() for n in ('cloth.py', 'garments.py', 'shoes.py', 'hats.py', 'geom.c', 'rig.py')); p = os.path.join(TMP, 'cut', f.__name__ + '_' + hashlib.md5(repr(k).encode() + src).hexdigest()[:16] + '.pkl')
    if os.path.exists(p):
        try: return sys.modules['cloth'].Bag(pickle.load(open(p, 'rb')))
        except Exception: pass
    r = f(*a, **kw)
    if isinstance(r, dict) and 'uvn' in r:
        os.makedirs(os.path.dirname(p), exist_ok=True); t = f'{p}.{os.getpid()}'; pickle.dump({n: v for n, v in r.items() if n not in ('tree', 'T', 'N')}, open(t, 'wb')); os.replace(t, p)
    return r
def vnormals(P, F):
    F = np.asarray(F); n = np.cross(P[F[:, 2]] - P[F[:, 0]], P[F[:, 3]] - P[F[:, 1]]); N = np.zeros_like(P)
    for i in range(4): np.add.at(N, F[:, i], n)
    return nrm(N)
