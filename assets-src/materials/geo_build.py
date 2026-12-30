"""The modelled tiles. Each function builds one and returns its size in metres."""
import numpy as np
from geo import *

def _brick_items(W, rows, cols, name, bond='common', joint=.010):
    """Common bond: five stretcher courses, then one of headers."""
    r = rng(name); ch = W / rows; out = []
    for j in range(rows):
        hd = bond == 'common' and j % 6 == 5; n = cols * 2 if hd else cols; cw = W / n; off = (.25 * W / cols if hd else (j % 2) * .5 * cw)
        for i in range(n): out.append((i * cw + off + cw / 2 + r.normal(0, .0011), j * ch + ch / 2 + r.normal(0, .0009), cw - joint + r.normal(0, .0016), ch - joint + r.normal(0, .0012), r.normal(0, .0035)))
    return out
def _bricks(name, W, rows, cols, chip=1., relief=1., bond='common', joint=.010, recess=.0055):
    n1 = noise2(name + 'a', 1024, 1.6, 3); n2 = noise2(name + 'b', 1024, 1.1, 20); n3 = noise2(name + 'c', 1024, 1.3, 10); it = _brick_items(W, rows, cols, name, bond, joint); r = rng(name + 'q'); m = len(it)
    ox, oy, tx, ty, dz, cp = r.random(m), r.random(m), r.normal(0, .009, m), r.normal(0, .016, m), r.normal(0, .0011, m), r.random(m) ** 2.2
    def f(a, b, w, h, k):
        g = lambda q: q[k][:, None, None]; u = a * 1.6 + g(ox); v = b * 1.6 + g(oy); e = np.minimum(w / 2 - np.abs(a), h / 2 - np.abs(b)); co = np.hypot(np.maximum(np.abs(a) - w / 2 + .012, 0), np.maximum(np.abs(b) - h / 2 + .012, 0)); e = np.minimum(e, .012 - co)
        e = np.maximum(e + samp(n3, u, v) * .0006, 0); edge = 1 - np.exp(-e / .0022); z = .010 + g(dz) + a * g(tx) + b * g(ty) + relief * (samp(n1, u, v) * .00045 + samp(n2, u, v) * .00022)
        c = np.clip(samp(n3, u * .7 + .3, v * .7) - 1.75 + 1.3 * g(cp) * chip, 0, 1.2) * np.exp(-e / .010); z = z * edge - c * .0042 * chip
        wob = samp(n3, u + .5, v) * .0004; return wob * np.sign(a) * (np.abs(a) > w / 2 - .02), wob * np.sign(b), z
    pieces(W, it, 90, 40, f, 1, name)
    m1 = noise2(name + 'm', 1024, 1.0, 8); m2 = noise2(name + 'n', 1024, 1.7, 4)
    ground(W, 1400, lambda u, v: .010 - recess + samp(m1, u, v) * .0005 + samp(m2, u, v) * .0011, 0); return W
def brick(): return _bricks('brick', 2.4, 36, 11)                    # 218 x 67 mm module
def brick_rough(): return _bricks('brick_rough', 2.4, 36, 11, 1.9, 1.8, joint=.012, recess=.008)
def brick_pressed(): return _bricks('brick_pressed', 2.4, 36, 11, .35, .55, 'running', .005, .003)
def brick_paving():
    """Street brick laid flat across the road, worn round, sunk unevenly."""
    W = 2.4; name = 'pav'; rows, cols = 24, 11; n1 = noise2('p1', 1024, 1.5, 3); n3 = noise2('p3', 1024, 1.2, 12); r = rng(name); it = _brick_items(W, rows, cols, name, 'running', .006); m = len(it); s = noise2('sink', 256, 2.2, 1, 9); ox, oy, cp = r.random(m), r.random(m), r.random(m) ** 1.6
    dz = np.array([samp(s, np.array(q[0] / W), np.array(q[1] / W)) for q in it]) * .0032 + r.normal(0, .0015, m); tx, ty = r.normal(0, .010, m), r.normal(0, .018, m)
    def f(a, b, w, h, k):
        g = lambda q: q[k][:, None, None]; u = a * 1.4 + g(ox); v = b * 1.4 + g(oy); e = np.minimum(w / 2 - np.abs(a), h / 2 - np.abs(b)); co = np.hypot(np.maximum(np.abs(a) - w / 2 + .020, 0), np.maximum(np.abs(b) - h / 2 + .020, 0)); e = np.maximum(np.minimum(e, .020 - co) + samp(n3, u, v) * .0012, 0)
        z = .020 + g(dz) + a * g(tx) + b * g(ty) + samp(n1, u, v) * .0007 - .011 * np.exp(-e / .0055); c = np.clip(samp(n3, u * .6, v * .6 + .4) - 1.7 + 1.5 * g(cp), 0, 1.3) * np.exp(-e / .014); return 0, 0, z - c * .005
    pieces(W, it, 90, 50, f, 1, name); m1 = noise2('pm', 1024, 1.1, 10); m2 = noise2('pn', 1024, 1.8, 3); ground(W, 1200, lambda u, v: .0125 + samp(m1, u, v) * .0008 + samp(m2, u, v) * .0018, 0); return W

# ---------- wood
def _rows(name, W, n, lens, gap, jw=0., ja=0., end=.003):
    """n boards stacked in y, cut to random lengths along x that fill the tile. Rows for pieces()."""
    r = rng(name); h = W / n; it = []
    for j in range(n):
        k = r.choice(lens); L = r.dirichlet(np.ones(k) * 14) * W; x = r.random() * W
        for l in L: it.append((x + l / 2, (j + .5) * h, l - end, h - gap + r.normal(0, jw), r.normal(0, ja))); x += l
    return it
def _wood(name, W, it, th=.012, cup=.0012, grain=.0004, rnd=.0016, tilt=.0, lap=0., nu=420, nv=26, wane=0., warpz=.001, crack=.4, sup=0.):
    """Sawn boards: cupped, twisted, grain standing proud, ends split. lap tilts each board so that its lower edge covers the next."""
    r = rng(name + 'w'); m = len(it); G = noise2(name + 'g', 1024, .9, 2, None, .045, 1.); G2 = noise2(name + 'g2', 1024, 1.4, 1, 80, .06, 1.); E = noise2(name + 'e', 1024, 1.4, 3); ox, oy, c, tw, dz, sp, tb = r.random(m), r.random(m), r.normal(.3, .7, m) * cup, r.normal(0, warpz, m), r.normal(0, warpz * .7, m), r.random(m), r.normal(0, .002, m)
    def f(a, b, w, h, k):
        g = lambda q: q[k][:, None, None]; u = a * .33 + g(ox); v = b * 1.7 + g(oy); ex = w / 2 - np.abs(a); ey = h / 2 - np.abs(b) + samp(E, u * 1.5, v * .3) * wane; ey0 = np.maximum(ey, 0); q = 2 * b / h
        z = th + g(dz) + g(c) * (q * q - .4) * 2 + g(tw) * q * (2 * a / w) + b * g(tb) * 4 + samp(G, u, v) * grain + samp(G2, u, v) * grain * .8; z = z - rnd * np.exp(-ey0 / rnd) - rnd * .8 * np.exp(-np.maximum(ex, 0) / rnd)
        if lap: z = z - lap * (b / h + .5)
        ck = np.exp(-ex / (.05 + .18 * g(sp))) * (g(sp) < crack) * np.exp(-np.abs(b - (g(oy) - .5) * h * .7 - .003 * np.sin(a * 24)) / .0011); return 0, wane * samp(E, u, .37 + g(ox)) * np.sign(b) * (np.abs(q) > .9), z - ck * .006
    return pieces(W, it, nu, nv, f, 1, name, skirt=max(.02, th * 1.2))
def nails(W, pts, rad=.0032, z=.0, part=3, sink=.0002, name='nails'):
    """Round nail heads."""
    n = 14; rr = np.array([0, .6, .9, 1., 1.02]); hh = np.array([.0008, .0008, .0006, 0, -.004]); th = np.linspace(0, 2 * np.pi, n, endpoint=False); p = np.asarray(pts, 'f8'); r = rng(name)
    base = np.stack([np.outer(rr, np.cos(th)) * rad, np.outer(rr, np.sin(th)) * rad, np.repeat(hh[:, None], n, 1)], -1).reshape(-1, 3); f = []
    for i in range(4):
        for j in range(n): f.append((i * n + j, (i + 1) * n + j, (i + 1) * n + (j + 1) % n, i * n + (j + 1) % n))
    V = []; I = []
    for q in p:
        for ox in (-W, 0, W):
            for oy in (-W, 0, W):
                if -.02 < q[0] + ox < W + .02 and -.02 < q[1] + oy < W + .02: b = base.copy(); b[:, 2] += b[:, 0] * r.normal(0, .15); V.append(b + [q[0] + ox, q[1] + oy, q[2] + z - sink]); I.append(r.random())
    k = len(V); F = (np.array(f)[None] + (np.arange(k) * len(base))[:, None, None]).reshape(-1, 4); return mesh(name, np.concatenate(V), F, np.tile(base, (k, 1)), np.stack([np.repeat(I, len(base)), np.full(k * len(base), part)], -1))
def back(W, z=0., part=0): return mesh('back', [(-.2, -.2, z), (W + .2, -.2, z), (W + .2, W + .2, z), (-.2, W + .2, z)], np.array([[0, 1, 2, 3]]), ids=np.array([[0, part]]))
def _nail_pts(W, n, step, dy, name, z, jit=.004): 
    r = rng(name); h = W / n; return [(x * step + r.normal(0, jit), (j + .5) * h + d + r.normal(0, jit * .6), z + r.normal(0, .0002)) for j in range(n) for x in range(round(W / step)) for d in dy if r.random() > .04]

def clapboard():
    """Bevel siding, 114 mm showing, lower edge 11 mm proud of the board below."""
    W = 2.4; n = 21; it = _rows('clap', W, n, [1, 1, 2], -.004, .0008, .0004); _wood('clap', W, it, .0165, .0008, .00022, .0012, lap=.011, nu=500, nv=24, crack=.35); h = W / n
    nails(W, [(p[0], p[1], .0150) for p in _nail_pts(W, n, .4, [-h / 2 + .024], 'cn', 0)], .0034); return W
def planks():
    """Rough upright farm boards grain along x; turn the UVs for upright boards."""
    W = 2.4; n = 13; it = _rows('pl', W, n, [1, 1, 1, 2], .006, .004, .0012); _wood('pl', W, it, .014, .0030, .00075, .0022, nu=620, nv=60, wane=.0016, warpz=.0022, crack=.8); back(W, -.03); nails(W, _nail_pts(W, n, .8, [-.055, .05], 'pn', .0142), .0042, sink=.0010); return W
def floorboards():
    W = 2.4; n = 28; it = _rows('fl', W, n, [1, 2, 2], .0012, .0003, .0002, .0008); _wood('fl', W, it, .012, .0007, .00010, .0011, nu=460, nv=20, warpz=.0005, crack=.1); back(W, -.01); return W
def boardwalk():
    W = 2.4; n = 12; it = _rows('bw', W, n, [1, 1, 2], .009, .003, .001); _wood('bw', W, it, .020, .0032, .0010, .0035, nu=620, nv=60, wane=.0012, warpz=.0028, crack=.7); back(W, -.05); nails(W, _nail_pts(W, n, .6, [-.06, .06], 'bn', .0195), .0045, sink=.0008); return W
def _shingles(name, W, courses, wr, gap, butt, grain, exposure=1.9, thin=.0, jy=.006):
    r = rng(name); ch = W / courses; it = []; z0 = []
    for j in range(courses):
        k = int(round(W / np.mean(wr))); w = r.uniform(*wr, k); w *= W / w.sum(); x = r.random() * .1
        for q in w: it.append((x + q / 2, (j + .5) * ch + ch * (exposure - 1) / 2 + r.normal(0, jy), q - abs(r.normal(gap, gap * .5)), ch * exposure, r.normal(0, .006))); x += q
    m = len(it); G = noise2(name + 'g', 1024, .9, 2, None, 1., .05); E = noise2(name + 'e', 1024, 1.3, 4); ox, oy, dz, cup, tl, th = r.random(m), r.random(m), r.normal(0, .0011, m), r.normal(.0012, .0014, m), r.normal(0, .012, m), r.uniform(.75, 1.2, m) * butt
    def f(a, b, w, h, k):
        g = lambda q: q[k][:, None, None]; t = b / h + .5; u = a * 1.7 + g(ox); v = b * .4 + g(oy); dy = np.where(t < .1, samp(E, u * .6, g(ox)) * jy * .35 * (1 - t / .1), 0); ex = w / 2 - np.abs(a); ey = b + h / 2
        z = .004 + g(th) * (2.05 - t * 2.05) * 1.0 + g(dz) + g(cup) * (4 * (a / w) ** 2) * (1 - t) + a * g(tl) + samp(G, u, v) * grain - .0014 * np.exp(-np.maximum(ex, 0) / .0012) - .0016 * np.exp(-np.maximum(ey, 0) / .0014); return 0, dy, z
    pieces(W, it, 40, 90, f, 1, name, skirt=.0); back(W, -.004); return W
def shingles_cedar(): return _shingles('sh', 2.4, 18, (.08, .21), .005, .010, .0007)
def shingles_slate(): return _shingles('sl', 2.4, 12, (.18, .24), .003, .006, .00015, jy=.002)

def corrugated():
    """Corrugated iron, 76 mm pitch: sheets lap by two ridges at the sides and by 150 mm at the ends, with lead-headed nails on the ridges."""
    W = 2.432; p = W / 32; n1 = noise2('co', 512, 2., 1, 30); n2 = noise2('co2', 1024, 1.5, 6, 200); r = rng('co')
    # the end lap: two rows of sheets, the upper over the lower
    rows = []
    for j in range(2):
        for i in range(4): rows.append(((i + .5) * W / 4, (j + .5) * W / 2 + .03, W / 4 + 1.2 * p, W / 2 + .11, 0))
    rx = np.array([q[0] for q in rows]); ry = np.array([q[1] for q in rows])
    def f2(a, b, w, h, k):
        X = rx[k][:, None, None] + a; Y = ry[k][:, None, None] + b; right = np.clip((a - w / 2 + 1.3 * p) / (1.3 * p), 0, 1); low = 1 - np.clip((b + h / 2) / h, 0, 1); z = .012 + .0088 * np.cos(2 * np.pi * X / p) + .0016 * right + .0042 * low + samp(n1, X / W, Y / W) * .0010 + np.minimum(samp(n2, X / W, Y / W), 0) * .0004; return 0, samp(n2, X / W, .3) * .0006 * (np.abs(2 * b / h) > .97), z
    pieces(W, rows, 260, 260, f2, 1, 'corr', skirt=.0)
    nails(W, [(i * 4 * p + r.normal(0, .002), j * W / 4 + .03 + r.normal(0, .008), .0255) for i in range(8) for j in range(4)], .009, name='cn'); return W

# ---------- stones and ground
def _place(name, W, n, zr, sr, protos, power=2.2, tilt=.5, sink=0.):
    r = rng(name); out = []
    for i in range(n): s = sr[0] + (sr[1] - sr[0]) * r.random() ** power; out.append((r.random() * W, r.random() * W, r.uniform(*zr) - sink * s, s, r.normal(0, tilt), r.normal(0, tilt), r.uniform(0, 6.28), r.integers(protos), r.random()))
    return out
def gravel():
    """Crushed stone and river pebbles, 5 to 40 mm, lying in sand and dust."""
    W = 2.; P = [stone(f'g{i}', f'g{i}', 4, .62, .20, 10) for i in range(8)] + [stone(f'gp{i}', f'gp{i}', 4, .6, .10, 2) for i in range(5)]; h = noise2('gh', 512, 2.2, 1, 24); h2 = noise2('gh2', 1024, 1.2, 20); n = 1024
    ground(W, 1200, lambda u, v: samp(h, u, v) * .004 + samp(h2, u, v) * .0008); pts = _place('gA', W, 9000, (-.001, .003), (.0022, .007), 13, 1.4) + _place('gB', W, 5200, (0, .003), (.006, .013), 13, 1.6) + _place('gC', W, 520, (.001, .005), (.012, .022), 13, 1.5, .3)
    pts = [(p[0], p[1], p[2] + float(samp(h, np.array(p[0] / W), np.array(p[1] / W))) * .004, *p[3:]) for p in pts]; scatter(W, P, pts, 'sc'); return W
def gravel_oiled():
    """Road oil on gravel, rolled flat: stones shoulder to shoulder, tops level, binder between."""
    W = 2.; P = [stone(f'o{i}', f'o{i}', 4, .45, .16, 9) for i in range(10)]; h = noise2('oh', 512, 2.4, 1, 12); h2 = noise2('oh2', 1024, 1.1, 20); ground(W, 1200, lambda u, v: samp(h, u, v) * .0022 + samp(h2, u, v) * .0006 - .0012)
    pts = _place('oA', W, 22000, (-.0005, .0012), (.0025, .006), 10, 1.5, .25) + _place('oB', W, 8500, (-.0012, .0008), (.006, .0115), 10, 1.5, .16); pts = [(p[0], p[1], p[2] + float(samp(h, np.array(p[0] / W), np.array(p[1] / W))) * .0022, *p[3:]) for p in pts]; scatter(W, P, pts, 'sc'); return W
def ballast():
    W = 2.; P = [stone(f'b{i}', f'b{i}', 4, .8, .18, 13) for i in range(12)]; ground(W, 300, lambda u, v: u * 0 - .02); r = rng('bal'); pts = []
    for lay, (n, z) in enumerate(((2600, -.015), (2600, .005), (1500, .022))): pts += [(p[0], p[1], z + p[2], *p[3:]) for p in _place(f'bal{lay}', W, n, (-.006, .006), (.016, .034), 12, 1.2, 1.5)]
    scatter(W, P, pts, 'sc'); return W
def cobbles():
    """Rounded river stones set in sand."""
    W = 2.4; P = [stone(f'c{i}', f'c{i}', 5, .7, .028, 3) for i in range(10)]; h = noise2('ch', 512, 1.6, 2); ground(W, 1000, lambda u, v: samp(h, u, v) * .003 - .006); r = rng('cob'); n = 24; pts = []
    for j in range(n):
        for i in range(n): pts.append((((i + .5 * (j % 2) + r.normal(0, .07)) / n % 1) * W, ((j + .5 + r.normal(0, .07)) / n % 1) * W, -.022 + r.normal(0, .003), r.uniform(.054, .070), r.normal(0, .15), r.normal(0, .15), r.uniform(0, 6.28), r.integers(10), r.random()))
    pts += _place('cobs', W, 5000, (-.006, -.002), (.002, .007), 10, 1.8); scatter(W, P, pts, 'sc'); return W

def _blade(name, L, w, curve, fold=.25, n=14, part=2, twist=.6):
    """Thin grass blade or straw lying along x, arched, rooted at 0."""
    r = rng(name); t = np.linspace(0, 1, n); ang = curve * t + r.normal(0, .12) ; x = np.cumsum(np.cos(ang)) / n * L; z = np.cumsum(np.sin(ang)) / n * L; y = np.sin(t * r.uniform(1, 3) + r.uniform(0, 6)) * L * .05; y -= y[0]; ww = w * np.minimum(1, (1 - t) * 3 + .04) * np.minimum(1, t * 6 + .5); tw = twist * r.normal() * t
    V = []; L3 = []
    for k, s in enumerate((-1, 0, 1)): V.append(np.stack([x, y + s * ww / 2 * np.cos(tw), z + abs(s) * ww * fold + s * ww / 2 * np.sin(tw)], -1)); L3.append(np.stack([t, np.full(n, s, 'f8'), t * 0], -1))
    return mesh(name, np.concatenate(V), grid_faces(n, 3), np.concatenate(L3), np.array([[r.random(), part]]), link=False)
def _leaf(name, L, kind, part=2):
    """Fallen leaf with veins: oak lobes, elm oval. Curled as it dries. loc.x along the midrib 0..1, loc.y across -1..1."""
    r = rng(name); n, m = 48, 25; t = np.linspace(0, 1, n); s = np.linspace(-1, 1, m); T, S = np.meshgrid(t, s); env = np.sin(np.pi * T ** .8) ** .75
    if kind == 'oak': w = env * (.30 + .13 * np.sin(T * 26 + (S > 0) * r.uniform(-1, 1))) * (.55 + .6 * T)
    else: w = env * .27 * (1 + .04 * np.sign(np.sin(T * 90)))
    w = np.where(T < .0, .01, w); x = T; y = S * w; vein = np.exp(-np.abs(S) / .05) * .008 + np.exp(-np.abs(np.sin((T * 9 - np.abs(S) * 1.1) * np.pi)) / .12) * .004 * env; c1, c2, c3 = r.normal(0, .25), abs(r.normal(.35, .3)), r.normal(0, .12)
    z = c1 * (T - .5) ** 2 + c2 * y ** 2 * 2.2 + c3 * np.sin(T * 5 + S * 2) * .3 - vein + r.normal(0, .15) * y * (T - .5); V = np.stack([(x - .5) * L, y * L, z * L], -1).reshape(-1, 3); st = []
    return mesh(name, V, grid_faces(n, m), np.stack([T, S, 0 * T], -1).reshape(-1, 3), np.array([[r.random(), part]]), link=False)
def _twig(name, L, rad, part=3):
    r = rng(name); n = 26; t = np.linspace(0, 1, n); p = np.stack([(t - .5) * L, np.cumsum(r.normal(0, .035, n)) * L * .22, np.cumsum(r.normal(0, .02, n)) * L * .1], -1); th = np.linspace(0, 2 * np.pi, 10, endpoint=False); R = rad * (1.1 - .7 * t) * (1 + .12 * r.normal(0, 1, n))
    V = np.concatenate([p[i] + np.stack([0 * th, np.cos(th) * R[i], np.sin(th) * R[i]], -1) for i in range(n)]); i = np.arange(n - 1)[:, None] * 10 + np.arange(10); j = np.arange(n - 1)[:, None] * 10 + (np.arange(10) + 1) % 10; f = np.stack([i, j, j + 10, i + 10], -1).reshape(-1, 4)
    return mesh(name, V, f, np.stack([np.repeat(t, 10), np.tile(th, n) / 6.28, 0 * np.repeat(t, 10)], -1), np.array([[r.random(), part]]), link=False)
def _on(pts, h, amp, W): return [(p[0], p[1], p[2] + float(samp(h, np.array(p[0] / W), np.array(p[1] / W))) * amp, *p[3:]) for p in pts]
def forest_leaves():
    W = 2.; h = noise2('fh', 512, 2.2, 1, 40); h2 = noise2('fh2', 1024, 1.3, 16); ground(W, 1000, lambda u, v: samp(h, u, v) * .008 + samp(h2, u, v) * .0012); P = [_leaf(f'ok{i}', 1., 'oak') for i in range(12)] + [_leaf(f'el{i}', 1., 'elm') for i in range(9)] + [_twig(f'tw{i}', 1., .016) for i in range(6)]; r = rng('fl'); pts = []
    for lay in range(6): pts += [(*p[:2], .001 + lay * .0032 + abs(r.normal(0, .002)), p[3], r.normal(0, .22), r.normal(0, .22), p[6], p[7], p[8]) for p in _place(f'fl{lay}', W, 1000, (0, .001), (.05, .125), 21, 1.2)]
    pts += [(*p[:2], .012 + abs(p[2]), p[3], p[4], p[5], p[6], 21 + p[7], p[8]) for p in _place('ftw', W, 130, (0, .010), (.08, .34), 6, 2., .06)]; scatter(W, P, _on(pts, h, .008, W), 'sc'); return W
def pine_needles():
    """Longleaf and loblolly needles in bundles, with cone scales and twigs."""
    W = 1.6; h = noise2('ph', 512, 2.2, 1, 40); ground(W, 700, lambda u, v: samp(h, u, v) * .006); P = []; r = rng('pin')
    for i in range(14):
        V = []; F = []; L = []; o = 0
        for q in range(3):
            n = 16; t = np.linspace(0, 1, n); a = r.normal(0, .10) + (q - 1) * .06; b = r.normal(0, .35); an = a + b * t; p = np.stack([np.cumsum(np.cos(an)) / n - .5, np.cumsum(np.sin(an)) / n, .006 + .03 * r.random() * np.sin(t * 3)], -1); th = np.linspace(0, 2 * np.pi, 6, endpoint=False); R = .0040
            for k in range(n): V.append(p[k] + np.stack([-np.sin(an[k]) * np.cos(th) * R, np.cos(an[k]) * np.cos(th) * R, np.sin(th) * R], -1)); L.append(np.stack([np.full(6, t[k]), np.cos(th), 0 * th], -1))
            ii = np.arange(n - 1)[:, None] * 6 + np.arange(6); jj = np.arange(n - 1)[:, None] * 6 + (np.arange(6) + 1) % 6; F.append(np.stack([ii, jj, jj + 6, ii + 6], -1).reshape(-1, 4) + o); o += n * 6
        P.append(mesh(f'pn{i}', np.concatenate(V), np.concatenate(F), np.concatenate(L), np.array([[r.random(), 2]]), link=False))
    P += [_twig(f'pt{i}', 1., .018) for i in range(4)]; pts = []
    for lay in range(7): pts += [(*p[:2], lay * .0022 + abs(r.normal(0, .0012)), p[3], r.normal(0, .05), r.normal(0, .05), p[6], p[7], p[8]) for p in _place(f'pn{lay}', W, 1500, (0, .001), (.11, .19), 14, 1.)]
    pts += [(*p[:2], .012, p[3], 0, 0, p[6], 14 + p[7], p[8]) for p in _place('ptw', W, 60, (0, .006), (.06, .22), 4, 2.)]; scatter(W, P, _on(pts, h, .006, W), 'sc'); return W
def _turf(name, W, tufts, per, L, curve, width, hamp, thatch=0, spread=.02, part=2):
    h = noise2(name + 'h', 512, 2.0, 1, 40); h2 = noise2(name + 'h2', 1024, 1.2, 16); ground(W, 1000, lambda u, v: samp(h, u, v) * hamp + samp(h2, u, v) * .0014); P = [_blade(f'{name}b{i}', 1., width, c, part=part) for i, c in enumerate(np.linspace(*curve, 18))]; r = rng(name); pts = []
    for i in range(tufts):
        x, y, k = r.random() * W, r.random() * W, max(3, int(r.normal(per, per * .4))); s = r.uniform(*L); tn = r.random()
        for q in range(k): a = r.uniform(0, 6.28); d = abs(r.normal(0, spread)); pts.append(((x + np.cos(a) * d) % W, (y + np.sin(a) * d) % W, -.002, s * r.uniform(.6, 1.15), r.normal(0, .15), r.uniform(-1.15, .1), a + r.normal(0, .5), r.integers(18), np.clip(tn * .6 + r.random() * .4, 0, 1)))
    if thatch: Q = [_blade(f'{name}t{i}', 1., width * 1.1, .05, part=part + 1) for i in range(8)]; P += Q; pts += [(*p[:2], .001 + abs(p[2]), p[3], r.normal(0, .3), r.normal(0, .06), p[6], 18 + p[7], p[8]) for p in _place(name + 'th', W, thatch, (0, .010), (L[0] * .6, L[1]), 8, 1.2)]
    scatter(W, P, _on(pts, h, hamp, W), 'sc'); return W
def grass_dry(): return _turf('gd', 2., 1500, 13, (.07, .16), (.5, 2.2), .030, .010, 6500)
def grass_green(): return _turf('gg', 2., 2600, 13, (.05, .12), (.3, 1.9), .042, .008, 2500)
def grass_thatch():
    """Dead matted straw, all lying down: thatch, spoiled hay, stable floor."""
    W = 1.6; h = noise2('gth', 512, 2., 1, 30); ground(W, 600, lambda u, v: samp(h, u, v) * .006); P = [_blade(f'gt{i}', 1., .020, .12 * (i % 3), .35, part=3) for i in range(16)]; r = rng('gth'); pts = []
    for lay in range(8): pts += [(*p[:2], lay * .0022 + abs(r.normal(0, .0016)), p[3], r.normal(0, .5), r.normal(0, .05), p[6], p[7], p[8]) for p in _place(f'gt{lay}', W, 1500, (0, .001), (.10, .28), 16, 1.2)]
    scatter(W, P, _on(pts, h, .006, W), 'sc'); return W
def stubble():
    """Cut wheat in drill rows 180 mm apart, chaff and loose straw between."""
    W = 2.16; rows = 12; h = noise2('sth', 512, 1.9, 2); h2 = noise2('sth2', 1024, 1.2, 14); ground(W, 1300, lambda u, v: samp(h, u, v) * .006 + samp(h2, u, v) * .0022 + .008 * np.cos(2 * np.pi * v * rows)); r = rng('stu'); pts = []; P = []
    for i in range(10):   # hollow stalks standing up, cut at a slant
        n = 9; t = np.linspace(0, 1, n); th = np.linspace(0, 2 * np.pi, 10, endpoint=False); V = [np.stack([np.cos(th) * .022 * (1 + .25 * (k in (4,))), np.sin(th) * .022 * (1 + .25 * (k in (4,))), np.full(10, t[k]) + (np.cos(th) * .03 if k == n - 1 else 0)], -1) for k in range(n)]; V.append(np.stack([np.cos(th) * .014, np.sin(th) * .014, np.full(10, .9)], -1)); n += 1
        ii = np.arange(n - 1)[:, None] * 10 + np.arange(10); jj = np.arange(n - 1)[:, None] * 10 + (np.arange(10) + 1) % 10; P.append(mesh(f'sk{i}', np.concatenate(V), np.stack([ii, jj, jj + 10, ii + 10], -1).reshape(-1, 4), np.concatenate([np.stack([np.full(10, min(k / 8, 1.2)), np.cos(th), 0 * th], -1) for k in range(n)]), np.array([[r.random(), 2]]), link=False))
    P += [_blade(f'ss{i}', 1., .022, .15 * (i % 3), .3, part=3) for i in range(10)]
    for j in range(rows):
        x = 0
        while x < W:
            x += r.exponential(.035); y = (j / rows) * W + r.normal(0, .008)
            for q in range(r.integers(2, 7)): pts.append(((x + r.normal(0, .008)) % W, (y + r.normal(0, .008)) % W, .004, r.uniform(.07, .16), r.normal(0, .28), r.normal(0, .28), r.uniform(0, 6.28), r.integers(10), r.random()))
    pts += [(*p[:2], .002 + abs(p[2]), p[3], r.normal(0, .4), r.normal(0, .06), p[6], 10 + p[7], p[8]) for p in _place('sts', W, 5200, (0, .008), (.04, .24), 10, 1.8)]; scatter(W, P, _on(pts, h, .006, W), 'sc'); return W
def ploughed():
    """Cotton field, rows 0.8 m apart: turned clods and crumbs on ridges."""
    W = 2.4; P = [stone(f'pc{i}', f'pc{i}', 5, .75, .30, 6) for i in range(12)]; h = noise2('plh', 512, 1.7, 2); h2 = noise2('plh2', 1024, 1.15, 10); prof = lambda v: .045 * np.cos(2 * np.pi * v * 3); ground(W, 1200, lambda u, v: samp(h, u, v) * .006 + samp(h2, u, v) * .0022 + prof(v)); r = rng('plo'); pts = []
    for n, s, p in ((26000, (.0025, .008), 1.4), (4200, (.008, .024), 1.8), (420, (.024, .060), 1.7)): pts += _place(f'plo{n}', W, n, (0, .001), s, 12, p, .8, .15)
    pts = [(p[0], p[1], p[2] + float(prof(p[1] / W) + samp(h, np.array(p[0] / W), np.array(p[1] / W)) * .006), *p[3:]) for p in pts]; Q = [_blade(f'pls{i}', 1., .022, .15 * (i % 3), .3, part=3) for i in range(8)]; pts += [(p[0], p[1], .004 + float(prof(p[1] / W)), p[3], r.normal(0, .3), r.normal(0, .15), p[6], 12 + p[7], p[8]) for p in _place('plst', W, 500, (0, .01), (.04, .16), 8, 1.6)]; scatter(W, P + Q, pts, 'sc'); return W
def cinders():
    W = 2.; P = [stone(f'ci{i}', f'ci{i}', 5, .8, .42, 5) for i in range(14)]; h = noise2('cih', 512, 1.8, 1, 60); h2 = noise2('cih2', 1024, 1.0, 16); ground(W, 1200, lambda u, v: samp(h, u, v) * .004 + samp(h2, u, v) * .0012)
    pts = _place('ciA', W, 20000, (0, .001), (.0018, .005), 14, 1.2, 1.) + _place('ciB', W, 7000, (0, .002), (.005, .012), 14, 1.6, 1., .1) + _place('ciC', W, 420, (0, .002), (.012, .030), 14, 2., 1., .2); scatter(W, P, _on(pts, h, .004, W), 'sc'); return W
def mud():
    """Churned lane: smooth kneaded mud, hoof and boot prints pressed in, clods, half-sunk stones and straw."""
    W = 2.5; a = noise2('mu', 512, 2.3, 1, 60); b = noise2('mu2', 1024, 1.6, 6, 220); c = noise2('mu3', 1024, 1.9, 3, 60); n = 1700; t = np.linspace(-.06, 1.06, n); u, v = np.meshgrid(t, t); z = samp(a, u, v) * .012 + np.tanh(samp(c, u, v)) * .007 + samp(b, u, v) * .0016; r = rng('mud')
    for i in range(34):     # prints: a pressed hollow with a squeezed rim
        x, y, an = r.random(), r.random(), r.uniform(0, 6.28); hoof = r.random() < .5; dx = (u - x + .5) % 1 - .5; dy = (v - y + .5) % 1 - .5; X = (dx * np.cos(an) + dy * np.sin(an)) * W; Y = (-dx * np.sin(an) + dy * np.cos(an)) * W; q = np.hypot(X / .062, Y / .056) if hoof else np.minimum(np.hypot((X - .045) / .100, (Y - .004) / .050), np.maximum(np.hypot((X + .095) / .042, Y / .036), (-.082 - X) * -30 * (X > -.070))); q = q + samp(b, u, v) * .05; dp = r.uniform(.006, .020)
        flat = 1 / (1 + np.exp((q - .92) / .055)); rim = np.exp(-((q - 1.16) / .20) ** 2) * (.55 + .45 * np.tanh(samp(c, u * 3, v * 3))); fr = np.exp(-(Y / .010) ** 2) * (X > -.02) * .4 if hoof else (np.abs(X - .0) < .018) * .15; z = z - dp * flat * (1 - fr) + rim * dp * .30
    mesh('ground', np.stack([u * W, v * W, z], -1).reshape(-1, 3), grid_faces(n, n), ids=np.array([[0, 0]])); P = [stone(f'mc{i}', f'mc{i}', 4, .7, .20, 3) for i in range(8)] + [_blade(f'ms{i}', 1., .013, .12 * (i % 3), .3, part=3) for i in range(8)]; H = noise2('mu', 512, 2.3, 1, 60)
    pts = _place('mcA', W, 1500, (0, .001), (.003, .013), 8, 2.2, .5, .1) + [(*p[:2], .001, p[3], r.normal(0, .3), r.normal(0, .05), p[6], 8 + p[7], p[8]) for p in _place('mst', W, 420, (0, .001), (.03, .2), 8, 1.8)]; scatter(W, P, _on(pts, H, .012, W), 'sc'); return W
def soil_brown():
    W = 2.; P = [stone(f'sb{i}', f'sb{i}', 5, .75, .28, 6) for i in range(12)]; h = noise2('sbh', 512, 1.8, 1, 50); h2 = noise2('sbh2', 1024, 1.15, 12); ground(W, 1300, lambda u, v: samp(h, u, v) * .007 + np.maximum(samp(h2, u, v), -.6) * .0013); r = rng('sb'); pts = []
    for n, s, p in ((21000, (.0014, .0045), 1.3), (3600, (.0045, .011), 1.8), (150, (.011, .026), 1.8)): pts += _place(f'sb{n}', W, n, (0, .0008), s, 12, p, .8, .1)
    Q = [_blade(f'sbs{i}', 1., .018, .15 * (i % 3), .3, part=3) for i in range(8)]; pts += [(p[0], p[1], .002, p[3], r.normal(0, .3), r.normal(0, .08), p[6], 12 + p[7], p[8]) for p in _place('sbst', W, 420, (0, .01), (.03, .13), 8, 1.6)]; scatter(W, P + Q, _on(pts, h, .007, W), 'sc'); return W
