"""Painted surfaces. A material maps metric surface coordinates (u along the grain, v across) to colour (sRGB), roughness, metalness and height in metres."""
import numpy as np, math, functools
from PIL import Image, ImageDraw, ImageFont, ImageFilter
GRIME = 1.
# ---------- tileable noise
def _spec(n, amp, seed):
    r = np.random.default_rng(seed); k = np.fft.fftfreq(n, 1 / n); f = np.hypot(*np.meshgrid(k, k)); f[0, 0] = 1; a = amp(f); a[0, 0] = 0
    x = np.fft.ifft2(np.fft.fft2(r.standard_normal((n, n))) * a).real; o = np.argsort(np.argsort(x.ravel())).reshape(n, n) / (n * n); return (o * .5 + .5 * np.clip((x / x.std()) / 5 + .5, 0, 1)).astype(np.float32)
_N = 512
_F = [_spec(_N, lambda f: 1 / f ** 1.25, s) for s in (1, 2, 3)]; _B = [_spec(_N, lambda f: np.exp(-((f - 14) / 9) ** 2), s) for s in (4, 5, 6)]
_L = [_spec(_N, lambda f: 1 / f ** 2.4, s) for s in (7, 8)]
def _cells():
    r = np.random.default_rng(9); n = 24; g = (np.stack(np.meshgrid(np.arange(n), np.arange(n), indexing='ij'), -1) + r.random((n, n, 2))) / n; y, x = np.meshgrid(np.arange(_N) / _N, np.arange(_N) / _N, indexing='ij'); a = np.full((_N, _N), 9.); b = a.copy(); ident = np.zeros((_N, _N))
    for i in range(n):
        for j in range(n):
            dy = np.abs(y - g[i, j, 0]); dx = np.abs(x - g[i, j, 1]); d = np.hypot(np.minimum(dy, 1 - dy), np.minimum(dx, 1 - dx)) * n; b = np.where(d < a, a, np.minimum(b, d)); ident = np.where(d < a, (i * 31 + j * 17) % 97 / 97, ident); a = np.minimum(a, d)
    return (b - a).astype(np.float32), ident.astype(np.float32)
_C, _CI = _cells()
def _samp(T, u, v):
    x = (np.asarray(u, np.float32) % 1.) * _N; y = (np.asarray(v, np.float32) % 1.) * _N; i = x.astype(np.int32) % _N; j = y.astype(np.int32) % _N; fx = x - np.floor(x); fy = y - np.floor(y); k = (i + 1) % _N; l = (j + 1) % _N
    return (T[j, i] * (1 - fx) + T[j, k] * fx) * (1 - fy) + (T[l, i] * (1 - fx) + T[l, k] * fx) * fy
def fb(u, v, k=0): return _samp(_F[k], u, v)            # fractal, one repeat per unit
def bn(u, v, k=0): return _samp(_B[k], u / 14, v / 14)   # blobs about one unit wide
def sm(u, v, k=0): return _samp(_L[k], u, v)            # smooth, one repeat per unit
def cells(u, v): return _samp(_C, u / 24, v / 24), _samp(_CI, np.floor(np.asarray(u) * _N / 24) / _N, np.floor(np.asarray(v) * _N / 24) / _N)
def ss(a, b, x): t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)
def mix(a, b, t): return a + (b - a) * t
def _c(x): return np.asarray(x, np.float32)
def cmix(a, b, t): return _c(a) + (_c(b) - _c(a)) * np.asarray(t)[..., None]
def hexc(h): return tuple(int(h[i:i + 2], 16) / 255 for i in (0, 2, 4))

class Mat:
    def __init__(s, fn, under=None, wear=1., edge=.004, flat=None, make=None, **kw): s.fn = fn; s.under = under; s.wear = wear; s.edge = edge; s.flat = flat; s.make = make; s.kw = kw; s.inset = None
    def framed(s, inset): m = Mat(s.fn, s.under, s.wear, s.edge, **s.kw); m.inset = inset; return m
    def worn(s, w): m = Mat(s.fn, s.under, w, s.edge, **s.kw); m.inset = s.inset; return m
    def __call__(s, U, V, r, px): return s.fn(U, V, r, px, **s.kw)

# ---------- surfaces
def _wood(U, V, r, px, dark, light, gloss=.42, ring=9., pore=.5, tone=.16, figure=1., rough_sawn=0., boards=0., gaps=1.):
    a, b = r.random(2) * 7; gap = 0; bt = 0
    if boards:
        k = np.floor(V / boards); fr = V / boards - k; gap = ss(1.6 / px / boards + .01, 0, np.minimum(fr, 1 - fr)) * gaps; bt = _samp(_F[2], k * .377 + a, k * .213); U = U + k * 1.37; V = V + k * .61; bt = (bt - .5) * 1.1
    u = U + a; v = V + b; ph = v * ring * 2.6 + sm(u * .22, v * .55) * 9 * figure + .5 * sm(u * 1.6, v * 2.2, 1); cath = ph - np.floor(ph); cath = np.where(cath < .82, cath / .82, (1 - cath) / .18)
    hf = min(420., px * .45); fib = bn(u * 3.2, v * hf, 1); fib2 = bn(u * 9, v * hf * .5, 2); big = fb(u * .25, v * .5, 2)
    t = np.clip(.62 - .8 * (cath ** 2 - .33) * figure + .4 * (fib - .5) + .3 * (fib2 - .5) + .6 * (big - .5) + bt * .6, 0, 1); C = cmix(dark, light, t)
    p = ss(.66, .82, bn(u * 16, v * min(700, px * .5), 0)) * pore * (.3 + .7 * cath); C = C * (1 - .42 * p)[..., None]; C = C * (1 + (r.random() - .5) * tone * 2 + bt * .22)[..., None] if np.ndim(bt) else C * (1 + (r.random() - .5) * tone * 2)
    R = gloss + .22 * (fb(u * 1.3, v * 1.3) - .5) + .18 * p + .07 * (1 - t); H = -.00035 * p - .0002 * (fib - .5)
    if rough_sawn: s = bn(u * 90, v * 3) - .5; H = H + rough_sawn * (.0012 * (fib - .5) + .0005 * s); R = R + .35; C = C * (1 - rough_sawn * .25 * ss(.55, .8, fb(u * .8, v * 2.2)))[..., None]
    if boards: C = C * (1 - .72 * gap)[..., None]; H = H - .0025 * gap; R = R + .2 * gap
    return C, R, 0 * R, H
def wood(dark, light, under=None, wear=1., **k): d, l = hexc(dark), hexc(light); return Mat(_wood, under or (tuple(min(1, x * 1.12 + .05) for x in l), .68, 0), wear, dark=d, light=l, **k)
OAK = wood('6b4420', 'b07c42', pore=.8); OAK_D = wood('3f2512', '7a4c26', pore=.8); WALNUT = wood('2c180d', '6a4326', ring=6); MAHOG = wood('30130b', '6c341d', ring=5, gloss=.3, figure=.8)
PINE = wood('a87a43', 'd2a869', ring=7, pore=.12, gloss=.55); ROUGH = wood('6a5338', 'a58a62', ring=6, pore=.5, gloss=.6, rough_sawn=1, figure=.8); GREY = wood('5a5247', '948a79', ring=7, gloss=.6, rough_sawn=1.2, figure=.7); EBONY = wood('0d0907', '221712', gloss=.24, ring=5, figure=.4); MAPLE = wood('b98a4c', 'dcb77a', gloss=.4, pore=.1, figure=.6); CHERRY = wood('5a2814', '9a5530', ring=6, gloss=.34)
def boards(m, w, **k): kw = dict(m.kw); kw.update(boards=w, **k); return Mat(m.fn, m.under, m.wear, **kw)

def _paint(U, V, r, px, color, base=None, rough=.5, chips=.35, streak=.5, crackle=0., metal=False, age=1.):
    a, b = r.random(2) * 5; u, v = U + a, V + b; C = np.ones(U.shape + (3,), np.float32) * _c(color); t = fb(u * .7, v * .7); C = C * (1 + age * .22 * (t - .5) + .05 * (bn(u * 60, v * 60) - .5))[..., None]
    C = cmix(C, C * _c((.86, .8, .66)), age * ss(.45, .9, fb(u * .5, v * .5, 1)) * .8); R = rough + .25 * (fb(u, v, 2) - .5); H = .00012 * (bn(u * (8 if not metal else 160), v * 160, 1) - .5); M = 0 * R
    if crackle: e, _ = cells(u * 70, v * 50); k = ss(.12, .0, e) * ss(.4, .7, fb(u * .8, v * .8)) * crackle; C = C * (1 - .5 * k)[..., None]; H = H - .0004 * k
    if chips:
        k = ss(.80, .815, .72 * fb(u * 1.6, v * 1.6, 2) + .28 * bn(u * 45, v * 45) + (chips - .35) * .3); un, ur, um = base or ((.55, .42, .27), .75, 0); C = cmix(C, un, k); R = mix(R, ur, k); M = um * k; H = H - .0005 * k
    return C, R, M, H
def paint(hx, under=None, wear=1., **k): u = under or ((.56, .43, .28), .75, 0.); return Mat(_paint, u, wear, color=hexc(hx), base=u, **k)
BARE = ((.33, .31, .29), .5, .85); RUST = ((.33, .16, .07), .88, .1); CASTB = ((.12, .10, .09), .6, .4)
def mpaint(hx, wear=.8, **k): k.setdefault('chips', .2); return paint(hx, BARE, wear, metal=True, **k)
def _enamel(U, V, r, px, color, rough=.16, stain=.35):
    a, b = r.random(2) * 5; u, v = U + a, V + b; C = np.ones(U.shape + (3,), np.float32) * _c(color); C = C * (1 + .05 * (fb(u, v) - .5))[..., None]; k = stain * ss(.5, .95, fb(u * .8, v * .8, 1)); C = cmix(C, C * _c((.84, .74, .55)), k)
    e = .75 * fb(u * 1.3, v * 1.3, 2) + .25 * bn(u * 60, v * 60); c = ss(.862, .868, e); h = ss(.80, .86, e); C = cmix(C, C * _c((.72, .5, .3)), h * .6); C = cmix(C, (.10, .07, .06), c); R = mix(rough + .12 * k + .05 * bn(u * 30, v * 30), .75, c); return C, R, 0 * R, -.0006 * c + .00006 * (bn(u * 45, v * 45, 1) - .5)
def enamel(hx='e9e6dc', wear=.35, **k): return Mat(_enamel, ((.09, .07, .06), .7, 0), wear, color=hexc(hx), **k)
def _metal(U, V, r, px, color, tarnish, rough=.32, amt=.5, brush=.3, rust=0., pit=0., spots=0.):
    a, b = r.random(2) * 5; u, v = U + a, V + b; t = np.clip(ss(.35, .85, fb(u * 1.1, v * 1.1)) * amt + .3 * amt * (bn(u * 35, v * 35) - .3), 0, 1); C = cmix(color, tarnish, t); br = bn(u * 6, v * min(500, px * .45), 1); C = C * (1 + brush * .22 * (br - .5))[..., None]
    R = rough + .3 * t + .14 * brush * (br - .5) + .1 * (fb(u * 2, v * 2, 2) - .5); M = 1 - .35 * t; H = .00006 * brush * (br - .5) - pit * .0007 * ss(.55, .9, bn(u * 160, v * 160, 2))
    if rust: k = ss(.62 - rust * .3, .8 - rust * .2, .75 * fb(u * 1.4, v * 1.4, 1) + .25 * bn(u * 50, v * 50)); C = cmix(C, cmix((.23, .10, .045), (.46, .23, .10), bn(u * 70, v * 70)), k); R = mix(R, .9, k); M = M * (1 - .92 * k); H = H + .0003 * k * bn(u * 200, v * 200)
    return C, R, M, H
def metal(c, t, bright=None, wear=1., **k): c = hexc(c); return Mat(_metal, (bright or tuple(min(1, x * 1.2 + .04) for x in c), .25, 1.), wear, color=c, tarnish=hexc(t), **k)
BRASS = metal('c99a4a', '6e4c22', rough=.26); BRASS_D = metal('a27a3c', '4c351c', rough=.38, amt=.8); BRONZE = metal('7c5632', '3a2716', rough=.4, amt=.7); NICKEL = metal('c4bfb4', '7d7464', rough=.2, amt=.35); CHROME = metal('d2d2d0', '9a968e', rough=.1, amt=.25, brush=.1); STEEL = metal('8d8c89', '4f4a45', rough=.38); GUN = metal('3b3d40', '26221f', rough=.4)
COPPER = metal('bd6f45', '5b3320', rough=.32, amt=.8); IRON = metal('35322f', '1e1916', rough=.58, amt=.6, pit=1, brush=.1, bright=(.46, .44, .41)); RUSTY = metal('4a4440', '2b211a', rough=.6, rust=.8, pit=1); GALV = metal('9a9c9b', '6a6b68', rough=.45, amt=.8, spots=1); TIN = metal('a9a7a0', '6b645a', rough=.4, rust=.25)
STOVE = Mat(_metal, ((.40, .38, .36), .42, .8), .6, color=hexc('1f1d1c'), tarnish=hexc('2e2722'), rough=.52, amt=.6, pit=.8, brush=.1, rust=.12)
def _leather(U, V, r, px, color, rough=.45, wearc=.35):
    a, b = r.random(2) * 5; u, v = U + a, V + b; e, i = cells(u * 170, v * 170); big, _ = cells(u * 14 + .5 * fb(u * 2, v * 2), v * 9); C = np.ones(U.shape + (3,), np.float32) * _c(color); w = ss(.5, .85, fb(u * .9, v * .9)); C = C * (.82 + .25 * ss(0, .3, e))[..., None]; cr = ss(.07, 0, big) * ss(.45, .75, fb(u, v, 1))
    C = cmix(C, np.clip(_c(color) * 1.5 + .06, 0, 1), w * wearc); C = C * (1 - .45 * cr)[..., None]; return C, rough + .16 * w + .1 * (1 - ss(0, .3, e)), 0 * w, .0002 * ss(0, .3, e) - .0007 * cr
def leather(hx, **k): c = hexc(hx); return Mat(_leather, (tuple(min(1, x * 1.6 + .1) for x in c), .7, 0), .5, .006, color=c, **k)
def _cloth(U, V, r, px, color, stripes=None, check=None, weave=420., fold=0., pattern=None, dirt=.5, fuzz=.2):
    a, b = r.random(2) * 3; u, v = U + a, V + b; C = np.ones(U.shape + (3,), np.float32) * _c(color); w = min(weave, px * .4)
    for c, period, width, ax in stripes or (): k = (V if ax else U) / period; k = np.abs(k - np.floor(k) - .5) * period; C = cmix(C, c, ss(width / 2 + .8 / px, width / 2 - .8 / px, k))
    if check: c, p = check; k = ((np.floor(U / p) % 2) + (np.floor(V / p) % 2)) / 2; C = cmix(C, c, k)
    if pattern: C = pattern(C, U, V, px)
    x = .5 + .25 * (np.sin(u * w * math.pi) * np.sin(v * w * math.pi)) + .5 * (bn(u * w * .5, v * 30) - .5) + .5 * (bn(u * 30, v * w * .5, 1) - .5); C = C * (1 - fuzz + 2 * fuzz * x)[..., None] * (1 + .16 * (fb(u * .8, v * .8) - .5))[..., None]
    C = cmix(C, C * _c((.78, .68, .5)), dirt * ss(.5, .9, fb(u * .6, v * .6, 1))); H = .00025 * x + fold * .012 * (fb(u * .7, v * .5, 2) - .5); return C, .88 + .08 * x, 0 * x, H
def cloth(hx, wear=.3, **k): c = hexc(hx); return Mat(_cloth, (tuple(min(1, x * 1.2 + .06) for x in c), .95, 0), wear, .006, color=c, **k)
def _stone(U, V, r, px, color, vein, rough=.2, speck=0.):
    a, b = r.random(2) * 3; u, v = U + a, V + b; w = fb(u * .6, v * .6); q = np.abs(sm(u * .9 + .05 * w, v * .9 + .05 * w, 1) - .5); k = ss(.022, 0, q) * ss(.3, .7, sm(u, v)); q2 = np.abs(sm(u * 2.1 + .06 * w, v * 2.1) - .5); C = cmix(color, vein, np.clip(.8 * k + .45 * ss(.02, 0, q2) + .45 * (w - .35), 0, 1))
    if speck: C = C * (1 - speck * ss(.6, .8, bn(u * 140, v * 140)))[..., None]
    return C, rough + .1 * w, 0 * w, -.0001 * k
def stone(c, v, **k): return Mat(_stone, (tuple(min(1, x + .08) for x in hexc(c)), .5, 0), .3, color=hexc(c), vein=hexc(v), **k)
MARBLE = stone('ddd8cd', '8c8a88'); MARBLE_G = stone('2c3a31', '9aa893'); CONCRETE = stone('8d877c', '6b655b', rough=.85, speck=.25)
def _plain(U, V, r, px, color, rough=.6, metal=0., var=.12, bump=0.): a, b = r.random(2) * 5; t = fb(U * 1.2 + a, V * 1.2 + b); C = np.ones(U.shape + (3,), np.float32) * _c(color) * (1 + var * 2 * (t - .5) + var * .5 * (bn((U + a) * 50, (V + b) * 50) - .5))[..., None]; return C, rough + .15 * (t - .5), 0 * t + metal, bump * bn(U * 120, V * 120)
def plain(hx, rough=.6, wear=.3, **k): c = hexc(hx); return Mat(_plain, (tuple(min(1, x * 1.3 + .06) for x in c), min(1, rough + .1), k.get('metal', 0)), wear, color=c, rough=rough, **k)
PAPER = plain('cdbf9c', .9); CARD = plain('a88a5c', .9); BLACK = plain('161412', .35); RUBBER = plain('1c1a19', .8); IVORY = plain('e2d6b8', .3); BAKELITE = plain('1d1411', .22); GLASSD = plain('3a2a12', .08); FELT = cloth('1f5a38', weave=600, fuzz=.1); ROPE = plain('a8875a', .95, bump=.002)
def bottle(hx): return plain(hx, .07, .1, var=.2)

def _flat(name, color, rough, metal=0., alpha=1., emit=None, strength=1.):
    def mk():
        import kit; m = kit.material(name, color, rough, metal); b = kit.principled(m); b.inputs['Alpha'].default_value = alpha
        if emit: b.inputs['Emission Color'].default_value = (*emit, 1); b.inputs['Emission Strength'].default_value = strength
        if alpha < 1: m.surface_render_method = 'BLENDED'
        return m
    return Mat(None, flat=name, make=mk)
GLASS = _flat('glass', (.75, .82, .78), .04, alpha=.16); LIT = _flat('window_lit', (.95, .86, .68), .35, emit=(1, .62, .28), strength=.6); MIRROR = _flat('mirror', (.82, .83, .82), .03, 1.)

# ---------- drawn artwork
_FN = {'serif': 'liberation/LiberationSerif-Bold', 'serifr': 'liberation/LiberationSerif-Regular', 'serifi': 'liberation/LiberationSerif-BoldItalic', 'sans': 'liberation/LiberationSans-Bold', 'sansn': 'freefont/FreeSansBold', 'mono': 'liberation/LiberationMono-Bold'}
@functools.lru_cache(None)
def font(k, s): return ImageFont.truetype(f'/usr/share/fonts/truetype/{_FN[k]}.ttf', max(6, int(s)))
def text(d, xy, s, size, fill, k='serif', w=None, anchor='mm', stroke=0, sf=None):
    f = font(k, size)
    if w:
        l = d.textlength(s, font=f)
        if l > w: f = font(k, size * w / l)
    d.text(xy, s, font=f, fill=fill, anchor=anchor, stroke_width=stroke, stroke_fill=sf)
class Art:
    """An RGBA drawing laid on a surface. rect: left, bottom, right, top as fractions of the surface."""
    def __init__(s, img, rect=(0, 0, 1, 1), rough=.8, metal=0., relief=0., age=.5): s.img, s.rect, s.rough, s.metal, s.relief, s.age = img, rect, rough, metal, relief, age
def art(fn, w, h, rect=(0, 0, 1, 1), bg=(0, 0, 0, 0), **k): im = Image.new('RGBA', (w, h), bg); fn(ImageDraw.Draw(im), w, h, im) if fn.__code__.co_argcount == 4 else fn(ImageDraw.Draw(im), w, h); return Art(im, rect, **k)

# ---------- atlas
def compose(I, place, size, d, ao, nz, pz, dust=1., foot=True, pad=3):
    C = np.full((size, size, 3), .3, np.float32); R = np.full((size, size), .7, np.float32); M = np.zeros((size, size), np.float32); N = np.zeros((size, size, 3), np.float32); N[..., 2] = 1
    for k, i in I.items():
        x, y, w, h, rot = place[k]; iw, ih = (h, w) if rot else (w, h); rg = np.random.default_rng(i['seed']); px = iw / i['w']; py = ih / i['h']
        u = (np.arange(-pad, iw + pad) + .5) / px; v = (np.arange(-pad, ih + pad) + .5) / py; U, V = np.meshgrid(u.astype(np.float32), v.astype(np.float32)); m = i['mat']; p = min(px, py) if min(iw, ih) > 4 else d * i['tex']
        if m.inset is not None and m.inset > 0:
            e = np.minimum(U, i['w'] - U); f = np.minimum(V, i['h'] - V); vert = e < m.inset; hz = (f < m.inset) & ~vert; fieldv = i['h'] > i['w']; gvert = vert | (~hz & fieldv); a = m(V, U, rg, p); b = m(U, V + 3, np.random.default_rng(i['seed'] + 1), p)
            c, r, mt, H = [np.where(gvert[..., None] if q.ndim == 3 else gvert, q, s) for q, s in zip(a, b)]; g = np.minimum(np.abs(e - m.inset), np.where(vert, 9, np.abs(f - m.inset))); c = c * (1 - .45 * ss(.004, 0, g))[..., None]
        else: c, r, mt, H = m(V, U, rg, p) if i['gv'] else m(U, V, rg, p)
        c = c.copy(); r = r + 0.; mt = mt + 0.; H = H + 0.
        ed = i['edge']
        if ed and m.under and m.wear:
            if ed == 'rect': D = np.minimum(np.minimum(U, i['w'] - U), np.minimum(V, i['h'] - V))
            else: D = np.full(U.shape, 9., np.float32); [np.minimum(D, np.abs(V - l), out=D) for l in ed[1]]
            s = rg.random() * 9; n = .65 * fb(U * 1.7 + s, V * 1.7, 2) + .35 * bn(U * 40 + s, V * 40); wd = m.edge * (.6 + 2.2 * ss(.45, .85, n)) * m.wear; t = ss(wd + 1 / px, wd * .3, np.maximum(D, 0)) * (.18 + .82 * ss(.48, .72, n + .06 * (m.wear - 1))) * min(1, .3 + .45 * m.wear)
            q, ur, um = m.under; c = cmix(c, q, t); r = mix(r, ur, t); mt = mix(mt, um, t)
        for A in i['paint'] or ():
            if callable(A): A = A()
            x0, y0, x1, y1 = A.rect; tw = max(1, round((x1 - x0) * iw)); th = max(1, round((y1 - y0) * ih)); im = np.asarray(A.img.resize((tw, th), Image.LANCZOS), np.float32)[::-1] / 255; ox = round(x0 * iw) + pad; oy = round(y0 * ih) + pad
            if x0 <= 0 and y0 <= 0 and x1 >= 1 and y1 >= 1: im = np.pad(im, ((pad, pad), (pad, pad), (0, 0)), mode='edge'); ox = oy = 0
            sl = (slice(oy, oy + im.shape[0]), slice(ox, ox + im.shape[1])); im = im[:r[sl].shape[0], :r[sl].shape[1]]; s = rg.random() * 5; n = fb(U[sl] * 2 + s, V[sl] * 2); al = im[..., 3] * (1 - A.age * .8 * ss(.74, .8, n)); col = im[..., :3] * (1 - A.age * .25 * (n - .3))[..., None]
            col = cmix(col, col * _c((.85, .76, .58)), A.age * .7); c[sl] = cmix(c[sl], col, al); r[sl] = mix(r[sl], A.rough, al); mt[sl] = mix(mt[sl], A.metal, al); H[sl] += A.relief * im[..., 3]
        gx = np.gradient(H, axis=1) * px; gy = np.gradient(H, axis=0) * py; nl = 1 / np.sqrt(1 + gx * gx + gy * gy); nn = np.stack([-gx * nl, -gy * nl, nl], -1)
        if rot:
            c, r, mt = np.rot90(c), np.rot90(r), np.rot90(mt); nn = np.rot90(nn); nn = np.stack([-nn[..., 1], nn[..., 0], nn[..., 2]], -1); nn = nn[..., :]
        ys, xs = slice(y - pad, y - pad + c.shape[0]), slice(x - pad, x - pad + c.shape[1]); C[ys, xs] = c; R[ys, xs] = r; M[ys, xs] = mt; N[ys, xs] = nn
    f = size // ao.shape[0]
    up = lambda a: np.asarray(Image.fromarray(a.astype(np.float32)).resize((size, size), Image.BILINEAR)) if f > 1 else a
    ao, nz, pz = up(np.clip(ao * 1.04, 0, 1)), up(nz), up(pz); y, x = np.meshgrid(np.arange(size) / d, np.arange(size) / d, indexing='ij'); n1 = fb(x * 1.1, y * 1.1); n2 = fb(x * 2.3, y * 2.3, 1)
    g = np.clip((1 - ao) ** 1.4 * (1.1 + .9 * (n1 - .5)) * GRIME, 0, 1); C = C * (1 - .55 * g[..., None] * _c((.85, .95, 1.1))); R = R + .25 * g
    k = ss(.55, .97, nz) * (.25 + .75 * ss(.3, .75, n1)) * .20 * dust + .45 * dust * ss(.5, 1., g) * ss(.2, .9, nz); C = cmix(C, (.60, .53, .43), k); R = mix(R, .9, np.clip(k * 1.6, 0, 1)); M = M * (1 - np.clip(k * 1.5, 0, 1))
    if foot: k = ss(.14, 0, pz) * (.35 + .65 * n2) * .5 * GRIME; C = cmix(C, (.20, .155, .11), k); R = mix(R, .92, k); M = M * (1 - .7 * k)
    return np.clip(C, 0, 1), np.stack([np.clip(.25 + .75 * ao, 0, 1), np.clip(R, .04, 1), np.clip(M, 0, 1)], -1), np.clip(N * .5 + .5, 0, 1)
