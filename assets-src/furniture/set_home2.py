from set_home import *
def seatback(m): pass
@asset('armchair', 'chair armchair home hotel mansion hero', 'Overstuffed mohair armchair with carved feet and antimacassar.', views=((-.7, -1.5, .5), (-.4, -1, .5, 2.2, 0, -.1, .6)))
def _(): sofa(.92, 1, 'mohair')
@asset('sofa', 'sofa home hotel mansion', 'Three-seat sofa to match armchair.', views=((-.6, -1.5, .5),))
def _(): sofa(2.0, 3, 'mohair')
asset('sofa_leather', 'sofa office mansion hotel lobby', 'Chesterfield-like leather sofa with tufted back.')(lambda: sofa(1.9, 2, 'leather_brown', True))
def sofa(W, n, m, tuft=False):
    D = .92; aw = .20; iw = W - 2 * aw
    for sx in (-1, 1): lathe('walnut', catmull([(.012, 0), (.030, .012), (.034, .035), (.024, .055), (.030, .075), (.042, .10)], 5), (sx * (W / 2 - .10), -D / 2 + .10, 0), 32, 60); box('walnut', (.05, .05, .11), (sx * (W / 2 - .09), D / 2 - .10, 0), .006)
    box(m, (W - .06, D - .14, .18), (0, 0, .10), .03, 'x', seg=4, step=.05); mould('walnut', fil([(0, 0), (.012, .004), (.016, .02), (.012, .036), (0, .04)], .004, 2), [(-W / 2 + .03, D / 2 - .1), (-W / 2 + .03, -D / 2 + .07), (W / 2 - .03, -D / 2 + .07), (W / 2 - .03, D / 2 - .1)], pos=(0, 0, .095))
    for s in (-1, 1):  # rolled arms
        W_ = wob(.004, .15, 5 + s)
        def arm(P, s=s): Q = W_(P); return Q
        with warp(arm):
            sec = [(-.075, .10), (.085, .10), (.088, .42), (.105, .50)] + [(.0 + .105 * cos(a), .545 + .085 * sin(a)) for a in np.linspace(-.3, pi + .3, 16)] + [(-.080, .46), (-.075, .40)]
            with at(s * (W / 2 - .105), 0, 0, s=(s, 1, 1)): extrude(m, sec, D - .10, 'y', (0, -.02, 0), 60, cb=.012, step=.04, gl=False); face = [(a * .86, .10 + (b - .10) * .965 + .008) for a, b in sec]; extrude(m, face, .02, 'y', (0, -D / 2 + .030, 0), 60, cb=.009); tube(m, [(a * .93, -D / 2 + .028, .10 + (b - .1) * .985) for a, b in sec[1:-1]], .0052, 8); lathe('walnut', [(0, 0), (.012, .002), (.026, .004), (.030, .008), (.024, .013), (.012, .012), (.008, .018), (0, .018)][::-1], (.0, -D / 2 + .018, .545), 28, 60, (90, 0, 0))
    cw = iw / n
    for i in range(n):
        x = -iw / 2 + (i + .5) * cw; cushion(m, cw - .006, D - .30, .15, (x, -.10, .275), puff=.055, b=.045, piping=m, sag=.02, wr=.010, seed=i + 2, step=.022)
        with at(x, .20, .40, rx=80 - 0): cushion(m, cw - .008, .50, .17, (0, .23, -.06), puff=.05, b=.065, tuft=(4, 5, .022) if tuft else None, wr=.009, seed=i + 7, step=.02, piping=None if tuft else m)
    with warp(wob(.006, .2, 9)): extrude(m, fil([(.18, .10), (.44, .10), (.46, .50), (.45, .84), (.36, .93), (.28, .90), (.24, .80)], .05, 6, True), W - .10, 'x', crease=60, cb=.016, step=.05)
    if not tuft:
        surf('linen', lambda u, v: ((u - .5) * .36 * min(1.6, n * .8), .225 - .012 * np.sin(v * 3) + np.where(v > .55, (v - .55) * .42, 0) + .02, .66 + np.where(v < .55, v * .50, .275 + .018 - (v - .55) ** 2 * .1)), 24, 24, .4, .4, two=.002)
    col(W, D, .42); col(W, .26, .92, 0, D / 2 - .15, 0); [col(aw, D, .64, s * (W / 2 - .1), 0, 0) for s in (-1, 1)]; [anchor(f'sit_{i}', -iw / 2 + (i + .5) * cw, -.10, .46) for i in range(n)]
@asset('radio_cathedral', 'radio home bar cafe small hero', 'Table radio with a pointed arch, lit dial (window_lit behind).', floor=False, views=((-.6, -1.5, .4), (-.2, -1, .15, 1.8)))
def _():
    M = 'walnut'; W, H, D = .36, .46, .24; arch = [(-W / 2, 0), (W / 2, 0), (W / 2, .20)] + [(W / 2 - (W / 2) * (1 - cos(t)) , .20 + .26 * sin(t) ** .85) for t in np.linspace(.12, pi / 2, 12)] + [(-W / 2 + (W / 2) * (1 - cos(t)), .20 + .26 * sin(t) ** .85) for t in np.linspace(pi / 2, .12, 12)][1:] + [(-W / 2, .20)]
    extrude(M, arch, D, 'y', (0, 0, .018), 34, cb=.004); box(M, (W + .04, D + .035, .022), (0, 0, 0), .007, 'x', seg=4); [ball('rubber', .008, (x, y, .001), 10, .5, 6) for x in (-.15, .15) for y in (-.09, .09)]
    tube(M, [(a * .985, -D / 2 + .004, b * .99 + .02) for a, b in arch[1:]] + [(arch[0][0] * .985, -D / 2 + .004, .02)], .008, 12)
    inner = [(-.118, .195), (.118, .195), (.118, .24)] + [(.118 * cos(t), .24 + .165 * sin(t) ** .9) for t in np.linspace(.1, pi - .1, 20)] + [(-.118, .24)]
    extrude('velvet_gold', inner, .003, 'y', (0, -D / 2 - .0006, .018), gl=False); tube(M, [(a, -D / 2 - .002, b + .018) for a, b in inner], .0065, 10, closed=True)
    for x in (-.055, 0, .055): bar(M, [(x, -D / 2 - .004, .21), (x, -D / 2 - .004, .30), (x * .7, -D / 2 - .004, .37), (0, -D / 2 - .004, .425)], .014, .009, .002, up=(0, 1, 0), smooth=5)
    for s in (-1, 1): bar(M, [(s * .112, -D / 2 - .004, .28), (s * .06, -D / 2 - .004, .35), (0, -D / 2 - .004, .30)], .011, .008, .002, up=(0, 1, 0), smooth=6); [tube(M, [(s * (W / 2 - .018 - k * .010), -D / 2 - .002, .03), (s * (W / 2 - .018 - k * .010), -D / 2 - .002, .22)], .0035, 8) for k in range(3)]
    with at(0, -D / 2, .135, rx=90): lathe('brass', fil([(.056, 0), (.056, .006), (.048, .010), (.042, .006)], .002, 3), segs=48); disc('radio_round', .044, (0, 0, .003), segs=40); lathe('glass', [(.043, .006), (.02, .0095), (0, .010)], segs=32)
    for x, r in ((0, .017), (-.085, .013), (.085, .013)): lathe('bakelite', fil([(r, 0), (r * .95, .012), (r * .8, .018), (0, .019)], .003, 3), (x, -D / 2, .062 if x == 0 else .072), 24, 40, (90, 0, 0)); [box('bakelite', (.0012, .0012, .012), (x + r * cos(a), -D / 2 - .007, (.062 if x == 0 else .072) + r * sin(a)), 1e-4, center=True) for a in ()]
    box('black', (W - .05, .003, .30), (0, D / 2 + .0012, .04), 1e-4); [cyl('g_amber', .016, .07, (x, D / 2 - .05, .10), 16, .01) for x in ()]; tube('canvas', [(.1, D / 2, .05), (.13, D / 2 + .06, .008), (.22, D / 2 + .09, .005)], .003, 8, smooth=6)
    anchor('sound', 0, -.15, .28)
@asset('radio_console', 'radio home mansion hotel', 'Floor radio on turned legs with cloth grille.', views=((-.6, -1.5, .35),))
def _():
    M = 'walnut'; W, D, H = .66, .36, 1.0; z = .30; legs4(lambda: turned(M, [(.012, 0), (.022, .015), (.014, .04), (.022, .12), (.026, .2), (.016, .24), (.026, .26), (.026, .31)], segs=28), W / 2 - .05, D / 2 - .05); [box(M, (W - .10, .022, .03), (0, s * (D / 2 - .05), .08), .004, 'x') for s in (1,)]; [box(M, (.022, D - .10, .03), (s * (W / 2 - .05), 0, .08), .004, 'y') for s in (-1, 1)]
    box(M, (W, D, H - z - .03), (0, 0, z), .004, 'z'); box(M, (W + .05, D + .04, .03), (0, 0, H - .03), .010, 'x', seg=4); mould(M, fil([(0, 0), (.016, .0), (.016, .012), (.004, .03), (0, .03)], .004, 3), [(-W / 2, D / 2), (-W / 2, -D / 2), (W / 2, -D / 2), (W / 2, D / 2)], pos=(0, 0, z))
    with at(0, -D / 2, 0):
        frame(M, .54, .30, [(0, 0), (0, .008), (.006, .012), (.02, .008), (.024, 0)], (0, 0, z + .04), r=.002); box('velvet_gold', (.50, .003, .26), (0, .0, z + .06), .001); [bar(M, [(x, -.005, z + .06), (x, -.005, z + .19), (x * .6, -.005, z + .32)], .014, .010, .003, up=(0, 1, 0), smooth=5) for x in (-.17, -.085, 0, .085, .17)]
        frame('brass', .30, .10, [(0, 0), (0, .005), (.005, .008), (.012, .004), (.013, -.002)], (0, 0, z + .47)); pic('radio_slide', .275, .078, (0, -.0006, z + .481)); surf('glass', lambda u, v: ((u - .5) * .276, 0 * u - .004, z + .481 + v * .078), 2, 2, 1, 1)
        for x in (-.15, -.05, .05, .15): lathe('bakelite', fil([(.018, 0), (.017, .014), (.014, .02), (0, .021)], .003, 3), (x, 0, z + .415), 28, 40, (90, 0, 0)); 
        pic('d_phono', .10, .022, (0, -.0008, z + .60))
    with at(-.1, 0, H): surf('linen', lambda u, v: ((u - .5) * .5, (v - .5) * .24, .001 + .0008 * np.sin(u * 30)), 24, 12, .5, .24, two=.001)
    with at(.18, 0, H): mantelclock(.7)
    anchor('sound', 0, -.3, .5)
def mantelclock(k=1.):
    with at(s=k):
        M = 'mahogany'; extrude(M, fil([(-.20, 0), (.20, 0), (.20, .03), (.17, .035), (.17, .07), (.12, .10), (.09, .17), (.05, .215), (0, .228), (-.05, .215), (-.09, .17), (-.12, .10), (-.17, .07), (-.17, .035), (-.20, .03)], .02, 5, True), .11, 'y', cb=.004, crease=40); lathe('brass', fil([(.072, 0), (.072, .010), (.064, .014), (.058, .008)], .003, 3), (0, -.055, .125), 48, rot=(90, 0, 0)); disc('clock_arabic', .06, (0, -.0585, .125), (90, 0, 0), 48); lathe('glass', [(.06, .010), (.03, .014), (0, .015)], (0, -.055, .125), 32, rot=(90, 0, 0)); clockhands((0, -.060, .125), .05, (4, 40)); tube('gold', [(-.10, -.0555, .055), (-.05, -.0555, .045), (0, -.0555, .052), (.05, -.0555, .045), (.10, -.0555, .055)], .002, 8, smooth=5)
asset('clock_mantel', 'clock home hotel small', 'Tambour mantel clock.', floor=False)(mantelclock)
@asset('piano_upright', 'piano home bar church music hero', 'Upright piano, 1.5 m, keys modelled; sheet music on the stand. fallboard is a node hinged at the back of the keys.', views=((-.6, -1.5, .45), (-.35, -1, .6, 2.6, -.2, -.3, .8)))
def _():
    M = 'mahogany'; W, D, H = 1.50, .60, 1.34
    for s in (-1, 1): extrude(M, fil([(.30, 0), (-.30, 0), (-.30, .08), (.02, .09), (.0, .60), (-.02, .64), (-.30, .66), (-.31, .78), (-.02, .80), (.0, .86), (.02, H - .03), (.30, H - .03)], .03, 5, True), .032, 'x', (s * (W / 2 - .016), 0, 0), cb=.003, gl=False); turned(M, [(.030, 0), (.040, .02), (.028, .05), (.034, .12), (.046, .30), (.030, .38), (.044, .42), (.030, .46), (.044, .52), (.044, .56)], (s * (W / 2 - .05), -.255, .085), 32)
    box(M, (W + .05, .37, .03), (0, .125, H - .03), .009, 'x', seg=4); panels(M, W - .064, .50, (0, .02, .10), .09, (), 1, th=.025); box(M, (W - .064, .02, .08), (0, .03, .02), .002, 'x'); panels(M, W - .064, H - .93, (0, .055, .895), .07, (), 3, th=.024); box(M, (W - .064, .30, .03), (0, -.15, .635), .003, 'x'); box(M, (W - .064, .03, .055), (0, -.285, .655), .006, 'x', seg=3); box(M, (W - .064, .03, .28), (0, .30, .1), .001, 'x'); [box('pine', (W / 6 - .001, .015, H - .1), (-W / 2 + (i + .5) * W / 6, .295, .04), .001, 'z') for i in range(6)]
    for s in (-1, 1): box(M, (.09, .20, .05), (s * (W / 2 - .08), -.17, .665), .004, 'y')
    box(M, (W - .064, .02, .20), (0, .035, .70), .002, 'x')
    kw = .02345; n = 52; x0 = -n * kw / 2; zk = .705
    for i in range(n): dz = 0 if i not in (17, 30) else -.004; box('ivory', (kw - .0009, .150, .020), (x0 + (i + .5) * kw, -.185, zk - .02 + dz), .0014, 'y', step=.2, tone=rnd(-.06, .05))
    for i in range(n - 1):
        if (i + 5) % 7 in (0, 1, 3, 4, 5): extrude('ebony', [(-.106, zk - .005), (-.205, zk - .005), (-.203, zk + .010), (-.198, zk + .0125), (-.106, zk + .0125)], .0105, 'x', (x0 + (i + 1) * kw, 0, 0), cb=.001)
    box('felt_green', (W - .25, .004, .004), (0, -.109, zk), .001); 
    with node('fallboard', (0, -.09, zk + .03)):
        with at(0, -.088, zk + .02, rx=-14): box(M, (W - .27, .018, .15), (0, 0, 0), .004, 'x'); pic('d_piano', .26, .05, (0, -.0095, .05))
    with at(0, -.0, .985, rx=-14): box(M, (.80, .014, .22), (0, 0, 0), .003, 'x'); box(M, (.80, .04, .014), (0, -.02, 0), .003, 'x'); pic('sheetmusic', .34, .225, (.02, -.012, .015), back=.001)
    for i, x in enumerate((-.09, 0, .09)): bar('brass', [(x, .02, .055), (x, -.10, .052), (x, -.16, .046)], .040, .008, .003, smooth=3, scale=[.6, .8, 1.1])
    [tube('brass', [(s * .52, .05, .95), (s * .52, -.03, .95), (s * .52, -.06, .97)], .006, 10, smooth=4) for s in (-1, 1)]; [lathe('brass', [(.0, 0), (.032, .003), (.034, .008), (.014, .010), (.013, .03), (.011, .032)], (s * .52, -.06, .972), 28) for s in (-1, 1)]; [lathe('wax', [(.0105, .0), (.0105, .10), (.006, .106), (0, .104)], (s * .52, -.06, 1.0), 20) for s in (-1, 1)]
    with at(-.42, .12, H): pic('photo_plains', .19, .14, (0, .0, .006), (-14, 0, 0), .002); frame('gold', .215, .165, [(0, 0), (0, .006), (.005, .010), (.014, .002)], (0, .003, 0), (-14, 0, 0))
    with at(.35, .12, H, rz=-8): mantelclock(.8)
    [lathe('iron', [(.0, 0), (.026, .004), (.028, .02), (.018, .034), (0, .035)], (sx * (W / 2 - .07), y, -.0), 20) for sx in (-1, 1) for y in (-.24, .24)]; anchor('player', 0, -.75, 0); col(W, .34, H, 0, .13, 0); col(W, .30, .2, 0, -.18, .62)
@asset('stool_piano', 'stool home bar church', 'Revolving piano stool.')
def _():
    M = 'mahogany'; [turned(M, [(.012, 0), (.022, .02), (.014, .05), (.022, .15), (.016, .22), (.024, .26), (.018, .32)], (.15 * cos(a), .15 * sin(a), 0), 24, (degrees(sin(a)) * .15, -degrees(cos(a)) * .15, 0)) for a in np.linspace(.78, 7.07, 5)[:4]]; lathe(M, fil([(0, .29), (.10, .29), (.115, .30), (.115, .33), (.10, .34), (.03, .345)], .006, 3), segs=48, gv=False); cyl('steel', .012, .16, (0, 0, .33), 24); lathe(M, fil([(0, .455), (.13, .455), (.175, .465), (.18, .48), (.17, .492), (.10, .487), (0, .484)], .006, 4), segs=64, gv=False); anchor('sit', 0, 0, .49)
@asset('phonograph_horn', 'phonograph music home bar small hero', 'Wind-up talking machine with a morning-glory horn; nodes disc and crank turn.', floor=False, views=((-.7, -1.4, .5), (.5, -1.3, .7)))
def _():
    M = 'oak'; W = .34; box(M, (W + .04, W + .04, .028), (0, 0, 0), .009, 'x', seg=4); [box(M, (W, .018, .15), (0, s * (W / 2 - .009), .028), .001, 'x') for s in (-1, 1)]; [box(M, (.018, W - .036, .15), (s * (W / 2 - .009), 0, .028), .001, 'y') for s in (-1, 1)]; [turned(M, [(.018, 0), (.018, .01), (.010, .02), (.014, .075), (.010, .13), (.018, .14), (.018, .15)], (x * W / 2, y * W / 2, .028), 24) for x in (-1, 1) for y in (-1, 1)]; box(M, (W + .03, W + .03, .024), (0, 0, .178), .008, 'x', seg=4); pic('d_phono', .16, .035, (0, -W / 2 - .0006, .085))
    with node('disc', (0, 0, .20)): cyl('nickel', .128, .008, (0, 0, .208), 64, .003, bottom=True); cyl('felt_green', .126, .0016, (0, 0, .216), 64, .0005); record(.2178)
    with node('crank', (W / 2, 0, .11)): lathe('nickel', [(.014, 0), (.014, .004), (.006, .008), (.0055, .03)], (W / 2, 0, .11), 24, 40, (0, 90, 0)); tube('nickel', [(W / 2 + .03, 0, .11), (W / 2 + .045, 0, .10), (W / 2 + .05, 0, .04)], .0055, 12, smooth=4); turned('ebony', [(.005, 0), (.010, .01), (.011, .035), (.006, .05), (.0004, .053)], (W / 2 + .05, 0, .042), 20, (0, 90, 0))
    N = 'nickel'; bar(N, [(0, W / 2 - .0, .11), (0, W / 2 + .05, .13), (0, W / 2 + .06, .25), (0, W / 2 + .05, .32)], .022, .016, .004, up=(1, 0, 0), smooth=6); lathe(N, [(.018, 0), (.024, .005), (.024, .03), (.018, .035)], (0, W / 2 + .045, .315), 28); tube(N, [(0, W / 2 + .045, .335), (0, W / 2 + .02, .345), (0, .07, .31), (.03, .02, .265), (.055, -.02, .245)], [.012, .012, .010, .008, .008], 16, smooth=8); lathe(N, fil([(.0, -.008), (.024, -.008), (.025, .006), (.0, .008)], .003, 3), (.058, -.03, .247), 32, rot=(8, 90, 0)); tube('steel', [(.058, -.030, .236), (.062, -.034, .2202)], .0008, 6)
    pts = catmull([(0, W / 2 + .045, .345), (0, W / 2 + .055, .43), (0, .17, .52), (0, .02, .565), (0, -.20, .60), (0, -.36, .63)], 10); T = np.gradient(pts, axis=0); T /= np.linalg.norm(T, axis=1, keepdims=True); n = len(pts); R = np.interp(np.linspace(0, 1, n), [0, .3, .55, .75, .9, 1], [.013, .024, .042, .078, .15, .27])
    ux = np.array([1., 0, 0]); 
    def horn(u, v, k=1.): f = v * (n - 1); P = np.stack([np.interp(f, range(n), pts[:, i]) for i in range(3)], -1); t = np.stack([np.interp(f, range(n), T[:, i]) for i in range(3)], -1); r = np.interp(f, range(n), R) * k; w = np.cross(ux, t); w /= np.linalg.norm(w, axis=-1, keepdims=True); a = 2 * pi * u; pet = 1 + .10 * np.clip((v - .45) / .55, 0, 1) ** 1.5 * (np.abs(np.cos(a * 4.5)) ** .6 * 1.6 - 1); Q = P + (r * pet)[..., None] * (np.cos(a)[..., None] * ux + np.sin(a)[..., None] * w); return Q[..., 0], Q[..., 1], Q[..., 2]
    surf('pm_maroon', horn, 144, 60, 1.6, .8, wrapu=True, flip=True); surf('pm_black', lambda u, v: horn(u, v, .985), 144, 60, 1.6, .8, wrapu=True); tube('brass', np.stack(horn(np.linspace(0, 1, 144, endpoint=False), np.full(144, 1.0), .993), -1), .0035, 8, closed=True); [tube('gold', np.stack(horn(np.full(24, (i + .5) / 9 ), np.linspace(.5, .985, 24), 1.004), -1), .0013, 5) for i in range(9)]
    anchor('sound', 0, -.5, .62)
def record(z):
    lathe('bakelite', [(.120, z), (.1255, z + .0008), (.1255, z + .002), (.122, z + .0024), (.044, z + .0022), (.0, z + .0022)], segs=80, crease=60, gv=False, step=.004); disc(None, .042, (0, 0, z + .0025), mat='enam_red', segs=40); disc('d_phono', .001, (0, 0, z)) if 0 else None; pic_('d_phono', .055, z + .0028); cyl('steel', .0035, .010, (0, 0, z), 12)
def pic_(n, w, z): 
    with at(0, -w / PRN[n]['aspect'] / 2 + .018, z, rx=-90): pic(n, w)
@asset('phonograph_cabinet', 'phonograph music home mansion hotel', 'Upright cabinet phonograph with the lid open.', views=((-.6, -1.5, .5),))
def _():
    M = 'mahogany'; W, D, H = .52, .54, 1.02; z = .12; legs4(lambda: bar(M, [(0, 0, 0), (.006, .006, .04), (0, 0, .09), (-.01, -.01, .13)], .045, .045, .012, up=(0, 1, 0), smooth=4), W / 2 - .03, D / 2 - .03)
    for s in (-1, 1):
        with at(s * W / 2, 0, z, rz=90 * s): panels(M, D, H - z, (0, 0, 0), .07, (), th=.02)
    box(M, (W - .04, .018, H - z), (0, D / 2 - .012, z), .001, 'z'); box(M, (W - .04, D - .03, .02), (0, 0, z), .001); box(M, (W - .04, .022, .05), (0, -D / 2 + .012, H - .05), .002, 'x'); box(M, (W - .04, .022, .025), (0, -D / 2 + .012, .62), .002, 'x'); box(M, (W - .04, D - .04, .014), (0, 0, H - .06), .001)
    [panels(M, W / 2 - .024, .485, (s * (W / 4 - .011), -D / 2 + .001, .135), .05, (), th=.02) for s in (-1, 1)]; [knob('gold', .009, (s * .02, -D / 2, .40)) for s in (-1, 1)]
    box('velvet_gold', (W - .06, .003, .31), (0, -D / 2 + .02, .65), .001); [bar(M, [(x, -D / 2 + .012, .645), (x, -D / 2 + .012, .97)], .012, .010, .003, up=(0, 1, 0)) for x in np.linspace(-.2, .2, 9)]; [tube(M, [(x + .025 * cos(a), -D / 2 + .010, .81 + .10 * sin(a)) for a in np.linspace(0, 2 * pi, 24, endpoint=False)], .004, 8, closed=True) for x in np.linspace(-.15, .15, 4)]
    with at(0, 0, H - .046): cyl('nickel', .14, .01, (0, 0, 0), 64, .003); cyl('felt_green', .138, .002, (0, 0, .01), 64); record(.012); tube('gold', [(.19, .18, 0), (.19, .18, .05), (.17, .12, .06), (.10, -.02, .045)], [.014, .013, .010, .009], 14, smooth=6); lathe('gold', fil([(.0, -.009), (.026, -.009), (.026, .006), (0, .008)], .003, 3), (.095, -.035, .043), 28, rot=(0, 90, 20))
    [box(M, (.018, D, .05), (s * (W / 2 - .009), 0, H - .0), .002, 'y') for s in (-1, 1)]; [box(M, (W, .018, .05), (0, s * (D / 2 - .009), H), .002, 'x') for s in (-1, 1)]
    with node('lid', (0, D / 2, H + .05)):
        with at(0, D / 2, H + .052, rx=-68): box(M, (W + .03, D + .03, .02), (0, -D / 2, .05), .008, 'x', seg=4); [box(M, (.018, D, .05), (s * (W / 2 - .009), -D / 2, 0), .002, 'y') for s in (-1, 1)]; [box(M, (W, .018, .05), (0, -D / 2 + s * (D / 2 - .009), 0), .002, 'x') for s in (-1, 1)]; pic_ and None
    with at(W / 2, .05, .80, rz=90): lathe('nickel', [(.014, 0), (.014, .004), (.006, .03)], (0, 0, 0), 20, rot=(90, 0, 0)); tube('nickel', [(0, -.03, 0), (0, -.045, -.01), (0, -.05, -.10)], .006, 12, smooth=4); turned('ebony', [(.005, 0), (.011, .02), (.006, .05), (.0004, .053)], (0, -.05, -.10), 20, (90, 0, 0))
    anchor('sound', 0, -.3, .8)
def oillamp(k='glass'):
    lathe('brass_old', fil([(0, 0), (.062, 0), (.066, .008), (.05, .018), (.022, .03), (.018, .06), (.03, .075)], .005, 4), segs=48, crease=50); lathe('g_clear', catmull([(.028, .072), (.055, .085), (.066, .115), (.055, .145), (.030, .158)], 6), segs=48, crease=60, gv=False); lathe('brass', [(.030, .155), (.032, .165), (.024, .172), (.024, .182), (.036, .186), (.040, .196), (.037, .204)], segs=44); knob('brass', .007, (.024, 0, .176), (0, 90, 0)); [box('brass', (.0015, .010, .024), (.038 * cos(a), .038 * sin(a), .196), .0005, rot=(0, 0, degrees(a))) for a in np.linspace(0, 2 * pi, 6, endpoint=False)]
    lathe('glass', catmull([(.034, .198), (.036, .215), (.048, .25), (.046, .285), (.031, .33), (.026, .40), (.027, .425)], 6), segs=48, crease=70); 
    with warp(lambda P: P * (1, .45, 1)): lathe('window_lit', catmull([(.004, .200), (.011, .215), (.008, .235), (.0005, .262)], 5), segs=16, crease=80)
asset('lamp_oil', 'lamp light home farm cabin small', 'Kerosene lamp with glass chimney; flame is window_lit.', floor=False)(lambda: (oillamp(), anchor('light', 0, 0, .23)))
def shade(m, r0, r1, h, z, seg=64, pleat=0, lining='window_lit'):
    f = lambda u, v, k=1.: ((r1 + (r0 - r1) * v) * (k + pleat * np.sin(u * 2 * pi * 48)) * np.cos(2 * pi * u), (r1 + (r0 - r1) * v) * (k + pleat * np.sin(u * 2 * pi * 48)) * np.sin(2 * pi * u), z + h * v)
    n = 384 if pleat else seg; surf(m, f, n, 6, 1.5, h, wrapu=True); surf(lining, lambda u, v: f(u, v, .985), n, 6, 1.5, h, flip=True, wrapu=True); [tube('brass_old', [(r * cos(a), r * sin(a), zz) for a in np.linspace(0, 2 * pi, 64, endpoint=False)], .003, 8, closed=True) for r, zz in ((r1, z), (r0, z + h))]
@asset('lamp_table', 'lamp light home hotel mansion', 'Table lamp with a pleated parchment shade.', floor=False)
def _(): lathe('china', catmull([(0, 0), (.065, .002), (.07, .015), (.045, .035), (.075, .09), (.085, .15), (.055, .22), (.022, .26), (.026, .275)], 6), segs=56, crease=70, gv=False); lathe('gold', [(.071, .003), (.074, .008), (.071, .014)], segs=56); lathe('brass', [(.012, .27), (.010, .36), (.017, .365), (.017, .40), (.006, .405), (.005, .47), (.010, .475), (0, .49)], segs=28); shade('linen', .11, .19, .20, .27, pleat=.012); ball('window_lit', .03, (0, 0, .41), 24, 1.25); anchor('light', 0, 0, .40); tube('rubber', [(0, .06, .008), (.02, .13, .004), (-.02, .22, .004)], .003, 8, smooth=6)
@asset('lamp_floor', 'lamp light home hotel mansion', 'Floor lamp with fringed silk shade.', views=((-.6, -1.5, .25),))
def _():
    lathe('brass_old', fil([(0, 0), (.13, 0), (.14, .015), (.11, .03), (.05, .05), (.025, .08), (.013, .12)], .01, 4), segs=56, crease=50); turned('brass_old', [(.013, .1), (.012, .5), (.022, .53), (.028, .57), (.018, .60), (.012, .64), (.011, 1.35), (.018, 1.38), (.012, 1.42), (.010, 1.62), (.0005, 1.64)], segs=28); shade('velvet_gold', .12, .25, .24, 1.33); r = np.random.default_rng(0)
    [tube('linen', [(.25 * cos(a), .25 * sin(a), 1.332), (.251 * cos(a), .251 * sin(a), 1.30), (.25 * cos(a + .008), .25 * sin(a + .008), 1.262 + r.uniform(0, .006))], .0016, 4, caps=False) for a in np.linspace(0, 2 * pi, 260, endpoint=False)]; [ball('window_lit', .028, (.06 * s, 0, 1.45), 20, 1.2) for s in (-1, 1)]; tube('brass', [(.04, 0, 1.40), (.04, 0, 1.27)], .001, 5); ball('brass', .005, (.04, 0, 1.268), 10); anchor('light', 0, 0, 1.45)
@asset('lamp_pendant', 'lamp light bar poker shop garage office', 'Hanging green enamel shade. Origin at the ceiling, 1.1 m drop.', floor=False, col=False)
def _(): lathe('brass_old', [(.045, 0), (.05, -.008), (.03, -.025), (0, -.028)][::-1], segs=32); tube('canvas', [(0, 0, -.02), (.002, 0, -.5), (0, 0, -.90)], .0035, 8); lathe('brass_old', [(0, -.90), (.010, -.90), (.022, -.92), (.024, -.98), (.03, -.99)][::-1], segs=28); P = catmull([(.03, -.985), (.06, -1.0), (.12, -1.05), (.17, -1.09), (.19, -1.10)], 6); lathe('porc_emerald', P[::-1], segs=72, crease=70, gv=False); lathe('porcelain', [(a - .002, b - .002) for a, b in P], segs=72, crease=70, gv=False); ball('window_lit', .034, (0, 0, -1.045), 24, 1.25); tube('porc_emerald', [(.19 * cos(a), .19 * sin(a), -1.10) for a in np.linspace(0, 2 * pi, 72, endpoint=False)], .003, 8, closed=True); anchor('light', 0, 0, -1.08)
@asset('lamp_ceiling', 'lamp light bank shop school law hospital', 'Schoolhouse globe on a brass stem. Origin at the ceiling, 0.9 m drop.', floor=False, col=False)
def _(): lathe('brass', fil([(0, -.05), (.02, -.045), (.05, -.02), (.065, -.006), (.065, 0)], .006, 4), segs=44); cyl('brass', .010, .56, (0, 0, -.60), 24); lathe('brass', fil([(.075, -.665), (.078, -.65), (.06, -.625), (.02, -.60), (.012, -.58)], .006, 4), segs=48); lathe('window_lit', catmull([(.0005, -.90), (.06, -.892), (.13, -.85), (.155, -.78), (.13, -.71), (.085, -.675), (.072, -.655)], 7), segs=64, crease=80); anchor('light', 0, 0, -.95)
@asset('lamp_bare', 'lamp light hideout cellar cabin cell', 'Bare bulb on a cord. Origin at the ceiling, 0.7 m drop.', floor=False, col=False)
def _(): lathe('porcelain', fil([(0, -.03), (.03, -.03), (.045, -.02), (.05, 0)], .004, 3), segs=32); tube('canvas', [(0, 0, -.03), (.004, .003, -.3), (0, 0, -.60)], .003, 8, smooth=4); lathe('brass_old', [(.0, -.60), (.010, -.60), (.019, -.612), (.020, -.655), (.015, -.66)][::-1], segs=24); lathe('window_lit', catmull([(.0005, -.755), (.022, -.748), (.030, -.725), (.022, -.69), (.013, -.66)], 6), segs=28, crease=80); anchor('light', 0, 0, -.73)
@asset('lantern_barn', 'lamp light farm garage camp still small', 'Kerosene barn lantern with wire bail.', floor=False)
def _():
    R = 'rusty'; lathe(R, fil([(0, 0), (.072, 0), (.075, .01), (.072, .04), (.05, .05), (.035, .06), (.032, .075), (.042, .08), (.042, .09)], .004, 3), segs=48); lathe('glass', catmull([(.040, .088), (.052, .11), (.056, .14), (.050, .18), (.040, .205)], 6), segs=40, crease=70); lathe(R, fil([(.044, .20), (.046, .215), (.03, .225), (.03, .25), (.04, .255), (.035, .275), (.02, .285), (0, .287)], .003, 3), segs=40); [tube(R, [(s * .035, 0, .27), (s * .085, 0, .265), (s * .092, 0, .20), (s * .090, 0, .08), (s * .078, 0, .03), (s * .06, 0, .02)], .008, 12, smooth=6) for s in (-1, 1)]; [tube('steel', [(s * .045 * 1.2, q * .02, .10), (s * .045 * 1.35, q * .02, .19)], .0014, 6) for s in (-1, 1) for q in (-1, 1)]
    with warp(lambda P: P * (1, .4, 1)): lathe('window_lit', catmull([(.004, .092), (.012, .105), (.008, .125), (.0005, .148)], 5), segs=16, crease=80)
    tube('steel', [(-.09, 0, .22), (-.10, -.04, .27), (-.06, -.09, .32), (0, -.105, .335), (.06, -.09, .32), (.10, -.04, .27), (.09, 0, .22)], .0022, 8, smooth=6); anchor('light', 0, 0, .13)
def pictureframe(n, w, m, style=0, mat_=.0):
    a = PRN[n]['aspect']; h = w / a; st = [[(0, 0), (0, .014), (.006, .022), (.018, .020), (.028, .010), (.034, .012), (.040, .006), (.042, 0)], [(0, 0), (0, .012), (.003, .014), (.018, .014), (.021, .010), (.021, .0)], [(0, 0), (0, .02), (.010, .036), (.025, .034), (.040, .018), (.055, .022), (.062, .014), (.075, .010), (.078, 0)]][style]; t = st[-1][0]; W, H = w + 2 * t + 2 * mat_, h + 2 * t + 2 * mat_
    with at(0, 0, -H / 2):
        frame(m, W, H, st, r=.0015, crease=35); box('cardgrey', (W - .02, .003, H - .02), (0, -.0015 + .001, .01), .0005); 
        if mat_: box('paper_white', (W - 2 * t + .004, .002, H - 2 * t + .004), (0, -.003, t - .002), .0004)
        pic(n, w, h, (0, -.0046, t + mat_)); surf('glass', lambda u, v: ((u - .5) * (W - 2 * t), 0 * u - .0058, t + v * (H - 2 * t)), 2, 2, 1, 1) if style == 1 else None
    if style == 2: [ball('gold', .02, (x * (W / 2 - .03), -.03, y * (H / 2 - .03)), 16, .8, 8) for x in (-1, 1) for y in (-1, 1)]; [tube(m, [(x * (W / 2 - .03) - x * t_ * .10 , -.034, y * (H / 2 - .03) + .008 * sin(t_ * 9)) for t_ in np.linspace(0, 1, 14)], .004, 8) for x in (-1, 1) for y in (-1, 1)]
for _n, _p, _w, _m, _s, _mt, _t in (('river', 'pic_river', .80, 'gold', 2, 0, 'mansion hotel bank'), ('plains', 'pic_plains', .62, 'gold', 0, 0, 'home hotel'), ('cabin', 'pic_cabin', .42, 'walnut', 0, 0, 'home farm'), ('sea', 'pic_sea', .70, 'walnut', 0, 0, 'office hotel bar'), ('photo_a', 'photo_cabin', .24, 'oak_black', 1, .04, 'home'), ('photo_b', 'photo_river', .22, 'oak', 1, .04, 'home office'), ('diploma', 'diploma', .34, 'oak_black', 1, .02, 'hospital drugstore law'), ('license', 'license', .24, 'oak_black', 1, .015, 'shop bar garage'), ('map', 'map', .84, 'oak', 1, 0, 'office law garage')):
    asset('picture_' + _n, 'picture wall ' + _t, 'Framed picture. Hangs: back at y=0, origin at its centre.', floor=False, col=False)(lambda p=_p, w=_w, m=_m, s=_s, mt=_mt: pictureframe(p, w, m, s, mt))
for _n, _p, _w, _t in (('wanted', 'wanted', .28, 'law bank bar'), ('calendar', 'calendar', .24, 'home shop garage'), ('eyechart', 'eyechart', .30, 'hospital'), ('poster_train', 'poster_train', .68, 'theatre'), ('poster_love', 'poster_love', .68, 'theatre'), ('poster_band', 'poster_band', .56, 'theatre bar barn'), ('tirechart', 'tirechart', .42, 'garage'), ('patent', 'patent', .36, 'garage mill mine')):
    def _pp(n=_p, w=_w):
        h = w / PRN[n]['aspect']; W = wob(.0025, .3, len(n)); f = lambda u, v: ((u - .5) * w, -.0015 - .012 * np.clip((np.abs(2 * u - 1) + (1 - v) * 1.0 - 1.55) / .45, 0, 1) ** 2, (v - .5) * h)
        surf('x', f, 16, 16, w, h, print_=('print', n)); surf('paper', lambda u, v: tuple(np.asarray(q) + (0, .0006, 0)[i] for i, q in enumerate(f(u, v))), 16, 16, w, h, flip=True); [rivet('steel', .004, (x * w * .46, -.0016, h / 2 - .012), (90, 0, 0), .5) for x in (-1, 1)]
    asset('paper_' + _n, 'picture wall paper ' + _t, 'Tacked-up sheet with a curled corner. Back at y=0, origin at its centre.', floor=False, col=False)(_pp)
def rug(n, w, h, fringe=True):
    W = wob(.006, .8, 3); f = lambda u, v: ((u - .5) * w, (v - .5) * h, .010 + .005 * np.sin(u * 5 + v * 3) * np.sin(v * 7) + .012 * np.exp(-((u - .97) ** 2 + (v - .03) ** 2) / .003)); surf('x', f, 90, 60, w, h, print_=('print', n)); surf('carpet', lambda u, v: tuple(np.asarray(q) - (0, 0, .009)[i] for i, q in enumerate(f(u, v))), 20, 20, w, h, flip=True)
    for s in (-1, 1): surf('carpet', lambda u, v: ((u - .5) * w, s * h / 2, .001 + v * .009), 40, 1, w, .01)
    if fringe: [tube('linen', [(s * w / 2, y, .008), (s * (w / 2 + .025), y + rnd(-.004, .004), .005), (s * (w / 2 + .05), y + rnd(-.01, .01), .003)], .0022, 5, caps=False) for s in (-1, 1) for y in np.linspace(-h / 2 + .005, h / 2 - .005, int(h / .012))]
asset('rug_oriental', 'rug home mansion hotel office', 'Worn wool rug 2.4 x 1.6 m with fringe.', col=False, views=((-.5, -1.2, 1.1),))(lambda: rug('rug', 2.4, 1.63))
@asset('rug_rag', 'rug home farm cabin', 'Braided oval rag rug, 1.5 m.', col=False, views=((-.5, -1.2, 1.1),))
def _():
    cs = ['wool_red', 'wool_brown', 'velvet_blue', 'linen', 'wool_green', 'wool_grey', 'gingham_blue']; k = 15
    for i in range(k):
        a, b = .10 + i * .0445 , .02 + i * .0325; a, b = .03 + .034 * i + .26, .015 + .034 * i; n = int(26 + i * 20); pts = [(np.sign(cos(t)) * .26 * min(1, abs(cos(t)) * 3) + b * cos(t), b * sin(t) * 1.0) for t in np.linspace(0, 2 * pi, 60, endpoint=False)]; P = np.array(pts + pts[:1]); L = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(P, axis=0), axis=1))]); m = max(24, int(L[-1] / .011)); s_ = np.linspace(0, L[-1], m, endpoint=False); X, Y = np.interp(s_, L, P[:, 0]), np.interp(s_, L, P[:, 1]); d = np.stack([np.gradient(X), np.gradient(Y)], 1); d /= np.maximum(np.linalg.norm(d, axis=1, keepdims=True), 1e-9)
        for q in range(3): ph = q * 2 * pi / 3; w = s_ / .032 * pi; w = w * round(L[-1] / .032 / 2) * 2 / (L[-1] / .032); off = .0095 * np.sin(w + ph); tube(cs[(i * 2 + q // 2) % 7], np.stack([X + d[:, 1] * off, Y - d[:, 0] * off, .009 + .0045 * np.sin(2 * w + 2 * ph)], 1), .0085, 7, closed=True, flat=.75)
@asset('curtains', 'curtain window home hotel', 'Pair of lace-lined curtains on a rod for a 1 m window. Origin at the rod centre on the wall.', floor=False, col=False, views=((-.5, -1.6, .1),))
def _():
    tube('brass_old', [(-.66, -.07, 0), (.66, -.07, 0)], .009, 14); [ball('brass_old', .02, (s * .68, -.07, 0), 20) for s in (-1, 1)]; [tube('brass_old', [(s * .56, 0, -.01), (s * .56, -.05, -.01), (s * .56, -.07, 0)], .006, 10) for s in (-1, 1)]; H = 1.62
    for s in (-1, 1):
        def f(u, v): g = np.exp(-((v - .62) / .16) ** 2); w = .44 * (1 - .50 * g); x = s * (.62 - .02 - u * w - .0 * g); a = .5 + .7 * v; return (x, -.07 - .022 * a * np.sin(u * 2 * pi * 8 + 1.2 * np.sin(v * 3)) - .02 * g, .015 - v * H + .02 * np.sin(u * pi) * v)
        surf('floral', f, 120, 60, .95, H, two=.0012); tube('brass_old', [(s * .60, -.0, -1.0), (s * .60, -.10, -1.0), (s * .50, -.125, -1.0), (s * .38, -.10, -1.0)], .005, 8, smooth=5)
    surf('sheet_white', lambda u, v: ((u - .5) * 1.16, -.055 - .010 * np.sin(u * 2 * pi * 15), .005 - v * .28 + .012 * np.sin(u * 2 * pi * 15)), 180, 8, 1.6, .28, two=.001)
@asset('trunk', 'trunk loot home hideout hotel', 'Steamer trunk with slats and brass corners; lid opens on clothes and money.', views=((-.7, -1.4, .6),))
def _():
    W, D, H = .92, .52, .40; P = 'leather_tan'; [box(P, (W, .016, H), (0, s * (D / 2 - .008), 0), .003, 'x') for s in (-1, 1)]; [box(P, (.016, D - .032, H), (s * (W / 2 - .008), 0, 0), .003, 'y') for s in (-1, 1)]; box('pine', (W - .03, D - .03, .012), (0, 0, .012), .001)
    def slats(z0, z1, lid=False):
        for x in (-.32, 0, .32): box('oak', (.05, .012, z1 - z0), (x, -D / 2 - .006, z0), .003, 'z'); box('oak', (.05, .012, z1 - z0), (x, D / 2 + .006, z0), .003, 'z')
        for sx in (-1, 1):
            for sy in (-1, 1): box('rusty', (.034, .003, z1 - z0), (sx * (W / 2 - .015), sy * (D / 2 + .0015), z0), .001, 'z'); box('rusty', (.003, .034, z1 - z0), (sx * (W / 2 + .0015), sy * (D / 2 - .015), z0), .001, 'z'); [rivet('brass_old', .004, (sx * (W / 2 - .015), sy * (D / 2 + .003), z), (-90 * sy, 0, 0)) for z in np.arange(z0 + .02, z1, .045)]
        [box('rusty', (W + .004, .003, .022), (0, sy * (D / 2 + .002), (z1 - .024 if not lid else z0 + .002)), .001, 'x') for sy in (-1, 1)]
    slats(0, H)
    for s in (-1, 1): bar('leather_brown', [(s * (W / 2 + .004), -.08, .26), (s * (W / 2 + .03), -.05, .275), (s * (W / 2 + .03), .05, .275), (s * (W / 2 + .004), .08, .26)], .032, .006, .002, up=(0, 0, 1), smooth=5)
    box('brass_old', (.10, .006, .10), (0, -D / 2 - .014, H - .10), .002); escutcheon('brass', (0, -D / 2 - .017, H - .05), .04)
    for i in range(6):
        with at(-.22 + (i % 2) * .40, .0, .20 + i // 2 * .045, rz=rnd(-4, 4)): cushion(['wool_brown', 'floral', 'linen', 'tweed', 'gingham_blue', 'sheet_white'][i], .36, .40, .045, puff=.008, b=.014, wr=.006, seed=i, step=.04)
    with at(.0, -.02, .335): bills(k=20)
    with at(.02, .06, .335, rz=30): bills(k=10)
    with node('lid', (0, D / 2, H)):
        L = .11; [box(P, (W, .016, L), (0, s * (D / 2 - .008), H + .002), .003, 'x') for s in (-1, 1)]; [box(P, (.016, D - .032, L), (s * (W / 2 - .008), 0, H + .002), .003, 'y') for s in (-1, 1)]; extrude(P, fil([(-D / 2, 0), (D / 2, 0), (D / 2, .012), (D / 4, .035), (0, .042), (-D / 4, .035), (-D / 2, .012)], .03, 5, True), W, 'x', (0, 0, H + L - .004), cb=.004); slats(H + .003, H + L + .008, True); [box('oak', (.05, D * .9, .012), (x, 0, H + L + .032), .003, 'y') for x in (-.32, 0, .32)]; box('brass_old', (.06, .008, .05), (0, -D / 2 - .016, H - .03), .002)
    col(W, D, H + .13); anchor('loot', 0, 0, .36)
@asset('sewing_machine', 'home shop tailor', 'Treadle sewing machine on iron legs with a dress in work.', views=((-.6, -1.4, .5),))
def _():
    I = 'pm_black'; box('oak', (.92, .42, .028), (0, 0, .73), .006, 'x', seg=3); [slab_drawer('oak', .19, .10, (s * .32, -.215, .62)) for s in (-1, 1)]; [box('oak', (.19, .34, .10), (s * .32, -.03, .625), .003) for s in (-1, 1)]; [knob('brass_old', .009, (s * .32, -.224, .67)) for s in (-1, 1)]
    for s in (-1, 1):
        x = s * .30; bar(I, [(x, -.20, 0), (x, -.15, .10), (x, -.02, .35), (x, -.15, .60), (x, -.18, .72)], .022, .018, .005, up=(1, 0, 0), smooth=6); bar(I, [(x, .20, 0), (x, .15, .10), (x, .02, .35), (x, .15, .60), (x, .18, .72)], .022, .018, .005, up=(1, 0, 0), smooth=6); bar(I, [(x, -.17, .06), (x, .17, .06)], .018, .014, .004, up=(1, 0, 0)); [tube(I, [(x, q * (.07 + .055 * cos(t) * (1 - t / 20)), zc + .055 * sin(t) * (1 - t / 20)) for t in np.linspace(0, 12, 40)], .005, 8) for q in (-1, 1) for zc in (.18, .54)]
    [tube(I, [(-.30, y, .08), (.30, y, .08)], .010, 12) for y in (.05,)]; tube(I, [(-.30, .06, .50), (.30, .06, .16)], .008, 10); tube(I, [(-.30, .06, .16), (.30, .06, .50)], .008, 10); box(I, (.30, .22, .012), (0, -.05, .085), .004, rot=(10, 0, 0)); [box(I, (.30, .008, .012), (0, -.13 + i * .03, .092 + i * .005), .002) for i in range(6)]; wheel(I, .15, (.235, .02, .28), (0, 90, 0), .010, 5, .02); tube('leather_brown', [(.245, .02 + .152 * cos(a), .28 + .152 * sin(a)) if a < pi else (.245, .02 - .152, .28) for a in np.linspace(0, pi, 14)] + [(.235, -.05, .70), (.225, .0, .86), (.235, .07, .70)], .003, 8, closed=True)
    box(I, (.36, .17, .035), (0, .02, .758), .006); extrude(I, fil([(.16, .79), (.16, 1.0), (.10, 1.05), (-.10, 1.03), (-.155, 1.02), (-.165, .92), (-.13, .92), (-.11, .97), (.07, .985), (.085, .94), (.085, .79)], .03, 6, True), .055, 'y', (0, .02, 0), cb=.012, crease=60); pic('d_piano', .15, .026, (0, -.0082, .995)); wheel('nickel', .055, (.185, .02, .985), (0, 90, 0), .007, 3, .016); tube('steel', [(-.148, .02, .93), (-.148, .02, .80)], .003, 8); box('steel', (.02, .03, .004), (-.148, .012, .797), .001); lathe('enam_red', [(.012, 0), (.016, .003), (.010, .01), (.010, .035), (.016, .042), (0, .043)], (.06, .02, 1.045), 20)
    surf('floral', lambda u, v: (-.42 + u * .42, -.19 + v * .36 + .02 * np.sin(u * 6), np.where(u < .12, .765 - (.12 - u) * 1.6, .7975 + .010 * np.sin(u * 17 + v * 5) * np.sin(v * 9)) + 0 * v), 50, 40, .5, .36, two=.0012)
@asset('suitcase', 'suitcase home hotel station hideout small', 'Leather suitcase with straps.', floor=False)
def _():
    m = 'leather_brown'; W, D, H = .62, .20, .42; box(m, (W, D, H), (0, 0, 0), .025, 'x', seg=5, step=.04); [box('leather_black', (W + .003, .004, .010), (0, s * .012, H - .02), .001) for s in ()]; tube('brass_old', [(x, 0.0 + y, z) for x, y, z in ((-W / 2 - .0015, 0, .03), (-W / 2 - .0015, 0, H - .03), (-W / 2 + .03, 0, H + .0015), (W / 2 - .03, 0, H + .0015), (W / 2 + .0015, 0, H - .03), (W / 2 + .0015, 0, .03))], .0035, 8)
    for x in (-.19, .19): bar('leather_ox', [(x, -D / 2 - .003, .01), (x, -D / 2 - .003, H - .03), (x, -D / 2 + .025, H + .003), (x, D / 2 - .025, H + .003), (x, D / 2 + .003, H - .03), (x, D / 2 + .003, .01)], .035, .004, .001, up=(1, 0, 0)) if 0 else (box('leather_ox', (.034, .005, H - .03), (x, -D / 2 - .002, .01), .0015, 'z'), box('leather_ox', (.034, D - .03, .005), (x, 0, H - .002), .0015, 'y'), frame('brass', .05, .042, [(0, 0), (0, .004), (.005, .005), (.007, 0)], (x, -D / 2 - .004, .24)))
    bar('leather_brown', [(-.07, 0, H), (-.06, 0, H + .028), (0, 0, H + .036), (.06, 0, H + .028), (.07, 0, H)], .022, .014, .005, up=(0, 1, 0), smooth=5); [box('brass', (.03, .03, .004), (s * .07, 0, H), .001) for s in (-1, 1)]; [box('brass_old', (.04, .008, .03), (s * .26, -D / 2 - .002, H - .06), .002) for s in (-1, 1)]; [ball('leather_ox', .034, (x * (W / 2 - .020), y * (D / 2 - .020), z), 16, 1, 8) for x in (-1, 1) for y in (-1, 1) for z in (.022, H - .022)]
