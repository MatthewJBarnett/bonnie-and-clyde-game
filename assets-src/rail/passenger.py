"""Heavyweight steel coach and railway post office / baggage car, both with interiors."""
from parts import *
define('backhead', tex.steel, color=(.17, .165, .16), rust=.14, dust=.3, rough=.55, seed=109)
define('pullman', tex.steel, color=(.16, .195, .135), rust=.08, dust=.38, rough=.42, seed=121, S=2.)
define('carroof', tex.steel, color=(.17, .165, .16), rust=.15, dust=.6, rough=.7, seed=123, S=2.)
define('mahog', tex.boards, k=6, S=.9, paint=None, wood=(.33, .17, .09), dust=.05, gap=.002, rough=.38, seed=125, strength=.4)
define('cream', tex.steel, color=(.70, .66, .54), rust=.0, dust=.2, rough=.5, seed=127)
define('plush', tex.cloth, color=(.16, .24, .17), seed=129, weave=90)
define('lino', tex.steel, color=(.26, .20, .15), rust=0, dust=.5, rough=.55, seed=131)
define('canvasbag', tex.cloth, color=(.62, .56, .42), seed=133, weave=60)
define('nickel', tex.bare, color=(.70, .69, .66), rough=.22, seed=135)
define('brass', tex.bare, color=(.62, .47, .22), rough=.30, seed=107, chip=(.5, .36, .14))
PU = 'pullman'
def truck6(b, y0, name):
    """Six-wheel cast passenger truck."""
    b.node(name, (0, y0, .75)).mat('under'); b.at(0, y0, 0); w = 1.68
    for s in (-1, 1):
        x = s * .99; pr = [(-w - .28, .46), (-w - .22, .66), (-w + .2, .70), (-1.1, .84), (1.1, .84), (w - .2, .70), (w + .22, .66), (w + .28, .46), (w + .2, .46), (w + .16, .56), (w - .2, .56), (1.05, .68), (-1.05, .68), (-w + .2, .56), (-w - .16, .56), (-w - .2, .46)]; b.prism(pr, (x, 0, 0), Y, Z, .12)
        for y in (-w, 0, w): b.box((x + s * .01, y, .46), (.2, .26, .30), ch=.03); b.box((x + s * .12, y, .46), (.03, .2, .22), ch=.012); [b.bolt((x + s * .135, y + q * .07, .53), X * s, .012, .012) for q in (-1, 1)]; [b.box((x, y + q * .17, .48), (.13, .05, .34)) for q in (-1, 1)]
        for y in (-w / 2, w / 2): [spring(b, x + s * .02, y + u, .24, .60, r=.075) for u in (-.1, .1)]; b.box((x, y, .2), (.2, .5, .05)); b.beam((x + s * .02, y - .55, .24), (x + s * .02, y + .55, .24), .03, .09); [b.tube([(x + s * .09, y + q * .28, .82), (x + s * .1, y + q * .28, .18)], .016) for q in (-1, 1)]
        b.beam((x, -w + .1, .52), (x, w - .1, .52), .07, .07)
        for y in (-w - .5, -w + .5, w - .5, w + .5): b.box((s * .72, y, .46), (.14, .06, .34), ch=.015)
    for y in (-w / 2, w / 2): b.box((0, y, .62), (2.0, .3, .16), ch=.03)
    b.box((0, 0, .68), (1.0, 2.0, .16), ch=.03); b.cyl((0, 0, .7), (0, 0, .95), .2, seg=14); [b.beam((-1, q * (w + .32), .6), (1, q * (w + .32), .6), .08, .14, 'C') for q in (-1, 1)]; b.pop(); wheel_nodes(b, [y0 - w, y0, y0 + w], prefix=f'wheel_{name[-1]}', parent=name, z=.457, R=.457)
def shell(b, L, W, wins, doors=(), z0=1.30, zs=3.38, name='', num='', wainscot='mahog', wz=(.92, 1.76), rowr=()):
    """Riveted side walls, clerestory roof, floor, underframe. wins/doors: (y0, y1) ranges on both sides."""
    h = L / 2; x = W / 2; H = zs - z0; b.node('body'); underframe(b, L - .2, W - .1, z=z0 - .06, tank=True); [b.mat('under') and b.box((s * .85, y, z0 - .55), (.7, 1.6, .62), ch=.03) for s, y in ((1, -2.6), (-1, 2.4))]; [b.cyl((s * .9, y, z0 - .46), (s * .9, y + 1.7, z0 - .46), .23, seg=18, ch=.03) for s, y in ((1, 1.2), (-1, -3.4))]
    b.mat('lino').box((0, 0, z0 - .02), (W - .04, L - .1, .04))
    for s in (-1, 1):
        a = -h if s > 0 else h; loc = lambda y: (y - a) * s; hs = [(min(loc(p), loc(q)), wz[0], max(loc(p), loc(q)), wz[1]) for p, q in wins] + [(min(loc(p), loc(q)), .0, max(loc(p), loc(q)), 1.98) for p, q in doors]
        b.mat(PU).wall((s * x, a, z0), Y * s, Z, L, H, .014, holes=hs, du=1.2, dv=.7); b.mat('cream').wall((s * (x - .10), a, z0), Y * s, Z, L, H, .012, holes=hs, inner='cream'); b.mat(wainscot); sg = sorted([(-h + .02, 0)] + [(q, p) for p, q in doors] + [(0, h - .02)], key=lambda t: t[0] or t[1]) if doors else None
        E = [-h + .02] + [v for d in sorted(doors) for v in d] + [h - .02]
        for i in range(0, len(E), 2): c, l = (E[i] + E[i + 1]) / 2, E[i + 1] - E[i]; b.mat(wainscot).box((s * (x - .125), c, z0 + .43), (.016, l, .84), grain=1); b.box((s * (x - .15), c, z0 + .88), (.09, l, .03)); b.mat(PU).beam((s * (x + .012), E[i], z0 + .80), (s * (x + .012), E[i + 1], z0 + .80), .02, .10, up=Z); b.rivets((s * (x + .022), E[i] + .04, z0 + .77), (s * (x + .022), E[i + 1] - .04, z0 + .77), .065, X * s, .0085); b.rivets((s * (x + .022), E[i] + .04, z0 + .83), (s * (x + .022), E[i + 1] - .04, z0 + .83), .065, X * s, .0085); b.rivets((s * x, E[i] + .04, z0 + .05), (s * x, E[i + 1] - .04, z0 + .05), .065, X * s, .0085)
        b.beam((s * (x + .01), -h, zs - .05), (s * (x + .01), h, zs - .05), .02, .30, up=Z); b.rivets((s * (x + .02), -h + .05, zs - .17), (s * (x + .02), h - .05, zs - .17), .065, X * s, .0085)
        for p, q in wins:
            w = q - p
            for y in (p, q): b.mat(PU).beam((s * (x + .008), y, z0 + wz[0]), (s * (x + .008), y, z0 + wz[1]), .035, .016, up=X)
            framed_window(b, (s * (x - .01), p if s > 0 else q, z0 + wz[0]), Y * s, Z, w, wz[1] - wz[0], 'mahog', t=.045, depth=.035, glass='window_lit' if False else 'glass', bar=.035); b.mat(PU).box((s * (x + .02), (p + q) / 2, z0 + wz[0] - .012), (.05, w + .1, .022)); b.mat('mahog'); [b.box((s * (x - .118), y, z0 + (wz[0] + wz[1]) / 2), (.02, .05, wz[1] - wz[0]), grain=2) for y in (p, q)]; b.box((s * (x - .118), (p + q) / 2, z0 + wz[1] + .03), (.02, w + .1, .06)); b.mat('plush').box((s * (x - .10), (p + q) / 2, z0 + wz[1] - .13), (.008, w - .04, .26))
        b.mat('letter'); b.text(name, (s * (x + .021), 0, zs - .155), Y * s, Z, .19, gap=.42); [b.text(num, (s * (x + .002), q * (h - 1.6), z0 + .36), Y * s, Z, .13, gap=.3) for q in (-1, 1)]
    # roof: lower decks and clerestory
    lo = [(x + .03, zs + .06), (x - .02, zs + .16), (x - .18, zs + .28), (.82, zs + .42)]; up = [(.80, zs + .66), (.86, zs + .665), (.7, zs + .74), (.35, zs + .80), (0, zs + .815)]
    for s in (-1, 1):
        for prof, th in ((lo, .02), (up, .02)):
            pts = [(s * u, v) for u, v in prof] + [(s * u, v - .03) for u, v in prof[::-1]]; b.mat('carroof').sweep(pts, (0, -h - .02, 0), (0, h + .02, 0), up=Z)
        b.mat('carroof').beam((s * .815, -h, zs + .435), (s * .815, h, zs + .435), .03, .06); b.beam((s * .815, -h, zs + .64), (s * .815, h, zs + .64), .03, .05); n = int(L / .9)
        for i in range(n): y = -h + (i + .5) * L / n; b.mat('carroof').box((s * .815, y - L / n / 2, zs + .54), (.03, .10, .18)); b.mat('glass').box((s * .815, y, zs + .54), (.006, L / n - .1, .16)); b.mat('carroof').lathe([(.09, 0), (.10, .02), (.07, .09), (.075, .14), (.0, .17)], (s * 1.12, y, zs + .34), Z, seg=12) if i % 3 == 1 else None
        for i in range(int(L / 1.8)): y = -h + (i + .5) * L / int(L / 1.8); b.mat('carroof').tube([(s * u, y, v + .006) for u, v in lo], .012, seg=6, curve=False); b.tube([(s * u, y, v + .006) for u, v in up], .012, seg=6, curve=False)
        b.mat('cream').sweep([(s * u * .94, v - .06) for u, v in lo] + [(s * u * .94, v - .072) for u, v in lo[::-1]], (0, -h + .1, 0), (0, h - .1, 0), up=Z); b.mat('cream').box((s * .4, 0, zs + .70), (.8, L - .2, .012))
    b.col((0, 0, z0 - .05), (W, L, .12)); [b.col((s * x, 0, (z0 + zs) / 2), (.14, L, H)) for s in (-1, 1)] if not doors else [b.col((s * x, (p + q) / 2, (z0 + zs) / 2), (.14, q - p, H)) for s in (-1, 1) for p, q in zip([-h] + [d[1] for d in sorted(doors)], [d[0] for d in sorted(doors)] + [h])]; b.col((0, 0, zs + .6), (W, L, .5))
def endwall(b, y, q, W, z0, zs, door=True, vest=True):
    x = W / 2; o = -x if q < 0 else x; b.mat(PU).wall((o, y, z0), X if q < 0 else -X, Z, W, zs - z0 + .06, .02, holes=[(x - .40, 0, x + .40, 2.0)] if door else [], inner='cream'); b.prism([(-x, 0), (x, 0), (x - .2, .26), (.84, .40), (.84, .64), (0, .78), (-.84, .64), (-.84, .40), (-x + .2, .26)], (0, y - q * .01, zs + .02), X, Z, .02)
    b.rivets((-x + .06, y, z0 + .1), (-x + .06, y, zs - .1), .07, Y * q, .009); b.rivets((x - .06, y, z0 + .1), (x - .06, y, zs - .1), .07, Y * q, .009)
    if vest:   # diaphragm and collision posts
        for s in (-1, 1): b.beam((s * .52, y + q * .1, z0 - .1), (s * .52, y + q * .1, z0 + 2.15), .10, .2, 'I', up=Y); b.mat('rusty', (.35, .33, .32)); [b.beam((s * .60, y + q * (.05 + k * .06), z0), (s * .60, y + q * (.05 + k * .06), z0 + 2.2), .1, .025, up=Y) for k in range(4)]; b.mat(PU)
        b.mat('rusty', (.35, .33, .32)); [b.beam((-.65, y + q * (.05 + k * .06), z0 + 2.2), (.65, y + q * (.05 + k * .06), z0 + 2.2), .025, .1, up=Z) for k in range(4)]; b.mat('under').box((0, y + q * .16, z0 - .02), (1.1, .3, .025)); b.mat(PU)
    b.col((-x / 2 - .2, y, (z0 + zs) / 2), (x - .4, .1, zs - z0)); b.col((x / 2 + .2, y, (z0 + zs) / 2), (x - .4, .1, zs - z0))
def leaf(b, name, hinge, u, w, h, z0, glass=True, key='mahog'):
    b.node(name, (*hinge, z0)); o = V((*hinge, z0)); u = V(u).normalized(); n = u.cross(Z); b.mat(key)
    for a in (.05, w - .05): b.beam(o + u * a + Z * .01, o + u * a + Z * h, .10, .042, up=n)
    for z in (.09, .92, h - .07): b.beam(o + u * .1 + Z * z, o + u * (w - .1) + Z * z, .042, .14, up=Z)
    b.beam(o + u * .1 + Z * .5, o + u * (w - .1) + Z * .5, .018, .74, up=Z)
    if glass: b.mat('glass').beam(o + u * .1 + Z * 1.45, o + u * (w - .1) + Z * 1.45, .006, h - 1.13, up=Z)
    else: b.beam(o + u * .1 + Z * 1.45, o + u * (w - .1) + Z * 1.45, .018, h - 1.1, up=Z)
    b.mat('brass'); [b.lathe([(.012, 0), (.012, .04), (.028, .05), (.03, .065), (0, .08)], o + u * (w - .06) + Z * 1.0 + n * s * .02, n * s, seg=12) for s in (-1, 1)]; b.node('body')
def seat(b, x, y, z, w=1.05, f=1):
    """Walkover coach seat for two facing f (-1 = -Y)."""
    b.at(x, y, z); b.mat('plush'); b.box((0, 0, .40), (w, .50, .13), ch=.045); b.push(Matrix.Translation((0, -f * .23, .46)) @ Matrix.Rotation(f * .17, 4, 'X')); b.box((0, 0, .28), (w, .12, .56), ch=.05); [b.mat('mahog').box((0, 0, .575), (w - .1, .07, .03), ch=.012)]; b.mat('nickel').tube([(-w / 2 + .02, 0, .56), (-w / 2 + .05, 0, .61), (-w / 2 + .16, 0, .60)], .010); b.pop()
    b.mat('mahog').box((0, 0, .315), (w - .02, .48, .05)); b.mat('backhead')
    for s in (-1, 1): b.prism([(-.2, 0), (.2, 0), (.05, .06), (.05, .24), (.18, .30), (-.18, .30), (-.05, .24), (-.05, .06)], (s * (w / 2 - .06), 0, 0), Y, Z, .03); b.box((s * (w / 2 - .01), 0, .58), (.045, .42, .035), ch=.012); b.tube([(s * (w / 2 - .01), .16, .42), (s * (w / 2 - .01), .17, .57)], .013)
    b.pop()
def lampc(b, y, z):
    b.mat('brass').lathe([(.09, 0), (.08, -.03), (.02, -.05), (.018, -.12), (.06, -.14)][::-1], (0, y, z), Z, seg=16); b.mat('lamp').lathe([(.06, -.14), (.12, -.20), (.10, -.27), (0, -.31)][::-1], (0, y, z), Z, seg=16); b.empty(f'light_{int(round(y * 10)) + 200}', (0, y, z - .3))
def coach(b):
    L, W = 21.5, 2.96; h = L / 2; z0, zs = 1.30, 3.38; hv = h - 1.15; n = 15; p = (2 * hv - .6) / n; wins = [(-hv + .3 + i * p + .12, -hv + .3 + (i + 1) * p - .12) for i in range(n)]
    shell(b, L, W, wins, doors=[(-h + .16, -hv - .06), (hv + .06, h - .16)], name='RED RIVER & WESTERN', num='1127')
    for q in (-1, 1):
        endwall(b, q * h, q, W, z0, zs); b.mat('mahog').wall((-W / 2 + .1 if q < 0 else W / 2 - .1, q * hv, z0), X if q < 0 else -X, Z, W - .2, zs - z0 + .3, .04, holes=[(W / 2 - .1 - .38, 0, W / 2 - .1 + .38, 2.0)]); leaf(b, 'door_end_f' if q < 0 else 'door_end_r', (-.38, q * (hv - q * 0 + q * .02)), (.5, q * .9, 0), .74, 1.98, z0); coupler(b, q * (h + .72), q)
        for s in (-1, 1):   # vestibule side doors (open top), steps
            leaf(b, f'door_{"f" if q < 0 else "r"}{"r" if s > 0 else "l"}', (s * (W / 2 - .03), q * (hv + .08)), (0, q, 0), .90, 1.94, z0, key=PU); b.mat('under'); [b.box((s * (W / 2 - .16 + .12 * i), q * (h - .57), z0 - .3 - .27 * i), (.30, .84, .03)) for i in range(3)]; [b.prism([(0, 0), (.24, -.74), (.4, -.74), (.34, 0)], (s * (W / 2 - .2) if s > 0 else -W / 2 + .2, yy, z0 - .12), X * s, Z, .016) for yy in (q * (h - .14), q * (h - 1.0))]; grab(b.mat('nickel'), (s * (W / 2 + .0), q * (h - .1), z0 + .1), (s * (W / 2 + .0), q * (h - .1), z0 + 1.3), X * s, r=.014)
    rows = 13; k = 0
    for i in range(rows):
        y = -hv + .95 + i * (2 * hv - 1.9) / (rows - 1)
        for s in (-1, 1): seat(b, s * .86, y, z0); b.empty(f'seat_{k}', (s * .86, y, z0 + .47)); k += 1
    for s in (-1, 1):   # luggage racks
        zz = z0 + 1.86; b.mat('brass'); b.tube([(s * .98, -hv + .3, zz), (s * .98, hv - .3, zz)], .012); b.tube([(s * 1.1, -hv + .3, zz - .02), (s * 1.1, hv - .3, zz - .02)], .007); b.tube([(s * 1.22, -hv + .3, zz - .03), (s * 1.22, hv - .3, zz - .03)], .007)
        for i in range(12): y = -hv + .5 + i * (2 * hv - 1) / 11; b.tube([(s * 1.36, y, zz + .12), (s * 1.34, y, zz - .02), (s * 1.18, y, zz - .06), (s * .98, y, zz)], .012)
    b.mat('plush', (1.3, .7, .6)).box((0, 0, z0 + .006), (.55, 2 * hv - .2, .01)); [lampc(b, y, zs + .69) for y in (-7.2, -3.6, 0, 3.6, 7.2)]
    [b.empty(f'anchor_aisle_{i}', (0, -8 + i * 4, z0)) for i in range(5)]; truck6(b, -h + 3.4, 'truck_f'); truck6(b, h - 3.4, 'truck_r'); b.node('body')
def rpo(b):
    """Mail car: sorting cases and tables at the front, baggage and express at the rear, safe."""
    L, W = 18.6, 2.96; h = L / 2; z0, zs = 1.30, 3.38; D = [(-4.6, -3.5), (3.2, 5.0)]; wins = [(-7.6, -7.0), (-6.4, -5.8), (-2.4, -1.8), (-1.2, -.6), (.6, 1.2), (6.4, 7.0)]
    shell(b, L, W, wins, doors=D, name='RED RIVER & WESTERN', num='74', wz=(1.12, 1.72))
    for s in (-1, 1):
        x = W / 2; b.text('UNITED STATES MAIL', (s * (x + .002), -6.4 if False else -1.4, z0 + .50), Y * s, Z, .12, gap=.3); b.text('RAILWAY POST OFFICE', (s * (x + .002), -6.7, z0 + .50), Y * s, Z, .10, gap=.3)
        for i, (p, q) in enumerate(D):
            nm = f'door_{"mail" if i == 0 else "bag"}_{"r" if s > 0 else "l"}'; b.node(nm, (s * (x - .05), p, z0)); w = q - p + .08; b.mat(PU).box((s * (x - .045), (p + q) / 2, z0 + 1.0), (.03, w, 1.98)); b.mat('glass').box((s * (x - .045), (p + q) / 2, z0 + 1.45), (.034, w * .5, .5)); b.mat(PU); [b.beam((s * (x - .024), yy, z0 + .05), (s * (x - .024), yy, z0 + 1.95), .06, .012, up=X) for yy in (p, (p + q) / 2, q)]; [b.beam((s * (x - .024), p, zz), (s * (x - .024), q, zz), .012, .07, up=Z) for zz in (z0 + .1, z0 + 1.0, z0 + 1.9)]; grab(b.mat('nickel'), (s * (x - .03), p + .12, z0 + .9), (s * (x - .03), p + .12, z0 + 1.2), X * s); b.node('body'); b.mat(PU).beam((s * (x + .02), p - 1.2, z0 + 2.0), (s * (x + .02), q + .1, z0 + 2.0), .05, .05); [grab(b.mat('nickel'), (s * x, yy, z0 + .1), (s * x, yy, z0 + 1.4), X * s) for yy in (p - .12, q + .12)]
        b.mat('under').box((s * (x - .05), -4.05, z0 - .45), (.3, .9, .03)); [b.beam((s * (x - .02), yy, z0 - .45), (s * (x - .02), yy, z0), .05, .012, up=X) for yy in (-4.45, -3.65)]
        for y0, y1 in ((-h + .3, -4.8), (-3.3, .2)):   # sorting cases both sides over a sloping table
            n = int((y1 - y0) / .125); xx = s * (x - .30); b.mat('mahog').box((s * (x - .42), (y0 + y1) / 2, z0 + .93), (.58, y1 - y0, .035)); [b.box((s * (x - .42), yy, z0 + .46), (.5, .035, .92), grain=2) for yy in (y0, (y0 + y1) / 2, y1)]
            if y0 < -5: pass
            for z in range(6): b.box((xx, (y0 + y1) / 2, z0 + 1.02 + z * .155), (.28, y1 - y0, .010), grain=1) if z0 + 1.02 + z * .155 < zs - .2 else None
            for i in range(n + 1): b.box((xx, y0 + i * (y1 - y0) / n, z0 + 1.41), (.28, .009, .78), grain=2)
            b.box((s * (x - .155), (y0 + y1) / 2, z0 + 1.41), (.01, y1 - y0, .8), grain=1); b.mat('canvasbag')
            for i in range(n):
                for z in range(5):
                    if b.r.random() < .55: t = b.r.uniform(.02, .09); b.mat('paper').box((xx - s * .02, y0 + (i + .5) * (y1 - y0) / n, z0 + 1.03 + z * .155 + t / 2), (.2, .095, t), ch=.002)
            m = int((y1 - y0) / .55)
            for i in range(m): yy = y0 + .3 + i * (y1 - y0) / m; bag(b, (s * (x - .43), yy, z0), .22, .62, b.r)
    for q in (-1, 1): endwall(b, q * h, q, W, z0, zs, vest=False); leaf(b, 'door_end_f' if q < 0 else 'door_end_r', (-.38, q * h), (1, 0, 0), .76, 1.98, z0, key=PU); coupler(b, q * (h + .72), q); [ladder(b.mat('under'), (s * (W / 2 - .35), q * (h + .01), z0 + .1), Z, X, Y * q, 2.2) for s in (1,)]
    b.mat('mahog').wall((-W / 2 + .1, 1.6, z0), X, Z, W - .2, zs - z0 + .3, .04, holes=[(W / 2 - .1 - .4, 0, W / 2 - .1 + .4, 2.0)])   # partition
    # safe, trunks, crates, stove
    b.at(.85, 2.25, z0); b.mat('safe_black').box((0, 0, .47), (.72, .62, .82), ch=.03); [b.cyl((sx * .28, sy * .24, 0), (sx * .28, sy * .24, .07), .05, seg=12) for sx in (-1, 1) for sy in (-1, 1)]; b.node('door_safe', (.85 + .31, 2.25 - .32, z0 + .5)); b.box((-.02, -.335, .48), (.60, .05, .66), ch=.015); b.mat('nickel').cyl((-.12, -.36, .56), (-.12, -.40, .56), .05, seg=20, ch=.006); b.tube([(-.2, -.36, .40), (-.2, -.40, .40), (-.09, -.40, .40)], .012); b.text('EXPRESS CO.', (-.02, -.362, .70), X, Z, .05); [b.cyl((.29, -.35, z), (.29, -.35, z + .12), .018, seg=10) for z in (.25, .6)]; b.node('body'); b.pop(); b.empty('anchor_safe', (.85, 1.8, z0 + .5))
    for x, y, sx, sy, sz in ((-.95, 2.35, .55, .9, .55), (-.95, 5.7, .6, 1.0, .6), (.9, 5.6, .7, .9, .5), (.95, 5.6, .5, .7, .4)): trunk(b, x, y, z0 + (.5 if sz == .4 else 0), sx, sy, sz)
    for i in range(9): bag(b, (b.r.uniform(-.9, .9), b.r.uniform(6.8, 8.6), z0), .26, .7, b.r, lie=i % 2)
    b.mat('safe_black').lathe([(.16, 0), (.18, .03), (.15, .06), (.2, .2), (.2, .55), (.14, .62), (.06, .66), (.06, 1.95)], (1.05, 1.15, z0), Z, seg=20); [lampc(b, y, zs + .69) for y in (-6, -2, 3, 6.5)]
    b.mat('nickel').tube([(W / 2 + .0, -3.3, z0 + 1.0), (W / 2 + .35, -3.2, z0 + 1.0), (W / 2 + .55, -2.6, z0 + 1.0)], .02) # mail catcher arm
    truck6(b, -h + 3.1, 'truck_f'); truck6(b, h - 3.1, 'truck_r'); b.node('body')
define('paper', tex.cloth, color=(.78, .73, .60), seed=137, weave=8, rough=.8)
define('safe_black', tex.steel, color=(.12, .12, .125), rust=.05, dust=.3, rough=.4, seed=139)
define('leather', tex.steel, color=(.30, .18, .10), rust=0, dust=.3, rough=.6, seed=141)
def bag(b, p, r, h, rnd, lie=False):
    """Canvas mail sack."""
    import mathutils; o = rnd.uniform(0, 90); n = mathutils.noise.noise; x0, y0, z0 = p; tx, ty = rnd.uniform(-.1, .1), rnd.uniform(-.1, .1)
    def f(u, v):
        a = 2 * pi * u; q = (math.sin(min(1, v * 1.25) * pi / 2) ** .35 if v < .1 else 1) * (1 - .72 * max(0, (v - .72) / .28) ** 1.3 + (.25 if v > .95 else 0)); q = max(.02, q) if v > .001 else 0; d = V((math.cos(a), math.sin(a), 0)); w = 1 + .28 * n(V((d.x * 1.2 + o, d.y * 1.2, v * 3))) + .10 * n(V((d.x * 4 + o, d.y * 4, v * 5))); P = V((d.x * r * q * w + tx * v, d.y * r * .85 * q * w + ty * v, h * v))
        return V((x0 + P.x, y0 - h / 2 + P.z, z0 + max(.0, P.y * .8 + r * .62))) if lie else V((x0, y0, z0)) + P
    b.mat('canvasbag').grid((lambda u, v: f(1 - u, v)) if lie else f, 28, 22, wu=2 * pi * r, wv=h)
def trunk(b, x, y, z, sx, sy, sz):
    b.at(x, y, z); b.mat('leather').box((0, 0, sz / 2), (sx, sy, sz), ch=.02); b.mat('mahog'); [b.box((0, q * sy * .3, sz / 2), (sx + .02, .05, sz + .02), ch=.006) for q in (-1, 1)]; b.mat('brass'); [b.box((p * sx / 2, q * sy / 2, r * sz / 2 + sz / 2), (.07, .07, .07), ch=.012) for p in (-1, 1) for q in (-1, 1) for r in (-1, 1)]; b.box((-sx / 2 - .008, 0, sz * .72), (.012, .09, .11), ch=.004); [b.box((-sx / 2 - .006, q * sy * .2, sz * .72), (.01, .03, .07), ch=.002) for q in (-1, 1)]; b.pop()
