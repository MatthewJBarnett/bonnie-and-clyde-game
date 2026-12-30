"""Cloth, leather, felt and straw as pictures, woven in the place of the cloth itself (cm across and along), with seams, wear, dirt and the shade between folds."""
from cloth import *; from skin import relief, spread; from core import *
def _tw(x, w): return .5 + .5 * np.cos(2 * np.pi * x / w)
def _line(x, p, w): d = np.abs(((x / p + .5) % 1) - .5) * p; return ss(w, w * .5, d)
def weave(spec, s, t, X, seed, px):
    """spec (kind, colour, second colour, ...) -> colour, height in cm, roughness, sheen. px = cm per texel; threads finer than two texels fade out"""
    k = spec[0]; c = A(spec[1]) * np.ones((*s.shape, 1)); b = A(spec[2]) if len(spec) > 2 and spec[2] is not None else A(spec[1]) * .7; vis = lambda w: float(np.clip((w / px - 1.6) / 1.6, 0, 1)); Q = np.stack([s, t, 0 * s + seed], -1).astype('f4'); slub = noise3(Q * A(1.1, 9, 1), 3) * .5 + noise3(Q * A(9, 1.1, 1), 4) * .5; big = fbm(X * .09 + seed, 3, 7); mid = fbm(X * .5 + seed, 3, 8); h = .006 * slub; ro = .86 + .05 * mid; m = lambda f, col: mix(c, A(col) * np.ones_like(c), np.clip(f, 0, 1)[..., None])
    if k in ('plain', 'cotton', 'linen'): c = c * (1 + (.05 if k != 'linen' else .10) * slub)[..., None]; h = h * (1 if k != 'linen' else 2)
    elif k == 'denim': d = _tw(s + t * .7, .16); c = m(.30 + .35 * d * vis(.16) + .22 * noise3(Q * A(14, 1.2, 1), 5), b); h = h + .004 * d * vis(.16)
    elif k == 'twill': d = _tw(s + t, .22); c = m(.25 + .4 * d * vis(.22) + .15 * slub, b); h = h + .004 * d * vis(.22)
    elif k == 'herring': z = np.abs(((s / 1.5) % 1) - .5) * 1.5; d = _tw(z * 2 + t, .36); c = m(.2 + .55 * d * vis(.36) + .2 * slub, b); h = h + .004 * d
    elif k == 'pin': c = c * (1 + .10 * slub)[..., None]; c = m(_line(s, spec[3] if len(spec) > 3 else 1.6, .055 + px * .5) * (.55 + .5 * slub) * .75, b)
    elif k == 'stripe': p = spec[3] if len(spec) > 3 else 1.; c = c * (1 + .05 * slub)[..., None]; c = m(_line(s, p, p * .22 + px * .3) * .85, b)
    elif k == 'plaid': p = spec[3] if len(spec) > 3 else 4.; d = A(spec[4]) if len(spec) > 4 else b * .5; f1, f2 = _line(s, p, p * .26), _line(t, p, p * .26); c = m(f1 * .5 + f2 * .5, b); f3 = np.maximum(_line(s + p / 2, p, p * .05 + px * .3), _line(t + p / 2, p, p * .05 + px * .3)); c = mix(c, d * np.ones_like(c), (f3 * .7)[..., None]); c *= (1 + .08 * slub)[..., None]
    elif k == 'check': p = spec[3] if len(spec) > 3 else 1.; f1, f2 = (np.floor(s / p) % 2), (np.floor(t / p) % 2); c = m((f1 + f2) * .5, b); c *= (1 + .05 * slub)[..., None]
    elif k in ('floral', 'dots'):
        p = spec[3] if len(spec) > 3 else 2.4; e = [A(x) for x in spec[4]] if len(spec) > 4 else [b]; q = np.stack([s / p, t / p, 0 * s + .5], -1); i, j = np.floor(q[..., 0]), np.floor(q[..., 1]); best = np.full(s.shape, 9.); col = np.zeros(s.shape, int); an = np.zeros(s.shape); r1 = lambda a, bb, z: np.modf(np.abs(np.sin(a * 127.1 + bb * 311.7 + z * 74.7 + seed) * 43758.5))[0]
        for di in (-1, 0, 1):
            for dj in (-1, 0, 1): a, bb = i + di, j + dj; ox = a + (.5 if k == 'dots' else .2 + .6 * r1(a, bb, 1)) + (.5 * (bb % 2) if k == 'dots' else 0); oy = bb + (.5 if k == 'dots' else .2 + .6 * r1(a, bb, 2)); dx, dy = q[..., 0] - ox, q[..., 1] - oy; dd = np.hypot(dx, dy); u = dd < best; best = np.where(u, dd, best); col = np.where(u, (r1(a, bb, 3) * len(e)).astype(int), col); an = np.where(u, np.arctan2(dy, dx) + r1(a, bb, 4) * 6, an)
        E = np.stack(e)[np.clip(col, 0, len(e) - 1)]; rad = .15 if k == 'dots' else .24 * (.75 + .30 * np.abs(np.cos(an * 2.5))); f = ss(rad + px / p, rad - px / p, best); c = mix(c, E, f[..., None]); c = mix(c, E * .35 + .30, (ss(.07, .05, best) * (k == 'floral'))[..., None])
        if k == 'floral': lf = ss(.05, .02, np.abs(noise3(np.stack([s, t, 0 * s + seed], -1) * .9 / p * 2, 21))) * ss(.36, .30, np.abs(best - .42)) * .6; c = mix(c, e[-1] * .7 * np.ones_like(c), lf[..., None])
        c *= (1 + .05 * slub)[..., None]
    elif k == 'knit': d = np.abs(np.sin(np.pi * (s / .36))); v = np.abs(np.sin(np.pi * (t / .30 + d * .5))); c = c * (.72 + .28 * (d * .6 + v * .4))[..., None]; h = .05 * d + .02 * v; ro = .93 + 0 * s
    elif k == 'cord': d = np.abs(np.sin(np.pi * s / .38)); c = c * (.62 + .45 * d * vis(.38) + .2 * (1 - vis(.38)))[..., None]; h = .035 * d; ro = .92 + 0 * s
    elif k == 'satin': c = c * (1 + .04 * slub)[..., None]; h = h * .3; ro = .36 + .05 * mid
    elif k == 'tie': d = np.abs(((s + t) / 3.6 % 1) - .5) * 3.6; c = m(ss(.62, .52, d), b); f = _line(s - t, .8, .12) * _line(s + t, .8, .12); c = mix(c, A(spec[3]) * np.ones_like(c), (f * .8)[..., None]) if len(spec) > 3 else c; ro = .48 + .04 * mid
    elif k == 'leather': d1, d2, _ = worley(X * 5.5 + seed, 5); g = fbm(X * .8 + seed, 4, 6); cr = np.abs(noise3(X * A(2.2, .8, 2.2) + seed, 9)); c = m(ss(-.3, .5, g), b); c = mix(c, c * 1.9 + .02, (ss(.05, .0, cr) * .35)[..., None]); h = -.006 * ss(.12, 0, d2 - d1) - .010 * ss(.06, .0, cr); ro = .40 + .14 * g + .1 * ss(.05, .0, cr)
    elif k == 'felt': g = fbm(X * 6, 3, 11); c = m(.5 + .8 * big, b); c *= (1 + .10 * g)[..., None]; h = .006 * g; ro = .93 + 0 * s
    elif k == 'straw': sp = np.hypot(X[..., 0], X[..., 1] - 1.2) + .22 * X[..., 2] * 1.; d = np.abs(np.sin(np.pi * sp / .55)); z = np.arctan2(X[..., 0], X[..., 1]) * 24; b2 = _tw(z + (np.floor(sp / .55) % 2) * .5 * 2, 2.); c = c * (.55 + .35 * d + .22 * b2 * d + .2 * mid)[..., None]; h = .06 * d + .02 * b2 * d; ro = .62 + 0 * s
    elif k == 'rubber': ro = .55 + .1 * mid
    return c, h, ro
def look(J, specs, size=1024, P=None, wear=.35, dirt=.3, seed=1, dust=(.21, .145, .085), damp=0., opened=None, stain=0.):
    """pictures for a garment. specs {kind: weave spec}; wear 0..1 fades edges, knees, elbows; dirt collects low and at cuffs"""
    P = J.P if P is None else P; N = vnormals(P, J.F); cov_ = J.side / size; part_ = np.zeros((len(J.F), 4, 1)); at = np.concatenate([P[J.F] * 100, N[J.F], J.st, J.hem[J.F][..., None], (np.ones(len(P)) if opened is None else opened)[J.F][..., None], np.repeat(J.kind[:, None, None], 4, 1).astype('f8')], 2); o, cov = texels(J.F, J.uvn, at, size); i = distance_transform_edt_(~cov); o = o[i[0], i[1]]; X = o[..., :3]; Nn = nrm(o[..., 3:6]); s, t, hem, op = o[..., 6], o[..., 7], o[..., 8], o[..., 9]; kd = np.round(o[..., 10]).astype(int); C = np.zeros((size, size, 3)); H = np.zeros((size, size)); R = np.full((size, size), .8); M = np.zeros((size, size)); px = max(cov_, .02); soft = lambda a: a
    for k in np.unique(kd):
        sp_ = specs.get(int(k)) or specs.get(0); m = kd == k; ys, xs = np.where(m); y0, y1, x0, x1 = ys.min(), ys.max() + 1, xs.min(), xs.max() + 1; w = (slice(y0, y1), slice(x0, x1)); mm = m[w]
        if sp_[0] == 'metal': c = A(sp_[1]) * (1 + .15 * fbm(X[w] * 2., 3, 3))[..., None]; h = 0 * s[w]; r = .34 + .16 * fbm(X[w] * 1.5, 3, 5); M[w] = np.where(mm, 1, M[w])
        elif sp_[0] == 'glow': c = A(sp_[1]) * np.ones((*mm.shape, 1)); h = 0 * s[w]; r = 0 * h + .1
        elif sp_[0] == 'horn': c = A(sp_[1]) * (1 + .5 * noise3(X[w] * 2., 3))[..., None]; h = 0 * s[w]; r = 0 * h + .32
        else:
            c, h, r = weave(sp_, s[w], t[w], X[w], seed + int(k) * 3, px)
            if sp_[0] not in ('felt', 'straw', 'rubber'): # the turned edge, its stitching, puckers
                e = hem[w]; st_ = ss(.16, .05, np.abs(e - .62)) * ss(.45, .62, _tw(s[w] + t[w], .34)); h = h + .022 * ss(.0, .28, e) - .012 * ss(.12, .04, np.abs(e - .62)) + .018 * st_ + .010 * noise3(np.stack([s[w], t[w], e], -1) * 1.6, 31) * ss(1.6, .3, e); c = c * (1 - .22 * ss(.10, .0, np.abs(e - .70)))[..., None]
                thr = A(.50, .33, .16) if sp_[0] == 'denim' else None
                if thr is not None: c = mix(c, thr * np.ones_like(c), (st_ * .55)[..., None])
        C[w] = np.where(mm[..., None], c, C[w]); H[w] = np.where(mm, h, H[w]); R[w] = np.where(mm, r, R[w])
    cloth_ = M < .5; hz = X[..., 2] - X[..., 2].min(); n1 = fbm(X * .22 + seed, 4, 41); n2 = fbm(X * .9 + seed, 3, 42); crump = fbm(X * A(.45, .45, .28) + seed, 3, 43); rid = np.abs(noise3(X * A(.42, .42, .24) + seed + 9 + .5 * n2[..., None] * .4, 44)); rid2 = np.abs(noise3(X * A(.85, .85, .5) + seed + 19, 45)); H = H + cloth_ * (.035 * crump - .055 * ss(.16, .0, rid) * ss(-.1, .4, n1) - .022 * ss(.14, .0, rid2) * ss(-.2, .4, n2)) * (.35 + wear) # pressed-in creases of a day's wear
    ed = ss(.9, .0, hem); fade = np.clip(wear * (.55 * ed * (.5 + n2) + .35 * ss(.0, .6, n1) + .30 * ss(.55, 1., op) * ss(-.2, .5, n2)), 0, 1) * cloth_; g = C.mean(-1, keepdims=True); C = mix(C, mix(C, g, .35) * 1.45 + .035, fade[..., None])
    D = np.clip(dirt * (.25 * ss(-.2, .7, n1) + .75 * ss(.0, .6, n2 + .55 * ss(1., .25, op)) * .55), 0, 1); C = mix(C, A(dust) * (.55 + .45 * C.mean() / .3), np.clip(D, 0, .8)[..., None])
    if stain: C = mix(C, A(.035, .028, .022), (stain * ss(.25, .6, fbm(X * .16 + seed + 5, 4, 51)))[..., None])
    ao = mix(.45, 1, ss(.05, .75, op)); C = C * mix(.72, 1, ss(.0, .7, op))[..., None]; R = np.clip(R + .06 * D, .2, .97); nr = relief(X * A(1, -1, 1), Nn * A(1, -1, 1), H.astype('f4'), cov, 1.1); return dict(rgb=np.clip(C, .003, .92).astype('f4'), nrm=nr, rough=R.astype('f4'), ao=ao.astype('f4'), metal=M.astype('f4') if M.any() else 0.)
def distance_transform_edt_(m): from scipy.ndimage import distance_transform_edt; return distance_transform_edt(m, return_distances=False, return_indices=True)
