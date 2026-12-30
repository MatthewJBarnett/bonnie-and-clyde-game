"""Freight stock: boxcar, flatcar, tank car, caboose. Invented roads: RED RIVER & WESTERN (R.R.&W.), SABINE OIL."""
from parts import *
RED = (.36, .16, .12)
define('carwood', tex.boards, k=8, S=1.12, paint=RED, peel=.2, gloss=.7, dust=.4, seed=17, strength=1.1)
define('carsteel', tex.steel, color=(.33, .155, .115), rust=.18, dust=.45, rough=.66, seed=19)
define('tankblack', tex.steel, color=(.19, .185, .18), rust=.13, dust=.5, rough=.5, seed=23, S=2.2)
define('cabwood', tex.boards, k=14, S=1.12, paint=(.37, .145, .11), peel=.13, gloss=.62, dust=.35, seed=27, gap=.004)
CR = (1, .97, .9)

def boxcar(b):
    L, W, z0, H = 12.3, 2.6, 1.12, 2.62; h = L / 2; dw = .95; x = W / 2; zt = z0 + H
    b.node('body'); underframe(b, L, W + .1); [coupler(b, s * (h + .62), s) for s in (-1, 1)]
    b.mat('floorwood').box((0, 0, z0 - .03), (W, L, .06), grain=0, keep=True)
    for s in (-1, 1):
        for q in (-1, 1):                         # side sheathing either side of the door
            b.mat('carwood').wall((s * x, q * dw if s * q > 0 else q * h, z0), Y * s, Z, h - dw, H, .05, inner='inwood', du=1.3, dv=1.3) if False else None
        a, c = (-h, h) if s > 0 else (h, -h)
        b.mat('carwood').wall((s * x, a, z0), Y * s, Z, L, H, .05, holes=[(h - dw, .0, h + dw, H - .12)], inner='inwood', du=1.3, dv=1.3)
        b.mat('carsteel'); X0 = s * (x + .035)
        b.beam((X0, -h, z0 + .03), (X0, h, z0 + .03), .07, .16, 'C', keep=1); b.beam((X0, -h, zt - .05), (X0, h, zt - .05), .08, .13, 'L', keep=1)
        ys = [dw + .07, dw + 1.72, dw + 3.4, h - .05]
        for q in (-1, 1):
            for i, y in enumerate(ys): b.beam((X0, q * y, z0 + .1), (X0, q * y, zt - .1), .075, .09, 'T', up=(-s, 0, 0), keep=1)
            for i, (y0, y1) in enumerate(((ys[0], ys[1]), (ys[2], ys[1]), (ys[2], ys[3]))):
                b.beam((X0, q * (y0 + .06), zt - .16), (X0, q * (y1 - .06 if y1 > y0 else y1 + .06), z0 + .15), .07, .07, 'T', up=(-s, 0, 0), keep=1)
            for y in ys:
                for z in (z0 + .22, zt - .22):
                    b.prism([(-.13, -.12), (.13, -.12), (.13, .05), (.05, .13), (-.05, .13), (-.13, .05)], (X0 - s * .012, q * y, z), Y, Z, .014); [b.rivet((X0 - s * .004, q * y + dy, z + dz), X * s, .013) for dy in (-.09, .09) for dz in (-.07, .0)]
            b.beam((X0, q * dw, z0 + .12), (X0, q * dw, zt - .12), .06, .05)
        b.beam((s * (x + .13), -dw - .1, zt - .17), (s * (x + .13), dw + 2.05, zt - .17), .035, .06, keep=1); b.beam((s * (x + .11), -dw - .05, z0 + .015), (s * (x + .11), dw + 2.0, z0 + .015), .09, .03, 'L')
        ladder(b, (X0 + s * .02, (h - .32) * -s, z0 + .15), Z, Y, X * s, 2.3)
        b.tube([(s * (x + .02), -s * (h - .55), z0 - .08), (s * (x + .02), -s * (h - .55), .62), (s * (x + .02), -s * (h - .12), .62), (s * (x + .02), -s * (h - .12), z0 - .08)], .014)
        yl = -s * 0 + 3.7
        for q in (-1, 1): pass
        b.text('R.R.&W.', (X0 - s * .034 + s * .0, -s * -3.95 if False else (3.9 if s < 0 else -3.9), z0 + 1.62), Y * s, Z, .3, key='letter'); b.text('46218', (X0 - s * .034, 3.9 if s < 0 else -3.9, z0 + 1.2), Y * s, Z, .22)
        b.text('CAPY 80000', (X0 - s * .034, 3.9 if s < 0 else -3.9, z0 + .78), Y * s, Z, .1); b.text('LT WT 44600', (X0 - s * .034, 3.9 if s < 0 else -3.9, z0 + .6), Y * s, Z, .1); b.text('RED RIVER', (X0 - s * .034, -3.9 if s < 0 else 3.9, z0 + 1.7), Y * s, Z, .2); b.text('& WESTERN', (X0 - s * .034, -3.9 if s < 0 else 3.9, z0 + 1.38), Y * s, Z, .2)
    for q in (-1, 1):                             # ends
        b.mat('carwood').wall((q * -x if q < 0 else x, q * h, z0), X * -q, Z, W, H, .05, inner='inwood') if False else None
        b.mat('carwood').wall((-x if q < 0 else x, q * h, z0), X if q < 0 else -X, Z, W, H, .05, inner='inwood', du=1.3, dv=1.3)
        gab = [(-x, 0), (x, 0), (0, .3)]; b.prism(gab, (0, q * (h - .025), zt), X, Z, .05, keep=1); b.mat('carsteel')
        for u in (-.45, .45): b.beam((u, q * (h + .04), z0 - .1), (u, q * (h + .04), zt + .1), .09, .09, 'I', up=Y, keep=1)
        for u in (-1, 1): b.beam((u * (x - .02), q * (h + .02), z0), (u * (x - .02), q * (h + .02), zt), .09, .09, 'L', up=Y * -q)
        [b.box((u * (x + .01), q * (h - .02), z0 + H / 2), (.09, .09, H), keep=1) for u in (-1, 1)]; b.beam((-x, q * (h + .05), z0 - .1), (x, q * (h + .05), z0 - .1), .1, .26, 'C', keep=1); b.text('46218', (0, q * (h + .002), zt - .55), X * -q, Z, .18); ladder(b, (q * (x - .33), q * (h + .02), z0 + .15), Z, X, Y * q, 2.3)
    y = h + .13; b.mat('under', (.6, .5, .45)); b.cyl((-.68, y, z0 - .2), (-.68, y, zt + .62), .017, seg=6); brakewheel(b, (-.68, y, zt + .62), Z); b.box((-.68, y, zt - .55), (.4, .28, .035)); b.beam((-.68, y - .1, z0 + .1), (-.68, y - .1, z0 + .1001), .05) if False else None
    # roof: outside metal sheets with seams, running board
    def slope(s): b.mat('carsteel', (.8, .8, .8)).push(Matrix.Translation((0, 0, zt + .31)) @ Matrix.Rotation(s * .2155, 4, 'Y')); b.box((s * .7, 0, -.0), (1.44, L + .12, .028), keep=True); [b.box((s * .7, -h + (i + .5) * L / 14, .026), (1.44, .04, .034)) for i in range(14)]; b.pop()
    slope(1); slope(-1); b.mat('floorwood')
    for u in (-.16, 0, .16): b.box((u, 0, zt + .4), (.15, L + .5, .035), ch=.004, keep=1)
    b.mat('carsteel'); [b.box((0, -h + (i + .5) * L / 10, zt + .355), (.5, .05, .05)) for i in range(10)]
    for i in range(15): b.mat('floorwood') if i == 0 else None; b.box((0, -h + .35 + i * (L - .7) / 14, zt - .02), (W - .08, .07, .1), keep=False)
    for s, n in ((-1, 'door_r'), (1, 'door_l')):  # sliding doors, slide toward +Y
        X1 = s * (x + .1); b.node(n, (X1, 0, z0)).mat('carwood').box((X1, 0, z0 + H / 2 - .02), (.05, 2 * dw + .12, H - .2), grain=2, keep=True); b.mat('carsteel')
        for z in (z0 + .16, z0 + H * .5, zt - .3): b.beam((X1 + s * .035, -dw - .05, z), (X1 + s * .035, dw + .05, z), .018, .11)
        for q in (-1, 1): b.beam((X1 + s * .035, q * dw, z0 + .1), (X1 + s * .035, q * dw, zt - .25), .018, .1, up=Y); b.box((X1 + s * .03, q * .7, zt - .14), (.05, .16, .16)); [b.rivet((X1 + s * .044, q * dw, z0 + .2 + i * .19), X * s, .011) for i in range(12)]
        b.beam((X1 + s * .035, -dw, z0 + .2), (X1 + s * .035, dw, zt - .34), .016, .07); b.box((X1 + s * .06, -dw + .18, z0 + 1.1), (.05, .3, .05)); grab(b, (X1 + s * .03, -dw + .35, z0 + .9), (X1 + s * .03, -dw + .35, z0 + 1.3), X * s)
    b.node('body'); truck(b, -4.4, 'truck_f'); truck(b, 4.4, 'truck_r'); b.node('body')
    b.col((0, 0, z0 - .1), (W, L, .25)); b.col((0, 0, zt + .2), (W, L, .4)); [b.col((s * x, q * (h + dw) / 2, z0 + H / 2), (.12, h - dw, H)) for s in (-1, 1) for q in (-1, 1)]; [b.col((0, q * h, z0 + H / 2), (W, .12, H)) for q in (-1, 1)]
    b.empty('anchor_floor', (0, 0, z0)); b.empty('coupler_f', (0, -h - .62, .84)); b.empty('coupler_r', (0, h + .62, .84))

def flatcar(b):
    L, W = 12.6, 2.9; h = L / 2; z = 1.12; underframe(b, L, W, z=z - .05, sill=.3); [coupler(b, s * (h + .62), s) for s in (-1, 1)]; n = 58
    for i in range(n): y = -h + (i + .5) * L / n; b.mat('floorwood').box((b.r.uniform(-.012, .012), y, z + b.r.uniform(-.004, .004)), (W + .05, L / n - b.r.uniform(.005, .014), .065), ch=.005)
    b.mat('carsteel')
    for s in (-1, 1):
        b.beam((s * (W / 2 + .03), -h, z - .13), (s * (W / 2 + .03), h, z - .13), .1, .32, 'C'); b.rivets((s * (W / 2 + .082), -h + .1, z - .2), (s * (W / 2 + .082), h - .1, z - .2), .16, X * s, .011); b.text('R.R.&W. 8840', (s * (W / 2 + .084), -2.6 * s, z - .19), Y * s, Z, .14)
        for i in range(9): y = -h + .6 + i * (L - 1.2) / 8; b.prism([(-.09, -.12), (.09, -.12), (.07, .02), (-.07, .02)], (s * (W / 2 + .15), y, z - .06), Y, Z, .012); [b.box((s * (W / 2 + .115), y + q * .07, z - .1), (.07, .012, .16)) for q in (-1, 1)]; b.rivet((s * (W / 2 + .157), y, z - .1), X * s, .012)
        b.tube([(s * (W / 2 - .1), -s * (h - .5), z - .2), (s * (W / 2 - .05), -s * (h - .5), .60), (s * (W / 2 - .05), -s * (h - .1), .60), (s * (W / 2 - .1), -s * (h - .1), z - .2)], .014)
    for s in (-1, 1): b.beam((-W / 2 - .06, s * (h + .04), z - .13), (W / 2 + .06, s * (h + .04), z - .13), .1, .32, 'C')
    b.mat('under').cyl((-1.1, h + .1, z - .3), (-1.1, h + .1, z + .9), .018, seg=8); brakewheel(b, (-1.1, h + .1, z + .9), Z); truck(b, -4.5, 'truck_f'); truck(b, 4.5, 'truck_r'); b.node('body'); b.col((0, 0, z - .1), (W, L, .32)); b.empty('anchor_deck', (0, 0, z + .035)); b.empty('coupler_f', (0, -h - .62, .84)); b.empty('coupler_r', (0, h + .62, .84))
def tankcar(b):
    L = 11.0; h = L / 2; R = 1.02; zc = 2.32; T = 9.7; t = T / 2; underframe(b, L, 2.5, z=1.12, tank=False); [coupler(b, s * (h + .62), s) for s in (-1, 1)]; b.mat('tankblack')
    pr = [(0, -t - .28), (.35, -t - .265), (.68, -t - .20), (.9, -t - .10), (R - .02, -t + .03), (R, -t + .1), (R, t - .1), (R - .02, t - .03), (.9, t + .10), (.68, t + .20), (.35, t + .265), (0, t + .28)]; pr = [p for q in range(len(pr) - 1) for p in ([pr[q]] if pr[q + 1][1] - pr[q][1] < 2 else [(R, pr[q][1] + (pr[q + 1][1] - pr[q][1]) * k / 12) for k in range(12)])] + [pr[-1]]; b.lathe(pr, (0, 0, zc), Y, seg=48)
    for y in (-t + .12, -t + .2, -2.0, -1.92, 0 - .04, .04, 1.92, 2.0, t - .2, t - .12): b.ring((0, y, zc), Y, R, 78, r=.011)
    for y in (-3.4, -1.0, 1.0, 3.4): b.lathe([(R + .001, -.04), (R + .012, -.036), (R + .012, .036), (R + .001, .04)], (0, y, zc), Y, seg=48); [b.cyl((s * (R + .04), y, zc - .5), (s * (R - .1), y, 1.15), .022, seg=8) for s in (-1, 1)]
    b.lathe([(.66, -.12), (.62, .0), (.62, .5), (.6, .56), (.45, .63), (.25, .67), (0, .68)], (0, 0, zc + R - .06), Z, seg=36); b.ring((0, 0, zc + R + .02), Z, .62, 44, r=.011); b.ring((0, 0, zc + R + .38), Z, .62, 44, r=.011); b.lathe([(.24, 0), (.27, .01), (.27, .06), (.2, .09), (0, .1)], (0, 0, zc + R + .60), Z, seg=24); [b.mat('under').lathe([(.05, 0), (.05, .12), (.08, .13), (.08, .2), (0, .24)], (x, .3, zc + R + .52), Z, seg=14) for x in (-.3, .3)]
    for s in (-1, 1):
        x = R + .26; zz = zc - .1; b.mat('floorwood').box((s * x, 0, zz), (.34, T - .2, .045)); b.mat('under'); [b.prism([(0, 0), (.44, 0), (.44, -.05), (.02, -.3)], (s * (R - .02), y, zz - .02), X * s, Z, .02) for y in (-4, -2, 0, 2, 4)]; hr = [(s * (x + .1), y, zz + .95) for y in (-t + .1, -2.4, 0, 2.4, t - .1)]; b.tube(hr, .016); [b.tube([p, (p[0], p[1], zz)], .014) for p in hr]
        b.text('SABINE OIL', (s * (R + .003) * .985, -2.6 * s, zc + .16), Y * s, Z, .34, gap=.34); b.text('SOX 311', (s * (R + .006), 2.9 * s, zc + .2), Y * s, Z, .2); b.text('CAPY 8000 GALS', (s * (R + .006), 2.9 * s, zc - .02), Y * s, Z, .09); ladder(b.mat('under'), (s * (R + .33), .5, zz), Z, Y, X * s, .01) if False else None; b.tube([(s * (R + .1), -.35, zz), (s * (R - .08), -.35, zc + .75), (s * .6, -.35, zc + R)], .016); b.tube([(s * (R + .1), .35, zz), (s * (R - .08), .35, zc + .75), (s * .6, .35, zc + R)], .016); [b.cyl((s * (R + .1 - .16 * (k / 5) ** 2), -.35, zz + .2 + k * .19), (s * (R + .1 - .16 * (k / 5) ** 2), .35, zz + .2 + k * .19), .011, seg=8) for k in range(5)]
        [b.mat('timber').box((s * .62, y, 1.42), (.5, .5, .5), ch=.02) for y in (-4.1, 4.1)]
    b.mat('under').cyl((-.9, h + .1, .9), (-.9, h + .1, 2.3), .018, seg=8); brakewheel(b, (-.9, h + .1, 2.3), Z); b.lathe([(.1, 0), (.1, .25), (.14, .26), (.14, .32)], (0, 0, .92), Z, seg=14); truck(b, -3.9, 'truck_f'); truck(b, 3.9, 'truck_r'); b.node('body'); b.col((0, 0, zc), (1.9, T, 1.9)); b.col((0, 0, 1.1), (2.9, L, .3)); b.empty('coupler_f', (0, -h - .62, .84)); b.empty('coupler_r', (0, h + .62, .84)); b.empty('valve', (0, 0, .95))
def gondola(b):
    L, W, z0, H = 12.2, 2.9, 1.14, 1.25; h = L / 2; x = W / 2; underframe(b, L, W, z=z0 - .05); [coupler(b, s * (h + .62), s) for s in (-1, 1)]; b.mat('floorwood').box((0, 0, z0 - .02), (W, L, .06), grain=0)
    for s in (-1, 1):
        a = -h if s > 0 else h; b.mat('carwood').wall((s * x, a, z0), Y * s, Z, L, H, .06, inner='inwood', du=1.2); b.mat('carsteel').beam((s * x, -h, z0 + H + .03), (s * x, h, z0 + H + .03), .12, .06, 'L'); b.beam((s * (x + .04), -h, z0 - .12), (s * (x + .04), h, z0 - .12), .1, .28, 'C')
        for i in range(9): y = -h + .08 + i * (L - .16) / 8; b.prism([(0, 0), (.11, 0), (.06, H + .2), (0, H + .2)], (s * (x + .005), y, z0 - .18), X * s, Z, .012); b.beam((s * (x + .012), y, z0 - .15), (s * (x + .012), y, z0 + H), .13, .012, up=X); b.rivets((s * (x + .018), y - .045, z0), (s * (x + .018), y - .045, z0 + H - .05), .1, X * s, .01); b.rivets((s * (x + .018), y + .045, z0), (s * (x + .018), y + .045, z0 + H - .05), .1, X * s, .01)
        b.text('R.R.&W.', (s * (x + .003), -2.2 * s, z0 + .75), Y * s, Z, .28); b.text('20617', (s * (x + .003), -2.2 * s, z0 + .38), Y * s, Z, .2); ladder(b, (s * (x + .03), -s * (h - .32), z0 - .1), Z, Y, X * s, 1.2)
    for q in (-1, 1): b.mat('carwood').wall((-x if q < 0 else x, q * h, z0), X if q < 0 else -X, Z, W, H, .06, inner='inwood'); b.mat('carsteel'); [b.beam((u, q * (h + .04), z0 - .1), (u, q * (h + .04), z0 + H), .09, .09, 'I', up=Y) for u in (-.7, .7)]; b.beam((-x, q * h, z0 + H + .03), (x, q * h, z0 + H + .03), .12, .06, 'L'); b.col((0, q * h, z0 + H / 2), (W, .1, H))
    truck(b, -4.4, 'truck_f'); truck(b, 4.4, 'truck_r'); b.node('body'); b.col((0, 0, z0 - .06), (W, L, .14)); [b.col((s * x, 0, z0 + H / 2), (.1, L, H)) for s in (-1, 1)]; b.empty('anchor_load', (0, 0, z0 + .02)); b.empty('coupler_f', (0, -h - .62, .84)); b.empty('coupler_r', (0, h + .62, .84))
def caboose(b):
    L, W, z0, H = 9.4, 2.75, 1.16, 2.05; h = L / 2; x = W / 2; e = h - .85; zt = z0 + H; underframe(b, L, W, z=z0 - .05); [coupler(b, s * (h + .62), s) for s in (-1, 1)]; b.mat('floorwood').box((0, 0, z0 - .02), (W, L, .06), grain=0); wn = [(-2.6, -1.95), (1.9, 2.55)]
    for s in (-1, 1):
        a = -e if s > 0 else e; hs = [((p - a) * s if s > 0 else (a - q), .85, (q - a) * s if s > 0 else (a - p), 1.6) for p, q in wn]; b.mat('cabwood').wall((s * x, a, z0), Y * s, Z, 2 * e, H, .06, holes=hs, grain='v', inner='inwood'); b.mat('carsteel').beam((s * (x + .02), -e, z0 - .07), (s * (x + .02), e, z0 - .07), .09, .2, 'C')
        for p, q in wn: framed_window(b, (s * x, p if s > 0 else q, z0 + .85), Y * s, Z, .65, .75, 'inwood', vb=1, bar=.03); b.mat('cabwood').box((s * (x + .02), (p + q) / 2, z0 + 1.63), (.05, .8, .06)); b.box((s * (x + .03), (p + q) / 2, z0 + .83), (.08, .8, .035))
        b.text('RED RIVER & WESTERN', (s * (x + .002), 0, z0 + 1.76), Y * s, Z, .16, gap=.34); b.text('0412', (s * (x + .002), -.3 * s, z0 + .95), Y * s, Z, .26)
        for q in (-1, 1): b.mat('under'); grab(b, (s * (x + .0), q * (e - .1), z0 + .2), (s * x, q * (e - .1), z0 + 1.5), X * s, r=.014); [b.box((s * (x - .1), q * (h - .42), z), (.3, .7, .03)) for z in (.45, .78)]; [b.beam((s * (x - .0), q * (h - .42 + k), .42), (s * (x - .0), q * (h - .42 + k), z0), .05, .012, up=X) for k in (-.34, .34)]; b.tube([(s * (x - .04), q * (h - .06), z0), (s * (x - .04), q * (h - .06), zt + .1)], .02); b.tube([(s * .45, q * (h - .05), z0), (s * .45, q * (h - .05), z0 + .95), (s * (x - .08), q * (h - .05), z0 + .95)], .016); b.tube([(s * .45, q * (h - .05), z0 + .5), (s * (x - .08), q * (h - .05), z0 + .5)], .012)
    for q in (-1, 1): o = -x if q < 0 else x; b.mat('cabwood').wall((o, q * e, z0), X if q < 0 else -X, Z, W, H, .06, holes=[(x - .38, 0, x + .38, 1.9)], grain='v', inner='inwood'); b.prism([(-x, 0), (x, 0), (x * .5, .2), (0, .27), (-x * .5, .2)], (0, q * (e - .03), zt), X, Z, .06); b.node('door_f' if q < 0 else 'door_r', (-.38, q * (e - .03), z0)); b.box((0, q * (e - .03), z0 + .47), (.75, .04, .93)); [b.box((u, q * (e - .03), z0 + 1.4), (.1, .04, .95)) for u in (-.325, .325)]; b.box((0, q * (e - .03), z0 + 1.84), (.75, .04, .1)); b.mat('glass').box((0, q * (e - .03), z0 + 1.38), (.56, .006, .84)); b.node('body'); b.mat('under'); brakewheel(b, (.85, q * (h - .1), z0 + 1.15), Z); b.cyl((.85, q * (h - .1), z0 - .3), (.85, q * (h - .1), z0 + 1.15), .017, seg=8); ladder(b, (-.85, q * (h - .02), z0), Z, X, Y * q, 2.3); b.mat('lamp_red').cyl((.0 + x - .1, q * (e + .12), zt - .3), (x - .1, q * (e + .2), zt - .3), .06, seg=14); b.mat('under').box((x - .1, q * (e + .06), zt - .3), (.17, .13, .22), ch=.02)
    rp = [(-x - .1, zt - .02), (-x * .55, zt + .2), (0, zt + .29), (x * .55, zt + .2), (x + .1, zt - .02)]; b.mat('carsteel', (.7, .7, .7)).sweep(rp + [(u, v - .04) for u, v in rp[::-1]], (0, -h - .05, 0), (0, h + .05, 0), up=Z)
    c0, c1 = -.2, 2.0; zc = zt + .2; b.mat('cabwood')   # cupola
    for s in (-1, 1): b.wall((s * .95, c0 if s > 0 else c1, zc - .1), Y * s, Z, c1 - c0, .95, .05, holes=[(.25, .35, .95, .82), (1.25, .35, 1.95, .82)], grain='v', inner='inwood'); [framed_window(b, (s * .95, (c0 + p) if s > 0 else (c1 - p), zc + .25), Y * s, Z, .7, .47, 'inwood') for p in (.25, 1.25)]; b.mat('cabwood')
    for q, y in ((-1, c0), (1, c1)): b.mat('cabwood').wall((-.95 if q < 0 else .95, y, zc - .1), X if q < 0 else -X, Z, 1.9, .95, .05, holes=[(.2, .4, .8, .82), (1.1, .4, 1.7, .82)], grain='v', inner='inwood'); [framed_window(b, ((-.95 + p) if q < 0 else (.95 - p), y, zc + .3), X if q < 0 else -X, Z, .6, .42, 'inwood') for p in (.2, 1.1)]
    rp = [(-1.1, zc + .83), (0, zc + 1.0), (1.1, zc + .83)]; b.mat('carsteel', (.7, .7, .7)).sweep(rp + [(u, v - .035) for u, v in rp[::-1]], (0, c0 - .15, 0), (0, c1 + .15, 0), up=Z); b.mat('under').lathe([(.07, 0), (.07, .9), (.13, .92), (.13, .96), (0, 1.06)], (-.6, -1.8, zt + .1), Z, seg=14)
    b.mat('inwood'); [b.box((s * 1.0, y, z0 + .42), (.65, 1.9, .06)) or b.box((s * 1.0, y, z0 + .2), (.6, 1.8, .4)) for s, y in ((1, -1.9), (-1, .6))]; b.mat('under').lathe([(.2, 0), (.22, .05), (.18, .1), (.24, .3), (.24, .6), (.1, .72), (.07, .75), (.07, 2.1)], (-.6, -1.8, z0 + .02), Z, seg=22); b.empty('seat_0', (1, -1.9, z0 + .46)); truck(b, -2.9, 'truck_f'); truck(b, 2.9, 'truck_r'); b.node('body'); b.col((0, 0, z0 - .06), (W, L, .14)); [b.col((s * x, 0, z0 + H / 2), (.1, 2 * e, H)) for s in (-1, 1)]; [b.col((s * .9, q * e, z0 + H / 2), (.95, .1, H)) for s in (-1, 1) for q in (-1, 1)]; b.col((0, 0, zt + .1), (W, L, .3)); b.empty('coupler_f', (0, -h - .62, .84)); b.empty('coupler_r', (0, h + .62, .84))
