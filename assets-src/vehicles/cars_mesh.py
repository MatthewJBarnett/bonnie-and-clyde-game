"""Mesh builder for the cars. Pure numpy: smooth analytic normals, metric UVs into named atlas patches, left side mirrored to the right.
Axes are Blender's: X = the car's left, Y = rearward, Z = up."""
import numpy as np, math
from mathutils import Vector
from mathutils.geometry import delaunay_2d_cdt
A = np.asarray
def lerp(a, b, t): return a + (b - a) * t
def sstep(a, b, x): t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)
def unit(v): v = A(v, float); l = np.linalg.norm(v, axis=-1, keepdims=True); return v / np.where(l < 1e-12, 1, l)

def curve(pts):
    """Smooth monotone interpolation through (x, y) points, flat extension at the ends."""
    p = A(sorted(pts), float); x, y = p[:, 0], p[:, 1]
    if len(p) == 1: return lambda t: np.full(np.shape(t), y[0])
    h = np.diff(x); d = np.diff(y) / h; m = np.zeros(len(x)); m[0], m[-1] = d[0], d[-1]
    for i in range(1, len(x) - 1):
        if d[i - 1] * d[i] > 0: w1, w2 = 2 * h[i] + h[i - 1], h[i] + 2 * h[i - 1]; m[i] = (w1 + w2) / (w1 / d[i - 1] + w2 / d[i])
    def f(t):
        t = np.clip(A(t, float), x[0], x[-1]); i = np.clip(np.searchsorted(x, t, 'right') - 1, 0, len(h) - 1); H = h[i]; u = (t - x[i]) / H
        return y[i] * (1 + 2 * u) * (1 - u) ** 2 + m[i] * H * u * (1 - u) ** 2 + y[i + 1] * u * u * (3 - 2 * u) + m[i + 1] * H * u * u * (u - 1)
    return f

def spline(pts, n, closed=False):
    """n points evenly spaced by length on a centripetal Catmull-Rom curve."""
    p = A(pts, float)
    if len(p) == 2: return p[0] + (p[1] - p[0]) * np.linspace(0, 1, n)[:, None]
    q = np.vstack([p[-1:], p, p[:2]]) if closed else np.vstack([2 * p[0] - p[1], p, 2 * p[-1] - p[-2]]); out = []
    for i in range(len(q) - 3):
        a, b, c, d = q[i:i + 4]; t0 = 0; t1 = t0 + max(np.linalg.norm(b - a), 1e-9) ** .5; t2 = t1 + max(np.linalg.norm(c - b), 1e-9) ** .5; t3 = t2 + max(np.linalg.norm(d - c), 1e-9) ** .5
        t = np.linspace(t1, t2, 24, endpoint=False)[:, None]
        a1 = (t1 - t) / (t1 - t0) * a + (t - t0) / (t1 - t0) * b; a2 = (t2 - t) / (t2 - t1) * b + (t - t1) / (t2 - t1) * c; a3 = (t3 - t) / (t3 - t2) * c + (t - t2) / (t3 - t2) * d
        b1 = (t2 - t) / (t2 - t0) * a1 + (t - t0) / (t2 - t0) * a2; b2 = (t3 - t) / (t3 - t1) * a2 + (t - t1) / (t3 - t1) * a3
        out.append((t2 - t) / (t2 - t1) * b1 + (t - t1) / (t2 - t1) * b2)
    r = np.vstack(out + [q[-2:-1] if not closed else p[:1]]); return resample(r, n)
def resample(r, n):
    r = A(r, float); L = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(r, axis=0), axis=1))]); t = np.linspace(0, L[-1], n)
    return np.stack([np.interp(t, L, r[:, k]) for k in range(r.shape[1])], 1)

def rpoly(pts, n=4):
    """Polygon with rounded corners: (x, y, radius) in order."""
    out = []; m = len(pts)
    for i in range(m):
        p = A(pts[i][:2], float); r = pts[i][2] if len(pts[i]) > 2 else 0; a = A(pts[i - 1][:2], float) - p; b = A(pts[(i + 1) % m][:2], float) - p; la, lb = np.linalg.norm(a), np.linalg.norm(b)
        if r <= 0 or n < 1 or la < 1e-6 or lb < 1e-6: out.append(p); continue
        a, b = a / la, b / lb; ang = math.acos(np.clip(a @ b, -1, 1)); d = min(r / math.tan(ang / 2), la * .49, lb * .49); s, e = p + a * d, p + b * d
        for k in range(n + 1): t = k / n; out.append((1 - t) ** 2 * s + 2 * t * (1 - t) * (p * .9 + (s + e) * .05) + t * t * e)
    return A(out)
def area2(p): x, y = p[:, 0], p[:, 1]; return .5 * np.sum(x * np.roll(y, -1) - np.roll(x, -1) * y)
def offset(p, d):
    """Grow (d>0) or shrink a polygon."""
    p = A(p, float); s = 1 if area2(p) > 0 else -1; e = unit(np.roll(p, -1, 0) - p); n = np.stack([e[:, 1], -e[:, 0]], 1) * s; m = unit(n + np.roll(n, 1, 0)); c = np.clip(np.sum(m * n, 1), .4, 1)
    return p + m * (d / c)[:, None]
def dense(p, step):
    out = []
    for i in range(len(p)):
        a, b = p[i], p[(i + 1) % len(p)]; k = max(1, int(math.ceil(np.linalg.norm(b - a) / step - .15)))
        for j in range(k): out.append(a + (b - a) * j / k)
    return A(out)
def inside(pts, poly):
    x, y = pts[:, 0], pts[:, 1]; r = np.zeros(len(pts), bool); q = np.roll(poly, -1, 0)
    for (x0, y0), (x1, y1) in zip(poly, q):
        c = (y0 > y) != (y1 > y)
        if c.any(): r ^= c & (x < (x1 - x0) * (y - y0) / ((y1 - y0) or 1e-12) + x0)
    return r
def dist_edges(pts, poly):
    d = np.full(len(pts), 9.); q = np.roll(poly, -1, 0)
    for a, b in zip(poly, q): ab = b - a; t = np.clip(((pts - a) @ ab) / max(ab @ ab, 1e-12), 0, 1); d = np.minimum(d, np.linalg.norm(pts - a - t[:, None] * ab, axis=1))
    return d

def rot(rx=0, ry=0, rz=0):
    cx, sx, cy, sy, cz, sz = math.cos(rx), math.sin(rx), math.cos(ry), math.sin(ry), math.cos(rz), math.sin(rz)
    return A([[cz, -sz, 0], [sz, cz, 0], [0, 0, 1]]) @ A([[cy, 0, sy], [0, 1, 0], [-sy, 0, cy]]) @ A([[1, 0, 0], [0, cx, -sx], [0, sx, cx]])
def aim(d, up=(0, 0, 1)):
    """Matrix whose Z axis points along d."""
    z = unit(d); x = np.cross(up, z); x = unit(x) if np.linalg.norm(x) > 1e-5 else A([1., 0, 0]); return np.stack([x, np.cross(z, x), z], 1)

RIGHT = [('_fl', '_fr'), ('_rl', '_rr'), ('_l', '_r')]
def other(n):
    for a, b in RIGHT:
        if n.endswith(a): return n[:-len(a)] + b
        if a + '_' in n: return n.replace(a + '_', b + '_')
    return n

class Chunk:
    __slots__ = ('P', 'N', 'UV', 'T', 'rect', 'mat', 'size', 'col')

class MB:
    """q: 2 full model, 1 middle distance, 0 far."""
    def __init__(s, q): s.q = q; s.nodes = {}; s.node = 'body'; s.sym = False; s.pivot = {}; s.parent = {}; s.rng = np.random.default_rng(7)
    def n(s, hi, mid, lo): return (lo, mid, hi)[s.q]
    def at(s, node, pivot=None, parent=None):
        s.node = node
        if pivot is not None: s.pivot[node] = A(pivot, float)
        if parent: s.parent[node] = parent
        if s.sym and other(node) != node:
            o = other(node)
            if pivot is not None: s.pivot[o] = A(pivot, float) * A([-1, 1, 1])
            if parent: s.parent[o] = other(parent)
        return s
    def add(s, P, N, UV, T, rect, mat=None):
        """UV in metres; rect 'chrome' style names are swatches when listed in SWATCH, otherwise unique patches."""
        P, N, UV, T = A(P, float).reshape(-1, 3), unit(A(N, float).reshape(-1, 3)), A(UV, float).reshape(-1, 2), A(T, int).reshape(-1, 3)
        if not len(T): return
        e = np.linalg.norm(np.cross(P[T[:, 1]] - P[T[:, 0]], P[T[:, 2]] - P[T[:, 0]]), axis=1); T = T[e > 1e-9]
        if not len(T): return
        # winding must agree with the normals
        g = np.cross(P[T[:, 1]] - P[T[:, 0]], P[T[:, 2]] - P[T[:, 0]]); bad = np.sum(g * (N[T[:, 0]] + N[T[:, 1]] + N[T[:, 2]]), 1) < 0; T = T.copy(); T[bad] = T[bad][:, ::-1]
        for m in ((1, -1) if s.sym else (1,)):
            c = Chunk(); c.rect = rect; c.mat = mat; c.UV = UV; c.col = None
            c.P = P * A([m, 1, 1]); c.N = N * A([m, 1, 1]); c.T = T if m > 0 else T[:, ::-1]
            s.nodes.setdefault(s.node if m > 0 else other(s.node), []).append(c)
    def grid(s, P, rect, mat=None, out=None, inward=False, closed=(False, False), N=None, uv=None):
        """P: (nu, nv, 3). out: a point the surface faces away from (inward=True: faces it)."""
        P = A(P, float); nu, nv = P.shape[:2]
        if N is None:
            def dif(X, ax, cl):
                if cl: Y = np.moveaxis(X, ax, 0); Z = Y[:-1]; d = np.roll(Z, -1, 0) - np.roll(Z, 1, 0); return np.moveaxis(np.concatenate([d, d[:1]]), 0, ax)
                return np.gradient(X, axis=ax)
            du, dv = dif(P, 0, closed[0]), dif(P, 1, closed[1]); N = np.cross(du, dv); l = np.linalg.norm(N, axis=2)
            bad = l < 1e-10
            if bad.any():
                for ax in (0, 1):
                    for sh in (1, -1):
                        R = np.roll(N, sh, ax); ok = bad & (np.linalg.norm(R, axis=2) > 1e-10); N[ok] = R[ok]; bad = np.linalg.norm(N, axis=2) < 1e-10
            N = unit(N)
            if out is not None and np.sum(N * (P - A(out, float))) * (-1 if inward else 1) < 0: N = -N
        if uv is None:
            lu = np.linalg.norm(np.diff(P, axis=0), axis=2).max(1); lv = np.linalg.norm(np.diff(P, axis=1), axis=2).max(0)
            U, V = np.meshgrid(np.concatenate([[0], np.cumsum(lu)]), np.concatenate([[0], np.cumsum(lv)]), indexing='ij'); uv = np.stack([U, V], 2)
        i = np.arange(nu * nv).reshape(nu, nv); a, b, c, d = i[:-1, :-1].ravel(), i[1:, :-1].ravel(), i[1:, 1:].ravel(), i[:-1, 1:].ravel()
        s.add(P, N, uv, np.concatenate([np.stack([a, b, c], 1), np.stack([a, c, d], 1)]), rect, mat)
    def surf(s, fn, us, vs, rect, mat=None, **k): U, V = np.meshgrid(us, vs, indexing='ij'); s.grid(fn(U, V), rect, mat, **k)
    def panel(s, fn, outer, holes, step, rect, mat=None, out=(0, 0, .7), inward=False, flange=0, flange_rect=None, edge=None, back=0.):
        """Sheet cut from the surface fn(u, v): outline and holes in (u, v) metres, folded edges of depth `flange`."""
        edge = edge or step; loops = [dense(A(outer, float), edge)] + [dense(A(h, float), edge) for h in holes]; lo, hi = loops[0].min(0), loops[0].max(0)
        st = step if np.ndim(step) else (step, step); nx, ny = [max(2, int(round((hi[k] - lo[k]) / st[k])) + 1) for k in (0, 1)]
        g = np.stack(np.meshgrid(np.linspace(lo[0], hi[0], nx), np.linspace(lo[1], hi[1], ny), indexing='ij'), 2).reshape(-1, 2)
        ok = inside(g, loops[0]) & (dist_edges(g, loops[0]) > min(st) * .35)
        for h in loops[1:]: ok &= ~inside(g, h) & (dist_edges(g, h) > min(st) * .35)
        pts = np.vstack(loops + [g[ok]]); ed = []; k = 0
        for l in loops: m = len(l); ed += [(k + i, k + (i + 1) % m) for i in range(m)]; k += m
        v, _, f, *_ = delaunay_2d_cdt([Vector(p) for p in pts], ed, [], 0, 1e-6); v = A([tuple(p) for p in v]); f = A([tuple(t) for t in f])
        c = v[f].mean(1); ok = inside(c, loops[0])
        for h in loops[1:]: ok &= ~inside(c, h)
        f = f[ok]; P, N = s.eval(fn, v, out, inward)
        if back: P = P - N * back
        s.add(P, N, v, f, rect, mat)
        if flange:
            for li, l in enumerate(loops):
                P, N = s.eval(fn, l, out, inward); m = len(l); T = np.roll(P, -1, 0) - np.roll(P, 1, 0); W = unit(np.cross(T, N)) * (1 if (area2(l) > 0) else -1)
                t0, _ = s.eval(fn, l + unit(l - l.mean(0)) * .002, out, inward)
                if np.sum(W * (t0 - P)) * (1 if li == 0 else -1) < 0: W = -W
                L = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(np.vstack([P, P[:1]]), axis=0), axis=1))]); i = np.arange(m + 1) % m
                Q = np.stack([P[i], P[i] - N[i] * flange], 1) - N[i][:, None] * back; s.grid(Q, flange_rect or 'paint', mat if not flange_rect else None, N=np.stack([W[i], W[i]], 1), uv=np.stack([np.stack([L, L * 0], 1), np.stack([L, L * 0 + flange], 1)], 1))
    def eval(s, fn, v, out=(0, 0, .7), inward=False):
        e = 2e-3; u, w = v[:, 0], v[:, 1]; P = fn(u, w); N = unit(np.cross(fn(u + e, w) - fn(u - e, w), fn(u, w + e) - fn(u, w - e)))
        d = np.sum(N * (P - A(out, float)), 1); N = N * (1 if d.sum() >= 0 else -1) * (-1 if inward else 1); return P, N
    def bead(s, fn, path, prof, rect, mat=None, out=(0, 0, .7), closed=False, bi=None):
        """Moulding along a (u, v) path on a surface. prof: (across, height) points."""
        path = A(path, float)
        if closed: path = np.vstack([path, path[:1]])
        P, N = s.eval(fn, path, out); T = np.gradient(P, axis=0)
        if closed: T[0] = T[-1] = P[1] - P[-2]
        B = unit(np.cross(N, unit(T))) if bi is None else np.tile(A(bi, float), (len(P), 1)); pr = A(prof, float)
        G = P[:, None] + B[:, None] * pr[None, :, :1] + N[:, None] * pr[None, :, 1:]; c = P + N * (pr[:, 1].min() - .01); H = G - c[:, None]
        t = np.gradient(pr, axis=0); nn = np.stack([-t[:, 1], t[:, 0]], 1); nn = nn / np.maximum(np.linalg.norm(nn, axis=1), 1e-9)[:, None]
        if np.sum(nn[:, 1]) < 0: nn = -nn
        NN = B[:, None] * nn[None, :, :1] + N[:, None] * nn[None, :, 1:]; s.grid(G, rect, mat, N=NN)
    def sweep(s, path, prof, rect, mat=None, up=(0, 0, 1), closed=False, caps=False, scale=None):
        """Closed cross-section (side, up) carried along a 3D path."""
        p = A(path, float); T = np.gradient(p, axis=0)
        if closed: T[0] = T[-1] = p[1] - p[-2]
        T = unit(T); up = np.broadcast_to(A(up, float), p.shape); S = unit(np.cross(T, up)); U = np.cross(S, T); pr = A(prof, float); pr = np.vstack([pr, pr[:1]]); sc = np.ones(len(p)) if scale is None else A(scale, float)
        off = S[:, None] * pr[None, :, :1] + U[:, None] * pr[None, :, 1:]; G = p[:, None] + off * sc[:, None, None]
        t = np.roll(pr[:-1], -1, 0) - np.roll(pr[:-1], 1, 0); nn = np.stack([t[:, 1], -t[:, 0]], 1); nn = np.vstack([nn, nn[:1]])
        if np.sum(nn * (pr - pr[:-1].mean(0))) < 0: nn = -nn
        s.grid(G, rect, mat, N=unit(S[:, None] * nn[None, :, :1] + U[:, None] * nn[None, :, 1:]))
        if caps:
            for e, sg in ((0, -1), (-1, 1)): m = len(pr) - 1; s.add(G[e, :m], np.tile(T[e] * sg, (m, 1)), pr[:m], [(0, i, i + 1) for i in range(1, m - 1)], rect, mat)
    def tube(s, path, r, rect, mat=None, k=6, closed=False, caps=False, scale=None):
        k = max(3, k if s.q == 2 else k - 2 if s.q else 3); a = np.arange(k) / k * 2 * math.pi + .3; p = A(path, float); d = np.ptp(p, axis=0); up = np.eye(3)[int(np.argmin(d))]
        s.sweep(p, np.stack([np.cos(a), np.sin(a)], 1) * r, rect, mat, up=up, closed=closed, caps=caps, scale=scale)
    def lathe(s, prof, c, M, rect, mat=None, k=24, uvn=None, arc=None):
        """prof: (radius, height) with None to break the smoothing; turned about M's Z axis at c."""
        runs = [[]]
        for p in prof:
            if p is None: runs.append(runs[-1][-1:])
            else: runs[-1].append(p)
        a = np.linspace(0, 2 * math.pi, k + 1) if arc is None else np.linspace(arc[0], arc[1], k + 1)
        for r in runs:
            r = A(r, float)
            if len(r) < 2: continue
            G = np.stack([r[None, :, 0] * np.cos(a)[:, None], r[None, :, 0] * np.sin(a)[:, None], np.tile(r[:, 1], (k + 1, 1))], 2); t = np.gradient(r, axis=0); nn = unit(np.stack([t[:, 1], -t[:, 0]], 1))
            N = np.stack([nn[None, :, 0] * np.cos(a)[:, None], nn[None, :, 0] * np.sin(a)[:, None], np.tile(nn[:, 1], (k + 1, 1))], 2); uv = None
            if np.ptp(r[:, 1]) < .35 * np.ptp(r[:, 0]) : uv = G[:, :, :2] + r[:, 0].max()  # discs are mapped flat
            s.grid(G @ A(M).T + A(c, float), rect, mat, N=N @ A(M).T, uv=uv)
    def box(s, c, size, rect, mat=None, b=.006, M=None, taper=None):
        """Box with softened edges."""
        h = A(size, float) / 2; b = min(b, h.min() * .6); M = np.eye(3) if M is None else A(M); V, N, UV, T = [], [], [], []
        for ax in range(3):
            i, j = (ax + 1) % 3, (ax + 2) % 3
            for sg in (1, -1):
                k = len(V)
                for a, d in ((-1, -1), (1, -1), (1, 1), (-1, 1)): v = np.zeros(3); v[ax] = sg * h[ax]; v[i] = a * (h[i] - b); v[j] = d * (h[j] - b); n = np.zeros(3); n[ax] = sg; V.append(v); N.append(n); UV.append((v[i] + h[i], v[j] + h[j]))
                T += [(k, k + 1, k + 2), (k, k + 2, k + 3)]
        V, N = A(V), A(N)
        if s.q == 2 and b > 1e-4:
            for ax in range(3):
                i, j = (ax + 1) % 3, (ax + 2) % 3
                for a in (0, 1):
                    for d in (0, 1):
                        find = lambda F, sg, o, so: [q for q in range(F * 8 + (0 if sg > 0 else 4), F * 8 + (4 if sg > 0 else 8)) if V[q][o] * so > 0]
                        p = find(i, 1 if a else -1, j, 1 if d else -1); r = find(j, 1 if d else -1, i, 1 if a else -1); p.sort(key=lambda q: V[q][ax]); r.sort(key=lambda q: V[q][ax]); T += [(p[0], p[1], r[1]), (p[0], r[1], r[0])]
            for a in range(8): sg = [1 if a >> k & 1 else -1 for k in range(3)]; T.append([next(q for q in range(F * 8 + (0 if sg[F] > 0 else 4), F * 8 + (4 if sg[F] > 0 else 8)) if all(V[q][o] * sg[o] > 0 for o in range(3))) for F in range(3)])
        if taper: V[:, 0] *= 1 + (taper[0] - 1) * (V[:, 2] / h[2] + 1) / 2; V[:, 1] *= 1 + (taper[1] - 1) * (V[:, 2] / h[2] + 1) / 2
        s.add(V @ M.T + A(c, float), N @ M.T, UV, T, rect, mat)
    def rbox(s, c, size, r, rect, mat=None, k=4, M=None, puff=0., bend=None):
        """Cushion: fully rounded box, sides bulged by puff."""
        k = k if s.q == 2 else 2; h = A(size, float) / 2; M = np.eye(3) if M is None else A(M); r = min(r, h.min() * .98); t = np.tan(np.linspace(-1, 1, k + 1) * math.pi / 4)
        for ax in range(3):
            for sg in (1, -1):
                U, W = np.meshgrid(t, t, indexing='ij'); D = np.zeros((k + 1, k + 1, 3)); D[..., ax] = sg; D[..., (ax + 1) % 3] = U; D[..., (ax + 2) % 3] = W
                n = unit(D); inner = D * (h - r); 
                P = inner + n * r; bul = np.ones(P.shape[:2])
                for o in range(3):
                    if o != ax: bul = bul * (1 - np.clip(np.abs(P[..., o]) / h[o], 0, 1) ** 2)
                P[..., ax] += sg * bul * puff
                if bend: P = bend(P)
                uv = np.stack([P[..., (ax + 1) % 3], P[..., (ax + 2) % 3]], 2) if ax != 1 else np.stack([P[..., 0], P[..., 2]], 2)
                s.grid(P @ M.T + A(c, float), rect, mat, N=n @ M.T, uv=uv - uv.min((0, 1)))
    def disc(s, c, r, M, rect, mat=None, k=16, dome=0.):
        s.lathe([(r, 0), (r * .6, dome * .7), (0, dome)] if dome and s.q == 2 else [(r, 0), (0, dome)], c, M, rect, mat, k=k)
    def quad(s, P, rect, mat=None, out=None, size=None):
        P = A(P, float); n = np.cross(P[1] - P[0], P[3] - P[0])
        if out is not None and n @ A(out, float) < 0: n = -n
        w, h = size or (np.linalg.norm(P[1] - P[0]), np.linalg.norm(P[3] - P[0])); s.add(P, np.tile(n, (4, 1)), [(0, 0), (w, 0), (w, h), (0, h)], [(0, 1, 2), (0, 2, 3)], rect, mat)
    def tris(s): return sum(len(c.T) for k, v in s.nodes.items() for c in v)
