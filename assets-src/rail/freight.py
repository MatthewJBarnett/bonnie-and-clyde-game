"""Freight stock: boxcar, flatcar, tank car, caboose. Invented roads: RED RIVER & WESTERN (R.R.&W.), SABINE OIL."""
from parts import *
RED = (.36, .16, .12)
define('carwood', tex.boards, k=8, S=1.12, paint=RED, peel=.2, gloss=.7, dust=.4, seed=17, strength=1.1)
define('carsteel', tex.steel, color=(.33, .155, .115), rust=.18, dust=.45, rough=.66, seed=19)
define('tankblack', tex.steel, color=(.19, .185, .18), rust=.13, dust=.5, rough=.5, seed=23, S=2.2)
define('cabwood', tex.boards, k=14, S=1.12, paint=(.45, .13, .09), peel=.13, gloss=.62, dust=.35, seed=27, gap=.004)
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
