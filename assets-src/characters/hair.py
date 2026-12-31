"""Hair as thin strips of painted strands, combed over the neutral head and then fastened to any head (binder.py). Our own styles, after photographs of the 1930s.
Units here: centimetres from between the eyes, x = the person's left, y FORWARD, z up."""
from skin import *; import binder
from scipy.ndimage import gaussian_filter
CEN = A(0, 5.6, 2.6)
@once
def skull():
    """distance from the middle of the head to its surface without ears, over (turn, height angle)"""
    P, T, t = binder.tree(); q = to_cm(P); th = np.linspace(-np.pi, np.pi, 181); ph = np.linspace(-1.30, np.pi / 2, 121); a, b = np.meshgrid(th, ph); d = np.stack([np.sin(a) * np.cos(b), np.cos(a) * np.cos(b), np.sin(b)], -1).reshape(-1, 3); c = head().eyec; O = np.repeat([[CEN[0] / 100, -CEN[1] / 100, CEN[2] / 100 + c[2]]], len(d), 0); h, f, _ = t.ray(O + d * A(1, -1, 1) * .25, -d * A(1, -1, 1), .5); r = (.25 - np.where(f < 0, .25, h)).reshape(a.shape) * 100; r = np.where(r < 3, np.nan, r)
    for j in range(len(ph) - 1, -1, -1): m = np.isnan(r[j]); r[j] = np.where(m, r[min(j + 1, len(ph) - 1)], r[j])
    ear = (np.abs(np.abs(a) - 1.72) < .42) & (b < .15) & (b > -.95)
    for j in range(len(ph)):
        if ear[j].any(): g = ~ear[j]; r[j] = np.interp(th, np.r_[th[g] - 2 * np.pi, th[g], th[g] + 2 * np.pi], np.tile(r[j][g], 3))
    return gaussian_filter(r, 1.6, mode=('nearest', 'wrap'))
def radius(d):
    r = skull(); a = np.arctan2(d[..., 0], d[..., 1]); b = np.arcsin(np.clip(d[..., 2], -1, 1)); u = (a + np.pi) / (2 * np.pi) * 180; v = np.clip((b + 1.30) / (np.pi / 2 + 1.30) * 120, 0, 119.999); i = np.clip(u.astype(int), 0, 179); j = v.astype(int); f, g = u - i, v - j; return (r[j, i] * (1 - f) + r[j, i + 1] * f) * (1 - g) + (r[j + 1, i] * (1 - f) + r[j + 1, i + 1] * f) * g
def onto(P, off):
    d = P - CEN; d = nrm(d); return CEN + d * (radius(d) + off)[..., None]
def upright(P):
    """surface normal of the smooth skull"""
    d = nrm(P - CEN); a = nrm(np.cross(d, A(.13, .2, .97))); b = np.cross(d, a); e = .5; q = lambda s, t: onto(CEN + (d * 9 + a * s + b * t), 0 * P[..., 0]); n = np.cross(q(e, 0) - q(-e, 0), q(0, e) - q(0, -e)); n = nrm(n); return n * np.sign((n * d).sum(-1, keepdims=True))
def lines(root, flow, L, seg, off, rng, wob=.0):
    """combs from the roots. flow(P, t, n) direction, off(t, P) height above the skin. Returns (n, seg+1, 3)"""
    P = root.copy(); out = [onto(P, off(0. * L, P))]; st = L / seg
    for k in range(seg):
        for _ in range(3):
            t = (k + (_ + .5) / 3) / seg; n = upright(P); f = flow(P, np.full(len(P), t), n); f = f + wob * rng.normal(size=f.shape) * .5; f = nrm(f - n * (f * n).sum(1, keepdims=True)); P = P + f * (st / 3)[:, None]; P = onto(P, 0 * L)
        out.append(onto(P, off((k + 1) / seg + 0 * L, P)))
    return np.stack(out, 1)
def cards(C, w, cell, up=None, taper=.55, seed=0):
    """centre lines (n,k,3) -> narrow locks: thin at the root, widest early, a point at the tip, each a little twisted (after contributor 2's groom in assets-src/cast/figure.py)"""
    n, k, _ = C.shape; r = np.random.default_rng(n * 7 + seed); T = nrm(np.gradient(C, axis=1)); N = upright(C.reshape(-1, 3)).reshape(C.shape) if up is None else up; t = np.linspace(0, 1, k)[None, :, None]; tilt = r.normal(0, .30, (n, 1, 1)) * np.cross(T, N); N2 = nrm(N + tilt); S = nrm(np.cross(T, N2)); prof = np.interp(t, [0, .12, .65, 1], [.65, 1, .92, 1 - taper]); W = np.reshape(w, (-1, 1, 1)) * prof / 2; P = np.stack([C - S * W, C + S * W], 2).reshape(-1, 3); b = np.arange(n)[:, None] * k * 2 + np.arange(k - 1)[None] * 2; F = np.stack([b, b + 1, b + 3, b + 2], -1).reshape(-1, 4)
    u0 = (np.asarray(cell) / 8)[:, None, None]; uv = np.stack([np.broadcast_to(u0 + np.array([.004, .121])[None, None, :], (n, k, 2)), np.broadcast_to(1 - t, (n, k, 2))], -1).reshape(-1, 2); Nn = nrm(N + tilt * .8); Nn = np.repeat(Nn, 2, 1).reshape(-1, 3); side = np.tile(np.array([-1., 1.]), n * k)[:, None]; Nn = nrm(Nn + np.repeat(S, 2, 1).reshape(-1, 3) * side * .30); return P, F, uv, Nn
@once
def strands(size=2048, seed=4):
    """eight kinds of lock, from close to nearly single hairs: 0-2 close, 3-4 open, 5 thin, 6 two or three hairs, 7 coiled. returns (shade, alpha, normal)"""
    H = size; cw = size // 8; rng = np.random.default_rng(seed); al = np.zeros((H, size), 'f4'); sh = np.zeros((H, size), 'f4'); dz = np.full((H, size), -1., 'f4'); nx = np.zeros((H, size), 'f4'); y = np.arange(H); v = y / H; tone = (.70, .86, 1., 1.05, 1.16, 1.1, 1.22, 1.)
    for c in range(8):
        for i in range((52, 44, 36, 25, 18, 12, 5, 17)[c]):
            x0 = rng.uniform(.07, .93); fan = (x0 - .5) * rng.uniform(-.35, .15); x = x0 + fan * v ** 1.8 + rng.normal(0, .035) * v ** 2 + rng.normal(0, .018) * np.sin(v * rng.uniform(3, 9) + rng.uniform(0, 6)) * v
            if c == 7: x = .5 + (x0 - .5) * .6 + rng.uniform(.10, .24) * np.sin(v * 6.28 * rng.uniform(4.5, 7.) + rng.uniform(0, 6.28))
            half = rng.uniform(.62, 1.45) * size / 1024 * (1 - .55 * v ** 2.2); end = rng.uniform(.55, 1.03); beg = rng.uniform(-.02, .03); s = rng.uniform(.70, 1.30) * tone[c]; z = rng.random(); a = ss(beg - .02, beg + .03, v) * (v < end); px = c * cw + np.clip(x, .02, .98) * cw
            for o in range(-5, 6):
                xi = np.round(px).astype(int) + o; e = (xi - px) / half; m = np.clip((half + .5 - np.abs(xi - px)), 0, 1) * a; ok = (xi >= c * cw) & (xi < (c + 1) * cw) & (m > .02); Y, X = y[ok], xi[ok]; al[Y, X] = np.maximum(al[Y, X], m[ok]); top = (z > dz[Y, X]) & (m[ok] > .4); Y2, X2 = Y[top], X[top]; sh[Y2, X2] = s * (1 - .30 * np.abs(e[ok][top])) * (.72 + .40 * v[Y2]); nx[Y2, X2] = np.clip(e[ok][top], -1, 1); dz[Y2, X2] = z
    i = distance_transform_edt(sh == 0, return_distances=False, return_indices=True); sh = sh[i[0], i[1]]; nx = nx[i[0], i[1]] * .75; return sh, al, np.dstack([nx, 0 * nx, np.sqrt(1 - nx ** 2)]).astype('f4')
def hair_mat(i, col, grey=0., r=.50):
    """root to tip from shade to sun; grey comes hair by hair, not as one colour"""
    sh, al, no = strands(); hf = lambda a: (a[::2, ::2] + a[1::2, ::2] + a[::2, 1::2] + a[1::2, 1::2]) / 4; sh, al, no = hf(sh), hf(al), nrm(hf(no)).astype('f4'); H, W = sh.shape; rng = np.random.default_rng(3); key_ = np.round(sh / np.maximum(.72 + .40 * np.arange(H)[:, None] / H, .1), 1); h1 = np.modf(np.abs(np.sin(key_ * 91.7 + np.arange(W)[None] // (W // 8) * 13.1)) * 4375.5)[0]; g = ss(h1 - .12, h1 + .12, np.full(sh.shape, grey * 1.24 - .12))[..., None]; v = (np.arange(H) / H)[:, None, None]; base_ = A(col) * mix(.74, 1.5, v); white = A(.40, .385, .36) * mix(.80, 1.10, v); rgb = mix(base_ * np.ones((H, W, 1)), white * np.ones((H, W, 1)), g) * sh[..., None]; return dict(name='hair_' + i, rgb=rgb.astype('f4'), alpha=al, nrm=no, rough=np.clip(r + .10 * (1.1 - sh), .3, .8).astype('f4'), spec=.24, r=r)
@once
def _scalp(n=26000, seed=2):
    """points spread evenly over the head, with the height over the hairline"""
    rng = np.random.default_rng(seed); d = nrm(rng.normal(size=(n * 3, 3))); d = d[d[:, 2] > -.9]; P = onto(CEN + d, np.zeros(len(d))); return P
def above(P, recede=0., fem=0.): return P[:, 2] - edge(P, recede, fem)
def roots(n, seed, lo=0., hi=99., recede=0., where=None, fem=0.):
    P = _scalp(); a = above(P, recede, fem); rr = np.random.default_rng(seed + 5); m = (a > lo + rr.uniform(-.25 - .9 * min(recede, 1.2), 1.25 + .6 * min(recede, 1.2), len(P))) & (a < hi)
    if where is not None: m &= where(P)
    P, a = P[m], a[m]; r = np.random.default_rng(seed); i = r.permutation(len(P))[:n]; return P[i], a[i]
# ---------------------------------------------------------------- styles: each gives [(centre lines, widths, cells)]
def comb(part=4.2, back=.9, down=1.):
    """1930s barber's cut: from a side part over the top, down the sides, back behind"""
    def f(P, t, n):
        x, y, z = P.T; s = np.sign(part) if part else 1; over = ss(-.6, .6, (part - x) * s) if part else 0 * x + 1; top = ss(4.2, 7.6, z); d = np.stack([-s * (1.25 * over) * top + np.sign(x) * .25 * (1 - top), -back * (.55 + .75 * (1 - top)) + 0 * x, -down * (1 - top) - .15 * top], 1); d2 = np.stack([s * .8 * top + np.sign(x) * .25, -.5 * back + 0 * x, -down + 0 * x], 1); return np.where((over < .5)[:, None], d2, d)
    return f
def back_():
    def f(P, t, n): x, y, z = P.T; top = ss(3.0, 7.0, z); return np.stack([.10 * x, -1.2 + 0 * x, -.75 * (1 - top)], 1)
    return f
def crop():
    def f(P, t, n): x, y, z = P.T; fr = ss(6, 9, z) ; return np.stack([.22 * x * fr, 1.0 * fr * ss(-2, 4, y) - .35 * (1 - fr), -1.0 * (1 - fr) - .2], 1)
    return f
def fly(out, n, seed, recede=0., w0=None, H=1., fem=0.):
    """single hairs that stand off the head, and the down along the hairline"""
    r = np.random.default_rng(seed + 91); P, a = roots(n, seed + 31, .2, 99, recede, w0, fem); d0 = r.normal(size=(len(P), 3)); L = 2.4 * r.uniform(.6, 1.6, len(P)); h = r.uniform(.25, 1.1, len(P)) * H; out.append((lines(P, lambda P, t, n: A(.0, -.8, -.45) + d0 * .75, L, 4, lambda t, P: .05 + h * np.sin(np.pi * np.clip(t * .75 + .05, 0, 1)), r, .3), .16 * np.ones(len(P)), np.full(len(P), 6)))
    P, a = roots(n, seed + 47, -.55, .25, recede, w0, fem); d0 = r.normal(size=(len(P), 3)); out.append((lines(P, lambda P, t, n: np.stack([.5 * np.sign(P[:, 0]), -1. + 0 * P[:, 0], -.3 + 0 * P[:, 0]], 1) + d0 * .5, 1.1 * r.uniform(.5, 1.4, len(P)), 3, lambda t, P: .03 + .10 * t, r, .2), .022 * r.uniform(.7, 1.3, len(P)), r.integers(0, 3, len(P)))); return out
def men(style, seed=1, recede=0., lift=1., long=1., mess=0.):
    r = np.random.default_rng(seed); out = []; fl = dict(side=comb(4.2), side_r=comb(-4.2), slick=back_(), crop=crop(), bald=comb(0., 1., 1.)).get(style, comb(4.2)); w0 = None
    if style == 'bald': lim = lambda P: 4.3 -  1.7 * ss(-1, 8, P[:, 1]) + 1.1 * noise3(P * .6, 81); dice = lambda P: np.modf(np.abs(np.sin(P[:, 0] * 931 + P[:, 1] * 517 + P[:, 2] * 77)) * 437.5)[0]; w0 = lambda P: (above(P) > -.3) & (P[:, 2] < lim(P) + 1.4 - 4.0 * dice(P) ** .9) & (P[:, 1] < 10.0) # thins out over a hand's breadth
    side = lambda P: ss(6.8, 3.2, P[:, 2]); hi = lambda P: P[:, 2] > 4.2; lo_ = lambda P: P[:, 2] <= 5.2; both = lambda f, g: (lambda P: f(P) & (g(P) if g else True)); T = {'crop': (2.7, 1.5), 'slick': (8.0, 2.8), 'bald': (2.4, 2.4)}.get(style, (6.8, 2.3)); full = style not in ('crop', 'bald')
    for layer, (n, lo, w, cell, h, seg, wh) in enumerate(((430 if full else 620, -.05, .46, (0, 3), .16, 5 if full else 3, hi), (380 if full else 420, .10, .40, (1, 5), .62, 5 if full else 3, hi), (820, -.25, .34, (0, 4), .20, 3, lo_), (420, -.10, .28, (3, 6), .70, 3, lo_), (620, -.95, .12, (3, 7), .06, 3, None))):
        P, a = roots(n, seed + layer, lo, 99 if layer != 4 else .9, recede, both(wh, w0) if wh else w0)
        if not len(P): continue
        sd = side(P); clump = (np.sin(P[:, 0] * 3.1 + seed) + np.sin(P[:, 1] * 2.7 + 1.3) + np.sin(P[:, 2] * 2.9 + 2.1)) / 3; L = mix(T[0], T[1], sd) * long * r.uniform(.72, 1.10, len(P)) * mix(.45, 1, ss(-.2, 1.6, a)); H = lift * mix(1.0, .30, sd) * (ss(-.2, 2.2, a) * .8 + .20) * r.uniform(.45, 1.15, len(P)); lay = h * r.uniform(.5, 1.2, len(P))
        if style == 'bald': th_ = ss(1.6, -3.2, P[:, 2] - lim(P)) * ss(-.6, 2.6, a); L = L * mix(.30, .85, th_); H = H * mix(.15, .8, th_); w = w * mix(.22, .85, th_)
        def off(t, P, H=H, lay=lay): return .025 + H * (lay + .60 * (1 - np.exp(-t * 3.2)) * (.55 + lay)) * (1 - .40 * t ** 2)
        def flow(P, t, n, c=clump): d = nrm(fl(P, t, n)); return d + (.20 + mess * .8) * c[:, None] * np.cross(n, d)
        out.append((lines(P, flow, L, seg, off, r, .10 + mess), w * r.uniform(.65, 1.3, len(P)) * np.clip(L / 3., .5, 1.) * mix(.34, 1, ss(-.3, 1.7, a)), r.integers(*cell, len(P))))
    return fly(out, 130 if style != 'bald' else 60, seed, recede, w0, .8 + mess)
def curls(seed=1, recede=0., h=.45, w0=None, size=1.):
    """close natural hair: many small coils, uneven, standing off the head a little"""
    r = np.random.default_rng(seed); out = []
    for layer, (n, lo, hh) in enumerate(((1250, -.25, .25), (1350, .0, 1.))):
        P, a = roots(n, seed + layer, lo, 99, recede, w0); m = len(P); d0 = r.normal(size=(m, 3)); L = .95 * size * r.uniform(.6, 1.35, m); H = h * ss(-.6, 1.3, a) * hh * r.uniform(.5, 1.35, m); turn = r.uniform(3.5, 7., m)[:, None] * r.choice([-1, 1], m)[:, None]
        def flow(P, t, n, d0=d0): e = np.cross(n, d0); return d0 * np.cos(t[:, None] * turn) + e * np.sin(t[:, None] * turn)
        out.append((lines(P, flow, L, 3, lambda t, P, H=H: .03 + H * (.35 + .75 * np.sin(np.pi * np.clip(t * .8 + .1, 0, 1))), r, .1), .26 * size * r.uniform(.6, 1.4, m), np.where(r.random(m) < .72, 7, r.integers(4, 7, m))))
    return out
def women(style, seed=1, length=1., wave=.38, mess=.05, part=3.6):
    """bob: finger waves to the jaw. bun: waved over the ears into a knot. roll: waved top, rolled at the neck. pony, plait, crown"""
    r = np.random.default_rng(seed); out = []; s = np.sign(part)
    knot = {'bun': A(0, -5.4, -.5), 'roll': A(0, -4.6, -5.4), 'high': A(0, -2.8, 9.6), 'pony': A(0, -5.4, 3.2), 'crown': A(0, -5.0, 1.)}.get(style); parted = style != 'high'
    phase = lambda P: P[:, 2] * 1.55 + .9 * np.sin(np.arctan2(P[:, 0], P[:, 1] - 6) * 2) + .5 * np.abs(P[:, 0]) * ss(4, 8, P[:, 2])
    def bend(P, n, d): # the S of a finger wave, along the skin; and combed away from the face
        a = above(P, 0., 1.); m = (ss(1.3, -.2, a) * ss(.5, 3.5, P[:, 1]))[:, None]; x = P[:, 0]; sg = np.where((part - x) * s > 0, s, -s) if parted else np.sign(x); sg = np.where(np.abs(x) > 4.5, np.sign(x), sg); g = nrm(np.stack([sg * .9 * ss(8, 5, np.abs(x)), -1.1 + 0 * x, .95 + 0 * x], 1)); return mix(d + (1.25 * wave * np.cos(phase(P)))[:, None] * np.cross(n, d), g, m)
    def fbob(P, t, n):
        x, y, z = P.T; top = ss(3.5, 7.8, z); over = np.where((part - x) * s > 0, -s, s); return bend(P, n, nrm(np.stack([over * 1.3 * top + np.sign(x) * .12 * (1 - top), -.42 * (1 - top) * ss(-3, 6, y) - .18 * top + .35 * ss(-3.5, -7, z) * ss(-4, 2, y), -1.15 * (1 - top) - .12 * top], 1)))
    def fknot(P, t, n):
        x, y, z = P.T; top = ss(4., 8., z) * ss(-2., 5., y); d = nrm(knot - P); over = np.where((part - x) * s > 0, -s, s); dip = ss(1, 6, y) * ss(8.5, 4., z) * (style in ('bun', 'roll')); return bend(P, n, nrm(d + np.stack([over * (.9 * top if parted else 0 * x), 0 * x, -.55 * dip], 1)))
    fl = fbob if knot is None else fknot; W = lambda P, t: .85 * wave * np.sin(phase(P))
    line = lambda P: (np.abs(P[:, 0] - part) < 1.5) & (P[:, 2] > 5.) & (P[:, 1] > -3) # both sides of the parting
    front = lambda P: P[:, 1] > 3.
    for layer, (n, lo, w, cell, h, hi, where) in enumerate(((620, -.05, .60, (0, 3), .15, 99, None), (470, .15, .50, (1, 5), .60, 99, None), (420, -.95, .15, (4, 7), .06, .8, None), (110, .5, .34, (4, 7), .85, 99, None), (260 if parted else 0, .0, .42, (0, 3), .08, 99, line), (330, -.35, .34, (0, 5), .12, 1.5, front))):
        if not n: continue
        P, a = roots(n, seed + layer, lo, hi, 0., where, 1.)
        if knot is None: drop = P[:, 2] + (6.0 + 1.2 * (length - 1) * 6); L = np.clip(drop * 1.06 + 2.2 * ss(4, 8, P[:, 2]), 2.0, 22) * r.uniform(.88, 1.02, len(P))
        else: L = np.linalg.norm(knot - P, axis=1) * 1.14 * r.uniform(.9, 1.0, len(P)); L = np.where(L < 1.5, 1.5, L)
        if layer == 2: L = L * .45
        body = 1.55 if knot is None else 1.25
        def off(t, P, h=h, a=a): return .045 + (ss(-.3, 2., a) * .75 + .25) * (.18 + h * .7 + body * ss(0, .5, t) * (.5 + .5 * h) * (1 - .45 * ss(.8, 1., t)) * (1 if knot is not None else ss(-9.5, -5.5, P[:, 2]) * .85 + .15)) + np.maximum(W(P, t), -.25) * ss(.02, .2, t) * (1 if knot is None else .7)
        C = lines(P, fl, L, 4 if layer == 2 else (9 if knot is None else 7), off, r, mess); out.append((C, w * r.uniform(.8, 1.2, len(P)) * mix(.40, 1, ss(-.3, 1.6, a)), r.integers(*cell, len(P))))
    fly(out, 170, seed, fem=1.)
    if knot is not None: # the knot itself: strands wound round
        big = dict(bun=(2.5, 1.7), roll=(1.5, 1.2), high=(2.3, 1.7), pony=(1.1, .9), crown=(1.2, 1.))[style]; n = 230; t = np.linspace(0, 1, 7)[None]; k0 = onto(knot[None], np.array([big[1] * .75]))[0]; ax = upright(k0[None])[0]; e1 = nrm(np.cross(ax, A(0, 0, 1))) ; e2 = np.cross(ax, e1); a0 = r.uniform(0, 6.28, (n, 1)); tb = r.uniform(-1.4, 1.6, (n, 1)); an = a0 + t * r.uniform(1.2, 2.4, (n, 1)); tb = tb + .5 * t * r.normal(size=(n, 1)); R = big[0] * (.55 + .45 * np.cos(tb)); h = big[1] * np.sin(tb); wide = 2.2 if style == 'roll' else 1.
        C = k0 + (np.cos(an) * R * wide)[..., None] * e1 + (np.sin(an) * R * (1 if style != 'roll' else .85))[..., None] * e2 + h[..., None] * ax; N = nrm(C - k0 + ax * .3); out.append((C, .50 * r.uniform(.6, 1.3, n), r.integers(0, 5, n), N))
    if style == 'crown' or style == 'plait': # a plait: three strands over a path
        m = 72; u = np.linspace(0, 1, m)
        if style == 'crown': an = np.pi * 2 * u + np.pi; base_ = onto(CEN + np.stack([np.sin(an) * 9, np.cos(an) * 8, 7.0 + 1.2 * np.cos(an)], 1), np.full(m, 1.0))
        else: base_ = np.stack([5.5 + 2.2 * u, 2 - 1 * u + 5 * u ** 2, -5 - 22 * u], 1)
        T = nrm(np.gradient(base_, axis=0)); N = nrm(base_ - CEN) if style == 'crown' else np.tile(A(.7, .6, 0), (m, 1)); S = nrm(np.cross(T, N)); q = 11 if style == 'crown' else 6
        for k in range(3):
            ph = u * 6.28 * q + k * 2.094; c = base_ + S * (.75 * np.sin(ph))[:, None] + N * (.42 * np.sin(2 * ph) + .4)[:, None]
            for j in range(4): e = (j - 1.5) * .30; c2 = c + S * (e * np.cos(ph * .5))[:, None] + N * (.28 - .5 * abs(e)); i = np.arange(0, m - 8, 6); Cc = np.stack([c2[a:a + 9] for a in i]); Nc = np.stack([N[a:a + 9] for a in i]); out.append((Cc, np.full(len(i), .75), r.integers(0, 4, len(i)), Nc))
    return out
def beard(kind, seed=1, dens=1.):
    """moustache, goatee, full, stubbly chin; fastened to the face itself"""
    r = np.random.default_rng(seed); n = dict(moustache=420, goatee=620, full=2100, prophet=2000, handlebar=460, brush=560)[kind]; full = kind in ('full', 'prophet'); x = r.uniform(0, 7.2 if full else 2.9, n * 6) * r.choice([-1, 1], n * 6); z = r.uniform(-12.5, -1., n * 6); ax = np.abs(x); lip = np.interp(ax, [0, .5, 1.5, 2.6], [-6.45, -6.35, -6.6, -7.15])
    tache = (z > lip) & (z < -5.45 - .12 * ax) & (ax < 2.75); chin = (z < -8.4 - .25 * np.cos(ax)) & (ax < 1.7); fullm = (z < np.interp(ax, [0, 1.2, 2.6, 3.5, 4.6, 5.8, 7.2], [-8.3, -8.6, -7.2, -6.2, -4.6, -3., -1.2])); m = dict(moustache=tache, handlebar=tache, brush=tache, goatee=tache | chin | (fullm & (ax < 2.4)), full=tache | fullm, prophet=tache | fullm)[kind]; x, z = x[m][:int(n * dens)], z[m][:int(n * dens)]; p = binder.front(x, z); p = to_cm(p); ok = p[:, 1] > 1; p = p[ok]; x = p[:, 0]; z = p[:, 2]; ax = np.abs(x); up = z > -7.4 + 0 * z; up &= ax < 2.8
    ln = dict(moustache=1., goatee=1.2, full=1.45, prophet=5.5, handlebar=1.5, brush=1.4)[kind]; L = np.where(up, dict(handlebar=1.7, brush=1.35).get(kind, 1.0), ln * mix(1, .45, ss(3, 6.5, ax))) * r.uniform(.8, 1.15, len(p)); sx = np.sign(x); d = np.where(up[:, None], np.stack([sx * (.35 + .32 * ax), .35 + 0 * x, -.75 + (.35 * ax if kind == 'handlebar' else 0 * x)], 1), np.stack([sx * .12, .45 * ss(5, 1, ax), -1 + 0 * x], 1)); d = nrm(d + r.normal(size=d.shape) * .13); P, T, tr = binder.tree(); PN = vnormals(P, M_F()) * A(1, -1, 1); cz = head().eyec[2]; pts = []; q = p.copy(); st = (L / 4)[:, None]; thick = np.where(up, .22, mix(.55, .22, ss(3, 6.5, ax))) * r.uniform(.3, 1.2, len(p)); free = 0 * x; Ns = []
    for k in range(5): # lie on the skin, then hang free below the jaw
        f, w, c, _ = tr.near(q * A(.01, -.01, .01) + A(0, 0, cz)); s = to_cm(c); n = nrm((PN[T[f]] * w[..., None]).sum(1)); n = nrm(n * A(1, 1, .6) + A(0, .25, 0)); hang = np.clip(free, 0, 1)[:, None]; o = (.04 + thick * (k / 4) ** .7)[:, None]; pos = mix(s + n * o, q, hang); pts.append(pos); Ns.append(n); g = np.where(up[:, None], d, nrm(d + A(0, .10, 0) * hang - x[:, None] * A(.07, 0, 0) * hang)); g = mix(g - n * (g * n).sum(1, keepdims=True), g, hang); q = pos - n * o * (1 - hang) + nrm(g) * st; free = np.maximum(free, ss(-9.6, -10.6, q[:, 2])) if full or kind == 'goatee' else free
    C = np.stack(pts, 1); N = np.stack(Ns, 1); return [(C, .24 * r.uniform(.6, 1.4, len(p)), r.integers(1, 7, len(p)), N)]
def M_F(): return head().F2[head().part2 == 0]
def comb_of(spec):
    """the direction hair is combed in, for painting the skin under it"""
    k, a = spec[0], spec[1]
    if k == 'curls': return None
    if k == 'men': return dict(side=comb(4.2), side_r=comb(-4.2), slick=back_(), crop=crop(), bald=comb(0., 1., 1.)).get(a.get('style'), comb(4.2))
    return comb(a.get('part', 3.6), .25 if a.get('style') == 'bob' else 1.)
@once
def _made(key):
    """builds and fastens a style once"""
    fn, kw = key; S = dict(men=men, women=women, curls=curls, beard=beard)[fn](**dict(kw)); P, F, U, N, n = [], [], [], [], 0
    for g in S: p, f, u, nn = cards(g[0], g[1], g[2], g[3] if len(g) > 3 else None); P.append(p); F.append(f + n); U.append(u); N.append(nn); n += len(p)
    P = np.concatenate(P); N = np.concatenate(N) * A(1, -1, 1); B = P * A(.01, -.01, .01) + A(0, 0, head().eyec[2]); return np.concatenate(F)[:, ::-1], np.concatenate(U), N, binder.surface(B)
def grow(D, R, spec, name='hair', col=None):
    """spec = (kind, {arguments}); R = refined head of the person"""
    F, U, N, b = _made((spec[0], tuple(sorted(spec[1].items())))); L = dict(L0); L.update(D['look']); return dict(name=name, P=binder.follow(b, R), F=F, uv=U, N=N, mat=hair_mat((name + '_' if name != 'hair' else '') + D['id'], col or L['hair'], L['grey']), bind=b)
