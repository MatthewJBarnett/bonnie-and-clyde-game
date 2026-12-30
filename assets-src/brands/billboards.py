"""The roadside billboards and the rhyming boards:   python assets-src/brands/billboards.py [id ...] [--sheet]
Pictures are drawn here, words come from src/content/brands (Content/Data/brands.json). 200 x 100 units, 2048 x 1024 pixels; one picture for every line of `later`."""
import sys, json
from print_folk import *
DATA = {r['id']: r for r in json.load(open(ROOT + '/unreal/BonnieClyde/Content/Data/brands.json'))}
LK = {k: r['look'] for k, r in DATA.items() if r['record'] == 'brand'}
B = {}; OPT = {}
def bb(id_, **o):
    def f(fn): B[id_] = fn; OPT[id_] = o; return fn
    return f
NAMES = 'Lem Clem Rhoda Mabry Slim Walter Pete Ott Texas Dallas Joplin Vern'.split()
def low(t):
    """Scripts are never set in capitals by anybody who paints for a living."""
    if t != t.upper(): return t
    t = '. '.join(a[:1] + a[1:].lower() for a in t.split('. ')); t = '? '.join(a[:1].upper() + a[1:] for a in t.split('? '))
    for n in NAMES: t = __import__('re').sub(r'\b' + n.lower() + r'\b', n, t)
    return t.replace(' i ', ' I ')
def H(c, t, x, y, w, h, font='gothic', col='soot', **k):
    if font == 'showcard': font = 'card'
    if font in ('script', 'brush', 'oleo'): t = low(t)
    return c.block(t, x, y, w, h, font, col, **k) if t else y
def S(c, t, x, y, w, h=4, font='gothic', col='soot', **k): t and c.txt(t, x, y, w, h, font, col, squash=.75, stretch=1.05, **k)
def mark(c, t, x, y, w, h, font='script', col='vermilion', **k): c.txt(t, x, y, w, h, font, col, **k)

@bb('throats_nine')
def _(c, h, s, i):
    c.fill(box(0, 0, 200, 100), 'white'); c.fill(box(0, 0, 200, 33), 'vermilion'); H(c, h, 100, 5, 188, 23, 'roman', 'white', shade='oxblood', lines=1); T = ['skin', 'skinl', 'brown', 'skin', 'salmon', 'skin', 'brownl', 'skinl', 'skin']; n = 10; left = 9 - (i > 0) - (i > 1) * 3
    for j in range(n):
        x = 14 + j * 19.1
        if j >= left: j == 9 and c.line(box(x - 7.5, 39, 15, 41), 'tin', .4, dash=[1.6, 1.4]); (j < 9 and c.fill(box(x - 7.6, 38.6, 15.2, 42), 'white')); j < 9 and c.line(box(x - 7.5, 39, 15, 41), 'tin', .3); continue
        k = T[j]; r = (j * 7) % 5 - 2; c.shape(f'{x - 6.2},39! {x + 6.2},39! {x + 6.6},45 {x + 4.4},49.5 {x + 4.3},60 {x + 5},69! {x - 5},69! {x - 4.3},60 {x - 4.4},49.5 {x - 6.6},45', k, dk(k, .38), lt(k), d=(-2.4, -.4), b=1); c.fill(f'{x - 3},43.4! {x - 1},42.6 {x},43 {x + 1},42.6 {x + 3},43.4! {x},45', dk(mix(k, 'vermilion', .6), .1)); c.soft(ell(x, 57, 1.3, 1.8), lt(k), .5, .8); c.line(f'{x + .9},56 {x + 1.4},58 {x + .4},59.6', dk(k, .4), .35)
        if j % 3 == 0: c.shape(limb(f'{x + 1},43.6 {x + 7},45.4', [1.3, 1.3]), 'white', 'tin', b=.3); c.fill(ell(x + 7.3, 45.5, .8), 'vermilion'); [c.line(f'{x + 7.5},44 {x + 9 - q},41 {x + 7 + q},38 {x + 8},35.5', 'tin', .5, a=.7) for q in (0, 1)]
        c.shape(f'{x - 7.6},81! {x - 6.6},68 {x - 4.6},65.4! {x},69! {x + 4.6},65.4! {x + 6.6},68 {x + 7.6},81!', 'white', '#c9c4b6', b=.8, ln='tin', lw=.3); t = ('vermilion', 'navy', 'soot', 'bottle')[j % 4]; [c.shape(f'{x},71.6! {x + g * 6.2},68.4 {x + g * 6.2},75.2!', t, dk(t), lt(t), d=(-.5, -.5), b=.4) for g in (-1, 1)]; c.fill(ell(x, 71.7, 1.4, 1.6), dk(t))
    mark(c, 'Throatsman', 47, 90, 74, 9.5, 'roman', 'vermilion', shade='gilt', sd=(.06, .07)); S(c, s, 145, 90, 92, 5, 'mill', 'soot')
@bb('throats_doctor')
def _(c, h, s, i):
    c.fill(box(0, 0, 200, 100), 'soot'); c.rays(150, 104, 40, 150, dk('gilt', .55), f=.5); H(c, h, 58, 11, 104, 52, 'deco', 'gilt', shade='oxblood', sd=(.05, .05)); mark(c, 'Gold Leaf Lungs', 58, 74, 100, 9, 'deco', 'cream'); S(c, s, 58, 89, 84, 4.6, 'federo', 'gilt'); bust(c, 154, 34, .56, 'white', 'cream', 'soot', 'suit', 1.05, lapel='bone'); head(c, 154, 34, .56, hair='tin', style='slick', mou='brush', brow=1, eyes='closed', mouth='smile', specs=False, old=1, jowl=.4, r=-5)
    arm(c, '118,104 112,86 124,76', (20, 17, 13), 'white', k=.17, pose='pinch', r=-52, cuff='cream'); c.line('130,66! 108,28!', '#0c0a09', 1.5); c.line('130,66! 108,28!', 'white', .9); c.shape(ell(131, 68, 2.4, 1.7, 60), 'ochre'); arm(c, '192,106 194,90 184,82', (20, 17, 13), 'white', k=.17, pose='open', r=-130, cuff='cream'); [c.line(ell(74 + 0, 0, 0), 'soot') for _ in ()]
    c.shape(limb('157,50.5 169,53', [1.6, 1.6]), 'white', 'tin', b=.3); c.fill(ell(169.6, 53.1, .9), 'vermilion'); c.line('170,51 173,46 170,41 174,34', 'tin', .7, a=.6)
@bb('wife_whizz')
def _(c, h, s, i):
    sun_sky(c, ['#e9b04a', 'cream']); c.rays(150, 118, 26, 190, 'mustard', a=.55); bust(c, 150, 66, .46, 'slate'); head(c, 150, 66, .46, mouth='grin', eyes='up', brow=1.5, style='tuft', mou='pencil')
    with c.at(148, 9, .5, 14) as c: hats(c, 'fedora', 'chocolate', 'vermilion', y=54)
    [c.line(f'{146 + q},{26 + abs(q) * .5}! {146 + q * 1.1},{37 - abs(q) * .3}!', 'vermilion', 1) for q in (-8, -4, 0, 4, 8)]; arm(c, '126,106 122,88 127,80', (15, 13, 10), 'slate', k=.15, pose='hold', r=-80)
    with c.at(127.5, 82, .34, 12) as c: bottle(c, 'chocolate', (-38, 24), 'cream', 'W', cap='vermilion')
    H(c, h, 60, 9, 106, 46, 'yesteryear' if 0 else 'script', 'vermilion', shade='cream', sd=(.05, .06), rise=0); c.shape(poly('0,66! 114,60! 108,88! 0,92!'), 'vermilion', 'oxblood', b=2); c.txt('Whizzbang', 52, 76.4, 92, 15, 'script', 'cream', rise=3, shade='oxblood', sd=(.06, .06)); S(c, 'THE BANG COMES LATER', 55, 95.5, 92, 4, 'gothic', 'oxblood')
@bb('grin_one')
def _(c, h, s, i):
    c.fill(box(0, 0, 200, 100), 'bottle'); q = sp('14,20! 60,34 100,37 140,34 186,20! 172,58 138,80 100,86 62,80 28,58'); c.line(q, 'vermilion', 7); c.fill(q, '#2a0d0b'); c.clip(q); xs = [-86, -70, -53, -35, -17, 0, 17, 35, 53, 70, 86]
    for a, b in zip(xs, xs[1:]):
        dk_ = i and a == 17; m = (a + b) / 2; y = 37 - abs(m) ** 2 * .0023; hh = 25 - abs(m) * .10; c.shape(f'{100 + a + .7},{y - 6}! {100 + b - .7},{y - 6}! {100 + b - .5},{y + hh * .6} {100 + b - 2.5},{y + hh} {100 + a + 2.5},{y + hh} {100 + a + .5},{y + hh * .6}', '#15100e' if dk_ else 'white', None if dk_ else '#b9c4c0', d=(-2, -2), b=1.4)
    for a, b in zip(xs, xs[1:]): m = (a + b) / 2; y = 84 - abs(m) ** 2 * .0042; c.shape(f'{100 + a + 1},{y}! {100 + b - 1},{y}! {100 + b - 2},{y - 13} {100 + a + 2},{y - 13}', '#e6e2d3', '#9aa7a4', d=(-2, 2), b=1.6)
    c.un(); c.soft('30,27 60,38 100,41 60,35', 'white', 1, .5); S(c, "He just had a Whizzbang, didn't he?", 92, 10, 120, 5.5, 'mill', 'cream'); mark(c, 'Glee', 178, 90, 34, 13, 'script', 'lemon'); S(c, "YOU'D BE SMILING TOO", 60, 94, 90, 4, 'gothic', 'lemon')
@bb('gulp_board')
def _(c, h, s, i):
    c.fill(box(0, 0, 200, 100), 'navy'); c.grad(ell(150, 52, 62), ['#4a6da0', 'navy'], rad=(150, 52, 58))
    with c.at(150, 97, .93) as c: bottle(c, '#6f94b8', (-38, 24), 'white', 'GULP', 'gothic', 'navy', cap='white')
    H(c, h, 60, 14, 100, 48, 'gothic', 'white'); c.txt('GULP.', 38, 80, 56, 16, 'gothic', 'white'); S(c, 'A drink.', 90, 82, 36, 6, 'gothic', 'sky')
@bb('look_tired')
def _(c, h, s, i):
    c.grad(None, ['navy', '#6a3a3c', 'orange'], 0, 80); c.fill(ell(172, 60, 15), 'lemon'); c.fill('118,60! 200,60! 200,100! 118,100!', '#2a2028'); c.shape('0,100! 6,30 26,12! 128,12! 150,34 156,100!', '#17151c', None, '#514a5a'); w = sp('12,86! 18,36 32,20! 120,20! 136,40 142,86!'); c.grad(w, ['#38507a', '#1c2540']); c.clip(w); bust(c, 74, 52, .62, 'slate', tie='oxblood'); head(c, 74, 50, .66, eyes='half', mouth='flat', brow=.6, old=1, hat='fedora', hatc='chocolate', skin='#cfa07c', cheek=.1, hy=6); [c.soft(ell(74 + g * 9.5, 51.5, 5, 2), '#6a4048', 1.1, .7) for g in (-1, 1)]; c.fill('20,86! 60,20! 72,20! 34,86!', 'white', .09); c.fill('92,86! 118,20! 122,20! 98,86!', 'white', .08); c.un(); c.line(w, 'tin', 1.4); c.line('74,87! 118,58!', '#0b0a0d', 1.2); c.line(ell(74, 100, 26, 14), '#0b0a0d', 3.4); [hand(c, 74 + g * 26, 104, .16, -100, 'fist', '#cfa07c', fx=g < 0) for g in (-1, 1)]
    H(c, h, 172, 5, 50, 42, 'deco', 'cream'); S(c, 'Sundown Life', 172, 84, 50, 6.5, 'deco', 'orange'); S(c, 'We only mention it.', 172, 93, 46, 4, 'mill', 'cream')
@bb('restful_view')
def _(c, h, s, i):
    c.grad(None, ['#7a4a6a', 'salmon', 'lemon'], 0, 62); c.fill(ell(140, 58, 18), '#fff0c0'); c.shape('0,64 40,54 100,57 150,60 200,55 210,110! -10,110!', 'sage', 'bottle', 'lemon', d=(0, -5), b=5); c.fill('0,78 60,70 120,74 200,68 210,110! -10,110!', 'bottle', .55)
    for x in (18, 30, 182): c.shape(f'{x},30! {x + 4.5},52 {x + 4},66 {x - 4},66 {x - 4.5},52', 'bottle', '#0e251b', b=1)
    c.line('150,72! 150,44!', 'white', .9); c.shape('150,44! 163,47 150,51!', 'vermilion'); c.fill(ell(150, 72.4, 3, .8), '#12201a'); c.shape('112,70! 112,61 117,58 122,61 122,70!', 'bone', 'slate'); H(c, h, 78, 5, 112, 24, 'script', 'cream', shade='plum', sd=(.04, .05)); c.txt('Restful Acres', 56, 82, 92, 11, 'script', 'cream'); S(c, 'MEMORIAL PARK', 56, 93, 62, 3.6, 'federo', 'cream', track=.3); S(c, 'Exit on your right, and only on your right.', 154, 92, 78, 4, 'mill', 'cream')
@bb('swift_curve')
def _(c, h, s, i):
    c.fill(box(0, 0, 200, 100), 'bone'); c.fill(box(0, 0, 200, 50), '#c9cdc8'); c.fill('0,50 50,44 120,48 200,42 210,110! -10,110!', 'sage'); r = sp('92,100! 116,82 116,66 100,56 104,50 130,47 200,42! 200,45! 136,51 122,54 140,66 146,80 146,100!'); c.shape(r, '#5c5a58', '#393636', b=2); [c.line(f'{a}! {b}!', 'cream', .7) for a, b in (('124,96', '129,88'), ('130.5,82', '130,75'), ('127,69', '121,63'), ('114,57', '115,54'))]
    for x, y in ((150, 58), (157, 61), (164, 66), (168, 73), (168, 82)): c.shape(box(x, y - 7, 1.8, 10), 'white', 'tin', b=.4)
    with c.at(184, 60, .5, 6) as c: c.shape(limb('0,76 -4,30 4,-20', [6, 5, 5]), 'bottle', '#0e251b'); c.shape('-4,60 -36,36 -44,4 -20,30 0,56', 'bottle', '#0e251b', 'sage'); c.shape('4,-18! -14,-34 -26,-62! -8,-58 4,-82! 12,-58 32,-64! 18,-36', 'white', '#a9a9b8', d=(-3, -3), b=3); c.shape('4,-20! -4,-44 6,-60 14,-44', '#e6e6ee', '#8f8fa4', b=2); c.shape(limb('5,-34 8,-54', [3, 4]), 'mustard')
    H(c, h, 62, 6, 112, 36, 'cinzel', 'soot'); c.txt('Swift & Quigley', 50, 68, 88, 9.5, 'spencerian', 'soot', stretch=1.8); S(c, 'UNDERTAKERS', 50, 79, 60, 3.6, 'cinzel', 'soot', track=.25); S(c, 'Thirty minutes or the next one is half price.', 50, 90, 88, 4.6, 'mill', 'oxblood')
def desert(c): c.grad(None, ['#d9c9a0', '#efd9a8'], 0, 60); c.fill('0,58 200,56! 200,100! 0,100!', 'sand'); [c.fill(ell(x, y, w, .5), 'dust', .8) for x, y, w in ((30, 66, 16), (150, 63, 20), (120, 88, 24), (60, 92, 18))]
@bb('last_gas', holes=3)
def _(c, h, s, i):
    desert(c); t = h.split('. ')[0]; H(c, t, 78, 7, 144, 40, 'gothic', 'vermilion', shade='soot', sd=(.03, .04), lines=2); c.shape(poly('140,20! 176,20! 176,10! 196,28! 176,46! 176,36! 140,36!') if 0 else poly('152,18! 178,18! 178,8! 197,26! 178,44! 178,34! 152,34!'), 'vermilion', 'oxblood', 'salmon', b=1.4); S(c, 'Vern has been to look.', 54, 58, 88, 6.4, 'brush', 'soot')
    with c.at(140, 76, .72) as c: lizard(c)
    c.fill(box(14, 66, 74, 26, 2), 'vermilion'); c.txt('LAST CHANCE', 51, 75, 66, 8, 'gothic', 'white'); c.txt('GAS', 51, 85.6, 40, 7, 'gothic', 'lemon', track=.2)
    if i: c.fill(poly('4,45! 196,40! 196,56! 4,60!'), 'white'); c.txt('THE OTHER SIGN IS LYING', 100, 50.4, 180, 11, 'hand', 'soot', rise=5)
@bb('first_gas', holes=1)
def _(c, h, s, i):
    desert(c); H(c, "WELL? WASN'T IT A LONG", 64, 7, 118, 26, 'gothic', 'bottle', lines=1); c.txt('300 YARDS', 64, 42, 118, 25, 'egyptian', 'bottle', shade='cream', sd=(.06, .06)); c.fill(box(8, 64, 110, 28, 2), 'bottle'); c.txt('FIRST CHANCE', 63, 73, 100, 10, 'egyptian', 'cream'); S(c, 'TWO CENTS LESS THAN VERN', 63, 86, 92, 5, 'gothic', 'lemon'); c.rays(158, 48, 24, 34, 'lemon', 0, .7)
    with c.at(156, 58, .82) as c: lizard(c, up=True); c.c.save(); c.c.translate(36, 14); c.c.scale(.34, .34); bottle(c, 'chocolate', (-38, 24), 'cream'); c.c.restore(); c.line('24,2 30,2 35,-4', 'white', 1.2)
def palm(c, x, y, h):
    c.shape(limb([(x, y), (x + h * .05, y - h * .5), (x + h * .16, y - h)], [h * .08, h * .055, h * .045]), 'tobacco', 'chocolate', 'ochre', b=.8)
    for a in range(-1, 8): t = math.radians(a * 27 + 182); X, Y = x + h * .16, y - h; L = h * .5; ex, ey = X + L * math.cos(t), Y + L * math.sin(t) * .8 + h * .14; c.shape([(X, Y, 1), ((X + ex) / 2, (Y + ey) / 2 - h * .11), (ex, ey, 1), ((X + ex) / 2 + h * .01, (Y + ey) / 2 - h * .02)], ('bottle', 'sage')[a % 2], '#0e251b', b=.8)
def lady_shade(c, x, y, k, suit='navy'): # bathing costume, hand over the eyes
    with c.at(x, y, k) as c:
        for g in (-1, 1): c.shape(limb(f'{g * 9},84 {g * 10},122 {g * 8 + 2},164', [19, 14, 9]), 'skin', dk('skin'), lt('skin'), b=2); c.shape(f'{g * 8 - 5},162 {g * 8 + 10},164 {g * 8 + 10},170 {g * 8 - 7},170', 'white', 'tin')
        c.shape(limb('-17,26 -28,50 -17,72', [11, 9, 8]), 'skin', dk('skin')); c.shape('-19,22 -8,18 8,18 19,22 16,46 19,68 20,96! 1,100! -20,96! -19,68 -16,46', suit, dk(suit), lt(suit, .3), b=3); c.fill('-19,60 0,64 19,60 19,66 0,70 -19,66', 'white'); c.fill('-10,18 0,30 10,18! 5,10! -5,10!', 'skin'); head(c, 4, -8, .44, style='bob', hair='vermilion', lips='vermilion', mouth='o', eyes='side', turn=.8, brow=1, neck=True); c.shape(limb('17,26 38,10 22,-14', [11, 9, 8]), 'skin', dk('skin'), ln=dk('skin'), lw=.6); hand(c, 23, -13, .22, 184, 'flat', ln=True)
@bb('sea_lots', planks=0)
def _(c, h, s, i):
    c.grad(None, ['sky', 'cream'], 0, 62); c.fill(box(0, 60, 200, 40), 'sand'); c.fill('0,60 60,58 130,61 200,59 200,64! 0,64!', 'ochre', .7); [c.fill(poly(f'{x},{60 + q} {x + .6},{60 + q} {x + .6},{53 + q} {x},{53 + q}'), 'soot') and c.fill(box(x - 3, 53 + q, 7, 3), 'white') for x, q in ((80, 3), (98, 6), (118, 2), (134, 8))]; palm(c, 154, 90, 62); lady_shade(c, 182, 24, .44)
    if i == 0: H(c, h, 70, 6, 124, 34, 'deco', 'navy', shade='white', sd=(.04, .04))
    elif i == 1: H(c, 'BREATHE THAT', 60, 7, 104, 15, 'deco', 'navy', lines=1); c.txt('AIR', 98, 32, 40, 15, 'deco', 'navy'); c.fill(box(18, 23, 54, 18), 'bone'); c.txt('SEA', 45, 32, 40, 15, 'deco', 'navy', a=.10)
    else: c.fill(poly('6,4! 142,7! 140,58! 8,56!'), 'white'); H(c, 'GOAT FOR SALE. INQUIRE OF GOAT', 74, 9, 124, 42, 'hand', 'oxblood')
    c.txt('Rio Vista Beach Estates', 66, 76, 116, 10, 'script', 'vermilion', shade='cream', sd=(.05, .05)); S(c, '400 MILES, BUT LEVEL.', 60, 91, 84, 5.4, 'gothic', 'navy')
@bb('prosper_up', peel=.62)
def _(c, h, s, i):
    c.grad(None, ['navy', 'cobalt', 'sky']); c.rays(150, 60, 20, 160, 'sky', a=.16); a = sp('6,96! 60,74! 74,84! 120,46! 130,56! 168,20! 160,12! 194,4! 188,40! 180,32! 132,78! 122,68! 78,102! 62,90! 20,106!'); c.shape(a, 'gilt', dk('gilt'), lt('gilt', .7), d=(-2, 3), b=1.6); cloud(c, 150, 44, .62, 'cream', 'sky'); cloud(c, 128, 58, .4, 'white', 'sky'); c.fill(box(78, 82, 122, 14), 'navy'); c.txt('PROSPERITY EIGHT', 145, 89, 96, 8, 'deco', 'lemon'); S(c, 'THE 1930', 88, 89, 14, 3.6, 'federo', 'cream')
    if i == 0: H(c, h, 66, 7, 118, 52, 'deco', 'cream', shade='navy', sd=(.05, .06))
    else: H(c, h, 58, 7, 100, 38, 'deco', 'cream', shade='navy', sd=(.05, .06))
@bb('prosper_six')
def _(c, h, s, i):
    c.grad(None, ['cream', 'sky']); c.fill('0,86 200,84! 200,100! 0,100!', 'slate')
    with c.at(145, 48, .84) as c: car_front(c, 'navy', gap=True)
    H(c, h, 48, 8, 88, 40, 'deco', 'navy'); S(c, 'The new Prosperity Eight', 50, 60, 84, 7, 'script', 'vermilion'); S(c, 'NOW WITH SIX', 50, 73, 60, 7, 'deco', 'navy')
@bb('could_worse')
def _(c, h, s, i):
    c.grad(None, ['slate', '#8b979b', '#a9b0ac'], 0, 76); c.fill(box(0, 76, 200, 24), '#5d6558'); c.shape(limb('172,96 170,60 174,34 168,14', [9, 7, 6, 3]), 'chocolate', 'soot'); [c.shape(limb(q, [4, 3, 1]), 'chocolate', 'soot') for q in ('172,52 186,42 196,28', '172,42 158,32 150,18', '173,34 182,20 180,8')]
    with c.at(170, 44, .30, -38) as c: car(c, 'oxblood')
    with c.at(128, 92, .62) as c: car(c, 'slate')
    r = np.random.default_rng(4); [c.line(poly([(x, y), (x - 2, y + 7)]), 'white', .28, a=.5) for x, y in zip(r.uniform(0, 204, 170), r.uniform(-4, 96, 170))]; H(c, h, 50, 8, 90, 42, 'gothic', 'cream'); c.fill(box(6, 66, 56, 24), 'cream'); c.txt('MORTIMER', 34, 74, 48, 8, 'gothic', 'slate'); S(c, 'You have.', 34, 84.5, 30, 5, 'mill', 'slate')
@bb('lem_owner')
def _(c, h, s, i):
    c.fill(box(0, 0, 200, 100), 'lemon'); c.fill('112,100! 116,56 130,40 176,38 198,56 204,100!', 'slate'); [c.line(q, 'soot', 1.1) for q in ('128,60 134,76', '180,58 184,74', '186,48 196,40')]; c.fill(ell(196, 80, 10), 'soot'); c.fill(ell(114, 90, 10), 'soot'); [c.line(f'{190 + a},{36 - a} {193 + a},{28 - a} {189 + a},{22 - a}', 'tin', 1.6, a=.8) for a in (0, 5)]
    bust(c, 154, 36, .54, 'vermilion', 'white', 'soot'); head(c, 154, 34, .54, mouth='grin', eyes='wide', brow=1.4, mou='pencil', hat='straw', hatc='cream', hatb='vermilion'); arm(c, '126,64 116,72 112,58', (17, 14, 11), 'vermilion', k=.24, pose='open', r=-95, fx=True); arm(c, '182,64 192,72 193,50', (17, 14, 11), 'vermilion', k=.24, pose='open', r=-85); t = h
    if i == 2: t = 'HONESTEST.'
    H(c, t, 54, 8, 98, 50, 'showcard', 'vermilion', shade='white', sd=(.04, .05)); i == 2 and c.txt('Lem.', 84, 58, 30, 9, 'brush', 'soot', rise=4); c.fill(poly('0,70! 104,66! 102,92! 0,94!'), 'soot'); c.txt("Honest Lem's", 50, 76, 88, 11, 'showcard', 'lemon'); S(c, 'COMMERCE AT THE VIADUCT', 50, 87.6, 84, 4.4, 'gothic', 'white')
def gear(c, x, y, r, n=12, miss=(), col='tin'):
    p = ell(x, y, r * .8); 
    for j in range(n):
        if j in miss: continue
        a = 6.2832 * j / n; q = box(-r * .14, -r, r * .28, r * .4); q.transform(skia.Matrix.RotateRad(a)); q.offset(x, y); p = uni(p, q)
    c.shape(cut(p, ell(x, y, r * .28)), col, dk(col, .5), lt(col, .7), d=(-r * .1, -r * .1), b=r * .06, ln=dk(col, .6), lw=r * .03)
@bb('clem_owner')
def _(c, h, s, i):
    c.fill(box(0, 0, 200, 100), 'white'); c.fill(box(0, 0, 200, 100), 'bottle'); c.fill(ell(50, 60, 60), lt('bottle', .12)); bust(c, 50, 38, .56, 'lemon', 'white', 'bottle'); head(c, 50, 36, .56, mouth='smirk', eyes='side', turn=.7, brow=2, mou='tooth', hat='derby', hatc='bottle', hatb='lemon'); arm(c, '22,70 6,84 20,92', (18, 15, 12), 'lemon', k=.2, pose='fist', r=-10); arm(c, '80,72 92,86 90,66', (18, 15, 12), 'lemon', k=.26, pose='hold', r=-88)
    with c.at(94, 34, .5) as c: gear(c, 0, 0, 30, 12, (1, 2, 3, 5, 6, 8, 9, 10))
    H(c, h, 150, 8, 88, 54, 'showcard', 'lemon', shade='#0e251b', sd=(.05, .06)); c.fill(box(108, 70, 88, 22), 'lemon'); c.txt("HONESTER CLEM'S", 152, 77.6, 80, 9, 'showcard', 'bottle'); S(c, 'DIRECTLY ACROSS', 152, 88, 60, 4, 'gothic', 'bottle')
@bb('hold_on')
def _(c, h, s, i):
    c.fill(box(0, 0, 200, 100), 'navy'); c.rays(150, 48, 30, 180, '#2a4270', 34); c.fill(box(0, 0, 200, 6), 'orange'); c.fill(box(0, 94, 200, 6), 'orange')
    with c.at(142, 50, .92) as c: tyre(c, 50, 17)
    c.fill(ell(142, 50, 30), '#0d1322'); hand(c, 132, 58, .62, -14, 'fist', cuff='white', sleeve=None); c.shape('100,66! 128,42! 134,74! 118,82!', 'navy', '#0d1322', b=2); hand(c, 134, 57, .72, -10, 'fist', cuff='white'); c.shape('196,30! 201,28! 201,76! 194,74! 190,52', '#a08c68', 'chocolate', 'cream', b=1.4); [c.line(q, 'soot', .5) for q in ('196,30 188,24 190,14', '194,74 186,80 190,90', '190,52 182,54 178,49')]
    c.txt('HOLD ON', 52, 38, 88, 36, 'egyptian', 'orange', shade='#0d1322', sd=(.07, .08), rise=0); c.txt('GRIPWELL', 48, 74, 76, 12, 'egyptian', 'cream'); S(c, 'TIRES', 48, 86, 32, 5, 'egyptian', 'cream', track=.3)
@bb('round_when')
def _(c, h, s, i):
    c.fill(box(0, 0, 200, 100), 'mustard'); c.line(ell(150, 50, 40), 'soot', 9); c.line(ell(150, 50, 40), 'mustard', .6, dash=[2, 2]); c.line('150,4! 150,96!', 'soot', .3); c.line('102,50! 198,50!', 'soot', .3); c.fill(ell(150, 50, 1), 'soot'); bust(c, 108, 60, .34, 'slate', tie='soot'); head(c, 108, 58, .36, style='thin', specs=True, mouth='smile', eyes='closed', brow=.6, mou='tooth', turn=.6); arm(c, '122,82 134,86 140,66', (11, 9, 7), 'slate', k=.15, pose='pinch', r=-66); c.shape(poly('146,56! 150,50! 149,57!'), 'tin'); c.line('147,57! 150,50!', 'soot', .9); c.line('147,57! 188,40!', 'soot', .9)
    c.txt('EVERROUND', 52, 77, 82, 10, 'gothic', 'soot'); S(c, 'We checked.', 52, 90, 50, 6, 'mill', 'oxblood'); H(c, h, 48, 8, 86, 52, 'gothic', 'soot')
@bb('mule_kick')
def _(c, h, s, i):
    c.fill(box(0, 0, 200, 100), 'white'); c.fill(box(0, 80, 200, 20), 'bottle'); c.fill(ell(144, 46, 44), 'vermilion')
    with c.at(144, 56, .52) as c: mule_rear(c, 'bone')
    H(c, h, 50, 8, 88, 46, 'egyptian', 'bottle'); c.txt('WHITE MULE', 50, 66, 88, 11, 'egyptian', 'vermilion', shade='bottle', sd=(.06, .06)); S(c, 'GASOLINE', 50, 90, 60, 6, 'egyptian', 'white', track=.2); S(c, "THE KICK'S IN THE TANK", 50, 75.6, 80, 4.4, 'gothic', 'bottle')
@bb('hen_fresh')
def _(c, h, s, i):
    c.fill(box(0, 0, 200, 100), 'lemon'); c.rays(148, 90, 28, 170, '#eed878', off=.2); c.shape('100,90 118,78 150,74 184,78 198,90 190,99! 106,99!', 'mustard', 'tobacco', b=3); r = np.random.default_rng(2); [c.line(f'{x},{y} {x + 8},{y + a}', 'tobacco', .6) for x, y, a in zip(r.uniform(104, 184, 60), r.uniform(80, 97, 60), r.uniform(-4, 4, 60))]
    with c.at(134, 58, .76) as c: hen(c); c.fill(ell(40, -47, 7), 'white'); c.fill(ell(42.5, -43, 2.6), 'soot'); c.line('34,-60 44,-59 50,-54', 'oxblood', 2)
    c.shape(box(168, 62, 21, 26, 2), 'vermilion', 'oxblood', 'salmon', b=1.6); c.fill(box(168, 69, 21, 12), 'white'); c.txt('OIL', 178.5, 75, 15, 7, 'egyptian', 'vermilion'); c.shape('174,62! 174,58! 183,58! 183,62!', 'tin', 'slate'); c.shape(limb('186,60 194,53', [3, 1.6]), 'tin')
    H(c, h, 52, 8, 94, 48, 'showcard', 'vermilion', shade='white', sd=(.04, .05)); c.fill(box(0, 70, 96, 20), 'vermilion'); c.txt('RED HEN PETROLEUM', 48, 77.4, 88, 9, 'showcard', 'white'); S(c, 'Eggs also.', 48, 86.8, 30, 4.6, 'brush', 'lemon')
@bb('ferd_ask')
def _(c, h, s, i):
    c.fill(box(0, 0, 200, 100), 'mustard'); c.fill(box(0, 84, 200, 16), 'oxblood'); X = [92, 116, 158, 182]
    for x, f, k, y in ((93, pig, .40, 60), (182, horse, .52, 54)):
        with c.at(x, y, k) as c: f(c)
    with c.at(158, 60, .46) as c: cow(c, 'white', 'chocolate', 'open')
    with c.at(116, 66, .5) as c: hen(c, 'cream', 'ahead')
    for x, y, k in ((93, 71, 'salmon'), (160, 74, 'white'), (182.6, 74, 'chocolate')): hf = c.shape(limb(f'{x + 5},88 {x + 4},80 {x},{y}', [6, 5, 4.4]), k, dk(k), ln=dk(k, .7), lw=.3); c.shape(poly(f'{x - 2.6},{y + 2}! {x - 1.6},{y - 4}! {x + 1.6},{y - 4}! {x + 2.8},{y + 2}!'), 'soot', None, 'slate')
    c.shape(limb('126,84 134,74 138,58', [5, 6, 3]), 'cream', dk('cream'), ln='tobacco', lw=.3)
    bust(c, 42, 42, .58, 'brick', kind='apron'); head(c, 42, 40, .6, style='thin', hair='chocolate', jowl=.8, mouth='o', eyes='wide', brow=1.5, mou=None, turn=.2, old=.7); hand(c, 46, 98, .42, -92, 'point', cuff='brick'); H(c, h, 138, 6, 112, 32, 'chango', 'vermilion', shade='cream', sd=(.05, .05)); c.txt("Uncle Ferd's Potted Meat", 140, 92, 112, 8.5, 'showcard', 'mustard')
@bb('muir_sea', dust=.35)
def _(c, h, s, i):
    c.grad(None, ['cobalt', 'sky', 'cream'], 0, 70); c.fill(box(0, 62, 200, 40), 'mustard' if i == 0 else 'sand'); cloud(c, 60, 48, .3); bust(c, 146, 30, .44, 'navy', 'white', 'soot', 'uniform'); head(c, 146, 28, .46, hat='captain', hatc='white', hatb='navy', hair='bone', beard=.7, eyes='closed', brow=1, turn=-.6, nose=1.2); c.shape('112,48! 180,48! 176,86! 116,86!', 'navy', dk('navy'), b=3); [c.fill(ell(143, y, 1.3), 'gilt') and c.fill(ell(151, y, 1.3), 'gilt') for y in (56, 64, 72)]; c.shape(poly('90,14! 92,21! 131,30! 132,25!'), 'gilt', dk('gilt'), lt('gilt'), b=1); c.shape(poly('90,13! 92,22! 100,24! 99,15!'), 'tobacco', 'chocolate'); arm(c, '172,52 182,68 176,80', (14, 12, 10), 'navy', k=.17, pose='fist'); arm(c, '118,56 104,50 112,34', (14, 12, 9), 'navy', k=.17, pose='hold', r=-60)
    if i == 0: wheat(c, -4, 204, 104, 26, 230)
    else: c.shape('-10,80 40,72 100,82 150,74 210,80 210,110! -10,110!', '#c39a5c', '#8f6a38', '#e6c88c', d=(0, -4), b=4); wheat(c, 0, 90, 84, 10, 9)
    H(c, h, 52, 7, 96, 32, 'roman', 'white', shade='navy', sd=(.07, .07)); c.fill(box(8, 78, 92, 18, 1.5), 'cobalt'); c.line(box(9, 79, 90, 16, 1), 'white', .4); c.txt("Captain Muirhead's", 54, 83.4, 80, 5.4, 'script', 'white'); c.txt('SEA-TYPE FISH', 54, 91, 80, 5.6, 'roman', 'white')
def checks(c, p, a='vermilion', b='white', q=3):
    B = sp(p).getBounds(); c.clip(p); c.fill(p, b); [c.fill(box(B.left(), B.top() + j * q * 2, B.width(), q), a, .5) for j in range(int(B.height() / q / 2) + 1)]; [c.fill(box(B.left() + j * q * 2, B.top(), q, B.height()), a, .5) for j in range(int(B.width() / q / 2) + 1)]; c.un()
def dressed(c, x, y, k, **h): # somebody wearing the cloth
    with c.at(x, y, k) as c: p = sp('-24,58! 24,58! 56,76 78,104 84,220! -84,220! -78,104 -56,76'); c.shape('-17,14! 17,14! 18,60 22,84! -22,84! -18,60', h.get('skin', 'skin'), dk('skin')); checks(c, p, 'cobalt', 'cream', 8); c.shape(p, ('cream', 0), 'navy', None, d=(-10, -5), b=6) if 0 else c.soft(meet(p, sp('30,50! 90,90! 90,230! 50,230!')), 'navy', 9, .35, within=p); c.shape('-20,56! 0,66! 20,56! 14,82! 0,72! -14,82!', 'white', 'tin'); head(c, 0, 0, 1, **h)
@bb('flour_shirt')
def _(c, h, s, i):
    c.fill(box(0, 0, 200, 100), 'cream'); c.fill(box(0, 0, 200, 100), 'mustard'); c.fill(ell(142, 46, 64, 52), '#dcb558')
    dressed(c, 108, 44, .27, style='slick', mouth='smile', mou='brush'); dressed(c, 130, 50, .23, style='bob', hair='tobacco', mouth='laugh', eyes='happy'); dressed(c, 152, 40, .26, style='bun', hair='tobacco', mouth='smile', lips='brick'); dressed(c, 176, 46, .25, style='bald', hair='bone', old=1, mouth='grin'); q = poly('84,74! 200,74! 200,100! 78,100!'); checks(c, q, 'cobalt', 'cream', 2.2); c.soft(box(80, 73, 122, 3), 'navy', 1, .3)
    for x in (106, 130, 154, 180): c.shape(ell(x, 81, 8.5, 2.8), 'white', 'tin', b=.6); c.fill(ell(x, 80.6, 5.5, 1.6), 'bone')
    c.shape('140,80 142,68 150,66 158,68 160,80', 'tobacco', 'chocolate', 'ochre', b=1.4); H(c, h, 42, 8, 74, 50, 'egyptian', 'cobalt', shade='cream', sd=(.04, .05)); c.txt('GOLDEN ACRE', 42, 72, 72, 8, 'egyptian', 'cream', shade='cobalt'); S(c, 'FLOUR, IN SIX PRINTS', 41, 86, 68, 4.6, 'gothic', 'cobalt')
@bb('goose_rumour')
def _(c, h, s, i):
    c.grad(None, ['cobalt', '#5f86bd', 'sky']); [cloud(c, x, y, k, 'white', '#a9c4d8') for x, y, k in ((20, 88, .5), (70, 94, .6), (180, 90, .6))]; c.shape('104,80 106,64 122,58 150,56 178,58 192,64 192,80 186,86 110,86', 'ochre', 'chocolate', '#e8c58a', d=(-3, -5), b=4); [c.line(f'{x},60 {x + 5},66 {x + 4},72', '#ecd09a', 1.4) for x in (122, 140, 158, 174)]; c.soft(ell(148, 98, 40, 2.4), 'navy', 2, .4); c.soft(ell(148, 55, 30, 1.6), 'chocolate', 1.4, .5)
    with c.at(150, 32, .74) as c: goose(c)
    H(c, h, 50, 9, 88, 42, 'script', 'white', shade='navy', sd=(.04, .05)); c.txt('Goose Down Flour', 50, 64, 84, 9, 'script', 'white'); S(c, 'We heard it from a baker.', 50, 77, 66, 5.4, 'mill', 'navy')
@bb('lard_lord')
def _(c, h, s, i):
    c.fill(box(0, 0, 200, 100), 'oxblood'); c.fill(ell(152, 52, 44, 54), '#51120f'); c.line(ell(152, 52, 44, 54), 'gilt', 1.6); c.line(ell(152, 52, 41.5, 51), 'gilt', .5); q = ell(152, 52, 41, 50.5); c.clip(q); c.shape('104,104! 110,74 134,64 170,64 194,74 200,104!', 'white', 'tin', b=4); [c.fill(limb(f'{x},{y} {x + 1},{y + 4}', [1.6, .4]), 'soot') for x, y in ((118, 82), (128, 74), (124, 92), (138, 80), (166, 80), (176, 74), (182, 86), (170, 92), (190, 94), (112, 94), (142, 92), (158, 94))]; c.shape('140,66! 152,74 164,66! 158,86 152,100 146,86', 'vermilion', 'oxblood'); c.shape(ell(152, 80, 4.4), 'gilt', dk('gilt'), lt('gilt'))
    with c.at(152, 42, .62) as c: pig(c); c.line(ell(13, -10, 11), 'gilt', 2.2); c.fill(ell(13, -10, 10), 'white', .25); c.line('24,-8 40,20 38,52', 'gilt', 1.2); c.c.translate(0, -8); c.c.scale(.7, .7); hats(c, 'crown', 'gilt', y=-12)
    c.un(); H(c, h, 52, 9, 90, 48, 'roman', 'cream', shade='soot', sd=(.05, .06)); c.rule(12, 64, 92, 'gilt', .8, 'swell'); c.txt('Lord Lardington’s', 52, 75, 84, 9, 'spencerian', 'gilt', stretch=1.7); S(c, 'PURE LARD', 52, 90, 56, 6.5, 'roman', 'cream', track=.1)
@bb('pancake_up')
def _(c, h, s, i):
    c.fill(box(0, 0, 200, 100), 'cream'); c.fill(box(0, 90, 200, 10), 'brick'); bust(c, 132, 62, .52, 'brick', kind='apron'); head(c, 132, 58, .54, eyes='up' if i < 2 else 'closed', brow=1.6 if i < 2 else 0, mouth='o' if i < 2 else 'flat', style='thin', hair='tobacco', mou='walrus', hat='chef', nose=1.3, jowl=.5)
    if i == 2: c.shape('100,27 112,20 132,17 152,20 165,28 160,34 146,28 132,27 116,29 106,38', 'ochre', 'chocolate', '#f0cf8a', b=1.6); c.line('104,36 103,46', 'ochre', 2.4)
    arm(c, '158,92 178,96 176,78', (16, 13, 10), 'brick', k=.2, pose='fist', r=-80); c.shape(ell(176, 60, 17, 4), 'soot', None, 'slate'); c.fill(ell(176, 59.2, 14, 2.6), '#3a3532'); c.shape(limb('176,64 176,76', [3, 3]), 'soot')
    H(c, h, 52, 12, 86, 42, 'showcard', 'brick'); c.txt("Pa Tuttleby's", 50, 70, 80, 9, 'brush', 'soot'); S(c, 'PANCAKES', 50, 82, 52, 6, 'showcard', 'brick', track=.1)
@bb('brek_hear')
def _(c, h, s, i):
    c.fill(box(0, 0, 200, 100), 'orange'); c.rays(130, 70, 24, 190, '#e5863a'); L = [(92, dict(style='slick', mou='brush', brow=1.4, eyes='wide', mouth='flat'), 'navy', 'suit', 1), (118, dict(style='bun', hair='tobacco', lips='vermilion', mouth='o', brow=1), 'teal', 'dress', -1), (144, dict(style='bald', hair='bone', old=1, brow=1.2, mouth='o', mou='walrus'), 'slate', 'suit', 1), (170, dict(style='bob', mouth='flat', brow=1, eyes='side'), 'rose', 'dress', 1)]
    for x, h_, col, kd, g in L: bust(c, x, 48, .27, col, kind=kd); head(c, x, 46, .3, turn=.3 * g, **h_); arm(c, f'{x + g * 17},76 {x + g * 21},66 {x + g * 15},52', (7, 6, 5), col, k=.11, pose='open', r=-90 - g * 28, fx=g > 0)
    c.fill('78,78! 200,78! 200,100! 74,100!', 'white'); [c.shape(f'{x - 7},78! {x + 7},78! {x + 5},84 {x - 5},84', 'cobalt', 'navy', b=.8) and c.fill(ell(x, 78, 7, 1.7), 'mustard') for x in (92, 118, 170)]; c.shape(box(134, 60, 20, 27, 1), 'cobalt', 'navy', b=1.4); c.txt('BREK-O', 144, 68, 17, 6, 'gothic', 'orange'); c.fill(ell(144, 79, 6, 4), 'cream'); H(c, h, 40, 10, 72, 46, 'gothic', 'cobalt'); c.txt("I'm eating Brek-O.", 38, 74, 66, 7, 'script', 'white'); S(c, 'HEALTH FLAKES', 38, 88, 50, 5, 'gothic', 'cobalt')
@bb('percolator_eyes')
def _(c, h, s, i):
    c.fill(box(0, 0, 200, 100), 'chocolate'); 
    for x in (112, 164): c.soft(ell(x, 42, 30), 'lemon', 9, .55); c.shape(ell(x, 42, 23), 'white', 'mustard', d=(3, 5), b=6); c.line(ell(x, 42, 23), 'soot', 1.6); c.shape(ell(x + (138 - x) * .10, 44, 9.5), 'soot'); c.fill(ell(x - 4, 40, 2.8), 'white'); [c.line(f'{x + a},{42 + b} {x + a * .6},{42 + b * .7}', 'vermilion', .5) for a, b in ((-20, 6), (-21, 2), (20, 6), (21, 0))]; c.shape(limb(f'{x - 24},22 {x},14 {x + 24},20', [2, 5, 2]), 'soot')
    H(c, h, 44, 10, 78, 38, 'showcard', 'cream', shade='soot', sd=(.05, .06)); S(c, 'Are you?', 44, 60, 50, 8, 'showcard', 'vermilion'); c.fill(box(0, 80, 200, 20), 'vermilion'); c.txt("PERCOLATOR PETE'S COFFEE", 100, 90, 182, 11, 'showcard', 'cream')
@bb('contrition_bank')
def _(c, h, s, i):
    c.grad(None, ['cobalt', '#16356c']); c.grad(box(0, 72, 200, 28), ['white', 'sky']); arm(c, '96,-14 112,20 122,42', (30, 26, 22), 'soot', k=.55, pose='down', r=18); 
    c.fill(ell(148, 74, 46, 9), 'sky'); c.shape(limb('214,96 184,84 172,66', [30, 25, 21]), 'soot', 'soot', 'slate', b=2); hand(c, 172, 66, .55, 208, 'down', cuff='white'); c.shape(box(134, 45, 26, 12, 4), 'white', 'sky', b=2); c.txt('CONTRITION', 147, 51, 22, 3, 'cinzel', 'cobalt'); r = np.random.default_rng(5)
    for x, y, q in zip(r.normal(146, 22, 46), r.normal(68, 9, 46), r.uniform(1.5, 6, 46)): c.fill(ell(x, y, q), 'white', .55); c.line(ell(x, y, q), 'white', .3); c.fill(ell(x - q * .3, y - q * .3, q * .22), 'white')
    H(c, h, 52, 10, 92, 46, 'cinzel', 'white'); c.txt('Contrition Soap', 52, 86, 88, 10, 'cinzel', 'cobalt')
@bb('blizzard_white')
def _(c, h, s, i):
    c.grad(None, ['#5f93b0', 'sky', 'white'], 0, 90); c.fill('0,90 80,86 200,89! 200,100! 0,100!', 'sage'); c.line('84,16 140,24 200,17', 'soot', .6); c.shape('100,19! 140,24 184,20! 186,54 180,82! 160,78 136,84 104,80! 98,50', 'white', '#a9bfca', d=(-6, -4), b=5); [c.line(q, '#b6c7cf', 1) for q in ('116,24 118,50 114,78', '144,26 148,54 143,80', '168,23 166,50 170,78')]; [c.shape(box(x, y - 3, 1.8, 7, .7), 'ochre', 'tobacco', b=.4) for x, y in ((102, 19), (140, 24), (182, 20))]; k = (.16, .34, .34)[i]
    with c.at(190 - i * (6 if i == 1 else 6), 7 + i * 2, 1, 0) as c: cloud(c, 0, 0, k, '#6b5038', '#2e2118')
    H(c, h, 46, 8, 84, 46, 'condensed', 'navy'); c.fill(box(0, 66, 92, 22), 'cobalt'); c.txt('BLIZZARD', 46, 74, 80, 10, 'condensed', 'white'); S(c, 'WASHING POWDER', 46, 84, 66, 4.6, 'condensed', 'sky')
@bb('bonny_scrape')
def _(c, h, s, i):
    c.fill(box(0, 0, 200, 100), 'navy'); q = sp('104,-6! 98,16 104,40 100,52 108,64 116,84 140,96 176,92 200,74 206,60! 206,-6!'); c.shape(q, 'skin', dk('skin', .35), lt('skin', .6), d=(6, -5), b=6); c.clip(q); c.fill('168,-6! 206,-6! 206,60! 190,66 176,40', dk('skin', .3), .5); c.un(); c.fill('112,38! 124,34 136,37 148,35 162,41! 146,46 130,47', 'brick'); c.line('112,39 130,41 146,40 164,41', 'oxblood', .9); c.line('126,60 138,63 150,60', dk('skin', .4), 1); c.soft(ell(134, 76, 14, 8), lt('skin', .7), 4, .8); c.line('136,87 150,90 164,87', '#b2281c', .9); [c.line(ell(150 + a, 89.5, .5, .8), '#b2281c', .5) for a in (-2, 4)]
    with c.at(94, 66, .9, -34) as c: c.shape(box(-15, -4, 30, 7, 1.5), 'tin', 'slate', 'white', b=1); [c.fill(box(-14 + a * 4, 2.5, 2.4, 1.4), 'white') for a in range(7)]; c.shape(box(-2.2, 3, 4.4, 26, 1.6), 'tin', 'slate', 'white', b=1)
    if i == 1: c.line(skia.Path(limb('116,42 92,47 78,52', [5, 7, 5])), '#2b2b2f', .7); [c.line(f'{80 + a * 3},{48 - a * .7}! {83 + a * 3},{53 - a * .9}!', '#2b2b2f', .5) for a in range(11)]; [c.line(f'{77 + a},50 {72 + a},44 {78 + a},38 {73 + a},30', '#2b2b2f', .5) for a in (0, 3)]
    if i < 2: H(c, h, 48, 8, 84, 50, 'deco', 'white')
    else: H(c, 'A SCRAPE.', 48, 8, 84, 20, 'deco', 'white', lines=1); c.fill(poly('6,30! 92,29! 92,57! 7,58!'), mix('navy', 'slate', .35))
    c.txt('BONNY BLADE', 42, 74, 66, 9, 'deco', 'white') if i < 2 else (c.fill(box(8, 68, 38, 12), mix('navy', 'slate', .35)), c.txt('BLADE', 66, 74, 34, 9, 'deco', 'white')); S(c, 'RAZORS', 46, 87, 34, 5, 'deco', 'white', track=.2)
@bb('overalls_steer')
def _(c, h, s, i):
    c.fill(box(0, 0, 200, 100), 'cream'); c.fill('0,86 90,82 200,86! 200,100! 0,100!', 'ochre'); [cloud(c, x, y, k, '#dcbf8c', 'ochre') for x, y, k in ((116, 88, .3), (184, 88, .34), (150, 92, .4))]
    with c.at(158, 34, .62, 152) as c: steer(c, 'chocolate')
    n = 'navy'; c.shape(limb('112,58 104,76 90,92', [14, 11, 11]), n, dk(n), lt(n, .3), b=1.6); c.shape(limb('124,60 134,76 136,94', [14, 11, 11]), n, dk(n), lt(n, .3), b=1.6); c.shape('104,64 106,46 110,36! 132,34! 134,50 132,66 118,70', n, dk(n), lt(n, .3), b=2); c.line(box(113, 40, 12, 10, 1), 'mustard', .6, dash=[1, .7]); c.shape(limb('112,38 120,22 136,24', [4, 3.6, 3.6]), n, dk(n), lt(n)); c.shape(limb('130,36 144,32 152,40', [4, 3.6, 3.6]), n, dk(n), lt(n)); [c.shape(ell(x, y, 1.6), 'gilt', dk('gilt')) for x, y in ((112, 38), (130, 36), (137, 24), (153, 41))]; c.line('108,66! 118,70! 130,66!', 'mustard', .5, dash=[1, .7])
    H(c, h, 48, 7, 86, 52, 'egyptian', 'navy'); c.txt('Bulldogger', 46, 72, 78, 11, 'brush', 'brick'); S(c, 'OVERALLS', 46, 91, 50, 6, 'egyptian', 'cream', track=.1)
@bb('dapper_two')
def _(c, h, s, i):
    c.fill(box(0, 0, 200, 100), 'rose'); c.fill(box(0, 88, 200, 12), 'plum'); c.shape(box(146, 14, 46, 74), 'slate', '#2c3236', b=3); c.fill(box(152, 34, 30, 54), '#1a1d22'); c.shape(poly('152,34! 164,38! 164,92! 152,88!'), 'tobacco', 'chocolate'); c.fill(box(148, 17, 42, 12), 'cream'); c.txt('LOANS', 169, 23, 34, 8, 'gothic', 'soot'); [c.shape(ell(x, y, 3.4), 'gilt', dk('gilt'), lt('gilt'), b=.8) for x, y in ((143, 15), (138, 23), (148, 23))]
    X = 122; [c.shape(limb(q, [9, 7.6, 7]), k, dk(k), b=1.2) for q, k in (('118,62 112,74 104,86', 'white'), ('124,62 130,74 138,86', 'white'))]; c.line('118,64 112,74 104,86', 'salmon', .4); [c.line(f'{a},82 {a + 4},84', 'soot', 1) for a in (103, 134)]; c.shape('102,86! 109,86! 110,90! 98,90!', 'soot'); c.shape('135,86! 142,85 148,90! 134,90!', 'soot'); c.shape('110,40 121,36 132,40 135,54 133,68! 110,68! 108,54', 'navy', dk('navy'), lt('navy'), b=2); head(c, 122, 24, .3, hat='fedora', hatc='slate', brow=1, eyes='closed', mouth='flat', mou='pencil', turn=.7, neck=True); c.shape(limb('131,44 142,54 150,56', [7, 6, 5]), 'navy', dk('navy')); hand(c, 150, 56, .1, 0, 'flat'); c.shape(limb('111,44 104,56 100,64', [7, 6, 5]), 'navy', dk('navy')); hand(c, 100, 64, .1, 100, 'fist')
    H(c, h, 46, 8, 80, 50, 'deco', 'cream', shade='plum', sd=(.05, .05)); c.txt("Mr. Dapper's", 46, 70, 76, 9, 'script', 'plum'); S(c, 'TWO-PANTS SUIT', 46, 82, 62, 5, 'deco', 'plum')
def doorman(c, x, y, k):
    with c.at(x, y, k) as c: legs(c, 0, 110, 70, 'oxblood', w=24); c.shape('-26,54 -10,50 10,50 26,54 26,90 32,128! -32,128! -26,90', 'oxblood', dk('oxblood'), lt('oxblood'), b=4); [c.fill(ell(g * 8, q, 2.2), 'gilt') for g in (-1, 1) for q in (62, 74, 86, 98)]; [c.shape(ell(g * 25, 55, 8, 4), 'gilt', dk('gilt')) for g in (-1, 1)]; head(c, 0, 20, .56, hat='station', hatc='oxblood', hatb='gilt', mouth='smile', eyes='closed', mou='handle', hair='tin', jowl=.4, neck=True); c.shape(limb('24,60 44,70 58,64', [14, 11, 9]), 'oxblood', dk('oxblood')); hand(c, 58, 64, .2, -8, 'hold', 'white'); c.shape(limb('-24,60 -36,84 -14,96', [14, 11, 9]), 'oxblood', dk('oxblood')); hand(c, -14, 96, .2, 10, 'flat', 'white')
@bb('splendide_was')
def _(c, h, s, i):
    c.grad(None, ['gilt', 'cream'], 0, 80); c.fill(box(0, 84, 200, 16), '#57504a'); r = np.random.default_rng(8)
    for x in np.arange(108, 200, 6.5): c.shape(poly([(x, 88), (x + r.uniform(1, 3), 80 - r.uniform(0, 5)), (x + 7, 80 - r.uniform(0, 4)), (x + 9, 88)]), ('bone', 'brick', 'tin')[int(x) % 3], 'slate', b=1)
    c.shape(poly('158,22! 188,22! 188,88! 158,88!'), 'gilt', dk('gilt'), lt('gilt'), b=1.5); c.fill(box(162, 26, 22, 62), 'sky'); cloud(c, 173, 48, .16); c.shape(poly('162,26! 152,31! 152,93! 162,88!'), 'oxblood', dk('oxblood')); c.fill(ell(154, 60, 1), 'gilt'); doorman(c, 124, 20, .4); H(c, h, 54, 7, 98, 52, 'deco', 'oxblood'); c.txt('Hotel Splendide', 52, 74, 90, 10.5, 'script', 'oxblood'); S(c, 'DALLAS.  LOBBY INTACT.', 52, 91, 74, 5, 'deco', 'cream')
@bb('sheep_count')
def _(c, h, s, i):
    c.grad(None, ['#0d1428', 'navy']); c.shape(ell(180, 18, 10), 'lemon', 'mustard', b=2); c.fill(ell(184, 15, 9), '#101a33'); r = np.random.default_rng(3); [c.fill(star(x, y, 1, .4, 4), 'lemon') for x, y in zip(r.uniform(4, 196, 26), r.uniform(3, 40, 26))]; [cloud(c, x, y, k, '#dfe6ee', '#6d7f9d') for x, y, k in ((104, 80, .6), (190, 82, .56), (150, 88, .7))]; c.shape('96,66 100,58 190,58 196,66 194,78 98,78', 'white', '#8fa0bb', b=3); c.shape('96,64 98,48 116,46 124,52 122,64', 'white', '#a9b6ca', b=3); head(c, 112, 48, .34, r=-78, style='thin', hair='tin', jowl=1, mou='walrus', eyes='closed', mouth='smile', old=.6); c.shape('126,64 130,48 146,40 168,42 184,54 190,68 126,70', 'gilt', dk('gilt'), lt('gilt'), d=(-4, -5), b=4); [c.line(f'{130 + a * 11},{66} {134 + a * 11},{48 + abs(a - 2) * 3}', dk('gilt'), .7) for a in range(6)]
    t = 'NYSE'; c.line(skia.Path(sp('118,10 130,22 116,34 134,42 154,30 170,40 186,46 196,60', False)), 'cream', 3.4, cap=False); [c.txt(w_, x, y, 9, 1.7, 'typewriter', 'soot') for w_, x, y in (('4 1/8', 129, 21.5), ('2 1/2', 133, 41), ('1', 152, 31), ('1/4', 172, 41), ('0', 190, 50))]
    H(c, h, 48, 8, 86, 42, 'script', 'lemon'); c.txt('Slumbereze', 46, 70, 78, 12, 'script', 'white'); S(c, 'EXTRA FIRM FOR THE GUILTY', 46, 88, 82, 5, 'federo', 'lemon')
@bb('alibi_agency')
def _(c, h, s, i):
    c.fill(box(0, 0, 200, 100), 'navy'); q = sp('100,52! 124,30 148,24 172,30 196,52! 172,72 148,78 124,72'); c.fill(q, 'lemon'); c.clip(q); c.fill(ell(148, 54, 20), 'cobalt'); c.fill(ell(148, 54, 9), 'soot'); c.fill(ell(142, 60, 3), 'white'); c.fill(box(96, 14, 110, 36), 'navy'); c.un(); c.line('100,52 124,50.5 148,50 172,50.5 196,52', 'lemon', 2); c.line(q, 'lemon', 1.6); [c.line(f'{148 + a * 11},{51}! {148 + a * 13.4},{61 - abs(a) * 1.6}!', 'lemon', 1.4) for a in range(-3, 4)] if 0 else None; c.line('110,34 148,14 186,34', 'lemon', 2.4)
    H(c, h, 48, 9, 84, 50, 'deco', 'lemon'); c.txt('DROWSE', 48, 74, 64, 12, 'deco', 'white'); S(c, 'DETECTIVE AGENCY', 48, 89, 72, 5, 'gothic', 'white')
@bb('gassaway_one')
def _(c, h, s, i):
    c.fill(box(0, 0, 200, 100), 'oxblood'); q = sp('110,-10! 104,20 112,50 108,70 126,104! 206,104! 206,-10!'); c.shape(q, 'skin', dk('skin'), b=5, d=(5, 0)); c.clip(q); m = sp('132,20 156,10 184,8 210,10! 210,96! 190,92 160,86 138,66 128,42'); c.fill(m, 'brick'); q2 = sp('138,24 160,16 210,16! 210,88! 188,84 164,78 146,62 137,42'); c.fill(q2, '#35090a'); c.clip(q2)
    [c.shape(f'{x},8! {x + 10},8! {x + 9.4},{30 - (150 < x) * -1} {x + 5},33 {x + .6},30', 'white', '#b9b4a4', b=1.4) for x in range(140, 206, 11)]; c.shape('152,96 160,60 186,52 212,60 212,100', 'vermilion', 'oxblood', 'salmon', b=5); c.un(); c.shape('116,6 140,-2 170,-6 210,-4 210,6 176,2 150,6 128,16', 'bone', 'tin', b=2); c.un()
    H(c, h, 54, 9, 92, 56, 'roman', 'cream', shade='soot', sd=(.05, .06)); c.txt('GASSAWAY', 52, 80, 86, 11, 'roman', 'gilt', shade='soot'); S(c, 'FOR SENATE', 52, 93, 50, 4.4, 'roman', 'cream', track=.15)
@bb('gassaway_two')
def _(c, h, s, i):
    c.fill(box(0, 0, 200, 100), 'oxblood'); c.shape('-6,104! -6,40 30,30 70,36! 84,60 96,104!', 'soot', None, 'slate', d=(-3, -3), b=4); c.shape('-6,18 26,14 44,24 40,60 20,80 -6,84!', 'skin', dk('skin'), lt('skin'), b=4); c.shape('-6,8 14,0 36,4 48,20 44,40 36,24 -6,20!', 'bone', 'tin', b=3); c.shape(ell(38, 42, 6, 9), 'skin', dk('skin'), b=2); c.shape('30,70! 52,60! 66,78! 40,100!', 'white', 'tin'); c.line('66,84 84,94 100,88', 'gilt', 1.4); arm(c, '58,66 84,76 94,56', (22, 18, 15), 'soot', k=.36, pose='point', r=-84); c.txt('and furthermore,', 154, 30, 74, 12, 'mill', 'cream'); c.para('it is my considered view, and I have considered it at length, that the question of the hour, or of any hour, being a question upon which this great State has every right to a full and patient answer, may be divided conveniently into eleven parts, of which the first', 124, 46, 66, 2.6, 'mill', 'gilt'); S(c, '(continued from previous board)', 150, 11, 70, 3.6, 'mill', 'gilt'); S(c, 'W. AMBROSE GASSAWAY', 156, 95, 72, 4, 'roman', 'cream')
def mabry(c, x, y, k, side): bust(c, x, y, k, 'navy', 'white', 'brick'); head(c, x, y, k, style='slick', hair='tobacco', mouth='grin', eyes='open', brow=.8, jowl=.5, turn=.5 * side)
@bb('mabry_for')
def _(c, h, s, i):
    c.fill(box(0, 0, 200, 100), 'cream'); c.fill(box(0, 0, 200, 8), 'brick'); c.fill(box(0, 92, 200, 8), 'navy'); mabry(c, 48, 42, .62, 1); arm(c, '84,88 104,96 110,76', (24, 20, 16), 'navy', k=.34, pose='open', r=-88); H(c, 'MABRY IS', 160, 13, 66, 20, 'egyptian', 'navy', lines=1); c.txt('FOR IT', 164, 52, 58, 26, 'egyptian', 'brick', shade='navy', sd=(.06, .06)); S(c, 'TOLBERT MABRY FOR GOVERNOR', 154, 80, 80, 6, 'gothic', 'navy')
@bb('mabry_against')
def _(c, h, s, i):
    c.fill(box(0, 0, 200, 100), 'cream'); c.fill(box(0, 0, 200, 8), 'navy'); c.fill(box(0, 92, 200, 8), 'brick'); mabry(c, 152, 42, .62, -1); arm(c, '116,88 96,96 90,76', (24, 20, 16), 'navy', k=.34, pose='open', r=-92, fx=True)
    if i == 0: H(c, 'MABRY IS', 40, 13, 66, 20, 'egyptian', 'navy', lines=1); c.txt('AGAINST IT', 37, 52, 64, 26, 'egyptian', 'brick', shade='navy', sd=(.06, .06))
    else: H(c, h, 38, 13, 66, 54, 'egyptian', 'navy')
    S(c, 'TOLBERT MABRY FOR GOVERNOR', 44, 80, 80, 6, 'gothic', 'navy')
@bb('rudge_reward', holes=5)
def _(c, h, s, i):
    c.fill(box(0, 0, 200, 100), 'mustard'); c.line(box(3, 3, 194, 94), 'soot', 1.2); bust(c, 146, 46, .84, 'tobacco', 'bone', 'soot', 'uniform', 1.1); head(c, 146, 42, .84, hat='cowboy', hatc='bone', hatb='soot', jowl=1.3, brow=-1, mou='walrus', mouth='flat', hair='tobacco', nose=1.2, hy=8); c.shape(star(116, 91, 9, 4.2, 5), 'gilt', dk('gilt', .5), lt('gilt', .6), b=1, ln='soot', lw=.4); c.txt('WANTED:', 46, 18, 78, 17, 'egyptian', 'soot'); c.txt('YOUR VOTE', 46, 41, 78, 18, 'egyptian', 'vermilion', shade='soot', sd=(.05, .05)); c.txt('SHERIFF BULL RUDGE', 46, 62, 78, 9, 'egyptian', 'soot'); S(c, 'DEAD OR ALIVE.', 46, 77, 60, 6.5, 'gothic', 'soot'); c.fill(box(8, 86, 7, 8), 'cream'); head(c, 11.5, 90, .055, hat='fedora'); S(c, 'some outlaw', 23, 91.5, 13, 1.8, 'mill', 'soot')
@bb('clodfelter_grow')
def _(c, h, s, i):
    c.grad(None, ['sky', 'cream'], 0, 80); c.fill('0,84 200,80! 200,100! 0,100!', 'sage'); c.fill(box(104, 16, 88, 62), 'white'); c.line(box(104, 16, 88, 62), 'soot', .8); [c.line(f'{108},{y}! 188,{y}!', 'sky', .4) for y in range(26, 76, 8)]; c.line('110,72! 122,64! 132,66! 146,50! 158,46! 170,30! 176,24!' if i == 0 else '110,22! 122,30! 132,28! 146,44! 158,50! 170,66! 180,76!', 'vermilion', 1.8); c.fill(poly('172,21! 183,18! 181,29!') if i == 0 else poly('174,75! 186,84! 186,71!'), 'vermilion')
    if i: c.shape(ell(168, 90, 30, 8), '#14110f', None, 'tobacco'); c.fill(poly('150,74! 192,74! 192,79! 152,79!'), 'cream', 0); [c.line(f'{140 + a * 18},96! {141 + a * 18},82!', 'tobacco', 1) for a in range(4)]
    bust(c, 80, 52, .46, 'slate', tie='gilt'); head(c, 80, 48, .48, jowl=1.1, mouth='grin', hat='topper', hatc='soot', hatb='gilt', mou='handle', hair='tobacco'); arm(c, '98,78 108,80 116,66', (14, 12, 9), 'slate', k=.2, pose='point', r=-30); w = h.split(' (')[0]; t = 'WATCH US GROW'
    c.txt('WATCH', 30, 14, 52, 13, 'roman', 'soot', shade='gilt', sd=(.05, .05)); c.txt('US', 30, 33, 26, 13, 'roman', 'soot', shade='gilt', sd=(.05, .05)); c.txt('GROW', 28, 52, 46, 14, 'roman', 'soot', shade='gilt', sd=(.05, .05))
    if i: c.fill(poly('10,26! 50,25! 51,41! 9,42!'), 'white'); c.txt('IT', 30, 33.5, 22, 14, 'hand', 'vermilion')
    S(c, 'MAYOR PURVIS CLODFELTER', 36, 72, 62, 5, 'gothic', 'soot'); S(c, 'WELCOMES YOU TO JOPLIN', 36, 80, 62, 5, 'gothic', 'soot')
@bb('gusher_neighbour')
def _(c, h, s, i):
    c.grad(None, ['gilt', 'cream'], 0, 46); c.fill(box(0, 46, 200, 8), 'sage'); c.fill(box(0, 54, 200, 46), 'tobacco'); [c.fill(sp(q), k, .7) for q, k in (('0,64 60,60 130,66 200,62 200,68! 0,72!', 'chocolate'), ('0,80 90,76 200,82 200,88! 0,88!', '#6d4422'))]; c.shape('112,92 124,84 160,82 192,86 198,98! 108,98!', '#0f0c0a'); derrick(c, 132, 50, 46, 'soot'); c.line('132,50 132,62 144,72 160,80', 'soot', 2.4); c.line('132,50 132,62 144,72 160,80', 'tin', .8); c.line('160,82 176,72 182,60 182,48', 'soot', 2.4) if 0 else None
    c.shape(poly('166,50! 166,36! 176,28! 186,36! 186,50!'), 'white', 'tin'); c.fill(poly('163,37! 176,26! 189,37!'), 'brick'); c.fill(box(173, 42, 6, 8), 'soot'); c.line('151,20! 151,56!', 'soot', .5); c.line(poly('148,40! 200,40!'), 'soot', .3); [c.fill(box(x, 40, 1, 12), 'chocolate') for x in range(150, 200, 6)]
    H(c, h, 56, 6, 100, 38, 'roman', 'bottle'); c.txt('There was.', 52, 69, 70, 13, 'mill', 'cream'); S(c, 'CONSOLIDATED PROVIDENCE', 54, 86, 94, 6.4, 'roman', 'cream')
@bb('duster_foot')
def _(c, h, s, i):
    c.fill(box(0, 0, 200, 100), 'mustard'); derrick(c, 186, 98, 92, 'soot', -9); bust(c, 138, 46, .56, 'slate', kind='overall', tie='navy'); head(c, 138, 42, .56, hat='fedora', hatc='tobacco', mouth='grin', eyes='wide', brow=1.4, mou='brush', hair='tobacco'); arm(c, '112,78 98,86 100,62', (17, 14, 11), 'slate', k=.25, pose='hold', r=-88)
    with c.at(102, 46, .32) as c: bottle(c, 'sky', liquid='chocolate', kind='jar', cap='tin'); c.fill(box(-23, -58, 46, 55, 4), 'chocolate', .85); c.soft('-15,-55! -12,-55! -12,-8! -15,-8!', 'white', 1, .7)
    if i < 2: H(c, 'ONE MORE FOOT', 46, 8, 80, 46, 'egyptian', 'soot', lines=2); S(c, 'DUSTER No. 4', 46, 66, 70, 8, 'egyptian', 'vermilion')
    else: H(c, 'DUSTER No. 5.', 46, 8, 80, 16, 'egyptian', 'vermilion', lines=1); H(c, 'ONE MORE FOOT', 46, 28, 80, 36, 'egyptian', 'soot', lines=2)
    S(c, 'BUY BEFORE WE STOP.', 46, 78 if i != 1 else 74, 74, 5, 'gothic', 'soot')
    if i == 1: r = np.random.default_rng(1); [([c.line(f'{4 + x * 4.1 + a * .75},{81 + y * 4.4 + r.uniform(-.3, .3)}! {4 + x * 4.1 + a * .75 + r.uniform(-.2, .2)},{84.2 + y * 4.4}!', 'oxblood', .32) for a in range(4)], c.line(f'{3.6 + x * 4.1},{84 + y * 4.4}! {6.8 + x * 4.1},{81.4 + y * 4.4}!', 'oxblood', .32)) for x in range(23) for y in range(4)]
@bb('crystals_shoulder')
def _(c, h, s, i):
    c.fill(box(0, 0, 200, 100), 'cobalt'); c.fill(ell(150, 56, 50, 56), '#3b69aa'); bust(c, 150, 42, .56, 'tobacco', tie='oxblood'); head(c, 150, 38, .56, eyes='down', brow=.8, mouth='o', style='slick', hair='rust', nose=1.3, turn=-.5, ear=True, wide=1.05); arm(c, '122,72 108,88 122,92', (17, 14, 12), 'tobacco', k=.24, pose='hold', r=-24); c.shape(poly('112,60! 138,55! 143,82! 118,88!'), 'white', 'tin', b=2); c.para('I could not\nlift my arm.\nNow I (pause)', 116, 65, 24, 2.2, 'typewriter', 'soot'); hand(c, 126, 93, .22, -50, 'hold'); arm(c, '180,72 190,48 184,14', (17, 14, 11), 'tobacco', k=.24, pose='open', r=-96); H(c, h, 48, 8, 86, 38, 'gothic', 'white'); c.para('Now I can lift it\nand put it down.', 10, 54, 80, 5.6, 'mill', 'sky'); c.fill(box(6, 78, 92, 15), 'white'); S(c, "DR. PURCELL'S VITALITY CRYSTALS", 52, 83, 86, 5, 'gothic', 'cobalt'); S(c, 'XEDK', 52, 89.6, 20, 3, 'gothic', 'vermilion', track=.4)
@bb('radium_rise')
def _(c, h, s, i):
    c.fill(box(0, 0, 200, 100), '#0c1512'); c.fill(poly('98,30! 196,24! 200,24! 200,30! 98,36!'), '#1c2a24'); [c.fill(box(x, 32, 3, 60), '#22322b') for x in (102, 190)]; c.fill(box(96, 90, 110, 10), '#1c2a24'); G = '#c9e07a'
    for x, y, k, hd, b, kd in ((120, 52, .28, dict(style='slick', mouth='grin', mou='pencil'), 'sage', 'suit'), (145, 50, .27, dict(style='bob', mouth='grin', hair='ochre', eyes='wide'), 'mustard', 'dress'), (170, 54, .28, dict(style='bun', mouth='grin', hair='bone', old=1), 'sage', 'dress')): [c.soft(ell(x, y + 6, q), G, 7, .22) for q in (26, 18)]; c.rays(x, y, 20, 27, G, 18, .5); bust(c, x, y, k, mix(b, G, .4), kind=kd, skin='#dbe88e'); head(c, x, y, k, skin='#dbe88e', cheek=0, **hd)
    c.soft(ell(145, 74, 40, 12), G, 8, .2)
    if i: H(c, h, 48, 8, 86, 48, 'typewriter', G); c.fill(box(0, 0, 0, 0), 'soot')
    else: H(c, h, 48, 8, 86, 48, 'deco', G)
    c.txt('RAY-O-HEALTH', 48, 74, 82, 10, 'deco', 'mustard'); S(c, 'RADIUM WATER', 48, 88, 60, 5, 'deco', 'mustard')
@bb('sulphur_nose')
def _(c, h, s, i):
    c.fill(box(0, 0, 200, 100), 'lemon'); q = sp('130,-8! 126,24 108,56 104,74 114,86 130,88! 138,96 156,90 170,88! 186,86 194,74 188,56 172,26 168,-8!'); c.shape(q, 'skin', dk('skin', .4), lt('skin', .7), d=(-9, -4), b=7); [c.fill(sp(p), '#4a2420') for p in ('118,80 128,74 136,82 130,87', '164,82 172,74 182,80 170,87')]; c.line('114,60 108,72 116,84', dk('skin', .4), 1.2); c.line('184,60 190,72 182,84', dk('skin', .4), 1.2); c.soft(ell(140, 58, 12, 16), lt('skin', .8), 6, .8); [c.line(f'{x},{100} {x - 6},{88} {x + 2},{76} {x - 5},{64}', 'bottle', 1.6, a=.65) for x in (96, 104, 200)]
    H(c, h, 48, 8, 86, 52, 'tuscan', 'bottle'); c.txt("SULPHUR SAL'S", 46, 76, 80, 10, 'tuscan', 'bottle', shade='mustard'); S(c, 'TWO MILES', 46, 90, 44, 5.5, 'tuscan', 'brick')
@bb('gopher_golf_bb')
def _(c, h, s, i):
    c.grad(None, ['orange', 'cream'], 0, 70); c.fill('0,72 80,64 200,70! 200,100! 0,100!', 'bottle'); c.line('178,90! 178,20!', 'white', 1.4); c.shape(poly('178,20! 154,27! 178,36!'), 'vermilion', 'oxblood'); c.fill(ell(178, 91, 5, 1.6), 'soot')
    with c.at(148, 57, .68) as c: gopher(c); c.shape(limb('22,8 38,8 43,-6', [9, 8, 8]), 'tobacco', dk('tobacco'))
    c.shape(ell(120, 92, 3), 'white', 'tin', b=.5)
    if i:
        with c.at(108, 78, .34) as c: pig(c)
        with c.at(194, 82, .28) as c: pig(c)
    H(c, h, 50, 8, 90, 44, 'showcard', 'bottle', shade='white', sd=(.04, .05)); c.txt('Whistling Gopher', 50, 78, 84, 9, 'showcard', 'white'); S(c, 'MIDGET GOLF', 50, 90, 50, 5, 'gothic', 'orange')
@bb('twin_hams')
def _(c, h, s, i):
    c.fill(box(0, 0, 200, 100), 'oxblood'); [c.fill(box(100, y, 100, .5), '#5a1512') for y in range(8, 100, 12)]; c.fill(ell(142, 14, 1), 'soot'); c.line('142,14 138,20 142,24', 'bone', .7); c.shape('142,24 156,30 166,48 164,70 150,84 130,84 116,70 118,48 130,32', 'salmon', 'brick', '#f3c6a0', d=(-5, -5), b=5); c.shape('118,50 130,34 142,26 152,30 134,46 124,66 120,72', 'mustard', 'tobacco', b=3, d=(-2, -2)); [c.line(q, 'tobacco', .5) for q in ('122,56 140,40', '122,64 146,42', '130,40 136,52', '126,48 132,60')]; c.shape(ell(141, 24, 5, 4), 'bone', 'tin'); 
    c.shape(star(148, 58, 10, 8, 14), 'vermilion', 'oxblood', b=.8, ln='oxblood', lw=.4); c.fill(ell(148, 58, 6), 'cream'); c.txt('2ND', 148, 58, 9, 4.4, 'tuscan', 'vermilion'); [c.shape(poly(q), 'vermilion', 'oxblood') for q in ('142,66! 136,84! 142,81! 146,86! 149,67!', '149,67! 152,86! 156,81! 161,84! 154,66!')]
    c.fill(ell(184, 40, 1.3), 'tin'); c.line('184,40! 187,38!', 'tin', 1.1); c.soft(ell(184, 60, 9, 14), '#8a2a26', 3, .8); H(c, h, 52, 7, 92, 48, 'tuscan', 'mustard', shade='soot', sd=(.05, .06)); c.txt('HONORABLE MENTION HAMS', 52, 68, 94, 7.6, 'tuscan', 'cream'); c.para('Taste it and see what is wrong with this country.', 8, 80, 88, 3.8, 'mill', 'mustard', align='c')
@bb('frost_light')
def _(c, h, s, i):
    c.fill(box(0, 0, 200, 100), '#22304c'); c.fill(box(0, 88, 200, 12), '#1a2338'); c.shape(box(128, 8, 60, 82, 4), '#dfe7ea', '#8fa0ae', b=3); c.grad(box(134, 14, 48, 70, 2), ['white', '#ffeeb0', 'lemon']); [c.fill(box(134, y, 48, 1), 'tin') for y in (34, 54)]; c.shape(poly('188,10! 200,4! 200,96! 188,90!'), 'white', 'tin'); c.soft(poly('134,84! 182,84! 196,100! 104,100!'), 'lemon', 4, .5); [c.shape(box(x, y, w, q, 1), k, dk(k), b=.8) for x, y, w, q, k in ((166, 24, 8, 10, 'vermilion'), (176, 27, 5, 7, 'bottle'), (164, 44, 14, 10, 'salmon'), (170, 66, 10, 14, 'white'))]
    p = 'slate'; c.shape('112,92! 118,70 128,58 144,52 160,48 164,38 172,46 166,62 154,74 148,92!', '#8a4a5a', '#3a2030', '#e0a0a0', d=(4, -4), b=4); [c.line(q, '#5e3040', .8) for q in ('128,62 122,92', '142,56 134,92', '154,56 144,92')]; c.shape(ell(166, 38, 9, 9), 'tobacco', 'chocolate', b=2); c.fill(ell(168, 41, 5, 6), 'tobacco'); c.shape(limb('112,92 109,97', [8, 7]), 'skin', dk('skin')); H(c, h, 54, 9, 96, 44, 'deco', 'white'); c.txt('FROSTMASTER', 52, 72, 86, 10, 'deco', 'sky'); S(c, 'ELECTRIC ICEBOX', 52, 86, 62, 5, 'federo', 'white')
@bb('slack_pockets')
def _(c, h, s, i):
    c.fill(box(0, 0, 200, 100), 'white'); c.fill(ell(142, 50, 48), 'teal'); c.shape(limb('134,70 131,88 130,108', [16, 15, 15]), 'navy', dk('navy'), lt('navy'), b=2); c.shape(limb('150,70 154,88 155,108', [16, 15, 15]), 'navy', dk('navy'), lt('navy'), b=2); c.shape('126,64 142,60 158,64 162,80 142,86 124,80', 'navy', dk('navy'), b=2); c.shape('124,38 134,34 150,34 160,38 158,54 156,66! 128,66! 126,54', 'white', '#a9c0bd', d=(-3, -2), b=3); c.fill(box(127, 64, 30, 3.4), 'vermilion'); c.fill('137,33! 142,42! 147,33!', 'skin'); [c.shape(limb(q, [9, 8, 7]), 'white', '#a9c0bd', b=1.6, ln='#7d9a97', lw=.3) for q in ('126,42 112,56 126,72', '158,42 172,56 158,72')]; [c.line(q, 'soot', .8) for q in ('121,72 130,75', '154,75 163,72')]; head(c, 142, 18, .36, style='bob', hair='rust', lips='vermilion', mouth='smirk', brow=.6, eyes='open', hat=None, neck=True)
    H(c, h, 48, 10, 88, 48, 'showcard', 'teal'); c.txt("Slack Sally's", 46, 74, 80, 11, 'brush', 'vermilion'); S(c, 'SLACKS.  WITH POCKETS.', 46, 90, 80, 5, 'gothic', 'soot')
@bb('tarrant_ears')
def _(c, h, s, i):
    c.fill(box(0, 0, 200, 100), 'navy'); c.rays(150, 50, 30, 60, '#2a4270', 22); c.line('200,50 198,50', 'navy', 1); hand(c, 22, 66, .82, -8, 'point', cuff='white', sleeve='lemon'); c.shape(ell(156, 52, 20, 24), 'gilt', dk('gilt'), lt('gilt'), b=2); c.grad(ell(156, 52, 17, 21), ['white', 'sky', 'slate', 'tin']); c.fill('144,62! 160,32! 166,32! 148,68!', 'white', .5); [c.shape(ell(156 + 18.4 * math.cos(a), 52 + 22.4 * math.sin(a), 1), 'tin', 'slate') for a in (.7, 2.4, 3.9, 5.5)]; c.txt('IS IT YOU?', 72, 18, 130, 22, 'gothic', 'lemon'); S(c, 'DEPUTIES OF THE AIR', 62, 90, 100, 7, 'gothic', 'white'); S(c, 'ONE DOLLAR.', 160, 90, 52, 7, 'gothic', 'lemon'); 
def burger(c, x, y, k, fx=False, sad=True):
    with c.at(x, y, k, 0, fx) as c:
        c.shape('-44,14 44,14 42,28 30,34 -30,34 -42,28', 'ochre', 'chocolate', '#eac58a', b=3); c.shape('-46,2 46,2 48,10 44,16 -44,16 -48,10', 'chocolate', 'soot', 'tobacco', b=1.6); c.shape('-50,2 -40,-6 -28,-2 -14,-7 0,-2 14,-7 28,-2 40,-6 50,2 38,6 28,3 14,8 0,3 -14,8 -28,3 -38,7', 'sage', 'bottle', lt('sage'), d=(-1, -2), b=1); c.shape('-44,-4! -42,-26 -24,-40 0,-44 24,-40 42,-26 44,-4! 0,-1', 'ochre', 'chocolate', '#f0d09a', d=(-6, -6), b=5); [c.fill(ell(a, b, 1.7, 1.1, a), '#f4e2b8') for a, b in ((-20, -32), (-6, -37), (10, -35), (24, -29), (0, -29))]
        [c.fill(ell(a, -17, 4.2, 5), 'white') and c.fill(ell(a - 2, -16, 2.3), 'soot') for a in (-28, -12)]; c.line('-34,-27! -24,-24!' if sad else '-34,-25 -24,-28', 'soot', 2); c.line('-16,-24! -6,-27!' if sad else '-16,-28 -6,-25', 'soot', 2); c.line('-28,-5 -21,-8 -13,-5' if sad else '-28,-8 -21,-4 -13,-8', 'soot', 2)
@bb('ott_left')
def _(c, h, s, i):
    c.fill(box(0, 0, 200, 100), 'vermilion'); burger(c, 150, 46, .86, sad=i < 2); p = ['5c', '4c', '2c'][i].replace('c', '¢'); c.txt("OTT'S", 48, 20, 80, 24, 'gothic', 'white'); c.txt('HAMBURGERS', 48, 44, 82, 14, 'gothic', 'white'); c.fill(ell(116, 80, 14), 'white'); c.txt(p, 116, 80, 21, 15, 'gothic', 'vermilion')
    if i == 2: c.fill(poly('4,56! 98,54! 98,78! 4,80!'), 'white'); c.txt('AND I WILL', 50, 61, 80, 7.6, 'hand', 'soot'); c.txt('SIT WITH YOU', 50, 72, 84, 7.6, 'hand', 'soot')
    elif i == 0: c.txt('KEEP RIGHT', 48, 66, 82, 14, 'gothic', 'white')
    S(c, 'He is on the left.', 48, 91, 66, 6, 'mill', 'white'); c.shape(poly('168,84! 184,84! 184,79! 196,88! 184,97! 184,92! 168,92!'), 'white') if i < 2 else None
@bb('ott_right')
def _(c, h, s, i):
    c.fill(box(0, 0, 200, 100), 'white'); burger(c, 50, 46, .86, True, sad=i < 2)
    if i < 2: c.fill(ell(86, 80, 14), 'vermilion'); c.txt(['4¢', '3¢'][i], 86, 80, 21, 15, 'gothic', 'white')
    c.txt("OTT'S", 152, 20, 80, 24, 'gothic', 'vermilion')
    if i < 2: c.txt('HAMBURGERS', 152, 44, 82, 14, 'gothic', 'vermilion'); c.txt('KEEP LEFT', 152, 66, 82, 14, 'gothic', 'vermilion'); c.shape(poly('32,84! 16,84! 16,79! 4,88! 16,97! 16,92! 32,92!'), 'vermilion')
    else: c.txt('FREE', 152, 45, 60, 14, 'gothic', 'vermilion'); H(c, 'TO ANYONE WHO WILL TELL WALTER WHY', 150, 56, 86, 26, 'hand', 'soot')
    S(c, 'You know which one I am.', 150, 91, 80, 6, 'mill', 'vermilion')
@bb('eventually_bb')
def _(c, h, s, i):
    c.grad(None, ['salmon', 'cream'], 0, 72); c.fill(ell(176, 66, 12), 'lemon'); c.fill('0,72 200,68! 200,100! 0,100!', 'tobacco'); [c.line(f'{190 - a * 1.1},69.3! {150 - a * 14},100!', 'slate', .5 + .2 * a) for a in (0, 3)]; [c.fill(ell(178 - a * 3, 66 - a * 1.6, 1.6 + a * .6, 1 + a * .3), 'slate', .5) for a in range(6)]; c.fill(box(180, 66.6, 5, 2.6), 'soot')
    bust(c, 118, 48, .5, 'navy', tie='oxblood', kind='uniform'); head(c, 118, 44, .5, hat='station', hatc='navy', hatb='gilt', hair='bone', mou='walrus', mouth='smile', eyes='side', turn=.8, old=1, specs=True); arm(c, '142,76 158,72 166,56', (16, 13, 11), 'navy', k=.26, pose='point', r=-16); H(c, h, 46, 8, 82, 46, 'roman', 'oxblood', shade='cream', sd=(.05, .05)); c.fill(box(0, 74, 94, 18), 'oxblood'); c.txt('TEXAS, TULSA & EVENTUALLY R.R.', 47, 83, 86, 6.6, 'roman', 'gilt')
@bb('comet_bus')
def _(c, h, s, i):
    c.fill(box(0, 0, 200, 100), 'navy'); c.shape('74,96! 78,14 90,8! 200,8! 200,96!', 'lemon', 'mustard', b=3); r = np.random.default_rng(6); st = ['slick', 'bob', 'bald', 'bun', 'wave', 'thin', 'curl', 'slick']; hc = ['soot', 'tobacco', 'bone', 'rust', 'chocolate', 'tin']; w = box(82, 18, 114, 70, 3); c.fill(w, '#141c30'); c.clip(w); n = 0
    for row in range(3):
        for a in range(10):
            x = 86 + a * 11.6 + row * 3; y = 34 + row * 21; t = (-1) ** a * 20 + r.uniform(-6, 6); hk = r.random() < .3; aw = (row, a) == (1, 5); k = ['slate', 'plum', 'teal', 'brick', 'tobacco', 'bottle'][(a * 5 + row) % 6]; bust(c, x, y, .15, k, kind='suit' if a % 2 else 'dress'); head(c, x, y, .165, r=0 if aw else t, eyes='wide' if aw else 'closed', mouth='flat' if aw else ('open', 'smile', 'o')[a % 3], style=st[(a * 3 + row) % 8], hair=hc[(a + row * 2) % 6], hat='derby' if aw else ('fedora' if hk else None), brow=1.6 if aw else 0, skin=('skin', 'skinl', 'brown', 'skin', 'brownl')[(a * 2 + row) % 5])
    c.un(); c.line(w, 'soot', 1); H(c, h, 38, 7, 66, 54, 'deco', 'white'); c.txt('COMET', 37, 74, 58, 11, 'deco', 'lemon'); S(c, 'OVERNIGHT COACHES', 37, 85, 62, 4.4, 'federo', 'white'); S(c, 'Upright. Fully dressed.', 37, 94, 58, 3.8, 'mill', 'lemon')
def brolly(c, x, y, k, col='cobalt', r=0):
    with c.at(x, y, k, r) as c: c.line('0,-44! 0,40!', 'tobacco', 3); c.line('0,40 0,48 8,50 12,43', 'tobacco', 4); c.shape('-56,6! -50,-22 -26,-40 0,-45 26,-40 50,-22 56,6! 44,-2 34,-2 28,4! 18,-3 8,-3 0,4! -8,-3 -18,-3 -28,4! -34,-2 -44,-2', col, dk(col), lt(col), d=(-6, -6), b=4); [c.line(q, dk(col, .5), .9) for q in ('0,-45 -20,-24 -28,4', '0,-45 20,-24 28,4', '0,-45 0,4')]; c.line('0,-52! 0,-44!', 'tin', 2)
@bb('noah_sale', dust=.55)
def _(c, h, s, i):
    c.grad(None, ['#d8b277', 'cream'], 0, 74); c.fill(box(0, 74, 200, 26), 'dust'); brolly(c, 146, 50, .92, r=8); c.shape('90,100! 104,84 134,70 160,58 190,66 204,72! 204,104! 90,104!', '#c39a5c', '#8f6a38', '#e6c88c', d=(2, -5), b=5); c.soft('112,26 140,14 170,20 180,34 150,24', '#c39a5c', 3, .8); H(c, h, 48, 10, 86, 40, 'tuscan', 'cobalt', shade='cream', sd=(.04, .05)); c.txt('NOAH & CO.', 46, 66, 76, 11, 'tuscan', 'navy'); S(c, 'UMBRELLAS   BOISE CITY', 44, 84, 78, 5.4, 'gothic', 'navy')
@bb('seed_stand')
def _(c, h, s, i):
    c.fill(box(0, 0, 200, 100), 'cream'); c.fill('0,86 200,82! 200,100! 0,100!', 'tobacco'); c.shape('96,96 84,60 96,20 130,-8 210,-30 240,60 210,110! 120,106', 'orange', 'brick', '#f3b45c', d=(-8, -8), b=9); [c.line(q, 'brick', 2.4) for q in ('128,-6 104,40 114,100', '160,-10 140,46 146,104', '196,-10 180,46 182,104')]; [c.soft(limb(q, [6, 9, 5]), '#f6c070', 3, .8) for q in ('116,10 96,48 104,86', '146,6 124,48 130,90', '180,4 162,48 164,92')]; c.shape(limb('96,96 78,90 70,76 78,66', [5, 3, 2.4, 1.4]), 'bottle', '#0e251b'); c.shape('78,68 62,60 58,44 70,48 80,42 88,56', 'bottle', '#0e251b', 'sage')
    with c.at(80, 86, .13) as c: legs(c, 0, 50, 60, 'navy'); torso(c, 0, 0, 60, 'white'); head(c, 0, -26, .6, hat='straw', brow=1, mouth='o', eyes='up'); c.shape(limb('24,8 40,-10 34,-36', [12, 10, 8]), 'white')
    H(c, h, 44, 6, 80, 36, 'tuscan', 'vermilion', shade='bottle', sd=(.04, .05)); c.txt('GOLIATH SEEDS', 34, 56, 58, 8, 'tuscan', 'bottle'); S(c, 'Results May Alarm You.', 34, 67, 54, 4.6, 'mill', 'soot')
def dancers(c, x, y, k, i=0):
    with c.at(x, y, k) as c: skirt(c, 18, 78, 62, 'vermilion', sway=-6); legs(c, -20, 84, 72, 'soot', a=(-4, 8)); c.shape('-40,20 -20,12 -4,20 -2,56 -6,92! -36,92! -40,56', 'soot', None, 'slate', d=(-5, -2), b=3); c.shape('4,26 18,20 32,28 32,56 34,82! 4,82! 2,56', 'vermilion', dk('vermilion'), lt('vermilion'), b=3); c.shape(limb('30,34 2,40 -26,34', [11, 9, 8]), 'skin', dk('skin'), ln=dk('skin'), lw=.6); c.shape(limb('-34,28 -10,54 22,52', [13, 11, 9]), 'soot', None, 'slate', ln='slate', lw=.6); hand(c, 22, 52, .16, 10, 'flat'); head(c, 6, 2, .46, r=-30, eyes='closed', style='bob', hair='tobacco', lips='vermilion', mouth='flat', neck=True); head(c, -22, -10, .48, r=24, eyes='closed', mouth='flat', neck=True); c.fill(box(-32, 44, 16, 13), 'white'); c.txt('19', -24, 50.5, 11, 9, 'gothic', 'soot')
@bb('mad_marathon')
def _(c, h, s, i):
    c.fill(box(0, 0, 200, 100), 'vermilion'); c.grad(poly('96,0! 130,0! 196,100! 92,100!'), [('lemon', .8), ('lemon', .15)]); c.fill(ell(144, 94, 44, 5), 'oxblood')
    if i < 3: dancers(c, 146, 24, .44)
    else: [c.shape(box(x, 60, 18, 3), 'tobacco', 'chocolate') and [c.line(f'{x + a},62! {x + a},94!', 'tobacco', 1.4) for a in (2, 16)] for x in (120, 150)]; bust(c, 130, 36, .24, 'soot'); head(c, 130, 34, .27, eyes='closed', mouth='smile', r=10); bust(c, 158, 38, .23, 'vermilion', kind='dress'); head(c, 158, 36, .26, style='bob', hair='tobacco', lips='vermilion', eyes='closed', r=-10); [c.shape(limb(f'{x},62 {x + 1},76 {x + 2},92', [7, 5, 4]), k, dk(k)) for x, k in ((124, 'soot'), (136, 'soot'), (153, 'skin'), (163, 'skin'))]; c.shape(limb('140,56 144,60 148,56', [4, 4, 4]), 'skin', dk('skin'))
    H(c, h, 48, 9, 86, 42, 'deco', 'white', shade='soot', sd=(.05, .06)); c.fill(box(0, 60, 96, 22), 'soot'); c.txt('Joy-Till-You-Drop', 48, 68, 84, 9, 'script', 'lemon'); S(c, 'KILGORE', 48, 78, 34, 4.4, 'deco', 'white', track=.3); S(c, 'They are still at it.' if i < 3 else '', 48, 91, 64, 5.4, 'mill', 'white')
@bb('second_ball_bb')
def _(c, h, s, i):
    c.fill(box(0, 0, 200, 100), 'ochre'); c.fill('0,86 200,84! 200,100! 0,100!', 'tobacco'); r = np.random.default_rng(1)
    for x, y, R in ((128, 64, 24), (174, 58, 29)):
        q = ell(x, y, R); c.shape(q, 'bone', 'tobacco', 'white', b=6, d=(-6, -6)); c.clip(q); [c.line(ell(x + r.uniform(-9, 9), y + r.uniform(-9, 9), R * r.uniform(.5, 1.1), R * r.uniform(.15, .9), r.uniform(0, 180)), ('tobacco', 'brick', 'slate', 'cream')[j % 4], .5) for j in range(34)]; c.un()
    c.line('146,30! 202,88!', 'vermilion', 3); c.line('202,30! 146,88!', 'vermilion', 3); H(c, h.split('. ')[0] if i else h, 54, 6, 102, 48, 'hand', 'soot'); H(c, 'MEASURE IT, SLIM.' if i else 'TURN ROUND. BRING A FRIEND WITH LOW EXPECTATIONS.', 50, 64, 90, 22, 'hand', 'oxblood')
@bb('alarm_loud')
def _(c, h, s, i):
    c.fill(box(0, 0, 200, 100), 'soot'); c.fill(poly('200,24! 60,-10! 100,110! 200,60!'), 'lemon'); bust(c, 122, 42, .54, 'slate', 'bone', 'slate'); head(c, 122, 38, .54, hat='flat', hatc='chocolate', eyes='wide', mouth='o', brow=1.6, turn=.5, hair='soot'); c.fill('104,30 122,26 142,30 142,38 122,35 104,38', 'soot'); [c.fill(ell(x, 35, 2.8, 2.2), 'white') and c.fill(ell(x + .7, 35, 1.2), 'soot') for x in (116.5, 131.5)]; hand(c, 128, 96, .4, -93, 'point', cuff='slate')
    with c.at(182, 26, .7) as c: c.shape('-26,16! -20,-8 -12,-22 0,-26 12,-22 20,-8 26,16!', 'gilt', dk('gilt'), lt('gilt', .7), b=3); c.shape(box(-28, 14, 56, 6, 3), 'gilt', dk('gilt')); c.shape(ell(0, -28, 5), 'gilt', dk('gilt')); hand(c, 6, 20, .4, 146, 'point')
    [c.line(f'{158 + a * 4},{4 + a * 5} {153 + a * 4},{10 + a * 6} {156 + a * 3},{18 + a * 6}', 'soot', 1.3) for a in (0, 2)]; c.txt('SHH', 38, 26, 60, 32, 'gothic', 'lemon'); c.para("He won't get\nthe chance.", 10, 48, 80, 6, 'mill', 'white'); c.txt('TATTLETALE', 46, 79, 78, 9, 'gothic', 'lemon'); S(c, 'BURGLAR ALARMS', 46, 91, 62, 5, 'gothic', 'white')

def note(t): return t.startswith('(')
def make(r, i, px=2048, wear=True):
    k = r['id'].split(':')[1]; t = next((q for q in [l['text'] for l in r['later'][:i]][::-1] if not note(q)), r['headline']); t = re_paren(t); c = C(200, 100, px, 'cream'); B[k](c, t, r['small'], i); im = litho(c.im(), 9, .8, seed(k)); o = dict(OPT[k]); hs = o.pop('holes', seed(k) % 7 == 0)
    if k == 'round_when' and i: o['holes_at'] = [(.75, .5)]
    q = (seed(k) % 100) / 100
    if not wear: return im
    o.setdefault('peel', .02 + .28 * q + .06 * i); return board_wear(im, k + str(i), sun=.12 + .16 * q + .05 * i, rust=.12 + .2 * (1 - q), holes=hs, **{'dust': .16 + .1 * (r.get('road', [''])[-1] in ('boise_city', 'kansas_racetrack', 'radio_mast')), **o})
def re_paren(t): return '' if t.startswith('(') and t.endswith(')') and 'continued' not in t else t.split(' (')[0]
def rhyme(t, last, brand, sd):
    """A small board on two posts: one colour, one line, painted by the yard."""
    L = LK[brand]; g, k = L['colors'][0], L['colors'][1]
    if sum(int(k[i:i + 2], 16) for i in (1, 3, 5)) > sum(int(g[i:i + 2], 16) for i in (1, 3, 5)) and seed(brand) % 3 == 0: g, k = k, g
    c = C(100, 25, 1008, g); c.line(box(1.2, 1.2, 97.6, 22.6), k, .5); f = {'gothic': 'gothic', 'egyptian': 'egyptian', 'deco': 'deco', 'showcard': 'card', 'roman': 'cinzel', 'condensed': 'condensed', 'typewriter': 'typewriter', 'script': 'gothic', 'tuscan': 'tuscan', 'spencerian': 'gothic'}.get(L['lettering'], 'gothic')
    c.txt(t if last else t.upper(), 50, 12.8, 90, 12 if last else 9.5, f, k, squash=.6, stretch=1.2); return board_wear(litho(c.im(), 12, .4), sd, seams=(1, 1), planks=2, peel=0, sun=.2, rust=.25, dust=.2, holes=seed(sd) % 9 == 0)
def main(a):
    os.makedirs(OUT + '/billboards', exist_ok=True); D = {}; ids = [x for x in a if not x.startswith('-')]; R = [r for r in DATA.values() if r['record'] == 'billboard']; miss = [r['id'] for r in R if r['id'].split(':')[1] not in B]; print('without a picture:', miss)
    for r in R:
        k = r['id'].split(':')[1]
        if k not in B or ids and k not in ids: continue
        for i in range(1 + len(r['later'])):
            if i and not r['later'][i - 1]['when']: continue # a stray row: it would always hold
            f = f'billboards/{k}{"_" + str(i + 1) if i else ""}.jpg'; make(r, i).save(f'{OUT}/{f}', quality=86, optimize=True); D[r['id'] + (f'#{i}' if i else '')] = dict(sheet=f, rect=[0, 0, 1, 1], px=[2048, 1024], m=[6.1, 3.05], **({'when': r['later'][i - 1]['when']} if i else {}), **{q: r[q] for q in ('road', 'at', 'brand') if q in r})
    if not ids or 'rhymes' in ids:
        I = []
        for r in DATA.values():
            if r['record'] == 'rhyme_boards': I += [(f'{r["id"]}#{j}', rhyme(t, j == len(r['boards']) - 1, r['brand'], r['id'] + str(j)), dict(m=[1.0, .25], brand=r['brand'], road=r['road'])) for j, t in enumerate(r['boards'])]
        D.update(pack(I, 'billboards/rhymes'))
    if not ids: json.dump(D, open(OUT + '/billboards/billboards.json', 'w'), indent=0); print(len(D), 'pictures')
if __name__ == '__main__': main(sys.argv[1:])
