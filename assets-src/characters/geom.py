"""Python side of geom.c."""
import ctypes as ct, os, subprocess, numpy as np
D_ = os.path.dirname(os.path.abspath(__file__)); fp = ct.POINTER(ct.c_float); ip = ct.POINTER(ct.c_int)
def _lib():
    t = os.path.join(D_, '..', '..', '.tmp', 'people'); os.makedirs(t, exist_ok=True); so = os.path.join(t, 'geom.so'); c = os.path.join(D_, 'geom.c')
    if not os.path.exists(so) or os.path.getmtime(so) < os.path.getmtime(c): t = f'{so}.{os.getpid()}'; subprocess.check_call(['cc', '-O3', '-ffast-math', '-shared', '-fPIC', c, '-o', t, '-lm']); os.replace(t, so)
    l = ct.CDLL(so); l.tree_new.restype = ct.c_void_p; return l
_L = _lib(); f4 = lambda a: np.ascontiguousarray(a, 'f4'); i4 = lambda a: np.ascontiguousarray(a, 'i4'); F = lambda a: a.ctypes.data_as(fp); I = lambda a: a.ctypes.data_as(ip)
def tris(Q): Q = np.asarray(Q); return Q if Q.shape[1] == 3 else np.concatenate([Q[:, [0, 1, 2]], Q[:, [0, 2, 3]]])
class Tree:
    def __init__(s, P, Q): s.P = f4(P).copy(); s.T = i4(tris(Q)).copy(); s.h = ct.c_void_p(_L.tree_new(len(s.T), F(s.P), I(s.T)))
    def __del__(s): _L.tree_free(s.h)
    def ray(s, O, D, far=10.):
        """distance (far when nothing is hit), triangle (-1), barycentric (u, v)"""
        O = f4(O); D = f4(np.broadcast_to(D, O.shape)).copy(); n = len(O); t = np.zeros(n, 'f4'); f = np.zeros(n, 'i4'); uv = np.zeros((n, 2), 'f4'); _L.rays(s.h, ct.c_long(n), F(O), F(D), ct.c_float(far), F(t), I(f), F(uv)); return t, f, uv
    def near(s, P, far=10.):
        """triangle, barycentric weights, nearest point, distance"""
        P = f4(P); n = len(P); f = np.zeros(n, 'i4'); w = np.zeros((n, 3), 'f4'); c = np.zeros((n, 3), 'f4'); d = np.zeros(n, 'f4'); _L.nearests(s.h, ct.c_long(n), F(P), ct.c_float(far), I(f), F(w), F(c), F(d)); return f, w, c, d
    def openness(s, P, N, rays=40, far=.05, off=.0004):
        r = np.random.default_rng(1).normal(size=(rays, 3)); r = f4(r / np.linalg.norm(r, axis=1, keepdims=True)); P, N = f4(P), f4(N); o = np.zeros(len(P), 'f4'); _L.openness(s.h, ct.c_long(len(P)), F(P), F(N), rays, F(r), ct.c_float(far), ct.c_float(off), F(o)); return o
def cloth(X, inv, E, L, K, body, BN, gap, steps=120, iters=14, g=9.8, damp=.985, fric=.35):
    X = f4(X).copy(); n = len(X); inv, L, K, BN = f4(inv), f4(L), f4(K), f4(BN); E = i4(E); gap = f4(np.broadcast_to(gap, (n,))).copy()
    _L.cloth(n, F(X), F(inv), len(E), I(E), F(L), F(K), body.h, F(BN), F(gap), steps, iters, ct.c_float(g), ct.c_float(damp), ct.c_float(fric)); return X.astype('f8')
