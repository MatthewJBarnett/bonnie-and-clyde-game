"""Nature library for Unreal (Nanite, all opaque geometry). Meshes are numpy arrays; Blender renders them for review; GLBs are written directly.
Vertex colour RGBA is data, not a tint:  R = branch bend weight (0 trunk .. 1 twig tips), G = phase (one value per limb plus a little per spray),
B = sky occlusion (1 open), A = leaf flutter (0 on wood and at leaf bases, 1 at leaf tips).
Leaf textures: four leaves side by side (u), upper half of the image = upper face, lower half = underside: a two sided material adds 0.5 to v on back faces.
<name>_T.jpg is the translucency mask (white lets light through). Textures sit in SourceArt/nature/textures and are shared by all variants through relative URIs."""
import os, json, struct, math, sys   # kit (Blender) is only loaded by the review renders: generation is plain numpy
[os.environ.setdefault(k, '1') for k in ('OMP_NUM_THREADS', 'OPENBLAS_NUM_THREADS')]
import numpy as np
from PIL import Image
ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..')); OUT = os.path.join(ROOT, 'unreal', 'BonnieClyde', 'SourceArt', 'nature'); TEX = os.path.join(OUT, 'textures'); os.makedirs(TEX, exist_ok=True); CACHE = os.path.join(ROOT, '.tmp', 'nature'); os.makedirs(CACHE, exist_ok=True)
Z = np.array([0, 0, 1.])
def nz(v): v = np.asarray(v, float); return v / np.maximum(np.linalg.norm(v, axis=-1, keepdims=True), 1e-9)
def hx(h): return np.array([int(h[i:i + 2], 16) / 255 for i in (0, 2, 4)])
def sm(a, b, x): t = np.clip((np.asarray(x, float) - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)

# ================= periodic image noise ==================
def pn(h, w, fy, fx, rng):
    g = rng.random((fy, fx)); y = np.arange(h) * fy / h; x = np.arange(w) * fx / w; yi, xi = y.astype(int), x.astype(int); a, b = y - yi, x - xi
    a = (a ** 3 * (a * (a * 6 - 15) + 10))[:, None]; b = (b ** 3 * (b * (b * 6 - 15) + 10))[None]; G = lambda i, j: g[np.ix_((yi + i) % fy, (xi + j) % fx)]
    return (G(0, 0) * (1 - b) + G(0, 1) * b) * (1 - a) + (G(1, 0) * (1 - b) + G(1, 1) * b) * a
def fbm(h, w, fy, fx, rng, o=5, g=.5):
    r = 0; a = 1; t = 0
    for i in range(o):
        if fy * 2 ** i > h or fx * 2 ** i > w: break
        r = r + a * pn(h, w, fy * 2 ** i, fx * 2 ** i, rng); t += a; a *= g
    return r / t
def nrm01(x): lo, hi = np.percentile(x, .5), np.percentile(x, 99.5); return np.clip((x - lo) / (hi - lo), 0, 1)
def cells(h, w, ny, nx, rng, wx=0, wy=0, jit=.8):
    """Periodic Worley: distance to nearest edge approximation (F2-F1), F1, id. Warps are in cells."""
    from scipy.spatial import cKDTree
    J, I = np.mgrid[0:ny, 0:nx]; px = (I + .5 + (J % 2) * .5 + rng.uniform(-.5, .5, I.shape) * jit) % nx; py = (J + .5 + rng.uniform(-.5, .5, I.shape) * jit) % ny
    yy, xx = np.mgrid[0:h, 0:w]; X = (xx / w * nx + wx) % nx; Y = (yy / h * ny + wy) % ny; d, i = cKDTree(np.c_[px.ravel(), py.ravel()], boxsize=(nx, ny)).query(np.stack([X, Y], -1).reshape(-1, 2), 2, workers=1)
    d = d.reshape(h, w, 2); return d[..., 1] - d[..., 0], d[..., 0], i.reshape(h, w, 2)[..., 0]
def blur(a, s):
    from scipy.ndimage import gaussian_filter
    return gaussian_filter(a, s if a.ndim == 2 else (s, s, 0), mode='wrap')
def hnormal(H, s):
    dx = (np.roll(H, -1, 1) - np.roll(H, 1, 1)) / 2 * s; dy = (np.roll(H, -1, 0) - np.roll(H, 1, 0)) / 2 * s; return nz(np.stack([-dx, dy, np.ones_like(H)], -1)) * .5 + .5
def ramp(x, *stops):
    xs = [s[0] for s in stops]; cs = np.array([hx(s[1]) for s in stops]); return np.stack([np.interp(x, xs, cs[:, i]) for i in range(3)], -1)
def mix(a, b, t): t = np.asarray(t)[..., None]; return np.asarray(a) * (1 - t) + np.asarray(b) * t

def save(name, arr, q=93):
    a = (np.clip(arr, 0, 1) * 255 + .5).astype(np.uint8); Image.fromarray(a).save(os.path.join(TEX, name + '.jpg'), quality=q, subsampling=0 if name.endswith(('_N', '_ORM')) else 1)
MATS = {}
def mat(name, two=False, leaf=False, nscale=1., tex=None, trans=0.): MATS[name] = dict(tex=tex or name, two=two, leaf=leaf, ns=nscale, trans=trans); return name
def texset(name, col, H, nstr, rough, ao=None, trans=None):
    """col sRGB, H height in texels, rough 0..1."""
    save(name + '_C', col); save(name + '_N', hnormal(H, nstr), 95); h, w = H.shape
    if ao is None: ao = np.clip(1 - np.clip(blur(H, w / 90) - H, 0, None) / (np.std(H) * 3 + 1e-6), .25, 1)
    save(name + '_ORM', np.stack([ao, np.broadcast_to(rough, H.shape), np.zeros_like(H)], -1))
    if trans is not None: save(name + '_T', np.broadcast_to(trans, H.shape))
def have(name): return os.path.exists(os.path.join(TEX, name + '_C.jpg')) and '--tex' not in sys.argv

# ================= mesh arrays ==================
class M:
    """p, n, u, c (rgba), f (triangles), m (material index per triangle)."""
    def __init__(s, *a): s.a = a if a else (np.zeros((0, 3)), np.zeros((0, 3)), np.zeros((0, 2)), np.zeros((0, 4)), np.zeros((0, 3), int), np.zeros(0, int))
    p, n, u, c, f, m = (property(lambda s, i=i: s.a[i]) for i in range(6))
    @property
    def tris(s): return len(s.f)
def join(L):
    L = [x for x in L if len(x.p)]; 
    if not L: return M()
    off = np.cumsum([0] + [len(x.p) for x in L[:-1]]); return M(*[np.concatenate([x.a[i] for x in L]) for i in range(4)], np.concatenate([x.f + o for x, o in zip(L, off)]), np.concatenate([x.m for x in L]))
def quads(F): F = np.asarray(F, int); return np.concatenate([F[:, [0, 1, 2]], F[:, [0, 2, 3]]])
def normals(P, F):
    a, b, c = P[F[:, 0]], P[F[:, 1]], P[F[:, 2]]; fn = np.cross(b - a, c - a); N = np.zeros_like(P); [np.add.at(N, F[:, i], fn) for i in range(3)]; return nz(N)
def make(P, F, U=None, C=(0, 0, 1, 0), m=0, N=None):
    P = np.asarray(P, float).reshape(-1, 3); F = np.asarray(F, int); F = quads(F) if F.shape[1] == 4 else F; k = len(P)
    return M(P, normals(P, F) if N is None else np.asarray(N, float), np.zeros((k, 2)) if U is None else np.asarray(U, float), np.broadcast_to(np.asarray(C, float), (k, 4)).copy(), F, np.full(len(F), m))
def xf(x, R=None, t=(0, 0, 0), s=1.):
    P = x.p * s; N = x.n
    if R is not None: P = P @ R.T; N = N @ R.T
    return M(P + np.asarray(t), N, x.u, x.c.copy(), x.f, x.m)
def rotz(a): c, s = math.cos(a), math.sin(a); return np.array([[c, -s, 0], [s, c, 0], [0, 0, 1.]])
def rot(axis, a):
    k = nz(axis); K = np.array([[0, -k[2], k[1]], [k[2], 0, -k[0]], [-k[1], k[0], 0]]); return np.eye(3) + math.sin(a) * K + (1 - math.cos(a)) * K @ K
def frames(d, up):
    """Rotation matrices with x along d and z near up. (n,3) each -> (n,3,3) columns x,y,z."""
    d = nz(d); y = nz(np.cross(up, d)); z = np.cross(d, y); return np.stack([d, y, z], -1)
def scatter(T, which, R, pos, scale, wind=None, phase=None, ao=None):
    """Instances templates T[which[i]] and bakes them into one mesh. Template C: r adds to wind, g adds to phase, b multiplies, a kept."""
    out = []
    for k, t in enumerate(T):
        i = np.nonzero(which == k)[0]
        if not len(i) or not len(t.p): continue
        n = len(i); v = len(t.p); P = np.einsum('nij,vj->nvi', R[i], t.p) * scale[i][:, None, None] + pos[i][:, None]; N = np.einsum('nij,vj->nvi', R[i], t.n)
        C = np.repeat(t.c[None], n, 0)
        if wind is not None: C[..., 0] = np.clip(wind[i][:, None] + C[..., 0] * .15, 0, 1)
        if phase is not None: C[..., 1] = (phase[i][:, None] + C[..., 1] * .12) % 1
        if ao is not None: C[..., 2] *= ao[i][:, None]
        out.append(M(P.reshape(-1, 3), N.reshape(-1, 3), np.tile(t.u, (n, 1)), C.reshape(-1, 4), (t.f[None] + (np.arange(n) * v)[:, None, None]).reshape(-1, 3), np.tile(t.m, n)))
    return join(out)

def tube(pts, rad, sides, C=(0, 0, 1, 0), m=0, tile=.8, vs=None, cap=True, disp=None, uv0=0., reps=None):
    """Simple tube with parallel frames. tile: metres per texture repeat. disp(P, ang, v, u)->metres outward."""
    pts = np.asarray(pts, float); n = len(pts); rad = np.broadcast_to(np.asarray(rad, float), n); T = nz(np.gradient(pts, axis=0)); a = np.array([1., 0, 0]) if abs(T[0][0]) < .8 else np.array([0, 1., 0]); u = nz(np.cross(T[0], a)); UU = np.empty((n, 3))
    for i in range(n): u = nz(u - T[i] * np.dot(u, T[i])); UU[i] = u
    W = np.cross(T, UU); ang = np.linspace(0, 2 * np.pi, sides + 1); D = np.cos(ang)[None, :, None] * UU[:, None] + np.sin(ang)[None, :, None] * W[:, None]
    rp = reps or max(1, round(2 * np.pi * rad.max() / tile)); seg = np.r_[0, np.linalg.norm(np.diff(pts, axis=0), axis=1)]; k = rp / np.maximum(2 * np.pi * np.maximum(rad, rad.max() * .5), 1e-4); v = np.cumsum(seg * k) + uv0 if vs is None else vs
    uu = np.broadcast_to(np.linspace(0, rp, sides + 1), (n, sides + 1)); vv = np.broadcast_to(v[:, None], uu.shape); r = rad[:, None] * np.ones_like(uu)
    if disp is not None: r = r + disp(pts, ang, vv, uu)
    P = pts[:, None] + D * r[..., None]; w = sides + 1; i, j = np.mgrid[0:n - 1, 0:sides]; b = (i * w + j).ravel(); F = np.c_[b, b + 1, b + w + 1, b + w]; F3 = quads(F); P = P.reshape(-1, 3)
    if disp is None: N = D.reshape(-1, 3).copy()
    else: N = normals(P, F3).reshape(n, w, 3); q = N[:, 0] + N[:, -1]; N[:, 0] = N[:, -1] = nz(q); N = N.reshape(-1, 3)
    C = np.asarray(C, float); C = np.broadcast_to(C[:, None] if C.ndim == 2 else C, (n, w, 4)).reshape(-1, 4).copy(); U = np.c_[uu.ravel(), vv.ravel()]; o = M(P, N, U, C, F3, np.full(len(F3), m))
    if cap and rad[-1] > .002:
        c = len(P); e = pts[-1] + T[-1] * rad[-1] * .4; o = M(np.r_[P, [e]], np.r_[N, [T[-1]]], np.r_[U, [[.5, v[-1] + .02]]], np.r_[C, C[-1:]], np.r_[F3, [(c - w + j, c - w + j + 1, c) for j in range(sides)]], np.full(len(F3) + sides, m))
    return o
def curve(p, d, L, rng, n=7, wob=.12, bend=(0, 0, 0)):
    p = np.asarray(p, float); d = nz(d); pts = [p]
    for i in range(n - 1): d = nz(d + rng.normal(0, wob, 3) + np.asarray(bend, float) / n); p = p + d * L / (n - 1); pts.append(p)
    return np.array(pts)
def at(pts, t): x = np.clip(t, 0, .9999) * (len(pts) - 1); i = int(x); f = x - i; return pts[i] * (1 - f) + pts[i + 1] * f, nz(pts[i + 1] - pts[i])

# ================= leaves ==================
def leafmesh(shape, rows, mid=True, fold=.18, curl=.12, wave=0., cell=0, ncell=4, W=1., flutter=(0, 1), rng=None, uvw=1.):
    """Unit length leaf along +x, width W, normal +z. shape(t) half width 0..1. rows: t of the inner rows. 'mid' adds a midrib vertex per row."""
    P = [(0, 0, 0)]; Q = [(0, 0)]; R = []; 
    for t in rows:
        w = float(shape(t)); s = -1; ix = []
        for q in ((-1, 0, 1) if mid else (-1, 1)):
            y = q * w * W / 2; ix.append(len(P)); P.append((t, y, abs(y) * fold - curl * t * t + (rng.normal(0, wave) if rng is not None and q else 0))); Q.append((t, q * w))
        R.append(ix)
    P.append((1, 0, -curl)); Q.append((1, 0)); e = len(P) - 1; F = []; r = R[0]
    F += [(0, r[k + 1], r[k])[::-1] for k in range(len(r) - 1)]
    for a, b in zip(R, R[1:]):
        for k in range(len(a) - 1): F += [(a[k], b[k], b[k + 1])[::-1], (a[k], b[k + 1], a[k + 1])[::-1]]
    F += [(R[-1][k], e, R[-1][k + 1])[::-1] for k in range(len(r) - 1)]; P = np.array(P, float); Q = np.array(Q, float); F = np.array(F)[:, ::-1]
    N = normals(P, F)
    if N[:, 2].mean() < 0: F = F[:, ::-1]; N = -N
    U = np.c_[(cell + .5 + Q[:, 1] * .46 * uvw) / ncell, .5 + (.02 + .96 * Q[:, 0]) * .5]; C = np.c_[Q[:, 0] * .2, 0 * Q[:, 0], np.ones(len(P)), flutter[0] + (flutter[1] - flutter[0]) * Q[:, 0]]; return M(P, N, U, C, F, np.ones(len(F), int))
def fan(shape, W, cell, fold=.16, curl=.1, ts=(.28, .68), ncell=4):
    """Cheap six triangle leaf: hexagon round a lowered midpoint."""
    a, b = ts; P = [(0, 0, 0)]; Q = [(0, 0)]
    for t, q in ((a, 1), (b, 1), (1, 0), (b, -1), (a, -1)): w = float(shape(t)); P.append((t, q * w * W / 2, w * W / 2 * fold * 2 * (q != 0) - curl * t * t)); Q.append((t, q * w))
    P.append((.5, 0, -curl * .25)); Q.append((.5, 0)); F = np.array([(6, i, (i + 1) % 6) for i in range(6)]); P = np.array(P); Q = np.array(Q, float); N = normals(P, F)
    if N[:, 2].mean() < 0: F = F[:, ::-1]; N = -N
    U = np.c_[(cell + .5 + Q[:, 1] * .46) / ncell, .5 + (.02 + .96 * Q[:, 0]) * .5]; C = np.c_[Q[:, 0] * .2, 0 * Q[:, 0], np.ones(7), Q[:, 0]]; return M(P, N, U, C, F, np.ones(6, int))
def kite(W, cell, t=.42, fold=.2, curl=.12, ncell=4):
    """Four triangle leaflet."""
    P = np.array([(0, 0, 0), (t, -W / 2, W * fold), (t, 0, 0), (t, W / 2, W * fold), (1, 0, -curl)]); Q = np.array([(0, 0), (t, -1), (t, 0), (t, 1), (1, 0.)]); F = np.array([(0, 1, 2), (0, 2, 3), (1, 4, 2), (2, 4, 3)]); N = normals(P, F)
    U = np.c_[(cell + .5 + Q[:, 1] * .46) / ncell, .5 + (.02 + .96 * Q[:, 0]) * .5]; return M(P, N, U, np.c_[Q[:, 0] * .2, 0 * Q[:, 0], np.ones(5), Q[:, 0]], F, np.ones(4, int))

def paint_leaf(name, cols, under, shape, rng, size=2048, vein=9, vang=.9, vcol='a9b070', vstr=.5, gloss=.45, spots=.4, edge=.5, trans=.6, tert=1., brown='6b4a24', parallel=False, yellow=0., wavy=.03, purple=None, own=.2):
    """Paints the 4 x 2 leaf atlas from vein geometry. cols: four sRGB hex strings, one per leaf."""
    h = size // 2; w = size // 4; Cc = np.zeros((size, size, 3)); H = np.zeros((size, size)); R = np.zeros((size, size)); T = np.zeros((size, size))
    y, x = np.mgrid[0:h, 0:w]; t = np.clip((1 - (y + .5) / h - .02) / .96, 0, 1); q0 = ((x + .5) / w - .5) / .46; hw = np.maximum(shape(t.ravel()).reshape(t.shape), .02); e = np.abs(q0) / hw
    for k in range(4):
        n1 = fbm(h, w, 6, 3, rng, 5); n2 = fbm(h, w, 40, 20, rng, 4); q = q0 + (n1 - .5) * wavy
        if parallel: vv = np.exp(-((((q * vein) % 1) - .5) / .16) ** 2) * .6
        else:
            s = np.where(q > 0, .5, 0.) ; ph = (t - np.abs(q) * vang * (1 - .25 * np.abs(q)) * (w / h) * 1.0 + s / vein * .8) * vein; fr = np.abs(((ph + .5) % 1) - .5); vv = np.exp(-(fr / (.05 + .02 * (1 - e.clip(0, 1)))) ** 2) * (1 - .55 * e.clip(0, 1))
        mr = np.exp(-(q / (.028 * (1.25 - t))) ** 2); f2, f1, _ = cells(h, w, 74, 37, rng, (n2 - .5) * 1.2, (n2 - .5) * 1.2); net = np.exp(-(f2 / .1) ** 2) * tert
        base = hx(cols[k]); c = base * (1 + (n1 - .5)[..., None] * .5 + (n2 - .5)[..., None] * .22); c = mix(c, hx('b7a23f'), np.clip((n1 - .52) * 5 + e * .5, 0, 1) * yellow)
        vc = hx(vcol); c = mix(c, vc, np.clip(vv * vstr * .55 + mr * vstr * 1.1 + net * .10, 0, 1))
        sp = sm(.76, .82, fbm(h, w, 22, 11, rng, 3) + .1 * rng.random()) * spots; c = mix(c, hx(brown), sp * .85); ed = sm(.80, 1.06, e + (n2 - .5) * .5 + (n1 - .5) * .5) * edge * rng.uniform(.4, 1); c = mix(c, hx(brown), ed); 
        if purple: c = mix(c, hx(purple), sm(.4, .9, n1 + e * .3) * .5)
        uh = hx(under); ratio = base / max(base.mean(), .01); cu = (uh * (1 - own) + (uh.mean() * ratio if own < .5 else base * 1.08) * own) * (1 + (n1 - .5)[..., None] * .3); cu = mix(cu, vc * 1.05, np.clip(vv * .4 + mr * .8 + net * .15, 0, 1)); cu = mix(cu, hx(brown), np.clip(ed * .8 + sp * .7, 0, 1))
        hh = -(vv * 1.6 + mr * 3 + net * .5) + blur(n2, 2) * 2; rr = gloss + (n2 - .5) * .25 + sp * .3 + ed * .25; tt = trans * (1 - .55 * vv - .8 * mr - .25 * net * .5) * (1 - .7 * sp) * (.8 + .4 * n1)
        X = slice(k * w, (k + 1) * w); Cc[:h, X] = c; Cc[h:, X] = cu; H[:h, X] = hh; H[h:, X] = -hh * 1.2; R[:h, X] = rr; R[h:, X] = np.clip(rr + .25, 0, .95); T[:h, X] = T[h:, X] = tt
    texset(name, Cc, H, .55, np.clip(R, .2, .97), np.ones_like(H), T)

# ================= tree skeleton ==================
def tree(rng, trunks, attr, step=.3, infl=2.2, kill=.55, trop=(0, 0, .05), noise=.25, iters=260, keep=.0):
    """Space colonisation. trunks: list of (points, parent index or -1). Returns pos, parent."""
    from scipy.spatial import cKDTree
    pos = []; par = []
    for pts, pa in trunks:
        for i, p in enumerate(pts): pos.append(p); par.append(len(pos) - 2 if i else pa)
    pos = list(map(np.asarray, pos)); A = np.asarray(attr, float); kids = {}
    trop = np.asarray(trop, float)
    for it in range(iters):
        if not len(A): break
        N = np.array(pos); d, i = cKDTree(N).query(A, workers=1); far = d > infl; act = ~far
        if not act.any():
            j = np.argmin(d); act = np.zeros(len(A), bool); act[j] = True      # reach the nearest cluster with a leader
        S = np.zeros_like(N); np.add.at(S, i[act], nz(A[act] - N[i[act]])); ix = np.unique(i[act]); D = nz(S[ix]); D = nz(D + trop + rng.normal(0, noise, D.shape)); add = 0
        for k, dd in zip(ix, D):
            q = N[k] + dd * step; old = kids.setdefault(int(k), [])
            if any(np.dot(dd, o) > .93 for o in old) or len(old) > 3: continue
            old.append(dd); pos.append(q); par.append(int(k)); add += 1
        N2 = np.array(pos[-add:]) if add else None
        if not add: A = A[~act] if act.any() else A[1:]; continue
        d2, _ = cKDTree(N2).query(A); A = A[(d2 > kill)]
    return np.array(pos), np.array(par)
def finish(pos, par, r_tip, r_base, n=2.2, smooth=3, gnarl=0., gf=.6, rng=None, sag=0., taper=None, ntrunk=0):
    """Radii by the pipe model, smoothing, gnarl, sag. Returns dict skeleton."""
    N = len(pos); kid = [[] for _ in range(N)]
    for i, p in enumerate(par):
        if p >= 0: kid[p].append(i)
    a = np.zeros(N); 
    for i in range(N - 1, -1, -1):
        a[i] = a[i] if a[i] > 0 else 1
        if par[i] >= 0: a[par[i]] += a[i]
    # parents always precede children except grafted trunks, whose index is higher than their parent too
    r = a ** (1 / n); k = (r_base - r_tip) / max(r[0] - 1, 1e-6); r = r_tip + (r - 1) * k
    if taper is not None: r[:ntrunk] = np.maximum(r[:ntrunk], taper)
    main = np.full(N, -1)
    for i in range(N):
        if kid[i]: main[i] = max(kid[i], key=lambda c: (r[c], c < ntrunk))
    P = pos.copy(); idx = np.nonzero((par >= 0) & (main >= 0))[0]
    th = idx[r[idx] > max(r_base * .15, r_tip * 4)]; up = np.where((par[th] >= 0), par[th], th)     # forks swell instead of stepping
    for _ in range(14): q = r.copy(); same = main[up] == th; q[th] = np.where(same, r[th] * .5 + (r[up] + r[main[th]]) * .25, r[th] * .75 + r[main[th]] * .25); r = np.maximum(q, r * .9 + 0) if False else q
    for _ in range(smooth): Q = P.copy(); Q[idx] = P[idx] * .5 + (P[par[idx]] + P[main[idx]]) * .25; P = Q
    if gnarl and rng is not None:
        K = rng.normal(0, 1, (10, 3)); K = nz(K) * gf * rng.uniform(1, 5, (10, 1)); ph = rng.random((10, 3)) * 7; A = nz(rng.normal(0, 1, (10, 3))) / np.linalg.norm(K, axis=1, keepdims=True) ** .8
        g = sum(np.sin(P @ K[i] + ph[i][0])[:, None] * A[i] for i in range(10)); P += g * gnarl * sm(.2, 2.0, P[:, 2])[:, None]
    ln = np.zeros(N); fl = np.zeros(N)
    for i in range(N):
        if par[i] >= 0: ds = np.linalg.norm(P[i] - P[par[i]]); ln[i] = ln[par[i]] + ds; fl[i] = fl[par[i]] + ds / (r[i] + .01) ** .75
    if sag: h = np.hypot(P[:, 0], P[:, 1]); P[:, 2] -= sag * (fl / fl.max()) ** 1.5 * np.minimum(h / (h.max() + 1e-6), 1)
    limb = np.zeros(N); rnd = rng.random(N) if rng is not None else np.zeros(N)
    for i in range(N):
        p = par[i]
        if p >= 0: limb[i] = rnd[i] if (main[p] != i and r[i] > r_base * .18) or p < 0 else limb[p]
    return dict(P=P, par=par, kid=kid, main=main, r=r, flex=(fl / fl.max()), limb=limb, len=ln, base=r_base)

def sample(H, u, v):
    h, w = H.shape; x = (u % 1) * w - .5; y = ((1 - v) % 1) * h - .5; x0 = np.floor(x).astype(int); y0 = np.floor(y).astype(int); a = x - x0; b = y - y0; g = lambda i, j: H[(y0 + i) % h, (x0 + j) % w]
    return (g(0, 0) * (1 - a) + g(0, 1) * a) * (1 - b) + (g(1, 0) * (1 - a) + g(1, 1) * a) * b
def skin(S, res=.024, tile=.8, H=None, amp=.02, flare=None, young=.035, mats=(0, 0), dr=.075, rmin=0., minsides=3, broken=0., collar=.35):
    """Tubes for every chain. H: bark height 0..1 used as real displacement above radius dr. flare(z, ang, r)->factor for the trunk base."""
    from scipy.interpolate import CubicSpline
    P, par, main, r, kid = S['P'], S['par'], S['main'], S['r'], S['kid']; out = []; starts = [i for i in range(len(P)) if par[i] < 0 or main[par[i]] != i]
    for s in starts:
        ch = [s]
        while main[ch[-1]] >= 0: ch.append(main[ch[-1]])
        root = par[s] < 0
        if not root: ch = [par[s]] + ch
        ch = np.array(ch); rr = r[ch].copy(); 
        if not root: rr[0] = min(rr[1] * 1.25, r[ch[0]] * .95)
        if rr.max() < rmin or len(ch) < 2: continue
        L = np.r_[0, np.cumsum(np.maximum(np.linalg.norm(np.diff(P[ch], axis=0), axis=1), 1e-4))]; cs = CubicSpline(L, P[ch]) if len(ch) > 3 else None; f = lambda q: cs(q) if cs else np.stack([np.interp(q, L, P[ch][:, k]) for k in range(3)], -1)
        # sample positions along the chain, dense where thick
        q = [0.]; 
        while q[-1] < L[-1]:
            ra = np.interp(q[-1], L, rr); hz = np.interp(q[-1], L, P[ch][:, 2]) > 4; st = res * (2.4 if hz else 1.25) if (ra > dr and H is not None) else max(ra * (3.2 if hz else 2.2), .16 if hz else .09) if ra > .012 else .3; q.append(min(q[-1] + st, L[-1]))
        if len(q) > 2 and q[-1] - q[-2] < .02: q.pop(-2)
        q = np.array(q); pts = f(q); R = np.interp(q, L, rr); w = np.interp(q, L, S['flex'][ch]); lb = S['limb'][ch[min(1, len(ch) - 1)]]
        if not root: R = R * (1 + collar * np.exp(-((q - R[0] * .8).clip(0) / (R[0] * 1.6 + .01)) ** 2))
        C = np.c_[w, np.full(len(q), lb), np.ones(len(q)), np.zeros(len(q))]
        # split by octave of radius
        T = nz(np.gradient(pts, axis=0)); oc = np.floor(np.log2(np.maximum(R, .004) / .004)); oc = np.minimum.accumulate(oc); cut = [0] + [i for i in range(1, len(q)) if oc[i] != oc[i - 1]] + [len(q) - 1]; cut = sorted(set(cut)); v0 = 0.; 
        for a, b in zip(cut, cut[1:]):
            e = min(b + 1, len(q) - 1) if b < len(q) - 1 else b; p2 = pts[a:e + 1]; R2 = R[a:e + 1].copy(); rm = R2[0]; P2z = p2[:, 2].min(); big = rm > dr and H is not None
            hi = P2z > 4.; sides = int(np.clip(math.ceil(2 * math.pi * rm / (res * (2. if hi else 1))), 10, 190)) if big else int(np.clip(round(3 + rm * (70 if hi else 130)), minsides, 14)); rp = max(1, round(2 * np.pi * rm / tile))
            D = None
            if big or (root and flare and a == 0):
                zz = p2[:, 2]
                def D(pp, ang, vv, uu, zz=zz, R2=R2, root=root):
                    k = np.clip((R2 - .03) / .12, 0, 1)[:, None]; d = (sample(H, uu, vv) - .6) * amp * k if H is not None else 0 * uu
                    lump = (np.sin(ang * 2 + pp[:, 2:3] * 1.3 + lb * 9) + np.sin(ang * 3 - pp[:, 2:3] * 2.1 + lb * 5) * .7 + np.sin(ang + pp[:, 2:3] * 3.1)) * .022 * R2[:, None]
                    fl = R2[:, None] * (flare(zz[:, None], ang[None], lb) - 1) if (root and flare) else 0
                    x = d + lump + fl; x[:, -1] = x[:, 0]; return x
            mm = mats[0] if rm > young else mats[1]
            x = tube(p2, R2, sides, C[a:e + 1], mm, tile if rm > young else .12, None, e == len(q) - 1, D, v0, rp if rm > young else 1)
            v0 = x.u[(b - a) * (sides + 1), 1]; out.append(x)
    return join(out)
def tips(S, rmax, every=1, zmin=0):
    """Nodes that carry foliage: position, growth direction, wind, phase."""
    P, par, r = S['P'], S['par'], S['r']; i = np.nonzero((r < rmax) & (par >= 0) & (P[:, 2] > zmin))[0]; d = nz(P[i] - P[par[i]]); return i, P[i], d, S['flex'][i], S['limb'][i]
def occl(points, cell=.45, k=.5):
    """Sky occlusion per point from the density of the other points."""
    lo = points.min(0) - cell * 2; ix = ((points - lo) / cell).astype(int); G = np.zeros(ix.max(0) + 8); np.add.at(G, tuple(ix.T), 1); G /= max(np.percentile(G[G > 0], 70), 1); t = np.zeros(len(points)); dirs = [(0, 0, 1)] + [(math.cos(a), math.sin(a), b) for a in np.arange(6) * math.pi / 3 for b in (.5, 1.2)]
    for d in dirs:
        d = nz(d); s = np.zeros(len(points))
        for j in range(1, 11): q = np.clip(ix + np.round(d * j).astype(int), 0, np.array(G.shape) - 1); s += G[tuple(q.T)]
        t += np.exp(-s * k * cell)
    return np.clip(.15 + .95 * t / len(dirs), 0, 1)

# ================= output ==================
def prism(pts, r0, r1, n=8):
    a = np.linspace(0, 2 * np.pi, n, endpoint=False); c = np.c_[np.cos(a), np.sin(a), 0 * a]; P = np.r_[c * r0 + pts[0], c * r1 + pts[1]]; F = [(i, (i + 1) % n, (i + 1) % n + n) for i in range(n)] + [(i, (i + 1) % n + n, i + n) for i in range(n)] + [(0, i + 1, i) for i in range(1, n - 1)] + [(n, n + i, n + i + 1) for i in range(1, n - 1)]; return P, np.array(F)
def hull(P, k=60):
    from scipy.spatial import ConvexHull
    rng = np.random.default_rng(1); D = nz(rng.normal(0, 1, (k, 3))); Q = P[np.unique(np.argmax(P @ D.T, 0))]; h = ConvexHull(Q); u = np.unique(h.simplices); mp = np.zeros(len(Q), int); mp[u] = np.arange(len(u)); F = mp[h.simplices]; V = Q[u]; c = V.mean(0); a, b, d = (V[F[:, i]] for i in range(3)); fl = np.einsum('ij,ij->i', np.cross(b - a, d - a), a - c) < 0; F[fl] = F[fl][:, ::-1]; return V, F
def write(name, x, mats, ucx=(), extra=None):
    """GLB with float positions and normals, compact uv and colour, external textures."""
    buf = bytearray(); BV = []; AC = []; ax = lambda v: np.c_[v[:, 0], v[:, 2], -v[:, 1]]
    def acc(a, ct, ty, tgt, norm=False, mm=False):
        while len(buf) % 4: buf.append(0)
        BV.append(dict(buffer=0, byteOffset=len(buf), byteLength=a.nbytes, target=tgt)); buf.extend(a.tobytes()); d = dict(bufferView=len(BV) - 1, componentType=ct, count=len(a) if ty != 'SCALAR' else a.size, type=ty)
        if norm: d['normalized'] = True
        if mm: d.update(min=a.min(0).tolist(), max=a.max(0).tolist())
        AC.append(d); return len(AC) - 1
    pr = []
    for k in range(len(mats)):
        f = x.f[x.m == k]
        if not len(f): continue
        u, inv = np.unique(f, return_inverse=True); f = inv.reshape(-1, 3); at_ = dict(POSITION=acc(ax(x.p[u]).astype('<f4'), 5126, 'VEC3', 34962, mm=True), NORMAL=acc(ax(nz(x.n[u])).astype('<f4'), 5126, 'VEC3', 34962)); uv = np.c_[x.u[u, 0], 1 - x.u[u, 1]]
        at_['TEXCOORD_0'] = acc(np.round(uv * 65535).astype('<u2'), 5123, 'VEC2', 34962, True) if uv.min() >= 0 and uv.max() <= 1 else acc(uv.astype('<f4'), 5126, 'VEC2', 34962)
        at_['COLOR_0'] = acc(np.round(np.clip(x.c[u], 0, 1) * 255).astype('u1'), 5121, 'VEC4', 34962, True); it = '<u2' if len(u) < 65535 else '<u4'; pr.append(dict(attributes=at_, indices=acc(f.astype(it).reshape(-1), 5123 if it == '<u2' else 5125, 'SCALAR', 34963), material=k))
    meshes = [dict(name=name, primitives=pr)]; nodes = [dict(name=name, mesh=0)]
    for i, (P, F) in enumerate(ucx): meshes.append(dict(name=f'UCX_{name}_{i + 1:02d}', primitives=[dict(attributes=dict(POSITION=acc(ax(P).astype('<f4'), 5126, 'VEC3', 34962, mm=True)), indices=acc(np.asarray(F).astype('<u2').reshape(-1), 5123, 'SCALAR', 34963))])); nodes.append(dict(name=f'UCX_{name}_{i + 1:02d}', mesh=len(meshes) - 1))
    for k, v in (extra or {}).items(): nodes.append(dict(name=k, translation=[float(v[0]), float(v[2]), float(-v[1])]))
    imgs = []; ml = []
    def T(f): imgs.append(f) if f not in imgs else 0; return dict(index=imgs.index(f))
    for n in mats:
        d = MATS[n]; t = d['tex']; orm = T(t + '_ORM.jpg'); e = dict(name=n, pbrMetallicRoughness=dict(baseColorTexture=T(t + '_C.jpg'), metallicRoughnessTexture=orm, metallicFactor=0, roughnessFactor=1), normalTexture=dict(**T(t + '_N.jpg'), scale=d['ns']), occlusionTexture=orm)
        if d['two']: e['doubleSided'] = True
        ml.append(e)
    J = dict(asset=dict(version='2.0', generator='assets-src/nature'), scene=0, scenes=[dict(nodes=list(range(len(nodes))))], nodes=nodes, meshes=meshes, materials=ml, accessors=AC, bufferViews=BV, images=[dict(name=i[:-4], uri='textures/' + i) for i in imgs], samplers=[dict(magFilter=9729, minFilter=9987, wrapS=10497, wrapT=10497)], textures=[dict(sampler=0, source=i) for i in range(len(imgs))], buffers=[dict(byteLength=len(buf) + (-len(buf) % 4))])
    while len(buf) % 4: buf.append(0)
    j = json.dumps(J, separators=(',', ':')).encode(); j += b' ' * (-len(j) % 4); f = os.path.join(OUT, name + '.glb'); open(f, 'wb').write(struct.pack('<4sII', b'glTF', 2, 28 + len(j) + len(buf)) + struct.pack('<I4s', len(j), b'JSON') + j + struct.pack('<I4s', len(buf), b'BIN\0') + bytes(buf)); return f
def cache(name, x, mats, info=None): np.savez(os.path.join(CACHE, name + '.npz'), p=x.p.astype('f4'), n=x.n.astype('f4'), u=x.u.astype('f4'), c=x.c.astype('f4'), f=x.f.astype('i4'), m=x.m.astype('i4'), mats=np.array(mats)); return x
def cached(name): d = np.load(os.path.join(CACHE, name + '.npz')); return M(*[d[k] for k in 'pnucfm']), [str(v) for v in d['mats']]
def wind(x):
    """Triangles must face the way their vertex normals point, or single sided wood is culled and two sided leaves shade black."""
    a, b, c = (x.p[x.f[:, i]] for i in range(3)); bad = np.einsum('ij,ij->i', np.cross(b - a, c - a), x.n[x.f].sum(1)) < 0; x.f[bad] = x.f[bad][:, ::-1]; print('  flipped', int(bad.sum()), 'of', len(bad)); return x
def record(name, x, tags, notes, mats, ucx=(), sockets=None, build=''):
    x = wind(x); cache(name, x, mats)
    f = write(name, x, mats, ucx, sockets); d = x.p.max(0) - x.p.min(0); c = os.path.join(OUT, 'catalog.json'); L = {e['name']: e for e in (json.load(open(c)) if os.path.exists(c) else [])}
    L[name] = dict(name=name, file=f'nature/{name}.glb', size=[round(float(v), 2) for v in d], tris=x.tris, tags=tags.split(), sockets=sorted(sockets) if sockets else [], materials=list(mats), translucency={m: f'nature/textures/{MATS[m]["tex"]}_T.jpg' for m in mats if os.path.exists(os.path.join(TEX, MATS[m]['tex'] + '_T.jpg'))}, notes=notes, build=build)
    open(c, 'w').write('[\n' + ',\n'.join(json.dumps(L[k]) for k in sorted(L)) + '\n]\n'); print('WROTE', name, os.path.getsize(f) // 1024, 'KB', x.tris, 'tris', [round(float(v), 1) for v in d], flush=True)

# ================= review renders ==================
def blmat(name):
    import bpy, kit
    m = bpy.data.materials.get(name)
    if m: return m
    d = MATS[name]; m = kit.material(name); nt = m.node_tree; p = kit.principled(m); N = nt.nodes.new; L = nt.links.new; uv = N('ShaderNodeUVMap'); vec = uv.outputs[0]
    if d['leaf']:
        g = N('ShaderNodeNewGeometry'); s = N('ShaderNodeMath'); s.operation = 'MULTIPLY'; s.inputs[1].default_value = -.5; L(g.outputs['Backfacing'], s.inputs[0]); cb = N('ShaderNodeCombineXYZ'); L(s.outputs[0], cb.inputs[1]); ad = N('ShaderNodeVectorMath'); L(vec, ad.inputs[0]); L(cb.outputs[0], ad.inputs[1]); vec = ad.outputs[0]
    def im(k, nc): t = N('ShaderNodeTexImage'); t.image = bpy.data.images.load(os.path.join(TEX, f"{d['tex']}_{k}.jpg"), check_existing=True); L(vec, t.inputs[0]); t.image.colorspace_settings.name = 'Non-Color' if nc else 'sRGB'; return t.outputs[0]
    c = im('C', 0); o = N('ShaderNodeSeparateColor'); L(im('ORM', 1), o.inputs[0]); L(o.outputs[1], p.inputs['Roughness']); nm = N('ShaderNodeNormalMap'); nm.inputs[0].default_value = d['ns']; L(im('N', 1), nm.inputs[1]); L(nm.outputs[0], p.inputs['Normal'])
    if d['leaf'] or d['two']:   # phase drives a small hue and value shift, as the game material should
        vc = N('ShaderNodeVertexColor'); vc.layer_name = 'Color'; sp = N('ShaderNodeSeparateColor'); L(vc.outputs[0], sp.inputs[0]); hs = N('ShaderNodeHueSaturation'); mr = N('ShaderNodeMapRange'); mr.inputs[3].default_value = .485; mr.inputs[4].default_value = .512; L(sp.outputs[1], mr.inputs[0]); L(mr.outputs[0], hs.inputs[0]); m2 = N('ShaderNodeMapRange'); m2.inputs[3].default_value = 1.18; m2.inputs[4].default_value = .82; L(sp.outputs[1], m2.inputs[0]); L(m2.outputs[0], hs.inputs[2]); L(c, hs.inputs[4]); c = hs.outputs[0]
    L(c, p.inputs['Base Color'])
    if os.path.exists(os.path.join(TEX, d['tex'] + '_T.jpg')):
        out = next(n for n in nt.nodes if n.type == 'OUTPUT_MATERIAL'); tr = N('ShaderNodeBsdfTranslucent'); mu = N('ShaderNodeMix'); mu.data_type = 'RGBA'; mu.blend_type = 'MULTIPLY'; mu.inputs[0].default_value = 1; L(c, mu.inputs[6]); mu.inputs[7].default_value = (1.7, 1.75, .8, 1); L(mu.outputs[2], tr.inputs[0]); mx = N('ShaderNodeMixShader'); f = N('ShaderNodeMath'); f.operation = 'MULTIPLY'; f.inputs[1].default_value = .6; L(im('T', 1), f.inputs[0]); L(f.outputs[0], mx.inputs[0]); L(p.outputs[0], mx.inputs[1]); L(tr.outputs[0], mx.inputs[2]); L(mx.outputs[0], out.inputs[0])
    return m
def bl(name, x, mats, loc=(0, 0, 0), rz=0.):
    import bpy
    me = bpy.data.meshes.new(name); n = len(x.p); k = len(x.f); me.vertices.add(n); me.vertices.foreach_set('co', x.p.astype(np.float32).ravel()); me.loops.add(k * 3); me.loops.foreach_set('vertex_index', x.f.astype(np.int32).ravel()); me.polygons.add(k); me.polygons.foreach_set('loop_start', np.arange(k, dtype=np.int32) * 3); me.polygons.foreach_set('loop_total', np.full(k, 3, np.int32))
    for q in mats: me.materials.append(blmat(q))
    me.polygons.foreach_set('material_index', x.m.astype(np.int32)); me.polygons.foreach_set('use_smooth', np.ones(k, bool)); me.uv_layers.new(name='UVMap').data.foreach_set('uv', x.u[x.f.ravel()].astype(np.float32).ravel()); a = me.color_attributes.new('Color', 'FLOAT_COLOR', 'POINT'); a.data.foreach_set('color', x.c.astype(np.float32).ravel()); me.update(); me.normals_split_custom_set_from_vertices(x.n.tolist())
    o = bpy.data.objects.new(name, me); bpy.context.collection.objects.link(o); o.location = loc; o.rotation_euler = (0, 0, rz); return o
def shot(name, items, cam, aim, lens=50, size=(900, 600), samples=24, sun=(38, 130), ground='grass', man=True, exposure=0.):
    """items: [(mesh, mats, location, rotation)]. Physical sky, sun (elevation, azimuth degrees). Writes shots/blender/nature_<name>.png."""
    import bpy, mathutils, kit
    s = kit.reset(); s.render.threads = 3
    for i, it in enumerate(items): bl(f'o{i}', it[0], it[1], *(it[2:] or ()))
    w = s.world; w.use_nodes = True; nt = w.node_tree; bg = next(n for n in nt.nodes if n.type == 'BACKGROUND'); sk = nt.nodes.new('ShaderNodeTexSky'); types = [t.identifier for t in sk.bl_rna.properties['sky_type'].enum_items]; sk.sky_type = 'MULTIPLE_SCATTERING' if 'MULTIPLE_SCATTERING' in types else types[-1]; sk.sun_elevation = math.radians(sun[0]); sk.sun_rotation = math.radians(sun[1]); sk.sun_disc = True; sk.sun_size = math.radians(.8); nt.links.new(sk.outputs[0], bg.inputs[0]); bg.inputs[1].default_value = .12
    rng = np.random.default_rng(5); g = kit.material('ground', rough=.95); N = g.node_tree.nodes.new; L = g.node_tree.links.new; n1 = N('ShaderNodeTexNoise'); n1.inputs['Scale'].default_value = 60; n1.inputs['Detail'].default_value = 12; cr = N('ShaderNodeValToRGB'); a, b = {'grass': ('3d3f22', '6d6539'), 'soil': ('4d3c2a', '7d654a'), 'grey': ('808080', '909090')}[ground]
    lin = lambda h: tuple(np.where(hx(h) < .04, hx(h) / 12.92, ((hx(h) + .055) / 1.055) ** 2.4)) + (1,)
    cr.color_ramp.elements[0].color = lin(a); cr.color_ramp.elements[1].color = lin(b); cr.color_ramp.elements[0].position = .35; cr.color_ramp.elements[1].position = .65; tc = N('ShaderNodeTexCoord'); L(tc.outputs['Object'], n1.inputs[0]); L(n1.outputs[0], cr.inputs[0]); L(cr.outputs[0], kit.principled(g).inputs['Base Color']); bp = N('ShaderNodeBump'); bp.inputs[0].default_value = .6; bp.inputs['Distance'].default_value = .02; L(n1.outputs[0], bp.inputs['Height']); L(bp.outputs[0], kit.principled(g).inputs['Normal'])
    kit.mesh('floor_', [(-600, -600, 0), (600, -600, 0), (600, 600, 0), (-600, 600, 0)], [(0, 1, 2, 3)], g)
    if man is not False:   # 1.75 m scale figure
        x0 = man if isinstance(man, tuple) else (2.5, -1.5); bl('man', join([tube([(x0[0], x0[1], .0), (x0[0], x0[1], .8), (x0[0], x0[1], 1.1), (x0[0], x0[1], 1.45), (x0[0], x0[1], 1.5)], [.12, .17, .16, .2, .07], 12), tube([(x0[0], x0[1], 1.5), (x0[0], x0[1], 1.56), (x0[0], x0[1], 1.64), (x0[0], x0[1], 1.72), (x0[0], x0[1], 1.75)], [.05, .08, .1, .08, .03], 12)]), []).data.materials.append(kit.material('man', (.25, .2, .18)))
    c = bpy.data.cameras.new('cam'); c.lens = lens; c.clip_end = 2000; c.clip_start = .005; o = bpy.data.objects.new('cam', c); s.collection.objects.link(o); s.camera = o; o.location = cam; o.rotation_euler = (mathutils.Vector(aim) - mathutils.Vector(cam)).to_track_quat('-Z', 'Y').to_euler()
    s.view_settings.view_transform = 'AgX'; s.view_settings.look = 'AgX - Medium High Contrast'; s.view_settings.exposure = exposure - .9; s.cycles.samples = samples; s.cycles.max_bounces = 6; s.cycles.transmission_bounces = 4; s.render.resolution_x, s.render.resolution_y = size; f = os.path.join(ROOT, 'shots', 'blender', f'nature_{name}.png'); s.render.filepath = f; bpy.ops.render.render(write_still=True); print('SHOT', f, flush=True)
