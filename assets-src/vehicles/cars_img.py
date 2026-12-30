"""Pictures used on the cars, all drawn here: instruments, plates, badges, tyre lettering, door signs. Plain invented lettering, no brand marks."""
import os, math, numpy as np
from PIL import Image, ImageDraw, ImageFilter
from cars_mat import font, TMP
def save(im, n): f = os.path.join(TMP, n + '.png'); im.save(f); return f
def dial(d, x, y, r, n, top, step, face=(218, 206, 172), ink=(28, 24, 20), label='', val=.12, a0=140, a1=400, fs=.17):
    d.ellipse((x - r * 1.08, y - r * 1.08, x + r * 1.08, y + r * 1.08), fill=(70, 66, 60)); d.ellipse((x - r, y - r, x + r, y + r), fill=face)
    for i in range(n * step + 1):
        a = math.radians(a0 + (a1 - a0) * i / (n * step)); big = i % step == 0; l = .80 if big else .87; d.line((x + math.cos(a) * r * .94, y + math.sin(a) * r * .94, x + math.cos(a) * r * l, y + math.sin(a) * r * l), fill=ink, width=max(2, int(r * (.025 if big else .012))))
        if big and top: d.text((x + math.cos(a) * r * .64, y + math.sin(a) * r * .64), str(int(top * i / (n * step))), font=font('narrow', r * fs), fill=ink, anchor='mm')
    if label: d.text((x, y + r * .36), label, font=font('narrow', r * .13), fill=ink, anchor='mm')
    a = math.radians(a0 + (a1 - a0) * val); d.line((x - math.cos(a) * r * .18, y - math.sin(a) * r * .18, x + math.cos(a) * r * .80, y + math.sin(a) * r * .80), fill=(120, 24, 14), width=max(3, int(r * .035))); d.ellipse((x - r * .08, y - r * .08, x + r * .08, y + r * .08), fill=(60, 54, 46))
def dash(n, style, w, h):
    W = 1500; H = int(W * h / w); r = np.random.default_rng(4); X, Y = np.meshgrid(np.arange(W), np.arange(H))
    if style == 'turned': p = 46; x, y = (X % p) / p - .5, (Y % p) / p - .5; a = np.arctan2(y, x); q = 132 + 46 * np.sin(a * 2 + np.hypot(x, y) * 7) + r.normal(0, 5, X.shape); im = np.stack([q * 1.0, q * .97, q * .90], 2)
    elif style == 'wood': q = np.sin(Y * .05 + 3 * np.sin(X * .004) + 2 * np.sin(X * .0013 + Y * .01)) * .5 + .5; im = np.stack([92 + 50 * q, 52 + 30 * q, 26 + 16 * q], 2) + r.normal(0, 4, X.shape)[..., None]
    else: im = np.ones((H, W, 3)) * A3(style) + r.normal(0, 2, X.shape)[..., None]
    im = Image.fromarray(np.clip(im, 0, 255).astype('u1')); d = ImageDraw.Draw(im); return im, d, W, H
def A3(c): return np.array([c >> 16 & 255, c >> 8 & 255, c & 255])
def images(name, sp, c):
    o = {}; I = sp['cabin']; gx, gz, gw, gh, gr = I.get('gauge', (.0, .0, .155, .062, .06)); im, d, W, H = dash(name, I.get('panel', 'turned'), gw * 2, gh * 2); k = I.get('dials', 'three'); y = H / 2
    if k == 'three': dial(d, W * .5, y, H * .40, 9, 90, 5, label='MILES PER HOUR'); d.rectangle((W * .5 - H * .13, y + H * .08 - 60, W * .5 + H * .13, y + H * .08 - 22), fill=(20, 18, 16)); d.text((W * .5, y + H * .08 - 41), '14 372', font=font('narrow', H * .06), fill=(220, 210, 190), anchor='mm'); dial(d, W * .20, y, H * .27, 2, 0, 5, label='AMPERES', val=.52, a0=200, a1=340); dial(d, W * .80, y, H * .27, 4, 0, 2, label='GASOLINE', val=.62, a0=200, a1=340)
    elif k == 'two': dial(d, W * .30, y, H * .42, 9, 90, 5, label='MILES'); dial(d, W * .70, y, H * .42, 4, 0, 4, label='FUEL  AMP  OIL', val=.6, a0=200, a1=340)
    elif k == 'five': dial(d, W * .33, y, H * .42, 10, 100, 5, label='MILES'); dial(d, W * .67, y, H * .42, 12, 12, 5, label='', a0=-90, a1=270, val=.4); [dial(d, W * q, y, H * .24, 2, 0, 4, label=l, a0=200, a1=340, val=v) for q, l, v in ((.09, 'OIL', .6), (.5, 'FUEL', .5), (.91, 'TEMP', .4))]
    elif k == 'four': [dial(d, W * q, y, H * rr, n_, t, 4, label=l, val=v, a0=a, a1=b) for q, rr, n_, t, l, v, a, b in ((.14, .30, 2, 0, 'OIL', .55, 200, 340), (.40, .42, 8, 80, 'MILES', .1, 140, 400), (.68, .30, 2, 0, 'AMPS', .5, 200, 340), (.89, .30, 4, 0, 'GAS', .7, 200, 340))]
    elif k == 'one': d.rounded_rectangle((W * .06, H * .1, W * .94, H * .9), 60, outline=(40, 36, 30), width=8); dial(d, W * .5, y, H * .36, 2, 0, 5, label='AMPERES', val=.5, a0=200, a1=340); [d.ellipse((W * q - 34, y - 34, W * q + 34, y + 34), fill=(60, 52, 40)) for q in (.2, .8)]
    o['dash'] = (save(im, name + '_dash'),)
    # tyre sidewall: raised lettering, mapped over the whole circumference and section
    L, V = c.tyre_len; W = 4096; H = int(W * V / L); im = Image.new('L', (W, H)); d = ImageDraw.Draw(im); wall = V * .175; hh = .024 / V * H
    for side in (0, 1):
        t = Image.new('L', (W, int(hh * 1.4))); q = ImageDraw.Draw(t); txt = sp.get('tyretext', 'LONE STAR  BALLOON'); f = font('sans', hh * 1.05)
        for i in range(2): q.text((W * (.25 + .5 * i), hh * .7), txt, font=f, fill=255, anchor='mm'); q.text((W * (.0 + .5 * i) + (W * .0 if i else 0) + W * .02, hh * .7), sp.get('tyresize', '5.25-18') + '  4 PLY', font=font('narrow', hh * .7), fill=230, anchor='lm')
        yy = wall / V * H; t = t if side == 0 else t.transpose(Image.ROTATE_180)
        im.paste(t.transpose(Image.FLIP_LEFT_RIGHT) if side in sp.get('tyreflip', ()) else t, (0, int((yy if side == 0 else H - yy) - hh * .7)))
    o['tyre'] = (save(im.filter(ImageFilter.GaussianBlur(1.2)), name + '_tyre'), L, V)
    def disc(n, bg, fn, s=512): im = Image.new('RGB', (s, s), bg); fn(ImageDraw.Draw(im), s); o[n] = (save(im, f'{name}_{n}'),)
    b = sp.get('marks', {}); word = lambda t, f, sz, fg, ring=None: (lambda d, s: ([d.ellipse((s * .05, s * .05, s * .95, s * .95), outline=ring, width=int(s * .035))] if ring else [], [d.text((s / 2, s * (.5 + (i - (len(t) - 1) / 2) * .30)), w, font=font(f, s * sz), fill=fg, anchor='mm') for i, w in enumerate(t)]))
    disc('badge', b.get('badge_bg', (24, 34, 66)), word(b.get('badge', ['V8']), b.get('font', 'ital'), b.get('size', .42), (214, 208, 192), (200, 196, 182))); disc('emblem', (34, 34, 36), word(b.get('emblem', ['V', '8']), 'sans', .40, (222, 218, 206), (200, 196, 182))); disc('capbadge', (150, 150, 148), word(b.get('cap', ['V8']), 'sans', .55, (30, 30, 32)))
    def tg(d, s): d.ellipse((0, 0, s, s), fill=(226, 218, 192)); d.rectangle((s * .46, s * .2, s * .54, s * .8), fill=(250, 248, 240), outline=(40, 36, 30)); d.rectangle((s * .48, s * .5, s * .52, s * .8), fill=(170, 20, 12)); d.text((s / 2, s * .12), 'HOT', font=font('narrow', s * .09), fill=(40, 30, 24), anchor='mm')
    disc('tempgauge', (226, 218, 192), tg)
    # licence plate, 1933 style
    pl = sp['plate']; im = Image.new('RGB', (1024, 440), pl.get('bg', (28, 32, 44))); d = ImageDraw.Draw(im); fg = pl.get('fg', (224, 214, 184)); d.rounded_rectangle((16, 16, 1008, 424), 36, outline=fg, width=10); d.text((512, 180), pl['no'], font=font('narrow', 250), fill=fg, anchor='mm'); d.text((512, 372), pl['state'], font=font('narrow', 74), fill=fg, anchor='mm'); [d.ellipse((x - 14, 44, x + 14, 72), fill=(20, 18, 16)) for x in (195, 829)]
    a = np.asarray(im, float); r = np.random.default_rng(abs(hash(pl['no'])) % 1000); n = np.asarray(Image.fromarray((r.random((22, 50)) * 255).astype('u1')).resize((1024, 440), Image.BICUBIC), float) / 255; n2 = np.asarray(Image.fromarray((r.random((150, 340)) * 255).astype('u1')).resize((1024, 440), Image.BICUBIC), float) / 255; a = a * (.75 + .3 * n[..., None]); k = np.clip((n * .6 + n2 * .5 - .78) * 6, 0, 1)[..., None]; a = a * (1 - k) + np.array([88, 52, 34]) * k; du = np.clip((np.arange(440) / 440)[:, None] * .45 + n * .3 - .15, 0, .5)[..., None]; a = a * (1 - du) + np.array([150, 126, 98]) * du; o['plate'] = save(Image.fromarray(np.clip(a, 0, 255).astype('u1')), name + '_plate')
    if sp.get('doorsign'):
        q = sp['doorsign']; im = Image.new('RGBA', (1024, int(1024 * (q['v'][1] - q['v'][0]) / (q['u'][1] - q['u'][0]))), (0, 0, 0, 0)); q['draw'](ImageDraw.Draw(im), im.size, font); o['door'] = (save(im, name + '_door'), *q['u'], *q['v'])
    return o
