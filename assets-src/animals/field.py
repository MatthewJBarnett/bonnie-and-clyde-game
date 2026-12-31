"""Solid shapes as distance fields, and the skin around them. numpy only.
Side view first: a body part is a row of ribs. A rib is a straight line in the side view from D (front or top) to V (back or belly), with a half width and the way it is rounded.
Own axes here: f forward, x to the left, z up (metres). export turns them: Blender y = -f."""
import numpy as np
from scipy.interpolate import PchipInterpolator, CubicSpline
from scipy.ndimage import gaussian_filter
A = np.array
def smoothstep(a, b, x): t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)
def smin(a, b, k): h = np.clip(.5 + .5 * (b - a) / k, 0, 1); return b + (a - b) * h - k * h * (1 - h)
def smax(a, b, k): return -smin(-a, -b, k)
class Grid:
    def __init__(s, lo, hi, h):
        s.h = h; s.lo = A(lo, 'f4'); s.n = np.ceil((A(hi) - A(lo)) / h).astype(int) + 1
        s.f, s.x, s.z = (s.lo[i] + h * np.arange(s.n[i], dtype='f4') for i in range(3)); s.d = np.full(tuple(s.n), 1., 'f4')
    def box(s, lo, hi):
        a = np.clip(np.floor((A(lo) - s.lo) / s.h).astype(int), 0, s.n - 1); b = np.clip(np.ceil((A(hi) - s.lo) / s.h).astype(int) + 1, 1, s.n); return tuple(slice(i, j) for i, j in zip(a, b))
    def soften(s, cells): s.d = gaussian_filter(s.d, cells, mode=('nearest', 'mirror', 'nearest'), truncate=3)
    def join(s, part, k, cut=False):
        """part(f, x, z) -> distance on open grids, inside part.lo .. part.hi"""
        b = s.box(part.lo - k * 1.6, part.hi + k * 1.6); d = part(s.f[b[0]], s.x[b[1]], s.z[b[2]])
        s.d[b] = smax(s.d[b], -d, k) if cut else smin(s.d[b], d, k)
class Ribs:
    """rows: (Df, Dz, Vf, Vz, half width, place of the widest point 0..1 from D, roundness at D, roundness at V[, centre x]). 2 = round, more = boxy, less = pointed"""
    def __init__(s, rows, n=300):
        r = A([list(q) + [0.] * (9 - len(q)) for q in rows], 'f8'); m = (r[:, :2] + r[:, 2:4]) / 2
        t = np.r_[0, np.cumsum(np.maximum(np.linalg.norm(np.diff(r[:, :4], axis=0), axis=1), 1e-4))]; u = np.linspace(0, t[-1], n)
        s.r = PchipInterpolator(t, r)(u); s.r[:, 4] = np.maximum(s.r[:, 4], .002); w = s.r[:, 4] + np.abs(s.r[:, 8]); q = np.concatenate([s.r[:, :2], s.r[:, 2:4]])
        s.lo = A([q[:, 0].min(), 0, q[:, 1].min()]); s.hi = A([q[:, 0].max(), w.max(), q[:, 1].max()])
    def __call__(s, f, x, z):
        F, Z = np.meshgrid(f, z, indexing='ij'); p = np.stack([F.ravel(), Z.ravel()], 1).astype('f4'); r = s.r.astype('f4'); D, V = r[:, :2], r[:, 2:4]; e = V - D; L = np.linalg.norm(e, axis=1); eu = e / L[:, None]
        val = np.empty((len(p), 7), 'f4'); over = np.empty(len(p), 'f4')
        for a in range(0, len(p), 20000):
            q = p[a:a + 20000]; dx = q[:, None, 0] - D[None, :, 0]; dz = q[:, None, 1] - D[None, :, 1]; side = eu[:, 0] * dz - eu[:, 1] * dx; along = (dx * eu[:, 0] + dz * eu[:, 1]) / L
            out = np.maximum(np.maximum(-along, along - 1), 0) * L; cr = side[:, :-1] * side[:, 1:] <= 0; cost = np.where(cr, out[:, :-1], 1e3 + np.minimum(np.abs(side[:, :-1]), 1e2) + out[:, :-1]); i = cost.argmin(1); j = np.arange(len(q))
            s0, s1 = side[j, i], side[j, i + 1]; w = np.where(cr[j, i], s0 / np.where(np.abs(s0 - s1) < 1e-9, 1, s0 - s1), 0); end = ~cr[j, i]; e2 = np.where(np.abs(side[:, 0]) < np.abs(side[:, -1]), 0, len(D) - 1); i = np.where(end, np.minimum(e2, len(D) - 2), i); w = np.where(end, (e2 > 0).astype('f4'), w)
            R = r[i] * (1 - w[:, None]) + r[i + 1] * w[:, None]; ee = R[:, 2:4] - R[:, :2]; ll = np.linalg.norm(ee, axis=1); al = ((q - R[:, :2]) * ee).sum(1) / ll; val[a:a + 20000] = np.stack([al, ll, *R[:, 4:9].T], 1); over[a:a + 20000] = np.where(end, np.minimum(np.abs(side[:, 0]), np.abs(side[:, -1])), 0)
        sh = F.shape + (1,); al, ll, w, c, n0, n1, xc = (val[:, i].reshape(sh) for i in range(7)); ov = over.reshape(sh); c = c * ll; up = al < c; half = np.where(up, c, ll - c); n = np.where(up, n0, n1); q = (al - c) / half
        X = (x[None, None, :] - xc) / w; X = np.moveaxis(X, 2, 1); q, n, half, w, ov = (np.moveaxis(np.broadcast_to(v, sh), 2, 1) for v in (q, n, half, w, ov)); rho = (np.abs(X) ** n + np.abs(q) ** n + 1e-9) ** (1 / n); g = rho - 1
        # first-order distance from the slope of the superellipse
        gx = np.abs(X) ** (n - 1) * rho ** (1 - n) / w; gq = np.abs(q) ** (n - 1) * rho ** (1 - n) / half; d = g / np.maximum(np.sqrt(gx * gx + gq * gq), .3 / np.maximum(w, half)); d = np.maximum(d, -np.minimum(w, half)); return np.where(ov > 0, np.sqrt(np.maximum(d, 0) ** 2 + ov * ov) + np.minimum(d, 0) * 0, d).astype('f4')
class Limb:
    """round or flattened tube along points (f, x, z, radius); squash (3-vector, amount): thinner along that direction"""
    def __init__(s, pts, squash=None):
        s.p = A(pts, 'f8'); s.sq = squash; s.lo = (s.p[:, :3] - s.p[:, 3:]).min(0); s.hi = (s.p[:, :3] + s.p[:, 3:]).max(0)
    def __call__(s, f, x, z):
        P = np.stack(np.meshgrid(f, x, z, indexing='ij'), -1).astype('f4'); best = np.full(P.shape[:3], 9., 'f4'); M = np.eye(3, dtype='f4')
        if s.sq is not None: v = A(s.sq[0], 'f4'); v /= np.linalg.norm(v); M = M + (s.sq[1] - 1) * np.outer(v, v)
        for a, b in zip(s.p[:-1], s.p[1:]):
            ba = A(b[:3] - a[:3], 'f4') @ M; pa = (P - a[:3].astype('f4')) @ M; h = np.clip((pa @ ba) / (ba @ ba), 0, 1); best = np.minimum(best, np.linalg.norm(pa - h[..., None] * ba, axis=-1) - (a[3] + (b[3] - a[3]) * h))
        return best.astype('f4')
class Ball:
    """ellipsoid with a turned frame: axes = 3 vectors (rows), radii"""
    def __init__(s, c, r, axes=None):
        s.c = A(c, 'f8'); s.r = A(r, 'f8'); s.R = np.eye(3) if axes is None else A([v / np.linalg.norm(v) for v in A(axes, 'f8')]); e = np.sqrt(((s.R * s.r[:, None]) ** 2).sum(0)); s.lo, s.hi = s.c - e, s.c + e
    def __call__(s, f, x, z):
        P = (np.stack(np.meshgrid(f, x, z, indexing='ij'), -1) - s.c).astype('f4') @ s.R.T.astype('f4'); k0 = np.linalg.norm(P / s.r, axis=-1); k1 = np.linalg.norm(P / s.r ** 2, axis=-1); return (k0 * (k0 - 1) / np.maximum(k1, 1e-6)).astype('f4')
class Without:
    """the first shape less the second, to cut with"""
    def __init__(s, a, b): s.a, s.b, s.lo, s.hi = a, b, a.lo, a.hi
    def __call__(s, f, x, z): return np.maximum(s.a(f, x, z), -s.b(f, x, z))
def spline(p, n): p = A(p, 'f8'); t = np.r_[0, np.cumsum(np.linalg.norm(np.diff(p[:, :3], axis=0), axis=1))]; return CubicSpline(t, p)(np.linspace(0, t[-1], n))
def skin(G, mirror=True):
    """surface nets: quads around d < 0; the half body (x >= 0) is closed by its mirror image. Returns points (f, x, z), quads"""
    d = np.concatenate([G.d[:, :0:-1], G.d], 1) if mirror else G.d; x0 = -G.x[-1] if mirror else G.x[0]; s = d < 0; n = A(d.shape)
    c = np.zeros(tuple(n - 1), 'u1')
    for i in (0, 1):
        for j in (0, 1):
            for k in (0, 1): c += s[i:n[0] - 1 + i, j:n[1] - 1 + j, k:n[2] - 1 + k]
    cell = np.argwhere((c > 0) & (c < 8)); idx = np.full(tuple(n - 1), -1, 'i4'); idx[tuple(cell.T)] = np.arange(len(cell)); acc = np.zeros((len(cell), 3)); num = np.zeros(len(cell)); cn = A([(i, j, k) for i in (0, 1) for j in (0, 1) for k in (0, 1)]); val = np.stack([d[tuple((cell + q).T)] for q in cn], 1)
    for a in range(8):
        for b in range(a + 1, 8):
            if np.abs(cn[a] - cn[b]).sum() == 1: m = (val[:, a] < 0) != (val[:, b] < 0); t = val[:, a] / np.where(m, val[:, a] - val[:, b], 1); acc += m[:, None] * (cn[a] + t[:, None] * (cn[b] - cn[a])); num += m
    P = (cell + acc / num[:, None]) * G.h + A([G.lo[0], x0, G.lo[2]]); Q = []
    for ax in range(3):
        o = [i for i in range(3) if i != ax]; lo = [slice(None)] * 3; hi = [slice(None)] * 3; lo[ax] = slice(0, -1); hi[ax] = slice(1, None); a, b = s[tuple(lo)], s[tuple(hi)]; e = np.argwhere(a != b); e = e[(e[:, o[0]] > 0) & (e[:, o[1]] > 0) & (e[:, o[0]] < n[o[0]] - 1) & (e[:, o[1]] < n[o[1]] - 1)]
        def at(u, v): q = e.copy(); q[:, o[0]] -= u; q[:, o[1]] -= v; return idx[tuple(q.T)]
        q = np.stack([at(1, 1), at(0, 1), at(0, 0), at(1, 0)], 1); flip = a[tuple(e.T)] ^ (ax == 1); q[~flip] = q[~flip][:, ::-1]; Q.append(q)
    # onto the surface itself: takes away the terraces of the net on slow slopes
    from scipy.ndimage import map_coordinates
    lo = A([G.lo[0], x0, G.lo[2]]); at = lambda p: map_coordinates(d, ((p - lo) / G.h).T, order=1, mode='nearest')
    Q = np.concatenate(Q); W = around(Q, len(P))
    for k in range(6): # even spacing along the surface, else anything smoothed over the points later gets ridges
        if k: v = W @ P - P; n = normals(P, Q); P = P + .6 * (v - n * (v * n).sum(1, keepdims=True))
        g = np.stack([at(P + v) - at(P - v) for v in np.eye(3) * G.h], 1) / (2 * G.h); P = P - np.clip(at(P) / np.maximum((g * g).sum(1), .25), -.4 * G.h, .4 * G.h)[:, None] * g
    return P, Q
def normals(P, F):
    a = P[F[:, 2]] - P[F[:, 0]]; b = P[F[:, -1]] - P[F[:, 1]]
    if F.shape[1] == 3: a, b = P[F[:, 1]] - P[F[:, 0]], P[F[:, 2]] - P[F[:, 0]]
    n = np.cross(a, b); N = np.stack([np.bincount(F.ravel(), np.repeat(n[:, i], F.shape[1]), len(P)) for i in range(3)], 1); return N / np.maximum(np.linalg.norm(N, axis=1, keepdims=True), 1e-12)
def inside(poly, p):
    """signed distance to a closed side-view outline (positive inside)"""
    q = A(poly, 'f8'); r = np.roll(q, -1, 0); d = np.full(len(p), 9.); c = np.zeros(len(p), bool)
    for a, b in zip(q, r):
        e = b - a; w = p - a; t = np.clip((w @ e) / (e @ e), 0, 1); d = np.minimum(d, np.linalg.norm(w - t[:, None] * e, axis=1)); m = (a[1] > p[:, 1]) != (b[1] > p[:, 1]); c ^= m & (p[:, 0] < (b[0] - a[0]) * (p[:, 1] - a[1]) / (b[1] - a[1] if b[1] != a[1] else 1e-9) + a[0])
    return np.where(c, d, -d)

def around(F, m):
    """matrix that takes the mean of the neighbours"""
    import scipy.sparse as sp
    a = F.ravel(); b = np.roll(F, -1, 1).ravel(); W = sp.coo_matrix((np.ones(len(a) * 2), (np.r_[a, b], np.r_[b, a])), (m, m)).tocsr(); W.data[:] = 1; return sp.diags(1 / np.maximum(np.asarray(W.sum(1)).ravel(), 1)) @ W
def relax(F, X, n, amount=.5):
    """smooths values on the points of a mesh along its edges"""
    W = around(F, X.shape[0])
    for _ in range(n): X = X * (1 - amount) + (W @ X) * amount
    return X
