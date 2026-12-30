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
L0 = dict(tone='light', hem=1., beard=.6, age=.3, freckle=0., sun=.3, hair=(.06, .035, .02), seed=1, lipstick=0., lipcol=(.35, .03, .035), powder=0., dirt=0., brow=1., bags=.3, moles=.5, grey=0., stubble=.5, scar=0, scalp=1., bald=0.)
BROWX = [.75, 1.3, 2.0, 3.0, 4.0, 4.7, 5.2]; BROWZ = [1.50, 1.62, 1.78, 1.98, 2.02, 1.78, 1.45]; BROWH = [.16, .36, .42, .38, .30, .20, .05]
def brow_line(x, H): return np.interp(x, BROWX, BROWZ) + H['brow_z'] + .16 * H['fem'] + .20 * H['fem'] * ga(x - 3.9, .9), np.interp(x, BROWX, BROWH) * (1 - .42 * H['fem'])
def hairline(th):
    """height of the edge of the hair at an angle round the head (0 front)"""
    return np.interp(np.abs(th), np.radians([0, 18, 30, 40, 47, 52, 58, 66, 78, 84, 100, 112, 125, 150, 180]), [6.5, 6.75, 6.5, 5.3, 3.9, 2.6, 1.6, 1.0, -.6, -1.0, 2.2, 1.0, -3.6, -6.4, -7.2])
def paint(H, look, size=2048):
    """the whole head, painted in bands so that a big picture does not need much memory"""
    G = ground(size); n = max(1, size // 512); e = 10; o = {}
    for b in range(n):
        a0, a1 = b * size // n, (b + 1) * size // n; lo, hi = max(0, a0 - e), min(size, a1 + e); t = _paint(H, look, {k: v[lo:hi] for k, v in G.items()}, size)
        for k, v in t.items(): o.setdefault(k, []).append(v[a0 - lo:a1 - lo].astype('f4'))
    cov = G['cov']; return {k: spread(np.concatenate(v), cov) for k, v in o.items()}
def _paint(H, look, G, size):
    L = dict(L0); L.update(look); r3_ = lambda a, b, c: np.sqrt(((x - a[0]) / b) ** 2 + ((z - a[2]) / c) ** 2 + ((y - a[1]) / (2 * b)) ** 2); P, N = G['P'].astype('f4'), G['N']; cov = G['cov']; x = np.abs(P[..., 0]); X = P[..., 0]; y = P[..., 1] - 6.2; z = P[..., 2]; s = int(L['seed']); fe = H['fem']; ag = L['age']; Q = P + s * 17.3; fr = ss(3, 6, y); ear = ss(7.4, 7.9, x + .06 * np.abs(z)) * ss(-4.5, -3.5, z) * ss(4.5, 3.5, z) * ss(-.5, -1.2, y - 0 * x) ; shut = ss(.55, .12, G['open']); nos = shut * ga(r3_((.95, 9.2, -4.9), 1.0, .9), 1) * 2.2; nos = np.clip(nos, 0, 1)
    n1 = fbm(Q * .55, 4, s); n2 = fbm(Q * 2.2, 3, s + 9); n3 = noise3(Q * 9, s + 3); fine = noise3(Q * 26, s + 4)
    d1, d2, _ = worley(Q * 11., s) # pores, about a millimetre apart
    e1, e2, _ = worley(Q * 22. * A(1, 1, 1), s + 5)
    r3 = lambda a, b, c: np.sqrt(((x - a[0]) / b) ** 2 + ((z - a[2]) / c) ** 2 + ((y - a[1]) / (2 * b)) ** 2)
    cheek = ga(r3((4.0, 7.6, -3.2), 1.9, 1.7), 1); nose = ga(r3((0, 11.6, -3.9), 1.5, 1.5), 1) * ss(8.5, 10, y); nw = ga(r3((1.4, 10, -4.4), .7, .8), 1); chin = ga(r3((0, 9.7, -10.4), 1.8, 1.1), 1); lid = ga((G['eye'] - 5.5) / 2.6, 1) * (G['eye'] > .3); eyea = ga(r3((3.1, 8, -.1), 2.0, 1.0), 1); under = ga(r3((2.7, 8, -1.05), 1.35, .42), 1); fore = ss(2.2, 4, z) * fr
    lp = G['lip']; lips = ss(1.35, 2.0, lp + .22 * noise3(Q * 7, 5)) * (lp >= 0); wet = ss(4.8, 5.6, lp); inner = G['mth'] > .5
    # ---- pigments
    mel = TONE[L['tone']] if isinstance(L['tone'], str) else L['tone']; dk = min(1, mel / 2.2)
    m = mel * (1 + .07 * n1 + .05 * n2 + .03 * n3) + L['sun'] * .30 * (fore * .6 + nose * .7 + cheek * .5 + .35 * ss(-12, -15, z)) + dk * .28 * (eyea * .8 + .35 * ss(-6, -9, z) * fr + .3 * fore) + .06 * under * (1 + 2 * L['bags'])
    h = L['hem'] * (.42 + .07 * n1 + .10 * n2 + .05 * n3 + .30 * cheek * np.clip(.7 + .9 * n2 + .6 * n1, 0, 2) + .36 * nose + .42 * nw + .22 * chin + .65 * ear * .7 + .42 * lid + .16 * eyea + .20 * L['sun'] * ss(-11.5, -14, z) * (y > 0) - .10 * fore) * (1 - .45 * dk)
    h += (.36 + .22 * fe + .15 * n2) * lips * (1 - .35 * dk) + .5 * dk * 0; m += lips * (.10 + dk * .10)
    # broken veins on weathered cheeks and noses
    if ag > .35: v1, v2, _ = worley(Q * 3.1 + .5 * fbm(Q * 3, 2, s + 31)[..., None], s + 30); h += (ag - .3) * .9 * ss(.05, .0, v2 - v1) * np.maximum(cheek, nose) * (1 - dk)
    fk1, fk2, fid = worley(Q * 2.7 + .25 * n2[..., None], s + 11); f = L['freckle']; m += f * 1.1 * ss(.30, .12, fk1 / (.35 + .8 * fid)) * (fid > .35) * np.clip(cheek * 1.1 + nose + .5 * fore + .25, 0, 1)
    if ag > .5: g1, g2, gid = worley(Q * .9 + .4 * n2[..., None], s + 12); m += (ag - .5) * .9 * ss(.36, .2, g1 / (.4 + gid)) * (gid > .66) * ss(-9, 0, z)
    mo1, _, mid = worley(Q * .42, s + 13); mole = ss(.065, .045, mo1) * (mid > 1 - .32 * L['moles']) * fr; m += mole * 1.6
    # base = scattering white with a little yellow, then absorption
    C = A(.74, .60, .49) * np.exp(-m[..., None] * mix(A(.51, .80, 1.07), A(.60, .79, .93), dk) - h[..., None] * A(.10, .70, .56) * .92)
    C *= (1 - .10 * under * (1 + L['bags']))[..., None] * mix(np.ones(3), A(.95, .97, 1.03), (.5 * under * (1 - dk))[..., None])
    # ---- hair in the skin
    hc = A(L['hair']); th = np.arctan2(x, y); by, bh = brow_line(x, H); rc = H.get('recede', 0); hz = hairline(th) + .12 * n2 + rc * (2.6 * ga(np.abs(th) - .55, .33) + 1.2 * ga(th, .5)); hz = np.where((z > 4.6 - 1.7 * ss(-1, 8, y + 6.2)) & (L['bald'] > .5), 99, hz); scalp = ss(-.25, 1.1, z - hz + .35 * noise3(np.stack([X * 7, y * 3, z * 2], -1), 44)) * (1 - ear) * (1 - ss(.9, 1.0, 0 * x))
    st = noise3(np.stack([X * 9 - z * 5, z * 3 + x * 2, y * 3], -1), 41) * .5 + noise3(np.stack([X * 22, z * 6 + x * 5, y * 4], -1), 42) * .5; brow = ss(1.25, .3, np.abs(z - by) / np.maximum(bh, .03) + .35 * st) * (x > .7) * (x < 5.2) * fr * L['brow']
    bl_ = np.interp(x, [0, .9, 1.6, 2.9, 3.5, 4.4, 5.4, 6.2, 6.7], [-5.45, -5.5, -5.75, -6.7, -6.6, -5.4, -4.0, -2.4, -1.5]); beard = ss(.9, -1.3, z - bl_ + .8 * n2 + .5 * n1) * ss(-14.6, -12.8, z) * ss(-.2, .9, y) * (1 - lips) * (1 - .6 * ga(np.hypot(x - 1.5, z + 8.6), .55)) * L['beard'] * (1 - ear); beard *= (lp < 3)
    dots = ss(.33, .14, d1 / (1 + .3 * fine)); d3, _, _ = worley(Q * 15., s + 21); dots2 = ss(.34, .16, d3)
    C = C * (1 - (beard * (.22 + .34 * L['stubble']))[..., None] * (1 - A(.66, .76, .86) * .62 * (1 - .5 * dk))) ; sd = (beard * L['stubble'] * np.maximum(dots, dots2))[..., None] * .75 * (1 - .55 * dk * L['grey']); hcg = mix(hc, A(.45, .44, .42), L['grey']); C = mix(C, hcg * 1.2, sd)
    C = mix(C, hcg * 1.1, (brow * .42)[..., None]); C = mix(C, hcg * (.8 + .5 * st[..., None]), (scalp * (.55 + .40 * ss(.2, 1., scalp)) * L['scalp'])[..., None])
    lash = ga((G['eye'] - 7.0) / .5, 1) * (G['eye'] > 0); C = mix(C, hc * .5 + .01, (lash * (.45 + .25 * fe))[..., None])
    C = mix(C, A(.42, .13, .11) * (1 - .35 * dk), (ss(7.4, 8.2, G['eye']))[..., None]) # inside of the lids
    if L['lipstick']: C = mix(C, A(L['lipcol']) * (1 + .15 * n2[..., None]), (lips * (1 - wet * .6) * L['lipstick'])[..., None])
    if L['powder']: C = mix(C, C.mean((0, 1)) * 0 + C * .9 + A(.06, .045, .04), (L['powder'] * (1 - lips) * .6)[..., None]); C = mix(C, C * A(1.03, .80, .80), (L['powder'] * ga(r3((4.4, 7.2, -2.6), 1.6, 1.0), 1) * .7)[..., None])
    C = mix(C, A(.20, .045, .04), (inner * 1.)[..., None]); C *= 1 - .92 * ss(.25, .75, nos)[..., None]; C *= mix(1, A(.52, .36, .33), (shut * .75)[..., None])
    if L['dirt']: dm = np.clip(.75 * ss(-.15, .6, fbm(Q * .33, 4, s + 51)) + .35 * ss(.0, .5, n2) * ss(.2, -.6, G['open'] - .5) + .30 * np.clip(-n1, 0, 1), 0, 1) * L['dirt'] * (1 - .6 * lid) * (1 - .5 * lips); C = mix(C, A(.085, .068, .052), (dm * .50)[..., None])
    # ---- relief in cm
    por = np.clip(.35 + 1.0 * nose + .8 * nw + .55 * cheek + .25 * chin + .15 * fore, 0, 1.6) * (1 - lips) * (1 - .7 * lid); hgt = -.0085 * por * ss(.36, .05, d1) - .0018 * ss(.10, .0, e2 - e1) * (1 - lips) + .0018 * n3 * (.5 + por) + .0012 * fine + .004 * n2 * ag
    hgt += lips * (1 - wet) * (-.0085 * np.abs(noise3(np.stack([X * 9 + .5 * noise3(Q * 3, 7), z * .9, y * .6], -1), 61)) ** .6 + .002 * n3)
    def crease(d, w, dep): return -dep * ga(d, w) + dep * .45 * ga(np.abs(d) - w * 2.1, w * 1.2)
    wob = .16 * noise3(np.stack([X * .55, z * .3, 0 * X], -1) + s, 71) + .05 * noise3(Q * 2, 72); a1 = ss(.12, .9, ag)
    for i, zz in enumerate((2.95, 3.55, 4.2, 4.9, 5.6)): hgt += crease(z - zz - wob * 1.3 - .10 * np.cos(X * .8 + i) , .035 + .02 * a1, .055 * a1 * (.6 + .5 * noise3(np.stack([X * .5, 0 * X + i * 3.1 + s, 0 * X], -1), 73))) * ss(5.0, 3.4, x) * fr
    for i, a0 in enumerate((-.75, -.4, -.05, .3, .62)): rx = x - 4.55; rz = z + .05; an = np.arctan2(rz, rx); rr = np.hypot(rx, rz); hgt += crease((an - a0 - .12 * np.sin(rr * 2.2 + i)) * rr, .030, .050 * a1) * ss(.12, .5, rr) * ss(1.9, 1.0, rr) * (rx > 0)
    for k, (zz, sl) in enumerate(((-.95, .10), (-1.25, .16), (-1.6, .22))): hgt += crease(z - zz - sl * (x - 3.0) - .06 * (x - 3) ** 2 + .3 * wob, .030, (.032 + .018 * L['bags']) * a1) * ss(1.5, 2.1, x) * ss(4.7, 3.8, x) * fr
    hgt += crease(x - .55 - .06 * (z - 1.9) - .9 * wob - .10 * n2, .055, .060 * a1) * ss(1.1, 1.5, z) * ss(2.9, 2.3, z) * fr
    for zz in (-14.2, -16.1, -17.6): hgt += crease(z - zz - .35 * np.cos(x * .5) - wob, .06, .035 * (.25 + a1)) * ss(-1, 1.5, y)
    nl = np.interp(z, [-9.5, -8., -6.9, -5.6, -4.6], [4.0, 3.75, 3.35, 2.55, 1.9]); hgt += crease(x - nl + .15 * n2, .16, .085 * ss(.2, .9, ag)) * ss(-9.3, -7.6, z) * ss(-4.4, -5.0, z) * fr # from the nose to the corners of the mouth
    if ag > .4: c1, c2, _ = worley(Q * A(2.2, 2.2, 3.4) + .5 * n2[..., None], s + 81); hgt -= (ag - .4) * .018 * ss(.10, .0, c2 - c1) * (1 - lips) * (1 - .6 * nose)
    hgt += .012 * mole + .006 * beard * L['stubble'] * dots; hgt += brow * .004 * st
    hgt = np.where(inner, 0, hgt); nr = relief(P, N, hgt.astype('f4'), cov)
    C *= (1 - .10 * por * ss(.30, .08, d1) + .05 * n3 + .04 * fine)[..., None]
    # hollows of creases are redder and darker
    cr = np.clip(-hgt / .07, 0, 1); C = C * (1 - cr[..., None] * A(.16, .30, .30) * (1 - .6 * dk))
    ro = .50 - .10 * nose - .06 * fore - .04 * chin + .05 * cheek + .06 * n2 * .6 + .05 * n3 * .5 + .05 * ss(.3, .1, d1) - (.06 + .08 * fe) * lips * (1 + L['lipstick'] * .3) - .12 * wet + .10 * scalp * .5 + .10 * L['powder'] * (1 - lips) + .03 * ag + .10 * L['dirt'] * .5; ro = np.where(inner, .25, ro); ro = mix(ro, .22, ss(7.4, 8.0, G['eye']))
    return dict(rgb=np.clip(C, .002, .95), nrm=nr, rough=np.clip(ro, .15, .9))
