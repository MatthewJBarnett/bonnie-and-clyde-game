"""Bridges, biplane, hangar, grain elevator, prison tower and gate."""
from structures import *
def truss_bridge(b, rail_=False):
    """Pratt through truss, 38.4 m span, 6.4 m between trusses; deck top z=0. Origin mid-span."""
    n, P, W, H = 7, 5.486, 6.4, 7.2; L = n * P; h = L / 2; m = 'bridgepaint'; zb = -.75; ys = [-h + i * P for i in range(n + 1)]
    pl = lambda p, w, hh, s: b.mat(m).prism([(-w / 2, -hh / 2), (w / 2, -hh / 2), (w / 2, hh * .2), (w * .28, hh / 2), (-w * .28, hh / 2), (-w / 2, hh * .2)], p, Y, Z, .014)
    for s in (-1, 1):
        x = s * W / 2
        for i in range(n): lace(b, (x, ys[i], zb), (x, ys[i + 1], zb), X, .30, .5, m) if 0 else [b.mat(m).beam((x + q * .13, ys[i], zb), (x + q * .13, ys[i + 1], zb), .02, .20, up=Z) for q in (-1, 1)]     # eye bars
        for i in range(1, n - 1): lace(b, (x, ys[i], H), (x, ys[i + 1], H), X, .34, .38, m); b.box((x, (ys[i] + ys[i + 1]) / 2, H + .125), (.42, P, .012))
        lace(b, (x, ys[0], zb), (x, ys[1], H), X, .34, .38, m); lace(b, (x, ys[n], zb), (x, ys[n - 1], H), X, .34, .38, m)
        for i in range(1, n): lace(b, (x, ys[i], zb), (x, ys[i], H), X, .24, .34, m)
        for i in range(1, n - 1):
            a, c = ((ys[i], ys[i + 1]) if i < (n - 1) / 2 else (ys[i + 1], ys[i])) if i != (n - 1) / 2 else (ys[i], ys[i + 1])
            [b.mat(m).beam((x + q * .10, a, H), (x + q * .10, c, zb), .018, .10, up=X.cross(Y)) for q in (-1, 1)]
            if i == n // 2: [b.beam((x + q * .06, c, H), (x + q * .06, a, zb), .018, .08) for q in (-1, 1)]
        for i in range(n + 1):
            for z in ((zb, H) if 0 < i < n else (zb,)): [pl((x + q * .19, ys[i], z), .95, .85, s) for q in (-1, 1)]; b.mat('grey_iron').cyl((x - .24, ys[i], z), (x + .24, ys[i], z), .07, seg=14); b.cyl((x - .26, ys[i], z), (x + .26, ys[i], z), .045, seg=6); [b.mat(m).rivet((x + q * .198, ys[i] + dy, z + dz), X * q, .015) for q in (-1, 1) for dy in (-.38, -.25, .25, .38) for dz in (-.32, -.2, -.05, .08)]
    for i in range(n + 1):   # floor beams, stringers
        b.mat(m).beam((-W / 2, ys[i], zb + .1), (W / 2, ys[i], zb + .1), .22, .62, 'I', t=.018); [b.rivets((-W / 2 + .2, ys[i] + q * .11, zb + .37), (W / 2 - .2, ys[i] + q * .11, zb + .37), .15, Z, .014) for q in (-1, 1)]
        if 0 < i < n: lace(b, (-W / 2, ys[i], H), (W / 2, ys[i], H), Y, .22, .4, m); [b.mat(m).beam((s * (W / 2 - .15), ys[i], H - 1.3), (s * (W / 2 - 1.4), ys[i], H - .1), .09, .09, 'L') for s in (-1, 1)]
        if 0 < i < n - 1: [b.beam((-W / 2, ys[i + a], H), (W / 2, ys[i + 1 - a], H), .08, .08, 'L') for a in (0, 1)]
    for x in (-2.4, -1.44, -.48, .48, 1.44, 2.4): b.mat(m).beam((x, -h, zb + .42), (x, h, zb + .42), .14, .30, 'I', t=.012)
    if not rail_:
        k = int(L / .245)
        for i in range(k): y = -h + (i + .5) * L / k; b.mat('tie').box((b.r.uniform(-.03, .03), y, -.135 + b.r.uniform(-.006, .006)), (5.7 + b.r.uniform(-.06, .06), L / k - b.r.uniform(.006, .02), .09), ch=.010)
        for s in (-1, 1):
            for j in range(4): b.mat('floorwood'); [b.box((s * (1.05 + (j - 1.5) * .235), -h + (q + .5) * L / 9, -.062 + b.r.uniform(-.004, .004)), (.225, L / 9 - .012, .05), ch=.006) for q in range(9)]
            b.mat('tie').box((s * 2.75, 0, .0), (.18, L, .18), ch=.015); [T(b, (s * 2.92, y, zb + .3), (s * 2.92, y, 1.05), .1, .1, 'whitewood') for y in ys[1:-1] + [y + P / 2 for y in ys[:-1]]]; [T(b, (s * 2.88, -h, z), (s * 2.88, h, z), .05, .15, 'whitewood') for z in (.55, .98)]
    for q in (-1, 1):   # portal bracing with date plate
        y = ys[1] if q < 0 else ys[-2]; lace(b, (-W / 2, y, H - .85), (W / 2, y, H - .85), Y, .2, .3, m); [b.mat(m).beam((-W / 2 + .3 + i * .58, y + q * .1, H - .85), (-W / 2 + .3 + (i + 1) * .58, y + q * .1, H), .05, .05, 'L') for i in range(10)]; [b.beam((-W / 2 + .3 + (i + 1) * .58, y + q * .1, H - .85), (-W / 2 + .3 + i * .58, y + q * .1, H), .05, .05, 'L') for i in range(10)]
        b.mat('grey_iron').box((0, y + q * .22, H - .42), (1.3, .03, .5), ch=.01); f = X if q < 0 else -X; b.text('RED RIVER BRIDGE', (0, y + q * .236, H - .34), f, Z, .09); b.text('1914', (0, y + q * .236, H - .58), f, Z, .13)
        for s in (-1, 1): b.mat('concrete').box((s * W / 2, q * h, -1.6), (1.4, 1.3, .9), ch=.05); b.mat('grey_iron').box((s * W / 2, q * h, -1.04), (.8, .7, .16), ch=.02)
    b.col((0, 0, -.25), (W, L, .4)); [b.col((s * W / 2, 0, .5), (.4, L, 2.2)) for s in (-1, 1)]; [b.col((s * W / 2, y, 3.4), (.4, .4, 7.2)) for s in (-1, 1) for y in ys[1:-1]]; b.col((0, 0, H), (W + .4, L - 2 * P, .3)); b.empty('end_f', (0, -h, 0)); b.empty('end_r', (0, h, 0))
def bridge_pier(b):
    H = 9.; prof = [(-4.6, -1.1), (4.6, -1.1), (5.5, 0), (4.6, 1.1), (-4.6, 1.1), (-5.5, 0)]; V8 = []
    for z0, z1, k0, k1 in ((-H, -.95, 1.18, 1.0),):
        n = 14; vs = []; fs = []; uv = []
        for j in range(n + 1): t = j / n; k = lerp(k0, k1, t); vs += [(x * k, y * k, lerp(z0, z1, t)) for x, y in prof]
        for j in range(n):
            for i in range(6): a = j * 6 + i; c = j * 6 + (i + 1) % 6; fs.append((a, c, c + 6, a + 6)); l = math.dist(prof[i], prof[(i + 1) % 6]); z = [lerp(z0, z1, j / n), lerp(z0, z1, (j + 1) / n)]; uv.append([(0, z[0]), (l, z[0]), (l, z[1]), (0, z[1])])
        b.mat('concrete').add(vs, fs, uv)
    b.prism([(x * 1.06, y * 1.12) for x, y in prof], (0, 0, -.72), X, Y, .5); b.col((0, 0, -H / 2), (10, 2.4, H))
def trestle(b, H=9., deck=True):
    """Timber pile trestle, two bents 5 m apart (10 m module); z=0 is top of rail when a track_open sits on it."""
    top = -.36; ground = top - H
    for y in (-2.5, 2.5):
        zc = top - .95
        for x0, x1 in ((-.55, -.75), (.55, .75), (-1.25, -2.2), (1.25, 2.2), (-1.55, -3.4), (1.55, 3.4)): b.mat('tie').cyl((x1, y + b.r.uniform(-.03, .03), ground - .4), (x0, y, zc), .20, r2=.165, seg=16)
        T(b, (-2.1, y, zc + .17), (2.1, y, zc + .17), .36, .36, 'tie'); hz = H / 3
        for i in range(3):
            z0, z1 = ground + .3 + i * (H - 1.2) / 3, ground + .3 + (i + 1) * (H - 1.2) / 3; w = lambda z: lerp(3.35, 1.5, (z - ground) / (H - 1.0)); q = -1 if i % 2 else 1
            for k in (-1, 1): T(b, (-w(z0) * k, y + k * .24, z0), (w(z1) * k, y + k * .24, z1), .09, .26, 'tie', up=Z); [b.mat('railside').cyl((x, y + k * .285, z), (x, y + k * .31, z), .028, seg=6) for x, z in ((-w(z0) * k * .95, z0 + .05), (w(z1) * k * .95, z1 - .05))]
            if i: [T(b, (-w(z0) - .1, y + k * .25, z0 - .05), (w(z0) + .1, y + k * .25, z0 - .05), .1, .25, 'tie') for k in (-1, 1)]
    for s in (-1, 1):
        for k in (-1, 0, 1): T(b, (s * G + k * .22, -5, top - .38), (s * G + k * .22, 5, top - .38), .2, .42, 'tie')
        for z0, z1, xx in ((ground + .5, top - 1.4, 0),): T(b, (s * lerp(3.4, 1.55, .15), -2.5, ground + H * .15), (s * lerp(3.4, 1.55, .75) , 2.5, ground + H * .75), .09, .24, 'tie'); T(b, (s * lerp(3.4, 1.55, .45), -5., ground + H * .45), (s * lerp(3.4, 1.55, .45), 5., ground + H * .45), .1, .25, 'tie')
    if deck: ties(b, 10, 22, w=2.75, jitter=.4); [rail(b, s * (G + .036), -5, 5, joint=(s * 2.4)) for s in (-1, 1)]; [b.mat('tie').box((s * 1.24, 0, -.13), (.2, 10, .13), ch=.012) for s in (-1, 1)]
    b.col((0, 0, -.6), (2.8, 10, .9)); [b.col((0, y, ground + H * .3), (5.6, .5, H * .75)) for y in (-2.5, 2.5)]

def foil(c, n=16, t=.09):
    up = []; lo = []
    for i in range(n + 1): x = (1 - math.cos(pi * i / n)) / 2; th = t / .2 * (.2969 * math.sqrt(x) - .126 * x - .3516 * x * x + .2843 * x ** 3 - .1015 * x ** 4); cm = .05 * 4 * x * (1 - x); up.append((x * c, (cm + th) * c)); lo.append((x * c, (cm - th * .7) * c))
    return up, lo
def wing(b, y0, z0, x0, x1, c, tip=True, m='fabric_y', c0=0., c1=1., ribs=.33, dih=.02, tipr=.9):
    """Fabric wing between x0 and x1 (|x| outward), leading edge at y0 facing -Y; fabric sags between the ribs. c0..c1 chord range."""
    sg = 1 if x1 > x0 else -1; n = max(2, round(abs(x1 - x0) / ribs)); up, lo = foil(c); pts = up[::-1] + lo[1:]; pts = [(u, w) for u, w in pts if c0 * c - 1e-6 <= u <= c1 * c + 1e-6]; K = 6; N = n * K; k = len(pts)
    if c0 > 0: pts = [(u, w) for u, w in up[::-1] if u >= c0 * c] + [(c0 * c, up[8][1] * .2 + .0)] + [(u, w) for u, w in lo if u >= c0 * c]; k = len(pts)
    if c1 < 1: pts = [(c1 * c, .012)] + [(u, w) for u, w in up[::-1] if u <= c1 * c] + [(u, w) for u, w in lo[1:] if u <= c1 * c] + [(c1 * c, .004)]; k = len(pts)
    def f(a, q):
        i = min(k - 2, int(q * (k - 1))); t = q * (k - 1) - i; u, w = [lerp(pts[i][j], pts[i + 1][j], t) for j in (0, 1)]; s = a * n; fr = s - math.floor(s); sag = 1 - .10 * (4 * fr * (1 - fr)) ** .8; sag = 1 if u < .03 * c else sag; x = lerp(x0, x1, a); e = 1.
        if tip: d = (abs(x1) - abs(x)) / tipr; e = math.sqrt(max(0.0004, 1 - (1 - min(1, d)) ** 2)); mid = .42 * c; u = mid + (u - mid) * e
        return (x, y0 + u, z0 + abs(x) * dih + w * sag * (.25 + .75 * e))
    b.mat(m)
    b.grid(f, N, (k - 1), wu=abs(x1 - x0), wv=2 * c) if sg < 0 else b.grid(lambda a, q: f(a, 1 - q), N, (k - 1), wu=abs(x1 - x0), wv=2 * c)
    for i in range(n + 1):  # rib tapes
        x = lerp(x0, x1, i / n); 
        if tip and abs(x1) - abs(x) < .12: continue
        b.tube([V(f(i / n, q / 24)) + V((0, 0, .002 if q < 12 else -.002)) for q in range(0, 25)], .004, seg=6, curve=False)
    for a in (0,) if tip else (0, 1): P = [f(a, q / (k - 1)) for q in range(k)]; b.add(P, [tuple(range(k))] if (a == 0) == (sg < 0) else [tuple(range(k))[::-1]], [[(p[1], p[2]) for p in P]], False)
define('red_wing', tex.cloth, color=(.44, .13, .09), blot=.12, seed=351, S=1.2, weave=160, rough=.5)
def biplane(b):
    """Open two-seat radial biplane, 9.1 m span, used for crop dusting."""
    zl = .98; fy, fb = 'fabric_y', 'red_wing'; b.dust = .5
    st_ = [(-1.72, .34, .36, 1.42), (-1.55, .40, .43, 1.42), (-1.1, .42, .47, 1.42), (-.4, .42, .50, 1.44), (.5, .42, .52, 1.46), (1.4, .38, .46, 1.46), (2.6, .27, .34, 1.45), (3.8, .15, .23, 1.44), (4.75, .035, .16, 1.44)]
    def sec(y): 
        for a, c in zip(st_, st_[1:]):
            if a[0] <= y <= c[0]: t = (y - a[0]) / (c[0] - a[0]); return [lerp(p, q, t) for p, q in zip(a, c)]
        return st_[-1]
    ck = [(-.25, .33), (.85, 1.45)]
    def body(p, q):
        y = lerp(-1.0, 4.75, p); _, w, h, zc = sec(y); a = 2 * pi * q - pi / 2; ca, sa = math.cos(a), math.sin(a); e = .45; x = math.copysign(abs(ca) ** e, ca) * w; z = math.copysign(abs(sa) ** e, sa) * h; top = max(0, sa)
        if top: z = h * .55 + (h * .62) * math.sin(math.acos(max(-1, min(1, x / w * .98)))) - .0 if abs(ca) < .92 else z * .8
        for c0, c1 in ck:
            q = (x / .285) ** 2 + ((y - (c0 + c1) / 2) / ((c1 - c0) / 2)) ** 2
            if q < 1 and z > 0: z = lerp(z, -.45 * h, min(1, (1 - q) / .16))
        return (x, y, zc + z)
    b.mat(fy).grid(body, 150, 72, wu=5.7, wv=3.2, two=True); b.mat('red_wing'); [b.grid(lambda p, q, s=s: (lambda P: (P[0] * 1.004 + s * .003, P[1], P[2]))(body(.02 + p * .96, (.21 + .035 * q) if s > 0 else (.75 + .035 * q))), 60, 2, wu=5.5, wv=.15, two=True) for s in (-1, 1)] if 0 else None
    def top(x, y): _, w, h, zc = sec(y); return zc + h * .55 + h * .62 * math.sin(math.acos(max(-1, min(1, x / w * .98))))
    for c0, c1 in ck:   # cockpit coaming, seat, stick, panel, screen
        yc = (c0 + c1) / 2; r = [(.28 * math.cos(t), yc + (c1 - c0) / 2 * math.sin(t) * 1.02, top(.28 * math.cos(t), yc + (c1 - c0) / 2 * math.sin(t)) + .012) for t in [2 * pi * k / 28 for k in range(29)]]; b.mat('leather').tube(r, .026, seg=10, curve=False)
        b.mat('galv').box((0, c1 - .16, 1.33), (.44, .04, .62), ch=.02, rot=None); b.box((0, c1 - .34, 1.05), (.44, .40, .04)); b.mat('leather').box((0, c1 - .34, 1.11), (.42, .38, .09), ch=.035); b.mat('grey_iron').cyl((0, c0 + .27, .98), (0, c0 + .33, 1.48), .013, seg=10); b.mat('rubber').cyl((0, c0 + .33, 1.46), (0, c0 + .34, 1.58), .02, seg=10); b.mat('blackp').box((0, c0 - .02, 1.86), (.60, .02, .32), ch=.006); [b.mat('brass').cyl((x, c0 - .008, z), (x, c0 + .006, z), .045, seg=18) or b.mat('white').cyl((x, c0 + .004, z), (x, c0 + .008, z), .038, seg=18) for x, z in ((-.18, 1.9), (-.06, 1.92), (.06, 1.92), (.18, 1.9), (0, 1.79))]
        ws = [[(-.27, c0 + .02, 1.98), (-.12, c0 - .10, 2.04), (-.11, c0 + .04, 2.28), (-.24, c0 + .12, 2.20)], [(-.12, c0 - .10, 2.04), (.12, c0 - .10, 2.04), (.11, c0 + .04, 2.28), (-.11, c0 + .04, 2.28)], [(.12, c0 - .10, 2.04), (.27, c0 + .02, 1.98), (.24, c0 + .12, 2.20), (.11, c0 + .04, 2.28)]]
        for w in ws: b.mat('glass').add(w, [(0, 1, 2, 3)], [[(0, 0), (1, 0), (1, 1), (0, 1)]]); b.mat('galv').tube(w + [w[0]], .006, seg=6, curve=False)
        b.empty('seat_0' if c0 > 0 else 'seat_1', (0, c1 - .34, 1.16))
    # nose: metal cowl, engine, prop
    b.mat('red_wing' if 0 else 'redp').lathe([(.30, -1.70), (.40, -1.68), (.46, -1.60), (.48, -1.35), (.49, -.98), (.47, -.975)], (0, 0, 1.44), Y, seg=44); b.ring((0, -1.02, 1.44), Y, .489, 24, r=.008); [b.mat('blackp').box((math.cos(t) * .485, -1.25, 1.44 + math.sin(t) * .485), (.03, .28, .012), rot=Matrix.Rotation(-t, 4, 'Y')) for t in [.3 + k * .35 for k in range(8)]]
    e = V((0, -1.92, 1.44)); b.mat('grey_iron').lathe([(0, -.26), (.08, -.25), (.13, -.16), (.2, -.10), (.235, -.04), (.235, .12), (.2, .2)], e, Y, seg=30)
    for i in range(9):
        t = pi / 2 + 2 * pi * i / 9; d = V((math.cos(t), 0, math.sin(t))); b.mat('blackp').cyl(e + d * .2, e + d * .56, .062, seg=16); [b.lathe([(.062, -.0016), (.088, -.0012), (.088, .0012), (.062, .0016)], e + d * (.27 + k * .0145), d, seg=22) for k in range(15)]; b.mat('grey_iron').cyl(e + d * .49, e + d * .60, .088, r2=.06, seg=16); [b.lathe([(.07, -.0016), (.10, -.0012), (.10, .0012), (.07, .0016)], e + d * (.495 + k * .017), d, seg=22) for k in range(5)]; tn = V((-d.z, 0, d.x)); [b.box(e + d * .61 + tn * q * .05 - Y * .02, (.05, .10, .05), ch=.015, rot=Matrix.Rotation(-t + pi / 2, 4, 'Y')) for q in (-1, 1)]; [b.mat('railtop').cyl(e + tn * q * .05 - Y * .12 + d * .16, e + tn * q * .05 - Y * .05 + d * .6, .009, seg=8) for q in (-1, 1)]; b.mat('rusty').tube([e + d * .54 + Y * .08, e + d * .60 + Y * .16, e + d * .52 + Y * .27], .027, seg=10)
    b.mat('rusty').lathe([(.50, -.03), (.53, 0), (.50, .03), (.47, 0), (.50, -.03)], e + Y * .30, Y, seg=44); b.tube([(.36, -1.62, 1.06), (.42, -1.3, .86), (.45, -.7, .82)], .045, seg=14)
    b.node('propeller', (0, -2.27, 1.44)); o = V((0, -2.27, 1.44)); b.mat('mahog2').cyl(o - Y * .06, o + Y * .06, .11, seg=24, ch=.01); b.mat('grey_iron').cyl(o - Y * .075, o - Y * .055, .085, seg=20, ch=.004); [b.bolt(o - Y * .075 + V((math.cos(t), 0, math.sin(t))) * .062, -Y, .011, .012) for t in [pi * k / 3 for k in range(6)]]; b.cyl(o - Y * .10, o - Y * .07, .03, seg=12)
    for s in (-1, 1):
        def pf(p, q, s=s): r = lerp(.05, 1.22, p); w = (.075 + .075 * math.sin(min(1, r / .95) * pi * .62)) * (math.sqrt(max(.0, 1 - max(0, (r - 1.02) / .2) ** 2)) if r > 1.02 else 1) + .001; an = lerp(1.05, .30, p); a = 2 * pi * q; cx, cy = math.cos(a) * w, math.sin(a) * w * lerp(.55, .10, min(1, p * 2.2)); return o + V((s * (cx * math.cos(an) - cy * math.sin(an)), cx * math.sin(an) * 1 + cy * math.cos(an), s * r)) if 1 else 0
        b.mat('mahog2').grid(pf, 30, 20, wu=1.2, wv=.4) if s > 0 else b.mat('mahog2').grid(lambda p, q: pf(p, 1 - q), 30, 20, wu=1.2, wv=.4); b.mat('brass').grid(lambda p, q: V(pf(.84 + .16 * p, .43 + .14 * q)) + V((0, 0, 0)) - Y * .0015, 10, 4, two=True)
    # wings
    b.node('body'); zu = 2.62; yu, ylw = -1.0, -.42; cu, cl = 1.48, 1.34
    for s in (-1, 1):
        wing(b, yu, zu, 0, s * 4.55, cu, c1=.76, m=fy); wing(b, ylw, zl, s * .40, s * 4.25, cl, m=fy)
        n = 'r' if s > 0 else 'l'; b.node(f'aileron_{n}', (s * 3.3, yu + cu * .77, zu + .09)); wing(b, yu, zu, s * 2.35, s * 4.35, cu, tip=False, c0=.775, m=fb); b.node('body'); wing(b, yu, zu, s * .0, s * 2.33, cu, tip=False, c0=.775, m=fy)
        zz = lambda x, z: z + abs(x) * .02
        for x in (s * 2.95,):
            for yy, yl in ((yu + .22, ylw + .20), (yu + 1.0, ylw + .92)): b.mat(fb if 0 else 'redp').push(Matrix()); b.sweep([(-.012, -.045), (.012, -.045), (.016, -.01), (.004, .05), (-.004, .05), (-.016, -.01)], (x, yl, zz(x, zl) + .08), (x, yy, zz(x, zu) + .03), up=Y); b.pop()
        for yy, yb in ((yu + .22, -.95), (yu + 1.0, -.05)): b.mat('redp').sweep([(-.012, -.04), (.012, -.04), (.014, 0), (0, .045), (-.014, 0)], (s * .36, yb, 1.86), (s * .62, yy, zu + .06), up=Y)
        b.mat('railtop')
        for a, c in (((s * 2.95, yu + .22, zu + .1), (s * .42, ylw + .2, zl + .06)), ((s * 2.95, yu + 1.0, zu + .1), (s * .42, ylw + .92, zl + .06)), ((s * 2.95, ylw + .2, zl + .12), (s * .62, yu + .22, zu + .06)), ((s * 2.95, ylw + .92, zl + .12), (s * .62, yu + 1.0, zu + .06)), ((s * 2.95, yu + .22, zu + .08), (s * 2.95, ylw + .92, zl + .14)), ((s * 2.95, yu + 1.0, zu + .08), (s * 2.95, ylw + .2, zl + .14))): [b.cyl(V(a) + Y * d, V(c) + Y * d, .0028, seg=6) for d in (0, .04)]
        for i, t in enumerate(('NR 614', 'W')): pass
    b.text('NR614H', (-2.6, yu + .55, zu + .22), X, Y, .5, key='blackp') if 0 else None
    # landing gear
    for s in (-1, 1):
        hub = V((s * .86, -1.02, .36)); b.mat('redp'); [b.sweep([(-.014, -.04), (.014, -.04), (.014, .02), (0, .05), (-.014, .02)], p, hub + Z * .02, up=Y) for p in ((s * .36, -1.05, 1.0), (s * .36, -.15, .98), (s * .05, -.9, .97))]; b.node(f'wheel_{"r" if s > 0 else "l"}', hub); b.mat('rubber').lathe([(.24, -.055), (.29, -.075), (.34, -.06), (.36, 0), (.34, .06), (.29, .075), (.24, .055)], hub, X * s, seg=40); b.mat('redp').lathe([(.25, -.05), (.1, -.07), (0, -.075)][::-1], hub, X * s, seg=36); b.lathe([(.25, .05), (.1, .075), (.03, .085), (0, .085)], hub, X * s, seg=36); b.node('body')
    b.mat('grey_iron').cyl((-.8, -1.02, .36), (.8, -1.02, .36), .02, seg=10); b.tube([(0, 4.3, 1.32), (0, 4.62, 1.02), (0, 4.8, .98)], .02); b.box((0, 4.82, .965), (.08, .12, .02), ch=.008)
    # tail
    b.mat(fy); [wing(b, 3.72, 1.62, s * .06, s * 1.55, .95, c1=.55, m=fy, dih=0, tipr=.6, ribs=.25) for s in (-1, 1)]; b.node('elevator', (0, 4.25, 1.64)); [wing(b, 3.72, 1.62, s * .1, s * 1.55, .95, c0=.57, tip=False, m=fb, dih=0, ribs=.25) for s in (-1, 1)]
    def fin(pts, key): b.mat(key).prism(pts, (0, 0, 0), Y, Z, .035); b.mat('galv').tube([V((0, y, z)) for y, z in pts], .014, seg=8, curve=False)
    b.node('body'); fin([(3.55, 1.62), (4.55, 1.55), (4.55, 2.55), (4.35, 2.5), (4.05, 2.2)], fy); b.node('rudder', (0, 4.57, 1.9)); fin([(4.57, 1.32), (4.85, 1.30), (5.1, 1.55), (5.15, 1.95), (5.05, 2.35), (4.85, 2.58), (4.57, 2.6)], fb); [b.text('NR614', (s * .02, 4.86, 1.78), Y * s, Z, .11, key='blackp', wide=.7) for s in (-1, 1)]; b.node('body')
    [b.mat('railtop').cyl((0, 4.45, 2.4), (s * 1.0, 4.2, 1.66), .003, seg=6) or b.cyl((s * 1.0, 4.2, 1.6), (0, 4.4, 1.3), .003, seg=6) for s in (-1, 1)]
    b.text('TOLLIVER', (-.0 + .432, 2.0, 1.40), Y, Z, .2, key='redp') if 0 else None; b.mat('galv').box((0, .1, .86), (.5, .8, .18), ch=.05); b.empty('duster', (0, .4, .75)); b.empty('smoke', (.45, -.6, .8)); b.col((0, .8, 1.4), (.9, 6.6, 1.)); b.col((0, -.3, zu + .12), (9.1, 1.5, .2)); b.col((0, .2, zl + .12), (8.5, 1.4, .2)); b.col((0, -1.0, .5), (1.8, .7, 1.))
define('mahog2', tex.boards, k=4, S=.3, wood=(.42, .24, .12), dust=.05, gap=.0, rough=.35, seed=361)

def hangar(b):
    """Corrugated bowstring-truss hangar 18 x 16 m, eaves 4.6, crown 7.4; open interior, sliding doors."""
    W, L, He, Rz = 18., 16., 4.6, 2.9; w, l = W / 2, L / 2; arc = lambda x: He + Rz * (1 - (x / w) ** 2); b.mat('concrete').box((0, 0, -.1), (W + .4, L + .4, .28), ch=.03); fr = [-l + .1 + i * (L - .2) / 5 for i in range(6)]
    for y in fr:   # bowstring trusses on posts
        for s in (-1, 1): T(b, (s * (w - .12), y, .04), (s * (w - .12), y, He), .2, .24, 'oldwood'); T(b, (s * (w - .2), y, He - 1.4), (s * (w - 1.6), y, He - .02), .1, .16, 'oldwood')
        N = 12; xs = [-w + .1 + i * (W - .2) / N for i in range(N + 1)]; [T(b, (p, y + q * .06, arc(p) - .22), (r, y + q * .06, arc(r) - .22), .05, .24, 'oldwood') for p, r in zip(xs, xs[1:]) for q in (-1, 1)]; [T(b, (-w, y + q * .06, He), (w, y + q * .06, He), .05, .22, 'oldwood') for q in (-1, 1)]
        for i in range(1, N): T(b, (xs[i], y, He), (xs[i], y, arc(xs[i]) - .2), .05, .13, 'oldwood'); i < N - 1 and T(b, (xs[i if i % 2 else i + 1], y, He), (xs[i + 1 if i % 2 else i], y, arc(xs[i + 1 if i % 2 else i]) - .2), .05, .13, 'oldwood')
    m = 26; px = [-w - .25 + i * (W + .5) / m for i in range(m + 1)]
    for x in px[1:-1:2]: T(b, (x, -l, arc(x) - .07), (x, l, arc(x) - .07), .05, .12, 'oldwood')
    def roof(p, q, s0, s1): x = lerp(px[0], px[-1], p); return x
    k = 26   # curved roof in sheets: ridges run up the slope
    for s in range(k):
        y0, y1 = -l - .3 + (L + .6) * s / k, -l - .3 + (L + .6) * (s + 1) / k + .04; d = .003 * (s % 2)
        for r in range(8):
            a0, a1 = lerp(-w - .25, w + .25, r / 8), lerp(-w - .25, w + .25, (r + 1) / 8) + .05 * (1 if r < 4 else -1) * (r not in (3, 4)); b.mat('corr_flat').grid(lambda p, q: (lerp(a0, a1, p), lerp(y0, y1, q), arc(lerp(a0, a1, p)) + d + b_amp(lerp(y0, y1, q)) + (.004 * (r % 2))), 4, int((y1 - y0) / .076 * 6), wu=2.4, wv=.65, two=True)
    for s in (-1, 1):
        ho = [(2.4 + i * 3.6, 1.3, 4.6 + i * 3.6, 2.9) for i in range(4)]; ho = [h for h in ho if h[2] < L - .4]; a = -l if s > 0 else l; corr_wall(b, (s * w, a, .04), Y * s, L, He, holes=ho); [T(b, (s * (w - .03), -l, z), (s * (w - .03), l, z), .05, .12, 'oldwood') for z in (.2, 1.2, 3.0, 4.3)]
        for h in ho:
            o = V((s * (w + .02), a + s * h[0], .04 + h[1])); b.mat('steelgrey'); [b.beam(o + Y * s * q * (h[2] - h[0]) / 4, o + Y * s * q * (h[2] - h[0]) / 4 + Z * (h[3] - h[1]), .035, .035, up=X) for q in range(5)]; [b.beam(o + Z * q * (h[3] - h[1]) / 3, o + Y * s * (h[2] - h[0]) + Z * q * (h[3] - h[1]) / 3, .035, .035) for q in range(4)]
            for i in range(4):
                for j in range(3):
                    if b.r.random() > .12: p = o + Y * s * i * (h[2] - h[0]) / 4 + Z * j * (h[3] - h[1]) / 3; c, e = (h[2] - h[0]) / 4, (h[3] - h[1]) / 3; b.mat('glass').add([p, p + Y * s * c, p + Y * s * c + Z * e, p + Z * e], [(0, 1, 2, 3)], [[(0, 0), (1, 0), (1, 1), (0, 1)]])
    # gables: back full, front above the doors
    for q, z0 in ((1, .04), (-1, He)):
        n = 27; f = X if q < 0 else -X
        for i in range(n): x0 = -w + W * i / n; x1 = x0 + W / n + .02; o = V((x0 if q < 0 else -x0, q * l, z0)); top = arc(min(abs(x0), abs(x1)) if x0 * x1 > 0 else 0) - z0 - .02; corr_wall(b, o, f, W / n + .02, max(.1, min(arc(x0), arc(min(w, x1))) - z0), holes=())
    b.mat('whitewood'); T(b, (-w - .1, -l - .12, He - .06), (w + .1, -l - .12, He - .06), .08, .4, 'whitewood'); b.box((0, -l - .06, He + 1.35), (7.6, .03, 1.1)); b.text('TOLLIVER FLYING SERVICE', (0, -l - .077, He + 1.42), X, Z, .34, key='blackp', wide=.85); b.text('CROP DUSTING - PASSENGERS $1', (0, -l - .077, He + .98), X, Z, .2, key='redp', wide=.85)
    for i, x in enumerate((-8.9, -4.6, .3, 4.6)):   # four sliding leaves, the middle two pushed open
        d = 1 if i % 2 else 0; x = (-w + .0, -w + .35, w - 4.75, w - 4.4)[i]; y = -l - .16 - (.0 if i in (0, 3) else .13); b.node(f'door_{i}', (x + 2.2, y, .05)); [T(b, (x + u, y, .12), (x + u, y, He - .25), .07, .14, 'oldwood', up=Y) for u in (.07, 2.2, 4.33)]; [T(b, (x, y, z), (x + 4.4, y, z), .07, .14, 'oldwood') for z in (.2, 1.5, 2.9, He - .32)]; corr_wall(b, (x, y - .05, .08), X, 4.4, He - .32); b.node('body')
    b.mat('steelgrey').beam((-w - .1, -l - .22, He - .2), (w + .1, -l - .22, He - .2), .28, .05); b.empty('anchor_plane', (0, 0, .05)); b.empty('anchor_bench', (-w + 1.2, l - 1, .05))
    b.col((0, 0, -.1), (W, L, .28)); [b.col((s * w, 0, He / 2), (.2, L, He)) for s in (-1, 1)]; b.col((0, l, 3.2), (W, .2, 6.4)); [b.col((s * w * .5, 0, He + Rz * .85), (w, L, .5)) for s in (-1, 1)]; [b.col((s * (w - 2.3), -l - .2, He / 2), (4.7, .3, He)) for s in (-1, 1)]
def b_amp(y): return .009 * math.cos(y / .076 * 2 * pi)

def elevator(b):
    """Country grain elevator: iron-clad cribbed house 9 x 9.8 x 18 m, cupola, drive-through shed, catwalk, rail spout."""
    w, l, H = 4.5, 4.9, 17.5; b.mat('concrete').box((0, 0, .1), (9.4, 10.2, .8), ch=.05); dr = (1.2, 0, 4.6, 4.0)
    for q in (-1, 1): corr_wall(b, (-w if q < 0 else w, q * l, .4), X if q < 0 else -X, 2 * w, H - .4, inner=False)
    for s in (-1, 1): corr_wall(b, (s * w, -l if s > 0 else l, .4), Y * s, 2 * l, H - .4, inner=False, holes=[(3.2, 0, 6.6, 3.9)] if s < 0 else [])
    b.mat('steelgrey'); [b.beam((s * (w + .012), q * (l + .012), .4), (s * (w + .012), q * (l + .012), H), .12, .12, 'L', up=(-s, 0, 0)) for s in (-1, 1) for q in (-1, 1)]
    def gable(cx, hw, hl, z0, rise, over=.3, m='corr_flat'):
        sl = math.hypot(hw + over, rise * (hw + over) / hw); up = V((-(hw + over), 0, rise * (hw + over) / hw)).normalized(); corr_roof(b, (cx + hw + over, -hl - over, z0 - rise * over / hw), Y, up, 2 * (hl + over), sl); corr_roof(b, (cx - hw - over, hl + over, z0 - rise * over / hw), -Y, V((-up.x, 0, up.z)), 2 * (hl + over), sl); b.mat('steelgrey').sweep([(-.2, -.13), (0, .03), (.2, -.13), (0, .012)], (cx, -hl - over, z0 + rise + .02), (cx, hl + over, z0 + rise + .02), up=Z); [b.mat('corr_flat').prism([(-hw, 0), (hw, 0), (0, rise)], (cx, q * (hl - .03), z0), X, Z, .05) for q in (-1, 1)]
    # shoulders and cupola
    cw, cl = 2.1, 4.9; zc = H + 1.2; sl = math.hypot(w - cw + .3, 1.3)
    for s in (-1, 1): u = V((-s * (w - cw + .3), 0, 1.3)).normalized(); corr_roof(b, (s * (w + .3), -s * (l + .3), H - .12), Y * s, u, 2 * l + .6, sl); [b.mat('corr_flat').prism([(s * cw, 0), (s * w, 0), (s * cw, 1.15)], (0, q * (l - .02), H), X, Z, .04) for q in (-1, 1)]
    ch = 4.4; wn = lambda n0: [(1.2, 2.3, 2.0, 3.4), (7.6, 2.3, 8.4, 3.4)]
    for s in (-1, 1): corr_wall(b, (s * cw, -cl if s > 0 else cl, H + .8), Y * s, 2 * cl, ch, inner=False, holes=wn(0)); [framed_window(b, (s * cw, (-cl if s > 0 else cl) + s * p, H + .8 + 2.3), Y * s, Z, .8, 1.1, 'whitewood', bar=.03, vb=1) for p in (1.2, 7.6)]
    for q in (-1, 1): corr_wall(b, (-cw if q < 0 else cw, q * cl, H), X if q < 0 else -X, 2 * cw, ch + .8, inner=False, holes=[(1.7, 2.9, 2.5, 4.1)]); framed_window(b, ((-cw + 1.7) if q < 0 else (cw - 1.7), q * cl, H + 2.9), X if q < 0 else -X, Z, .8, 1.2, 'whitewood', bar=.03, vb=1)
    gable(0, cw, cl, H + ch + .8, 1.1); b.mat('steelgrey').lathe([(.03, 0), (.02, 1.6), (0, 1.62)], (0, -4, H + ch + 1.9), Z, seg=8)
    # drive shed on the left with office
    sx = -w - 2.4; zs = 4.4
    for q in (-1, 1):
        o = (-w - 4.8 if q < 0 else -w, q * 3.6, .1); corr_wall(b, o, X if q < 0 else -X, 4.8, zs, inner=False, holes=[(.8, 0, 4.0, 3.7)]); T(b, (-w - 4.05, q * 3.62, .1), (-w - 4.05, q * 3.62, 3.9), .14, .14, 'whitewood'); T(b, (-w - .75, q * 3.62, .1), (-w - .75, q * 3.62, 3.9), .14, .14, 'whitewood'); T(b, (-w - 4.1, q * 3.62, 3.88), (-w - .7, q * 3.62, 3.88), .14, .16, 'whitewood')
        for i in range(14): b.mat('floorwood').box((sx, q * (3.7 + i * .23), .32 - i * .024), (3.8, .222, .07), ch=.006)
    corr_wall(b, (-w - 4.8, 3.6, .1), -Y, 7.2, zs, inner=False); u = V((4.9, 0, 1.0)); corr_roof(b, (-w - 5.1, 3.9, zs + .02), -Y, u.normalized(), 7.8, u.length); [b.mat('corr_flat').prism([(-w - 4.8, 0), (-w, 0), (-w, .98)], (0, q * 3.58, zs + .1), X, Z, .04) for q in (-1, 1)]; [b.mat('floorwood').box((sx, -3.5 + (i + .5) * 7 / 30, .33), (4.6, .22, .06), ch=.006) for i in range(30)]; b.mat('grey_iron'); [b.beam((sx - 1.2, y, .37), (sx + 1.2, y, .37), .03, .05) for y in [-.8 + k * .1 for k in range(17)]]
    # head-house catwalk, ladder, spout, lettering
    zk = 12.4; [b.mat('floorwood').box((w + .55, -l + (i + .5) * 2 * l / 40, zk), (1.0, .23, .045), ch=.005) for i in range(40)]; [T(b, (w, y, zk - .9), (w + 1.0, y, zk - .08), .09, .09, 'oldwood') for y in (-4.6, -2.3, 0, 2.3, 4.6)]; [T(b, (w + 1.0, y, zk), (w + 1.0, y, zk + 1.05), .08, .08, 'oldwood') for y in (-4.85, -2.45, 0, 2.45, 4.85)]; [T(b, (w + 1.0, -l, zk + z), (w + 1.0, l, zk + z), .04, .1, 'oldwood') for z in (.5, 1.02)]; b.mat('railside'); ladder(b, (w + .06, 4.4, .8), Z, Y, X, zk + .8, W=.42, step=.33); [b.beam((w + .13, 4.4 + q * .21, .6), (w + .13, 4.4 + q * .21, zk + 1.8), .04, .012, up=X) for q in (-1, 1)]
    b.mat('galv').cyl((w - .1, -1.5, 10.5), (w + 2.6, -1.5, 5.4), .14, seg=20); b.cyl((w + 2.55, -1.5, 5.5), (w + 2.9, -1.5, 4.6), .15, r2=.17, seg=20); b.cyl((w - .1, .8, H - .5), (w + .3, .8, H - 1.6), .13, seg=18)
    for q in (-1, 1): f = X if q < 0 else -X; b.text('FARMERS', (0, q * (l + .027), 13.6), f, Z, 1.15, key='letter'); b.text('GRAIN CO.', (0, q * (l + .027), 11.9), f, Z, 1.15, key='letter'); b.text('FEED - SEED - COAL', (0, q * (l + .027), 10.9), f, Z, .5, key='letter')
    b.col((0, 0, H / 2), (9, 9.8, H)); b.col((0, 0, H + 3), (4.2, 9.8, 6)); b.col((-w - 4.8, 0, 2.2), (.1, 7.2, 4.4)); b.col((sx, 0, .2), (4.8, 13.4, .3)); b.col((w + .55, 0, zk), (1.1, 9.8, .06)); b.col((w + 1., 0, zk + .6), (.06, 9.8, 1.1)); b.empty('anchor_catwalk', (w + .5, 0, zk)); b.empty('spout', (w + 2.9, -1.5, 4.6)); b.empty('anchor_drive', (sx, 0, .37))

def chain(b, o, u, L, H, z0=.08, cell=.075, m='galv'):
    """Woven wire: two families of diagonals with real thickness."""
    o, u = V(o), V(u).normalized(); n = u.cross(Z); b.mat(m); k = int((L + H) / cell)
    for i in range(k):
        for d in (1, -1):
            x0 = i * cell - H if d > 0 else i * cell; pts = []; a = max(0, -x0) if d > 0 else max(0, x0 - L); e = min(H, L - x0) if d > 0 else min(H, x0)
            if e - a > .03: p, q = [o + u * (x0 + d * t) + Z * (z0 + t) + n * d * .0022 for t in (a, e)]; b.sweep([(-.0019, -.0019), (.0019, -.0019), (.0019, .0019), (-.0019, .0019)], p, q, caps=False)
def barb(b, p, q, sag=.02, sp=.13):
    p, q = V(p), V(q); L = (q - p).length; n = max(4, int(L / .4)); P = [p.lerp(q, i / n) - Z * sag * 4 * (i / n) * (1 - i / n) for i in range(n + 1)]; b.mat('rusty').tube(P, .0024, seg=6, curve=False); d = (q - p) / L; s = d.cross(Z).normalized()
    for i in range(int(L / sp)): t = (i + .5) * sp / L; c = p.lerp(q, t) - Z * sag * 4 * t * (1 - t); r = b.r.uniform(0, 3); a = s * math.cos(r) + Z * math.sin(r); b.cyl(c - a * .014 - d * .004, c + a * .014 + d * .004, .0012, seg=5); a = s * math.cos(r + 1.4) + Z * math.sin(r + 1.4); b.cyl(c - a * .014, c + a * .014, .0012, seg=5)
def prison_tower(b):
    """Guard tower: board-formed concrete shaft, glazed octagonal cab with walkway, searchlight."""
    H = 8.2; S = 1.7; b.mat('concrete'); b.box((0, 0, .1), (4.2, 4.2, .6), ch=.05)
    for q, (o, u) in enumerate((((-S, -S, .4), X), ((S, -S, .4), Y), ((S, S, .4), -X), ((-S, S, .4), -Y))): b.mat('concrete').wall(o, u, Z, 2 * S, H - .4, .28, holes=[(1.25, 0, 2.15, 2.1), (1.45, 4.6, 1.95, 5.6)] if q == 0 else [(1.45, 3.0 + q, 1.95, 4.0 + q)], du=.6, dv=.6); [b.mat('steelgrey').cyl(V(o) + V(u) * x + Z * (z0 - .1) - V(u).cross(Z) * .14, V(o) + V(u) * x + Z * (z0 + 1.1) - V(u).cross(Z) * .14, .012, seg=8) for x in (1.58, 1.7, 1.82) for z0 in ((4.6,) if q == 0 else (3.0 + q,))]
    b.mat('concrete'); [b.box((sx * S, sy * S, H / 2 + .2), (.34, .34, H - .4), ch=.03) for sx in (-1, 1) for sy in (-1, 1)]; [b.box((0, 0, H - .5 + i * .16), (3.7 + i * .4, 3.7 + i * .4, .17), ch=.02) for i in range(4)]; b.box((0, 0, H + .22), (6.0, 6.0, .24), ch=.03); b.node('door_tower', (-.45, -S + .1, .42)); b.mat('steelgrey').box((0, -S + .1, 1.45), (.88, .06, 2.06), ch=.01); b.rivets((-.38, -S + .068, .5), (-.38, -S + .068, 2.4), .12, -Y, .01); b.rivets((.38, -S + .068, .5), (.38, -S + .068, 2.4), .12, -Y, .01); b.node('body')
    z0 = H + .34; R = 1.75; vs = [V((R * math.cos(pi / 8 + k * pi / 4), R * math.sin(pi / 8 + k * pi / 4), 0)) for k in range(8)]
    for k in range(8):
        p, q = vs[k], vs[(k + 1) % 8]; u = (q - p).normalized(); L = (q - p).length; dr = k == 1; b.mat('whitewood').wall(p + Z * z0, u, Z, L, 1.0, .07, grain='u', inner='whitewood') if not dr else None; T(b, p + Z * z0, p + Z * (z0 + 2.5), .13, .13, 'whitewood')
        if not dr: framed_window(b, p + Z * (z0 + 1.0) + u * .06, u, Z, L - .12, 1.15, 'whitewood', t=.05, depth=.02, vb=2, bar=.03); b.mat('whitewood').wall(p + Z * (z0 + 2.15), u, Z, L, .35, .07)
        a = V((0, 0, z0 + 3.45)); e0, e1 = p * 1.32 + Z * (z0 + 2.42), q * 1.32 + Z * (z0 + 2.42); n = (e1 - e0).cross(a - e0).normalized(); m = 7
        for j in range(m): r0, r1, r2, r3 = e0.lerp(a, j / m), e1.lerp(a, j / m), e1.lerp(a, min(.999, (j + 1.2) / m)), e0.lerp(a, min(.999, (j + 1.2) / m)); b.mat('stave').add([r0 + n * .02, r1 + n * .02, r2, r3, r0, r1], [(0, 1, 2, 3), (4, 5, 1, 0)], [[(0, 0), (1, 0), (1, .3), (0, .3)], [(0, 0), (1, 0), (1, .03), (0, .03)]])
        b.mat('whitewood').add([e0 - Z * .02, e1 - Z * .02, V((0, 0, z0 + 2.5)), ], [(2, 1, 0)], [[(0, 0), (1, 0), (.5, 1.5)]])
    b.mat('grey_iron').lathe([(.16, 0), (.18, .05), (.1, .14), (.03, .2), (.02, .7), (0, .72)], (0, 0, z0 + 3.42), Z, seg=16)
    for k in range(4):   # walkway rail
        d, e = (X, Y) if k % 2 == 0 else (Y, X); g = 1 if k < 2 else -1; b.mat('steelgrey'); [b.cyl(d * g * 2.9 + e * t + Z * z0, d * g * 2.9 + e * t + Z * (z0 + 1.05), .022, seg=10) for t in (-2.9, -1.45, 0, 1.45)]; [b.cyl(d * g * 2.9 - e * 2.9 + Z * (z0 + h), d * g * 2.9 + e * 2.9 + Z * (z0 + h), .02, seg=10) for h in (.35, .7, 1.05)]
    b.node('searchlight', (2.45, -2.45, z0 + 1.35)); o = V((2.45, -2.45, z0 + 1.35)); b.mat('steelgrey').lathe([(0, .44), (.18, .42), (.29, .32), (.32, .2), (.32, -.12), (.345, -.125), (.345, -.16), (.30, -.165)], o, Y, seg=36); b.mat('railtop').lathe([(.29, -.12), (.24, .1), (.12, .24), (0, .28)], o, Y, seg=30); b.mat('lamp').lathe([(0, .02), (.05, .04), (.05, .1), (0, .13)], o, Y, seg=16); b.mat('glass').cyl(o - Y * .165, o - Y * .155, .30, seg=30); b.mat('grey_iron'); [b.beam(o + X * s * .36 - Z * .0, o + X * s * .36 - Z * .4, .03, .05) for s in (-1, 1)]; b.beam(o - X * .36 - Z * .4, o + X * .36 - Z * .4, .05, .03); [b.cyl(o + X * s * .3, o + X * s * .38, .03, seg=12) for s in (-1, 1)]; b.node('body'); b.cyl(o - Z * 1.35, o - Z * .4, .045, seg=14); b.empty('searchlight_beam', o - Y * .2)
    b.mat('railside'); ladder(b, (0, S - .45, .4), Z, X, -Y, H, W=.42, step=.33); [b.col((s * S, 0, H / 2), (.3, 3.4, H)) for s in (-1, 1)]; b.col((0, S, H / 2), (3.4, .3, H)); [b.col((s * 1.1, -S, H / 2), (1.2, .3, H)) for s in (-1, 1)]; b.col((0, 0, H + .1), (6, 6, .5)); b.empty('anchor_guard', (0, -2.4, z0)); b.empty('light', (0, 0, z0 + 2.3))
def prison_gate(b):
    """Farm gate: brick piers, timber sign beam, double barred steel gates, wire wings."""
    for s in (-1, 1):
        x = s * 3.3; b.mat('brick'); w = .55
        for d, e in ((X, -Y), (Y, X), (-X, Y), (-Y, -X)): b.wall(V((x, 0, 0)) - d * w + e * w, d, Z, 2 * w, 4.0, .0, du=.4, dv=.4)
        b.mat('concrete').box((x, 0, .0), (1.3, 1.3, .5), ch=.04); b.box((x, 0, 4.06), (1.34, 1.34, .14), ch=.03); b.box((x, 0, 4.2), (1.1, 1.1, .16), ch=.05); b.mat('grey_iron').lathe([(.09, 0), (.11, .03), (.06, .12), (.05, .3), (.12, .33)], (x, 0, 4.28), Z, seg=18); b.mat('lamp').lathe([(.10, .33), (.19, .45), (.21, .58), (.15, .72), (.06, .8), (0, .8)], (x, 0, 4.28), Z, seg=26); b.empty(f'light_{0 if s < 0 else 1}', (x, 0, 4.85)); T(b, (x, 0, 4.2), (x, 0, 6.0), .26, .26, 'oldwood')
        b.node('gate_l' if s < 0 else 'gate_r', (s * 2.72, 0, .1)); b.mat('steelgrey'); a, c = s * 2.70, s * .03; [b.beam((min(a, c), 0, z), (max(a, c), 0, z), .05, .09, 'C') for z in (.22, 1.45, 2.95)]; [b.beam((q, 0, .18), (q, 0, 3.0), .07, .07) for q in (a, c)]; [b.cyl((a + (c - a) * i / 21, 0, .2), (a + (c - a) * i / 21, 0, 3.15), .013, seg=10) for i in range(1, 21)]; [b.lathe([(.013, 0), (.024, .03), (.0, .11)], (a + (c - a) * i / 21, 0, 3.15), Z, seg=8) for i in range(1, 21)]; b.beam((a, -.03, .25), (c, -.03, 1.42), .012, .06); [b.cyl((a + s * .03, 0, z - .1), (a + s * .03, 0, z + .1), .035, seg=12) for z in (.4, 2.7)]; b.box((c - s * .0 + s * .12, -.05, 1.35), (.22, .09, .3), ch=.012); b.node('body')
        chain(b, (min(x, s * 7.6) + (0 if s < 0 else .55), .0, 0), X, 7.6 - 3.3 - .55, 2.7); [b.mat('steelgrey').cyl((s * q, 0, -.1), (s * q, 0, 3.1), .038, seg=14) for q in (5.75, 7.6)]; b.cyl((s * 3.8, 0, 2.8), (s * 7.6, 0, 2.8), .018, seg=10); [barb(b, (s * 3.85, 0, z), (s * 7.6, 0, z)) for z in (2.95, 3.08)]
        b.col((x, 0, 2.1), (1.2, 1.2, 4.2)); b.col((s * 5.7, 0, 1.5), (3.8, .15, 3.))
    T(b, (-3.9, 0, 6.0), (3.9, 0, 6.0), .3, .3, 'oldwood'); b.mat('whitewood'); [b.box((0, -.17, 5.18 + i * .235), (5.6, .035, .228), ch=.005) for i in range(3)]; b.text('EASTHAM PRISON FARM', (0, -.189, 5.42), X, Z, .27, key='blackp', wide=.95); b.text('STATE OF TEXAS - NO ADMITTANCE', (0, -.189, 5.15), X, Z, .13, key='blackp'); [b.mat('railside').cyl((x, 0, 5.75), (x, 0, 5.9), .02, seg=8) for x in (-2.5, 0, 2.5)]; [T(b, (x, -.12, 5.05), (x, -.12, 5.95), .06, .08, 'oldwood') for x in (-2.5, 0, 2.5)]
    b.mat('concrete').box((0, 0, .02), (5.6, .5, .16), ch=.02)
def prison_fence(b, L=5., H=3.6):
    b.mat('concrete').box((0, 0, -.05), (.4, .4, .3), ch=.03); b.mat('steelgrey').cyl((0, 0, 0), (0, 0, H), .038, seg=16); b.lathe([(.04, 0), (.045, .02), (.02, .06), (0, .07)], (0, 0, H), Z, seg=14); b.beam((0, 0, H), (0, -.42, H + .42), .05, .05, 'L'); chain(b, (0, -.045, 0), X, L, H - .3); [b.cyl((0, -.03, z), (L, -.03, z), .017, seg=10) for z in (.1, H - .2)]
    for i in range(5): t = .15 + i * .2; barb(b, (0, -.42 * t, H + .42 * t), (L, -.42 * t, H + .42 * t), sag=.02)
    b.col((L / 2, 0, H / 2), (L, .1, H)); b.empty('next', (L, 0, 0))
