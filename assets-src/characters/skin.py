"""Skin painted in the shared head layout: melanin and blood as absorbing layers, pores, creases, stubble, brows, lips."""
from headuv import *
_G = {}
def ground(size):
    """per texel facts about the neutral head: position, normal, distance fields for lips and lids"""
    f = os.path.join(os.path.dirname(CACHE), f'head_ground_{size}.npz')
    if size in _G: return _G[size]
    if os.path.exists(f) and os.path.getmtime(f) > os.path.getmtime(CACHE): _G[size] = dict(np.load(f)); return _G[size]
    U = layout(); M = nostrils(build(dict(P0))); T = M['T']; n0 = T.n; S = M['S']; lipr = np.full(n0, -1.); er = np.full(n0, -1.); ear = np.zeros(n0); mth = np.zeros(n0)
    for k, r in enumerate(T.ring['mouth']): lipr[r] = k
    for e in ('eye_l', 'eye_r'):
        for k, r in enumerate(T.ring[e]): er[r] = k
    for e, c in (('ear_l', 0), ('ear_r', 1)): ear[T.ring[e][1:]] = 1; ear[T.earcap[c]] = 1
    mth[T.ring['mouth'][7:]] = 1; X = np.stack([S @ lipr, S @ er, S @ ear, S @ mth, M['nostril']], 1); at = np.concatenate([M['P'], normals(M['P'], M['F']), X], 1); o, c = bake(M['F'], U['uv'], at, size); pt, _ = bake(M['F'], U['uv'], np.repeat(U['part'].astype('f8')[:, None], 4, 1)[..., None], size)
    r = dict(P=o[..., :3], N=o[..., 3:6], lip=o[..., 6], eye=o[..., 7], ear=o[..., 8], mth=o[..., 9], nos=o[..., 10], cov=c, part=pt[..., 0], cm=U['cm']); np.savez(f, **r); _G[size] = r; return r
TONE = dict(fair=.18, light=.32, medium=.62, olive=.85, tan=1.15, brown=1.75, dark=2.6, deep=3.5)
L0 = dict(tone='light', hem=1., beard=.6, age=.3, freckle=0., sun=.3, hair=(.06, .035, .02), seed=1, lipstick=0., lipcol=(.35, .03, .035), powder=0., dirt=0., brow=1., bags=.3, moles=.5, grey=0., stubble=.5, scar=0)
BROWX = [.75, 1.3, 2.0, 3.0, 4.0, 4.7, 5.15]; BROWZ = [1.62, 1.78, 1.98, 2.22, 2.28, 2.02, 1.72]; BROWH = [.10, .27, .34, .31, .23, .13, .03]
def brow_line(x, H): return np.interp(x, BROWX, BROWZ) + H['brow_z'] + .10 * H['fem'] + .12 * H['fem'] * ga(x - 3.9, .9), np.interp(x, BROWX, BROWH) * (1 - .42 * H['fem'])
def hairline(th):
    """height of the edge of the hair at an angle round the head (0 front)"""
    return np.interp(np.abs(th), np.radians([0, 18, 30, 40, 47, 52, 58, 66, 78, 84, 100, 112, 125, 150, 180]), [7.3, 7.5, 7.1, 5.6, 4.0, 2.6, 1.6, 1.0, -.6, -1.0, 2.2, 1.0, -3.6, -6.4, -7.2])
def paint(H, look, size=2048):
    L = dict(L0); L.update(look); G = ground(size); P, N = G['P'].astype('f4'), G['N']; cov = G['cov']; x = np.abs(P[..., 0]); X = P[..., 0]; y = P[..., 1]; z = P[..., 2]; s = int(L['seed']); fe = H['fem']; ag = L['age']; Q = P + s * 17.3; fr = ss(3, 6, y); skinm = (G['mth'] < .5) & (G['nos'] < .6)
    n1 = fbm(Q * .55, 4, s); n2 = fbm(Q * 2.2, 3, s + 9); n3 = noise3(Q * 9, s + 3); fine = noise3(Q * 26, s + 4)
    d1, d2, _ = worley(Q * 11., s) # pores, about a millimetre apart
    e1, e2, _ = worley(Q * 22. * A(1, 1, 1), s + 5)
    r3 = lambda a, b, c: np.sqrt(((x - a[0]) / b) ** 2 + ((z - a[2]) / c) ** 2 + ((y - a[1]) / (2 * b)) ** 2)
    cheek = ga(r3((4.0, 7.6, -3.2), 1.9, 1.7), 1); nose = ga(r3((0, 11.6, -3.9), 1.5, 1.5), 1) * ss(8.5, 10, y); nw = ga(r3((1.4, 10, -4.4), .7, .8), 1); chin = ga(r3((0, 9.7, -10.4), 1.8, 1.1), 1); lid = ga((G['eye'] - 5.5) / 2.6, 1) * (G['eye'] > .3); eyea = ga(r3((3.1, 8, -.1), 2.0, 1.0), 1); under = ga(r3((2.7, 8, -1.05), 1.35, .42), 1); fore = ss(2.2, 4, z) * fr
    lp = G['lip']; lips = ss(1.35, 2.0, lp + .22 * noise3(Q * 7, 5)) * (lp >= 0); wet = ss(4.8, 5.6, lp); inner = G['mth'] > .5
    # ---- pigments
    mel = TONE[L['tone']] if isinstance(L['tone'], str) else L['tone']; dk = min(1, mel / 2.2)
    m = mel * (1 + .07 * n1 + .05 * n2 + .03 * n3) + L['sun'] * .30 * (fore * .6 + nose * .7 + cheek * .5 + .35 * ss(-12, -15, z)) + dk * .28 * (eyea * .8 + .35 * ss(-6, -9, z) * fr + .3 * fore) + .06 * under * (1 + 2 * L['bags'])
    h = L['hem'] * (.42 + .07 * n1 + .10 * n2 + .05 * n3 + .30 * cheek * np.clip(.7 + .9 * n2 + .6 * n1, 0, 2) + .36 * nose + .42 * nw + .22 * chin + .65 * G['ear'] * .7 + .42 * lid + .16 * eyea + .20 * L['sun'] * ss(-11.5, -14, z) * (y > 0) - .10 * fore) * (1 - .45 * dk)
    h += (.80 + .15 * n2) * lips * (1 - .35 * dk) + .5 * dk * 0; m += lips * (.10 + dk * .10)
    # broken veins on weathered cheeks and noses
    if ag > .35: v1, v2, _ = worley(Q * 3.1 + .5 * fbm(Q * 3, 2, s + 31)[..., None], s + 30); h += (ag - .3) * .9 * ss(.05, .0, v2 - v1) * np.maximum(cheek, nose) * (1 - dk)
    fk1, fk2, fid = worley(Q * 2.7 + .25 * n2[..., None], s + 11); f = L['freckle']; m += f * 1.1 * ss(.30, .12, fk1 / (.35 + .8 * fid)) * (fid > .35) * np.clip(cheek * 1.1 + nose + .5 * fore + .25, 0, 1)
    if ag > .5: g1, g2, gid = worley(Q * .9 + .4 * n2[..., None], s + 12); m += (ag - .5) * .9 * ss(.36, .2, g1 / (.4 + gid)) * (gid > .66) * ss(-9, 0, z)
    mo1, _, mid = worley(Q * .42, s + 13); mole = ss(.065, .045, mo1) * (mid > 1 - .32 * L['moles']) * fr; m += mole * 1.6
    # base = scattering white with a little yellow, then absorption
    C = A(.74, .60, .49) * np.exp(-m[..., None] * A(.62, .98, 1.30) * .82 - h[..., None] * A(.10, .70, .56) * .92)
    C *= (1 - .10 * under * (1 + L['bags']))[..., None] * mix(np.ones(3), A(.95, .97, 1.03), (.5 * under * (1 - dk))[..., None])
    # ---- hair in the skin
    hc = A(L['hair']); th = np.arctan2(x, y); by, bh = brow_line(x, H); hz = hairline(th) + .12 * n2 + H.get('recede', 0) * ga(th - .5, .35); scalp = ss(-.35, .5, z - hz) * (1 - G['ear']) * (1 - ss(.9, 1.0, 0 * x))
    st = noise3(np.stack([X * 9 - z * 5, z * 3 + x * 2, y * 3], -1), 41) * .5 + noise3(np.stack([X * 22, z * 6 + x * 5, y * 4], -1), 42) * .5; brow = ss(1.25, .3, np.abs(z - by) / np.maximum(bh, .03) + .35 * st) * (x > .7) * (x < 5.2) * fr * L['brow']
    bl_ = np.interp(x, [0, .9, 1.6, 2.9, 3.5, 4.4, 5.4, 6.2, 6.7], [-5.45, -5.5, -5.75, -6.7, -6.6, -5.4, -4.0, -2.4, -1.5]); beard = ss(.25, -.45, z - bl_ + .35 * n2) * ss(-14.6, -12.8, z) * ss(-.2, .9, y) * (1 - lips) * (1 - .6 * ga(np.hypot(x - 1.5, z + 8.6), .55)) * L['beard'] * (1 - G['ear']); beard *= (lp < 3)
    dots = ss(.33, .14, d1 / (1 + .3 * fine)); d3, _, _ = worley(Q * 15., s + 21); dots2 = ss(.34, .16, d3)
    C = C * (1 - (beard * (.32 + .38 * L['stubble']))[..., None] * (1 - A(.66, .76, .86) * .62 * (1 - .5 * dk))) ; sd = (beard * L['stubble'] * np.maximum(dots, dots2))[..., None] * .75; hcg = mix(hc, A(.45, .44, .42), L['grey']); C = mix(C, hcg * 1.2, sd)
    C = mix(C, hcg * 1.1, (brow * .42)[..., None]); C = mix(C, C * .55 + hcg * .4, (scalp * (.45 + .4 * dots2) * L.get('scalp', 1))[..., None])
    lash = ga((G['eye'] - 7.0) / .5, 1) * (G['eye'] > 0); C = mix(C, hc * .5 + .01, (lash * (.45 + .25 * fe))[..., None])
    C = mix(C, A(.42, .13, .11) * (1 - .35 * dk), (ss(7.4, 8.2, G['eye']))[..., None]) # inside of the lids
    if L['lipstick']: C = mix(C, A(L['lipcol']) * (1 + .15 * n2[..., None]), (lips * (1 - wet * .6) * L['lipstick'])[..., None])
    if L['powder']: C = mix(C, C.mean((0, 1)) * 0 + C * .9 + A(.06, .045, .04), (L['powder'] * (1 - lips) * .6)[..., None]); C = mix(C, C * A(1.03, .80, .80), (L['powder'] * ga(r3((4.4, 7.2, -2.6), 1.6, 1.0), 1) * .7)[..., None])
    C = mix(C, A(.20, .045, .04), (inner * 1.)[..., None]); C *= 1 - .92 * ss(.25, .75, G['nos'])[..., None]; cav = G['ear'] * ss(.0, -.9, x - 6.9); C *= (1 - .5 * cav)[..., None]
    if L['dirt']: dm = np.clip(ss(-.1, .5, fbm(Q * .8, 4, s + 51)) * .8 + .3 * ss(.3, .7, d2 - d1), 0, 1) * L['dirt'] * (1 - .5 * lid); C = mix(C, A(.12, .085, .055), (dm * .55)[..., None])
    # ---- relief in cm
    por = np.clip(.35 + 1.0 * nose + .8 * nw + .55 * cheek + .25 * chin + .15 * fore, 0, 1.6) * (1 - lips) * (1 - .7 * lid); hgt = -.0085 * por * ss(.36, .05, d1) - .0018 * ss(.10, .0, e2 - e1) * (1 - lips) + .0018 * n3 * (.5 + por) + .0012 * fine + .004 * n2 * ag
    hgt += lips * (1 - wet) * (-.0085 * np.abs(noise3(np.stack([X * 9 + .5 * noise3(Q * 3, 7), z * .9, y * .6], -1), 61)) ** .6 + .002 * n3)
    def crease(d, w, dep): return -dep * ga(d, w) + dep * .45 * ga(np.abs(d) - w * 2.1, w * 1.2)
    wob = .16 * noise3(np.stack([X * .55, z * .3, 0 * X], -1) + s, 71) + .05 * noise3(Q * 2, 72); a1 = ss(.12, .9, ag)
    for i, zz in enumerate((2.95, 3.55, 4.2, 4.9, 5.6)): hgt += crease(z - zz - wob * 1.3 - .10 * np.cos(X * .8 + i) , .035 + .02 * a1, .030 * a1 * (.6 + .5 * noise3(np.stack([X * .5, 0 * X + i * 3.1 + s, 0 * X], -1), 73))) * ss(5.0, 3.4, x) * fr
    for i, a0 in enumerate((-.75, -.4, -.05, .3, .62)): rx = x - 4.55 - H['eye_x'] + 3.15; rz = z + .05; an = np.arctan2(rz, rx); rr = np.hypot(rx, rz); hgt += crease((an - a0 - .12 * np.sin(rr * 2.2 + i)) * rr, .028, .030 * a1) * ss(.12, .5, rr) * ss(1.9, 1.0, rr) * (rx > 0)
    for k, (zz, sl) in enumerate(((-.95, .10), (-1.25, .16), (-1.6, .22))): hgt += crease(z - zz - sl * (x - 3.0) - .06 * (x - 3) ** 2 + .3 * wob, .030, (.020 + .012 * L['bags']) * a1) * ss(1.5, 2.1, x) * ss(4.7, 3.8, x) * fr
    hgt += crease(x - .55 - .06 * (z - 1.9), .045, .035 * a1) * ss(1.1, 1.5, z) * ss(2.9, 2.3, z) * fr
    for zz in (-14.2, -16.1, -17.6): hgt += crease(z - zz - .35 * np.cos(x * .5) - wob, .06, .035 * (.25 + a1)) * ss(-1, 1.5, y)
    if ag > .4: c1, c2, _ = worley(Q * A(2.2, 2.2, 3.4) + .5 * n2[..., None], s + 81); hgt -= (ag - .4) * .018 * ss(.10, .0, c2 - c1) * (1 - lips) * (1 - .6 * nose)
    hgt += .012 * mole + .006 * beard * L['stubble'] * dots; hgt += brow * .004 * st
    cm = float(np.ravel(G['cm'])[0]) / size * np.where((z > 5.5) | (y < 0), 1.6, 1.0); hgt = np.where(cov, hgt, 0); nr = height_normal(hgt, cm, cov)
    C *= (1 - .10 * por * ss(.30, .08, d1) + .05 * n3 + .04 * fine)[..., None]
    # hollows of creases are redder and darker
    cr = np.clip(-hgt / .03, 0, 1); C = C * (1 - cr[..., None] * A(.16, .30, .30) * (1 - .6 * dk))
    ro = .50 - .10 * nose - .06 * fore - .04 * chin + .05 * cheek + .06 * n2 * .6 + .05 * n3 * .5 + .05 * ss(.3, .1, d1) - .16 * lips * (1 + L['lipstick'] * .3) - .12 * wet + .10 * scalp * .5 + .10 * L['powder'] * (1 - lips) + .03 * ag + .10 * L['dirt'] * .5; ro = np.where(inner, .25, ro); ro = mix(ro, .22, ss(7.4, 8.0, G['eye']))
    C = spread(np.clip(C, .002, .95), cov); nr = spread(nr, cov); ro = spread(np.clip(ro, .15, .9), cov); return dict(rgb=C.astype('f4'), nrm=nr.astype('f4'), rough=ro.astype('f4'))
