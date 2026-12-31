"""Eyes, mane, forelock, tail and the tufts behind the fetlocks. Hair is made of cards: long ribbons with painted strands. numpy only.
A part is dict(P, N, F, uv per corner, W, mat)."""
from field import *
import shape, rig, coat
from scipy.spatial import cKDTree
def strands(col, size=1024, cols=4, seed=5, tip=1.):
    """picture of cols locks side by side, roots at the top: dict(rgb, alpha, rough, nrm)"""
    R = np.random.default_rng(seed); w = size // cols; al = np.zeros((size, size), 'f4'); sh = np.ones((size, size), 'f4'); nx = np.zeros((size, size), 'f4'); v = np.arange(size) / size; top = np.full((size, size), -1., 'f4')
    for c in range(cols):
        for k in range(110):
            x0 = (.10 + .80 * R.random()); x1 = np.clip(x0 + R.normal(0, .10), .05, .95); wob = .025 * R.normal() * np.sin(v * R.uniform(3, 9) + R.uniform(0, 6)); L = np.clip(R.beta(3.2, 1.5) * tip, .3, 1.0); x = (x0 + (x1 - x0) * v + wob * v) * w + c * w; r = R.uniform(1.0, 2.2) * np.clip((L - v) / .35, 0, 1) ** .6; s = R.uniform(.55, 1.45); dep = R.random()
            for o in range(-4, 5):
                j = np.round(x).astype(int) + o; d = (j - x) / np.maximum(r, .05); m = (np.abs(d) < 1) & (r > .25) & (v < L) & (j >= c * w) & (j < (c + 1) * w); i = np.where(m)[0]; q = j[m]; ok = top[i, q] < dep; i, q, dd = i[ok], q[ok], d[m][ok]; top[i, q] = dep; al[i, q] = np.maximum(al[i, q], np.clip((1 - np.abs(dd)) * 2.2 + .25, 0, 1)); sh[i, q] = s * (.55 + .45 * dep) * (1 - .3 * np.abs(dd)); nx[i, q] = dd * .6
    sh = np.where(al > 0, sh, .8); sh *= (.75 + .35 * v[:, None]); n = np.stack([nx, 0 * nx, np.sqrt(1 - nx ** 2)], -1); return dict(rgb=np.clip(A(col) * sh[..., None], .002, .9).astype('f4'), alpha=al, rough=np.full((size, size), .50, 'f4'), nrm=n)
def ribbon(pts, side, width, lock, R, cols=4, flare=.65):
    """one card along pts (n,3); side (n,3) = across it"""
    n = len(pts); t = np.linspace(0, 1, n); w = width * (.75 + .5 * np.sin(np.pi * np.clip(t * 1.1, 0, 1))) * (1 - (1 - flare) * t ** 3); a = pts - side * w[:, None] / 2; b = pts + side * w[:, None] / 2; mid = pts; T = np.gradient(pts, axis=0); N = np.cross(T, side); N /= np.linalg.norm(N, axis=1, keepdims=True) + 1e-9
    P = np.concatenate([a, b]); u0, u1 = lock / cols + .004, (lock + 1) / cols - .004; f = []; uv = []; V = 1 - t
    if R.random() < .5: u0, u1 = u1, u0
    for i in range(n - 1): f += [(i, i + 1, n + i + 1), (i, n + i + 1, n + i)]; uv += [((u0, V[i]), (u0, V[i + 1]), (u1, V[i + 1])), ((u0, V[i]), (u1, V[i + 1]), (u1, V[i]))]
    return P, np.concatenate([N, N]), A(f), A(uv, 'f8')
def join(cards):
    P, N, F, U = [], [], [], []; k = 0
    for p, n, f, u in cards: P.append(p); N.append(n); F.append(f + k); U.append(u); k += len(p)
    return np.concatenate(P), np.concatenate(N), np.concatenate(F), np.concatenate(U)
def surface():
    """(f, z, side) -> half width of the body there"""
    P, F, W = coat.high(); keep = P[:, 1] > .004; t = cKDTree(P[keep][:, [0, 2]]); X = P[keep][:, 1]
    def at(f, z): d, i = t.query(np.stack([f, z], -1), k=12); return np.where(d.min(-1) > .012, -.0, X[i].max(-1))
    return at
def crest(f): r = np.unique(A(shape.NECK)[:, :2], axis=0); return np.interp(f, r[:, 0], r[:, 1])
def horse(seed=3, density=1., thin=False, sock=False):
    """mane on the right side, forelock, tail: returns {part: (P, N, F, uv)} on the horse"""
    R = np.random.default_rng(seed); at = surface(); out = {}; seg = 4 if thin else 7; k = lambda n: max(4, int(n * density)); cards = []
    for i in range(k(230)): # layers from below to above, so that the crest is covered
        f0 = .56 + (1.10 - .56) * (i * .6180339 % 1); lay = i / k(230); L = R.uniform(.24, .50) * (.80 + .20 * np.sin((f0 - .5) * 5.)) * (1 - .20 * lay) * (1.15 if R.random() < .2 else 1); s = np.linspace(0, 1, seg) ** 1.15 * L; z0 = crest(f0) + .004; drift = R.normal(-.03, .035) ; turn = 1 if R.random() < (.30 if .62 < f0 < .86 else .08) else -1
        f = f0 + .10 * s + drift * (s / L) ** 1.5; x = np.zeros(seg); z = np.zeros(seg); x[0], z[0] = -.008 - .010 * R.random(), z0 - .017 - .006 * R.random(); x[1], z[1] = .010, z0 + .001 + .005 * lay; off = .005 + .016 * lay
        for j in range(2, seg): # a step of fixed length along the neck, never out into the air
            ds = s[j] - s[j - 1]; dz = np.linspace(.12, 1, 16) * ds; xs = at(np.full(16, f[j]), z[j - 1] - dz) + off; q = np.abs(np.hypot(xs - x[j - 1], dz) - ds).argmin(); x[j] = np.clip(xs[q], x[j - 1] - .3 * ds, x[j - 1] + .9 * ds); z[j] = z[j - 1] - dz[q]
        x = np.where(np.arange(seg) == 0, x, np.maximum(x, .0)); p = np.stack([f, turn * x, z], 1); T = np.gradient(p, axis=0); sl = (crest(f0 + .02) - crest(f0 - .02)) / .04; tw = np.linspace(0, 1, seg)[:, None]; sd = A([1., 0, sl]) * (1 - tw) + A([1., 0, .25 + .25 * R.normal()]) * tw; sd -= T * (sd * T).sum(1, keepdims=True) / (T * T).sum(1, keepdims=True); sd /= np.linalg.norm(sd, axis=1, keepdims=True); c = ribbon(p, sd, R.uniform(.040, .072), R.integers(4), R, flare=.35); n = c[1]; n = np.where((n[:, 1] * turn < 0)[:, None], -n, n); cards.append((c[0], n * .6 + A([0, turn * .4, .25]), *c[2:]))
    out['mane'] = join(cards); cards = []
    for i in range(k(26)):
        a = R.normal(0, .5); L = R.uniform(.17, .28); t = np.linspace(0, 1, seg); s = .02 + (-.045 + .03 * R.random()) + t * L; q = np.interp(s, [-.03, .02, .06, .11, .17, .25, .3], [.036, .002, -.014, -.024, -.025, -.020, -.011]) - .003 - .008 * (i / k(26)) + 2.2 * (a * .035 + a * .05 * t) ** 2; x = a * .035 + a * .05 * t; g = shape.POLL + np.outer(s, shape.U) + np.outer(q, shape.W); cards.append(ribbon(np.stack([g[:, 0], x, g[:, 1]], 1), np.tile(A([0, 1., 0]), (seg, 1)), R.uniform(.035, .055), R.integers(4), R)); c = cards[-1]; n = c[1] * np.sign(c[1][:, :1] + 1e-9); cards[-1] = (c[0], n, *c[2:])
    out['forelock'] = join(cards); cards = []; seg = 5 if thin else 9
    dock = spline([(-.78, 0, 1.425), (-.862, 0, 1.385), (-.908, 0, 1.28), (-.922, 0, 1.12), (-.922, 0, 1.02)], 30)
    for i in range(k(170)):
        u = (i + R.random()) / k(170); u = .08 + .92 * u; d = dock[min(29, int(u * 29))]; a = R.uniform(-np.pi, np.pi); a = a if np.cos(a) < .3 or u > .7 else np.pi - a; o = A([np.cos(a), np.sin(a), 0]); L = min(R.uniform(.50, .80), d[2] - R.uniform(.34, .52)); t = np.linspace(0, 1, seg); r = .020 + (.045 + .03 * R.random()) * np.sin(np.pi * np.clip(t * .75 + .12, 0, 1)); p = d + np.outer(r * np.clip(t * 5 + .5, 0, 1), o * [.75, 1.0, 0]); p[:, 2] -= t * L; p[:, 0] -= .035 * np.sin(np.pi * np.clip(t * 1.2, 0, 1)) * (1 - u); T = np.gradient(p, axis=0); sd = np.cross(T, np.tile(o, (seg, 1))); sd /= np.linalg.norm(sd, axis=1, keepdims=True); c = ribbon(p, sd, R.uniform(.05, .085), R.integers(4), R, flare=.8); cards.append((c[0], np.concatenate([np.tile(o, (seg, 1))] * 2) * .8 + A([0, 0, .2]), *c[2:]))
    out['tail'] = join(cards); cards = []; seg = 3
    for f0, z0 in ((.452, .175), (-.803, .175)): # feather
        for m in (1, -1):
            if sock and m > 0 and f0 < 0: continue # white hair there, dark tufts would be wrong
            for i in range(k(30)):
                a = R.uniform(-1.5, 1.5); o = A([-np.cos(a), np.sin(a), 0]); base = A([f0 + .050, m * .160, z0 + R.uniform(-.045, .05)]) + o * A([.048, .042, 0]); t = np.linspace(0, 1, seg)[:, None]; p = base + o * t * .022 - A([0, 0, 1.]) * t * R.uniform(.055, .10); sd = np.tile(np.cross(o, [0, 0, 1.]), (seg, 1)); c = ribbon(p, sd, .034, R.integers(4), R); cards.append((c[0], np.concatenate([np.tile(o, (seg, 1))] * 2), *c[2:]))
    out['feather'] = join(cards); return out
def mule(seed=4, density=1., thin=False):
    """on the horse's shape, reshaped afterwards: short upright mane, tail bare at the root with a tuft"""
    R = np.random.default_rng(seed); k = lambda n: max(4, int(n * density)); cards = []; seg = 3; out = {}
    for i in range(k(210)):
        f0 = .50 + .64 * (i * .6180339 % 1); e = .003; tang = A([e * 2, 0, crest(f0 + e) - crest(f0 - e)]); tang /= np.linalg.norm(tang); up = A([-tang[2], 0, tang[0]]); a = R.normal(0, .24); L = R.uniform(.050, .072) * np.clip((f0 - .46) / .10, .3, 1); t = np.linspace(0, 1, seg)[:, None]; p = A([f0, .022 * np.sin(a * 2.2), crest(f0) - .008]) + t * L * (up * np.cos(a) + A([0, np.sin(a), 0]) + tang * R.normal(-.12, .10)); c = ribbon(p, np.tile(tang, (seg, 1)), R.uniform(.045, .06), R.integers(4), R, flare=1.); cards.append((c[0], np.tile(A([0, np.sign(a) or 1, .8]), (len(c[0]), 1)), *c[2:]))
    out['mane'] = join(cards); cards = []; dock = spline([(-.78, 0, 1.425), (-.862, 0, 1.385), (-.908, 0, 1.28), (-.922, 0, 1.12), (-.922, 0, 1.02)], 30); seg = 4 if thin else 7
    for i in range(k(150)):
        u = i / k(150); short = u < .40; u2 = .15 + .5 * u / .4 if short else .55 + .45 * (u - .4) / .6; d = dock[min(29, int(u2 * 29))]; a = R.uniform(-np.pi, np.pi); o = A([np.cos(a), np.sin(a), 0]); L = R.uniform(.07, .12) if short else min(R.uniform(.40, .62), d[2] - .42); t = np.linspace(0, 1, seg); r = .018 + (.006 if short else .034 * R.uniform(.5, 1.2)) * np.sin(np.pi * np.clip(t * .8 + .1, 0, 1)); p = d + np.outer(r, o * [.75, 1, 0]); p[:, 2] -= t * L; T = np.gradient(p, axis=0); sd = np.cross(T, np.tile(o, (seg, 1))); sd /= np.linalg.norm(sd, axis=1, keepdims=True); c = ribbon(p, sd, .03 if short else R.uniform(.045, .07), R.integers(4), R); cards.append((c[0], np.concatenate([np.tile(o, (seg, 1))] * 2) * .8 + A([0, 0, .2]), *c[2:]))
    out['tail'] = join(cards); return out
def hang(part, P):
    """weights of hair: like the skin under its root; the tail by height"""
    HP, F, W = coat.high(); w = np.zeros((len(P), len(rig.NAMES))); I = {n: i for i, n in enumerate(rig.NAMES)}
    if part == 'tail': z = P[:, 2]; b = [1.33, 1.17, .95]; a = [1 - smoothstep(b[0] + .06, b[0] - .06, z)] ; t = [smoothstep(q + .08, q - .08, z) for q in b]; w[:, I['tail1']] = 1 - t[0]; w[:, I['tail2']] = t[0] * (1 - t[1]); w[:, I['tail3']] = t[0] * t[1] * (1 - t[2]); w[:, I['tail4']] = t[0] * t[1] * t[2]; return w
    if part == 'forelock': w[:, I['head']] = 1; return w
    d, i = cKDTree(HP).query(P, k=6); q = W[i].mean(1); q[:, [I['ear_l'], I['ear_r']]] = 0; q = q + 1e-9 * (np.arange(q.shape[1]) == I['neck3']); c = np.sort(q, 1)[:, -5][:, None]; q[q <= c] = 0; return q / q.sum(1, keepdims=True)
def eyes(res=20):
    """both eyeballs with a flat picture mapped from the side"""
    c, r = A(shape.EYE['c']), shape.EYE['r'] + .0015; a = np.linspace(0, np.pi, res // 2 + 1); b = np.linspace(0, 2 * np.pi, res + 1); Pp, Nn, F, U = [], [], [], []; k = 0
    ax = A([0, 1., 0]); s = A([shape.U[0], 0, shape.U[1]]); t = np.cross(ax, s)
    for m in (1, -1):
        n = A([[np.sin(p) * np.cos(q) * s + np.sin(p) * np.sin(q) * t + np.cos(p) * ax for q in b] for p in a[:res // 4 + 2]]); g = n.shape[:2]; n = n.reshape(-1, 3); fr = A([(i * g[1] + j, (i + 1) * g[1] + j, (i + 1) * g[1] + j + 1, i * g[1] + j + 1) for i in range(g[0] - 1) for j in range(g[1] - 1)]); T = np.concatenate([fr[:, [0, 1, 2]], fr[:, [0, 2, 3]]]); uv = np.stack([.5 + .48 * n @ s, .5 + .48 * n @ t], 1); p = c + n * r
        if m < 0: p, n, T = p * [1, -1, 1], n * [1, -1, 1], T[:, ::-1]
        Pp.append(p); Nn.append(n); F.append(T + k); U.append(uv[T]); k += len(p)
    return np.concatenate(Pp), np.concatenate(Nn), np.concatenate(F), np.concatenate(U)
def eye_picture(size=256):
    y, x = np.mgrid[0:size, 0:size] / (size - 1) * 2 - 1; r = np.hypot(x, y); a = np.arctan2(y, x); rays = np.interp(a, np.linspace(-np.pi, np.pi, 160), np.random.default_rng(2).normal(0, 1, 160)); th = np.radians(-shape.TILT * 0 + 12); u, v = x * np.cos(th) - y * np.sin(th), x * np.sin(th) + y * np.cos(th); pup = smoothstep(1.25, .80, np.sqrt((u / .52) ** 2 + (v / .30) ** 2)); iris = smoothstep(1.0, .80, r); col = A([.030, .020, .016])[None, None] + iris[..., None] * (A([.026, .0125, .0065]) * (1 + .18 * rays[..., None]) * (1.2 - .7 * r[..., None])); col = col * (1 - .93 * pup[..., None]); return dict(rgb=np.clip(col, .001, 1).astype('f4'), rough=np.full((size, size), .06, 'f4'))
