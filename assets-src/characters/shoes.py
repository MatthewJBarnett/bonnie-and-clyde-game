"""Shoes and boots, built round the foot of the average person: welt, sole, heel, toe cap, laces. Kinds: 0 leather, 1 sole, 2 laces, 3 metal."""
from garments import *
from scipy.interpolate import PchipInterpolator as PC
def _frame(B, s):
    """heel point, direction to the toes, sideways (away from the other foot), length of the foot, ankle"""
    f, u, l = islands(); q = B.p.co[np.unique(f[l == (8 if s > 0 else 5)])]; q = q[q[:, 2] < .10 * B.k]; toe = B.pl['toe_l' if s > 0 else 'toe_r']; an = B.pl['foot_l' if s > 0 else 'foot_r']; d = nrm((toe - an) * A(1, 1, 0)); a = q @ d; side = nrm(np.cross(d, Z)); side = side if side[0] * s > 0 else -side; h = an + d * (a.min() - an @ d); h[2] = 0; return h, d, side, a.max() - a.min(), an
@once
def shoes(sex='male', kind='oxford', heel=.024, shaft=.0, toe=.5, strap=False):
    """kind oxford, boot (laced to above the ankle), western and cavalry (tall, smooth), lady (heel, strap)"""
    B = ref(sex); ps = []; k = B.k; lady = kind == 'lady'; tall = kind in ('western', 'cavalry'); sole = .009 if not lady else .005
    for s in (1, -1):
        H, d, sd, L, an = _frame(B, s); fl = s < 0; L0 = L + .012 + .012 * toe; H = H - d * .008; W = .101 * (L / .262) * (.93 if lady else 1); U = np.r_[np.linspace(0, .10, 5), np.linspace(.14, .86, 19), np.linspace(.89, 1, 8)]; xs = [0, .03, .08, .18, .32, .50, .68, .82, .92, .975, 1.]
        out = PC(xs, A(.02, .16, .25, .31, .315, .38, .47, .45, .345, .20, .02) * W)(U); inn = PC(xs, A(.02, .16, .25, .30, .285, .33, .46, .40, .27, .15, .02) * W)(U); zb = PC([0, .26, .42, .62, .80, 1.], [heel + sole, heel + sole, heel * .62 + sole, sole, sole, sole + .010])(U)
        top_ = PC([0, .05, .15, .32, .46, .60, .72, .86, .95, 1.], A(.052, .058, .055, .050, .072, .058, .046, .041, .030, .012))(U) * (L / .262) if not lady else PC([0, .05, .2, .40, .58, .72, .86, .95, 1.], A(.050, .052, .034, .024, .036, .038, .034, .026, .010))(U)
        open_ = ss(.62, .56, U) if lady else ss(.45, .40, U); at = lambda u, x, z: H + d * (np.reshape(u, (-1, 1)) * L0) + sd * np.reshape(x, (-1, 1)) + Z * np.reshape(z, (-1, 1)); nv = 21; th = np.linspace(0, np.pi, nv); R = []
        for t in th: c, si = np.cos(t), np.sin(t); w = np.where(c > 0, out, inn); hole = open_ * ss(.80, .93, si); R.append(at(U, w * np.sign(c) * abs(c) ** .52 * (1 - .25 * hole), zb + top_ * si ** .62 - hole * (.030 + .02 * si)))
        P = np.stack(R, 1); G = grid(P, nv, len(U), 0, thick=0, name='main', flip=not fl); ps.append(G); up = Bag(P=P.reshape(-1, 3), F=G.F)
        ring = np.r_[np.arange(len(U)), np.arange(len(U) - 2, 0, -1)]; sg = np.r_[np.ones(len(U)), -np.ones(len(U) - 2)]; cx = (np.where(sg > 0, out[ring], inn[ring]) + .0045) * sg; cu = U[ring] - .016 * (ring == 0) + .016 * (ring == len(U) - 1); z0 = zb[ring]
        rows = [at(cu, cx - .008 * sg, z0 + .003), at(cu, cx, z0 + .002), at(cu, cx, z0 - sole * .5), at(cu, cx - .001 * sg, z0 - sole), at(cu, 0 * cx, z0 - sole)]; ps.append(grid(np.stack([np.concatenate([r, r[:1]]) for r in rows]), len(ring) + 1, 5, 1, thick=0, name='sole', flip=fl))
        i = np.where(U <= .275)[0]; uh = np.r_[U[i], .285, .285, U[i][::-1]]; oh = np.r_[out[i], out[i[-1]] * .98, -inn[i[-1]] * .98, -inn[i][::-1]]; rows = [at(uh, oh * 1.02, 0 * uh + heel + .001), at(uh + (.012 if lady else 0), oh * (.72 if lady else 1.01), 0 * uh + heel * .5), at(uh * (.8 if lady else 1) + (.022 if lady else 0), oh * (.60 if lady else 1), 0 * uh), at(0 * uh + .12, 0 * oh, 0 * uh)]; ps.append(grid(np.stack([np.concatenate([r, r[:1]]) for r in rows]), len(uh) + 1, 4, 1, thick=0, name='heel', flip=fl)); surf(up)
        if kind in ('oxford', 'boot'):
            for u in np.linspace(.47, .60, 5): x = np.linspace(-.017, .017, 7); q = at(0 * x + u, x, 0 * x + .16); t, f, _ = up.tree.ray(q, -Z, .16); c = q - Z * np.where(f < 0, .09, t)[:, None]; ps.append(ribbon(c + Z * .0015, np.tile(Z + d * .3, (7, 1)), .0045, 3, 2, .0015, bulge=.0012, name='lace'))
        if kind == 'oxford':
            q0 = at([.46], [0], [.2]); t = up.tree.ray(q0, -Z, .2)[0][0]; q0 = q0[0] - Z * (t - .003)
            for a in (1, -1): u = np.linspace(0, 2 * np.pi, 15); cc = q0 + ((1 - np.cos(u)) * .011 * a)[:, None] * sd + (np.sin(u) * .007)[:, None] * d - Z * ((1 - np.cos(u)) * .0035)[:, None]; ps.append(ribbon(cc, np.tile(Z, (15, 1)), .003, 3, 2, .0012, name='lace'))
        if strap: a = np.linspace(-1, 1, 13); q = at(0 * a + .42, a * W * .36, .036 + .034 * np.cos(a * 1.45)); n = nrm(q - at([.42], [0], [.02])); ps.append(ribbon(q, n, .012, 3, 0, .002, name='strap', flip=False)); ps.append(button(q[10], n[10], .005, 3))
        if kind == 'boot' or tall:
            hh = shaft or .15; q = B.p.co[B.p.bodyv]; q = q[(q[:, 0] * s > .02) & (q[:, 2] < .6 * k)]; zz = np.linspace(hh, .055, 16 if tall else 9); Rr = []; a = np.linspace(0, 2 * np.pi, 27); ra = np.cos(a)[:, None] * d + np.sin(a)[:, None] * sd
            for z in zz: dz = np.abs(q[:, 2] - z); g = q[dz < max(.012 * k, np.sort(dz)[11])]; c = (g.min(0) + g.max(0)) / 2 * A(1, 1, 0); e = .011 + .010 * ss(.12, hh, z) * tall; lo = ss(.13, .06, z); c = mix(c, H + d * (.215 * L0), lo); rl = mix(np.ptp(g[:, 1]) / 2 + e, .235 * L0, lo); rw = mix(np.ptp(g[:, 0]) / 2 + e, W * .33, lo); dip = .022 * np.cos(2 * a) * ss(hh - .06, hh, z) * (kind == 'western'); w = .0022 * np.sin(z * 260 + a * 2) * ss(.17, .08, z); Rr.append(c + (np.cos(a) * rl + w)[:, None] * d + (np.sin(a) * (rw + w))[:, None] * sd + Z * (z + dip)[:, None])
            S = grid(np.stack(Rr), 27, len(zz), 0, thick=.004, name='shaft', flip=not fl); ps.append(S)
            if kind == 'boot':
                sf = Bag(P=S.P, F=S.F)
                for z in np.linspace(.085, hh - .012, 6): x = np.linspace(-.018, .018, 7); c, n = on(sf, H + d * (L0 * .55) + sd * x[:, None] + Z * z, .0015); ps.append(ribbon(c, n, .0045, 3, 2, .0015, bulge=.001, name='lace'))
    J = join(ps); J.sex = sex; J.top = shaft or .06; return fasten(B, J)
