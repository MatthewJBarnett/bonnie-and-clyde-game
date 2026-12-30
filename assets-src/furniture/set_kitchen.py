from set_home2 import *
from set_goods import stock
@asset('stove_wood', 'stove kitchen home farm hideout hero', 'Cast-iron and enamel wood range with warming shelf and flue; door_oven, door_fire open.', views=((-.6, -1.5, .45), (-.3, -1, .5, 2.0, 0, -.2, .75)))
def _():
    K, E, N = 'stove', 'porcelain', 'nickel'; W, D, H = 1.10, .68, .80; z = .17
    for sx in (-1, 1):
        for sy in (-1, 1): bar(N, [(sx * (W / 2 - .02), sy * (D / 2 - .02), 0), (sx * (W / 2 - .035), sy * (D / 2 - .035), .05), (sx * (W / 2 - .06), sy * (D / 2 - .05), .11), (sx * (W / 2 - .05), sy * (D / 2 - .05), .18)], .05, .05, .014, up=(0, 1, 0), smooth=5, scale=[1.2, .8, .85, 1.4])
    box(K, (W - .02, D - .02, H - z - .05), (0, 0, z), .01, 'x'); box(N, (W + .02, D + .02, .022), (0, 0, z - .012), .008, 'x', seg=3)
    box(K, (W + .06, D + .04, .030), (0, 0, H - .05), .009, 'x', seg=3); box(N, (W + .075, .014, .022), (0, -D / 2 - .022, H - .046), .006, 'x')
    for i, (x, y, r) in enumerate([(-.36, -.15, .105), (-.36, .15, .105), (-.10, -.15, .115), (-.10, .15, .105), (.17, -.15, .09), (.17, .15, .09)]): lathe(K, [(r + .008, H - .0205), (r + .003, H - .0245), (r, H - .021), (r - .002, H - .0185), (r * .62, H - .0185), (r * .60, H - .022), (r * .58, H - .0185), (0, H - .0185)], (x, y, 0), 56, step=None, gv=False); box('black', (.028, .010, .001), (x + r * .3, y, H - .0186), 1e-4)
    fy = -D / 2 + .008
    with node('door_oven', (-.045, fy, z + .05)): box(E, (.50, .030, .40), (.21, fy - .014, z + .055), .012, 'x', seg=4); frame(N, .50, .40, [(0, .002), (.0, .004), (.004, .007), (.014, .005), (.016, 0)], (.21, fy - .029, z + .055), r=.001); bar(N, [(.10, fy - .03, z + .405), (.10, fy - .065, z + .405), (.32, fy - .065, z + .405), (.32, fy - .03, z + .405)], .016, .014, .005, smooth=3); [hinge(N, .06, (q, fy - .02, z + .052), .008, (0, 90, 0)) for q in (.05, .37)]; lathe(N, [(.045, 0), (.045, .006), (.038, .01), (.036, .007)], (.21, fy - .029, z + .25), 40, rot=(90, 0, 0)); disc('gauge', .036, (.21, fy - .0365, z + .25), (90, 0, 0)); pic('d_stove', .26, .045, (.21, fy - .0296, z + .10)); 
    with node('door_fire', (-.51, fy, z + .26)): box(K, (.33, .030, .20), (-.325, fy - .014, z + .255), .010, 'x', seg=3); [tube(K, [(-.325 + s * (.05 + .035 * cos(t) * (1 - t / 24)), fy - .031, z + .355 + .055 * sin(t) * (1 - t / 24)) for t in np.linspace(0, 12, 50)], .0045, 8) for s in (-1, 1)]; [tube(K, [(-.325 + s * (.115 + .02 * cos(t) * (1 - t / 24)), fy - .031, z + .355 + .06 * sin(t) * (1 - t / 24)) for t in np.linspace(0, 12, 50)], .004, 8) for s in (-1, 1)]; [hinge(N, .05, (-.497, fy - .016, z + q), .007) for q in (.29, .42)]; turned(N, [(.006, 0), (.010, .01), (.007, .03), (.012, .06), (.0005, .075)], (-.175, fy - .03, z + .34), 20, (90, 0, 0))
    box(K, (.33, .026, .16), (-.325, fy - .012, z + .055), .008, 'x'); [box('black', (.012, .002, .08), (-.43 + i * .035, fy - .0255, z + .095), 1e-4) for i in range(7)]; box(N, (.33, .05, .012), (-.325, fy - .04, z + .232), .004, 'x')
    box(E, (.24, .42, .44), (W / 2 + .04, 0, z + .12), .02, 'z', seg=4); box(K, (.25, .43, .02), (W / 2 + .04, 0, z + .56), .008, seg=3); knob(N, .012, (W / 2 + .04, -.10, z + .58), (0, 0, 0)); tube('brass', [(W / 2 + .04, -.21, z + .20), (W / 2 + .04, -.26, z + .20), (W / 2 + .04, -.27, z + .175)], .008, 12, smooth=4)
    box(E, (W, .016, .56), (0, D / 2 - .02, H - .02), .006, 'x'); [bar(N, [(s * (W / 2 - .06), D / 2 - .03, H + .20), (s * (W / 2 - .06), D / 2 - .16, H + .34), (s * (W / 2 - .06), D / 2 - .30, H + .37)], .022, .012, .004, up=(1, 0, 0), smooth=6) for s in (-1, 1)]; box(E, (W, .32, .022), (0, D / 2 - .17, H + .37), .008, 'x', seg=3); surf(E, lambda u, v: ((u - .5) * W, D / 2 - .03 - .30 * np.sin(v * pi / 2) * 0 - .29 * (1 - np.cos((1 - v) * pi / 2)), H + .54 - .0 + .0 * v - .15 * (1 - v) ** 2 * 0 + 0 * u), 8, 4, W, .3) if 0 else None; box(N, (W + .01, .010, .018), (0, D / 2 - .332, H + .374), .004, 'x')
    P = 'stove'; tube(P, [(-.30, D / 2 - .10, H - .02), (-.30, D / 2 - .10, H + .36)], .062, 40, caps=False); 
    for q in (.0, .55, 1.05): tube(P, [(-.30, D / 2 - .10, H + .392 + q), (-.30, D / 2 - .10, H + .392 + min(q + .56, 1.45))], .062 + .0015 * (q == .55), 40, caps=False); lathe(P, [(.063, 0), (.066, .004), (.066, .01), (.063, .014)], (-.30, D / 2 - .10, H + .39 + q), 40)
    with at(-.36, .15, H - .018, rz=30): kettle()
    with at(-.10, -.15, H - .018, rz=-100): skillet()
    with at(.16, .15, H - .018): pot()
    with at(.30, D / 2 - .16, H + .393): G['box_match'][0]()
    with at(.12, D / 2 - .15, H + .393): G['box_salt'][0]()
    col(W + .1, D, H); col(.13, .13, 1.45, -.30, D / 2 - .10, H); anchor('fire', -.32, 0, .45); anchor('cook', 0, -.75, 0)
def kettle(m='porc_green'):
    lathe(m, catmull([(0, 0), (.095, 0), (.108, .015), (.110, .05), (.092, .10), (.05, .128), (.045, .13)], 6), segs=56, crease=60, gv=False); lathe(m, catmull([(.047, .128), (.042, .138), (.02, .146), (.0005, .148)], 5), segs=40); knob('bakelite', .010, (0, 0, .146), (0, 0, 0)); tube(m, [(.09, 0, .045), (.13, 0, .07), (.15, 0, .115), (.17, 0, .125)], [.022, .017, .012, .010], 18, smooth=6); tube('steel', [(-.07, 0, .10), (-.085, 0, .17), (-.03, 0, .225), (.03, 0, .225), (.085, 0, .17), (.07, 0, .10)], .003, 10, smooth=6); tube('pine_old', [(-.03, 0, .2255), (0, 0, .229), (.03, 0, .2255)], .009, 14)
def skillet(): lathe('stove', fil([(0, 0), (.095, 0), (.120, .042), (.123, .045), (.120, .046), (.116, .043), (.094, .006), (0, .006)], .004, 3), segs=56, gv=False); bar('stove', [(.115, 0, .038), (.16, 0, .044), (.24, 0, .050)], .030, .010, .004, smooth=4, scale=[1, .7, .95])
def pot(m='porc_black'): lathe(m, fil([(0, 0), (.10, 0), (.105, .01), (.105, .15), (.110, .154), (.106, .158)], .006, 4), segs=56, gv=False); lathe(m, [(.108, .158), (.10, .170), (.05, .182), (0, .184)], segs=48, crease=50, gv=False); knob('bakelite', .012, (0, 0, .182), (0, 0, 0)); [tube(m, [(s * .104, -.03, .12), (s * .135, -.025, .125), (s * .135, .025, .125), (s * .104, .03, .12)], .006, 10, smooth=5) for s in (-1, 1)]
@asset('icebox', 'icebox kitchen home cafe', 'Oak icebox with nickel latches; door_ice (upper) and door_food open.', views=((-.6, -1.5, .45),))
def _():
    M = 'oak'; W, D, H = .70, .52, 1.26
    for s in (-1, 1):
        with at(s * W / 2, 0, .10, rz=90 * s): panels(M, D, H - .13, (0, 0, 0), .08, (.62,), th=.024)
        for y in (-1, 1): box(M, (.06, .06, .10), (s * (W / 2 - .032), y * (D / 2 - .032), 0), .006)
    box(M, (W + .05, D + .035, .03), (0, -.004, H - .03), .009, 'x', seg=4); box(M, (W - .04, .015, H - .13), (0, D / 2 - .012, .10), .001, 'z'); [box(M, (W, .03, h), (0, -D / 2 + .016, z), .002, 'x') for z, h in ((.10, .05), (.70, .035), (H - .075, .045))]; [box(M, (.035, .03, H - .13), (s * (W / 2 - .0175), -D / 2 + .0162, .10), .002, 'z') for s in (-1, 1)]; box('galvanized', (W - .06, D - .06, .01), (0, 0, .70), .001); [box('galvanized', (.004, D - .06, H - .15), (s * (W / 2 - .03), 0, .11), .001) for s in (-1, 1)]; box('galvanized', (W - .06, .004, H - .15), (0, D / 2 - .025, .11), .001)
    for n, z, h in (('door_ice', .742, .435), ('door_food', .155, .54)):
        with node(n, (-W / 2 + .038, -D / 2 - .012, z)): panels(M, W - .066, h, (0, -D / 2 - .020, z), .075, (), th=.03); box('galvanized', (W - .10, .03, h - .04), (0, -D / 2 + .022, z + .02), .002); [(box('nickel', (.07, .006, .035), (-W / 2 + .072, -D / 2 - .023, z + q), .002), hinge('nickel', .045, (-W / 2 + .035, -D / 2 - .022, z + q + .0175), .006)) for q in (.05, h - .085)]; box('nickel', (.05, .008, .06), (W / 2 - .07, -D / 2 - .024, z + h / 2 - .03), .003); bar('nickel', [(W / 2 - .07, -D / 2 - .03, z + h / 2), (W / 2 - .10, -D / 2 - .042, z + h / 2 + .002), (W / 2 - .15, -D / 2 - .036, z + h / 2 + .004)], .012, .018, .004, smooth=4)
    plate('brass', .13, .035, 'd_fridge', (0, -D / 2 - .0005, .718), t=.0015)
    with at(-.05, 0, .712): box('g_clear', (.34, .28, .22), (0, 0, 0), .02, seg=4)
    with at(.12, 0, .30): plate_(r=.10)
    with at(-.18, .0, .16): [lathe('milkglass', fil([(0, 0), (.04, 0), (.04, .15), (.02, .20), (.024, .23)], .015, 4), (x, 0, 0), 32, gv=False) for x in (0, .09)]
    box('galvanized', (W - .06, D - .08, .006), (0, 0, .42), .001); lathe('galvanized', [(0, .003), (.16, .003), (.175, .06), (.178, .06)], (0, .02, .0), 40, gv=False); col(W, D, H)
@asset('sink_kitchen', 'sink kitchen home farm cafe', 'Enamel sink with drainboard on a painted base, hand pump and dishes.', views=((-.6, -1.4, .7),))
def _():
    P = 'pw_cream'; W, D, H = 1.24, .54, .86; n = 5; [box(P, (.018, D - .06, H - .10), (s * (W / 2 - .02), 0, 0), .002, 'z') for s in (-1, 1)]
    box(P, (W - .02, .02, .06), (0, -D / 2 + .05, H - .16), .002, 'x'); surf('floral', lambda u, v: ((u - .5) * (W - .08), -D / 2 + .055 - .014 * np.sin(u * 2 * pi * 13) * (.5 + .5 * (1 - v)), .04 + v * .67), 150, 12, 1.8, .67, two=.0015); tube('steel', [(-W / 2 + .03, -D / 2 + .055, .71), (W / 2 - .03, -D / 2 + .055, .71)], .003, 8)
    E = 'porcelain'
    def top(u, v): x, y = (u - .5) * W, (v - .5) * D; e = np.clip(1 - np.abs((x + .27) / .285) ** 10, 0, 1) * np.clip(1 - np.abs((y + .01) / .205) ** 10, 0, 1); d = np.clip(e * 2.2, 0, 1); d = d * d * (3 - 2 * d); rib = .004 * np.sin((x) * 2 * pi / .035) * (x > .08) * (x < W / 2 - .05) * np.clip(1 - np.abs(y / .22) ** 12, 0, 1); lip = .012 * np.clip((np.maximum(np.abs(x) / (W / 2), np.abs(y) / (D / 2)) - .95) / .04, 0, 1); return x, y, H - .012 - .17 * d + rib + lip
    surf(E, top, 200, 90, W, D, two=.008); mould(E, fil([(-.004, -.05), (.004, -.05), (.004, .0), (-.004, .004)], .003, 3), [(-W / 2, -D / 2), (W / 2, -D / 2), (W / 2, D / 2), (-W / 2, D / 2)], True, pos=(0, 0, H)); box(E, (W, .022, .22), (0, D / 2 - .012, H), .008, 'x', seg=4)
    lathe('brass_old', [(.0, .001), (.035, .001), (.038, .004), (.034, .004)], (-.27, -.01, H - .184), 32); tube('galvanized', [(-.27, -.01, H - .20), (-.27, -.01, .40), (-.27, .06, .33), (-.27, .13, .40), (-.27, .24, .42)], .022, 18, smooth=6)
    for x, k in ((-.37, 'porcelain'), (-.17, 'porcelain')): lathe('nickel', [(.022, 0), (.022, .008), (.012, .012), (.012, .05)], (x, D / 2 - .023, H + .12), 28, rot=(90, 0, 0)); tube('nickel', [(x, D / 2 - .065, H + .12), (x, D / 2 - .10, H + .115), (x, D / 2 - .12, H + .08)], [.011, .010, .008], 14, smooth=5); cyl('nickel', .008, .03, (x, D / 2 - .065, H + .125), 16); [tube(k, [(x, D / 2 - .065, H + .155), (x + .030 * cos(a), D / 2 - .065 + .030 * sin(a), H + .158)], [.007, .009], 12) for a in np.linspace(0, 2 * pi, 5)[:4]]
    for i in range(6):
        with at(.20 + i * .03, .06, H + .085, rz=90, rx=78): plate_(r=.105)
    with at(.45, -.12, H - .004): tumbler(.034, .09)
    with at(.36, -.14, H - .004): tumbler(.034, .09)
    with at(-.47, .2, H + .003): box('soapbar', (.08, .05, .028), (0, 0, 0), .009, seg=4)
    with at(.18, -D / 2 - .0, H - .02): surf('towel', lambda u, v: ((u - .5) * .30, -.008 - .006 * np.sin(u * 15), .02 - v * .36), 24, 16, .3, .36, two=.002)
    col(W, D, H)
@asset('cabinet_hoosier', 'cabinet kitchen home farm', 'Kitchen dresser with flour bin, enamel worktop and crockery; upper doors open.', views=((-.6, -1.5, .4),))
def _():
    P = 'pw_cream'; W, D, H = 1.04, .60, 1.80; legs4(lambda: turned(P, [(.018, 0), (.028, .02), (.022, .05), (.030, .10), (.030, .14)], segs=24), W / 2 - .04, D / 2 - .04); [box(P, (.02, D, .66), (s * (W / 2 - .01), 0, .13), .002, 'z') for s in (-1, 1)]; box(P, (W - .04, .014, H - .16), (0, D / 2 - .01, .13), .001, 'z'); box(P, (W - .04, D, .02), (0, 0, .13), .002)
    box('porcelain', (W + .03, D + .10, .022), (0, -.05, .80), .008, 'x', seg=4); [slab_drawer(P, .36, h, (.31, -D / 2 - .004, z)) for h, z in ((.13, .655), (.17, .47), (.30, .155))]; [cup('nickel', .085, (.31, -D / 2 - .013, z)) for z in (.71, .54, .33)]; panels(P, .60, .60, (-.19, -D / 2 - .012, .155), .07, (), raised=False, th=.02); knob('nickel', .011, (.07, -D / 2 - .012, .50)); box(P, (W - .04, .02, .03), (0, -D / 2 + .01, .772), .002, 'x')
    D2 = .32; y2 = D / 2 - D2 / 2; [box(P, (.02, D2, H - .82), (s * (W / 2 - .01), y2, .82), .002, 'z') for s in (-1, 1)]; box(P, (W + .03, D2 + .03, .022), (0, y2 - .01, H - .022), .006, 'x', seg=3); [box(P, (W - .04, D2 - .02, .016), (0, y2, z), .001, 'x') for z in (1.16, 1.46)]
    for s in (-1, 1): panels(P, .245, .58, (s * .385, y2 - D2 / 2 - .012, 1.18), .045, (), raised=False, th=.018); knob('nickel', .009, (s * .275, y2 - D2 / 2 - .012, 1.42))
    for i in range(5):
        with at(-.17 + i * .085, y2 + .08, 1.176, rx=80): plate_(r=.095)
    for i in range(3):
        with at(-.17 + i * .16, y2 - .04, 1.176): cupsaucer() if i != 1 else bowl('porc_green', .06, .055)
    stock(['jar_mason', 'box_oats', 'box_tea', 'box_salt', 'box_cocoa'], .5, .2, -.25, y2 - .08, 1.476, .28, 5, 1, rows=1)
    lathe('tinplate', [(.0, .0), (.055, .0), (.055, .14), (.06, .142)], (-.38, y2, .822), 40, gv=False); lathe('tinplate', [(.061, .14), (.061, .15), (.02, .162), (0, .163)], (-.38, y2, .822), 40, gv=False); knob('bakelite', .010, (-.38, y2, .982), (0, 0, 0))
    with at(-.20, -.10, .822, rz=20): box('maple', (.38, .26, .02), (0, 0, 0), .006, 'x', seg=3); loaf(); 
    with at(.28, -.05, .822): bowl('stoneware', .13, .12)
    turned('maple', [(.006, 0), (.012, .02), (.009, .05), (.028, .06), (.030, .10), (.030, .26), (.028, .30), (.009, .31), (.012, .34), (.006, .36)], (.36, -.24, .852), 28, (90, 0, 60)); col(W, D, .82); col(W, D2, H - .82, 0, y2, .82)
def loaf():
    with at(-.02, .02, .02, rz=10):
        with warp(wob(.006, .08, 2)): extrude('bread', fil([(-.05, 0), (.05, 0), (.058, .06), (.045, .095), (-.045, .095), (-.058, .06)], .025, 5, True), .20, 'x', cb=.012, step=.02)
        [extrude('paper', fil([(-.048, .002), (.048, .002), (.055, .06), (.043, .09), (-.043, .09), (-.055, .06)], .022, 5, True), .010, 'x', (.12 + i * .016, 0, -.004 * i), rot=(0, 16 + i * 20, 0), cb=.002) for i in range(2)]
    bar('steel', [(-.12, -.10, .024), (.06, -.10, .024)], .024, .0016, .0005); bar('ebony', [(.06, -.10, .026), (.17, -.10, .026)], .024, .014, .005)
def meal():
    for i, (x, y, a) in enumerate(((-.45, -.05, 90), (.45, .02, -90), (0, -.25, 0), (0.05, .24, 180))):
        with at(x, y, 0, rz=-a if a in (90, -90) else a):
            plate_(r=.125); [bar('silver', [(q, -.08, .003), (q, 0, .006), (q, .08, .003)], w, .0018, .0006, smooth=3, scale=[1.2, .5, 1.0]) for q, w in ((-.16, .018), (.155, .018))]; tumbler(.032, .09) if 0 else None
            with at(.02, .03, .009): 
                with warp(wob(.008, .05, i)): ball('food_brown' if i % 2 else 'food_red', .03, (0, 0, .008), 20, .5, 8)
            r = np.random.default_rng(i); [ball(['food_yellow', 'food_green'][i % 2], .0065, (-.04 + r.normal(0, .015), -.02 + r.normal(0, .015), .012 + r.uniform(0, .008)), 8, 1, 5) for _ in range(26)]
        with at(x * .62 + (.12 if a in (0, 180) else 0), y * .62 + (.12 if a in (90, -90) else 0), 0): tumbler(.032, .095)
    with at(-.05, 0, 0): bowl('porc_green', .11, .075); r = np.random.default_rng(9); [ball('potato', .032, (.05 * cos(a), .05 * sin(a), .05 + (i // 5) * .03), 16, .8, 8) for i, a in enumerate(r.uniform(0, 6.28, 7))]
    with at(.20, .02, 0): cyl('china', .04, .05, (0, 0, 0), 32); box('soapbar', (.05, .03, .03), (0, 0, .05), .004)
    with at(-.24, .10, 0, rz=20): box('maple', (.30, .20, .016), (0, 0, 0), .005, seg=3); 
    with at(-.24, .10, -.004, rz=20): loaf()
    with at(.22, .2, 0): lathe('china', catmull([(0, 0), (.045, .002), (.058, .03), (.058, .08), (.040, .13), (.046, .16)], 6), segs=44, gv=False); tube('china', [(.055, 0, .10), (.09, 0, .11), (.09, 0, .05), (.057, 0, .04)], .006, 10, smooth=5)
asset('clutter_meal', 'clutter kitchen table food cafe', 'Supper for four: plates, bread, jug. Place on a table top.', floor=False, col=False, views=((-.5, -1.2, .9),))(meal)
def ktclutter():
    with at(-.25, .05, 0, rz=20): box('maple', (.38, .26, .02), (0, 0, 0), .006, 'x', seg=3); loaf()
    with at(.12, .12, 0, rz=-30): kettle('porcelain')
    with at(.32, .05, 0): pot('porc_green')
    with at(.05, -.12, 0): bowl('stoneware', .10, .09); [ball('food_yellow' if i % 2 else 'food_red', .034, (.045 * cos(i * 1.6), .045 * sin(i * 1.6), .065 + .02 * (i > 3)), 20, .93, 10) for i in range(6)]
    with at(-.02, .2, 0): G['jar_mason'][0]()
    with at(-.46, .16, 0): G['box_oats'][0]()
    with at(.45, .2, 0): G['can_coffee'][0]()
    with at(.36, -.15, 0, rz=30): cupsaucer()
asset('clutter_kitchen', 'clutter kitchen food', 'Things on a kitchen worktop.', floor=False, col=False, views=((-.5, -1.2, .7),))(ktclutter)
# ------------------------------------------------------------------ bathroom
@asset('bath_claw', 'bathroom bath home hotel hero', 'Cast-iron tub on claw feet with nickel taps and a towel.', views=((-.8, -1.3, .75),))
def _():
    W, L, H = .74, 1.56, .60
    def pr(u, v, off=0.):  # v: 0 bottom centre .. 1 rim
        a = 2 * pi * u; e = .72; c, s = np.cos(a), np.sin(a); r = np.interp(v, [0, .25, .4, .55, 1], [0, .66, .82, .91, 1.0]); z = np.interp(v, [0, .25, .4, .55, 1], [.15, .155, .20, .30, H]); sl = np.where(s > 0, 1.0, .93 + .07 * v); return np.sign(c) * np.abs(c) ** e * (W / 2 * r - off * np.minimum(1, v * 5)), np.sign(s) * np.abs(s) ** e * (L / 2 * r * sl - off * np.minimum(1, v * 5)), z + off * np.clip(1 - v * 1.4, 0, 1)
    surf('pm_white', lambda u, v: pr(u, v), 110, 40, 3.6, .9, wrapu=True); surf('porcelain', lambda u, v: pr(u, v, .016), 110, 40, 3.6, .9, wrapu=True, flip=True)
    P = np.stack(pr(np.linspace(0, 1, 120, endpoint=False), np.full(120, 1.), .004), -1); tube('porcelain', P, .021, 18, closed=True)
    for sx in (-1, 1):
        for sy in (-1, 1): bar('nickel', [(sx * .27, sy * .55, .20), (sx * .33, sy * .57, .17), (sx * .33, sy * .575, .09), (sx * .30, sy * .57, .05), (sx * .335, sy * .60, .025)], .05, .035, .012, up=(0, 1, 0), smooth=6, scale=[1.5, 1.2, .8, .75, 1.1]); [ball('nickel', .016, (sx * .335 + q * .018, sy * .60 + .012, .016), 12) for q in (-1, 0, 1)]
    y = L / 2 - .03; [lathe('nickel', [(.02, 0), (.02, .012), (.012, .018), (.012, .055)], (s * .09, y - .035, .50), 24, rot=(90, 0, 0)) for s in (-1, 1)]; tube('nickel', [(-.09, y - .09, .50), (.09, y - .09, .50)], .013, 16); tube('nickel', [(0, y - .09, .50), (0, y - .15, .505), (0, y - .18, .47)], [.014, .013, .012], 16, smooth=5); [(cyl('nickel', .008, .035, (s * .09, y - .09, .505), 16), [tube('porcelain', [(s * .09, y - .09, .545), (s * .09 + .033 * cos(a), y - .09 + .033 * sin(a), .548)], [.008, .010], 12) for a in np.linspace(0, 2 * pi, 5)[:4]]) for s in (-1, 1)]; tube('nickel', [(-.09, y + .03, .0), (-.09, y + .03, .49), (-.09, y - .04, .50)], .010, 12); tube('nickel', [(.09, y + .03, .0), (.09, y + .03, .49), (.09, y - .04, .50)], .010, 12)
    lathe('nickel', [(0, .002), (.024, .002), (.026, .0)], (0, .55, .174), 24)
    with at(-W / 2 - .0, -.25, H + .022, rz=90): surf('towel', lambda u, v: ((u - .5) * .42, .0 + np.where(v < .5, -.03, .03) * np.minimum(1, np.abs(v - .5) * 14) - .006 * np.sin(u * 14 + v * 3), .003 - np.abs(v - .5) * .75), 30, 50, .42, .9, two=.004)
    col(W, L, .62); anchor('bathe', 0, 0, .25)
@asset('toilet', 'bathroom toilet home hotel bar', 'High-tank toilet with pull chain, oak seat and tank.', views=((-.7, -1.4, .35),))
def _():
    E = 'porcelain'
    def bowl_(u, v, k=0.): a = 2 * pi * u; c, s = np.cos(a), np.sin(a); r = np.interp(v, [0, .06, .35, .6, .85, 1], [.115, .11, .085, .12, .17, .185]); z = np.interp(v, [0, .06, .35, .6, .85, 1], [0, .03, .16, .26, .36, .395]); q = np.where(s < 0, 1.30, 1.0) * np.interp(v, [0, .4, 1], [1.15, 1.2, 1.0]); return (r - k) * c, (r - k) * s * q + np.interp(v, [0, 1], [.02, -.04]), z
    surf(E, bowl_, 80, 40, 1.1, .5, wrapu=True); surf(E, lambda u, v: tuple(np.asarray(q) for q in bowl_(u, .45 + .55 * v, .022)), 80, 20, 1.1, .3, wrapu=True, flip=True); lathe('g_blue', [(0, .245), (.11, .245)][::-1], (0, -.04, 0), 32) if 0 else disc(None, .10, (0, -.04, .262), mat='g_clear'); tube(E, np.stack(bowl_(np.linspace(0, 1, 70, endpoint=False), np.full(70, 1.), .010), -1), .013, 14, closed=True); box(E, (.20, .20, .06), (0, .22, .335), .02, seg=4)
    ring_ = lambda k, z: [((.185 - k) * cos(a), (.185 - k) * sin(a) * (1.30 if sin(a) < 0 else 1.0) - .04, z) for a in np.linspace(0, 2 * pi, 64, endpoint=False)]; bar('oak', ring_(.022, .424), .055, .022, .008, closed=True); [hinge('brass', .05, (s * .07, .165, .43), .008, (0, 90, 0)) for s in (-1, 1)]
    with at(0, .19, .44, rx=82): extrude('oak', [(.19 * cos(a), .20 + .19 * sin(a) * (1.3 if sin(a) > 0 else 1)) for a in np.linspace(0, 2 * pi, 56, endpoint=False)], .020, 'z', cb=.006, gl=False)
    tube('nickel', [(0, .25, .37), (0, .29, .40), (0, .30, .50), (0, .30, 1.82)], .017, 20, smooth=6); [lathe('nickel', [(.018, 0), (.023, .003), (.023, .014), (.018, .017)], (0, .30, z), 24) for z in (.55, 1.2, 1.76)]
    with at(0, .24, 1.82): box('oak', (.50, .22, .26), (0, 0, 0), .006, 'x', seg=3); box('oak', (.54, .26, .02), (0, 0, .26), .006, 'x', seg=3); frame('oak', .50, .26, [(0, 0), (0, .008), (.03, .008), (.036, .001)], (0, -.110, 0), r=.001); [bar('nickel', [(s * .17, .08, -.10), (s * .17, .08, -.01), (s * .17, -.10, -.008)], .022, .008, .003, up=(1, 0, 0), smooth=4) for s in (-1, 1)]; tube('nickel', [(.10, 0, .29), (.26, -.02, .30), (.29, -.03, .28)], .005, 10, smooth=4)
    [tube('brass', [(.29 + .003 * cos(a) * (i % 2), .21 + .003 * cos(a) * ((i + 1) % 2), 2.09 - i * .010 + .006 * sin(a)) for a in np.linspace(0, 2 * pi, 10, endpoint=False)], .0009, 5, closed=True) for i in range(80)]; turned('porcelain', [(.004, 0), (.013, .02), (.014, .06), (.006, .085), (.0004, .09)], (.29, .21, 1.205), 20)
    with at(.33, .28, .72): cyl('paper_white', .052, .11, (-.055, -.06, 0), 36, .002, rot=(0, 90, 0), bottom=True); tube('nickel', [(-.07, 0, .0), (-.07, -.06, 0), (.07, -.06, 0), (.07, 0, 0)], .005, 10)
    col(.40, .60, .43, 0, -.0, 0); col(.5, .22, .28, 0, .24, 1.82); anchor('sit', 0, -.05, .43)
@asset('washbasin', 'bathroom sink home hotel hospital', 'Pedestal basin with nickel taps.', views=((-.6, -1.4, .7),))
def _():
    E = 'porcelain'; lathe(E, catmull([(.12, 0), (.125, .02), (.09, .06), (.072, .20), (.070, .45), (.085, .62), (.13, .68)], 6), segs=56, crease=60, gv=False)
    def top(u, v): x, y = (u - .5) * .60, (v - .5) * .48; r = np.sqrt((x / .215) ** 2 + ((y + .03) / .150) ** 2); d = np.clip(1.05 - r, 0, 1); e = np.maximum(np.abs(x) / .30, np.abs(y) / .24); return x, y, .815 - .15 * (1 - (1 - np.minimum(d * 1.4, 1)) ** 2) - .012 * np.clip((r - 1.0) * 0, 0, 1) + .010 * np.clip((e - .92) / .05, 0, 1) * (e < 2)
    surf(E, top, 130, 100, .6, .48); surf(E, lambda u, v: ((u - .5) * .60 * np.interp(v, [0, .3, 1], [1, .98, .42]), 0 * u, 0 * u), 2, 2, 1, 1) if 0 else None
    def under(u, v): a = 2 * pi * u; c, s = np.cos(a), np.sin(a); k = np.interp(v, [0, .25, .5, 1], [1, .99, .85, .40]); e = np.interp(v, [0, .4, 1], [.22, .3, 1.]); return np.sign(c) * np.abs(c) ** e * .30 * k, np.sign(s) * np.abs(s) ** e * .24 * k, np.interp(v, [0, .25, .5, 1], [.824, .775, .72, .655])
    surf(E, under, 110, 20, 2., .3, wrapu=True, flip=False); tube(E, np.stack(under(np.linspace(0, 1, 130, endpoint=False), np.zeros(130)), -1), .008, 12, closed=True); box(E, (.60, .03, .10), (0, .225, .81), .010, 'x', seg=4)
    for s in (-1, 1): lathe('nickel', [(.02, 0), (.02, .006), (.012, .012), (.011, .05)], (s * .17, .16, .818), 24); tube('nickel', [(s * .17, .16, .85), (s * .17, .10, .855), (s * .17, .075, .835)], [.010, .009, .008], 14, smooth=4); [tube('porcelain', [(s * .17, .16, .875), (s * .17 + .026 * cos(a), .16 + .026 * sin(a), .878)], [.006, .008], 12) for a in np.linspace(0, 2 * pi, 5)[:4]]
    lathe('nickel', [(0, .003), (.02, .003), (.022, 0)], (0, -.03, .666), 24); box('soapbar', (.075, .048, .024), (.0, .165, .82), .008, seg=4); tube('steel', [(0, .1, .60), (0, .2, .50), (0, .24, .5)], .016, 14, smooth=4); col(.60, .48, .83); anchor('use', 0, -.55, 0)
@asset('cabinet_medicine', 'bathroom cabinet hospital home wall', 'Mirror-fronted medicine cabinet; door hinged left, bottles inside. Back at y=0, origin at its centre.', floor=False, views=((-.6, -1.5, .1),))
def _():
    P = 'pw_white'; W, H, D = .42, .56, .14; [box(P, (.014, D, H), (s * (W / 2 - .007), -D / 2, -H / 2), .002, 'z') for s in (-1, 1)]; [box(P, (W - .028, D, .014), (0, -D / 2, z), .002, 'x') for z in (-H / 2, H / 2 - .014)]; box(P, (W - .028, .008, H - .03), (0, -.004, -H / 2 + .014), .001); [box('glass', (W - .03, D - .03, .005), (0, -D / 2 + .005, z), .001) for z in (-.09, .08)]
    for z, L in ((-.266, ['bottle_tonic', 'bottle_aspirin']), (-.085, ['bottle_iodine', 'bottle_aspirin', 'box_soda']), (.085, ['bottle_iodine', 'box_cocoa'])): stock(L, .36, .06, -.18, -.095, z, .16, int(abs(z) * 100), .9, rows=1)
    with node('door_main', (-W / 2, -D, 0)): box(P, (W, .018, H), (0, -D - .010, -H / 2), .003, 'z', skip='f'); frame(P, W, H, [(0, 0), (0, .004), (.003, .006), (.03, .005), (.036, -.001)], (0, -D - .019, -H / 2), r=.001); surf('mirror', lambda u, v: ((u - .5) * (W - .068), 0 * u - D - .0195, (v - .5) * (H - .068)), 2, 2, 1, 1); knob('nickel', .008, (W / 2 - .018, -D - .024, 0))
