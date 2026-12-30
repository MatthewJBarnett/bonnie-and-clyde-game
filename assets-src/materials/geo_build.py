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
    """Rough upright farm boards seen sideways here; wood.py turns them upright."""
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
