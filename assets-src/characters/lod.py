"""Lighter versions of finished parts (simplify.c)."""
import ctypes as ct, subprocess; from small import *
@once
def _lib():
    so, c = os.path.join(TMP, 'simplify.so'), os.path.join(H_, 'simplify.c')
    if not os.path.exists(so) or os.path.getmtime(so) < os.path.getmtime(c): t = f'{so}.{os.getpid()}'; subprocess.check_call(['cc', '-O3', '-shared', '-fPIC', c, '-o', t, '-lm']); os.replace(t, so)
    return ct.CDLL(so)
def split(P, N, F, uv, W, mo):
    """one point for every pair of place and picture place; triangles"""
    F = np.asarray(F); k = F.shape[1]; ix = F.ravel(); u = np.zeros((len(ix), 2)) if uv is None else np.asarray(uv).reshape(-1, 2) if np.ndim(uv) == 3 else np.asarray(uv)[ix]; key = np.concatenate([ix[:, None].astype('f8'), np.round(u, 5)], 1); _, first, inv = np.unique(key, axis=0, return_index=True, return_inverse=True); v = ix[first]; q = inv.reshape(-1, k); T = q if k == 3 else np.concatenate([q[:, [0, 1, 2]], q[:, [0, 2, 3]]]); T = T[(T[:, 0] != T[:, 1]) & (T[:, 1] != T[:, 2]) & (T[:, 0] != T[:, 2])]; twin = np.bincount(v, minlength=len(P))[v] > 1; return P[v], N[v], T, u[first], W[v], {n: m[v] for n, m in mo.items()}, twin
def lighter(m, share, keep=None, rim=None):
    """m from split(); share of the triangles to keep; keep = importance of each point (1 = usual); rim = places that may not move, where two pieces meet"""
    P, N, T, u, W, mo, twin = m; want = int(len(T) * share)
    if share >= .995 or len(T) < 150 * min(1, share * 2): return m
    if rim is not None: d = np.full(len(P), 9.); [np.minimum(d, np.abs(P - q).max(1), out=d) for q in rim]; twin = twin | (d < 2e-5)
    p = np.ascontiguousarray(P - P.mean(0), 'f4') * 10; q = np.ascontiguousarray(u, 'f4'); l = np.ascontiguousarray(twin, 'u1'); i = np.ascontiguousarray(np.ones(len(P)) if keep is None else keep, 'f4'); t = np.ascontiguousarray(T, 'i4').copy(); g = lambda a, c: a.ctypes.data_as(ct.POINTER(c)); nn = np.ascontiguousarray(N, 'f4'); n = _lib().simplify(len(P), g(p, ct.c_float), g(q, ct.c_float), g(nn, ct.c_float), g(l, ct.c_ubyte), g(i, ct.c_float), len(t), g(t, ct.c_int), want); t = t[:n]; ids, inv = np.unique(t, return_inverse=True); return P[ids], N[ids], inv.reshape(-1, 3), u[ids], W[ids], {k: v[ids] for k, v in mo.items()}, twin[ids]
def thin(m, share, wider=1.):
    """strips of hair: whole strips go, the others get wider"""
    P, N, T, u, W, mo, tw = m
    if share >= .995: return m
    par = np.arange(len(P))
    for _ in range(64):
        a = par[T].min(1); new = par.copy()
        for k in range(3): np.minimum.at(new, T[:, k], a)
        new = new[new]
        if (new == par).all(): break
        par = new
    r = np.unique(par); keep = np.random.default_rng(len(r)).random(len(r)) < share; ok = np.zeros(len(P), bool); ok[r[keep]] = True; vi = ok[par]; t = T[vi[T[:, 0]]]; P = P.copy()
    if wider > 1: # away from the partner across the strip: points come in pairs
        c = (u[:, 0] * 8) % 1; e = {}; 
        i = np.arange(0, len(P) - 1); pr = (np.abs(u[:-1, 1] - u[1:, 1]) < 1e-4) & (par[:-1] == par[1:]); a = i[pr]; b = a + 1; m_ = (P[a] + P[b]) / 2; Pa, Pb = m_ + (P[a] - m_) * wider, m_ + (P[b] - m_) * wider; P[a], P[b] = Pa, Pb
    ids, inv = np.unique(t, return_inverse=True); return P[ids], N[ids], inv.reshape(-1, 3), u[ids], W[ids], {k: v[ids] for k, v in mo.items()}, tw[ids]
