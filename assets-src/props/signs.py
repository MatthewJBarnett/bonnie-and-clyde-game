"""Road signs, billboards, shop signs. Invented names only."""
from plib import *
POST = M('wood', color=(.24, .16, .10), grey=.75); GALV = M('metal', color=(.40, .41, .41), spangle=1, tarnish=.5, rough=.4); STEEL = M('metal', color=(.30, .29, .28), tarnish=.7); BLK = (22, 21, 20); CREAM = (228, 219, 194)
def holes(a, W, H, z, n, y=-.02):   # bullet holes with chipped enamel
    for _ in range(n): x, q = a.u(-W * .4, W * .4), z + a.u(-H * .4, H * .4); a.lathe([(.004, .004), (.006, .0005), (.011, -.0002), (.013, .001)], 12, M('metal', color=(.12, .09, .07), tarnish=1.), loc=(x, y, q), rot=(pi / 2, 0, 0), cap=(False, False)); a.lathe([(0, .0012), (.0055, .0012)], 10, M('plain', color=(.005, .005, .005)), loc=(x, y, q), rot=(pi / 2, 0, 0), cap=(False, False))
def plate(a, pts, th, mat, z, src, y=-.075, emb=.006, bend=True):
    """Pressed steel sign: flat face, raised rim, slightly bent by weather or a passing truck."""
    pts = pts if sum(pts[i - 1][0] * q[1] - q[0] * pts[i - 1][1] for i, q in enumerate(pts)) < 0 else pts[::-1]; n = len(pts); c = V((sum(p[0] for p in pts) / n, sum(p[1] for p in pts) / n)); k0 = a.u(-.02, .02); vs = []; R = max((V(p) - c).length for p in pts)
    rows = ((0., 0.), (.55, 0), (.90, 0.), (.93, -emb), (.97, -emb), (1., 0.), (1., th), (.5, th))
    for q, d in rows:
        for p in pts: v = c + (V(p) - c) * q; b = (k0 * (v.x / R) ** 2 + .012 * (v.y / R > .55) * (v.x / R) * (v.y / R)) if bend else 0; vs.append((v.x, y + d + b, z + v.y))
    fs = [(j * n + i, j * n + (i + 1) % n, (j + 1) * n + (i + 1) % n, (j + 1) * n + i) for j in range(len(rows) - 1) for i in range(n)]; a.add([V(v) for v in vs], fs, mat, src=src, sharp=50); return a
def ngon(n, r, rot=0): return [(r * math.cos(2 * pi * i / n + rot), r * math.sin(2 * pi * i / n + rot)) for i in range(n)]
def dense(p, k=8): return [tuple(V(p[i]).lerp(V(p[(i + 1) % len(p)]), j / k)) for i in range(len(p)) for j in range(k)]
def road(name, pts, art, color, z=2.05, post='wood', nh=0, W=.6, H=.6, tags='sign road'):
    a = Asset(name, 2048, len(name)); r = a.r; a.target = 40000; p = M('paint', color=color, wear=.42, rough=.35, img=art.bpy(name)); pts = dense(pts, 6)
    if post == 'wood': a.cyl((0, 0, 0), (r.uniform(-.03, .03), 0, z + H * .42), .058, POST, r1=.05, seg=12, split=3)
    else: a.beam((0, 0, 0), (0, 0, z + H * .4), .05, .008, GALV); [a.beam((s * .025, 0, 0), (s * .03, -.02, z + H * .4), .026, .004, GALV) for s in (-1, 1)]
    y = -.066 if post == 'wood' else -.028; plate(a, pts, .0022, p, z, planar(-W / 2, z - H / 2, W / 2, z + H / 2), y=y)
    for q in (-.28, .28): a.bolt((0, y - .001, z + q * H), (0, -1, 0), .009, STEEL); a.cyl((0, y, z + q * H), (0, .07, z + q * H), .005, STEEL)
    holes(a, W * .8, H * .8, z, nh, y - .002); a.cull = False; a.finish(tags, 'pressed steel plate on a post', col=[((.16, .16, z + H / 2), (0, 0, (z + H / 2) / 2)), ((W, .06, H), (0, y, z))], views=(((-1.1, -2.6, 2.0), (0, 0, z), 45),))
def stop(): A = Art(1536, 1536); A.text('STOP', 768, 768, 430, 'gothic', BLK, w=1130); road('sign_stop', ngon(8, .325, pi / 8), A, (.62, .36, .02), nh=5, W=.6, H=.6)
def curve():
    A = Art(1536, 1536); A.text('SLOW', 768, 560, 260, 'gothic', BLK, w=760); A.text('CURVE', 768, 960, 220, 'gothic', BLK, w=760); road('sign_curve', ngon(4, .43, 0), A, (.62, .36, .02), nh=2, W=.86, H=.86)
def rr():
    A = Art(1536, 1536); d = A.d; d.line([(340, 340), (1196, 1196)], fill=BLK, width=120); d.line([(1196, 340), (340, 1196)], fill=BLK, width=120); A.text('R', 330, 768, 330, 'gothic', BLK); A.text('R', 1206, 768, 330, 'gothic', BLK); road('sign_railroad', ngon(24, .33, 0), A, (.62, .36, .02), nh=3, W=.66, H=.66)
def shield():
    A = Art(1536, 1536); A.text('TEXAS', 768, 380, 150, 'gothic', BLK, w=720); A.d.line([(260, 520), (1276, 520)], fill=BLK, width=26); A.text('80', 768, 900, 480, 'gothic', BLK, w=720); pts = [(-.27, .25), (-.12, .28), (0, .24), (.12, .28), (.27, .25), (.24, .12), (.27, -.02), (.22, -.16), (.10, -.25), (0, -.30), (-.10, -.25), (-.22, -.16), (-.27, -.02), (-.24, .12)][::-1]; road('sign_route', pts, A, (.62, .60, .53), nh=1, W=.62, H=.62)
def speed():
    A = Art(1200, 1536); A.text('SPEED', 600, 260, 190, 'gothic', BLK, w=800); A.text('LIMIT', 600, 560, 190, 'gothic', BLK, w=720); A.text('45', 600, 1080, 520, 'gothic', BLK, w=760); road('sign_speed', [(-.23, -.3), (.23, -.3), (.23, .3), (-.23, .3)], A, (.62, .60, .53), post='steel', nh=4, W=.46, H=.6)
def boardsign(name, rows, W, H, z, bg, fg, seed=5, nb=4, posts=2, wear=.36, arrow=False, tags='sign road wood', broken=False, extra=None):
    """Hand-lettered board sign: planks nailed to posts."""
    a = Asset(name, 2048, seed); r = a.r; a.target = 50000; A = Art(2048, int(2048 * H / W))
    for t, y, h, f, w in rows: A.text(t, A.w / 2, A.h * y, A.h * h, f, fg, w=A.w * w if w else None)
    extra and extra(A); p = M('wood', color=(.33, .23, .14), grey=.6, paint=bg, wear=wear, img=A.bpy(name)); bh = H / nb; src = planar(-W / 2, z - H / 2, W / 2, z + H / 2)
    xs = [0] if posts == 1 else [-W * .36, W * .36]; g = z + H / 2 + .06
    for i, x in enumerate(xs):
        if broken and i: a.chunk = 1; a.beam((x, .06, 0), (x, .06, .7), .09, .09, POST, jag=(0, .12)); a.chunk = 2; a.beam((x, .06, .74), (x, .06, g), .09, .09, POST, jag=(.12, 0))
        else: a.chunk = 0; a.beam((x, .06, -.0), (x + r.uniform(-.02, .02), .06, g + r.uniform(-.03, .03)), .09, .09, POST)
    for i in range(nb):
        zz = z - H / 2 + bh * (i + .5); x0, x1 = -W / 2 + r.uniform(0, .012), W / 2 - r.uniform(0, .012)
        if arrow and i in (0, nb - 1): x1 -= bh * .9
        if arrow and 0 < i < nb - 1: x1 += .02
        off = tuple(r.uniform(0, 30) for _ in range(3)); tilt = r.uniform(-.004, .004)
        if broken and i % 2 == 0: c = r.uniform(-.2, .3) * W; a.chunk = 0; a.beam((x0, -.002, zz), (c, -.002, zz), bh - .006, .021, p, pi / 2, src=src, jag=(0, .10), off=off); a.chunk = 3 + i // 2; a.beam((x1, -.002, zz), (c + .02, -.002, zz), bh - .006, .021, p, -pi / 2, src=src, jag=(0, .10), off=off)
        else: a.chunk = 2 if broken else 0; a.beam((x0, 0, zz - tilt), (x1, 0, zz + tilt), bh - r.uniform(.003, .008), .021, p, pi / 2, src=src)
        for x in xs: [a.cyl((x + r.uniform(-.01, .01), .0, zz + q * bh * .25), (x, -.0125, zz + q * bh * .25), .004, STEEL, seg=8) for q in (-1, 1)]
    a.finish(tags + (' broken' if broken else ' breakable'), 'hand painted boards', chunks=broken, col=[((W, .14, g), (0, .02, g / 2))] if not broken else None, views=((-.6, -1.6, .15),))
GRN = (.05, .13, .08); WHT = (.62, .59, .51)
def billboard(name='billboard', rows=None, seed=9):
    """Highway billboard 6 x 3 m on timber frame with paper sheets lifting at the seams."""
    a = Asset(name, 4096, seed); r = a.r; a.target = 90000; W, H, z = 6., 3., 2.9; A = Art(4096, 2048, (222, 206, 164)); d = A.d
    d.rectangle([0, 1420, 4096, 2048], fill=(150, 44, 26)); d.polygon([(0, 1420), (900, 1180), (1700, 1330), (2600, 1130), (3400, 1300), (4096, 1200), (4096, 1424), (0, 1424)], fill=(176, 122, 66)); d.ellipse([2850, 180, 3750, 1080], fill=(214, 120, 40)); A.text('RED RIVER', 1500, 440, 330, 'slab', (150, 44, 26), w=2200, shadow=((60, 34, 24), 16)); A.text('COFFEE', 1500, 900, 360, 'slab', (60, 34, 24), w=2000); A.text('"Good from the first cup"', 2048, 1640, 150, 'italic', (238, 226, 190), w=2900); A.text('ROASTED IN DALLAS', 2048, 1880, 84, 'gothic', (238, 226, 190), w=1700)
    for i, (x, y) in enumerate(((3300, 760),)):   # cup
        d.polygon([(x - 330, y - 180), (x + 330, y - 180), (x + 240, y + 260), (x - 240, y + 260)], fill=(240, 236, 224)); d.ellipse([x - 330, y - 250, x + 330, y - 110], fill=(252, 249, 240)); d.ellipse([x - 280, y - 226, x + 280, y - 132], fill=(58, 30, 18)); d.arc([x + 230, y - 120, x + 470, y + 130], -90, 110, fill=(240, 236, 224), width=52); d.ellipse([x - 440, y + 220, x + 440, y + 340], fill=(232, 226, 210))
    im = A.bpy(name); pap = M('plain', color=(.60, .52, .36), color2=(.42, .35, .22), rough=.85, img=im, scale=3.); wd = M('wood', color=(.33, .23, .14), grey=.8); src = planar(-W / 2, z - H / 2, W / 2, z + H / 2)
    for i in range(14): zz = z - H / 2 + (i + .5) * H / 14; a.beam((-W / 2 - .02, .02, zz), (W / 2 + .02, .02, zz), H / 14 - .005, .022, wd, pi / 2)
    for i in range(4):
        for j in range(2):
            x0, x1 = -W / 2 + i * W / 4, -W / 2 + (i + 1) * W / 4 + .02; z0, z1 = z - H / 2 + j * H / 2, z - H / 2 + (j + 1) * H / 2 + (.02 if j == 0 else 0); q = r.uniform(.0, .10) * (r.random() < .5); s0 = r.uniform(0, 90)
            a.grid(lambda u, v: (x0 + (x1 - x0) * u, .006 - .003 * (i % 2) - .002 * j - .004 * mnoise.noise(V((u * 4 + s0, v * 4, 0))) - q * max(0, u + v - 1.72) ** 1.5 * 6, z0 + (z1 - z0) * v), 22, 22, pap, src=src)
    for x0, x1, zz, w in ((-W / 2 - .12, W / 2 + .12, z - H / 2 - .07, .14), (-W / 2 - .12, W / 2 + .12, z + H / 2 + .07, .14)): a.beam((x0, -.02, zz), (x1, -.02, zz), w, .06, M('wood', color=(.3, .2, .12), grey=.5, paint=GRN, wear=.6), pi / 2)
    for s in (-1, 1): a.beam((s * (W / 2 + .06), -.02, z - H / 2), (s * (W / 2 + .06), -.02, z + H / 2), .12, .06, M('wood', color=(.3, .2, .12), grey=.5, paint=GRN, wear=.6), pi / 2)
    for x in (-2.5, -.85, .85, 2.5): a.beam((x, .13, 0), (x, .13, z + H / 2), .16, .16, POST); a.beam((x, 1.75, 0), (x, .2, z + .6), .13, .13, POST); a.beam((x, 1.1, 1.15), (x, .15, 1.15), .11, .05, POST)
    for zz in (z - 1.1, z, z + 1.1): a.beam((-W / 2, .22, zz), (W / 2, .22, zz), .13, .045, POST, pi / 2)
    for i in range(24): x = -W / 2 + (i + .5) * W / 24; a.beam((x, .06, .35), (x, .06, z - H / 2 - .1), .055, .018, M('wood', color=(.3, .2, .12), grey=.5, paint=GRN, wear=.8), 0) if r.random() > .1 else None
    a.cull = False; a.finish('sign road billboard large', 'six metre painted billboard with pasted sheets', col=[((W + .3, .3, z + H / 2), (0, .05, (z + H / 2) / 2))], views=((-.6, -1.6, .1),))
def shopsign(name='shop_sign_hanging'):
    a = Asset(name, 2048, 7); a.target = 40000; A = Art(1536, 1024); c = (226, 196, 120); A.d.rectangle([60, 60, 1476, 964], outline=c, width=22); A.text('DRUGS', 768, 400, 300, 'slab', c, w=1120, shadow=((10, 10, 10), 14)); A.text('SODA  CIGARS', 768, 760, 120, 'gothic', c, w=1100); p = M('paint', color=(.03, .07, .055), wear=.4, rough=.36, img=A.bpy(name)); ir = M('paint', color=(.02, .02, .02), wear=.45); W, H, z, y = 1.05, .7, -.62, -.72
    a.push((0, 0, 0), (0, 0, 0)); a.box((.045, W, H), (0, y, z), mat=p, src=planar(y - W / 2, z - H / 2, y + W / 2, z + H / 2, axis='y', back=False)); 
    a.box((.06, W + .03, .035), (0, y, z + H / 2), mat=ir); a.box((.06, W + .03, .035), (0, y, z - H / 2), mat=ir); a.tube([(0, .0, 0), (0, -.5, .0), (0, -1.3, 0), (0, -1.38, .05), (0, -1.36, .11), (0, -1.3, .1)], .016, ir, 7); a.tube([(0, 0, .42), (0, -.3, .36), (0, -.72, .18), (0, -1.05, .02)], .011, ir, 7); a.tube([(0, -.05, .05), (0, -.18, .2), (0, -.36, .2), (0, -.4, .08), (0, -.3, .04), (0, -.24, .1)], .008, ir, 6); a.box((.10, .012, .62), (0, -.006, .2), mat=ir); [a.bolt((x, -.012, q), (0, -1, 0), .011, STEEL) for x in (-.03, .03) for q in (-.06, .46)]
    for q in (-.36, .36):
        for i in range(5): t = i * .042; a.tube([(.010 * math.cos(b) * (i % 2 == 0), y + q + .010 * math.cos(b) * (i % 2), -.03 - t + .018 * math.sin(b)) for b in [2 * pi * j / 10 for j in range(10)]], .0032, STEEL, 4, closed=True)
    a.pop(); a.finish('sign shop street', 'double sided hanging sign; origin at the wall, sticks out along -Y, letters face +X and -X', floor=False, col=[((.08, 1.1, .75), (0, y, z))], views=((1.6, -.8, .1),))
def aboard(name='sandwich_board'):
    a = Asset(name, 2048, 17); a.target = 30000; A = Art(1024, 1536, None); A.text('PLATE', 512, 330, 200, 'slab', CREAM, w=760); A.text('LUNCH', 512, 640, 200, 'slab', CREAM, w=760); A.text('25', 460, 1010, 290, 'serif', (214, 160, 60)); A.text('c', 690, 960, 130, 'serif', (214, 160, 60)); A.text('PIE & COFFEE 10c', 512, 1300, 74, 'italic', CREAM, w=720); p = M('wood', color=(.3, .2, .12), grey=.3, paint=(.035, .04, .038), wear=.35, img=A.bpy(name)); fr = M('wood', color=(.32, .20, .10), grey=.4); H = 1.05; W = .62
    for s in (-1, 1):
        a.push((0, s * -.0, H), (s * .2, 0, 0)); sg = -s; z = -H / 2; a.box((W - .06, .012, H - .1), (0, 0, z), mat=p, src=planar(-W / 2 + .03, .05, W / 2 - .03, H - .05, back=True)); [a.box((.045, .026, H), (x, 0, z), mat=fr) for x in (-W / 2 + .02, W / 2 - .02)]; [a.box((W - .08, .026, .05), (0, 0, q), mat=fr) for q in (-.03, -H + .12)]; a.pop()
    [a.tube([(x, -.13, .4), (x, 0, .36), (x, .13, .4)], .003, STEEL, 4) for x in (-.27, .27)]; [a.box((.08, .05, .04), (x, 0, H), mat=STEEL) for x in (-.2, .2)]; a.finish('sign shop street breakable', 'folding cafe board', views=((-.8, -1.5, .4),))
run(dict(sign_stop=stop, sign_curve=curve, sign_railroad=rr, sign_route=shield, sign_speed=speed,
    sign_dallas=lambda: boardsign('sign_dallas', [('DALLAS', .34, .30, 'slab', .72), ('CITY LIMIT', .68, .13, 'gothic', .62), ('POP. 260,475', .87, .09, 'gothic', .42)], 1.7, .95, 1.75, WHT, BLK), sign_joplin=lambda: boardsign('sign_joplin', [('JOPLIN', .38, .32, 'slab', .72), ('ZINC & LEAD', .74, .14, 'gothic', .62)], 1.6, .8, 1.7, GRN, CREAM, 6), sign_gibsland=lambda: boardsign('sign_gibsland', [('GIBSLAND', .40, .30, 'slab', .80), ('BIENVILLE PARISH', .76, .11, 'gothic', .66)], 1.6, .75, 1.65, WHT, BLK, 7), sign_boise=lambda: boardsign('sign_boise_city', [('BOISE CITY', .36, .26, 'slab', .84), ('WHEAT IS KING', .72, .12, 'italic', .60)], 1.8, .85, 1.7, WHT, BLK, 8, wear=.62),
    sign_board_broken=lambda: boardsign('sign_board_broken', [('DALLAS', .34, .30, 'slab', .72), ('CITY LIMIT', .68, .13, 'gothic', .62), ('POP. 260,475', .87, .09, 'gothic', .42)], 1.7, .95, 1.75, WHT, BLK, broken=True), sign_arrow_red_river=lambda: boardsign('sign_arrow', [('RED RIVER 2', .5, .42, 'gothic', .76)], 1.35, .34, 1.8, WHT, BLK, 9, nb=2, posts=1), sign_forsale=lambda: boardsign('sign_foreclosure', [('FARM SALE', .24, .19, 'slab', .84), ('FORECLOSED BY ORDER OF', .48, .075, 'gothic', .80), ('CIMARRON STATE BANK', .63, .085, 'slab', .84), ('SATURDAY 10 A.M.', .85, .11, 'gothic', .72)], 1.1, .85, 1.35, WHT, BLK, 10, wear=.5), sign_fruit=lambda: boardsign('sign_produce', [('PEACHES', .26, .24, 'slab', .84), ('MELONS', .56, .22, 'slab', .74), ('FRESH EGGS 13c', .85, .14, 'gothic', .80)], .95, .8, 1.1, (.55, .50, .36), (150, 30, 20), 11, nb=3),
    billboard=billboard, shop_sign_hanging=shopsign, sandwich_board=aboard))
