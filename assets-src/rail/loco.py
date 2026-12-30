"""Light Pacific 4-6-2 with Walschaerts gear, and its tender. Origin at top of rail. Working nodes; the motion formula is in the catalog notes."""
from parts import *
define('engine', tex.steel, color=(.135, .135, .14), rust=.07, dust=.35, rough=.40, seed=101, S=2.2)
define('smokebox', tex.steel, color=(.225, .225, .23), rust=.16, dust=.55, rough=.72, seed=103, S=2.)
define('rod', tex.bare, color=(.52, .51, .49), rough=.30, seed=105)
define('brass', tex.bare, color=(.62, .47, .22), rough=.30, seed=107, chip=(.5, .36, .14))
define('backhead', tex.steel, color=(.17, .165, .16), rust=.14, dust=.3, rough=.55, seed=109)
define('cabgreen', tex.boards, k=10, S=1.2, paint=(.30, .36, .27), peel=.12, seed=111, gap=.003)
define('coal', tex.gravel, cells=16, S=1.1, tone=(.10, .10, .105), seed=113, chip=(.1, .1, .1))
define('dial', 'const', color=(.82, .80, .72), rough=.4)
define('fire', 'const', color=(.9, .3, .05), rough=.9, emit=(1, .32, .05, 4.))
EN = 'engine'; CR = .33; DR = .93; DY = (-1.75, .23, 2.21); CX = 1.06; CZ = .93; ROD = 3.18; BZ = 2.78
def pin(side, th=0.): a = th + (0 if side > 0 else pi / 2); return -math.cos(a) * CR, math.sin(a) * CR   # y, z from the axle
def driver(b, y, i):
    b.node(f'driver_{i}', (0, y, DR)); R = DR
    for s in (-1, 1):
        ax = X * s; x = s * (G - .037); py, pz = pin(s); an = math.atan2(pz, py)
        b.mat('rod').lathe([(R - .075, .0), (R + .03, .0), (R + .032, .014), (R + .02, .03), (R + .002, .042), (R, .135), (R - .012, .142), (R - .075, .142)], (x, y, DR), ax, seg=36)
        b.mat(EN).lathe([(R - .075, .142), (R - .135, .15), (R - .135, -.005), (R - .075, .0)], (x, y, DR), ax, seg=36); b.lathe([(.0, .175), (.10, .175), (.105, .165), (.185, .16), (.20, .14), (.20, -.02), (.12, -.03)][::-1], (x, y, DR), ax, seg=14)
        n = 15
        for k in range(n):
            t = an + pi / n + 2 * pi * k / n; d = V((0, math.cos(t), math.sin(t))); p = V((x + s * .07, y, DR)); u = V((0, -d.z, d.y)); r0, r1 = .19, R - .125
            vs = []; m = 10
            for r, w, h in ((r0, .052, .05), (r0 + .06, .04, .042), ((r0 + r1) / 2, .032, .036), (r1 - .06, .034, .04), (r1, .05, .05)):
                for j in range(m): q = 2 * pi * j / m; vs.append(p + d * r + u * w * math.cos(q) + X * s * h * math.sin(q))
            fs = [(a * m + j, a * m + (j + 1) % m, (a + 1) * m + (j + 1) % m, (a + 1) * m + j) for a in range(4) for j in range(m)]
            if s < 0: fs = [f[::-1] for f in fs]
            b.add(vs, fs, [[(0, 0), (0, .05), (.2, .05), (.2, 0)]] * len(fs))
        big = i == 2; o = V((x, y, DR)); u, v = V((0, math.cos(an), math.sin(an))), V((0, -math.sin(an), math.cos(an)))   # crank boss and counterweight
        web = [(math.cos(t) * .16, math.sin(t) * .16) for t in [pi / 2 + pi * k / 10 for k in range(11)]] + [(CR + math.cos(t) * .125, math.sin(t) * .125) for t in [-pi / 2 + pi * k / 10 for k in range(11)]]
        b.prism(web, o + X * s * .10, u, v, .13); r0, r1 = R - .15, R - (.62 if big else .50); a0 = 1.02 if big else .72; arc = [(-math.cos(a0 * (1 - 2 * k / 18)) * r0, -math.sin(a0 * (1 - 2 * k / 18)) * r0) for k in range(19)]; ch = [(-r1 * .94, r0 * math.sin(a0) * .62), (-r1 * .82, 0), (-r1 * .94, -r0 * math.sin(a0) * .62)]
        b.prism(arc + ch[::-1], o + X * s * .085, u, v, .13); c = o + u * CR; b.mat('rod').cyl(c + X * s * .16, c + X * s * (.43 if big else .30), .062, seg=12)
        for k in range(8): t = 2 * pi * k / 8; b.mat(EN).bolt(o + X * s * .16 + V((0, math.cos(t), math.sin(t))) * .145, X * s, .012, .014)
        if big:  # eccentric crank trailing the pin
            e = V((0, y, DR)) + V((x + s * .46, *[a + b_ for a, b_ in zip(pin(s), (0, 0))])); q = ecc(s); b.mat('rod').beam(e, (e.x, y + q[0], DR + q[1]), .09, .045, up=X); b.cyl((e.x - s * .02, y + q[0], DR + q[1]), (e.x + s * .09, y + q[0], DR + q[1]), .04, seg=10)
    b.mat('rod').cyl((-.74, y, DR), (.74, y, DR), .115, seg=12)
def ecc(s, th=0.): a = th + (0 if s > 0 else pi / 2) + pi / 2; return -math.cos(a) * .15, math.sin(a) * .15
def eye(b, c, R, r, t, s): b.lathe([(r, -t / 2), (R - .006, -t / 2), (R, -t / 2 + .006), (R, t / 2 - .006), (R - .006, t / 2), (r, t / 2)], c, X * s, seg=12); b.mat('brass').lathe([(r * .55, -t / 2 - .004), (r + .004, -t / 2 - .004), (r + .004, t / 2 + .004), (r * .55, t / 2 + .004)], c, X * s, seg=10); b.mat('rod').cyl(V(c) + X * s * (t / 2), V(c) + X * s * (t / 2 + .03), r * .6, seg=6)
def ibar(b, p, q, h0, h1, t, s):
    """Fluted rod: deep web with raised flanges."""
    p, q = V(p), V(q); d = (q - p).normalized(); u = X.cross(d).normalized(); u = u if u.z > 0 else -u; pts = lambda k: [(0, -h0 / 2 * k), ((q - p).length, -h1 / 2 * k), ((q - p).length, h1 / 2 * k), (0, h0 / 2 * k)]
    b.prism(pts(1), (p + q) / 2 * 0 + p, d, u, t * .45)
    for k in (-1, 1): b.beam(p + u * k * (h0 / 2 - .012), q + u * k * (h1 / 2 - .012), t, .024, up=u)
def rods(b, s):
    L = 'r' if s > 0 else 'l'; py, pz = pin(s); x = s * .955; c = [V((x, y + py, DR + pz)) for y in DY]; b.node(f'side_rod_{L}', c[1]).mat('rod')
    for i, p in enumerate(c): eye(b, p, .125 if i == 1 else .105, .062, .085, s); b.mat('engine').cyl(p + V((0, 0, .1)), p + V((0, 0, .16)), .025, seg=8); b.mat('rod')
    for i in (0, 1): ibar(b, c[i] + Y * .11, c[i + 1] - Y * .11, .105, .105, .05, s)
    p = V((s * 1.075, DY[1] + py, DR + pz)); cy = DY[1] + py - math.sqrt(ROD ** 2 - pz ** 2); h = V((s * 1.075, cy, CZ)); b.node(f'main_rod_{L}', p).mat('rod'); eye(b, p, .15, .07, .10, s); d = (h - p).normalized(); ibar(b, p + d * .14, h - d * .09, .17, .11, .06, s); eye(b, h, .09, .045, .075, s)
    b.prism([(-.06, -.12), (.2, -.12), (.2, .12), (-.06, .12)], p + d * .0, d, X.cross(d), .07); b.cyl(p + V((0, 0, .14)), p + V((0, 0, .22)), .03, seg=8)
    b.node(f'crosshead_{L}', h); hx = s * CX; b.box((hx + s * .07, h.y, CZ), (.05, .30, .30), ch=.02); b.box((hx - s * .06, h.y, CZ), (.05, .30, .30), ch=.02)
    for q in (-1, 1): b.box((hx, h.y, CZ + q * .185), (.21, .46, .075), ch=.02); b.mat('brass').box((hx, h.y, CZ + q * .228), (.20, .45, .014)); b.mat('rod')
    b.cyl((hx, h.y - .10, CZ), (hx, h.y - .28, CZ), .075, seg=12); b.cyl((hx, h.y - .2, CZ), (hx, h.y - 1.05, CZ), .046, seg=12); b.cyl((hx - s * .1, h.y, CZ), (hx + s * .12, h.y, CZ), .05, seg=10); b.beam((hx + s * .11, h.y, CZ - .02), (hx + s * .11, h.y - .06, CZ - .36), .07, .03, up=X)
    # Walschaerts: combination lever, union link, link, radius rod, eccentric rod
    vy = -3.45; vz = 1.62; vx = s * 1.02; ly, lz = -1.30, 1.62; q = ecc(s); lf = V((s * 1.24, ly + .06, lz - .42)); e = V((s * 1.225, DY[1] + q[0], DR + q[1]))
    b.node(f'comb_lever_{L}', (s * 1.17, vy + .06, vz - .02)).beam((s * 1.17, vy + .06, vz + .06), (s * 1.17, h.y - .33, CZ - .36), .07, .032, up=X); b.beam((s * 1.17, h.y - .06, CZ - .36), (s * 1.17, h.y - .33, CZ - .36), .05, .03, up=X); [b.cyl((s * 1.12, y, z), (s * 1.215, y, z), .024, seg=8) for y, z in ((h.y - .06, CZ - .36), (h.y - .33, CZ - .36), (vy + .06, vz + .04))]
    b.node(f'link_{L}', (s * 1.2, ly, lz)); a = [(.9 * math.cos(t) - .9, .9 * math.sin(t)) for t in [-.38 + .76 * k / 10 for k in range(11)]]; b.prism([(p_ + .055, z_) for p_, z_ in a] + [(p_ - .055, z_) for p_, z_ in a[::-1]], (s * 1.2, ly + .02, lz), Y, Z, .06); b.beam((s * 1.24, ly - .02, lz - .3), lf, .07, .04, up=X); b.cyl((s * 1.05, ly, lz), (s * 1.36, ly, lz), .045, seg=10); b.cyl((lf.x - .04, lf.y, lf.z), (lf.x + .04, lf.y, lf.z), .03, seg=8)
    b.node(f'radius_rod_{L}', (s * 1.2, vy + .06, vz + .04)).beam((s * 1.2, vy + .06, vz + .04), (s * 1.2, ly + .22, lz - .12), .07, .035, up=X); b.node(f'ecc_rod_{L}', e); b.beam(e, lf + X * s * .02, .085, .035, up=X); eye(b, e, .085, .045, .06, s)
    b.node('body').mat(EN)
    for q_ in (-1, 1): b.mat('rod').box((hx, -2.92, CZ + q_ * .265), (.17, 1.36, .055), ch=.01); b.mat(EN)
    b.box((hx - s * .02, -2.22, 1.05), (.34, .09, .85), ch=.02); b.beam((s * .55, -2.22, 1.3), (hx, -2.22, 1.42), .2, .09); b.beam((s * 1.34, ly - .45, lz + .06), (s * 1.34, ly + .45, lz + .06), .05, .2, 'C'); b.beam((s * 1.08, ly - .45, lz + .2), (s * 1.08, ly + .45, lz + .2), .05, .12); b.box((s * 1.34, ly, lz), (.05, .22, .26), ch=.02); [b.beam((s * .6, ly + k, lz + .24), (s * 1.36, ly + k, lz + .24), .06, .1) for k in (-.42, .42)]
def cylinder(b, s):
    b.mat(EN); y0, y1 = -4.88, -3.70; hx = s * CX; R = .40
    b.lathe([(0, -.02), (.2, -.02), (.22, .02), (R - .05, .03), (R - .02, .05), (R + .03, .055), (R + .03, .11), (R, .115), (R, 1.06), (R + .03, 1.065), (R + .03, 1.12), (R - .02, 1.125), (.16, 1.13), (.13, 1.20), (.075, 1.22), (.05, 1.22)], (hx, y0, CZ), Y, seg=26); b.ring((hx, y0 + .058, CZ), -Y, R - .005, 18, r=.018, out=False); b.ring((hx, y1 - .06, CZ), Y, R - .005, 18, r=.018, out=False)
    for yy in (y0 + .4, y0 + .8): b.lathe([(R + .001, -.03), (R + .007, -.03), (R + .007, .03), (R + .001, .03)], (hx, yy, CZ), Y, seg=26)
    vz = 1.62; vx = s * 1.02; b.lathe([(0, -.02), (.12, -.02), (.2, .0), (.23, .01), (.23, .07), (.2, .08), (.2, 1.18), (.23, 1.19), (.23, 1.25), (.2, 1.26), (.06, 1.27), (.05, 1.4)], (vx, y0 - .03, vz), Y, seg=18); b.ring((vx, y0 - .02, vz), -Y, .215, 12, r=.014, out=False); b.mat('rod').cyl((vx, y0 + 1.2, vz), (vx, -3.35, vz), .025, seg=8); b.mat(EN)
    b.prism([(-.36, -.02), (.36, -.02), (.24, .34), (.2, .62), (-.2, .62), (-.24, .34)], (hx - s * .03, (y0 + y1) / 2, CZ + .2), Y, Z, .52); b.box((s * .62, (y0 + y1) / 2, 1.28), (.72, .95, .72), ch=.06); b.tube([(s * .55, -4.3, 3.0), (s * .92, -4.3, 2.75), (s * 1.05, -4.3, 2.3), (vx, -4.3, vz + .1)], .125, seg=12)
    for q in (y0 + .1, y1 - .12): b.tube([(hx, q, CZ - R), (hx, q, CZ - R - .1), (hx + s * .06, q - .1, CZ - R - .12)], .018, seg=6); b.beam((hx, y0, CZ - R - .06), (hx, y1 + .5, CZ - R - .06), .02, .02)
def loco(b):
    b.node('body').mat(EN)
    # frame, pilot
    for s in (-1, 1):
        fr = [(-6.3, .92), (4.0, .92), (4.0, 1.18), (-6.3, 1.18)]; b.prism(fr, (s * .54, 0, 0), Y, Z, .11); b.beam((s * .54, -2.4, .55), (s * .54, 3.0, .55), .11, .10)
        for y in DY: [b.box((s * .54, y + q * .24, .78), (.13, .10, .5)) for q in (-1, 1)]; b.box((s * .54, y, .93), (.16, .36, .4), ch=.03); b.beam((s * .54, y - .55, 1.32), (s * .54, y + .55, 1.32), .10, .09); b.beam((s * .54, y - .5, 1.40), (s * .54, y + .5, 1.40), .10, .03); b.beam((s * .54, y - .3, 1.47), (s * .54, y + .3, 1.47), .10, .03)
        for y in (DY[0] - 1.02 if False else DY[0] + .99, DY[1] + .99): b.beam((s * .74, y + .0, 1.5), (s * .74, y - .06, .6), .07, .06); b.mat('rusty').box((s * .76, y - .02 - .0, .93), (.09, .10, .42), ch=.02); b.mat(EN)
        b.box((s * .54, 4.75, 1.02), (.10, 2.1, .30)); b.prism([(-.62, -.05), (.62, -.05), (.62, .15), (.22, .18), (.2, .32), (-.2, .32), (-.22, .18), (-.62, .15)], (s * 1.02, 4.6, .52), Y, Z, .10); b.box((s * 1.03, 4.6, .56), (.2, .26, .3), ch=.03)
        b.beam((s * 1.02, 3.4, 1.06), (s * 1.02, 5.9, 1.06), .1, .16, 'C')
    b.box((0, -6.35, 1.08), (2.75, .16, .34), ch=.02); b.box((0, -6.30, 1.27), (2.78, .55, .04)); b.box((0, 4.0, 1.05), (1.2, .1, .3)); coupler(b, -7.0, -1); b.mat(EN)
    n = 9
    for s in (-1, 1):
        for k in range(n): t = (k + .3) / n; b.tube([(s * 1.28 * t, -6.44, .92), (s * 1.22 * t, -6.44 - .24 * (1 - t), .62), (s * 1.12 * t, -6.46 - .72 * (1 - t) ** .9, .20)], .027, seg=8)
        b.beam((0, -7.2, .17), (s * 1.18, -6.46, .17), .07, .07); b.beam((0, -6.7, .60), (s * 1.24, -6.45, .60), .05, .05); b.beam((s * 1.02, -6.4, .2), (s * .9, -5.6, .9), .05, .03); b.box((s * 1.12, -6.55, .62), (.42, .24, .03)); b.box((s * .72, -6.12, 1.55), (.05, .5, .5)) if False else None
        b.tube([(s * 1.3, -6.35, 1.28), (s * 1.3, -6.35, 1.85), (s * 1.22, -6.1, 2.05), (s * 1.18, -5.0, 2.14)], .017, seg=6); [b.box((s * 1.24, -6.0 + .22 * i, 1.42 + .22 * i), (.38, .22, .025)) for i in range(4)]; b.beam((s * 1.06, -6.15, 1.28), (s * 1.06, -5.15, 2.16), .012, .12, up=X); b.beam((s * 1.42, -6.15, 1.28), (s * 1.42, -5.15, 2.16), .012, .12, up=X)
        b.tube([(s * .62, -6.2, 1.28), (s * .60, -5.75, 2.1)], .035, seg=8)
        b.box((s * 1.1, -6.46, 1.62), (.02, .02, .24)); b.mat('lamp').cyl((s * 1.12, -6.42, 1.72), (s * 1.12, -6.47, 1.72), .055, seg=10); b.mat(EN).box((s * 1.12, -6.36, 1.72), (.15, .13, .17), ch=.02); b.box((s * 1.12, -6.36, 1.5), (.03, .03, .4))
    b.box((0, -6.05, 1.36), (1.5, .6, .14), ch=.03); b.box((0, -5.7, 1.55), (.8, .9, .5), ch=.05)
    # boiler
    R0, R1 = .90, .99; b.mat('smokebox').lathe([(R0 - .10, 0), (R0 - .02, .0), (R0 + .012, .015), (R0 + .012, .09), (R0, .095), (R0, 1.75)], (0, -5.95, BZ), Y, seg=44); b.ring((0, -5.90, BZ), Y, R0 + .012, 52, r=.013); [b.ring((0, y, BZ), Y, R0, 52, r=.013) for y in (-5.78, -4.32, -4.26)]; b.ring((0, -5.952, BZ), -Y, R0 - .06, 32, r=.018, out=False)
    b.lathe([(R0 - .1, 0), (R0 - .16, -.012), (.70, -.015), (.68, -.05), (.62, -.075), (.35, -.125), (.12, -.15), (0, -.155)][::-1], (0, -5.95, BZ), Y, seg=44, tint=None)
    for k in range(20): t = 2 * pi * k / 20; d = V((math.cos(t), 0, math.sin(t))); p = V((0, -5.985, BZ)) + d * .705; b.box(p, (.05, .05, .085), rot=Matrix.Rotation(-t + pi / 2, 4, 'Y')); b.bolt(p - Y * .02, -Y, .02, .035)
    for z in (-.28, .28): b.beam((-.72, -6.0, BZ + z), (.28, -6.09, BZ + z * .95), .012, .07, up=-Y); b.cyl((-.74, -6.0, BZ + z - .07), (-.74, -6.0, BZ + z + .07), .028, seg=8)
    b.mat('brass').cyl((0, -6.10, BZ - .0), (0, -6.13, BZ - .0), .2, seg=24, ch=.006); b.mat('engine').cyl((0, -6.128, BZ), (0, -6.134, BZ), .175, seg=24); b.text('614', (0, -6.136, BZ - .065), X, Z, .13); b.mat(EN)
    # headlight
    b.box((0, -6.12, BZ + .50), (.36, .30, .02)); [b.beam((s * .15, -5.98, BZ + .38), (s * .15, -6.2, BZ + .49), .03, .03) for s in (-1, 1)]; hz = BZ + .74; b.lathe([(0, .36), (.14, .355), (.20, .30), (.215, .22), (.215, 0), (.235, -.005), (.235, -.03), (.205, -.032)][::-1], (0, -6.27, hz), Y, seg=24); b.box((0, -6.1, hz + .23), (.2, .22, .05), ch=.02); b.mat('rod').lathe([(.205, -.02), (.17, .08), (.09, .15), (0, .17)], (0, -6.27, hz), Y, seg=20); b.mat('lamp').lathe([(0, .02), (.03, .03), (.03, .07), (0, .09)], (0, -6.25, hz), Y, seg=10); b.mat('glass').lathe([(0, -.03), (.1, -.028), (.205, -.015)], (0, -6.27, hz), Y, seg=20); b.empty('headlight', (0, -6.32, hz)); b.mat(EN)
    for s in (-1, 1): b.box((s * .26, -6.1, hz + .02), (.02, .26, .15)); b.text('614', (s * .272, -6.1, hz - .035), Y * s, Z, .1)
    b.mat(EN).lathe([(R0 + .02, -4.2), (R0 + .035, -4.19), (R0 + .035, -1.7), (R1 + .02, .3), (R1 + .02, 1.75)], (0, 0, BZ), Y, seg=48)
    for y, r in ((-4.17, R0 + .035), (-3.35, R0 + .035), (-2.52, R0 + .035), (-1.7, R0 + .035), (-.7, R0 + .083), (.3, R1 + .02), (1.0, R1 + .02), (1.72, R1 + .02)): b.lathe([(r, -.032), (r + .007, -.03), (r + .007, .03), (r, .032)], (0, y, BZ), Y, seg=48); b.box((0, y, BZ - r - .02), (.09, .07, .04))
    # firebox wrapper, wide, over the trailing wheels
    fx = [(-1.18, 1.38), (1.18, 1.38), (1.16, 2.0), (1.09, 2.45)] + [(1.02 * math.cos(t), BZ + 1.02 * math.sin(t)) for t in [pi * k / 24 for k in range(1, 24)]] + [(-1.09, 2.45), (-1.16, 2.0)]; b.sweep(fx, (0, 1.70, 0), (0, 4.25, 0), up=Z)
    for y in (1.75, 2.6, 3.4): pts = [V((x * 1.006, y, z)) for x, z in fx[2:-1] + [fx[-1]]]; b.tube(pts, .012, seg=6, curve=False)
    for s in (-1, 1): b.box((s * 1.0, 3.0, 1.26), (.2, 2.4, .26), ch=.02); [b.lathe([(0, .03), (.04, .028), (.055, 0)][::-1], (s * (1.165 - .02), y, 2.05), X * s, seg=10) for y in (1.95, 2.5, 3.05, 3.6)]; b.box((s * .55, 3.0, 1.0), (.9, 2.0, .4), ch=.05)
    # stack, domes, bell, valves
    b.mat('smokebox').lathe([(.40, -.02), (.33, .05), (.27, .13), (.245, .25), (.25, .72), (.285, .735), (.29, .78), (.275, .80), (.22, .80), (.205, .74), (.205, .1)], (0, -5.05, BZ + R0 - .06), Z, seg=28); b.mat(EN)
    for y, r, h in ((-2.95, .42, .62), (-.55, .43, .66)):
        zb = BZ + R0 - .02 + (.09 if y > -1 else 0); b.lathe([(r + .17, -.16), (r + .07, -.03), (r + .01, .06), (r, .14), (r, h - .22), (r - .05, h - .1), (r - .16, h - .02), (r - .3, h), (0, h + .005)], (0, y, zb), Z, seg=32)
        if y < -1: b.lathe([(.12, h - .02), (.14, h), (.14, h + .04), (.05, h + .055), (0, h + .06)], (0, y, zb), Z, seg=16); [b.tube([(s * .38, y + q * .12, zb + .02), (s * (R0 + .06), y + q * .3, BZ + .15), (s * (R0 + .06), y + q * .7, BZ - .45), (s * .86, DY[0] + (q - 1) * .5 + .9 + (.95 if q > 0 else -.9) * 0, 1.75), (s * .74, DY[0] + (.93 if q > 0 else -.98), .5), (s * .74, DY[0] + (.93 if q > 0 else -.98) * 1.03, .12)], .02, seg=6) for s in (-1, 1) for q in (-1, 1)]
    zt = BZ + R0; b.box((0, -4.0, zt + .07), (.34, .22, .08), ch=.02); [b.prism([(-.09, 0), (.09, 0), (.035, .5), (-.035, .5)], (s * .27, -4.0, zt + .06), Y, Z, .035) for s in (-1, 1)]; b.cyl((-.32, -4.0, zt + .52), (.32, -4.0, zt + .52), .025, seg=8); b.mat('brass').lathe([(.195, .10), (.21, .10), (.20, .16), (.16, .24), (.135, .36), (.12, .43), (.07, .47), (0, .48)], (0, -4.0, zt + .06), Z, seg=26); b.cyl((0, -4.0, zt + .5), (0, -4.0, zt + .6), .035, seg=8); b.mat('rod').cyl((0, -4.0, zt + .12), (0, -4.0, zt + .22), .03, seg=8); b.mat(EN)
    zf = BZ + 1.0
    for x in (-.18, .18): b.mat('brass').lathe([(.07, 0), (.07, .08), (.05, .1), (.05, .2), (.07, .22), (.065, .28), (0, .3)], (x, .75, zf + .01), Z, seg=12)
    b.lathe([(.03, 0), (.03, .1), (.045, .11), (.045, .32), (.02, .35), (0, .36)], (.0, 1.15, zf + .02), Z, seg=12); b.empty('whistle', (0, 1.15, zf + .3)); b.empty('smoke', (0, -5.05, BZ + R0 + .75)); [b.empty(f'steam_{"r" if s > 0 else "l"}', (s * CX, -4.9, .45)) for s in (-1, 1)]; b.mat(EN)
    b.cyl((-.55, 1.55, zf - .06), (-.05, 1.55, zf + .16), .10, seg=14) if False else None; b.box((-.42, 1.35, zf - .02), (.34, .5, .05)); b.cyl((-.42, 1.12, zf + .12), (-.42, 1.36, zf + .12), .13, seg=16, ch=.02); b.cyl((-.42, 1.36, zf + .12), (-.42, 1.58, zf + .12), .10, seg=16, ch=.02)
    # running boards, handrails, pumps, tanks, pipes
    for s in (-1, 1):
        zr = 2.14; b.box((s * 1.27, -.45, zr), (.44, 9.3, .022)); b.beam((s * 1.485, -5.1, zr - .05), (s * 1.485, 4.2, zr - .05), .02, .13); [b.prism([(0, 0), (s * .42, 0), (s * .42, -.06), (0, -.3)], (s * 1.05, y, zr - .01), X, Z, .016) for y in (-4.4, -3.1, -1.8, -.5, .8, 2.1, 3.4)]
        hp = [(s * 1.03, y, BZ + .42) for y in (-5.6, -4.2, -2.6, -1.0)] + [(s * 1.115, y, BZ + .42) for y in (.6, 2.2, 4.1)]; b.mat('rod').tube(hp, .017, seg=8); [b.cyl((p[0] - s * .13, p[1], p[2] - .0), (p[0], p[1], p[2]), .013, seg=8) for p in hp]; [b.lathe([(0, -.03), (.03, 0), (0, .03)], p, Y, seg=8) for p in hp]; b.mat(EN)
        b.cyl((s * 1.18, .15, 1.86), (s * 1.18, 3.1, 1.86), .22, seg=20, ch=.04) if s > 0 else b.cyl((s * 1.18, 1.6, 1.86), (s * 1.18, 3.2, 1.86), .2, seg=20, ch=.04); [b.lathe([(.224, -.02), (.232, -.02), (.232, .02), (.224, .02)], (s * 1.18, y, 1.86), Y, seg=20) for y in ((.7, 2.5) if s > 0 else (2.0, 2.8))]
        b.tube([(s * 1.12, 4.2, 2.3), (s * 1.12, 2.0, 2.28), (s * 1.09, .3, 2.3), (s * 1.0, -2.6, 2.33), (s * .98, -4.2, 2.33), (s * .9, -4.4, 2.2)], .022, seg=6); b.tube([(s * 1.17, 4.2, 2.42), (s * 1.16, 1.6, 2.4), (s * 1.1, -.4, 2.45), (s * 1.02, -1.1, 2.7), (s * .95, -1.2, 3.0)], .028, seg=6); b.tube([(s * 1.3, 4.0, 2.08), (s * 1.3, -4.6, 2.07)], .016, seg=6); b.lathe([(.055, 0), (.09, .02), (.09, .06), (.05, .09), (.02, .1)], (s * .99, -1.3, 3.05), X * s, seg=12)
    for y in (-3.35, -2.75):   # two stage air pumps, left
        x = -1.2; b.lathe([(0, -.02), (.12, -.01), (.17, .02), (.17, .05), (.145, .06), (.145, .42), (.17, .43), (.17, .47), (.09, .49), (.09, .56), (.18, .58), (.18, .62), (.155, .63), (.155, 1.0), (.18, 1.01), (.18, 1.05), (.1, 1.08), (.05, 1.12), (0, 1.13)], (x, y, 1.98), Z, seg=18); [b.ring((x, y, 1.98 + z), Z, .165, 8, r=.013, out=False) for z in (.05, .47, 1.05)]; [b.lathe([(.147, z - .006), (.158, z), (.147, z + .006)], (x, y, 1.98), Z, seg=18) for z in (.12, .17, .22, .27, .32, .37)]; b.box((-1.0, y, 2.6), (.2, .3, .5)); b.tube([(x, y, 3.1), (x, y, 3.25), (-.85, y, 3.42), (-.6, y + .3, 3.55)], .03, seg=8)
    for s in (-1, 1): cylinder(b, s)
    # cab
    b.mat(EN); z0, z1 = 1.95, 3.55; y0, y1 = 4.2, 6.05; W = 1.5; b.mat('floorwood').box((0, 5.1, z0 - .04), (3.0, 1.95, .07), grain=0); b.mat(EN)
    for s in (-1, 1):
        a = y0 if s > 0 else y1; b.wall((s * W, a, z0 - .35), Y * s, Z, y1 - y0, z1 - z0 + .35, .03, holes=[(.42, 1.12, 1.44, 1.86)] , inner='cabgreen'); b.rivets((s * (W + .001), y0 + .05, z0 - .28), (s * (W + .001), y1 - .05, z0 - .28), .10, X * s, .010); b.rivets((s * (W + .001), y0 + .05, z0 - .28), (s * (W + .001), y0 + .05, z1 - .05), .10, X * s, .010); b.rivets((s * (W + .001), y1 - .05, z0 - .28), (s * (W + .001), y1 - .05, z1 - .05), .10, X * s, .010); b.rivets((s * (W + .001), y0 + .05, z1 - .06), (s * (W + .001), y1 - .05, z1 - .06), .10, X * s, .010)
        b.beam((s * (W + .02), 4.55, z0 + .75), (s * (W + .02), 5.7, z0 + .75), .09, .035); b.mat('backhead').box((s * (W + .02), 5.12, z0 + .785), (.12, .9, .04), ch=.015); b.mat(EN)
        framed_window(b, (s * W, 4.62 if s > 0 else 5.64, z0 + .77), Y * s, Z, .5, .74, 'cabgreen', t=.04, depth=.03) if True else None
        b.text('614', (s * (W + .001), 5.12, z0 + .22), Y * s, Z, .28); grab(b.mat('rod') and b, (s * (W - .02), y1 + .02, z0 - .2), (s * (W - .02), y1 + .02, z0 + 1.1), Y, r=.015); grab(b, (s * (W + .0), y0 + .12, z0 - .2), (s * (W + .0), y0 + .12, z0 + .8), X * s, r=.013); b.mat(EN)
        for i, z in enumerate((.42, .84, 1.26)): b.box((s * 1.36, 5.88, z), (.36, .3, .025)); 
        [b.beam((s * x, 5.88, .42), (s * x, 5.88, 1.95), .03, .012) for x in (1.19, 1.53)]
        b.mat('cabgreen').box((s * 1.12, 5.35, z0 + .32), (.62, .75, .55), ch=.02); b.mat('backhead').box((s * 1.12, 5.35, z0 + .62), (.6, .7, .07), ch=.03); b.box((s * 1.12, 5.72, z0 + .85), (.55, .06, .4), ch=.02); b.empty('seat_0' if s > 0 else 'seat_1', (s * 1.12, 5.35, z0 + .66)); b.mat(EN)
        o = (-W, y0, z0 - .0) if s < 0 else (1.12 - .02, y0, z0); b.wall((s * 1.08 if s > 0 else -W, y0, BZ + .2), X, Z, W - 1.08, z1 - BZ - .2 + .25, .025, inner='cabgreen') if False else None
    rf = [(-1.62, 3.52), (-1.45, 3.72), (-1.1, 3.94), (-.6, 4.09), (0, 4.14), (.6, 4.09), (1.1, 3.94), (1.45, 3.72), (1.62, 3.52)]; th = [(x * .975, z - .05) for x, z in rf[::-1]]; b.sweep([(-x, z) for x, z in rf[::-1]][::-1][::-1] + [(-x, z) for x, z in th][::1] if False else rf + th, (0, 4.05, 0), (0, 6.45, 0), up=Z)
    for y in (4.1, 5.2, 6.4): b.tube([V((x, y, z + .005)) for x, z in rf], .014, seg=6)
    face = [(-1.5, z0 - .02), (-1.5, 3.55), (-1.43, 3.66), (-1.08, 3.88), (-.6, 4.03), (0, 4.08), (.6, 4.03), (1.08, 3.88), (1.43, 3.66), (1.5, 3.55), (1.5, z0 - .02)]; b.prism(face, (0, y0 + .0, 0), X, Z, .025); b.box((0, 5.3, 4.16), (.7, .6, .05), ch=.02)
    # backhead
    b.mat('backhead').prism([(-1.05, z0 - .02), (1.05, z0 - .02), (1.02, 2.6)] + [(.98 * math.cos(t), 2.72 + .98 * math.sin(t)) for t in [pi * k / 16 for k in range(17)]] + [(-1.02, 2.6)], (0, 4.33, 0), X, Z, .2); [b.rivet((.9 * math.cos(t), 4.432, 2.72 + .9 * math.sin(t)), Y, .016) for t in [pi * k / 26 for k in range(27)]]
    b.lathe([(.0, .02), (.24, .02), (.27, 0)], (0, 4.44, 2.42), Y, seg=20) if False else b.box((0, 4.45, 2.4), (.62, .05, .44), ch=.03); [b.prism([(0, -.17), (.24, -.17), (.24, .17), (0, .17)], (s * .125 - .12, 4.49, 2.4), X, Z, .04) for s in (-1, 1)]; b.mat('fire').box((0, 4.515, 2.4), (.012, .004, .3)); b.empty('fire', (0, 4.6, 2.4))
    for i, (x, z, r) in enumerate(((0, 3.38, .13), (-.32, 3.3, .09), (.32, 3.3, .09), (.56, 3.12, .07), (-.56, 3.12, .07))): b.mat('brass').cyl((x, 4.42, z), (x, 4.52, z), r, seg=20, ch=.008); b.mat('dial').cyl((x, 4.519, z), (x, 4.523, z), r * .85, seg=20); b.mat(EN).beam((x - r * .3, 4.526, z - r * .2), (x + r * .45, 4.526, z + r * .4), .006, .004); b.mat('brass').tube([(x, 4.46, z - r), (x, 4.48, z - r - .1), (x * .8, 4.45, z - r - .22)], .009, seg=6)
    for s in (-1, 1): b.mat('glass').cyl((s * .42, 4.5, 2.72), (s * .42, 4.5, 3.0), .014, seg=8); b.mat('brass'); [b.cyl((s * .42, 4.4, z), (s * .42, 4.53, z), .024, seg=8) for z in (2.7, 3.02)]
    for x, z in ((-.7, 2.75), (.7, 2.75), (-.82, 2.45), (.82, 2.45), (-.2, 2.95), (.18, 3.05), (.66, 2.95), (-.66, 2.95)): b.mat('brass').cyl((x, 4.42, z), (x, 4.56, z), .016, seg=8); b.mat('rusty' if x < 0 else 'backhead').lathe([(.05, -.008), (.06, 0), (.05, .008), (.042, 0), (.05, -.008)], (x, 4.565, z), Y, seg=14); [b.beam((x - .05 * math.cos(t), 4.565, z - .05 * math.sin(t)), (x + .05 * math.cos(t), 4.565, z + .05 * math.sin(t)), .009, .007) for t in (0, 1.05, 2.1)]
    b.mat('rod').tube([(.05, 4.48, 3.55), (.5, 4.62, 3.52), (.78, 4.8, 3.45)], .018, seg=8); b.beam((.92, 4.55, z0), (.92, 4.85, 3.05), .05, .02, up=X); b.beam((.80, 4.55, z0 + .55), (.80, 5.2, z0 + .75), .04, .02, up=X); b.mat('brass').box((.7, 4.62, 2.85), (.16, .14, .22), ch=.03); b.beam((.7, 4.7, 2.95), (.55, 4.88, 2.97), .025, .02)
    # drain cocks, ash pan, brake cylinder
    b.mat(EN); b.cyl((-.3, 3.6, .72), (-.3, 4.1, .72), .18, seg=16, ch=.03); b.beam((0, 5.6, .95), (0, 6.3, .95), .2, .12); b.empty('coupler_f', (0, -7.0, .84)); b.empty('drawbar', (0, 6.3, .95))
    for i, y in enumerate(DY): driver(b, y, i + 1)
    for s in (-1, 1): rods(b, s)
    b.node('truck_lead', (0, -4.3, .6)).mat(EN)
    for s in (-1, 1): b.beam((s * .98, -5.35, .60), (s * .98, -3.25, .60), .07, .12) if False else None; b.prism([(-1.25, .32), (-1.0, .30), (-.6, .52), (.6, .52), (1.0, .30), (1.25, .32), (1.25, .56), (.6, .68), (-.6, .68), (-1.25, .56)], (s * .56, -4.3, 0), Y, Z, .09); [b.box((s * .56, -4.3 + q * 1.05, .42), (.13, .24, .24), ch=.02) for q in (-1, 1)]
    b.box((0, -4.3, .62), (1.1, .34, .14), ch=.03); b.cyl((0, -4.3, .6), (0, -4.3, .9), .15, seg=12); wheel_nodes(b, [-5.35, -3.25], z=.42, R=.42, prefix='wheel_lead_', parent='truck_lead'); wheel_nodes(b, [4.6], z=.55, R=.55, prefix='wheel_trail_'); b.node('body')
    b.col((0, -.8, BZ), (2.1, 10.2, 2.1)); b.col((0, -.2, 1.1), (3.0, 12., 1.8)); [b.col((s * W, 5.1, 2.4), (.08, 1.9, 1.6)) for s in (-1, 1)]; b.col((0, 5.2, 4.0), (3.1, 2.4, .3)); b.col((0, 5.1, 1.9), (3.0, 1.9, .1))
def tender(b):
    """Vanderbilt-free rectangular tender, 12 t coal, 34 m3 water."""
    L, W = 8.6, 2.95; h = L / 2; z0, z1 = 1.22, 3.05; b.node('body').mat('under'); [b.beam((s * .35, -h, 1.0), (s * .35, h, 1.0), .16, .3, 'I') for s in (-1, 1)]; [b.beam((s * (W / 2 - .06), -h, 1.05), (s * (W / 2 - .06), h, 1.05), .09, .26, 'C') for s in (-1, 1)]; b.box((0, h, 1.05), (W, .12, .32), ch=.02); b.box((0, -h, 1.05), (W, .12, .32), ch=.02); b.box((0, 0, z0 - .03), (W, L, .04)); coupler(b, h + .62, 1)
    b.mat(EN); w = W / 2 - .02; yb = -1.0
    for s in (-1, 1):
        b.wall((s * w, -h if s > 0 else h, z0), Y * s, Z, L, z1 - z0, .012, du=.8, dv=.6); b.tube([(s * w, -h, z1), (s * (w + .03), -h + .1, z1 + .02), (s * (w + .03), h, z1 + .02)], .025, seg=8)
        for y in [-h + .06 + i * (L - .12) / 6 for i in range(7)]: b.rivets((s * w, y, z0 + .05), (s * w, y, z1 - .05), .07, X * s, .009); b.rivets((s * w, y + .05, z0 + .05), (s * w, y + .05, z1 - .05), .07, X * s, .009)
        for z in (z0 + .06, z0 + .9, z1 - .07): b.rivets((s * w, -h + .05, z), (s * w, h - .05, z), .07, X * s, .009)
        # sloping coal boards above
        b.wall((s * w, -h if s > 0 else 1.6, z1), Y * s, Z, h + 1.6, .55, .012); [b.beam((s * (w + .015), y, z1), (s * (w + .015), y, z1 + .55), .05, .03, 'T', up=X * s) for y in (-3.9, -2.6, -1.3, .0, 1.4)]; b.beam((s * w, -h, z1 + .55), (s * w, 1.6, z1 + .55), .04, .04)
        b.text('RED RIVER & WESTERN', (s * (w + .001), .1, z0 + .82), Y * s, Z, .30, gap=.34); grab(b, (s * w, -h + .15, z0 + .1), (s * w, -h + .15, z1 - .1), X * s, r=.014); grab(b, (s * w, h - .15, z0 + .1), (s * w, h - .15, z1 - .1), X * s, r=.014); ladder(b, (s * (w - .3), h + .012, z0 - .1), Z, X, Y, 2.0) if s > 0 else None; [b.box((s * (W / 2 - .12), q * (h - .1), .55), (.3, .26, .025)) or b.beam((s * (W / 2 - .02), q * (h - .1), .55), (s * (W / 2 - .02), q * (h - .1), 1.), .012, .24, up=X) for q in (-1, 1)]
    b.wall((w, h, z0), -X, Z, 2 * w, z1 - z0, .012); b.rivets((-w, h, z1 - .06), (w, h, z1 - .06), .07, Y, .009); b.rivets((-w, h, z0 + .06), (w, h, z0 + .06), .07, Y, .009); b.text('614', (0, h + .001, 2.3), -X, Z, .26); b.box((0, (1.5 + h) / 2, z1), (2 * w, h - 1.5, .012)); b.wall((-w, 1.6, z1), X, Z, 2 * w, .55, .012); b.wall((w, 1.6, z1), -X, Z, 2 * w, .55, .012)
    b.wall((-w, -h, z0), X, Z, 2 * w, z1 - z0 + .55, .012, holes=[(w - .55, .05, w + .55, 1.75)]); b.box((0, -h + .5, z0 + .02), (1.3, 1., .02)); [b.box((s * .8, -h - .03, z0 + .9), (.3, .05, 1.2), ch=.02) for s in (-1, 1)]
    b.lathe([(.30, 0), (.30, .16), (.33, .17), (.33, .20), (.1, .24), (0, .24)], (0, 3.2, z1), Z, seg=20); b.box((0, 3.0, z1 + .27), (.1, .6, .03)); b.box((0, h - .35, z1 + .12), (.24, .3, .22), ch=.03); b.mat('lamp').cyl((0, h - .19, z1 + .13), (0, h - .185, z1 + .13), .08, seg=16); b.mat('coal')
    nz = lambda x, y: __import__('mathutils').noise.noise(V((x * 1.1, y * 1.1, 3))) * .16
    f = lambda x, y: z1 + .30 + .62 * (1 - (x / w) ** 2) * (1 - ((y + 1.2) / 3.6) ** 2 * .5) + nz(x, y) - max(0, (-2.6 - y)) * .75
    b.grid(lambda u, v: (-w + .02 + (2 * w - .04) * u, -h + .1 + (h + 1.45) * v, f(-w + .02 + (2 * w - .04) * u, -h + .1 + (h + 1.45) * v)), 40, 80, wu=2.9, wv=5.8)
    for _ in range(1500):   # lumps
        x, y = b.r.uniform(-w + .08, w - .08), b.r.uniform(-h + .15, 1.5); r = b.r.uniform(.03, .085); z = f(x, y) + r * .1; o = V((x, y, z)); q = Matrix.Rotation(b.r.uniform(0, 6), 3, V((b.r.uniform(-1, 1), b.r.uniform(-1, 1), .3))); vs = [o + q @ (V(p).normalized() * r * b.r.uniform(.7, 1.15)) for p in [(1, 1, 1), (-1, 1, 1), (-1, -1, 1), (1, -1, 1), (1, 1, -1), (-1, 1, -1), (-1, -1, -1), (1, -1, -1), (0, 0, 1.6), (1.6, 0, 0), (-1.6, 0, 0), (0, 1.6, 0), (0, -1.6, 0)]]
        fs = [(8, 0, 1), (8, 1, 2), (8, 2, 3), (8, 3, 0), (9, 4, 0), (9, 0, 3), (9, 3, 7), (9, 7, 4), (10, 1, 5), (10, 5, 6), (10, 6, 2), (10, 2, 1), (11, 0, 4), (11, 4, 5), (11, 5, 1), (11, 1, 0), (12, 3, 2), (12, 2, 6), (12, 6, 7), (12, 7, 3), (4, 7, 6, 5)]; b.add(vs, fs, [[(0, 0), (.07, 0), (.07, .07), (0, .07)][:len(t)] for t in fs], False)
    truck(b, -2.75, 'truck_f', wb=1.8); truck(b, 2.75, 'truck_r', wb=1.8); b.node('body'); b.col((0, .0, 2.1), (W, L, 2.)); b.empty('drawbar', (0, -h - .1, .95)); b.empty('coupler_r', (0, h + .62, .84)); b.empty('anchor_coal', (0, -1.5, 3.9))
