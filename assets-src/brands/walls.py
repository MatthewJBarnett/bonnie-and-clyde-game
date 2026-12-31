"""What hangs on walls indoors: the records "wall" of brands.json (words: src/content/brands/walls.js). Units are centimetres.
python assets-src/brands/walls.py [id ..]     all: two pages, print/walls_01.jpg (Grapevine) and walls_02.jpg (the rest), entries in print/print.json. With ids: single pictures to <OUT>/print/try_<id>.jpg
Photographs are our own renders of townspeople and houses (docs/unreal/shots/art, .tmp/postcards), printed like the time. BC_BRANDS_OUT: another folder than SourceArt/brands of this checkout."""
import sys, os, json
import print_kit as PK
if os.environ.get('BC_BRANDS_OUT'): PK.OUT = os.environ['BC_BRANDS_OUT']
from print import *
from PIL import ImageOps, ImageFilter
SHOTS = PK.ROOT + '/docs/unreal/shots/art/'; W_ = [r for r in DATA.values() if r['record'] == 'wall']
F_ = dict(LET, hand='hand', script='script', spencerian='spencerian', typewriter='typewriter', chalk='chalk'); BODY = dict(hand='hand', chalk='chalk', typewriter='typewriter', spencerian='ink', script='old2', gothic='mill', condensed='mill', stencil='mill', showcard='card', deco='mill', roman='old2', egyptian='old2', blackletter='old2')
P_ = dict(card='#efe6cf', coated='#f2ead6', enamel='#eee9dc', photo='#d8ccb0', blackboard='#24302b', ruled='#ece6d2', cloth='#e2d3ab', kraft='#b98f5e', newsprint='#ddd0b0', parchment='#ecdcb4')
# ------------------------------------------------ photographs
def shot(n, b=None): im = Image.open(SHOTS + n + '.jpg').convert('RGB'); return im.crop(b) if b else im
def figure(i):
    """One of twelve people of people_lineup_1, cut out of the grey studio."""
    im = shot('people_lineup_1', (225 * i + 4, 292, 225 * i + 221, 712)); a = np.asarray(im).astype('f4'); bg = np.median(a[:, :10], 1)[:, None]; d = np.abs(a - bg).max(-1); m = Image.fromarray((np.clip((d - 9) / 12, 0, 1) * 255).astype('u1')).filter(ImageFilter.MaxFilter(5)).filter(ImageFilter.MinFilter(5)); q = np.asarray(m).copy(); y = np.arange(q.shape[0])
    q[402:] = 0; o = im.convert('RGBA'); o.putalpha(Image.fromarray(q).filter(ImageFilter.GaussianBlur(.7))); return o.crop(o.getbbox())
def bust_of(i): return shot('people_lineup_1', (225 * i + 6, 6, 225 * i + 219, 276))
def group(ids, w, h, bg=None, size=.62, foot=.93, gap=.8, big=None):
    o = (bg.resize((w, h)) if bg else Image.fromarray(np.repeat(np.linspace(150, 200, h)[:, None, None], w, 1).repeat(3, 2).astype('u1'))).convert('RGBA'); n = len(ids); step = min(w / (n + .2), h * size * .5 * gap)
    for j, i in enumerate(ids): f = figure(i); k = h * size * (big or {}).get(j, 1.) / f.height; f = f.resize((max(1, int(f.width * k)), max(1, int(f.height * k))), Image.LANCZOS); o.alpha_composite(f, (int(max(0, min(w - f.width, w / 2 + (j - (n - 1) / 2) * step - f.width / 2))), int(max(0, h * foot - f.height + (j % 2) * h * .02))))
    return o.convert('RGB')
def raw(n, b): f = os.path.join(PK.ROOT, '.tmp/postcards', f'postcard_{n}.jpg'); im = Image.open(f).convert('RGB'); w, h = im.size; return im.crop([int(v * q) for v, q in zip(b, (w, h, w, h))])
def old(im, s, tone=(1.0, .90, .72)):
    """Grey, soft, yellowed: a print that has hung in the sun."""
    a = np.asarray(ImageOps.autocontrast(im.convert('L'), cutoff=1)).astype('f4') / 255; h, w = a.shape; a = np.asarray(Image.fromarray((a * 255).astype('u1')).filter(ImageFilter.GaussianBlur(max(.4, w / 900)))).astype('f4') / 255; y, x = np.mgrid[:h, :w]; v = np.hypot((x / w - .5), (y / h - .5)); a = .10 + .80 * a ** 1.1 + .02 * noise(h, w, 2, seed(s)); a = a + (.62 - a) * np.clip((v - .42) * 1.6, 0, .6)
    return Image.fromarray((np.clip(a[..., None] * np.array(tone) + np.array([.05, .03, 0]), 0, 1) * 255).astype('u1'))
def photo(c, im, x, y, w, h, s): k = max(1, int(w * c.k)); im = ImageOps.fit(im, (k, max(1, int(h * c.k))), Image.LANCZOS); c.put(old(im, s), x, y, w)
def oval(c, im, x, y, w, h, s):
    k = int(w * c.k); im = old(ImageOps.fit(im, (k, int(h * c.k)), Image.LANCZOS), s).convert('RGBA'); m = Image.new('L', im.size, 0); ImageDraw_(m).ellipse([1, 1, im.width - 2, im.height - 2], fill=255); im.putalpha(m); c.put(im, x, y, w); c.line(ell(x + w / 2, y + h / 2, w / 2, h / 2), 'tobacco', .25)
def ImageDraw_(m): from PIL import ImageDraw; return ImageDraw.Draw(m)
BANK = lambda: raw('dallas', (.80, .40, 1, .75)); PORCH = lambda: raw('boise_city', (.18, .30, .72, .75)); DEPOT = lambda: raw('depot', (.02, .42, .98, .95))
PHOTO = {'gv_bank_founders': lambda w, h: group([10, 0, 8], w, h, BANK(), .70), 'gv_depot_first': lambda w, h: group([5, 7, 1, 11, 6, 0, 4, 9, 8, 2], w, h, DEPOT(), .36, .97, .95), 'gv_home_uncle': None, 'jail_softball': lambda w, h: group([2, 7, 5, 0, 7, 2, 11, 5, 7], w, h, None, .66, .95, .62), 'cafe_catfish': None,
         'home_wedding': lambda w, h: group([4, 10], w, h, None, .86, .97, .8), 'home_war': lambda w, h: bust_of(2), 'home_cousins': lambda w, h: group([0, 6, 5, 1, 9, 8, 3, 4, 11, 7, 10, 2], w, h, PORCH(), .44, .95, .7)}
# ------------------------------------------------ drawings: each fills a field of 100 x h units
def grapes(c, x, y, k): [c.shape(ell(x + a * k, y + b * k, 3.1 * k), 'plum', '#2a1228', 'rose', b=.5 * k, d=(-.8 * k, -.8 * k)) for a, b in ((-6, 0), (0, 0), (6, 0), (-3, 5), (3, 5), (0, 10), (-9, -4), (9, -4), (-3, -4), (3, -4))]; c.shape(limb(f'{x},{y - 6 * k} {x + 2 * k},{y - 12 * k}', [1.4 * k, 1 * k]), 'tobacco'); c.shape(f'{x + 2 * k},{y - 9 * k}! {x + 9 * k},{y - 15 * k} {x + 15 * k},{y - 9 * k} {x + 8 * k},{y - 6 * k}', 'bottle', 'soot', b=.5)
def seal(c, x, y, r, col='oxblood', rib=True):
    if rib: [c.shape(poly(f'{x + s * r * .25},{y}! {x + s * r * .95},{y + r * 1.9}! {x + s * r * .45},{y + r * 1.7}! {x + s * r * .1},{y + r * 2.}!'), 'navy' if s > 0 else 'oxblood', 'soot', b=.3) for s in (-1, 1)]
    c.shape(star(x, y, r, r * .9, 26), col, dk(col, .4), lt(col, .3), b=.4, d=(-.5, -.5)); c.line(ell(x, y, r * .7), lt(col, .4), .25); c.fill(star(x, y, r * .45, r * .18, 5), lt(col, .4))
def horizon(c, h, sky=('sky', 'cream'), land='sage'): c.grad(box(0, 0, 100, h), list(sky), 0, h * .7); c.fill(sp(f'0,{h * .62}! 25,{h * .56} 60,{h * .64} 100,{h * .57}! 100,{h}! 0,{h}!'), land)
def face_(c, x, y, k, **o): bust(c, x, y + 4 * k, k, o.pop('coat', 'slate'), o.pop('shirt', 'white'), o.pop('tie', 'vermilion'), kind=o.pop('kind', 'suit')); head(c, x, y, k, **o)
def fish(c, x, y, k, col='slate'): c.shape(f'{x - 30 * k},{y} {x - 18 * k},{y - 9 * k} {x + 8 * k},{y - 7 * k} {x + 26 * k},{y - 1 * k} {x + 36 * k},{y - 9 * k}! {x + 34 * k},{y + 1 * k} {x + 37 * k},{y + 9 * k}! {x + 26 * k},{y + 2 * k} {x + 6 * k},{y + 8 * k} {x - 18 * k},{y + 9 * k}', col, dk(col), 'tin', b=1.4 * k); c.fill(ell(x - 21 * k, y - 3 * k, 1.5 * k), 'white'); c.fill(ell(x - 21 * k, y - 3 * k, .7 * k), 'soot'); [c.line(f'{x - 28 * k},{y + q * k} {x - 36 * k},{y + (q + 5) * k} {x - 38 * k},{y + (q + 12) * k}', col, .7 * k) for q in (0, 4)]
def swan(c, x, y, k, fx=1): c.shape(f'{x - 14 * k * fx},{y} {x - 4 * k * fx},{y - 9 * k} {x + 10 * k * fx},{y - 7 * k} {x + 18 * k * fx},{y - 12 * k}! {x + 14 * k * fx},{y} {x},{y + 4 * k}', 'white', 'tin', b=1); c.line(f'{x - 11 * k * fx},{y - 2 * k} {x - 19 * k * fx},{y - 10 * k} {x - 13 * k * fx},{y - 19 * k} {x - 17 * k * fx},{y - 24 * k}', 'white', 2.6 * k); c.fill(poly(f'{x - 18 * k * fx},{y - 26 * k}! {x - 25 * k * fx},{y - 22 * k}! {x - 17 * k * fx},{y - 22 * k}!'), 'orange')
def bones(c, h):
    x = 50; k = h / 150; b = 'cream'; J = lambda a, w=3.: c.line(' '.join(f'{x + (p - 50) * k},{q * k}' for p, q in a), b, w * k); c.fill(box(0, 0, 100, h), '#2a2a2c'); c.fill(ell(x, 15 * k, 9 * k, 11 * k), b); [c.fill(ell(x + s * 3.6 * k, 14 * k, 2.4 * k, 2.8 * k), '#2a2a2c') for s in (-1, 1)]; c.fill(poly(f'{x},{17 * k}! {x - 1.4 * k},{20 * k}! {x + 1.4 * k},{20 * k}!'), '#2a2a2c'); [c.line(f'{x + q * 1.6 * k},{22 * k}! {x + q * 1.6 * k},{25 * k}!', '#2a2a2c', .4 * k) for q in (-2, -1, 0, 1, 2)]
    J([(50, 27), (50, 74)], 3.4); [J([(50, 35 + i * 5), (50 + s * (13 - i * .8), 36 + i * 5), (50 + s * (12 - i), 41 + i * 5), (52 * 1. if s > 0 else 48, 42 + i * 5)], 1.5) for i in range(6) for s in (-1, 1)]; J([(35, 32), (65, 32)], 3); c.fill(sp(' '.join(f'{x + (p - 50) * k},{q * k}' for p, q in ((38, 72), (50, 77), (62, 72), (60, 84), (50, 88), (40, 84)))), b); [J([(50 + s * 15, 32), (50 + s * 19, 53), (50 + s * 9, 68)], 2.8) or J([(50 + s * 7, 84), (50 + s * 9, 112), (50 + s * 8, 140), (50 + s * 14, 143)], 3.4) for s in (-1, 1)]
def rails(c, x0, y0, x1, y1, n=22, w=6):
    [c.line(f'{x0 + (x1 - x0) * t},{y0 + (y1 - y0) * t - w * (1 - t) * .0}! {x0 + (x1 - x0) * t + .01},{y0 + (y1 - y0) * t}!', 'tobacco', .1) for t in (0, 1)]
    for t in np.linspace(0, 1, n): t = 1 - (1 - t) ** 2.4; q = w * (1 - t) + .15; X, Y = x0 + (x1 - x0) * t, y0 + (y1 - y0) * t; c.line(f'{X - q * 1.3},{Y}! {X + q * 1.3},{Y}!', 'tobacco', max(.12, q * .16))
    [c.line(f'{x0 + s * w},{y0}! {x1 + s * .15},{y1}!', 'slate', .5) for s in (-1, 1)]
def outline_map(c, h, rail='oxblood', n=9, dots=False, sd=1):
    q = np.random.default_rng(sd); L = sp(f'8,{h * .2} 30,{h * .12} 62,{h * .16} 92,{h * .1} 95,{h * .5} 84,{h * .82} 58,{h * .9} 40,{h * .78} 14,{h * .7}'); c.fill(L, '#d9c48c'); c.line(L, 'tobacco', .5, closed=True); c.clip(L); P = [(q.uniform(12, 90), q.uniform(h * .18, h * .82)) for _ in range(n)]; [c.line(f'{q.uniform(0, 100)},0 {q.uniform(20, 80)},{h * .5} {q.uniform(0, 100)},{h}', 'teal', .35, a=.7) for _ in range(3)]
    for i, p in enumerate(P):
        for o in sorted(P, key=lambda r: (r[0] - p[0]) ** 2 + (r[1] - p[1]) ** 2)[1:3]: c.line(f'{p[0]},{p[1]} {(p[0] + o[0]) / 2 + q.uniform(-3, 3)},{(p[1] + o[1]) / 2 + q.uniform(-2, 2)} {o[0]},{o[1]}', rail, .5, dash=[1.2, 1.1] if dots and i > 1 else None)
    c.un(); [c.fill(ell(*p, .9), 'soot') for p in P]
def street_map(c, h):
    c.line(f'50,{h * .04}! 50,{h * .96}!', 'ochre', 6); c.line(f'4,{h * .62}! 96,{h * .62}!', 'ochre', 4); c.line(f'4,{h * .9} 40,{h * .82} 96,{h * .88}', 'soot', .8); q = np.random.default_rng(2)
    for y in np.arange(h * .06, h * .95, h * .085):
        for s in (-1, 1):
            if abs(y - h * .6) > h * .06 and not (s < 0 and h * .2 < y < h * .5): c.fill(box(50 + s * 9 - 3.5, y, 7, h * .06), 'salmon' if q.random() < .5 else 'sage'); c.line(box(50 + s * 9 - 3.5, y, 7, h * .06), 'soot', .15)
    c.shape(box(12, h * .2, 33, h * .3), 'brick', 'oxblood', b=1); c.txt('BANK', 28.5, h * .35, 26, h * .12, 'roman', 'cream'); c.txt('Main Street', 62, h * .52, 20, 3, 'old2', 'soot', align='l'); c.txt('Depot', 80, h * .8, 14, 3, 'old2', 'soot'); c.line(f'76,{h * .3} 66,{h * .26} 58,{h * .34}', '#3a3a4a', .5); c.txt('You are here', 78, h * .27, 20, 3.4, 'hand', '#3a3a4a')
def eyes(c, h):
    y = 6
    for i, t in enumerate(('E', 'F P', 'T O Z', 'L P E D', 'P E C F D', 'E D F C Z P', 'F E L O P Z D')): k = 13 * .66 ** i + 1.2; c.txt(t, 50, y + k / 2, 0, k, 'slab', 'soot', track=.12); y += k * 1.5
    c.fill(box(20, y - 1, 60, .8), 'vermilion')
def lines_(c, h, n=26): q = np.random.default_rng(6); [c.line(f'8,{y} {q.uniform(40, 60)},{y}', '#3a3640', .55, dash=[q.uniform(2, 4), .8]) or c.line(f'74,{y}! 92,{y}!', '#3a3640', .55, dash=[2.2, .5]) for y in np.linspace(3, h - 3, n)]
def headset(c, h, styles): [head(c, 16 + i * 23, h * .55, .30, **o) for i, o in enumerate(styles)]
def hill(c, h): horizon(c, h); c.shape(box(62, h * .30, 20, h * .32), 'cream', 'dust'); c.shape(poly(f'58,{h * .31}! 72,{h * .12}! 86,{h * .31}!'), 'brick', 'oxblood'); c.line(ell(62, h * .52, 9), 'tobacco', 1.4); [c.line(f'62,{h * .52}! {62 + 9 * math.cos(a)},{h * .52 + 9 * math.sin(a)}!', 'tobacco', .8) for a in np.arange(0, 6.28, .785)]; c.fill(sp(f'60,{h * .62} 40,{h * .72} 52,{h * .86} 20,{h}! 52,{h}! 70,{h * .84} 58,{h * .74} 66,{h * .63}'), 'sky'); [c.shape(ell(x, h * y, 2.2, 1.3), 'white', 'tin') and c.fill(ell(x - 2, h * y - 1.4, .9), 'white') for x, y in ((20, .8), (28, .74), (36, .84), (14, .9), (44, .93), (50, .8), (76, .8), (84, .88), (70, .93), (90, .76), (58, .9))]
def stag(c, x, y, k, col='tobacco', tongue=False):
    c.shape(f'{x - 12 * k},{y - 8 * k} {x + 10 * k},{y - 9 * k} {x + 16 * k},{y} {x + 10 * k},{y + 5 * k} {x - 10 * k},{y + 5 * k}', col, dk(col), b=1); [c.shape(limb(f'{x + a * k},{y} {x + a * k},{y + 20 * k}', [3 * k, 1.4 * k]), col) for a in (-9, -5, 9, 13)]; c.shape(limb(f'{x - 10 * k},{y - 4 * k} {x - 16 * k},{y - 18 * k}', [8 * k, 5 * k]), col); c.shape(ell(x - 18 * k, y - 21 * k, 5 * k, 3.4 * k), col, dk(col)); c.fill(ell(x - 18 * k, y - 22 * k, .7 * k), 'soot')
    [c.line(f'{x - 15 * k},{y - 23 * k} {x + (s * 7 - 14) * k},{y - 32 * k} {x + (s * 5 - 14) * k},{y - 40 * k}', 'ochre', 1.1 * k) or c.line(f'{x + (s * 6 - 14) * k},{y - 31 * k} {x + (s * 11 - 14) * k},{y - 36 * k}', 'ochre', .9 * k) for s in (-1, 1)]; tongue and c.shape(ell(x - 23.5 * k, y - 19 * k, 2.6 * k, 1.1 * k), 'vermilion')
def stitch(c, kind):
    G = 'oxblood'
    if kind == 'house': c.fill(box(36, 8, 28, 20), 'brick'); c.fill(poly('32,9! 50,-4! 68,9!'), G); c.fill(box(46, 16, 8, 12), 'cream'); [c.fill(box(x, 18, 3, 10), 'tobacco') or c.fill(ell(x + 1.5, 12, 8, 9), 'bottle') for x in (18, 78)]; [c.fill(poly(f'{x},24! {x + 3},24! {x + 3},27! {x + 6},28! {x + 6},30! {x},30!'), 'chocolate') for x in (54, 61)]
    if kind == 'plates': [c.line(ell(66, 28 - i * 2, 13 - i % 3, 1.6), 'cobalt', .7) for i in range(15)]; c.fill(ell(32, 4, 5), 'skin'); c.fill(poly('26,9! 38,9! 44,30! 20,30!'), G); c.fill(box(28, 12, 8, 16), 'cream')
    if kind == 'bird': c.fill('38,16 46,8 58,10 64,16 56,24 44,24', 'cobalt'); c.fill(ell(38, 11, 5), 'cobalt'); c.fill(poly('33,11! 27,13! 34,14!'), 'orange'); [c.line(f'{x},23! {x},30!', 'orange', 1) for x in (46, 51, 56)]
def crowd_rings(c, h, n, faces): [oval(c, bust_of(i), 6 + (j % 3) * 31, 2 + (j // 3) * (h / 3), 26, h / 3 - 5, f'j{j}') for j, i in enumerate(faces[:n])]
ART = {
 'gv_bank_rates': lambda c, h: grapes(c, 50, h * .55, h / 32), 'gv_bank_calendar': lambda c, h: (horizon(c, h, ('mustard', 'cream'), 'ochre'), dog_at(c, 40, h * .52, h / 150, 'tobacco'), c.shape(box(64, h * .62, 26, h * .24), 'ochre', 'tobacco', b=1), c.txt('NAILS', 77, h * .74, 20, 5, 'stencil', 'soot')),
 'gv_bank_map': street_map, 'gv_bank_paint': lambda c, h: (c.shape(ell(50, h / 2, h * .46), 'tin', 'slate', 'white', b=2), c.line(ell(50, h / 2, h * .36), 'slate', 1.4), c.shape(ell(50, h / 2, h * .10), 'slate', 'soot', 'tin'), [c.line(f'50,{h / 2}! {50 + h * .26 * math.cos(a)},{h / 2 + h * .26 * math.sin(a)}!', 'soot', 2) for a in np.arange(0, 6.28, 1.0472)], [c.fill(ell(50 + h * .41 * math.cos(a), h / 2 + h * .41 * math.sin(a), 1.3), 'soot') for a in np.arange(0, 6.28, .5236)]),
 'gv_store_flour': lambda c, h: (horizon(c, h, ('sky', 'cream'), 'mustard'), face_(c, 50, h * .48, h / 170, hair='tobacco', brow=6, mouth='o', coat='cobalt', kind='overall' if 0 else 'suit'), wheat(c, 0, 100, h, h * .5, 90)), 'gv_store_license': lambda c, h: seal(c, 50, h * .35, h * .28), 'gv_barber_license': lambda c, h: seal(c, 50, h * .35, h * .28), 'bank_manager': lambda c, h: (seal(c, 22, h * .35, h * .26), seal(c, 78, h * .35, h * .26, 'navy')), 'doc_diploma': lambda c, h: (seal(c, 74, h * .35, h * .28, 'gilt'), c.line(f'26,2! 26,{h - 2}!', 'tobacco', 1.4), c.line(f'26,{h * .9} 34,{h * .74} 18,{h * .58} 34,{h * .42} 20,{h * .26} 29,{h * .14}', 'bottle', 2)),
 'gv_depot_map': lambda c, h: outline_map(c, h, 'oxblood', 13, True), 'gas_map': lambda c, h: (outline_map(c, h, 'vermilion', 18, sd=4), c.soft(ell(47, h * .5, 5), 'cream', 2, .9)), 'depot_union_map': lambda c, h: outline_map(c, h, 'vermilion', 26, sd=7), 'gv_jail_key': lambda c, h: c.fill(ell(50, h * .5, 1.4), 'soot'),
 'gv_cafe_movie': lambda c, h: (c.grad(box(0, 0, 100, h), ['navy', 'orange']), c.shape(ell(50, h * .78, 34, h * .36), 'chocolate', 'soot', 'tobacco', b=4), c.shape(ell(50, h * .30, 19, 17), 'chocolate', 'soot', 'tobacco', b=3), c.fill(ell(50, h * .34, 13, 11), 'dust'), [c.fill(ell(50 + s * 5, h * .30, 2.6), 'white') and c.fill(ell(50 + s * 5, h * .30, 1.2), 'soot') for s in (-1, 1)], c.line(f'44,{h * .40} 50,{h * .38} 56,{h * .40}', 'soot', 1), c.shape(box(28, h * .60, 44, 10), 'vermilion', 'oxblood', b=1), [c.fill(ell(x, h * .60 + 11, 2.6), 'soot') for x in (33, 41, 59, 67)], [c.fill(box(x, h * .60 + 2, 5, 4), 'lemon') for x in (32, 41, 50, 59)]),
 'gv_gas_prices': lambda c, h: (at_(c, 32, h * .5, h / 130, lambda d: mule_rear(d, 'cream')), at_(c, 74, h * .62, h / 230, lambda d: car(d, 'oxblood'))), 'gv_feed_calendar': lambda c, h: (c.fill(box(0, 0, 100, h), 'sage'), at_(c, 50, h * .44, h / 150, hen), c.shape(box(12, h * .74, 76, h * .10), 'tobacco', 'chocolate', b=1), c.shape(box(18, h * .82, 64, h * .2), 'chocolate'), c.line(f'60,{h * .28}! 72,{h * .20}!', 'lemon', 1.6)),
 'gv_laundry_pockets': lambda c, h: (c.shape(ell(24, h / 2, 5), 'tin', 'slate', b=.6), c.line(ell(50, h / 2, 5), 'gilt', 1.3), c.line(ell(78, h / 2, 8), '#8a7a5a', .4, dash=[1.4, 1.2])), 'gv_butcher_chart': lambda c, h: (at_(c, 52, h * .52, min(h / 130, .62), lambda d: steer(d, 'salmon')), [c.line(p, 'soot', .5, dash=[1.6, 1.2]) for p in (f'38,{h * .2} 40,{h * .7}', f'52,{h * .2} 52,{h * .72}', f'66,{h * .22} 64,{h * .7}')]),
 'gv_ballgame': lambda c, h: (horizon(c, h, ('sky', 'cream'), 'bottle'), legs(c, 46, h * .62, h * .3, 'white'), c.shape(ell(46, h * .52, 13, h * .16), 'white', 'tin', b=2), head(c, 46, h * .30, h / 260, hat='cap', mouth='o'), c.line(f'56,{h * .46} 74,{h * .30}', 'ochre', 3), c.shape(ell(24, h * .42, 2.6), 'white', 'tin')),
 'bank_eagle': lambda c, h: (c.grad(box(0, 0, 100, h), ['#27303a', 'slate']), c.rays(50, h * .26, 7, 70, 'lemon', 6, .25, .4), c.shape(poly(f'43,{h * .85}! 45,{h * .32}! 55,{h * .32}! 57,{h * .85}!'), 'white', 'slate', b=2), c.fill(box(44, h * .44, 12, h * .1), 'vermilion'), c.fill(box(44, h * .62, 12, h * .1), 'vermilion'), c.shape(box(45, h * .2, 10, h * .12), 'lemon'), c.fill(poly(f'43,{h * .2}! 50,{h * .1}! 57,{h * .2}!'), 'oxblood'), [c.line(f'0,{h * y} 20,{h * (y - .05)} 40,{h * y} 60,{h * (y - .05)} 80,{h * y} 100,{h * (y - .05)}', 'white', 1.4, a=.8) for y in (.86, .93)], c.shape(limb(f'53,{h * .31} 58,{h * .24}', [1.6, 1.2]), 'soot'), c.fill(ell(53, h * .28, 1.6), 'skin')),
 'bank_president': lambda c, h: (c.grad(box(0, 0, 100, h), ['#2a1c12', '#4a3320']), face_(c, 50, h * .40, h / 135, hair='tin', brow=8, mouth='flat' if 0 else 'smile', coat='soot', tie='soot'), c.shape(f'60,{h * .82} 74,{h * .74} 84,{h * .86} 82,{h} 60,{h}', 'ochre', 'tobacco', b=2), c.txt('$', 72, h * .9, 0, 7, 'roman', 'soot')),
 'bank_savings': lambda c, h: (c.fill(box(0, 0, 100, h), 'cream'), at_(c, 50, h * .55, h / 125, pig), c.shape(poly(f'34,{h * .2}! 66,{h * .2}! 62,{h * .04}! 38,{h * .04}!'), 'vermilion', 'oxblood', b=1)), 'store_weather': lambda c, h: (horizon(c, h), face_(c, 26, h * .5, h / 260, hat='straw', brow=6, mouth='o', coat='cobalt'), at_(c, 52, h * .72, h / 330, dog), at_(c, 78, h * .66, h / 260, cow)),
 'store_puppies': lambda c, h: (c.line(f'34,{h * .6} 30,{h * .3} 50,{h * .14} 70,{h * .3} 68,{h * .62} 52,{h * .8}', '#4a4640', .9, closed=True), [c.fill(ell(x, h * .4, 1.8), '#4a4640') for x in (43, 58)], c.fill(ell(50, h * .52, 2.6), '#4a4640'), c.line(f'33,{h * .3} 26,{h * .4} 30,{h * .52}', '#4a4640', .9)), 'cafe_calendar': lambda c, h: (c.grad(box(0, 0, 100, h), ['orange', 'lemon']), c.rays(50, h * .5, 20, 90, 'cream', 0, .35), face_(c, 50, h * .5, h / 150, eyes='wide', mouth='o', hair='brick', coat='bottle'), c.shape(box(70, h * .62, 14, h * .18, 2), 'white', 'tin')),
 'gas_tools': lambda c, h: (c.line(box(46, h * .34, 7, h * .6, 1), 'slate', 1.6), c.line(f'30,{h * .12}! 64,{h * .12}! 72,{h * .22} 64,{h * .32}! 30,{h * .32}!', 'slate', 1.6, closed=True)), 'gas_tires': lambda c, h: (c.grad(box(0, 0, 100, h), ['sky', 'cream']), c.shape(f'0,{h * .5}! 40,{h * .56} 80,{h * .7} 100,{h}! 0,{h}!', 'rust', 'brick', b=3), c.line(f'0,{h * .74} 40,{h * .72} 70,{h * .84} 80,{h}', 'dust', 9), at_(c, 40, h * .64, h / 230, lambda d: car(d, 'vermilion'))),
 'gas_calendar': lambda c, h: (c.fill(box(0, 0, 100, h), 'slate'), c.shape(box(14, h * .56, 72, h * .36, 2), 'tin', 'slate', 'white', b=2), [c.shape(ell(24 + i * 17, h * .56, 5, 3), 'soot') for i in range(4)], at_(c, 50, h * .42, h / 190, cat)), 'jail_wanted_clock': lambda c, h: (c.fill(box(0, 0, 100, h), '#cbbd98'), c.shape(f'20,{h}! 24,{h * .44} 40,{h * .34} 60,{h * .34} 76,{h * .44} 80,{h}!', 'slate', 'soot', b=3), c.shape(ell(50, h * .20, 12, h * .13), 'chocolate'), c.shape(ell(50, h * .12, 22, 3.4), 'soot'), c.shape(box(38, h * .01, 24, h * .1, 2), 'soot'), c.line(ell(60, h * .66, 15), 'soot', 1.2)),
 'jail_wanted_pie': lambda c, h: (c.fill(box(0, 0, 100, h), '#cbbd98'), face_(c, 50, h * .46, h / 130, style='bald' if 0 else 'slick', beard=True if 0 else None, mou='walrus', mouth='grin' if 0 else 'smile', coat='tobacco') if 0 else (bust(c, 50, h * .5, h / 130, 'tobacco'), head(c, 50, h * .46, h / 120, hair='tobacco', mouth='smile')), [c.fill(ell(50 + a, h * .62 + b, .8), 'ochre') for a, b in ((-8, 0), (-3, 3), (4, 1), (9, -2), (0, 6))]), 'jail_wanted_bigamy': lambda c, h: (c.fill(box(0, 0, 100, h), '#cbbd98'), bust(c, 50, h * .5, h / 130, 'soot'), head(c, 50, h * .46, h / 130, hair='soot', mou='handle'), [c.line(ell(26 + i * 16, h * .93, 3.2), 'gilt', 1.1) for i in range(4)]),
 'jail_calendar': lambda c, h: (c.fill(box(0, 0, 100, h), 'slate'), c.fill(box(16, h * .1, 68, h * .8), 'sky'), c.shape(f'40,{h * .76} 46,{h * .62} 58,{h * .60} 66,{h * .72} 58,{h * .84} 46,{h * .84}', 'tobacco', 'chocolate', b=1), c.fill(ell(47, h * .74, 5, 6), 'orange'), c.fill(ell(47, h * .62, .9), 'soot'), c.fill(poly(f'41,{h * .64}! 36,{h * .66}! 42,{h * .68}!'), 'lemon'), [c.shape(box(x, h * .1, 3.4, h * .8), 'soot', None, 'tin', b=.8) for x in (24, 42, 60, 76)]),
 'depot_beach': lambda c, h: (c.grad(box(0, 0, 100, h), ['cobalt', 'sky', 'cream'], 0, h * .34), c.fill(box(0, h * .30, 100, h * .05), 'teal'), c.fill(box(0, h * .35, 100, h * .7), 'dust'), rails(c, 50, h, 52, h * .35, 30, 24), [c.line(f'{x},{h * .35} {x + 1},{h * .27}', 'tobacco', .5) or [c.line(f'{x + 1},{h * .27} {x + 1 + 4 * math.cos(a)},{h * .27 + 2.4 * math.sin(a) - 1}', 'bottle', .6) for a in np.arange(0, 6.28, .9)] for x in (57, 62, 45)]), 'court_tax': lines_,
 'court_justice': lambda c, h: (c.grad(box(0, 0, 100, h), ['#5a4a34', '#2c2218']), c.shape(f'36,{h * .95}! 40,{h * .4} 44,{h * .28} 56,{h * .28} 60,{h * .4} 64,{h * .95}!', 'cream', 'dust', 'white', b=2), c.shape(ell(50, h * .18, 6.5, 8.5), 'skin', 'brown'), c.fill(box(43, h * .16, 14, 3), 'white'), c.line(f'57,{h * .34} 74,{h * .26}', 'skin', 3), c.line(f'62,{h * .24}! 88,{h * .24}!', 'gilt', 1), [c.line(f'{x},{h * .24}! {x - 5},{h * .40}! {x + 5},{h * .40}! {x},{h * .24}!', 'gilt', .5) or c.fill(sp(f'{x - 6},{h * .40}! {x + 6},{h * .40}! {x},{h * .45}'), 'gilt') for x in (64, 86)], c.line(f'43,{h * .36} 32,{h * .52} 30,{h * .8}', 'tin', 1.6)),
 'court_judges': lambda c, h: crowd_rings(c, h, 9, [0, 10, 3, 5, 10, 8, 3, 0, 5]), 'doc_eyes': eyes, 'doc_apple': lambda c, h: (c.fill(box(0, 0, 100, h), 'lemon'), c.shape(box(66, h * .2, 20, h * .74), 'chocolate', 'soot', 'tobacco', b=2), c.shape(ell(76, h * .34, 7), 'cream'), c.line(f'76,{h * .34}! 76,{h * .27}!', 'soot', .8), c.line(f'76,{h * .34}! 80,{h * .36}!', 'soot', .8), legs(c, 36, h * .7, h * .22, 'skin', a=(-10, 14)), c.shape(f'26,{h * .72}! 30,{h * .4} 42,{h * .4} 48,{h * .72}!', 'white', 'tin', b=2), head(c, 36, h * .28, h / 300, mouth='o', eyes='wide')),
 'drug_soda': lambda c, h: [c.line(sp(f'{x},{h * .85}! {x - 14},{h * .45} {x - 8},{h * .2} {x},{h * .36}! {x + 8},{h * .2} {x + 14},{h * .45}'), 'rose', 1.4) for x in (38, 62)], 'drug_poison': lambda c, h: (c.shape(ell(50, h * .4, 18, h * .30), 'white', 'tin', b=1), c.shape(box(41, h * .6, 18, h * .2, 2), 'white', 'tin'), [c.fill(ell(50 + s * 7, h * .42, 4.4, 5), 'soot') for s in (-1, 1)], [c.line(f'{50 + s * 3},{h * .20}! {50 + s * 12},{h * .27}!', 'soot', 1) for s in (-1, 1)], [c.line(f'{x},{h * .66}! {x},{h * .8}!', 'soot', .6) for x in (45, 48.5, 52, 55.5)]), 'doc_bones': bones,
 'gv_home_sampler': lambda c, h: stitch(c, 'house'), 'home_sampler_work': lambda c, h: stitch(c, 'plates'), 'home_sampler_z': lambda c, h: stitch(c, 'bird'), 'home_calendar': lambda c, h: (horizon(c, h, ('rose', 'cream'), 'bottle'), c.fill(sp(f'0,{h * .7}! 40,{h * .62} 100,{h * .7}! 100,{h}! 0,{h}!'), 'sky'), swan(c, 34, h * .86, h / 90), swan(c, 68, h * .82, h / 100, -1)), 'home_picture_hill': hill, 'home_deer': lambda c, h: (horizon(c, h, ('orange', 'cream'), 'bottle'), stag(c, 78, h * .66, h / 130, 'rust', True), stag(c, 44, h * .72, h / 72)),
 'hotel_fire': lambda c, h: c.fill(poly(f'10,{h * .35}! 62,{h * .35}! 62,{h * .1}! 92,{h * .5}! 62,{h * .9}! 62,{h * .65}! 10,{h * .65}!'), 'vermilion'), 'barber_styles': lambda c, h: headset(c, h, [dict(style='slick'), dict(style='part' if 0 else 'wave', hair='tobacco'), dict(style='slick', hair='ochre', mou='handle'), dict(style='thin', eyes='wide', mouth='o', brow=8)]), 'mine_days': None}
def at_(c, x, y, k, f):
    with c.at(x, y, k) as d: f(d)
def dog_at(c, x, y, k, col): at_(c, x, y, k, lambda d: dog(d, col))
def fishing(c, w, h, s): # a man and his catfish
    photo(c, group([8], int(w * c.k), int(h * c.k), None, .84, .97), 0, 0, w, h, s); k = w / 100
PHOTO['gv_home_uncle'] = lambda w, h: catch(w, h, [8]); PHOTO['cafe_catfish'] = lambda w, h: catch(w, h, [0, 11, 5])
def catch(w, h, ids):
    im = group(ids, w, h, None, .74 if len(ids) == 1 else .60, .98, 1.5).convert('RGBA'); d = C(100, 100 * h / w, w); H_ = d.h; one = len(ids) == 1; d.c.save(); d.c.translate(74 if one else 50, H_ * (.52 if one else .22)); d.c.rotate(90 if one else 0); d.line('-60,-9! 60,-9!' if not one else '-46,0! -38,0!', 'chocolate', 2.4); fish(d, 0, 0, 1.05 if one else .8); d.c.restore(); im.alpha_composite(d.im().resize(im.size)); return im.convert('RGB')
# ------------------------------------------------ one sheet
SHIFT = lambda t: re.sub(r'\s*\((?:in|with|the|a|an|to|by|written|crossed|pinned)\b[^)]*\)\s*', ' ', t).strip()
def ground(c, r, k, w, h):
    p = r['paper']; q = np.random.default_rng(seed(k))
    if p == 'blackboard': c.fill(box(0, 0, w, h), 'tobacco'); c.fill(box(2, 2, w - 4, h - 4), '#222c28'); [c.soft(sp(f'{q.uniform(0, w)},{q.uniform(0, h)} {q.uniform(0, w)},{q.uniform(0, h)} {q.uniform(0, w)},{q.uniform(0, h)}', False) if 0 else ell(q.uniform(0, w), q.uniform(0, h), w * .3, h * .08, q.uniform(-20, 20)), 'cream', 3, .05) for _ in range(7)]; return 3.4
    if p == 'ruled': [c.fill(box(0, y, w, .04), 'cobalt', .45) for y in np.arange(2.2, h, .82)]; c.fill(box(w * .11, 0, .05, h), 'vermilion', .5); return max(.8, w * .06)
    if p == 'enamel':
        col = ('navy', 'oxblood', 'bottle', 'soot')[seed(k) % 4]; c.fill(box(0, 0, w, h), col); m = .035 * min(w, h) + .3; c.fill(box(m, m, w - 2 * m, h - 2 * m, .8), '#eee9dc'); r['_ink'] = col; return m * 2.
    if p == 'cloth': c.fill(box(0, 0, w, h * .025), 'chocolate'); c.fill(box(0, h * .975, w, h * .025), 'chocolate'); c.line(box(w * .02, h * .04, w * .96, h * .92), 'tobacco', .25); return w * .04
    if p == 'parchment': guill(c, w * .5, h * .5, min(w, h) * .32, min(w, h) * .14, 24, 90, 'gilt', .03); c.frame(.9, 'bottle', .28, kind='beads'); return 2.
    return max(1., .045 * min(w, h))
def sheet(r, ppm=1100):
    k = r['id'].split(':')[1]; r = dict(r); w, h = [v * 100 for v in r['m']]; c = C(w, h, max(200, int(w / 100 * ppm)), P_[r['paper']]); m = ground(c, r, k, w, h); f, b = F_[r['lettering']], BODY[r['lettering']]; board = r['paper'] == 'blackboard'
    I = r.get('_ink') or ('cream' if board else {'hand': '#26304a', 'typewriter': '#1f1d1c', 'spencerian': '#3a2a4a'}.get(r['lettering'], ('soot', 'navy', 'oxblood', 'soot', 'bottle')[seed(k) % 5])); T = 'cream' if board else 'soot' if r['lettering'] not in ('hand', 'typewriter', 'spencerian') else I; kind = r['kind']; hd, foot = SHIFT(r['headline']), SHIFT(r['foot']); bare = any(q.startswith('(no words') for q in r['lines']); L = [q for q in map(SHIFT, r['lines']) if q and not q.startswith('(')]; hd = hd.title() if r['lettering'] in ('spencerian', 'script', 'blackletter') and kind != 'photo' and hd.isupper() else hd; x, W = m, w - 2 * m
    wear = dict(folds=0, fade=.05, stain=.18, crease=.1, edge=.35, miss=.4)
    def draw(x, y, w_, h_):
        fn = ART.get(k)
        if not fn: return False
        d = C(100, 100 * h_ / w_, max(120, int(w_ * c.k))); fn(d, d.h); c.put(d.im(), x, y, w_); return True
    if bare and ART.get(k): # a picture and nothing else, in a cheap frame
        c.fill(box(0, 0, w, h), 'chocolate'); e = .05 * min(w, h); c.line(box(e * .6, e * .6, w - 1.2 * e, h - 1.2 * e), 'gilt', e * .22); draw(e, e, w - 2 * e, h - 2 * e); return print_wear(c.im(), k, paper='#efe6cf', **wear)
    if kind == 'photo':
        cap = min(h * .17, 7.5); e = w * .045; photo(c, PHOTO[k](int((w - 2 * e) * c.k), int((h - cap - e) * c.k)), e, e, w - 2 * e, h - cap - e, k) if PHOTO.get(k) else draw(e, e, w - 2 * e, h - cap - e); c.txt(hd.title() if hd.isupper() else hd, w / 2, h - cap * .68, w * .8, cap * .27, 'script', '#3a2c20'); L and c.fitpara(' '.join(L), e, h - cap * .42, w - 2 * e, cap * .36, 'ink', '#3a2c20', cap * .15, align='c', lead=.6); return print_wear(c.im(), k, paper=P_['photo'], **wear)
    if kind == 'sampler':
        d = C(100, 100 * h / w, 150); d.fill(box(0, 0, 100, d.h), 'bone'); t = d.h; y0 = 40 if ART.get(k) else 8; top = C(100, 40, 150)
        if ART.get(k):
            with d.at(0, 8, .95) as q: ART[k](q, 30)
        d.block(hd, 50, y0, 84, (t - y0) * .5, 'slab', 'oxblood', maxh=13, lead=.35); L and d.fitpara(' '.join(L + ([foot] if foot else [])), 10, y0 + (t - y0) * .56, 80, (t - y0) * .32, 'slab', 'navy', 7, align='c', lead=.5); g = np.asarray(d.im().convert('RGB')); K = w / 150; c.fill(box(0, 0, w, h), 'bone')
        for yy in range(g.shape[0]):
            for xx in range(150):
                p = g[yy, xx]
                if int(p.max()) - int(p.min()) > 34 or p.max() < 170: q = '#%02x%02x%02x' % tuple(p); c.line(f'{(xx + .1) * K},{(yy + .1) * K}! {(xx + .9) * K},{(yy + .9) * K}!', q, .32 * K); c.line(f'{(xx + .9) * K},{(yy + .1) * K}! {(xx + .1) * K},{(yy + .9) * K}!', q, .32 * K)
        c.line(box(.5, .5, w - 1, h - 1), 'chocolate', 1.6); return print_wear(c.im(), k, paper='#e6dcc4', **wear)
    if kind == 'calendar':
        c.fill(box(0, 0, w, h * .5), dk(I, .1) if I != 'soot' else 'slate'); draw(w * .05, w * .05, w * .9, h * .33) or c.rays(w / 2, h * .2, 18, h * .3, lt(I, .3), within=box(w * .05, w * .05, w * .9, h * .33)); y = h * .33 + w * .07; c.block(hd, w / 2, y, w * .9, h * .075, f, 'cream', maxh=h * .05, lead=.2); c.fitpara('  '.join(L), w * .06, h * .465, w * .88, h * .026, 'mill', 'cream', h * .016, align='c'); c.fill(box(w * .06, h * .53, w * .88, h * .40), 'white'); c.line(box(w * .06, h * .53, w * .88, h * .40), 'tin', .15)
        c.txt(foot, w / 2, h * .965, w * .84, h * .016, 'mill', 'soot'); [c.fill(ell(q * w, h * .525, .35), 'tin') for q in (.25, .75)]; return print_wear(c.im(), k, paper=P_['coated'], **wear)
    y, end = m + h * .02, h - m - (h * .02); f_h = min(h * .07, 3.2) if foot else 0
    if r['paper'] in ('card', 'coated', 'newsprint') and r['lettering'] not in ('hand', 'typewriter'): c.frame(m * .55, I, .10 + .0035 * w, kind=('line', 'double', 'line', 'beads')[seed(k) % 4]); y += m * .3; end -= m * .3
    has = bool(ART.get(k)); wide = w > h * 1.15 and has and kind not in ('map',); n_ = sum(map(len, L)); share = (.30 if L or foot else .82) if not has else .22
    if wide: aw = W * .30; ah = min(end - y, aw * 1.3); draw(w - m - aw, y + (end - y - ah) / 2, aw, ah); W = W - aw - m * .6
    cx = x + W / 2; y = c.block(hd, cx, y, W * .96, (end - y) * share, f if r['lettering'] not in ('script',) else 'script', I if not board else 'white', maxh=min(w, h) * (.17 if L or has else .3), lead=.25, **({} if r['lettering'] in ('hand', 'chalk', 'typewriter') else dict(stretch=1.05))) + h * .025
    if r['lettering'] not in ('hand', 'typewriter', 'chalk') and (L or has): c.rule(x + W * .2, y, x + W * .8, I, .06 + w * .003, 'swell'); y += h * .025
    if has and not wide: room = end - f_h - y; ah = room * (.94 if not L or kind == 'map' and n_ < 90 else .74 if k in ('doc_bones', 'doc_eyes') else .52 if kind != 'map' else .74); aw = min(W, ah * 1.7); ah = min(ah, aw * 1.7); draw(cx - aw / 2, y, aw, ah); y += ah + h * .02
    if L:
        room = end - f_h - y
        if r.get('column'):
            P = [re.split(r'\s*\.\.\.\s*', q, maxsplit=1) for q in L]; s = min(room / len(P) / 1.5, h * .05, W / max(8, max(len(a) + len(b[0]) if b else len(a) for a, *b in P)) * 1.35); g = room / len(P); g = min(g, s * 2.6); y += max(0, (room - g * len(P)) * .3)
            for a, *q in P:
                Y = y + g / 2; t = c.txt(a, x, Y, W * .62, s, b, T, align='l', squash=.4, stretch=1.0); e = q and c.txt(q[0], x + W, Y, W * .4, s, b if b != 'mill' else 'gothic', I if not board else 'lemon', align='r', squash=.4, stretch=1.0); y += g
                if q and t is not None and e is not None: x0, x1 = t.getBounds().right() + s * .5, e.getBounds().left() - s * .5; x1 > x0 + s and [c.fill(ell(v, Y + s * .42, s * .07), T, .8) for v in np.arange(x0, x1, s * .7)]
        else: # as large as the sheet allows, and in the middle of what is left
            many = len(L) > 1; t = '\n'.join(L); o = dict(align='l' if many and r['lettering'] in ('hand', 'typewriter') else 'c', lead=.75 if not many else .95); q = min(min(w, h) * .095, 5.5); y += h * .012; room -= h * .012
            while q > .3 and c.para(t, x, 0, W * .92, q, b, draw=False, **o) > room * .92: q *= .95
            c.para(t, x + W * .04, y + max(0, room - c.para(t, x, 0, W * .92, q, b, draw=False, **o)) * (.42 if r['lettering'] not in ('hand', 'typewriter') else .15), W * .92, q, b, T, **o)
    if foot: c.txt(foot, cx if r['lettering'] not in ('hand', 'typewriter') else x + W, end - f_h * .42, W * .9, f_h * .5, b if b != 'mill' else 'gothic', T, align='c' if r['lettering'] not in ('hand', 'typewriter') else 'r', squash=.5, stretch=1.0)
    im = c.im()
    if r['paper'] == 'enamel': return board_wear(im, k, seams=(1, 1), peel=0, sun=.05, rust=.18, dust=.10, wet=.05)
    if board: a = np.asarray(im.convert('RGB')).astype('f4'); z = noise(*a.shape[:2], 3, seed(k)); a += (z * 6)[..., None]; return Image.fromarray(np.clip(a, 0, 255).astype('u1')).convert('RGBA')
    if r['lettering'] in ('hand', 'typewriter') or r['paper'] in ('kraft', 'newsprint'): wear.update(folds=seed(k) % 2, stain=.35, crease=.35, edge=.6)
    im = print_wear(im, k, paper=P_[r['paper']], **wear)
    if r['paper'] in ('card', 'ruled', 'kraft', 'newsprint'): d = C(w, h, im.width); [d.fill(ell(q, v, .28), 'tin') or d.line(ell(q, v, .28), 'soot', .06) for q, v in ((1, .8), (w - 1, .8)) + (((1, h - .8), (w - 1, h - .8)) if w > 30 else ())]; im = im.convert('RGBA'); im.alpha_composite(d.im().resize(im.size))
    return im
def pages(): return [('walls_a', [r for r in W_ if r.get('town') == 'grapevine']), ('walls_b', [r for r in W_ if r.get('town') != 'grapevine'])]
def main(a):
    if a: os.makedirs(PK.OUT + '/print', exist_ok=True); [sheet(r).convert('RGB').save(f"{PK.OUT}/print/try_{r['id'].split(':')[1]}.jpg", quality=90) for r in W_ if r['id'].split(':')[1] in a]; return
    f = PK.OUT + '/print/print.json'; D = {i: v for i, v in json.load(open(f)).items() if v.get('group') != 'walls'}
    for n, R_ in pages():
        area = sum(r['m'][0] * r['m'][1] for r in R_); base = 4096 / math.sqrt(area) * .9
        for t in range(14): # the finest print that fits on one page; small notes, which are read from near, get half as much again
            items = [(r, base * (1.45 if r['rank'] == 3 else 1.)) for r in R_]
            if fits([(max(200, int(r['m'][0] * p)), int(r['m'][1] * p)) for r, p in items]): break
            base *= .95
        P_ack = PK.pack([(r['id'], sheet(r, p), ex(r, r['m'], group='walls', kind=r['kind'], rank=r['rank'], rooms=r.get('rooms'), **({'pad': [.06, .53, .94, .93]} if r['kind'] == 'calendar' else {}))) for r, p in items], 'print/' + n); D.update(P_ack); print(n, len(P_ack), 'sheets', len({v['sheet'] for v in P_ack.values()}), 'page,', round(base), 'points a metre', flush=True)
    json.dump(D, open(f, 'w'), indent=0)
def fits(S, size=4096, pad=6):
    y = x = 0; row = 0; shelves = []; Y = 0
    for w, h in sorted(S, key=lambda t: (-t[1], -t[0])):
        w, h = w + 2 * pad + 2, h + 2 * pad + 2; t = next((l for l in shelves if l[1] >= h and l[0] + w <= size), None)
        if t is None:
            if Y + h > size: return False
            t = [0, h]; shelves.append(t); Y += h
        t[0] += w
    return True
if __name__ == '__main__': main(sys.argv[1:])
