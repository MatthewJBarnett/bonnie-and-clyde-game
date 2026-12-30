"""Numeric tools for the people: signed-distance sculpting, noise, and grid patches that become low meshes plus baked maps.
All maths is in GAME axes (x = the person's left, y up, z forward, metres). `to_blender` converts on the way into Blender."""
import numpy as np
A = np.asarray
def clip01(x): return np.clip(x, 0., 1.)
def ss(a, b, x):
    t = clip01((x - a) / (b - a)); return t * t * (3 - 2 * t)
def mix(a, b, t): return a + (b - a) * t
def gauss(x, w): return np.exp(-(x / w) ** 2)
def norm(v): return v / np.maximum(np.linalg.norm(v, axis=-1, keepdims=True), 1e-9)

# ---- signed distance fields, p is (N,3)
def smin(a, b, k):
    h = clip01(.5 + .5 * (b - a) / k); return b * (1 - h) + a * h - k * h * (1 - h)
def smax(a, b, k): return -smin(-a, -b, k)
def ball(p, c, r): return np.linalg.norm(p - A(c, 'f8'), axis=1) - r
def ell(p, c, r):
    r = A(r, 'f8'); q = (p - A(c, 'f8')) / r; k0 = np.linalg.norm(q, axis=1); k1 = np.linalg.norm(q / r, axis=1); return k0 * (k0 - 1) / np.maximum(k1, 1e-9)
def cap(p, a, b, ra, rb=None):
    a = A(a, 'f8'); b = A(b, 'f8'); rb = ra if rb is None else rb; ab = b - a; t = clip01(((p - a) @ ab) / (ab @ ab)); return np.linalg.norm(p - a - t[:, None] * ab, axis=1) - (ra + (rb - ra) * t)
def trace(sdf, o, d, tmax, steps=40, tmin=0.):
    """Outermost surface along a ray from axis point o towards d, walking inwards from tmax."""
    t = np.full(len(o), float(tmax)); act = np.arange(len(o))
    for _ in range(steps):
        s = sdf(o[act] + d[act] * t[act][:, None]); t[act] = np.maximum(t[act] - s * .92, tmin); act = act[(np.abs(s) > 3e-5) & (t[act] > tmin)]
        if not len(act): break
    return o + d * t[:, None]

# ---- noise
def _h(i, s): i = i.astype(np.int64); i = (i * 374761393 + s * 668265263) & 0xffffffff; i = ((i ^ (i >> 13)) * 1274126177) & 0xffffffff; return ((i ^ (i >> 16)) & 0xffffff) / 0xffffff
def noise(x, y, seed=0, per=None):
    """Smooth value noise -1..1. per: wrap period in x."""
    x = A(x, 'f8'); y = A(y, 'f8'); X = np.floor(x); Y = np.floor(y); f = x - X; g = y - Y; f = f * f * f * (f * (f * 6 - 15) + 10); g = g * g * g * (g * (g * 6 - 15) + 10)
    X0 = X % per if per else X; X1 = (X + 1) % per if per else X + 1
    def h(a, b): return _h(a * 57 + b * 7919, seed)
    return ((h(X0, Y) * (1 - f) + h(X1, Y) * f) * (1 - g) + (h(X0, Y + 1) * (1 - f) + h(X1, Y + 1) * f) * g) * 2 - 1
def fbm(x, y, o=4, seed=0, per=None):
    a, t, n = 1., 0., 0.
    for i in range(o): t = t + a * noise(x, y, seed + i * 17, per); n += a; a *= .5; x = x * 2; y = y * 2; per = per * 2 if per else None
    return t / n
def ridge(x, y, o=2, seed=0, per=None):
    a, t, n = 1., 0., 0.
    for i in range(o): t = t + a * (1 - np.abs(noise(x, y, seed + i * 17, per))) ** 2; n += a; a *= .5; x = x * 2; y = y * 2; per = per * 2 if per else None
    return t / n
def spline(xs, ys, x):
    """Monotone-ish cubic (Catmull-Rom) through knots. ys may be (K,) or (K,D)."""
    xs = A(xs, 'f8'); ys = A(ys, 'f8'); x = np.clip(A(x, 'f8'), xs[0], xs[-1]); i = np.clip(np.searchsorted(xs, x, 'right') - 1, 0, len(xs) - 2); h = np.diff(xs); s = np.diff(ys, axis=0) / (h if ys.ndim == 1 else h[:, None])
    m = np.empty_like(ys); m[1:-1] = (s[1:] + s[:-1]) / 2; m[0] = s[0]; m[-1] = s[-1]; flat = (s[1:] * s[:-1]) <= 0; m[1:-1][flat] = 0
    t = (x - xs[i]) / h[i]; H = h[i]
    if ys.ndim > 1: t = t[:, None]; H = H[:, None]
    return ys[i] * (1 + 2 * t) * (1 - t) ** 2 + m[i] * H * t * (1 - t) ** 2 + ys[i + 1] * t * t * (3 - 2 * t) + m[i + 1] * H * t * t * (t - 1)

def loop(th, front, side, back, n=2.):
    """Closed horizontal-ish loop. th=0 is the front, +90deg the person's left. front/back=(y,z) side=(y,x,z). Arrays per point allowed."""
    c = np.cos(th); s = np.sin(th); e = 2. / n; ac = np.abs(c); as_ = np.abs(s); fr = c > 0
    yf, zf = front; ys, xs, zs = side; yb, zb = back; w = ac ** 1.6
    x = np.sign(s) * xs * as_ ** e; z = np.where(fr, zs + (zf - zs) * ac ** e, zs + (zb - zs) * ac ** e); y = np.where(fr, ys + (yf - ys) * w, ys + (yb - ys) * w)
    return np.stack([x, y, z], 1)
def lofted(keys, v, th):
    """keys: rows of (v, yf,zf, ys,xs,zs, yb,zb, n)."""
    K = A(keys, 'f8'); k = spline(K[:, 0], K[:, 1:], v); return loop(th, (k[:, 0], k[:, 1]), (k[:, 2], k[:, 3], k[:, 4]), (k[:, 5], k[:, 6]), k[:, 7])
def frame(d, up):
    d = norm(A(d, 'f8')); x = norm(np.cross(up, d)); return x, np.cross(d, x), d
def tube(path, v, th, r, up=(0, 0, 1.)):
    """Tube along a polyline. path (K,3) knots spaced evenly in v; r(v,th)-> radius. th=0 faces `up`, +90deg faces cross(tangent, up)... consistent per side."""
    K = A(path, 'f8'); vs = np.linspace(0, 1, len(K)) if len(path[0]) == 3 else None; c = spline(vs, K, v); e = 1e-3; t = norm(spline(vs, K, np.clip(v + e, 0, 1)) - spline(vs, K, np.clip(v - e, 0, 1)))
    u = A(up, 'f8'); a = norm(u - (t @ u)[:, None] * t); b = np.cross(t, a); return c + (a * np.cos(th)[:, None] + b * np.sin(th)[:, None]) * r[:, None]

def blur(a, n):
    """Cheap repeated box blur, n texels."""
    for ax in (0, 1):
        for _ in range(2):
            k = max(1, int(n)); p = np.pad(a, [(k, k) if i == ax else (0, 0) for i in range(a.ndim)], mode='edge'); c = np.cumsum(p, axis=ax, dtype='f8'); c = np.concatenate([np.zeros_like(np.take(c, [0], ax)), c], ax)
            L = a.shape[ax]; w = 2 * k + 1; a = (np.take(c, np.arange(w, w + L), ax) - np.take(c, np.arange(0, L), ax)) / w
    return a

class Patch:
    """A grid surface. f(u,v,B)->(N,3); B is a body dict so morphs are the same function with another body.
    paint(u,v,P,cav)->(lum,g,b,gloss) in 0..1 (lum .5 is neutral). weights(P,u,v)->{bone:array}. keep(u,v)->bool mask for faces (at face centres).
    layer 'head'|'misc'. px=(w,h) texture size. shared: name of a patch whose texture rectangle to reuse."""
    def __init__(s, node, slot, f, nu, nv, px, paint=None, weights=None, wrap=True, layer='misc', keep=None, mirror=False, shared=None, rows=None, us=None, vs=None, bump=None, flip=False, cuv=None, cav=1., nm=1., fold=1.):
        s.__dict__.update({k: v for k, v in locals().items() if k != 's'}); s.rect = None
        s.U = A(us) if us is not None else np.linspace(0, 1, nu + 1); s.V = A(vs) if vs is not None else np.linspace(0, 1, nv + 1); s.nu = len(s.U) - 1; s.nv = len(s.V) - 1
    def grid(s): v, u = np.meshgrid(s.V, s.U, indexing='ij'); return u.ravel(), v.ravel()
    def pos(s, B, detail=False):
        u, v = s.grid(); return s.f(u, v, B)
    def faces(s, lod=0):
        if s.rows is not None: R = s.rows[lod]
        else: R = _strided(s.nv, lod)
        C = _strided(s.nu, lod); w = s.nu + 1; F = []
        for a, b in zip(R[:-1], R[1:]):
            for c, d in zip(C[:-1], C[1:]):
                if s.keep is not None and not s.keep((s.U[c] + s.U[d]) / 2, (s.V[a] + s.V[b]) / 2): continue
                q = (a * w + c, a * w + d, b * w + d, b * w + c); F.append(q[::-1] if s.flip else q)
        return F
    def normals(s, P):
        G = P.reshape(s.nv + 1, s.nu + 1, 3); return grid_normals(G, s.wrap, s.flip)
    def bake(s, B):
        w, h = s.px; uu = np.interp((np.arange(w) + .5) / w, np.linspace(0, 1, s.nu + 1), s.U); vv = np.interp((np.arange(h) + .5) / h, np.linspace(0, 1, s.nv + 1), s.V); v, u = np.meshgrid(vv, uu, indexing='ij'); u = u.ravel(); v = v.ravel()
        P = s.f(u, v, B).reshape(h, w, 3)
        N = grid_normals(P, False, s.flip); G0 = s.normals(s.pos(B)).reshape(s.nv + 1, s.nu + 1, 3)
        gu = (np.arange(w) + .5) / w * s.nu; gv = (np.arange(h) + .5) / h * s.nv; N0 = norm(bilinear(G0, gu, gv))
        # large scale curvature: hollows get darker, ridges lighter
        size = np.linalg.norm(np.diff(P, axis=1), axis=2).mean() + 1e-7; cav = np.zeros((h, w))
        for mm in (.0025, .008, .02):
            k = int(np.clip(mm / size, 1, max(2, min(w, h) // 6))); cav += np.sum((blur(P, k) - P) * N0, 2) / mm
        if s.bump is not None:
            H = s.bump(u, v, P.reshape(-1, 3)).reshape(h, w); P = P + N0 * H[..., None]; N = grid_normals(P, False, s.flip); cav += (blur(H, 3) - H) / .0012
        du = np.gradient(P, axis=1); dv = np.gradient(P, axis=0); T = norm(du - np.sum(du * N0, 2, keepdims=True) * N0); Bt = norm(dv - np.sum(dv * N0, 2, keepdims=True) * N0)
        tb = np.sum(T * Bt, 2); na = np.sum(N * T, 2); nb = np.sum(N * Bt, 2); det = np.maximum(1 - tb * tb, .15); a = (na - tb * nb) / det; b = (nb - tb * na) / det; c = np.maximum(np.sum(N * N0, 2), .25)
        l = 1 / np.sqrt(a * a + b * b + c * c); a *= l * s.nm; b *= l * s.nm
        cav = np.clip(cav * s.cav, -1, 1); lum, g, bb, gl = s.paint(u, v, P.reshape(-1, 3), cav.ravel()) if s.paint else (np.full(w * h, .5), 0, 0, .25)
        lum = lum * (1 - .42 * np.clip(cav.ravel(), 0, 1) + .10 * np.clip(-cav.ravel(), 0, 1))
        f = lambda q: np.broadcast_to(np.clip(q, 0, 1), (w * h,)).reshape(h, w)
        return np.stack([f(lum), f(g), f(bb)], 2), np.stack([f(a.ravel() * .5 + .5), f(b.ravel() * .5 + .5), f(gl)], 2)
    def cuvs(s, P):
        G = P.reshape(s.nv + 1, s.nu + 1, 3); du = np.linalg.norm(np.diff(G, axis=1), axis=2); a = np.concatenate([np.zeros((s.nv + 1, 1)), np.cumsum(du, 1)], 1); a -= a[:, [s.nu // 2]]
        dv = np.linalg.norm(np.diff(G, axis=0), axis=2).mean(1); b = np.concatenate([[0], np.cumsum(dv)]); return np.stack([a.ravel(), np.repeat(b, s.nu + 1)], 1)
def _strided(n, lod):
    st = (1, 2, 4)[lod]; r = list(range(0, n, st))
    if len(r) < 3 and n >= 3: r = [0, n // 3, 2 * n // 3]
    return r + [n]
def bilinear(G, gu, gv):
    i = np.clip(gu.astype(int), 0, G.shape[1] - 2); j = np.clip(gv.astype(int), 0, G.shape[0] - 2); f = (gu - i)[None, :, None]; g = (gv - j)[:, None, None]
    J, I = np.meshgrid(j, i, indexing='ij'); return (G[J, I] * (1 - f) + G[J, I + 1] * f) * (1 - g) + (G[J + 1, I] * (1 - f) + G[J + 1, I + 1] * f) * g
def grid_normals(G, wrap, flip=False):
    if wrap: E = np.concatenate([G[:, -2:-1], G, G[:, 1:2]], 1); du = E[:, 2:] - E[:, :-2]
    else: du = np.gradient(G, axis=1)
    dv = np.gradient(G, axis=0); N = np.cross(du, dv); l = np.linalg.norm(N, axis=2)
    bad = l < 1e-12
    if bad.any(): # poles: borrow the neighbouring row
        for j in np.unique(np.where(bad)[0]):
            k = j - 1 if j > G.shape[0] // 2 else j + 1; N[j] = N[k].mean(0)
    return norm(N) * (-1 if flip else 1)
def to_blender(P): return np.stack([P[:, 0], -P[:, 2], P[:, 1]], 1)
