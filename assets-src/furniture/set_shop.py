from set_goods import *
def shelfcase(W=1.6, H=2.2, D=.36, wood='pine_old', z=(.12, .50, .84, 1.14, 1.42, 1.70), back=True):
    n = max(2, round(W / .8) + 1); xs = np.linspace(-W / 2 + .014, W / 2 - .014, n)
    for x in xs: extrude(wood, [(-D / 2, 0), (D / 2, 0), (D / 2, H), (-D / 2 + .08, H), (-D / 2 + .08, .86), (-D / 2, .80)], .024, 'x', (x, 0, 0), cb=.0015, gl=False)
    if back: nb = round(W / .14); [box(wood, (W / nb - .0015, .012, H - .02), (-W / 2 + (i + .5) * W / nb, D / 2 + .006, .01), .0012, 'z', skip='k') for i in range(nb)]
    for i, q in enumerate(z):
        for a, b in zip(xs, xs[1:]):
            d = D if q < .82 else D - .08
            with warp(lambda P, a=a, b=b: P - np.stack([0 * P[:, 0], 0 * P[:, 0], .006 * (1 - ((P[:, 0] - (a + b) / 2) / (b - a) * 2) ** 2)], 1)): box(wood, (b - a - .024, d - .004, .022), ((a + b) / 2, (D - d) / 2, q - .022), .002, 'x', seg=2, skip='lr')
    mould(wood, [(0, 0), (.01, 0), (.02, .02), (.04, .04), (.055, .045), (.055, .075), (0, .075)], [(-W / 2, D / 2), (-W / 2, -D / 2 + .08), (W / 2, -D / 2 + .08), (W / 2, D / 2)], pos=(0, 0, H - .03)); box(wood, (W, .018, .09), (0, -D / 2 + .02, .0), .002, 'x'); box(wood, (W, D - .08, .018), (0, .04, H - .002), .002, 'x')
    return D
Z = (.12, .50, .84, 1.14, 1.42, 1.70)
asset('shelf_store', 'shop shelf empty', 'Wall shelving, 1.6 m bay. Shelf tops at 0.12 0.50 0.84 1.14 1.42 1.70 m; stock it with good_* articles.')(lambda: shelfcase())
GROC = [['sack_flour', 'can_coffee'], ['box_oats', 'can_coffee', 'box_crackers'], ['can_beans', 'can_tom', 'can_corn'], ['can_peach', 'can_peas', 'can_soup', 'can_hash'], ['box_soap', 'box_starch', 'can_milk', 'can_salmon'], ['box_corn_fl', 'box_salt', 'box_tea', 'box_cocoa', 'box_soda']]
def stocked(rows, seed, wood='pine_old', W=1.6, fill=.93):
    shelfcase(W, wood=wood); n = round(W / .8)
    for i, (q, L) in enumerate(zip(Z, rows)):
        hs = [.34, .30, .27, .25, .25, .42][i]
        for b in range(n):
            if L: stock(L[b % len(L):] + L[:b % len(L)], W / n - .045, .30 if q > .8 else .34, -W / 2 + b * W / n + .02, -.10 if q > .82 else -.175, q, hs, seed * 100 + i * 10 + b, fill, rows=2)
            if L and q > .4: pic(f'price_{(i * 3 + b * 5 + seed) % 8}', .085, .055, (-W / 2 + (b + .3 + .2 * (i % 3)) * W / n, -.103 if q > .82 else -.1835, q - .034), back=.0008)
V_ = ((-.5, -1.6, .25), (-.15, -1, .1, 2.6, -.2, 0, 1.15))
asset('shelf_grocery_a', 'shop shelf stocked grocery food hero', 'Stocked wall shelving, 1.6 m bay.', views=V_)(lambda: stocked(GROC, 1))
asset('shelf_grocery_b', 'shop shelf stocked grocery food', 'Second arrangement; mirror or alternate with a.')(lambda: stocked([['sack_flour'], ['box_crackers', 'box_oats', 'box_soap'], ['can_tom', 'can_hash', 'can_soup'], ['can_corn', 'can_beans', 'can_salmon', 'can_peach'], ['box_tea', 'box_salt', 'box_cocoa', 'box_match', 'can_milk'], ['jar_candy', 'box_starch', 'can_coffee']], 2))
asset('shelf_drugs', 'shop shelf stocked drugstore medicine', 'Drugstore shelving with bottles.', views=V_)(lambda: stocked([['jug_moonshine'], ['bottle_tonic', 'box_soap'], ['bottle_tonic', 'bottle_iodine', 'bottle_aspirin'], ['bottle_aspirin', 'bottle_tonic', 'box_soda', 'bottle_iodine'], ['bottle_iodine', 'box_tea', 'bottle_aspirin'], ['jar_mason', 'jar_candy', 'bottle_tonic']], 3, 'walnut'))
asset('shelf_poor', 'shop shelf stocked grocery boise dust', 'Nearly empty shelving of a failing store.', grime=1.6)(lambda: stocked([[], ['box_oats'], ['can_beans', 'can_milk'], ['can_corn'], [], ['box_match']], 4, 'grey', fill=.35))
@asset('counter_shop', 'shop counter', 'Panelled store counter, 1.8 m, open shelves at the back.', views=((-.6, -1.6, .5), (.6, 1.6, .6)))
def _():
    W, D, H = 1.8, .66, .92; M = 'pine_old'; panels(M, W - .04, H - .13, (0, -D / 2 + .03, .10), .09, (), 4); box(M, (W - .02, D - .08, .10), (0, .02, 0), .002, 'x')
    for s in (-1, 1): 
        with at(s * (W / 2 - .02), .0, .10, rz=90 * s): panels(M, D - .07, H - .13, (.01 * s, 0, 0), .08, ())
    [box(M, (W / 3 - .005, .004, .004), (0, 0, 0), .001) for _ in ()]; k = 4; [box(M, (W + .06, D / k + .02 - .001, .034), (0, -D / 2 - .02 + (i + .5) * (D + .08) / k, H - .034), .0045 if i in (0, k - 1) else .0012, 'x', seg=3) for i in range(k)] if 0 else [box(M, (W + .06, .183, .034), (0, -.278 + i * .185, H - .034), .003, 'x', seg=3) for i in range(4)]
    box(M, (W - .06, .5, .02), (0, .05, .48), .002, 'x'); [box(M, (.022, .5, H - .14), (x, .05, .10), .002, 'z') for x in (-.3, .3)]
    with at(-.62, .06, .10): sack('linen', .40, .25, .36, None, seed=3)
    [carton_at('soap', -.1 + i * .16, .05, .50) for i in range(2)]; box('paper', (.36, .3, .12), (.62, .05, .50), .004); cyl('card', .06, .40, (.4, .08, .56), 32, rot=(0, 90, 0), bottom=True)
    anchor('clerk', 0, .7, 0); anchor('customer', 0, -.7, 0); anchor('register', -.5, .05, H); col(W, D, H)
def carton_at(k, x, y, z, rz=0): 
    with at(x, y, z, rz=rz): G['box_' + k][0]()
@asset('counter_display', 'shop counter glass display', 'Oak and glass show case, 1.6 m, with candy, tobacco and pocket goods inside.', views=((-.6, -1.6, .6), (-.2, -1, .4, 2.3, -.2, -.1, .8)))
def _():
    W, D, H = 1.6, .58, 1.04; O = 'oak'; box(O, (W, D, .10), (0, 0, 0), .003, 'x'); panels(O, W - .02, .40, (0, -D / 2 + .002, .10), .07, (), 4); [box(O, (.02, D - .01, .40), (s * (W / 2 - .01), 0, .10), .002, 'y') for s in (-1, 1)]; box(O, (W + .02, D + .02, .022), (0, 0, .50), .005, 'x', seg=3)
    for x in (-1, 1):
        for y in (-1, 1): box(O, (.03, .03, H - .55), (x * (W / 2 - .016), y * (D / 2 - .016), .522), .003, 'z')
    for y in (-1, 1): box(O, (W - .064, .03, .026), (0, y * (D / 2 - .016), H - .028), .003, 'x'); 
    for x in (-1, 1): box(O, (.03, D - .064, .026), (x * (W / 2 - .016), 0, H - .028), .003, 'y')
    surf('glass', lambda u, v: ((u - .5) * (W - .05), 0 * u - D / 2 + .016, .522 + v * (H - .55)), 2, 2, 1, 1); [surf('glass', lambda u, v: (s * (W / 2 - .016), (u - .5) * (D - .05), .522 + v * (H - .55)), 2, 2, 1, 1) for s in (-1, 1)]; box('glass', (W, D, .008), (0, 0, H - .001), .002); box('glass', (W - .06, D - .20, .006), (0, .06, .78), .001); [tube('brass', [(x, y, .522), (x, y, .78)], .005, 10) for x in (-.4, .4) for y in (-.12, .24)]
    r = np.random.default_rng(3)
    for i in range(7): 
        with at(-.68 + i * .115, -.12, .523, rz=r.uniform(-4, 4)): box('card', (.105, .15, .028), (0, 0, 0), .001); [box(['enam_red', 'gold', 'pw_blue', 'pw_green'][i % 4], (.022, .062, .012), (-.034 + j % 4 * .0228, -.034 + j // 4 * .068, .024), .002) for j in range(8)]
    for i in range(6): carton_at('cigs', .25 + i * .062, -.14, .523, r.uniform(-3, 3)); carton_at('cigs', .25 + i * .062, -.11, .523, r.uniform(-3, 3)); i < 4 and carton_at('cigs', .28 + i * .062, -.12, .595)
    for i in range(4):
        with at(-.58 + i * .2, .06, .787): G['jar_candy'][0]()
    for i in range(5):
        with at(.28 + i * .08, .03, .787, rx=0, rz=r.uniform(-20, 20)): box('leather_black', (.06, .03, .012), (0, 0, 0), .003); lathe('nickel', [(0, 0), (.022, 0), (.024, .003), (.024, .008), (.021, .011), (0, .011)], (0, 0, .012), 32); disc('clock_arabic', .0205, (0, 0, .0232), segs=28)
    with at(.45, .1, H + .007): scale_()
    anchor('customer', 0, -.7, 0); anchor('clerk', 0, .7, 0); col(W, D, H)
def scale_():
    C = 'pm_white'; extrude(C, fil([(-.12, 0), (.12, 0), (.10, .05), (.045, .09), (.04, .22), (-.04, .22), (-.045, .09), (-.10, .05)], .02, 5, True), .16, 'y', cb=.012); [ball('nickel', .012, (x, y, .006), 12, .6) for x in (-.09, .09) for y in (-.05, .05)]
    for r in (0, 180):
        with at(0, 0, .34, rz=r), at(rx=90): lathe(C, [(.15, 0), (.152, .02), (.146, .035), (.134, .038), (.130, .030)], segs=72, r=.003); disc('scale_face', .131, (0, 0, .0302), segs=64); lathe('glass', [(.131, .034), (.07, .037), (0, .038)], segs=40)
    cyl(C, .02, .05, (0, 0, .48), 24); lathe('nickel', fil([(0, .528), (.13, .528), (.165, .55), (.168, .553), (.164, .554), (.13, .533), (0, .532)], .004, 3), segs=64)
asset('scale_counter', 'shop counter grocery', 'Enamel counter scale with two faces.', floor=False)(scale_)
@asset('coffee_grinder', 'shop counter grocery', 'Red cast-iron grinder with two flywheels.', views=((-1, -1.4, .4),))
def _():
    R = 'pm_red'; box('walnut', (.30, .30, .03), (0, 0, 0), .006); extrude(R, fil([(-.11, .03), (.11, .03), (.08, .07), (.05, .12), (.05, .24), (-.05, .24), (-.05, .12), (-.08, .07)], .015, 4, True), .16, 'y', cb=.01); box(R, (.13, .02, .07), (0, -.09, .045), .006); knob('brass', .009, (0, -.10, .08)); lathe(R, fil([(.04, .24), (.07, .255), (.075, .30), (.06, .34), (.04, .345)], .01, 4), segs=48); lathe('brass', [(.04, .345), (.055, .36), (.10, .40), (.115, .43), (.118, .432), (.116, .436), (.09, .50), (.05, .54), (.012, .555), (.01, .57), (.014, .58), (0, .59)], segs=56, crease=50)
    tube('steel', [(-.20, 0, .29), (.20, 0, .29)], .012, 16)
    for s in (-1, 1): wheel(R, .235, (s * .165, 0, .29), (90, 0, 90), .013, 6, .03); pic('d_scroll', .08, .04, (0, -.0805, .13))
    turned('walnut', [(.008, 0), (.013, .02), (.014, .05), (.010, .08), (.0004, .085)], (.18, .16, .455), 20, (0, 90, 0)); lathe('tin', [(0, 0), (.05, 0), (.055, .07), (.053, .07), (.048, .003), (0, .003)], (0, -.12, .031), 36)
@asset('cracker_barrel', 'shop grocery', 'Open cracker barrel with a hinged glass lid.', views=((-.6, -1.4, .9),))
def _():
    n = 18; prof = [(.235, 0), (.258, .15), (.272, .33), (.258, .52), (.235, .68)]
    for i in range(n):
        a = 360 / n * i
        with at(rz=a), opts(tone=rnd(-.12, .08)): surf('oak', lambda u, v: tuple(np.interp(v, [0, .22, .48, .76, 1], [p[0] for p in prof]) * q for q in (np.cos((u - .5) * 2 * pi / n * .985), np.sin((u - .5) * 2 * pi / n * .985))) + (v * .68,), 4, 14, .09, .68, two=0)
    lathe('oak', [(.235, .68), (.232, .683), (.215, .683), (.214, .60), (.21, .3), (0, .3)], segs=54); [lathe('rusty', [(r0 + .001, z), (r0 + .003, z + .002), (r1 + .003, z + .036), (r1 + .001, z + .038)], segs=54, step=None) for r0, r1, z in ((.2395, .245, .03), (.258, .264, .16), (.264, .258, .48), (.245, .2395, .61))]
    r = np.random.default_rng(6)
    for i in range(170): a, q = r.uniform(0, 6.28), .185 * r.random() ** .5; box('bread', (.052, .052, .005), (q * cos(a), q * sin(a), .545 + r.uniform(0, .055) - q * .12), .0015, rot=(r.uniform(-40, 40), r.uniform(-40, 40), r.uniform(0, 90)))
def bolt(m, L=.72, r=.055):
    s = [(r * 1.9 * cos(a) * (1 if abs(cos(a)) > .5 else 1), r * .62 * np.sign(sin(a)) * abs(sin(a)) ** .5) for a in np.linspace(0, 2 * pi, 40, endpoint=False)]; extrude(m, s, L, 'x', (0, 0, r * .62), 40, cb=.004); box('card', (L + .01, r * 3.0, .006), (0, 0, r * .59), .001); surf(m, lambda u, v: ((u - .5) * L, -r * 1.9 - .001 - .004 * np.sin(v * 3), r * .62 - v * r * .55 + .002 * np.sin(u * 23)), 30, 4, L, .06, two=.0015)
@asset('table_fabric', 'shop drygoods', 'Dry-goods table with folded overalls and bolts of cloth.', views=((-.6, -1.4, .7),))
def _():
    M = 'pine_old'; W, D, H = 1.6, .8, .78; [box(M, (W, .158, .028), (0, -.32 + i * .16, H - .028), .002, 'x') for i in range(5)]; box(M, (W - .1, .02, .10), (0, -D / 2 + .05, H - .13), .002, 'x'); box(M, (W - .1, .02, .10), (0, D / 2 - .05, H - .13), .002, 'x'); legs4(lambda: turned(M, [(.022, 0), (.03, .05), (.022, .09), (.034, .3), (.036, .5), (.026, .57), (.04, .60), (.04, .64)], segs=28) or box(M, (.085, .085, .12), (0, 0, .63), .003), W / 2 - .09, D / 2 - .09); [box(M, (.02, D - .1, .1), (s * (W / 2 - .05), 0, H - .13), .002, 'y') for s in (-1, 1)]
    L = ['floral', 'gingham_blue', 'ticking', 'floral_dark', 'gingham_red', 'wool_green', 'linen']
    for i in range(7):
        with at(-.40, -.22 + (i % 3) * .215 + (.1 if i > 2 else 0), H + (0 if i < 3 else .07 if i < 5 else .14), rz=rnd(-3, 3)): bolt(L[i])
    for i in range(3):
        for j in range(4 + i % 2):
            with at(.22 + i * .24, -.12 + (i % 2) * .06, H + j * .024, rz=rnd(-3, 3)): cushion('wool_grey' if i == 2 else ['velvet_blue', 'gingham_blue'][i % 2], .22, .30, .022, puff=.004, b=.008, wr=.003, seed=j + i * 9, step=.05)
    pic('price_4', .16, .10, (.45, -.32, H + .0), (-14, 0, 0), .001)
@asset('sacks_pile', 'shop farm mill clutter', 'Pile of feed sacks to sit or take cover on.', grime=1.1)
def _():
    def lying(seed, m='burlap', pr='d_feed'):
        with warp(wob(.014, .2, seed)): cushion(m, .72, .42, .17, puff=.045, b=.075, wr=.010, seed=seed, step=.03); [surf(m, lambda u, v: (s * (.355 + .035 * v), (u - .5) * .36 * (1 + .1 * v), .085 + .012 * np.sin(u * 40) * v + .02 * (v - .3)), 30, 3, .4, .05, two=.002) for s in (-1, 1)]
    P = [(-.38, -.02, 0, 4), (.37, .02, 0, -5), (-.02, .02, .19, 88), (-.55, .0, .185, 92), (.45, .02, .19, 3), (-.12, 0, .375, 6)]
    for i, (x, y, z, a) in enumerate(P):
        with at(x, y, z, rz=a): lying(i + 1, 'burlap' if i % 3 else 'linen')
    col(1.5, .5, .36)
def bucket(m='galvanized', r=.15, h=.28):
    lathe(m, [(0, .012), (r * .68, .012), (r * .68, 0), (r * .70, 0), (r * .995, h - .01), (r * 1.02, h - .008), (r * 1.03, h - .003), (r * 1.01, h), (r * .985, h - .004), (r * .70, .016), (0, .016)], segs=56, crease=40, gv=False); [tube(m, [(q * cos(a), q * sin(a), z) for a in np.linspace(0, 2 * pi, 57)], .0022, 8, caps=False) for q, z in ((r * .79, h * .3), (r * .92, h * .72))]
    [box(m, (.012, .035, .03), (s * r * .99, 0, h - .045), .003) for s in (-1, 1)]; tube('steel', [(-r * 1.03, 0, h - .03), (-r * .98, -r * .5, h + .0), (-r * .5, -r * 1.02, h + .02), (0, -r * 1.12, h + .02), (r * .5, -r * 1.02, h + .02), (r * .98, -r * .5, h), (r * 1.03, 0, h - .03)], .003, 10, smooth=6); turned('pine_old', [(.006, -.05), (.012, -.04), (.013, 0), (.012, .04), (.006, .05)], (0, -r * 1.12, h + .02), 18, (0, 90, 0))
asset('bucket', 'home farm garage small', 'Galvanised pail.')(bucket)
