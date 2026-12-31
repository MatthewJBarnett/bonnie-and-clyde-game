"""The living shape of a face over the base: bone that shows, fat that sags, folds, lopsidedness. Heights in cm over the neutral head, as a function of place, so the same function
moves the points of the mesh and, for what is finer than the mesh, paints the normal picture. Places: X the person's left, y forward from the ear line, z up, cm from between the eyes."""
from anat import *
def ell(x, z, cx, cz, a, b): return np.exp(-((x - cx) / a) ** 2 - ((z - cz) / b) ** 2)
def crease(d, w, dep):
    """a fold in skin: a sharp floor, soft swollen lips on both sides"""
    a = np.abs(d) / w; return dep * (-np.exp(-a ** 1.25) + .38 * np.exp(-((a - 2.5) / 1.5) ** 2))
def _n(X, z, f, s, k=0.): return noise3(np.stack([X * f, z * f, 0 * X + s * 3.7 + k], -1).astype('f4'), int(s) % 997 + 7)
def body(F):
    """numbers the forms depend on: thin, fat 0..1, age, male, sag"""
    w = F.get('weight', .5); return np.clip((.47 - w) / .27, 0, 1), np.clip((w - .56) / .28, 0, 1), F['age'], 1 - F['fem']
def large(P, F):
    """bone and fat: broad forms the mesh itself carries"""
    X, y, z = P[..., 0], P[..., 1] - 6.2, P[..., 2]; s = int(F['seed']); t, f, a, m = body(F); old = ss(.25, 1., a) * (.72 + .28 * m + .25 * (1 - m) * ss(.6, 1, a)); lop = .5 * _n(X, z, .13, s, 5); x = np.abs(X + .16 * lop); fr = ss(1.5, 5, y); side = ss(-1, 2, y); g = F.get('gaunt', 1.) * (1 - .45 * F['fem'] * (1 - .6 * a)); q_ = 1 - .45 * F['fem'] * (1 - .7 * a)
    h = m * .15 * np.exp(-((z - 1.72 - .06 * x) / .48) ** 2) * ss(.4, 1.3, x) * ss(5.4, 3.8, x) * fr - .05 * ell(x, z, 0, .7, .9, .45) * m * fr # brow ridge, root of the nose
    h = h - (.05 * q_ + .30 * t * g + .10 * old) * ell(x, z, 6.5, 2.5, 1.3, 1.7) * side # temples
    h = h + (.06 * q_ + .13 * t * g + .04 * m) * np.exp(-((z + 2.15 + .12 * (x - 4.6)) /   .80) ** 2) * ss(3.3, 4.6, x) * ss(8.0, 6.4, x) * side # cheekbone and its arch
    h = h - (.04 * q_ + .37 * t * g + .12 * old * (1 - f)) * np.exp(-((x - 5.1 + .12 * (z + 5.6)) / 1.25) ** 2 - ((z + 5.7) / 1.75) ** 2) * side # hollow of the cheek
    h = h + (.06 + .10 * f) * ell(x, z, 3.7, -3.1, 1.0, .75) * fr + .20 * f * ell(x, z, 4.6, -5.8, 1.9, 2.1) * side # cheek fat
    h = h + (.07 * f + .27 * old * (1 - .45 * t)) * ell(x, z, 4.35, -9.1, .95, .85) * side - .11 * old * ell(x, z, 3.05, -9.9, .50, .65) * side # jowl and the notch before it
    zt = -.98 - .50 * np.clip(x - 1.7, 0, 3) + .13 * np.clip(x - 3.4, 0, 3) ** 2; b = F.get('bags', .3); h = h - ((.05 + .10 * t) * q_ + .09 * old) * np.exp(-((z - zt) / .24) ** 2) * ss(1.3, 1.9, x) * ss(4.6, 3.4, x) * fr + (.03 + .17 * b * (.35 + old)) * np.exp(-((z - zt - .46) / .27) ** 2) * ss(1.6, 2.3, x) * ss(4.5, 3.7, x) * fr # tear trough and bag
    h = h + .15 * old * ell(x, z, 4.15, 1.05, .75, .42) * fr - (.10 * t * q_ + .07 * old) * ell(x, z, 2.35, 1.12, .65, .30) * fr # lid that hangs outside, hollow above it inside
    h = h - (.06 + .06 * old) * np.exp(-((z + 8.75 - .10 * x * x) / .30) ** 2) * ss(2.3, 1.1, x) * fr + .05 * m * ell(x, z, 0, -10.4, 1.2, .7) * fr # under the lower lip, chin
    h = h + .038 * np.exp(-((x - .43) / .15) ** 2) * ss(-6.5, -6.1, z) * ss(-4.95, -5.4, z) * fr - .045 * np.exp(-(x / .22) ** 2) * ss(-6.5, -6.1, z) * ss(-4.9, -5.4, z) * fr # philtrum
    return h + q_ * (.075 * _n(X, z, .24, s) + .035 * _n(X, z, .55, s, 9) + .016 * _n(X, z, 1.25, s, 17)) * ss(-3, 3, y) * ss(6.5, 5., np.abs(z - .6) * .72) # nobody is smooth or even
def folds(P, F):
    """creases of use and age; the mesh takes what it can, the normal picture the rest"""
    X, y, z = P[..., 0], P[..., 1] - 6.2, P[..., 2]; s = int(F['seed']); t, f, a, m = body(F); r = np.random.default_rng(s + 5); sd = np.where(X > 0, 1, -1); x = np.abs(X); fr = ss(2., 5, y); w1 = _n(X, z, .75, s, 21); w2 = _n(X, z, 2.1, s, 23); br = np.clip(.62 + .75 * _n(X, z, .85, s, 29), 0, 1.3); lr = 1 + .22 * sd * r.uniform(-1, 1); A1 = ss(.10, .95, a) * (.72 + .28 * m); sun = F.get('sun', .3); Aw = np.clip(A1 * (.75 + .45 * sun), 0, 1.35)
    xn = np.interp(z, [-9.6, -8.6, -7.6, -6.9, -6.0, -5.2, -4.5], [3.75, 3.70, 3.45, 3.15, 2.65, 2.18, 1.82]) + .10 * w1 + .10 * sd * r.uniform(-1, 1); d = x - xn; en = ss(-9.2, -7.6, z) * ss(-4.3, -4.9, z) * fr * lr; h = crease(d, .115, (.035 - .017 * F['fem'] + .115 * A1) * br) * en + (.03 * m + .13 * A1 + .05 * f) * np.exp(-((d - .50) / .40) ** 2) * en - .04 * A1 * np.exp(-((d + .35) / .3) ** 2) * en # nose to mouth
    xm = 2.72 + .20 * np.clip(-7.2 - z, 0, 4) + .07 * w1; h = h + crease(x - xm, .10, .085 * A1 ** 1.4 * br) * ss(-7.0, -7.5, z) * ss(-10.0, -8.9, z) * fr / np.maximum(lr, .7) # mouth corner down
    for i, (o, k) in enumerate(((.95, .050), (1.75, .040), (2.6, .028))): h = h + crease(x - xn - o - .10 * w1 - .05 * w2, .075, k * Aw ** 2 * (.4 + .6 * t + .3) * np.clip(.35 + 1.1 * _n(X, z, .6, s, 41 + i), 0, 1.2)) * ss(-9.6, -7.8, z) * ss(-2.6, -4.4, z) * side_(y) # long lines of thin cheeks
    zf = 2.75
    for i in range(7): # the forehead: broken, uneven, bent over the brows
        zf += r.uniform(.46, .78); b = r.uniform(.35, 1.) * (1 if i < 5 else .4); c = zf + .16 * np.cos(X * .62 + r.uniform(-.5, .5)) + .15 * w1 + .05 * w2 + .05 * X * r.uniform(-1, 1); q = np.clip(.25 + b * .7 + .95 * _n(X, 0 * z + i * 3.3, .42, s, 50 + i), 0, 1.25); h = h + crease(z - c, .060 + .03 * b, .060 * Aw * q * (.62 + .38 * m)) * ss(5.6, 3.2, x) * fr
    for i, (xo, l) in enumerate(((.52, 1.), (-.60, .7), (.12, .35))): h = h + crease(X - xo - .10 * w1 - .16 * (z - 2) * np.sign(xo), .070, .085 * Aw * l * (.30 + .80 * m) * np.clip(ss(.9, 1.5, z) * ss(3.0, 2.0, z), 0, 1)) * fr # frown
    rx, rz = x - 4.50, z + .10; an = np.arctan2(rz, rx); rr = np.hypot(rx, rz); n = 6
    for i in range(n): a0 = -.95 + 1.75 * (i + r.uniform(-.3, .3)) / (n - 1); l = r.uniform(.9, 2.3) * (.7 + .5 * sun); h = h + crease((an - a0 - .10 * np.sin(rr * 2.6 + i * 2) - .05 * w1) * rr, .042, .055 * Aw * r.uniform(.5, 1.1) * br) * ss(.10, .40, rr) * ss(l, l * .5, rr) * (rx > 0) # round the eye
    for i in range(6): zz = -.72 - .20 * i; h = h + crease(z - zz + .30 * np.clip(x - 2.9, -9, 9) * (.4 + .12 * i) - .10 * (x - 2.9) ** 2 * (1 - .1 * i) + .05 * w1 + .03 * w2, .038, .030 * A1 * br * r.uniform(.5, 1.1)) * ss(1.5, 2.1, x) * ss(4.7, 3.8, x) * fr # thin skin below it
    for i, (zo, k) in enumerate(((.86 + ((s * 37) % 100 / 100 - .62) * .50 - .10 * a, .055 * (.5 + (s * 53) % 100 / 110)), (1.12 + .1 * r.random(), .030 * r.random()))): h = h + crease(z - zo - .20 * ga(x - 3., 1.2) + .07 * w1 + .05 * i * (x - 3), .038, k * (.5 + A1) * np.clip(br + .2, 0, 1.2)) * ss(1.5, 2.0, x) * ss(4.7, 4.0, x) * fr # upper lid
    if a > .5:
        for i in range(9): xo = -1.9 + .47 * i + r.uniform(-.1, .1); h = h + crease(X - xo * (1 + .06 * (z + 7)) - .04 * w2, .035, .030 * (a - .45) * 1.8 * br) * (ss(-5.5, -5.9, z) * ss(-6.9, -6.5, z) + .6 * ss(-7.9, -8.2, z) * ss(-8.9, -8.5, z)) * fr # round the mouth
    rd = np.hypot((x - 1.50), (z + 4.55) * .92); h = h + crease(rd - .66 - .03 * w1, .075, .045) * ss(-.25, .3, (x - 1.5) + .55 * (z + 4.55)) * ss(6.5, 7.6, y) * (z > -5.5) # behind the wing of the nose
    return h
def side_(y): return ss(-2, 2, y)
def fade(ke, kl): return ss(4.5, 10.5, ke) * ss(5.5, 9.5, kl) # folds die away towards lids and lips; rings counted from the opening
def params(D, L): b = D['build']; return dict(weight=b.get('weight', .5), age=L['age'], fem=float(b.get('sex') == 'female'), bags=L['bags'], seed=L['seed'], sun=L['sun'], gaunt=L.get('gaunt', 1.), amount=L.get('forms', 1.))
def mend(R):
    """strong shapes can fold the skin over itself, mostly below the eyes: such places are pulled straight again"""
    M = head(); F = M.F2; n = len(R); e = adj(F, n); W = sp.coo_matrix((np.ones(len(e) * 2), (np.r_[e[:, 0], e[:, 1]], np.r_[e[:, 1], e[:, 0]])), (n, n)).tocsr(); W = sp.diags(1 / np.maximum(np.asarray(W.sum(1)).ravel(), 1)) @ W; ke = np.full(M.n, 13.); ins = np.zeros(M.n); ins[M.insock] = 1; ins[M.inmouth] = 1
    for q in M.eye.values():
        for v, k in q.items(): ke[v] = k
    kl = np.full(M.n, 13.); [kl.__setitem__(v, k) for v, k in M.mouth.items()]; P = to_cm(M.S @ M.P0); free = (M.S @ ke > 4.5) & (M.S @ kl > 5.) & (M.S @ ins < .01) & (P[:, 1] > 8) & ~((np.abs(P[:, 0]) < 2.1) & (np.abs(P[:, 2] + 4.6) < 1.1)); T = np.concatenate([F[:, [0, 1, 2]], F[:, [0, 2, 3]], F[:, [0, 1, 3]], F[:, [1, 2, 3]]]); R = R.copy(); cnt = 0
    for _ in range(40):
        fn = nrm(np.cross(R[T[:, 1]] - R[T[:, 0]], R[T[:, 2]] - R[T[:, 0]])); N = vnormals(R, F)
        for _ in range(5): N = nrm(W @ N)
        bad = (fn * N[T].mean(1)).sum(1) < .45; m = np.zeros(n); m[T[bad].ravel()] = 1; m = np.maximum(m, (W @ m) * 1.5).clip(0, 1) * free
        if not m.any(): break
        cnt = max(cnt, int(bad.sum())); R += (W @ R - R) * (m * .6)[:, None]
    return R
def apply(R, D, L):
    """the refined head R (Blender metres) with its forms. Returns it and the heights of the points (cm)"""
    M = head(); R = mend(R); P = to_cm(M.S @ M.P0).astype('f4'); F = params(D, L); h = (large(P, F) + folds(P, F)) * F['amount']; ke = np.full(M.n, 13.); kl = np.full(M.n, 13.)
    for e in (1, -1):
        for v, q in M.eye[e].items(): ke[v] = q
    for v, q in M.mouth.items(): kl[v] = q
    r = 1 - fade(M.S @ ke, M.S @ kl); inside = np.zeros(M.n); inside[M.insock] = 1; inside[M.inmouth] = 1; h = h * (1 - np.clip(r + M.S @ inside, 0, 1)); xx, zz = np.abs(P[:, 0]), P[:, 2]; h = h * (1 - .85 * np.clip(1.3 * ell(xx, zz, 1.75, -4.55, .55, .75), 0, 1)); rim = np.zeros(M.n); rim[M.rim] = 1; e = M.S @ rim
    h = h * (1 - np.clip(e * 2, 0, 1)); N = vnormals(R, M.F2); return R + N * h[:, None] * .01 * (D['person'].k / head().k), h
