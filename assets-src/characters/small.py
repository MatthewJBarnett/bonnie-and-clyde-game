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
        if k not in _c: _c[k] = f(*a, **kw)
        return _c[k]
    return g
def vnormals(P, F):
    F = np.asarray(F); n = np.cross(P[F[:, 2]] - P[F[:, 0]], P[F[:, 3]] - P[F[:, 1]]); N = np.zeros_like(P)
    for i in range(4): np.add.at(N, F[:, i], n)
    return nrm(N)
