"""Paints the shared, tileable building textures (original, numpy only). tools/blender.sh assets-src/buildings/tex.py [names]
Writes public/assets/buildings/tex/<name>_{c,n,m}.webp : colour, normal (OpenGL), occlusion-roughness-metal."""
import numpy as np, os, sys, zlib
from PIL import Image
ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..')); OUT = os.path.join(ROOT, 'public/assets/buildings/tex')
N = 1024
Y, X = np.mgrid[0:N, 0:N] / N          # y runs down the picture
def seed(s): return np.random.default_rng(zlib.crc32(str(s).encode()))
def noise(s, beta=1.8, fmin=1, ax=1., ay=1., fmax=9999):
    """Tileable filtered noise, roughly 0..1 around .5. ax/ay below 1 stretches it along that axis."""
    f = np.fft.fft2(seed(s).standard_normal((N, N))); k = np.fft.fftfreq(N) * N; r = np.hypot(k[None] / ax, k[:, None] / ay)
    a = np.where((r >= fmin) & (r < fmax), 1 / np.maximum(r, 1) ** beta, 0); n = np.fft.ifft2(f * a).real; return np.clip(n / (n.std() + 1e-9) * .18 + .5, 0, 1)
def sm(a, b, x): t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)
def C(h): return np.array([int(h[i:i + 2], 16) for i in (0, 2, 4)]) / 255
def mix(a, b, t): t = np.asarray(t); return a + (b - a) * (t[..., None] if t.ndim == 2 else t)
def flat(h): return np.ones((N, N, 3)) * C(h)
def blur(h, r):
    k = np.fft.fftfreq(N); g = np.exp(-2 * (np.pi * r) ** 2 * (k[None] ** 2 + k[:, None] ** 2)); return np.fft.ifft2(np.fft.fft2(h) * g).real
def save(name, col, h, rough, metal=0., depth=.01, tile=2., size=N, ao=1.):
    """h is height 0..1 meaning `depth` metres over a tile of `tile` metres."""
    px = tile / N; dx = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) * depth / (2 * px); dy = (np.roll(h, -1, 0) - np.roll(h, 1, 0)) * depth / (2 * px)
    n = np.stack([-dx, dy, np.ones_like(h)], -1); n /= np.linalg.norm(n, axis=-1, keepdims=True)
    cav = np.clip(1 - np.clip(blur(h, 6) - h, 0, 1) * 1.6 * ao, .25, 1); col = col * (1 - .45 * (1 - cav))[..., None]
    m = np.stack([cav, np.broadcast_to(rough, h.shape), np.broadcast_to(metal, h.shape)], -1)
    for a, s, q, sz in ((np.clip(col, 0, 1), 'c', 82, size), (n * .5 + .5, 'n', 80, size), (np.clip(m, 0, 1), 'm', 72, size // 2)):
        im = Image.fromarray((a * 255 + .5).astype('uint8'))
        if sz != N: im = im.resize((sz, sz), Image.LANCZOS)
        im.save(f'{OUT}/{name}_{s}.webp', quality=q, method=5)
    print(name, sum(os.path.getsize(f'{OUT}/{name}_{s}.webp') for s in 'cnm') // 1024, 'KB', flush=True)

def cells_brick(name, pal, mortar, header=True, soot=.35):
    rng = seed(name); rows, cols = 30, 9; wob = (noise(name + 'w', 1.2, 8) - .5) * .0022; wob2 = (noise(name + 'v', 1.2, 8) - .5) * .0022
    y = (Y + wob) * rows; r = np.floor(y).astype(int) % rows; fy = y - np.floor(y); hd = (r % 6 == 5) if header else np.zeros_like(r, bool)
    n = np.where(hd, cols * 2, cols); off = np.where(hd, .25, (r % 2) * .5); x = (X + wob2) * n + off; c = np.floor(x).astype(int) % n; fx = x - np.floor(x)
    ex = np.minimum(fx, 1 - fx) * 2 / n; ey = np.minimum(fy, 1 - fy) * 2 / rows; jig = noise(name + 'j', .9, 20); e = np.minimum(ex, ey) - .0038 - (jig - .5) * .004
    corner = np.hypot(np.minimum(ex - .009, 0), np.minimum(ey - .009, 0)); e = np.minimum(e, .0052 - corner); mask = sm(0, .003, e)
    T = lambda k: seed(name + str(k)).random((rows, cols * 2))[r, c]
    a, b, d = T(1), T(2), T(3); P = [C(p) for p in pal]; col = mix(np.ones((N, N, 3)) * P[0], P[1], a); col = mix(col, P[2], (b > .72) * .8 * T(4)); col = mix(col, P[3], (d > .9) * .75)
    fine = noise(name + 'f', .7, 12); mid = noise(name + 'm', 1.5, 6); col = col * (.72 + .36 * fine + .2 * mid)[..., None]; col = mix(col, C('d8c9b4'), sm(.72, .9, noise(name + 'e', 1.7, 2)) * .16)
    mc = mix(flat(mortar), C('6f675c'), noise(name + 'mm', 1., 6) * .8) * (.8 + .4 * fine)[..., None]
    col = mix(mc, col, mask); s = sm(.5, .9, noise(name + 's', 2., 1, 2.5, 1)); col = mix(col, col * C('6a5f56'), s * soot)
    h = mask * (.72 + .12 * T(5) + .2 * (fine - .5) + (fx - .5) * (T(6) - .5) * .25) + (1 - mask) * .25 * fine
    save(name, col, h, .82 + .14 * (1 - mask) - .06 * a, depth=.011)
def brick_red(): cells_brick('brick_red', ['7d4737', '6a392c', '8f5b46', '46302c'], '9c9181')
def brick_tan(): cells_brick('brick_tan', ['b39c7a', 'a08a6b', 'c0ad8c', '806850'], 'aaa08f', header=False, soot=.25)

def clapboard():
    n = 16; y = Y * n; r = np.floor(y).astype(int); f = y - r; g = noise('cg', 1.1, 3, .12, 1); g2 = noise('cg2', .8, 14, .08, 1)
    T = lambda k: seed('clap%d' % k).random(n)[r]; jx = seed('clapj').random(n)[r]; dj = np.abs((X - jx + .5) % 1 - .5) * 2
    h = f * .72 + .12 * g2 + .08 * T(1); h = h * sm(0, .0022, dj); lap = sm(0, .05, f) ; h *= lap
    paint = flat('e3ded0') * (.93 + .09 * T(2))[..., None] * (.93 + .12 * g)[..., None]
    wood = mix(flat('8d8073'), C('5d5147'), g2 * 1.2 - .1)
    chip = sm(.72, .76, noise('cc', 1.0, 6, .35, 1) * .75 + .25 * g2 + .10 * sm(.75, 1, f) + .05 * sm(.03, .0, dj)); col = mix(paint, wood, chip)
    dirt = sm(.5, .95, noise('cd', 1.6, 2, 3, .5)); col = mix(col, col * C('b9a88e'), dirt * .4 + .25 * sm(.7, 1, f)); col = col * (.35 + .65 * lap)[..., None]
    for k in range(n):
        for q in (jx[int(k * N / n), 0] + .012, jx[int(k * N / n), 0] - .012, jx[int(k * N / n), 0] + .4):
            d = np.hypot((X - q % 1) * 2, (Y - (k + .78) / n) * 2); col = mix(col, C('6d4a33'), sm(.006, .003, d) * .8)
    save('clapboard', col, h - chip * .05, .62 + .3 * chip, depth=.016)

def _boards(name, n, painted):
    x = X * n; r = np.floor(x).astype(int) % n; f = x - np.floor(x); T = lambda k: seed('bd%d' % k).random(n)[r]
    warp = (noise('bdw', 2., 1, 1, .3) - .5) * .10; g = noise('bdg', 1.0, 6, 1, .045); g2 = noise('bdh', .6, 30, 1, .03)
    gx = (X + warp * .25 + T(1)) * 60; ring = .5 + .5 * np.sin(gx * 6.28 + 9 * noise('bdr', 1.8, 1, 1, .15))
    e = np.minimum(f, 1 - f) * 2 / n; gap = sm(.0035, .0075, e + (g2 - .5) * .002)
    wood = mix(flat('93877a'), C('5b4c40'), np.clip(ring * .35 + g * .8 - .15, 0, 1)); wood *= (.78 + .42 * T(2))[..., None]; wood = mix(wood, C('7a5a3e'), sm(.5, .85, T(3) * .6 + .4 * noise('bdb', 1.6, 2, 1, .3)) * .45)
    col = wood; h = gap * (.7 + .2 * T(4)) + .22 * (g2 - .5) - .1 * ring * gap; ro = .9
    for k in range(n * 2):  # knots
        q = seed('knot%d' % k).random(3); cx = (int(q[0] * n) + .3 + .4 * q[2]) / n; d = np.hypot(((X - cx + .5) % 1 - .5) * 2, ((Y - q[1] + .5) % 1 - .5) * 1.1); col = mix(col, C('33261d'), sm(.017, .006, d) * .8 * gap)
    if painted:
        keep = 1 - sm(.56, .62, noise('bp', 1.1, 4, 1, .25) * .7 + .3 * g2); red = mix(flat('7d2a20'), C('5c211b'), noise('br', 1.5, 2)) * (.82 + .25 * g + .1 * T(5))[..., None]; red = mix(red, C('a0705c'), sm(.55, .9, noise('bf', 1.7, 1)) * .35); col = mix(col, red, keep); h = h + keep * .06; ro = .9 - .12 * keep
    for yy in (.12, .62):
        for k in range(n):
            for o in (.25, .75):
                dx = (X - (k + o) / n) * 2; dy = (Y - yy) * 2; col = mix(col, C('2d211b'), sm(.007, .003, np.hypot(dx, dy))); col = mix(col, C('4b3527'), sm(.007, .0, np.abs(dx)) * sm(-.004, .004, dy) * sm(.2, 0., dy) * .45)
    save(name, mix(col * .22, col, gap), h, ro, depth=.014)
def boards(): _boards('boards', 11, False)
def barn_red(): _boards('barn_red', 9, True)

def _voro(name, gx, gy, jit=.8, sx=1., sy=1.):
    rng = seed(name); px, py, ids = [], [], []
    for j in range(gy):
        for i in range(gx): px.append((i + .5 + (j % 2) * .5 + (rng.random() - .5) * jit) / gx); py.append((j + .5 + (rng.random() - .5) * jit) / gy)
    w1 = (noise(name + 'a', 1.6, 4) - .5) * .02; w2 = (noise(name + 'b', 1.6, 4) - .5) * .02; f1 = np.full((N, N), 9.); f2 = f1.copy(); id_ = np.zeros((N, N), int)
    for k in range(len(px)):
        dx = np.abs((X + w1 - px[k] + .5) % 1 - .5) * gx * sx; dy = np.abs((Y + w2 - py[k] + .5) % 1 - .5) * gy * sy; d = (dx ** 3 + dy ** 3) ** (1 / 3); near = d < f1; f2 = np.where(near, f1, np.minimum(f2, d)); id_ = np.where(near, k, id_); f1 = np.where(near, d, f1)
    return f1, f2 - f1, id_
def stone_rubble():
    f1, e, i = _voro('rub', 6, 9, .75); T = lambda k: seed('rub%d' % k).random(54)[i]; fine = noise('rf', .8, 10); mid = noise('rm', 1.5, 4); m = sm(.06, .15, e + (fine - .5) * .06)
    col = mix(flat('a69a86'), C('7f776b'), T(1)); col = mix(col, C('ab9677'), (T(2) > .6) * .6); col = mix(col, C('6e5f52'), (T(3) > .78) * .7); col *= (.66 + .4 * fine + .28 * mid)[..., None]
    mor = flat('a39a8a') * (.7 + .45 * fine)[..., None]; col = mix(mor, col, m); col = mix(col, col * C('6b6354'), sm(.5, .9, noise('rs', 1.8, 1, 2, 1)) * .6)
    save('stone_rubble', col, m * (.45 + .3 * sm(.1, .6, e) + .25 * T(4)) + .22 * (fine - .5) + .14 * (mid - .5) * m, .88, depth=.03)
def limestone():  # coursed ashlar, 0.5 m courses, 1 m blocks
    r = np.floor(Y * 4).astype(int); fy = Y * 4 - r; x = X * 2 + (r % 2) * .5; c = np.floor(x).astype(int) % 2; fx = x - np.floor(x); e = np.minimum(np.minimum(fx, 1 - fx), np.minimum(fy, 1 - fy) * .5) * 1.; m = sm(.003, .0085, e)
    t = seed('lime').random((4, 2))[r, c]; fine = noise('lf', .7, 16); mid = noise('lm', 1.6, 3, .5, 1); col = mix(flat('c9bfa9'), C('b7aa92'), t) * (.84 + .2 * fine + .12 * mid)[..., None]
    col = mix(col, C('7e7364'), sm(.5, .95, noise('ls', 1.6, 2, 3, .35)) * .5); col = mix(flat('8b8172'), col, m); save('limestone', col, m * .8 + .1 * (fine - .5) + .05 * mid, .8, depth=.008)
def stone(): # plain, tintable (1 m)
    fine = noise('sf', .7, 14); mid = noise('sm', 1.6, 2); col = flat('e6e0d2') * (.84 + .2 * fine + .12 * mid)[..., None]; col = mix(col, C('8f8473'), sm(.55, .95, noise('ss', 1.5, 2, 2.5, .4)) * .28); pit = sm(.74, .8, noise('sp', .5, 30)); save('stone', mix(col, col * .7, pit), .6 + .3 * (fine - .5) - .3 * pit, .8, depth=.006, tile=1, size=512)
def stucco():
    fine = noise('uf', .55, 20, fmax=220); mid = noise('um', 1.4, 5); col = flat('dcd2ba') * (.82 + .16 * fine + .18 * mid)[..., None]; st = sm(.45, .95, noise('us', 1.6, 2, 3, .4)); col = mix(col, C('9a876b'), st * .5)
    ck = np.abs(noise('uk', 1.7, 2) - .5); cr = sm(.0035, .0008, ck) * sm(.55, .7, noise('uq', 2, 1)); col = mix(col, C('5c5043'), cr * .8); save('stucco', col, .5 + .5 * (fine - .5) + .3 * (mid - .5) - cr * .4, .9, depth=.012)
def concrete():
    fine = noise('kf', .6, 16); mid = noise('km', 1.6, 2); col = flat('9d968a') * (.76 + .22 * fine + .3 * mid)[..., None]; col = mix(col, C('5f574c'), sm(.55, .9, noise('ks', 1.5, 2)) * .55); ck = sm(.004, .001, np.abs(noise('kk', 1.8, 2) - .5)) * sm(.5, .65, noise('kq', 2, 1)); col = mix(col, C('3d372f'), ck * .8)
    save('concrete', col, .6 + .25 * (fine - .5) - .5 * ck, .9, depth=.006)
def plaster():
    mid = noise('pm', 1.8, 2); fine = noise('pf', .9, 8); col = flat('ddd4c0') * (.9 + .12 * mid + .06 * fine)[..., None]; col = mix(col, C('b39f7c'), sm(.6, .95, noise('ps', 1.8, 1)) * .4); ck = sm(.0025, .0005, np.abs(noise('pk', 1.8, 2) - .5)) * sm(.6, .7, noise('pq', 2, 1)); col = mix(col, C('77694f'), ck * .6); save('plaster', col, .5 + .2 * (mid - .5) - ck * .3, .88, depth=.005, size=512)
def shingle():
    n = 14; y = Y * n; r = np.floor(y).astype(int); f = y - r; h = np.zeros((N, N)); tone = np.zeros((N, N)); slot = np.ones((N, N))
    for k in range(n):
        rng = seed('sh%d' % k); w = rng.uniform(.6, 1.4, 11); ed = np.concatenate([[0], np.cumsum(w) / w.sum()]); x = (X + rng.random()) % 1; i = np.clip(np.searchsorted(ed, x[0]) - 1, 0, 10); d = np.minimum(x[0] - ed[i], ed[i + 1] - x[0]) * 2; b = r == k; t = rng.random(11)[i]; lft = rng.random(11)[i]
        slot = np.where(b, sm(.0015, .005, d)[None], slot); tone = np.where(b, t[None], tone); h = np.where(b, f * .75 + .25 * lft[None], h)
    g = noise('shg', .8, 10, 1, .12); lap = sm(0, .07, f); m = slot * lap; col = mix(flat('77695a'), C('4f473f'), tone) * (.7 + .5 * g)[..., None]; col = mix(col, C('8d8577'), sm(.4, .9, tone * .5 + .5 * noise('sh2', 1.5, 2)) * .4); col = mix(col, C('59603f'), sm(.62, .9, noise('shm', 1.5, 3)) * .45)
    save('shingle', col * (.25 + .75 * m)[..., None], h * m + .12 * (g - .5), .92, depth=.018)
def tar():
    f = noise('tf', .35, 30); mid = noise('tm', 1.7, 2); col = mix(flat('4a4742'), C('7c756a'), sm(.55, .75, f)) * (.7 + .5 * mid)[..., None]; seam = sm(.012, .004, np.abs(Y - .5) + .003 * f); col = mix(col, C('262422'), seam * .8); save('tar', col, .4 + .8 * (f - .5) + seam * .3, .95, depth=.012, size=512)
def corrugated():
    n = 26; s = .5 + .5 * np.cos(X * n * 2 * np.pi); ax = np.floor(X * 3); T = seed('co').random((2, 3))[np.floor(Y * 2).astype(int), ax.astype(int)]; col = flat('9a9c98') * (.82 + .2 * T + .12 * noise('cof', .9, 8))[..., None]
    ly = Y * 2 % 1; lap = sm(.018, .004, np.minimum(ly, 1 - ly) - .002); lx = np.abs((X * 3 + .5) % 1 - .5) / 3; rust = sm(.57, .8, noise('cor', 1.4, 2, 2.2, .45) + .12 * sm(.25, 0, ly) + .1 * sm(.02, 0, lx)); fine = noise('coq', .8, 10)
    col = mix(col, mix(flat('7c472a'), C('4d2e20'), fine), rust * .85); col = mix(col, C('332b26'), lap * .7); nail = np.hypot(((X * n / 3 + .5) % 1 - .5) * 6 / n, ((Y * 4 + .4) % 1 - .5) * .5); col = mix(col, C('3a2a20'), sm(.012, .005, nail))
    save('corrugated', col, s * .9 + .06 * sm(.02, 0, np.abs(ly - .01)), .5 + .4 * rust, .55 * (1 - rust), depth=.018, ao=.3)
def floor():
    n = 20; y = Y * n; r = np.floor(y).astype(int); f = y - r; T = lambda k: seed('fl%d' % k).random(n)[r]; g = noise('flg', 1., 5, .05, 1); g2 = noise('fl2', .7, 30, .03, 1); jx = T(1); dj = np.abs((X - jx + .5) % 1 - .5) * 2; e = np.minimum(f, 1 - f) * 2 / n; gap = sm(.0008, .003, e) * sm(.0008, .003, dj)
    col = mix(flat('8a6a48'), C('5a4029'), np.clip(g * .9 + .1 * g2, 0, 1)) * (.8 + .35 * T(2))[..., None]; col = mix(col, C('8d7d69'), sm(.5, .85, noise('flw', 1.7, 2)) * .5); save('floor', col * (.25 + .75 * gap)[..., None], gap * .7 + .15 * (g2 - .5), .62 + .2 * noise('flr', 1.6, 2), depth=.005)
def checker():
    n = 10; i = np.floor(X * n).astype(int); j = np.floor(Y * n).astype(int); fx = X * n - i; fy = Y * n - j; e = np.minimum(np.minimum(fx, 1 - fx), np.minimum(fy, 1 - fy)) * 2 / n; m = sm(.0008, .003, e); t = seed('ch').random((n, n))[j, i]; col = np.where(((i + j) % 2 == 0)[..., None], C('d6cdb8'), C('2f2b29')) * (.88 + .16 * t)[..., None]; col = mix(col, C('8d8069'), sm(.4, .9, noise('chd', 1.4, 3)) * .4); save('checker', mix(flat('5d564b'), col, m), m * .7 + .1 * t, .35 + .4 * noise('chr', 1.4, 3), depth=.004, size=512)
def paint():  # neutral painted timber, grain along U, tint with vertex colour (1 m)
    g = noise('pg', 1., 6, .05, 1); g2 = noise('pg2', .7, 30, .04, 1); chip = sm(.77, .80, noise('pc', .95, 8, .3, 1) * .8 + .2 * g2); col = flat('ece8de') * (.86 + .16 * g + .06 * g2)[..., None]; col = mix(col, C('9b8c78'), sm(.5, .95, noise('pd', 1.5, 2)) * .35); col = mix(col, C('80705f') * 1., chip * .85); save('paint', col, .5 + .25 * (g2 - .5) - .3 * chip, .55 + .35 * chip, depth=.004, tile=1, size=512)
def metal():  # neutral painted iron / pressed tin, tint with vertex colour (1 m)
    f = noise('mf', .8, 10); r = sm(.76, .84, noise('mr', 1.2, 5) * .8 + .2 * f); col = flat('dedbd4') * (.86 + .14 * f + .1 * noise('mm', 1.8, 2))[..., None]; col = mix(col, C('8a5030'), r * .85); col = mix(col, C('8f8473'), sm(.5, .95, noise('ms', 1.5, 2, 2.5, .4)) * .4); save('metal', col, .5 + .12 * (f - .5) - .2 * r, .48 + .4 * r, .15 * (1 - r), depth=.004, tile=1, size=512)
def canvas():  # awning duck cloth, tintable (1 m)
    w = .5 + .25 * np.sin(X * 256 * 2 * np.pi) + .25 * np.sin(Y * 256 * 2 * np.pi); col = flat('e8e2d2') * (.86 + .1 * w + .1 * noise('av', 1.6, 2))[..., None]; col = mix(col, C('8d7f69'), sm(.45, .95, noise('as', 1.5, 2, 2.5, .5)) * .6); save('canvas', col, w * .5, .95, depth=.001, tile=1, size=512)
ALL = [brick_red, brick_tan, clapboard, boards, barn_red, stone_rubble, limestone, stone, stucco, concrete, plaster, shingle, tar, corrugated, floor, checker, paint, metal, canvas]
if __name__ == '__main__':
    os.makedirs(OUT, exist_ok=True)
    for f in ALL:
        if len(sys.argv) < 2 or f.__name__ in sys.argv[1:]: f()
    S = 512; im = Image.new('RGB', (S * 5, S * 4))
    for k, f in enumerate(ALL):
        p = f'{OUT}/{f.__name__}_c.webp'
        if os.path.exists(p): im.paste(Image.open(p).convert('RGB').resize((S, S)), (k % 5 * S, k // 5 * S))
    os.makedirs(ROOT + '/shots/blender', exist_ok=True); im.save(ROOT + '/shots/blender/buildings_tex.png')
