"""Shared joinery, hardware and printed matter for the furniture sets."""
from fk import *; from fmat import *
import random
V1 = ((-.7, -1.6, .55),)
def knob(m, r, pos, segs=7): lathe(m, [(r * .45, 0), (r * .4, r * .6), (r, r * 1.1), (r * .75, r * 1.7), (0, r * 1.85)], pos, segs, rot=(90, 0, 0), crease=70)
def dome(m, r, h, pos, segs=8, rot=(90, 0, 0)): lathe(m, [(r, 0), (r * .75, h * .7), (0, h)], pos, segs, rot=rot, crease=80)
def bail(m, w, pos, r=.0035, drop=.03):
    """Swinging drawer pull with two rosettes."""
    x, y, z = pos
    for s in (-1, 1):
        with share('rosette%.3f' % w): dome(m, .011, .008, (x + s * w / 2, y, z), 6)
    tube(m, [(x - w / 2, y - .008, z), (x - w * .46, y - .014, z - drop * .8), (x, y - .016, z - drop), (x + w * .46, y - .014, z - drop * .8), (x + w / 2, y - .008, z)], r, 5)
def cup(m, w, pos):
    """Cast bin pull."""
    x, y, z = pos; surf(m, lambda u, v: (x + (u - .5) * w * (1 - .15 * v), y - .022 * math.sin(math.pi * u) ** .5 * math.sin(v * math.pi / 2), z + .032 * math.cos(v * math.pi / 2)), 6, 2, w, .04, flip=True)
def turned(m, h, r, pos, segs=10, sq=0, style=0):
    """Turned leg from the floor up, with an optional square block on top of height sq."""
    t = h - sq; P = [[(.5, 0), (.62, .03), (.45, .09), (.62, .30), (.9, .62), (1, .78), (.6, .84), (1, .88), (.6, .92), (.95, 1)], [(.55, 0), (.9, .04), (.9, .09), (.5, .12), (.75, .5), (.5, .86), (1, .91), (1, .96), (.7, 1)], [(.7, 0), (.8, .05), (.6, .08), (.8, .12), (1, .35), (1.1, .55), (.7, .75), (1.05, .8), (.8, .85), (1, 1)]][style]
    lathe(m, [(a * r, b * t) for a, b in P], pos, segs, crease=42)
    if sq: box(m, (r * 2.1, r * 2.1, sq), (pos[0], pos[1], pos[2] + t), b=.003, skip='t', uniq=False)
def legs4(f, dx, dy, key='leg', cx=0, cy=0):
    for sx in (-1, 1):
        for sy in (-1, 1):
            with share(key), at(cx + sx * dx, cy + sy * dy, 0, s=(sx, sy, 1)): f()
def frame(m, w, h, t, d, pos=(0, 0, 0), rot=None, extra=()):
    """Moulded frame seen from the front (picture, mirror, screen); t = face width, d = how far it stands proud."""
    panel(m, w, h, [(0, 0), (.0, -d), (t * .3, -d), (t * .55, -d * .55), (t, -d * .3), (t, -d * .1), *extra], pos, rot, fill=False, frame=t)
def wheel(m, r, pos, tr=.012, spokes=4, rot=(90, 0, 0), hub=.03, seg=18):
    with at(*pos, *rot):
        tube(m, [(r * math.cos(a * 2 * math.pi / seg), r * math.sin(a * 2 * math.pi / seg), 0) for a in range(seg)], tr, 6, closed=True)
        cyl(m, hub, hub * 1.4, (0, 0, -hub * .4), 10, b=.004)
        for i in range(spokes):
            a = i * 2 * math.pi / spokes
            with share('spk'), at(rz=math.degrees(a)): tube(m, [(hub * .8, 0, 0), (r, 0, 0)], [tr * .9, tr * .65], 5, caps=False)
def dial(m, face, r, pos, d=.02):
    cyl(m, r, d, pos, 14, rot=(90, 0, 0), b=.004, top=False); x, y, z = pos
    def dr(g, w, h):
        g.ellipse((2, 2, w - 2, h - 2), fill=face); c = w / 2
        for i in range(50): a = i * math.pi / 25; q = .84 if i % 5 else .72; g.line((c + c * q * math.cos(a), c + c * q * math.sin(a), c + c * .94 * math.cos(a), c + c * .94 * math.sin(a)), fill='#e8e0cc', width=3)
    disc(m, r - .003, (x, y - d, z), 14, rot=(90, 0, 0), paint=[lambda: art(dr, 256, 256, rough=.4, age=.2)]); cyl(NICKEL, r * .42, .016, (x, y - d, z), 9, rot=(90, 0, 0), b=.003)
def caster(m, r=.022):
    cyl(m, r, .02, (0, .01, r), 8, rot=(90, 0, 0), top=True, bottom=True); box(m, (.012, .03, r * 1.4), (0, 0, r), b=0)
# ---- printed matter
def scroll(col='#3a240c', n=3):
    """Cast floral scrollwork for register cabinets, stoves and hardware (used mostly as relief)."""
    def dr(d, w, h):
        lw = max(2, int(h * .025)); d.rounded_rectangle((h * .04, h * .04, w - h * .04, h - h * .04), h * .08, outline=col, width=lw)
        for i in range(n):
            for f in (-1, 1):
                cx = w * (i + .5) / n + f * w / n * .23; R = min(h * .32, w / n * .22)
                p = [(cx + f * R * (1 - t / 34) * math.cos(t * .42), h / 2 + R * (1 - t / 34) * math.sin(t * .42)) for t in range(33)]; d.line(p, fill=col, width=lw * 2, joint='curve')
                for t in range(2, 24, 5): x, y = p[t]; a = t * .42; e = R * .22; d.ellipse((x + f * math.cos(a) * e - e * .7, y + math.sin(a) * e - e * .7, x + f * math.cos(a) * e + e * .7, y + math.sin(a) * e + e * .7), fill=col)
            c = w * (i + .5) / n; r = h * .07; d.polygon([(c, h * .16), (c + r, h * .5), (c, h * .84), (c - r, h * .5)], fill=col)
    return dr
def label(brand, sub, bg, fg, w=360, h=240, kind='can', art2=None):
    def dr(d, W, H):
        d.rectangle((0, 0, W, H), fill=bg); d.rectangle((0, H * .05, W, H * .09), fill=fg); d.rectangle((0, H * .91, W, H * .95), fill=fg)
        k = 2 if kind == 'can' else 1
        for i in range(k):
            c = W * (i + .5) / k; q = W / k
            if art2: d.ellipse((c - q * .22, H * .36, c + q * .22, H * .36 + q * .44), fill=art2, outline=fg, width=3)
            text(d, (c, H * .25), brand, H * .2, fg, 'serif', q * .9); text(d, (c, H * .78), sub, H * .14, fg, 'sans', q * .85)
    return lambda: art(dr, w, h, age=.5, rough=.7)
LAB = {k: v for k, v in dict(
    beans=('OLD MESA', 'PORK & BEANS', '#8e1f16', '#f0dfae', '#b9772c'), tom=('SUNDOWN', 'TOMATOES', '#e3d3a4', '#7c1a12', '#b5251a'), peach=('ORCHARD GIRL', 'PEACHES', '#1f4a63', '#f2e3b8', '#df9a3f'), coffee=('PRAIRIE BELLE', 'COFFEE', '#b06a1c', '#2a130a', '#e9d39b'),
    lard=('SNOWCAP', 'PURE LARD', '#dfd8c0', '#1e3b6a', None), corn=('RED ROOSTER', 'SWEET CORN', '#2f5a34', '#f3e2a6', '#dcae36'), flour=('BLUEBONNET', 'FLOUR 24 LBS', '#e5ddc6', '#23457a', '#8fa9cf'), soap=('MAYBLOOM', 'LAUNDRY SOAP', '#d7a92f', '#7a1713', None),
    oats=('PLAINSMAN', 'ROLLED OATS', '#a7321d', '#f1e4bf', '#e0c27a'), soda=('WHITE DOVE', 'BAKING SODA', '#cf7a26', '#fbf0d2', '#fbf0d2'), crack=('LONGHORN', 'CRACKERS', '#efe3bf', '#8d2417', '#c9963f'), tob=('BLACK MULE', 'PLUG TOBACCO', '#2b1c12', '#d9b35a', '#7c2015')).items()}
def canned(k, r=.037, h=.11, segs=8):
    a = LAB[k]; f = h / (h + r); lathe(TIN, [(r, 0), (r, h), (0, h)], (0, 0, 0), segs, paint=[(lambda: _rect(label(a[0], a[1], a[2], a[3], 400, 190, art2=a[4])(), (0, f * .05, 1, f * .95)))])
def _rect(A, r): A.rect = r; return A
def packet(k, w, h, d):
    a = LAB[k]; box(plain('c9b58a', .85), (w, d, h), b=0, skip='kb', paint={'f': [label(a[0], a[1], a[2], a[3], int(300 * w / h) + 40, 300, 'box', a[4])]})
def bottle_(hx, lab=None, h=.3, r=.038, segs=7):
    P = [(r, 0), (r, h * .58), (r * .36, h * .74), (r * .36, h), (0, h)]; L = h * .58 / (h * .58 + h * .2 + h * .26 + .02)
    lathe(bottle(hx), P, (0, 0, 0), segs, crease=60, paint=[(lambda: _rect(label(*lab, 300, 130)(), (0, L * .2, 1, L * .85)))] if lab else None)
BOTS = [('5c2c0c', ('OLD PALADIN', 'STRAIGHT RYE', '#e8dcb8', '#5c1710')), ('1d3a1e', ('CASTELLO', 'DRY GIN', '#dfe0cc', '#1d3b2a')), ('7a4310', ('KENTUCKY MARE', 'BOURBON', '#1c1410', '#dcb452')), ('9fae9c', ('SAN LAZARO', 'WHITE RUM', '#a9281a', '#f3e6c0')), ('3b1208', ('VIEJO', 'BRANDY', '#c79a3c', '#2a0f08'))]
def shot(m=None): lathe(bottle('8d9a92'), [(.018, 0), (.024, .06), (.02, .06), (.016, .012), (0, .012)], (0, 0, 0), 7)
def sign_art(lines, bg='#1c120a', fg='#d9b45f', border=True, w=1024, h=160, k='serif', **kw):
    def dr(d, W, H):
        if bg: d.rectangle((0, 0, W, H), fill=bg)
        if border: d.rectangle((H * .07, H * .07, W - H * .07, H - H * .07), outline=fg, width=max(2, H // 40))
        n = len(lines); s = [.62 / n if len(l) < 3 else l[2] for l in lines] if isinstance(lines[0], tuple) and False else None
        for i, l in enumerate(lines): text(d, (W / 2, H * (i + .5 + (.05 if n > 1 else 0) * (1 - 2 * i / max(1, n - 1))) / n), l, H * .66 / n, fg, k, W * .9)
    return lambda: art(dr, w, h, **{**dict(rough=.5, age=.35), **kw})
def landscape(kind, w=512, h=360, seed=3):
    """Painted scene: 'plains', 'river' or 'cabin'."""
    r = np.random.default_rng(seed); y, x = np.mgrid[0:h, 0:w].astype(np.float32); u, v = x / w, y / h; sky = cmix((.86, .74, .52), (.42, .55, .66), ss(.5, 0, v)); cl = ss(.5, .75, fb(u * .6, v * 1.6)) * ss(.55, .15, v); C = cmix(sky, (.95, .88, .74), cl)
    for i, (hz, amp, c) in enumerate([(.46, .10, (.42, .47, .50)), (.53, .07, (.36, .42, .33)), (.62, .05, (.45, .42, .22))]): hl = hz + amp * (sm(u * .5 + i * .3, u * 0 + i * .37, i % 2) - .5) * 2; k = ss(-.004, .004, v - hl); C = cmix(C, _c(c) * (.75 + .5 * fb(u * 2, v * 5, i))[..., None], k)
    if kind == 'river': k = ss(.05 + .22 * (v - .6), .04 + .2 * (v - .6), np.abs(u - .5 - .16 * np.sin((v - .6) * 9))) * ss(.62, .66, v); C = cmix(C, cmix((.7, .7, .62), (.36, .46, .5), fb(u, v * 6)), k)
    im = Image.fromarray((np.clip(C, 0, 1) * 255).astype(np.uint8)); d = ImageDraw.Draw(im)
    for _ in range(9):
        cx = r.uniform(.03, .97) * w; b = h * r.uniform(.64, .9); s = h * (b / h - .45) * .8; d.line((cx, b, cx, b - s * .6), fill=(58, 40, 26), width=max(2, int(s * .06)))
        for _ in range(26): a, q = r.normal(0, s * .17, 2); e = s * .1; g = int(r.integers(40, 95)); d.ellipse((cx + a - e, b - s * .75 + q - e, cx + a + e, b - s * .75 + q + e), fill=(g, g + 14, 34))
    if kind == 'cabin': X, Y = w * .56, h * .72; d.polygon([(X, Y), (X + 90, Y), (X + 90, Y - 42), (X, Y - 42)], fill=(92, 66, 44)); d.polygon([(X - 10, Y - 40), (X + 45, Y - 80), (X + 100, Y - 40)], fill=(70, 48, 38)); d.rectangle((X + 36, Y - 30, X + 54, Y), fill=(36, 24, 18)); d.rectangle((X + 74, Y - 88, X + 84, Y - 50), fill=(100, 70, 58))
    im = im.filter(ImageFilter.MedianFilter(5)); return Art(im.convert('RGBA'), rough=.45, age=.3)
def portrait(woman=False, oval=True, w=360, h=460):
    im = Image.new('RGB', (w, h), (150, 128, 98)); d = ImageDraw.Draw(im); c = w / 2; sk = (206, 178, 142); dk = (52, 40, 30)
    d.ellipse((c - 150, 250, c + 150, 620), fill=dk if not woman else (120, 98, 74)); d.polygon([(c - 34, 262), (c + 34, 262), (c, 380)], fill=(222, 206, 176)); d.rectangle((c - 26, 225, c + 26, 285), fill=(186, 156, 120))
    if not woman: d.polygon([(c - 9, 285), (c + 9, 285), (c + 13, 375), (c, 392), (c - 13, 375)], fill=(34, 26, 20))
    d.ellipse((c - 78, 92, c + 78, 268), fill=dk) if woman else d.ellipse((c - 66, 96, c + 66, 220), fill=dk); d.ellipse((c - 56, 118, c + 56, 262), fill=sk); d.pieslice((c - 60, 100, c + 60, 190), 180, 360, fill=dk)
    im = im.filter(ImageFilter.GaussianBlur(5)); d = ImageDraw.Draw(im)
    for s in (-1, 1): d.ellipse((c + s * 24 - 9, 184, c + s * 24 + 9, 193), fill=(60, 44, 32)); d.line((c + s * 11, 172, c + s * 38, 170), fill=(74, 54, 38), width=5)
    d.line((c + 2, 192, c + 7, 214, c - 4, 217), fill=(160, 128, 96), width=3); d.line((c - 18, 236, c + 18, 236), fill=(128, 78, 62), width=5); im = im.filter(ImageFilter.GaussianBlur(2.2))
    a = np.asarray(im, np.float32) / 255; y, x = np.mgrid[0:h, 0:w]; e = ((x / w - .5) / .46) ** 2 + ((y / h - .5) / .47) ** 2; a = cmix(a, (.80, .72, .56), ss(.75, 1, e) if oval else 0 * e); a = a * (.93 + .14 * fb(x / w, y / h))[..., None]
    return Art(Image.fromarray((np.clip(a, 0, 1) * 255).astype(np.uint8)).convert('RGBA'), rough=.4, age=.4)
def clockface(roman=True, name='', sec=False, t=(10, 9)):
    def dr(d, w, h):
        c = w / 2; d.ellipse((0, 0, w - 1, h - 1), fill='#e9e0c6'); d.ellipse((c * .07, c * .07, w - c * .07, h - c * .07), outline='#2a2018', width=4)
        for i in range(60): a = i * math.pi / 30; q = .88 if i % 5 else .84; d.line((c + c * q * math.sin(a), c - c * q * math.cos(a), c + c * .92 * math.sin(a), c - c * .92 * math.cos(a)), fill='#1d1510', width=3 if i % 5 else 7)
        for i in range(12):
            a = (i + 1) * math.pi / 6; n = ['I', 'II', 'III', 'IIII', 'V', 'VI', 'VII', 'VIII', 'IX', 'X', 'XI', 'XII'][i] if roman else str(i + 1); text(d, (c + c * .69 * math.sin(a), c - c * .69 * math.cos(a)), n, c * .2, '#1d1510', 'serif')
        if name: text(d, (c, c * .62), name, c * .1, '#1d1510', 'serifi')
    return lambda: art(dr, 384, 384, rough=.35, age=.35)
def clock_hands(pos, r):
    x, y, z = pos
    for a, l, w in ((-55, .5, .05), (54, .78, .035)):
        with at(x, y, z, ry=a): box(BLACK, (r * w * 1.6, .002, r * l), (0, 0, -r * .08), b=0, skip='kb')
