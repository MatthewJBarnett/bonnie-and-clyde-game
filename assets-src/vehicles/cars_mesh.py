"""Geometry builder for the cars. Numpy only: analytic normals, metric UV islands packed later, left side mirrored to the right.
Axes: X = the car's left, Y = rearward, Z = up, metres."""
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
    return n
def smooth(P, ax, closed):
    if closed: Y = np.moveaxis(P, ax, 0); Z = Y[:-1]; d = np.roll(Z, -1, 0) - np.roll(Z, 1, 0); return np.moveaxis(np.concatenate([d, d[:1]]), 0, ax)
    return np.gradient(P, axis=ax)
def noise1(x, seed=0):
    """Cheap smooth noise in -1..1 for hand-made unevenness."""
    r = np.random.default_rng(seed).uniform(0, 6.28, 5); return sum(np.sin(A(x) * f + p) * w for f, p, w in zip((1, 2.3, 4.1, 7.7, 13.1), r, (.4, .25, .17, .1, .08)))

class Chunk:
    __slots__ = ('P', 'N', 'UV', 'T', 'st', 'dens', 'key', 'node')

class Build:
    """Collects surfaces by node. sym: everything is mirrored to the right. dens: texture density multiplier. key: islands with the same key share texture."""
    def __init__(s): s.chunks = []; s.node = 'body'; s.sym = False; s.pivot = {'body': np.zeros(3)}; s.parent = {}; s.dens = 1.; s.key = None; s.xf = None; s.empties = {}; s.n = 0
    def at(s, node, pivot=None, parent=None):
        s.node = node; pairs = [(node, 1)] + ([(other(node), -1)] if s.sym and other(node) != node else [])
        for n, sg in pairs:
            if pivot is not None: s.pivot[n] = A(pivot, float) * A([sg, 1, 1])
            else: s.pivot.setdefault(n, np.zeros(3))
            if parent: s.parent[n] = parent if sg > 0 else other(parent)
        return s
    def add(s, P, N, UV, T, st, key=None):
        P, N, UV, T = A(P, float).reshape(-1, 3), unit(A(N, float).reshape(-1, 3)), A(UV, float).reshape(-1, 2), A(T, int).reshape(-1, 3)
        if not len(T): return
        if s.xf is not None: M, o = s.xf; P = P @ M.T + o; N = N @ M.T
        g = np.cross(P[T[:, 1]] - P[T[:, 0]], P[T[:, 2]] - P[T[:, 0]]); ok = np.linalg.norm(g, axis=1) > 1e-10; T, g = T[ok], g[ok]
        if not len(T): return
        bad = np.sum(g * (N[T[:, 0]] + N[T[:, 1]] + N[T[:, 2]]), 1) < 0; T = T.copy(); T[bad] = T[bad][:, ::-1]; s.n += 1
        area = np.linalg.norm(g, axis=1).sum() / 2; key = key or s.key
        for m in ((1, -1) if s.sym else (1,)):
            c = Chunk(); c.st = st; c.UV = UV; c.dens = s.dens; c.key = key or (f'i{s.n}' if area < .05 or not s.sym else f'i{s.n}_{m}')
            c.P = P * A([m, 1, 1]); c.N = N * A([m, 1, 1]); c.T = T if m > 0 else T[:, ::-1]; c.node = s.node if m > 0 else other(s.node); s.chunks.append(c)
    def dup(s, i0, M=None, o=(0, 0, 0), node=None, about=(0, 0, 0)):
        """Copies the chunks added since index i0, turned by M about a point and moved by o. They share texture."""
        M = np.eye(3) if M is None else A(M); ab = A(about, float)
        for c in s.chunks[i0:len(s.chunks)]:
            d = Chunk(); d.st, d.UV, d.dens, d.key, d.T = c.st, c.UV, c.dens, c.key, c.T; d.P = (c.P - ab) @ M.T + ab + A(o, float); d.N = c.N @ M.T; d.node = node or c.node; s.chunks.append(d)
    def grid(s, P, st, out=None, inward=False, closed=(False, False), N=None, uv=None, thick=0, back=None, key=None):
        """P: (nu, nv, 3). out: a point the surface faces away from (inward: faces it). thick: gives sheet metal a second skin and rims."""
        P = A(P, float); nu, nv = P.shape[:2]
        if N is None:
            N = np.cross(smooth(P, 0, closed[0]), smooth(P, 1, closed[1])); bad = np.linalg.norm(N, axis=2) < 1e-11
            if bad.any():
                for ax in (0, 1):
                    for sh in (1, -1):
                        R = np.roll(N, sh, ax); ok = bad & (np.linalg.norm(R, axis=2) > 1e-11); N[ok] = R[ok]; bad = np.linalg.norm(N, axis=2) < 1e-11
            N = unit(N)
            if out is not None and np.sum(N * (P - A(out, float))) * (-1 if inward else 1) < 0: N = -N
        if uv is None:
            lu = np.linalg.norm(np.diff(P, axis=0), axis=2).max(1); lv = np.linalg.norm(np.diff(P, axis=1), axis=2).max(0)
            uv = np.stack(np.meshgrid(np.concatenate([[0], np.cumsum(lu)]), np.concatenate([[0], np.cumsum(lv)]), indexing='ij'), 2)
        i = np.arange(nu * nv).reshape(nu, nv); a, b, c, d = i[:-1, :-1].ravel(), i[1:, :-1].ravel(), i[1:, 1:].ravel(), i[:-1, 1:].ravel(); T = np.concatenate([np.stack([a, b, c], 1), np.stack([a, c, d], 1)])
        s.add(P, N, uv, T, st, key)
        if thick:
            Q = P - N * thick; s.add(Q, -N, uv, T, back or st, key and key + 'b')
            for ax, cl in ((0, closed[0]), (1, closed[1])):
                if cl: continue
                for e in (0, -1):
                    p, q = np.take(P, e, ax), np.take(Q, e, ax); r = np.take(P, 1 if e == 0 else -2, ax); w = unit(p - r); m = (p + q) / 2 + w * thick * .35; G = np.stack([p, m, q], 1); n = np.take(N, e, ax); s.grid(G, st, N=np.stack([unit(n + w), w, unit(w - n)], 1), key=key and key + f'e{ax}{e}')
    def surf(s, fn, us, vs, st, **k): U, V = np.meshgrid(us, vs, indexing='ij'); s.grid(fn(U, V), st, **k)
    def eval(s, fn, v, out=(0, 0, .7), inward=False):
        v = A(v, float); e = 1.5e-3; u, w = v[:, 0], v[:, 1]; P = fn(u, w); N = unit(np.cross(fn(u + e, w) - fn(u - e, w), fn(u, w + e) - fn(u, w - e)))
        d = np.sum(N * (P - A(out, float)), 1); return P, N * (1 if d.sum() >= 0 else -1) * (-1 if inward else 1)
    def panel(s, fn, outer, holes, step, st, out=(0, 0, .7), inward=False, flange=0, fst=None, edge=None, back=0., thick=0, tst=None, r=.0025, height=None, key=None):
        """Sheet cut from the surface fn(u, v) with rolled edges and folded flanges. height(u, v) presses beads and dishes into it."""
        edge = edge or step; loops = [dense(A(outer, float), edge)] + [dense(A(h, float), edge) for h in holes]; lo, hi = loops[0].min(0), loops[0].max(0); st2 = step if np.ndim(step) else (step, step)
        nx, ny = [max(2, int(round((hi[k] - lo[k]) / st2[k])) + 1) for k in (0, 1)]; g = np.stack(np.meshgrid(np.linspace(lo[0], hi[0], nx), np.linspace(lo[1], hi[1], ny), indexing='ij'), 2).reshape(-1, 2)
        ok = inside(g, loops[0]) & (dist_edges(g, loops[0]) > min(st2) * .4)
        for h in loops[1:]: ok &= ~inside(g, h) & (dist_edges(g, h) > min(st2) * .4)
        pts = np.vstack(loops + [g[ok]]); ed = []; k = 0
        for l in loops: m = len(l); ed += [(k + i, k + (i + 1) % m) for i in range(m)]; k += m
        v, _, f, *_ = delaunay_2d_cdt([Vector(p) for p in pts], ed, [], 0, 1e-6); v = A([tuple(p) for p in v]); f = A([tuple(t) for t in f]); c = v[f].mean(1); ok = inside(c, loops[0])
        for h in loops[1:]: ok &= ~inside(c, h)
        f = f[ok]; base = fn
        if height is not None:
            def fn(u, w): u, w = np.broadcast_arrays(A(u, float), A(w, float)); sh = u.shape; q = np.stack([u.ravel(), w.ravel()], 1); P, N = s.eval(base, q, out, inward); return (P + N * height(q[:, 0], q[:, 1])[:, None]).reshape(sh + (3,))
        P, N = s.eval(fn, v, out, inward)
        if back: P = P - N * back
        s.add(P, N, v, f, st, key)
        if thick: s.add(P - N * thick, -N, v, f, tst or st, key and key + 't')
        d = flange or thick
        if d:
            for li, l in enumerate(loops):
                P, N = s.eval(fn, l, out, inward); m = len(l); T = np.roll(P, -1, 0) - np.roll(P, 1, 0); W = unit(np.cross(T, N)); t0, _ = s.eval(fn, l + unit(offset(l, .002) - l) * .002, out, inward)
                if np.sum(W * (t0 - P)) * (1 if li == 0 else -1) < 0: W = -W
                P = P - N * back; L = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(np.vstack([P, P[:1]]), axis=0), axis=1))]); i = np.arange(m + 1) % m; rr = min(r, d * .4); n_, w_, p_ = N[i], W[i], P[i]
                Q = np.stack([p_, p_ + w_ * rr * .7 - n_ * rr * .3, p_ + w_ * rr - n_ * rr, p_ + w_ * rr - n_ * d], 1); s.grid(Q, fst or st, N=np.stack([n_, unit(n_ + w_), w_, w_], 1), uv=np.stack([np.stack([L, L * 0 + a], 1) for a in (0, rr, rr * 1.6, d)], 1), key=key and key + f'f{li}')
    def bead(s, fn, path, prof, st, out=(0, 0, .7), closed=False, bi=None, inward=False, key=None):
        """Moulding along a (u, v) path on a surface. prof: (across, height) points."""
        path = A(path, float)
        if closed: path = np.vstack([path, path[:1]])
        P, N = s.eval(fn, path, out, inward); T = np.gradient(P, axis=0)
        if closed: T[0] = T[-1] = P[1] - P[-2]
        B = unit(np.cross(N, unit(T))) if bi is None else np.tile(A(bi, float), (len(P), 1)); pr = A(prof, float); G = P[:, None] + B[:, None] * pr[None, :, :1] + N[:, None] * pr[None, :, 1:]
        t = np.gradient(pr, axis=0); nn = unit(np.stack([-t[:, 1], t[:, 0]], 1))
        if np.sum(nn[:, 1]) < 0: nn = -nn
        s.grid(G, st, N=B[:, None] * nn[None, :, :1] + N[:, None] * nn[None, :, 1:], key=key)
    def sweep(s, path, prof, st, up=(0, 0, 1), closed=False, caps=False, scale=None, key=None, open=False):
        """Cross-section (side, up) carried along a 3D path. Sharp corners of the section stay sharp when points are doubled."""
        p = A(path, float); T = np.gradient(p, axis=0)
        if closed: T[0] = T[-1] = p[1] - p[-2]
        T = unit(T); up = np.broadcast_to(A(up, float), p.shape); S = unit(np.cross(T, up)); U = np.cross(S, T); pr = A(prof, float); pr = pr if open else np.vstack([pr, pr[:1]]); sc = np.ones(len(p)) if scale is None else A(scale, float)
        G = p[:, None] + (S[:, None] * pr[None, :, :1] + U[:, None] * pr[None, :, 1:]) * sc[:, None, None]
        if open: t = np.gradient(pr, axis=0)
        else: q = pr[:-1]; f = np.roll(q, -1, 0) - q; b = q - np.roll(q, 1, 0); lf = np.linalg.norm(f, axis=1); lb = np.linalg.norm(b, axis=1); f = np.where((lf < 1e-7)[:, None], b, f); b = np.where((lb < 1e-7)[:, None], f, b); t = np.where((lf < 1e-7)[:, None], b, np.where((lb < 1e-7)[:, None], f, unit(f) + unit(b))); t = np.vstack([t, t[:1]])
        nn = np.stack([t[:, 1], -t[:, 0]], 1); nn = unit(nn)
        if (np.sum(nn * (pr - pr.mean(0))) < 0) != (open == 'in'): nn = -nn
        s.grid(G, st, N=unit(S[:, None] * nn[None, :, :1] + U[:, None] * nn[None, :, 1:]), key=key)
        if caps:
            for e, sg in ((0, -1), (-1, 1)): m = len(pr) - 1; s.add(np.vstack([p[e], G[e, :m]]), np.tile(T[e] * sg, (m + 1, 1)), np.vstack([[0, 0], pr[:m]]), [(0, i + 1, (i + 1) % m + 1) for i in range(m)], st, key and key + 'c')
    def channel(s, path, w, h, st, up=(0, 0, 1), t=.004, caps=True, z=0., scale=None):
        """Pressed steel channel or box with rounded corners."""
        q = rpoly([(-w / 2, z - h / 2, .006), (w / 2, z - h / 2, .006), (w / 2, z + h / 2, .006), (-w / 2, z + h / 2, .006)], 3); s.sweep(path, q, st, up=up, caps=caps, scale=scale)
    def tube(s, path, r, st, k=12, closed=False, caps=True, scale=None, key=None, n=None):
        p = spline(path, n, closed) if n else A(path, float); a = np.arange(k) / k * 2 * math.pi; d = np.ptp(p, axis=0); up = np.eye(3)[int(np.argmin(d))]
        s.sweep(p, np.stack([np.cos(a), np.sin(a)], 1) * r, st, up=up, closed=closed, caps=caps and not closed, scale=scale, key=key)
    def lathe(s, prof, c, M, st, k=48, arc=None, key=None):
        """prof: (radius, height) with None where the shading breaks; turned about M's Z axis at c."""
        runs = [[]]; M = np.eye(3) if M is None else A(M)
        for p in prof:
            if p is None: runs.append(runs[-1][-1:])
            else: runs[-1].append(p)
        a = np.linspace(0, 2 * math.pi, k + 1) if arc is None else np.linspace(arc[0], arc[1], k + 1)
        for ri, r in enumerate(runs):
            r = A(r, float)
            if len(r) < 2: continue
            G = np.stack([r[None, :, 0] * np.cos(a)[:, None], r[None, :, 0] * np.sin(a)[:, None], np.tile(r[:, 1], (k + 1, 1))], 2); d = np.diff(r, axis=0); d = unit(d); t = np.vstack([d[:1], d[1:] + d[:-1], d[-1:]]); nn = unit(np.stack([t[:, 1], -t[:, 0]], 1))
            N = np.stack([nn[None, :, 0] * np.cos(a)[:, None], nn[None, :, 0] * np.sin(a)[:, None], np.tile(nn[:, 1], (k + 1, 1))], 2); uv = None
            if np.ptp(r[:, 1]) < .5 * np.ptp(r[:, 0]): uv = G[:, :, :2] * 1.
            s.grid(G @ M.T + A(c, float), st, N=N @ M.T, uv=uv, key=key and f'{key}_{ri}')
    def bolt(s, c, d=(0, 0, 1), r=.007, h=.006, st='iron', stud=False, washer=True):
        """Hexagon head with washer."""
        M = aim(A(d, float), (0, 0, 1) if abs(d[2]) < .9 else (0, 1, 0)); old = s.key; s.key = f'bolt_{st}'
        if washer: s.lathe([(r * 1.7, 0), (r * 1.7, r * .25), None, (r * 1.7, r * .25), (0, r * .25)], c, M, st, k=14)
        a = np.arange(7) * math.pi / 3; q = np.stack([np.cos(a), np.sin(a)], 1) * r * 1.12
        for i in range(6): n = A([math.cos(a[i] + math.pi / 6), math.sin(a[i] + math.pi / 6), 0]); V = A([(*q[i], 0), (*q[i + 1], 0), (*q[i + 1], h), (*q[i], h)]); s.add(V @ M.T + A(c), np.tile(n, (4, 1)) @ M.T, [(0, 0), (r, 0), (r, h), (0, h)], [(0, 1, 2), (0, 2, 3)], st)
        s.lathe([(r * 1.1, h * .92), (r * .8, h * 1.1), (0, h * 1.12)], c, M, st, k=12)
        if stud: s.lathe([(r * .55, h), (r * .55, h * 2), None, (r * .55, h * 2), (0, h * 2.1)], c, M, st, k=8)
        s.key = old
    def box(s, c, size, st, b=.004, M=None, taper=None, key=None):
        """Box with rounded edges and corners."""
        h = A(size, float) / 2; b = min(b, h.min() * .95); M = np.eye(3) if M is None else A(M)
        for ax in range(3):
            i, j = (ax + 1) % 3, (ax + 2) % 3
            def line(hh): e = hh - b; return np.array([-e - b, -e - .4142 * b, -e, e, e + .4142 * b, e + b])
            u, w = line(h[i]), line(h[j]); U, W = np.meshgrid(u, w, indexing='ij')
            for sg in (1, -1):
                B = np.zeros(U.shape + (3,)); B[..., i] = U; B[..., j] = W; B[..., ax] = sg * h[ax]; I = np.clip(B, -(h - b), h - b); n = unit(B - I); P = I + n * b
                if taper: P = P.copy(); f = (P[..., 2] / h[2] + 1) / 2; P[..., 0] *= 1 + (taper[0] - 1) * f; P[..., 1] *= 1 + (taper[1] - 1) * f
                s.grid(P @ M.T + A(c, float), st, N=n @ M.T, uv=np.stack([U + h[i], W + h[j]], 2), key=key and key + f'{ax}')
    def cushion(s, c, size, r, st, M=None, puff=.012, pleats=None, pd=.008, lines=(), res=.012, sag=.0, seed=1, top=2, bend=None, welt=None):
        """Upholstery: rounded, padded box. pleats: number of channels across x on the face `top` and the front; lines: seams at x."""
        h = A(size, float) / 2; r = min(r, h.min() * .98); M = np.eye(3) if M is None else A(M)
        def line(hh, rs): e = hh - r; m = max(3, int(2 * e / rs)); t = np.tan(np.linspace(0, math.pi / 4, 6)) * r; return np.concatenate([-e - t[::-1], np.linspace(-e, e, m)[1:-1], e + t])
        for ax in range(3):
            i, j = (ax + 1) % 3, (ax + 2) % 3; u, w = line(h[i], res), line(h[j], res); U, W = np.meshgrid(u, w, indexing='ij')
            for sg in (1, -1):
                B = np.zeros(U.shape + (3,)); B[..., i] = U; B[..., j] = W; B[..., ax] = sg * h[ax]; I = np.clip(B, -(h - r), h - r); n = unit(B - I); P = I + n * r; q = np.abs(P) / h; f = np.ones(U.shape); d = 0
                for o in range(3):
                    if o != ax: f = f * (1 - np.clip(q[..., o], 0, 1) ** 2.5)
                d = f * puff + f * sag * noise1(P[..., 0] * 9 + P[..., 1] * 5 + P[..., 2] * 7, seed) - f * abs(sag) * .5
                if pleats and (ax != 0):
                    ph = (P[..., 0] / (2 * h[0] * .93) + .5) * pleats; e = np.abs(ph - np.round(ph)) * (2 * h[0] * .93) / pleats; on = (np.round(ph) >= 0) & (np.round(ph) <= pleats); edge = np.clip((1 - q[..., 3 - ax if ax else 1]) / .10, 0, 1) if ax == top else np.clip((h[top] * .55 + P[..., top] * np.sign(1)) / .03, 0, 1)
                    d = d - np.where(on, np.exp(-(e / .0055) ** 2) * pd + np.exp(-(e / .02) ** 2) * pd * .5, 0) * edge
                P = P + n * np.expand_dims(d, 2) if np.ndim(d) else P
                if bend: P = bend(P)
                s.grid(P @ M.T + A(c, float), st, out=A(c, float), uv=np.stack([U, W], 2))
        if welt: # piping round the top face
            a, b = [o for o in range(3) if o != top]; q = rpoly([(-h[a], -h[b], r * 1.2), (h[a], -h[b], r * 1.2), (h[a], h[b], r * 1.2), (-h[a], h[b], r * 1.2)], 5); q = dense(q, .03); V = np.zeros((len(q), 3)); V[:, a] = q[:, 0] * .985; V[:, b] = q[:, 1] * .985; V[:, top] = h[top] - r * .42
            if bend: V = bend(V)
            V = V @ M.T + A(c, float); s.tube(np.vstack([V, V[:1]]), .005, welt, k=6, closed=True)
    def quad(s, P, st, out=None, size=None, key=None):
        P = A(P, float); n = np.cross(P[1] - P[0], P[3] - P[0])
        if out is not None and n @ A(out, float) < 0: n = -n
        w, h = size or (np.linalg.norm(P[1] - P[0]), np.linalg.norm(P[3] - P[0])); s.add(P, np.tile(n, (4, 1)), [(0, 0), (w, 0), (w, h), (0, h)], [(0, 1, 2), (0, 2, 3)], st, key)
    def tris(s): return sum(len(c.T) for c in s.chunks)
