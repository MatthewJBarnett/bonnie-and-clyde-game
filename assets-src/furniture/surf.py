"""Shared tileable surfaces for all furniture, painted per texel with numpy (no Blender needed).
/opt/blender/bin/python assets-src/furniture/surf.py [name ...]   writes SourceArt/furniture/textures/<set>_{bc,n,orm}.jpg and materials.json
Every set has a real size in metres. Normals are OpenGL (glTF). ORM = occlusion, roughness, metal. Colours are authored bright: the meshes carry a
vertex tint (COLOR_0) that multiplies them down to about 80 % and lets worn edges go lighter."""
import numpy as np, os, sys, json, math, zlib
from PIL import Image, ImageDraw, ImageFilter
OUT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..', 'unreal', 'BonnieClyde', 'SourceArt', 'furniture', 'textures'))
F = np.float32
def hx(h): return np.array([int(h[i:i + 2], 16) / 255 for i in (0, 2, 4)], F)
def ss(a, b, x): t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)
def mix(a, b, t): return a + (b - a) * t
def cm(a, b, t): return a + (b - a) * t[..., None]
class Tex:
    """A canvas of w x h metres at W x H texels with periodic noise in metric wavelengths."""
    def __init__(s, w, h, W, H, seed): s.w, s.h, s.W, s.H = w, h, W, H; s.r = np.random.default_rng(seed); s.U, s.V = np.meshgrid((np.arange(W) + .5) / W * w, (np.arange(H) + .5) / H * h); s.U = s.U.astype(F); s.V = s.V.astype(F); s.fu = np.fft.rfftfreq(W, w / W)[None]; s.fv = np.fft.fftfreq(H, h / H)[:, None]
    def noise(s, amp):
        a = amp(s.fu, s.fv).astype(F); a[0, 0] = 0; x = np.fft.irfft2(np.fft.rfft2(s.r.standard_normal((s.H, s.W)).astype(F)) * a, (s.H, s.W)); return (x / (x.std() + 1e-9)).astype(F)
    def fbm(s, lu, lv=None, p=1.6):  # fractal below the wavelength lu x lv, unit variance
        lv = lv or lu; return s.noise(lambda a, b: 1 / (1 + (a * lu) ** 2 + (b * lv) ** 2) ** (p * .6))
    def band(s, lu, lv=None, q=.5):
        lv = lv or lu
        def f(a, b): k = np.sqrt((a * lu) ** 2 + (b * lv) ** 2) + 1e-6; return np.exp(-(np.log(k) / q) ** 2)
        return s.noise(f)
    def streak(s, lu, lv): return s.noise(lambda a, b: np.exp(-(a * lu) ** 2 * .7 - (b * lv) ** 2 * .7))
    def lines(s, n, l0, l1, width=1, curve=.1, ang=None, seed=0, soft=.6, sub=2):
        """Random scratches, wrapped round the edges. Returns 0..1."""
        r = np.random.default_rng(seed + 77); im = Image.new('L', (s.W, s.H), 0); d = ImageDraw.Draw(im)
        for _ in range(n):
            L = r.uniform(l0, l1) * s.W / s.w; a = r.uniform(0, 6.283) if ang is None else r.normal(ang[0], ang[1]); x, y = r.uniform(0, s.W), r.uniform(0, s.H); k = r.normal(0, curve); p = []
            for i in range(9): p.append((x, y)); a += k / 8; x += L / 8 * math.cos(a); y += L / 8 * math.sin(a) * (s.H / s.h) / (s.W / s.w)
            g = int(255 * r.uniform(.25, 1) ** 1.5)
            for ox in (0, -s.W, s.W):
                for oy in (0, -s.H, s.H):
                    if max(q[0] for q in p) + ox < 0 or min(q[0] for q in p) + ox > s.W or max(q[1] for q in p) + oy < 0 or min(q[1] for q in p) + oy > s.H: continue
                    d.line([(q[0] + ox, q[1] + oy) for q in p], fill=g, width=width)
        return np.asarray(im.filter(ImageFilter.GaussianBlur(soft)), F) / 255
    def blobs(s, n, r0, r1, seed=0, soft=1., flat=1.):
        r = np.random.default_rng(seed + 99); im = Image.new('L', (s.W, s.H), 0); d = ImageDraw.Draw(im); k = s.W / s.w
        for _ in range(n):
            q = r.uniform(0, 1) ** 2.5 * (r1 - r0) + r0; x, y = r.uniform(0, s.W), r.uniform(0, s.H); g = int(r.uniform(90, 255))
            for ox in (0, -s.W, s.W):
                for oy in (0, -s.H, s.H): d.ellipse((x + ox - q * k, y + oy - q * k * flat, x + ox + q * k, y + oy + q * k * flat), fill=g)
        return np.asarray(im.filter(ImageFilter.GaussianBlur(soft)), F) / 255
    def cells(s, size, aniso=1., jit=.9):
        """Periodic Voronoi: (edge distance in cells, cell id 0..1)."""
        from scipy.spatial import cKDTree
        nx, ny = max(2, round(s.w / size)), max(2, round(s.h / size * aniso)); r = s.r; j, i = np.mgrid[0:ny, 0:nx]; P = np.stack([(i + .5 * (j % 2) + .5 + (r.random((ny, nx)) - .5) * jit).ravel() % nx, (j + .5 + (r.random((ny, nx)) - .5) * jit).ravel()], 1)
        T = cKDTree(P, boxsize=(nx, ny)); st = 2; q = np.stack([(s.U[::st, ::st] / s.w * nx).ravel() % nx, (s.V[::st, ::st] / s.h * ny).ravel() % ny], 1); d, k = T.query(q, 2, workers=2); sh = (s.H // st, s.W // st); e = (d[:, 1] - d[:, 0]).reshape(sh).astype(F); id_ = r.random(len(P))[k[:, 0]].reshape(sh)
        up = lambda a, m: np.asarray(Image.fromarray(a.astype(F)).resize((s.W, s.H), m)); return up(e, Image.BILINEAR), up(id_, Image.NEAREST)
    def normal(s, h, k=1.):
        gx = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) * s.W / s.w / 2 * k; gy = (np.roll(h, -1, 0) - np.roll(h, 1, 0)) * s.H / s.h / 2 * k; l = 1 / np.sqrt(1 + gx * gx + gy * gy); return np.stack([-gx * l, -gy * l, l], -1) * .5 + .5
    def cavity(s, h, px=4):
        lo = np.fft.irfft2(np.fft.rfft2(h) * np.exp(-((s.fu * px * s.w / s.W) ** 2 + (s.fv * px * s.h / s.H) ** 2) * 8), h.shape); return h - lo

LIB = {}; INFO = {}
def save(name, C=None, N=None, O=None, R=None, M=None):
    os.makedirs(OUT, exist_ok=True)
    def w(a, suf, q):
        im = Image.fromarray((np.clip(a, 0, 1) * 255 + .5).astype(np.uint8)[::-1]); im = im.resize((im.width // 2, im.height // 2), Image.BOX) if suf == 'orm' and im.width > 1024 else im
        im.save(f'{OUT}/{name}_{suf}.jpg', quality=q, subsampling=0)  # v grows upwards
    if C is not None: w(C, 'bc', 90)
    if N is not None: w(N, 'n', 92)
    if R is not None: w(np.stack([O if O is not None else np.ones_like(R), np.clip(R, .04, 1), M if M is not None else np.zeros_like(R)], -1), 'orm', 86)

# ------------------------------------------------------------------ wood
def wood(name, variants, spacing=.0032, porous=1., planks=8, W=4096, H=2048, w=2.4, h=1.2, gloss=.34, rough_sawn=0., seed=1, flecks=0., knots=0, figure=1., crackle=.3, fibre=1.):
    """A sheet of planks 0.15 m wide with grain along u. variants: {material: (dark, light, extra)}"""
    T = Tex(w, h, W, H, seed); r = T.r; ph = h / planks; k = np.clip((T.V / ph).astype(int), 0, planks - 1); y = T.V - k * ph - ph / 2; tw = 2 * math.pi / w
    def per(amp, n=3):  # one periodic random curve per plank along u
        o = np.zeros((planks, W), F); u = T.U[0]
        for i in range(planks):
            for q in range(1, n + 1): o[i] += r.normal() * amp / q ** 1.3 * np.sin(tw * q * u + r.uniform(0, 6.28))
        return o
    take = lambda A: A[k[:, 0]]
    yc = r.uniform(-.045, .045, planks)[k] ; hd = r.uniform(.012, .11, planks); hd[::3] = r.uniform(.006, .03, len(hd[::3])); hd = hd[k]
    wob = T.fbm(.5, .12) * .0016 + T.fbm(.12, .03) * .0004
    a = y - yc + take(per(.006)); b = np.abs(hd + take(per(.016 * figure, 2)) + .01 * figure) + .004; rad = np.sqrt(a * a + b * b) + wob
    kd = np.zeros_like(T.U)
    if knots:
        for _ in range(knots):
            i = r.integers(planks); cx, cy = r.uniform(0, w), i * ph + r.uniform(.03, ph - .03); q = r.uniform(.006, .014); du = (T.U - cx + w / 2) % w - w / 2; dv = T.V - cy; d = np.sqrt((du / 1.5) ** 2 + dv ** 2); m = k == i; kd = np.where(m, np.maximum(kd, ss(q * 1.05, q * .55, d + .12 * q * T.fbm(.01))), kd); rad = np.where(m, rad + .02 * np.exp(-(d / (q * 1.9)) ** 2), rad)
    x = rad / spacing; g = np.cumsum(r.lognormal(0, .35, 4000)); g = g / g[-1] * 4000; ring = np.interp(x + r.uniform(0, 200, planks)[k], np.arange(4000), g).astype(F); f = ring - np.floor(ring); rid = np.floor(ring)
    rt = np.random.default_rng(seed + 5).random(5000).astype(F)[(rid.astype(int) + k * 311) % 5000]
    early = np.where(f < .28, 1 - f / .28, 0) ** .7; late = ss(.45, 1, f) * (.5 + rt)  # early wood: open pores; late wood: dense and darker
    fb1 = T.streak(.05, .0007); fb2 = T.streak(.16, .0022); fb3 = T.streak(.012, .0005); slow = T.fbm(1.1, .16)
    pn = T.streak(.009, .00045); pores = ss(1.05, 1.9, pn + 1.1 * early * porous - .25) * porous
    dens = np.clip(.34 + .30 * late * (.6 + .4 * figure) + .10 * early * porous + fibre * (.085 * fb1 + .075 * fb2 + .04 * fb3) + .07 * slow, 0, 1.2)
    if flecks: fl = ss(1.1, 1.9, T.streak(.006, .02) + .3 * T.fbm(.05)) * (np.array([1, 0, 0, 1, 0, 1, 0, 0] * 3)[:planks][k]) * flecks
    else: fl = 0
    seam = np.minimum(y + ph / 2, ph / 2 - y); seam = ss(.0012, .0002, seam)
    scr = T.lines(90, .01, .16, 1, .25, seed=seed); scr2 = T.lines(500, .01, .09, 1, .4, seed=seed + 1); dents = T.blobs(60, .0008, .004, seed, 2.5, .6)
    grime = ss(-.6, 2.6, T.fbm(.5, .3)); crk = 0
    H_ = -.00022 * pores - .00003 * fb1 * (1 + 6 * rough_sawn) - .00005 * late * (1 + 3 * rough_sawn) - .00005 * scr - .00025 * dents - .0008 * seam
    if rough_sawn: saw = np.sin(T.U * 2 * math.pi / (w / round(w / .0065)) + take(per(2.)) + y * 9) * ss(-.4, 1., T.fbm(.3, .1)); cr = ss(1.9, 2.5, T.streak(.09, .0011) + .35 * late); H_ = H_ - .00016 * rough_sawn * saw - .0007 * cr * rough_sawn - .00012 * rough_sawn * fb2; crk = cr * rough_sawn
    pass
    if knots:
        pass
    R = gloss + .10 * pores + .05 * T.fbm(.12) + .035 * T.fbm(.02) + .16 * ss(.7, 2.2, T.fbm(.22)) + .2 * scr2 + .06 * dens + .25 * dents + .12 * grime; N = T.normal(H_); cav = np.clip(1 + T.cavity(H_, 5) * 2600, .45, 1)
    ptone = r.normal(0, 1, planks)[k]; phue = r.normal(0, 1, planks)[k]; pmot = T.fbm(.4, .2)
    first = True
    for v, (dark, light, kw) in variants.items():
        D, L = hx(dark), hx(light); C = cm(L, D, np.clip(dens, 0, 1)); C = C * (1 - .50 * pores * (.6 + .4 * early))[..., None]; C = C * (1 - .72 * crk)[..., None] if rough_sawn else C
        if flecks: C = cm(C, np.minimum(L * 1.12, 1), fl * .5)
        C = C * (1 + .055 * ptone + .035 * pmot)[..., None] * (1 + .02 * phue[..., None] * np.array([1, 0, -1.3], F)); C = C * (1 - .55 * seam)[..., None]
        C = cm(C, np.minimum(L * 1.15 + .03, 1), .35 * scr * kw.get('scr', 1)); C = cm(C, D * .55, .8 * kd); C = cm(C, C * hx('a08c72'), .4 * grime * kw.get('grime', .5)); C = cm(C, C * .45, dents * .4)
        save(v, C); INFO[v] = dict(set=name, size=[w, h], planks=planks, kind='wood')
    save(name, None, N, cav, R + .1 * kd)

def painted_wood(name, variants, seed=20, w=1.6, h=.8, W=4096, H=2048, planks=4):
    """Old gloss paint on boards: brush marks, alligatoring, chips down to an older coat and to wood."""
    T = Tex(w, h, W, H, seed); br = T.streak(.10, .0011); br2 = T.streak(.03, .0006); sag = T.fbm(.3)
    e, _ = T.cells(.009, .55); warp = T.fbm(.05); crk = ss(.075, .015, e + .03 * warp) * ss(.2, 1.4, T.fbm(.28)); fib = T.streak(.08, .0008)
    n = T.fbm(.12, .05) * .8 + .35 * T.fbm(.012, .006) + .25 * T.streak(.05, .003); chip = ss(2.28, 2.34, n); halo = ss(2.12, 2.19, n); edge = np.clip(halo - chip, 0, 1); grime = ss(.1, 2.2, T.fbm(.3)); scr = T.lines(140, .01, .12, 1, .3, seed=seed); drip = ss(1.2, 2.4, T.streak(.2, .01)); dents = T.blobs(50, .001, .004, seed, 3)
    dens = np.clip(.5 + .18 * fib, 0, 1); Hh = .00006 * br + .00003 * br2 + .00005 * sag - .00016 * crk - .00028 * chip - .00012 * halo - .00006 * scr - .0003 * dents; N = T.normal(Hh); cav = np.clip(1 + T.cavity(Hh, 5) * 2200, .5, 1); R = .40 + .06 * T.fbm(.15) + .05 * br + .18 * grime * .6 + .4 * chip + .15 * crk + .1 * scr
    wd = cm(hx('b48d5e'), hx('6d4b2c'), dens)
    for v, (col, under) in variants.items():
        c = hx(col); C = np.ones((H, W, 3), F) * c; C *= (1 + .025 * br + .02 * T.fbm(.4) + .012 * br2)[..., None]; C = cm(C, C * hx('d8c49a'), .55 * grime); C = cm(C, C * hx('8d7758'), .45 * crk + .22 * drip); C = cm(C, np.clip(hx(under), 0, 1), edge * .9); C = cm(C, wd * .92, chip); C = cm(C, C * .6 + .1, scr * .35)
        save(v, C); INFO[v] = dict(set=name, size=[w, h], planks=0, kind='pwood')
    save(name, None, N, cav, R)

# ------------------------------------------------------------------ metal
def metal(name, variants, rough=.28, seed=40, w=.8, W=2048, scratch=1., tarnish=.6, pit=0., rust=0., brushed=0., cast=0., prints=.5):
    T = Tex(w, w, W, W, seed); t = ss(-.2, 2., T.fbm(.22) + .35 * T.fbm(.03)) * tarnish; spots = ss(2.0, 2.6, T.band(.004) + .5 * T.fbm(.1)) * tarnish; s1 = T.lines(int(900 * scratch), .004, .07, 1, .5, seed=seed); s2 = T.lines(int(60 * scratch), .02, .2, 1, .2, seed=seed + 1, soft=.8); sm = T.streak(.05, .0009) if brushed else T.fbm(.004)
    grease = ss(.4, 1.9, T.band(.03) + .8 * T.fbm(.15)) * prints; pits = ss(1.5, 2.6, T.band(.0022)) * pit; gr = T.band(.0016, q=.6) + .7 * T.band(.005); rk = 0
    H_ = -.000012 * s1 - .00003 * s2 + .000004 * brushed * sm - .00012 * pits + cast * .00007 * gr + .00002 * T.fbm(.05)
    R = rough + .22 * t + .16 * grease + .10 * s1 + .03 * sm * (.3 + brushed) + .3 * pits + .1 * spots + .02 * T.fbm(.05); M = 1 - .45 * t * t - .4 * spots * .5
    if rust: rk = ss(1.0 - rust, 1.9 - rust, T.fbm(.2) + .45 * T.fbm(.012)); rb = T.fbm(.006); H_ = H_ + rk * (.00006 * rb + .00008); R = mix(R, .86 + .05 * rb, rk); M = M * (1 - rk)
    N = T.normal(H_); cav = np.clip(1 + T.cavity(H_, 4) * 6000, .5, 1); br = T.fbm(.03)
    for v, (c, tr) in variants.items():
        C = cm(hx(c), hx(tr), np.clip(t + .1 * br * t, 0, 1)); C = C * (1 + .03 * sm * (.4 + brushed) + .02 * br)[..., None]; C = cm(C, hx(tr) * .6, spots * .7); C = cm(C, C * .75, grease * .35); C = cm(C, np.minimum(hx(c) * 1.15, 1), (.35 * s1 + .4 * s2) * (.4 + t)); C = C * (1 - .5 * pits)[..., None]
        if rust: C = cm(C, cm(hx('5e3218'), hx('97592c'), ss(-1.5, 1.8, rb + .7 * br)), rk)
        save(v, C); INFO[v] = dict(set=name, size=[w, w], planks=0, kind='metal')
    save(name, None, N, cav, R, M)

def painted_metal(name, variants, seed=60, w=1.2, W=2048, rough=.33, chips=1., peel=1., rust=.6):
    """Baked enamel or japanning on steel: orange peel, scratches, chips with a primer rim and rust at the core."""
    T = Tex(w, w, W, W, seed); op = T.band(.0035); n = T.fbm(.12) * .75 + .45 * T.fbm(.008) + .2 * T.band(.02); a = 2.32 - .22 * chips; chip = ss(a, a + .05, n); prim = ss(a - .09, a - .05, n); core = ss(a + .15, a + .5, n)
    s1 = T.lines(500, .004, .06, 1, .5, seed=seed); s2 = T.lines(int(46 * chips), .02, .22, 1, .15, seed=seed + 1, soft=.7); grime = ss(0, 2.2, T.fbm(.3)); run = ss(1., 2.4, T.streak(.006, .25)); pr = ss(.5, 1.8, T.band(.035) + .7 * T.fbm(.2)); rb = T.fbm(.005); bleed = ss(a - .35, a, n) * rust
    deep = np.clip(chip + ss(.55, .8, s2), 0, 1); H_ = .000009 * peel * op - .000012 * s1 - .00005 * s2 - .00009 * prim - .00006 * chip + .00005 * core * rb
    N = T.normal(H_); cav = np.clip(1 + T.cavity(H_, 4) * 5000, .5, 1); R = rough + .16 * grime * .7 + .12 * pr + .16 * s1 + .02 * op + .3 * chip + .25 * core; M = np.clip(.8 * deep - core, 0, 1)
    for v, (col, primer) in variants.items():
        c = hx(col); C = np.ones((W, W, 3), F) * c * (1 + .03 * T.fbm(.35) + .008 * op)[..., None]; C = cm(C, C * hx('cdb288'), .4 * grime); C = cm(C, C * hx('8d7658'), .22 * run); C = cm(C, C * hx('b06a3a'), .5 * bleed); C = cm(C, np.clip(c * 1.25 + .07, 0, 1), .35 * s1); C = cm(C, hx(primer), np.clip(prim, 0, 1)); C = cm(C, hx('77716a'), deep); C = cm(C, cm(hx('4a2614'), hx('8d4f26'), ss(-1.5, 1.5, rb)), core)
        save(v, C); INFO[v] = dict(set=name, size=[w, w], planks=0, kind='pmetal')
    save(name, None, N, cav, R, M)

def porcelain(name, variants, seed=80, w=1., W=2048):
    T = Tex(w, w, W, W, seed); wave = T.fbm(.08); n = T.fbm(.1) * .7 + .4 * T.fbm(.006); chip = ss(2.5, 2.54, n); rim = ss(2.36, 2.48, n); s1 = T.lines(260, .01, .08, 1, .5, seed=seed); craze = T.cells(.007)[0]; cz = ss(.035, .01, craze) * ss(.4, 1.6, T.fbm(.25)); st = ss(.5, 2.3, T.fbm(.35)); run = ss(1.3, 2.4, T.streak(.008, .3)); sp = T.blobs(140, .0004, .0016, seed, .7)
    H_ = .000035 * wave - .00016 * chip - .00003 * rim - .000004 * s1; N = T.normal(H_); R = .13 + .03 * T.fbm(.1) + .14 * st * .6 + .12 * s1 + .6 * chip + .1 * rim + .2 * sp
    for v, c in variants.items(): c = hx(c); C = np.ones((W, W, 3), F) * c * (1 + .012 * wave)[..., None]; C = cm(C, C * hx('d9c193'), .26 * st + .28 * run); C = cm(C, C * hx('a48a5e'), .35 * cz); C = cm(C, C * hx('6d5236'), .7 * sp); C = cm(C, C * hx('8a6238'), .7 * rim); C = cm(C, hx('241a16'), chip); C = cm(C, C * .8, .3 * s1); save(v, C); INFO[v] = dict(set=name, size=[w, w], planks=0, kind='ceramic')
    save(name, None, N, None, R)

def leather(name, variants, seed=100, w=.7, W=2048):
    T = Tex(w, w, W, W, seed); e, i = T.cells(.0021); e2, _ = T.cells(.0052); big, _ = T.cells(.026, .8); wr = T.fbm(.06); crease = ss(.075, .0, big + .045 * wr) * ss(.2, 1.7, T.fbm(.14)) * .7; fine = ss(.13, 0, e2) * .5; g = ss(0, .35, e); worn = ss(.2, 2., T.fbm(.22)); s1 = T.lines(200, .005, .06, 1, .5, seed=seed)
    H_ = .00007 * g - .00005 * fine - .0004 * crease + .0002 * T.fbm(.08); N = T.normal(H_); cav = np.clip(1 + T.cavity(H_, 5) * 3500, .5, 1); R = .42 + .1 * (1 - g) - .08 * worn + .2 * crease + .05 * T.fbm(.1) + .15 * s1
    for v, (d, l) in variants.items(): C = cm(hx(d), hx(l), np.clip(.35 + .4 * worn + .12 * T.fbm(.1) + .1 * (i - .5) * 2, 0, 1)); C = C * (.80 + .22 * g)[..., None]; C = cm(C, hx(l) * 1.12, crease * .35 * ss(.3, 1, worn)); C = C * (1 - .45 * crease * (1 - .5 * worn))[..., None]; C = cm(C, np.minimum(hx(l) * 1.3, 1), .4 * s1); save(v, C); INFO[v] = dict(set=name, size=[w, w], planks=0, kind='leather')
    save(name, None, N, cav, R)

def cloth(name, variants, seed=120, w=.5, W=2048, pitch=.0010, slub=1., nap=0., rough=.9):
    """Plain weave seen thread by thread. variants: {mat: (warp colour, weft colour, pattern)}; pattern(U,V)->list of (mask, colour)."""
    T = Tex(w, w, W, W, seed); n = round(w / pitch); a = T.U / w * n; b = T.V / w * n; a = a + .10 * T.fbm(.05, .01) * slub; b = b + .10 * T.fbm(.01, .05) * slub; ia, ib = np.floor(a), np.floor(b); fa, fb_ = a - ia - .5, b - ib - .5; over = ((ia + ib) % 2) == 0
    pa = np.sqrt(np.clip(1 - (fa * 2.05) ** 2, 0, 1)); pb = np.sqrt(np.clip(1 - (fb_ * 2.05) ** 2, 0, 1)); ha = pa * (.62 + .38 * np.where(over, 1, -1) * np.cos(fb_ * math.pi)); hb = pb * (.62 + .38 * np.where(over, -1, 1) * np.cos(fa * math.pi)); top = ha > hb; hh = np.maximum(ha, hb); r = T.r; ta = r.normal(0, 1, n + 2)[ia.astype(int) % n]; tb = r.normal(0, 1, n + 2)[ib.astype(int) % n]; tw = np.sin((fa + fb_) * 9 + ia * 2)
    fz = T.fbm(.003); fold = T.fbm(.09); st = ss(.5, 2.3, T.fbm(.18)); napn = T.band(.0025) * .6 + T.fbm(.01) * .6
    H_ = mix(.00016 * hh * (pitch / .001), .0003 * napn * .5, nap) + .0009 * fold * .5; N = T.normal(H_); cav = mix(np.clip(.45 + .6 * hh, 0, 1), np.clip(.8 + .12 * napn, 0, 1), nap); R = rough + .04 * fz + .05 * (1 - hh)
    for v, (c1, c2, pat) in variants.items():
        A = np.ones((W, W, 3), F) * hx(c1); B = np.ones((W, W, 3), F) * hx(c2)
        for m1, m2, c in (pat(T) if pat else ()): A = cm(A, hx(c), m1); B = cm(B, hx(c), m2)
        C = np.where(top[..., None], A * (1 + .05 * ta * slub)[..., None], B * (1 + .05 * tb * slub)[..., None]); C = C * mix(.68 + .36 * hh, .95 + .07 * napn, nap)[..., None]; C = C * (1 + .03 * fz + .03 * fold)[..., None]; C = cm(C, C * hx('cdb68c'), .24 * st); save(v, C); INFO[v] = dict(set=name, size=[w, w], planks=0, kind='cloth')
    save(name, None, N, cav, R)

def stone(name, variants, seed=140, w=1.4, W=2048, rough=.17, speck=0., bump=0.):
    T = Tex(w, w, W, W, seed); q = T.fbm(.5) * .5 + .25 * T.fbm(.08); V = 0
    lp = lambda l: T.noise(lambda a, b: np.exp(-(a * l) ** 2 * .5 - (b * l * .55) ** 2 * .5)); w1 = T.fbm(.16) * .07 + T.fbm(.03) * .012
    def ridge(l, wd, k): return ss(wd, 0, np.abs(lp(l) + w1 * (l / .5) ** .5 - k)) * ss(-.9, 1.3, T.fbm(.35))
    V = np.clip(ridge(.55, .035, .3) + .8 * ridge(.42, .022, -.5) + .55 * ridge(.5, .16, -.1) * ss(-1, 1.5, T.fbm(.06)) + .45 * ridge(.22, .02, .2) + .3 * ridge(.14, .02, -.3), 0, 1); cl = ss(-1, 2, T.fbm(.35)); s1 = T.lines(300, .01, .1, 1, .4, seed=seed); st = ss(.6, 2.4, T.fbm(.3)); pits = ss(2.2, 2.8, T.band(.004)); sp = T.band(.0016); chips = ss(2.6, 2.7, T.fbm(.06))
    H_ = -.00006 * pits - .000004 * s1 + bump * (.0003 * T.fbm(.05) + .00012 * sp) - .0004 * chips * bump; N = T.normal(H_); R = rough + .08 * st + .12 * s1 + .04 * T.fbm(.1) + .15 * pits + .03 * V
    for v, (c, c2, vein) in variants.items(): C = cm(hx(c), hx(c2), cl * .8); C = cm(C, hx(vein), V * .75); C = C * (1 + .02 * T.fbm(.01) + speck * .09 * sp)[..., None]; C = cm(C, C * hx('d2bd95'), .4 * st); C = C * (1 - .35 * pits)[..., None]; save(v, C); INFO[v] = dict(set=name, size=[w, w], planks=0, kind='stone')
    save(name, None, N, None, R)

def plain(name, variants, seed=160, w=.5, W=1024, rough=.6, grain=.3, scratch=.4, mott=.06, metal=0.):
    """Paper, card, rubber, bakelite, wax, rope, food: variants {mat: (colour, second colour)}"""
    T = Tex(w, w, W, W, seed); f = T.fbm(.004); s1 = T.lines(int(400 * scratch), .004, .06, 1, .5, seed=seed); st = ss(.4, 2.2, T.fbm(.15)); q = T.fbm(.12); g = T.band(.0018); H_ = .00005 * grain * f + .00006 * grain * g - .00001 * s1; N = T.normal(H_); R = rough + .05 * f * grain + .06 * q + .15 * s1 + .06 * st
    for v, (c, c2) in variants.items(): C = cm(hx(c), hx(c2), np.clip(.3 + .25 * q + .1 * f, 0, 1)); C = C * (1 + mott * .4 * f + .05 * grain * g)[..., None]; C = cm(C, C * hx('c9b286'), .35 * st); C = cm(C, np.minimum(C * 1.2 + .05, 1), .4 * s1); save(v, C); INFO[v] = dict(set=name, size=[w, w], planks=0, kind='plain')
    save(name, None, N, None, R, np.full((W, W), metal, F))

def stripes(period, width, c, ax=0, off=0.):
    def f(T): k = (T.U if ax == 0 else T.V) + off; k = np.abs((k / period) % 1 - .5) * period; m = (k < width / 2).astype(F); return [(m, m, c)]
    return f
def multi(*fs): return lambda T: [x for f in fs for x in f(T)]
def gingham(p, c):
    def f(T): A = ((T.U / p) % 1 < .5).astype(F); B = ((T.V / p) % 1 < .5).astype(F); return [(A, 0 * A, c), (0 * B, B, c)]
    return f
def damask(c, p=.125):
    def f(T):
        u = (T.U / p % 1 - .5); v = ((T.V / p / 1.0 + .5 * (np.floor(T.U / p) % 2)) % 1 - .5); r = np.hypot(u, v * .8); a = np.arctan2(v, u); m = ((r < .16 + .08 * np.cos(a * 4)) & (r > .06 + .03 * np.cos(a * 4))) | (np.abs(r - .36 - .05 * np.cos(a * 8)) < .022) | (np.hypot(np.abs(u) - .4, np.abs(v) - .4) < .06); m = m.astype(F); return [(m, m, c)]
    return f
def floral(cs, n=5, seed=3, s=.03):
    def f(T):
        r = np.random.default_rng(seed); out = []; p = .125
        for c in cs + ['4f6b3c']:
            m = np.zeros_like(T.U)
            for _ in range(n if c != '4f6b3c' else n * 2):
                x, y, q = r.uniform(0, p), r.uniform(0, p), r.uniform(.4, 1) * s * (1 if c != '4f6b3c' else .5); u = (T.U - x + p / 2) % p - p / 2; v = (T.V - y + p / 2) % p - p / 2; a = np.arctan2(v, u); d = np.hypot(u, v); m = np.maximum(m, (d < q * .5 * (.72 + .28 * np.cos(a * 5 + x * 99))) & (d > q * .09))
            m = m.astype(F); out.append((m, m, c))
        return out
    return f

def job_oak(): wood('w_oak', {'oak': ('8a5526', 'd09a56', {}), 'oak_dark': ('4a2a14', '93603a', {}), 'oak_black': ('1f1410', '45301f', {})}, spacing=.0030, porous=1., flecks=.6, seed=1)
def job_walnut(): wood('w_fine', {'walnut': ('4a2c1a', '94643f', {}), 'mahogany': ('4c2316', '96542f', {}), 'cherry': ('7a3b1e', 'bd7443', {}), 'ebony': ('120d0b', '2c211c', {}), 'maple': ('b98a52', 'e6c48c', dict(grime=.7))}, spacing=.0042, porous=.45, seed=2, gloss=.27, figure=1.2)
def job_pine(): wood('w_pine', {'pine': ('b27638', 'e9c48a', dict(grime=.9)), 'pine_old': ('7d5632', 'b88c5a', dict(grime=1.))}, spacing=.0040, porous=0., seed=3, gloss=.5, knots=16, figure=1.3)
def job_rough(): wood('w_rough', {'rough': ('77593a', 'b3946a', dict(grime=1., scr=.3)), 'grey': ('5f574d', 'a59b8b', dict(grime=.8, scr=.3)), 'char': ('16120f', '3a312a', dict(grime=.8, scr=.3))}, spacing=.0042, porous=.1, seed=4, gloss=.74, rough_sawn=1., knots=14)
def job_pwood(): painted_wood('p_wood', {'pw_cream': ('e6dcc0', 'a9b39a'), 'pw_white': ('ece8dc', 'c9bfa4'), 'pw_green': ('6d8268', 'd3cbb0'), 'pw_dkgreen': ('2f4636', '8f9a80'), 'pw_blue': ('6f8a94', 'd9d2bb'), 'pw_red': ('8a2f22', 'c9a57a'), 'pw_brown': ('5c3d28', 'a98c66'), 'pw_grey': ('8f918b', 'd3cbb0'), 'pw_black': ('25211e', '6d4326')})
def job_metal():
    metal('m_brass', {'brass': ('f0d08e', 'b08c4c'), 'gold': ('f6d684', 'c79a48')}, rough=.2, seed=40, tarnish=.55)
    metal('m_brassd', {'brass_old': ('cfae70', '6b5230'), 'bronze': ('a17a50', '463324'), 'copper': ('e09a72', '7a4228')}, rough=.32, seed=41, tarnish=.62, pit=.3)
    metal('m_nickel', {'nickel': ('dcd7cc', 'a39b8c'), 'chrome': ('e6e6e4', 'bdb9b0'), 'silver': ('e4dfd2', '8c8272')}, rough=.12, seed=42, tarnish=.4)
    metal('m_steel', {'steel': ('b9b6b0', '77706a'), 'gunmetal': ('6a6a6a', '3f3a36')}, rough=.3, seed=43, brushed=1, tarnish=.6)
    metal('m_satin', {'steel_bright': ('d0cdc6', '9a938a')}, rough=.23, seed=47, brushed=1, tarnish=.3, scratch=.8, prints=.35)
    metal('m_iron', {'iron': ('5a5550', '3a332e'), 'stove': ('3b3836', '28241f')}, rough=.5, seed=44, cast=1., tarnish=.6, pit=.5, rust=-.35)
    metal('m_rusty', {'rusty': ('7c756c', '4d443b'), 'galv': ('b4b6b4', '8a8a86'), 'tin': ('bdb9ae', '857d70')}, rough=.42, seed=45, tarnish=.8, pit=.6, rust=.55)
    metal('m_galv', {'galvanized': ('b9bcbb', '8d8f8c'), 'tinplate': ('cfcabd', '9a9284')}, rough=.36, seed=46, tarnish=.8, pit=.2, rust=-.35)
def job_pmetal():
    painted_metal('p_metal', {'pm_black': ('1d1b1a', '6b3a24'), 'pm_green': ('3f5447', 'b0a88c'), 'pm_grey': ('8c948c', '5c3323'), 'pm_vault': ('6e7c78', '4a3128'), 'pm_olive': ('6b6748', '53402a'), 'pm_red': ('9c2a1c', 'cbbf9d'), 'pm_white': ('e4dfd0', '5c6660'), 'pm_maroon': ('4c1f1a', '8f8468'), 'pm_blue': ('34546a', 'b0a88c')})
def job_porc(): porcelain('c_porc', {'porcelain': 'f2eee2', 'porc_green': 'a9bfa0', 'porc_emerald': '1f5c3e', 'porc_black': '1c1c1d', 'china': 'f1e9d6', 'stoneware': 'b09a74'})
def job_leather(): leather('l_hide', {'leather_brown': ('4a2b18', '8d5c36'), 'leather_black': ('17130f', '43382e'), 'leather_ox': ('4a1712', '8a3a26'), 'leather_green': ('1d3527', '41614a'), 'leather_tan': ('8a5c34', 'c4935c')})
def job_cloth():
    cloth('t_plain', {'linen': ('e8dfc8', 'e0d6bc', None), 'sheet_white': ('f0ece0', 'ece7da', None), 'ticking': ('e9e0c8', 'e4dac0', multi(stripes(.05, .010, '3d4d6b'), stripes(.05, .002, '3d4d6b', off=.010), stripes(.05, .002, '3d4d6b', off=.04))), 'gingham_red': ('ece4d2', 'ece4d2', gingham(.0125 * 2, 'a83226')), 'gingham_blue': ('ece6d6', 'ece6d6', gingham(.025, '4a6a92')), 'floral': ('e9dcc0', 'e6d8ba', floral(['a8443a', '6b7fa4', 'd0a04a'])), 'floral_dark': ('4a5a56', '43524e', floral(['c98a7a', 'd9cba6', 'b06a4a'], s=.04)), 'towel': ('e9e4d6', 'e9e4d6', stripes(.25, .02, 'a83a2c', 1))}, seed=120, pitch=.00085)
    cloth('t_wool', {'wool_grey': ('8a867c', '7c786e', multi(stripes(.5, .05, '2f3440', 1))), 'wool_brown': ('6e4f38', '5f4430', multi(stripes(.5, .06, 'b8a078', 1), stripes(.5, .02, '8c3a28', 1, .05))), 'wool_green': ('4a5a40', '42523a', None), 'wool_red': ('8a2f26', '7c2a22', multi(stripes(.5, .07, '1f1c1c', 1))), 'tweed': ('6b5d4a', '4d443a', None), 'felt_green': ('2f7048', '2a6641', None), 'carpet': ('7c2f2a', '6d2925', damask('c8a86a'))}, seed=121, pitch=.0016, nap=.65)
    cloth('t_velvet', {'velvet_red': ('8e1f22', '7c1a1e', None), 'velvet_green': ('2c5644', '264c3c', None), 'velvet_gold': ('b58a3e', 'a87e36', damask('8d6526')), 'velvet_blue': ('2c3f66', '26385c', None), 'mohair': ('84584a', '764d40', damask('92664f'))}, seed=122, pitch=.0006, nap=.85, rough=.8)
    cloth('t_burlap', {'burlap': ('b8955e', 'a8864f', None), 'rope': ('c0a068', 'a88a52', None), 'wicker': ('b98b50', 'a87a42', None), 'canvas': ('b8a888', 'b0a080', None)}, seed=123, pitch=.0026, slub=1.6)
def job_stone():
    stone('s_marble', {'marble': ('ece8de', 'd8d4ca', '8f8e8e'), 'marble_green': ('27382f', '3a5145', 'b7c4ae'), 'marble_black': ('1b1a1a', '2c2a2a', 'b9ab92'), 'marble_pink': ('c9a48e', 'd9bfa8', '8a5f4e')})
    stone('s_concrete', {'concrete': ('a49d90', '8c8578', '7a7468'), 'plaster': ('e6dcc6', 'd6caae', 'bcae92')}, seed=141, rough=.84, speck=1., bump=1.)
def job_plain():
    plain('x_paper', {'paper': ('efe4c6', 'dccda6'), 'paper_white': ('f3eee0', 'e4dcc6'), 'card': ('b9945f', 'a07c4a'), 'cardgrey': ('9b9182', '857b6c'), 'wax': ('eadfbf', 'd8c89c'), 'cork': ('b98f5e', '8a6238'), 'bread': ('c08a48', '8f5a28'), 'soapbar': ('d9b65a', 'c49a3e')}, rough=.82, grain=.6, scratch=.1, mott=.08)
    plain('x_food', {'food_red': ('b03020', '7e1c16'), 'food_yellow': ('dcb040', 'b98a2c'), 'food_green': ('5f8038', '45622a'), 'food_brown': ('744026', '4c2816'), 'potato': ('cfa264', 'a97c42')}, seed=164, rough=.42, grain=.5, scratch=.05, mott=.2)
    plain('x_hard', {'bakelite': ('241612', '160e0c'), 'ivory': ('f0e5c8', 'd9c798'), 'celluloid': ('d8b070', '9a5f2c'), 'enam_red': ('a02a1e', '8a2218'), 'black': ('1a1816', '121110'), 'button_white': ('ece6d6', 'dcd4c0'), 'linoleum': ('7d5a3e', '6a4a32')}, seed=161, rough=.24, grain=.25, scratch=.7)
    plain('x_rubber', {'rubber': ('322f2c', '262321')}, seed=163, rough=.78, grain=.6, scratch=.5)
    plain('x_glass', {'g_brown': ('4a2208', '3a1a06'), 'g_green': ('1f4a26', '183c1e'), 'g_clear': ('b9c4bc', 'aab6ae'), 'g_amber': ('7a3e0e', '66320a'), 'g_blue': ('2a4a7c', '24406c'), 'g_red': ('8e1c18', '7c1814'), 'g_ink': ('12161c', '0c1014'), 'milkglass': ('f0ede2', 'e6e2d4')}, seed=162, rough=.05, grain=.02, scratch=.2)
JOBS = {k[4:]: v for k, v in list(globals().items()) if k.startswith('job_')}
def finish():
    p = os.path.join(OUT, '..', 'materials.json'); d = json.load(open(p)) if os.path.exists(p) else {}
    for n, i in INFO.items(): d[n] = dict(base_color=f'textures/{n}_bc.jpg', normal=f"textures/{i['set']}_n.jpg", orm=f"textures/{i['set']}_orm.jpg", size_m=i['size'], planks=i['planks'], kind=i['kind'])
    d['_about'] = 'One Unreal material per name, shared by every furniture mesh: slot furn_<name> in the .glb = entry <name> here. UVs are at true scale (texture size size_m in metres). COLOR_0.rgb (linear) multiplies the base colour: grime, contact dirt, tone per board, lighter worn edges. TEXCOORD_1 = (edge wear, grime+dust) 0..1 for a master material: break them up with noise, blend to bare wood or metal and to dust. Normals are OpenGL as glTF requires; flip green when importing the jpg files directly. orm = occlusion, roughness, metal. Slots glass, mirror, window_lit, glow are plain constants in the .glb; window_lit and glow light up. Import each texture once and share the instances: the .glb files only point to textures/.'
    json.dump(dict(sorted(d.items())), open(p, 'w'), indent=1)
if __name__ == '__main__':
    import time
    for n in sys.argv[1:] or JOBS: t = time.time(); JOBS[n](); finish(); print(n, round(time.time() - t, 1), 's', flush=True)
