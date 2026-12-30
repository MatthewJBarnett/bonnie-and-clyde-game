"""Printed matter for hand-held things, drawn with Pillow: labels, bills, the newspaper. All names and layouts are invented."""
import os, math, random
from PIL import Image, ImageDraw, ImageFont, ImageFilter, ImageChops
import numpy as np
F = '/usr/share/fonts/truetype/'; SER = F + 'freefont/FreeSerif.ttf'; SERB = F + 'freefont/FreeSerifBold.ttf'; SAN = F + 'freefont/FreeSansBold.ttf'; SERI = F + 'freefont/FreeSerifItalic.ttf'; COND = F + 'crosextra/Carlito-Bold.ttf'; CAL = F + 'crosextra/Caladea-Bold.ttf'
OUT = os.path.join(os.path.dirname(__file__), '..', '..', '.tmp', 'weapons', 'art'); os.makedirs(OUT, exist_ok=True)
def ft(p, s): return ImageFont.truetype(p, int(s))
def fit(d, box, text, font, fill, squeeze=1.0, img=None):
    """Draws text stretched to fill the box exactly, like a line of display type."""
    x0, y0, x1, y1 = [int(v) for v in box]; f = ft(font, 200); b = f.getbbox(text); t = Image.new('L', (b[2] - b[0] + 4, b[3] - b[1] + 4), 0); ImageDraw.Draw(t).text((2 - b[0], 2 - b[1]), text, 255, f); t = t.resize((max(1, x1 - x0), max(1, y1 - y0)), Image.LANCZOS); img.paste(Image.new('RGB', t.size, fill), (x0, y0), t)
def age(img, seed=1, stain=.35, tone=(236, 222, 190), ink_wear=.25):
    """Yellowing, fibres, stains and rubbed ink."""
    r = np.random.default_rng(seed); a = np.asarray(img.convert('RGB')).astype('f') / 255; h, w = a.shape[:2]
    def nz(k): q = r.random((max(2, int(h / k)), max(2, int(w / k)))).astype('f'); return np.asarray(Image.fromarray((q * 255).astype('u1')).resize((w, h), Image.BICUBIC)).astype('f') / 255
    n = nz(w / 5) * .5 + nz(w / 17) * .3 + nz(w / 60) * .2; f = nz(3); wear = np.clip((nz(w / 70) * .3 + f * .7 - .5) * 4, 0, 1)[..., None] * ink_wear; a = a + (1 - a) * wear
    a *= np.array(tone) / 255; a *= (1 - stain * np.clip(n - .45, 0, 1)[..., None] * np.array([.5, .9, 1.5])); a *= (.95 + .08 * f[..., None]) if min(tone) < 255 else 1; return Image.fromarray((np.clip(a, 0, 1) * 255).astype('u1'))
def save(img, name): f = os.path.abspath(os.path.join(OUT, name + '.png')); img.save(f); return f
def wrapt(d, text, font, w):
    out = []; line = ''
    for q in text.split():
        t = (line + ' ' + q).strip()
        if d.textlength(t, font=font) > w: out.append(line); line = q
        else: line = t
    return out + [line]
def label(name, w, h, lines, bg=(238, 228, 200), ink=(30, 24, 20), border=True, accent=None, seed=1, stain=.35, wear=.25, tone=(236, 222, 190)):
    """lines: (text, font, y0, y1, width fraction, colour or None) as fractions of the label."""
    i = Image.new('RGB', (w, h), bg); d = ImageDraw.Draw(i)
    if accent: [d.rectangle([w * a, h * b, w * c, h * e], fill=col) for a, b, c, e, col in accent]
    if border:
        for k, t in ((.02, .008), (.035, .003)): d.rectangle([w * k, w * k, w * (1 - k), h - w * k], outline=ink, width=max(2, int(w * t)))
    for t, f, y0, y1, frac, col in lines: fit(d, (w * (.5 - frac / 2), h * y0, w * (.5 + frac / 2), h * y1), t, f, col or ink, img=i)
    return save(age(i, seed, stain, tone, wear), name)
def guilloche(d, cx, cy, rx, ry, col, n=36, k=9, w=2):
    for j in range(n):
        p = []; ph = j * 2 * math.pi / n
        for i in range(241): t = i * math.pi / 120; q = .72 + .28 * math.cos(k * t + ph); p.append((cx + rx * q * math.cos(t), cy + ry * q * math.sin(t)))
        d.line(p, fill=col, width=w)
def bill(val=20, word='TWENTY', name='bill20', seed=4):
    """Invented banknote, front above and back below."""
    W, H = 1560, 660; out = Image.new('RGB', (W, H * 2)); bl = (28, 34, 30); gr = (40, 84, 52)
    for side in (0, 1):
        i = Image.new('RGB', (W, H), (226, 228, 208)); d = ImageDraw.Draw(i); c = bl if side == 0 else gr
        d.rectangle([34, 34, W - 34, H - 34], outline=c, width=5)
        for x in range(50, W - 50, 13): d.ellipse([x - 8, 42, x + 8, 66], outline=c, width=2); d.ellipse([x - 8, H - 66, x + 8, H - 42], outline=c, width=2)
        for y in range(70, H - 60, 13): d.ellipse([42, y - 8, 66, y + 8], outline=c, width=2); d.ellipse([W - 66, y - 8, W - 42, y + 8], outline=c, width=2)
        for x, y in ((140, 130), (W - 140, 130), (140, H - 130), (W - 140, H - 130)): guilloche(d, x, y, 88, 72, c, 26, 8, 1); d.ellipse([x - 46, y - 38, x + 46, y + 38], fill=(226, 228, 208)); fit(d, (x - 34, y - 28, x + 34, y + 28), str(val), SERB, c, img=i)
        if side == 0:
            fit(d, (330, 84, W - 330, 138), 'THE UNION NOTE', SERB, c, img=i); fit(d, (430, 152, W - 430, 176), 'PAYABLE TO THE BEARER ON DEMAND', SAN, c, img=i); fit(d, (350, H - 142, W - 350, H - 86), word + ' DOLLARS', SERB, c, img=i)
            v = Image.new('L', (300, 318), 214); q = ImageDraw.Draw(v)                      # vignette: a columned courthouse under clouds
            for y in range(0, 190, 4): q.line([(0, y), (300, y)], fill=176 + int(34 * math.sin(y * .09)), width=1)
            q.polygon([(40, 122), (150, 66), (260, 122)], fill=120, outline=40); q.rectangle([40, 122, 260, 136], fill=214, outline=40); q.rectangle([48, 136, 252, 232], fill=66)
            for k in range(7): x = 54 + k * 30.6; q.rectangle([x, 136, x + 13, 232], fill=226, outline=40); q.line([(x + 9, 138), (x + 9, 230)], fill=120, width=3); q.line([(x + 12, 138), (x + 12, 230)], fill=70, width=2)
            q.rectangle([134, 166, 166, 232], fill=24); q.ellipse([134, 40, 166, 72], fill=150, outline=40); q.rectangle([128, 62, 172, 84], fill=190, outline=40)
            for k in range(6): q.rectangle([40 - k * 7, 232 + k * 7, 260 + k * 7, 239 + k * 7], fill=222 - k * 6, outline=60)
            for y in range(276, 318, 4): q.line([(0, y), (300, y)], fill=90, width=2)
            for t in ((20, 230, 26), (282, 236, 22)): [q.ellipse([t[0] - z, t[1] - z * 1.6 - 6, t[0] + z, t[1] + z], outline=60, width=2) for z in range(3, t[2], 4)]
            mk = Image.new('L', v.size, 0); ImageDraw.Draw(mk).ellipse([2, 2, 297, 315], fill=255); lines = Image.new('L', v.size, 0); q = ImageDraw.Draw(lines); [q.line([(0, y), (300, y + 60)], fill=46, width=1) for y in range(-60, 318, 4)]; v = ImageChops.subtract(v, lines); i.paste(Image.merge('RGB', [v.point(lambda p, k=k: int(p * k)) for k in (.93, .96, .88)]), (int(W / 2 - 150), 188), mk); d.ellipse([W / 2 - 150, 188, W / 2 + 150, 506], outline=c, width=5)
            guilloche(d, 400, 330, 120, 120, (54, 96, 70), 30, 10, 2); d.text((1090, 250), 'B 0417 7206 A', (24, 96, 60), ft(SERB, 44)); d.text((250, 440), 'B 0417 7206 A', (24, 96, 60), ft(SERB, 44)); d.text((1100, 330), 'SERIES OF 1929', c, ft(SAN, 26)); d.text((1090, 400), 'R. A. Whitcomb', c, ft(SERI, 46))
        else:
            guilloche(d, W / 2, H / 2, 480, 190, c, 44, 14, 1); d.rounded_rectangle([400, H / 2 - 72, W - 400, H / 2 + 72], 60, fill=(226, 228, 208), outline=c, width=5); fit(d, (450, H / 2 - 48, W - 450, H / 2 + 48), word, SERB, c, img=i); fit(d, (420, 84, W - 420, 126), 'LEGAL TENDER FOR ALL DEBTS', SERB, c, img=i); fit(d, (420, H - 130, W - 420, H - 88), 'DOLLARS', SERB, c, img=i)
        out.paste(i, (0, H * side))
    return save(age(out, seed, .16, (244, 243, 226), .1), name)
def halftone(img, step=5, ink=(26, 22, 20), paper=(255, 255, 255)):
    g = np.asarray(img.convert('L').resize((img.width // step, img.height // step), Image.BOX)).astype('f') / 255; o = Image.new('RGB', img.size, paper); d = ImageDraw.Draw(o)
    for y in range(g.shape[0]):
        for x in range(g.shape[1]): r = step * .72 * math.sqrt(max(0, 1 - g[y, x])); cx, cy = (x + .5) * step, (y + .5) * step; d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=ink)
    return o
def road_photo(w, h):
    """A press photograph: an empty car on a country road, drawn in greys then screened."""
    i = Image.new('L', (w, h), 200); d = ImageDraw.Draw(i); r = random.Random(3)
    for y in range(h): d.line([(0, y), (w, y)], fill=int(222 - 60 * y / h) if y < h * .48 else int(120 + 50 * (y / h - .48)))
    for k in range(60): x = r.random() * w; s = r.random() * h * .09 + h * .04; d.ellipse([x - s * 1.3, h * .48 - s * 1.3, x + s * 1.3, h * .48 + s * .3], fill=r.randint(70, 130))
    d.polygon([(w * .42, h * .48), (w * .5, h * .48), (w * 1.05, h), (w * .05, h)], fill=172); [d.line([(w * (.46 + a * .02), h * .48), (w * (.46 + a * .38), h)], fill=128, width=9) for a in (-.8, .8)]
    cx, cy, s = w * .47, h * .7, h * .0033
    P = lambda *q: [(cx + a * s, cy + b * s) for a, b in q]
    d.ellipse(P((-92, 44), (104, 62)), fill=70); d.polygon(P((-84, 40), (-86, 6), (-60, -4), (-46, -46), (-30, -52), (32, -52), (44, -44), (52, -6), (90, 0), (98, 14), (98, 42)), fill=30); d.polygon(P((-50, -6), (-40, -40), (-6, -42), (-6, -8)), fill=150); d.polygon(P((2, -8), (2, -42), (34, -42), (42, -8)), fill=134)
    for x in (-52, 64): d.ellipse(P((x - 22, 18), (x + 22, 62)), fill=16); d.ellipse(P((x - 11, 29), (x + 11, 51)), fill=120); d.arc(P((x - 30, 6), (x + 30, 62)), 180, 360, fill=66, width=7)
    d.ellipse(P((92, 4), (106, 18)), fill=214); [d.ellipse(P((x, y), (x + 4, y + 4)), fill=230) for x, y in ((-30, 10), (-18, 16), (-8, 6), (12, 14), (24, 8))]
    return halftone(i.filter(ImageFilter.GaussianBlur(1.6)).point(lambda p: min(255, int(70 + p * .85))), 5)
STORY = ['Officers of three counties searched the river bottoms until past midnight for the pair who walked into the bank at noon Tuesday and left four minutes later with a sum the cashier put at two thousand dollars.', 'No shot was fired. "They were very polite about it," said Mrs. Opal Dunn, who had come in to deposit egg money and was allowed to keep it.', 'The automobile, a late model Ford with yellow wheels, was found abandoned on the Commerce road with the engine warm and the tank dry.', 'Sheriff Kern asked citizens who saw the machine to telephone his office at once and on no account to approach it.', 'Merchants on the square have subscribed forty dollars toward a night watchman and two repeating shotguns.', 'A filling station man near the bridge told deputies that a young woman bought two cold drinks, paid for them, and asked the shortest way to nowhere in particular.', 'Highway men will watch the state line. Residents are advised to lock their cars and take their keys to bed.']
FILL = ['Cotton closed four points lower on heavy selling. Spot sales were light and mills bought only for the week.', 'The county relief office will issue flour Thursday morning. Applicants must bring their own sacks.', 'Fair and warmer, with dust in the western counties. Winds fresh from the southwest by evening.', 'The Methodist ladies will serve supper Saturday. Chicken, two vegetables and pie, twenty-five cents.', 'Strayed from the Yoder place, one red mule, blind on the left side. Reward.', 'Work on the viaduct will start again Monday, the commissioners said, if the money comes.', 'Three wells came in north of Kilgore this week and one burned. No man was lost.']
def newspaper(name='newspaper', W=2300, H=3000):
    """Front page above the fold and below; the whole broadsheet page."""
    i = Image.new('RGB', (W, H), (255, 255, 255)); d = ImageDraw.Draw(i); ink = (26, 22, 20); r = random.Random(7)
    fit(d, (150, 70, W - 150, 250), 'The Dallas Dispatch', SERB, ink, img=i); d.line([(60, 285), (W - 60, 285)], fill=ink, width=6); d.line([(60, 345), (W - 60, 345)], fill=ink, width=3)
    d.text((80, 294), 'VOL. XLVI.  No. 118', ink, ft(SERB, 34)); d.text((W / 2 - 330, 294), 'DALLAS, TEXAS, WEDNESDAY, MAY 17, 1933', ink, ft(SERB, 34)); d.text((W - 340, 294), 'PRICE 3 CENTS', ink, ft(SERB, 34))
    fit(d, (70, 375, W - 70, 610), 'BANDIT PAIR ROBS BANK AT NOON', CAL, ink, img=i); fit(d, (180, 640, W - 180, 720), 'Three Counties Hunt Yellow-Wheeled Ford; Cashier Unhurt', SERB, ink, img=i); d.line([(60, 750), (W - 60, 750)], fill=ink, width=3)
    n = 7; cw = (W - 120) / n; f = ft(SER, 27); hd = ft(SERB, 48); ph = (60 + 2 * cw + 8, 790, 60 + 5 * cw - 8, 1560)
    pic = road_photo(int(ph[2] - ph[0]), int(ph[3] - ph[1])); i.paste(pic, (int(ph[0]), 790)); d.rectangle(ph, outline=ink, width=3); d.text((ph[0], 1570), 'WHERE THE TRAIL ENDED. The abandoned car as deputies found it.', ink, ft(SERI, 32))
    heads = ['Posse Combs River Bottoms', 'Dust Shuts Schools', 'Cotton Lower Again', 'Relief Flour Thursday', 'Kilgore Wells Come In', 'Mayor Talks of Economy', 'Viaduct Money Short', 'Ranger Joins the Hunt', 'Bank Will Open Today', 'Two Held at Denison', 'Rail Men Vote Friday', 'Court Hears Water Suit']
    bag = []
    for c in range(n):
        x = 60 + c * cw; y = 790 if c < 2 or c > 4 else 1625
        if c: d.line([(x, y), (x, H - 70)], fill=ink, width=2)
        while y < H - 110:
            if not bag: bag = r.sample(heads, len(heads))
            for t in wrapt(d, bag.pop(), hd, cw - 30)[:3]: d.text((x + cw / 2, y), t, ink, hd, anchor='ma'); y += 50
            d.line([(x + cw * .35, y + 12), (x + cw * .65, y + 12)], fill=ink, width=2); y += 26
            for p in r.sample(STORY, 3) + r.sample(FILL, 2):
                for t in wrapt(d, '   ' + p, f, cw - 26):
                    if y > H - 100: break
                    ws = t.split(' ');
                    d.text((x + 13, y), t, ink, f); y += 30
            y += 24
    return save(age(i, 8, .22, (226, 216, 190), .1), name)
