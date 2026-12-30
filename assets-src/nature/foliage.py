"""Leaf sprays for each tree species, modelled leaf by leaf and rendered into 2x2 alpha atlases, plus painted bark."""
from nlib import *
Z = np.array([0, 0, 1.])
def var(col, rng, v=.16, hue=.05):
    c = lin(hexc(col)) if isinstance(col, str) else np.asarray(col); return np.clip(c * (1 + rng.normal(0, v)) * (1 + rng.normal(0, hue, 3)), 0, 1)
S_ell = lambda t: np.sin(np.pi * np.clip(t, 0, 1) ** .85) ** .75
S_lan = lambda t: np.sin(np.pi * np.clip(t, 0, 1) ** .7) ** 1.0
S_del = lambda t: np.interp(t, [0, .06, .2, .35, .6, .85, 1], [.05, .7, 1, .97, .6, .17, 0]) * (1 + .05 * np.sin(t * 60))
S_post = lambda t: np.interp(t, [0, .15, .3, .4, .5, .62, .72, .8, .9, 1], [.05, .18, .38, .28, .75, 1, .55, .5, .62, .1])
S_lin = lambda t: np.interp(t, [0, .1, .8, 1], [.6, 1, .8, .05])

def fork(rng, L=1., n=9, a=(30, 55), l0=.55, lv=1, r=.008, wob=.1, col=None, mb=None, start=.18, plane=.35, d=(0, 1, 0), p=(0, 0, 0)):
    """Main twig with alternate side twigs. Returns every twig as (points, level)."""
    main = curve(p, d, L, rng, 9, wob); out = [(main, 0)]; twig(mb, main, r, r * .3, col)
    for i in range(n):
        t = start + (1 - start) * (i + .3) / n; q, dd = at(main, min(t, .98)); s = 1 if i % 2 else -1; an = math.radians(rng.uniform(*a)) * s; side = np.array([dd[1], -dd[0], 0]); dr = dd * math.cos(an) + side * math.sin(an) + Z * rng.normal(0, plane); ln = L * l0 * (1 - .62 * t) * rng.uniform(.75, 1.2)
        c = curve(q, dr, ln, rng, 6, wob); twig(mb, c, r * .55, r * .2, col); out.append((c, 1))
        if lv > 1:
            for j in range(3): q2, d2 = at(c, .3 + .22 * j); s2 = 1 if j % 2 else -1; an2 = math.radians(rng.uniform(35, 60)) * s2; e = curve(q2, d2 * math.cos(an2) + np.array([d2[1], -d2[0], 0]) * math.sin(an2) + Z * rng.normal(0, plane), ln * .4, rng, 4, wob); twig(mb, e, r * .3, r * .15, col); out.append((e, 2))
    return out
def leaves(mb, twigs, rng, L, W, shape, cols, sp, ang=(35, 75), tilt=.55, rows=8, petiole=0, curl=.15, fold=.25, back=None, tip=None, droop=0, t0=.1, vein=.18, lcol=None):
    for c, lvl in twigs:
        ln = np.linalg.norm(np.diff(c, axis=0), axis=1).sum(); n = max(2, int(ln / sp)); a0 = t0 if lvl else .3
        for i in range(n + 1):
            t = a0 + (1 - a0) * i / n; q, d = at(c, min(t, .999)); s = 1 if i % 2 else -1; an = math.radians(rng.uniform(*ang)) * s * (1 if i < n else .15); side = nz(np.array([d[1], -d[0], .0001])); dr = nz(d * math.cos(an) + side * math.sin(an) + Z * rng.normal(0, .45) + np.array([0, -droop, 0]))
            k = rng.uniform(.7, 1.15); up = nz(Z + rng.normal(0, tilt, 3)); col = var(cols[rng.integers(len(cols))], rng)
            if back is not None and rng.random() < .16: col = var(back, rng)
            if petiole: q2 = q + dr * petiole * k; twig(mb, np.array([q, (q + q2) / 2 + Z * .004, q2]), .0022, .0018, lcol if lcol is not None else col * 1.3, 3); q = q2; dr = nz(dr + rng.normal(0, .25, 3) + np.array([0, -droop, 0]))
            leaf(mb, q, dr, up, L * k, W * k, shape, col, curl * rng.uniform(-.3, 1.6), fold, rows, 4, vein, rng, tip)
def pinnate(mb, q, d, up, rng, L, pairs, ll, lw, shape, cols, sweep=60, rows=6, term=True, rcol=None, curl=.2):
    """Compound leaf."""
    c = curve(q, d, L, rng, 7, .06, (0, -.15, 0)); rc = rcol if rcol is not None else var(cols[0], rng) * 1.2; twig(mb, c, .0025, .0012, rc, 3); k0 = var(cols[rng.integers(len(cols))], rng, .14); s = nz(np.cross(d, up))
    for i in range(pairs):
        t = .22 + .76 * i / pairs; p, dd = at(c, t); sz = .72 + .5 * math.sin(math.pi * (.2 + .7 * i / pairs))
        for sg in (-1, 1): an = math.radians(sweep + rng.normal(0, 7)); leaf(mb, p, dd * math.cos(an) + s * sg * math.sin(an) - np.array([0, .1, 0]), nz(up + rng.normal(0, .25, 3)), ll * sz * rng.uniform(.85, 1.1), lw * sz, shape, k0 * rng.uniform(.88, 1.12), curl, .25, rows, 2)
    if term: p, dd = at(c, .999); leaf(mb, p, dd, up, ll, lw, shape, k0, curl, .25, rows, 2)

TW = lin(hexc('6b5a48'))
def live_oak(rng, k):
    mb = MB(); t = fork(rng, 1, 11, (30, 58), .6, 2 if k < 3 else 1, .009, .13, TW, mb); leaves(mb, t, rng, .105, .042, S_ell, ['4d5c2e', '56662f', '435229', '5f6c38'], .034, (30, 75), .6, 6, back='8a9170', curl=-.12, fold=.18); return mb
def post_oak(rng, k):
    mb = MB(); t = fork(rng, 1, 8, (32, 60), .55, 1, .011, .11, TW * .9, mb); leaves(mb, t, rng, .19, .15, S_post, ['56662f', '5f6f33', '4d5e2c', '6d7638'], .07, (30, 70), .42, 18, .01, .12, .15, '94996f'); return mb
def cottonwood(rng, k):
    mb = MB(); t = fork(rng, .95, 8, (32, 60), .55, 1, .011, .1, lin(hexc('8f8468')), mb); leaves(mb, t, rng, .125, .125, S_del, ['6d8038', '78893c', '61752f', '8a9646'], .062, (40, 85), .42, 10, .06, .1, .12, '9da877', droop=.35, lcol=lin(hexc('a8a860'))); return mb
def pecan(rng, k):
    mb = MB(); t = fork(rng, .9, 5, (35, 60), .45, 1, .012, .1, lin(hexc('75685a')), mb)
    for c, l in t:
        for i in range(5 if l else 6):
            q, d = at(c, .15 + .84 * i / (4.0 if l else 5.0)); s = 1 if i % 2 else -1; an = math.radians(rng.uniform(35, 70)) * s; dr = nz(d * math.cos(an) + np.array([d[1], -d[0], 0]) * math.sin(an) + Z * rng.normal(0, .3) - np.array([0, .2, 0])); pinnate(mb, q, dr, nz(Z + rng.normal(0, .35, 3)), rng, .3, 6, .115, .03, S_lan, ['56682d', '617334', '4b5d29', '6c7b39'])
    if k == 2:
        for i in range(4): q, d = at(t[0][0], .5 + .15 * i); blob(mb, q + np.array([rng.normal(0, .05), .02, .06]), .022, var('7f8c42', rng), rng, 8, (.8, 1.5, .8))
    return mb
def mesquite(rng, k):
    mb = MB(); t = fork(rng, .92, 7, (30, 60), .5, 1, .01, .2, lin(hexc('6d5440')), mb)
    for c, l in t:
        for i in range(6 if l else 8):
            q, d = at(c, .12 + .87 * i / (5. if l else 7.)); s = 1 if i % 2 else -1
            for w in (-.35, .35): an = math.radians(rng.uniform(30, 75)) * s + w; dr = nz(d * math.cos(an) + np.array([d[1], -d[0], 0]) * math.sin(an) + Z * rng.normal(0, .3) - np.array([0, .3, 0])); pinnate(mb, q, dr, nz(Z + rng.normal(0, .4, 3)), rng, .17, 11, .05, .0085, S_lin, ['6e8040', '7a8a48', '627339'], 68, 2, False, curl=.05)
    if k in (1, 3):
        for i in range(6): q, d = at(t[rng.integers(len(t))][0], .6); c = curve(q, np.array([rng.normal(0, .4), -1, .3]), .2, rng, 8, .12); twig(mb, c, .0055, .004, var('b89a5e', rng), 5)
    return mb
def pine(rng, k):
    mb = MB(); br = lin(hexc('7a5a40')); t = fork(rng, .72, 5 if k < 2 else 3, (28, 50), .55, 1, .013, .08, br, mb, .1)
    for c, l in t:
        for q0, cnt in ((.999, 95), (.8, 45), (.62, 30)):
            q, d = at(c, q0)
            for i in range(cnt):
                a = rng.uniform(0, 2 * np.pi); w = rng.uniform(.15, 1.25) if q0 > .9 else rng.uniform(.6, 1.3); u = nz(np.cross(d, Z + .01)); v = np.cross(d, u); dr = nz(d * math.cos(w) + (u * math.cos(a) + v * math.sin(a)) * math.sin(w)); L = .225 * rng.uniform(.8, 1.1); c2 = curve(q + d * rng.uniform(-.03, .01), dr, L, rng, 4, .05, (0, -.25, 0)); col = var(['5d7038', '677a3e', '526531', '74803f'][rng.integers(4)], rng); s = nz(np.cross(dr, Z + rng.normal(0, .3, 3))) * .0021
                P = np.concatenate([c2 - s, c2 + s]); P[3] = P[7] = c2[3]; mb.add(P, [(i, i + 4, i + 5, i + 1) for i in range(3)], None, None, np.tile(col * .85, (8, 1)) * np.tile(np.linspace(.7, 1.15, 4), 2)[:, None])
    if k in (1, 3):
        for i in range(2 if k == 1 else 3):
            q, d = at(t[i + 1][0], .55); q = q + np.array([0, -.03, .05]); ax = nz(np.array([rng.normal(0, .4), -1, .2]))
            for r_ in range(9):
                for j in range(8): a = j / 8 * 2 * np.pi + r_ * .4; u = nz(np.cross(ax, Z)); v = np.cross(ax, u); rr = .03 * math.sin(math.pi * (.15 + .8 * r_ / 9)); o = u * math.cos(a) + v * math.sin(a); leaf(mb, q + ax * r_ * .011 + o * rr * .4, o + ax * .35, ax, rr * .9, .02, S_ell, var('8a6440', rng), 0, .1, 3, 2)
    return mb
def cypress(rng, k):
    mb = MB()
    if k == 3:  # Spanish moss: grows "up" in the texture, the card is hung upside down
        for i in range(95):
            x = rng.normal(0, .13); L = rng.uniform(.35, .97) * (1 - 1.2 * abs(x)); c = curve((x, 0, rng.normal(0, .06)), (rng.normal(0, .12), 1, 0), max(L, .2), rng, 14, .2, (-x * 2, 1.5, 0)); col = var(['8d9580', '9aa18b', '7c8570', 'a4a893'][rng.integers(4)], rng, .12, .03); twig(mb, c, .0045, .0022, col, 3)
            for j in range(9): q, d = at(c, rng.uniform(.05, .98)); twig(mb, curve(q, d + rng.normal(0, .8, 3), .06, rng, 4, .35), .0028, .0015, col, 3)
        return mb
    t = fork(rng, .95, 10, (38, 62), .6, 2, .008, .1, lin(hexc('8a6a4a')), mb)
    for c, l in t:
        ln = np.linalg.norm(np.diff(c, axis=0), axis=1).sum(); n = int(ln / .036)
        for i in range(n):
            q, d = at(c, .06 + .93 * i / max(n - 1, 1)); s = 1 if i % 2 else -1; an = math.radians(rng.uniform(40, 65)) * s; dr = nz(d * math.cos(an) + np.array([d[1], -d[0], 0]) * math.sin(an) + Z * rng.normal(0, .4) - np.array([0, .15, 0])); L = .105 * rng.uniform(.7, 1.15); f = curve(q, dr, L, rng, 5, .06); col = var(['6d8440', '788d47', '62783a', '879550'][rng.integers(4)], rng); up = nz(Z + rng.normal(0, .5, 3)); sd = nz(np.cross(dr, up)); P = []; F = []
            for j in range(15):
                a, b = at(f, j / 15.); ll = .0165 * math.sin(math.pi * (.18 + .76 * j / 15))
                for g in (-1, 1): e = a + (sd * g + b * .55) * ll; w = b * .0021; z = len(P); P += [a - w, a + w, e + w * .6, e - w * .6]; F.append((z, z + 1, z + 2, z + 3) if g < 0 else (z + 3, z + 2, z + 1, z))
            mb.add(P, F, None, None, np.tile(col * rng.uniform(.9, 1.1), (len(P), 1)))
    return mb
def orchard(rng, k):
    mb = MB(); t = fork(rng, .95, 9, (28, 52), .55, 1, .010, .1, lin(hexc('7a4c3a')), mb); leaves(mb, t, rng, .155, .038, S_lan, ['586b30', '647636', '4c602b', '707d3a'], .045, (30, 70), .5, 8, .01, .3, .4, '87946a', droop=.35)
    if k in (1, 3):
        for i in range(4 if k == 1 else 6):
            q, d = at(t[rng.integers(len(t))][0], rng.uniform(.2, .8)); q = q + np.array([0, -.04, .075]); z = len(mb.P); blob(mb, q, .042, (1, 1, 1), rng, 16); D = mb.N[z]; f = smooth(-.3, .8, D @ nz(rng.normal(0, 1, 3) + Z)); mb.C[z] = lin(hexc('dba54e')) * (1 - f[:, None]) + lin(hexc('b5492f')) * f[:, None]
    return mb
def dead(rng, k):
    mb = MB(); c = lin(hexc(['8d8478', '867a6c', '958c80', '7c7266'][k])); t = fork(rng, 1, 8 + k, (25, 60), .62, 2, .010, .22, c, mb, .12)
    for q, l in t[1:]:
        for i in range(3): a, d = at(q, rng.uniform(.3, .95)); twig(mb, curve(a, d + rng.normal(0, .6, 3), .09, rng, 5, .25), .0022, .0012, c, 3)
    return mb
SPRAY = dict(live_oak=live_oak, post_oak=post_oak, cottonwood=cottonwood, loblolly_pine=pine, bald_cypress=cypress, mesquite=mesquite, pecan=pecan, dead_tree=dead, orchard_tree=orchard)

# ---------- bark: cells across, cells up, stretch warp, crack width, plate colours dark to light, extra ----------
BARK = dict(live_oak=dict(n=(9, 11), crack=.24, warp=.5, st=['2a2521', '5a5249', '7d7468', '948b7d'], lichen=.35, fibre=.3, flat=.45),
 post_oak=dict(n=(8, 7), crack=.26, warp=.55, st=['2c2722', '645b50', '8a8174', 'a09788'], lichen=.25, fibre=.35, flat=.5),
 cottonwood=dict(n=(6, 4), crack=.42, warp=.75, st=['2b2620', '655b4c', '93887a', 'a89e8c'], lichen=.06, fibre=.35, flat=.35),
 loblolly_pine=dict(n=(5, 7), crack=.15, warp=.3, st=['2a1d17', '5e473b', '806657', '9c8575'], lichen=0, fibre=.3, flat=.75, flakes=1, braid=.25),
 bald_cypress=dict(n=(15, 3), crack=.34, warp=.9, st=['3a2a21', '6f5646', '917a68', 'a59485'], lichen=.15, fibre=.8, flat=.4),
 mesquite=dict(n=(10, 4), crack=.4, warp=.95, st=['211a16', '4a3c32', '6a5a4c', '7f7060'], lichen=.1, fibre=.6, flat=.35),
 pecan=dict(n=(8, 5), crack=.24, warp=.6, st=['37312b', '71685d', '968d80', 'aba294'], lichen=.2, fibre=.4, flat=.6, flakes=.6),
 orchard_tree=dict(n=(3, 22), crack=.05, warp=.5, braid=.1, st=['3a2c27', '5f4a42', '7b665c', '8d7b70'], lichen=.12, fibre=.12, flat=.9),
 dead_tree=dict(n=(5, 2), crack=.09, warp=.7, braid=.3, st=['37322d', '7d766c', '9f988d', 'b3aca1'], lichen=0, fibre=1., flat=.9))
def bark(sp, h=1024, w=512):
    """Tile is 0.7 m around by 1.4 m up."""
    b = BARK[sp]; rng = np.random.default_rng(sum(map(ord, sp))); nx, ny = b['n']; hf = fbm(h, w, 40, 26, rng, 5, .62) - .5; hf2 = fbm(h, w, 40, 26, rng, 5, .62) - .5
    wx = (fbm(h, w, 4, 4, rng, 4) - .5) * 2.4 * b['warp'] + hf * .75; wy = (fbm(h, w, 5, 5, rng, 4) - .5) * 1.6 * b['warp'] + hf2 * .75 * ny / nx
    f1, f2, idd = worley(h, w, ny + ny % 2, nx, rng, wx, wy, 1.); cw = b['crack'] * (.35 + 2.4 * fbm(h, w, 7, 7, rng, 3) ** 1.6)
    vor = np.clip((f2 - f1) / cw, 0, 1) ** .7; braid = np.clip(np.abs(fbm(h, w, max(2, ny // 2), max(3, int(nx * .8)), rng, 5, .58) - .5) * 9 / (.4 + b['crack'] * 3), 0, 1) ** .6
    k = b.get('braid', .75); plate = np.minimum(vor, 1 - k + k * braid); small = worley(h, w, ny * 6 + ny * 6 % 2, nx * 3, rng, wx * 3, wy * 6, 1.); fis = np.clip((small[1] - small[0]) * 3.2, 0, 1) ** .6; plate = plate * (.72 + .28 * fis)
    fib = fbm(h, w, 6, 48, rng, 4, .6); fib2 = fbm(h, w, 14, 14, rng, 6, .68); fine = fbm(h, w, 128, 100, rng, 3, .8); tone = rng.random(ny * nx * 4)[idd]
    H = plate * (1 - .25 * tone) + (fib - .5) * b['fibre'] * 1.1 + (fib2 - .5) * .8 + (fine - .5) * .45
    if b.get('flakes'): g1, g2, gi = worley(h, w, 26, 12, rng, wx * 1.6, wy * 4, 1.); st = rng.random(26 * 12)[gi]; H = H + plate * (st - .5) * .5 * b['flakes'] + np.clip((g2 - g1) * 6, 0, 1) * .14 * b['flakes']
    if sp == 'orchard_tree': len_ = np.clip((pn(h, w, 110, 14, rng) - .72) * 5, 0, 1); H = H * .5 + len_ * .5
    if sp == 'dead_tree': crk = np.clip(1 - np.abs(fbm(h, w, 2, 14, rng, 3) - .5) * 26, 0, 1); H = H * .7 - crk * .9; plate = plate * (1 - crk)
    v = np.clip(.16 + .62 * plate * (.62 + .38 * b['flat']) + (H - H.mean()) * .42, 0, 1); C = ramp(v, [(0, b['st'][0]), (.35, b['st'][1]), (.7, b['st'][2]), (1, b['st'][3])]); C = C * (1 + (tone - .5) * .16)[..., None] * (1 + (fib2 - .5) * .25)[..., None]
    if b['lichen']: q = smooth(.56, .66, fbm(h, w, 5, 5, rng, 6, .62)) * plate * b['lichen'] * 1.6; q = np.clip(q, 0, .8)[..., None]; C = C * (1 - q) + ramp(fine, [(0, '7f8874'), (1, 'b4b9a4')]) * q
    tex('bark_' + sp + '_c', C); tex('bark_' + sp + '_n', hnormal(H, 7.)); return defmat('bark_' + sp, 'bark_' + sp + '_c', 'bark_' + sp + '_n', .93)
def leaf_mat(sp, fresh=True):
    nm = 'leaf_' + sp
    if fresh or not os.path.exists(os.path.join(TMP, nm + '_c.png')): bake_atlas(nm, [fit(SPRAY[sp](np.random.default_rng(100 + i), i), keep=False) for i in range(4)])
    return defmat(nm, nm + '_c', nm + '_n', .72, .38, True, .8)
if __name__ == '__main__':
    import sys, time; kit.reset(); sps = sys.argv[1:] or list(SPRAY)
    for sp in sps: t = time.time(); bark(sp); t1 = time.time(); leaf_mat(sp); print(sp, 'bark', round(t1 - t, 1), 'leaf', round(time.time() - t1, 1), flush=True)
