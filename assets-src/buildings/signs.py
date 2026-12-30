"""Paints signs, decal atlas and lit-window atlas (original lettering layouts, invented names). tools/blender.sh assets-src/buildings/signs.py"""
import numpy as np, json, os, subprocess
from PIL import Image, ImageDraw, ImageFont, ImageFilter, ImageChops
import tex
from tex import OUT, ROOT, C, mix, sm, noise
def ff(q): return subprocess.run(['fc-match', '-f', '%{file}', q], capture_output=True, text=True).stdout
F = {'serif': ff('DejaVu Serif:bold'), 'sans': ff('FreeSans:bold'), 'book': ff('Bitstream Charter:bold'), 'black': ff('Inter:style=Black'), 'ital': ff('Bitstream Charter:bold:italic'), 'type': ff('Courier 10 Pitch:bold')}
def text(im, s, box, font='sans', fill='#000', shadow=None, off=(5, 5), outline=None, ow=3, squeeze=True):
    """Letters fitted to a box (x,y,w,h), stretched like sign painters did."""
    x, y, w, h = box; f = ImageFont.truetype(F[font], 200); l, t, r, b = f.getbbox(s, stroke_width=0); m = Image.new('L', (r - l + 8, b - t + 8)); ImageDraw.Draw(m).text((4 - l, 4 - t), s, font=f, fill=255)
    k = h / m.height; tw = min(w, m.width * k * (1 if squeeze else 1)); m = m.resize((max(1, int(tw)), int(h)), Image.LANCZOS); px = int(x + (w - tw) / 2)
    def put(mask, c, dx=0, dy=0): im.paste(Image.new(im.mode, mask.size, c), (px + dx, int(y) + dy), mask)
    if outline: big = Image.new('L', (m.width + 24, m.height + 24)); big.paste(m, (12, 12)); big = big.filter(ImageFilter.MaxFilter(ow * 2 + 1)); im.paste(Image.new(im.mode, big.size, outline), (px - 12, int(y) - 12), big)
    if shadow: put(m, shadow, *off)
    put(m, fill)
def age(im, s, amt=1., rust=False):
    a = np.asarray(im.convert('RGB')) / 255.; h, w = a.shape[:2]; pick = lambda k, *q: np.asarray(Image.fromarray((noise(s + k, *q) * 255).astype('uint8')).resize((max(w, h),) * 2, Image.BICUBIC))[:h, :w] / 255.
    a = a * (.86 + .2 * pick('a', .8, 8))[..., None]; a = mix(a, C('a8977c'), sm(.45, .95, pick('b', 1.6, 2, 2.5, .5)) * .45 * amt); ch = sm(.74, .78, pick('c', 1., 6)) * amt; a = mix(a, C('7a4a2c' if rust else '7d7263'), ch * .9); return Image.fromarray((np.clip(a, 0, 1) * 255).astype('uint8'))
def sign(name, size, bg, draw, border=None, rust=False, amt=1.):
    im = Image.new('RGB', size, bg); d = ImageDraw.Draw(im); w, h = size
    if border: d.rectangle([10, 10, w - 11, h - 11], outline=border, width=7)
    draw(im, d, w, h); im = age(im, name, amt, rust); im.save(f'{OUT}/sign_{name}.webp', quality=84); return im
def signs():
    r = []
    S = lambda *a, **k: r.append(sign(*a, **k))
    S('bank', (1024, 128), '#c8bda6', lambda i, d, w, h: text(i, 'CITIZENS STATE BANK', (60, 28, w - 120, 72), 'book', '#4d4438', '#efe7d5', (2, 3)), amt=.5)
    S('store', (1024, 256), '#23382e', lambda i, d, w, h: (text(i, 'J. T. HOLLIS', (90, 30, w - 180, 86), 'serif', '#e3c27a', '#0e1712', (6, 6)), text(i, 'GENERAL MERCHANDISE', (60, 142, w - 120, 76), 'sans', '#efe6cf', '#0e1712', (5, 5))), border='#c9a45c')
    S('gas', (1024, 192), '#e9e0c9', lambda i, d, w, h: (d.rectangle([0, h - 44, w, h], fill='#a5301f'), text(i, 'LONE PINE GASOLINE', (40, 26, w - 80, 104), 'black', '#1f4a38', '#b9ad92', (5, 5))), rust=True)
    S('gas_disc', (512, 512), '#e9e0c9', lambda i, d, w, h: (d.ellipse([14, 14, w - 14, h - 14], fill='#1f4a38'), d.ellipse([40, 40, w - 40, h - 40], fill='#efe6cf'), d.polygon([(256, 80), (330, 200), (180, 200)], fill='#1f4a38'), d.polygon([(256, 130), (350, 262), (162, 262)], fill='#1f4a38'), d.rectangle([244, 262, 268, 300], fill='#5c3a22'), text(i, 'LONE PINE', (84, 304, 344, 74), 'black', '#a5301f'), text(i, 'MOTOR OILS', (130, 394, 252, 34), 'sans', '#1f4a38')), rust=True)
    S('cafe', (1024, 192), '#2c4b63', lambda i, d, w, h: (text(i, 'BLUEBIRD CAFE', (150, 32, w - 300, 96), 'black', '#f0e6cc', '#14222e', (6, 6)), text(i, 'STEAKS · CHOPS · HOT COFFEE', (200, 142, w - 400, 28), 'sans', '#e0b95e')), border='#d8c9a0')
    S('marquee', (1024, 224), '#ece4d0', lambda i, d, w, h: (text(i, 'THE LONG DUSTY ROAD', (40, 32, w - 80, 78), 'black', '#1c1a19'), text(i, 'WITH VERA LANE · ALSO NEWSREEL', (90, 142, w - 180, 48), 'black', '#8e2519'), [d.line([(0, y), (w, y)], fill='#8c8475', width=3) for y in (20, 122, 204)]), amt=.4)
    S('theatre_v', (192, 1024), '#7a1f1a', lambda i, d, w, h: (d.rectangle([12, 12, w - 13, h - 13], outline='#d9a944', width=9), [text(i, c, (40, 50 + k * 156, w - 80, 118), 'black', '#f3e6c2', '#2c0a08', (6, 6)) for k, c in enumerate('ORPHIC')]), amt=.5)
    S('hotel', (1024, 160), '#1d1b1a', lambda i, d, w, h: text(i, 'HOTEL CRESTON', (70, 30, w - 140, 98), 'serif', '#e6cf95', '#5e4a22', (4, 4)), border='#b9964f')
    S('hotel_v', (192, 1024), '#1f2f28', lambda i, d, w, h: (d.rectangle([12, 12, w - 13, h - 13], outline='#cfae66', width=7), [text(i, c, (44, 60 + k * 186, w - 88, 138), 'serif', '#efe0b8', '#0b1310', (6, 6)) for k, c in enumerate('HOTEL')]), amt=.7)
    S('courthouse', (1024, 96), '#c8bda6', lambda i, d, w, h: text(i, 'COUNTY COVRT HOVSE', (120, 20, w - 240, 56), 'book', '#4d4438', '#efe7d5', (2, 3)), amt=.4)
    S('police', (1024, 128), '#c3b8a2', lambda i, d, w, h: text(i, 'POLICE STATION', (170, 26, w - 340, 74), 'book', '#3f382e', '#efe7d5', (2, 3)), amt=.5)
    S('church', (512, 384), '#efe9da', lambda i, d, w, h: (text(i, 'PLEASANT GROVE', (40, 40, w - 80, 56), 'book', '#2b2723'), text(i, 'CHAPEL', (120, 116, w - 240, 72), 'book', '#2b2723'), text(i, 'SUNDAY 9:30 & 7:00', (80, 226, w - 160, 38), 'book', '#4b4038'), text(i, 'ALL ARE WELCOME', (90, 296, w - 180, 38), 'ital', '#7a2a22')), border='#2b2723')
    S('depot', (1024, 160), '#ece4cf', lambda i, d, w, h: text(i, 'MILL CREEK', (180, 32, w - 360, 96), 'sans', '#1c1a18'), border='#1c1a18')
    S('garage', (1024, 160), '#a9321f', lambda i, d, w, h: (text(i, 'ACE MOTOR GARAGE', (50, 24, w - 100, 78), 'black', '#f2e7ca', '#3b0f09', (5, 5)), text(i, 'REPAIRS · TIRES · BATTERIES · STORAGE', (110, 116, w - 220, 26), 'sans', '#f0cf7d')), rust=True)
    S('speakeasy', (768, 192), '#2a2624', lambda i, d, w, h: (text(i, 'KESSLER & SON', (60, 28, w - 120, 62), 'serif', '#b99b5c'), text(i, 'TAILORS · CLEANING & PRESSING', (80, 118, w - 160, 38), 'sans', '#a59a84')), border='#6e5c38', amt=1.3)
    S('office', (1024, 128), '#bfb39b', lambda i, d, w, h: text(i, 'MERCHANTS TRUST BUILDING', (70, 28, w - 140, 70), 'book', '#473e32', '#eee5d2', (2, 3)), amt=.5)
    S('cabin', (256, 256), '#ece3cb', lambda i, d, w, h: (text(i, 'CABIN', (36, 36, w - 72, 52), 'sans', '#1f4a38'), text(i, '4', (70, 106, w - 140, 118), 'serif', '#a5301f')), border='#1f4a38')
    S('blank', (1024, 192), '#e2d8c0', lambda i, d, w, h: None, border='#4a4238')
    W = 1024; y = 0; sheet = Image.new('RGB', (W, 2600))
    for i in r:
        j = i.resize((int(i.width * min(1, 150 / i.height)), min(i.height, 150))); sheet.paste(j, (0, y)); y += j.height + 4
    sheet.crop((0, 0, W, y)).save(ROOT + '/shots/blender/buildings_signs.png')
def windows():
    W, H = 256, 512; col = Image.new('RGB', (1024, 1024)); em = Image.new('RGB', (1024, 1024)); g = np.linspace(0, 1, H)[:, None, None]; xs = np.linspace(0, 1, W)[None, :]; ys = np.linspace(0, 1, H)[:, None]
    for k in range(8):
        rng = tex.seed('win%d' % k); c = np.ones((H, W, 3)) * (C('2b2d2d') * (1.25 - .7 * g)); e = np.ones((H, W, 3)) * C('ffcf86') * (1.0 - .45 * g); lamp = np.exp(-(((xs - rng.uniform(.3, .7)) / .35) ** 2 + ((ys - .3) / .22) ** 2)); e = e * (.5 + .6 * lamp)[..., None]
        def cover(m, cc, ec, a=1.): nonlocal c, e; c = mix(c, C(cc), m * a); e = mix(e, e * C(ec), m * a)
        if k in (6, 0):  # shelf, chair and picture shapes
            for q in range(5): x0, w0, h0 = rng.uniform(0, .8), rng.uniform(.08, .3), rng.uniform(.1, .4); m = ((xs > x0) & (xs < x0 + w0) & (ys > 1 - h0)).astype(float); cover(m, '1a1817', '3a2412', .8)
        if k in (1, 3, 4, 6): # side drapes
            wd = .16 + .1 * rng.random() + (.10 if k == 4 else 0); side = np.minimum(xs, 1 - xs); edge = wd + .05 * np.sin(ys * 3 + k) - .10 * np.exp(-((ys - .62) / .1) ** 2); m = sm(0, .012, edge - side); fold = .7 + .3 * np.sin(side * 150); cc = ['b9ab91', '7c3a30', '8f8a70', '56684f'][k % 4]; c = mix(c, C(cc) * 0 + 1, 0 * m); c = np.where((m * np.ones((H, W)))[..., None] > .5, C(cc) * (.62 * fold * (1 - .3 * ys))[..., None], c); e = np.where((m * np.ones((H, W)))[..., None] > .5, e * C(cc) * (.8 * fold * np.ones((H, W)))[..., None], e)
        if k in (1, 5): # lace / net
            net = .5 + .5 * np.sin(xs * 260) * np.sin(ys * 520); cover((ys > .5) * (.35 + .25 * net), 'c9c0ab', 'e6d3b0')
        sh = {2: .48, 3: .22, 5: .30, 7: .82, 0: .12, 4: .1}.get(k)
        if sh: m = (ys < sh) * np.ones((H, W)); c = np.where(m[..., None] > .5, C(['8b7c5c', '9a8d70', '6f6b4c'][k % 3]) * (.75 + .1 * np.sin(ys * 9))[..., None], c); e = np.where(m[..., None] > .5, e * C('b98a4c') * .9, e); c = np.where((np.abs(ys - sh) < .006)[..., None], C('3b3226'), c); cover((np.abs(xs - .5) < .006) * (ys > sh) * (ys < sh + .07), 'b5a888', '554433')
        streak = noise('wst%d' % k, 1.5, 2, 1, .6)[:H, :W]; c = mix(c, C('8e8a7c'), .10 + .22 * sm(.45, .9, streak)); refl = sm(.45, .75, (xs * .5 + ys * .8 + .15 * k) % 1) * sm(1, .75, (xs * .5 + ys * .8 + .15 * k) % 1); c = c + .07 * refl[..., None] * C('b8c8d8')
        P = lambda a: Image.fromarray((np.clip(a, 0, 1) * 255).astype('uint8')); col.paste(P(c), (k % 4 * W, k // 4 * H)); em.paste(P(e), (k % 4 * W, k // 4 * H))
    col.save(OUT + '/window_lit_c.webp', quality=82); em.resize((512, 512), Image.LANCZOS).save(OUT + '/window_lit_e.webp', quality=80); s = Image.new('RGB', (2048, 1024)); s.paste(col, (0, 0)); s.paste(em, (1024, 0)); s.save(ROOT + '/shots/blender/buildings_win.png')
D = {}
def decals():
    A = Image.new('RGBA', (2048, 2048), (60, 50, 40, 0)); 
    def cell(name, x, y, w, h, fn, wear=.0, alpha=1.):
        c = Image.new('RGBA', (w, h), (0, 0, 0, 0)); fn(c, ImageDraw.Draw(c), w, h); a = np.asarray(c).astype(float); n = np.resize(noise(name, 1.0, 4), (1024, 1024)); n = np.tile(n, (2, 2))[:h, :w]
        if wear: a[..., 3] *= 1 - sm(.62 - wear * .3, .72 - wear * .3, n)
        a[..., 3] *= alpha; A.paste(Image.fromarray(a.astype('uint8')), (x, y)); D[name] = [x / 2048, y / 2048, w / 2048, h / 2048]
    def streak(c, d, w, h, col=(38, 32, 26), s=1, top=1.):
        yy, xx = np.mgrid[0:h, 0:w] / np.array([h, w])[:, None, None]; n = np.asarray(Image.fromarray((noise('st%d' % s, 1.3, 3, 1, .12) * 255).astype('uint8')).resize((w, h))) / 255.; ln = np.asarray(Image.fromarray((noise('sl%d' % s, 1.4, 2, 1, .02) * 255).astype('uint8')).resize((w, h))) / 255.
        a = sm(.3, .85, n) * sm(0, .05, yy) * np.clip(1 - yy / (.35 + .8 * ln), 0, 1) ** 1.2 * sm(0, .12, xx) * sm(0, .12, 1 - xx) * .85 * top; c.paste(Image.merge('RGBA', [Image.new('L', (w, h), v) for v in col] + [Image.fromarray((a * 255).astype('uint8'))]))
    for k in range(3): cell('streak%d' % k, k * 260, 0, 252, 380, lambda c, d, w, h, k=k: streak(c, d, w, h, s=k))
    cell('rust', 780, 0, 252, 380, lambda c, d, w, h: streak(c, d, w, h, (112, 58, 28), 9))
    def soot(c, d, w, h):
        yy, xx = np.mgrid[0:h, 0:w] / np.array([h, w])[:, None, None]; a = np.clip(1 - np.hypot((xx - .5) * 2, (yy - .5) * 2), 0, 1) ** .8 * (.4 + noise('soot', 1.5, 2)[:h, :w]); c.paste(Image.merge('RGBA', [Image.new('L', (w, h), v) for v in (28, 24, 20)] + [Image.fromarray((np.clip(a, 0, .8) * 255).astype('uint8'))]))
    cell('soot', 1040, 0, 380, 380, soot)
    G = dict(fill=(214, 176, 92, 255), shadow=(30, 24, 12, 255), off=(3, 3))
    cell('g_store', 0, 390, 700, 120, lambda c, d, w, h: text(c, 'DRY GOODS & GROCERIES', (8, 20, w - 16, 76), 'serif', **G), .12)
    cell('g_cafe', 710, 390, 460, 200, lambda c, d, w, h: (text(c, 'CAFE', (60, 14, w - 120, 110), 'serif', **G), text(c, 'EAT HERE · COOL INSIDE', (10, 146, w - 20, 36), 'sans', **G)), .1)
    cell('g_bank', 1180, 390, 460, 120, lambda c, d, w, h: text(c, 'BANK', (30, 12, w - 60, 90), 'book', **G))
    cell('g_office', 0, 600, 460, 200, lambda c, d, w, h: (text(c, 'H. P. MOSS', (30, 14, w - 60, 66), 'serif', **G), text(c, 'ATTORNEY AT LAW', (30, 104, w - 60, 44), 'sans', **G)), .12)
    cell('g_hotel', 470, 600, 460, 200, lambda c, d, w, h: (text(c, 'ROOMS', (40, 14, w - 80, 90), 'serif', **G), text(c, 'BY DAY OR WEEK · FANS', (20, 132, w - 40, 38), 'sans', **G)), .1)
    cell('g_drug', 940, 600, 460, 200, lambda c, d, w, h: (text(c, 'DRUGS', (40, 14, w - 80, 90), 'serif', **G), text(c, 'SODA · SUNDRIES', (40, 132, w - 80, 40), 'sans', **G)), .1)
    cell('g_num', 1410, 600, 230, 200, lambda c, d, w, h: text(c, '214', (30, 40, w - 60, 100), 'serif', **G))
    cell('open', 1650, 390, 380, 190, lambda c, d, w, h: (d.rectangle([4, 4, w - 5, h - 5], fill=(238, 228, 204, 255), outline=(140, 34, 24, 255), width=9), text(c, 'OPEN', (46, 40, w - 92, 110), 'black', (140, 34, 24, 255))))
    cell('police_word', 1650, 600, 380, 110, lambda c, d, w, h: text(c, 'POLICE', (20, 12, w - 40, 82), 'book', (235, 232, 220, 255)))
    cell('ladies', 1650, 720, 380, 80, lambda c, d, w, h: text(c, 'WAITING ROOM', (10, 14, w - 20, 50), 'sans', (235, 228, 205, 255)))
    def poster(t1, t2, t3, bg, fg, ac, kind): 
        def f(c, d, w, h):
            d.rectangle([0, 0, w, h], fill=bg); d.rectangle([12, 12, w - 13, h - 13], outline=fg, width=4); sky = [int(v * .8) for v in ac[:3]] + [255]; d.rectangle([24, 130, w - 25, 400], fill=ac)
            if kind == 0: d.ellipse([w // 2 - 70, 170, w // 2 + 70, 310], fill=bg); d.polygon([(24, 400), (24, 330), (w // 2, 300), (w - 25, 340), (w - 25, 400)], fill=fg); d.polygon([(w // 2 - 12, 305), (w // 2 + 12, 305), (w // 2 + 90, 400), (w // 2 - 90, 400)], fill=bg)
            else: d.polygon([(60, 400), (120, 250), (150, 210), (190, 250), (230, 400)], fill=fg); d.ellipse([125, 160, 180, 225], fill=bg); d.rectangle([110, 160, 195, 172], fill=fg); d.rectangle([128, 135, 178, 165], fill=fg); d.line([(200, 280), (300, 230)], fill=fg, width=12)
            text(c, t1, (30, 32, w - 60, 78), 'black', fg); text(c, t2, (30, 420, w - 60, 44), 'black', fg); text(c, t3, (50, 480, w - 100, 24), 'sans', fg)
        return f
    cell('poster0', 0, 810, 370, 530, poster('DUSTY ROAD', 'VERA LANE', 'A SUNSET PRAIRIE PICTURE', (233, 218, 180, 255), (60, 26, 20, 255), (200, 104, 44, 255), 0), .06)
    cell('poster1', 380, 810, 370, 530, poster('NIGHT TRAIN', 'JACK HARMON', 'THRILLS! ROMANCE! PERIL!', (226, 214, 184, 255), (24, 34, 52, 255), (170, 48, 34, 255), 1), .06)
    def price(c, d, w, h): d.rectangle([0, 0, w, h], fill=(238, 230, 208, 255)); d.rectangle([8, 8, w - 9, h - 9], outline=(31, 74, 56, 255), width=8); text(c, 'REGULAR', (30, 26, w - 60, 44), 'black', (31, 74, 56, 255)); text(c, '14¢', (60, 92, w - 120, 150), 'black', (165, 48, 31, 255)); text(c, 'TAX INCLUDED', (50, 262, w - 100, 28), 'sans', (31, 74, 56, 255))
    cell('price', 760, 810, 330, 310, price, .06)
    def clock(c, d, w, h):
        d.ellipse([2, 2, w - 3, h - 3], fill=(40, 34, 28, 255)); d.ellipse([14, 14, w - 15, h - 15], fill=(236, 228, 208, 255))
        for k, n in enumerate(['XII', 'I', 'II', 'III', 'IIII', 'V', 'VI', 'VII', 'VIII', 'IX', 'X', 'XI']):
            t = Image.new('RGBA', (w, h), (0, 0, 0, 0)); text(t, n, (w / 2 - 34, 32, 68, 50), 'book', (30, 26, 22, 255)); c.alpha_composite(t.rotate(-30 * k))
        for a, l, wd in ((305, .42 * .62, 13), (60, .42 * .95, 8)): r = np.radians(a); d.line([(w / 2, h / 2), (w / 2 + np.sin(r) * l * w, h / 2 - np.cos(r) * l * h)], fill=(24, 20, 18, 255), width=wd)
        d.ellipse([w / 2 - 12, h / 2 - 12, w / 2 + 12, h / 2 + 12], fill=(24, 20, 18, 255))
    cell('clock', 1100, 810, 440, 440, clock)
    def ghost(c, d, w, h): d.rectangle([0, 0, w, h], fill=(52, 74, 84, 235)); d.rectangle([24, 24, w - 25, h - 25], outline=(226, 214, 184, 255), width=10); text(c, 'BAKE WITH', (120, 60, w - 240, 84), 'ital', (226, 214, 184, 255)); text(c, 'PRAIRIE ROSE', (70, 180, w - 140, 170), 'serif', (224, 178, 84, 255), (24, 30, 34, 255), (9, 9)); text(c, 'FLOUR', (240, 380, w - 480, 150), 'serif', (226, 214, 184, 255)); text(c, 'NONE BETTER · 5¢ OFF THE SACK', (120, 570, w - 240, 50), 'sans', (226, 214, 184, 255))
    cell('ghost', 0, 1350, 1090, 690, ghost, .75, .72)
    def ghost2(c, d, w, h): text(c, 'BLACKWELL', (20, 30, w - 40, 150), 'black', (222, 212, 188, 255)); text(c, 'SADDLERY & FEED', (20, 230, w - 40, 110), 'black', (222, 212, 188, 255))
    cell('ghost2', 1100, 1260, 940, 380, ghost2, .8, .6)
    def wanted(c, d, w, h): d.rectangle([0, 0, w, h], fill=(222, 204, 164, 255)); text(c, 'WANTED', (20, 18, w - 40, 60), 'serif', (40, 30, 22, 255)); d.rectangle([60, 96, w - 61, 260], fill=(120, 104, 82, 255)); d.ellipse([w / 2 - 34, 120, w / 2 + 34, 206], fill=(60, 48, 38, 255)); d.pieslice([w / 2 - 74, 200, w / 2 + 74, 330], 180, 360, fill=(48, 38, 30, 255)); text(c, 'REWARD', (50, 276, w - 100, 40), 'serif', (40, 30, 22, 255)); [d.line([(30, 334 + 14 * k), (w - 30, 334 + 14 * k)], fill=(90, 74, 56, 255), width=4) for k in range(3)]
    cell('wanted', 1100, 1650, 270, 380, wanted)
    def mail(c, d, w, h): d.rectangle([0, 0, w, h], fill=(232, 226, 208, 255)); [d.line([(20, 30 + 22 * k), (w - 20 - (k * 37 % 90), 30 + 22 * k)], fill=(80, 70, 58, 255), width=5) for k in range(14)]
    cell('notice', 1380, 1650, 240, 340, mail)
    cell('stained', 1630, 1650, 200, 390, lambda c, d, w, h: ([d.rectangle([x, y, x + 47, y + 45], fill=tuple(np.array([(150, 52, 40), (52, 84, 128), (190, 146, 60), (60, 110, 76), (124, 70, 118)][(x * 7 // 50 + y * 3 // 48 + x * y // 2400) % 5]) // 1) + (255,)) for x in range(0, w, 50) for y in range(0, h, 48)]))
    A.save(OUT + '/decals.webp', quality=86, exact=True); json.dump(D, open(os.path.dirname(__file__) + '/decals.json', 'w')); bg = Image.new('RGBA', A.size, (150, 110, 95, 255)); bg.alpha_composite(A); bg.convert('RGB').resize((1400, 1400)).save(ROOT + '/shots/blender/buildings_decals.png')
if __name__ == '__main__': signs(); windows(); decals()
