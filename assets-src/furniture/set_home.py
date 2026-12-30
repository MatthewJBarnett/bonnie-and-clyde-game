from set_goods import *; from set_office import inkwell, candlestick, bookrow; from set_shop import bucket
def pillow(m, w=.62, d=.42, h=.15, seed=1):
    W = wob(.010, .14, seed)
    def f(u, v, s): x, y = 2 * u - 1, 2 * v - 1; e = np.clip(1 - np.abs(x) ** 3.2, 0, 1) ** .5 * np.clip(1 - np.abs(y) ** 3.2, 0, 1) ** .5; cr = .006 * np.sin(x * 14 + y * 5) * (np.abs(y) > .6) * e; return (x * w / 2 * (1 - .06 * (1 - np.abs(y) ** 2) * 0 - .05 * np.abs(y) ** 4), y * d / 2 * (1 - .07 * (1 - np.abs(x) ** 2) * (1 - e)), h / 2 + s * (h / 2 * e + cr) + .002 * s)
    with warp(W): surf(m, lambda u, v: f(u, v, 1), 36, 28, w, d); surf(m, lambda u, v: f(u, v, -1), 36, 28, w, d, flip=True)
def bedding(W, L, z, quilt=True, blanket='wool_grey', made=.85, seed=1, pillows=2, matt='ticking'):
    """Mattress on slats with sheet, blanket or quilt folded back, pillows. Head at +Y."""
    with at(0, 0, z): cushion(matt, W, L, .17, puff=.035, b=.05, tuft=(4, 8, .012), piping=matt, wr=.006, seed=seed, step=.035)
    zt = z + .17; y0, y1 = -L / 2 - .01, L / 2 - .62
    def cov(u, v, off=0., drop=.27, a=y0, b=y1):
        x = (u - .5) * (W + 2 * drop); ex = np.maximum(np.abs(x) - W / 2, 0); y = a + v * (b - a); f = np.clip(ex / drop, 0, 1); body = .030 * np.clip(1 - (x / (W / 2)) ** 2, 0, 1) + .006 * np.sin(x * 11 + y * 7 + seed) + .005 * np.sin(x * 4 - y * 13) + .009 * np.exp(-((x - .15 - .2 * y) / .04) ** 2) + .007 * np.exp(-((x + .25 - .1 * y) / .05) ** 2)
        side = W / 2 + .014 + off + .035 * f + .016 * np.sin(y * 17 + seed) * f + .008 * np.sin(y * 39) * f; bend = np.clip(ex / .05, 0, 1); return (np.where(ex > 0, np.sign(x) * (W / 2 + (side - W / 2) * np.sin(bend * pi / 2)), x), y + .01 * np.sin(x * 8), zt + off + .008 + np.where(ex > 0, -ex + .02 * (1 - bend) ** 2, body))
    surf('sheet_white', lambda u, v: cov(u, v, .0, .10, y0 + .02, L / 2 - .02), 40, 50, W + .2, L, two=0)
    if quilt: surf('x', lambda u, v: cov(u, v, .012), 110, 80, 1, 1, print_=('print', 'quilt')); surf('sheet_white', lambda u, v: cov(u, v, .004), 40, 30, 2, 2, flip=True)
    else: surf(blanket, lambda u, v: cov(u, v, .010), 110, 80, W + .54, y1 - y0, two=.004)
    m = 'sheet_white' if not quilt else 'sheet_white'; surf(m, lambda u, v: tuple(q + (0, .0, .016 + .016 * np.sin(v * pi) ** .6)[i] for i, q in enumerate(cov(u, v, .012, .272, y1 - .26, y1 + .02))), 80, 14, W + .54, .3, two=.003)
    for i in range(pillows):
        with at((i - (pillows - 1) / 2) * W / pillows * .98, L / 2 - .27, zt + .015, rx=9, rz=(-3 + 6 * i) if pillows > 1 else 2): pillow('sheet_white', min(.62, W / pillows * .95), .42, .15, seed + i)
@asset('bed_iron', 'bed home hideout hotel farm hero', 'White iron double bed with brass knobs and patchwork quilt; head at the back.', views=((-.8, -1.3, .75), (-.4, -.6, .8, 2.2, -.2, .5, .75)))
def _():
    I = 'pm_white'; W, L = 1.38, 1.95
    for y, H, top in ((L / 2 + .03, 1.25, 1.42), (-L / 2 - .03, .86, .98)):
        for s in (-1, 1): tube(I, [(s * W / 2, y, .03), (s * W / 2, y, H * .5), (s * W / 2, y, H)], .0165, 16); lathe('brass', [(.017, H - .01), (.021, H), (.014, H + .012), (.028, H + .035), (.032, H + .058), (.024, H + .08), (0, H + .09)], (s * W / 2, y, 0), 28, 60); lathe(I, [(.0168, .30), (.025, .31), (.027, .33), (.025, .35), (.0168, .36)], (s * W / 2, y, 0), 24, 60); lathe('iron', [(0, 0), (.02, .0), (.024, .015), (.018, .035)], (s * W / 2, y, 0), 20)
        tube(I, [(-W / 2, y, H - .08), (-W * .38, y, H - .03), (-W * .2, y, top - .04), (0, y, top), (W * .2, y, top - .04), (W * .38, y, H - .03), (W / 2, y, H - .08)], .0125, 14, smooth=8); tube(I, [(-W / 2, y, .42), (W / 2, y, .42)], .0105, 12); tube(I, [(-W / 2, y, H - .24), (W / 2, y, H - .24)], .0095, 12)
        for i in range(1, 8):
            x = -W / 2 + i * W / 8; t = np.interp(abs(x), [0, W * .2, W * .38, W / 2], [top, top - .04, H - .03, H - .08]); tube(I, [(x, y, .42), (x, y, t)], .0062, 10, caps=False); lathe(I if i % 2 else 'brass', [(.0062, -.022), (.015, -.012), (.018, 0), (.015, .012), (.0062, .022)], (x, y, H - .24), 18, 60)
        for s in (-1, 1): tube(I, [(s * W * (.0625 + .058 * cos(a) * (1 - a / 22)), y, H - .14 + .06 * sin(a) * (1 - a / 22)) for a in np.linspace(0, 11, 40)], .0055, 8)
    for s in (-1, 1): extrude('iron', [(s * .02, 0), (s * .0, 0), (s * 0, .05), (-s * .004, .05), (-s * .004, -.004), (s * .02, -.004)], L + .02, 'y', (s * (W / 2 - .02), 0, .30)); 
    [box('iron', (W - .04, .03, .004), (0, -L / 2 + .1 + i * .19, .305), .001) for i in range(10)]
    bedding(W - .05, L - .05, .325); col(W, L + .1, .52); col(W, .06, 1.3, 0, L / 2 + .03, 0); anchor('sleep_l', -.33, .1, .52); anchor('sleep_r', .33, .1, .52); anchor('side_l', -W / 2 - .45, 0, 0); anchor('side_r', W / 2 + .45, 0, 0)
@asset('bed_wood', 'bed home hotel mansion', 'Walnut double bed with panelled ends, wool blanket.', views=((-.8, -1.3, .75),))
def _():
    M = 'walnut'; W, L = 1.46, 2.02
    for y, H, r in ((L / 2 + .02, 1.22, 0), (-L / 2 - .02, .78, 180)):
        for s in (-1, 1): turned(M, [(.022, 0), (.034, .03), (.022, .06), (.036, .14), (.036, .26)], (s * W / 2, y, 0), 28); box(M, (.075, .075, H - .46), (s * W / 2, y, .26), .005, 'z'); turned(M, [(.036, 0), (.040, .01), (.024, .03), (.036, .10), (.022, .17), (.032, .19), (.026, .215), (.0005, .23)], (s * W / 2, y, H - .20), 32)
        with at(0, y + (.012 if r == 0 else -.012), .32, rz=r): panels(M, W - .07, H - .60, (0, -.0, 0), .10, (), 3, th=.026); box(M, (W - .075, .03, .05), (0, 0.012, H - .60), .006, 'x'); extrude(M, fil([(-(W - .08) / 2, 0), ((W - .08) / 2, 0), ((W - .08) / 2, .05), (.30, .12), (.12, .22), (-.12, .22), (-.30, .12), (-(W - .08) / 2, .05)], .08, 8, True), .024, 'y', (0, .012, H - .55), cb=.004, crease=40)
    [box(M, (.026, L, .16), (s * (W / 2 - .01), 0, .27), .004, 'y') for s in (-1, 1)]; [box('pine', (W - .05, .09, .018), (0, -L / 2 + .12 + i * .22, .33), .001, 'x') for i in range(9)]
    bedding(W - .08, L - .06, .35, False, 'wool_brown', seed=4); col(W, L, .55); col(W, .08, 1.3, 0, L / 2, 0); anchor('sleep_l', -.35, .1, .55); anchor('sleep_r', .35, .1, .55)
@asset('bed_cot', 'bed camp hideout prison police', 'Folding canvas cot with a grey blanket.', views=((-.8, -1.2, .8),))
def _():
    M = 'pine_old'; W, L = .72, 1.95
    for s in (-1, 1): box(M, (.034, L, .034), (s * W / 2, 0, .40), .006, 'y')
    for y in (-.8, 0, .8):
        for s in (-1, 1): bar(M, [(s * W / 2, y + s * .016, .41), (-s * W / 2 * .95, y + s * .016, 0)], .028, .036, .004, up=(0, 1, 0))
        lathe('steel', [(.010, 0), (.010, .002), (0, .004)], (0, y - .034, .205), 16, rot=(90, 0, 0))
    surf('canvas', lambda u, v: ((u - .5) * (W + .03), (v - .5) * (L - .04), .436 - .05 * np.sin(u * pi) ** .7 * (.7 + .3 * np.sin(v * pi)) + .003 * np.sin(v * 60) * np.abs(2 * u - 1) ** 6), 40, 60, W, L, two=.003)
    surf('wool_grey', lambda u, v: ((u - .5) * (W - .02) * 1.02, -.93 + v * 1.25 + .01 * np.sin(u * 9), .455 - .035 * np.sin(u * pi) ** .7 + .007 * np.sin(u * 13 + v * 9) + .012 * np.exp(-((u - .4 - .2 * v) / .05) ** 2)), 60, 60, .7, 1.25, two=.005)
    with at(0, .72, .43, rx=4): pillow('ticking', .56, .34, .11, 3)
    col(W, L, .46); anchor('sleep_l', 0, 0, .46)
@asset('wardrobe', 'wardrobe home hotel hideout', 'Walnut wardrobe, 1.16 m; doors open (door_l, door_r) on clothes.', views=((-.6, -1.6, .3),))
def _():
    M = 'walnut'; W, D, H = 1.16, .56, 2.02
    for s in (-1, 1):
        with at(s * W / 2, 0, .14, rz=90 * s): panels(M, D, H - .24, (0, 0, 0), .08, (.85,), th=.024)
    box(M, (W, D + .02, .14), (0, 0, 0), .004, 'x', skip='k') if 0 else mould(M, [(0, .02), (.018, .02), (.018, .11), (.008, .13), (0, .145)], [(-W / 2, D / 2), (-W / 2, -D / 2), (W / 2, -D / 2), (W / 2, D / 2)]); [box('pine', (W / 5 - .001, D - .03, .018), (-W / 2 + (i + .5) * W / 5, 0, .13), .001, 'y') for i in range(5)]; [box('pine', (W / 7 - .001, .012, H - .24), (-W / 2 + (i + .5) * W / 7, D / 2 - .012, .14), .001, 'z') for i in range(7)]
    box(M, (W, D, .02), (0, 0, H - .11), .002, 'x'); mould(M, fil([(0, 0), (.012, 0), (.012, .02), (.03, .04), (.05, .05), (.06, .07), (.06, .095), (0, .095)], .003, 3), [(-W / 2, D / 2), (-W / 2, -D / 2), (W / 2, -D / 2), (W / 2, D / 2)], pos=(0, 0, H - .10)); box(M, (W + .1, D + .05, .012), (0, -.02, H - .006), .002, 'x')
    for s, n in ((-1, 'door_l'), (1, 'door_r')):
        with node(n, (s * (W / 2 - .004), -D / 2 - .002, 0)): 
            w = W / 2 - .005; panels(M, w, H - .27, (s * (W / 4), -D / 2 - .022, .15), .085, (.52,), th=.022)
            [hinge('brass_old', .06, (s * (W / 2 + .002), -D / 2 - .022, z), .005) for z in (.35, 1.65)]
            if s > 0: knob('brass_old', .012, (.035, -D / 2 - .022, 1.0)); escutcheon('brass_old', (.035, -D / 2 - .0222, 1.08))
    tube('steel', [(-W / 2 + .02, .02, 1.72), (W / 2 - .02, .02, 1.72)], .011, 14)
    for i, (m, k) in enumerate((('tweed', 0), ('velvet_blue', 1), ('floral', 2), ('wool_brown', 3))):
        with at(-.36 + i * .24, .02, 1.61, rz=88 + rnd(-6, 6)): coat(m, k, 1.02 if k != 2 else .92); tube('steel', [(0, 0, .03), (0, 0, .10), (0, .015, .125), (0, .0, .14)], .002, 8, smooth=4)
    with at(.30, .0, .15): box('card', (.34, .30, .16), (0, 0, 0), .003)
    for i in range(2):
        with at(-.32 + i * .11, -.1, .15): shoe()
    col(W, D, H); anchor('search', 0, -.65, 0)
def shoe(m='leather_black'):
    def f(u, v): a = 2 * pi * u; L = .145; w = np.interp(np.cos(a), [-1, -.4, .3, .8, 1], [.62, .72, 1, .85, .5]); t = v; hh = np.interp(np.cos(a), [-1, -.3, .1, .5, 1], [.095, .10, .085, .05, .032]); k = np.interp(t, [0, .3, .7, 1], [1.0, 1.02, .86, .52]); return (.047 * np.sin(a) * w * k, -L * np.cos(a) * (.93 + .07 * k) , .012 + t * hh)
    surf(m, f, 48, 14, .7, .1, two=.002, wrapu=True); surf('leather_brown', lambda u, v: tuple(np.asarray(q) * s for q, s in zip(f(u, 0 * v + .02), (1.05 * v + .0, 1.02 * v, 1)))[:2] + (0 * u + .009,), 48, 4, .3, .1, wrapu=True); extrude('black', [(f(np.float64(a), 0.)[0] * 1.06, f(np.float64(a), 0.)[1] * 1.03) for a in np.linspace(0, 1, 36, endpoint=False)], .010, 'z', (0, 0, .005), 50); box('black', (.058, .06, .02), (0, .105, -.012), .004)
@asset('dresser_mirror', 'dresser home hotel hideout', 'Oak dresser with swinging mirror, drawers and things on top.', views=((-.6, -1.5, .4),))
def _():
    M = 'oak'; W, D, H = 1.08, .50, .84
    for s in (-1, 1):
        with at(s * W / 2, 0, .10, rz=90 * s): panels(M, D, H - .13, (0, 0, 0), .07, (), th=.022)
        for y in (-D / 2 + .025, D / 2 - .025): turned(M, [(.014, 0), (.022, .02), (.030, .06), (.026, .10)], (s * (W / 2 - .025), y, 0), 24)
    box(M, (W + .05, D + .03, .026), (0, -.008, H - .026), .008, 'x', seg=4); box('pine', (W - .04, .012, H - .13), (0, D / 2 - .012, .10), .001, 'x'); zs = [.115, .345, .575]; hs = [.22, .22, .215]
    for z in (.10, .336, .566, .795): box(M, (W - .044, .022, .014), (0, -D / 2 + .012, z), .001, 'x')
    for i, (z, h) in enumerate(zip(zs, hs)):
        for x, w in ([(0, W - .054)] if i < 2 else [(-W / 4 + .006, W / 2 - .035), (W / 4 - .006, W / 2 - .035)]):
            slab_drawer(M, w, h, (x, -D / 2 + .004, z)); [bail('brass_old', .08, (x + q * w * .3, -D / 2 - .005, z + h * .6)) for q in ((-1, 1) if i < 2 else (0,))]; escutcheon('brass_old', (x, -D / 2 - .0052, z + h * .82), .026)
    for s in (-1, 1): turned(M, [(.022, 0), (.026, .02), (.016, .05), (.020, .25), (.015, .45), (.022, .62), (.012, .66), (.020, .70), (.0005, .73)], (s * .40, D / 2 - .07, H), 28); knob('brass_old', .011, (s * .385, D / 2 - .07, H + .44), (0, 90 * s, 0))
    box(M, (.86, .06, .03), (0, D / 2 - .07, H), .005, 'x')
    with node('mirror', (0, D / 2 - .07, H + .44)):
        with at(0, D / 2 - .07, H + .44, rx=-7), at(0, 0, -.38): frame(M, .74, .78, [(0, .0), (0, .016), (.008, .026), (.030, .022), (.048, .012), (.052, .006)], (0, .0, 0), r=.003); surf('mirror', lambda u, v: ((u - .5) * .65, 0 * u - .006, .045 + v * .69), 2, 2, 1, 1); box(M, (.70, .010, .74), (0, .006, .02), .001, 'x')
    surf('linen', lambda u, v: ((u - .5) * .70, (v - .5) * .34 - .02, H + .0015 + .0008 * np.sin(u * 30) * np.sin(v * 20)), 40, 20, .7, .34, two=.001)
    with at(-.30, -.08, H + .002): pic('photo_cabin', .13, .095, (0, .02, .008), (-14, 0, 0), .001); frame('gold', .15, .115, [(0, 0), (0, .004), (.004, .007), (.010, .002)], (0, .022, 0), (-14, 0, 0))
    with at(.12, -.1, H + .002): lathe('g_blue', catmull([(0, 0), (.022, .002), (.028, .02), (.020, .045), (.009, .055), (.010, .065)], 5), segs=28); ball('g_clear', .013, (0, 0, .075), 16)
    with at(.20, -.06, H + .002): lathe('gold', [(0, 0), (.036, 0), (.038, .004), (.038, .022), (.036, .026), (0, .028)], segs=36)
    with at(.02, -.14, H + .003, rz=70): box('silver', (.10, .055, .012), (0, 0, .012), .006, seg=4); box('silver', (.11, .014, .008), (.10, 0, .014), .004); box('linen', (.09, .045, .013), (0, 0, 0), .001)
    col(W, D, H); col(.8, .06, .85, 0, D / 2 - .07, H); anchor('search', 0, -.6, 0)
@asset('nightstand', 'table home hotel hideout small', 'Oak bedside table with a drawer, clock and glass.')
def _():
    M = 'oak'; W, D, H = .44, .38, .70; legs4(lambda: extrude(M, [(-.017, 0), (.0, 0), (.0, H - .02), (-.036, H - .02), (-.036, H - .20)], .034, 'y', (.0, -.017, 0), cb=.002, gl=False), W / 2 - .01, D / 2 - .01); box(M, (W + .04, D + .04, .022), (0, 0, H - .022), .007, 'x', seg=4)
    [box(M, (.018, D - .08, .15), (s * (W / 2 - .025), 0, H - .175), .001, 'y') for s in (-1, 1)]; box(M, (W - .08, .018, .15), (0, D / 2 - .025, H - .175), .001, 'x'); slab_drawer(M, W - .085, .125, (0, -D / 2 + .024, H - .155)); knob('brass_old', .012, (0, -D / 2 + .015, H - .09)); box(M, (W - .03, D - .03, .018), (0, 0, .20), .004, 'x')
    book(.16, .22, .034, 2, (.10, -.02, H + .017), (0, 90, 78)); book(.15, .20, .028, 5, (.10, -.02, H + .048), (0, 90, 95))
    with at(-.10, -.03, H, rz=14): alarmclock()
    with at(-.07, .09, H): tumbler(.032, .10)
def alarmclock():
    [tube('nickel', [(s * .03, 0, .02), (s * .042, 0, 0)], .004, 10) for s in (-1, 1)]
    with at(0, 0, .062, rx=90): lathe('nickel', fil([(0, -.025), (.045, -.025), (.05, -.02), (.05, .022), (.053, .026), (.050, .031), (.046, .028)], .003, 3), segs=48); disc('clock_arabic', .0465, (0, 0, .0262), segs=48)
    clockhands((0, -.0275, .062), .036, (6, 22)); [(ball('nickel', .021, (s * .026, 0, .122), 24, .62), tube('nickel', [(s * .026, 0, .105), (s * .026, 0, .12)], .003, 8)) for s in (-1, 1)]; tube('nickel', [(-.03, 0, .126), (-.02, 0, .150), (.02, 0, .150), (.03, 0, .126)], .0025, 8, smooth=5)
@asset('table_kitchen', 'table kitchen home farm hideout', 'Scrubbed pine kitchen table, 1.4 m, with an oilcloth-worn top.', views=((-.6, -1.4, .7),))
def _(): ktable()
def ktable(W=1.4, D=.84, H=.76, M='pine_old', leg='pw_cream'):
    n = 5
    for i in range(n): box(M, (W, D / n - .0008, .028), (0, -D / 2 + (i + .5) * D / n, H - .028), .0022 if 0 < i < n - 1 else .006, 'x', step=.05)
    for s in (-1, 1): box(leg, (W - .20, .022, .10), (0, s * (D / 2 - .06), H - .128), .002, 'x'); box(leg, (.022, D - .20, .10), (s * (W / 2 - .06), 0, H - .128), .002, 'y')
    legs4(lambda: (turned(leg, [(.020, 0), (.030, .03), (.020, .07), (.030, .14), (.038, .34), (.034, .46), (.024, .50), (.036, .53), (.036, .56)], segs=32), box(leg, (.075, .075, H - .588), (0, 0, .56), .004, 'z')), W / 2 - .09, D / 2 - .09); r = np.random.default_rng(3); [flatpic('d_ring', .08, .08, (r.uniform(-.5, .5), r.uniform(-.3, .3), H + .0003), 0, back=0) for _ in range(4)]; flatpic('d_stain', .2, .2, (.2, .1, H + .0003), back=0)
    slab_drawer(leg, .42, .085, (0, -D / 2 + .046, H - .12)); knob('porcelain', .014, (0, -D / 2 + .037, H - .078)); col(W, D, .13, 0, 0, H - .13); legs4(lambda: None, 1, 1); [col(.08, .08, H - .13, x * (W / 2 - .09), y * (D / 2 - .09), 0) for x in (-1, 1) for y in (-1, 1)]; anchor('top', 0, 0, H)
@asset('chair_kitchen', 'chair kitchen home farm hideout', 'Pressed-back kitchen chair with turned spindles.', views=((-.7, -1.5, .5),))
def _(): kchair()
def kchair(M='oak', pad=None):
    z = .445
    def dish(P): Q = P.copy(); k = np.clip((P[:, 2] - z + .035) / .03, 0, 1); Q[:, 2] -= k * .012 * np.exp(-((np.abs(P[:, 0]) - .08) ** 2 + (P[:, 1] + .0) ** 2) / .012); return Q
    with warp(dish): extrude(M, fil([(-.21, -.205), (.21, -.205), (.185, .19), (-.185, .19)], .05, 6, True), .034, 'z', (0, 0, z - .017), cb=.006, gl=False)
    for sx in (-1, 1):
        for sy in (-1, 1): x0, y0, x1, y1 = sx * .155, sy * .145, sx * .205, sy * .205; h = z - .03; turned(M, [(.011, 0), (.014, .04), (.017, .10), (.011, .12), (.019, .20), (.021, .27), (.013, .33), (.019, .36), (.014, h)], (x1, y1, 0), 22, (degrees(math.atan2(y1 - y0, h)), -degrees(math.atan2(x1 - x0, h)), 0))
    q = lambda a, b, zz: tube(M, [a, tuple((np.array(a) + b) / 2), b], [.007, .0115, .007], 12); [q((s * .192, -.19, .17), (s * .192, .19, .17), 0) for s in (-1, 1)]; q((-.19, 0, .172), (.19, 0, .172), 0); q((-.185, -.183, .21), (.185, -.183, .21), 0)
    for s in (-1, 1): bar(M, [(s * .175, .165, z - .01), (s * .185, .20, .65), (s * .192, .262, .98)], .032, .022, .006, up=(0, 1, 0), smooth=5)
    for i in range(6): x = (i - 2.5) * .054; turned(M, [(.006, 0), (.0085, .05), (.0115, .11), (.007, .15), (.0095, .22), (.006, .30)], (x, .170, z - .005), 16, (-10.5, 0, 0))
    def curve(P): Q = P.copy(); Q[:, 1] += .030 * (1 - (P[:, 0] / .2) ** 2); return Q
    with warp(curve):
        with at(0, .236, .735, rx=-12): box(M, (.38, .018, .05), (0, 0, 0), .005, 'x', step=.03)
        with at(0, .250, .83, rx=-12):
            extrude(M, fil([(-.195, 0), (.195, 0), (.20, .12), (.10, .165), (0, .175), (-.10, .165), (-.20, .12)], .03, 5, True), .020, 'y', cb=.004, step=.03)
            for s in (-1, 1): tube(M, [(s * (.09 + .038 * cos(t * .42) * (1 - t / 34)), -.0105, .085 + .038 * sin(t * .42) * (1 - t / 34)) for t in range(33)], .0038, 8)
            ball(M, .016, (0, -.010, .09), 16, .5, 8); [ball(M, .009, (.030 * cos(a), -.010, .09 + .030 * sin(a)), 10, .6, 6) for a in np.linspace(0, 2 * pi, 8, endpoint=False)]
    if pad:
        with at(0, 0, z - .002): cushion(pad, .36, .34, .035, puff=.02, b=.015, wr=.005, step=.03)
    anchor('sit', 0, 0, z)
asset('chair_painted', 'chair kitchen farm cabin poor', 'Same chair in worn green paint with a cushion.')(lambda: kchair('pw_green', 'gingham_red'))
@asset('chair_ladder', 'chair cabin farm poor porch', 'Ladder-back chair with a woven rush seat.', views=((-.7, -1.5, .5),))
def _():
    M = 'grey'; z = .43
    for s in (-1, 1): turned(M, [(.014, 0), (.018, .1), (.018, .55), (.017, .9), (.013, 1.0), (.018, 1.03), (.0005, 1.06)], (s * .19, .17, 0), 20, (-3, 0, 0)); turned(M, [(.014, 0), (.018, .1), (.019, .42), (.012, .455), (.0005, .46)], (s * .215, -.18, 0), 20)
    for i, h in enumerate((.56, .72, .88)): surf(M, lambda u, v: ((u - .5) * .37, .17 + .052 * h + .028 * np.sin(u * pi), h + v * (.045 + .022 * np.sin(u * pi))), 16, 4, .38, .07, two=.009)
    for zz in (.13, .27): tube(M, [(-.215, -.18, zz), (.215, -.18, zz)], .010, 12); [tube(M, [(s * .213, -.18, zz + .03), (s * .192, .17 + .052 * zz, zz + .03)], .010, 12) for s in (-1, 1)]
    tube(M, [(-.19, .18, .22), (.19, .18, .22)], .010, 12)
    def wv(u, v): x, y = (2 * u - 1), (2 * v - 1); d = np.maximum(np.abs(x), np.abs(y)); g = np.where(np.abs(x) > np.abs(y), y, x) ; return (x * (.215 - .012 * (y + 1)), y * .185 - .003, z - .012 * (1 - d) + .0028 * np.abs(np.sin(d * 23 * pi / 2)) + .004)
    surf('rope', wv, 110, 110, .43, .37); surf('rope', lambda u, v: tuple(np.asarray(q) - (0, 0, .028)[i] for i, q in enumerate(wv(u, v))), 20, 20, .43, .37, flip=True)
    for a, b in (((-.215, -.18), (.215, -.18)), ((-.19, .185), (.19, .185)), ((-.215, -.18), (-.19, .185)), ((.215, -.18), (.19, .185))): tube('rope', [(*a, z - .008), (*b, z - .008)], .016, 12)
@asset('rocking_chair', 'chair porch home farm', 'Slatted porch rocker with a cushion; node body rocks as a whole.', views=((-.8, -1.4, .5),))
def _():
    M = 'pw_white'; z = .42
    for s in (-1, 1):
        bar(M, [(s * .25, -.42, .075), (s * .25, -.25, .022), (s * .25, 0, .003 + .012), (s * .25, .25, .03), (s * .25, .50, .095)], .032, .036, .006, smooth=8); turned(M, [(.012, 0), (.018, .08), (.020, .3), (.016, .40), (.020, .60)], (s * .25, -.20, .03), 22); bar(M, [(s * .25, .20, .03), (s * .235, .21, .42), (s * .225, .28, .8), (s * .22, .37, 1.12)], .036, .026, .006, up=(0, 1, 0), smooth=5); extrude(M, fil([(-.045, -.30), (.045, -.30), (.030, .0), (.028, .24), (-.028, .24), (-.030, 0)], .03, 5, True), .020, 'z', (s * .25, 0, .635), cb=.005, gl=False)
    for y in (-.20, .19): tube(M, [(-.25, y, .20), (.25, y, .20)], .011, 12); box(M, (.48, .03, .05), (0, y, .37), .004, 'x')
    [box(M, (.50, .052, .016), (0, -.22 + i * .060, .418 - .012 * sin(i / 7 * pi)), .004, 'x') for i in range(8)]; [bar(M, [(-.17 + i * .068, .215, .44), (-.17 + i * .068, .262, .72), (-.17 + i * .068, .355, 1.06)], .044, .011, .003, up=(0, -1, 0), smooth=4) for i in range(6)]
    with at(0, .36, 1.05, rx=-16): extrude(M, fil([(-.24, 0), (.24, 0), (.24, .07), (0, .12), (-.24, .07)], .04, 6, True), .024, 'y', cb=.005)
    box(M, (.43, .024, .05), (0, .225, .46), .004, 'x', rot=(-10, 0, 0))
    with at(0, -.02, .432): cushion('floral', .42, .40, .05, puff=.025, b=.02, wr=.008, sag=.01, step=.03, piping='linen')
    anchor('sit', 0, 0, .45)
