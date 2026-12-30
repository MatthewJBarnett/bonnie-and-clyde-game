"""Grass, crops, weeds, flowers, shrubs, water plants, ferns, rocks, logs, litter. Run: tools/blender.sh assets-src/nature/small.py <name|group|all>"""
from trees import *
B = SH['blade']; PL = SH['plain']
def tex_small():
    G = lambda n, c, u, seed, sh=B, **k: have(n) or (paint_leaf(n, c, u, sh, np.random.default_rng(seed), **{**dict(size=1024, vein=7, vstr=.35, gloss=.5, trans=.55, parallel=True, spots=.25, edge=.1, vcol='c2c68c'), **k}), print('LEAF', n, flush=True))
    G('grass_green', ['5a6e30', '6b7d38', '4c6029', '8c8a4a'], '7d8c50', 50); G('grass_dry', ['b09a66', 'c2ae7c', '94804f', '8a8a52'], 'b8a678', 51, vcol='d8c898'); G('grass_rust', ['a8794c', 'b98f5e', '8e5f3a', '9a9258'], 'b08a60', 52, vcol='d0b080')
    G('corn', ['4f6e2c', '5b7a33', '466326', '8f8f48'], '6f8a48', 53, vein=11, vcol='a9bd6e', size=2048); G('corn_dry', ['b89c68', 'c9b184', '9c8054', 'ab9058'], 'bfa87a', 54, vein=11, vcol='dcc79a', size=2048, spots=.6); G('wheat', ['c8a658', 'd4b56c', 'b48f46', 'a89a55'], 'c6aa68', 55, vcol='e0cb90')
    G('leaf_broad', ['4f6b2c', '5d7a34', '446026', '7d8438'], '7f9258', 56, PL, parallel=False, vein=8, vang=.8, vstr=.5, size=2048, spots=.5, edge=.35); G('leaf_cotton', ['55702f', '637c38', '4a6229', '8a7a3a'], '88985e', 57, SH['cotton'], parallel=False, vein=4, vang=1.1, vstr=.7, size=2048, spots=.6, edge=.5, purple='6b3b34')
    G('leaf_small', ['3f5426', '4b622c', '36491f', '66702f'], '75844f', 58, SH['live_oak'], parallel=False, vein=7, gloss=.35, trans=.35); G('leaf_sage', ['8d9a80', '9aa68c', '7c8a70', 'a6aa8c'], 'a3ab95', 59, SH['needle'], gloss=.8, vstr=.2); G('fern', ['5b7a34', '69883c', '4d6b2b', '9a8c48'], '7f9a55', 60, PL, parallel=False, vein=6, vang=.5, trans=.7); G('cactus', ['6d8553', '7a915d', '5f7848', '8c9560'], '7a9060', 61, PL, vstr=.05, gloss=.55, trans=.05, spots=.5, edge=.2)
    G('petal', ['3f4a9c', 'c8452a', 'e0aa22', 'ece6dc'], 'a89a90', 62, PL, vcol='ffffff', vstr=.08, vein=4, trans=.6, spots=.05, edge=0, own=.92); G('petal2', ['b0364a', 'c97fa0', 'b2401f', '8a5fa0'], 'a88890', 63, PL, vcol='ffffff', vstr=.08, vein=4, trans=.6, spots=.05, edge=0, own=.92); G('berry', ['a02a20', 'b5a06a', '3a2a1c', '6b4a2e'], '5a4030', 64, PL, vstr=.05, gloss=.4, trans=.1, spots=.3)
    if not have('boll'): r = np.random.default_rng(66); n = fbm(1024, 1024, 8, 8, r, 7, .7); f = fbm(1024, 1024, 60, 60, r, 4); texset('boll', ramp(n, (0, 'cfc8ba'), (.45, 'ebe6dc'), (1, 'f4f1ea')) * (1 - .12 * (f - .3))[..., None], n * 14, 1., .95, None, .25 + .2 * n)
    rock('rock_lime', 70, ['8f8878', 'b0a896', 'c9c1ae'], strata=.6, lichen=.35); rock('rock_sand', 71, ['8a5f42', 'ad7e5a', 'c49a74'], strata=.9, lichen=.15); rock('rock_river', 72, ['6d675e', '8d857a', 'a59c8e'], strata=.1, lichen=.05); rock('rock_moss', 73, ['5f5a50', '7c7567', '979080'], strata=.3, lichen=.3, moss=1.); rings('wood_end', 74)
def rock(n, seed, cols, strata=.4, lichen=.3, moss=0.):
    if have(n): return
    r = np.random.default_rng(seed); h = w = 2048; a = fbm(h, w, 4, 4, r, 8, .6); b = fbm(h, w, 26, 26, r, 6, .75); s = fbm(h, w, 26, 2, r, 5, .55); e, _, i = cells(h, w, 5, 6, r, (a - .5) * 3, (b - .5) * .8); ck = np.exp(-(e / .02) ** 2) * sm(.5, .6, fbm(h, w, 3, 3, r, 3)); pits = sm(.68, .8, fbm(h, w, 90, 90, r, 3)); H = nrm01(a * .5 + b * .5 + (s - .5) * strata) - ck * .5 - pits * .12; t = np.clip(a * .5 + s * strata * .6 + b * .4 - .15 * strata, 0, 1); C = ramp(nrm01(t), *[(k / (len(cols) - 1), c) for k, c in enumerate(cols)]) * (1 + (b - .5) * .6)[..., None]; C = mix(C, hx('4a3f30'), np.clip(ck * .8 + pits * .5, 0, 1)); st = sm(.52, .7, fbm(h, w, 3, 9, r, 5)) * .35; C = mix(C, hx('5e5548'), st)
    li = sm(.60, .66, fbm(h, w, 9, 9, r, 8, .7)); lc = ramp(fbm(h, w, 5, 5, r, 3), (.4, '8f9684'), (.5, 'b9b48c'), (.6, '4f4d45')); C = mix(C, lc, li * lichen * 1.6)
    if moss: f = fbm(h, w, 128, 128, r, 4, .8); mo = sm(.44, .56, fbm(h, w, 3, 3, r, 8, .62) + (.5 - H) * .15); C = mix(C, ramp(f, (.2, '2a3514'), (.5, '4c5e22'), (.8, '7d8a3c')), mo); H = H + mo * (.12 + f * .25)
    texset(n, C, blur(H, .8) * 26, 1., np.clip(.86 + (b - .5) * .2, 0, 1)); print('ROCK', n, flush=True)
def rings(n, seed):
    if have(n): return
    r = np.random.default_rng(seed); h = w = 1024; y, x = np.mgrid[0:h, 0:w] / h - .5; a = np.arctan2(y, x); R = np.hypot(x, y) * (1 + .06 * np.sin(a * 2 + 1) + .03 * np.sin(a * 5)) + (fbm(h, w, 6, 6, r, 4) - .5) * .02; k = .5 + .5 * np.sin(R * 330 + np.sin(R * 40) * 2); c = np.zeros((h, w))
    for i in range(14): t = r.random() * 6.28; d = np.abs((a - t + np.pi) % (2 * np.pi) - np.pi - .1 * np.sin(R * 30 + i)); c = np.maximum(c, np.exp(-(d * R / (.004 * (.4 + R * 3))) ** 2) * (R > r.uniform(.0, .3)))
    f = fbm(h, w, 90, 90, r, 4); C = ramp(np.clip(k * .5 + f * .5, 0, 1), (0, '6f5a42'), (.5, '9a8264'), (1, 'b8a386')); C = mix(C, hx('5a4a3a'), sm(.1, .0, R) * .6 + sm(.62, .4, fbm(h, w, 4, 4, r, 4)) * .25); C = mix(C, hx('1e1610'), c * .9); texset(n, C, k * 1.5 + f * 3 - c * 12, 1., .9)
for _n in 'grass_green grass_dry grass_rust corn corn_dry wheat leaf_broad leaf_cotton leaf_small leaf_sage fern cactus petal petal2 berry'.split(): mat(_n, True, True)
for _n in 'boll rock_lime rock_sand rock_river rock_moss wood_end'.split(): mat(_n)

def vm(x, k): v = np.zeros(len(x.p), bool); v[x.f[x.m == k].ravel()] = True; return v
# ---------- blades and stalks ----------
def blades(rng, n, pos, L, W, lean=(.05, .5), bend=(.3, 1.6), seg=4, m=0, az=None, cells_=(0, 1, 2, 3), p=None, out=.0, fold=0., prof=None, kink=0.):
    """n ribbons at once. pos (n,3) or radius. Angles are radians from upright; bend adds along the blade."""
    if np.isscalar(pos): r = pos * np.sqrt(rng.random(n)); a = rng.random(n) * 6.283; pos = np.c_[np.cos(a) * r, np.sin(a) * r, np.zeros(n)]
    L = rng.uniform(*L, n) if np.ndim(L) else np.full(n, L); W = rng.uniform(*W, n) if np.ndim(W) else np.full(n, W); az = rng.random(n) * 6.283 if az is None else az
    if out: q = np.arctan2(pos[:, 1], pos[:, 0]); az = np.where(rng.random(n) < out, q + rng.normal(0, .6, n), az)
    t = np.linspace(0, 1, seg + 1); th = rng.uniform(*lean, n)[:, None] + rng.uniform(*bend, n)[:, None] * t[None] ** 1.6
    if kink: k = rng.random(n) < kink; th[k, seg // 2 + 1:] += rng.uniform(.8, 1.6, k.sum())[:, None]
    dl = L[:, None] / seg; tm = (th[:, 1:] + th[:, :-1]) / 2; H = np.c_[np.zeros(n), np.cumsum(np.sin(tm) * dl, 1)]; V = np.c_[np.zeros(n), np.cumsum(np.cos(tm) * dl, 1)]; tw = rng.normal(0, .5, n)[:, None] * t; dx = np.cos(az)[:, None]; dy = np.sin(az)[:, None]; C = np.stack([pos[:, :1] + dx * H, pos[:, 1:2] + dy * H, pos[:, 2:3] + V], -1); sx = -np.sin(az[:, None] + tw); sy = np.cos(az[:, None] + tw); S_ = np.stack([sx, sy, 0 * sx], -1); w = (prof or B)(t)[None] * W[:, None] / 2; cu = (rng.choice(cells_, n, p=p) + .5) / 4
    nn = np.stack([-dx * np.cos(th), -dy * np.cos(th), np.sin(th)], -1); nn = nz(nn * np.where(nn[..., 2:3] < 0, -1, 1) + Z * .35); Q = (-1, 1) if not fold else (-1, 0, 1); k = len(Q); P = np.stack([C + S_ * (w * q)[..., None] + nn * (abs(q) * w * fold)[..., None] for q in Q], 2).reshape(-1, 3); N = np.repeat(nn[:, :, None], k, 2).reshape(-1, 3); U = np.stack([np.stack([np.broadcast_to(cu[:, None] + q * .105, (n, seg + 1)), np.broadcast_to(.52 + t[None] * .46, (n, seg + 1))], -1) for q in Q], 2).reshape(-1, 2); hz = P[:, 2]; c = np.stack([np.broadcast_to(t[None, :, None] ** 1.3, (n, seg + 1, k)), np.broadcast_to(rng.random(n)[:, None, None], (n, seg + 1, k)), np.broadcast_to((.35 + .65 * t ** .6)[None, :, None], (n, seg + 1, k)), np.broadcast_to(t[None, :, None], (n, seg + 1, k))], -1).reshape(-1, 4)
    F = [];
    for i in range(seg):
        for j in range(k - 1): a = i * k + j; F += [(a, a + 1, a + k + 1), (a, a + k + 1, a + k)]
    F = np.array(F); vn = (seg + 1) * k; F = (F[None] + (np.arange(n) * vn)[:, None, None]).reshape(-1, 3); x = M(P, N, U, c.copy(), F, np.full(len(F), m)); return x
def stem(rng, p, h, r, wob=.05, lean=.1, n=7, m=0, sides=5, cell=0, w0=0.):
    c = curve(p, (rng.normal(0, lean), rng.normal(0, lean), 1), h, rng, n, wob); t = np.linspace(0, 1, n); x = tube(c, r * (1 - .55 * t), sides, np.c_[w0 + (1 - w0) * t ** 1.3, np.full(n, rng.random()), .5 + .5 * t, 0 * t], m, .12); return c, x
def cuv(x, cell): x.a = (x.p, x.n, np.c_[(cell + .3 + .4 * (x.u[:, 0] % 1.0001)) / 4, .52 + .44 * ((x.u[:, 1] * .3) % 1.0001)], x.c, x.f, x.m); return x
def inst(T, c, d, up, s=1., wind=None): y = place(T, c, d, up, s); (wind is not None) and y.c.__setitem__((slice(None), 0), np.clip(wind + y.c[:, 0] * .15, 0, 1)); return y
def ph(x, v): x.c[:, 1] = v; return x

GR = {}
def g(name, tags, notes='', build=None):
    def d(f): GR[name] = (f, tags, notes); return f
    return d
def grasspatch(rng, R, sets, seeds=None):
    return join([blades(rng, *s[0], **s[1]) for s in sets] + (seeds or []))
def seedhead(rng, L=.16, n=26, sl=.012, cell=0, spread=.5, m=0, branch=0):
    """Panicle or spike along +x."""
    c = curve((0, 0, 0), (1, 0, 0), L, rng, 5, .08, (0, 0, -.4)); o = [sliver(c[0], c[-1], .0009, m=m)]; Lf = [rhomb(.34, k) for k in ((cell,) if np.isscalar(cell) else cell)]
    [x.m.__setitem__(slice(None), m) for x in Lf]
    if branch:
        for i in range(branch):
            q, d = at(c, i / branch); a = i * 2.4; e = q + (d * .8 + np.array([0, math.cos(a), math.sin(a)]) * spread) * L * .42 * (1.1 - i / branch); o.append(sliver(q, e, .0006, m=m))
            for j in range(n // branch): p = q + (e - q) * (.3 + .7 * j / max(1, n // branch - 1)); o.append(place(Lf[rng.integers(len(Lf))], p, e - q + rng.normal(0, .02, 3), rng.normal(0, 1, 3), sl * rng.uniform(.7, 1.2)))
    else:
        for i in range(n): q, d = at(c, i / n); a = i * 2.4; o.append(place(Lf[rng.integers(len(Lf))], q, d + np.array([0, math.cos(a), math.sin(a)]) * spread, rng.normal(0, 1, 3), sl * rng.uniform(.8, 1.2)))
    return uvfix(join(o))
def uvfix(x): x.u[:, 1] = np.where(x.u[:, 1] < .5, .6, x.u[:, 1]); return x
def seedstalks(rng, n, R, h, head, m=0, r=.0011, lean=.12, cell=1, s=(.8, 1.2)):
    o = []; T = [head(rng) for _ in range(5)]
    for i in range(n): a = rng.random() * 6.28; q = R * math.sqrt(rng.random()); c = curve((math.cos(a) * q, math.sin(a) * q, 0), (rng.normal(0, lean) + math.cos(a) * lean, rng.normal(0, lean) + math.sin(a) * lean, 1), rng.uniform(*h), rng, 5, .06); t = np.linspace(0, 1, 5); v = rng.random(); o.append(ph(cuv(tube(c, np.linspace(r * 1.3, r * .7, 5), 3, np.c_[t ** 1.3, 0 * t, .4 + .6 * t, 0 * t], m, .12, cap=False), cell), v)); o.append(ph(inst(T[rng.integers(5)], c[-1], c[-1] - c[-2], rng.normal(0, 1, 3), rng.uniform(*s), .9), v))
    return o
for _k, _R, _n in (('a', .45, 900), ('b', .7, 1700)):
    g(f'grass_short_{_k}', 'grass ground lawn patch', 'close grazed grass patch')(lambda rng, R=_R, n=_n: (grasspatch(rng, R, [((n, R, (.04, .13), (.0022, .004), (.1, .9), (.2, 1.2), 3, 0), dict(p=(.35, .25, .25, .15))), ((n // 4, R, (.04, .11), (.002, .0035), (.3, 1.3), (.2, 1.), 3, 1), dict())]), ['grass_green', 'grass_dry']))
    g(f'grass_meadow_{_k}', 'grass meadow field patch', 'knee high mixed grass with old dry blades and seed heads')(lambda rng, R=_R, n=_n: (grasspatch(rng, R, [((int(n * .8), R, (.18, .46), (.003, .006), (.05, .45), (.3, 1.7), 5, 0), dict(p=(.35, .25, .25, .15), out=.4)), ((n // 3, R, (.12, .4), (.0025, .005), (.2, 1.1), (.3, 1.4), 4, 1), dict(kink=.3))], seedstalks(rng, int(70 * R), R * .9, (.4, .65), lambda r: seedhead(r, .1, 24, .009, (0, 1), .5, 1, 6), 1)), ['grass_green', 'grass_dry']))
@g('grass_bluestem_a', 'grass prairie tall clump', 'little bluestem, rust coloured bunch grass')
def _f(rng, n=420, R=.13, H=(.35, .75), mm=('grass_rust', 'grass_green')): return join([blades(rng, n, R, H, (.003, .0055), (.02, .5), (.2, 1.0), 5, 0, out=.85), blades(rng, n // 5, R, (.25, .5), (.003, .005), (.1, .5), (.2, 1.), 5, 1, out=.8)] + seedstalks(rng, 34, R, (.7, 1.05), lambda r: seedhead(r, .15, 20, .011, (1, 1), .35, 0), 0, lean=.13)), list(mm)
g('grass_bluestem_b', 'grass prairie tall clump', 'little bluestem, green summer clump')(lambda rng: _f(rng, 380, .11, (.3, .65), ('grass_green', 'grass_rust')))
@g('grass_johnson', 'grass roadside ditch tall clump', 'Johnson grass with panicles, 1.6 m')
def _f2(rng): 
    o = [blades(rng, 160, .22, (.4, .9), (.009, .018), (.05, .5), (.5, 1.9), 6, 0, out=.6, fold=.35)]
    for i in range(26): a = rng.random() * 6.28; q = .22 * math.sqrt(rng.random()); c, s = stem(rng, (math.cos(a) * q, math.sin(a) * q, 0), rng.uniform(1.1, 1.7), .003, .03, .12, 7, 0, 4); o.append(cuv(s, 1)); o.append(inst(seedhead(rng, .26, 60, .009, (1, 1), .75, 1, 12), c[-1], c[-1] - c[-2], Z + .1, 1, .95)); az = rng.random(4) * 6.28; P = np.array([at(c, t)[0] for t in (.2, .38, .55, .72)]); o.append(blades(rng, 4, P, (.35, .6), (.012, .02), (.4, .8), (.8, 1.8), 6, 0, az=az, fold=.35))
    return join(o), ['grass_green', 'grass_rust']
@g('grass_dust', 'grass dust bowl dry sparse clump', 'half dead bunch grass of the dust bowl')
def _f3(rng): return join([blades(rng, 260, .12, (.12, .34), (.0022, .0045), (.1, .9), (.2, 1.3), 4, 0, out=.8, kink=.35, p=(.4, .25, .3, .05))] + seedstalks(rng, 8, .1, (.3, .5), lambda r: seedhead(r, .07, 12, .008, 1, .5, 0), 0)), ['grass_dry']
@g('grass_sedge', 'grass swamp water edge clump', 'arching sedge for wet ground')
def _f4(rng): return join([blades(rng, 420, .16, (.5, 1.0), (.004, .008), (.02, .5), (.8, 2.3), 7, 0, out=.9, fold=.4)] + seedstalks(rng, 16, .14, (.6, .9), lambda r: seedhead(r, .05, 20, .01, 3, .9, 1), 1)), ['grass_green', 'grass_rust']
@g('verge_mix', 'grass weeds roadside patch', 'roadside verge patch: grass, dry thatch, clover and small weeds, 1.4 m')
def _f5(rng):
    R = .7; o = [grasspatch(rng, R, [((1100, R, (.1, .42), (.003, .006), (.05, .8), (.3, 1.6), 5, 0), dict(out=.2)), ((700, R, (.1, .35), (.002, .005), (.3, 1.4), (.2, 1.4), 4, 1), dict(kink=.3))], seedstalks(rng, 40, R, (.35, .7), lambda r: seedhead(r, .09, 20, .009, 1, .5, 1, 5), 1))]; L = [leafmesh(PL, (.35, .7), True, .15, .1, cell=c, W=.8) for c in range(4)]; [l.m.__setitem__(slice(None), 2) for l in L]
    for i in range(90):
        a = rng.random() * 6.28; q = R * math.sqrt(rng.random()); b = np.array([math.cos(a) * q, math.sin(a) * q, 0]); h = rng.uniform(.05, .16); t = b + [rng.normal(0, .02), rng.normal(0, .02), h]; o.append(sliver(b, t, .0012, m=0))
        for k in range(3): z = k * 2.09 + a; o.append(inst(L[rng.integers(4)], t, (math.cos(z), math.sin(z), .15), Z, rng.uniform(.014, .026), .5))
    return join(o), ['grass_green', 'grass_dry', 'leaf_broad']
# ---------- crops ----------
def wheathead(rng, m=0, awn=.07):
    c = curve((0, 0, 0), (1, 0, 0), .085, rng, 6, .04, (0, 0, -.5)); o = []; g_ = ball(.0042, 5, m, (2., 1, .85), (.2, .2)); g_.u[:, 0] = .06 + g_.u[:, 0]; g_.u[:, 1] = .7
    for i in range(20): q, d = at(c, i / 20); s = (1 if i % 2 else -1); z = (i // 2 % 2 - .5) * .7; dd = d + np.array([0, s * .45, z]); o.append(place(g_, q + np.array([0, s * .003, z * .003]), dd, Z, rng.uniform(.9, 1.15) * (1 - .35 * abs(i / 20 - .4)))); e = q + nz(dd + d * .8 + rng.normal(0, .08, 3)) * awn * rng.uniform(.7, 1.1); o.append(sliver(q, e, .0004, (.2, 0, 1, .5), m))
    return uvfix(join(o))
def wheat(mats, n=110, h=(.75, .98), heads=True, green=False):
    def f(rng):
        o = []; T = [wheathead(rng) for _ in range(6)]; R = .26
        for i in range(n):
            x, y = rng.uniform(-R, R), (rng.integers(3) - 1) * .17 + rng.normal(0, .025); H = rng.uniform(*h); c = curve((x, y, 0), (rng.normal(0, .07), rng.normal(0, .07), 1), H, rng, 6, .035, (.12, .03, 0)); t = np.linspace(0, 1, 6); v = rng.random(); o.append(ph(cuv(tube(c, np.linspace(.0021, .0013, 6), 3, np.c_[t ** 1.3, 0 * t, .3 + .7 * t, 0 * t], 0, .12, cap=False), rng.integers(4)), v))
            if heads: o.append(ph(inst(T[rng.integers(6)], c[-1], c[-1] - c[-2] + (np.array([.10, 0, -.10]) + rng.normal(0, .11, 3) * [1, 1, .3]) * (0 if green else rng.uniform(.1, 2.2)), Z, rng.uniform(.85, 1.15), 1.), v))
            k = 2; P = np.array([at(c, s)[0] for s in rng.uniform(.2, .75, k)]); o.append(blades(rng, k, P, (.12, .26), (.006, .011), (.3, .8), (.8, 2.2), 4, 0, kink=.4 if not green else .1))
        return join(o), mats
    return f
g('wheat_ripe_a', 'crop wheat field ripe', 'ripe bearded wheat, three drill rows, tiles at 0.52 m')(wheat(['wheat'])); g('wheat_ripe_b', 'crop wheat field ripe', 'ripe wheat, thinner and wind bent')(wheat(['wheat'], 80, (.6, .9))); g('wheat_green', 'crop wheat field green', 'green wheat')(wheat(['grass_green'], 110, (.6, .8), True, True)); g('wheat_blown', 'crop wheat dust bowl failed', 'failed dust bowl wheat, knee high')(wheat(['grass_dry'], 45, (.2, .45)))
@g('wheat_stubble', 'crop wheat stubble field', 'cut stubble with straw')
def _w(rng):
    n = 150; o = [blades(rng, n, np.c_[rng.uniform(-.26, .26, n), (rng.integers(0, 3, n) - 1) * .17 + rng.normal(0, .02, n), np.zeros(n)], (.1, .19), (.003, .0045), (0, .25), (0, .1), 1, 0, prof=lambda t: np.ones_like(t)), blades(rng, 130, .33, (.1, .3), (.0025, .005), (1.35, 1.55), (-.1, .1), 2, 0)]; return join(o), ['wheat']
def corn(mats, h=2.3, dry=False):
    def f(rng):
        o = []; H = h * rng.uniform(.93, 1.05); c, s = stem(rng, (0, 0, -.03), H, .0115, .02, .03, 16, 0, 9); 
        for k in range(13): i = 1 + k; s.p[i * 10:(i + 1) * 10] = c[i] + (s.p[i * 10:(i + 1) * 10] - c[i]) * (1.22 if k % 1 == 0 else 1)
        o.append(cuv(s, 1)); a = rng.random() * 3; k = 13; P = np.array([at(c, .08 + .8 * i / k)[0] for i in range(k)]); az = a + np.arange(k) * np.pi + rng.normal(0, .25, k); ln = .45 + .45 * np.sin(np.pi * np.clip((np.arange(k) + 2) / (k + 2), 0, 1)); W = SH['blade']
        for i in range(k):
            if dry and i < 3 and rng.random() < .5: continue
            le = blades(rng, 1, P[i:i + 1], ln[i] * rng.uniform(.9, 1.1), .075 if not dry else .05, (.35, .6) if not dry else (.5, 1.), (1.2, 2.2) if not dry else (1.9, 2.9), 16, 0, az=az[i:i + 1], fold=.45, prof=lambda t: np.interp(t, [0, .1, .35, .75, 1], [.45, .85, 1, .6, .03])); t = np.repeat(np.linspace(0, 1, 17), 3); wv = np.sin(t * (26 if not dry else 38) + rng.random() * 6) * (.012 if not dry else .022) * np.sin(t * 3.14); e = np.tile([1, 0, -1], 17); le.p[:, 2] += wv * e; le.c[:, 0] = np.clip(P[i][2] / H * .6 + le.c[:, 0] * .4, 0, 1); le.a = (le.p, normals(le.p, le.f), *le.a[2:]); o.append(le); sh = tube([P[i] - Z * .16, P[i] - Z * .06, P[i] + Z * .012], [.0125, .0138, .0148], 9, (P[i][2] / H * .6, 0, .9, 0), 0, .12, cap=False); o.append(cuv(sh, 0))
        for i in ((6, 7) if rng.random() < .5 else (6,)):   # ears in their husks with silk
            d = np.array([math.cos(az[i]), math.sin(az[i]), 0]); b = P[i] + d * .015; e = d * (.35 if not dry else .55) + Z * (1 if not dry else -.2); cc = curve(b, e, .24, rng, 9, .02); r = np.interp(np.linspace(0, 1, 9), [0, .15, .4, .7, .92, 1], [.012, .026, .030, .025, .012, .006]); o.append(cuv(tube(cc, r, 12, (.6, .5, .9, 0), 0, .12, disp=lambda pp, an, vv, uu: np.sin(an * 6 + pp[:, 2:3] * 30) * .0015), 1)); o.append(xf(blades(rng, 26, .004, (.05, .11), (.0012, .002), (.0, .7), (.4, 1.6), 3, 1), frames(e[None] @ np.eye(3) * [1, 1, 1] + 1e-3, np.array([[0, 0, 1.]]))[0] @ np.array([[0, 0, 1.], [0, 1, 0], [-1, 0, 0]]), cc[-1])); o.append(blades(rng, 3, np.tile(b, (3, 1)), (.2, .28), .04, (.15, .4), (.1, .5), 5, 0, az=az[i] + rng.normal(0, .5, 3), fold=.5))
        t = c[-1]
        for i in range(11): u = curve(t - Z * rng.uniform(0, .1), (rng.normal(0, .35), rng.normal(0, .35), 1) if i else (0, 0, 1), rng.uniform(.16, .27), rng, 5, .06, (0, 0, -.4)); o.append(sliver(u[0], u[2], .0012, (.9, 0, 1, .4), 1)); o.append(sliver(u[2], u[4], .001, (1, 0, 1, .6), 1)); o += [inst(TS[rng.integers(3)], *at(u, j / 9), rng.normal(0, 1, 3), .011, 1.) for j in range(1, 9)]
        o.append(join([tube(curve((0, 0, .06 + .03 * (j % 2)), (math.cos(j), math.sin(j), -1.1), .11, rng, 4, .05), [.004, .003, .003, .002], 4, (0, 0, .5, 0), 0, .1, cap=False) for j in range(9)])); return join([uvfix(x) for x in o]), mats
    TS = [rhomb(.35, k) for k in range(3)]; return f
for _k in 'abc': g(f'corn_green_{_k}', 'crop corn field green', 'tasselled corn plant, 0.9 m rows, 0.3 m spacing')(corn(['corn', 'corn_dry'], dict(a=2.4, b=2.15, c=2.0)[_k]))
for _k in 'ab': g(f'corn_dry_{_k}', 'crop corn field dry autumn', 'dry corn stalk')(corn(['corn_dry', 'grass_dry'], dict(a=2.1, b=1.8)[_k], True))
def bollopen(rng):
    o = []; 
    for i in range(4):
        a = i * 1.57 + rng.normal(0, .15); d = np.array([math.cos(a), math.sin(a), 0]); x = ball(.017, 12, 2, (1, 1, 1.15), (.5, .5)); k = 1 + .22 * np.sin(x.p[:, 0] * 420 + i) * np.cos(x.p[:, 1] * 380) + .14 * np.sin(x.p[:, 2] * 520 + i); x.a = (x.p * k[:, None] + d * .0125 + Z * .018 + rng.normal(0, .001, 3), *x.a[1:]); x.a = (x.p, normals(x.p, x.f), *x.a[2:]); o.append(x)
        a += .78; d = np.array([math.cos(a), math.sin(a), 0]); s = np.array([-d[1], d[0], 0]); o.append(make([Z * 0 - s * .004, s * .004, d * .02 + s * .009 + Z * .004, d * .02 - s * .009 + Z * .004, d * .036 + Z * .022], [(0, 1, 2), (0, 2, 3), (3, 2, 4)], [(.6, .6), (.65, .6), (.68, .75), (.6, .75), (.64, .95)], (0, 0, .8, .2), 3))
    e_ = ball(.006, 6, 3, (1, 1, 1), (.02, .1)); e_.u[:, 0] += .6; o.append(e_); y = join(o); k = vm(y, 3); y.u[k, 1] = np.maximum(y.u[k, 1], .55); return y
def cotton(stage):
    def f(rng):
        H = rng.uniform(.85, 1.05); c, s = stem(rng, (0, 0, -.02), H, .008, .05, .05, 12, 0, 7); o = [s]; Lf = [leafmesh(SH['cotton'], (.12, .3, .5, .75), True, .12, .22, cell=k, W=1.1) for k in range(4)]; Lf += [xlobe(l) for l in Lf]; BO = [bollopen(rng) for _ in range(4)]; cp = ball(.013, 8, 1, (1, 1, 1.35), (.04, .3)); cp.u[:, 0] += .1; cp.u[:, 1] = .7
        for i in range(17):
            t = .1 + .88 * i / 17; q, d = at(c, t); a = i * 2.4; ln = .34 * math.sin(math.pi * (.18 + .75 * t)) + .05; b = curve(q, (math.cos(a), math.sin(a), .45), ln, rng, 6, .16, (0, 0, .15)); w = t * .6; o.append(tube(b, np.linspace(.0036, .0017, 6), 4, (w, .1, .8, 0), 0, .12))
            for j in range(9):
                e, dd = at(b, .15 + .1 * j); 
                if rng.random() < dict(green=.98, open=.55, picked=.08)[stage]: z = rng.random() * 6.28; k = nz(np.array([math.cos(z), math.sin(z), .35])); pe = e + k * rng.uniform(.04, .09); o.append(sliver(e, pe, .0013, (w, .1, 1, 0), 0)); o.append(inst(Lf[rng.integers(len(Lf))], pe, k * [1, 1, 0] - Z * rng.uniform(.1, .7), Z + rng.normal(0, .25, 3), rng.uniform(.07, .125), w))
                if j > 3 and rng.random() < dict(green=.25, open=.36, picked=.42)[stage]: u = nz(Z * rng.uniform(-.2, 1) + dd + rng.normal(0, .3, 3)); T = cp if stage == 'green' else BO[rng.integers(4)]; y = place(T, e, nz(np.cross(u, [.3, 1, .2])), u, rng.uniform(.95, 1.35)); y = y if stage != 'picked' or rng.random() < .12 else M(y.p, y.n, y.u, y.c, y.f[y.m == 3], y.m[y.m == 3]); y.c[:, 0] = w + .1; o.append(y)
        return join(o), ['young_red' if stage != 'green' else 'young_green', 'leaf_cotton', 'boll', 'berry']
    return f
def xlobe(l):
    o = [l] + [xf(M(l.p * [.72, .8, 1], *l.a[1:]), rotz(s * .95)) for s in (-1, 1)]; return join(o)
for _k in 'abc': g(f'cotton_open_{_k}', 'crop cotton field ripe', 'cotton with open bolls, 1 m rows')(cotton('open'))
g('cotton_green', 'crop cotton field green', 'leafy summer cotton')(cotton('green')); g('cotton_picked', 'crop cotton field bare', 'picked cotton stalk')(cotton('picked'))
# ---------- weeds and flowers ----------
def rosette(rng, Lf, n, L, m=1, up=(.2, 1.1), base=.01, ho=.3): 
    o = []
    for i in range(n): a = i * 2.4 + rng.normal(0, .2); d = np.array([math.cos(a), math.sin(a), rng.uniform(*up)]); o.append(inst(Lf[rng.integers(len(Lf))], d * [base, base, 0], d, Z, rng.uniform(*L), .1))
    return o
def lm(shape, W, m=1, rows=(.2, .45, .72), wave=0., curl=.18, fold=.2, rng=None): L = [leafmesh(SH.get(shape, PL), rows, True, fold, curl, wave, c, W=W, rng=rng) for c in range(4)]; [l.m.__setitem__(slice(None), m) for l in L]; return L
def daisy(rng, n=14, L=.03, W=.32, cell=2, cup=.2, disk=.008, pm=2, dm=3, dome=.7, tip=None, layers=1, dcell=.6):
    """Ray flower facing +x. Petal texture cell picks the colour."""
    P = leafmesh(lambda t: np.interp(t, [0, .15, .6, .9, 1], [.35, .6, 1, .75, .2]), (.4, .85), True, .12, .12, cell=cell, W=W); P.m[:] = pm; o = []; K = np.array([[0, 0, 1.], [0, 1, 0], [-1, 0, 0]])
    for l in range(layers):
        for i in range(n): a = (i + l * .5) / n * 6.283 + rng.normal(0, .06); o.append(place(P, (0, 0, .001 * l), (math.cos(a), math.sin(a), cup + rng.normal(0, .12) + l * .35), Z, L * rng.uniform(.88, 1.06) * (1 - .2 * l)))
    b = ball(disk, 10, dm, (1, 1, dome), (.15, .3)); b.p[:, 2] += disk * .2; b.u[:, 0] += dcell; b.u[:, 1] = .6 + b.u[:, 1]; k = 1 + .08 * np.sin(b.p[:, 0] * 2600) * np.sin(b.p[:, 1] * 2600); b.p[:] *= k[:, None]; o.append(b); x = join(o); return xf(x, np.array([[0, 0, 1.], [0, 1, 0], [-1, 0, 0]]))
def flowerclump(rng, nst, R, h, r, leaves, head, per=6, ls=(.04, .09), branch=0, hs=(.85, 1.15), sm_=0, droop=.2, lean=.15, top=.85):
    o = []; Hd = [head(rng) for _ in range(5)]
    for i in range(nst):
        a = rng.random() * 6.28; q = R * math.sqrt(rng.random()); c, s = stem(rng, (math.cos(a) * q, math.sin(a) * q, -.01), rng.uniform(*h), r, .08, lean, 8, sm_, 5); v = rng.random(); y = [cuv(s, 0)]; 
        for j in range(int(per * 1.8)): t = .03 + top * (j + rng.random()) / (per * 1.8); p, d = at(c, t); z = j * 2.4 + a; y.append(inst(leaves[rng.integers(len(leaves))], p, d * .5 + np.array([math.cos(z), math.sin(z), 0]) - Z * rng.uniform(-.1, droop), Z + rng.normal(0, .2, 3), rng.uniform(*ls) * (1.2 - .6 * t), t))
        tips_ = [(c[-1], c[-1] - c[-2])]
        for j in range(branch): p, d = at(c, .45 + .45 * j / branch); z = j * 2.4 + a; b = curve(p, d + np.array([math.cos(z), math.sin(z), 0]) * .9, h[0] * rng.uniform(.2, .4), rng, 5, .08, (0, 0, .5)); y.append(cuv(tube(b, np.linspace(r * .6, r * .4, 5), 4, (.7, 0, 1, 0), sm_, .12, cap=False), 0)); tips_.append((b[-1], b[-1] - b[-2])); y += [inst(leaves[rng.integers(len(leaves))], at(b, (q_ + .5) / 6)[0], nz(b[-1] - b[0]) * .6 + nz(rng.normal(0, 1, 3) * [1, 1, .3]), Z + rng.normal(0, .3, 3), rng.uniform(*ls) * .6, .8) for q_ in range(6)]
        for p, d in tips_: y.append(inst(Hd[rng.integers(5)], p, nz(d) + rng.normal(0, .25, 3), Z + .01, rng.uniform(*hs), 1.))
        o.append(ph(join(y), v))
    return o
FM = ['grass_green', 'leaf_broad', 'petal', 'berry']
def spike(rng, L=.1, n=40, sl=.012, cell=0, m=2, top=None):
    """Lupine and paintbrush style spike of cupped petals along +x."""
    P = leafmesh(PL, (.5,), True, .5, -.35, cell=cell, W=.75); P.m[:] = m; o = [sliver((0, 0, 0), (L, 0, 0), .002)]; Q = None
    if top is not None: Q = leafmesh(PL, (.5,), True, .5, -.35, cell=top, W=.75); Q.m[:] = m
    for i in range(n): t = i / n; a = i * 2.4; o.append(place(Q if Q is not None and t > .82 else P, (L * t, 0, 0), (.35 + t * .8, math.cos(a), math.sin(a)), (1, 0, 0), sl * (1.15 - .6 * t) * rng.uniform(.85, 1.15)))
    return join(o)
def palmate(n=6, W=.26):
    L = kite(W, 0, .6, .25, .1); return join([M(L.p @ rotz(a).T + [0, 0, 0], L.n @ rotz(a).T, L.u, L.c, L.f, L.m) for a in np.linspace(-1.9, 1.9, n)])
g('bluebonnet', 'flower wildflower roadside spring clump', 'Texas bluebonnets')(lambda rng: (join(flowerclump(rng, 26, .2, (.16, .32), .0022, [palmate()], lambda r: spike(r, .085, 44, .013, 0, 2, 3), 6, (.03, .045))), FM))
g('paintbrush', 'flower wildflower roadside spring clump', 'Indian paintbrush')(lambda rng: (join(flowerclump(rng, 20, .15, (.18, .34), .002, lm('plain', .22, rows=(.5,)), lambda r: spike(r, .065, 40, .022, 1), 8, (.03, .05))), FM))
g('blackeyed_susan', 'flower wildflower meadow summer clump', 'black-eyed Susans')(lambda rng: (join(flowerclump(rng, 14, .16, (.35, .62), .0022, lm('plain', .28), lambda r: daisy(r, 13, .03, .34, 2, -.05, .009, dome=.95, dcell=.55), 7, (.05, .09), 1)), FM))
g('oxeye_daisy', 'flower wildflower meadow summer clump', 'white daisies')(lambda rng: (join(flowerclump(rng, 16, .15, (.3, .5), .0018, lm('plain', .2), lambda r: daisy(r, 20, .022, .24, 3, .05, .0075, dcell=.3), 6, (.03, .06), 0)), FM))
g('indian_blanket', 'flower wildflower roadside summer clump', 'red and gold blanket flower')(lambda rng: (join(flowerclump(rng, 18, .18, (.22, .42), .0018, lm('plain', .2), lambda r: join([daisy(r, 12, .027, .45, 2, .05, .009, dcell=.55), M(*[(lambda y: (y.p * [1, .66, .66] + [.0012, 0, 0], y.n, y.u, y.c, y.f, y.m))(daisy(r, 12, .027, .45, 1, .05, .009, dcell=.55))][0])]), 6, (.03, .06), 0)), FM))
g('sunflower_wild', 'flower weed roadside field summer tall', 'wild sunflowers, 1.8 m, many small heads')(lambda rng: (join(flowerclump(rng, 3, .1, (1.5, 1.95), .009, lm('cottonwood', .85, wave=.01, rng=rng), lambda r: daisy(r, 18, .045, .26, 2, .1, .017, dcell=.55), 16, (.11, .2), 7, (.8, 1.25), droop=.6)), FM))
def sunflower_big(rng):
    c, s = stem(rng, (0, 0, -.02), 1.9, .015, .02, .04, 14, 0, 9); L = lm('cottonwood', .9, wave=.012, rng=rng, rows=(.1, .3, .55, .8)); o = [cuv(s, 0)]
    for j in range(15): p, d = at(c, .12 + .8 * j / 15); z = j * 2.4; k = np.array([math.cos(z), math.sin(z), .5]); e = p + k * .12; o.append(cuv(tube([p, (p + e) / 2 + Z * .01, e], [.004, .003, .003], 4, (j / 18, 0, 1, 0), 0, .1, cap=False), 0)); o.append(inst(L[rng.integers(4)], e, k * [1, 1, 0] - Z * rng.uniform(.2, .8), Z, rng.uniform(.2, .3) * (1.15 - .5 * j / 15), j / 16))
    h = daisy(rng, 26, .085, .27, 2, .15, .075, dome=.3, layers=2, dcell=.55); o.append(inst(h, c[-1] + [.02, 0, .01], (.9, -.2, -.15), Z, 1., 1.)); return join(o), FM
g('sunflower_garden', 'flower crop garden summer tall', 'single giant sunflower')(sunflower_big)
g('hollyhock', 'flower garden town summer tall', 'hollyhocks against a wall')(lambda rng: (join(flowerclump(rng, 4, .16, (1.3, 1.8), .007, lm('leaf_cotton', 1.05, rows=(.15, .4, .7)), lambda r: spike(r, .1, 14, .02, 0), 12, (.09, .17), 0, droop=.5, top=.5, lean=.03) + holly(rng)), ['grass_green', 'leaf_broad', 'petal2', 'berry']))
def holly(rng):
    o = []; F = [daisy(rng, 5, .042, 1.15, k, .5, .006, layers=1, dcell=.3) for k in (0, 1, 1)]
    for i in range(4):
        a = i * 1.57; b = np.array([math.cos(a) * .1, math.sin(a) * .1, 0]); c, s = stem(rng, b, 1.6, .007, .04, .06, 9, 0, 5); o.append(cuv(s, 0)); f = F[rng.integers(3)]
        for j in range(13): p, d = at(c, .42 + .55 * j / 13); z = j * 2.4; k = np.array([math.cos(z), math.sin(z), .3]); o.append(inst(f, p + k * .02, k, Z, 1.1 - .6 * j / 13, .8))
    return o
def weed(name, tags, notes, *a, mats=FM, **k): g(name, tags, notes)(lambda rng: (join(flowerclump(rng, *a, **k)), mats))
weed('weed_ragweed', 'weed ditch vacant lot tall', 'giant ragweed', 5, .16, (.9, 1.5), .006, lm('post_oak', .8, wave=.01, rng=np.random.default_rng(1)), lambda r: seedhead(r, .14, 60, .006, 2, .5, 0), 18, (.09, .17), 6, droop=.5)
weed('weed_pigweed', 'weed field farmyard', 'pigweed with bristly heads', 4, .12, (.6, 1.1), .006, lm('plain', .5), lambda r: seedhead(r, .12, 110, .007, 1, 1., 0), 20, (.06, .12), 5, droop=.4)
weed('weed_dock', 'weed ditch wet', 'curly dock gone to rust coloured seed', 3, .06, (.6, .95), .005, lm('plain', .24, wave=.02, rng=np.random.default_rng(2)), lambda r: seedhead(r, .3, 420, .0085, (3, 0), .55, 3, 16), 9, (.12, .26), 3, droop=.3, top=.45)
weed('weed_milkweed', 'weed field roadside', 'milkweed', 5, .1, (.5, .8), .0045, lm('plain', .42, fold=.3), lambda r: xf(spike(r, .022, 70, .02, 1), None, (-.01, 0, 0)), 14, (.08, .14), 0, mats=['grass_green', 'leaf_broad', 'petal2', 'berry'])
weed('weed_thistle', 'weed pasture', 'bull thistle', 3, .08, (.6, 1.1), .0055, lm('post_oak', .55, wave=.03, fold=.5, rng=np.random.default_rng(3)), lambda r: join([daisy(r, 34, .02, .08, 1, 2.2, .013, dome=1.3, dcell=.05), daisy(r, 26, .012, .1, 3, 4., .010, dome=1, dcell=.05)]), 14, (.09, .19), 4, mats=['grass_green', 'leaf_broad', 'petal2', 'berry'])
def cone_f(rng): return None
@g('weed_dead_stalks', 'weed winter dry field vacant lot', 'last year\'s dead weed stalks')
def _wd(rng): return join(flowerclump(rng, 11, .22, (.5, 1.2), .0032, [xf(l, None) for l in lm('plain', .3, 0, wave=.05, curl=.6, rng=rng)], lambda r: seedhead(r, .1, 40, .009, 2, .8, 0), 6, (.05, .1), 6, droop=1.6, lean=.25)), ['grass_dry']
def vine(rng, R, n, L, leaf, m=1, th=0, lift=.3, r=.003, sp=.07, thorn=True, berry=0):
    o = []
    for i in range(n):
        a = rng.random() * 6.28; q = R * rng.random(); c = curve((math.cos(a) * q, math.sin(a) * q, 0), (rng.normal(0, .7), rng.normal(0, .7), 1), L * rng.uniform(.6, 1.2), rng, 16, .12, (rng.normal(0, 1), rng.normal(0, 1), -2.6)); c[:, 2] = np.abs(c[:, 2]) * lift / .3 * .6 + .01; t = np.linspace(0, 1, 16); v = rng.random(); y = [tube(c, r * (1 - .6 * t), 5, np.c_[t * .8, 0 * t, .5 + .5 * t, 0 * t], 0, .12)]; k = int(L / sp)
        for j in range(k):
            p, d = at(c, .1 + .9 * j / k); z = rng.random() * 6.28; u = np.array([math.cos(z), math.sin(z), rng.uniform(.1, 1)]); y.append(inst(leaf[rng.integers(len(leaf))], p, u, Z + rng.normal(0, .3, 3), rng.uniform(.8, 1.2), j / k))
            if thorn: [y.append(sliver(q2, q2 + nz(rng.normal(0, 1, 3)) * .008, .0012)) for q2 in (at(c, rng.random())[0] for _ in range(2))]
            if berry and rng.random() < berry: b = join([xf(ball(.0032, 5, 3, (1, 1, 1), (.1, .2)), None, w) for w in nz(rng.normal(0, 1, (16, 3))) * .0055]); b.u[:, 0] += rng.choice([.55, .55, .05]); b.u[:, 1] = .7; y.append(inst(b, p + u * .03, Z, u, 1.2, j / k))
        o.append(ph(join(y), v))
    return o
def trifol(L, k=3, s=.06): return [join([sliver((0, 0, 0), (.02, 0, 0), .0008)] + [xf(M(l.p * s, *l.a[1:]), rotz(a), (.02 - .006 * (a != 0), 0, 0)) for a in ((0, 1.1, -1.1) if k == 3 else (0, .7, -.7, 1.5, -1.5))]) for l in L]
g('bramble_a', 'shrub thicket hedge fruit', 'blackberry thicket with fruit')(lambda rng: (join(vine(rng, .45, 44, 1.4, trifol(lm('plain', .62), 3, .075), berry=.1, lift=.42, sp=.045)), ['young_red', 'leaf_broad', 'petal', 'berry']))
g('bramble_b', 'shrub thicket hedge', 'low trailing brambles')(lambda rng: (join(vine(rng, .7, 34, 1.3, trifol(lm('plain', .62), 3, .075), lift=.2, sp=.045)), ['young_red', 'leaf_broad', 'petal', 'berry']))
g('ivy_ground', 'vine ground cover shade wood', 'poison ivy and creeper on the ground')(lambda rng: (join(vine(rng, .7, 40, .9, trifol(lm('plain', .7), 3, .07), lift=.09, thorn=False)), ['young_red', 'leaf_broad']))
@g('vine_wall', 'vine wall building overgrown', 'creeper climbing a wall in the XZ plane, 2.4 m wide, leaves toward -Y')
def _vw(rng):
    o = []; L = lm('cotton', 1.0)
    for i in range(9):
        c = curve((rng.normal(0, .35), -.012, 0), (rng.normal(0, .5), 0, 1), rng.uniform(1.8, 3.4), rng, 26, .22, (0, 0, .5)); c[:, 1] = -.012; o.append(tube(c, np.linspace(.009, .002, 26), 5, (.02, .3, .8, 0), 0, .12)); tw = [c]
        for j in range(12): p, d = at(c, rng.uniform(.1, .95)); b = curve(p, (rng.choice([-1, 1]), 0, rng.uniform(.0, .9)), rng.uniform(.3, .9), rng, 9, .2); b[:, 1] = -.01; o.append(tube(b, np.linspace(.004, .0014, 9), 3, (.05, .3, .8, 0), 0, .12)); tw.append(b)
        for b in tw:
            for t in np.arange(0, 1, .045 / max(np.linalg.norm(np.diff(b, axis=0), axis=1).sum(), .2)): p, d = at(b, t); o.append(inst(L[rng.integers(4)], p + [rng.normal(0, .02), -rng.uniform(.015, .06), 0], (rng.normal(0, .5), -.25, -1), (rng.normal(0, .3), -1, .5), rng.uniform(.05, .11), .15))
    return join(o), ['young_dark', 'leaf_cotton']
# ---------- ferns, palms, water plants ----------
def frond(rng, L=.6, pairs=26, W=.2, bend=-1.6, m=0, two=False):
    c = curve((0, 0, 0), (1, 0, 0), L, rng, 12, .02, (0, 0, bend)); o = [cuv(tube(c, np.linspace(.0024, .0007, 12), 4, np.c_[np.linspace(0, 1, 12), np.zeros(12), np.ones(12), np.linspace(0, .4, 12)], m, .1, cap=False), 0)]; K = [dia(.24, k, .3, .1, .2) for k in range(4)]; [k.m.__setitem__(slice(None), m) for k in K]; cell = rng.integers(3)
    if two: Kp = [join([place(K[k], (t, 0, -.25 * t * t), (.5, s, -.1), Z, .24 * (1 - t) + .05) for t in np.linspace(.04, .96, 11) for s in (-1, 1)]) for k in range(4)]
    for i in range(pairs):
        t = .14 + .85 * i / pairs; p, d = at(c, t); w = W * math.sin(math.pi * min(1, (.10 + .9 * i / pairs))) ** .8 + .008
        for s in (-1, 1): y = place((Kp if two else K)[cell if rng.random() < .9 else 3], p, d * .35 + np.array([0, s, 0]) - Z * .12, Z, w * rng.uniform(.92, 1.06)); y.c[:, 0] = t; y.c[:, 3] = t; o.append(y)
    return uvfix(join(o))
def fern(n, L, W, pairs, two, up):
    def f(rng):
        F = [frond(rng, L, pairs, W, -1.5 - .5 * rng.random(), 0, two) for _ in range(4)]; o = []
        for i in range(n): a = i * 2.4 + rng.normal(0, .2); y = inst(F[rng.integers(4)], (math.cos(a) * .02, math.sin(a) * .02, 0), (math.cos(a), math.sin(a), rng.uniform(*up)), Z, rng.uniform(.6, 1.1)); o.append(ph(y, rng.random()))
        return join(o), ['fern']
    return f
g('fern_sword', 'fern forest shade bayou', 'sword fern')(fern(22, .7, .075, 34, False, (.7, 2.2))); g('fern_lady', 'fern forest shade bayou', 'lacy lady fern')(fern(15, .75, .16, 20, True, (.8, 2.4))); g('fern_small', 'fern forest shade rock', 'young fern')(fern(9, .32, .05, 18, False, (.6, 1.8)))
@g('palmetto', 'shrub palm swamp bayou', 'dwarf palmetto')
def _pal(rng):
    o = []; t = np.linspace(0, 1, 5)
    for i in range(13):
        a = i * 2.4; el = rng.uniform(.8, 2.6); c = curve((0, 0, 0), (math.cos(a), math.sin(a), el), rng.uniform(.5, .95), rng, 7, .03, (0, 0, -.5)); o.append(cuv(tube(c, np.linspace(.008, .005, 7), 5, np.c_[np.linspace(0, .5, 7), np.zeros(7), np.ones(7), np.zeros(7)], 0, .1), 0)); d = nz(c[-1] - c[-2]); d = nz(d * [1, 1, .45]); v = rng.random(); n = 26; sd = nz(np.cross(Z, d)); u = np.cross(d, sd)
        for j in range(n): q = (j / (n - 1) - .5) * 3.9; dd = d * math.cos(q) + sd * math.sin(q); L = rng.uniform(.42, .5) * (1 - .12 * abs(q)); b = curve(c[-1], dd + u * .22, L, rng, 5, .015, (0, 0, -.55 - .4 * rng.random())); w = np.interp(t, [0, .4, .75, 1], [.002, .013, .009, .0005]); s = nz(np.cross(np.gradient(b, axis=0), u)); hu = (j % 2 - .5) * .004; P = np.concatenate([b - s * w[:, None], b + u * .007 * np.sin(t * 3.1)[:, None], b + s * w[:, None]]); F = [(k + a_, k + a_ + 5, k + a_ + 6, k + a_ + 1) for k in range(4) for a_ in (0, 5)]; cu = ((i % 3) + .5) / 4; o.append(ph(make(P, F, np.c_[np.repeat([cu - .1, cu, cu + .1], 5), np.tile(.52 + .46 * t, 3)], np.c_[np.tile(.5 + .5 * t, 3), np.zeros(15), np.ones(15), np.tile(t, 3)], 0), v))
    return join(o), ['corn']
def spiky(n, L, W, mm, up, dead=0, stalk=False):
    def f(rng):
        t = lambda t: np.interp(t, [0, .1, .6, 1], [.9, 1, .7, .03]); o = [blades(rng, n, .05, L, W, up, (0, .35), 5, 0, out=1., fold=.5, prof=t)]
        if dead: o.append(blades(rng, dead, .05, L, W, (1.5, 2.0), (0, .5), 5, 1, out=1., fold=.5, prof=t))
        if stalk:
            c, s = stem(rng, (0, 0, 0), 1.7, .013, .03, .05, 9, 0, 7); o.append(cuv(s, 1)); F = daisy(rng, 6, .035, .7, 3, 1.4, .006, dcell=.3); F.m[:] = 2
            for i in range(60): p, d = at(c, .42 + .56 * i / 60); a = i * 2.4; k = np.array([math.cos(a), math.sin(a), 0]); q = p + k * .05 * (1.3 - i / 60); o.append(sliver(p, q, .001)); o.append(inst(F, q, k * .5 - Z, k, 1., 1.))
        return join(o), mm
    return f
g('yucca', 'shrub desert plains dry', 'soapweed yucca')(spiky(120, (.35, .62), (.014, .024), ['leaf_sage', 'grass_dry'], (.05, 1.45), 45)); g('yucca_bloom', 'shrub desert plains dry flower', 'yucca with flower stalk')(spiky(110, (.35, .6), (.014, .024), ['leaf_sage', 'grass_dry', 'petal'], (.05, 1.45), 35, True))
@g('prickly_pear', 'cactus desert plains dry', 'prickly pear with fruit')
def _pp(rng):
    pad = ball(.11, 22, 0, (1, .16, 1.3), (1, 1)); pad.p[:, 2] += .135; pad.u[:, 0] = (.5 + pad.p[:, 0] / .24 * .8) / 4; pad.u[:, 1] = .52 + .45 * np.clip(pad.p[:, 2] / .29, 0, 1); sp = []
    for i in range(70): z = rng.uniform(.03, .26); x = rng.uniform(-1, 1) * .105 * math.sin(math.pi * np.clip(z / .28, .05, .97)) ** .6; s = rng.choice([-1, 1]); y = s * .017 * math.sqrt(max(0, 1 - (x / .112) ** 2 - ((z - .14) / .15) ** 2)); p = np.array([x, y, z]); [sp.append(sliver(p, p + nz([rng.normal(0, .6), s, rng.normal(.2, .5)]) * rng.uniform(.015, .035), .0007, m=1)) for _ in range(3)]
    pad = join([pad] + sp); o = []; todo = [((rng.normal(0, .15), rng.normal(0, .15), -.03), nz([rng.normal(0, .4), rng.normal(0, .4), 1]), 1.15, 0) for _ in range(5)]
    while todo:
        p, d, s, lv = todo.pop(); y = nz(np.cross(d, rng.normal(0, 1, 3))); R = np.stack([np.cross(y, d), y, d], -1); q = xf(pad, R, p, s); q.u[:, 0] = np.where(vm(q, 0), (q.u[:, 0] + rng.integers(3) / 4) % 1, q.u[:, 0]); q.c[:, 0] = 0; o.append(q)
        for k in range(rng.integers(1, 4) if lv < 3 else 0): a = rng.uniform(-1.1, 1.1); e = np.asarray(p) + R @ np.array([math.sin(a) * .1, 0, .14 + math.cos(a) * .13]) * s; todo.append((e, nz(R @ np.array([math.sin(a) * 1.1, rng.normal(0, .5), math.cos(a)]) + Z * .3), s * rng.uniform(.75, .95), lv + 1))
        if lv > 1:
            for a in (-.5, 0, .5): f_ = ball(.014, 8, 2, (1, 1, 1.7), (.1, .3)); f_.u[:, 1] += .55; f_.u[:, 0] += .05; o.append(xf(f_, R, np.asarray(p) + R @ np.array([math.sin(a) * .1, 0, .155 + math.cos(a) * .125]) * s))
    return join(o), ['cactus', 'grass_dry', 'berry']
@g('cattail', 'water reed marsh pond', 'cattail stand')
def _ct(rng):
    o = [blades(rng, 150, .35, (1.1, 1.9), (.011, .018), (.0, .16), (.05, .7), 7, 0, fold=.25, kink=.12, prof=lambda t: np.interp(t, [0, .7, 1], [1, .9, .05])), blades(rng, 45, .38, (.7, 1.4), (.01, .016), (.1, .5), (.4, 1.8), 6, 1, kink=.6)]
    for i in range(16):
        a = rng.random() * 6.28; q = .3 * math.sqrt(rng.random()); c, s = stem(rng, (math.cos(a) * q, math.sin(a) * q, 0), rng.uniform(1.4, 1.95), .0045, .015, .05, 8, 0, 5); o.append(cuv(s, 0)); d = nz(c[-1] - c[-2]); h = rng.uniform(.13, .19); z = np.linspace(0, 1, 9)[:, None]; r = np.array([.004, .010, .0125, .013, .013, .013, .0125, .010, .003]); y = tube(c[-1] + d * h * z, r, 11, (1, .3, 1, .0), 2, .2, disp=(lambda P, A, v, u: rng.normal(0, .0012, u.shape) * np.array([0] + [1] * 7 + [0])[:, None])) if rng.random() < .75 else fluff(rng, c[-1], d, h); y.u[:] = np.c_[.55 + .15 * (y.u[:, 0] % 1), .6 + .3 * (y.u[:, 1] % 1)]; o.append(y); o.append(sliver(c[-1] + d * h, c[-1] + d * (h + .13), .0025, (1, .3, 1, .3), 1))
    return join(o), ['grass_green', 'grass_dry', 'berry']
def fluff(rng, p, d, h): z = np.linspace(0, 1, 14)[:, None]; r = np.interp(z[:, 0], [0, .1, .5, .9, 1], [.004, .02, .026, .019, .003]) * rng.uniform(.6, 1.2, 14); return tube(p + d * h * z, r, 13, (1, .3, 1, .2), 2, .2, disp=lambda P, A, v, u: rng.normal(0, .003, u.shape))
@g('reeds', 'water reed river bank', 'tall reeds with plumes')
def _rd(rng):
    o = []; T = [seedhead(rng, .28, 90, .013, (0, 1), .7, 1, 15) for _ in range(4)]
    for i in range(46):
        a = rng.random() * 6.28; q = .4 * math.sqrt(rng.random()); c, s = stem(rng, (math.cos(a) * q, math.sin(a) * q, 0), rng.uniform(1.6, 2.7), .005, .012, .07, 9, 0, 4); v = rng.random(); o.append(ph(cuv(s, 0), v)); k = 7; P = np.array([at(c, .2 + .75 * j / k)[0] for j in range(k)]); o.append(blades(rng, k, P, (.25, .5), (.014, .024), (.4, .8), (.3, 1.3), 5, 0, az=(np.arange(k) % 2) * np.pi + v * 6, fold=.3)); rng.random() < .6 and o.append(ph(inst(T[rng.integers(4)], c[-1], c[-1] - c[-2] + rng.normal(0, .15, 3), Z, 1, 1.), v))
    return join(o), ['grass_green', 'grass_dry']
@g('lily_pads', 'water plant pond bayou', 'water lilies floating at z 0, 2.4 m patch')
def _lp(rng):
    o = []; P = []
    for i in range(400):
        r = rng.uniform(.09, .19); p = rng.uniform(-1.15, 1.15, 2)
        if np.hypot(*p) > 1.15 or any(np.hypot(*(p - q)) < (r + s) * .8 for q, s in P): continue
        P.append((p, r)); n = 26; g_ = .22; a = np.linspace(g_, 6.283 - g_, n); z0 = rng.random() * 6.28; cu = (rng.integers(4) + .5) / 4; rr = np.array([.02, .35, .7, .93, 1]); up = rng.random() < .12; V = np.concatenate([np.c_[np.cos(a + z0) * r * k * (1 + .02 * np.sin(a * 7)), np.sin(a + z0) * r * k, np.full(n, .006 + (.03 if k == 1 else 0) * (rng.random() if not up else 2.2)) + .003 * np.sin(a * 5 + i)] for k in rr]) + [*p, 0]; F = [(j * n + i_, (j + 1) * n + i_, (j + 1) * n + i_ + 1, j * n + i_ + 1) for j in range(4) for i_ in range(n - 1)]; o.append(make(V, F, np.concatenate([np.c_[cu + np.cos(a) * .105 * k, .75 + np.sin(a) * .22 * k] for k in rr]), (0, rng.random(), 1, .1), 0))
    F1 = [daisy(rng, 12, .055, .38, 3, .5, .012, layers=3, dcell=.3) for _ in range(2)]
    for q, s in P[::9]: a = rng.random() * 6; o.append(inst(F1[0], (q[0] + s, q[1], .03), (.1, .1, 1), (1, 0, 0), rng.uniform(.8, 1.2), 0.))
    return join(o), ['leaf_broad', 'leaf_broad', 'petal', 'berry']
g('cypress_knees', 'root swamp water bayou', 'group of cypress knees')(lambda rng: (join([xf(knee(rng, h), rotz(rng.random() * 6), (rng.normal(0, .55), rng.normal(0, .4), 0)) for h in (.95, .7, .55, .45, .4, .3, .25, .2, .15)]), ['bark_cypress']))
# ---------- shrubs ----------
def shrub(rng, H, W, ns, natt, T, count, r=.018, young_='young_grey', mats=None, rt=.0025, sway=.3, zlo=.12, shape=None, rm=.006, up=.4, dens=.16, k=.13, sc=(.85, 1.2), mid=.5):
    tr = []; 
    for i in range(ns): a = i / ns * 6.283 + rng.normal(0, .4); d = np.array([math.cos(a), math.sin(a), 0]); tr.append((curve(d * W * .1 - Z * .05, d * rng.uniform(.2, sway * 2) + Z, H * .55, rng, 7, .14), -1 if i == 0 else 0))
    A = shape(rng, natt) if shape else crown(rng, natt, (0, 0, H * mid), (W, W, H * (.98 - mid)), 26, dens, .5, lambda p: p[:, 2] > H * zlo, low=-.4); pos, par = tree(rng, tr, A, k * .9, 1.5, k * 1.3, (0, 0, .1), .4); S = finish(pos, par, rt, r, 2.1, 1, .04, 2, rng, .05); w = skin(S, .012, .4, None, 0, None, 9., mats=(0, 0)); f, q = foliate(rng, S, T, rm, count, sc, .5, up, side=.8, zmin=.09); return join([w, f])
def sp_small(rng, W=.45, ls=(.02, .038), n=22, L=.16, m=8): Lf = [dia(W * 1.25, c, .5, .14, .1) for c in range(4)]; return [spray(rng, Lf, L, n + 4, ls, tilt=.6, sub=3, r=.0012, cluster=1.1, lite=True) for _ in range(m)]
g('shrub_yaupon', 'shrub evergreen woods berries', 'yaupon holly with red berries')(lambda rng: (withberries(rng, shrub(rng, 2.3, 1.1, 6, 1000, sp_small(rng), 1900, mid=.46), 260), ['young_grey', 'leaf_small', 'berry']))
def withberries(rng, x, n): L = x.p[np.unique(x.f[x.m == 1])]; return join([x, berries(rng, n, L[rng.choice(len(L), n)])])
def berries(rng, n, P, cell=0): b = ball(.0042, 6, 2, (1, 1, 1), (.1, .2)); b.u[:, 0] += cell / 4 + .05; b.u[:, 1] += .6; i = np.repeat(np.arange(n), 4); return scatter([b], np.zeros(len(i), int), np.tile(np.eye(3), (len(i), 1, 1)), P[i] + rng.normal(0, .012, (len(i), 3)), rng.uniform(.8, 1.2, len(i)), np.full(len(i), .6), rng.random(len(i)))
g('shrub_plum', 'shrub thicket plains fence', 'wild plum thicket')(lambda rng: (shrub(rng, 1.9, 1.5, 10, 1000, [spray(rng, [dia(.5, c, .45) for c in range(4)] + [fan(SH['peach'], .45, c) for c in range(4)], .2, 16, (.035, .06), sub=2, r=.0016, lite=True) for _ in range(8)], 1300, .02), ['young_dark', 'leaf_broad']))
g('shrub_sage_a', 'shrub sagebrush desert plains dust bowl', 'sand sagebrush')(lambda rng: (shrub(rng, .9, .65, 9, 700, sage(rng), 1500, .014, mid=.28, zlo=.03, sway=.7, rt=.0016, k=.08, rm=.005), ['young_grey', 'leaf_sage'])); g('shrub_sage_b', 'shrub sagebrush desert plains dust bowl', 'small sagebrush')(lambda rng: (shrub(rng, .55, .5, 7, 450, sage(rng), 800, .01, mid=.28, zlo=.03, sway=.7, rt=.0014, k=.07, rm=.005), ['young_grey', 'leaf_sage']))
def sage(rng): L = [rhomb(.14, c) for c in range(4)]; return [spray(rng, L, .13, 34, (.022, .04), (15, 50), 0, .8, 3, r=.001, cluster=1., lite=True) for _ in range(8)]
def box(rng, n, sz=(.5, .3, .9)): P = rng.uniform(-1, 1, (n, 3)); ax = rng.integers(0, 3, n); P[np.arange(n), ax] = np.sign(P[np.arange(n), ax]) * rng.uniform(.78, .97, n); P[:, 2] = np.abs(P[:, 2]) if True else 0; return P * [sz[0], sz[1], sz[2]] * [1, 1, 1] + rng.normal(0, .012, (n, 3))
g('hedge_box_1m', 'shrub hedge garden town mansion module', 'clipped hedge, 1 m module along X, 0.9 m high')(lambda rng: (shrub(rng, .8, .4, 9, 1900, sp_small(rng, .5, (.017, .028), 24, .1), 2300, .014, shape=box, k=.075, rt=.0015, up=.15, rm=.005), ['young_grey', 'leaf_small']))
def rosebush(rng):
    T = [on_twig(rng, [compound(rng, [fan(PL, .6, c) for c in range(4)], .09, 2, .038)], .16, 5, r=.0018) for _ in range(6)]; x = shrub(rng, 1.15, .6, 7, 420, T_(T) if False else T, 480, .011, rt=.002, rm=.006, mid=.42, zlo=.1); F = []
    for k in range(3): F.append(join([daisy(rng, 6 + l, .036 - .006 * l, .95, 0, .1 + .75 * l, .004, dcell=.05) for l in range(4)]))
    o = [x]; a = nz(rng.normal(0, 1, (30, 3)) * [1, 1, .7] + [0, 0, .5])
    for d in a: o.append(inst(F[rng.integers(3)], d * [.6, .6, .5] + [0, 0, .66], d + Z * .4, (.1, .2, .9), rng.uniform(.6, 1.1), .8))
    return join(o), ['young_green', 'leaf_broad', 'petal2', 'berry']
g('rose_bush', 'shrub flower garden town', 'garden rose in bloom')(rosebush)
g('shrub_dead', 'shrub dead dust bowl winter bare', 'bare dead bush')(lambda rng: (shrub(rng, 1.2, .8, 9, 2600, [M()], 1, .016, rt=.0012, k=.055, mid=.42), ['wood_grey']))
@g('shrub_sumac', 'shrub roadside autumn red', 'sumac with rust red seed heads')
def _su(rng):
    Lf = [dia(.3, c, .35, .1, .2) for c in range(4)]; cm = [compound(rng, Lf, .4, 9, .095, 70, lite=True) for _ in range(5)]; o = []
    for i in range(9):
        a = i * 2.4; q = .12 * math.sqrt(i); c = curve((math.cos(a) * q, math.sin(a) * q, -.02), (math.cos(a) * .4, math.sin(a) * .4, 1), rng.uniform(1.2, 2.1), rng, 9, .1); o.append(tube(c, np.linspace(.014, .007, 9), 7, np.c_[np.linspace(0, .7, 9), np.full(9, i / 9), np.ones(9), np.zeros(9)], 0, .12)); v = i / 9
        for j in range(11): p, d = at(c, .5 + .5 * j / 11); z = j * 2.4; o.append(ph(inst(cm[rng.integers(5)], p, (math.cos(z), math.sin(z), .5 + .4 * j / 11), Z, rng.uniform(.8, 1.1), .6), v))
        s = seedhead(rng, .17, 230, .008, 0, .9, 2, 14); s.m[:] = 2; o.append(inst(s, c[-1], Z + (c[-1] - c[-2]), (1, 0, .1), 1., 1.))
    return join(o), ['young_red', 'leaf_pecan', 'berry']
def tumble(rng, R=.38, squash=.85):
    """Dry Russian thistle: springy stems that curve into a ball."""
    o = []; n0 = 30
    def go(p, d, L, r, lv, c0):
        k = 7 if lv < 2 else 4; c = curve(p, d, L, rng, k, .10, c0 * (2.2 if lv == 0 else 1.2)); t = np.linspace(0, 1, k); o.append(cuv(tube(c, r * (1 - .45 * t), 5 if lv == 0 else 3, (.0, rng.random(), .8, .1 * lv), 0, .1, cap=False), rng.integers(3)))
        if lv < 3:
            for j in range((9, 7, 5)[lv]): q, dd = at(c, .18 + .82 * j / (9, 7, 5)[lv]); w = nz(q - [0, 0, R * .8]); go(q, dd * .8 + nz(rng.normal(0, 1, 3)) * .75 + w * .3, L * rng.uniform(.38, .55), r * .6, lv + 1, -w)
        else:
            for j in range(3): q, dd = at(c, .3 + .3 * j); o.append(sliver(q, q + nz(rng.normal(0, 1, 3)) * .014, .0007, (0, 0, 1, .3)))
    for i in range(n0 // 2): d = nz(rng.normal(0, 1, 3) + [0, 0, .7]); go(np.array([0, 0, .06]), d, R * 1.25, .0042, 0, nz(Z * .4 - d * .2))
    x = join(o); r = np.linalg.norm(x.p - [0, 0, R * .8], axis=1); k = np.minimum(1, R / np.maximum(r, 1e-3)) ** .85; x.p[:] = (x.p - [0, 0, R * .8]) * k[:, None] * [1, 1, squash]; x.p[:, 2] -= x.p[:, 2].min(); return x, ['grass_dry']
g('tumbleweed_a', 'tumbleweed physics dust bowl plains', 'rolls: origin at the bottom, about 0.75 m')(lambda rng: tumble(rng)); g('tumbleweed_b', 'tumbleweed physics dust bowl plains', 'smaller, 0.5 m')(lambda rng: tumble(rng, .26, .9))
# ---------- rocks ----------
def ico(n):
    f = (1 + 5 ** .5) / 2; V = nz(np.array([(-1, f, 0), (1, f, 0), (-1, -f, 0), (1, -f, 0), (0, -1, f), (0, 1, f), (0, -1, -f), (0, 1, -f), (f, 0, -1), (f, 0, 1), (-f, 0, -1), (-f, 0, 1)], float)); F = np.array([(0, 11, 5), (0, 5, 1), (0, 1, 7), (0, 7, 10), (0, 10, 11), (1, 5, 9), (5, 11, 4), (11, 10, 2), (10, 7, 6), (7, 1, 8), (3, 9, 4), (3, 4, 2), (3, 2, 6), (3, 6, 8), (3, 8, 9), (4, 9, 5), (2, 4, 11), (6, 2, 10), (8, 6, 7), (9, 8, 1)])
    for _ in range(n): E = np.sort(np.concatenate([F[:, [0, 1]], F[:, [1, 2]], F[:, [2, 0]]]), 1); u, inv = np.unique(E, axis=0, return_inverse=True); inv = inv.reshape(-1); m = nz(V[u].mean(1)); k = len(F); a, b, c = (inv[i * k:(i + 1) * k] + len(V) for i in range(3)); V = np.concatenate([V, m]); F = np.concatenate([np.c_[F[:, 0], a, c], np.c_[F[:, 1], b, a], np.c_[F[:, 2], c, b], np.c_[a, b, c]])
    return V, F
def n3(P, f, seed, o=5, g_=.5):
    r = np.random.default_rng(seed); T = r.random((32, 32, 32)); s = 0; a = 1; t = 0
    for i in range(o): Q = P * f * 2 ** i + r.random(3) * 32; I_ = np.floor(Q).astype(int); d = Q - I_; d = d * d * (3 - 2 * d); v = 0; 
    for i in range(o):
        Q = P * f * 2 ** i + i * 7.31 + seed % 17; I_ = np.floor(Q).astype(int); d = Q - I_; d = d * d * (3 - 2 * d); v = 0
        for x in (0, 1):
            for y in (0, 1):
                for z in (0, 1): v = v + T[(I_[:, 0] + x) % 32, (I_[:, 1] + y) % 32, (I_[:, 2] + z) % 32] * (d[:, 0] if x else 1 - d[:, 0]) * (d[:, 1] if y else 1 - d[:, 1]) * (d[:, 2] if z else 1 - d[:, 2])
        s = s + a * v; t += a; a *= g_
    return s / t
def boxuv(x, scale):
    """Box projection with vertices split at the seams. scale: metres per tile."""
    P = x.p; F = x.f; a, b, c = P[F[:, 0]], P[F[:, 1]], P[F[:, 2]]; fn = np.abs(np.cross(b - a, c - a)); ax = np.argmax(fn * [1, 1, .9], 1); key = F * 3 + ax[:, None]; u, inv = np.unique(key, return_inverse=True); vi = u // 3; k = u % 3; p = P[vi] / scale; U = np.where((k == 0)[:, None], p[:, [1, 2]], np.where((k == 1)[:, None], p[:, [0, 2]], p[:, [0, 1]])); return M(P[vi], x.n[vi], U, x.c[vi], inv.reshape(-1, 3), x.m)
def stone(rng, sz, lv=6, planes=16, hard=14, rough=.06, strata=0., sn=9, flat=.0, tex=1.1, m=0, sink=.24, round_=0.):
    """Rock from smoothed cutting planes, then layered erosion and grain."""
    V, F = ico(lv); K = nz(rng.normal(0, 1, (planes, 3))); D = rng.uniform(.62, 1.05, planes); K = np.r_[K, nz(np.r_[np.eye(3), -np.eye(3)] + rng.normal(0, .18, (6, 3)))]; D = np.r_[D, rng.uniform(.75, .95, 6)]; d = np.maximum(V @ K.T, 1e-3) / D; r = (d ** hard).sum(1) ** (-1 / hard); r = r * (1 - round_) + round_ * .85; P = V * r[:, None] * np.asarray(sz) / 1.7; s = max(sz); sd = int(rng.integers(1000)); N = nz(P / np.asarray(sz) ** 2); big = n3(P / s, 2.2, sd, 3) - .5; mid = n3(P / s, 7, sd + 1, 4, .55) - .5; fine = n3(P / s, 30, sd + 2, 3, .6) - .5; crack = np.exp(-(np.abs(n3(P / s, 3.1, sd + 3, 3) - .5) / .012) ** 2); h = big * rough * 1.6 + mid * rough + fine * rough * .28 - crack * rough * .5
    if strata: z = P[:, 2] / s * sn + big * 1.4 + mid * .5; q = z - np.floor(z); lay = np.random.default_rng(sd).random(64)[np.floor(z).astype(int) % 64]; h = h + strata * ((lay - .5) + .35 * sm(0, .25, q) * sm(1, .8, q)) * (1 - np.abs(N[:, 2])) ** .7
    P = P + N * (h * s)[:, None]; P[:, 2] -= P[:, 2].min() + sink * np.ptp(P[:, 2]); Nn = normals(P, F); c = np.c_[np.zeros(len(P)), np.zeros(len(P)), np.clip(.45 + .55 * sm(-.05, .35, P[:, 2] / np.ptp(P[:, 2])), 0, 1), np.zeros(len(P))]; return boxuv(M(P, Nn, np.zeros((len(P), 2)), c, F, np.full(len(F), m)), tex)
def rk(name, tags, notes, mt, *a, **k): g(name, 'rock ' + tags, notes)(lambda rng: (stone(rng, *a, **k), [mt]))
rk('rock_boulder_a', 'boulder ozark hill', 'limestone boulder, 1.8 m', 'rock_lime', (1.9, 1.5, 1.3), strata=.05); rk('rock_boulder_b', 'boulder ozark hill moss', 'mossy boulder', 'rock_moss', (1.5, 1.7, 1.1), planes=12, strata=.02); rk('rock_boulder_c', 'boulder', 'tall split boulder', 'rock_lime', (1.3, 1.1, 2.), planes=9, hard=20, strata=.03, sink=.08)
rk('rock_ledge_a', 'ledge cliff ozark limestone', 'bedded limestone ledge, 3.4 m', 'rock_lime', (3.6, 2.0, 1.1), 7, planes=10, hard=22, strata=.045, sn=16, rough=.03, tex=1.6); rk('rock_ledge_b', 'ledge cliff ozark limestone', 'broken ledge', 'rock_lime', (2.4, 1.6, .7), planes=8, hard=24, strata=.05, sn=14, rough=.03, tex=1.4); rk('rock_slab', 'flat path creek', 'flat slab', 'rock_lime', (1.4, 1.1, .3), planes=14, hard=20, strata=.02, rough=.03)
rk('rock_cliff_a', 'cliff quarry wall hero', 'cliff section, 6 m wide, buried back', 'rock_lime', (6.5, 3, 5), 7, planes=14, hard=26, strata=.032, sn=22, rough=.035, tex=2.2, sink=.1); rk('rock_sand_a', 'sandstone red river plains', 'red sandstone', 'rock_sand', (2.2, 1.6, 1.1), planes=8, strata=.05, sn=18, rough=.04); rk('rock_sand_b', 'sandstone red river plains', 'small red sandstone', 'rock_sand', (.9, .7, .45), 5, planes=9, strata=.04, sn=12)
rk('rock_small_a', 'stone field', 'field stone', 'rock_lime', (.55, .45, .32), 5); rk('rock_small_b', 'stone field moss', 'mossy stone', 'rock_moss', (.45, .5, .3), 5, planes=11)
def stones(n, R, sz, mats, rd, lv=3, flat=.6, heap=0.):
    def f(rng):
        T = [stone(rng, (1, rng.uniform(.65, .95), rng.uniform(.4, .8) * flat / .6), lv, planes=12, hard=8 if rd else 16, rough=.02 if rd else .05, sink=.0, round_=.6 if rd else 0., tex=3., m=int(rng.integers(len(mats)))) for _ in range(12)]; a = rng.random(n) * 6.28; r = R * rng.random(n) ** .65; s = np.exp(rng.normal(math.log(sz), .55, n)).clip(sz * .3, sz * 3.2); R_ = np.stack([rotz(q) @ rot((1, 0, 0), rng.normal(0, .18)) for q in rng.random(n) * 6.28]); x = scatter(T, rng.integers(0, 12, n), R_, np.c_[np.cos(a) * r, np.sin(a) * r, -s * .15 + heap * np.clip(1 - r / R, 0, 1) * rng.uniform(.5, 1, n)], s); return x, mats
    return f
g('stones_river', 'rock scatter river creek ground', 'river cobbles, 2 m patch')(stones(230, 1., .085, ['rock_river', 'rock_lime'], True, 2)); g('stones_gravel', 'rock scatter road rail ground', 'gravel, 0.9 m patch')(stones(800, .45, .018, ['rock_river', 'rock_lime'], False, 1)); g('stones_field', 'rock scatter field ground', 'scattered stones')(stones(60, 1., .06, ['rock_lime', 'rock_river'], False, 2)); g('rubble_quarry', 'rock quarry mine heap', 'heap of broken quarry stone')(stones(230, 1.6, .22, ['rock_lime'], False, 3, .75, .75)); g('stones_red', 'rock scatter plains red river ground', 'red gravel and stones')(stones(200, .8, .045, ['rock_sand'], False, 2))
# ---------- logs and litter ----------
def log(L, R, mt, broken=(1, 1), moss_=False, stubs=4, bark='bark_post_oak', flat=0.):
    def f(rng):
        hb = height(bark); n = int(L / .03); c = np.zeros((n, 3)); c[:, 0] = np.linspace(-L / 2, L / 2, n); c[:, 1] = np.sin(np.linspace(0, 2.4, n) + rng.random()) * L * .02; c[:, 2] = R * .86 + np.sin(np.linspace(0, 3, n) + 1) * L * .006; r = R * np.linspace(1.08, .84, n) * (1 + .03 * np.sin(np.linspace(0, 15, n)))
        x = tube(c, r, int(6.283 * R / .02), (0, .5, .7, 0), 0, .8, cap=False, disp=lambda P, A, v, u: (sample(hb, u, v) - .6) * .03 + (np.sin(A * 2 + P[:, :1] * 1.5) + np.sin(A * 3 - P[:, :1])) * R * .025); o = [x]; q = int(6.283 * R / .02) + 1
        for e, b in ((0, broken[0]), (n - 1, broken[1])):
            ring = x.p[e * q:(e + 1) * q][:-1]; ce = c[e]; s = -1 if e == 0 else 1; k = np.linspace(1, 0, 14); m_ = len(ring); V = []; 
            for i, kk in enumerate(k): p = ce + (ring - ce) * kk; rr = rng.normal(0, 1, m_); p[:, 0] += s * ((np.abs(np.sin(np.arange(m_) * 1.7 + i)) * .10 + np.clip(rr, 0, 2) * .06) * (0 < i < 13) + (1 - kk) * .12 if b else -.002 * i / 14); V.append(p)
            V = np.concatenate(V); F = [(i * m_ + j, i * m_ + (j + 1) % m_, (i + 1) * m_ + (j + 1) % m_, (i + 1) * m_ + j) for i in range(13) for j in range(m_)]; F = [f_[::-1] for f_ in F] if s < 0 else F; U = V[:, [1, 2]] - ce[[1, 2]]; o.append(make(V, F, U / R * (.46 if not b else .3) + .5, (0, .5, .8, 0), 1 if not b else 2))
        for i in range(stubs): k = rng.integers(n // 8, n * 7 // 8); a = rng.uniform(-.4, 3.5); d = np.array([rng.normal(0, .3), math.cos(a), math.sin(a)]); u = curve(c[k] + d * R * .6, d, R * rng.uniform(1.2, 3.5), rng, 14, .1); o.append(tube(u, np.linspace(R * .24, R * .1, 14), 12, (0, .5, .8, 0), 0, .6, disp=lambda P, A, v, uu: (sample(hb, uu, v) - .6) * .012))
        return join(o), [mt, 'wood_end', 'wood_rot']
    return f
g('log_oak_mossy', 'log forest cover hero', 'mossy fallen oak, 4.5 m, usable as low cover')(lambda rng: mossy(rng, *log(4.5, .30, 'bark_live_oak', (1, 1))(rng))); g('log_pine', 'log forest', 'fallen pine, one sawn end')(log(5.5, .17, 'bark_loblolly', (0, 1), stubs=5, bark='bark_loblolly')); g('log_cut', 'log lumber sawn', 'sawn pine log, 3 m')(log(3., .2, 'bark_loblolly', (0, 0), stubs=0, bark='bark_loblolly')); g('driftwood', 'log river bank lake', 'bleached driftwood')(log(2.6, .12, 'wood_grey', (1, 1), stubs=6, bark='wood_grey')); g('log_firewood', 'log camp short', 'short round')(log(.42, .11, 'bark_post_oak', (0, 0), stubs=0))
def mossy(rng, x, mats):
    """Grows short moss tufts and a few ferns on the upper side."""
    i = np.nonzero((x.n[:, 2] > .45) & (x.m[0] == 0) & (n3(x.p, 1.6, 5, 4) > .47))[0]; i = rng.choice(i, min(5200, len(i))); b = blades(rng, 6, .006, (.010, .022), (.0022, .0035), (.1, .8), (.2, .9), 1, 3); y = scatter([b], np.zeros(len(i), int), frames(nz(np.cross(x.n[i], rng.normal(0, 1, (len(i), 3)))), x.n[i]), x.p[i] - x.n[i] * .001, rng.uniform(.8, 1.5, len(i))); f = fern(7, .26, .045, 16, False, (.6, 1.8))(rng)[0]; f.m[:] = 4; return join([x, y, xf(f, None, (.9, .12, .52)), xf(f, rotz(2), (-1.2, .05, .5), .8)]), mats + ['fern', 'fern']
def stump(R, h, mt, cut, bark):
    def f(rng):
        hb = height(bark); n = int((h + .15) / .02); z = np.linspace(-.15, h, n); c = np.c_[z * 0, z * 0, z]; q = int(6.283 * R / .018); fl = rootflare(.9, .16, 6); x = tube(c, np.full(n, R), q, (0, .5, .7, 0), 0, .8, cap=False, disp=lambda P, A, v, u: R * (fl(P[:, 2:3], A[None], .3) - 1) + (sample(hb, u, v) - .6) * .028); rg = x.p[-(q + 1):-1]; ce = c[-1]; V = []; K = np.linspace(1, 0, 16)
        for i, k in enumerate(K): p = ce + (rg - ce) * k; p[:, 2] = h + (.006 * np.sin(p[:, 0] * 30) + (.035 if False else 0) + .03 * (p[:, 0] > R * .35) if cut else (np.clip(rng.normal(0, 1, q), 0, 3) * .12 + .22 * np.exp(-((p[:, 0] - .3 * R) / (R * .4)) ** 2)) * (0 < i)); V.append(p)
        V = np.concatenate(V); F = [(i * q + j, i * q + (j + 1) % q, (i + 1) * q + (j + 1) % q, (i + 1) * q + j) for i in range(15) for j in range(q)]; return join([x, make(V, F, (V[:, :2]) / R * .46 + .5, (0, .5, .9, 0), 1), roots(rng, R * 1.3, 7, 1.1, 0, .8, hb)]), [mt, 'wood_end' if cut else 'wood_rot']
    return f
g('stump_cut', 'stump sawn lumber', 'sawn oak stump with felling step')(stump(.34, .45, 'bark_post_oak', True, 'bark_post_oak')); g('stump_pine', 'stump sawn lumber pine', 'sawn pine stump')(stump(.24, .38, 'bark_loblolly', True, 'bark_loblolly')); g('stump_broken', 'stump rotten storm', 'storm broken stump')(stump(.3, .8, 'bark_dead', False, 'bark_dead'))
@g('branches_fallen', 'litter branch ground forest storm', 'fallen branches')
def _bf(rng):
    o = []
    for i in range(4): c = curve((rng.normal(0, .4), rng.normal(0, .4), .04), (*rng.normal(0, 1, 2), .03), rng.uniform(1.1, 2.0), rng, 14, .13); c[:, 2] = .035 + np.abs(c[:, 2] - .04) * .6; o.append(tube(c, np.linspace(.03, .008, 14), 9, (0, .2, .8, 0), 0, .4)); o += [tube(curve(at(c, t)[0], at(c, t)[1] + rng.normal(0, .6, 3) * [1, 1, .5], rng.uniform(.25, .7), rng, 7, .15), np.linspace(.010, .003, 7), 5, (0, .2, .9, 0), 1, .2) for t in np.linspace(.25, .95, 8)]
    return join(o), ['bark_post_oak', 'young_grey']
def litter(R, sets, extra=None):
    def f(rng):
        o = []; mats = []
        for mt, T, n, s, curl in sets:
            mats.append(mt); k = len(mats) - 1; T = T(rng); [t.m.__setitem__(slice(None), k) for t in T]; a = rng.random(n) * 6.28; r = R * rng.random(n) ** .6; d = np.c_[rng.normal(0, 1, (n, 2)), rng.normal(0, .12, n)]; u = Z + rng.normal(0, curl, (n, 3)); flip = rng.random(n) < .4; u[flip] *= -1; o.append(scatter(T, rng.integers(0, len(T), n), frames(d, u), np.c_[np.cos(a) * r, np.sin(a) * r, rng.random(n) ** 2 * .03 + .004], rng.uniform(*s, n), np.zeros(n), rng.random(n)))
        if extra: e = extra(rng); mats += e[1]; [x.m.__iadd__(len(mats) - len(e[1])) for x in e[0]]; o += e[0]
        return join(o), mats
    return f
def dryleaf(sh, W, c1=.45): return lambda rng: [leafmesh(SH[sh], (.15, .32, .42, .6, .76, .9) if sh == 'post_oak' else (.25, .5, .75), True, rng.uniform(.1, .7), rng.uniform(-.2, c1), .02, c, W=W, rng=rng) for c in range(4) for _ in range(4)]
def twigs(rng, n, R, m=0): return [tube(curve((*(rng.normal(0, R * .5, 2)), .008), (*rng.normal(0, 1, 2), 0), rng.uniform(.06, .3), rng, 5, .15) * [1, 1, .4] + [0, 0, .006], np.linspace(.0035, .0015, 5), 5, (0, .3, .9, 0), m, .1) for _ in range(n)]
def acorn(rng): a = ball(.0075, 8, 1, (1, 1, 1.45), (.1, .3)); a.u[:, 0] += .8; a.u[:, 1] += .6; b = ball(.0084, 8, 1, (1, 1, .7), (.1, .3)); b.p[:, 2] += .006; b.u[:, 0] += .55; b.u[:, 1] += .6; return join([a, b])
g('litter_oak', 'litter leaves ground forest patch', 'dry oak leaves, twigs and acorns, 1.3 m')(litter(.65, [('leaf_dry', dryleaf('post_oak', .75), 620, (.08, .15), .35), ('leaf_dry', dryleaf('live_oak', .42), 420, (.04, .08), .35)], lambda rng: (twigs(rng, 34, .6) + [xf(acorn(rng), rot((1, 0, 0), 1.4), (*rng.normal(0, .3, 2), .008)) for _ in range(26)], ['young_grey', 'berry'])))
g('litter_cottonwood', 'litter leaves ground river patch', 'yellowed cottonwood leaves')(litter(.65, [('leaf_dry', dryleaf('cottonwood', 1.), 520, (.06, .11), .3), ('leaf_cottonwood', dryleaf('cottonwood', 1.), 120, (.06, .1), .3)], lambda rng: (twigs(rng, 20, .6), ['young_grey'])))
g('litter_leaves_sparse', 'litter leaves ground street patch', 'thin scatter for gutters, porches and paths')(litter(.9, [('leaf_dry', dryleaf('live_oak', .45), 110, (.04, .08), .35), ('leaf_dry', dryleaf('post_oak', .75), 60, (.07, .12), .35)]))
g('litter_pecan', 'litter leaves ground farmyard patch', 'pecan leaflets, husks and nuts')(litter(.7, [('leaf_dry', dryleaf('pecan', .32), 700, (.06, .11), .3)], lambda rng: ([xf(nut(rng), rot((0, 1, 0), 1.5) @ rotz(rng.random() * 6), (*rng.normal(0, .35, 2), .012)) for _ in range(30)] + twigs(rng, 16, .6, 0), ['berry'])))
def nut(rng): a = ball(.011, 10, 0, (1, 1, 1.7), (.12, .3)); a.u[:, 0] += .8; a.u[:, 1] += .6; return a
@g('litter_pine', 'litter needles cones ground pine patch', 'pine straw with cones, 1.3 m')
def _lpn(rng):
    n = 7000; a = rng.random(n) * 6.28; r = .65 * rng.random(n) ** .6; p = np.c_[np.cos(a) * r, np.sin(a) * r, rng.random(n) ** 1.7 * .035 + .003]; o = [blades(rng, n, p, (.12, .21), (.0013, .002), (1.45, 1.6), (-.12, .12), 2, 0)]; co = pinecone(rng); co.m[:] = 1; co.u[:, 0] += .72; co.u[:, 1] = .6 + co.u[:, 1] * .8; o += [inst(co, (*rng.normal(0, .33, 2), .035), (*rng.normal(0, 1, 2), .1), Z, rng.uniform(1., 1.5), 0.) for _ in range(9)]; return join(o + [xf(t, None) for t in twigs(rng, 24, .6, 2)]), ['grass_rust', 'berry', 'young_red']
@g('scatter_dust', 'litter ground dust bowl plains patch', 'blown straw, dead stems and pebbles')
def _sd(rng): n = 420; o = [blades(rng, n, .9, (.05, .24), (.0018, .004), (1.4, 1.57), (-.1, .1), 2, 0)] + [xf(s, None) for s in twigs(rng, 26, .8, 0)]; [cuv(x, 1) for x in o[1:]]; s = stones(150, .9, .014, ['rock_sand'], False, 1)(rng)[0]; s.m[:] = 1; return join(o + [s]), ['grass_dry', 'rock_sand']
g('straw_scatter', 'litter ground farm barn patch', 'loose straw')(lambda rng: (blades(rng, 2200, .7, (.08, .3), (.0025, .0045), (1.35, 1.57), (-.12, .15), 2, 0), ['wheat']))

if __name__ == '__main__':
    a = [x for x in sys.argv[1:] if x[0] != '-']; tex_small(); peach()
    for n, (f, tags, notes) in GR.items():
        if a and a[0] != 'all' and not any(n.startswith(q) for q in a): continue
        try: x, mats = f(np.random.default_rng(sum(map(ord, n)) * 7))
        except Exception as e:
            import traceback; tb = traceback.extract_tb(e.__traceback__)[-1]; print('FAIL', n, type(e).__name__, e, tb.lineno, tb.name, flush=True); continue
        big = tags.startswith('rock') and 'scatter' not in tags or 'log ' in tags + ' ' or 'stump' in tags; record(n, x, 'nature ' + tags, notes, mats, [hull(x.p)] if big else [], None, f'tools/blender.sh assets-src/nature/small.py {n}')
