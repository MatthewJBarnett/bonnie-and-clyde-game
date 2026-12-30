from set_kitchen import *
# ------------------------------------------------------------------ jail
@asset('cell_front', 'cell jail law prison hero', 'Riveted cell front, 2.4 m wide and high; door_main slides or swings, hinged left. Repeat side by side.', views=((-.6, -1.6, .25), (.1, -1, .15, 2.6, .35, -.1, 1.05)))
def _():
    P = 'pm_grey'; W, H = 2.4, 2.4; x0, x1 = -.05, .75
    def flat(x, y, z, w, h, axis='x'): box(P, (w, .012, h), (x, y, z), .002, axis)
    def bars(xs, z0, z1, y=0): [tube(P, [(x, y, z0), (x, y, (z0 + z1) / 2), (x, y, z1)], .0125, 16, caps=False) for x in xs]
    def rv(x, z, y=-.013): rivet(P, .0085, (x, y - .0, z))
    for z in (.0, .80, 1.60, H - .06):
        for a, b in ((-W / 2, x0), (x1, W / 2)):
            for y in (-.007, .007): box(P, (b - a, .006, .06), ((a + b) / 2, y * 1.6, z), .0015, 'x')
    box(P, (W, .05, .07), (0, 0, H - .07), .006, 'x'); box(P, (W, .06, .03), (0, 0, 0), .004, 'x')
    for x in (-W / 2 + .025, x0 - .025, x1 + .025, W / 2 - .025): box(P, (.05, .05, H), (x, 0, 0), .006, 'z')
    X = list(np.arange(-W / 2 + .13, x0 - .08, .105)); X2 = list(np.arange(x1 + .13, W / 2 - .08, .105)); bars(X + X2, .03, H - .07); [rv(x, z + .03) for x in X + X2 for z in (.80, 1.60)]
    box(P, (x1 - x0, .012, .10), ((x0 + x1) / 2, 0, 2.05 + .0), .003, 'x'); bars(np.arange(x0 + .10, x1 - .05, .105), 2.10, H - .07)
    with node('door_main', (x0 + .012, -.0, 0)):
        a, b = x0 + .012, x1 - .012; [box(P, (.05, .022, 1.98), (x, 0, .045), .004, 'z') for x in (a + .027, b - .027)]; [[box(P, (b - a - .10, .006, .055), ((a + b) / 2, y, z), .0015, 'x') for y in (-.011, .011)] for z in (.05, .55, 1.02, 1.50, 1.965)]; Xd = list(np.linspace(a + .125, b - .125, 6)); bars(Xd, .05, 2.0); [rv(x, z + .027, -.014) for x in Xd for z in (.05, .55, 1.02, 1.50, 1.965)]
        box(P, (.17, .055, .26), (b - .085, -.0, .97), .006, seg=3); [rivet(P, .008, (b - .085 + q * .065, -.0275, .97 + w)) for q in (-1, 1) for w in (.03, .23)]; lathe('steel', [(.022, 0), (.022, .004), (.017, .007), (.016, .004)], (b - .085, -.0275, 1.10), 28, rot=(90, 0, 0)); box('black', (.006, .002, .024), (b - .085, -.0325, 1.085), 1e-4); cyl('black', .006, .001, (b - .085, -.0318, 1.108), 14, rot=(90, 0, 0)); tube('steel', [(b - .15, -.03, .86), (b - .15, -.065, .87), (b - .15, -.065, .95), (b - .15, -.03, .96)], .008, 12, smooth=5) if 0 else None
        tube('steel', [(a + .17, -.012, 1.20), (a + .17, -.06, 1.20), (a + .17, -.06, 1.00), (a + .17, -.012, 1.00)], .009, 12, smooth=4) if 0 else None
        box(P, (.36, .10, .012), ((a + b) / 2 - .05, -.06, 1.10), .003); [box(P, (.012, .10, .03), ((a + b) / 2 - .05 + s * .174, -.06, 1.10), .002) for s in (-1, 1)]
    for z in (.30, 1.05, 1.80): hinge(P, .14, (x0 + .004, -.03, z), .013); box(P, (.05, .008, .10), (x0 - .024, -.028, z - .05), .002); box(P, (.05, .008, .10), (x0 + .034, -.018, z - .05), .002)
    anchor('inside', .35, 1.2, 0); anchor('outside', .35, -.9, 0); col(x0 + W / 2, .06, H, (x0 - W / 2) / 2, 0, 0); col(W / 2 - x1, .06, H, (x1 + W / 2) / 2, 0, 0); col(x1 - x0, .03, 2.0, (x0 + x1) / 2, 0, .03, 'door_main'); col(x1 - x0, .06, .35, (x0 + x1) / 2, 0, 2.05)
@asset('cell_bunk', 'cell jail prison bed', 'Steel double bunk on wall chains with straw ticks and blankets. Back against the wall.', views=((-.8, -1.4, .4),))
def _():
    P = 'pm_grey'; W, L = .70, 1.90
    for k, z in enumerate((.42, 1.32)):
        for s in (-1, 1): box(P, (L, .04, .006), (0, s * (W / 2 - .02), z), .001, 'x'); box(P, (L, .006, .045), (0, s * (W / 2 - .003), z - .04), .001, 'x'); box(P, (.006, W, .045), (s * (L / 2 - .003), 0, z - .04), .001, 'y')
        [box(P, (.028, W - .02, .004), (-L / 2 + .1 + i * .155, 0, z + .006), .001, 'y') for i in range(12)]; [box(P, (L - .04, .028, .004), (0, -W / 2 + .1 + i * .125, z + .010), .001, 'x') for i in range(5)]
        for s in (-1, 1):
            a, b = np.array([s * (L / 2 - .08), -W / 2 + .015, z + .01]), np.array([s * (L / 2 - .08), W / 2 - .0, z + .62]); n = 26; d = b - a; q = np.linalg.norm(d); d /= q; e = np.array([1., 0, 0]); f = np.cross(d, e)
            for i in range(n): c = a + d * q * (i + .5) / n; w = e if i % 2 else f; tube('steel', [c + d * .017 * cos(t) + w * .0085 * sin(t) for t in np.linspace(0, 2 * pi, 12, endpoint=False)], .0032, 6, closed=True)
            lathe('steel', [(.022, 0), (.022, .006), (.012, .010), (0, .011)], tuple(b), 20, rot=(90, 0, 0))
        with at(0, 0, z + .012): cushion('ticking', L - .08, W - .06, .085, puff=.02, b=.032, tuft=(8, 3, .012), wr=.010, seed=k + 2, step=.035)
        with at(-L / 2 + .26, .0, z + .10, rz=90): pillow('ticking', .52, .32, .10, 4 + k)
        with at(.2, 0, z + .143): surf('wool_grey', lambda u, v: ((u - .5) * 1.25, -W / 2 + .02 + v * .70 - .02 * np.sin(u * 5), .008 + .010 * np.sin(u * 9 + v * 5 + k) * np.sin(v * 6) + .012 * np.exp(-((u - .5 - .2 * v) / .05) ** 2) - np.where(v < .06, (.06 - v) * 2.4, 0)), 70, 40, 1.25, .7, two=.004)
        for s in (-1, 1): box(P, (.05, .012, .12), (s * (L / 2 - .10), W / 2 - .002, z - .06), .002)
    col(L, W, .12, 0, 0, .40); col(L, W, .12, 0, 0, 1.30); anchor('sleep_l', 0, 0, .53); anchor('sit', .3, -.2, .53)
@asset('desk_sheriff', 'desk law sheriff office', 'Plain oak desk with a gun-belt drawer, ledgers, coffee and keys on it.', views=((-.6, -1.4, .7),))
def _():
    from set_office import desk; desk(1.45, .80, .765, 'oak', False)
    with at(-.45, .15, .765, rz=10): candlestick()
    with at(-.02, -.10, .765, rz=-4): flatpic('ledger', .46, .32, (0, 0, .020), back=0); box('paper', (.46, .32, .014), (0, 0, .005), .003); box('leather_black', (.48, .335, .005), (0, 0, 0), .001)
    with at(.42, -.12, .765, rz=40): cupsaucer()
    with at(.42, .2, .765): box('oak_dark', (.32, .24, .05), (0, 0, 0), .004); [box('paper', (.29, .21, .002), (rnd(-.005, .005), rnd(-.005, .005), .05 + i * .002), .0004, rot=(0, 0, rnd(-4, 4))) for i in range(8)]
    with at(.40, .195, .7825, rz=-3): flatpic('wanted', .21, .285, (0, 0, .002), 12)
    with at(.16, .16, .766):
        tube('steel', [(.055 * cos(t), .055 * sin(t), .006) for t in np.linspace(0, 2 * pi, 40, endpoint=False)], .003, 8, closed=True)
        for i in range(5):
            with at(.055 * cos(3.6 + i * .28), .055 * sin(3.6 + i * .28), .004, rz=200 + i * 17): tube('steel', [(.010 + .011 * cos(t), .011 * sin(t), 0) for t in np.linspace(0, 2 * pi, 16, endpoint=False)], .0026, 6, closed=True); tube('steel', [(.02, 0, 0), (.095, 0, 0)], .0032, 10); box('steel', (.016, .018, .003), (.084, .011, -.0015), .0008)
# ------------------------------------------------------------------ church
def pew(W=2.2):
    M = 'oak_dark'
    for s in (-1, 1): extrude(M, fil([(.28, 0), (-.24, 0), (-.24, .06), (-.20, .14), (-.235, .40), (-.25, .60), (-.20, .655), (-.11, .64), (.10, .66), (.20, .78), (.255, .95), (.32, .955), (.335, .90), (.28, .5)], .05, 7, True), .042, 'x', (s * (W / 2 - .021), 0, 0), cb=.005, gl=False); lathe(M, catmull([(.052, 0), (.050, .006), (.030, .012), (.020, .010), (.0005, .014)], 4), (s * W / 2, -.195, .585), 28, 60, (0, 90 * s, 0)); extrude(M, fil([(-.10, .14), (.10, .14), (.10, .42), (0, .50), (-.10, .42)], .03, 5, True), .006, 'x', (s * (W / 2 + .001), .06, 0), cb=.002, gl=False)
    with warp(lambda P: P - np.stack([0 * P[:, 0], 0 * P[:, 0], .008 * np.exp(-((P[:, 1] + .02) / .1) ** 2)], 1)): box(M, (W - .084, .20, .030), (0, -.115, .415), .008, 'x', seg=3, step=.05); box(M, (W - .084, .20, .030), (0, .085, .415), .002, 'x', step=.05)
    [box(M, (W - .084, .024, .155), (0, .205 + i * .036, .44 + i * .157), .002 if i < 2 else .008, 'x', rot=(-13, 0, 0)) for i in range(3)]; box(M, (W - .084, .02, .08), (0, -.18, .335), .002, 'x'); [box(M, (.03, .30, .40), (x, .02, .01), .003, 'z') for x in ((0,) if W < 2.5 else (-.6, .6))]
    box(M, (W - .10, .10, .014), (0, .335, .70), .003, 'x'); box(M, (W - .10, .010, .06), (0, .385, .70), .003, 'x'); r = np.random.default_rng(int(W * 10))
    for x in (-.62, -.52, .30, .70): book(.105, .16, .028, 5 if x < 0 else 9, (x, .345, .715), (4, r.uniform(-4, 4), 180))
    n = round(W / .55); [anchor(f'sit_{i}', -W / 2 + (i + .5) * W / n, -.04, .44) for i in range(n)]; col(W, .46, .45, 0, .02, 0); col(W, .10, .95, 0, .28, 0)
asset('pew', 'pew church bench', 'Oak pew, 2.2 m, with hymnals in the rack.', views=((-.7, -1.4, .5), (.7, 1.4, .5)))(pew)
@asset('pulpit', 'pulpit church', 'Panelled pulpit with an open Bible.', views=((-.7, -1.4, .4),))
def _():
    M = 'oak_dark'; r = .40; box(M, (.96, .88, .16), (0, .05, 0), .008, 'x'); A = [(-150), (-90), (-30)]
    pts = [(-.44, .42), (-.44, -.12), (-.22, -.38), (.22, -.38), (.44, -.12), (.44, .42)]
    for (ax, ay), (bx, by) in zip(pts, pts[1:]):
        L = math.hypot(bx - ax, by - ay); a = degrees(math.atan2(by - ay, bx - ax))
        with at((ax + bx) / 2, (ay + by) / 2, .16, rz=a): panels(M, L, .88, (0, 0, 0), .06, (), th=.025); (bx > ax and abs(by - ay) < .01) and [box(M, (.05, .02, h), (0, -.008, z), .004) for h, z in ((.34, .28),)] and box(M, (.20, .02, .05), (0, -.0082, .48), .004)
    for x, y in pts[1:-1]: turned(M, [(.022, 0), (.030, .03), (.018, .06), (.022, .4), (.018, .78), (.030, .82), (.022, .88)], (x, y, .16), 24)
    mould(M, CYMA(.07, .08), pts, pos=(0, 0, 1.04)); mould(M, [(0, 0), (.05, 0), (.05, .04), (.02, .07), (0, .08)], pts, pos=(0, 0, .16))
    with at(0, -.12, 1.12, rx=22): box(M, (.62, .46, .024), (0, 0, 0), .006, 'x', seg=3); box(M, (.62, .02, .03), (0, -.22, .02), .004, 'x'); box('velvet_red', (.52, .42, .004), (0, 0, .024), .001); bible((0, .0, .028))
    anchor('preacher', 0, .45, .16); col(.96, .80, 1.15)
def bible(p):
    with at(*p):
        box('leather_black', (.46, .32, .006), (0, 0, 0), .002)
        for s in (-1, 1): f = lambda u, v, s=s: (s * u * .215, (v - .5) * .30, .008 + .030 * np.sin(np.clip(u * 1.15 + .10, 0, 1) * pi) ** .6 * (1 - .35 * u)); surf('x', f, 24, 4, 1, 1, print_=('print', ('ledger', .52, .02, .98, .98) if s > 0 else ('ledger', .48, .02, .02, .98)), flip=s < 0); surf('gold', lambda u, v, s=s: (s * u * .215, np.full_like(u, -.15), .006 + v * (f(u, 0 * u)[2] - .006)), 24, 1, .2, .03)
        box('velvet_red', (.014, .37, .001), (.02, -.03, .040), .0004)
@asset('altar_table', 'altar church table', 'Communion table with cloth, candles and flowers.', views=((-.6, -1.4, .5),))
def _():
    from set_bar import cloth_top; M = 'oak_dark'; W, D, H = 1.5, .62, .84; box(M, (W, D, .035), (0, 0, H - .035), .008, 'x', seg=4); [box(M, (.09, .09, H - .035), (x, y, 0), .008, 'z') for x in (-W / 2 + .10, W / 2 - .10) for y in (-D / 2 + .09, D / 2 - .09)]; box(M, (W - .2, .025, .14), (0, -D / 2 + .08, H - .175), .003, 'x'); [extrude(M, fil([(-.26, 0), (.26, 0), (.26, -.05), (.10, -.12), (0, -.05), (-.10, -.12), (-.26, -.05)], .03, 5, True), .024, 'y', (x, -D / 2 + .08, H - .17), cb=.003) for x in (-.30, .30)]
    surf('sheet_white', lambda u, v: ((u - .5) * .60, np.where(np.abs(v - .5) * 1.10 < D / 2, (v - .5) * 1.10, np.sign(v - .5) * (D / 2 + .004 + .01 * np.sin(u * 12))), np.where(np.abs(v - .5) * 1.10 < D / 2, H + .002, H + .002 - (np.abs(v - .5) * 1.10 - D / 2)) + .0 * u), 40, 60, .6, 1.1, two=.0012)
    for s in (-1, 1): lathe('brass', catmull([(0, 0), (.06, .002), (.062, .015), (.03, .03), (.012, .06), (.020, .09), (.011, .12), (.013, .20), (.034, .225), (.034, .232), (.012, .235)], 5), (s * .52, 0, H), 36, 60); lathe('wax', [(.0135, .23), (.0135, .42), (.008, .428), (0, .425)], (s * .52, 0, H), 24); tube('black', [(s * .52, 0, H + .425), (s * .52 + .002, 0, H + .437)], .001, 6)
    lathe('china', catmull([(0, 0), (.05, .002), (.07, .06), (.05, .13), (.035, .17), (.05, .20)], 6), (0, .1, H), 40); r = np.random.default_rng(3)
    for i in range(22):
        a, q, h = r.uniform(0, 6.28), r.uniform(.02, .16), r.uniform(.30, .46); p = (q * cos(a), .1 + q * .7 * sin(a), H + h); tube('pw_dkgreen', [(0, .1, H + .17), (p[0] * .5, .1 + (p[1] - .1) * .5, H + .28), p], .002, 5, smooth=4); [surf(['sheet_white', 'enam_red', 'gold'][i % 3], lambda u, v, t=t: (p[0] + .026 * v * np.cos(t + (u - .5) * 1.1), p[1] + .026 * v * np.sin(t + (u - .5) * 1.1), p[2] + .010 * v ** 2 + .003 * np.cos(u * 6)), 4, 4, .03, .03, two=.0006) for t in np.linspace(0, 6.28, 8)[:7]]; ball('gold', .007, p, 10)
        for k in range(2): t = r.uniform(0, 6.28); surf('pw_dkgreen', lambda u, v: (p[0] * .6 + (.07 * v) * np.cos(t) - (u - .5) * .03 * np.sin(v * pi) * np.sin(t), .1 + (p[1] - .1) * .6 + (.07 * v) * np.sin(t) + (u - .5) * .03 * np.sin(v * pi) * np.cos(t), H + .27 + .03 * v - .05 * v * v), 3, 8, .03, .07, two=.0005)
    with at(-.22, -.06, H + .004, rz=0): bible((.42, .0, 0)) if 0 else None
    lathe('silver', catmull([(0, 0), (.035, .002), (.012, .02), (.010, .07), (.030, .09), (.042, .13), (.044, .17)], 6), (.20, -.08, H + .003), 36, 60); lathe('silver', [(0, 0), (.07, .0), (.085, .008), (.084, .010), (.068, .003), (0, .003)], (-.20, -.08, H + .003), 48); col(W, D, H); anchor('front', 0, -.9, 0)
@asset('hymn_board', 'church wall', 'Hymn number board. Back at y=0, origin at its centre.', floor=False, col=False)
def _(): h = .36 / PRN['hymns']['aspect']; box('oak_dark', (.40, .02, h + .04), (0, -.01, -h / 2 - .02), .004, 'z'); pic('hymns', .36, h, (0, -.0205, -h / 2)); frame('oak_dark', .42, h + .06, [(0, 0), (0, .03), (.006, .034), (.022, .028), (.026, .018)], (0, 0, -h / 2 - .03), r=.002); extrude('oak_dark', fil([(-.23, 0), (.23, 0), (0, .12)], .01, 3, True), .03, 'y', (0, -.015, h / 2 + .03), cb=.004)
# ------------------------------------------------------------------ hospital
@asset('bed_hospital', 'bed hospital clinic', 'White enamel hospital bed on casters with crank and chart.', views=((-.8, -1.3, .7),))
def _():
    I = 'pm_white'; W, L = .92, 1.98; z = .56
    for y, H in ((L / 2, 1.12), (-L / 2, .90)):
        tube(I, [(-W / 2, y, .11), (-W / 2, y, H - .10), (-W / 2 + .03, y, H - .02), (-W / 2 + .11, y, H), (W / 2 - .11, y, H), (W / 2 - .03, y, H - .02), (W / 2, y, H - .10), (W / 2, y, .11)], .016, 16, smooth=6); tube(I, [(-W / 2, y, .38), (W / 2, y, .38)], .011, 12); [tube(I, [(x, y, .38), (x, y, H)], .0075, 10, caps=False) for x in np.linspace(-W / 2, W / 2, 8)[1:-1]]
        for s in (-1, 1):
            with at(s * W / 2, y, 0): caster('rubber', .045, .02); cyl(I, .011, .06, (0, 0, .09), 14)
    for s in (-1, 1): box(I, (.03, L, .04), (s * (W / 2 - .01), 0, z - .07), .003, 'y')
    bedding(W - .04, L - .06, z - .03, False, 'linen', seed=7, pillows=1, matt='sheet_white')
    with at(0, -L / 2 - .024, .62): box('steel', (.23, .006, .31), (0, 0, 0), .002); pic('letter', .20, .262, (0, -.0036, .01)); box('nickel', (.09, .012, .02), (0, -.004, .285), .003)
    tube('nickel', [(.2, -L / 2 + .02, .42), (.2, -L / 2 - .06, .42), (.2, -L / 2 - .065, .34), (.2, -L / 2 - .12, .335)], .007, 10, smooth=4); col(W, L, .75); anchor('sleep_l', 0, .1, .75); anchor('visit', -W / 2 - .5, .4, 0)
@asset('screen_folding', 'hospital screen clinic studio', 'Three-leaf privacy screen on small wheels.', views=((-.7, -1.5, .35),))
def _():
    x, y = -.86, .12
    for i, a in enumerate((-22, 18, -20)):
        w = .58
        with at(x, y, 0, rz=a): tube('pm_white', [(0, 0, .08), (0, 0, 1.66), (.04, 0, 1.70), (w - .04, 0, 1.70), (w, 0, 1.66), (w, 0, .08)], .010, 14, smooth=4); tube('pm_white', [(0, 0, .22), (w, 0, .22)], .007, 12); surf('sheet_white', lambda u, v: (.018 + u * (w - .036), .010 * np.sin(u * 2 * pi * 9) * (.5 + .5 * np.abs(2 * v - 1)), .235 + v * 1.45), 90, 24, .9, 1.4, two=.001); [lathe('rubber', [(0, -.008), (.028, -.008), (.032, 0), (.028, .008), (0, .008)], (q, 0, .032), 24, rot=(90, 0, 0)) for q in (0, w)]; [box('pm_white', (.024, .024, .05), (q, 0, .05), .004) for q in (0, w)]
        x += w * cos(radians(a)); y += w * sin(radians(a))
@asset('table_exam', 'hospital clinic table doctor', 'Leather examination table with paper sheet and step.', views=((-.8, -1.3, .6),))
def _():
    P = 'pm_white'; W, L, H = .62, 1.80, .80; box(P, (W - .06, L * .62, .46), (0, .10, .20), .010, 'y', seg=3); [slab_drawer(P, .01, .01) for _ in ()]; [(box(P, (.012, .44, .185), (-W / 2 + .026, -.14 + i * .46, .24 + k * .205), .004, 'y'), cup_side(-W / 2 + .02, -.14 + i * .46, .33 + k * .205)) for i in range(2) for k in range(2)]; [tube(P, [(sx * (W / 2 - .05), sy * (L / 2 - .30) + .05, 0), (sx * (W / 2 - .05), sy * (L / 2 - .30) + .05, .68)], .018, 14) for sx in (-1, 1) for sy in (-1, 1)]; box(P, (W, L, .03), (0, 0, .67), .008, 'y')
    with at(0, -.25, .70, rz=90): cushion('leather_black', 1.24, W - .01, .085, puff=.012, b=.02, piping='leather_black', wr=.003, step=.03)
    with at(0, .64, .70, rx=0):
        with at(0, -.255, 0, rx=26), at(0, .26, 0, rz=90): cushion('leather_black', .52, W - .01, .085, puff=.012, b=.02, piping='leather_black', wr=.003, seed=4, step=.03)
    surf('paper_white', lambda u, v: ((u - .5) * .46, -.86 + v * 1.18, .800 + .010 * np.sin(u * pi) + .0015 * np.sin(v * 50) * np.sin(u * 8) - np.where(v < .03, (.03 - v) * 3, 0)), 24, 90, .46, 1.2, two=.0004); box(P, (.44, .28, .02), (0, -L / 2 - .02, .20), .004); box('rubber', (.42, .26, .006), (0, -L / 2 - .02, .22), .002); [tube(P, [(s * .20, -L / 2 - .14, 0), (s * .20, -L / 2 - .14, .20)], .010, 10) for s in (-1, 1)]; col(W, L, .79); anchor('sit', -.1, -.4, .8)
def cup_side(x, y, z): 
    with at(x, y, z, rz=-90): cup('nickel', .09, (0, 0, 0))
@asset('cabinet_instruments', 'hospital clinic cabinet drugstore', 'White steel instrument cabinet, glass doors, bottles and trays.', views=((-.6, -1.5, .3),))
def _():
    P = 'pm_white'; W, D, H = .74, .40, 1.62; [tube(P, [(x * (W / 2 - .015), y * (D / 2 - .015), 0), (x * (W / 2 - .015), y * (D / 2 - .015), .24)], .013, 14) for x in (-1, 1) for y in (-1, 1)]; [box(P, (.026, .026, H - .22), (x * (W / 2 - .013), y * (D / 2 - .013), .22), .004, 'z') for x in (-1, 1) for y in (-1, 1)]; [box(P, (W, D, .022), (0, 0, z), .005, 'x') for z in (.22, H - .022)]; box(P, (W - .02, .008, H - .24), (0, D / 2 - .008, .22), .002); [surf('glass', lambda u, v: (s * (W / 2 - .008), (u - .5) * (D - .04), .24 + v * (H - .26)), 2, 2, 1, 1) for s in (-1, 1)]
    for i, z in enumerate((.245, .56, .86, 1.14, 1.40)): i and box('glass', (W - .05, D - .05, .006), (0, 0, z - .006), .001); stock([['jar_mason', 'bottle_tonic'], ['bottle_tonic', 'bottle_iodine', 'bottle_aspirin'], ['bottle_aspirin', 'bottle_iodine', 'box_soda'], ['bottle_iodine', 'bottle_aspirin'], ['box_cocoa', 'bottle_iodine']][i], W - .12, .24, -W / 2 + .06, -.12, z, .22, 60 + i, .85, rows=2)
    for s, n in ((-1, 'door_l'), (1, 'door_r')):
        with node(n, (s * W / 2, -D / 2, 0)): frame(P, W / 2 - .004, H - .27, [(0, 0), (0, .018), (.003, .021), (.034, .021), (.037, .018), (.037, 0)], (s * W / 4, -D / 2 + .0, .245), r=.001); surf('glass', lambda u, v: (s * W / 4 + (u - .5) * (W / 2 - .07), 0 * u - D / 2 - .008, .285 + v * (H - .35)), 2, 2, 1, 1)
        if s > 0:
            with node('door_r', (s * W / 2, -D / 2, 0)): bar('nickel', [(.02, -D / 2 - .02, .88), (.02, -D / 2 - .035, .87), (.02, -D / 2 - .035, .80), (.02, -D / 2 - .02, .79)], .012, .008, .003, up=(1, 0, 0), smooth=3)
    col(W, D, H)
@asset('tray_medical', 'hospital clinic trolley clutter', 'Steel trolley with instruments, basin and bandages.', views=((-.6, -1.4, .9),))
def _():
    P = 'pm_white'; W, D, H = .62, .42, .82
    for x in (-1, 1):
        for y in (-1, 1): tube(P, [(x * W / 2, y * D / 2, .08), (x * W / 2, y * D / 2, H)], .011, 14); lathe('rubber', [(0, -.009), (.032, -.009), (.036, 0), (.032, .009), (0, .009)], (x * W / 2, y * D / 2, .036), 24, rot=(90, 0, 0)); box('nickel', (.022, .028, .05), (x * W / 2, y * D / 2, .045), .003)
    for z in (.26, H): box('porcelain', (W + .03, D + .03, .008), (0, 0, z), .003, 'x'); mould('porcelain', fil([(-.004, 0), (.004, 0), (.008, .022), (.012, .024), (.008, .027), (.0, .022)], .001, 2), [(-W / 2 - .015, -D / 2 - .015), (W / 2 + .015, -D / 2 - .015), (W / 2 + .015, D / 2 + .015), (-W / 2 - .015, D / 2 + .015)], True, pos=(0, 0, z + .006), crease=50)
    tube(P, [(W / 2, -D / 2, H - .04), (W / 2 + .07, -D / 2 + .04, H + .04), (W / 2 + .07, D / 2 - .04, H + .04), (W / 2, D / 2, H - .04)], .010, 12, smooth=5)
    with at(-.08, -.05, H + .009): instruments()
    with at(.20, .08, H + .009): lathe('porcelain', fil([(0, 0), (.06, 0), (.105, .055), (.112, .057), (.103, .058), (.058, .005), (0, .005)], .004, 3), segs=52, gv=False); [ball('sheet_white', .024, (.03 * cos(i * 2), .03 * sin(i * 2), .03 + .012 * (i > 2)), 14, .8, 8) for i in range(5)]
    with at(-.22, .14, H + .009): G['bottle_iodine'][0]()
    with at(-.15, .15, H + .009): G['bottle_aspirin'][0]()
    for i in range(3):
        with at(.05 + i * .07, .16, H + .009 + .025, ry=90 if i % 2 else 0): lathe('sheet_white', [(.006, -.024), (.024, -.024), (.024, .024), (.006, .024), (.006, -.024)], segs=30, gv=False)
    for i in range(4): cushion('towel', .28, .20, .022, (-.10, 0, .27 + i * .024), puff=.004, b=.009, wr=.003, seed=i, step=.05)
    with at(.18, 0, .27): lathe('porcelain', fil([(0, 0), (.07, 0), (.13, .08), (.138, .083), (.128, .083), (.068, .005), (0, .005)], .005, 3), segs=52, gv=False)
    col(W, D, H)
def instruments():
    box('steel', (.30, .20, .004), (0, 0, 0), .001); frame('steel', .30, .20, [(0, 0), (0, .014), (.002, .014), (.004, 0)], (0, -.10, .002), (-90, 0, 0)); box('sheet_white', (.27, .17, .002), (0, 0, .004), .0005); z = .008
    for i in range(2):  # scissors and forceps
        with at(-.09 + i * .07, 0, z, rz=88 + i * 5): [(bar('nickel', [(-.02, s * .004, 0), (.05, s * .001, .0), (.085, 0, .0)], .008, .003, .001, scale=[1, .8, .2]), bar('nickel', [(-.02, s * .003, 0), (-.05, s * .012, 0), (-.065, s * .014, 0)], .006, .003, .001, smooth=3), tube('nickel', [(-.076 + .013 * cos(t), s * .016 + .010 * sin(t), 0) for t in np.linspace(0, 2 * pi, 18, endpoint=False)], .0022, 6, closed=True)) for s in (-1, 1)]; cyl('nickel', .004, .004, (0, 0, -.001), 12)
    for i in range(3):
        with at(.03 + i * .022, 0, z, rz=90): bar('nickel', [(-.07, 0, 0), (.02, 0, 0)], .008, .004, .0015); extrude('steel', fil([(.02, -.004), (.055, -.004), (.075, .001), (.06, .006), (.02, .004)], .002, 2, True), .0012, 'z', (0, 0, .001))
    with at(.105, 0, z + .008, rz=90): lathe('g_clear', [(0, -.045), (.009, -.045), (.009, .035), (.004, .042)], (0, 0, 0), 20, rot=(0, 90, 0), gv=False); lathe('nickel', [(.0042, .04), (.006, .042), (.006, .048), (.001, .052), (.0006, .09)], (0, 0, 0), 14, rot=(0, 90, 0)); tube('nickel', [(-.045, 0, 0), (-.08, 0, 0)], .002, 8); lathe('nickel', [(0, 0), (.010, 0), (.010, .002), (0, .002)], (-.082, 0, 0), 16, rot=(0, 90, 0)); [tube('nickel', [(-.045, s * .012 + .008 * cos(t), .008 * sin(t)) for t in np.linspace(0, 2 * pi, 14, endpoint=False)], .0015, 6, closed=True) for s in (-1, 1)]
asset('clutter_medical', 'clutter hospital clinic doctor', 'Tray of surgical instruments.', floor=False, col=False)(instruments)
@asset('wheelchair', 'hospital chair clinic', 'Oak and cane wheelchair with wire wheels.', views=((-.8, -1.3, .45),))
def _():
    M = 'oak'; z = .50
    for s in (-1, 1): 
        x = s * .31; [tube('rubber', [(x, .12 + r * cos(t), r + .0 + r * sin(t) * 1.0 if 0 else .33 + r * sin(t)) for t in np.linspace(0, 2 * pi, 80, endpoint=False)], w, 12, closed=True) for r, w in ((.318, .012),)]; tube('nickel', [(x, .12 + .302 * cos(t), .33 + .302 * sin(t)) for t in np.linspace(0, 2 * pi, 80, endpoint=False)], .009, 10, closed=True); tube('nickel', [(x + s * .04, .12 + .27 * cos(t), .33 + .27 * sin(t)) for t in np.linspace(0, 2 * pi, 70, endpoint=False)], .006, 10, closed=True); lathe('nickel', [(.022, -.04), (.022, .04), (.016, .045), (0, .046)], (x, .12, .33), 24, rot=(0, 90 * s, 0)); [tube('steel', [(x + .02 * (1 if i % 2 else -1), .12 + .02 * cos(t), .33 + .02 * sin(t)), (x, .12 + .30 * cos(t + (.25 if i % 4 < 2 else -.25)), .33 + .30 * sin(t + (.25 if i % 4 < 2 else -.25)))], .0013, 5, caps=False) for i, t in enumerate(np.linspace(0, 2 * pi, 36, endpoint=False))]
        bar(M, [(s * .25, .24, .30), (s * .25, .25, z), (s * .25, .36, 1.12)], .034, .026, .006, up=(0, 1, 0), smooth=5); bar(M, [(s * .25, -.24, .22), (s * .25, -.23, z), (s * .25, -.22, .70)], .034, .028, .006, up=(0, 1, 0)); extrude(M, fil([(-.035, -.28), (.035, -.28), (.028, .28), (-.028, .28)], .02, 5, True), .020, 'z', (s * .255, .0, .705), cb=.005, gl=False); bar(M, [(s * .25, -.24, z - .03), (s * .25, .26, z - .03)], .024, .045, .005)
        bar(M, [(s * .20, -.24, .24), (s * .20, -.52, .12)], .024, .03, .005)
    [bar(M, [(-.25, y, h), (.25, y, h)], .024, .045, .005) for y, h in ((-.235, z - .03), (.245, z - .03))]; surf('wicker', lambda u, v: ((u - .5) * .48, -.23 + v * .47, z - .012 * np.sin(u * pi) * np.sin(v * pi)), 30, 30, .48, .47, two=.006); surf('wicker', lambda u, v: ((u - .5) * .47, .262 + v * .10, .56 + v * .50 + 0 * u), 30, 30, .47, .5, two=.006); extrude(M, fil([(-.27, 0), (.27, 0), (.27, .05), (0, .085), (-.27, .05)], .03, 5, True), .026, 'y', (0, .37, 1.07), cb=.004)
    box(M, (.42, .16, .018), (0, -.50, .125), .005, 'x', rot=(-18, 0, 0)); tube('steel', [(-.31, .12, .33), (.31, .12, .33)], .010, 12)
    with at(0, .44, 0): lathe('rubber', [(0, -.009), (.07, -.009), (.075, 0), (.07, .009), (0, .009)], (0, 0, .075), 36, rot=(0, 90, 0)); [box('nickel', (.004, .03, .15), (s * .016, 0, .07), .001) for s in (-1, 1)]; bar(M, [(0, 0, .22), (0, -.18, .40)], .03, .03, .005)
    anchor('sit', 0, 0, z); col(.66, .75, z)
# ------------------------------------------------------------------ theatre
def seatunit(x, up=False):
    V = 'velvet_red'; F = 'pm_maroon'
    with at(x, .16, .50, rx=80): cushion(V, .47, .52, .055, (0, .15, 0), puff=.022, b=.024, wr=.003, step=.025, seed=int(x * 10) + 40 + 3)
    surf('walnut', lambda u, v: ((u - .5) * .48, .235 + .10 * v + .012 * np.cos((u - .5) * 3), .42 + v * (.52 + .035 * np.sin(u * pi))), 16, 14, .48, .55, two=.010)
    with node(f'seat_{x:.0f}' if 0 else 'body', (0, 0, 0)):
        with at(x, .18, .43, rx=0 if not up else 72): cushion(V, .46, .42, .065, (0, -.215, 0), puff=.03, b=.026, sag=.008, wr=.004, step=.025, seed=int(x * 10) + 40 + 9); box('pine', (.44, .40, .014), (0, -.215, -.012), .004)
def standard(x, end=False):
    F = 'pm_maroon'; extrude(F, fil([(-.16, 0), (.22, 0), (.20, .03), (.07, .05), (.08, .40), (.20, .60), (.32, .93), (.28, .95), (.20, .74), (.06, .64), (-.22, .64), (-.22, .60), (-.02, .56), (-.04, .40), (-.03, .05), (-.15, .03)], .03, 6, True), .022, 'x', (x, 0, 0), cb=.004, gl=False); bar('walnut', [(x, -.24, .645), (x, -.10, .66), (x, .07, .655)], .055, .024, .008, smooth=4)
    if end: [tube(F, [(x + s * .012, .02 + .055 * cos(t) * (1 - t / 22), z + .055 * sin(t) * (1 - t / 22)) for t in np.linspace(0, 12, 44)], .005, 8) for s in (-1, 1) for z in (.16, .33)]
@asset('theatre_seats', 'theatre chair cinema hero', 'Row of four velvet folding seats, 2.12 m, one tipped up. Rows are 0.9 m apart.', views=((-.6, -1.4, .55),))
def _():
    for i in range(5): standard(-1.06 + i * .53, i in (0, 4))
    for i in range(4): seatunit(-.795 + i * .53, i == 2); i != 2 and anchor(f'sit_{i}', -.795 + i * .53, -.02, .50); plate('brass_old', .045, .022, None, (-.795 + i * .53, .342, .86), (0, 0, 180), .001)
    col(2.16, .5, .50); col(2.16, .14, .95, 0, .28, 0)
@asset('projector', 'theatre cinema booth hero', 'Arc-lamp film projector on a pedestal with two reels; node reel_top turns.', views=((-.9, -1.2, .35), (.9, -1.1, .3)))
def _():
    K = 'pm_black'; lathe(K, fil([(0, 0), (.24, 0), (.25, .02), (.10, .06), (.07, .10), (.055, .85), (.08, .90)], .02, 5), segs=56, crease=50); extrude(K, fil([(-.42, .88), (.46, .88), (.46, .93), (-.42, .93)], .012, 3, True), .20, 'x', cb=.004, gl=False)
    box(K, (.24, .38, .38), (0, .22, .96), .03, 'y', seg=5); [box(K, (.012, .30, .018), (s * .122, .22, 1.02 + i * .034), .003, 'y') for s in (-1, 1) for i in range(8)]; lathe(K, [(.055, 1.33), (.055, 1.44), (.075, 1.45), (.075, 1.47), (.05, 1.47)], (0, .22, 0), 36); lathe('nickel', [(.05, 0), (.06, .01), (.06, .03), (.05, .04)], (0, .41, 1.15), 32, rot=(-90, 0, 0)); box('g_ink', (.004, .05, .05), (-.1225, .12, 1.18), .001)
    lathe('steel', [(.07, 0), (.04, .16), (.035, .17)], (0, .03, 1.15), 40, rot=(90, 0, 0)); box('gunmetal', (.14, .20, .34), (0, -.20, .98), .012, 'z', seg=3); box('gunmetal', (.16, .012, .28), (0, -.30, 1.01), .004); lathe('brass', fil([(.036, 0), (.036, .10), (.042, .105), (.042, .14), (.034, .145), (.030, .12)], .002, 2), (0, -.30, 1.15), 40, rot=(90, 0, 0)); lathe('g_blue', [(.031, .135), (.02, .140), (0, .142)], (0, -.30, 1.15), 32, rot=(90, 0, 0))
    for z, y in ((1.06, -.24), (1.24, -.24), (1.15, -.15)): lathe('nickel', [(.022, 0), (.026, .002), (.026, .006), (.018, .008), (.018, .024), (.026, .026), (.026, .030), (0, .031)], (-.07, y, z), 24, rot=(0, -90, 0)); [box('nickel', (.004, .004, .003), (-.079, y + .0185 * cos(t), z + .0185 * sin(t)), .0005, center=True) for t in np.linspace(0, 6.28, 16, endpoint=False)]
    [knob('bakelite', .014, (.072, y, z), (0, 90, 0)) for y, z in ((-.24, 1.08), (-.16, 1.22))]; lathe('nickel', [(.045, 0), (.05, .004), (.05, .014), (.045, .018), (0, .019)], (.072, -.20, 1.15), 36, rot=(0, 90, 0))
    for n, z, y, f in (('reel_top', 1.66, -.14, 1), ('reel_low', .64, -.26, .5)):
        bar(K, [(0, -.16, 1.30 if z > 1 else .90), (-.02, (y - .16) / 2, (z + (1.3 if z > 1 else .9)) / 2), (-.03, y, z)], .03, .022, .006, up=(1, 0, 0), smooth=4)
        with node(n, (-.06, y, z)):
            with at(-.06, y, z, ry=-90):
                for q in (0, .042): 
                    tube('steel', [(.19 * cos(t), .19 * sin(t), q) for t in np.linspace(0, 2 * pi, 72, endpoint=False)], .004, 8, closed=True); [bar('steel', [(.03 * cos(t), .03 * sin(t), q), (.188 * cos(t), .188 * sin(t), q)], .026, .0016, .0004, up=(0, 0, 1)) for t in np.linspace(0, 2 * pi, 6)[:5]]; lathe('steel', [(0, q), (.034, q), (.034, q + .002), (0, q + .002)], segs=32, gv=False)
                lathe('bakelite', [(.03, .004), (.04 + .125 * f, .004), (.04 + .125 * f, .038), (.03, .038)], segs=72, step=.004, gv=False)
    tube('bakelite', [(-.08, -.30, 1.62), (-.082, -.31, 1.45), (-.08, -.265, 1.26)], .0012, 4, flat=.3); surf('black', lambda u, v: (-.10 + u * .030, -.325 + .06 * v + .0 * u, 1.63 - v * .36), 2, 14, .03, .4, two=.0004); surf('black', lambda u, v: (-.10 + u * .030, -.24 - .08 * np.sin(v * pi), 1.05 - v * .30), 2, 14, .03, .4, two=.0004)
    anchor('beam', 0, -.5, 1.15); anchor('sound', 0, 0, 1.2); col(.4, .9, 1.4)
