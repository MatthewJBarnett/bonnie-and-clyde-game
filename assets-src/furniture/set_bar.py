from set_goods import *
def bentwood(M='mahogany', seat='leather_brown', cane=False):
    """Bentwood cafe chair: hoop back, round seat, splayed legs, stretcher ring."""
    z = .455; tube(M, [(.195 * cos(a), .195 * sin(a), z - .008) for a in np.linspace(0, 2 * pi, 48, endpoint=False)], .017, 14, closed=True, flat=1.25); disc(None, .185, (0, 0, z - .012), mat='pine_old')
    with warp(lambda P: P - np.stack([0 * P[:, 0], 0 * P[:, 0], .010 * np.exp(-(P[:, 0] ** 2 + P[:, 1] ** 2) / .02)], 1)): lathe('wicker' if cane else M, [(.187, z), (.180, z + .008), (.15, z + .008), (0, z + .005)], segs=48, step=.03, gv=False)
    for s in (-1, 1): tube(M, [(s * .19, -.21, 0), (s * .175, -.185, .2), (s * .15, -.155, .40), (s * .148, -.15, z - .01)], [.0115, .0135, .017, .017], 14, smooth=5)
    H = [(-.185, .275, 0), (-.168, .22, .25), (-.158, .185, .46), (-.160, .205, .66), (-.135, .245, .80), (-.07, .272, .885), (0, .278, .905)]; tube(M, H + [(-x, y, z_) for x, y, z_ in H[-2::-1]], [.012, .014, .0155, .0135, .013, .013, .013, .013, .013, .0135, .0155, .014, .012], 14, smooth=6)
    I = [(-.085, .175, .455), (-.09, .20, .60), (-.082, .232, .73), (-.045, .255, .815), (0, .26, .832)]; tube(M, I + [(-x, y, z_) for x, y, z_ in I[-2::-1]], .0095, 12, smooth=6); tube(M, [(.155 * cos(a), .165 * sin(a), .215) for a in np.linspace(0, 2 * pi, 48, endpoint=False)], .0085, 10, closed=True)
    [screw('brass', .005, (s * .158, .168, .45)) for s in (-1, 1)]; anchor('sit', 0, 0, z)
asset('chair_bentwood', 'chair bar cafe diner', 'Bentwood cafe chair, dark.', views=((-.7, -1.5, .5),))(bentwood)
asset('chair_cane', 'chair cafe home hotel', 'Bentwood chair in lighter wood with a cane seat.')(lambda: bentwood('oak', cane=True))
@asset('table_saloon', 'table bar cafe poker', 'Round saloon table 0.95 m on a cast pedestal; top at 0.74 m.', views=((-.6, -1.4, .7),))
def _():
    M = 'oak_dark'; n = 6
    for i in range(n):  # boards clipped to the circle
        w = .95 / n; y = -.475 + (i + .5) * w; pts = []; r = .475
        for yy in np.linspace(y - w / 2 + .0006, y + w / 2 - .0006, 7): pts.append((math.sqrt(max(0, r * r - yy * yy)), yy))
        extrude(M, pts + [(-a, b) for a, b in pts[::-1]], .030, 'z', (0, 0, .725), 30, cb=.0025, gl=False) if 0 else None
    lathe(M, fil([(0, .710), (.45, .710), (.475, .716), (.475, .734), (.468, .740), (.40, .740), (0, .740)], .004, 3), segs=96, gv=True, step=.05) if 0 else None
    def top(P): return P
    with opts(step=.05):
        for i in range(n):
            w = .95 / n; a, b = -.475 + i * w, -.475 + (i + 1) * w; f = lambda u, v, a=a, b=b: ((2 * u - 1) * np.sqrt(np.clip(.475 ** 2 - (a + .0005 + (b - a - .001) * v) ** 2, 0, 1)), a + .0005 + (b - a - .001) * v, .740 - .0012 * np.abs(2 * v - 1) ** 24); surf(M, f, 24, 8, .95, w)
    lathe(M, [(0, .712), (.462, .712), (.475, .718), (.4755, .7345), (.474, .738), (.470, .7401)], segs=96, gv=False)
    I = 'iron'; lathe(I, fil([(.05, .70), (.16, .708), (.16, .7115)], .002, 2)[::1], segs=40); lathe(I, catmull([(.10, .085), (.05, .11), (.042, .16), (.058, .20), (.036, .25), (.030, .42), (.036, .58), (.055, .62), (.034, .66), (.05, .70)], 5), segs=40, crease=60)
    for i in range(4):
        with at(rz=45 + 90 * i): bar(I, [(.03, 0, .12), (.12, 0, .115), (.22, 0, .07), (.30, 0, .035), (.335, 0, .02)], .055, .035, .010, smooth=6, scale=[1.1, 1, .8, .75, .9]); lathe(I, [(0, 0), (.03, 0), (.033, .01), (.025, .024), (0, .026)], (.325, 0, 0), 24)
    r = np.random.default_rng(5); [flatpic('d_ring', .075, .075, (q * cos(a), q * sin(a), .7402), r.uniform(0, 360), back=0) for q, a in ((r.uniform(.1, .4), r.uniform(0, 6.28)) for _ in range(7))]
    col(.95, .95, .03, 0, 0, .71); col(.12, .12, .71); [anchor(f'seat_{i}', .72 * cos(i * pi / 2), .72 * sin(i * pi / 2), 0) for i in range(4)]
def stool(top='leather_ox', chrome=False, h=.76):
    M = 'chrome' if chrome else 'iron'
    lathe(M, fil([(0, 0), (.19, 0), (.195, .012), (.17, .028), (.08, .05), (.05, .085), (.034, .10), (.032, h - .10), (.05, h - .08), (.05, h - .06), (.13, h - .055)], .012, 4), segs=64, crease=45); [bar(M, [(0, 0, .28), (.17 * cos(a), .17 * sin(a), .26)], .012, .012, .003) for a in ()]; tube(M, [(.165 * cos(a), .165 * sin(a), .26) for a in np.linspace(0, 2 * pi, 60, endpoint=False)], .009, 12, closed=True); [tube(M, [(.03 * cos(a), .03 * sin(a), .30), (.165 * cos(a), .165 * sin(a), .26)], .007, 10, caps=False) for a in np.linspace(0, 2 * pi, 4, endpoint=False)]
    with node('seat', (0, 0, h - .05)): 
        with warp(wob(.002, .12, 4)): lathe(top, catmull([(.15, h - .045), (.178, h - .035), (.186, h - .012), (.176, h + .012), (.13, h + .024), (.06, h + .024), (.0005, h + .018)], 6), segs=64, crease=70, gv=False, step=.02)
        lathe('chrome' if chrome else 'brass_old', [(.17, h - .056), (.182, h - .054), (.184, h - .036), (.178, h - .032)], segs=64); [rivet('brass_old', .0042, (.1845 * cos(a), .1845 * sin(a), h - .045), (0, 90, degrees(a))) for a in np.linspace(0, 2 * pi, 40, endpoint=False)] if not chrome else None
    anchor('sit', 0, 0, h + .02)
asset('stool_bar', 'stool bar saloon', 'Bar stool on a cast base, seat turns.')(stool); asset('stool_diner', 'stool diner cafe drugstore', 'Chrome lunch-counter stool with red leather seat.')(lambda: stool('leather_ox', True, .72))
@asset('bar_counter', 'bar counter saloon hero', 'Mahogany bar, 2.4 m section; repeat along x. Foot rail, towel rings, sink and shelves behind.', views=((-.6, -1.6, .4), (.5, 1.6, .7), (-.3, -1, .3, 2.6, -.5, -.3, .9)))
def _():
    W, M = 2.4, 'mahogany'; box('marble_black', (W, .56, .09), (0, .04, 0), .004, 'x'); 
    n = 4; w = W / n
    for i in range(n): panels(M, w - .10, .82, (-W / 2 + (i + .5) * w, -.26, .13), .075, (), th=.024)
    box(M, (W, .03, .04), (0, -.255, .09), .008, 'x', skip='k')
    for i in range(n + 1):
        x = -W / 2 + i * w; e = i in (0, n); x += .025 if i == 0 else -.025 if i == n else 0; ww = .05 if e else .10; box(M, (ww, .05, .84), (x, -.265, .09), .003, 'z', skip='k')
        if not e: turned(M, [(.030, 0), (.030, .03), (.020, .05), (.026, .10), (.034, .30), (.030, .42), (.020, .47), (.030, .50), (.030, .53)], (x, -.30, .16), 32); box(M, (.075, .06, .06), (x, -.30, .10), .004); extrude(M, fil([(-.29, .69), (-.33, .69), (-.345, .74), (-.33, .80), (-.36, .86), (-.41, .92), (-.41, .95), (-.29, .95)], .015, 4, True), .06, 'x', (x, 0, 0), cb=.004)
    extrude(M, fil([(-.29, .95), (-.30, .95), (-.32, .965), (-.36, .975), (-.375, .99), (-.40, 1.0), (-.29, 1.0)], .004, 3, True), W, 'x')
    for i, (y, d) in enumerate(((-.33, .20), (-.14, .18), (.04, .18), (.21, .16))): box(M, (W, d - .0006, .045), (0, y, 1.0), .0015 if 0 < i < 3 else .010, 'x', seg=4)
    extrude(M, fil([(-.445, 1.03), (-.445, 1.055), (-.425, 1.068), (-.40, 1.062), (-.385, 1.045), (-.40, 1.03)], .008, 4, True), W, 'x', crease=50)
    B = 'brass'; tube(B, [(-W / 2, -.47, .17), (0, -.47, .17), (W / 2, -.47, .17)], .025, 28, caps=False)
    for x in (-.9, -.3, .3, .9): lathe(B, [(.034, 0), (.034, .008), (.014, .016), (.012, .14)], (x, -.29, .17), 28, 40, (90, 0, 0)); lathe(B, [(.0275, -.02), (.031, -.016), (.031, .016), (.0275, .02)], (x, -.47, .17), 32, rot=(0, 90, 0))
    for x in (-.6, .6):
        lathe(B, [(.016, 0), (.016, .005), (.006, .01), (.006, .035)], (x, -.29, .90), 20, rot=(90, 0, 0)); tube(B, [(x + .05 * cos(a), -.322, .845 + .05 * sin(a)) for a in np.linspace(0, 2 * pi, 36, endpoint=False)], .004, 10, closed=True)
        surf('towel', lambda u, v, x=x: (x + (u - .5) * (.07 + .16 * np.abs(2 * v - 1) ** .7), -.322 - .012 * np.sign(v - .5) * 1. - .012 * np.sin(u * 14 + v), .80 - .42 * np.abs(2 * v - 1) ** 1.3 + .015), 24, 40, .22, .8, two=.0025)
    # working side
    [box('pine_old', (.025, .44, .86), (x, .05, .09), .002, 'z') for x in (-W / 2 + .013, -.4, .4, W / 2 - .013)]; box('pine_old', (W, .02, .10), (0, .27, .90), .002, 'x')
    for z in (.10, .50): box('pine_old', (W - .05, .44, .022), (0, .05, z), .002, 'x')
    surf('galvanized', lambda u, v: ((u - .5) * .70, .05 + (v - .5) * .36, .93 - .17 * (1 - np.abs(2 * u - 1) ** 9) * (1 - np.abs(2 * v - 1) ** 7)), 40, 28, .8, .5, two=.002); tube(B, [(0, .22, .90), (0, .22, 1.02 - .04), (0, .15, 1.0 - .02), (0, .12, .93)], .009, 12, smooth=5) if 0 else None
    r = np.random.default_rng(2)
    for i in range(14):
        with at(-W / 2 + .09 + i % 7 * .085, -.06 + i // 7 * .085, .522): tumbler(.034, .10)
    for i, k in enumerate(['bottle_beer'] * 10):
        with at(.50 + i % 5 * .075, -.06 + i // 5 * .08, .522, rz=r.uniform(-40, 40)): G[k][0]()
    for x, rz in ((-.85, 4), (.8, -3)):
        with at(x, .05, .122, rz=rz): crate(.46, .34, .26)
    anchor('barman', 0, .75, 0); [anchor(f'customer_{i}', -.8 + i * .8, -.75, 0) for i in range(3)]; col(W, .74, 1.05, 0, -.07, 0)
@asset('back_bar', 'bar saloon shelf hero', 'Back bar 2.4 m wide with mirror, columns and bottles.', views=((-.5, -1.6, .15), (-.1, -1, .05, 2.6, -.3, -.1, 1.35)))
def _():
    W, M = 2.4, 'mahogany'; D = .50; box('marble_black', (W, D, .08), (0, 0, 0), .004, 'x')
    for i in range(4): panels(M, W / 4 - .02, .76, (-W / 2 + (i + .5) * W / 4, -D / 2 + .012, .08), .07, (), th=.022); knob('brass', .010, (-W / 2 + (i + .5) * W / 4 + (.24 if i % 2 == 0 else -.24), -D / 2 + .012, .50))
    [box(M, (.02, D - .02, .76), (s * (W / 2 - .01), 0, .08), .002, 'z') for s in (-1, 1)]; [box(M, (.022, .03, .76), (-W / 2 + i * W / 4, -D / 2 + .02, .08), .002) for i in range(1, 4)]; box(M, (W + .04, .27, .035), (0, -.125, .84), .008, 'x', seg=4); box(M, (W + .04, .25, .035), (0, .13, .84), .001, 'x')
    zt = 2.12; bx = W / 2 - .09
    for s in (-1, 1):
        for x in (bx, .46):
            box(M, (.13, .13, .10), (s * x, .10, .875), .005); lathe(M, catmull([(.058, 0), (.058, .02), (.045, .035), (.05, .055), (.042, .075), (.040, .3), (.043, .6), (.036, .88), (.042, .895), (.036, .91), (.05, .96), (.058, 1.0)], 5), (s * x, .10, .975), 40, 50); box(M, (.13, .13, .05), (s * x, .10, 1.975), .005); [tube(M, [(s * x + .0405 * cos(a), .10 + .0405 * sin(a), 1.09), (s * x + .043 * cos(a), .10 + .043 * sin(a), 1.55), (s * x + .037 * cos(a), .10 + .037 * sin(a), 1.83)], .0035, 6) for a in np.linspace(0, 2 * pi, 16, endpoint=False)]
    box(M, (W, .02, 1.16), (0, D / 2 - .012, .875), .001, 'x')
    for x, w in ((0, .80), (-.785, .50), (.785, .50)): frame(M, w, 1.10, [(0, 0), (0, .02), (.006, .026), (.03, .022), (.04, .010), (.042, 0)], (x, D / 2 - .022, .895), r=.002); surf('mirror', lambda u, v: (x + (u - .5) * (w - .08), 0 * u + D / 2 - .025, .935 + v * 1.02), 2, 2, 1, 1)
    mould(M, fil([(0, 0), (.01, 0), (.01, .05), (.03, .07), (.05, .075), (.05, .12), (.07, .14), (.11, .17), (.13, .18), (.13, .21), (0, .21)], .003, 3), [(-W / 2, D / 2), (-W / 2, .02), (W / 2, .02), (W / 2, D / 2)], pos=(0, 0, 2.02)); box(M, (W, .23, .02), (0, .135, 2.21), .001, 'x'); extrude(M, fil([(-.55, 0), (.55, 0), (.46, .05), (.30, .06), (.20, .15), (0, .19), (-.20, .15), (-.30, .06), (-.46, .05)], .05, 6, True), .035, 'y', (0, .05, 2.23), cb=.004); [box(M, (.02, .015, .02), (-W / 2 + .02 + i * .04, .013, 2.075), .002) for i in range(60)]; pic('d_bar', .62, .10, (0, .032, 2.265))
    for x, w in ((-.785, .52), (.785, .52)):
        for z in (1.17, 1.45, 1.73): box(M, (w + .06, .13, .018), (x, .13, z), .003, 'x')
    L = ['bottle_rye', 'bottle_gin', 'bottle_bourbon', 'bottle_brandy', 'bottle_rum', 'bottle_wine']
    for j, x in enumerate((-.785, .785)):
        for i, z in enumerate((.875, 1.188, 1.468, 1.748)): 
            if z == 1.748: 
                for k in range(8):
                    with at(x - .24 + k * .068, .13, z): tumbler(.03, .10)
            else: stock(L[(i + j * 2) % 6:] + L[:(i + j * 2) % 6], .50, .10, x - .25, .085, z, .5, 40 + i + j * 7, .92, rows=1)
    stock(['bottle_wine', 'bottle_rye', 'bottle_brandy'], .74, .2, -.37, .0, .875, .3, 77, .8, rows=2)
    with at(.52, -.12, .875): pic('photo_cabin', .1, .075, (0, .02, 0), (-12, 0, 0), .001)
    anchor('bottles', 0, .05, .88); col(W, D, .875); col(W, .2, 1.3, 0, .15, .875)
@asset('counter_diner', 'counter diner cafe drugstore', 'Lunch counter 1.8 m: enamel front, linoleum top with chrome edge, napkins and sugar.', views=((-.6, -1.6, .5),))
def _():
    W = 1.8; box('pm_black', (W, .48, .12), (0, .05, 0), .003, 'x'); box('porcelain', (W, .02, .78), (0, -.20, .12), .003, 'x'); [box('chrome', (W, .008, .014), (0, -.212, z), .003, 'x') for z in (.30, .34, .38)]; [box('chrome', (.02, .008, .78), (x, -.212, .12), .003, 'z') for x in (-W / 2 + .01, 0, W / 2 - .01)]; box('pw_cream', (W, .02, .78), (0, .28, .12), .002, 'x', skip='k'); [box('pw_cream', (.02, .5, .78), (s * (W / 2 - .01), .04, .12), .002, 'z') for s in (-1, 1)]
    box('enam_red', (W, .66, .032), (0, 0, .90), .003, 'x'); extrude('chrome', [(-.336, .894), (-.342, .90), (-.342, .905), (-.338, .908), (-.342, .912), (-.342, .918), (-.338, .921), (-.342, .925), (-.342, .931), (-.336, .936), (-.328, .934), (-.328, .896)], W, 'x', r=.0015)
    for x in (-.5, .45):
        with at(x, .1, .932): box('chrome', (.12, .09, .15), (0, 0, 0), .010, seg=4); box('paper_white', (.09, .001, .11), (0, -.0455, .02), 1e-4)
        with at(x + .13, .08, .932): lathe('glass', fil([(0, .004), (.033, .004), (.036, .01), (.032, .10), (.028, .11)], .006, 3), segs=32, gv=False); lathe('sheet_white', [(0, .072), (.032, .068), (.0345, .012), (0, .006)][::-1], segs=28); lathe('chrome', [(.031, .105), (.031, .115), (.022, .135), (.008, .142), (.006, .16), (0, .16)], segs=28)
        [(lathe('g_clear', [(.016, 0), (.018, .05), (.012, .06)], (x - .10 + q * .04, .1, .932), 20), lathe('chrome', [(.013, .058), (.013, .066), (.008, .075), (0, .076)], (x - .10 + q * .04, .1, .932), 20)) for q in (0, 1)]
    with at(0, -.12, .932): plate_(); 
    with at(-.02, -.11, .939, rz=20): extrude('bread', fil([(-.05, 0), (.05, 0), (.055, .06), (.04, .09), (-.04, .09), (-.055, .06)], .02, 4, True), .012, 'z', (0, 0, .008), cb=.003)
    with at(.2, -.13, .932, rz=-40): cupsaucer()
    col(W, .64, .935); anchor('server', 0, .7, 0)
def cloth_top(mat, W, D, z, drop=.22, seed=1):
    def f(u, v):
        x, y = (u - .5) * (W + 2 * drop), (v - .5) * (D + 2 * drop); ex, ey = np.maximum(np.abs(x) - W / 2, 0), np.maximum(np.abs(y) - D / 2, 0); e = np.hypot(ex, ey); fold = .018 * np.sin(x * 26 + seed) * np.sin(y * 24 + 1) * np.clip(e / drop, 0, 1); return (np.sign(x) * (np.minimum(np.abs(x), W / 2) + np.where(ex > 0, .012 + .10 * ex + fold, 0)), np.sign(y) * (np.minimum(np.abs(y), D / 2) + np.where(ey > 0, .012 + .10 * ey + fold, 0)), z + .003 - np.where(e > 0, e * .985, 0) + .0012 * np.sin(x * 9) * np.sin(y * 8 + 2))
    surf(mat, f, 90, 70, W + 2 * drop, D + 2 * drop, two=.0015)
@asset('booth', 'booth diner bar cafe seat', 'Pair of high-backed booth benches with a table between, along x 1.9 m.', views=((-.5, -1.6, .55),))
def _():
    M = 'oak_dark'; D = 1.12
    for s in (-1, 1):
        with at(s * .95, 0, 0, s=(-s, 1, 1)):
            for y in (-D / 2 + .02, D / 2 - .02): extrude(M, fil([(0, 0), (.50, 0), (.48, .20), (.50, .40), (.47, .47), (.30, .55), (.14, .80), (.115, 1.20), (.06, 1.24), (0, 1.20)], .035, 6, True), .038, 'y', (0, y, 0), cb=.004)
            with at(.035, 0, .50, rz=90): panels(M, D - .08, .70, (0, 0, 0), .07, (), 2, th=.02)
            box(M, (.02, D - .08, .34), (.46, 0, .06), .002, 'y'); box(M, (.45, D - .08, .02), (.25, 0, .40), .002, 'y')
            with at(.275, 0, .42): cushion('leather_ox', .43, D - .085, .085, puff=.025, tuft=None, b=.03, sag=.012, wr=.006, step=.03, piping='leather_black')
            with at(.075, 0, .86, ry=94): cushion('leather_ox', .58, D - .09, .05, (0, 0, 0), puff=.012, b=.02, tuft=(5, 8, .014), wr=.003, step=.022)
    box(M, (.62, D - .06, .032), (0, 0, .73), .008, 'y', seg=4); lathe('iron', fil([(0, 0), (.22, 0), (.225, .015), (.06, .05), (.035, .08), (.032, .68), (.12, .71), (.13, .73)], .02, 5), segs=56, crease=50)
    with at(0, .42, .762): box('chrome', (.12, .09, .15), (0, 0, 0), .010, seg=4)
    with at(-.12, -.2, .762, rz=-90): plate_()
    with at(.17, -.12, .762, rz=60): cupsaucer()
    with at(.12, .2, .762, rz=88): pic('menu', .15, .21, (0, 0, .0), (-90, 0, 0), .001)
    for s in (-1, 1): anchor(f'sit_{(s + 1) // 2}', s * .66, 0, .5); col(.55, D, .5, s * .70, 0, 0); col(.12, D, 1.24, s * .89, 0, 0)
    col(.62, D - .06, .77)
@asset('beer_tap', 'bar saloon small', 'Nickel draught column with three ebony handles.', floor=False)
def _():
    lathe('nickel', fil([(0, 0), (.075, 0), (.078, .012), (.05, .025), (.035, .05), (.033, .30), (.045, .31)], .006, 4), segs=48, crease=50); cyl('nickel', .038, .34, (-.17, 0, .345), 40, .008, rot=(0, 90, 0), bottom=True); [ball('nickel', .036, (s * .172, 0, .345), 24) for s in (-1, 1)]
    for x in (-.11, 0, .11): lathe('nickel', [(.02, .03), (.022, .045), (.016, .055), (.013, .075), (.013, .09)], (x, 0, .345), 28, 45, (90, 0, 0)); tube('nickel', [(x, -.085, .345), (x, -.11, .34), (x, -.12, .315), (x, -.12, .27)], [.012, .012, .010, .008], 14, smooth=5); tube('nickel', [(x, -.095, .355), (x, -.10, .39)], .005, 10); turned('ebony', [(.008, 0), (.010, .02), (.016, .07), (.018, .095), (.012, .11), (.0005, .115)], (x, -.10, .385), 24, (12, 0, 0))
@asset('spittoon', 'bar saloon law bank small', 'Brass cuspidor.')
def _(): lathe('brass_old', catmull([(0, .002), (.085, .003), (.115, .03), (.118, .07), (.085, .115), (.052, .135), (.06, .16), (.115, .195), (.14, .205), (.138, .209), (.10, .195), (.05, .165), (.042, .135), (.075, .10), (.10, .06), (.08, .02), (0, .015)], 5), segs=64, crease=60)
