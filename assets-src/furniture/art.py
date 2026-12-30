"""All printed and lettered matter for the furniture, packed in two atlases:  /opt/blender/bin/python assets-src/furniture/art.py [--sheet]
print = opaque paper, dials, pictures (4096 jpg); decal = gold leaf, engraving, stencils with alpha (2048 png). Rectangles go to prints.json. Everything invented."""
import numpy as np, os, sys, json, math, glob
from PIL import Image, ImageDraw, ImageFont, ImageFilter, ImageChops
OUT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..', 'unreal', 'BonnieClyde', 'SourceArt', 'furniture', 'textures'))
FF = {'serif': 'LiberationSerif-Bold', 'serifr': 'LiberationSerif-Regular', 'serifi': 'LiberationSerif-BoldItalic', 'ital': 'LiberationSerif-Italic', 'sans': 'LiberationSans-Bold', 'sansr': 'LiberationSans-Regular', 'slab': 'Caladea-Bold', 'round': 'FreeSansBold', 'mono': 'LiberationMono-Bold', 'monor': 'LiberationMono-Regular', 'obl': 'LiberationSans-BoldItalic'}
_all = {os.path.splitext(os.path.basename(p))[0]: p for p in glob.glob('/usr/share/fonts/**/*.[to]tf', recursive=True)}
def font(k, s): return ImageFont.truetype(_all.get(FF[k], _all['LiberationSerif-Bold']), max(6, int(s)))
def rgb(h): return tuple(int(h[i:i + 2], 16) for i in (0, 2, 4)) + ((int(h[6:8], 16),) if len(h) == 8 else (255,))
PR = {}
def pr(name, w, h, kind='print', age=.5, **k):
    def d(f): PR[name] = (f, w, h, kind, age, k); return f
    return d
class C:
    SS = 2
    def __init__(s, w, h, bg=None): s.w, s.h = w * s.SS, h * s.SS; s.im = Image.new('RGBA', (s.w, s.h), rgb(bg) if bg else (0, 0, 0, 0)); s.d = ImageDraw.Draw(s.im)
    def X(s, x): return x * s.w
    def Y(s, y): return y * s.h
    def rect(s, x0, y0, x1, y1, c, line=None, lw=.004, r=0): s.d.rounded_rectangle((x0 * s.w, y0 * s.h, x1 * s.w, y1 * s.h), r * s.h, fill=rgb(c) if c else None, outline=rgb(line) if line else None, width=max(1, int(lw * s.h)))
    def frame(s, m, c, lw=.008, r=0): s.d.rounded_rectangle((m * s.h, m * s.h, s.w - m * s.h, s.h - m * s.h), r * s.h, outline=rgb(c), width=max(1, int(lw * s.h)))
    def ell(s, x, y, rx, c, ry=None, line=None, lw=.006): rx *= s.h; ry = rx if ry is None else ry * s.h; s.d.ellipse((x * s.w - rx, y * s.h - ry, x * s.w + rx, y * s.h + ry), fill=rgb(c) if c else None, outline=rgb(line) if line else None, width=max(1, int(lw * s.h)))
    def line(s, pts, c, lw=.004): s.d.line([(x * s.w, y * s.h) for x, y in pts], fill=rgb(c), width=max(1, int(lw * s.h)), joint='curve')
    def poly(s, pts, c): s.d.polygon([(x * s.w, y * s.h) for x, y in pts], fill=rgb(c))
    def text(s, t, x, y, w, h, c, f='serif', shadow=None, out=None, arch=0., anchor='m', sl=0.):
        """Lettering stretched to fill the box w x h (fractions), like hand-drawn display type. w=0 keeps the natural width."""
        F = font(f, 200); b = F.getbbox(t); W, H = b[2] - b[0] + 24, b[3] - b[1] + 24; g = Image.new('L', (W, H)); ImageDraw.Draw(g).text((12 - b[0], 12 - b[1]), t, font=F, fill=255); tw = int(w * s.w) if w else int(h * s.h * W / H); th = int(h * s.h); tw = max(2, tw); th = max(2, th); g = g.resize((tw, th), Image.LANCZOS)
        if arch:
            a = np.asarray(g); q = int(abs(arch) * s.h); o = np.zeros((th + q, tw), np.uint8)
            for i in range(tw): k = int(q * ((2 * i / tw - 1) ** 2 if arch > 0 else 1 - (2 * i / tw - 1) ** 2)); o[k:k + th, i] = a[:, i]
            g = Image.fromarray(o)
        x0 = int(x * s.w - (g.width / 2 if anchor == 'm' else 0 if anchor == 'l' else g.width)); y0 = int(y * s.h - g.height / 2); e = max(1, int(.012 * s.h * (h / .2) ** .5))
        if shadow: s.im.paste(Image.new('RGBA', g.size, rgb(shadow)), (x0 + e, y0 + e), g)
        if out:
            for dx, dy in ((-e, 0), (e, 0), (0, -e), (0, e), (-e, -e), (e, e), (-e, e), (e, -e)): s.im.paste(Image.new('RGBA', g.size, rgb(out)), (x0 + dx * 2 // 3, y0 + dy * 2 // 3), g)
        s.im.paste(Image.new('RGBA', g.size, rgb(c)), (x0, y0), g)
    def copy(s, x, y, w, h, n, c, seed=0, f=.55):
        """Columns of small type, drawn as broken strokes."""
        r = np.random.default_rng(seed); q = h / n
        for i in range(n):
            u = x; e = x + w * (1 if (i + 1) % 6 else r.uniform(.3, .8))
            while u < e: l = min(r.uniform(.015, .06) * w * 3, e - u); s.rect(u, y + i * q, u + l, y + i * q + q * f, c); u += l + w * .02
    def shade(s, a):  # multiply by array 0..1
        k = np.asarray(s.im).astype(np.float32); k[..., :3] *= a[..., None] if a.ndim == 2 else a; s.im = Image.fromarray(np.clip(k, 0, 255).astype(np.uint8), 'RGBA'); s.d = ImageDraw.Draw(s.im)
def nz(h, w, l, seed=0):
    r = np.random.default_rng(seed); a = np.zeros((h, w), np.float32); k = 1.
    while l >= 2: g = r.standard_normal((max(2, int(h / l) + 2), max(2, int(w / l) + 2))).astype(np.float32); a += k * np.asarray(Image.fromarray(g).resize((w, h), Image.BICUBIC)); k *= .55; l /= 2
    return a / (a.std() + 1e-6)
def ss(a, b, x): t = np.clip((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t)
def aged(im, a, seed):
    if not a: return im
    x = np.asarray(im).astype(np.float32); h, w = x.shape[:2]; n = nz(h, w, max(h, w) / 3, seed); f = nz(h, w, 6, seed + 1); v, u = np.mgrid[0:h, 0:w]; e = np.minimum(np.minimum(u, w - u), np.minimum(v, h - v)) / min(w, h); br = np.clip(ss(.12, 0, e + .02 * n) * .6 + ss(.4, 2.4, n) * .6, 0, 1) * a
    t = np.array([.86, .72, .48]); x[..., :3] = x[..., :3] * (1 - br[..., None] * (1 - t)) * (1 + .03 * a * f)[..., None] * (1 - .12 * a * (1 - t)); st = ss(2.5, 2.6, nz(h, w, 40, seed + 2)) * a * .35; x[..., :3] *= (1 - st)[..., None]; lift = 14 * a; x[..., :3] = lift + x[..., :3] * (1 - lift / 255); return Image.fromarray(np.clip(x, 0, 255).astype(np.uint8), 'RGBA')
def ink_fade(im, a, seed):
    x = np.asarray(im).copy(); n = nz(*x.shape[:2], 90, seed) + .6 * nz(*x.shape[:2], 9, seed + 3); x[..., 3] = (x[..., 3] * (1 - a * ss(1.4, 1.75, n)) * (1 - .18 * a * ss(-.5, 1.5, n))).astype(np.uint8); return Image.fromarray(x)

# ------------------------------------------------------------------ groceries
def fruit(c, kind, x, y, r):
    q = r * c.h
    def sph(cx, cy, rr, col, hi=1.5):
        cx, cy, R = int(cx), int(cy), int(rr); g = np.mgrid[-R:R, -R:R].astype(np.float32) / R; d = np.hypot(*g); l = np.clip(1.1 - .75 * np.hypot(g[0] + .4, g[1] + .35), .25, 1.4); a = np.zeros((2 * R, 2 * R, 4), np.float32); a[..., :3] = np.array(rgb(col)[:3]) * l[..., None] + 60 * ss(.35, 0, np.hypot(g[0] + .42, g[1] + .38))[..., None]; a[..., 3] = 255 * ss(1, .96, d); k = Image.fromarray(np.clip(a, 0, 255).astype(np.uint8), 'RGBA'); c.im.paste(k, (cx - R, cy - R), k)
    X, Y = x * c.w, y * c.h; r_ = np.random.default_rng(5)
    if kind == 'tom':
        for dx, dy, s in ((-.55, .15, .75), (.55, .1, .8), (0, -.05, 1)): sph(X + dx * q, Y + dy * q, q * s * .72, 'c22a18'); c.d.regular_polygon((X + dx * q, Y + dy * q - q * .52 * s, q * .2), 5, fill=rgb('3f6a2a'))
    elif kind == 'peach':
        for dx, dy, s in ((-.5, .1, .8), (.5, .15, .75), (0, 0, 1)): sph(X + dx * q, Y + dy * q, q * s * .72, 'e89640'); c.d.ellipse((X + dx * q + q * .3, Y - q * .75, X + dx * q + q * .9, Y - q * .5), fill=rgb('4a7434'))
    elif kind == 'bean':
        c.d.ellipse((X - q * 1.3, Y - q * .3, X + q * 1.3, Y + q * .75), fill=rgb('7a3a16')); c.d.ellipse((X - q * 1.2, Y - q * .3, X + q * 1.2, Y + q * .4), fill=rgb('b86428'))
        for _ in range(46): a, b = r_.uniform(0, 6.28), r_.uniform(0, 1) ** .5; px, py = X + math.cos(a) * b * q * 1.05, Y + math.sin(a) * b * q * .27 + q * .04; sph(px, py, q * .13, 'cf8a4a')
    elif kind == 'corn':
        for s in (-1, 1): c.d.polygon([(X, Y + q * .8), (X + s * q * 1.1, Y - q * .3), (X + s * q * .25, Y - q * .2)], fill=rgb('4d7a33'))
        for i in range(11):
            for j in range(-3, 4): w = q * .42 * math.sin(math.pi * (i + 1.5) / 13) ** .5; sph(X + j / 3 * w, Y - q * .85 + i * q * .15, q * .09, 'e8bc3c')
    elif kind == 'pea':
        for i in range(-3, 4): sph(X + i * q * .27, Y + abs(i) ** 1.5 * q * .05, q * .2, '7fae45')
    elif kind == 'fish': c.d.ellipse((X - q * 1.1, Y - q * .35, X + q * .8, Y + q * .35), fill=rgb('8fa3ab'), outline=rgb('2d3b44'), width=3); c.d.polygon([(X + q * .7, Y), (X + q * 1.2, Y - q * .4), (X + q * 1.2, Y + q * .4)], fill=rgb('6f858f')); c.d.ellipse((X - q * .85, Y - q * .1, X - q * .75, Y), fill=(20, 20, 20, 255))
    elif kind == 'cup': c.d.pieslice((X - q * .7, Y - q * .9, X + q * .7, Y + q * .7), 0, 180, fill=rgb('f2ead6')); c.d.ellipse((X - q * .7, Y - q * .25, X + q * .7, Y + q * .05), fill=rgb('3a1c0c')); c.d.arc((X + q * .4, Y - q * .1, X + q * 1.05, Y + q * .5), -90, 100, fill=rgb('f2ead6'), width=int(q * .12)); c.d.ellipse((X - q, Y + q * .55, X + q, Y + q * .85), fill=rgb('f2ead6'))
    elif kind == 'star': c.d.polygon([(X + q * (1 if i % 2 == 0 else .4) * math.sin(i * math.pi / 5), Y - q * (1 if i % 2 == 0 else .4) * math.cos(i * math.pi / 5)) for i in range(10)], fill=rgb('c08a2a'), outline=rgb('5a3010'), width=4) 
    elif kind == 'wheat':
        for s in (-.6, -.2, .2, .6):
            c.d.line((X, Y + q, X + s * q, Y - q * .4), fill=rgb('c99a3c'), width=int(q * .05))
            for i in range(6): sph(X + s * q * (.55 + i * .1) + (i % 2 * 2 - 1) * q * .07, Y + q * .1 - i * q * .16, q * .1, 'd9aa48')
CANS = dict(beans=('OLD MESA', 'PORK & BEANS', '9a2116', 'f4e4b4', 'bean', '2c4a30'), tom=('SUNDOWN', 'TOMATOES', '1f4f7a', 'f6e8c0', 'tom', 'b5251a'), peach=('ORCHARD GIRL', 'PEACHES', '20404f', 'f4dfa2', 'peach', 'c4682a'), corn=('RED ROOSTER', 'SWEET CORN', '2d5b36', 'f6e6a8', 'corn', 'a8281c'), peas=('GREEN LANE', 'EARLY PEAS', 'e8d9ae', '23512c', 'pea', 'b0341f'), salmon=('GULL POINT', 'PINK SALMON', 'b8432f', 'f7ead0', 'fish', '1f3850'), coffee=('PRAIRIE BELLE', 'COFFEE', '7d1c18', 'f3d58a', 'cup', '1e1612'), soup=('MOTHER HALE', 'VEGETABLE SOUP', 'ead9ac', '8c1d16', 'tom', '274a68'), milk=('DAISY FIELD', 'EVAPORATED MILK', 'f0e8d2', '20406e', 'star', '20406e'), hash=('IRON RANGE', 'CORNED BEEF HASH', '2a2f52', 'f0d27c', 'star', 'a3281c'))
def _can(k):
    b, s, bg, fg, pic, ac = CANS[k]
    @pr('can_' + k, 520, 216, age=.45)
    def f(c):
        c.rect(0, 0, 1, 1, bg); c.rect(0, 0, 1, .06, fg); c.rect(0, .94, 1, 1, fg); c.rect(0, .075, 1, .09, ac); c.rect(0, .91, 1, .925, ac); c.rect(0, .60, .56, .90, ac)
        c.ell(.28, .52, .25, 'f7edd0', line=fg, lw=.012); fruit(c, pic, .28, .54, .2); c.text(b, .28, .185, .46, .16, fg, 'slab', out=ac if bg != 'ead9ac' else None, arch=.05); c.text(s, .28, .835, .5, .10, 'f7edd0', 'sans')
        c.rect(.61, .12, .97, .88, 'f3e8cb', fg); c.text(b, .79, .19, .28, .07, ac, 'serif'); c.copy(.64, .27, .3, .4, 12, '4a3b2c', 3); c.text('NET WT. 1 LB. 4 OZ.', .79, .74, .3, .055, '2c2018', 'sans'); c.text('PACKED FOR THE ' + b + ' CO.', .79, .82, .3, .045, '2c2018', 'sansr')
for _k in CANS: _can(_k)
BOX = dict(oats=('PLAINSMAN', 'ROLLED OATS', 'a8331e', 'f4e6bd', 'wheat', '1f3d5a'), crackers=('LONGHORN', 'SODA CRACKERS', 'efe2ba', '9a2517', 'star', '1f3d5a'), soap=('MAYBLOOM', 'SOAP FLAKES', '2b5f8c', 'fbf2d6', 'star', 'c43a28'), starch=('LILY', 'GLOSS STARCH', '2f6a4c', 'f8edd0', 'star', 'd8a630'), corn_fl=('SUNUP', 'CORN FLAKES', 'e9dcae', 'a42a1c', 'corn', '2f6a4c'), tea=('MANDALAY', 'BLACK TEA', '7f1b1c', 'f0cf7c', 'cup', '14100e'), salt=('PRAIRIE KING', 'TABLE SALT', '26426f', 'f5ecd6', 'star', '9a2517'), match=('BLUE TIP', 'KITCHEN MATCHES', 'c63a22', 'f7e9c4', 'star', '1f3f74'), cocoa=('VALENCIA', 'COCOA', '4a2412', 'eebf6a', 'cup', 'c23a22'), soda=('WHITE DOVE', 'BAKING SODA', 'd0761f', 'fdf3d8', 'star', '8c1d16'), shells=('PLAINSMAN', '12 GA. SHELLS', '2f4a35', 'f1d88a', 'star', '9a2517'), cigs=('DESERT CHIEF', 'CIGARETTES', 'd9c27c', '7f1b1c', 'star', '1c3a2c'))
def _box(k):
    b, s, bg, fg, pic, ac = BOX[k]
    @pr('box_' + k, 230, 320, age=.4)
    def f(c):
        c.rect(0, 0, 1, 1, bg); c.frame(.03, fg, .012); c.frame(.055, ac, .006); c.text(b, .5, .17, .8, .12, fg, 'slab', shadow=ac, arch=.05); c.ell(.5, .5, .20, 'f8eed2', line=ac, lw=.012); fruit(c, pic, .5, .5, .15); c.rect(.06, .72, .94, .84, ac); c.text(s, .5, .78, .78, .075, 'f8eed2', 'sans'); c.text('ONE POUND NET', .5, .905, .5, .035, fg, 'sansr')
for _k in BOX: _box(_k)
BOTL = dict(rye=('OLD PALADIN', 'STRAIGHT RYE WHISKEY', 'efe2bd', '5a1610'), gin=('CASTELLO', 'LONDON DRY GIN', 'dfe4cf', '1d402c'), bourbon=('KENTUCKY MARE', 'BOURBON', '18110d', 'dcb455'), rum=('SAN LAZARO', 'WHITE RUM', 'a62a1c', 'f5e7bf'), brandy=('VIEJO', 'GRAPE BRANDY', 'c99b3c', '2b110a'), tonic=('DR. ELLERBY', 'NERVE & BLOOD TONIC', 'e6d7ab', '27401f'), iodine=('POISON', 'TINCTURE OF IODINE', 'f2e6cb', 'b3241a'), aspirin=('CALDWELL', 'HEADACHE POWDERS', 'f0ead8', '1f3f74'), soda=('CHERRY RIDGE', 'SODA WATER', 'f3e4c0', 'a8201c'), beer=('LONE HOLLOW', 'LAGER BEER', 'd9b75c', '5a1610'), wine=('MISION VIEJA', 'SACRAMENTAL WINE', 'efe3c4', '4c1424'), oil=('RED DERRICK', 'MOTOR OIL', 'b5291a', 'f5e7bf'))
def _bot(k):
    b, s, bg, fg = BOTL[k]
    @pr('lab_' + k, 260, 190, age=.6)
    def f(c): c.rect(0, 0, 1, 1, bg); c.frame(.04, fg, .014); c.frame(.075, fg, .005); c.text(b, .5, .27, .82, .2, fg, 'serif', arch=.06); c.line([(.15, .45), (.85, .45)], fg, .01); c.text(s, .5, .57, .8, .12, fg, 'serifi'); c.copy(.2, .7, .6, .16, 3, fg, 2)
for _k in BOTL: _bot(_k)
for _i, (t, p_) in enumerate((('FRESH EGGS', '15c DOZ.'), ('SUGAR', '10 LBS 49c'), ('BREAD', '7c LOAF'), ('COFFEE', '29c LB.'), ('OVERALLS', '89c'), ('NO CREDIT', 'PLEASE'), ('LARD', '3 LBS 25c'), ('POTATOES', '2c LB.'))):
    def _m(t=t, p_=p_):
        @pr(f'price_{_i}', 200, 130)
        def f(c): c.rect(0, 0, 1, 1, 'f2e6c4'); c.frame(.04, 'a8281c', .025); c.text(t, .5, .3, .8, .22, '1c1512', 'sans'); c.text(p_, .5, .67, .8, .34, 'a8281c', 'slab')
    _m()
# ------------------------------------------------------------------ dials and faces
def face(c, bg, fg, n=60, big=5, r0=.86, r1=.94, a0=0, a1=360, lw=.006):
    for i in range(n + (a1 - a0 != 360)):
        a = math.radians(a0 + (a1 - a0) * i / n); q = r0 - (.05 if i % big == 0 else 0); c.line([(.5 + .5 * q * math.sin(a), .5 - .5 * q * math.cos(a)), (.5 + .5 * r1 * math.sin(a), .5 - .5 * r1 * math.cos(a))], fg, lw * (2 if i % big == 0 else 1))
def nums(c, L, fg, r, h, a0=0, step=30, f='serif', rot=False):
    for i, t in enumerate(L): a = math.radians(a0 + step * i); c.text(str(t), .5 + .5 * r * math.sin(a), .5 - .5 * r * math.cos(a), 0, h, fg, f)
ROM = ['XII', 'I', 'II', 'III', 'IIII', 'V', 'VI', 'VII', 'VIII', 'IX', 'X', 'XI']
def _clock(n, bg, L, name, f):
    @pr('clock_' + n, 400, 400, age=.5)
    def g(c): c.rect(0, 0, 1, 1, bg); c.ell(.5, .5, .47, None, line='1d1510', lw=.004); face(c, bg, '1d1510'); nums(c, L, '1d1510', .68, .085, f=f); c.text(name, .5, .34, .26, .035, '1d1510', 'ital')
_clock('roman', 'ece2c6', ROM, 'Meridian', 'serif'); _clock('arabic', 'f0ead8', [12] + list(range(1, 12)), 'Standard Time', 'round')
@pr('dial_safe', 300, 300, age=.1)
def _(c): c.rect(0, 0, 1, 1, '14110f'); face(c, 0, 'e9dfc6', 100, 10, .88, .97, lw=.005); nums(c, range(0, 100, 10), 'e9dfc6', .66, .075, step=36, f='sans')
@pr('dial_phone', 300, 300, age=.2)
def _(c): c.rect(0, 0, 1, 1, 'efe8d6'); L = ['Z\n0', '9', '8', '7', '6', '5', '4', '3', '2', '1']; T_ = ['OPER', 'WXY', 'TUV', 'PRS', 'MNO', 'JKL', 'GHI', 'DEF', 'ABC', '']; [(c.text(str((10 - i) % 10), .5 + .36 * math.sin(math.radians(150 + i * 28.5)), .5 - .36 * math.cos(math.radians(150 + i * 28.5)) - .02, 0, .07, 'a02018' if i == 0 else '14110f', 'sans'), T_[i] and c.text(T_[i], .5 + .36 * math.sin(math.radians(150 + i * 28.5)), .5 - .36 * math.cos(math.radians(150 + i * 28.5)) + .045, 0, .028, '14110f', 'sans')) for i in range(10)]
def _radio(n, w, h, kind):
    @pr('radio_' + n, w, h, age=.4)
    def f(c):
        c.rect(0, 0, 1, 1, 'e8b45a'); c.shade((.75 + .35 * ss(.8, 0, np.hypot(*(np.mgrid[0:c.h, 0:c.w].astype(np.float32) / np.array([c.h, c.w])[:, None, None] - .5)))).astype(np.float32))
        if kind == 'round':
            face(c, 0, '2a1708', 100, 10, .84, .93); nums(c, [55, 60, 70, 80, 90, 100, 110, 120, 140, 160], '2a1708', .64, .065, a0=-140, step=31, f='sans'); c.ell(.5, .5, .2, None, line='2a1708'); c.text('KILOCYCLES', .5, .72, .24, .035, '2a1708', 'sans'); c.text('Crescendo', .5, .36, .3, .06, '7c1a12', 'serifi'); c.line([(.5, .5), (.76, .2)], '9a1a12', .01)
        else:
            c.line([(.05, .5), (.95, .5)], '2a1708', .02); [c.line([(.05 + i * .009, .5), (.05 + i * .009, .36 if i % 10 == 0 else .43)], '2a1708', .012) for i in range(101)]; [c.text(str(t), .05 + i * .1, .22, 0, .16, '2a1708', 'sans') for i, t in enumerate([55, 60, 70, 80, 90, 100, 110, 120, 140, 150, 160])]; c.text('POLICE   AMATEUR   AIRCRAFT', .5, .74, .6, .13, '7c1a12', 'sans'); c.line([(.63, .05), (.63, .95)], '9a1a12', .02)
_radio('round', 300, 300, 'round'); _radio('slide', 420, 120, 's')
@pr('gauge', 200, 200, age=.4)
def _(c): c.rect(0, 0, 1, 1, 'ece4cc'); face(c, 0, '1d1510', 50, 5, .84, .92, -135, 135, .01); nums(c, range(0, 120, 20), '1d1510', .6, .1, -135, 54, 'sans'); c.text('LBS', .5, .72, .16, .07, '1d1510', 'sans'); c.line([(.5, .5), (.3, .3)], '9a1a12', .02); c.ell(.5, .5, .05, '1d1510')
@pr('scale_face', 360, 360, age=.4)
def _(c): c.rect(0, 0, 1, 1, 'f0e8d2'); face(c, 0, '1d1510', 100, 10, .86, .95); nums(c, ['0'] + list(range(1, 10)), '1d1510', .7, .08, step=36, f='slab'); c.text('HONEST WEIGHT', .5, .36, .4, .05, 'a02018', 'sans'); c.text('NO SPRINGS', .5, .7, .28, .035, '1d1510', 'sans'); c.line([(.5, .56), (.5, .12)], '9a1a12', .012); c.ell(.5, .5, .035, '1d1510')
# ------------------------------------------------------------------ paper
def _news(n, name, head, sub, seed):
    @pr('news_' + n, 420, 580, age=.8)
    def f(c):
        c.rect(0, 0, 1, 1, 'e6dcc0'); ink = '2b2622'; c.text(name, .5, .06, .86, .055, ink, 'serif'); c.line([(.04, .1), (.96, .1)], ink, .002); c.text('DALLAS, TEXAS     PRICE TWO CENTS     FINAL EDITION', .5, .115, .8, .011, ink, 'serif'); c.line([(.04, .13), (.96, .13)], ink, .002)
        c.text(head, .5, .185, .9, .07, ink, 'sans'); c.text(sub, .5, .245, .7, .022, ink, 'serif'); g = nz(int(c.h * .24), int(c.w * .42), 80, seed); a = np.clip(120 + 50 * g, 30, 215).astype(np.uint8); im = Image.fromarray(a).convert('RGBA'); c.im.paste(im, (int(.3 * c.w), int(.28 * c.h))); c.poly([(.36, .52), (.42, .40), (.6, .40), (.68, .52)], '37312c'); c.rect(.3, .28, .72, .52, None, ink, .002)
        for i in range(5):
            x = .04 + i * .188; top = .28 if i in (0, 4) else .55
            if 1 <= i <= 3: c.text(['BANK EXAMINER TELLS ALL', 'RAIN NOT EXPECTED', 'COTTON PRICES STEADY'][i - 1], x + .085, .56, .16, .014, ink, 'serif'); top = .58
            c.copy(x, top, .17, .97 - top, int((.97 - top) * 88), '55504a', seed + i)
_news('a', 'The Dallas Dispatch', 'BANK ROBBED; PAIR FLEE', 'Couple in tan V-8 outruns three counties', 4); _news('b', 'Boise City Herald', 'BLACK DUST BURIES ROADS', 'Third storm this month closes schools and stores', 9)
@pr('ledger', 520, 360, age=.5)
def _(c):
    c.rect(0, 0, 1, 1, 'efe6c9'); r = np.random.default_rng(3)
    for p in (0, .5):
        for i in range(24): c.line([(p + .02, .1 + i * .036), (p + .48, .1 + i * .036)], '9fb4b8', .002)
        for x in (.09, .33, .40, .46): c.line([(p + x, .06), (p + x, .96)], 'c0645a', .0025)
        for i in range(21):
            y = .118 + i * .036; c.text(str(r.integers(1, 31)), p + .055, y, 0, .022, '26324e', 'ital'); c.text(['Wheat, 40 bu.', 'J. Tolliver, note due', 'Deposit', 'Seed & twine', 'Interest', 'M. Yoder', 'Feed, on acct.', 'Payroll'][r.integers(8)], p + .1, y, 0, .024, '26324e', 'ital', anchor='l'); c.text(f'{r.integers(1, 99)}.{r.integers(10, 99)}', p + .39, y, 0, .022, '26324e', 'ital', anchor='r')
    v = np.abs(np.linspace(-1, 1, c.w)); c.shade(np.tile(.62 + .38 * ss(0, .13, v), (c.h, 1)).astype(np.float32))
@pr('letter', 240, 320, age=.6)
def _(c):
    c.rect(0, 0, 1, 1, 'f1e7cb'); r = np.random.default_rng(8)
    for i in range(20):
        x = .1; y = .12 + i * .04; p = []
        while x < (.9 if i % 6 != 5 else .5): p.append((x, y + r.normal(0, .006))); x += .008
        c.line(p, '2b3550', .003)
@pr('form', 260, 340, age=.45)
def _(c): c.rect(0, 0, 1, 1, 'ece2c4'); c.text('FIRST STATE BANK', .5, .07, .7, .035, '2b2622', 'serif'); c.text('PROMISSORY NOTE', .5, .12, .5, .02, '2b2622', 'sans'); [c.line([(.08, .2 + i * .055), (.92, .2 + i * .055)], '5a5148', .0025) for i in range(12)]; c.copy(.08, .87, .84, .08, 5, '4a433b', 1); c.text('$ 640.00', .75, .185, .2, .025, '26324e', 'ital'); c.ell(.2, .8, .05, None, line='a83a2c', lw=.005); c.text('PAST DUE', .55, .62, .5, .07, 'b03a2c', 'sans')
def _mag(n, t, bg, fg, sub, pic):
    @pr('mag_' + n, 230, 310, age=.35)
    def f(c):
        c.rect(0, 0, 1, 1, bg); g = np.linspace(1.08, .75, c.h)[:, None] * np.ones((1, c.w)); c.shade(g.astype(np.float32)); c.text(t, .5, .1, .9, .12, fg, 'slab', shadow='1a1410'); c.text('10c', .9, .2, .12, .04, fg, 'sans')
        if pic == 'plane': c.poly([(.1, .5), (.9, .42), (.92, .47), (.12, .56)], 'c03a26'); c.poly([(.42, .35), (.55, .34), (.62, .75), (.52, .78)], 'd9b04c'); c.poly([(.45, .74), (.68, .70), (.69, .74), (.47, .78)], 'c03a26'); c.ell(.48, .36, .05, '3a3a3a')
        elif pic == 'moon': c.ell(.7, .35, .11, 'f2e2ac'); c.poly([(0, .8), (.3, .55), (.5, .7), (.8, .5), (1, .72), (1, 1), (0, 1)], '1c1d2a'); c.poly([(.42, .9), (.44, .6), (.5, .55), (.56, .6), (.58, .9)], '0f0d10'); c.ell(.5, .55, .035, '0f0d10'); c.rect(.44, .515, .56, .528, '0f0d10')
        elif pic == 'lady':
            [c.rect(x / 10, .62 + y * .045, (x + 1) / 10, .665 + y * .045, 'b03428' if (x + y) % 2 else 'f0e4cc') for x in range(10) for y in range(9)]; glow(c, .5, .5, .4, 'fff0c8', .5); c.ell(.5, .66, .30, '3a2418', ry=.07); c.ell(.5, .645, .30, 'd8d2c4', ry=.07); c.ell(.5, .60, .245, '8a4a1c', ry=.085); c.ell(.5, .585, .235, 'd08a3c', ry=.080); [c.line([(.5 + x, .585 - .05 * (1 - (x / .3) ** 2)), (.5 + x * .9 + .05, .585 + .05 * (1 - (x / .3) ** 2))], 'a8601f', .008) for x in np.linspace(-.24, .2, 8)]; [glow(c, .4 + i * .1 + .02 * math.sin(j), .50 - j * .028, .03, 'f4ead8', .5) for i in range(3) for j in range(5)]
        elif pic == 'tractor': c.poly([(0, .75), (1, .62), (1, 1), (0, 1)], '8a6a34'); c.ell(.35, .66, .11, '241c18', line='b0301f', lw=.02); c.ell(.7, .67, .06, '241c18', line='b0301f', lw=.015); c.rect(.36, .5, .74, .6, '3a6a3c'); c.rect(.62, .4, .645, .5, '241c18')
        c.rect(0, .9, 1, 1, fg); c.text(sub, .5, .95, .86, .04, bg, 'sans')
_mag('air', 'SKY TRAILS', '2a5a80', 'f4dfa0', 'ACE OF THE MAIL ROUTE', 'plane'); _mag('det', 'NIGHT CASES', '3a2050', 'f0c84a', 'WHO SHOT THE NIGHT CLERK?', 'moon'); _mag('lady', 'HEARTH & HOME', 'e0cfa4', '7a1c1c', 'FORTY SUPPERS FOR A QUARTER', 'lady'); _mag('farm', 'PLAINS FARMER', 'c8b06a', '27432a', 'WILL THE RAIN COME BACK?', 'tractor')
@pr('spines', 1024, 220, age=.3)
def _(c):
    r = np.random.default_rng(12); x = 0; cols = ['5a1e18', '22392c', '1f2c44', '4a3220', '7c5a2c', '2c2622', '6a6248', '3e1d2c']; T_ = ['HISTORY OF TEXAS', 'COMMON LAW', 'HOLY BIBLE', 'POEMS', 'SURGERY', 'THE LONG ROAD', 'CATTLE', 'LAND ACTS 1919', 'ATLAS', 'HYMNS', 'RIVER SONGS', 'ACCOUNTS', 'BOTANY', 'STATUTES II', 'MECHANICS', 'THE DUST']
    for i in range(16):
        w = 1 / 16; c.rect(x, 0, x + w, 1, cols[r.integers(8)]); g = 'd2aa58'; [c.rect(x + .002, y, x + w - .002, y + .012, g) for y in (.07, .1, .88, .91)]
        F = font('serif', 60); b = F.getbbox(T_[i]); k = Image.new('L', (b[2] + 8, 74)); ImageDraw.Draw(k).text((4, 0), T_[i], font=F, fill=255); k = k.rotate(90, expand=True).resize((int(c.w * w * .55), int(c.h * min(.66, .06 * len(T_[i]))))); c.im.paste(Image.new('RGBA', k.size, rgb(g)), (int((x + w * .22) * c.w), int(c.h * .5 - k.height / 2)), k); x += w
    v = np.abs(np.linspace(0, 16, c.w) % 1 - .5) * 2; c.shade(np.tile(1.05 - .5 * v ** 3, (c.h, 1)).astype(np.float32))
@pr('calendar', 260, 420, age=.6)
def _(c):
    c.rect(0, 0, 1, 1, 'f0e6c8'); c.im.paste(scene('cabin', int(c.w * .9), int(c.h * .42), 7).convert('RGBA'), (int(c.w * .05), int(c.h * .03))); c.text('YODER MERCANTILE', .5, .49, .8, .04, '8c1d16', 'slab'); c.text('MAY 1934', .5, .56, .5, .045, '1d1510', 'serif')
    for i in range(7): c.text('SMTWTFS'[i], .1 + i * .133, .62, 0, .022, '8c1d16', 'sans')
    for d in range(31): q = d + 2; c.text(str(d + 1), .1 + q % 7 * .133, .67 + q // 7 * .065, 0, .034, '8c1d16' if q % 7 == 0 else '1d1510', 'serif')
@pr('wanted', 280, 380, age=.9)
def _(c):
    c.rect(0, 0, 1, 1, 'e4d6ae'); c.text('WANTED', .5, .1, .8, .11, '1d1510', 'slab'); c.text('FOR BANK ROBBERY', .5, .19, .7, .035, '1d1510', 'sans')
    for x in (.29, .71): c.rect(x - .17, .24, x + .17, .55, '8f8268'); c.ell(x, .37, .055, '463b2e', ry=.075); c.poly([(x - .15, .55), (x - .09, .46), (x + .09, .46), (x + .15, .55)], '2e261e'); c.rect(x - .1, .30, x + .1, .315, '2a221b') if x < .5 else c.ell(x, .32, .05, '2a221b', ry=.03)
    c.text('$1,000 REWARD', .5, .62, .8, .065, '9a1d14', 'slab'); c.copy(.1, .68, .8, .2, 10, '4a3f30', 5); c.text('NOTIFY ANY PEACE OFFICER', .5, .93, .7, .025, '1d1510', 'sans')
def sky(c, top, low, y0=0., y1=1., stars=0):
    """Vertical litho gradient with grain."""
    k = np.asarray(c.im).astype(np.float32).copy(); a, b = int(y0 * c.h), int(y1 * c.h); t = np.linspace(0, 1, b - a)[:, None, None]; g = nz(b - a, c.w, 5, 31)[..., None] * 5 + nz(b - a, c.w, 260, 8)[..., None] * 5; k[a:b, :, :3] = np.array(rgb(top)[:3]) * (1 - t) + np.array(rgb(low)[:3]) * t + g; k[a:b, :, 3] = 255; c.im = Image.fromarray(np.clip(k, 0, 255).astype(np.uint8), 'RGBA'); c.d = ImageDraw.Draw(c.im); r = np.random.default_rng(3)
    for _ in range(stars): x, y = r.uniform(0, 1), y0 + r.uniform(0, 1) ** 1.5 * (y1 - y0) * .8; c.ell(x, y, r.uniform(.0008, .0024), 'f4e8c0')
def glow(c, x, y, r, col, k=1.):
    v, u = np.mgrid[0:c.h, 0:c.w].astype(np.float32); d = np.hypot(u - x * c.w, v - y * c.h) / (r * c.h); g = np.clip(1 - d, 0, 1)[..., None] ** 2 * k; a = np.asarray(c.im).astype(np.float32).copy(); a[..., :3] += (np.array(rgb(col)[:3]) - a[..., :3]) * np.clip(g, 0, 1); c.im = Image.fromarray(a.astype(np.uint8), 'RGBA'); c.d = ImageDraw.Draw(c.im)
def hills(c, y, amp, col, seed, l=.4):
    n = nz(2, c.w, l * c.w, seed)[0] * amp; c.d.polygon([(0, c.h)] + [(i, (y + n[i]) * c.h) for i in range(0, c.w, 4)] + [(c.w, c.h)], fill=rgb(col))
def _poster(n, t, sub, fg, pic, w=300, h=440):
    @pr('poster_' + n, w, h, age=.35)
    def f(c):
        if pic == 'train':
            sky(c, '1a2440', 'd9743a', 0, .8, 60); glow(c, .5, .62, .5, 'f6c86a', .9); hills(c, .60, .012, '3a2430', 4); hills(c, .66, .008, '241720', 9); [c.poly([(.5 + s * .012, .60), (.5 + s * .02, .60), (.5 + s * .62, .9), (.5 + s * .5, .9)], 'c8894a') for s in (-1, 1)]; [c.rect(.5 - (.03 + .5 * q * q), .62 + .26 * q * q, .5 + (.03 + .5 * q * q), .624 + .266 * q * q, '120c10') for q in np.linspace(.1, 1, 9)]
            r = np.random.default_rng(2); [glow(c, .5 + i * .028 + r.normal(0, .015), .40 - i * .012, .05 + i * .012, '8a7470' if i % 2 else 'b89a80', .7) for i in range(13)]
            X, Y = .5, .60; c.rect(X - .035, Y - .22, X + .035, Y - .1, '100c10'); c.poly([(X - .05, Y - .22), (X + .05, Y - .22), (X + .035, Y - .195), (X - .035, Y - .195)], '100c10'); c.ell(X, Y, .118, '0c090c'); c.ell(X, Y, .108, '1d1a22', line='5a4e52', lw=.003); c.ell(X, Y, .06, '0f0d12', line='4a4046', lw=.002); [c.ell(X + .098 * c.h / c.w * math.cos(a), Y + .098 * math.sin(a), .004, '6a5c58') for a in np.linspace(0, 6.28, 17)[:16]]; c.ell(X, Y - .125, .026, '1d1a22'); glow(c, X, Y - .125, .16, 'fff0c0', 1.); c.ell(X, Y - .125, .020, 'fffbe6'); c.rect(X - .24, Y + .10, X + .24, Y + .13, '0c090c'); c.poly([(X - .2, Y + .13), (X + .2, Y + .13), (X + .3, Y + .24), (X, Y + .27), (X - .3, Y + .24)], '100c10'); [c.line([(X + s * .02, Y + .135), (X + s * .042, Y + .25)], '7a3a24', .004) for s in range(-6, 7)]; [c.ell(X + s * .17, Y + .115, .010, 'c8a070') for s in (-1, 1)]
        elif pic == 'car':
            sky(c, '16324a', 'f0b060', 0, .62, 40); glow(c, .62, .58, .34, 'fff0b8', 1.); c.ell(.62, .57, .075, 'fff4cc'); hills(c, .56, .022, '5a4a5a', 5, .5); hills(c, .60, .012, '3a2c36', 12); hills(c, .66, .006, '1c151a', 3); c.poly([(.60, .645), (.64, .645), (.98, 1), (.12, 1)], '6a5648'); [c.poly([(.619 - q * .035, .66 + q * .2), (.623 - q * .03, .66 + q * .2), (.622 - q * .08, .70 + q * .22), (.612 - q * .09, .70 + q * .22)], 'e8d090') for q in (0, .45, 1.)]
            X, Y, k = .34, .80, 1.; bd = '0f0c10'; c.poly([(X - .25, Y), (X - .24, Y - .055), (X - .13, Y - .062), (X - .10, Y - .115), (X + .06, Y - .118), (X + .09, Y - .066), (X + .25, Y - .058), (X + .27, Y)], bd); [c.poly(q, 'd8984a') for q in ([(X - .105, Y - .068), (X - .085, Y - .108), (X - .025, Y - .110), (X - .025, Y - .068)], [(X - .012, Y - .068), (X - .012, Y - .110), (X + .048, Y - .110), (X + .070, Y - .068)])]; [(c.ell(X + s * .165, Y + .004, .040, bd), c.ell(X + s * .165, Y + .004, .016, 'b8a080')) for s in (-1, 1)]; glow(c, X + .29, Y - .034, .07, 'fff2c0', .9); c.line([(X - .23, Y - .056), (X + .24, Y - .06)], 'c87a40', .003); r = np.random.default_rng(4); [glow(c, X - .30 - i * .05, Y + .005 - i * .006, .03 + .012 * i, 'a88468', .7) for i in range(5)]
        else:
            sky(c, '101a34', '3c3a5a', 0, .7, 90); c.ell(.80, .30, .040, 'f4e6b8'); glow(c, .80, .30, .16, 'f4e6b8', .35); hills(c, .68, .010, '1a1620', 6); X, Y = .46, .72; c.poly([(X - .33, Y), (X - .33, Y - .16), (X - .24, Y - .26), (X, Y - .33), (X + .24, Y - .26), (X + .33, Y - .16), (X + .33, Y)], '5a1a14'); c.poly([(X - .36, Y - .15), (X - .25, Y - .265), (X, Y - .345), (X + .25, Y - .265), (X + .36, Y - .15), (X + .33, Y - .155), (X + .235, Y - .25), (X, Y - .325), (X - .235, Y - .25), (X - .33, Y - .155)], '1c1012'); [c.line([(X - .33 + i * .044, Y), (X - .33 + i * .044, Y - .15)], '41110e', .002) for i in range(16)]
            c.rect(X - .11, Y - .15, X + .11, Y, 'ffd06a'); glow(c, X, Y - .05, .30, 'ffd880', .75); c.rect(X - .11, Y - .15, X + .11, Y, 'ffe29a'); c.rect(X - .05, Y - .255, X + .05, Y - .20, 'ffd67a'); bd = '1a0f10'
            for x, q, s in ((X - .05, 1, 1), (X + .045, .95, -1)): c.ell(x, Y - .098 * q, .012, bd); c.poly([(x - .018, Y - .085 * q), (x + .018, Y - .085 * q), (x + (.045 if s < 0 else .014), Y - .012), (x - (.045 if s < 0 else .014), Y - .012)], bd); c.line([(x + s * .015, Y - .075), (x + s * .06, Y - .09)], bd, .007); [c.line([(x + e * .010, Y - .02), (x + e * .014, Y)], bd, .006) for e in (-1, 1)]
            hills(c, .725, .004, '120d12', 8); [glow(c, x, y, .03, 'ffcf70', 1.) for x, y in [(.08 + i * .07, .42 + .05 * (2 * i / 12 - 1) ** 2) for i in range(13)]]; [c.ell(.08 + i * .07, .42 + .05 * (2 * i / 12 - 1) ** 2, .006, 'fff0b0') for i in range(13)]
        c.text(t, .5, .13, .90, .13, fg, 'slab', shadow='0c0808', out='5a1a10', arch=.035); c.rect(0, .89, 1, 1, '140e0c'); c.line([(0, .892), (1, .892)], fg, .004); c.text(sub, .5, .945, .86, .045, fg, 'sans')
_poster('train', 'THE LAST EXPRESS', 'ALL TALKING  ALL THRILLS', 'f8dc84', 'train'); _poster('love', 'TWO FOR RENO', 'A HEART AT EVERY MILE', 'f8e6b4', 'car'); _poster('band', 'BIG BARN DANCE', 'SATURDAY  25c  LADIES FREE', 'fbe2a0', 'barn')
def scene(kind, w, h, seed=3):
    """A landscape in oils: layered hills, sky and brush strokes."""
    y, x = np.mgrid[0:h, 0:w].astype(np.float32); u, v = x / w, y / h; mixc = lambda a, b, t: np.array(a, np.float32) + (np.array(b, np.float32) - np.array(a, np.float32)) * t[..., None]; n1, n2 = nz(h, w, w / 2, seed), nz(h, w, w / 8, seed + 1)
    K = mixc((.93, .80, .58), (.42, .56, .68), ss(.5, 0, v)); K = K + (np.array([.97, .9, .8]) - K) * (ss(.2, 1.6, n1 + .4 * n2 - 2 * v) * .8)[..., None]
    for i, (hz, am, col) in enumerate((((.44, .05, (.50, .56, .62)), (.52, .04, (.42, .48, .42)), (.60, .035, (.50, .46, .26)), (.74, .03, (.38, .34, .16))) if kind != 'sea' else ((.5, .002, (.30, .42, .46)),))): rr = nz(2, w, w / (2 + i), seed + 5 + i)[0]; m = ss(-.004, .004, v - hz - am * rr[None]); K = K * (1 - m[..., None]) + (np.array(col) * (1 + .12 * n2 + .1 * nz(h, w, 14, seed + 9 + i))[..., None]) * m[..., None]
    if kind == 'river': c_ = .5 + .15 * np.sin((v - .6) * 10); m = ss(.02 + .3 * (v - .58), .01 + .28 * (v - .58), np.abs(u - c_)) * ss(.6, .63, v); K = K * (1 - m[..., None]) + mixc((.80, .74, .62), (.34, .44, .50), ss(.6, 1, v + .04 * n2)) * m[..., None]
    if kind == 'sea': K = K * (1 + (.12 * nz(h, w, 30, seed + 4) * ss(.5, .6, v))[..., None])
    im = Image.fromarray((np.clip(K, 0, 1) * 255).astype(np.uint8)); d = ImageDraw.Draw(im); r = np.random.default_rng(seed)
    if kind == 'sea': X, Y, q = w * .55, h * .62, h * .3; d.polygon([(X - q * .8, Y), (X + q * .9, Y), (X + q * .6, Y + q * .25), (X - q * .6, Y + q * .25)], fill=(52, 36, 28)); [d.polygon([(X + a * q, Y - q * 1.2), (X + a * q, Y - .05 * q), (X + (a + .55) * q, Y - .1 * q)], fill=(222, 208, 180)) for a in (-.7, -.1, .4)]
    else:
        for _ in range(12):
            cx = r.uniform(.02, .98) * w; b = h * r.uniform(.66, .92); q = h * (b / h - .45) * .7; d.line((cx, b, cx, b - q * .6), fill=(60, 44, 30), width=max(2, int(q * .06)))
            for _ in range(60): a, e_, t = r.normal(0, q * .18), r.normal(0, q * .2), q * .07; g = int(r.integers(44, 104)); d.ellipse((cx + a - t, b - q * .75 + e_ - t, cx + a + t, b - q * .75 + e_ + t), fill=(g + 6, g + 14, 36))
    if kind == 'cabin': X, Y, q = w * .5, h * .72, h / 5; d.polygon([(X, Y), (X + q * 1.6, Y), (X + q * 1.6, Y - q * .7), (X, Y - q * .7)], fill=(98, 72, 50)); d.polygon([(X - q * .15, Y - q * .65), (X + q * .8, Y - q * 1.3), (X + q * 1.75, Y - q * .65)], fill=(74, 52, 42)); d.rectangle((X + q * .6, Y - q * .5, X + q * .9, Y), fill=(38, 26, 20))
    a = np.asarray(im.filter(ImageFilter.MedianFilter(7)), np.float32) / 255; st = nz(h, w, 7, seed + 20); gx = np.gradient(st, axis=1); return Image.fromarray((np.clip(a * (1 + .07 * gx)[..., None], 0, 1) * 255).astype(np.uint8))
for _k, _w, _h, _s in (('river', 640, 440, 3), ('plains', 640, 440, 11), ('cabin', 512, 380, 23), ('sea', 640, 440, 31)):
    def _m(k=_k, s_=_s):
        def f(c): c.im = scene(k, c.w, c.h, s_).convert('RGBA')
        PR['pic_' + k] = (f, _w, _h, 'print', .3, {})
    _m()
for _k, _s in (('cabin', 41), ('plains', 52), ('river', 63)):
    def _m(k=_k, s_=_s):
        def f(c): im = scene(k, c.w, c.h, s_).convert('L').filter(ImageFilter.GaussianBlur(2)); a = np.asarray(im, np.float32)[..., None] / 255; a = (a - .5) * 1.25 + .5; y, x = np.mgrid[-1:1:c.h * 1j, -1:1:c.w * 1j]; v = ss(1.15, .7, np.hypot(x, y))[..., None]; a = np.clip(a, .05, 1) * np.array([1., .86, .66]) * v + np.array([.88, .80, .64]) * (1 - v); c.im = Image.fromarray((np.clip(a, 0, 1) * 255).astype(np.uint8)).convert('RGBA')
        PR['photo_' + k] = (f, 300, 220, 'print', .5, {})
    _m()
@pr('eyechart', 240, 420, age=.4)
def _(c): c.rect(0, 0, 1, 1, 'f3ecd8'); [c.text(t, .5, y, min(.84, .3 + .1 * len(t)) if i else .25, h, '14110f', 'slab') for i, (t, y, h) in enumerate((('E', .13, .15), ('F P', .3, .10), ('T O Z', .43, .075), ('L P E D', .54, .055), ('P E C F D', .63, .042), ('E D F C Z P', .71, .032), ('F E L O P Z D', .78, .024), ('D E F P O T E C', .84, .018)))]
@pr('diploma', 380, 280, age=.5)
def _(c): c.rect(0, 0, 1, 1, 'efe4c2'); c.frame(.05, '2b2622', .006); c.text('Red River College of Medicine', .5, .2, .78, .09, '1d1510', 'serifi'); c.text('be it known that', .5, .33, .25, .035, '1d1510', 'ital'); c.text('Hollis Finch', .5, .46, .5, .1, '1d1510', 'ital'); c.copy(.15, .58, .7, .16, 5, '4a433b', 7); c.ell(.2, .84, .07, 'b03a24', line='7a1c12'); c.line([(.5, .88), (.9, .88)], '1d1510', .003); c.text('Registrar', .7, .92, .12, .03, '1d1510', 'ital')
@pr('license', 260, 200, age=.5)
def _(c): c.rect(0, 0, 1, 1, 'e9dfbf'); c.frame(.05, '2f5a40', .02); c.text('STATE OF TEXAS', .5, .24, .7, .12, '2f5a40', 'slab'); c.text('LICENSE TO DO BUSINESS', .5, .4, .7, .07, '1d1510', 'sans'); c.copy(.15, .52, .7, .3, 6, '4a433b', 9)
@pr('sheetmusic', 480, 320, age=.5)
def _(c):
    c.rect(0, 0, 1, 1, 'f0e8d0'); r = np.random.default_rng(2)
    for p in (0, .5):
        if not p: c.text('Red River Moon', .25, .06, .3, .05, '1d1510', 'serifi')
        for s in range(6):
            y = .14 + s * .14; [c.line([(p + .03, y + i * .013), (p + .47, y + i * .013)], '2b2622', .0022) for i in range(5)]; x = p + .07
            while x < p + .46: q = y + r.integers(0, 9) * .0065; c.ell(x, q, .008, '1d1510', ry=.006); c.line([(x + .0045, q), (x + .0045, q - .045)], '1d1510', .003); x += r.uniform(.013, .03)
@pr('map', 640, 460, age=.6)
def _(c):
    c.rect(0, 0, 1, 1, 'e8dcb4'); a = nz(c.h, c.w, 300, 6); c.shade((1 + .05 * a).astype(np.float32)); r = np.random.default_rng(4); c.line([(0, .35), (.2, .4), (.35, .33), (.55, .42), (.75, .38), (1, .5)], '6f93a4', .012); T_ = [('DALLAS', .5, .62), ('JOPLIN', .82, .16), ('GIBSLAND', .86, .74), ('BOISE CITY', .13, .14), ('KILGORE', .68, .7), ('GRAPEVINE', .42, .5)]
    for i in range(6):
        for j in range(i):
            p, q = T_[i], T_[j]; m = ((p[1] + q[1]) / 2 + r.normal(0, .04), (p[2] + q[2]) / 2 + r.normal(0, .04)); (i + j) % 2 and c.line([p[1:], m, q[1:]], 'b04a34', .005)
    for t, x, y in T_: c.ell(x, y, .013, '1d1510'); c.text(t, x, y - .045, 0, .035, '1d1510', 'sans')
    [c.line([(i / 8, 0), (i / 8, 1)], 'b7ab86', .002) for i in range(1, 8)]; [c.line([(0, i / 6), (1, i / 6)], 'b7ab86', .002) for i in range(1, 6)]; c.rect(.03, .78, .32, .95, 'efe6c6', '1d1510', .004); c.text('ROAD MAP OF THE SOUTHWEST', .175, .83, .26, .035, '1d1510', 'sans'); c.text('1933', .175, .9, .08, .04, '9a1d14', 'slab')
SU = {'S': '15110f', 'C': '15110f', 'H': 'a82018', 'D': 'a82018'}
def suit(c, k, x, y, r, col):
    q = r * c.h; X, Y = x * c.w, y * c.h; f = rgb(col); d = c.d
    if k == 'D': d.polygon([(X, Y - q), (X + q * .72, Y), (X, Y + q), (X - q * .72, Y)], fill=f)
    elif k == 'H': [d.ellipse((X + s * q * .45 - q * .5, Y - q * .75, X + s * q * .45 + q * .5, Y + q * .25), fill=f) for s in (-1, 1)]; d.polygon([(X - q * .9, Y - q * .05), (X + q * .9, Y - q * .05), (X, Y + q)], fill=f)
    elif k == 'S': [d.ellipse((X + s * q * .45 - q * .48, Y - q * .3, X + s * q * .45 + q * .48, Y + q * .6), fill=f) for s in (-1, 1)]; d.polygon([(X - q * .86, Y), (X + q * .86, Y), (X, Y - q)], fill=f); d.polygon([(X, Y), (X - q * .3, Y + q), (X + q * .3, Y + q)], fill=f)
    else: [d.ellipse((X + a * q - q * .45, Y + b * q - q * .45, X + a * q + q * .45, Y + b * q + q * .45), fill=f) for a, b in ((0, -.5), (-.5, .18), (.5, .18))]; d.polygon([(X, Y), (X - q * .3, Y + q), (X + q * .3, Y + q)], fill=f)
@pr('cards', 1014, 440, age=.25)
def _(c):  # 13 x 4 faces
    PIP = {1: [(.5, .5)], 2: [(.5, .2), (.5, .8)], 3: [(.5, .2), (.5, .5), (.5, .8)]}; two = lambda ys: [(x, y) for x in (.3, .7) for y in ys]; PIP.update({4: two((.2, .8)), 5: two((.2, .8)) + [(.5, .5)], 6: two((.2, .5, .8)), 7: two((.2, .5, .8)) + [(.5, .35)], 8: two((.2, .5, .8)) + [(.5, .35), (.5, .65)], 9: two((.2, .4, .6, .8)) + [(.5, .5)], 10: two((.2, .4, .6, .8)) + [(.5, .3), (.5, .7)]})
    for j, s in enumerate('SHDC'):
        for i in range(13):
            k = C(78, 110, 'f4ecd6'); k.frame(.01, 'b9ae90', .008); n = 'A23456789TJQK'[i] if i != 9 else '10'
            for a in (0, 1): k.text(n, .12, .09, .14, .11, SU[s], 'slab'); suit(k, s, .12, .2, .035, SU[s]); k.im = k.im.rotate(180); k.d = ImageDraw.Draw(k.im)
            if i < 10: [suit(k, s, .5 + (x - .5) * .9, .5 + (y - .5) * .9, .06 if i else .16, SU[s]) for x, y in PIP[i + 1]]
            else:
                k.rect(.22, .1, .78, .9, 'ead79c', '1f3560', .01)
                for a in (0, 1): k.poly([(.22, .5), (.3, .32), (.7, .32), (.78, .5)], 'b02a1c'); k.poly([(.42, .5), (.45, .33), (.55, .33), (.58, .5)], '1f3560'); k.ell(.5, .25, .065, 'eacba4'); k.rect(.36, .13, .64, .19, 'd9a83c'); k.im = k.im.rotate(180); k.d = ImageDraw.Draw(k.im)
            c.im.paste(k.im, (int(c.w * i / 13), int(c.h * j / 4)))
@pr('cardback', 78, 110, age=.25)
def _(c): c.rect(0, 0, 1, 1, 'f4ecd6'); c.rect(.08, .06, .92, .94, '9a2018'); [c.line([(.08, y / 20), (.92, y / 20 + .3)], 'e8c8b0', .005) for y in range(0, 14)]; [c.line([(.92, y / 20), (.08, y / 20 + .3)], 'e8c8b0', .005) for y in range(0, 14)]
def _bill(n, col):
    @pr(f'bill_{n}', 300, 128, age=.5)
    def f(c): c.rect(0, 0, 1, 1, 'd9d6ba'); c.rect(.02, .05, .98, .95, None, col, .03); c.frame(.12, col, .008); c.text('SILVER CERTIFICATE', .5, .17, .4, .08, col, 'serif'); c.ell(.5, .55, .28, 'a9ab90', line=col, lw=.012, ry=.33); c.ell(.5, .47, .09, '5a5f4c', ry=.13); c.poly([(.42, .84), (.46, .64), (.54, .64), (.58, .84)], '3c4234'); [c.text(str(n), x, y, 0, .2, col, 'slab') for x in (.09, .91) for y in (.2, .8)]; c.text({1: 'ONE', 5: 'FIVE', 10: 'TEN', 20: 'TWENTY'}[n] + ' DOLLARS', .5, .89, .36, .08, col, 'serif'); c.ell(.76, .55, .16, '2f5fa0' if n < 5 else '3a7a4c'); c.copy(.16, .4, .16, .3, 5, col, n)
for _n in (1, 5, 10, 20): _bill(_n, '35402f')
@pr('roulette', 520, 520, age=.15)
def _(c):
    c.rect(0, 0, 1, 1, '3a2010'); N = [0, 28, 9, 26, 30, 11, 7, 20, 32, 17, 5, 22, 34, 15, 3, 24, 36, 13, 1, '00', 27, 10, 25, 29, 12, 8, 19, 31, 18, 6, 21, 33, 16, 4, 23, 35, 14, 2]; R = {1, 3, 5, 7, 9, 12, 14, 16, 18, 19, 21, 23, 25, 27, 30, 32, 34, 36}; s = 360 / 38
    for i, n in enumerate(N): c.d.pieslice((c.w * .01, c.h * .01, c.w * .99, c.h * .99), i * s - 90, (i + 1) * s - 90, fill=rgb('2c6a3c' if n in (0, '00') else 'a3231a' if n in R else '17130f'), outline=rgb('c9a04c'), width=4)
    for i, n in enumerate(N):
        a = i * s + s / 2; F = font('serif', 46); k = Image.new('L', (80, 60)); ImageDraw.Draw(k).text((40, 30), str(n), font=F, fill=255, anchor='mm'); k = k.rotate(-a, expand=True, resample=Image.BICUBIC); x, y = c.w * (.5 + .45 * math.sin(math.radians(a))), c.h * (.5 - .45 * math.cos(math.radians(a))); c.im.paste(Image.new('RGBA', k.size, rgb('f3e9cf')), (int(x - k.width / 2), int(y - k.height / 2)), k)
    c.ell(.5, .5, .39, '2a170c', line='c9a04c', lw=.006)
@pr('layout_roulette', 900, 400, age=.4)
def _(c):
    c.rect(0, 0, 1, 1, '23633c'); g = 'e6d28a'; R = {1, 3, 5, 7, 9, 12, 14, 16, 18, 19, 21, 23, 25, 27, 30, 32, 34, 36}; x0, w = .12, .064
    for i in range(12):
        for j in range(3): n = i * 3 + 3 - j; X, Y = x0 + i * w, .08 + j * .19; c.rect(X, Y, X + w, Y + .19, None, g, .008); c.ell(X + w / 2, Y + .095, .07, 'a8261c' if n in R else '17130f'); c.text(str(n), X + w / 2, Y + .095, 0, .08, 'f3e9cf', 'serif')
    for j, t in enumerate(('0', '00')): c.rect(.05, .08 + j * .285, x0, .365 + j * .285, None, g, .008); c.text(t, .085, .22 + j * .285, 0, .1, g, 'serif')
    for j, t in enumerate(('1st 12', '2nd 12', '3rd 12')): c.rect(x0 + j * 4 * w, .65, x0 + (j + 1) * 4 * w, .79, None, g, .008); c.text(t, x0 + (j + .5) * 4 * w, .72, 0, .08, g, 'serif')
    for j, t in enumerate(('1 to 18', 'EVEN', 'RED', 'BLACK', 'ODD', '19 to 36')): c.rect(x0 + j * 2 * w, .79, x0 + (j + 1) * 2 * w, .93, None, g, .008); c.text(t, x0 + (j + .5) * 2 * w, .86, 0, .065, g, 'serif')
@pr('reels', 160, 400, age=.4)
def _(c):
    c.rect(0, 0, 1, 1, 'f1e7cb')
    for j in range(3):
        for i in range(6):
            x, y = (j + .5) / 3, (i + .5) / 6; k = (i * 2 + j * 3) % 6
            if k == 0: c.ell(x - .06, y + .02, .028, 'b0201a'); c.ell(x + .06, y + .025, .028, 'b0201a'); c.line([(x - .06, y), (x, y - .05), (x + .06, y)], '3f6a2a', .006)
            elif k == 1: c.ell(x, y, .045, 'e0a028', ry=.032)
            elif k == 2: c.rect(x - .12, y - .025, x + .12, y + .025, '15110f'); c.text('BAR', x, y, .16, .03, 'f1e7cb', 'sans')
            elif k == 3: c.poly([(x - .1, y + .04), (x - .05, y - .04), (x + .05, y - .04), (x + .1, y + .04)], 'd8a838'); c.ell(x, y + .045, .012, '8a5a18')
            elif k == 4: c.ell(x, y, .035, '5a2458')
            else: c.ell(x, y, .04, 'd06a20')
    [c.rect(x - .006, 0, x + .006, 1, '15110f') for x in (1 / 3, 2 / 3)]
@pr('quilt', 900, 900, age=.35)
def _(c):
    r = np.random.default_rng(21); P = ['a84a3c', '5f7a94', 'd8b878', '7c8f64', 'c98a7a', '3f4f6a', 'e2d6b8', '8a5a6a', 'b9854a', '6a8a86']; n = 6; c.rect(0, 0, 1, 1, 'e6dabc')
    for i in range(n):
        for j in range(n):
            x, y, s = (i + .06) / n, (j + .06) / n, .88 / n; a, b = P[r.integers(10)], P[r.integers(10)]; c.rect(x, y, x + s, y + s, 'e9dfc4'); m = (x + s / 2, y + s / 2)
            for k in range(8): t0, t1 = k * math.pi / 4, (k + 1) * math.pi / 4; tm = (t0 + t1) / 2; q = s * .5; c.poly([m, (m[0] + q * .45 * math.cos(t0), m[1] + q * .45 * math.sin(t0)), (m[0] + q * math.cos(tm), m[1] + q * math.sin(tm))], a); c.poly([m, (m[0] + q * .45 * math.cos(t1), m[1] + q * .45 * math.sin(t1)), (m[0] + q * math.cos(tm), m[1] + q * math.sin(tm))], b)
    f = nz(c.h, c.w, 5, 3); y, x = np.mgrid[0:c.h, 0:c.w] / c.h; st = np.minimum(np.abs((x * 24 + y * 24) % 1 - .5), np.abs((x * 24 - y * 24) % 1 - .5)); c.shade((.72 + .28 * ss(0, .16, st) + .03 * f).astype(np.float32))
@pr('rug', 1000, 680, age=.5)
def _(c):
    y, x = np.mgrid[0:c.h, 0:c.w].astype(np.float32); u, v = x / c.w * 1.47, y / c.h; e = np.minimum(np.minimum(u, 1.47 - u), np.minimum(v, 1 - v)); red, blue, cream, gold = [np.array(rgb(h)[:3]) / 255 for h in ('7a2420', '232f4a', 'dcc898', 'b08038')]; K = np.ones((c.h, c.w, 3)) * red
    def put(m, col): K[m] = col
    a = (u * 14) % 1 - .5; b = (v * 14) % 1 - .5; put((np.abs(a) + np.abs(b) < .2), gold); put((np.abs(a) + np.abs(b) < .09), blue); du, dv = np.abs(u - .735), np.abs(v - .5); d = du * .8 + dv * 1.1; w = .02 * np.round(6 * np.sin(np.arctan2(dv, du) * 6)) / 6; put(d + w < .36, blue); put((d + w < .33), cream); put(d + w < .315, red); put((np.abs(np.sin(du * 40) * np.sin(dv * 40)) > .8) & (d + w < .3), gold); put(d + w < .17, blue); put((d + w < .15) & (((u * 30).astype(int) + (v * 30).astype(int)) % 2 == 0), cream); put(d + w < .06, red)
    put(e < .16, blue); q = ((u + v) * 9) % 1; put((e < .14) & (e > .04) & (np.abs(((u * 9) % 1) - .5) + np.abs(((v * 9) % 1) - .5) < .33), red); put((e < .14) & (e > .04) & (np.abs(((u * 9) % 1) - .5) + np.abs(((v * 9) % 1) - .5) < .14), cream); put((np.abs(e - .155) < .006) | (np.abs(e - .035) < .006), cream); put(e < .02, red); w_ = nz(c.h, c.w, 300, 5); K *= (.88 + .06 * w_ + .05 * nz(c.h, c.w, 3, 8) + .05 * (y % 6 < 3))[..., None]; wear = ss(.8, 2, w_)[..., None] * .4; K = K * (1 - wear) + .55 * np.array([.85, .75, .6]) * wear; c.im = Image.fromarray((np.clip(K, 0, 1) * 255).astype(np.uint8)).convert('RGBA')
@pr('menu', 300, 420, age=.3)
def _(c):
    c.rect(0, 0, 1, 1, '1c1a18'); c.text("TODAY", .5, .07, .4, .06, 'f0e8d4', 'slab')
    for i, (a, b) in enumerate((('Ham & Eggs', '25c'), ('Chili, Crackers', '10c'), ('Roast Beef Plate', '30c'), ('Catfish Dinner', '35c'), ('Hamburger', '5c'), ('Pie, all kinds', '10c'), ('Coffee', '5c'), ('Buttermilk', '5c'))): c.text(a, .08, .18 + i * .1, 0, .045, 'e8e0cc', 'ital', anchor='l'); c.text(b, .92, .18 + i * .1, 0, .045, 'e8c46a', 'ital', anchor='r')
@pr('hymns', 180, 260, age=.3)
def _(c): c.rect(0, 0, 1, 1, '3a2413'); c.text('HYMNS', .5, .1, .6, .09, 'd9b45f', 'serif'); [(c.rect(.12, .2 + i * .19, .88, .36 + i * .19, 'efe5c8'), c.text(t, .5, .28 + i * .19, .5, .11, '15110f', 'slab')) for i, t in enumerate(('214', '88', '307', '156'))]
@pr('patent', 420, 300, age=.6)
def _(c): c.rect(0, 0, 1, 1, 'd9c48a'); c.text('KEEP OUT OF', .5, .2, .6, .12, '8c1d16', 'slab'); c.text('MACHINERY', .5, .42, .8, .2, '8c1d16', 'slab'); c.text('WHILE IN MOTION', .5, .65, .7, .1, '15110f', 'sans')
@pr('tirechart', 300, 420, age=.6)
def _(c): c.rect(0, 0, 1, 1, 'e9dcb0'); c.text('RED DERRICK', .5, .08, .8, .07, 'a8261c', 'slab'); c.text('LUBRICATION CHART', .5, .16, .7, .035, '1d1510', 'sans'); c.rect(.3, .25, .7, .85, None, '1d1510', .004); [c.rect(x - .05, y - .06, x + .05, y + .06, '1d1510', r=.02) for x in (.24, .76) for y in (.34, .76)]; c.rect(.42, .3, .58, .45, '8a8070', '1d1510', .004); c.line([(.5, .45), (.5, .76)], '1d1510', .01); c.line([(.24, .76), (.76, .76)], '1d1510', .008); [c.ell(x, y, .012, 'a8261c') for x, y in ((.3, .34), (.7, .34), (.5, .5), (.5, .76), (.3, .76), (.7, .76), (.5, .3))]
@pr('typed', 230, 310, age=.4)
def _(c): c.rect(0, 0, 1, 1, 'f2ead2'); [c.text(t, .1, .1 + i * .045, 0, .026, '2b2622', 'monor', anchor='l') for i, t in enumerate(('Dear Sir:', '', ' With regard to your letter', 'of the 14th instant, the note', 'on the north quarter section', 'is now ninety days past due.', '', ' Unless payment is received', 'the bank will be obliged to', 'take possession of the land.', '', '          Yours truly,'))]
# ------------------------------------------------------------------ decals (alpha)
def decal(name, w, h, fade=.5):
    def d(f): PR['d_' + name] = (f, w, h, 'decal', fade, {}); return f
    return d
def scroll(c, x, y, r, f, col, lw):
    p = [(x + f * r * (1 - t / 40) * math.cos(t * .4) * c.h / c.w, y + r * (1 - t / 40) * math.sin(t * .4)) for t in range(39)]; c.line(p, col, lw)
    for t in range(2, 22, 4): a = t * .4; q = r * (1 - t / 40) + r * .2; c.ell(x + f * q * math.cos(a) * c.h / c.w, y + q * math.sin(a), r * .1, col)
def _safe(n, t, s):
    @decal('safe_' + n, 400, 520, .8)
    def f(c):
        g, r = 'd4a951', 'a8351f'; c.frame(.05, g, .008, .03); c.frame(.068, r, .003, .025)
        for x, y, a, b in ((.17, .115, 1, 1), (.83, .115, -1, 1), (.17, .885, 1, -1), (.83, .885, -1, -1)): scroll(c, x, y, .035, a, g, .005); scroll(c, x + a * .09, y, .02, a, g, .004)
        c.text(t, .5, .2, .66, .085, g, 'slab', shadow=r, arch=.03); c.text(s, .5, .3, .5, .035, g, 'serifi'); c.text('FIRE & BURGLAR PROOF', .5, .84, .5, .025, g, 'sans')
_safe('a', 'HOLLOWAY', 'Safe & Lock Co., Tulsa'); _safe('b', 'STERLING', 'Saint Louis, Mo.')
@decal('vault', 700, 700, .4)
def _(c):
    g = 'dcb258'; [c.ell(.5, .5, r, None, line=g, lw=w) for r, w in ((.49, .006), (.475, .002), (.30, .004))]; c.text('HOLLOWAY & SONS', .5, .15, .5, .06, g, 'slab', shadow='5a1a10', arch=.05); c.text('VAULT WORKS  TULSA', .5, .85, .36, .03, g, 'sans', arch=-.02)
    for i in range(24): a = i * math.pi / 12; c.line([(.5 + .44 * math.cos(a), .5 + .44 * math.sin(a)), (.5 + .47 * math.cos(a), .5 + .47 * math.sin(a))], g, .004)
def _plate(n, t, col='2a190c', f='slab', w=420, h=70, fade=.15):
    @decal(n, w, h, fade)
    def g(c): c.frame(.1, col, .025); c.text(t, .5, .5, .84, .5, col, f)
for _n, _t in (('pl_vault', 'HOLLOWAY & SONS  No. 1147'), ('pl_dominion', 'DOMINION'), ('pl_sheriff', 'SHERIFF'), ('pl_manager', 'MANAGER'), ('pl_cashier', 'CASHIER')): _plate(_n, _t)
for _n, _t in (('teller', 'TELLER'), ('loans', 'LOANS'), ('gold1', 'No. 1'), ('gold2', 'No. 2'), ('exit', 'EXIT'), ('bar', 'CROWN SALOON'), ('barber', 'BARBER'), ('drugs', 'PRESCRIPTIONS'), ('piano', 'HARTWELL & CO.'), ('phono', 'Melodia'), ('stove', 'PRAIRIE QUEEN'), ('fridge', 'Polar'), ('jail', 'JAIL')): _plate(_n, _t, 'e2b95c', w=360, h=80, fade=.5)
@decal('scroll', 520, 240, 0)
def _(c):
    k = '1c0f06'
    for i in range(3):
        for s in (-1, 1): scroll(c, .17 + i * .33 + s * .06, .38, .17, s, k, .02); scroll(c, .17 + i * .33 + s * .09, .74, .11, s, k, .016)
        c.poly([(.17 + i * .33, .12), (.19 + i * .33, .5), (.17 + i * .33, .9), (.15 + i * .33, .5)], k)
    c.frame(.02, k, .02)
@decal('flour', 360, 460, .6)
def _(c): b = '26467c'; c.ell(.5, .45, .3, None, line='a83226', lw=.012); c.text('BLUEBONNET', .5, .16, .84, .1, b, 'slab', arch=.05); fruit(c, 'wheat', .5, .47, .18); c.text('BLEACHED FLOUR', .5, .8, .74, .055, 'a83226', 'sans'); c.text('48 LBS.', .5, .9, .4, .06, b, 'slab')
@decal('feed', 360, 460, .7)
def _(c): b = '3a2a1c'; c.text('RED BUFFALO', .5, .18, .86, .12, '9a2a1c', 'slab'); c.ell(.5, .5, .17, None, line=b, lw=.012, ry=.17); c.text('100', .5, .47, .3, .12, b, 'slab'); c.text('LBS NET', .5, .57, .22, .035, b, 'sans'); c.text('CORN MEAL', .5, .8, .7, .08, b, 'sans')
@decal('crate', 360, 180, .7)
def _(c): b = '2a1c12'; c.text('THIS SIDE UP', .5, .25, .7, .17, b, 'sans'); c.text('VALLEY FRUIT', .5, .62, .86, .28, b, 'slab')
@decal('money', 200, 200, .6)
def _(c): c.text('$', .5, .42, .4, .55, '2a1c12', 'slab'); c.text('FIRST STATE BANK', .5, .82, .9, .1, '2a1c12', 'sans')
@decal('scorch', 200, 200, 0)
def _(c): a = np.zeros((c.h, c.w, 4), np.uint8); y, x = np.mgrid[-1:1:c.h * 1j, -1:1:c.w * 1j]; n = nz(c.h, c.w, 60, 4); a[..., :3] = (24, 18, 14); a[..., 3] = (235 * ss(1, .2, np.hypot(x, y) + .12 * n)).astype(np.uint8); c.im = Image.fromarray(a)
@decal('ring', 128, 128, .3)
def _(c): c.ell(.5, .5, .44, None, line='1a0f0890', lw=.035); c.ell(.47, .53, .43, None, line='1a0f0850', lw=.02)
@decal('stain', 256, 256, 0)
def _(c): y, x = np.mgrid[-1:1:c.h * 1j, -1:1:c.w * 1j]; d = np.hypot(x, y) + .16 * nz(c.h, c.w, 120, 14); a = np.zeros((c.h, c.w, 4), np.uint8); a[..., :3] = (70, 46, 22); a[..., 3] = (60 * ss(.8, .7, d) + 70 * ss(.09, 0, np.abs(d - .74))).astype(np.uint8); c.im = Image.fromarray(a)

def build():
    os.makedirs(OUT, exist_ok=True); J = {}
    for kind, size in (('print', 4096), ('decal', 2048)):
        L = []
        for i, (n, (f, w, h, k, age, o)) in enumerate(PR.items()):
            if k != kind: continue
            c = C(w, h); f(c); im = c.im.resize((w, h), Image.LANCZOS) if c.im.size != (w, h) else c.im; im = aged(im, age, i) if kind == 'print' else ink_fade(im, age, i); L.append((n, im))
        L.sort(key=lambda t: -t[1].height); A = Image.new('RGBA', (size, size), (128, 110, 80, 255) if kind == 'print' else (0, 0, 0, 0)); x = y = 4; row = 0; sky = np.zeros(size, int); P = 4
        for n, im in L:
            w, h = im.width + 2 * P, im.height + 2 * P; b = None  # skyline
            for X in range(0, size - w, 8):
                Y = sky[X:X + w].max()
                if Y + h <= size and (b is None or Y < b[1]): b = (X, Y)
            if b is None: raise SystemExit(f'atlas {kind} full at {n}')
            X, Y = b; sky[X:X + w] = Y + h; a = np.asarray(im); a = np.pad(a, ((P, P), (P, P), (0, 0)), 'edge')
            if kind == 'decal': a = a.copy(); a[:P, :, 3] = a[-P:, :, 3] = 0; a[:, :P, 3] = a[:, -P:, 3] = 0
            A.paste(Image.fromarray(a), (X, Y)); J[n] = dict(atlas=kind, rect=[(X + P) / size, 1 - (Y + P + im.height) / size, (X + P + im.width) / size, 1 - (Y + P) / size], aspect=im.width / im.height)
        used = sky.max(); print(kind, 'used', used, 'of', size)
        if kind == 'print': A.convert('RGB').save(f'{OUT}/print_bc.jpg', quality=90, subsampling=0)
        else:  # colour bleed under transparent texels
            a = np.asarray(A).astype(np.float32); bl = np.asarray(A.convert('RGBa').filter(ImageFilter.GaussianBlur(6))).astype(np.float32); m = bl[..., 3:] / 255; col = np.where(m > .004, bl[..., :3] / np.maximum(m, .004), 60); a[..., :3] = np.where(a[..., 3:] > 8, a[..., :3], col); Image.fromarray(np.clip(a, 0, 255).astype(np.uint8), 'RGBA').save(f'{OUT}/decal_bc.png', optimize=True)
    json.dump(J, open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'prints.json'), 'w'))
    p = os.path.join(OUT, '..', 'materials.json'); d = json.load(open(p)) if os.path.exists(p) else {}; d['print'] = dict(base_color='textures/print_bc.jpg', roughness=.62, metallic=0, kind='print'); d['decal'] = dict(base_color='textures/decal_bc.png', roughness=.5, metallic=0, kind='decal', alpha='MASK 0.35'); json.dump(dict(sorted(d.items())), open(p, 'w'), indent=1)
if __name__ == '__main__': build()
