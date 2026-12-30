"""Paints the lettering: T_signs (boards, 2 pages), T_wallpaint (letters straight on brick, 2 pages), T_decals (streaks, posters, gold leaf), T_stained. /opt/blender/bin/python paint_signs.py"""
import numpy as np, os, sys, subprocess, json, zlib
from PIL import Image, ImageDraw, ImageFont, ImageFilter
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from signtext import *; import btex; from btex import OUT, ROOT, C, mix, sm, seed
P = 4096; CW, CH = 1024, 192; PER = (P // CW) * (P // CH)
def ff(q): return subprocess.run(['fc-match', '-f', '%{file}', q], capture_output=True, text=True).stdout
FONT = {k: ff(v) for k, v in dict(serif='DejaVu Serif:bold', sans='FreeSans:bold', book='Bitstream Charter:bold', black='Inter:style=Black', ital='Bitstream Charter:bold:italic', type='Courier 10 Pitch:bold', norm='Carlito:bold').items()}
def glyphs(s, font, w, h, squeeze=(.62, 1.5), track=0.):
    """Letter mask fitted to w x h, stretched like sign painters did."""
    f = ImageFont.truetype(FONT[font], 220); x = 0; boxes = []
    for c in s: boxes.append(x); x += f.getlength(c) * (1 + track)
    a, d = f.getmetrics(); m = Image.new('L', (int(x) + 40, a + d + 20)); dr = ImageDraw.Draw(m); [dr.text((bx + 10, 5), c, font=f, fill=255) for bx, c in zip(boxes, s)]; m = m.crop(m.getbbox()); k = h / m.height; tw = min(w, max(m.width * k * squeeze[0], min(m.width * k * squeeze[1], w))); return m.resize((max(1, int(tw)), int(h)), Image.LANCZOS)
def put(im, m, x, y, fill): im.paste(Image.new(im.mode, m.size, fill), (int(x), int(y)), m)
def grow(m, r): q = Image.new('L', (m.width + 4 * r, m.height + 4 * r)); q.paste(m, (2 * r, 2 * r)); return q.filter(ImageFilter.MaxFilter(2 * r + 1))
def line(im, s, box, font, fill, shade=None, off=6, outline=None, ow=3, track=.04):
    x, y, w, h = box; m = glyphs(s, font, w, h, track=track); px = x + (w - m.width) / 2
    if shade: [put(im, m, px + i, y + i, shade) for i in range(1, off + 1)]
    if outline: put(im, grow(m, ow), px - 2 * ow, y - 2 * ow, outline)
    put(im, m, px, y, fill)
SCH = [('23382e', 'e3c27a', '0e1712', 'efe6cf'), ('7a1f1a', 'f0e0b8', '2c0a08', 'e6c27a'), ('1f2d44', 'efe3c4', '0a111c', 'd9a944'), ('e9dfc6', '8a2a1e', 'c9b78f', '26343c'), ('1b1a19', 'd9b25e', '4e3b18', 'efe6cf'), ('ece2c8', '1f3a5a', 'c8b98f', '8a2a1e'), ('39505c', 'f0e6cc', '16232a', 'e0b95e'), ('5a3a22', 'f0ddb0', '22140a', 'f0ddb0'), ('d8b25a', '2a1c10', 'b38a34', '7a1f1a'), ('e4dcc4', '1e1c1a', 'bdb08e', '1f4a38')]
def wear(a, key, amt, under):
    """a: h,w,3 floats. Fade, dust, flaking to `under`, nail rust."""
    h, w = a.shape[:2]; N = btex.N; big = NOI['lo']; oy, ox = seed(key).integers(0, N - h), seed(key + 'x').integers(0, N - w); g = lambda k: NOI[k][oy:oy + h, ox:ox + w]; a = a * (.93 + .05 * g('lo') + .025 * g('fine'))[..., None]; a = mix(a, C('b8a888'), np.clip(.10 + .10 * g('mid'), 0, 1) * amt); a = mix(a, C('4a4034'), sm(.8, 2.4, g('run')) * .35 * amt); ch = sm(2.35 - .75 * amt, 2.45 - .75 * amt, g('flake')); return mix(a, C(under) * (.85 + .15 * g('mid')[..., None]), ch), ch
def boards():
    pages = [Image.new('RGB', (P, P), '#7d7263') for _ in range(2)]; rough = [np.full((P, P), .5, 'f4') for _ in range(2)]
    for i, t in enumerate(TEXTS):
        k = zlib.crc32(t.encode()); bg, fg, sh, ac = ['#' + c for c in SCH[k % len(SCH)]]; im = Image.new('RGB', (CW, CH), bg); d = ImageDraw.Draw(im); s = sub(t); b = k // 16 % 4; font = ('serif', 'black', 'sans', 'book', 'norm')[k // 64 % 5]
        if b == 0: d.rectangle([9, 9, CW - 10, CH - 10], outline=ac, width=5)
        if b == 1: d.rectangle([7, 7, CW - 8, CH - 8], outline=ac, width=3); d.rectangle([15, 15, CW - 16, CH - 16], outline=ac, width=2); [d.regular_polygon((x, y, 13), 4, rotation=45, fill=ac) for x in (15, CW - 16) for y in (15, CH - 16)]
        if b == 2: d.rectangle([0, CH - 46 if s else CH - 20, CW, CH], fill=ac)
        H = 96 if s else 118; y = 26 if s else (CH - 118) // 2 - (6 if b == 2 else 0); line(im, t, (44, y, CW - 88, H), font, fg, sh if k % 3 else None, 6, sh if k % 3 == 0 else None, 3)
        if s: line(im, s, (90, 140 if b != 2 else 153, CW - 180, 27), 'sans', (bg if b == 2 else ac), track=.10)
        a, ch = wear(np.asarray(im, 'f4') / 255, t, .35 + (k // 7 % 5) * .13, '8a7a66' if k % 2 else '6d4530'); x, y = (i % PER) % 4 * CW, (i % PER) // 4 * CH; pages[i // PER].paste(Image.fromarray((np.clip(a, 0, 1) * 255).astype('uint8')), (x, y)); rough[i // PER][y:y + CH, x:x + CW] = .42 + .45 * ch
    for n, pg, r in zip(('signs', 'signs2'), pages, rough): pg.save(f'{OUT}/T_{n}_BC.jpg', quality=93, subsampling=0)
    pages[0].resize((2048, 2048)).crop((0, 0, 2048, 1300)).save(ROOT + '/shots/blender/buildings/signs_a.jpg')
def wallpaint():
    CHW = 192; pages = [np.zeros((P, P, 4), 'f4') for _ in range(2)]
    for i, t in enumerate(TEXTS):
        k = zlib.crc32((t + 'w').encode()); block = k % 3 == 0; fg = '#ece2ca' if k % 4 else '#e6cf96'; bgc = '#' + ('26241f', '2f4038', '5a231c')[k // 5 % 3]; im = Image.new('RGBA', (CW, CHW), (40, 36, 30, 0)); d = ImageDraw.Draw(im); s = sub(t); font = ('black', 'sans', 'serif')[k // 9 % 3]
        if block: d.rectangle([0, 0, CW, CHW], fill=bgc); d.rectangle([12, 12, CW - 13, CHW - 13], outline=fg, width=6)
        else: im = Image.new('RGBA', (CW, CHW), (236, 226, 202, 0))
        H = 100 if s else 136; line(im, t, (36, 26 if s else 28, CW - 72, H), font, fg, None if not block else '#16140f', 7); s and line(im, s, (90, 146, CW - 180, 26), 'sans', fg, track=.08)
        a = np.asarray(im, 'f4') / 255; q = seed(t + 'ww'); oy, ox = q.integers(0, btex.N - CHW), q.integers(0, btex.N - CW); g = lambda n: NOI[n][oy:oy + CHW, ox:ox + CW]; al = a[..., 3] * np.clip(.86 - .10 * g('mid') - .8 * sm(.9, 1.6, g('flake')) - .35 * sm(.2, 1.8, g('lo')), 0, 1); a = np.dstack([a[..., :3] * (.9 + .05 * g('fine'))[..., None], al]); x, y = (i % PER) % 4 * CW, (i % PER) // 4 * CHW; pages[i // PER][y:y + CHW, x:x + CW] = a
    for n, pg in zip(('wallpaint', 'wallpaint2'), pages): Image.fromarray((np.clip(pg, 0, 1) * 255).astype('uint8')).save(f'{OUT}/T_{n}_BC.png', compress_level=8)
D = {}
def decals():
    S = 4096; AT = np.zeros((S, S, 4), 'f4'); N = btex.N
    def cell(name, x, y, w, h, fn, worn=0., metres=1.):
        c = fn(w, h)
        if isinstance(c, Image.Image): c = np.asarray(c.convert('RGBA'), 'f4') / 255
        if worn: q = seed(name); oy, ox = q.integers(0, N - h), q.integers(0, N - w); c = c.copy(); c[..., 3] *= 1 - sm(2.6 - worn, 2.8 - worn, NOI['flake'][oy:oy + h, ox:ox + w]); c[..., :3] *= (.93 + .05 * NOI['mid'][oy:oy + h, ox:ox + w])[..., None]
        AT[y:y + h, x:x + w] = c; D[name] = dict(uv=[x / S, y / S, w / S, h / S], metres=metres)
    def rgba(col, a): return np.dstack([np.ones(a.shape + (3,), 'f4') * C(col), np.clip(a, 0, 1)])
    def g(n, s, w, h): q = seed(s); return NOI[n][q.integers(0, N - h):, q.integers(0, N - w):][:h, :w]
    def yx(w, h): return np.mgrid[0:h, 0:w][0].astype('f4') / h, np.mgrid[0:h, 0:w][1].astype('f4') / w
    def streak(col, k, dens=1.):
        def f(w, h): y, x = yx(w, h); n = btex.u01(NOI['run2'][(k * 131) % 900:][:h, (k * 577) % 1000:][:, :w], .3); ln = btex.u01(NOI['run2'][500 + k * 7:501 + k * 7, (k * 311) % 900:][:, :w], .35); a = sm(.35, .95, n) * np.clip(1 - y / (.25 + .85 * ln), 0, 1) ** 1.1 * sm(0, .02, y) * sm(0, .12, x) * sm(0, .12, 1 - x) * .8 * dens; return rgba(col, a)
        return f
    for k in range(4): cell(f'streak_{k}', k * 520, 0, 512, 1024, streak('2a251e', k), metres=1.25)
    cell('rust_run', 2080, 0, 512, 1024, streak('6b3517', 9, 1.1), metres=.6); cell('lime_run', 2600, 0, 512, 1024, streak('d6cfbd', 13, .8), metres=.9)
    def soot(w, h): y, x = yx(w, h); return rgba('16130f', np.clip(1 - np.hypot((x - .5) * 2, (y - .75) * 1.4), 0, 1) ** .9 * (.7 + .25 * g('lo', 'so', w, h)))
    cell('soot', 3120, 0, 900, 900, soot, metres=1.6)
    def splash(w, h): y, x = yx(w, h); return rgba('5a4c38', np.clip(1.15 * y - .25 + .16 * g('lo', 'sp', w, h) + .10 * g('mid', 'sp2', w, h), 0, 1) ** 1.3 * .8)
    cell('splash_base', 0, 1034, 2048, 420, splash, metres=2.5)
    def crack(w, h): c = btex.cracks('dcr', 1, length=1.0, width=2.2, branch=.05)[:h, :w]; c = np.maximum(c, 0); return rgba('1c1814', c * .9)
    def patch(w, h): y, x = yx(w, h); r = np.maximum(np.abs(x - .5), np.abs(y - .5)) * 2 + .07 * g('lo', 'pt', w, h); b = NOI['mid'][:h, :w]; c = rgba('b3a894', sm(.92, .86, r)); c[..., :3] *= (.9 + .08 * b)[..., None]; return c
    cell('patch_render', 2058, 1034, 620, 620, patch, metres=.9)
    # gold leaf on glass, seen from the street
    def gold(lines):
        def f(w, h):
            im = Image.new('RGBA', (w, h), (30, 24, 12, 0)); n = len(lines)
            for t, font, y, hh, col in lines: m = glyphs(t, font, w - 30, int(hh * h), track=.05); x = (w - m.width) / 2; put(im, grow(m, 2), x - 4, y * h - 4, (24, 18, 10, 255)); [put(im, m, x + i, y * h + i, (24, 18, 10, 255)) for i in range(1, 6)]; put(im, m, x, y * h, col)
            return im
        return f
    au, wh, rd = (214, 172, 84, 255), (236, 230, 214, 255), (176, 44, 30, 255); L = [('gold_store', [('DRY GOODS', 'serif', .05, .5, au), ('& NOTIONS', 'ital', .66, .26, wh)]), ('gold_cafe', [('CAFE', 'serif', .05, .55, au), ('EAT HERE · COOL INSIDE', 'sans', .72, .16, wh)]), ('gold_bank', [('BANK', 'book', .1, .7, au)]), ('gold_drugs', [('DRUGS', 'serif', .05, .55, au), ('SODA · SUNDRIES', 'sans', .72, .16, wh)]), ('gold_law', [('H. P. MOSS', 'serif', .06, .4, au), ('ATTORNEY AT LAW', 'sans', .62, .2, au)]), ('gold_barber', [('BARBER SHOP', 'serif', .1, .42, rd), ('BATHS', 'sans', .66, .24, au)]), ('gold_dentist', [('DR. L. T. HALE', 'serif', .06, .34, au), ('PAINLESS DENTIST', 'sans', .56, .2, au)]), ('gold_loans', [('LOANS', 'black', .06, .52, au), ('DIAMONDS · GUNS · TOOLS', 'sans', .7, .17, wh)]), ('gold_hotel', [('ROOMS', 'serif', .06, .5, au), ('BY DAY OR WEEK', 'sans', .7, .18, wh)]), ('gold_hardware', [('HARDWARE', 'serif', .1, .5, au), ('GUNS · AMMUNITION', 'sans', .7, .18, wh)])]
    for i, (n, l) in enumerate(L): cell(n, i % 5 * 810, 1670 + i // 5 * 270, 800, 260, gold(l), .15, 1.3)
    for i, n in enumerate(('101', '107', '114', '120', '203', '214', '312', '418')): cell('num_' + n, i * 210, 2215, 200, 90, gold([(n, 'serif', .1, .7, au)]), metres=.24)
    def paper(draw, bg): 
        def f(w, h):
            im = Image.new('RGBA', (w, h), bg); d = ImageDraw.Draw(im); draw(im, d, w, h); a = np.asarray(im, 'f4') / 255; a[..., :3] = mix(a[..., :3], C('a48d5e'), np.clip(.18 + .14 * g('lo', str(bg), w, h), 0, .6)); y, x = yx(w, h); e = np.minimum(np.minimum(x, 1 - x) * w, np.minimum(y, 1 - y) * h) - 6 - 5 * g('mid', 'e' + str(bg), w, h); a[..., 3] = sm(0, 2, e); return a
        return f
    def film(t1, t2, t3, ac, kind):
        def f(im, d, w, h):
            ink = (34, 26, 24, 255); d.rectangle([14, 14, w - 15, h - 15], outline=ink, width=5); sky = Image.linear_gradient('L').resize((w - 50, int(h * .52))); top = Image.new('RGBA', sky.size, ac); top.paste(Image.new('RGBA', sky.size, (240, 214, 160, 255)), (0, 0), sky); im.paste(top, (25, int(h * .20)))
            y0 = int(h * .72)
            if kind == 0: d.ellipse([w * .55, h * .28, w * .80, h * .28 + w * .25], fill=(244, 226, 180, 255)); d.polygon([(25, y0), (25, h * .56), (w * .3, h * .47), (w * .55, h * .58), (w * .8, h * .5), (w - 25, h * .57), (w - 25, y0)], fill=(70, 44, 38, 255)); d.polygon([(w * .47, h * .57), (w * .5, h * .57), (w * .72, y0), (w * .3, y0)], fill=(206, 170, 116, 255)); d.rounded_rectangle([w * .42, h * .62, w * .60, h * .68], 14, fill=ink); d.rounded_rectangle([w * .455, h * .585, w * .565, h * .63], 10, fill=ink)
            else:
                d.polygon([(25, y0), (w * .16, h * .52), (w * .27, h * .44), (w * .42, h * .44), (w * .52, h * .52), (w * .62, y0)], fill=ink); d.ellipse([w * .25, h * .28, w * .44, h * .42], fill=(232, 200, 160, 255)); d.pieslice([w * .25, h * .27, w * .47, h * .43], 270, 90, fill=ink); d.rectangle([w * .20, h * .295, w * .49, h * .312], fill=ink); d.rounded_rectangle([w * .255, h * .235, w * .435, h * .30], 14, fill=ink); d.ellipse([w * .62, h * .33, w * .80, h * .46], fill=(240, 212, 176, 255)); d.pieslice([w * .59, h * .30, w * .83, h * .46], 160, 380, fill=(150, 70, 30, 255)); d.polygon([(w * .56, y0), (w * .62, h * .5), (w * .80, h * .5), (w * .9, y0)], fill=(140, 34, 30, 255))
            line(im, t1, (34, int(h * .045), w - 68, int(h * .115)), 'black', ac, (34, 26, 24, 255), 6); line(im, t2, (50, int(h * .755), w - 100, int(h * .075)), 'serif', ink); line(im, t3, (60, int(h * .86), w - 120, int(h * .04)), 'sans', ink, track=.06)
        return f
    cell('poster_road', 0, 2320, 560, 840, paper(film('DUSTY ROAD', 'VERA LANE', 'A SUNSET PRAIRIE PICTURE', (196, 92, 40, 255), 0), (232, 218, 182, 255)), metres=.68); cell('poster_train', 570, 2320, 560, 840, paper(film('NIGHT TRAIN', 'JACK HARMON · VERA LANE', 'THRILLS! ROMANCE! PERIL!', (40, 74, 96, 255), 1), (228, 216, 188, 255)), metres=.68)
    def bill(rows, bg, ink):
        def f(im, d, w, h):
            y = .05
            for t, font, hh in rows:
                if t == '-': d.line([(40, y * h + 6), (w - 40, y * h + 6)], fill=ink, width=4); y += .03; continue
                line(im, t, (28, int(y * h), w - 56, int(hh * h)), font, ink); y += hh + .025
        return paper(f, bg)
    B = [('bill_dance', [('DANCE', 'black', .2), ('SATURDAY NIGHT', 'serif', .09), ('-', '', 0), ('BUD TANNER', 'ital', .1), ('& HIS SEVEN ACES', 'sans', .06), ('-', '', 0), ('GENTS 40¢', 'black', .1), ('LADIES FREE', 'sans', .06)], (224, 196, 120, 255), (30, 24, 40, 255)), ('bill_auction', [('PUBLIC', 'serif', .1), ('AUCTION', 'black', .16), ('160 ACRES · STOCK · TOOLS', 'sans', .06), ('-', '', 0), ('TERMS CASH', 'serif', .1), ('ON THE PREMISES', 'sans', .05), ('MONDAY 10 A.M.', 'black', .08)], (230, 222, 200, 255), (24, 20, 18, 255)), ('bill_wanted', [('WANTED', 'serif', .16), ('FOR ROBBERY', 'sans', .07), ('-', '', 0), ('REWARD', 'black', .15), ('$250.00', 'serif', .15), ('NOTIFY ANY SHERIFF', 'sans', .05)], (222, 206, 168, 255), (30, 22, 16, 255)), ('bill_bond', [('VOTE', 'black', .2), ('E. J. RAMSEY', 'serif', .12), ('COUNTY JUDGE', 'sans', .08), ('-', '', 0), ('HONEST · ABLE', 'ital', .09), ('A DEPRESSION MAN', 'sans', .06)], (214, 220, 214, 255), (32, 44, 88, 255)), ('bill_circus', [('GRAYSON', 'serif', .12), ('CIRCUS', 'black', .2), ('ONE DAY ONLY', 'sans', .08), ('-', '', 0), ('LIONS · TRAPEZE', 'serif', .08), ('40 HORSES', 'black', .12)], (226, 190, 92, 255), (150, 34, 26, 255)), ('bill_lost', [('FOR RENT', 'black', .2), ('ROOMS', 'serif', .18), ('INQUIRE WITHIN', 'sans', .07)], (236, 232, 220, 255), (150, 34, 26, 255))]
    for i, (n, r, bg, ink) in enumerate(B): cell(n, 1140 + i % 3 * 430, 2320 + i // 3 * 560, 420, 550, bill(r, bg, ink), .1, .42)
    # painted advertisements for whole walls (invented products)
    def ad(bg, rows, rule):
        def f(w, h):
            im = Image.new('RGBA', (w, h), bg); d = ImageDraw.Draw(im); d.rectangle([26, 26, w - 27, h - 27], outline=rule, width=12)
            for t, font, y, hh, col, sh in rows: line(im, t, (80, int(y * h), w - 160, int(hh * h)), font, col, sh, 11)
            a = np.asarray(im, 'f4') / 255; a = a.copy(); a[..., 3] = np.clip(.80 - .10 * g('mid', rows[0][0], w, h) - .75 * sm(.6, 1.5, g('flake', rows[0][0] + 'f', w, h)) - .3 * sm(-.3, 1.6, g('lo', rows[0][0] + 'l', w, h)), 0, 1); return a
        return f
    cr = (232, 222, 194, 255); cell('ad_flour', 0, 3172, 1100, 700, ad((44, 66, 84, 255), [('BAKE WITH', 'ital', .10, .13, cr, None), ('PRAIRIE ROSE', 'serif', .28, .24, (222, 176, 84, 255), (18, 26, 34, 255)), ('FLOUR', 'serif', .56, .18, cr, (18, 26, 34, 255)), ('NONE BETTER AT ANY PRICE', 'sans', .80, .07, cr, None)], cr), metres=5.)
    cell('ad_tobacco', 1110, 3450, 1240, 640, ad((92, 34, 24, 255), [('CHEW', 'sans', .09, .12, cr, None), ('OLD MULE', 'black', .26, .34, (226, 186, 96, 255), (30, 10, 8, 255)), ('PLUG TOBACCO · 10¢', 'serif', .70, .14, cr, None)], (226, 186, 96, 255)), metres=5.); cell('ad_tonic', 2440, 2320, 760, 1100, ad((30, 58, 44, 255), [('DRINK', 'ital', .07, .08, cr, None), ('SUN', 'black', .18, .2, (228, 188, 92, 255), (10, 22, 16, 255)), ('BRITE', 'black', .40, .2, (228, 188, 92, 255), (10, 22, 16, 255)), ('ICE COLD', 'serif', .66, .1, cr, None), ('5¢', 'black', .79, .13, cr, None)], cr), metres=3.4); cell('ad_saddle', 2440, 3450, 1500, 620, ad((226, 216, 190, 255), [('BLACKWELL', 'black', .12, .38, (40, 34, 30, 255), None), ('SADDLERY & FEED', 'serif', .60, .2, (120, 34, 24, 255), None)], (40, 34, 30, 255)), metres=6.)
    def clock(w, h):
        im = Image.new('RGBA', (w * 2, h * 2), (0, 0, 0, 0)); d = ImageDraw.Draw(im); W = w * 2; d.ellipse([2, 2, W - 3, W - 3], fill=(38, 32, 26, 255)); d.ellipse([26, 26, W - 27, W - 27], fill=(236, 230, 214, 255))
        for k in range(60): a = np.radians(k * 6); r0, r1 = W * .455, W * (.43 if k % 5 else .415); d.line([(W / 2 + np.sin(a) * r0, W / 2 - np.cos(a) * r0), (W / 2 + np.sin(a) * r1, W / 2 - np.cos(a) * r1)], fill=(30, 26, 22, 255), width=5 if k % 5 else 12)
        for k, n in enumerate(['XII', 'I', 'II', 'III', 'IIII', 'V', 'VI', 'VII', 'VIII', 'IX', 'X', 'XI']): t = Image.new('RGBA', (W, W), (236, 230, 214, 0)); line(t, n, (W // 2 - 60, int(W * .10), 120, 84), 'book', (30, 26, 22, 255)); im.alpha_composite(t.rotate(-30 * k, resample=Image.BICUBIC))
        return im.resize((w, h), Image.LANCZOS)
    cell('clock_face', 3210, 2320, 860, 860, clock, metres=1.)
    Image.fromarray((np.clip(AT, 0, 1) * 255).astype('uint8')).save(f'{OUT}/T_decals_BC.png', compress_level=8); json.dump(D, open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'decal_cells.json'), 'w'), indent=0); bg = Image.new('RGBA', (S, S), (150, 110, 95, 255)); bg.alpha_composite(Image.fromarray((np.clip(AT, 0, 1) * 255).astype('uint8'))); bg.convert('RGB').resize((1600, 1600), Image.LANCZOS).save(ROOT + '/shots/blender/buildings/decals.jpg', quality=88)
def stained():
    """Church lancet: leaded diamonds with a coloured border and a medallion, 512 x 1400."""
    W, H = 512, 1400; Y, X = np.mgrid[0:H, 0:W].astype('f4'); q = seed('st'); s = 62; u = (X / s + Y / s * .62); v = (X / s - Y / s * .62); i, j = np.floor(u).astype(int) % 97, np.floor(v).astype(int) % 97; pal = A_ = np.array([C(c) for c in ('d9c98f', 'cbb878', 'b9c4a0', 'e2d6a8', 'c7a05a')]); c = pal[q.integers(0, 5, (97, 97))[i, j]]; lead = np.minimum(np.minimum(u % 1, 1 - u % 1), np.minimum(v % 1, 1 - v % 1)) * s < 3.4
    b = np.minimum(X, W - X) < 52; seg = np.floor(Y / 84).astype(int); bc = np.array([C(x) for x in ('7a1f22', '1f3f7a', '2f6a48', '8a5a1c')])[seg % 4]; c = np.where(b[..., None], bc, c); lead = np.where(b, (Y % 84 < 5), lead) | (np.abs(np.minimum(X, W - X) - 52) < 4); r = np.hypot(X - W / 2, Y - H * .40); m = r < 118; an = np.floor((np.arctan2(Y - H * .40, X - W / 2) + np.pi) / (2 * np.pi / 8)).astype(int); mc = np.array([C(x) for x in ('1f3f7a', '7a1f22')])[an % 2]; mc = np.where((r < 48)[..., None], C('d8a640'), mc); c = np.where(m[..., None], mc, c); lead = np.where(m, (np.abs(r - 48) < 4) | (np.abs(((np.arctan2(Y - H * .40, X - W / 2) + np.pi) / (2 * np.pi / 8)) % 1 - 0) * r * .78 < 4), lead) | (np.abs(r - 118) < 5)
    n = NOI['mid'][:H, :W]; c = c * (.9 + .10 * n + .06 * NOI['lo'][:H, :W])[..., None]; c = np.where(lead[..., None], C('24221f'), c); Image.fromarray((np.clip(c, 0, 1) * 255).astype('uint8')).save(f'{OUT}/T_stained_BC.jpg', quality=92)
if __name__ == '__main__':
    N_ = btex.noise; fine = N_('sfine', .6, 60); NOI = dict(lo=N_('slo', 1.8, 2, 60), fine=fine, mid=N_('smid', 1.2, 10, 400), run=N_('srun', 1.4, 3, 500, 1, .12), run2=N_('srun2', 1.3, 6, 700, 1, .03), flake=(lambda a: a / a.std())(N_('sflake', 1.15, 8, 700) + .3 * fine)); w = sys.argv[1:]
    for f in (boards, wallpaint, decals, stained):
        if not w or f.__name__ in w: f(); print(f.__name__, flush=True)
