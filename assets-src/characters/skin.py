"""Skin painted in the shared head layout: melanin and blood as absorbing layers, pores, creases, stubble, brows, lips. Colours are linear."""
from anat import *
from scipy.ndimage import distance_transform_edt
@once
def occlusion(n=40):
    """how open each vertex of the neutral refined head is (ears, nostrils, lids), 0..1"""
    f = os.path.join(TMP, 'head_open.npy')
    if os.path.exists(f): return np.load(f)
    from geom import Tree
    M = head(); P = M.S @ M.P0; o = Tree(P, M.F2[M.part2 == 0]).openness(P, vnormals(P, M.F2), n)
    np.save(f, o); return o
_G = {}
def spread(img, cov):
    i = distance_transform_edt(~cov, return_distances=False, return_indices=True); return img[i[0], i[1]]
def ground(size):
    """what every texel of the neutral head lies on"""
    if size in _G: return _G[size]
    f = os.path.join(TMP, f'head_ground_{size}.npz')
    if not os.path.exists(f):
        M = head(); n = M.n; lip = np.full(n, -1.); eye = np.full(n, -1.); ins = np.zeros(n)
        for v, k in M.mouth.items(): lip[v] = max(8.6 - k, -1)
        lip[M.inmouth] = 8.6
        for e in (1, -1):
            for v, k in M.eye[e].items(): eye[v] = max(11 - k, -1)
        eye[M.insock] = 11; ins[M.inmouth] = 1; ins[[v for v, k in M.mouth.items() if k == 0]] = 0; P = M.S @ M.P0; X = np.stack([M.S @ lip, M.S @ eye, M.S @ ins, occlusion()], 1); o, c = texels(M.F2, layout(), np.concatenate([to_cm(P), vnormals(P, M.F2) * A(1, -1, 1), X], 1), size)
        i = distance_transform_edt(~c, return_distances=False, return_indices=True); o = o[i[0], i[1]]; np.savez(f, P=o[..., :3], N=nrm(o[..., 3:6]), lip=o[..., 6], eye=o[..., 7], mth=o[..., 8], open=o[..., 9], cov=c)
    _G[size] = dict(np.load(f)); return _G[size]
def relief(P, N, h, cov, most=1.6):
    """height h (cm) on the surface P (cm, y forward) -> tangent space normal, green up. Right on stretched layouts too"""
    c = cov[..., None]; Pu = np.gradient(P, axis=1).astype('f4'); Pv = np.gradient(P, axis=0).astype('f4'); hu = np.gradient(h, axis=1); hv = np.gradient(h, axis=0); E = (Pu * Pu).sum(-1); F = (Pu * Pv).sum(-1); G = (Pv * Pv).sum(-1); D = np.maximum(E * G - F * F, 1e-12); a = (hu * G - hv * F) / D; b = (hv * E - hu * F) / D
    g = Pu * a[..., None] + Pv * b[..., None]; T = nrm(Pu - N * (Pu * N).sum(-1, keepdims=True)); B = nrm(-Pv + N * (Pv * N).sum(-1, keepdims=True) + T * (Pv * T).sum(-1, keepdims=True)); x = -(g * T).sum(-1); y = -(g * B).sum(-1); m = np.maximum(np.hypot(x, y) / most, 1); x, y = x / m, y / m; z = np.ones_like(x); n = np.stack([x, y, z], -1); return np.where(c, n / np.sqrt((n * n).sum(-1, keepdims=True)), A(0, 0, 1)).astype('f4')
TONE = dict(fair=.18, light=.32, medium=.62, olive=.85, tan=1.15, brown=1.75, dark=2.6, deep=3.5)
L0 = dict(tone='light', hem=1., beard=.6, age=.3, freckle=0., sun=.3, hair=(.06, .035, .02), seed=1, lipstick=0., lipcol=(.35, .03, .035), powder=0., dirt=0., brow=1., bags=.3, moles=.5, grey=0., stubble=.5, scar=0, scalp=1., bald=0., hatline=0., gaunt=1., forms=1., blotch=.5, patch=1., grain=1., raw=0., spots=.3, oil=1.)
BROWX = [.75, 1.3, 2.0, 3.0, 4.0, 4.7, 5.2]; BROWZ = [1.50, 1.62, 1.78, 1.98, 2.02, 1.78, 1.45]; BROWH = [.16, .36, .42, .38, .30, .20, .05]
def brow_line(x, H): return np.interp(x, BROWX, BROWZ) + H['brow_z'] + .02 * H['fem'] + (.02 + H.get('arch', .5) * .20) * ga(x - 3.6, 1.1) * (.4 + .6 * H['fem']) - (1 - H.get('arch', .5)) * .10 * ss(3.2, 5., x) * H['fem'], np.interp(x, BROWX, BROWH) * (1 - .36 * H['fem']) * H.get('thick', 1.)
def hairline(th, fem=0.):
    """height of the edge of the hair at an angle round the head (0 front). A woman's is lower and round, without bays at the temples"""
    d = np.radians([0, 18, 30, 40, 47, 52, 58, 66, 78, 84, 100, 112, 125, 150, 180]); t = np.abs(th); m = np.interp(t, d, [6.5, 6.75, 6.5, 5.3, 3.9, 2.6, 1.6, 1.0, -.6, -1.0, 2.2, 1.0, -3.6, -6.4, -7.2]); return m if not fem else mix(m, np.interp(t, d, [5.75, 5.75, 5.55, 5.0, 4.3, 3.5, 2.4, 1.2, -.7, -1.5, 1.9, .7, -3.8, -6.6, -7.4]), fem)
def edge(P, recede=0., fem=0.):
    """the edge of the hair at places P (cm), the same for the painted scalp and for the roots: bays first, then the whole front goes back; never a ruled line"""
    th = np.arctan2(np.abs(P[..., 0]), P[..., 1] - 6.2); r = min(max(recede, 0), 1.3); Q = np.asarray(P, 'f8'); wob = .55 * noise3(Q * .75, 77) + .28 * noise3(Q * 2.1, 78); return hairline(th, fem) + r * (2.2 * ga(th - .60, .33) + 1.3 * ga(th, .5)) + 3.6 * max(r - .35, 0) * ga(th, .55) + wob * (.75 - .25 * fem + .7 * r) + r * (.95 * noise3(Q * .38 + 3, 79) - 1.5 * ga(th - .93, .13) + 1.1 * ga(th - 1.18, .10))
def paint(H, look, size=2048, F=None, hv=None):
    """the whole head, painted in bands so that a big picture does not need much memory. F, hv: numbers of forms.py and the heights the mesh already has"""
    G = dict(ground(size)); n = max(1, size // 512); e = 10; o = {}
    if hv is not None: G['hv'] = texels(head().F2, layout(), hv[:, None], size)[0][..., 0]
    for b in range(n):
        a0, a1 = b * size // n, (b + 1) * size // n; lo, hi = max(0, a0 - e), min(size, a1 + e); t = _paint(H, look, {k: v[lo:hi] for k, v in G.items()}, size, F)
        for k, v in t.items(): o.setdefault(k, []).append(v[a0 - lo:a1 - lo].astype('f4'))
    cov = G['cov']; return {k: spread(np.concatenate(v), cov) for k, v in o.items()}
def _combed(P, scalp, L):
    """fine streaks along the way the hair is combed: noise smeared along the flow"""
    m = scalp > .01; Q = P[m].astype('f8'); f = L.get('_comb'); v = np.zeros(len(Q)); g = np.zeros(len(Q)); s = int(L['seed'])
    if f is None: a = noise3(Q * 6, s + 90); b, _, _ = worley(Q * 7., s + 91); v = .5 + .5 * a - .5 * ss(.5, .1, b); g = noise3(Q * 9, s + 93)
    else:
        for sg in (1, -1):
            R = Q.copy()
            for k in range(7): v += noise3(R * 13, s + 90) + .6 * noise3(R * 6, s + 91); g += noise3(R * 15, s + 93); R = R + sg * nrm(f(R, np.zeros(len(R)), None)) * .11
        v = .5 + v / 14 * 1.5; g = g / 14 * 2.2
    o = np.zeros(scalp.shape); o[m] = np.clip(v, 0, 1.3); q = np.zeros(scalp.shape); q[m] = g; return o, q
def _paint(H, look, G, size, F):
    import forms
    L = dict(L0); L.update(look); P, N, cov = G['P'].astype('f4'), G['N'], G['cov']; X, y, z = P[..., 0], P[..., 1] - 6.2, P[..., 2]; x = np.abs(X); s = int(L['seed']); fe = H['fem']; ag = L['age']; sun = L['sun']; Q = P + s * 17.3; fr = ss(3, 6, y); bt = (.30 + .60 * L['blotch']) * (.80 + .40 * ag); sz = L['patch']; r3 = lambda a, b, c: np.exp(-(((x - a[0]) / b) ** 2 + ((z - a[2]) / c) ** 2 + ((y - a[1]) / (2 * b)) ** 2)); px = 34. / size
    ear = ss(7.4, 7.9, x + .06 * np.abs(z)) * ss(-4.5, -3.5, z) * ss(4.5, 3.5, z) * ss(-.5, -1.2, y); shut = ss(.55, .12, G['open']); nos = np.clip(shut * r3((.95, 9.2, -4.9), 1.0, .9) * 2.2, 0, 1); ey = G['eye']; lp = G['lip']; inner = G['mth'] > .5
    n0 = fbm(Q * .20 * sz, 3, s + 1); n1 = fbm(Q * .55 * sz, 4, s); n2 = fbm(Q * 2.2 * sz, 3, s + 9); n3 = noise3(Q * 6, s + 3); n4 = noise3(Q * 14, s + 6); fine = noise3(Q * 26, s + 4)
    wq = 1 + .42 * n1 + .22 * n2; cheek = .85 * np.clip(.62 * r3((4.1, 7.4, -3.3), 1.9, 1.7) + .55 * r3((3.7, 7.8, -3.6), 2.9, 2.5), 0, 1) * np.clip(wq, .35, 1.5); nose = np.clip(r3((0, 11.6, -3.7), 1.35, 1.5) + .7 * r3((0, 10.5, -1.6), .8, 1.6), 0, 1) * ss(8, 9.5, y); tip = r3((0, 11.8, -4.0), 1.0, .85); wing = r3((1.45, 10, -4.4), .65, .75); chin = r3((0, 9.7, -10.2), 1.6, 1.0); lid = ga((ey - 5.2) / 2.8, 1) * (ey > .3); orbit = r3((3.1, 8, .1), 1.9, 1.05); under = r3((2.7, 8, -1.05), 1.3, .45); fore = ss(2.4, 4, z) * fr; mouthy = r3((0, 9.5, -7), 2.9, 1.9); neck = ss(-11.2, -13.5, z)
    lips = ss(1.0, 2.35, lp + .34 * noise3(Q * 3.4, 5) + .22 * noise3(Q * 9, 15)) * (lp >= 0); wet = ss(4.6, 5.6, lp)
    # ---- shape: folds finer than the mesh, pores that differ from place to place, the grain of skin
    fold = (forms.large(P, F) + forms.folds(P, F)) * F['amount'] if F else 0 * x; fold = fold * forms.fade(np.where(ey > -1, 11 - ey, 13), np.where(lp > -1, 8.6 - lp, 13)); rest = np.clip(fold - G.get('hv', 0 * x), -.08, .05) * (1 - .6 * np.clip(1.3 * forms.ell(x, z, 1.75, -4.55, .55, .75), 0, 1)); deep = np.clip(-(fold - (forms.large(P, F) * F['amount'] if F else 0)) / .07, 0, 1)
    wob = Q + .05 * np.stack([n3, n4, n3], -1); a1, a2, ai = worley(wob * A(9.0, 9.0, 8.0), s); b1, b2, bi = worley(wob * A(13.5, 13.5, 12.), s + 5); c1, c2, _ = worley(wob * A(21, 21, 17), s + 8)
    big = np.clip(1.15 * tip + .9 * wing + .75 * nose + .62 * r3((2.7, 9, -3.2), 1.2, 1.5) + .22 * chin + .15 * mouthy, 0, 1.3) * (1 - lips); small = np.clip(.75 * fore + .60 * cheek + .60 * chin + .45, 0, 1.1) * (1 - lips) * (1 - .8 * lid) * (1 - .6 * big); pa = ss(.40, .06, a1 / (.55 + .75 * ai)) * (ai > .22); pb = ss(.40, .08, b1 / (.55 + .7 * bi)) * (bi > .35); plate = ss(.16, .0, c2 - c1)
    hgt = (-.0175 * (1 + .35 * ag) * big * pa - .0140 * small * pb - .0060 * plate * (1 - lips) * (1 + ag) + (.0080 * n3 * (.45 + .55 * cheek + .5 * chin + .4 * nose) + .0075 * n4) * (1 - lips) * (1 - .6 * lid) + .0022 * fine) * L['grain'] + .010 * n2 * (.25 + ag) * (1 - lips)
    g1, g2, _ = worley(Q * A(3.1, 3.1, 4.6) + .5 * n2[..., None], s + 81); hgt -= max(0, ag - .30) * (.5 + .8 * sun) * .017 * ss(.11, .0, g2 - g1) * (1 - lips) * (1 - .7 * nose) * (cheek + orbit + neck * 1.2 + .35)
    crack = np.abs(noise3(np.stack([X * 7 + .6 * noise3(Q * 2.4, 7), z * .8, y * .6], -1), 61)); hgt += lips * (1 - wet) * (-.014 * ss(.20, .0, crack) + .004 * n3 - .006 * n2); hgt = hgt + rest
    # ---- pigment (m) and blood (h) under the surface
    mel = TONE[L['tone']] if isinstance(L['tone'], str) else L['tone']; dk = min(1, mel / 2.2); hat = L.get('hatline', 0.) * ss(4.3, 4.9, z + .15 * n1) * fr; out = np.clip(.45 + .55 * fore + .65 * nose + .50 * cheek + .45 * chin + .55 * neck * (y > 0) + .5 * ear - .35 * lid - .25 * under - .9 * hat, 0, 1.6); squint = deep * r3((5.4, 6, 0), 1.6, 1.5)
    m = mel * (1 + bt * (.10 * n0 + .09 * n1 + .06 * n2 + .04 * n3)) + sun * out * (.34 + bt * (.13 * n1 + .10 * n2)) * (1 - .35 * dk) - .22 * sun * squint + dk * .28 * (orbit * .8 + .35 * mouthy + .3 * fore) + (.05 + .13 * L['bags']) * under + .06 * lid + .035 * mouthy
    h = L['hem'] * (.29 + bt * (.05 * n0 + .08 * n1 + .11 * n2 + .05 * n3) + (.15 + .12 * sun) * cheek * np.clip(.9 + bt * (.55 * n2 + .6 * n1), .2, 1.8) + (.18 + .17 * sun) * nose * (.8 + bt * .6 * n2) + .14 * tip + .28 * wing + .10 * chin + .50 * ear + .26 * lid + .14 * under + .10 * orbit - .06 * fore + .22 * sun * neck * (y > 0) * np.clip(.7 + bt * n2, 0, 2)) * (1 - .45 * dk) + .05 * deep
    if ag > .22: v1, v2, _ = worley(Q * 3.4 + .55 * fbm(Q * 3, 2, s + 31)[..., None], s + 30); u1, u2, _ = worley(Q * 6.5 + .4 * n3[..., None], s + 33); h += bt * (ag - .12) * (.6 + .8 * sun) * (.42 * ss(.045, .0, v2 - v1) * np.clip(.35 + n2, 0, 1) + .26 * ss(.05, .0, u2 - u1) * np.clip(.2 + n1, 0, 1)) * np.maximum(cheek, nose + wing) * (1 - dk)
    net = ss(.10, .0, np.abs(noise3(Q * 4.2 + .6 * n2[..., None], s + 71))) * np.clip(.4 + n1, 0, 1); h += (.055 * n3 + .035 * n4 + .10 * net * (.5 + cheek + nose + .5 * chin)) * (.55 + .45 * bt) * (1 - lips) * (1 - .4 * dk); m += (.045 * n3 + .03 * n4 + .07 * ss(.1, .6, n2) * out) * (.6 + .4 * bt) * (1 - lips) - .05 * ss(.15, .6, -n1) * (1 - lips) # nobody's skin is one tone: small vessels, small paler and darker places
    m += .05 * fore * (1 - dk) + .06 * dk * n1; h += -.05 * fore + .05 * (1 - fe) * nose + .05 * cheek * L['raw'] + .16 * L['raw'] * (nose + ear + .4 * chin)
    bump = worley(Q * .8 + .2 * n2[..., None], s + 14); sp_ = ss(.10, .03, bump[0]) * (bump[2] > 1 - .35 * L['spots']) * (1 - lips) * fr; h += .55 * sp_; hgt += .012 * ss(.09, .0, bump[0]) * (bump[2] > 1 - .35 * L['spots']) * (1 - lips) * fr # a spot here and there
    fk1, fk2, fid = worley(Q * 3.0 + .35 * n2[..., None], s + 11); fl = np.clip(L['freckle'] + .22 * sun * bt * (1 - dk), 0, 1.3); m += fl * .60 * ss(.34, .10, fk1 / (.30 + .8 * fid)) * (fid > .45) * np.clip(out + .5 * n1, 0, 1.3) * (1 - lips)
    if ag > .4: q1, q2, gid = worley(Q * 1.0 + .45 * n2[..., None], s + 12); m += (.4 + bt) * (ag - .35) * (.35 + .5 * sun) * ss(.40, .20, q1 / (.35 + gid)) * (gid > .62) * np.clip(out, 0, 1) * (1 - lips)
    mo1, _, mid = worley(Q * .42, s + 13); mole = ss(.060, .042, mo1) * (mid > 1 - .30 * L['moles']) * fr * (1 - lips); m += mole * 1.5
    lh = (.15 + .27 * fe + .10 * n2 + .08 * n3) * (1 - .35 * dk) * (1 - .30 * ag); h += lh * lips; m += lips * (.05 + .05 * (1 - fe) + dk * .12 + .05 * n1)
    C = A(.735, .595, .480) * np.exp(-m[..., None] * mix(A(.50, .82, 1.12), A(.60, .79, .93), dk) - h[..., None] * A(.10, .68, .56) * .95); C *= mix(np.ones(3), A(.90, .90, .97), (np.clip(under * (.35 + .8 * L['bags']) + .25 * orbit, 0, 1) * (1 - .6 * dk))[..., None])
    C = mix(C, C.mean(-1, keepdims=True) * A(1.10, 1.0, .88), (.12 * lips * (1 - wet) * ss(.25, .0, crack) * ss(.0, .5, n2))[..., None]) # dry flakes on lips
    # ---- hair in the skin
    hc = A(L['hair']); th = np.arctan2(x, y); by, bh = brow_line(x, H); rc = H.get('recede', 0); hz = edge(P, rc, fe); st0_ = noise3(np.stack([X * 6, y * 6, z * 4], -1), 46); bare = ss(-3.0, 1.4, z - 4.1 + 1.7 * ss(-1, 8, y + 6.2) + 1.1 * n1 + .7 * n2 + .6 * st0_) * (L['bald'] > .5); st0 = .6 * noise3(np.stack([X * 9, y * 9, z * 5], -1), 44) + .4 * noise3(np.stack([X * 19, y * 19, z * 11], -1), 45); scalp = ss(-1.0 - .5 * min(rc, 1.2), 1.9 + .9 * min(rc, 1.2), z - hz + .55 * st0) * (1 - ear) * (1 - bare)
    st = noise3(np.stack([X * 9 - z * 5, z * 3 + x * 2, y * 3], -1), 41) * .5 + noise3(np.stack([X * 22, z * 6 + x * 5, y * 4], -1), 42) * .5; brow = ss(1.45, .2, np.abs(z - by) / np.maximum(bh, .03) + .45 * st) * (x > .6) * (x < 5.2) * fr * L['brow']
    bl_ = np.interp(x, [0, .9, 1.6, 2.9, 3.5, 4.4, 5.4, 6.2, 6.7], [-5.45, -5.5, -5.75, -6.7, -6.6, -5.4, -4.0, -2.4, -1.5]); beard = ss(1.1, -1.5, z - bl_ + .8 * n2 + .6 * n1) * ss(-14.6, -12.6, z) * ss(-.4, 1.0, y) * (1 - lips) * (1 - .6 * ga(np.hypot(x - 1.5, z + 8.6), .55)) * L['beard'] * (1 - ear) * (lp < 2.4)
    t1, t2, tid = worley((Q + .035 * np.stack([n4, fine, n4], -1)) * A(10., 10., 7.), s + 21); t3, _, tie_ = worley(Q * A(15., 15., 10.), s + 22); w = max(.20, px * 13); dots = ss(w + .12, w * .55, t1) * (tid > .12); dots2 = ss(w + .14, w * .6, t3) * (tie_ > .35); hcg = mix(hc, A(.45, .44, .42), L['grey'])
    C = C * (1 - (beard * (.30 + .42 * L['stubble']))[..., None] * (1 - A(.70, .78, .86) * .72) * (1 - .4 * dk)); gs = np.where(tid[..., None] < L['grey'], A(.50, .49, .47), hc * .8 + .004); C = mix(C, gs, (beard * L['stubble'] * np.clip(dots + .8 * dots2, 0, 1))[..., None] * (.95 - .35 * dk * L['grey'])); hgt += .0075 * beard * L['stubble'] * np.clip(dots + dots2, 0, 1)
    if L['scar']: # an old cut through the outer half of the left brow
        ds = (X - 3.35 - .22 * (z - 1.9) - .05 * np.sin(z * 3)) ; cut_ = np.exp(-(ds / .115) ** 2) * ss(.55, .9, z) * ss(3.5, 2.9, z) * fr; brow = brow * (1 - ss(.15, .5, np.exp(-(ds / .23) ** 2)) * (X > 0)); C = mix(C, C * A(1.22, 1.02, 1.0) + A(.09, .055, .050), (cut_ * .95)[..., None]); hgt -= .024 * cut_ - .007 * np.exp(-((np.abs(ds) - .17) / .07) ** 2) * ss(.55, .9, z) * ss(3.5, 2.9, z) * fr
    C = mix(C, hcg * mix(.45, .75, L['grey']) + A(.010, .010, .009), (brow * (.44 - .10 * fe) * np.clip(.7 + 1.2 * st, 0, 1.4))[..., None]); 
    if (scalp > .01).any(): streak, gv = _combed(P, scalp, L); hs = mix(hc, A(.36, .35, .33), np.clip(L['grey'] * 1.2 - .1 + .5 * gv * min(L['grey'], 1 - L['grey']) * 4, 0, 1)[..., None]); C = mix(C, hs * (.42 + .50 * streak)[..., None], (np.clip(scalp * (.35 + .75 * ss(.15, .9, scalp)) * (.80 + .40 * streak), 0, 1) * L['scalp'])[..., None])
    lash = ga((ey - 7.0) / .5, 1) * (ey > 0); C = mix(C, hc * .5 + .01, (lash * (.46 + .22 * fe))[..., None]); C = mix(C, A(.30, .115, .092) * (1 - .35 * dk), (ss(6.9, 7.9, ey) * .9)[..., None])
    if L['lipstick']: C = mix(C, A(L['lipcol']) * (1 + .15 * n2[..., None]), (ss(1.2, 2.6, lp + .34 * n3) * (lp >= 0) * (1 - wet * .6) * L['lipstick'] * (.70 - .3 * ss(.15, 0, crack) + .12 * n2))[..., None])
    if L['powder']: C = mix(C, C * .9 + A(.06, .045, .04), (L['powder'] * (1 - lips) * .6)[..., None]); C = mix(C, C * A(1.03, .80, .80), (L['powder'] * r3((4.4, 7.2, -2.6), 1.6, 1.0) * .7)[..., None])
    C = mix(C, A(.20, .045, .04), (inner * 1.)[..., None]); C *= 1 - .92 * ss(.25, .75, nos)[..., None]; C *= mix(1, A(.52, .36, .33), (shut * .75)[..., None])
    por = np.clip(big * pa + .6 * small * pb, 0, 1.2); C = C * (1 - .34 * por[..., None] * A(.55, .9, 1.)) * (1 + .06 * n3 + .05 * fine)[..., None] * (1 - deep[..., None] * A(.10, .19, .20) * (1 - .5 * dk) * (1 - squint[..., None] * .8))
    if L['dirt']: gr = np.clip(.60 * ss(-.15, .6, fbm(Q * .33, 4, s + 51)) + .30 * ss(.0, .5, n2) + .55 * deep + .35 * por + .25 * plate * neck, 0, 1) * L['dirt'] * (1 - .6 * lid) * (1 - .5 * lips); C = mix(C, A(.085, .066, .048), (gr * .50)[..., None])
    oil = np.clip(.9 * nose + .65 * fore * (1 - hat) + .4 * chin + .3 * cheek, 0, 1); ro = .50 - .14 * oil * L['oil'] + .06 * n2 + .07 * n3 + .06 * n4 + .10 * por + .04 * fine - (.02 + .10 * fe * L['lipstick']) * lips - .20 * wet + .05 * scalp + .10 * L['powder'] * (1 - lips) + .05 * L['dirt'] + .04 * deep; ro = np.where(inner, .25, ro); ro = mix(ro, .34, ss(7.4, 8.0, ey))
    hgt = np.where(inner, 0, hgt + .012 * mole + brow * .004 * st); return dict(rgb=np.clip(C, .002, .95), nrm=relief(P, N, hgt.astype('f4'), cov), rough=np.clip(ro, .18, .9))
