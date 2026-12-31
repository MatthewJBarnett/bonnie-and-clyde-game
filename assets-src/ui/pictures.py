"""Draws the pictures of the interface in code: paper, printer's blocks, map signs, weapons, engraved portraits. python3 assets-src/ui/pictures.py [name ...]
Needs numpy and Pillow. Writes unreal/BonnieClyde/Content/Data/UI/*.png. Signs are white on transparent, so the game can print them in any ink."""
import math, os, sys
import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '../../unreal/BonnieClyde/Content/Data/UI')
rng = np.random.default_rng(1934)
WANT = set(sys.argv[1:])


def save(im, name, colors=0):
    if WANT and name not in WANT: return
    os.makedirs(OUT, exist_ok=True)
    if colors: im = im.quantize(colors, method=Image.Quantize.FASTOCTREE)
    im.save(os.path.join(OUT, name + '.png'), optimize=True)
    print(name, im.size, os.path.getsize(os.path.join(OUT, name + '.png')) // 1024, 'KB')


def noise(n, beta, seed=0):
    """Tileable cloud noise, 0 to 1."""
    r = np.random.default_rng(seed)
    f = np.hypot(np.fft.fftfreq(n)[:, None], np.fft.fftfreq(n)[None]); f[0, 0] = 1
    a = np.fft.ifft2(np.fft.fft2(r.standard_normal((n, n))) / f ** beta).real
    lo, hi = np.percentile(a, [1, 99])
    return np.clip((a - lo) / (hi - lo), 0, 1)


def smooth(a, lo, hi):
    t = np.clip((a - lo) / (hi - lo), 0, 1); return t * t * (3 - 2 * t)


def fibres(n, count, seed, length=26):
    im = Image.new('L', (n * 3, n * 3), 0); d = ImageDraw.Draw(im); r = np.random.default_rng(seed)
    for _ in range(count):
        x, y, a = r.uniform(0, n), r.uniform(0, n), r.uniform(0, 6.28); c = r.uniform(-.12, .12); pts = []
        for i in range(int(r.uniform(.3, 1) * length)):
            pts.append((x, y)); x += math.cos(a) * 1.6; y += math.sin(a) * 1.6; a += c
        for ox in (0, n, 2 * n):
            for oy in (0, n, 2 * n): d.line([(p + ox, q + oy) for p, q in pts], fill=int(r.uniform(60, 255)))
    return np.asarray(im.crop((n, n, 2 * n, 2 * n)), float) / 255


def paper(n, base, dark, seed, stain=.5, grain=.5):
    b, k = np.array(base, float), np.array(dark, float)
    c, m, g = noise(n, 1.9, seed), noise(n, 1.1, seed + 1), noise(n, .25, seed + 2)
    t = .38 * stain * smooth(c, .45, 1) + .16 * m + .12 * grain * g + .22 * grain * fibres(n, n, seed + 3)
    spots = smooth(noise(n, .7, seed + 4), .985, 1.0) * .45
    return b + (k - b) * np.clip(t + spots, 0, 1)[..., None]


def rgb(a, alpha=None):
    a = np.clip(a, 0, 255)
    if alpha is not None: a = np.dstack([a, np.clip(alpha, 0, 1) * 255])
    return Image.fromarray(a.astype(np.uint8), 'RGB' if alpha is None else 'RGBA')


def white(alpha):
    """A white picture with this alpha (0 to 1 array, or L image)."""
    a = np.asarray(alpha, float); a = a / 255 if a.max() > 1.01 else a
    return rgb(np.full(a.shape + (3,), 255.), a)


def sheets():
    save(rgb(paper(1024, (226, 210, 176), (150, 118, 72), 3, .3)), 'paper', 128)
    save(rgb(paper(1024, (208, 201, 184), (138, 128, 108), 9, .4, .9)), 'newsprint', 96)
    ink = paper(512, (24, 21, 18), (58, 48, 38), 17, .7, .5); save(rgb(ink), 'ink', 64)
    # a loose sheet with worn edges and its shadow; the middle is stretched, the border (64 of 512) is not
    n = 512; y, x = np.mgrid[0:n, 0:n].astype(float); e = noise(n, 1.0, 31) * 7 + noise(n, .5, 32) * 3
    edge = np.minimum.reduce([x, y, n - 1 - x, n - 1 - y]) - 22 - e
    a = smooth(edge, 0, 1.6); sh = np.asarray(Image.fromarray((smooth(edge + 5, 0, 1) * 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(9)), float) / 255
    p = np.array([226., 211, 178]) - (1 - smooth(edge, 0, 26))[..., None] * np.array([40, 48, 58]) * (.55 + .6 * noise(n, 1.2, 33))[..., None]
    col = p * a[..., None] + np.array([8, 6, 4]) * (1 - a[..., None])
    save(rgb(col, np.maximum(a, sh * .62)), 'sheet')
    # printer's block: solid ink with worn corners. White, so any ink can be laid on it
    w, h = 256, 128; y, x = np.mgrid[0:h, 0:w].astype(float); nn = noise(256, .8, 41)[:h]; big = noise(256, 1.6, 42)[:h]
    edge = np.minimum.reduce([x, y, w - 1 - x, h - 1 - y]) - 3 - nn * 4
    a = smooth(edge, 0, 1.4) * (1 - .55 * smooth(nn, .9, 1) * smooth(big, .4, .9))
    save(white(a), 'block')
    # a frame of two rules
    a = np.zeros((h, w)); d = np.minimum.reduce([x, y, w - 1 - x, h - 1 - y])
    a[(d >= 6) & (d < 11)] = 1; a[(d >= 15) & (d < 17)] = 1; save(white(a * (1 - .5 * smooth(nn, .85, 1))), 'frame')
    # rubber stamp: rough ring of a box
    a = (smooth(d, 5, 7) - smooth(d, 14, 16)) * (.55 + .45 * smooth(nn, .15, .5)); save(white(a), 'stamp')
    y, x = np.mgrid[0:256, 0:256] / 127.5 - 1; r = np.hypot(x, y)
    save(white(smooth(r, .55, 1.32)), 'vignette')
    ang = np.arctan2(x, -y); save(white(smooth(r, .7, .82) * (1 - smooth(r, .88, 1)) * smooth(np.cos(ang), .72, .98)), 'hurt')
    save(white(np.clip((1 - r) * 2.2, 0, 1) ** 1.5), 'glow')
    g = np.linspace(0, 1, 256); save(white(np.repeat((smooth(1 - g, 0, 1))[None], 4, 0)), 'fade')


S = 4                                                   # drawn four times larger, then reduced


class Pen:
    def __init__(s, w, h, bg=0): s.w, s.h = w, h; s.im = Image.new('L', (w * S, h * S), bg); s.d = ImageDraw.Draw(s.im)
    def _p(s, pts): return [(x * S, y * S) for x, y in pts]
    def poly(s, pts, f=255): s.d.polygon(s._p(pts), fill=f); return s
    def line(s, pts, w=3, f=255):
        s.d.line(s._p(pts), fill=f, width=int(w * S), joint='curve'); [s.d.ellipse([x * S - w * S / 2, y * S - w * S / 2, x * S + w * S / 2, y * S + w * S / 2], fill=f) for x, y in (pts[0], pts[-1])]; return s
    def ell(s, x0, y0, x1, y1, f=255, w=0): s.d.ellipse([x0 * S, y0 * S, x1 * S, y1 * S], fill=None if w else f, outline=f if w else None, width=int(w * S)); return s
    def box(s, x0, y0, x1, y1, f=255, r=0): s.d.rounded_rectangle([x0 * S, y0 * S, x1 * S, y1 * S], r * S, fill=f); return s
    def arc(s, x0, y0, x1, y1, a, b, w=3, f=255): s.d.arc([x0 * S, y0 * S, x1 * S, y1 * S], a, b, fill=f, width=int(w * S)); return s
    def star(s, cx, cy, R, k=.42, n=5, f=255, rot=-90):
        return s.poly([(cx + (R if i % 2 == 0 else R * k) * math.cos(math.radians(rot + i * 180 / n)), cy + (R if i % 2 == 0 else R * k) * math.sin(math.radians(rot + i * 180 / n))) for i in range(2 * n)], f)
    def done(s): return s.im.resize((s.w, s.h), Image.LANCZOS)


def keys():
    p = Pen(96, 96); p.ell(3, 3, 93, 93).ell(9, 9, 87, 87, 40).ell(13, 13, 83, 83, 235); save(typekey(p.done()), 'key_round')
    p = Pen(144, 96); p.box(3, 3, 141, 93, 255, 44).box(9, 9, 135, 87, 40, 38).box(13, 13, 131, 83, 235, 34); save(typekey(p.done()), 'key_wide')
    p = Pen(128, 128)
    p.star(64, 66, 58, .46); [p.ell(64 + 56 * math.cos(math.radians(-90 + 72 * i)) - 7, 66 + 56 * math.sin(math.radians(-90 + 72 * i)) - 7, 64 + 56 * math.cos(math.radians(-90 + 72 * i)) + 7, 66 + 56 * math.sin(math.radians(-90 + 72 * i)) + 7) for i in range(5)]
    p.ell(46, 48, 82, 84, 0, 3); save(white(p.done()), 'badge')
    # weapon wheel: ring with eight places, and one lit place pointing up
    n = 512; y, x = (np.mgrid[0:n, 0:n] - n / 2 + .5) / (n / 2); r = np.hypot(x, y); a = np.degrees(np.arctan2(x, -y))
    band = smooth(r, .42, .43) * (1 - smooth(r, .975, .99)); gap = np.minimum(np.abs((a + 22.5) % 45), 45 - np.abs((a + 22.5) % 45)) * r
    save(white(band * smooth(gap, .35, .8) * .92), 'wheel'); lit = band * (np.abs(a) < 22.5) * smooth((22.5 - np.abs(a)) * r, .4, .9); save(white(lit), 'wedge')
    # compass rose of the road map
    p = Pen(256, 256)
    for k, R, f in ((8, 78, 150), (4, 118, 255)):
        for i in range(k):
            t = math.radians(i * 360 / k + (45 / 1 if k == 8 else 0)); q = R * .17
            c, s_ = math.cos(t), math.sin(t); tip = (128 + R * c, 128 + R * s_)
            for sg, ff in ((1, f), (-1, f // 3)): p.poly([(128, 128), (128 + q * math.cos(t + sg * .785), 128 + q * math.sin(t + sg * .785)), tip], ff)
    p.ell(66, 66, 190, 190, 200, 2); save(white(p.done()), 'compass')


def typekey(mask):
    """Black glass, cream paper, nickel ring."""
    v = np.asarray(mask, float) / 255; h, w = v.shape; g = np.linspace(1.0, .72, h)[:, None]
    ring = (v > .96)[..., None] * np.array([176, 170, 156]); face = ((v > .5) & (v <= .96))[..., None] * np.array([232, 220, 190]); dark = (v <= .5)[..., None] * np.array([28, 25, 22])
    return rgb((ring + face + dark) * g[..., None], np.minimum(1, v * 9))


def signs():
    """Map signs and small icons, 64 x 64."""
    def out(name, f, n=64): p = Pen(n, n); f(p); save(white(p.done()), 'i_' + name)
    T = ImageFont.truetype(os.path.join(OUT, 'BCHead.ttf'), 46 * S)
    def letter(ch):
        def f(p): p.ell(4, 4, 60, 60); p.d.text((32 * S, 33 * S), ch, 0, font=T, anchor='mm')
        return f
    out('objective', lambda p: p.star(32, 34, 30))
    out('mission_story', letter('B')); out('mission_side', letter('?'))
    out('waypoint', lambda p: p.line([(16, 60), (16, 6)], 5).poly([(18, 6), (58, 16), (18, 32)]))
    out('ping', lambda p: p.ell(6, 6, 58, 58, 255, 5).ell(24, 24, 40, 40))
    out('player', lambda p: p.poly([(32, 3), (55, 58), (32, 45), (9, 58)]))
    out('partner', lambda p: p.ell(10, 10, 54, 54))
    out('down', lambda p: p.box(24, 4, 40, 60).box(4, 24, 60, 40))
    out('shop', lambda p: p.poly([(6, 10), (58, 10), (62, 26), (2, 26)]).box(8, 26, 56, 58).box(30, 36, 48, 58, 0).box(14, 36, 25, 48, 0))
    out('bank', lambda p: p.poly([(32, 4), (61, 22), (3, 22)]).box(4, 50, 60, 58).box(10, 24, 18, 48).box(23, 24, 31, 48).box(35, 24, 43, 48).box(47, 24, 55, 48))
    out('safehouse', lambda p: p.poly([(32, 5), (61, 32), (3, 32)]).box(11, 32, 53, 58).box(27, 40, 39, 58, 0))
    out('garage', lambda p: p.ell(12, 12, 52, 52, 255, 9).star(32, 32, 31, .72, 8).ell(22, 22, 42, 42, 0))
    out('car', lambda p: p.poly([(4, 42), (4, 32), (16, 30), (22, 16), (44, 16), (50, 30), (60, 33), (60, 42)]).ell(9, 34, 25, 50, 0).ell(41, 34, 57, 50, 0).ell(11, 36, 23, 48).ell(43, 36, 55, 48).box(26, 20, 32, 29, 0).box(35, 20, 42, 29, 0))
    out('police', lambda p: p.star(32, 34, 30, .6, 6))
    out('danger', lambda p: p.poly([(32, 4), (62, 58), (2, 58)]).box(28, 22, 36, 42, 0).box(28, 46, 36, 53, 0))
    out('loot', lambda p: p.ell(8, 20, 56, 61).poly([(22, 24), (18, 6), (32, 11), (46, 6), (42, 24)]) and p.d.text((32 * S, 41 * S), '$', 0, font=ImageFont.truetype(os.path.join(OUT, 'BCHead.ttf'), 34 * S), anchor='mm'))
    out('person', lambda p: p.ell(21, 4, 43, 26).box(12, 30, 52, 60, 255, 12))
    out('station', lambda p: p.box(14, 4, 50, 46, 255, 8).box(20, 12, 44, 26, 0).ell(18, 31, 26, 39, 0).ell(38, 31, 46, 39, 0).line([(18, 48), (10, 61)], 5).line([(46, 48), (54, 61)], 5))
    out('church', lambda p: p.box(29, 2, 35, 24).box(23, 7, 41, 12).poly([(32, 18), (54, 38), (10, 38)]).box(14, 38, 50, 60).box(28, 46, 36, 60, 0))
    out('doctor', lambda p: p.ell(3, 3, 61, 61).box(26, 13, 38, 51, 0).box(13, 26, 51, 38, 0))
    out('gun', lambda p: p.poly([(4, 16), (60, 16), (60, 27), (34, 27), (31, 36), (24, 36), (19, 58), (5, 58), (12, 30), (4, 27)]))
    out('food', lambda p: p.box(6, 34, 58, 40).poly([(9, 32), (32, 12), (55, 32)]).box(6, 43, 58, 52, 255, 4))
    out('drink', lambda p: p.box(26, 3, 38, 18).poly([(26, 16), (38, 16), (46, 30), (46, 61), (18, 61), (18, 30)]).box(22, 36, 42, 50, 0))
    out('tool', lambda p: p.line([(12, 54), (40, 24)], 9).ell(32, 4, 60, 32).poly([(46, 18), (62, 2), (64, 20)], 0))
    out('wear', lambda p: p.box(20, 8, 44, 34, 255, 7).ell(2, 26, 62, 44).box(20, 27, 44, 31, 0))
    out('valuable', lambda p: p.poly([(14, 10), (50, 10), (62, 26), (32, 60), (2, 26)]).line([(4, 26), (60, 26)], 2.5, 0).line([(22, 26), (32, 57), (42, 26), (32, 11), (22, 26)], 2, 0))
    out('gift', lambda p: p.box(6, 26, 58, 60).box(28, 26, 36, 60, 0).box(4, 18, 60, 26).ell(12, 4, 32, 20, 255, 5).ell(32, 4, 52, 20, 255, 5))
    out('part', lambda p: p.ell(3, 3, 61, 61).ell(17, 17, 47, 47, 0).ell(24, 24, 40, 40))
    out('bed', lambda p: p.box(3, 12, 9, 56).box(3, 38, 61, 48).box(55, 34, 61, 56).box(12, 28, 28, 37, 255, 3).box(30, 26, 58, 37, 255, 5))
    out('money', lambda p: p.box(3, 14, 61, 50, 255, 3).ell(21, 19, 43, 45, 0).box(8, 19, 13, 24, 0).box(51, 40, 56, 45, 0) and p.d.text((32 * S, 33 * S), '$', 255, font=ImageFont.truetype(os.path.join(OUT, 'BCHead.ttf'), 24 * S), anchor='mm'))
    out('news', lambda p: p.box(6, 6, 58, 58).box(12, 11, 52, 19, 0).box(12, 24, 30, 42, 0).box(34, 24, 52, 27, 0).box(34, 31, 52, 34, 0).box(34, 38, 52, 41, 0).box(12, 47, 52, 50, 0))
    out('poem', lambda p: p.poly([(60, 3), (30, 14), (16, 34), (12, 52), (30, 48), (50, 30)]).line([(6, 61), (40, 22)], 3).line([(20, 45), (44, 19)], 2, 0))
    out('horse', lambda p: p.poly([(20, 60), (24, 36), (12, 40), (5, 32), (22, 12), (28, 3), (32, 11), (50, 22), (58, 60)]).ell(23, 17, 28, 22, 0))
    out('phone', lambda p: p.box(27, 16, 37, 52).box(16, 50, 48, 60, 255, 4).poly([(22, 4), (44, 0), (44, 22), (22, 17)]).line([(14, 18), (14, 38)], 8).line([(16, 22), (28, 22)], 3))
    out('star', lambda p: p.star(32, 34, 31)); out('check', lambda p: p.line([(8, 34), (25, 52), (56, 10)], 10)); out('lock', lambda p: p.arc(18, 4, 46, 40, 180, 360, 7).box(10, 26, 54, 60, 255, 4).ell(27, 36, 37, 46, 0))
    out('medal', lambda p: p.poly([(14, 2), (28, 2), (36, 26), (26, 30)]).poly([(50, 2), (36, 2), (28, 26), (38, 30)]).ell(14, 24, 50, 60).star(32, 43, 12, f=0))
    out('fuel', lambda p: p.box(8, 6, 40, 60, 255, 3).box(13, 12, 35, 26, 0).line([(40, 20), (50, 26), (50, 48), (57, 48), (57, 22), (48, 10)], 4))


def weapons():
    """Side views, muzzle to the right, 256 x 96."""
    def out(n, f): p = Pen(256, 96); f(p); save(white(p.done()), 'w_' + n)
    def stock(p, x, y, l=70, drop=22): p.poly([(x, y - 7), (x, y + 9), (x - l * .35, y + 12), (x - l, y + drop + 13), (x - l - 3, y + drop - 14), (x - l * .4, y - 3)])
    out('fists', lambda p: p.box(88, 20, 168, 76, 255, 20).box(60, 40, 104, 70, 255, 8) and [p.line([(108 + 19 * i, 24), (108 + 19 * i, 46)], 3, 0) for i in range(3)] and p.line([(98, 50), (150, 50)], 3, 0))
    out('knife', lambda p: p.box(24, 40, 96, 57, 255, 6).box(94, 28, 102, 68, 255, 2).poly([(102, 40), (214, 38), (238, 50), (206, 59), (102, 59)]).line([(38, 48), (39, 48)], 5, 0).line([(76, 48), (77, 48)], 5, 0))
    out('bat', lambda p: p.poly([(18, 43), (100, 41), (190, 34), (232, 35), (240, 48), (232, 61), (190, 62), (100, 55), (18, 53)]).ell(10, 39, 24, 57))
    out('revolver', lambda p: p.box(104, 26, 206, 39).box(196, 20, 202, 28).box(74, 24, 132, 56, 255, 6).poly([(78, 40), (100, 52), (84, 92), (52, 90), (64, 58)]).arc(96, 46, 128, 76, 20, 200, 4).line([(110, 54), (106, 66)], 3).poly([(62, 22), (78, 26), (72, 38)]).line([(100, 32), (124, 32)], 2, 0).line([(100, 40), (124, 40)], 2, 0).line([(100, 48), (124, 48)], 2, 0))
    out('colt45', lambda p: p.box(58, 20, 200, 42, 255, 2).box(62, 42, 180, 50).poly([(64, 46), (104, 46), (96, 92), (60, 90)]).arc(98, 42, 130, 72, 0, 180, 4).line([(114, 50), (110, 62)], 3).box(120, 25, 142, 30, 0).line([(70, 24), (70, 40)], 1.6, 0).line([(76, 24), (76, 40)], 1.6, 0).line([(82, 24), (82, 40)], 1.6, 0))
    out('sawed_off', lambda p: (p.box(100, 30, 212, 48).line([(104, 39), (210, 39)], 1.5, 0).box(120, 48, 176, 58, 255, 4).box(72, 28, 104, 56, 255, 4).poly([(76, 38), (92, 54), (60, 86), (40, 76), (54, 48)]).arc(80, 48, 108, 74, 0, 180, 4)))
    out('shotgun', lambda p: (p.box(92, 32, 246, 41).box(104, 43, 220, 50).box(140, 42, 196, 57, 255, 4).box(72, 30, 118, 54, 255, 3), stock(p, 76, 38, 64, 16), p.arc(80, 46, 104, 68, 0, 180, 3.5)))
    out('rifle', lambda p: (p.box(80, 36, 250, 42).poly([(78, 36), (206, 40), (206, 50), (78, 54)]).box(240, 30, 244, 38), stock(p, 82, 42, 70, 15), p.arc(76, 48, 100, 68, 0, 180, 3.5).line([(92, 40), (86, 54)], 4).ell(80, 50, 90, 60)))
    out('lever_rifle', lambda p: (p.box(92, 35, 238, 40).box(108, 42, 222, 46).box(126, 40, 178, 50, 255, 3).box(82, 31, 128, 51, 255, 3).box(226, 29, 230, 36).poly([(78, 24), (84, 22), (92, 34), (84, 36)]), stock(p, 84, 41, 66, 14), p.arc(92, 46, 110, 62, 0, 180, 3).arc(58, 50, 96, 72, 0, 360, 3.5)))
    out('bar', lambda p: (p.box(90, 34, 234, 41).box(76, 28, 132, 54, 255, 2).box(132, 38, 182, 55, 255, 4).poly([(104, 54), (126, 54), (122, 88), (100, 88)]).box(226, 27, 230, 36).line([(210, 41), (196, 82)], 3).line([(214, 41), (226, 82)], 3), stock(p, 78, 38, 66, 18), p.poly([(78, 50), (92, 54), (84, 76), (72, 74)])))
    out('thompson', lambda p: (p.box(80, 30, 158, 50, 255, 2).box(158, 34, 226, 42) and [p.box(162 + 7 * i, 31, 165 + 7 * i, 45) for i in range(7)] and p.ell(104, 44, 150, 90).poly([(80, 48), (96, 50), (88, 76), (72, 72)]).poly([(162, 46), (178, 46), (172, 72), (158, 70)]).box(222, 24, 228, 36), stock(p, 82, 40, 62, 18), p.ell(119, 59, 135, 75, 0, 2)))
    out('dynamite', lambda p: ([p.box(64, 28 + 16 * i, 178, 42 + 16 * i, 255, 3) for i in range(3)], p.box(84, 26, 92, 76, 0).box(150, 26, 158, 76, 0).line([(178, 50), (200, 40), (212, 24), (230, 28)], 3).star(234, 26, 11, .4, 6)))
    out('molotov', lambda p: p.box(92, 20, 108, 44).poly([(92, 40), (108, 40), (122, 52), (122, 92), (78, 92), (78, 52)]).poly([(96, 22), (90, 10), (104, 0), (124, 8), (112, 14), (108, 22)]).box(84, 60, 116, 78, 0))
    out('tear_gas', lambda p: p.box(88, 26, 136, 92, 255, 8).box(100, 12, 124, 28).line([(124, 16), (144, 24), (148, 56)], 4).ell(82, 6, 100, 24, 255, 3).box(88, 46, 136, 52, 0).box(88, 72, 136, 76, 0))


# ---------------------------------------------------------------- portraits
CAST = {
    # hat: fedora cap boater cloche turban none; hair colour 0 dark to 1 light; jaw width; brow weight
    'clyde': dict(hat='fedora', tilt=-5, hair=.18, jaw=.92, ears=1.25, tie=1, lap=.2, brow=1.0, smile=.1, parting=-1),
    'bonnie': dict(hat='beret', tilt=9, hair=.82, jaw=.84, woman=1, bob=1, lap=.5, brow=.55, smile=.5, neck='sweater'),
    'blanche': dict(hat='none', tilt=0, hair=.3, jaw=.86, woman=1, bob=1.25, lap=.75, brow=.6, smile=.25, neck='collar', wave=1),
    'buck': dict(hat='cap', tilt=4, hair=.25, jaw=1.03, ears=1.1, tie=0, lap=.38, brow=1.05, smile=.45),
    'dillinger': dict(hat='boater', tilt=-7, hair=.22, jaw=1.03, tie=1, lap=.8, brow=1.1, smile=.6, moustache=1),
    'floyd': dict(hat='none', tilt=0, hair=.1, jaw=1.1, tie=1, lap=.32, brow=1.25, smile=.05, parting=1, round=1),
    'nelson': dict(hat='fedora', tilt=5, hair=.5, jaw=.9, tie=1, lap=.55, brow=.9, smile=-.15, young=1),
    'kelly': dict(hat='homburg', tilt=0, hair=.15, jaw=1.12, tie=2, lap=.12, brow=1.2, smile=.2, pinstripe=1),
    'ma_barker': dict(hat='cloche', tilt=-3, hair=.62, jaw=1.12, woman=1, bob=.6, lap=.28, brow=.8, smile=-.35, old=1, neck='fur', round=1),
    'st_clair': dict(hat='turban', tilt=4, hair=.05, jaw=.88, woman=1, bob=0, lap=.6, brow=.8, smile=.15, neck='fur', skin=.46, pearls=1),
}


def portrait(name, o):
    W, H = 384, 480; k = 2
    im = Image.new('L', (W * k, H * k), 205); d = ImageDraw.Draw(im)
    P = lambda pts: [(x * k, y * k) for x, y in pts]
    def poly(pts, f): d.polygon(P(pts), fill=int(f))
    def ell(x0, y0, x1, y1, f): d.ellipse([x0 * k, y0 * k, x1 * k, y1 * k], fill=int(f))
    def line(pts, w, f): d.line(P(pts), fill=int(f), width=max(1, int(w * k)), joint='curve')
    def curve(p0, p1, p2, w, f, n=16):
        line([((1 - t) ** 2 * p0[0] + 2 * t * (1 - t) * p1[0] + t * t * p2[0], (1 - t) ** 2 * p0[1] + 2 * t * (1 - t) * p1[1] + t * t * p2[1]) for t in np.linspace(0, 1, n)], w, f)
    cx, cy = 192, 208; woman = o.get('woman', 0); skin = 255 * o.get('skin', .86); hair = 25 + 150 * o['hair']; jw = 74 * o['jaw'] * (.95 if woman else 1); cloth = 30 + 170 * o['lap']
    # shoulders and clothes
    sw = 128 if woman else 158
    poly([(cx - 40, 318), (cx - sw + 20, 356), (cx - sw - 14, 480), (cx + sw + 14, 480), (cx + sw - 20, 356), (cx + 40, 318)], cloth)
    if o.get('pinstripe'):
        for x in range(cx - sw, cx + sw, 17): line([(x, 350), (x + (x - cx) * .1, 480)], 1.3, cloth + 70)
    poly([(cx - 36, 262), (cx + 36, 262), (cx + 44, 346), (cx, 376), (cx - 44, 346)], skin * .8)                # neck
    if not woman:
        poly([(cx - 46, 326), (cx, 396), (cx + 46, 326), (cx + 62, 480), (cx - 62, 480)], 240)                    # shirt
        poly([(cx - 48, 318), (cx - 6, 366), (cx - 34, 392), (cx - 62, 338)], 250); poly([(cx + 48, 318), (cx + 6, 366), (cx + 34, 392), (cx + 62, 338)], 250)
        line([(cx - 48, 320), (cx - 6, 366), (cx - 34, 392)], 1.6, 120); line([(cx + 48, 320), (cx + 6, 366), (cx + 34, 392)], 1.6, 120)
        if o.get('tie'):
            poly([(cx - 12, 364), (cx + 12, 364), (cx + 8, 384), (cx + 22, 480), (cx - 22, 480), (cx - 8, 384)], 55 if o['tie'] == 1 else 95)
            for i in range(4): line([(cx - 20, 402 + 22 * i), (cx + 20, 392 + 22 * i)], 3, 130 if o['tie'] == 1 else 200)
        for s in (-1, 1):
            poly([(cx + s * 56, 332), (cx + s * 96, 366), (cx + s * 74, 392), (cx + s * 92, 402), (cx + s * 26, 480), (cx + s * 62, 480), (cx + s * 40, 480)], max(12, cloth - 26)); line([(cx + s * 56, 332), (cx + s * 74, 392), (cx + s * 28, 480)], 2, max(0, cloth - 60))
    else:
        nk = o.get('neck')
        if nk == 'collar': poly([(cx - 46, 322), (cx, 384), (cx + 46, 322), (cx + 70, 352), (cx + 22, 420), (cx, 392), (cx - 22, 420), (cx - 70, 352)], 246); line([(cx - 70, 352), (cx - 22, 420), (cx, 392), (cx + 22, 420), (cx + 70, 352)], 2, 130)
        if nk == 'sweater':
            poly([(cx - 50, 326), (cx, 356), (cx + 50, 326), (cx + 56, 350), (cx, 384), (cx - 56, 350)], cloth - 45)
            for i in range(5): curve((cx - 104, 392 + i * 22), (cx, 418 + i * 22), (cx + 104, 392 + i * 22), 4, cloth - 55)
        if nk == 'fur':
            r = np.random.default_rng(7)
            for i in range(560):
                t = r.uniform(-1, 1); x = cx + t * 104 + r.normal(0, 7); y = 344 + 44 * abs(t) ** .7 * (1 if abs(t) > .3 else .5) + r.uniform(-6, 62); a = r.uniform(.6, 2.4)
                line([(x, y), (x + 13 * math.cos(a), y + 13 * math.sin(a))], 2.2, r.uniform(20, 110))
        if o.get('pearls'):
            for i in range(17):
                t = i / 16; x = cx - 38 + 76 * t; y = 316 + 40 * math.sin(math.pi * t); ell(x - 4, y - 4, x + 4, y + 4, 250)
    # hair behind the head
    if woman and o.get('bob'):
        b = o['bob']; ell(cx - jw - 24, 108, cx + jw + 24, 222 + 66 * b, hair)
        if o.get('wave'):
            for s in (-1, 1):
                for i in range(5): curve((cx + s * (jw - 4), 150 + 26 * i), (cx + s * (jw + 16), 140 + 26 * i), (cx + s * (jw + 23), 164 + 26 * i), 3, hair + 60)
    elif not woman: ell(cx - jw - 6, 100, cx + jw + 6, 232, hair)
    e = 9 * o.get('ears', 1)
    if not (woman and o.get('bob')):
        for s in (-1, 1): ell(cx + s * (jw + 2) - e, 192, cx + s * (jw + 2) + e, 238, skin * .84)
    # face
    fw = jw; r = o.get('round', 0)
    pts = []
    for t in np.linspace(0, 2 * math.pi, 60):
        c, s = math.cos(t), math.sin(t); yy = 104 * s if s > 0 else 96 * s
        ww = fw * (1 - (.30 - .12 * r) * max(0, s) ** 2.2) if s > 0 else fw
        pts.append((cx + ww * math.copysign(abs(c) ** .92, c), cy + yy))
    poly(pts, skin)
    face = Image.new('L', im.size, 0); ImageDraw.Draw(face).polygon(P(pts), fill=255)
    # light from the upper left: shade the right side, under the brow, the cheeks and the jaw
    yy, xx = np.mgrid[0:H * k, 0:W * k] / k; u, v = (xx - cx) / fw, (yy - cy) / 100
    A = np.asarray(im, float); M = np.asarray(face, float)[...] / 255
    def blob(x, y, sx, sy): return np.exp(-(((xx - x) / sx) ** 2 + ((yy - y) / sy) ** 2))
    sh = .46 * smooth(u + .25 * v, .25, 1.15) + .16 * smooth(-u, .72, 1.05) + .30 * smooth(v, .72, 1.08)
    for s in (-1, 1): sh += .24 * blob(cx + s * 31, 197, 23, 13) + .13 * blob(cx + s * 47, 252, 15, 34)
    sh += .20 * blob(cx + 11, 238, 7, 19) + .24 * blob(cx, 250, 17, 6) + .14 * blob(cx, 286, 23, 6) - .10 * blob(cx - 6, 222, 7, 25) - .10 * blob(cx - 40, 236, 15, 13) - .08 * blob(cx - 8, 154, 40, 20)
    if o.get('old'): sh += sum(.16 * blob(cx + s * 34, 212, 16, 4) + .20 * blob(cx + s * 30, 262, 5, 20) for s in (-1, 1))
    neck = smooth(yy, 292, 306) * (1 - smooth(yy, 330, 366)) * (np.abs(xx - cx) < 50) * (1 - M)
    A = A * (1 - np.clip(sh, 0, .82) * M) * (1 - .45 * neck); im = Image.fromarray(np.clip(A, 0, 255).astype(np.uint8)); d = ImageDraw.Draw(im)
    # features
    ink = 22; bw = o['brow']; dn = -3 if o.get('young') else 0
    for s in (-1, 1):
        ex, ey = cx + s * 31, 203 + dn
        poly([(ex - 16, ey + 1), (ex - 6, ey - 7), (ex + 7, ey - 7), (ex + 16, ey + 1), (ex + 6, ey + 6), (ex - 7, ey + 6)], min(250, skin * 1.05)); ell(ex - 7, ey - 7.5, ex + 7, ey + 6, 48); ell(ex - 3.4, ey - 4, ex + 3.4, ey + 3, 8); ell(ex - 4.4, ey - 5, ex - 1.4, ey - 2, 250)
        curve((ex - 17, ey + 2), (ex, ey - 14), (ex + 17, ey + 1), 3.4 if woman else 2.6, ink); curve((ex - 13, ey + 6), (ex, ey + 9), (ex + 13, ey + 5), 1.1, 110)
        if woman: line([(ex + s * 15, ey), (ex + s * 21, ey - 5)], 2.4, ink)
        curve((ex - s * 17, ey - 17), (ex + s * 2, ey - 27 - 2 * woman), (ex + s * 21, ey - 15), 5.4 * bw, max(18, min(hair, 90)))
    curve((cx - 11, 250), (cx - 13, 243), (cx - 7, 241), 2, 80); curve((cx + 11, 250), (cx + 14, 243), (cx + 7, 240), 2.4, 60); ell(cx - 7.5, 247.5, cx - 2.5, 251, 40); ell(cx + 2.5, 247.5, cx + 7.5, 251, 34)
    sm = o['smile']; my = 272; mw = 22 if woman else 25
    lip = skin * (.42 if woman else .66)
    poly([(cx - mw, my - 7 * sm), (cx - 7, my - 6), (cx, my - 4), (cx + 7, my - 6), (cx + mw, my - 7 * sm), (cx + 10, my + 8 + 2 * sm), (cx - 10, my + 8 + 2 * sm)], lip)
    curve((cx - mw - 2, my - 8 * sm), (cx, my + 5 + 6 * sm), (cx + mw + 2, my - 8 * sm), 2.4, 30)
    if o.get('moustache'): poly([(cx - 24, 266), (cx - 6, 258), (cx, 261), (cx + 6, 258), (cx + 24, 266), (cx, 266)], 45)
    # hair in front and hats
    h = o['hat']; T = Image.new('L', im.size, 0); TD = ImageDraw.Draw(T); tone = Image.new('L', im.size, 0); ND = ImageDraw.Draw(tone)
    def hp(pts, f): TD.polygon(P(pts), fill=255); ND.polygon(P(pts), fill=int(f))
    def he(x0, y0, x1, y1, f): TD.ellipse([v_ * k for v_ in (x0, y0, x1, y1)], fill=255); ND.ellipse([v_ * k for v_ in (x0, y0, x1, y1)], fill=int(f))
    def arch(x0, x1, y0, ytop, yb, f):
        t = np.linspace(0, math.pi, 30); m = (x0 + x1) / 2; hp([(m - (x1 - x0) / 2 * math.copysign(abs(math.cos(a)) ** .7, math.cos(a)), y0 - (y0 - ytop) * math.sin(a) ** .8) for a in t] + [(x1, yb), (x0, yb)], f)
    if h == 'none':
        p = o.get('parting', 0) * 26
        arch(cx - fw - 8, cx + fw + 8, 176, 94, 176, hair); hp([(cx - fw - 8, 170), (cx - fw + 9, 214), (cx - fw + 13, 172)], hair); hp([(cx + fw + 8, 170), (cx + fw - 9, 214), (cx + fw - 13, 172)], hair)
        TD.polygon(P([(cx - fw + 12, 184), (cx - fw + 24, 158), (cx + p, 142 if not woman else 150), (cx + fw - 24, 158), (cx + fw - 12, 184)]), fill=0)
        for i in range(13): x = cx - 66 + 11 * i; curve_pts = [(x * .9 + cx * .1, 108 + abs(x - cx) * .22), ((x + p) / 2 + cx / 2 - p / 2, 128), (x, 150)]; ND.line(P(curve_pts), fill=int(hair + 55), width=3)
        if o.get('wave'):
            for i in range(4): ND.arc([(cx - 78 + 38 * i) * k, 118 * k, (cx - 30 + 38 * i) * k, 158 * k], 200, 330, fill=int(hair + 70), width=5)
    if h in ('fedora', 'homburg', 'boater'):
        c = {'fedora': 72, 'homburg': 45, 'boater': 216}[h]; bw_ = fw + (62 if h != 'homburg' else 46)
        if h == 'boater': hp([(cx - fw - 4, 100), (cx + fw + 4, 100), (cx + fw + 6, 150), (cx - fw - 6, 150)], c)
        else:
            arch(cx - fw - 4, cx + fw + 4, 120, 62, 152, c); ND.polygon(P([(cx - 26, 66), (cx, 92), (cx + 30, 66), (cx, 74)]), fill=int(c * .5)); ND.line(P([(cx - fw + 14, 84), (cx - fw + 34, 122)]), fill=int(c * .6), width=9); ND.line(P([(cx + fw - 14, 84), (cx + fw - 34, 122)]), fill=int(c * .45), width=9)
        ND.rectangle([(cx - fw - 8) * k, 128 * k, (cx + fw + 8) * k, 151 * k], fill=24)
        he(cx - bw_, 138, cx + bw_, 172, c * .92); ND.ellipse([(cx - bw_ + 14) * k, 153 * k, (cx + bw_ - 14) * k, 178 * k], fill=int(c * .38))
    if h == 'cap': arch(cx - fw - 22, cx + fw + 22, 146, 78, 154, 118); hp([(cx - fw + 2, 146), (cx + fw - 2, 146), (cx + fw + 6, 170), (cx, 180), (cx - fw - 6, 170)], 82); [ND.line(P([(cx, 80), (cx + dx, 148)]), fill=86, width=3) for dx in (-60, -20, 20, 60)]
    if h == 'beret': he(cx - fw - 30, 82, cx + fw + 22, 160, 66); hp([(cx - fw - 8, 146), (cx + fw + 8, 140), (cx + fw + 6, 160), (cx - fw - 6, 166)], 48)
    if h == 'cloche': arch(cx - fw - 14, cx + fw + 14, 152, 74, 182, 78); hp([(cx - fw - 24, 172), (cx + fw + 24, 172), (cx + fw + 14, 188), (cx, 178), (cx - fw - 14, 188)], 60); ND.rectangle([(cx - fw - 16) * k, 152 * k, (cx + fw + 16) * k, 168 * k], fill=170); he(cx + fw - 12, 136, cx + fw + 20, 168, 190)
    if h == 'turban':
        arch(cx - fw - 12, cx + fw + 12, 158, 70, 172, 208)
        for i in range(6): ND.arc([(cx - fw - 40 + 12 * i) * k, (76 + 9 * i) * k, (cx + fw + 30) * k, (250 - 6 * i) * k], 198, 318, fill=120, width=6)
        he(cx - 11, 112, cx + 11, 138, 60); he(cx - 6, 117, cx + 6, 133, 250)
    ang = o['tilt']; T = T.rotate(-ang, center=(cx * k, 170 * k), resample=Image.BICUBIC); tone = tone.rotate(-ang, center=(cx * k, 170 * k), resample=Image.BICUBIC)
    t = np.asarray(tone, float) * (1 - .42 * smooth((xx - cx) / 110, .1, 1)) * (1 + .22 * blob(cx - 34, 108, 34, 26)); a = np.asarray(T, float) / 255
    A = np.asarray(im, float)
    if h not in ('none',):                                 # shadow of the brim on the face
        drop = np.roll(a, 11 * k, 0); A = A * (1 - .42 * np.clip(drop - a, 0, 1))
    A = A * (1 - a) + t * a
    # paper behind, then the engraver's screen
    bg = 186 - 58 * smooth(np.hypot(xx - cx, yy - 210) / 300, .3, 1); full = np.asarray(im, float); mask = np.abs(np.asarray(im, float) - 205) < 1.01
    A = np.where(mask & (a < .5), bg, A); A = np.asarray(Image.fromarray(np.clip(A, 0, 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(1.5)), float) / 255
    A = np.clip((A - .06) / .86, 0, 1) ** .92; A = np.clip(A + (noise(W * k * 2, .2, 5)[:H * k, :W * k] - .5) * .07, 0, 1)
    ph = 5.2 * k / 2.0; c45 = math.cos(math.radians(45)); X, Y = xx * k, yy * k
    scr = (np.cos(2 * np.pi * (X + Y) * c45 / ph) + np.cos(2 * np.pi * (X - Y) * c45 / ph)) / 4 + .5
    dots = smooth(A * 1.08 - scr * .92, -.10, .14)
    out = np.asarray(Image.fromarray((dots * 255).astype(np.uint8)).resize((W, H), Image.LANCZOS), float) / 255
    pap = np.array([216., 205, 178]); inkc = np.array([34., 29, 25]); g = out[..., None]
    save(rgb(inkc + (pap - inkc) * g), 'p_' + name, 48)


if __name__ == '__main__':
    sheets(); keys(); signs(); weapons()
    for n, o in CAST.items():
        # The game has photographs of the real models now (assets-src/postcards/newsphoto.py): drawn only when asked for by name.
        if 'p_' + n in WANT: portrait(n, o)
