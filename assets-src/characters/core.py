"""Numeric core for people: quad topology, Catmull-Clark as a matrix, signed-distance shapes and the wrap solver.
Author frame everywhere: centimetres, x = the person's left, y = FORWARD, z = up (left-handed, faces are wound for the Blender side). bl() converts to Blender (metres, front -Y)."""
import numpy as np, scipy.sparse as sp
from scipy.interpolate import CubicSpline, PchipInterpolator
A = lambda *a: np.array(a if len(a) > 1 else a[0], 'f8')
def ss(a, b, x): t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)
def mix(a, b, t): return a + (b - a) * t
def ga(x, w): return np.exp(-(x / w) ** 2)
def nrm(v): return v / np.maximum(np.linalg.norm(v, axis=-1, keepdims=True), 1e-9)
def bl(P): return np.asarray(P) * A(.01, -.01, .01)
# ---------------------------------------------------------------- distance shapes (n,3)->(n)
def ell(p, c, r):
    q = (p - A(c)) / A(r); k0 = np.linalg.norm(q, axis=1); k1 = np.linalg.norm(q / A(r), axis=1); return k0 * (k0 - 1) / np.maximum(k1, 1e-9)
def cap(p, a, b, ra, rb=None):
    a, b = A(a), A(b); rb = ra if rb is None else rb; d = b - a; t = np.clip((p - a) @ d / (d @ d), 0, 1); return np.linalg.norm(p - a - t[:, None] * d, axis=1) - (ra + (rb - ra) * t)
def chain(p, pts, k=.3):
    """capsule chain [(x,y,z,r),..]"""
    d = None
    for a, b in zip(pts[:-1], pts[1:]):
        e = cap(p, a[:3], b[:3], a[3], b[3]); d = e if d is None else smin(d, e, k)
    return d
def ecap(p, a, b, ra, rb, up):
    """capsule with elliptic section: ra,rb = (width along side axis, width along up axis)"""
    a, b, up = A(a), A(b), A(up); d = b - a; L = np.linalg.norm(d); d = d / L; s = nrm(np.cross(d, up)); u = np.cross(s, d); q = p - a; t = q @ d; tc = np.clip(t, 0, L); w = tc / L
    rs = mix(ra[0], rb[0], w); ru = mix(ra[1], rb[1], w); m = np.minimum(rs, ru); e = t - tc; x = q @ s / rs; y = q @ u / ru; z = e / m; k0 = np.sqrt(x * x + y * y + z * z); k1 = np.sqrt((x / rs) ** 2 + (y / ru) ** 2 + (z / m) ** 2); return k0 * (k0 - 1) / np.maximum(k1, 1e-9)
def smin(a, b, k): h = np.maximum(k - np.abs(a - b), 0) / k; return np.minimum(a, b) - h * h * k / 4
def smax(a, b, k): return -smin(-a, -b, k)
def grad(sdf, P, e=.02):
    n = len(P); k = A([[1, -1, -1], [-1, -1, 1], [-1, 1, -1], [1, 1, 1]]); Q = (P[None] + e * k[:, None]).reshape(-1, 3); d = sdf(Q).reshape(4, n); return nrm(np.einsum('kn,kj->nj', d, k))
def project(sdf, P, it=6, step=1.):
    P = P.copy()
    for _ in range(it): P -= grad(sdf, P) * (sdf(P) * step)[:, None]
    return P
def trace(sdf, O, D, start=14., it=60):
    """from far outside back towards O"""
    t = np.full(len(O), start) if np.isscalar(start) else start.copy()
    for _ in range(it): t -= np.clip(sdf(O + D * t[:, None]) * .8, -.6, 2.5)
    return O + D * t[:, None]
# ---------------------------------------------------------------- noise
import ctypes as _ct, os as _os, subprocess as _sub
def _cc(c, so):
    """compiles with cc (gcc, or clang on a Mac), tuned for this processor where that is known"""
    t = f'{so}.{_os.getpid()}'
    for tune in (['-march=native'], ['-mcpu=native'], []):
        if _sub.call(['cc', '-O3', '-ffast-math', *tune, '-shared', '-fPIC', c, '-o', t, '-lm', '-lpthread'], stderr=None if not tune else _sub.DEVNULL) == 0: _os.replace(t, so); return
    raise SystemExit('no working C compiler: install one that answers to cc (on a Mac: xcode-select --install)')
def clib(name, *extra):
    d = _os.path.dirname(_os.path.abspath(__file__)); t = _os.path.join(d, '..', '..', '.tmp'); _os.makedirs(t, exist_ok=True); so = _os.path.join(t, name + '.so'); c = _os.path.join(d, name + '.c')
    if not _os.path.exists(so) or _os.path.getmtime(so) < _os.path.getmtime(c): _cc(c, so)
    return _ct.CDLL(so)
_N = clib('noise'); _f = _ct.POINTER(_ct.c_float)
def noise3(P, s=0): p = np.ascontiguousarray(P, 'f4'); o = np.empty(p.shape[:-1], 'f4'); _N.noise(p.ctypes.data_as(_f), _ct.c_long(o.size), int(s), o.ctypes.data_as(_f)); return o
def fbm(P, o=4, s=0, g=.5): P = np.asarray(P, 'f4'); return sum(noise3(P * 2 ** i + i * 7.3, s + i) * g ** i for i in range(o))
def worley(P, s=0):
    """distance to the nearest and second nearest feature point, and a random number per cell"""
    p = np.ascontiguousarray(P, 'f4'); o = np.empty(p.shape, 'f4'); _N.cells(p.ctypes.data_as(_f), _ct.c_long(p.size // 3), int(s), o.ctypes.data_as(_f)); return o[..., 0], o[..., 1], o[..., 2]
# ---------------------------------------------------------------- topology
class Topo:
    def __init__(s): s.n = 0; s.F = []; s.info = []
    def add(s, k, tag=None): i = np.arange(s.n, s.n + k); s.n += k; s.info += [tag] * k; return i
    def grid(s, ids, cyc=False, skip=lambda i, j: False):
        """ids[row][col], faces outward when columns run to the person's left as rows rise"""
        R, C = ids.shape
        for j in range(R - 1):
            for i in range(C if cyc else C - 1):
                if not skip(i, j): k = (i + 1) % C; s.F.append((ids[j, i], ids[j, k], ids[j + 1, k], ids[j + 1, i]))
    def rings(s, outer, K):
        """K rings inside a closed loop (loop listed counter-clockwise seen from outside); returns array (K+1,n), 0 = outer"""
        R = [np.asarray(outer)] + [s.add(len(outer)) for _ in range(K)]
        s.link(R); return np.array(R)
    def link(s, R):
        for a, b in zip(R[:-1], R[1:]):
            n = len(a)
            for i in range(n): k = (i + 1) % n; s.F.append((a[i], a[k], b[k], b[i]))
    def cap(s, loop):
        """fills a loop of 4k vertices with a grid of quads; returns the (k+1,k+1) ids"""
        k = len(loop) // 4; G = np.zeros((k + 1, k + 1), int); G[0, :] = loop[:k + 1]; G[:, k] = loop[k:2 * k + 1]; G[k, ::-1] = loop[2 * k:3 * k + 1]; G[::-1, 0] = np.r_[loop[3 * k:], loop[0]]
        G[1:k, 1:k] = s.add((k - 1) ** 2).reshape(k - 1, k - 1)
        for j in range(k):
            for i in range(k): s.F.append((G[j, i], G[j, i + 1], G[j + 1, i + 1], G[j + 1, i]))
        return G
def block_loop(ids, i0, i1, j0, j1):
    """perimeter of a block of cells, counter-clockwise from the lower left corner. ids[row, col] (columns cyclic)"""
    C = ids.shape[1]; g = lambda i, j: ids[j, i % C]
    return np.array([g(i, j0) for i in range(i0, i1)] + [g(i1, j) for j in range(j0, j1)] + [g(i, j1) for i in range(i1, i0, -1)] + [g(i0, j) for j in range(j1, j0, -1)])
def compact(F, n, *arr):
    u = np.unique(F); m = np.full(n, -1); m[u] = np.arange(len(u)); return m[np.asarray(F)], u, m
def edges(F):
    F = np.asarray(F); e = np.concatenate([F[:, [0, 1]], F[:, [1, 2]], F[:, [2, 3]], F[:, [3, 0]]]); return e
def laplace(F, n):
    e = np.sort(edges(F), 1); u, c = np.unique(e, axis=0, return_counts=True); W = sp.coo_matrix((np.ones(len(u)), (u[:, 0], u[:, 1])), (n, n)); W = (W + W.T).tocsr(); d = np.asarray(W.sum(1)).ravel(); b = np.zeros(n, bool); b[u[c == 1].ravel()] = True; return sp.diags(1 / np.maximum(d, 1)) @ W, b
def catmull(F, n):
    """returns (F2, S): new vertices = S @ old. Order: old vertices, edges, faces"""
    F = np.asarray(F); m = len(F); e = edges(F); se = np.sort(e, 1); u, inv, cnt = np.unique(se, axis=0, return_inverse=True, return_counts=True); inv = inv.ravel(); ne = len(u); fi = np.tile(np.arange(m), 4)
    Fp = sp.csr_matrix((np.full(m * 4, .25), (np.repeat(np.arange(m), 4), F.ravel())), (m, n)); EF = sp.csr_matrix((np.ones(m * 4), (inv, fi)), (ne, m))
    mid = sp.csr_matrix((np.full(ne * 2, .5), (np.repeat(np.arange(ne), 2), u.ravel())), (ne, n)); bd = cnt != 2
    Ep = sp.diags(np.where(bd, 1., .5)) @ mid + sp.diags(np.where(bd, 0, .25)) @ (EF @ Fp)
    VF = sp.csr_matrix((np.ones(m * 4), (F.ravel(), np.repeat(np.arange(m), 4))), (n, m)); VE = sp.csr_matrix((np.ones(ne * 2), (u.ravel(), np.repeat(np.arange(ne), 2))), (n, ne)); k = np.asarray(VF.sum(1)).ravel(); bv = np.zeros(n, bool); bv[u[bd].ravel()] = True; k1 = np.maximum(k, 1)
    I = sp.identity(n); Vi = sp.diags(1 / k1 ** 2) @ (VF @ Fp) + sp.diags(2 / k1 ** 2) @ (VE @ mid) + sp.diags((k1 - 3) / k1) @ I
    VB = VE @ sp.diags(bd * 1.); nb = np.maximum(np.asarray(VB.sum(1)).ravel(), 1); Vb = sp.identity(n) * .5 + sp.diags(.5 / nb) @ (VB @ mid)
    V = sp.diags(np.where(bv, 0, 1.)) @ Vi + sp.diags(np.where(bv, 1., 0)) @ Vb
    E = n + inv.reshape(4, m).T; c = n + ne + np.arange(m); F2 = np.concatenate([np.stack([F[:, i], E[:, i], c, E[:, i - 1]], 1) for i in range(4)]); return F2, sp.vstack([V, Ep, Fp]).tocsr()
def normals(P, F):
    F = np.asarray(F); n = -np.cross(P[F[:, 2]] - P[F[:, 0]], P[F[:, 3]] - P[F[:, 1]]); N = np.zeros_like(P)
    for i in range(4): np.add.at(N, F[:, i], n)
    return nrm(N)
def relax(P, F, sdf, free, it=30, w=.5, L=None):
    """tangential smoothing on the surface; free = weight per vertex"""
    if L is None: L, _ = laplace(F, len(P))
    P = P.copy(); f = np.asarray(free, 'f8')[:, None]; ix = np.where(f[:, 0] > 0)[0]
    for i in range(it):
        d = (L @ P - P) * w * f; g = grad(sdf, P[ix]); dd = d[ix]; dd -= g * (dd * g).sum(1, keepdims=True); q = P[ix] + dd; P[ix] = q - g * (sdf(q) * np.minimum(f[ix, 0] * 1.0, 1))[:, None]
    return P

def relax_len(P, F, sdf, w, it=20, pw=1.0, step=.5):
    """like relax, but long edges pull harder, so that stretched faces share out evenly"""
    e = np.unique(np.sort(edges(F), 1), axis=0); n = len(P); ix = np.where(w > 0)[0]; use = (w[e[:, 0]] > 0) | (w[e[:, 1]] > 0); e = e[use]; P = P.copy(); wt = np.asarray(w, 'f8')[:, None]
    for _ in range(it):
        d = P[e[:, 1]] - P[e[:, 0]]; l = (np.linalg.norm(d, axis=1) + 1e-6) ** pw; A_ = np.zeros((n, 3)); B_ = np.zeros(n)
        for a, b, s in ((0, 1, 1), (1, 0, -1)): np.add.at(A_, e[:, a], d * (s * l)[:, None]); np.add.at(B_, e[:, a], l)
        m = (A_ / np.maximum(B_, 1e-9)[:, None]) * step * wt; g = grad(sdf, P[ix]); m = m[ix]; m -= g * (m * g).sum(1, keepdims=True); q = P[ix] + m; P[ix] = q - g * (sdf(q) * np.minimum(wt[ix, 0] * 2, 1))[:, None]
    return P
