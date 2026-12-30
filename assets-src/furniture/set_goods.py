from hw import *
def hat(m='tweed', s=0, crown=.105):
    """Snap-brim felt hat, origin inside the crown at the band, brim forward (-Y)."""
    W = wob(.004, .15, s)
    def f(u, v):
        a = 2 * pi * u; c, q = np.cos(a), np.sin(a); r = np.interp(v, [0, .30, .36, .42, .72, .86, .94, 1], [.148, .092, .083, .081, .074, .060, .036, .0]); z = np.interp(v, [0, .30, .36, .42, .72, .86, .94, 1], [.004, -.002, .004, .02, .085, .105, .108, .104]); br = np.clip(1 - v / .34, 0, 1); z = z + br * (.020 * np.abs(c) ** 1.5 - .018 * np.clip(-q, 0, 1) ** 2 + .012 * np.clip(q, 0, 1) ** 2); t = np.clip((v - .55) / .45, 0, 1); z = z - .040 * t * np.exp(-(r * c / .020) ** 2) * (1 if True else 0); p = np.clip((v - .5) / .3, 0, 1) * np.exp(-((q + .75) / .35) ** 2) * np.exp(-((np.abs(c) - .6) / .3) ** 2); return (r * c * .90 * (1 - .25 * p), r * q * 1.12, z)
    with warp(W): surf(m, f, 72, 40, .5, .3, two=.0022, wrapu=True); surf('tweed' if m != 'tweed' else 'leather_black', lambda u, v: (.0845 * np.cos(2 * pi * u) * .90, .0845 * np.sin(2 * pi * u) * 1.12, .004 + v * .024), 60, 3, .5, .03, wrapu=True)
def coat(m='canvas', s=0, L=1.0):
    """Coat hanging from its collar at the origin, front towards -Y."""
    W = wob(.012, .25, s)
    def f(u, v):
        a = 2 * pi * u; w = np.interp(v, [0, .05, .15, .4, 1], [.05, .10, .19, .20, .27]); d = np.interp(v, [0, .05, .15, .4, 1], [.03, .05, .08, .09, .13]); fold = 1 + (.05 + .16 * v) * np.sin(a * 7 + 3 * v + s) + .06 * v * np.sin(a * 13 + 1); return (w * np.cos(a) * fold, d * np.sin(a) * fold + .02, -v * L + .02 * np.sin(a * 3) * v)
    with warp(W):
        surf(m, f, 96, 40, 1.4, L, two=.003, wrapu=True)
        for q in (-1, 1): surf(m, lambda u, v: (q * (.17 + .05 * v + .045 * np.cos(2 * pi * u) * (1 - .25 * v)), .03 + .05 * np.sin(2 * pi * u) * (1 + .12 * np.sin(v * 22)), -.10 - v * .60 + .02 * np.cos(2 * pi * u)), 24, 26, .32, .6, two=.002, wrapu=True)
        surf(m, lambda u, v: (.075 * np.sin((u - .5) * 5) * (1 + .25 * v), -.055 * np.cos((u - .5) * 5) + .02 - .02 * v, .02 - .07 * v), 24, 5, .3, .07, two=.003); [ball('bakelite', .011, (.012, -.09 - .02 * i * .4, -.25 - i * .13), 14, .35, 6) for i in range(5)]
G = {}
def good(n, dims, tags='', notes=''):
    """Small article: (width, depth, height) for stocking shelves; also exported as good_<n>."""
    def d(f): G[n] = (f, dims); asset('good_' + n, 'goods small ' + tags, notes or 'Single article; origin at its underside.', floor=False)(f); return f
    return d
for k in ('beans', 'tom', 'peach', 'corn', 'peas', 'soup', 'hash'): good('can_' + k, (.085, .085, .115), 'grocery food')(lambda k=k: can(k))
good('can_coffee', (.13, .13, .15), 'grocery food')(lambda: can('coffee', .0625, .148)); good('can_milk', (.075, .075, .095), 'grocery food')(lambda: can('milk', .036, .092)); good('can_salmon', (.09, .09, .055), 'grocery food')(lambda: can('salmon', .043, .052))
for k, w, h, d in (('oats', .13, .235, .13), ('crackers', .155, .22, .07), ('soap', .15, .21, .055), ('starch', .105, .165, .05), ('corn_fl', .19, .27, .065), ('tea', .085, .11, .065), ('salt', .085, .135, .085), ('match', .125, .07, .07), ('cocoa', .075, .12, .055), ('soda', .075, .115, .045), ('shells', .105, .065, .065), ('cigs', .055, .072, .022)): good('box_' + k, (w, d, h), 'grocery' if k not in ('shells',) else 'ammo hardware')(lambda k=k, w=w, h=h, d=d: carton(k, w, h, d))
for k, r, h, sh, cap in (('rye', .040, .295, 'round', 'cork'), ('gin', .040, .28, 'tall', 'cork'), ('bourbon', .043, .28, 'round', 'cork'), ('rum', .038, .30, 'tall', 'cork'), ('brandy', .043, .26, 'jug', 'cork'), ('wine', .038, .31, 'tall', 'cork'), ('tonic', .032, .22, 'med', 'cork'), ('iodine', .018, .085, 'med', 'cork'), ('aspirin', .024, .105, 'med', 'tin'), ('soda', .029, .205, 'pop', 'crown'), ('beer', .031, .235, 'pop', 'crown'), ('oil', .045, .33, 'med', 'tin')): good('bottle_' + k, (2 * r + .006, 2 * r + .006, h), 'liquor bar' if k in ('rye', 'gin', 'bourbon', 'rum', 'brandy', 'wine', 'beer') else 'medicine' if k in ('tonic', 'iodine', 'aspirin') else 'drink garage')(lambda k=k, r=r, h=h, sh=sh, cap=cap: bottle(k, r, h, sh, cap=cap))
@good('jar_candy', (.15, .15, .24), 'shop candy')
def _():
    lathe('glass', fil([(0, .004), (.055, .004), (.066, .01), (.068, .05), (.068, .15), (.05, .185), (.045, .19), (.045, .20), (.048, .205)], .008, 4), segs=48, crease=50, gv=False); lathe('glass', [(.05, .206), (.05, .212), (.035, .222), (.012, .226), (.012, .232), (.018, .24), (.012, .25), (0, .252)], segs=36, crease=50, gv=False)
    r = np.random.default_rng(4); [ball(['enam_red', 'button_white', 'g_amber', 'pw_green', 'enam_red'][r.integers(5)], .0105, (q * cos(a), q * sin(a), .016 + i // 26 * .0165 + r.uniform(0, .004)), 10, .85, 6) for i in range(190) for q, a in ((.054 * r.random() ** .5, r.uniform(0, 6.28)),)]
@good('jug_moonshine', (.2, .2, .29), 'still liquor')
def _():
    with warp(wob(.003, .15, 3)): lathe('stoneware', fil([(0, .0), (.088, .0), (.095, .01), (.098, .10), (.098, .15)], .01, 3) + [(.090, .19), (.062, .222), (.032, .24), (.024, .25), (.0225, .272), (.029, .276), (.030, .286), (.026, .29), (.016, .29)], segs=56, crease=50, gv=False); lathe('leather_brown', [(.0986, .15), (.0905, .191), (.0625, .2232), (.0325, .2412), (.0245, .251), (.0232, .2715)], segs=56, crease=60); tube('stoneware', [(.024, 0, .262), (.05, 0, .275), (.075, 0, .258), (.082, 0, .225), (.076, 0, .200)], [.011, .0095, .009, .0095, .013], 14, smooth=6)
    lathe('cork', [(.0155, .28), (.017, .305), (.015, .308), (0, .308)], segs=20)
@good('jar_mason', (.1, .1, .18), 'still kitchen')
def _(): lathe('glass', fil([(0, .004), (.04, .004), (.046, .012), (.046, .125), (.034, .148), (.034, .165)], .008, 4), segs=40, crease=50, gv=False); lathe('glass', [(0, .118), (.0445, .118), (.0445, .010), (0, .008)][::-1], segs=32, gv=False); lathe('galvanized', [(.0375, .146), (.0375, .165), (.035, .169), (0, .169)], segs=48, step=None); [tube('galvanized', [(.0378 * cos(a), .0378 * sin(a), .148 + .004 * j) for a in np.linspace(0, 2 * pi, 33)], .0009, 6, caps=False) for j in range(4)]
@good('sack_flour', (.44, .26, .60), 'grocery kitchen')
def _(): sack('linen', .42, .25, .60, 'd_flour', seed=1)
@good('sack_feed', (.52, .34, .78), 'farm shop')
def _(): sack('burlap', .50, .32, .78, 'd_feed', seed=5)
@good('money_bag', (.3, .22, .36), 'bank loot')
def _(): sack('canvas', .29, .21, .36, 'd_money', seed=9)
@good('money_stack', (.36, .2, .08), 'bank loot')
def _():
    for i in range(14):
        with at((i % 2 - .5) * .166 + rnd(-.004, .004), ((i // 2) % 2 - .5) * .076 + rnd(-.004, .004), (i // 4) * .0135, rz=rnd(-3, 3)): bills(k=[20, 10, 5, 20, 1][i % 5])
@good('coins_rolls', (.2, .12, .04), 'bank loot')
def _():
    for i in range(9): j = i - 5 if i > 4 else i; y = (j + (.5 if i > 4 else 0)) * .0275; z = .014 + (.0235 if i > 4 else 0); cyl(['card', 'paper', 'pw_blue'][i % 3], .0135, .075, (-.0375, y, z), 24, .001, rot=(0, 90, 0), bottom=True); [lathe('silver', [(.0118, 0), (.0118, .0008), (0, .0008)], (s * .0375, y, z), 24, rot=(0, 90 * s, 0)) for s in (-1, 1)]
@good('lunch_pail', (.26, .16, .2), 'work small')
def _(): extrude('tin', fil([(-.12, 0), (.12, 0), (.12, .10), (-.12, .10)], .02, 4, True), .15, 'y', (0, 0, 0), cb=.003); extrude('tin', [(-.123, .10), (.123, .10)] + [(.123 * cos(a), .10 + .075 * sin(a)) for a in np.linspace(.12, pi - .12, 13)], .153, 'y', cb=.004, crease=40); tube('steel', [(-.05, 0, .175), (-.05, 0, .195), (0, 0, .205), (.05, 0, .195), (.05, 0, .175)], .003, 10, smooth=5); [box('nickel', (.02, .004, .035), (s * .07, -.078, .085), .001) for s in (-1, 1)]
def stock(names, w, d, x0, y0, z, h, seed=0, fill=.93, rows=None, messy=1.):
    """Fills a shelf w x d with facings of the named articles, each touching the next, with gaps where things were sold."""
    r = np.random.default_rng(seed); x = x0; i = 0; out = []
    while i < 60:
        n = names[i % len(names)]; f, (gw, gd, gh) = G[n]; i += 1; face = r.integers(2, 5) if gw < .1 else r.integers(1, 3)
        for _ in range(face):
            if x + gw > x0 + w: return out
            lv = max(1, min(int(h / gh), 2 if gh < .13 else 1)); rr = min(rows or 3, max(1, int(d / gd)))
            for k in range(rr):
                if r.random() > fill and k == 0: continue
                for l in range(lv if r.random() < .85 else 1):
                    a = r.normal(0, 7 if 'box' not in n else 2.5) * messy if 'can' in n or 'bottle' in n or 'box' in n else r.uniform(-9, 9)
                    with at(x + gw / 2 + r.normal(0, .0015), y0 + gd / 2 + k * (gd + .002) + r.uniform(0, .006), z + l * gh, rz=a), opts(tone=float(r.normal(0, .04)), step=.2, det=.55): f()
                    out.append((n, x + gw / 2, y0 + gd / 2 + k * gd, z + l * gh, a))
            x += gw + r.uniform(.001, .006)
        x += r.uniform(0, .03)
    return out
