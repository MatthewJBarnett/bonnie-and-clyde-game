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
def cards(C, w, cell, up=None, taper=.25):
    """centre lines (n,k,3) -> strips lying flat; cell = which quarter of the picture"""
    n, k, _ = C.shape; T = nrm(np.gradient(C, axis=1)); N = upright(C.reshape(-1, 3)).reshape(C.shape) if up is None else up; S = nrm(np.cross(T, N)); t = np.linspace(0, 1, k)[None, :, None]; W = np.reshape(w, (-1, 1, 1)) * (1 - taper * t ** 2) / 2; P = np.stack([C - S * W, C + S * W], 2).reshape(-1, 3); b = np.arange(n)[:, None] * k * 2 + np.arange(k - 1)[None] * 2; F = np.stack([b, b + 1, b + 3, b + 2], -1).reshape(-1, 4)
    u0 = (np.asarray(cell) / 8)[:, None, None]; uv = np.stack([np.broadcast_to(u0 + np.array([.004, .121])[None, None, :], (n, k, 2)), np.broadcast_to(1 - t, (n, k, 2))], -1).reshape(-1, 2); Nn = np.repeat(nrm(N), 2, 1).reshape(-1, 3); side = np.tile(np.array([-1., 1.]), n * k)[:, None]; Nn = nrm(Nn + np.repeat(S, 2, 1).reshape(-1, 3) * side * .35); return P, F, uv, Nn
@once
def strands(size=1024, seed=4):
    """eight columns of hair: 0-3 dense, 4-5 thin for edges, 6 wisps, 7 tight curls. returns (shade, alpha, normal)"""
    H = size; Wd = size; rng = np.random.default_rng(seed); al = np.zeros((H, Wd), 'f4'); sh = np.zeros((H, Wd), 'f4'); dz = np.full((H, Wd), -1., 'f4'); nx = np.zeros((H, Wd), 'f4'); cw = Wd // 8; y = np.arange(H); v = y / H
    for c in range(8):
        n = (95, 90, 85, 80, 34, 26, 9, 60)[c]
        for i in range(n):
            x0 = rng.uniform(.05, .95); lean = (x0 - .5) * -.35 * rng.uniform(.2, 1.2); am, fr, p0 = rng.uniform(0, .03), rng.uniform(.6, 2), rng.uniform(0, 6.28); x = x0 + lean * v ** 1.6 + am * np.sin(v * 6.28 * fr + p0) * v
            if c == 7: x = x0 + .07 * np.sin(v * 6.28 * rng.uniform(5, 8) + p0)
            r = rng.uniform(.9, 1.7) * size / 1024; end = rng.uniform(.72, 1.02) if c != 6 else rng.uniform(.5, 1.); beg = rng.uniform(0, .22) if c < 4 else rng.uniform(0, .38); s = rng.uniform(.74, 1.18); z = rng.random(); a = ss(beg, beg + .05, v) * ss(end, end - .12, v); wd = r * (1 - .55 * ss(end - .35, end, v)); px = c * cw + np.clip(x, .02, .98) * cw
            for o in range(-3, 4):
                xi = np.round(px).astype(int) + o; e = (xi - px) / wd; m = np.clip(1.25 - np.abs(e), 0, 1) * a; ok = (xi >= c * cw) & (xi < (c + 1) * cw) & (m > .02); Y, X = y[ok], xi[ok]; top = z > dz[Y, X]; Y2, X2 = Y[top], X[top]; mm = m[ok][top]; keep = mm > .45; al[Y, X] = np.maximum(al[Y, X], m[ok]); sh[Y2, X2] = np.where(keep | (sh[Y2, X2] == 0), s * (1 - .22 * np.abs(e[ok][top])) * (.80 + .35 * v[Y2]), sh[Y2, X2]); nx[Y2, X2] = np.where(keep, np.clip(e[ok][top], -1, 1), nx[Y2, X2]); dz[Y2[keep], X2[keep]] = z
    i = distance_transform_edt(sh == 0, return_distances=False, return_indices=True); sh = sh[i[0], i[1]]; nx = nx[i[0], i[1]] * .7; return sh, al, np.dstack([nx, 0 * nx, np.sqrt(1 - nx ** 2)]).astype('f4')
def hair_mat(i, col, grey=0., r=.42):
    sh, al, no = strands(); rng = np.random.default_rng(3); H, W = sh.shape; stripe = gaussian_filter(rng.random((1, W)), (0, 1.5)); g = np.clip(grey * 1.25 + (stripe - .5) * 3.5 * min(grey, 1 - grey), 0, 1)[..., None] * np.ones((H, 1, 1)); c = mix(A(col) * np.ones((H, W, 1)), A(.50, .485, .46), g); v = 1 - np.arange(H)[:, None, None] / H; rgb = c * sh[..., None] * mix(1, .72, ss(.75, 1., v)); return dict(name='hair_' + i, rgb=rgb.astype('f4'), alpha=al, nrm=no, rough=np.full((H, W), r, 'f4') + (.15 * (1 - sh.clip(0, 1))).astype('f4'), spec=.45, r=r)
@once
def _scalp(n=9000, seed=2):
    """points spread evenly over the head, with the height over the hairline"""
    rng = np.random.default_rng(seed); d = nrm(rng.normal(size=(n * 3, 3))); d = d[d[:, 2] > -.9]; P = onto(CEN + d, np.zeros(len(d))); return P
def above(P, recede=0.):
    x = np.abs(P[:, 0]); th = np.arctan2(x, P[:, 1] - 6.2); return P[:, 2] - hairline(th) - recede * (2.6 * ga(th - .55, .33) + 1.2 * ga(th, .5))
def roots(n, seed, lo=0., hi=99., recede=0., where=None):
    P = _scalp(); a = above(P, recede); th = np.arctan2(np.abs(P[:, 0]), P[:, 1] - 6.2); m = (a > lo) & (a < hi)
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
def fly(out, n, seed, recede=0., w0=None, H=1.):
    """single hairs that stand off the head, and the down along the hairline"""
    r = np.random.default_rng(seed + 91); P, a = roots(n, seed + 31, .2, 99, recede, w0); d0 = r.normal(size=(len(P), 3)); L = 2.4 * r.uniform(.6, 1.6, len(P)); h = r.uniform(.25, 1.1, len(P)) * H; out.append((lines(P, lambda P, t, n: A(.0, -.8, -.45) + d0 * .75, L, 4, lambda t, P: .05 + h * np.sin(np.pi * np.clip(t * .75 + .05, 0, 1)), r, .3), .16 * np.ones(len(P)), np.full(len(P), 6)))
    P, a = roots(n, seed + 47, -.55, .25, recede, w0); d0 = r.normal(size=(len(P), 3)); out.append((lines(P, lambda P, t, n: np.stack([.5 * np.sign(P[:, 0]), -1. + 0 * P[:, 0], -.3 + 0 * P[:, 0]], 1) + d0 * .5, 1.1 * r.uniform(.5, 1.4, len(P)), 3, lambda t, P: .03 + .10 * t, r, .2), .022 * r.uniform(.7, 1.3, len(P)), r.integers(0, 3, len(P)))); return out
def men(style, seed=1, recede=0., lift=1., long=1., mess=0.):
    r = np.random.default_rng(seed); out = []; fl = dict(side=comb(4.2), side_r=comb(-4.2), slick=back_(), crop=crop(), bald=comb(0., 1., 1.)).get(style, comb(4.2)); w0 = None
    if style == 'bald': w0 = lambda P: (above(P) > 0) & (P[:, 2] < 4.7 - 1.7 * ss(-1, 8, P[:, 1])) & (P[:, 1] < 10.5)
    side = lambda P: ss(6.8, 3.2, P[:, 2]) # short at the sides and the neck
    for layer, (n, lo, w, cell, h) in enumerate(((520, .25, 1.15, (0, 4), .10), (420, .8, 1.0, (0, 4), .34), (420, -.25, .55, (4, 6), .05), (150, .9, .7, (4, 7), .55))):
        if style == 'crop': n = int(n * 1.5)
        P, a = roots(n, seed + layer, lo, 99 if layer != 2 else 1.4, recede, w0); sd = side(P); L = mix(6.2, 2.0, sd) * long * r.uniform(.8, 1.15, len(P))
        if style == 'crop': L = mix(2.6, 1.5, sd) * long * r.uniform(.8, 1.15, len(P))
        if style == 'bald': L = 2.6 * long * r.uniform(.7, 1.1, len(P))
        if style == 'slick': L = mix(7.5, 2.6, sd) * long * r.uniform(.85, 1.1, len(P))
        L *= mix(.55, 1, ss(.1, 1.6, a)); H = lift * mix(1.0, .35, sd) * (ss(0, 2.2, a) * .75 + .25)
        def off(t, P, H=H, h=h): return .03 + H * (h + .55 * np.sin(np.pi * np.clip(t * .9 + .06, 0, 1)) ** .8 * (.6 + h)) * (1 - .35 * t)
        C = lines(P, fl, L, 5, off, r, .10 + mess); out.append((C, w * r.uniform(.75, 1.2, len(P)) * mix(1, .8, sd), r.integers(*cell, len(P))))
    return fly(out, 170 if style != 'bald' else 90, seed, recede, w0, .8 + mess)
def curls(seed=1, recede=0., h=.45, w0=None, size=1.):
    """close, tight natural curls"""
    r = np.random.default_rng(seed); out = []
    for layer, (n, lo, hh) in enumerate(((900, .05, .2), (900, .3, 1.))):
        P, a = roots(n, seed + layer, lo, 99, recede, w0); m = len(P); d0 = r.normal(size=(m, 3)); L = 1.5 * size * r.uniform(.7, 1.2, m); H = h * ss(-.3, 1.2, a) * hh
        def flow(P, t, n, d0=d0): ph = t[:, None] * 5.; e = np.cross(n, d0); return d0 * np.cos(ph) + e * np.sin(ph)
        C = lines(P, flow, L, 4, lambda t, P, H=H: .04 + H * (.45 + .55 * np.sin(np.pi * t)), r, .1); out.append((C, .85 * size * r.uniform(.8, 1.2, m), np.full(m, 7)))
    return out
def women(style, seed=1, length=1., wave=.38, mess=.05, part=3.6):
    """bob: finger waves to the jaw. bun: drawn back into a knot. roll: waved top, rolled at the neck. pony, plait, crown"""
    r = np.random.default_rng(seed); out = []; s = np.sign(part)
    knot = {'bun': A(0, -5.4, -.5), 'roll': A(0, -4.6, -5.4), 'high': A(0, -2.8, 9.6), 'pony': A(0, -5.4, 3.2), 'crown': A(0, -5.0, 1.)}.get(style)
    def fbob(P, t, n):
        x, y, z = P.T; top = ss(3.5, 7.8, z); over = np.where((part - x) * s > 0, -s, s); return np.stack([over * 1.3 * top + np.sign(x) * .12 * (1 - top), -.42 * (1 - top) * ss(-3, 6, y) - .18 * top + .35 * ss(-3.5, -7, z) * ss(-4, 2, y), -1.15 * (1 - top) - .12 * top], 1)
    def fknot(P, t, n):
        x, y, z = P.T; top = ss(4., 8., z) * ss(-2., 5., y); d = nrm(knot - P); over = np.where((part - x) * s > 0, -s, s); return d + np.stack([over * .8 * top, 0 * x, 0 * x], 1)
    fl = fbob if knot is None else fknot; W = lambda P, t: wave * np.sin(P[:, 2] * 1.75 + .9 * np.sin(np.arctan2(P[:, 0], P[:, 1] - 6)) * 2)
    for layer, (n, lo, w, cell, h) in enumerate(((420, .25, 1.4, (0, 4), .15), (420, .7, 1.2, (0, 4), .55), (420, -.25, .6, (4, 6), .08), (110, .9, .6, (5, 7), .8))):
        P, a = roots(n, seed + layer, lo, 99 if layer != 2 else 1.4)
        if knot is None: th = np.abs(np.arctan2(P[:, 0], P[:, 1] - 6.2)); drop = P[:, 2] + (6.0 + 1.2 * (length - 1) * 6); L = np.clip(drop * 1.06 + 2.2 * ss(4, 8, P[:, 2]), 2.0, 22) * r.uniform(.86, 1.02, len(P))
        else: L = np.linalg.norm(knot - P, axis=1) * 1.12 * r.uniform(.9, 1.0, len(P)); L = np.where(L < 1.5, 1.5, L)
        body = 1.45 if knot is None else .95
        def off(t, P, h=h, a=a): return .05 + (ss(0, 2., a) * .7 + .3) * (.25 + h * .7 + body * ss(0, .55, t) * (.5 + .5 * h) * (1 if knot is not None else ss(-9.5, -5.5, P[:, 2]) * .85 + .15)) + np.maximum(W(P, t), -.2) * ss(.02, .2, t) * (1 if knot is None else .5)
        C = lines(P, fl, L, 9 if knot is None else 7, off, r, mess); out.append((C, w * r.uniform(.8, 1.2, len(P)), r.integers(*cell, len(P))))
    fly(out, 190, seed)
    if knot is not None: # the knot itself: strands wound round
        big = dict(bun=(2.5, 1.7), roll=(1.5, 1.2), high=(2.3, 1.7), pony=(1.1, .9), crown=(1.2, 1.))[style]; n = 130; t = np.linspace(0, 1, 8)[None]; k0 = onto(knot[None], np.array([big[1] * .75]))[0]; ax = upright(k0[None])[0]; e1 = nrm(np.cross(ax, A(0, 0, 1))) ; e2 = np.cross(ax, e1); a0 = r.uniform(0, 6.28, (n, 1)); tb = r.uniform(-1.4, 1.6, (n, 1)); an = a0 + t * r.uniform(1.2, 2.4, (n, 1)); tb = tb + .5 * t * r.normal(size=(n, 1)); R = big[0] * (.55 + .45 * np.cos(tb)); h = big[1] * np.sin(tb); wide = 2.2 if style == 'roll' else 1.
        C = k0 + (np.cos(an) * R * wide)[..., None] * e1 + (np.sin(an) * R * (1 if style != 'roll' else .85))[..., None] * e2 + h[..., None] * ax; N = nrm(C - k0 + ax * .3); out.append((C, .9 * r.uniform(.7, 1.2, n), r.integers(0, 4, n), N))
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
    r = np.random.default_rng(seed); n = dict(moustache=230, goatee=260, full=1100, prophet=1200, handlebar=260, brush=330)[kind]; full = kind in ('full', 'prophet'); x = r.uniform(0, 7.2 if full else 2.9, n * 6) * r.choice([-1, 1], n * 6); z = r.uniform(-12.5, -1., n * 6); ax = np.abs(x); lip = np.interp(ax, [0, .5, 1.5, 2.6], [-6.45, -6.35, -6.6, -7.15])
    tache = (z > lip) & (z < -5.45 - .12 * ax) & (ax < 2.75); chin = (z < -8.4 - .25 * np.cos(ax)) & (ax < 1.7); fullm = (z < np.interp(ax, [0, 1.2, 2.6, 3.5, 4.6, 5.8, 7.2], [-8.3, -8.6, -7.2, -6.2, -4.6, -3., -1.2])); m = dict(moustache=tache, handlebar=tache, brush=tache, goatee=tache | chin | (fullm & (ax < 2.4)), full=tache | fullm, prophet=tache | fullm)[kind]; x, z = x[m][:int(n * dens)], z[m][:int(n * dens)]; p = binder.front(x, z); p = to_cm(p); ok = p[:, 1] > 1; p = p[ok]; x = p[:, 0]; z = p[:, 2]; ax = np.abs(x); up = z > -7.4 + 0 * z; up &= ax < 2.8
    ln = dict(moustache=1., goatee=1.8, full=2.6, prophet=7.5, handlebar=1.5, brush=1.4)[kind]; L = np.where(up, dict(handlebar=1.7, brush=1.35).get(kind, 1.0), ln * mix(1, .45, ss(3, 6.5, ax))) * r.uniform(.8, 1.15, len(p)); sx = np.sign(x); d = np.where(up[:, None], np.stack([sx * (.35 + .32 * ax), .35 + 0 * x, -.75 + (.35 * ax if kind == 'handlebar' else 0 * x)], 1), np.stack([sx * .12, .45 * ss(5, 1, ax), -1 + 0 * x], 1)); d = nrm(d + r.normal(size=d.shape) * .13); P, T, tr = binder.tree(); PN = vnormals(P, M_F()) * A(1, -1, 1); cz = head().eyec[2]; pts = []; q = p.copy(); st = (L / 4)[:, None]; thick = np.where(up, .22, mix(.75, .35, ss(3, 6.5, ax))) * r.uniform(.3, 1.2, len(p)); free = 0 * x; Ns = []
    for k in range(5): # lie on the skin, then hang free below the jaw
        f, w, c, _ = tr.near(q * A(.01, -.01, .01) + A(0, 0, cz)); s = to_cm(c); n = nrm((PN[T[f]] * w[..., None]).sum(1)); n = nrm(n * A(1, 1, .6) + A(0, .25, 0)); hang = np.clip(free, 0, 1)[:, None]; o = (.04 + thick * (k / 4) ** .7)[:, None]; pos = mix(s + n * o, q, hang); pts.append(pos); Ns.append(n); g = np.where(up[:, None], d, nrm(d + A(0, .10, 0) * hang - x[:, None] * A(.07, 0, 0) * hang)); g = mix(g - n * (g * n).sum(1, keepdims=True), g, hang); q = pos - n * o * (1 - hang) + nrm(g) * st; free = np.maximum(free, ss(-9.6, -10.6, q[:, 2])) if full or kind == 'goatee' else free
    C = np.stack(pts, 1); N = np.stack(Ns, 1); return [(C, .5 * r.uniform(.7, 1.2, len(p)), r.integers(0, 6, len(p)), N)]
def M_F(): return head().F2[head().part2 == 0]
@once
def _made(key):
    """builds and fastens a style once"""
    fn, kw = key; S = dict(men=men, women=women, curls=curls, beard=beard)[fn](**dict(kw)); P, F, U, N, n = [], [], [], [], 0
    for g in S: p, f, u, nn = cards(g[0], g[1], g[2], g[3] if len(g) > 3 else None); P.append(p); F.append(f + n); U.append(u); N.append(nn); n += len(p)
    P = np.concatenate(P); N = np.concatenate(N) * A(1, -1, 1); B = P * A(.01, -.01, .01) + A(0, 0, head().eyec[2]); return np.concatenate(F)[:, ::-1], np.concatenate(U), N, binder.surface(B)
def grow(D, R, spec, name='hair', col=None):
    """spec = (kind, {arguments}); R = refined head of the person"""
    F, U, N, b = _made((spec[0], tuple(sorted(spec[1].items())))); L = dict(L0); L.update(D['look']); return dict(name=name, P=binder.follow(b, R), F=F, uv=U, N=N, mat=hair_mat((name + '_' if name != 'hair' else '') + D['id'], col or L['hair'], L['grey']), bind=b)
