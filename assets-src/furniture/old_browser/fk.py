"""Furniture kit. Parts are described in metres; every surface owns a rectangle ("island") measured in metres, all islands are packed
into one atlas and painted per texel by the material functions in fmat.py, then aged with Cycles bakes (occlusion, up-facing dust, foot grime).
The same builder runs three times, at falling detail, to make the LODs, so they share the atlas. Axes: Z up, front faces -Y."""
import bpy, math, os, json, zlib, contextlib
import numpy as np
from mathutils import Matrix, Vector, geometry
import kit, fmat
ROOT = kit.ROOT; AREA = 'furniture'
ASSETS = {}
def asset(name, tags='', notes='', **opt):
    def d(f): ASSETS[name] = (f, tags.split(), notes, opt); return f
    return d

class S: pass
def _begin(lv):
    S.lv = lv; S.parts = []; S.isl = {}; S.order = []; S.n = 0; S.mats = [Matrix()]; S.nodes = {'body': (0, 0, 0)}; S.node = 'body'; S.share = None; S.tex = 1.; S.cols = []; S.anch = {}

# ---------- transforms and grouping
@contextlib.contextmanager
def at(x=0, y=0, z=0, rx=0, ry=0, rz=0, s=1):
    """Child frame. Angles in degrees, applied X then Y then Z. s may be a triple (use negatives to mirror)."""
    r = math.radians; m = Matrix.Translation((x, y, z)) @ Matrix.Rotation(r(rz), 4, 'Z') @ Matrix.Rotation(r(ry), 4, 'Y') @ Matrix.Rotation(r(rx), 4, 'X')
    if s != 1: m = m @ Matrix.Diagonal((*(s if isinstance(s, tuple) else (s, s, s)), 1))
    S.mats.append(S.mats[-1] @ m)
    try: yield
    finally: S.mats.pop()
@contextlib.contextmanager
def share(key):
    """Every block entered with the same key reuses the same texture area (chair legs, bars, cans)."""
    old = S.share; S.share = [key, 0]
    try: yield
    finally: S.share = old
@contextlib.contextmanager
def node(name, pivot=(0, 0, 0)):
    """Separate object in the GLB, origin at pivot (asset space)."""
    S.nodes[name] = pivot; old = S.node; S.node = name
    try: yield
    finally: S.node = old
@contextlib.contextmanager
def tex(k):
    """Texture density multiplier for hidden or plain parts."""
    old = S.tex; S.tex = k
    try: yield
    finally: S.tex = old
def anchor(name, *p): S.anch['anchor_' + name] = p
def col(sx, sy, sz, x=0, y=0, z=0): S.cols.append((sx, sy, sz, x, y, z))
def _key():
    if S.share: S.share[1] += 1; return (S.share[0], S.share[1])
    S.n += 1; return ('_', S.n)
def _island(key, w, h, mat, gv=False, edge=None, paint=None, scale=1.):
    if key not in S.isl:
        S.isl[key] = dict(w=max(w, .002), h=max(h, .002), mat=mat, gv=gv, edge=edge, paint=paint, tex=S.tex * scale, seed=zlib.crc32(repr(key).encode()) & 0xffff)
    return key
def _emit(key, V, N, UV, F, mat, isl):
    """isl: island key per vertex, or one key."""
    m = S.mats[-1]; V = np.array(V, float); N = np.array(N, float); A = np.array(m.to_3x3()); W = V @ A.T + np.array(m.translation)
    n = N @ np.linalg.inv(A); n /= np.maximum(np.linalg.norm(n, axis=1, keepdims=True), 1e-9)
    G = []
    for f in F:
        p = W[list(f)]; g = np.cross(p[1] - p[0], p[2] - p[0])
        if len(f) > 3: g = np.cross(p[2] - p[0], p[3] - p[1])
        if np.linalg.norm(g) < 1e-10: continue
        G.append(tuple(f) if g @ n[list(f)].sum(0) >= 0 else tuple(reversed(f)))
    if not isinstance(isl, list): isl = [isl] * len(V)
    d = np.linalg.norm(W.max(0) - W.min(0)) if len(W) else 0
    S.parts.append(dict(V=W, N=n, UV=np.array(UV, float), F=G, mat=mat, isl=isl, node=S.node, diag=d, tris=sum(len(f) - 2 for f in G)))
def _segs(n, lo=5): return max(lo, int(round(n * (1, .6, .4)[S.lv])))
def _dp(P, tol):
    """Douglas-Peucker: indices to keep."""
    P = np.array(P, float)
    def r(a, b):
        if b <= a + 1: return []
        d = P[b] - P[a]; L = np.linalg.norm(d); q = P[a + 1:b] - P[a]
        e = np.linalg.norm(q, axis=1) if L < 1e-9 else np.linalg.norm(q - np.outer(q @ d / L / L, d), axis=1)
        i = int(e.argmax())
        return [] if e[i] < tol else r(a, a + 1 + i) + [a + 1 + i] + r(a + 1 + i, b)
    return [0] + r(0, len(P) - 1) + [len(P) - 1]
_tol = lambda: (0, .006, .025)[S.lv]

# ---------- primitives
_FACES = {'f': (1, -1, (0, 1), (2, 1)), 'k': (1, 1, (0, -1), (2, 1)), 'r': (0, 1, (1, 1), (2, 1)), 'l': (0, -1, (1, -1), (2, 1)), 't': (2, 1, (0, 1), (1, 1)), 'b': (2, -1, (0, 1), (1, -1))}
def box(mat, size, pos=(0, 0, 0), b=.004, skip='', rot=None, paint=None, uniq=False, center=False):
    """Chamfered box. pos: centre in x and y, BOTTOM in z (centre if center). skip: faces left out, letters f k l r t b (front, back, left, right, top, bottom).
    paint: {'f': [art, ...]}. Opposite faces share texture unless painted or uniq."""
    key = _key(); h = [s / 2 for s in size]; b = min(b, min(h) * .7) if S.lv == 0 else 0; paint = paint or {}
    has = {f for f in _FACES if f not in skip}; ax = {(a, s): f for f, (a, s, _, _) in _FACES.items()}
    V, N, UV, F, I = [], [], [], [], []; idx = {}
    def isl(f):
        a, s, (r, rs), (u, us) = _FACES[f]; w, hh = size[r], size[u]
        k = (key, f if (uniq or f in paint or any(g in paint for g in _FACES if _FACES[g][0] == a)) else 'xyz'[a])
        return _island(k, w, hh, mat, gv=hh > w, edge='rect', paint=paint.get(f))
    def uv(f, p): a, s, (r, rs), (u, us) = _FACES[f]; return (p[r] * rs + h[r], p[u] * us + h[u])
    def corner(f, sg):  # vertex of face f at corner sign triple
        a = _FACES[f][0]; p = [0, 0, 0]
        for k in range(3): p[k] = sg[k] * (h[k] - (0 if k == a or ax[(k, sg[k])] not in has else b))
        return p
    def add(f, p, n): V.append(p); N.append(n); UV.append(uv(f, p)); I.append(isl(f)); return len(V) - 1
    nr = {f: [(_FACES[f][1] if k == _FACES[f][0] else 0) for k in range(3)] for f in _FACES}
    for f in has:
        a, s, (r, _), (u, _) = _FACES[f]; q = []
        for sr, su in ((-1, -1), (1, -1), (1, 1), (-1, 1)):
            sg = [0, 0, 0]; sg[a] = s; sg[r] = sr; sg[u] = su; q.append(add(f, corner(f, sg), nr[f]))
        F.append(q)
    if b:
        for a in range(3):
            for c in range(a + 1, 3):
                k = 3 - a - c
                for sa in (-1, 1):
                    for sc in (-1, 1):
                        A, B = ax[(a, sa)], ax[(c, sc)]
                        if A not in has or B not in has: continue
                        q = []
                        for f, sk in ((A, -1), (A, 1), (B, 1), (B, -1)):
                            sg = [0, 0, 0]; sg[a] = sa; sg[c] = sc; sg[k] = sk; q.append(add(A, corner(f, sg), nr[f]))
                        F.append(q)
        for sx in (-1, 1):
            for sy in (-1, 1):
                for sz in (-1, 1):
                    fs = [ax[(0, sx)], ax[(1, sy)], ax[(2, sz)]]
                    if all(f in has for f in fs): F.append([add(fs[0], corner(f, (sx, sy, sz)), nr[f]) for f in fs])
    c = (0, 0, 0) if center else (0, 0, h[2])
    with at(pos[0], pos[1], pos[2] + c[2], *(rot or (0, 0, 0))): _emit(key, V, N, UV, F, mat, I)

def _strip(P, crease, closed=False):
    """Splits a 2D polyline into (point, normal, arclength) runs, hard at corners sharper than crease degrees. Normal is to the right of travel."""
    P = [np.array(p, float) for p in P]; n = len(P); segs = []
    pairs = [(i, (i + 1) % n) for i in range(n if closed else n - 1)]; L = 0; info = []
    for i, j in pairs:
        d = P[j] - P[i]; l = np.linalg.norm(d); d = d / max(l, 1e-9); info.append((i, j, np.array([d[1], -d[0]]), L, L + l)); L += l
    m = len(info); cr = math.cos(math.radians(crease))
    for q, (i, j, nn, a, b) in enumerate(info):
        def blend(o):
            if o is None: return nn
            v = info[o][2]
            if v @ nn < cr: return nn
            s = v + nn; return s / np.linalg.norm(s)
        p = q - 1 if q else (m - 1 if closed else None); x = q + 1 if q < m - 1 else (0 if closed else None)
        segs.append((P[i], P[j], blend(p), blend(x), a, b))
    return segs, L

def lathe(mat, prof, pos=(0, 0, 0), segs=16, crease=38, arc=360, start=0, paint=None, gv=True, rot=None, lo=5):
    """Turned shape: prof = [(r, z), ...] listed so that the outside is on the right of travel when going UP (bottom to top)."""
    key = _key(); pr = np.array(prof, float); full = arc == 360
    L = [0]
    for i in range(1, len(pr)): L.append(L[-1] + np.linalg.norm(pr[i] - pr[i - 1]))
    w = max(pr[:, 0]) * math.radians(arc); I = _island((key, 0), w, L[-1], mat, gv=gv, edge=('lines', _hard(pr, L)), paint=paint)
    keep = _dp(pr, _tol()) if S.lv else range(len(pr)); q = [pr[i] for i in keep]; l0 = [L[i] for i in keep]
    st, _ = _strip(q, crease if S.lv < 2 else 60); n = _segs(segs, lo if S.lv < 2 else min(lo, 4)); V, N, UV, F = [], [], [], []
    for k, (a, b, na, nb, _, _) in enumerate(st):
        o = len(V)
        for i in range(n + 1):
            t = math.radians(start + arc * i / n); c, s = math.cos(t), math.sin(t)
            for p, m, l in ((a, na, l0[k]), (b, nb, l0[k + 1])): V.append((p[0] * c, p[0] * s, p[1])); N.append((m[0] * c, m[0] * s, m[1])); UV.append((w * i / n, l))
        for i in range(n):
            e = o + i * 2
            if a[0] < 1e-6: F.append((e, e + 3, e + 1))
            elif b[0] < 1e-6: F.append((e, e + 2, e + 1))
            else: F.append((e, e + 2, e + 3, e + 1))
    # winding is corrected from the normals in _emit
    with at(*pos, *(rot or (0, 0, 0))): _emit(key, V, N, UV, F, mat, I)
def _hard(pr, L):
    out = []
    for i in range(1, len(pr) - 1):
        a = pr[i] - pr[i - 1]; b = pr[i + 1] - pr[i]; c = a[0] * b[1] - a[1] * b[0]
        if c > 0 and math.atan2(c, a @ b) > .6 and pr[i][0] > .004: out.append(L[i])
    return out
def cyl(mat, r, h, pos=(0, 0, 0), segs=16, b=.002, r2=None, rot=None, paint=None, top=True, bottom=False, gv=True, lo=5):
    r2 = r if r2 is None else r2; b = min(b, h * .3, r2 * .5)
    pr = ([(0, 0)] if bottom else []) + ([(r - b, 0), (r, b)] if bottom else [(r, 0)]) + [(r2, h - b), (r2 - b, h)] + ([(0, h)] if top else [])
    lathe(mat, pr, pos, segs, rot=rot, paint=paint, gv=gv, crease=50, lo=lo)
def disc(mat, r, pos=(0, 0, 0), segs=20, paint=None, rot=None, ry=None):
    """Flat round face looking up, planar texture."""
    key = _key(); ry = ry or r; I = _island((key, 0), 2 * r, 2 * ry, mat, paint=paint); n = _segs(segs, 6)
    V = [(r * math.cos(2 * math.pi * i / n), ry * math.sin(2 * math.pi * i / n), 0) for i in range(n)]
    F = [(0, i, i + 1) for i in range(1, n - 1)]
    with at(*pos, *(rot or (0, 0, 0))): _emit(key, V, [(0, 0, 1)] * n, [(v[0] + r, v[1] + ry) for v in V], F, mat, I)
def ball(mat, r, pos=(0, 0, 0), segs=10, sz=1., rings=6):
    lathe(mat, [(r * math.sin(math.pi * i / rings) if 0 < i < rings else 0, -r * sz * math.cos(math.pi * i / rings)) for i in range(rings + 1)], pos, segs, crease=80)

def catmull(P, k=4, closed=False):
    P = [np.array(p, float) for p in P]; n = len(P); out = []
    g = (lambda i: P[i % n]) if closed else (lambda i: P[min(max(i, 0), n - 1)])
    for i in range(n if closed else n - 1):
        a, b, c, d = g(i - 1), g(i), g(i + 1), g(i + 2)
        for j in range(k):
            t = j / k; out.append(.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3))
    if not closed: out.append(P[-1])
    return out
def arc(cx, cy, r, a0, a1, n=8): return [(cx + r * math.cos(math.radians(a0 + (a1 - a0) * i / n)), cy + r * math.sin(math.radians(a0 + (a1 - a0) * i / n))) for i in range(n + 1)]
def tube(mat, path, r, segs=8, closed=False, caps=True, smooth=0, flat=1., rot0=0, lo=3):
    """Round bar along 3D points. r: number or one per point. flat < 1 squashes the section. segs=4 with rot0=45 gives square bar."""
    key = _key()
    if smooth:
        if not np.isscalar(r): r = [float(x[0]) for x in catmull([(x,) for x in r], smooth, closed)]
        path = catmull(path, smooth, closed)
    P = np.array(path, float); n = len(P); R = np.full(n, r, float) if np.isscalar(r) else np.array(r, float)
    if closed: P = np.vstack([P, P[:1]]); R = np.append(R, R[0]); n += 1
    L = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(P, axis=0), axis=1))]); w = 2 * math.pi * R.max()
    I = _island((key, 0), L[-1], w, mat)
    if S.lv: k = _dp(P, _tol() * .8) if not closed else sorted(set(list(range(0, n, 2 if S.lv == 1 else 4)) + [n - 1])); P, R, L = P[k], R[k], L[k]; n = len(P)
    sg = segs if segs <= 4 else _segs(segs, lo); T = np.gradient(P, axis=0); T /= np.maximum(np.linalg.norm(T, axis=1, keepdims=True), 1e-9)
    if closed: T[0] = T[-1] = (T[0] + T[-1]) / np.linalg.norm(T[0] + T[-1])
    ref = np.array([0, 0, 1.]) if abs(T[0][2]) < .9 else np.array([0, 1., 0]); u = np.cross(ref, T[0]); u /= np.linalg.norm(u); V, N, UV, F = [], [], [], []
    hard = segs <= 4
    for i in range(n):
        u = u - T[i] * (u @ T[i]); u /= np.linalg.norm(u); v = np.cross(T[i], u)
        for j in range(sg + 1):
            t = 2 * math.pi * j / sg + math.radians(rot0); d = u * math.cos(t) + v * math.sin(t) * flat
            V.append(P[i] + d * R[i]); N.append(u * math.cos(t) * flat + v * math.sin(t)); UV.append((L[i], w * j / sg))
    for i in range(n - 1):
        for j in range(sg): a = i * (sg + 1) + j; F.append((a, a + sg + 1, a + sg + 2, a + 1))
    if hard:  # flat sides
        V2, N2, U2, F2 = [], [], [], []
        for f in F:
            p = [V[i] for i in f]; g = np.cross(p[2] - p[0], p[3] - p[1]); g /= max(np.linalg.norm(g), 1e-9); o = len(V2)
            if g @ sum(N[i] for i in f) < 0: g = -g
            V2 += p; N2 += [g] * 4; U2 += [UV[i] for i in f]; F2.append((o, o + 1, o + 2, o + 3))
        V, N, UV, F = V2, N2, U2, F2
    if caps and not closed:
        for i, s in ((0, -1), (n - 1, 1)):
            o = len(V); b = (sg + 1) * i if not hard else None
            ring = [V[b + j] for j in range(sg)] if not hard else [V[(0 if s < 0 else (n - 2) * sg) * 4 + j * 4 + (0 if s < 0 else 1)] for j in range(sg)]
            V += ring; N += [T[i] * s] * sg; UV += [(L[i], w * j / sg) for j in range(sg)]; F.append(tuple(range(o, o + sg)))
    _emit(key, V, N, UV, F, mat, I)

def extrude(mat, poly, length, axis='x', pos=(0, 0, 0), crease=30, caps='both', closed=True, rot=None, paint=None):
    """Prism of a 2D outline, centred on its length. axis x: poly is (y, z); y: (x, z); z: (x, y). closed=False makes an open moulding strip
    (outside on the right of travel). caps: both | none."""
    key = _key(); P = np.array(poly, float)
    if closed and sum(P[i - 1][0] * P[i][1] - P[i][0] * P[i - 1][1] for i in range(len(P))) < 0: P = P[::-1]
    Q = P
    if S.lv: Q = P[_dp(np.vstack([P, P[:1]]), _tol())[:-1]] if closed else P[_dp(P, _tol())]
    if len(Q) < 3 and closed: Q = P
    _, L0 = _strip(P, crease, closed); st, L1 = _strip(Q, crease, closed); I = _island((key, 0), length, L0, mat, edge=('lines', []))
    m3 = {'x': lambda a, b, l: (l, a, b), 'y': lambda a, b, l: (a, l, b), 'z': lambda a, b, l: (a, b, l)}[axis]; V, N, UV, F, IS = [], [], [], [], []
    for a, b, na, nb, la, lb in st:
        o = len(V)
        for l in (-length / 2, length / 2):
            for p, n, q in ((a, na, la), (b, nb, lb)): V.append(m3(*p, l)); N.append(m3(*n, 0)); UV.append((l + length / 2, q * L0 / L1)); IS.append(I)
        F.append((o, o + 1, o + 3, o + 2))
    if closed and caps == 'both':
        lo = P.min(0); d = P.max(0) - lo; J = _island((key, 1), d[0], d[1], mat, gv=d[1] > d[0], paint=paint)
        T = geometry.tessellate_polygon([[Vector((*p, 0)) for p in Q]])
        for s in (-1, 1):
            o = len(V)
            for p in Q: V.append(m3(*p, s * length / 2)); N.append(m3(0, 0, s)); UV.append(tuple(p - lo)); IS.append(J)
            F += [tuple(o + i for i in t) for t in T]
    with at(*pos, *(rot or (0, 0, 0))): _emit(key, V, N, UV, F, mat, IS)

def panel(mat, w, h, rings, pos=(0, 0, 0), rot=None, paint=None, fill=True, frame=None):
    """Joinery in one skin: nested rectangles in the XZ plane facing -Y, pos = bottom centre. rings = [(inset, depth), ...], depth goes back into the piece."""
    key = _key(); m = mat.framed(frame if frame is not None else 0) if frame is not None and hasattr(mat, 'framed') else mat
    I = _island((key, 0), w, h, m, gv=h > w, edge='rect', paint=paint)
    if S.lv: rings = [rings[0], rings[-1]] if S.lv == 2 or len(rings) < 4 else [rings[0]] + rings[len(rings) // 2:len(rings) // 2 + 1] + [rings[-1]]
    V, N, UV, F = [], [], [], []
    R = [[(-w / 2 + i, d, i), (w / 2 - i, d, i), (w / 2 - i, d, h - i), (-w / 2 + i, d, h - i)] for i, d in rings]
    def q(ps):
        g = np.cross(np.subtract(ps[1], ps[0]), np.subtract(ps[2], ps[0])); l = np.linalg.norm(g)
        if l < 1e-10: return
        g = g / l; g = -g if g[1] > 1e-6 else g; o = len(V); V.extend(ps); N.extend([g] * 4); UV.extend([(p[0] + w / 2, p[2]) for p in ps]); F.append((o, o + 1, o + 2, o + 3))
    for a, b in zip(R, R[1:]):
        for i in range(4): j = (i + 1) % 4; q([a[i], a[j], b[j], b[i]])
    if fill: q(R[-1])
    with at(*pos, *(rot or (0, 0, 0))): _emit(key, V, N, UV, F, m, I)
RAISED = lambda st, t=.0: [(0, t), (st, t), (st + .006, t + .008), (st + .012, t + .008), (st + .035, t + .002)]  # raised-and-fielded door panel
FLAT = lambda st, t=.0: [(0, t), (st, t), (st + .005, t + .008)]
LIP = lambda t=.0: [(0, t + .006), (.006, t)]  # lipped drawer front

def quad(mat, w, h, pos=(0, 0, 0), rot=None, paint=None, two=False):
    """Card facing -Y, pos = bottom centre."""
    key = _key(); I = _island((key, 0), w, h, mat, gv=h > w, paint=paint); V = [(-w / 2, 0, 0), (w / 2, 0, 0), (w / 2, 0, h), (-w / 2, 0, h)]; uv = [(v[0] + w / 2, v[2]) for v in V]
    with at(*pos, *(rot or (0, 0, 0))):
        if two: _emit(key, V + V, [(0, -1, 0)] * 4 + [(0, 1, 0)] * 4, uv * 2, [(0, 1, 2, 3), (4, 5, 6, 7)], mat, I)
        else: _emit(key, V, [(0, -1, 0)] * 4, uv, [(0, 1, 2, 3)], mat, I)
def surf(mat, fn, nu, nv, w, h, pos=(0, 0, 0), rot=None, paint=None, flip=False, closed=False, gv=False):
    """Grid surface fn(u, v) -> (x, y, z) for u, v in 0..1; w, h: approximate size in metres for the texture."""
    key = _key(); I = _island((key, 0), w, h, mat, paint=paint, gv=gv); k = (1, .6, .35)[S.lv]; nu = max(2 if not closed else 5, round(nu * k)); nv = max(1, round(nv * k))
    P = np.array([[fn(i / nu, j / nv) for j in range(nv + 1)] for i in range(nu + 1)], float); e = 1e-3
    V, N, UV, F = [], [], [], []
    for i in range(nu + 1):
        for j in range(nv + 1):
            u, v = i / nu, j / nv; a, b = max(u - e, 0) if not closed else u - e, min(u + e, 1) if not closed else u + e; c, d = max(v - e, 0), min(v + e, 1)
            g = np.cross(np.subtract(fn(b, v), fn(a, v)), np.subtract(fn(u, d), fn(u, c)))
            if np.linalg.norm(g) < 1e-12:
                v2 = min(max(v, .02), .98); u2 = min(max(u, .02), .98); g = np.cross(np.subtract(fn(u2 + e, v2), fn(u2 - e, v2)), np.subtract(fn(u2, v2 + e), fn(u2, v2 - e)))
            g = g / max(np.linalg.norm(g), 1e-12) * (-1 if flip else 1); V.append(P[i, j]); N.append(g); UV.append((u * w, v * h))
    for i in range(nu):
        for j in range(nv): a = i * (nv + 1) + j; F.append((a, a + nv + 1, a + nv + 2, a + 1))
    with at(*pos, *(rot or (0, 0, 0))): _emit(key, V, N, UV, F, mat, I)
def loft(mat, sx, sy, rings, rc=.05, pos=(0, 0, 0), rot=None, cs=3, crease=45, cap=True, paint=None, outline=None, flip=False):
    """Stack of rounded rectangles: rings = [(inset, z), ...] from the bottom outside to the top middle (cushions) or down inside (basins). Closed with a face if cap."""
    key = _key(); cs = max(1, round(cs * (1, .6, .34)[S.lv]))
    if S.lv == 2 and len(rings) > 3: rings = [rings[0], rings[len(rings) // 2], rings[-1]]
    def ring(ins):
        if outline: return outline(ins, S.lv)
        hx, hy = sx / 2 - ins, sy / 2 - ins; r = max(min(rc - ins * .5, hx * .98, hy * .98), .002); o = []
        for cx, cy, a in ((hx - r, hy - r, 0), (-hx + r, hy - r, 90), (-hx + r, -hy + r, 180), (hx - r, -hy + r, 270)): o += arc(cx, cy, r, a, a + 90, cs)
        return o
    R = [ring(i) for i, _ in rings]; n = len(R[0]); out = [0.]
    st, L = _strip([(-i, z) for i, z in rings], crease); tot = L; ext = L
    mid = np.mean(R[0], 0); base = np.array(R[-1]); half = np.abs(base - mid).max(0); W, H = 2 * (half + ext + .002); I = _island((key, 0), W, H, mat, paint=paint)
    V, N, UV, F = [], [], [], []
    def tang(r, j): d = np.subtract(r[(j + 1) % n], r[j - 1]); d = d / max(np.linalg.norm(d), 1e-9); return np.array([d[1], -d[0]])
    fr = R[0]; nn = [tang(fr, j) for j in range(n)]
    def uv(j, l): d = base[j] - mid + nn[j] * (tot - l); return (d[0] + W / 2, d[1] + H / 2)
    for k, (a, b, na, nb, la, lb) in enumerate(st):
        o = len(V)
        for j in range(n):
            for r, m, l, z in ((R[k][j], na, la, rings[k][1]), (R[k + 1][j], nb, lb, rings[k + 1][1])): V.append((*r, z)); N.append((*(nn[j] * m[0]), m[1])); UV.append(uv(j, l))
        for j in range(n): e = o + 2 * j; g = o + 2 * ((j + 1) % n); F.append((e, g, g + 1, e + 1))
    if cap:
        o = len(V); z = rings[-1][1]; up = 1 if st[-1][3][1] >= -.2 else -1; c = np.mean(R[-1], 0)
        V.append((*c, z)); N.append((0, 0, up)); UV.append((W / 2 + c[0] - mid[0], H / 2 + c[1] - mid[1]))
        soft = abs(st[-1][3][1]) > .5
        for j in range(n): V.append((*R[-1][j], z)); m = st[-1][3]; N.append((*(nn[j] * m[0]), m[1]) if soft else (0, 0, up)); UV.append(uv(j, tot))
        F += [(o, o + 1 + j, o + 1 + (j + 1) % n) for j in range(n)]
    with at(*pos, *(rot or (0, 0, 0))): _emit(key, V, N, UV, F, mat, I)
def cushion(mat, sx, sy, sz, pos=(0, 0, 0), rc=.05, puff=.02, rot=None, cs=3, paint=None):
    r = min(sz * .42, .045); m = min(sx, sy) / 2
    loft(mat, sx, sy, [(r * .5, 0), (0, r * .7), (0, sz - r), (r * .35, sz - r * .3), (r * 1.2, sz), (m * .55, sz + puff)], rc, pos, rot, cs, crease=80, paint=paint)

# ---------- packing and texturing
def _pack(islands, size, d, pad=3):
    it = []
    for k, i in islands.items():
        q = d * i['tex']; w = min(max(i['w'] * q, 3), size - 2 * pad); h = min(max(i['h'] * q, 3), size - 2 * pad); w, h = int(math.ceil(w)), int(math.ceil(h)); rot = h > w
        it.append((k, h if rot else w, w if rot else h, rot))
    it.sort(key=lambda t: (-t[2], -t[1])); sky = [(0, 0, size)]; out = {}  # skyline packer
    for k, w, h, rot in it:
        w2, h2 = w + 2 * pad, h + 2 * pad; best = None
        for s in range(len(sky)):
            x = sky[s][0]
            if x + w2 > size: break
            y = 0; q = s
            while q < len(sky) and sky[q][0] < x + w2: y = max(y, sky[q][1]); q += 1
            if y + h2 <= size and (best is None or (y, x) < best): best = (y, x)
        if best is None: return None
        y, x = best; out[k] = (x + pad, y + pad, w, h, rot); new = []
        for sx, sy, sw in sky:
            e = sx + sw
            if e <= x or sx >= x + w2: new.append((sx, sy, sw)); continue
            if sx < x: new.append((sx, sy, x - sx))
            if e > x + w2: new.append((x + w2, sy, e - x - w2))
        new.append((x, y + h2, w2)); new.sort(); sky = new
    return out
def pack(islands, size):
    a = sum(i['w'] * i['h'] * i['tex'] ** 2 for i in islands.values()); lo, hi = 1., min(size / math.sqrt(a) * 1.3, 4000); best = None
    for _ in range(11):
        m = (lo + hi) / 2; p = _pack(islands, size, m)
        if p: best = (m, p); lo = m
        else: hi = m
    if not best: raise RuntimeError('cannot pack')
    return best

def _mesh(name, parts, place, size, mats, pivot=(0, 0, 0), offs=None):
    V, N, UV, F, M = [], [], [], [], []; names = []; piv = np.array(pivot)
    for p in parts:
        o = len(V); mn = p['mat'].flat or 'atlas'
        if mn not in names: names.append(mn)
        off = np.array(offs[p['node']]) if offs else 0; V.extend(p['V'] - piv + off); N.extend(p['N'])
        for q, (u, v) in zip(p['isl'], p['UV']):
            if q not in place: UV.append((0, 0)); continue
            i = S.isl[q]; x, y, w, h, rot = place[q]; a, b = min(max(u / i['w'], 0), 1), min(max(v / i['h'], 0), 1)
            if rot: a, b = 1 - b, a
            UV.append(((x + a * w) / size, (y + b * h) / size))
        F += [tuple(o + i for i in f) for f in p['F']]; M += [names.index(mn)] * len(p['F'])
    me = bpy.data.meshes.new(name); me.from_pydata([tuple(v) for v in V], [], F); me.update()
    for n in names: me.materials.append(mats[n] if mats else None)
    me.polygons.foreach_set('material_index', M); li = np.empty(len(me.loops), int); me.loops.foreach_get('vertex_index', li)
    ul = me.uv_layers.new(name='UVMap'); ul.data.foreach_set('uv', np.array(UV)[li].ravel()); me.shade_smooth(); me.normals_split_custom_set_from_vertices([tuple(n) for n in N])
    o = bpy.data.objects.new(name, me); bpy.context.collection.objects.link(o); return o

def _bakes(o, size, floor, mat, samples=24):
    s = bpy.context.scene; o.data.materials.clear(); o.data.materials.append(mat); fl = None
    if floor: fl = kit.mesh('fl', [(-40, -40, -.001), (40, -40, -.001), (40, 40, -.001), (-40, 40, -.001)], [(0, 1, 2, 3)])
    if s.world: s.world.light_settings.distance = .45
    img = bpy.data.images.new('bk', size, size, float_buffer=True); img.colorspace_settings.name = 'Non-Color'; n = mat.node_tree.nodes.new('ShaderNodeTexImage'); n.image = img; mat.node_tree.nodes.active = n
    out = []; kit.select([o]); s.render.bake.normal_space = 'OBJECT'
    for t, sm in (('AO', samples), ('NORMAL', 1), ('POSITION', 1)):
        s.cycles.samples = sm; bpy.ops.object.bake(type=t, margin=6); a = np.empty(size * size * 4, np.float32); img.pixels.foreach_get(a); out.append(a.reshape(size, size, 4)[..., :3].copy())
    if fl: bpy.data.objects.remove(fl)
    return out[0][..., 0], out[1][..., 2] * 2 - 1, out[2][..., 2]

def _image(name, a, data):
    s = a.shape[0]; img = bpy.data.images.new(name, s, s, alpha=False)
    if data: img.colorspace_settings.name = 'Non-Color'
    b = np.ones((s, s, 4), np.float32); b[..., :3] = a; img.pixels.foreach_set(b.ravel()); f = os.path.join(ROOT, '.tmp', 'bake', AREA, name + '.png'); os.makedirs(os.path.dirname(f), exist_ok=True)
    img.filepath_raw = f; img.file_format = 'PNG'; img.save(); return img

def build(name, views=((-.7, -1.6, .55),), do_preview=True, quick=False):
    fn, tags, notes, opt = ASSETS[name]; kit.reset(); fmat.GRIME = opt.get('grime', 1.)
    lods = []
    for lv in (0, 1, 2):
        _begin(lv); fn(); st = {k: v for k, v in S.__dict__.items() if not k.startswith('_')}; lods.append((S.parts, S.isl, S.nodes, S.cols, S.anch))
    parts, isl, nodes, cols, anch = lods[0]; S.isl = isl; used = {q for p in parts if not p['mat'].flat for q in p['isl']}; I = {k: v for k, v in isl.items() if k in used}
    size = opt.get('size', 1024); d, place = pack(I, size)
    if size == 1024 and d > 2300: size = 512; d, place = pack(I, size)
    n0 = sum(p['tris'] for p in parts); off = {n: (0, -30. * i, 0) if i else (0, 0, 0) for i, n in enumerate(nodes)}
    pm = kit.material('bk', (.8, .8, .8)); at_parts = [p for p in parts if not p['mat'].flat]; bo = _mesh('bake', at_parts, place, size, None, offs=off)
    bs = 512; ao, nz, pz = _bakes(bo, bs, opt.get('floor', True), pm); bpy.data.objects.remove(bo)
    C, O, NM = fmat.compose(I, place, size, d, ao, nz, pz, dust=opt.get('dust', 1.), foot=opt.get('floor', True))
    m = bpy.data.materials.new('furniture_' + name); m.use_nodes = True; nt = m.node_tree; b = kit.principled(m)
    def tx(im): n = nt.nodes.new('ShaderNodeTexImage'); n.image = im; return n
    osz = O[::2, ::2] if size > 512 else O
    nt.links.new(tx(_image(name + '_color', C, False)).outputs[0], b.inputs['Base Color']); t = tx(_image(name + '_orm', osz, True)); sp = nt.nodes.new('ShaderNodeSeparateColor'); nt.links.new(t.outputs[0], sp.inputs[0])
    nt.links.new(sp.outputs[1], b.inputs['Roughness']); nt.links.new(sp.outputs[2], b.inputs['Metallic'])
    nmn = nt.nodes.new('ShaderNodeNormalMap'); nt.links.new(tx(_image(name + '_normal', NM, True)).outputs[0], nmn.inputs['Color']); nt.links.new(nmn.outputs[0], b.inputs['Normal'])
    g = bpy.data.node_groups.get('glTF Material Output') or bpy.data.node_groups.new('glTF Material Output', 'ShaderNodeTree')
    if not g.interface.items_tree: g.interface.new_socket('Occlusion', in_out='INPUT', socket_type='NodeSocketFloat'); g.nodes.new('NodeGroupInput')
    gn = nt.nodes.new('ShaderNodeGroup'); gn.node_tree = g; nt.links.new(sp.outputs[0], gn.inputs[0])
    mats = {'atlas': m}
    for p in parts:
        if p['mat'].flat and p['mat'].flat not in mats: mats[p['mat'].flat] = p['mat'].make()
    root = bpy.data.objects.new(name, None); bpy.context.collection.objects.link(root); objs = [root]
    for n, piv in nodes.items():
        ps = [p for p in parts if p['node'] == n]
        if not ps: continue
        o = _mesh(n, ps, place, size, mats, piv); o.location = piv; o.parent = root; objs.append(o)
    for n, p in anch.items(): o = bpy.data.objects.new(n, None); o.location = p; o.parent = root; bpy.context.collection.objects.link(o); objs.append(o)
    allv = np.vstack([p['V'] for p in parts]); lo, hi = allv.min(0), allv.max(0); dims = hi - lo
    if do_preview:
        for i, v in enumerate(views): kit.preview(f'furn_{name}' + ('' if len(views) == 1 else chr(97 + i)), size=(720, 540), views=(v,), samples=16)
    cnt = [n0]
    for lv, ratio in ((1, .32), (2, .075)):
        ps, budget = lods[lv][0], max(n0 * ratio, 60 if lv == 1 else 36); ps = [p for p in ps if p['tris']]; score = lambda p: p['diag'] * min(1, .15 + np.ptp(p['V'], 0).min() / .05)
        ps.sort(key=score, reverse=True); t = 0; keep = []
        for p in ps:
            if t + p['tris'] <= budget * 1.05 or not keep: keep.append(p); t += p['tris']
        objs.append(_mesh(f'{name}_LOD{lv}', keep, place, size, mats)); cnt.append(t)
    if not cols: cols = [(dims[0], dims[1], dims[2], (lo[0] + hi[0]) / 2, (lo[1] + hi[1]) / 2, lo[2])] if opt.get('col', True) else []
    for i, (sx, sy, sz, x, y, z) in enumerate(cols):
        v = [(x + a * sx / 2, y + b * sy / 2, z + c * sz) for a in (-1, 1) for b in (-1, 1) for c in (0, 1)]
        objs.append(kit.mesh(f'col_{i}', v, [(0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3)], None, smooth=False))
    f = kit.export(f'{AREA}/{name}', objs)
    cat = os.path.join(ROOT, 'public/assets', AREA, 'catalog.json'); L = json.load(open(cat)) if os.path.exists(cat) else []
    L = [e for e in L if e['name'] != name] + [dict(name=name, file=f'{AREA}/{name}', size=[round(float(x), 3) for x in (dims[0], dims[2], dims[1])], tris=n0, tags=tags, notes=notes + (f" Moving: {', '.join(k for k in nodes if k != 'body')}." if len(nodes) > 1 else ''))]
    json.dump(sorted(L, key=lambda e: e['name']), open(cat, 'w'), indent=1)
    print(f'ASSET {name} tris {cnt} px/m {d:.0f} atlas {size} dims {np.round(dims, 2)} {os.path.getsize(f) // 1024}KB', flush=True)
