"""Crates, barrels, drums, milk cans."""
from plib import *
WOOD = M('wood', color=(.33, .21, .11), grey=.45); NAIL = M('metal', color=(.12, .10, .09), tarnish=.95, rough=.6); PINE = M('wood', color=(.42, .29, .16), grey=.25)

def crate(name, L, W, H, brand, broken=False, seed=3):
    a = Asset(name, 2048, seed); r = a.r; t = .018; art = Art(2048, 1024)
    art.text(brand[0], 1024, 320, 248, 'slab', (24, 14, 10), w=1760); art.text(brand[1], 1024, 680, 136, 'stencil', (24, 14, 10), w=1320); art.text(brand[2], 1024, 888, 80, 'stencil', (24, 14, 10))
    img = art.bpy(name); wd = M('wood', color=(.42, .29, .16), grey=.25, img=img); z0 = .02
    src = planar(-L * .42, z0 + H * .28, L * .42, z0 + H * .28 + L * .42, back=True)
    def board(p, q, w, th, mat, roll=0, brk=0, ch=None, **k):
        """One board, or two splintered halves when brk>0."""
        if not broken or not brk: a.chunk = ch; a.beam(p, q, w, th, mat, roll, **k); return
        P, Q = V(p), V(q); c = P.lerp(Q, brk); off = tuple(r.uniform(0, 30) for _ in range(3)); a.chunk = ch[0]; a.beam(P, c, w, th, mat, roll, jag=(0, .05), off=off, **k); a.chunk = ch[1]; a.beam(Q, c + (Q - P).normalized() * .012, w, th, mat, roll + pi, jag=(0, .05), **k)
    n = 4; bw = H / n
    for side in (-1, 1):                                     # long sides
        for i in range(n):
            y = side * (W / 2 - t / 2); z = z0 + bw * (i + .5); cs = (0, 1) if side < 0 else (2, 3)
            board((-L / 2, y, z), (L / 2, y, z), bw - r.uniform(.003, .009), t, wd, pi / 2 * side * -1, r.uniform(.3, .7) if broken else 0, cs, src=src)
    m = max(3, round(W / .11)); sw = W / m
    for zz, ch in ((z0 + t / 2, 6), (z0 + H + t / 2, 5)):       # bottom and lid
        for i in range(m): y = -W / 2 + sw * (i + .5); board((-L / 2, y, zz), (L / 2, y, zz), sw - r.uniform(.003, .008), t, PINE, 0, r.uniform(.35, .65) if ch == 5 and i % 2 == 0 else 0, (5, 7) if ch == 5 and i % 2 == 0 else (ch if not broken else ch))
    for sx in (-1, 1):                                       # ends with battens
        ch = 4 if sx < 0 else 3
        for i in range(n): z = z0 + bw * (i + .5); a.chunk = ch; a.beam((sx * (L / 2 - t / 2), -W / 2 + t, z), (sx * (L / 2 - t / 2), W / 2 - t, z), bw - .005, t, PINE, pi / 2)
        for sy in (-1, 1): a.chunk = ch if sy > 0 or sx < 0 else 1; a.beam((sx * (L / 2 + t / 2), sy * (W / 2 - .032), z0), (sx * (L / 2 + t / 2), sy * (W / 2 - .032), z0 + H), .062, t, WOOD, pi / 2)
        a.chunk = ch; a.beam((sx * (L / 2 + t / 2), -W / 2 + .066, z0 + H * .5), (sx * (L / 2 + t / 2), W / 2 - .066, z0 + H * .5), .055, t, WOOD, pi / 2)
    st = M('metal', color=(.30, .29, .28), tarnish=.75)
    for sx in (-1, 1):                                       # nails, two per board end, slightly proud or sunk
        for sy in (-1, 1):
            for i in range(n):
                for q in (.28, .72):
                    x = sx * (L / 2 - .012 + r.uniform(-.003, .003)); a.chunk = (0 if sx < 0 else 1) if sy < 0 else (2 if sx < 0 else 3); a.cyl((x, sy * (W / 2 - .002), z0 + bw * (i + q)), (x, sy * (W / 2 + r.uniform(.0004, .0016)), z0 + bw * (i + q)), .0031, NAIL, seg=8)
                    a.chunk = 4 if sx < 0 else 3; a.cyl((sx * (L / 2 + t - .002), sy * (W / 2 - .032 + (q - .5) * .05), z0 + bw * (i + .5)), (sx * (L / 2 + t + r.uniform(.0004, .0014)), sy * (W / 2 - .032 + (q - .5) * .05), z0 + bw * (i + .5)), .0031, NAIL, seg=8)
        for i in range(m):
            for q in (.3, .7): a.chunk = 5 if not (i % 2 == 0) or sx < 0 else 7; a.cyl((sx * (L / 2 - .01), -W / 2 + sw * (i + q), z0 + H + t - .002), (sx * (L / 2 - .01), -W / 2 + sw * (i + q), z0 + H + t + .001), .0031, NAIL, seg=8)
    if not broken:
        for sx in (-.78, .78):
            for sy in (-1, 1): a.box((.022, .0016, H + .02), (sx * L / 2, sy * (W / 2 + .001), z0 + H / 2 + .008), (0, 0, 0), st)
            a.box((.022, W + .004, .0016), (sx * L / 2, 0, z0 + H + t + .001), (0, 0, 0), st)
        for sy in (-1, 1): a.beam((-L / 2 + .01, sy * (W / 2 - .05), .01), (L / 2 - .01, sy * (W / 2 - .05), .01), .06, .02, WOOD)
    a.finish('container wood breakable' + (' broken' if broken else ''), 'nailed pine shipping crate' + (', 8 splintered pieces' if broken else ''), chunks=broken)

def barrel(name, broken=False):
    a = Asset(name, 2048, 5); r = a.r; H, R0, R1, t, N = .88, .245, .305, .022, 18
    oak = M('wood', color=(.30, .175, .085), grey=.35, crack=.7); iron = M('metal', color=(.20, .19, .185), tarnish=.72, rough=.5)
    rad = lambda x: R0 + (R1 - R0) * (1 - (2 * x / H) ** 2)
    for i in range(N):
        an = 2 * pi * i / N; W = 2 * math.tan(pi / N) * R1
        def bend(x, y, z, an=an): q = rad(max(-H / 2, min(H / 2, x))) + z; ang = an + y / R1; return ((q - .0) * math.cos(ang) + 0, q * math.sin(ang), x + H / 2)
        k = dict(bend=bend, wf=lambda x: 1 - .006, sharp=30, w=1.)
        # the wf keeps staves tight: y maps to an angle, so width follows the radius by itself
        if broken:
            c = i * 5 // N; cut = r.uniform(-.16, .2); up = 5 if i % 5 else 6; j = .07
            a.chunk = c; a.plank(H, W, t, oak, x1=cut, n=3, jag=(0, j), **k); a.chunk = up if i < N * .6 else 7; a.plank(H, W, t, oak, x0=cut + .015, n=3, jag=(j, 0), **k)
        else: a.plank(H, W, t, oak, n=6, **k)
    a.chunk = 4
    hoops = [(.035, .042), (.20, .04), (.31, .036), (.57, .036), (.68, .04), (.845, .042)]
    for k, (z, w) in enumerate(hoops):
        f = lambda zz: rad(zz - H / 2) + t / 2 + .0012; a.chunk = 7 if k > 3 else 4 if k % 2 else 2; e = f(z + w / 2) - f(z - w / 2)
        a.lathe([(f(z - w / 2), z - w / 2), (f(z - w / 2) + .003, z - w / 2), (f(z + w / 2) + .003, z + w / 2), (f(z + w / 2), z + w / 2)], 24, iron, cap=(False, False)); a.bolt((f(z) + .002, 0, z), (1, 0, 0), .008, iron)
    for zz, sg in ((.05, 1), (H - .05, 1)):
        R = rad(zz - H / 2) - t / 2 + .003; m = 5
        for i in range(m):
            x0, x1 = -R + 2 * R * i / m, -R + 2 * R * (i + 1) / m - .002; pts = []
            xs = [x0 + (x1 - x0) * q / 3 for q in range(4)]; pts = [(x, -math.sqrt(max(0, R * R - x * x))) for x in xs] + [(x, math.sqrt(max(0, R * R - x * x))) for x in reversed(xs)]
            pts = [p for q, p in enumerate(pts) if q == 0 or (V(p) - V(pts[q - 1])).length > 1e-4]
            if (V(pts[0]) - V(pts[-1])).length < 1e-4: pts.pop()
            a.chunk = 3 if zz < .4 else 6; a.prism(pts, .02, oak, (0, 0, zz), (-pi / 2, 0, 0) if 0 else (pi / 2, 0, 0), tco=(2, 0, 1))
    a.chunk = 4; a.cyl((R1 + .008, 0, H / 2), (R1 + .024, 0, H / 2), .024, M('wood', color=(.4, .28, .16), grey=.1), seg=8)
    a.finish('container wood breakable' + (' broken' if broken else ''), 'coopered oak barrel, 50 gallon' + (', 8 pieces' if broken else ''), chunks=broken, views=((-.8, -1.5, .9),))

def drum(name='oil_drum'):
    a = Asset(name, 2048, 7); art = Art(512, 512); c = (205, 190, 150)
    art.text('LONE MESA', 256, 120, 60, 'sans', c, w=430); art.text('MOTOR OIL', 256, 215, 44, 'gothic', c, w=330); art.d.line([(60, 262), (452, 262)], fill=c, width=6); art.text('55 GALS.', 256, 310, 32, 'stencil', c); art.text('SAE 30', 256, 365, 32, 'stencil', c)
    p = M('paint', color=(.028, .062, .05), wear=.62, rough=.45, img=art.bpy('drum')); H, R = .88, .292; pr = [(0, .012), (R - .012, .012), (R - .008, 0), (R + .004, 0), (R + .005, .014), (R, .02)]
    def hoop(z): return [(R, z - .022), (R + .012, z - .009), (R + .012, z + .009), (R, z + .022)]
    pr += hoop(.30) + hoop(.58) + [(R, H - .02), (R + .005, H - .014), (R + .004, H), (R - .008, H), (R - .012, H - .014), (0, H - .012)]
    a.lathe(pr, 28, p, src=planar(-.26, .19, .26, .71), sharp=40); a.cyl((.2, 0, H - .013), (.2, 0, H + .004), .033, p, seg=10, cap=(False, True)); a.cyl((-.19, .06, H - .013), (-.19, .06, H + .001), .02, p, seg=8, cap=(False, True))
    a.box((.045, .008, .008), (.2, 0, H + .006), (0, 0, .5), p); a.finish('container metal oil flammable', '55 gallon steel drum with rolled hoops and bungs', views=((-.5, -1.5, .7),))

def milk(name='milk_can'):
    a = Asset(name, 2048, 9); g = M('metal', color=(.40, .41, .41), spangle=1, tarnish=.42, rough=.36)
    b = [(0, .012), (.142, .012), (.146, 0), (.156, 0), (.158, .03), (.155, .034), (.156, .395), (.160, .40), (.160, .412), (.150, .425), (.125, .47), (.098, .505), (.092, .515), (.092, .548), (.099, .553), (.099, .558)]
    a.lathe(b, 24, g, cap=(False, False)); a.lathe([(.088, .54), (.1, .56), (.118, .575), (.122, .582), (.116, .586), (.085, .578), (.06, .592), (0, .594)], 24, g, cap=(False, False)); a.lathe([(.016, .59), (.014, .606), (.026, .614), (.024, .626), (0, .63)], 10, g, cap=(False, False), lod=1)
    for s in (-1, 1): a.tube([(s * x, 0, z) for x, z in ((.118, .478), (.15, .505), (.185, .512), (.196, .488), (.19, .455), (.168, .425), (.153, .405))], .0085, g, 7); a.box((.006, .05, .035), (s * .155, 0, .405), (0, 0, 0), g)
    a.finish('container metal farm', 'ten gallon tinned milk can with lid', views=((-.7, -1.5, .6),))

def milkgroup(): pass

run(dict(crate=lambda: crate('crate', .72, .46, .42, ('BRAZOS PEACHES', 'PRODUCE OF TEXAS', 'NET 60 LBS')), crate_broken=lambda: crate('crate_broken', .72, .46, .42, ('BRAZOS PEACHES', 'PRODUCE OF TEXAS', 'NET 60 LBS'), True),
    crate_small=lambda: crate('crate_small', .50, .32, .24, ('PRAIRIE SODA', '24 BOTTLES', 'HANDLE WITH CARE'), seed=8), crate_large=lambda: crate('crate_large', 1.10, .80, .78, ('HARGROVE TOOL CO.', 'THIS SIDE UP', 'DALLAS, TEX.'), seed=12), crate_large_broken=lambda: crate('crate_large_broken', 1.10, .80, .78, ('HARGROVE TOOL CO.', 'THIS SIDE UP', 'DALLAS, TEX.'), True, seed=12),
    barrel=lambda: barrel('barrel'), barrel_broken=lambda: barrel('barrel_broken', True), oil_drum=drum, milk_can=milk))
