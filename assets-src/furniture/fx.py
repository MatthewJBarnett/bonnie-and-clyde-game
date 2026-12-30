"""Furniture kit for Unreal: real geometry in metres, shared tileable surfaces (surf.py) mapped at true scale, printed matter from art.py.
Axes: Z up, front faces -Y. Each asset is written as SourceArt/furniture/<name>.glb whose images are external files in textures/.
COLOR_0.rgb multiplies base colour (grime, contact dirt, worn edges, tone per board); TEXCOORD_1 = (edge wear, grime) for a richer master material."""
import bpy, math, os, json, zlib, contextlib, struct, sys
import numpy as np
from mathutils import Matrix, Vector, geometry
import kit
ROOT = kit.ROOT; OUT = os.path.join(ROOT, 'unreal', 'BonnieClyde', 'SourceArt', 'furniture'); HERE = os.path.dirname(os.path.abspath(__file__))
MATS = json.load(open(os.path.join(OUT, 'materials.json'))); PRN = json.load(open(os.path.join(HERE, 'prints.json')))
FLAT = dict(glass=dict(color=(.80, .87, .84), rough=.04, metal=0, alpha=.16), window_lit=dict(color=(.96, .88, .72), rough=.4, metal=0, emit=(1, .60, .27)), mirror=dict(color=(.86, .87, .86), rough=.03, metal=1), glow=dict(color=(1, .8, .5), rough=.4, metal=0, emit=(1, .42, .10)))
ASSETS = {}
def asset(name, tags='', notes='', **opt):
    def d(f): ASSETS[name] = (f, tags.split(), notes, opt); return f
    return d
class S: pass
def begin(name): S.stack = []; S.parts = []; S.nodes = {'body': (0, 0, 0)}; S.par = {}; S.node = 'body'; S.cols = []; S.anch = {}; S.rng = np.random.default_rng(zlib.crc32(name.encode())); S.tone = 0.; S.step = .06; S.seed = None; S.det = 1.
rnd = lambda a=0., b=1.: float(S.rng.uniform(a, b))
# ---------- frames
@contextlib.contextmanager
def at(x=0, y=0, z=0, rx=0, ry=0, rz=0, s=1):
    r = math.radians; m = Matrix.Translation((x, y, z)) @ Matrix.Rotation(r(rz), 4, 'Z') @ Matrix.Rotation(r(ry), 4, 'Y') @ Matrix.Rotation(r(rx), 4, 'X')
    if s != 1: m = m @ Matrix.Diagonal((*(s if isinstance(s, tuple) else (s, s, s)), 1))
    S.stack.append(np.array(m)); 
    try: yield
    finally: S.stack.pop()
@contextlib.contextmanager
def warp(fn):
    """Deforms everything inside: fn(P (n,3)) -> P. Normals follow."""
    S.stack.append(fn)
    try: yield
    finally: S.stack.pop()
@contextlib.contextmanager
def node(name, pivot=(0, 0, 0)):
    """Separate mesh in the GLB whose origin is at pivot (asset space). Nested nodes become children: a dial turns on its door."""
    S.nodes[name] = pivot; o = S.node; S.node = name
    if o != 'body' and name not in S.par and o != name: S.par[name] = o
    try: yield
    finally: S.node = o
@contextlib.contextmanager
def opts(**k):
    """step: grid size on flat faces; tone: extra brightness (-.3..+.2) of parts; seed: fixes the board choice so that parts match."""
    o = {a: getattr(S, a) for a in k}; [setattr(S, a, b) for a, b in k.items()]
    try: yield
    finally: [setattr(S, a, b) for a, b in o.items()]
def anchor(n, *p): S.anch['anchor_' + n] = p
def col(sx, sy, sz, x=0, y=0, z=0, node='body'): S.cols.append((sx, sy, sz, x, y, z, node))
def wob(amp, wl=.25, seed=0):
    r = np.random.default_rng(seed); K = r.normal(0, 1, (5, 3)); K *= (6.28 / wl * r.uniform(.5, 1.1, 5) / np.linalg.norm(K, axis=1))[:, None]; ph = r.uniform(0, 6.28, (5, 3)); D = r.normal(0, amp / 2, (5, 3))
    return lambda P: P + sum(np.sin(P @ K[i] + ph[i, 0])[:, None] * D[i] for i in range(5))
def emit(mat, V, N, UV, F, raw=False, fit=True):
    """F: (n,3) or (n,4) int arrays, or a list of both. UV in metres with u along the grain; raw: final coordinates."""
    V = np.asarray(V, float).reshape(-1, 3); N = np.asarray(N, float).reshape(-1, 3)
    for f in reversed(S.stack):
        if callable(f):
            e = 1e-4; W = f(V); J = np.stack([(f(V + np.eye(3)[i] * e) - f(V - np.eye(3)[i] * e)) / (2 * e) for i in range(3)], -1); N = np.einsum('nji,nj->ni', np.linalg.inv(J + np.eye(3) * 1e-9), N); V = W
        else: A = f[:3, :3]; V = V @ A.T + f[:3, 3]; N = N @ np.linalg.inv(A)
    N = N / np.maximum(np.linalg.norm(N, axis=1, keepdims=True), 1e-12); T = []
    for q in (F if isinstance(F, list) else [F]):
        q = np.asarray(q, int)
        if q.shape[1] == 4: q = np.concatenate([q[:, [0, 1, 2]], q[:, [0, 2, 3]]])
        T.append(q)
    T = np.concatenate(T); g = np.cross(V[T[:, 1]] - V[T[:, 0]], V[T[:, 2]] - V[T[:, 0]]); ok = np.linalg.norm(g, axis=1) > 1e-11; T, g = T[ok], g[ok]; fl = np.einsum('ij,ij->i', g, N[T].sum(1)) < 0; T[fl] = T[fl][:, [0, 2, 1]]
    if not len(T): return
    UV = np.asarray(UV, float).reshape(-1, 2).copy(); r = S.rng if S.seed is None else np.random.default_rng(S.seed); m = MATS.get(mat); t = r.normal(0, 1)
    if m and 'size_m' in m and not raw:
        w, h = m['size_m']; lo, hi = UV.min(0), UV.max(0); UV -= lo; e = hi - lo
        if m['planks']:
            p = h / m['planks']; k = r.integers(m['planks']); fitn = e[1] <= p - .004; off = r.uniform(.002, p - e[1] - .002) if fitn else 0; UV += (r.uniform(0, w), k * p + off)
        else: UV += (r.uniform(0, w), r.uniform(0, h))
        UV /= (w, h)
    S.parts.append(dict(mat=mat, V=V.astype(np.float32), N=N.astype(np.float32), UV=UV.astype(np.float32), T=T, node=S.node, tone=S.tone, rt=t))
def gridfaces(nu, nv, o=0): i, j = np.meshgrid(np.arange(nu - 1), np.arange(nv - 1), indexing='ij'); a = (i * nv + j).ravel() + o; return np.stack([a, a + nv, a + nv + 1, a + 1], 1)
def cuts(a, b, step=None, near=True):
    L = b - a; s = step or S.step; e = [.006, .02] if near and L > .08 else ([.005] if near and L > .03 else []); lo = [a] + [a + q for q in e]; hi = [b - q for q in reversed(e)] + [b]; n = max(1, int(math.ceil((hi[0] - lo[-1]) / s))); return np.array(lo[:-1] + list(np.linspace(lo[-1], hi[0], n + 1)) + hi[1:])
# ---------- solids
AX = {'x': 0, 'y': 1, 'z': 2}
def box(mat, size, pos=(0, 0, 0), b=.002, grain=None, rot=None, skip='', step=None, center=False, seg=2, tone=0., endgrain=True):
    """Board or block with rounded arrises. pos = centre in x, y and BOTTOM in z. skip: faces f k l r t b. grain: axis of the wood grain (longest side by default)."""
    h = np.array(size, float) / 2; b = max(min(b, h.min() * .9), 1e-5); g = AX[grain] if grain else int(np.argmax(size)); ang = [math.tan(math.radians(45 * i / seg)) for i in range(seg + 1)]
    def line(k):
        c = h[k] - b; inn = cuts(-c, c, step) if c > .004 else np.array([-c, c]); return np.concatenate([[-c - b * t for t in reversed(ang[1:])], inn, [c + b * t for t in ang[1:]]])
    fr = dict(f=(1, -1), k=(1, 1), l=(0, -1), r=(0, 1), t=(2, 1), b=(2, -1)); isw = MATS.get(mat, {}).get('kind') == 'wood'; old = S.tone; ti = S.rng.normal(0, 1)
    with at(pos[0], pos[1], pos[2] + (0 if center else h[2]), *(rot or (0, 0, 0))):
        for f, (a, s) in fr.items():
            if f in skip: continue
            p, q = [k for k in range(3) if k != a]
            if q == g or (g == a and size[q] > size[p]): p, q = q, p
            U, W = np.meshgrid(line(p), line(q), indexing='ij'); P = np.zeros((U.size, 3)); P[:, a] = s * h[a]; P[:, p] = U.ravel(); P[:, q] = W.ravel(); I = np.clip(P, -(h - b), h - b); D = P - I; D /= np.linalg.norm(D, axis=1, keepdims=True)
            S.tone = old + tone + (-.16 if isw and g == a and endgrain else 0) + (.02 * ti if isw else 0); uv = np.stack([P[:, p], P[:, q]], 1)
            if isw and g == a and endgrain: uv[:, 0] *= .12
            emit(mat, I + D * b, D, uv, gridfaces(*U.shape))
    S.tone = old
def fil(P, r, n=3, closed=False):
    """Rounds the corners of a polyline."""
    P = [np.array(p, float) for p in P]; N = len(P); o = []
    for i in range(N):
        if not closed and i in (0, N - 1): o.append(P[i]); continue
        a, b, c = P[i - 1], P[i], P[(i + 1) % N]; d1, d2 = a - b, c - b; l1, l2 = np.linalg.norm(d1), np.linalg.norm(d2); rr = r[i] if hasattr(r, '__len__') else r; q = min(rr, l1 * .45, l2 * .45); p, s = b + d1 / max(l1, 1e-9) * q, b + d2 / max(l2, 1e-9) * q
        for k in range(n + 1): t = k / n; o.append((1 - t) ** 2 * p + 2 * t * (1 - t) * b + t * t * s)
    return [tuple(x) for x in o]
def _runs(P, crease, closed=False, step=None):
    """Splits a polyline into vertex runs with normals to the right of travel, doubled at creases. Returns arrays p, n, l and quads index pairs."""
    P = np.array(P, float)
    if closed: P = np.vstack([P, P[:1]])
    keep = [0] + [i for i in range(1, len(P)) if np.linalg.norm(P[i] - P[i - 1]) > 1e-7]; P = P[keep]
    if step:
        Q = [P[0]]
        for a, b in zip(P, P[1:]): k = max(1, int(np.linalg.norm(b - a) / step)); Q += [a + (b - a) * i / k for i in range(1, k + 1)]
        P = np.array(Q)
    d = np.diff(P, axis=0); L = np.linalg.norm(d, axis=1); d /= L[:, None]; nn = np.stack([d[:, 1], -d[:, 0]], 1); l = np.concatenate([[0], np.cumsum(L)]); cr = math.cos(math.radians(crease)); m = len(d); p, n, ll, E = [], [], [], []
    def bl(i, j):
        if j < 0 or j >= m:
            if not closed: return nn[i]
            j %= m
        if nn[i] @ nn[j] < cr: return nn[i]
        s = nn[i] + nn[j]; return s / np.linalg.norm(s)
    for i in range(m):
        a, b = bl(i, i - 1), bl(i, i + 1)
        if i and nn[i] @ nn[i - 1] >= cr: s = len(p) - 1
        else: p.append(P[i]); n.append(a); ll.append(l[i]); s = len(p) - 1
        p.append(P[i + 1]); n.append(b); ll.append(l[i + 1]); E.append((s, len(p) - 1))
    return np.array(p), np.array(n), np.array(ll), np.array(E)
def lathe(mat, prof, pos=(0, 0, 0), segs=48, crease=35, rot=None, r=0, arc=360, start=0, gv=True, print_=None, step=.05):
    """Turned shape. prof = [(radius, z)...], outside on the right of travel going up. r: corner rounding. gv: grain runs along the axis."""
    segs = max(12, int(segs * S.det)); pr = fil(prof, r) if r else prof; p, n, l, E = _runs(pr, crease, step=step); k = segs + 1; t = np.radians(start + arc * np.arange(k) / segs); c, s = np.cos(t), np.sin(t); m = len(p)
    V = np.stack([np.outer(p[:, 0], c), np.outer(p[:, 0], s), np.repeat(p[:, 1:], k, 1)], -1); N = np.stack([np.outer(n[:, 0], c), np.outer(n[:, 0], s), np.repeat(n[:, 1:], k, 1)], -1); w = max(p[:, 0].max(), 1e-3) * math.radians(arc); u = np.repeat((np.arange(k) / segs * w)[None], m, 0); v = np.repeat(l[:, None], k, 1)
    a = (E[:, 0, None] * k + np.arange(segs)).ravel(); b = (E[:, 1, None] * k + np.arange(segs)).ravel(); F = np.stack([a, b, b + 1, a + 1], 1); UV = np.stack([v, u] if gv else [u, v], -1)
    with at(*pos, *(rot or (0, 0, 0))): emit(mat, V, N, UV, F)
def cyl(mat, r, h, pos=(0, 0, 0), segs=32, b=.0015, r2=None, rot=None, bottom=False, top=True, gv=True):
    r2 = r if r2 is None else r2; b = min(b, h * .4, r2 * .6, r * .6); P = ([(0, 0), (r - b, 0), (r - b * .3, b * .3), (r, b)] if bottom else [(r, 0)]) + [(r2, h - b), (r2 - b * .3, h - b * .3), (r2 - b, h)] + ([(0, h)] if top else []); lathe(mat, P, pos, segs, 50, rot, gv=gv)
def ball(mat, r, pos=(0, 0, 0), segs=24, sz=1., rings=12): lathe(mat, [(max(r * math.sin(math.pi * i / rings), 1e-6), -r * sz * math.cos(math.pi * i / rings)) for i in range(rings + 1)], pos, segs, 80)
def catmull(P, k=6, closed=False):
    P = np.array(P, float); n = len(P); g = (lambda i: P[i % n]) if closed else (lambda i: P[min(max(i, 0), n - 1)]); o = []
    for i in range(n if closed else n - 1):
        a, b, c, d = g(i - 1), g(i), g(i + 1), g(i + 2)
        for j in range(k): t = j / k; o.append(.5 * (2 * b + (c - a) * t + (2 * a - 5 * b + 4 * c - d) * t * t + (3 * b - a - 3 * c + d) * t ** 3))
    if not closed: o.append(P[-1])
    return np.array(o)
def sweep(mat, path, sec, sn, closed=False, caps=True, up=None, scale=None, uw=None):
    """Sweeps a closed section [(a, b)] (a = side, b = up) with normals sn along 3D points without twisting."""
    P = np.array(path, float); rs = np.ones(len(P)) if scale is None else np.array(scale, float); Q, q = [], []; m0 = len(P)
    for i in range(m0):  # long straight runs get rings near their ends so that grime stays at the joints
        Q.append(P[i]); q.append(rs[i]); j = (i + 1) % m0
        if (closed or i < m0 - 1):
            L_ = np.linalg.norm(P[j] - P[i])
            if L_ > .06: t = cuts(0, L_, .12)[1:-1] / L_; Q += [P[i] + (P[j] - P[i]) * a for a in t]; q += [rs[i] + (rs[j] - rs[i]) * a for a in t]
    P = np.array(Q); scale = q; n = len(P); sec = np.array(sec, float); sn = np.array(sn, float); m = len(sec)
    T = np.gradient(P, axis=0)
    if closed: T = np.roll(P, -1, 0) - np.roll(P, 1, 0)
    T /= np.maximum(np.linalg.norm(T, axis=1, keepdims=True), 1e-9); R = np.ones(n) if scale is None else np.array(scale, float); L = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(P, axis=0), axis=1))]); ref = np.array(up, float) if up is not None else (np.array([0, 0, 1.]) if abs(T[0][2]) < .9 else np.array([0, 1., 0])); u = np.cross(T[0], ref); u /= np.linalg.norm(u); V, N, UV = [], [], []; sl = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(np.vstack([sec, sec[:1]]), axis=0), axis=1))])
    idx = list(range(n)) + ([0] if closed else []); sL = list(L) + ([L[-1] + np.linalg.norm(P[0] - P[-1])] if closed else [])
    for q, i in enumerate(idx):
        if up is not None: u = np.cross(T[i], ref)
        else: u = u - T[i] * (u @ T[i])
        u = u / max(np.linalg.norm(u), 1e-9); v = np.cross(u, T[i]); k = np.r_[0:m, 0]; V.append(P[i] + (sec[k, :1] * u + sec[k, 1:] * v) * R[i]); N.append(sn[k, :1] * u + sn[k, 1:] * v); UV.append(np.stack([np.full(m + 1, sL[q]), sl * R.max()], 1))
    F = [gridfaces(len(idx), m + 1)]; V = np.concatenate(V); N = np.concatenate(N); UV = np.concatenate(UV); emit(mat, V, N, UV, F)
    if caps and not closed:
        for i, s in ((0, -1), (n - 1, 1)): c = V[i * (m + 1):(i + 1) * (m + 1) - 1]; o = P[i]; emit(mat, np.vstack([o[None], c]), np.repeat((T[i] * s)[None], m + 1, 0), np.vstack([[0, 0], sec]) * .5, [np.array([(0, j + 1, (j + 1) % m + 1) for j in range(m)])])
def tube(mat, path, r, segs=12, closed=False, caps=True, smooth=0, flat=1.):
    """Round bar through 3D points. r: number or one per point; flat squashes the section."""
    if smooth:
        n0 = len(path); path = catmull(path, smooth, closed)
        if not np.isscalar(r): r = catmull(np.array(r, float)[:, None], smooth, closed)[:, 0]
    a = 2 * np.pi * np.arange(segs) / segs; sc = np.ones(len(path)) if np.isscalar(r) else np.array(r, float); r0 = r if np.isscalar(r) else 1.; n = np.stack([np.cos(a) * flat, np.sin(a)], 1); n /= np.linalg.norm(n, axis=1, keepdims=True); sweep(mat, path, np.stack([np.cos(a) * r0, np.sin(a) * flat * r0], 1), n, closed, caps, scale=sc)
def rect_sec(w, h, b=.003, n=2):
    """Rounded rectangle section and normals for sweep."""
    o, nn = [], []
    for sx, sy, a0 in ((1, 1, 0), (-1, 1, 90), (-1, -1, 180), (1, -1, 270)):
        for i in range(n + 1): a = math.radians(a0 + 90 * i / n); nn.append((math.cos(a), math.sin(a))); o.append((sx * (w / 2 - b) + b * math.cos(a), sy * (h / 2 - b) + b * math.sin(a)))
    return o, nn
def bar(mat, path, w, h, b=.003, up=(0, 0, 1), smooth=0, scale=None, closed=False):
    if smooth: path = catmull(path, smooth, closed); scale = None if scale is None else catmull(np.array(scale, float)[:, None], smooth, closed)[:, 0]
    s, n = rect_sec(w, h, b); sweep(mat, path, s, n, closed, up=up, scale=scale)
def extrude(mat, poly, length, axis='x', pos=(0, 0, 0), crease=30, rot=None, r=0, caps=True, closed=True, step=.08, gl=None, cb=0.):
    """Prism of an outline centred on its length. x: poly is (y, z); y: (x, z); z: (x, y). r rounds the outline, closed=False makes a moulding strip (outside on the right). gl: grain along length (default when longer)."""
    P = np.array(poly, float)
    if closed and sum(P[i - 1][0] * P[i][1] - P[i][0] * P[i - 1][1] for i in range(len(P))) < 0: P = P[::-1]
    if r: P = np.array(fil(P, r, 3, closed))
    p, n, l, E = _runs(P, crease, closed); m3 = {'x': lambda a, b, l: np.stack([l, a, b], -1), 'y': lambda a, b, l: np.stack([a, l, b], -1), 'z': lambda a, b, l: np.stack([a, b, l], -1)}[axis]; c = cuts(-length / 2 + cb, length / 2 - cb, step); k = len(c); A = np.repeat(p[:, None], k, 1); LL = np.repeat(c[None], len(p), 0); NA = np.repeat(n[:, None], k, 1); gl = (length > l[-1] * .3) if gl is None else gl
    with at(*pos, *(rot or (0, 0, 0))):
        a = (E[:, 0, None] * k + np.arange(k - 1)).ravel(); b = (E[:, 1, None] * k + np.arange(k - 1)).ravel(); u = np.repeat(l[:, None], k, 1); emit(mat, m3(A[..., 0], A[..., 1], LL), m3(NA[..., 0], NA[..., 1], 0 * LL), np.stack([LL, u] if gl else [u, LL], -1), np.stack([a, b, b + 1, a + 1], 1))
        if caps and closed:
            Q = P; d = np.roll(Q, -1, 0) - np.roll(Q, 1, 0); d /= np.maximum(np.linalg.norm(d, axis=1, keepdims=True), 1e-9); In = Q - np.stack([d[:, 1], -d[:, 0]], 1) * cb; T = np.array(geometry.tessellate_polygon([[Vector((*q, 0)) for q in In]])); uv = In if np.ptp(P[:, 0]) > np.ptp(P[:, 1]) else In[:, ::-1]
            for s in (-1, 1):
                z = np.full(len(Q), s * length / 2); emit(mat, m3(In[:, 0], In[:, 1], z), m3(0 * z, 0 * z, 0 * z + s), uv, T)
                if cb: m = len(Q); o = np.stack([d[:, 1], -d[:, 0]], 1) * .7; j = np.arange(m); V = np.concatenate([m3(In[:, 0], In[:, 1], z), m3(Q[:, 0], Q[:, 1], z - s * cb)]); emit(mat, V, np.concatenate([m3(o[:, 0], o[:, 1], 0 * z + s * .7)] * 2), np.concatenate([uv, uv + (o if np.ptp(P[:, 0]) > np.ptp(P[:, 1]) else o[:, ::-1]) * cb * 3.4]), np.stack([j, (j + 1) % m, (j + 1) % m + m, j + m], 1))
def mould(mat, prof, path, closed=False, crease=30, pos=(0, 0, 0), rot=None, r=0, step=.08):
    """Runs a moulding with mitred corners. prof = [(out, z)] from bottom to top on the visible side; path = XY points, outward on the right of travel."""
    pr = fil(prof, r) if r else prof; p, n, l, E = _runs(pr, crease); Q = np.array(path, float); m = len(Q); M = []
    for i in range(m):
        def dr(a, b): d = Q[b % m] - Q[a % m]; return d / np.linalg.norm(d)
        a = dr(i - 1, i) if (closed or i) else dr(i, i + 1); b = dr(i, i + 1) if (closed or i < m - 1) else a; na, nb = np.array([a[1], -a[0]]), np.array([b[1], -b[0]]); s = na + nb; M.append(s / (s @ na))
    with at(*pos, *(rot or (0, 0, 0))):
        for i in range(m if closed else m - 1):
            j = (i + 1) % m; d = Q[j] - Q[i]; L = np.linalg.norm(d); d /= L; nn = np.array([d[1], -d[0]]); t = cuts(0, 1, step / L, False); k = len(t); A = Q[i] + p[:, None, :1] * M[i]; B = Q[j] + p[:, None, :1] * M[j]; XY = A * (1 - t[None, :, None]) + B * t[None, :, None]; Z = np.repeat(p[:, 1:2], k, 1); V = np.concatenate([XY, Z[..., None]], -1); N = np.concatenate([np.repeat((n[:, None, :1] * nn), k, 1), np.repeat(n[:, None, 1:2], k, 1)], -1); a_ = (E[:, 0, None] * k + np.arange(k - 1)).ravel(); b_ = (E[:, 1, None] * k + np.arange(k - 1)).ravel(); emit(mat, V, N, np.stack([XY @ d, np.repeat(l[:, None], k, 1)], -1), np.stack([a_, b_, b_ + 1, a_ + 1], 1))
def frame(mat, w, h, prof, pos=(0, 0, 0), rot=None, r=0, crease=30):
    """Mitred frame seen from the front (-Y), pos = bottom centre. prof = [(inwards from the outer edge, stands proud)] starting at the wall on the outside."""
    with at(*pos, *(rot or (0, 0, 0))):
        with at(0, 0, h / 2, rx=90): mould(mat, [(-a, b) for a, b in prof], [(-w / 2, -h / 2), (w / 2, -h / 2), (w / 2, h / 2), (-w / 2, h / 2)], True, crease, r=r)
def field(mat, w, h, rings, pos=(0, 0, 0), rot=None, horiz=False):
    """Board with nested rectangular steps, facing -Y, pos = bottom centre: rings = [(inset, depth into the piece)]."""
    R = [np.array([(-w / 2 + i, d, i), (w / 2 - i, d, i), (w / 2 - i, d, h - i), (-w / 2 + i, d, h - i)]) for i, d in rings]; sd = int(S.rng.integers(1 << 30))
    with at(*pos, *(rot or (0, 0, 0))), opts(seed=sd):
        V, N, UV, F, o = [], [], [], [], 0
        def q(a, b, c, d, st):
            nonlocal o
            g = np.cross(b - a, d - a); l = np.linalg.norm(g)
            if l < 1e-10: return
            g /= l; g = -g if g[1] > 1e-6 else g; nu = max(1, int(np.linalg.norm(b - a) / S.step)); nv = max(1, int(np.linalg.norm(d - a) / st)); s, t = np.meshgrid(np.linspace(0, 1, nu + 1), np.linspace(0, 1, nv + 1), indexing='ij'); s, t = s[..., None], t[..., None]; P = (a * (1 - s) + b * s) * (1 - t) + (d * (1 - s) + c * s) * t; V.append(P.reshape(-1, 3)); N.append(np.repeat(g[None], P.size // 3, 0)); x = np.stack([P[..., 0], P[..., 2]] if horiz else [P[..., 2], P[..., 0]], -1); UV.append(x.reshape(-1, 2)); F.append(gridfaces(nu + 1, nv + 1, o)); o += P.size // 3
        for a, b in zip(R, R[1:]):
            for i in range(4): j = (i + 1) % 4; q(a[i], a[j], b[j], b[i], .03)
        q(*R[-1], S.step); emit(mat, np.concatenate(V), np.concatenate(N), np.concatenate(UV), F)
RAISE = [(0, .009), (.004, .009), (.030, .003), (.031, .0008), (.036, 0)]
def panels(mat, w, h, pos=(0, 0, 0), st=.07, rails=(), cols=1, th=.022, raised=True, rot=None, mat2=None, b=.0025, bottom=None):
    """Framed joinery facing -Y (pos = bottom centre of its front): stiles, rails, mouldings and floating panels. rails = heights of the middle rails."""
    bt = bottom or st * 1.15; m2 = mat2 or mat
    with at(*pos, *(rot or (0, 0, 0))):
        for s in (-1, 1): box(mat, (st, th, h), (s * (w - st) / 2, th / 2, 0), b, 'z', skip='k')
        ys = [0, *rails, h]; iw = w - 2 * st; zs = [(0, bt)] + [(z - st / 2, z + st / 2) for z in rails] + [(h - st, h)]
        for a, c in zs: box(mat, (iw, th - .0006, c - a), (0, th / 2 + .0003, a), b, 'x', skip='klr')
        cw = (iw - (cols - 1) * st) / cols
        for (_, a), (c, _) in zip(zs, zs[1:]):
            for i in range(cols - 1): box(mat, (st, th - .0006, c - a), (-iw / 2 + (i + 1) * cw + (i + .5) * st, th / 2 + .0003, a), b, 'z', skip='ktb')
            for i in range(cols):
                x = -iw / 2 + i * (cw + st) + cw / 2; frame(mat, cw, c - a, [(0, 0), (0, -.0005), (.003, -.0012), (.007, -.005), (.009, -.0085), (.0095, -.011)], (x, .0008, a), crease=40)
                field(m2, cw - .012, c - a - .012, [(q, d + .006) for q, d in RAISE] if raised else [(0, .011), (.02, .011)], (x, 0, a + .006))
def slab_drawer(mat, w, h, pos=(0, 0, 0), t=.018, r=.004, rot=None, lip=True): box(mat, (w, t, h), (pos[0], pos[1] + (t / 2 if not lip else 0), pos[2]), r, 'x', rot=rot, seg=3)
def surf(mat, fn, nu, nv, w, h, pos=(0, 0, 0), rot=None, flip=False, print_=None, two=0., wrapu=False, uvp=None):
    """Grid surface: fn(u, v) arrays 0..1 -> (x, y, z) arrays; w, h real size of the sheet. two: thickness, adds the back side."""
    u, v = np.meshgrid(np.linspace(0, 1, nu + 1), np.linspace(0, 1, nv + 1), indexing='ij'); f = lambda a, b: np.stack(np.broadcast_arrays(*[np.asarray(q, float) for q in fn(a, b)]), -1) * 1.; e = 1e-4
    lim = (lambda a: a) if wrapu else (lambda a: np.clip(a, 0, 1)); P = f(u, v); du = f(lim(u + e), v) - f(lim(u - e), v); dv = f(u, np.clip(v + e, 0, 1)) - f(u, np.clip(v - e, 0, 1)); N = np.cross(du, dv); l = np.linalg.norm(N, axis=-1, keepdims=True)
    if (l < 1e-14).any(): uu, vv = np.clip(u, .01, .99), np.clip(v, .01, .99); N2 = np.cross(f(uu + e, vv) - f(uu - e, vv), f(uu, vv + e) - f(uu, vv - e)); N = np.where(l < 1e-14, N2, N); l = np.linalg.norm(N, axis=-1, keepdims=True)
    N = N / np.maximum(l, 1e-20) * (-1 if flip else 1); F = gridfaces(nu + 1, nv + 1)
    with at(*pos, *(rot or (0, 0, 0))):
        if print_: emit(print_[0], P + N * (.0007 if print_[0] == 'decal' else .0004), N, prect(print_[1], u, v), F, raw=True)
        else: emit(mat, P, N, np.stack([u * w, v * h], -1) if uvp is None else P[..., list(uvp)], F)
        if two: emit(mat, P - N * two, -N, np.stack([u * w, v * h], -1), F)
def prect(name, u, v):
    if isinstance(name, tuple): name, x0, y0, x1, y1 = name; u, v = x0 + (x1 - x0) * u, y0 + (y1 - y0) * v
    a, b, c, d = PRN[name]['rect']; return np.stack([a + (c - a) * u, b + (d - b) * v], -1)
def pic(name, w, h=None, pos=(0, 0, 0), rot=None, back=0., sub=None, n=1):
    """Printed or lettered sheet facing -Y, pos = bottom centre. back: paper thickness with a plain back. sub: (x0, y0, x1, y1) part of the picture."""
    p = PRN[name]; h = h or w / p['aspect']; nm = (name, *sub) if sub else name
    with at(*pos, *(rot or (0, 0, 0))):
        nu = max(n, int(w / .06)); nv = max(n, int(h / .06)); surf('x', lambda u, v: ((u - .5) * w, 0 * u, v * h), nu, nv, w, h, print_=(p['atlas'], nm))
        if back: box('paper', (w, back, h), (0, back / 2 + .00005, 0), 1e-5, skip='f')
def flatpic(name, w, h=None, pos=(0, 0, 0), rz=0, back=.0003, sub=None, curl=0.):
    """Sheet lying on a table, top away from the viewer."""
    h = h or w / PRN[name]['aspect']
    with at(*pos, rz=rz):
        if curl: c = rnd(0, 6.28); surf('x', lambda u, v: ((u - .5) * w, (v - .5) * h, .0008 + curl * (np.clip(np.cos(c) * (u - .5) + np.sin(c) * (v - .5), 0, 1) * 2) ** 2.5), 8, 8, w, h, print_=(PRN[name]['atlas'], (name, *sub) if sub else name))
        else:
            with at(0, -h / 2, back + .0002, rx=-90): pic(name, w, h, sub=sub)
            if back: box('paper', (w, h, back), (0, 0, 0), 1e-5, skip='bt'); 
def disc(name, r, pos=(0, 0, 0), rot=None, segs=40, dome=0., mat=None):
    """Round print facing +Z (raw print) or a disc of a material."""
    k = np.arange(segs) * 2 * np.pi / segs; R = [r * .5, r] if dome else [r]; V = [(0, 0, dome)] + [(q * math.cos(a), q * math.sin(a), dome * (1 - (q / r) ** 2)) for q in R for a in k]; V = np.array(V); F = [np.array([(0, 1 + i, 1 + (i + 1) % segs) for i in range(segs)])]
    if len(R) > 1: F.append(np.array([(1 + i, 1 + segs + i, 1 + segs + (i + 1) % segs, 1 + (i + 1) % segs) for i in range(segs)]))
    N = np.stack([V[:, 0] * 2 * dome / r ** 2, V[:, 1] * 2 * dome / r ** 2, np.ones(len(V))], 1)
    with at(*pos, *(rot or (0, 0, 0))):
        if mat: emit(mat, V, N, V[:, :2], F)
        else: emit(PRN[name]['atlas'], V + (0, 0, .0004), N, prect(name, V[:, 0] / r / 2 + .5, V[:, 1] / r / 2 + .5), F, raw=True)
def wrap(name, r, h, z=0, arc=360, start=-90, segs=32, off=.0003):
    """Label round a can or bottle, its middle facing -Y."""
    segs = max(10, int(segs * S.det))
    a0 = math.radians(start - arc / 2); a1 = math.radians(arc); p = PRN[name]['atlas']; surf('x', lambda u, v: ((r + off) * np.cos(a0 + a1 * u), (r + off) * np.sin(a0 + a1 * u), z + v * h), segs, 1, 1, 1, print_=(p, name))
# ---------- soft goods
def cushion(mat, sx, sy, sz, pos=(0, 0, 0), puff=.03, b=None, tuft=None, piping=None, rot=None, sag=0., wr=.004, seed=1, step=.022):
    """Upholstered pad. puff: crown in the middle; tuft: (nx, ny, depth) buttons; piping: material of the welt; sag: sat-in hollow."""
    b = b or min(sz * .45, .04); hx, hy = sx / 2, sy / 2; W = wob(wr, .16, seed); bt = []
    if tuft: nx, ny, dep = tuft; bt = [((i + .5 + (.5 if j % 2 else 0)) / nx * sx - hx, (j + .5) / ny * sy - hy) for j in range(ny) for i in range(nx - (j % 2))]
    def f(P):
        x, y, z = P[:, 0] / hx, P[:, 1] / hy, P[:, 2]; t = np.clip((z + sz / 2) / sz, 0, 1); e = np.clip(1 - x * x, 0, 1) ** .6 * np.clip(1 - y * y, 0, 1) ** .6; dz = puff * e * t - sag * np.exp(-(x * x + (y + .1) ** 2) * 2.2) * t
        for a, c in bt: d2 = (P[:, 0] - a) ** 2 + (P[:, 1] - c) ** 2; dz = dz - dep * np.exp(-np.sqrt(d2) / (min(sx / nx, sy / ny) * .22)) * t
        Q = P.copy(); Q[:, 2] += dz; return Q + (W(P) - P) * t[:, None]
    with at(pos[0], pos[1], pos[2] + sz / 2, *(rot or (0, 0, 0))):
        with warp(f): box(mat, (sx, sy, sz), (0, 0, -sz / 2), b, 'x', step=step, seg=4)
        if piping:
            for z in (-sz / 2 + b * .3, sz / 2 - b * .3):
                r = max(b, .02); P = [(cx + r * math.cos(math.radians(a)), cy + r * math.sin(math.radians(a)), z) for cx, cy, a0 in ((hx - r, hy - r, 0), (-hx + r, hy - r, 90), (-hx + r, -hy + r, 180), (hx - r, -hy + r, 270)) for a in range(a0, a0 + 91, 15)]
                Q = []; 
                for a, c in zip(P, P[1:] + P[:1]): k = max(1, int(math.dist(a, c) / .05)); Q += [tuple(np.array(a) + (np.array(c) - np.array(a)) * i / k) for i in range(k)]
                Q = np.array(Q); Q[:, :2] *= 1.0 - .3 * b / max(hx, hy) * .3
                with warp(lambda V, z=z: np.column_stack([V[:, :2], V[:, 2]])): tube(piping, f(Q) if z > 0 else Q, .0042, 6, closed=True)
        if tuft:
            for a, c in bt: p = f(np.array([[a, c, sz / 2]]))[0]; ball(piping or mat, .009, (p[0], p[1], p[2] + .001), 12, .5, 6)
def screw(mat, r, pos, rot=(90, 0, 0), slot=None):
    """Slotted screw head."""
    a = rnd(0, 180) if slot is None else slot
    with at(*pos, *rot):
        lathe(mat, [(r, 0), (r * .92, r * .22), (r * .5, r * .42), (0, r * .46)], segs=14, crease=60, step=None); box('black', (r * 1.5, r * .22, r * .12), (0, 0, r * .37), 1e-5, rot=(0, 0, a), skip='bflrk')
def rivet(mat, r, pos, rot=(90, 0, 0), h=.55): lathe(mat, [(r, 0), (r * .96, r * h * .45), (r * .7, r * h * .82), (r * .35, r * h * .97), (0, r * h)], pos, 14, 70, rot, step=None)
def knob(mat, r, pos, rot=(90, 0, 0), segs=24): lathe(mat, [(r * .75, 0), (r * .7, r * .12), (r * .42, r * .3), (r * .38, r * .6), (r * .62, r * .85), (r * .98, r * 1.2), (r, r * 1.5), (r * .8, r * 1.85), (r * .4, r * 2.05), (0, r * 2.1)], pos, segs, 50, rot, step=None)
def turned(mat, P, pos=(0, 0, 0), segs=40, rot=None, k=5): """Smooth turning through a few points."""; lathe(mat, catmull(P, k), pos, segs, 48, rot, step=.03)

# ---------- finishing
def _noise(P, wl, seed): r = np.random.default_rng(seed); K = r.normal(0, 4.5 / wl, (7, 3)); f = r.uniform(0, 6.28, 7); return np.sin(P @ K.T + f).sum(1) / 2.6
def _bake(objs, floor, rays):
    """Occlusion (0.35 m) and edge convexity per vertex with a small ray caster (ao.cpp, built on demand)."""
    import ctypes, subprocess
    so = os.path.join(ROOT, '.tmp', 'furn_ao.so'); src = os.path.join(HERE, 'ao.cpp')
    if not os.path.exists(so) or os.path.getmtime(so) < os.path.getmtime(src): subprocess.check_call(['c++', '-O3', '-ffast-math', '-march=native', '-shared', '-fPIC', '-pthread', '-std=c++17', '-o', so, src])
    L = ctypes.CDLL(so); L.ao.argtypes = [ctypes.c_void_p, ctypes.c_void_p, ctypes.c_int, ctypes.c_void_p, ctypes.c_int, ctypes.c_int] + [ctypes.c_float] * 3 + [ctypes.c_void_p, ctypes.c_void_p, ctypes.c_int]; o = np.cumsum([0] + [len(q[1]) for q in objs]); V, N, T = [np.ascontiguousarray(np.concatenate(x)) for x in zip(*[(q[1], q[2], q[3] + k) for q, k in zip(objs, o)])]; V, N, T = V.astype(np.float32), N.astype(np.float32), T.astype(np.int32); A, E = np.empty(len(V), np.float32), np.empty(len(V), np.float32)
    L.ao(V.ctypes.data, N.ctypes.data, len(V), T.ctypes.data, len(T), rays, .35, .007, -.002 if floor else -1e6, A.ctypes.data, E.ctypes.data, 2); return {(q[0], k): r[a:b] for q, a, b in zip(objs, o, o[1:]) for k, r in (('ao', A), ('ed', E))}
def bmat(n):
    m = bpy.data.materials.get('f_' + n)
    if m: return m
    m = bpy.data.materials.new('f_' + n); m.use_nodes = True; nt = m.node_tree; b = kit.principled(m); L = nt.links.new
    if n in FLAT: f = FLAT[n]; b.inputs['Base Color'].default_value = (*f['color'], 1); b.inputs['Roughness'].default_value = f['rough']; b.inputs['Metallic'].default_value = f['metal']; b.inputs['Alpha'].default_value = f.get('alpha', 1); 
    if n in FLAT:
        if 'emit' in FLAT[n]: b.inputs['Emission Color'].default_value = (*FLAT[n]['emit'], 1); b.inputs['Emission Strength'].default_value = 4 if n == 'window_lit' else 9
        return m
    d = MATS[n]
    def img(k, nc): t = nt.nodes.new('ShaderNodeTexImage'); t.image = bpy.data.images.load(os.path.join(OUT, d[k]), check_existing=True); t.image.colorspace_settings.name = 'Non-Color' if nc else 'sRGB'; return t
    c = img('base_color', 0); vc = nt.nodes.new('ShaderNodeVertexColor'); vc.layer_name = 'Color'; mx = nt.nodes.new('ShaderNodeMix'); mx.data_type = 'RGBA'; mx.blend_type = 'MULTIPLY'; mx.inputs[0].default_value = 1; L(c.outputs[0], mx.inputs[6]); L(vc.outputs[0], mx.inputs[7]); L(mx.outputs[2], b.inputs['Base Color'])
    if n == 'decal': L(c.outputs[1], b.inputs['Alpha'])
    if 'orm' in d:
        o = img('orm', 1); s = nt.nodes.new('ShaderNodeSeparateColor'); L(o.outputs[0], s.inputs[0]); L(s.outputs[1], b.inputs['Roughness']); L(s.outputs[2], b.inputs['Metallic']); nm = nt.nodes.new('ShaderNodeNormalMap'); L(img('normal', 1).outputs[0], nm.inputs['Color']); L(nm.outputs[0], b.inputs['Normal'])
    else: b.inputs['Roughness'].default_value = d['roughness']
    return m
def _obj(name, V, N, UV, T, M, mats, C=None):
    me = bpy.data.meshes.new(name); n = len(V); me.vertices.add(n); me.vertices.foreach_set('co', V.ravel()); me.loops.add(len(T) * 3); me.loops.foreach_set('vertex_index', T.ravel().astype(np.int32)); me.polygons.add(len(T)); me.polygons.foreach_set('loop_start', np.arange(len(T), dtype=np.int32) * 3); me.update(calc_edges=True)
    ul = me.uv_layers.new(name='UVMap'); ul.data.foreach_set('uv', UV[T.ravel()].ravel())
    for q in mats: me.materials.append(q)
    if M is not None: me.polygons.foreach_set('material_index', M.astype(np.int32))
    if C is not None: a = me.color_attributes.new('Color', 'FLOAT_COLOR', 'POINT'); a.data.foreach_set('color', np.column_stack([C, np.ones(n)]).astype(np.float32).ravel())
    me.shade_smooth(); me.normals_split_custom_set_from_vertices(N); o = bpy.data.objects.new(name, me); bpy.context.collection.objects.link(o); return o
def tint(kind, mat, V, N, ao, ed, tone, rt, opt):
    n1, n2 = _noise(V, .22, 3), _noise(V, .05, 5); g = np.clip((1 - ao) ** 1.5 * (1.15 + .3 * n1), 0, 1) * opt.get('grime', 1.); wear = np.clip((1 - ed) * 2.2 - .35, 0, 1) * np.clip(.55 + .35 * n1 + .25 * n2, 0, 1); foot = np.exp(-np.clip(V[:, 2], 0, 9) / .07) * (.5 + .2 * n1) * (1 if opt.get('floor', True) else 0) * opt.get('grime', 1.); up = np.clip(N[:, 2], 0, 1)
    base, wk, vk = dict(wood=(.60, .42, .10), pwood=(.76, .20, .02), metal=(.80, .22, .03), pmetal=(.78, .22, .01), cloth=(.80, .15, .03), leather=(.72, .35, .03), ceramic=(.88, 0, .01), stone=(.85, .08, .02), plain=(.80, .12, .05), print=(.92, 0, .02), decal=(.95, 0, .02)).get(kind, (.8, .1, .03))
    v = base * (1 + vk * rt + tone) * (1 + .05 * n1 * (kind not in ('print', 'decal'))) + wk * wear * base; c = np.repeat(v[:, None], 3, 1); gd = np.clip(.85 * g + foot, 0, .85); c = c * (1 - gd[:, None] * np.array([.72, .80, .88])); c = c * (1 + (rt * vk * .35)[:, None] * np.array([1, 0, -1.2]))
    return np.clip(c, .01, 1).astype(np.float32), wear, np.clip(gd + .25 * up * ao * (.5 + .3 * n1), 0, 1)
def write_glb(path, name, groups, cols, anch, par={}):
    """groups: {node: (pivot, [(mat, V, N, UV, UV1, C, T)])}. Blender axes are turned to glTF (x, z, -y)."""
    B = bytearray(); bv, ac, me, nd, mt, im, tx = [], [], [], [], [], [], []; mi = {}
    def view(a, tg): 
        while len(B) % 4: B.append(0)
        bv.append(dict(buffer=0, byteOffset=len(B), byteLength=a.nbytes, target=tg)); B.extend(a.tobytes()); return len(bv) - 1
    def acc(a, ct, ty, tg, mm=False, norm=False):
        d = dict(bufferView=view(a, tg), componentType=ct, count=len(a), type=ty)
        if mm: d['min'] = [float(x) for x in a.min(0)]; d['max'] = [float(x) for x in a.max(0)]
        if norm: d['normalized'] = True
        ac.append(d); return len(ac) - 1
    def tex(uri):
        for i, q in enumerate(im):
            if q['uri'] == uri: return dict(index=i)
        im.append(dict(uri=uri, name=os.path.splitext(os.path.basename(uri))[0])); tx.append(dict(sampler=0, source=len(im) - 1)); return dict(index=len(tx) - 1)
    def material(n):
        if n in mi: return mi[n]
        if n in FLAT:
            f = FLAT[n]; d = dict(name=n, pbrMetallicRoughness=dict(baseColorFactor=[*f['color'], f.get('alpha', 1)], roughnessFactor=f['rough'], metallicFactor=f['metal']))
            if 'alpha' in f: d['alphaMode'] = 'BLEND'; d['doubleSided'] = True
            if 'emit' in f: d['emissiveFactor'] = list(f['emit'])
        else:
            q = MATS[n]; d = dict(name='furn_' + n, pbrMetallicRoughness=dict(baseColorTexture=tex(q['base_color'])))
            if 'orm' in q: t = tex(q['orm']); d['pbrMetallicRoughness']['metallicRoughnessTexture'] = t; d['occlusionTexture'] = dict(t); d['normalTexture'] = tex(q['normal'])
            else: d['pbrMetallicRoughness'].update(roughnessFactor=q['roughness'], metallicFactor=0)
            if n == 'decal': d['alphaMode'] = 'MASK'; d['alphaCutoff'] = .35
        mt.append(d); mi[n] = len(mt) - 1; return mi[n]
    idn = {}; turn = lambda a: np.stack([a[:, 0], a[:, 2], -a[:, 1]], 1).astype(np.float32); kids = []
    for node_, (piv, L) in groups.items():
        pr = []
        for mat, V, N, UV, UV1, C, T in L:
            c = np.column_stack([np.clip(C * 255 + .5, 0, 255), np.full(len(C), 255)]).astype(np.uint8); uv = UV.astype(np.float32).copy(); uv[:, 1] = 1 - uv[:, 1]; it = np.uint16 if len(V) < 65535 else np.uint32
            pr.append(dict(attributes=dict(POSITION=acc(turn(V - np.array(piv)), 5126, 'VEC3', 34962, True), NORMAL=acc(turn(N), 5126, 'VEC3', 34962), TEXCOORD_0=acc(uv, 5126, 'VEC2', 34962), TEXCOORD_1=acc((np.clip(UV1, 0, 1) * 65535).astype(np.uint16), 5123, 'VEC2', 34962, norm=True), COLOR_0=acc(c, 5121, 'VEC4', 34962, norm=True)), indices=acc(T.ravel().astype(it), 5123 if it is np.uint16 else 5125, 'SCALAR', 34963), material=material(mat)))
        me.append(dict(name=f'{name}_{node_}', primitives=pr)); q = groups[par[node_]][0] if par.get(node_) in groups else (0, 0, 0); p = np.subtract(piv, q); nd.append(dict(name=node_, mesh=len(me) - 1, translation=[float(p[0]), float(p[2]), float(-p[1])])); idn[node_] = len(nd) - 1
    for n_, i in idn.items():
        if par.get(n_) in idn: nd[idn[par[n_]]].setdefault('children', []).append(i)
        else: kids.append(i)
    cnt = {}
    for sx, sy, sz, x, y, z, n_ in cols:
        cnt[n_] = cnt.get(n_, 0) + 1; piv = groups.get(n_, ((0, 0, 0),))[0]; v = np.array([(a * sx / 2, b * sy / 2, c * sz) for a in (-1, 1) for b in (-1, 1) for c in (0, 1)]) + (x, y, z) - np.array(piv); T = np.array([(0, 1, 3), (0, 3, 2), (4, 6, 7), (4, 7, 5), (0, 4, 5), (0, 5, 1), (2, 3, 7), (2, 7, 6), (0, 2, 6), (0, 6, 4), (1, 5, 7), (1, 7, 3)], np.uint16)
        nm = f'UCX_{name}_{n_}_{cnt[n_]:02d}'; me.append(dict(name=nm, primitives=[dict(attributes=dict(POSITION=acc(turn(v), 5126, 'VEC3', 34962, True)), indices=acc(T.ravel(), 5123, 'SCALAR', 34963))])); nd.append(dict(name=nm, mesh=len(me) - 1, translation=[piv[0], piv[2], -piv[1]])); kids.append(len(nd) - 1)
    for n_, p in anch.items(): nd.append(dict(name=n_, translation=[p[0], p[2], -p[1]])); kids.append(len(nd) - 1)
    nd.append(dict(name=name, children=kids)); J = dict(asset=dict(version='2.0', generator='assets-src/furniture/fx.py'), scene=0, scenes=[dict(nodes=[len(nd) - 1])], nodes=nd, meshes=me, materials=mt, accessors=ac, bufferViews=bv, buffers=[dict(byteLength=len(B))])
    if im: J.update(images=im, textures=tx, samplers=[dict(magFilter=9729, minFilter=9987, wrapS=10497, wrapT=10497)])
    j = json.dumps(J, separators=(',', ':')).encode(); j += b' ' * (-len(j) % 4); B.extend(b'\0' * (-len(B) % 4))
    with open(path, 'wb') as f: f.write(struct.pack('<III', 0x46546C67, 2, 12 + 8 + len(j) + 8 + len(B)) + struct.pack('<II', len(j), 0x4E4F534A) + j + struct.pack('<II', len(B), 0x004E4942) + bytes(B))
def weld(V, N, UV, T):
    k = np.round(np.column_stack([V * 2e5, N * 500, UV * 2e4])).astype(np.int64); r = np.random.default_rng(1).integers(1, 1 << 62, (2, 8), dtype=np.int64); h = (k * r[0]).sum(1) ^ ((k * r[1]).sum(1) >> 1); _, i, inv = np.unique(h, return_index=True, return_inverse=True); return i, inv.ravel()[T]
def catalog(e):
    import fcntl; p = os.path.join(OUT, 'catalog.json')
    with open(os.path.join(ROOT, '.tmp', 'furn_cat.lock'), 'w') as lk: fcntl.flock(lk, fcntl.LOCK_EX); L = json.load(open(p)) if os.path.exists(p) else []; L = [q for q in L if q['name'] != e['name']] + [e]; json.dump(sorted(L, key=lambda q: q['name']), open(p, 'w'), indent=1)
def build(name, preview=True, export=True, keep=False, reset=True):
    fn, tags, notes, opt = ASSETS[name]; reset and kit.reset(); begin(name); fn(); P = S.parts; nodes = [n for n in S.nodes if any(p['node'] == n for p in P)]; G = {}; ob = []; off = {n: np.array([0, -40. * i, 0]) for i, n in enumerate(nodes)}
    for n in nodes:
        L = []
        for m in dict.fromkeys(p['mat'] for p in P if p['node'] == n):
            ps = [p for p in P if p['node'] == n and p['mat'] == m]; o = np.cumsum([0] + [len(p['V']) for p in ps]); V, N, UV = [np.concatenate([p[k] for p in ps]) for k in ('V', 'N', 'UV')]; T = np.concatenate([p['T'] + q for p, q in zip(ps, o)]); A = np.concatenate([np.full((len(p['V']), 2), (p['tone'], p['rt'])) for p in ps]); i, T = weld(V, N, UV, T); L.append([m, V[i], N[i], UV[i], A[i], T])
        G[n] = L; o = np.cumsum([0] + [len(q[1]) for q in L]); ob.append(('b_' + n, np.concatenate([q[1] for q in L]) + off[n], np.concatenate([q[2] for q in L]), np.concatenate([q[5] + k for q, k in zip(L, o) if q[0] not in ('decal', 'glass', 'window_lit')] or [np.zeros((0, 3), int)])))
    nt = sum(len(q[5]) for L in G.values() for q in L); R = _bake(ob, opt.get('floor', True), 18 if nt > 2e5 else 36); groups = {}; objs = []; allV = np.concatenate([q[1] for L in G.values() for q in L]); lo, hi = allV.min(0), allV.max(0)
    for n in nodes:
        k = 0; out = []
        for m, V, N, UV, A, T in G[n]: c = len(V); ao, ed = R[('b_' + n, 'ao')][k:k + c], R[('b_' + n, 'ed')][k:k + c]; k += c; C, w, g = tint(MATS.get(m, {}).get('kind', 'flat'), m, V, N, ao, ed, A[:, 0], A[:, 1], opt); out.append((m, V, N, UV, np.stack([w, g], 1), C, T))
        groups[n] = (S.nodes[n], out)
        if preview or keep: o = np.cumsum([0] + [len(q[1]) for q in out]); objs.append(_obj(n, *[np.concatenate([q[i] for q in out]) for i in (1, 2, 3)], np.concatenate([q[6] + k for q, k in zip(out, o)]), np.concatenate([np.full(len(q[6]), i) for i, q in enumerate(out)]), [bmat(q[0]) for q in out], np.concatenate([q[5] for q in out])))
    if export:
        d = hi - lo; c = S.cols or ([(d[0], d[1], d[2], (lo[0] + hi[0]) / 2, (lo[1] + hi[1]) / 2, lo[2], 'body')] if opt.get('col', True) else []); os.makedirs(OUT, exist_ok=True); f = os.path.join(OUT, name + '.glb'); write_glb(f, name, groups, c, S.anch, S.par)
        mv = [n for n in nodes if n != 'body']; catalog(dict(name=name, file=f'furniture/{name}.glb', size=[round(float(x), 3) for x in d], tris=int(nt), tags=tags, sockets={k: [round(float(x), 3) for x in p] for k, p in S.anch.items()}, moving={n: dict(pivot=[round(float(x), 3) for x in S.nodes[n]], **({'parent': S.par[n]} if n in S.par else {})) for n in mv}, notes=notes)); print(f'ASSET {name} {nt} tris {np.round(d, 2)} {os.path.getsize(f) // 1024} KB', flush=True)
    if preview: shoot(name, objs, lo, hi, opt.get('views', ((-.7, -1.6, .55),)), opt)
    return (objs, lo, hi) if keep else objs
def shoot(name, objs, lo, hi, views, opt={}, size=(900, 640), samples=28, room=True, expo=0.):
    """Studio-like room: warm plaster, oak floor, window light from the left, a lamp-warm fill. view = (dx, dy, dz[, zoom[, tx, ty, tz]])."""
    s = bpy.context.scene; s.cycles.samples = samples; s.cycles.use_denoising = True; s.render.resolution_x, s.render.resolution_y = size; s.view_settings.view_transform = 'AgX'; s.view_settings.look = 'AgX - Medium High Contrast'; s.view_settings.exposure = expo; lo, hi = np.array(lo), np.array(hi); mid = (lo + hi) / 2; r = np.linalg.norm(hi - lo) / 2; made = []
    def add(n, d): o = bpy.data.objects.new(n, d); s.collection.objects.link(o); made.append(o); return o
    def light(p, sz, e, c): l = bpy.data.lights.new('l', 'AREA'); l.shape = 'RECTANGLE'; l.size, l.size_y = sz; l.energy = e; l.color = c; o = add('l', l); o.location = p; o.rotation_euler = (Vector(mid) - Vector(p)).to_track_quat('-Z', 'Y').to_euler(); o.visible_camera = False
    k = max(r, .05); light(mid + np.array([-2.6, -1.6, 1.6]) * k, (1.6 * k, 2.4 * k), 150 * k * k, (.93, .97, 1)); light(mid + np.array([2.6, -2.2, 1.2]) * k, (2 * k, 2 * k), 38 * k * k, (1, .84, .66)); light(mid + np.array([.8, 1.4, 2.6]) * k, (1.2 * k, 1.2 * k), 45 * k * k, (1, .93, .84))
    s.world.use_nodes = True; bg = next(n for n in s.world.node_tree.nodes if n.type == 'BACKGROUND'); bg.inputs[0].default_value = (.60, .58, .55, 1); bg.inputs[1].default_value = .35
    fz = -.0005 if opt.get('floor', True) else lo[2] - .0005
    if room: fl = kit.mesh('floor_', [(-60, -60, fz), (60, -60, fz), (60, 60, fz), (-60, 60, fz)], [(0, 1, 2, 3)], kit.material('floor_', (.20, .17, .14), .55)); made.append(fl)
    c = add('cam', bpy.data.cameras.new('cam')); s.camera = c; out = []; c.data.clip_start = .005
    for i, v in enumerate(views):
        d = np.array(v[:3], float); d /= np.linalg.norm(d); z = v[3] if len(v) > 3 else 1; t = np.array(v[4:7]) if len(v) > 4 else mid; c.data.lens = 60; c.location = t + d * r * 3.75 / z; c.rotation_euler = (-Vector(d)).to_track_quat('-Z', 'Y').to_euler(); c.data.dof.use_dof = False
        s.render.filepath = os.path.join(ROOT, 'shots', 'blender', f'furn_{name}_{i}.png'); bpy.ops.render.render(write_still=True); out.append(s.render.filepath)
    for o in made: bpy.data.objects.remove(o)
    return out

def lineup(names, title, export=True, size=(1500, 760), samples=20, view=(-.35, -1.6, .5), gap=.12, cols=None):
    """Builds several assets and photographs them side by side in rows, which costs one render."""
    import traceback, time
    kit.reset(); K = []
    for n in names:
        t = time.time()
        try: o, lo, hi = build(n, False, export, True, False); [setattr(q, 'hide_render', True) for q in o]; K.append((o, lo, hi)); print(f'  {time.time() - t:.1f}s', flush=True)
        except Exception: print('FAILED', n); traceback.print_exc()
    cols = cols or len(K); y = 0; L, H_ = [], []
    for r in range(0, len(K), cols):
        row = K[r:r + cols]; g = gap * max(max((h - l)[0] for _, l, h in row), .2); w = sum((h - l)[0] for _, l, h in row) + g * (len(row) - 1); x = -w / 2; dep = max((h - l)[1] for _, l, h in row)
        for o, l, h in row:
            d = np.array([x - l[0], y - h[1] - (dep - (h - l)[1]) / 2 * 0, -l[2]]); x += (h - l)[0] + g
            for q in o: q.location = q.location + Vector(d); q.hide_render = False
            L.append(l + d); H_.append(h + d)
        y -= dep + g * 2 + max((h - l)[2] for _, l, h in row) * .55
    bpy.context.view_layer.update(); lo, hi = np.min(L, 0), np.max(H_, 0); ob = [q for o, *_ in K for q in o]; asp = size[0] / size[1]; dd = hi - lo; r = np.linalg.norm(dd) / 2; need = max(dd[0] / asp, dd[2] + dd[1] * .35) * 1.12; z = (2 * r * 3.75 * 18 / 60 / asp) / need * 1.0
    shoot(title, ob, lo, hi, ((*view, max(1, z)),), size=size, samples=samples)
