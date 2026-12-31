"""Paints the building surfaces (original, numpy only). /opt/blender/bin/python assets-src/buildings/btex.py [names]
Writes SourceArt/buildings/textures/T_<name>_BC.png|jpg (alpha = paint mask, where the tint applies), _N.jpg (DirectX, green down), _ORM.jpg.
The bricks, boards and shingles themselves are geometry: these are the surfaces OF them, so nothing repeats visibly."""
import numpy as np, os, sys, zlib
from PIL import Image, ImageDraw, ImageFilter
ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..')); OUT = os.path.join(ROOT, 'unreal/BonnieClyde/SourceArt/buildings/textures')
N = 2048
Y, X = np.mgrid[0:N, 0:N].astype('f4') / N
K = np.fft.rfftfreq(N) * N; KY = np.fft.fftfreq(N) * N
def seed(s): return np.random.default_rng(zlib.crc32(str(s).encode()))
def noise(s, beta=1.8, lo=1, hi=9999, ax=1., ay=1.):
    """Tileable noise, mean 0, std 1. ax, ay < 1 stretch it along x or y."""
    f = np.fft.rfft2(seed(s).standard_normal((N, N)).astype('f4')); r = np.hypot(K[None] / ax, KY[:, None] / ay); r[0, 0] = 1
    a = np.where((r >= lo) & (r <= hi), np.maximum(r, 1) ** -beta, 0).astype('f4'); o = np.fft.irfft2(f * a, s=(N, N)).astype('f4'); return o / (o.std() + 1e-9)
def u01(n, k=.22): return np.clip(.5 + n * k, 0, 1)
def sm(a, b, x): t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)
def C(h): return np.array([int(h[i:i + 2], 16) for i in (0, 2, 4)], 'f4') / 255
def flat(h): return np.ones((N, N, 3), 'f4') * C(h)
def mix(a, b, t): t = np.asarray(t, 'f4'); return a + (b - a) * (t[..., None] if t.ndim == 2 else t)
def mul(c, k): return c * np.asarray(k)[..., None]
def warp(a, dx, dy):
    """Samples tile a at displaced places (fractions of the tile)."""
    i = ((X + dx) * N).astype('i4') % N; j = ((Y + dy) * N).astype('i4') % N; return a[j, i]
def blur(h, r):
    g = np.exp(-2 * (np.pi * r / N) ** 2 * (K[None] ** 2 + KY[:, None] ** 2)); return np.fft.irfft2(np.fft.rfft2(h) * g, s=(N, N)).astype('f4')
def spots(s, n, r0, r1, power=2.):
    """Distance field 0..1 of n scattered round marks (1 at the centre), radii in fractions of the tile."""
    q = seed(s); o = np.zeros((N, N), 'f4')
    for x, y, r in zip(q.random(n), q.random(n), r0 + (r1 - r0) * q.random(n) ** power):
        R = max(2, int(r * N)); t = np.arange(-R, R + 1); d = np.clip(1 - np.hypot(t[None], t[:, None]) / R, 0, 1); ii = (t + int(x * N)) % N; jj = (t + int(y * N)) % N; o[np.ix_(jj, ii)] = np.maximum(o[np.ix_(jj, ii)], d)
    return o
def cracks(s, n, step=.004, length=.5, width=1.3, branch=.02):
    """Wandering hairlines, 0..1."""
    q = seed(s); im = Image.new('L', (N * 2, N * 2)); d = ImageDraw.Draw(im); todo = [(q.random(), q.random(), q.random() * 6.28, length) for _ in range(n)]
    while todo:
        x, y, a, L = todo.pop(); w = 2 * width * min(1, L / length + .3)
        while L > 0:
            a += q.normal(0, .32); x2, y2 = x + np.cos(a) * step, y + np.sin(a) * step
            for ox in (-1, 0, 1):
                for oy in (-1, 0, 1):
                    if -.05 < x + ox < 1.05 and -.05 < y + oy < 1.05: d.line([((x + ox) * 2 * N, (y + oy) * 2 * N), ((x2 + ox) * 2 * N, (y2 + oy) * 2 * N)], fill=255, width=max(1, int(w)))
            x, y = x2 % 1, y2 % 1; L -= step
            if q.random() < branch: todo.append((x, y, a + q.choice([-1, 1]) * q.uniform(.6, 1.4), L * .5))
    return np.asarray(im.resize((N, N), Image.LANCZOS), 'f4') / 255
AVG = {}
def save(name, col, h, rough, metal=0., tile=1., alpha=None, ao=1., size=N, detail=1.):
    """h: height in METRES over a tile of `tile` metres. col: sRGB."""
    px = tile / N; dx = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) / (2 * px) * detail; dy = (np.roll(h, -1, 0) - np.roll(h, 1, 0)) / (2 * px) * detail   # dy: picture downwards
    n = np.stack([-dx, -dy, np.ones_like(h)], -1); n /= np.linalg.norm(n, axis=-1, keepdims=True)                                   # DirectX: green points down the picture
    occ = np.clip(1 - np.clip(blur(h, .004 / px) - h, 0, 1) * 220 * ao, .3, 1); col = np.clip(mul(col, .55 + .45 * occ), 0, 1)
    def put(a, suf, q):
        im = Image.fromarray((np.clip(a, 0, 1) * 255 + .5).astype('uint8'))
        if size != N: im = im.resize((size, size), Image.LANCZOS)
        f = f'{OUT}/T_{name}_{suf}'
        if a.shape[-1] == 4: im.save(f + '.png', optimize=False, compress_level=7)
        else: im.save(f + '.jpg', quality=q, subsampling=0)
    if alpha is not None: put(np.dstack([col, alpha]), 'BC', 0)
    else: put(col, 'BC', 92)
    put(n * .5 + .5, 'N', 94); put(np.stack([occ, np.broadcast_to(rough, h.shape), np.broadcast_to(metal, h.shape)], -1), 'ORM', 88)
    print(name, np.round((col ** 2.2).mean((0, 1)), 3).tolist(), sum(os.path.getsize(os.path.join(OUT, f)) for f in os.listdir(OUT) if f.startswith(f'T_{name}_')) // 1024, 'KB', flush=True)

def brick():
    """Fired clay, near neutral so the palette colours it. Tile .8 m."""
    lo = noise('b1', 1.6, 2, 60); fine = noise('b2', .55, 60); mid = noise('b3', 1., 20, 400); fold = noise('b4', 1.4, 8, 300, .25, 1.)
    pits = spots('bp', 5200, .0008, .0055, 3); grit = spots('bg', 9000, .0006, .0022, 2); q = seed('bgc').random()
    h = lo * .00022 + mid * .00013 + fine * .00006 + fold * .00016 - sm(.05, .8, pits) * .0016 + sm(0, .6, grit) * .0004
    c = flat('ddd4cc'); c = mul(c, .93 + .07 * lo + .045 * mid + .055 * fine); c = mix(c, C('9d8f88'), sm(.8, 2.4, lo + .5 * mid) * .55); c = mix(c, C('ece2d2'), sm(1.1, 2.6, noise('b5', 1.5, 3, 200) + .3 * fine) * .4)
    c = mix(c, C('6f635d'), sm(.15, .8, pits) * .6); dk = sm(.2, .8, spots('bk', 700, .001, .006, 2)); c = mix(c, C('4a4342'), dk * .7); c = mix(c, C('f3e7d6'), sm(.2, .7, spots('bw', 900, .0008, .004, 2)) * .5)
    save('brick', c, h, .86 + .05 * u01(mid) - .10 * dk, tile=.8)
def mortar():
    lo = noise('m1', 1.7, 2, 80); fine = noise('m2', .35, 90); grit = spots('mg', 16000, .0008, .003, 2); hole = spots('mh', 1800, .001, .006, 2)
    c = mul(flat('b5aa99'), .92 + .06 * lo + .07 * fine); c = mix(c, C('7c7063'), sm(.4, 2., lo) * .45); c = mix(c, C('ded3bf'), sm(.3, .9, grit) * .5 * (seed('mm').random() + .3)); c = mix(c, C('6d6257'), sm(.2, .8, hole) * .6)
    save('mortar', c, lo * .0004 + fine * .00011 + sm(0, .7, grit) * .0006 - sm(0, .8, hole) * .0015, .95 + 0 * lo, tile=.8, size=1024)
def limestone():
    """Sawn and weathered pale limestone with faint bedding and shell pits. Tile 1.6 m."""
    lo = noise('l1', 1.9, 1, 40); bed = noise('l2', 1.5, 3, 200, .12, 1); fine = noise('l3', .6, 80); mid = noise('l4', 1.1, 20, 500); pits = spots('lp', 5200, .0006, .0045, 3); tool = noise('l5', .2, 200, 800, 1, .08)
    c = mul(flat('c3b9a3'), .95 + .045 * lo + .05 * bed + .03 * fine + .03 * mid); c = mix(c, C('a08f73'), sm(.5, 2.2, bed + .5 * lo) * .35); c = mix(c, C('77705f'), sm(.6, 2.4, noise('l6', 1.8, 2, 200, 1, .35)) * .4); c = mix(c, C('5b5447'), sm(.15, .8, pits) * .6); c = mix(c, C('e0d9c8'), sm(1.2, 2.6, noise('l7', 1.6, 3, 100)) * .4)
    save('limestone', c, lo * .0005 + mid * .00022 + bed * .00012 + fine * .00006 + tool * .00006 - sm(.05, .8, pits) * .0022, .84 + .05 * u01(mid), tile=1.6)
def fieldstone():
    """Split face of rusty grey-brown Ozark limestone. Tile 1.2 m."""
    a = noise('f1', 2.0, 2, 60); r = -np.abs(noise('f2', 1.7, 4, 200)); mid = noise('f3', 1.2, 20, 500); fine = noise('f4', .5, 90); lich = sm(.9, 1.5, noise('f5', 1.4, 6, 300) + .35 * fine)
    c = mul(flat('c3b8a6'), .93 + .08 * a + .05 * mid + .06 * fine); c = mix(c, C('9a7c5a'), sm(.6, 2.2, noise('f6', 1.8, 2, 90)) * .45); c = mix(c, C('6b6a66'), sm(.4, 1.9, noise('f7', 1.7, 2, 90)) * .55); c = mix(c, C('b9b8a4'), lich * .4); c = mix(c, C('43403a'), sm(1.5, 2.6, noise('f8', 1.3, 8, 300)) * .6)
    save('fieldstone', c, a * .0016 + r * .0016 + mid * .0006 + fine * .00012, .9 + 0 * a, tile=1.2)
def terracotta():
    """Cream glazed architectural terracotta: orange-peel glaze, crazing, chips to buff body. Tile 1.2 m."""
    lo = noise('t1', 1.8, 2, 60); peel = blur(noise('t2', .4, 80, 420), 2); cr = cracks('tc', 90, length=.35, width=.45, branch=.09); chip = sm(.45, .52, spots('tch', 130, .002, .012, 3) + .06 * noise('t3', 1., 30)); body = noise('t4', .8, 40)
    c = mul(flat('d9cdb1'), .97 + .025 * lo); c = mix(c, C('5e5342'), cr * .5); c = mix(c, C('8f826a'), sm(.7, 2.2, noise('t5', 1.7, 2, 200, 1, .3)) * .35); c = mix(c, mul(flat('b47e55'), .9 + .1 * body), chip); 
    save('terracotta', c, lo * .0002 + peel * .000035 - cr * .00006 - chip * (.0012 + .0003 * body), .30 + .55 * chip + .12 * u01(lo) + .15 * cr, tile=1.2)
def concrete():
    lo = noise('c1', 1.8, 1, 50); fine = noise('c2', .5, 80); holes = spots('ch', 2600, .0006, .004, 3); cr = cracks('cc', 5, length=.9, width=.9); board = noise('c3', 1., 6, 400, .05, 1)
    c = mul(flat('a59f93'), .94 + .06 * lo + .05 * fine + .03 * board); c = mix(c, C('6f685d'), sm(.4, 2.2, noise('c4', 1.7, 2, 200)) * .5); c = mix(c, C('4a453d'), np.maximum(sm(.2, .8, holes) * .7, cr * .75)); c = mix(c, C('c4bdae'), sm(1., 2.4, noise('c5', 1.4, 4, 200)) * .4)
    save('concrete', c, lo * .0006 + board * .00018 + fine * .00013 - sm(.1, .8, holes) * .002 - cr * .002, .9 + 0 * lo, tile=2.)
def _grain(s, f=1.):
    """Straight sawn grain along x. Returns ring colour 0..1, fibre, knots."""
    w = noise(s + 'w', 2.2, 1, 12, .10, 1) * .012; ph = (Y + w) * 90 * f + noise(s + 'p', 2., 1, 20, .08, 1) * 1.6; ring = .5 + .5 * np.sin(ph * 6.283); ring = ring ** 1.7; fib = noise(s + 'f', .75, 40, 1024, .035, 1); mid = noise(s + 'm', 1.2, 6, 300, .05, 1); return ring, fib, mid
def paintwood():
    """Old white lead paint on pine: brush marks, alligatoring, chips to grey wood. Tintable. Tile 1.2 m, grain along x."""
    ring, fib, mid = _grain('pw'); brush = noise('pb', .7, 60, 900, .03, 1); lo = noise('pl', 1.8, 1, 60); chipn = noise('pc', 1.25, 5, 700, .33, 1) + .45 * fib + .35 * (ring - .5); chip = sm(1.62, 1.72, chipn); near = sm(1.15, 1.65, chipn)
    al = cracks('pa', 160, length=.22, width=.5, branch=.05); al = np.maximum(al, sm(1.9, 2.6, noise('pal', .5, 60, 500, .05, 1)))
    wood = mix(flat('9a8c7b'), C('5a4d40'), np.clip(.5 * ring + .2 * fib + .15, 0, 1)); wood = mul(wood, .95 + .08 * mid)
    p = mul(flat('e6e2d8'), .97 + .02 * brush + .025 * lo); p = mix(p, C('b8ad98'), near * .35 + sm(.8, 2.4, noise('pd', 1.6, 2, 200)) * .28); p = mix(p, C('57504a'), al * .45 * (1 - chip)); c = mix(p, wood, chip)
    save('paintwood', c, ring * .00012 + fib * .00005 + brush * .00005 + (1 - chip) * .00035 - al * .00018, .5 + .1 * u01(lo) + .32 * chip + .12 * near, tile=1.2, alpha=1 - chip * .95)
def paintwood_new():
    """The same wood, kept up: city shopfronts and sashes."""
    ring, fib, mid = _grain('pn'); brush = noise('nb', .7, 60, 900, .03, 1); lo = noise('nl', 1.8, 1, 60); cn = noise('nc', 1.2, 8, 700, .4, 1) + .4 * fib; chip = sm(3.05, 3.15, cn); p = mul(flat('e8e4db'), .975 + .018 * brush + .02 * lo); p = mix(p, C('a89c86'), sm(.9, 2.5, noise('nd', 1.6, 2, 200)) * .3)
    c = mix(p, mix(flat('7d6a52'), C('4d4032'), ring), chip); save('paintwood_new', c, ring * .00005 + brush * .00005 + (1 - chip) * .0003, .38 + .1 * u01(lo) + .4 * chip, tile=1.2, alpha=1 - chip * .95, size=1024)
def rawwood():
    """Weathered, silvered, checked barn boards. Tile 1.6 m, grain along x."""
    ring, fib, mid = _grain('rw', .8); lo = noise('rl', 1.8, 1, 50); chk = sm(1.7, 2.3, noise('rk', .75, 20, 700, .02, 1)); kn = spots('rn', 26, .006, .017, 1)
    c = mix(flat('9c9284'), C('60564b'), np.clip(.45 * ring + .18 * fib + .2, 0, 1)); c = mix(c, C('7d5f42'), sm(.3, 1.9, noise('rb', 1.8, 1, 60, .3, 1)) * .55); c = mul(c, .94 + .07 * mid + .04 * lo); c = mix(c, C('2c251e'), np.maximum(chk * .85, sm(.25, .7, kn) * .7))
    save('rawwood', c, -ring * .00045 + fib * .0002 - chk * .0022 + sm(0, .5, kn) * .0012, .9 + 0 * lo, tile=1.6)
def oakfloor():
    """Varnished oak and pine for floors and millwork, worn. Tintable is off. Tile 1.6 m, grain along x."""
    ring, fib, mid = _grain('ok', 1.2); lo = noise('ol', 1.8, 1, 40); pore = sm(1.3, 2.2, noise('op', .5, 100, 1024, .03, 1)); worn = sm(.5, 1.9, noise('ow', 1.6, 2, 120, .6, 1)); scr = cracks('os', 60, step=.02, length=.25, width=.4, branch=0)
    c = mix(flat('856443'), C('553b28'), np.clip(.5 * ring + .16 * fib + .2, 0, 1)); c = mul(c, .95 + .08 * mid); c = mix(c, C('2a1a10'), pore * .6); c = mix(c, C('8a7259'), worn * .18); c = mix(c, C('c0a27c'), scr * .3); c = mix(c, C('33241a'), sm(1.2, 2.6, lo) * .4)
    save('oakfloor', c, -pore * .00025 + ring * .00004 - scr * .0001, .36 + .035 * worn + .1 * pore, tile=1.6)
def plaster():
    """Interior lime plaster, painted, with trowel marks, hairlines, damp. Tintable. Tile 2.5 m."""
    lo = noise('q1', 2., 1, 30); tr = noise('q2', 1.6, 6, 120, .5, 1); fine = noise('q3', .7, 60); cr = cracks('qc', 9, length=.7, width=.6, branch=.03); st = sm(1., 2.2, noise('qs', 1.8, 1, 200, 1, .5)); fl = 0 * lo                                          # no broken places here: a tile repeats and they stood on every wall like the spots of a leopard
    c = mul(flat('dfd8c8'), .975 + .02 * lo + .012 * tr + .01 * fine); c = mix(c, C('a08a63'), st * .08); c = mix(c, C('6f6555'), cr * .6); c = mix(c, mul(flat('bcb3a3'), .95 + .06 * fine), fl)
    save('plaster', c, lo * .0009 + tr * .0004 + fine * .00008 - cr * .0012 - fl * .0012, .8 + .1 * fl - .06 * st, tile=2.5, alpha=1 - fl * .9)
def stucco():
    """Sand-float lime stucco, sun faded, patched. Tintable. Tile 2 m."""
    lo = noise('s1', 1.9, 1, 40); dash = blur(noise('s2', .35, 60, 500), 1.2); mid = noise('s3', 1.3, 8, 200); cr = cracks('sc', 9, length=.8, width=.8, branch=.03); patch = sm(2.6, 2.7, noise('sp', 1.4, 10, 200) + .06 * dash); st = sm(.5, 2., noise('st', 1.6, 2, 300, 1, .18))
    c = mul(flat('ddd4c2'), .96 + .03 * lo + .035 * dash + .02 * mid); c = mix(c, C('857660'), st * .10); c = mix(c, C('4d463b'), cr * .7); c = mix(c, mul(flat('a9a294'), .95 + .05 * dash), patch)
    save('stucco', c, lo * .0018 + mid * .0006 + dash * .00042 - cr * .003 + patch * .0012, .92 + 0 * lo, tile=2., alpha=1 - patch * .8)
def paintmetal():
    """Painted sheet metal and cast iron: runs, blisters, rust breaking through at chips. Tintable. Tile 1.2 m."""
    lo = noise('i1', 1.8, 1, 50); peel = blur(noise('i2', .5, 60, 400), 1.5); fine = noise('i3', .6, 60); n = noise('i4', 1.35, 5, 600) + .25 * fine; chip = sm(1.95, 2.03, n); halo = sm(1.35, 2., n); run = sm(.7, 2.2, noise('i5', 1.3, 5, 500, 1, .06)) * sm(.2, 1.5, noise('i6', 1.6, 2, 60))
    rust = mix(flat('6d3a1f'), C('32201a'), u01(noise('i7', 1.2, 10, 500), .3)); rust = mix(rust, C('a5622f'), sm(.8, 2., noise('i8', .9, 30)) * .6)
    c = mul(flat('dcd9d2'), .97 + .03 * lo + .01 * fine); c = mix(c, C('a86f45'), halo * .4 + run * .4); c = mix(c, rust, chip); save('paintmetal', c, lo * .0002 + peel * .00005 + halo * .00012 - chip * (.0003 - .0001 * fine), .42 + .1 * u01(lo) + .45 * chip + .15 * run, tile=1.2, alpha=(1 - chip) * (1 - .35 * run))
def tinceiling():
    """Pressed tin under many coats of oil paint: brush marks and a dull skin, no rust and no chips. Tintable. Tile 1.2 m."""
    lo = noise('ti1', 1.8, 1, 50); peel = blur(noise('ti2', .5, 60, 400), 1.5); brush = noise('ti3', .7, 60, 900, .08, 1); c = mul(flat('dcd9d2'), .975 + .02 * lo + .012 * brush)
    save('tinceiling', c, lo * .0002 + peel * .00005 + brush * .00004, .46 + .08 * u01(lo), tile=1.2, alpha=np.ones((N, N), 'f4'), size=1024)
def galv():
    """Galvanised sheet gone dull, with spangle, white rust and red rust. Tile 1.5 m."""
    q = seed('gv'); m = 900; pts = np.stack([q.random(m), q.random(m)], 1); from_ = np.zeros((N, N), 'f4')
    from scipy.spatial import cKDTree
    P = np.concatenate([pts + (a, b) for a in (-1, 0, 1) for b in (-1, 0, 1)]); w = noise('gw', 1.5, 10, 200) * .003; idx = cKDTree(P).query(np.stack([(X + w).ravel(), (Y + w).ravel()], 1), workers=2)[1].reshape(N, N) % m; sp = q.random(m).astype('f4')[idx]
    lo = noise('g1', 1.8, 1, 50); fine = noise('g2', .7, 40); rn = noise('g3', 1.4, 3, 500) + .3 * noise('g4', 1.3, 5, 400, 1, .08); red = sm(1.9, 2.5, rn); wh = sm(.6, 2., noise('g5', 1.2, 6, 400))
    c = mul(flat('8f9290'), .9 + .16 * (sp - .5) + .05 * lo + .02 * fine); c = mix(c, C('b9b9b2'), wh * .4); c = mix(c, C('8a5232'), sm(1.2, 2.1, rn) * .35); c = mix(c, mix(flat('74401f'), C('3d251a'), u01(fine, .3)), red)
    save('galv', c, lo * .0006 + fine * .00004 + red * .00015, .48 + .1 * sp + .2 * wh + .3 * red, .85 * (1 - red) * (1 - .5 * wh), tile=1.5)
def rusttin():
    lo = noise('u1', 1.7, 1, 60); fine = noise('u2', .7, 40); run = noise('u3', 1.3, 4, 500, 1, .05); keep = sm(.9, 1.5, noise('u4', 1.6, 2, 300) + .4 * run); c = mix(flat('6b4632'), C('3b2a22'), u01(lo + .5 * fine, .3)); c = mix(c, C('8f6444'), sm(.6, 2., run + .4 * fine) * .45); c = mix(c, C('9a7f63'), sm(1.2, 2.5, fine) * .3); c = mix(c, mul(flat('86857f'), .95 + .06 * fine), keep * .85)
    save('rusttin', c, lo * .0005 + fine * .00012, .85 - .3 * keep, .75 * keep, tile=1.5)
def copper():
    lo = noise('v1', 1.7, 2, 80); run = noise('v2', 1.3, 4, 500, 1, .06); fine = noise('v3', .7, 40); br = sm(.6, 1.7, lo + .5 * run); c = mix(flat('7fa392'), C('5a7f72'), u01(run + .4 * fine, .3)); c = mix(c, mul(flat('4c3a2a'), .95 + .06 * fine), br); save('copper', c, lo * .0003 + fine * .00005, .72 - .2 * br, .6 * br, tile=1.5, size=1024)
def bronze():
    """Statuary bronze doors: dark brown patina, rubbed bright on ridges, faint green in runs."""
    lo = noise('z1', 1.7, 2, 80); run = noise('z2', 1.3, 4, 500, 1, .06); fine = noise('z3', .7, 40); c = mul(flat('5a4530'), .95 + .08 * lo + .05 * fine); c = mix(c, C('9a7546'), sm(1.1, 2.6, lo + .4 * fine) * .5); g = sm(1.3, 2.4, run); c = mix(c, C('5f7a68'), g * .5); save('bronze', c, lo * .0002 + fine * .00004, .42 + .08 * u01(lo) + .25 * g, .9 * (1 - .7 * g), tile=1.5, size=1024)
def tar():
    """Built-up tar roof: mopped seams, alligator cracks, embedded gravel. Tile 2.5 m."""
    lo = noise('a1', 1.9, 1, 40); fine = noise('a2', .5, 60); gr = spots('ag', 26000, .0012, .0036, 1); dens = sm(-.6, 1.2, noise('a3', 1.7, 1, 40)); g = sm(.05, .5, gr) * (seed('agm').random((N, N)) * 0 + 1) * dens; idc = u01(noise('a4', 0, 150, 500), .3); cr = cracks('ac', 40, length=.35, width=.9, branch=.06); mop = noise('a5', 1.6, 3, 90, .2, 1)
    c = mul(flat('3b3834'), .95 + .08 * lo + .08 * fine + .05 * mop); c = mix(c, C('6b6459'), sm(.2, 1.8, lo) * .45); c = mix(c, mix(flat('8a8274'), C('5d5a55'), idc), g * .92); c = mix(c, C('1c1a18'), cr * (1 - g) * .8)
    save('tar', c, lo * .003 + mop * .0008 + np.sqrt(np.clip(gr, 0, 1)) * dens * .0035 - cr * .0015, .72 + .2 * g + .1 * u01(lo), tile=2.5)
def asphalt():
    """Mineral-surfaced asphalt shingle or roll roofing. Tintable. Tile 1 m."""
    gr = noise('h1', 0, 250, 700); lo = noise('h2', 1.7, 2, 80); bald = sm(1.5, 2.2, lo + .3 * noise('h3', 1., 20)); idc = u01(gr, .3); c = mix(flat('b9b3a8'), C('6f6a64'), idc); c = mix(c, C('3a3632'), bald * .8); c = mul(c, .95 + .06 * lo); save('asphalt', c, gr * .00022 * (1 - bald) + lo * .0004, .93 - .1 * bald, tile=1., alpha=1 - bald * .8, size=1024)
def cedar():
    ring, fib, mid = _grain('cd', 1.6); chk = sm(1.5, 2.2, noise('ck', .75, 20, 700, .025, 1)); lo = noise('cl', 1.7, 1, 60); moss = sm(1.5, 2.3, noise('cm', 1.4, 4, 300)); c = mix(flat('8b8175'), C('4f453b'), np.clip(.5 * ring + .2 * fib + .2, 0, 1)); c = mix(c, C('775338'), sm(.2, 1.8, lo) * .5); c = mix(c, C('211b16'), chk * .8); c = mix(c, C('5b5f3c'), moss * .45); save('cedar', c, -ring * .0005 + fib * .0002 - chk * .002, .92 + 0 * lo, tile=1.2, size=1024)
def claytile():
    lo = noise('y1', 1.7, 2, 80); fine = noise('y2', .6, 50); c = mul(flat('a85f3c'), .95 + .08 * lo + .05 * fine); c = mix(c, C('6d4a38'), sm(.5, 2., noise('y3', 1.6, 2, 120)) * .5); c = mix(c, C('c9a184'), sm(1., 2.5, noise('y4', 1.3, 6, 300)) * .45); c = mix(c, C('4b4a3e'), sm(1.2, 2.2, noise('y5', 1.4, 4, 300)) * .5); save('claytile', c, lo * .0005 + fine * .0001, .85 + 0 * lo, tile=1.2, size=1024)
def marble():
    """White-grey veined marble, honed by use. Tile 2 m."""
    w = noise('mb1', 2., 1, 30) * .05; v = np.abs(warp(noise('mb2', 1.9, 2, 80), w, noise('mb3', 2., 1, 30) * .05)); v2 = np.abs(warp(noise('mb4', 1.7, 4, 200), w, w)); lo = noise('mb5', 1.9, 1, 30); c = mul(flat('d6d2c8'), .97 + .025 * lo); c = mix(c, C('7b7d7d'), np.clip(np.exp(-v / .05) * .55 + np.exp(-v2 / .05) * .28, 0, 1)); c = mix(c, C('b7a684'), sm(.8, 2.4, noise('mb6', 1.8, 1, 60)) * .3); save('marble', c, lo * .00005, .24 + .12 * u01(noise('mb7', 1.5, 3, 200)), tile=2.)
def hextile():
    """1 inch white unglazed hexagon mosaic with black flowers, dirty joints. Tile 1.04 m."""
    nx = 40; a = 1.0; ny = 46; px = X * nx; py = Y * ny; best = np.full((N, N), 9e9, 'f4'); sec = best.copy(); ii = np.zeros((N, N), 'i4'); jj = ii.copy(); r0 = np.floor(py).astype('i4')
    for dr in (-1, 0, 1):
        r = r0 + dr; o = (r % 2) * .5; c0 = np.floor(px - o).astype('i4')
        for dc in (0, 1): cx = c0 + dc + o; d = np.hypot(px - cx, (py - r) * nx / ny); s = d < best; sec = np.where(s, best, np.minimum(sec, d)); ii = np.where(s, (c0 + dc) % nx, ii); jj = np.where(s, r % ny, jj); best = np.where(s, d, best)
    e = (sec - best) / 2; t = sm(.035, .075, e); q = seed('hx'); tone = q.random((ny, nx)).astype('f4')[jj, ii]; bl = ((ii % 8 == 0) & (jj % 8 == 0)) | ((ii % 8 == 4) & (jj % 8 == 4)); lo = noise('hx1', 1.7, 1, 60); c = mix(flat('dbd5c6'), C('24252a'), bl.astype('f4') * .93); c = mul(c, .9 + .12 * tone + .03 * lo); c = mix(mul(flat('6d6252'), .9 + .1 * lo), c, t); c = mix(c, C('8a7a60'), sm(.4, 2.2, lo) * .28)
    lost = (q.random((ny, nx)) > .996)[jj, ii]; c = np.where((lost)[..., None], c * .4, c); save('hextile', c, t * .0011 * np.where(lost, 0, 1) + tone * .0002 + lo * .0002, .55 + .35 * (1 - t), tile=1.04)
def lino():
    """Worn printed linoleum, checked in brown and cream. Tile 1.22 m."""
    k = ((np.floor(X * 8) + np.floor(Y * 8)) % 2); lo = noise('n1', 1.6, 1, 60); mar = noise('n2', 1.2, 10, 500, .4, 1); c = mix(flat('b9a57e'), C('5a3a2a'), k); c = mul(c, .95 + .06 * mar); w = sm(.7, 1.8, lo); c = mix(c, C('6e5a44'), w * .75); c = mix(c, C('2f2620'), cracks('nc', 14, length=.3, width=.7) * .7); save('lino', c, lo * .0003 - w * .0004, .42 + .3 * w, tile=1.22, size=1024)
def canvas():
    """Heavy duck awning cloth: weave, fade, water marks. Tintable. Tile .8 m."""
    f = 300; wv = np.sin(X * f * 6.283) * .5 + np.sin(Y * f * 6.283) * .5; lo = noise('w1', 1.7, 1, 60); c = mul(flat('dcd6c8'), .95 + .035 * wv + .03 * lo); st = sm(.6, 1.9, noise('w2', 1.5, 2, 200, 1, .4)); c = mix(c, C('8d7f66'), st * .4); save('canvas', c, wv * .00012 + lo * .0006, .93 + 0 * lo, tile=.8, alpha=np.ones((N, N), 'f4'), size=1024)
def wallpaper():
    """Faded floral stripe, water stains, lifting seams. Tile 1.04 m (two .52 m rolls)."""
    im = Image.new('RGB', (N, N), '#cdbf9d'); d = ImageDraw.Draw(im)
    for k in range(8): x = k * N // 8; d.rectangle([x, 0, x + N // 16, N], fill='#c3b48f'); d.line([(x, 0), (x, N)], fill='#8d8a63', width=3); d.line([(x + N // 16, 0), (x + N // 16, N)], fill='#8d8a63', width=3)
    q = seed('wp')
    for k in range(8):
        for j in range(8):
            cx = k * N // 8 + N // 32 + (N // 16); cy = (j * N // 8 + (k % 2) * N // 16) % N
            for oy in (0, -N, N):
                y = cy + oy; pts = [(cx + 14 * np.sin(t / 9), y + t * 2) for t in range(-52, 52)]; d.line(pts, fill='#6e7a55', width=5)
                for a in range(0, 360, 30): r = 30; d.ellipse([cx + r * np.cos(np.radians(a)) * .8 - 15, y + r * np.sin(np.radians(a)) * .8 - 15, cx + r * np.cos(np.radians(a)) * .8 + 15, y + r * np.sin(np.radians(a)) * .8 + 15], fill='#a3584d' if a % 60 else '#b46f60')
                d.ellipse([cx - 14, y - 14, cx + 14, y + 14], fill='#d9b48a')
                for s in (-1, 1): d.ellipse([cx + s * 34 - 20, y + 50, cx + s * 34 + 20, y + 72], fill='#7d8961')
    a = np.asarray(im.filter(ImageFilter.GaussianBlur(1.6)), 'f4') / 255; lo = noise('wq', 1.8, 1, 40); fine = noise('wf', .5, 100); a = mix(a, C('c9b88f'), .34 + .1 * u01(lo)); a = mul(a, .97 + .015 * fine); st = sm(.9, 1.6, noise('ws', 1.8, 1, 200)); a = mix(a, C('9a7c4c'), st * .07); ed = sm(.0025, .0008, np.minimum(np.abs((X * 2) % 1 - .001), 1 - (X * 2) % 1) / 2); a = mix(a, C('6d5d42'), ed * .7)
    save('wallpaper', a, lo * .0008 + ed * .0006 + fine * .00002, .82 + 0 * lo, tile=1.04)
def curtain():
    f = 220; wv = np.sin(X * f * 6.283) * .5 + np.sin(Y * f * 6.283) * .5; lo = noise('k1', 1.6, 1, 60); c = mul(flat('d8cfba'), .94 + .05 * wv + .04 * lo); save('curtain', c, wv * .0001, .92 + 0 * lo, tile=.6, alpha=np.ones((N, N), 'f4'), size=1024)
ALL = [brick, mortar, limestone, fieldstone, terracotta, concrete, paintwood, paintwood_new, rawwood, oakfloor, plaster, stucco, paintmetal, tinceiling, galv, rusttin, copper, bronze, tar, asphalt, cedar, claytile, marble, hextile, lino, canvas, wallpaper, curtain]
if __name__ == '__main__':
    pick = sys.argv[1:]; os.makedirs(OUT, exist_ok=True)
    for f in ALL:
        if not pick or f.__name__ in pick: f()
    q = [f.__name__ for f in ALL]; S = 380; sh = Image.new('RGB', (S * 7, S * 4))
    for i, n in enumerate(q):
        p = next((f'{OUT}/T_{n}_BC{e}' for e in ('.png', '.jpg') if os.path.exists(f'{OUT}/T_{n}_BC{e}')), None)
        if p: sh.paste(Image.open(p).convert('RGB').resize((S, S), Image.LANCZOS), (i % 7 * S, i // 7 * S))
    sh.save(ROOT + '/shots/blender/buildings/textures.png')
