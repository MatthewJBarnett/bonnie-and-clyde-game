"""What tells one town from another: the oil field in Kilgore's back yards, the Magnolia Building, the round towers of the Dallas courthouse, the depots.
Built with the rail kit's pieces, so Nanite gets real parts. Axes as there: Z up, front -Y, metres. Export: make.py beside this file."""
import math, os, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'rail'))
from rk import *
from structures import corr_roof, ladder
import tex
T = lambda b, p, q, w, h=None, m='oldwood', **k: b.mat(m).beam(p, q, w, h, **k)
turn = lambda r, t, z=0.: V((math.cos(t) * r, math.sin(t) * r, z))

# ---------------------------------------------------------------- oil
def ground(b, m, rx, ry, top, seed, sink=.16, n=40):
    """A flat, uneven heap that dives under the grass all round, so that it lies well on ground that slopes a little."""
    r = random.Random(seed); ph = [(r.uniform(0, 6.28), r.uniform(.05, .13), k) for k in (2, 3, 5, 8)]; q = [(r.uniform(-rx, rx), r.uniform(-ry, ry), r.uniform(.5, 1.2), r.uniform(-.05, .05)) for _ in range(26)]
    def f(u, v):
        t = u * 2 * pi; edge = 1 + sum(a * math.sin(k * t + p) for p, a, k in ph); d = v; x, y = math.cos(t) * rx * edge * d, math.sin(t) * ry * edge * d
        z = top * (1 - d ** 4) - sink * d ** 5 + sum(h * math.exp(-((x - a) ** 2 + (y - c) ** 2) / s ** 2) for a, c, s, h in q) * (1 - d ** 3) + .018 * math.sin(x * 7.3 + y * 2.1) * math.sin(y * 5.7) * (1 - d)
        return x, y, z
    b.mat(m).grid(lambda u, v: f(u, 1 - v), n * 2, n // 2, wu=6.28 * max(rx, ry), wv=max(rx, ry))
    def height(x, y):
        t = math.atan2(y / ry, x / rx) % (2 * pi); edge = 1 + sum(a * math.sin(k * t + p) for p, a, k in ph); return f(t / 2 / pi, min(1, math.hypot(x / rx, y / ry) / edge))[2]
    return height

def mud_ground(b):
    """Ground after two years of oil: mud with wheel ruts, and pools of crude."""
    height = ground(b, 'mud', 6.2, 7.4, .07, 5); r = random.Random(8)
    for x, y, s in ((-2.3, 2.6, 1.1), (2.6, -1.6, .9), (1.6, 3.6, .7), (-2.6, -2.9, .9), (3.4, 1.4, .5)): ph = [(r.uniform(0, 6.28), r.uniform(.08, .2), k) for k in (2, 3, 4)]; b.mat('mirror_black').prism([(math.cos(t) * s * (1 + sum(a * math.sin(k * t + p) for p, a, k in ph)), math.sin(t) * s * .7 * (1 + sum(a * math.sin(k * t + p) for p, a, k in ph))) for t in [2 * pi * i / 36 for i in range(36)]], (x, y, sum(height(x + s * .5 * math.cos(q), y + s * .35 * math.sin(q)) for q in range(6)) / 6 - .004), X, Y, .02)
    for x in (-.75, .75): [b.mat('floorwood').box((x + b.r.uniform(-.1, .1), -6.4 + i * .62, .09), (b.r.uniform(1.0, 1.35), .24, .05), rot=b.r.uniform(-.12, .12)) for i in range(9)]      # a plank road to the well

def pipe_stack(b):
    for y in (-2.2, 0, 2.2): T(b, (-1.0, y, .07), (1.0, y, .07), .16, .14, 'tie')
    for y in (-2.2, 2.2): [T(b, (s * .86, y, 0), (s * .86, y, .95), .10, .10, 'oilwood') for s in (-1, 1)]
    for row, n in enumerate((8, 7, 6, 4)):
        for i in range(n):
            x, z, d = (i - (n - 1) / 2) * .19, .14 + .085 + row * .165, b.r.uniform(-.16, .16); b.mat(['rusty', 'railside', 'rusty'][b.r.randrange(3)]); b.lathe([(.071, 0), (.084, 0), (.084, 5.9), (.071, 5.9), (.071, 0)], (x, -2.95 + d, z), Y, seg=9); b.mat('grey_iron').lathe([(.085, 0), (.098, .02), (.098, .20), (.085, .22)], (x, 2.76 + d, z), Y, seg=9)
    b.col((0, 0, .45), (1.8, 5.9, .9))

def gas_flare(b):
    """Gas nobody wants, burnt day and night. The flame sits at socket flame."""
    b.mat('concrete').box((0, 0, .1), (.8, .8, .4), ch=.03); b.mat('rusty').cyl((0, 0, .25), (0, 0, 6.6), .055, seg=10); b.mat('grey_iron').lathe([(.06, .3), (.16, .3), (.16, .34), (.06, .35)], seg=14); b.lathe([(.055, 6.5), (.10, 6.55), (.13, 6.9), (.115, 6.9), (.09, 6.6)], seg=14)
    b.mat('rusty').tube([(0, 0, .55), (.5, 0, .55), (.9, .1, .3), (1.4, .2, .1), (3.2, .5, .06)], .04); b.mat('grey_iron').lathe([(.10, -.012), (.12, 0), (.10, .012), (.085, 0), (.10, -.012)], (.45, 0, .78), Z, seg=16); b.cyl((.45, 0, .55), (.45, 0, .78), .014, seg=6)
    for t in (.4, 2.5, 4.6): b.mat('railside').cyl(turn(.07, t, 5.2), turn(3.0, t, .05), .006, seg=5); b.mat('oilwood').cyl(turn(3.05, t, -.3), turn(2.95, t, .3), .05, seg=6)
    b.node('flame', (0, 0, 6.85)).mat('flame'); lean = lambda z: V((.36 * z ** 1.5, .10 * z ** 1.3, z))
    for k, (s, h, a) in enumerate(((1., 1.9, 0.), (.72, 1.45, 2.1), (.62, 1.2, 4.2))):
        o = V((0, 0, 6.85)) + turn(.05 * k, a)
        b.grid(lambda u, v, s=s, h=h, a=a, o=o: o + lean(v * h) + turn((.10 + .30 * s * math.sin(pi * min(1, v * 1.15 + .08)) ** 1.2 * (1 - v) ** .45) * (1 + .22 * math.sin(3 * u * 2 * pi + v * 7 + a)), u * 2 * pi + v * 1.6 + a), 22, 16)
    b.node('body'); b.empty('flame', (.3, .1, 7.6)); b.col((0, 0, 3.4), (.4, .4, 6.8))

def oil_tank_wood(b):
    """The redwood tank of the East Texas field: staves, hoops, a loose roof, a stair, and what ran down the side."""
    for y in range(-3, 4): T(b, (-2.4, y * .68, .1), (2.4, y * .68, .1), .16, .2, 'tie')
    n = 58
    for i in range(n): t = 2 * pi * i / n; b.mat('stave' if b.r.random() < .72 else 'oilwood').box(turn(2.38 - .02 * b.r.random(), t, 1.98), (.06, 2 * pi * 2.38 / n - .004, 3.55 + b.r.uniform(-.03, .03)), rot=t, ch=.004)
    for z in (.45, .85, 1.3, 1.8, 2.4, 3.05, 3.55): b.mat('rusty').lathe([(2.41, -.012), (2.434, 0), (2.41, .012)], (0, 0, z), Z, seg=40); b.box((2.45, 0, z), (.08, .16, .07))
    for i in range(16): x = -2.35 + i * .313; w = math.sqrt(max(.05, 2.5 ** 2 - x * x)); b.mat('oldwood').box((x, 0, 3.86 + b.r.uniform(0, .02)), (.30, 2 * w, .035), rot=0, ch=.003)
    b.mat('grey_iron').lathe([(.30, 3.88), (.30, 4.05), (.33, 4.06), (.0, 4.12)], (.9, -.9, 0), Z, seg=16); b.mat('rusty').tube([(0, -2.4, .5), (0, -2.9, .5), (.3, -3.3, .3), (1.4, -3.9, .08)], .05); b.mat('grey_iron').box((0, -2.62, .5), (.24, .2, .24), ch=.03); b.lathe([(.13, -.012), (.15, 0), (.13, .012), (.115, 0), (.13, -.012)], (0, -2.62, .84), Z, seg=16)
    for i in range(13): z = .3 + i * .28; a = -.5 + i * .012; T(b, turn(2.52, a, z) + V((0, -.25, 0)), turn(2.52, a, z) + V((0, .25, 0)), .04, .05, 'oldwood')
    for s in (-1, 1): T(b, turn(2.52, -.5) + V((0, s * .25, 0)), turn(2.52, -.35) + V((0, s * .25, 4.0)), .05, .08, 'oldwood')
    b.mat('mirror_black'); [b.prism([(-w / 2, 0), (w / 2, 0), (w * .42, -h * .3), (w * .16, -h * .55), (w * .10, -h), (-w * .02, -h * .96), (-w * .12, -h * .6), (-w * .40, -h * .25)], turn(2.415, t, 3.74), (-math.sin(t), math.cos(t), 0), Z, .012) for t, w, h in ((-1.95, .22, 2.4), (-1.82, .10, 1.5), (-1.70, .16, 3.1), (-1.60, .07, .9), (1.1, .16, 2.9), (1.2, .09, 1.6), (2.4, .12, 1.4))]; [b.col((0, 0, 1.95), (3.4, 4.6, 3.9)), b.col((0, 0, 1.95), (4.6, 3.4, 3.9))]

def boiler_steam(b):
    """The steam boiler that drives a rig, on skids, with its stack and firebox door."""
    for s in (-1, 1): T(b, (s * .55, -2.1, .12), (s * .55, 2.3, .12), .2, .24, 'tie')
    b.mat('blackp').lathe([(0, -1.5), (.62, -1.5), (.66, -1.46), (.66, 1.5), (.62, 1.54), (0, 1.54)], (0, .2, 1.05), Y, seg=30); b.box((0, -1.55, .85), (1.36, .95, 1.25), ch=.06); [b.mat('rusty').lathe([(.665, -.03), (.68, -.03), (.68, .03), (.665, .03)], (0, y, 1.05), Y, seg=30) or b.mat('blackp').ring((0, y, 1.05), Y, .682, 26, .014) for y in (-.7, .3, 1.3)]
    b.mat('rusty').cyl((0, 1.45, 1.6), (0, 1.45, 4.3), .19, seg=18); b.mat('blackp').lathe([(.20, 4.3), (.27, 4.42), (.25, 4.42), (.18, 4.3)], (0, 1.45, 0), Z, seg=18); b.lathe([(0, 2.15), (.2, 2.1), (.27, 1.95), (.27, 1.6)][::-1], (0, .1, 0), Z, seg=18)
    b.mat('grey_iron').box((0, -2.04, .8), (.62, .05, .5), ch=.012); b.box((-.33, -2.07, .8), (.06, .06, .3)); b.cyl((.2, -2.10, .8), (.32, -2.10, .8), .015, seg=6); b.lathe([(0, 0), (.10, 0), (.10, .05), (0, .05)], (0, -2.04, 1.62), -Y, seg=16); b.tube([(0, .1, 2.12), (0, .1, 2.45), (.5, .1, 2.45), (1.2, .1, 2.2), (1.4, .1, .4)], .035)
    b.mat('coal' if 'coal' in DEFS else 'mirror_black'); [b.box((b.r.uniform(-1.6, -.9), b.r.uniform(-2.2, -.9), b.r.uniform(.02, .16)), [b.r.uniform(.05, .16)] * 3, rot=b.r.uniform(0, 3)) for _ in range(60)]; b.col((0, 0, 1.), (1.4, 4., 2.)); b.empty('smoke', (0, 1.45, 4.5))

def mud_pit(b):
    """The pit beside a well: banks of dug earth, grey drilling mud, planks over it."""
    def bank(u, v):
        t = u * 2 * pi; c, s = math.cos(t), math.sin(t); k = 1 / max(abs(c) ** 5 + abs(s) ** 5, 1e-6) ** .2; r = 1.75 + 1.25 * v; h = .52 * math.sin(pi * min(1, v * 1.02)) ** .8 * (1 + .16 * math.sin(5 * t) + .10 * math.sin(11 * t + 1)) - .16 * v ** 3
        return c * k * r * 1.18, s * k * r, h
    b.mat('soil_brown').grid(lambda u, v: bank(u, 1 - v), 90, 14, wu=16, wv=1.6); b.mat('mud').prism([(math.cos(t) * 2.25 / max(abs(math.cos(t)) ** 5 + abs(math.sin(t)) ** 5, 1e-6) ** .2, math.sin(t) * 1.95 / max(abs(math.cos(t)) ** 5 + abs(math.sin(t)) ** 5, 1e-6) ** .2) for t in [2 * pi * i / 44 for i in range(44)]], (0, 0, .15), X, Y, .02)
    for i in range(3): b.mat('floorwood').box((-.5 + i * .3, 0, .60 + b.r.uniform(-.01, .01)), (.27, 5.2, .05), rot=.02 * (i - 1), ch=.004)
    b.mat('rusty').tube([(3.4, .4, .5), (2.4, .4, .75), (1.6, .3, .62), (1.2, .3, .36)], .055); b.col((0, 0, .2), (5.2, 4.4, .5))

def pipe_line(b):
    """Ten metres of gathering line on the ground, with couplings: lay them end to end along Y."""
    for x, r, m in ((-.13, .045, 'rusty'), (.05, .06, 'railside')):
        pts = [(x + .035 * math.sin(i * 1.9 + x * 40), -5 + i, r + .015) for i in range(11)]; pts[0] = (x, -5, r + .015); pts[-1] = (x, 5, r + .015); b.mat(m).tube(pts, r)
        for y in (-2.0, 3.9): b.mat('grey_iron').cyl((x + .02, y - .1, r + .015), (x + .02, y + .1, r + .015), r + .016, seg=10)
    for y in (-4, -1, 2, 4.6): T(b, (-.35, y, .0), (.3, y + .05, .0), .12, .09, 'oldwood')

# ---------------------------------------------------------------- Dallas
def magnolia_tower(b):
    """The upper twenty-six floors of the Magnolia Building of 1922: two wings, an arch of seven floors between them, a heavy cornice, and nothing on the roof:
    the red horse came in 1934. z = 0 is the roof of the three floors that world_buildings_design.py builds under it."""
    F, N = 4.05, 26; H = F * N; HW, HD = 17.7, 9.6; CW, CD = 6.2, .4                  # half width, half depth; the court between the wings: half width, back wall
    r = random.Random(1922); lit = []; dark = []
    def face(o, u, W, z0, z1, bays, blind=()):
        """One flat front with a window in every bay and floor. u runs to the right as seen from outside."""
        o, u = V(o), V(u); n = u.cross(Z); w = W / bays; ww = min(1.45, w * .56); fl = round((z1 - z0) / F); holes = []
        for f in range(fl):
            for i in range(bays):
                if (i, f) in blind: continue
                x, z = w * (i + .5), f * F + .85; holes.append((x - ww / 2, z, x + ww / 2, z + 2.35)); c = o + u * x + Z * (z0 + z + 1.175) - n * .30; (lit if r.random() < .10 else dark).append((c, u, n, ww))
        b.mat('stone').wall(o + Z * z0, u, Z, W, z1 - z0, .34, holes, du=9., dv=9.)
        for i in range(bays + 1): x = min(max(w * i, .28), W - .28); b.beam(o + u * x + n * .07 + Z * z0, o + u * x + n * .07 + Z * (z1 - 1.2), .56 if i in (0, bays) else .34, .16, up=n)      # piers
        for f in range(1, fl): b.mat('stone').box(o + u * (W / 2) + n * .03 + Z * (z0 + f * F + .72), (W if abs(u.x) > .5 else .10, W if abs(u.y) > .5 else .10, .12))        # sills in one line
        for z, d, h in ((z0 + .2, .22, .4), (z0 + F * 2, .24, .45), (z1 - F * 3, .30, .5), (z1 - .9, .55, .35), (z1 - .5, .85, .45), (z1 - .1, .70, .3)): e = W + (2 * d if z > z1 - 1.2 else 0); b.box(o + u * (W / 2) + n * (d / 2 - .1) + Z * z, (e if abs(u.x) > .5 else d + .2, e if abs(u.y) > .5 else d + .2, h), ch=.03)
        for i in range(int(W / .62)): x = .31 + i * .62; b.box(o + u * x + n * .38 + Z * (z1 - 1.22), (.26, .34, .36) if abs(u.x) > .5 else (.34, .26, .36))      # brackets under the cornice
    face((-HW, -HD, 0), (1, 0, 0), HW - CW, 0, H, 4); face((CW, -HD, 0), (1, 0, 0), HW - CW, 0, H, 4); face((-CW, CD, 0), (1, 0, 0), 2 * CW, 0, H, 4)
    face((-CW, -HD, 0), (0, 1, 0), HD + CD, 0, H, 3); face((CW, CD, 0), (0, -1, 0), HD + CD, 0, H, 3)
    face((HW, -HD, 0), (0, 1, 0), 2 * HD, 0, H, 7); face((-HW, HD, 0), (0, -1, 0), 2 * HD, 0, H, 7); face((HW, HD, 0), (-1, 0, 0), 2 * HW, 0, H, 13)
    # The arch: a bridge of offices, open below in a round arch.
    z0, z1, R = F * 14, F * 21, 5.4; y0, y1 = -HD + .9, -HD + 4.4; zc = z0 + .2
    for y, n in ((y0, -1), (y1, 1)):
        arc = [(math.cos(t) * R, zc + math.sin(t) * R - z0) for t in [pi * i / 40 for i in range(41)]]; out = [(CW, 0)] + arc + [(-CW, 0), (-CW, F * 2.2), (CW, F * 2.2)]; b.mat('stone').prism(out, (0, y - n * .17 * -1, z0), X, Z, .34)
        w = 2 * CW; b.wall((-CW, y, z0 + F * 2.2) if n < 0 else (CW, y, z0 + F * 2.2), (1, 0, 0) if n < 0 else (-1, 0, 0), Z, w, z1 - z0 - F * 2.2, .34, [(w / 4 * (i + .5) - .7, f * F + .6, w / 4 * (i + .5) + .7, f * F + 2.95) for i in range(4) for f in range(4)], du=9., dv=9.)
        for i in range(4):
            for f in range(4): dark.append((V((-CW + w / 4 * (i + .5), y - n * .30, z0 + F * 2.2 + f * F + 1.775)), V((1, 0, 0)), V((0, n, 0)), 1.4))
        for z, d in ((z1 - .3, .6), (z1 - .75, .4), (z0 + F * 2.2, .3)): b.mat('stone').box((0, y + n * d / 2, z), (w, d + .2, .42), ch=.03)
        for i in range(25): t = pi * (i + .5) / 25; b.at(math.cos(t) * (R + .32), y + n * .12, zc + math.sin(t) * (R + .32), ry=-t).box((0, 0, 0), (.64, .3, .66), ch=.03); b.pop()
    for i in range(40): t0, t1 = pi * i / 40, pi * (i + 1) / 40; p, q = V((math.cos(t0) * R, 0, zc + math.sin(t0) * R)), V((math.cos(t1) * R, 0, zc + math.sin(t1) * R)); c = (p + q) / 2; b.at(c.x, (y0 + y1) / 2, c.z, ry=-(t0 + t1) / 2).box((.10, 0, 0), (.2, y1 - y0, (q - p).length + .02)); b.pop()
    b.mat('tar').box((0, (y0 + y1) / 2, z1 - .05), (2 * CW, y1 - y0, .3)); b.box((0, (HD + CD) / 2, H - .35), (2 * HW - .6, HD - CD - .5, .3)); [b.box((s * (HW + CW) / 2, (CD - HD) / 2, H - .35), (HW - CW - .5, HD + CD, .3)) for s in (-1, 1)]
    # Pavilions with tiled roofs on both wings, the lift house behind. Room for a sign that is not there yet.
    for s in (-1, 1):
        x = s * (HW + CW) / 2; w, d = 7.4, 8.6; y = -HD + 5.4; b.mat('stone').box((x, y, H + 1.9), (w, d, 4.4), grid=False); [b.mat('mirror_black').box((x + (i - 1) * 2.1, y - d / 2 - .01, H + 1.9), (1.2, .04, 2.6)) for i in range(3)]; b.mat('stone').box((x, y, H + 4.2), (w + 1.1, d + 1.1, .4), ch=.05)
        e = .55; A = [V((x - w / 2 - e, y - d / 2 - e, H + 4.4)), V((x + w / 2 + e, y - d / 2 - e, H + 4.4)), V((x + w / 2 + e, y + d / 2 + e, H + 4.4)), V((x - w / 2 - e, y + d / 2 + e, H + 4.4))]; t = [V((x, y - 1.2, H + 7.2)), V((x, y + 1.2, H + 7.2))]
        for p, q, u, v in ((A[0], A[1], t[0], t[0]), (A[1], A[2], t[1], t[0]), (A[2], A[3], t[1], t[1]), (A[3], A[0], t[0], t[1])): b.mat('claytile').grid(lambda a, c, p=p, q=q, u=u, v=v: p.lerp(q, a).lerp(v.lerp(u, a), c), 10, 6, wu=(q - p).length, wv=4.5)
    b.mat('brick_buff').box((0, 5.4, H + 2.3), (11., 6., 5.2), grid=False); b.mat('tar').box((0, 5.4, H + 5.0), (11.4, 6.4, .3)); b.mat('iron').cyl((0, 5.4, H + 5.), (0, 5.4, H + 16.), .07, seg=8)
    for key, L in (('mirror_black', dark), ('window_lit', lit)):
        for c, u, n, ww in L: b.mat(key).box(c, (ww + .1 if abs(u.x) > .5 else .04, ww + .1 if abs(u.y) > .5 else .04, 2.5), ch=0)
    for c, u, n, ww in dark + lit: b.mat('metal_trim').box(c + n * .05, (ww if abs(u.x) > .5 else .07, ww if abs(u.y) > .5 else .07, .09), ch=0)      # meeting rail of the sashes
    b.col((-(HW + CW) / 2, 0, H / 2), (HW - CW, 2 * HD, H)); b.col(((HW + CW) / 2, 0, H / 2), (HW - CW, 2 * HD, H)); b.col((0, (HD + CD) / 2, H / 2), (2 * CW, HD - CD, H))

def magnolia_foot(b):
    """The core of the three lower floors, behind the rooms one sees through their windows. It carries the tower when one looks from the country, where the real floors are not
    loaded. z = 0 is again their roof."""
    b.mat('stone').box((0, 0, -7.), (29.4, 13.2, 13.8), grid=False)

def court_turret(b):
    """One of the round corner towers of the old red courthouse: from the ground past the roof, with a tall cone. Coloured by the building it stands at."""
    H = 11.6; b.mat('stone').lathe([(1.95, -1.6), (1.95, .55), (1.80, .75), (1.70, .8), (1.70, 4.9), (1.82, 5.0), (1.82, 5.25), (1.70, 5.35), (1.70, 9.4), (1.86, 9.55), (1.86, 9.8), (1.74, 9.9), (1.74, H - .5), (2.02, H - .25), (2.02, H)], seg=30)
    for z0, h, k in ((1.5, 2.3, 5), (6.1, 2.3, 5), (10.0, .95, 9)):
        for i in range(k): t = -pi / 2 + (i - (k - 1) / 2) * (2 * pi / (k + 3) if k < 9 else .62); p = turn(1.71, t, z0 + h / 2); b.mat('mirror_black').box(p, (.05, .55 if k < 9 else .4, h), rot=t, ch=0); b.mat('stone').box(turn(1.73, t, z0 - .08), (.16, .78, .14), rot=t); b.box(turn(1.73, t, z0 + h + .10), (.16, .78, .22), rot=t)
    b.mat('claytile').lathe([(2.12, H - .02), (1.55, H + 1.5), (.75, H + 4.0), (.06, H + 6.1)], seg=30); b.mat('copper').lathe([(.10, H + 6.0), (.16, H + 6.2), (.05, H + 6.35), (.04, H + 7.1), (.0, H + 7.3)], seg=10); b.col((0, 0, H / 2), (3.0, 3.0, H + 2))

def court_gable(b):
    """The middle of the courthouse front: a deep round arch before the doors, a row of columns above it, a gable with a rose window. y = 0 is the wall of the house behind."""
    R, W, D, t = 1.95, 4.4, 1.15, .5; arc = [(math.cos(a) * R, 2.35 + math.sin(a) * R) for a in [pi * i / 32 for i in range(33)]]; y = -D + t / 2
    b.mat('stone').prism([(W, 0), (W, 4.95), (-W, 4.95), (-W, 0), (-R, 0)] + arc[::-1] + [(R, 0)], (0, y, 0), X, Z, t); b.wall((-W, -D, 4.95), X, Z, 2 * W, 4.0, t, [(.9, .5, 2 * W - .9, 2.75)], du=9., dv=9.)
    for s in (-1, 1): b.wall((s * W, -D, 0) if s > 0 else (-W, 0, 0), (0, s, 0), Z, D, 8.95, .4, du=9., dv=9.); b.box((s * (W - .35), -D - .10, 4.4), (.7, .22, 8.8), ch=.02)
    for i in range(17): a = pi * (i + .5) / 17; b.mat('stone_dark' if i % 2 else 'stone'); b.at(math.cos(a) * (R + .34), -D - .04, 2.35 + math.sin(a) * (R + .34), ry=-a).box((0, 0, 0), (.68, .16, .41), ch=.015); b.pop()
    for s in (-1, 1): b.mat('stone_dark'); [b.lathe([(.20, 0), (.20, .16), (.13, .22), (.13, 2.0), (.22, 2.16), (.22, 2.34)], (s * (R + .02 + k * .30), -D + .10 - k * .22, 0), Z, seg=16) for k in (0, 1)]
    for i in range(5): b.mat('stone_dark').lathe([(.17, 0), (.17, .14), (.11, .2), (.11, 1.85), (.19, 2.02), (.19, 2.25)], (-2.8 + i * 1.4, -D + .22, 5.45), Z, seg=14)
    b.mat('stone'); [b.box((0, -D - .10, z), (2 * W + .3, .26, h), ch=.03) for z, h in ((4.98, .26), (5.38, .14), (7.82, .22), (8.95, .34))]
    b.prism([(-W - .1, 0), (W + .1, 0), (0, 5.0)], (0, y, 9.1), X, Z, t); [b.box(((k - (n - 1) / 2) * .52, -D - .06, 9.45 + j * .52), (.44, .1, .44), ch=.01) for j, n in ((0, 15), (4, 7)) for k in range(n) if j or abs(k - 7) > 3]
    for s in (-1, 1): b.beam((s * (W + .35), -D + .15, 8.98), (0, -D + .15, 14.32), .95, .26, up=Y); b.box((s * (W + .1), -D + .12, 9.2), (.8, .8, 1.0), ch=.04); b.mat('claytile').grid(lambda u, v, s=s: (s * (W + .2) * (1 - v), (-D + .2 + 4.6 * u) * 1. if s > 0 else (-D + 4.8 - 4.6 * u), 9.15 + 4.95 * v), 8, 10, wu=4.6, wv=6.7); b.mat('stone')
    o = V((0, -D - .02, 10.75)); b.mat('mirror_black').cyl(o, o + Y * -.02, 1.0, seg=30); b.mat('stone_dark').lathe([(.98, 0), (1.0, .10), (1.28, .12), (1.30, 0)], o, -Y, seg=30); [b.beam(o + V((math.cos(a) * .2, -.05, math.sin(a) * .2)), o + V((math.cos(a) * 1.0, -.05, math.sin(a) * 1.0)), .07, .06) for a in [2 * pi * i / 10 for i in range(10)]]; b.lathe([(0, 0), (.24, 0), (.24, .08), (0, .08)], o, -Y, seg=20)
    b.mat('stone').lathe([(.16, 14.2), (.26, 14.5), (.10, 14.75), (.16, 14.95), (0, 15.2)], (0, -D + .15, 0), Z, seg=12)
    for i in range(3): b.mat('stone_dark').box((0, -D - .2 - .32 * i, -.02 - .15 * i), (2 * R + 1.2 + .3 * i, .9, .16), ch=.015)
    [b.col((s * 3.2, -D / 2, 4.5), (2.3, D, 9)) for s in (-1, 1)]; b.col((0, -D / 2, 7.), (4.2, D, 4.4))

# ---------------------------------------------------------------- small towns
def mud_ruts(b):
    """Ten metres of wheel tracks in wet ground, along Y; ends and edges dive under the grass."""
    r = random.Random(4); ss = lambda x: max(0, min(1, x)) ** 2 * (3 - 2 * max(0, min(1, x)))
    def f(u, v):
        x, y = (u - .5) * 3.7, (v - .5) * 10.6; w = .09 * math.sin(y * .9) + .04 * math.sin(y * 2.7); edge = ss((1.85 - abs(x)) / .5) * ss((5.3 - abs(y)) / .5); d = min(abs(x - w - .72), abs(x - w + .72))
        return x + w, y, -.16 + edge * (.225 + .035 * math.exp(-((d - .24) / .09) ** 2) - .10 * math.exp(-(d / .13) ** 4) + .012 * math.sin(x * 9 + y * 3) * math.sin(y * 4.3))
    b.mat('mud').grid(f, 74, 150, wu=3.7, wv=10.6)
    for y, s, L in ((-3.1, -1, 1.5), (.7, 1, 2.1), (3.2, -1, 1.1)): w = .09 * math.sin(y * .9) + .04 * math.sin(y * 2.7); b.mat('mirror_black').prism([(math.cos(a) * .13, math.sin(a) * L / 2) for a in [2 * pi * i / 24 for i in range(24)]], (w * 2 + s * .72, y, -.004), X, Y, .01)
    for y in (-1.4, -1.05, -.7): b.mat('floorwood').box((r.uniform(-.1, .1), y, .085), (2.6, .27, .05), rot=r.uniform(-.06, .06), ch=.004)

def laundry_line(b):
    """Two posts, a rope that sags, and a family's washing."""
    for s in (-1, 1): T(b, (s * 2.4, 0, -.3), (s * 2.42, .02, 2.05), .09, .09, 'oldwood'); T(b, (s * 2.42, -.35, 1.98), (s * 2.42, .35, 1.98), .06, .07, 'oldwood')
    top = lambda x, y: 1.98 - .16 * (1 - (x / 2.4) ** 2)
    for y in (-.28, .28): b.mat('rope').tube([(-2.42 + 4.84 * i / 12, y, top(-2.42 + 4.84 * i / 12, y)) for i in range(13)], .007, curve=False)
    def cloth(x0, w, h, y, m, k, cut=None):
        """cut(u, v) says how far the sides are pulled in at this height."""
        def f(u, v):
            q = cut(v) if cut else 1.; x = x0 + w * (.5 + (u - .5) * q); return x, y + .035 * math.sin(u * 9 + k) * v + .10 * v * v * math.sin(k * 2.1), top(x, y) + .01 - h * v - .015 * math.sin(u * 6.28 * 2)
        b.mat(m).grid(f, 26, 22, two=True, wu=w, wv=h)
    shirt = lambda v: 1.0 if v < .22 else .62
    cloth(-2.2, 1.45, 1.25, -.28, 'canvas_b', 1); cloth(-.55, .85, .8, -.28, 'curtain', 2, shirt); cloth(.5, .8, .78, -.28, 'canvas', 3, shirt); cloth(1.45, .30, .95, -.28, 'sign_blue', 4); cloth(1.78, .30, .95, -.28, 'sign_blue', 4.3)
    cloth(-2.1, .5, .55, .28, 'curtain', 5); cloth(-1.4, .5, .55, .28, 'canvas_b', 6); cloth(-.6, 1.5, 1.2, .28, 'canvas_b', 7); cloth(1.2, .75, .75, .28, 'sign_red', 8, shirt)

def washtub_yard(b):
    """A galvanized tub on a bench, a washboard, a bucket."""
    for y in (-.17, .17): b.mat('oldwood').box((0, y, .45), (1.05, .30, .035), rot=.01, ch=.004)
    [T(b, (sx * .42, sy * .24, 0), (sx * .40, sy * .20, .44), .055, .055, 'oldwood') for sx in (-1, 1) for sy in (-1, 1)]; [T(b, (sx * .41, -.24, .16), (sx * .41, .24, .16), .03, .06, 'oldwood') for sx in (-1, 1)]
    o = (-.06, 0, .468); b.mat('galv').lathe([(0, .006), (.27, 0), (.285, .02), (.335, .27), (.350, .275), (.350, .295), (.330, .292), (.278, .03), (0, .026)], o, Z, seg=30); b.lathe([(.304, .10), (.312, .108), (.306, .116)], o, Z, seg=30); b.mat('mirror_black').cyl((-.06, 0, .66), (-.06, 0, .665), .318, seg=30)
    for s in (-1, 1): b.mat('railside').tube([(-.06 + s * .335, -.07, .70), (-.06 + s * .385, -.06, .72), (-.06 + s * .385, .06, .72), (-.06 + s * .335, .07, .70)], .007)
    b.at(.03, .10, .56, rx=-.35); b.mat('oldwood'); [b.box((s * .15, 0, .16), (.03, .025, .62), ch=.003) for s in (-1, 1)]; b.box((0, 0, .42), (.30, .02, .10), ch=.003); b.mat('galv').grid(lambda u, v: ((u - .5) * .28, -.008 - .006 * math.sin(v * 2 * pi * 14), .02 + .34 * v), 2, 110, two=True, wu=.28, wv=.4); b.pop()
    b.mat('galv').lathe([(0, .01), (.10, 0), (.14, .25), (.147, .25), (.147, .262), (.134, .255), (.097, .012), (0, .02)], (.74, -.12, 0), Z, seg=22); b.mat('railside').tube([(.60, -.12, .25), (.62, -.16, .12), (.74, -.27, .06), (.86, -.16, .12), (.88, -.12, .25)], .004)

def cotton_bale(b):
    """Five hundred pounds of cotton in jute, held by six iron bands; the ends burst a little."""
    def skin(u, v):
        t = u * 2 * pi; c, s = math.cos(t), math.sin(t); k = 1 / (abs(c) ** 7 + abs(s) ** 7) ** (1 / 7); y = (v - .5) * .80; belly = 1 + .035 * abs(math.cos(y / .80 * pi * 6)) - .10 * abs(y / .40) ** 7
        return c * k * .69 * belly + .008 * math.sin(y * 31 + t * 5), y, .40 + s * k * .385 * belly
    b.mat('canvasbag').grid(lambda u, v: skin(1 - u, v), 90, 34, wu=4.2, wv=.8)
    for y in (-1, 1): b.mat('white').grid(lambda p, q, y=y: ((p - .5) * y * -1.26, y * (.375 + .035 * math.sin(p * 17 + q * 9) * math.sin(q * 13) * math.sin(p * pi) * math.sin(q * pi) + .03 * math.sin(p * pi) * math.sin(q * pi)), .05 + .70 * q), 26, 16, wu=1.3, wv=.7)
    for i in range(6): y = -.333 + i * .1333; b.mat('rusty').tube([V(skin(j / 28, y / .80 + .5)) * 1. + V((0, 0, 0)) for j in range(29)], .007, curve=False)
    b.col((0, 0, .4), (1.38, .8, .8))

def flag_48(b):
    """The flag of forty-eight stars, for the poles of public houses: origin at the foot of kit piece flag_pole_roof, wind from the south."""
    L, H, z0 = 2.5, 1.5, 4.35; g = lambda x, z: V((.06 + x * .97, .16 * math.sin(x * 2.6) * min(1, x * 1.4) + .03 * math.sin(x * 7 + z * 3), z0 + H * z - .10 * x * x))
    for i in range(13):
        a, c = i / 13, (i + 1) / 13; x0 = L * .4 if i >= 6 else 0.; b.mat('sign_red' if i % 2 == 0 else 'canvas_b').grid(lambda u, v, a=a, c=c, x0=x0: g(x0 + (L - x0) * u, a + (c - a) * v), 26, 1, two=True, wu=L, wv=.1)
    b.mat('sign_blue').grid(lambda u, v: g(L * .4 * u, 6 / 13 + 7 / 13 * v), 14, 6, two=True, wu=1., wv=.8); b.mat('canvas_b')
    for i in range(8):
        for j in range(6): c = g(L * .4 * (i + .5) / 8, 6 / 13 + 7 / 13 * (j + .5) / 6); b.prism([(math.cos(pi / 2 + k * pi / 5) * (.045 if k % 2 == 0 else .018), math.sin(pi / 2 + k * pi / 5) * (.045 if k % 2 == 0 else .018)) for k in range(10)], c, X, Z, .012)

VIEW = lambda r, z=2.: [((-r * .8, -r * 1.05, z + r * .16), (0, 0, z), 50)]
ITEMS = dict(
    mud_ground=(mud_ground, dict(views=[((-7, -11, 4.5), (0, 0, 0), 40)], target=26000, mud=.05, dust=.1, ground=None, tags=['oil', 'ground'], notes='Mud, crude and a plank road, about 12 x 15 m; edges lie 16 cm deep.')),
    pipe_stack=(pipe_stack, dict(views=VIEW(6.5, .5), target=70000, tags=['oil', 'metal'], notes='25 lengths of casing on sleepers.')), gas_flare=(gas_flare, dict(views=[((-5, -9, 3.4), (.4, 0, 4.2), 32)], target=30000, tags=['oil', 'landmark', 'fire'], notes='flame is a part of its own; light at socket flame.')),
    oil_tank_wood=(oil_tank_wood, dict(views=VIEW(8, 1.9), target=70000, tags=['oil', 'structure', 'wood'], notes='250 barrel stave tank.')), boiler_steam=(boiler_steam, dict(views=VIEW(6, 1.7), target=60000, tags=['oil', 'metal'], notes='Rig boiler on skids, smoke at socket smoke.')),
    mud_pit=(mud_pit, dict(views=[((-5, -7, 3.4), (0, 0, .2), 40)], target=30000, mud=.2, tags=['oil', 'ground'], notes='Earth banks, drilling mud, planks.')), pipe_line=(pipe_line, dict(views=[((-3, -7.5, 1.6), (0, -1, 0), 40)], target=16000, mud=.1, tags=['oil', 'modular'], notes='10 m along Y, end to end.')),
    magnolia_tower=(magnolia_tower, dict(views=[((-105, -150, 4), (0, 0, 58), 34), ((-30, -46, 70), (0, -3, 74), 28)], target=200000, mud=.2, dust=.35, ground=None, ao=3., area='props', surfaces='buildings/materials.json', tags=['landmark', 'building'], notes='Floors 4 to 29, 105 m; stands on dallas_magnolia. Always loaded.')),
    magnolia_foot=(magnolia_foot, dict(views=VIEW(60, -5), target=3000, ground=None, surfaces='buildings/materials.json', tags=['landmark', 'building', 'distant'], notes='Core of floors 1 to 3 of dallas_magnolia. Always loaded.')), court_turret=(court_turret, dict(views=VIEW(17, 8), target=50000, surfaces='buildings/materials.json', tags=['building'], notes='Corner tower of the Dallas courthouse; slot stone takes the colour of the house.')),
    court_gable=(court_gable, dict(views=[((-8, -16, 4), (0, 0, 6.5), 36)], target=60000, surfaces='buildings/materials.json', tags=['building'], notes='Entrance and gable of the Dallas courthouse, 1.15 m deep.')),
    mud_ruts=(mud_ruts, dict(views=[((-3, -7, 2.2), (0, 0, 0), 36)], target=24000, mud=.05, dust=.1, ground=None, tags=['ground', 'modular'], notes='Wheel tracks, 10 m along Y.')),
    washtub_yard=(washtub_yard, dict(views=[((-1.3, -2.4, 1.4), (.1, 0, .45), 40)], target=26000, mud=.3, tags=['yard', 'metal'], notes='Tub, bench, washboard, bucket.')),
    cotton_bale=(cotton_bale, dict(views=[((-1.6, -2.6, 1.3), (0, 0, .4), 42)], target=16000, tags=['farm', 'railway'], notes='1.38 x 0.8 x 0.79 m.')),
    laundry_line=(laundry_line, dict(views=[((-2.2, -5.2, 1.7), (0, 0, 1.2), 34)], target=24000, mud=.3, dust=.2, surfaces='buildings/materials.json', tags=['yard', 'cloth'], notes='5 m, washing on two ropes.')),
    flag_48=(flag_48, dict(views=[((-2, -6, 4.6), (1.2, 0, 5.0), 45)], target=8000, mud=.1, dust=.1, ground=None, surfaces='buildings/materials.json', tags=['civic', 'cloth'], notes='Stands with flag_pole_roof.')))
