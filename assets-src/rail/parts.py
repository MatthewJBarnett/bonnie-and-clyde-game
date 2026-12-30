"""Shared railway parts: wheelsets, trucks, couplers, hand rails, underframes."""
from rk import *
G = .7175                                        # half the 1.435 m gauge
define('under', tex.steel, color=(.185, .165, .15), rust=.3, dust=.6, rough=.72, seed=5, S=1.2, strength=1.5)
DK = (.84, .80, .78); LT = (1, .97, .94)
define('black', tex.steel, color=(.2, .2, .205), rust=.09, dust=.42, rough=.46, seed=9, S=2.)
define('bare', tex.bare)
define('rusty', tex.rusty)
define('timber', tex.timber)
define('floorwood', tex.boards, k=8, S=1.2, wood=(.4, .33, .26), dust=.5, seed=3, joint=True)
define('inwood', tex.boards, k=12, S=1.2, wood=(.5, .4, .29), dust=.2, seed=8, gap=.003, strength=.7)

def wheelset(b, y, z, R=.419, axle=.07, spoke=0, half=.98):
    b.mat('under', DK); k = R / .419
    for s in (-1, 1):
        x = s * (G - .037); a = X * s
        b.lathe([(.085, -.05), (.14 * k, -.04), (.16 * k, .03), (R - .09, .035), (R - .075, .0), (R + .028, .0)], (x, y, z), a, seg=28, keep=1)
        b.lathe([(R + .028, 0), (R + .03, .012), (R + .024, .026), (R + .004, .04), (R, .13)], (x, y, z), a, seg=28, tint=LT, keep=1)
        b.lathe([(R, .13), (R - .075, .137), (R - .09, .075), (.17 * k, .09), (.14 * k, .145), (.09, .15), (0, .15)], (x, y, z), a, seg=28, keep=1)
    b.cyl((-half, y, z), (half, y, z), axle, seg=10, keep=1)
def wheel_nodes(b, ys, z=.419, R=.419, prefix='wheel_', parent=None, i0=1, **k):
    for i, y in enumerate(ys): b.node(f'{prefix}{i + i0}', (0, y, z), parent); wheelset(b, y, z, R, **k)
def spring(b, x, y, z0, z1, r=.055, n=5):
    k = 10; b.tube([(x + r * .8 * math.cos(2 * pi * i / k), y + r * .8 * math.sin(2 * pi * i / k), z0 + (z1 - z0) * i / (n * k)) for i in range(n * k + 1)], r * .24, seg=6, curve=False)
    b.cyl((x, y, z0 - .015), (x, y, z0 + .012), r * 1.1, seg=10); b.cyl((x, y, z1 - .012), (x, y, z1 + .015), r * 1.1, seg=10)
def truck(b, y0, name, wb=1.676, parent=None):
    """Cast side-frame freight truck, 33 inch wheels."""
    b.node(name, (0, y0, .75), parent).mat('under', DK); w = wb / 2; b.at(0, y0, 0)
    for s in (-1, 1):
        x = s * 1.0
        top = [(-w - .17, .52), (-w - .12, .575), (-w + .14, .585), (-.42, .79), (.42, .79), (w - .14, .585), (w + .12, .575), (w + .17, .52), (w + .12, .5), (w - .17, .5), (.36, .7), (-.36, .7), (-w + .17, .5), (-w - .12, .5)]
        bot = [(-w + .1, .42), (-.4, .2), (.4, .2), (w - .1, .42), (w - .12, .33), (.36, .12), (-.36, .12), (-w + .12, .33)]
        for p in (top, bot): b.prism(p, (x, 0, 0), Y, Z, .1, keep=1)
        for q in (-1, 1): b.box((x, q * .36, .44), (.12, .085, .6), keep=1); b.box((x, q * w, .425), (.17, .23, .26), ch=.03, keep=1); b.box((x + s * .09, q * w, .43), (.03, .19, .2), ch=.012); b.bolt((x + s * .1, q * w, .5), X * s, .018, .02)
        for q in (-1, 1):
            for u in (-.05, .06): spring(b, x + u, q * .13, .2, .5)
        b.box((x, 0, .16), (.2, .6, .05))
        for q in (-1, 1): b.box((x * .755, q * (w - .47), .43), (.07, .05, .28))          # brake shoes
    b.box((0, 0, .6), (2.16, .3, .2), ch=.03, keep=1); b.cyl((0, 0, .68), (0, 0, .82), .17, seg=14)
    for q in (-1, 1): b.beam((-.8, q * (w - .46), .36), (.8, q * (w - .46), .36), .07, .1, 'C'); b.box((q * .62, 0, .73), (.16, .2, .07))
    b.beam((0, -w + .46, .5), (0, w - .46, .36), .05, .02); b.pop()
    wheel_nodes(b, [y0 - w, y0 + w], prefix=f'wheel_{name[-1]}', parent=name)
def coupler(b, y, s, z=.84):
    """Knuckle coupler with draft gear, sticking out in direction s along Y; pulling face at y."""
    b.mat('under', DK); f = lambda d: y - s * d
    b.box((0, f(.42), z), (.14, .5, .16), ch=.03); b.box((0, f(.215), z), (.24, .11, .23), ch=.045); b.cyl((s * .1, f(.09), z - .16), (s * .1, f(.09), z + .17), .024, seg=8); b.cyl((s * .1, f(.09), z + .165), (s * .1, f(.09), z + .185), .038, seg=8)
    b.prism([(-.17, .0), (-.17, .26), (.02, .26), (.02, .16), (-.06, .13), (-.09, .02)] if s > 0 else [(.17, 0), (.17, -.26), (-.02, -.26), (-.02, -.16), (.06, -.13), (.09, -.02)], (0, f(.18), z), X, Y, .23)
    b.prism([(.03, .26), (.17, .22), (.17, .05), (.09, .05), (.07, .15), (.03, .18)] if s > 0 else [(-.03, -.26), (-.17, -.22), (-.17, -.05), (-.09, -.05), (-.07, -.15), (-.03, -.18)], (0, f(.24), z), X, Y, .28)
    b.tube([(-.12, f(.2), z + .1), (-.12, f(.2), z + .22), (-.5, f(.24), z + .2), (-1.1, f(.24), z + .16), (-1.15, f(.24), z - .02)], .012)
    b.tube([(.32, f(.5), z - .08), (.33, f(.25), z - .1), (.34, f(.12), z - .22), (.36, f(.06), z - .42)], .026, seg=7); b.cyl((.36, f(.06), z - .42), (.37, f(.03), z - .52), .036, seg=8)
def grab(b, p0, p1, n, off=.06, r=.011):
    p0, p1, n = V(p0), V(p1), V(n).normalized() * off; d = (p1 - p0).normalized() * .025
    b.tube([p0, p0 + n * .8, p0 + n + d, p1 + n - d, p1 + n * .8, p1], r, seg=5)
def ladder(b, o, up, side, n, H, W=.42, step=.38, off=.07):
    o, up, side, n = V(o), V(up), V(side), V(n); k = int(H / step)
    for i in range(k + 1): grab(b, o + up * (i * step) - side * W / 2, o + up * (i * step) + side * W / 2, n, off)
def brakewheel(b, p, axis, R=.2):
    p, a = V(p), V(axis).normalized(); u = a.orthogonal().normalized(); w = a.cross(u); k = 16 if b.level == 0 else 8
    b.tube([p + (u * math.cos(2 * pi * i / k) + w * math.sin(2 * pi * i / k)) * R for i in range(k + 1)], .014, seg=5, caps=False)
    for i in range(5): t = 2 * pi * i / 5; b.beam(p, p + (u * math.cos(t) + w * math.sin(t)) * R, .02, .012)
    b.cyl(p - a * .04, p + a * .04, .035, seg=8)
def underframe(b, L, W, z=1.05, sill=.3, tank=True):
    """Fish-belly centre sill, bolsters, cross bearers, brake gear. L between end sills."""
    b.mat('under', DK); h = L / 2
    for s in (-1, 1):
        b.prism([(-h, 0), (h, 0), (h, -.28), (h * .55, -.3), (h * .35, -.52), (-h * .35, -.52), (-h * .55, -.3), (-h, -.28)], (s * .16, 0, z), Y, Z, .012, keep=1)
        b.box((s * .2, 0, z - .52), (.1, L * .68, .012)) if False else None
        b.beam((s * (W / 2 - .06), -h, z - .11), (s * (W / 2 - .06), h, z - .11), .09, .2, 'C', keep=1)
    for y in (-h * .55, -h * .3, 0, h * .3, h * .55): b.box((0, y, z - .1), (W - .2, .1, .16))
    if tank:
        b.cyl((-.95, -.9, z - .32), (-.95, .3, z - .32), .19, seg=14, ch=.03); b.cyl((.8, .5, z - .3), (.8, 1.1, z - .3), .14, seg=12, ch=.02); b.box((-.95, .75, z - .32), (.26, .34, .3))
        b.tube([(-.95, .3, z - .3), (-.7, .6, z - .2), (-.4, .8, z - .2), (-.35, h - .3, z - .2)], .017); b.tube([(.8, .5, z - .3), (.5, -.6, z - .35), (.4, -h + 1.8, z - .4)], .015); b.tube([(-.3, -h + .1, z - .16), (-.3, h - .1, z - .16)], .02)
def framed_window(b, o, u, v, w, h, mat, t=.06, bar=0, glass='glass', depth=.05, tint=None, vb=0):
    """Sash with glass filling the hole whose lower-left corner is o; outside is u x v."""
    u, v = V(u), V(v); n = u.cross(v); o = V(o) - n * depth; b.mat(mat, tint)
    for p, q in ((o + v * t / 2, o + u * w + v * t / 2), (o + v * (h - t / 2), o + u * w + v * (h - t / 2))): b.beam(p, q, .035, t, up=v)
    for p in (o + u * t / 2, o + u * (w - t / 2)): b.beam(p + v * t, p + v * (h - t), t, .035, up=n)
    if bar and b.level == 0: b.beam(o + v * h * .5, o + u * w + v * h * .5, .03, bar, up=v)
    for i in range(vb): b.beam(o + u * w * (i + 1) / (vb + 1) + v * t, o + u * w * (i + 1) / (vb + 1) + v * (h - t), .025, .025, up=n)
    b.mat(glass).add([o + u * t * .5, o + u * (w - t * .5), o + u * (w - t * .5) + v * h, o + v * h], [(0, 1, 2, 3)], [[(0, 0), (1, 0), (1, 1), (0, 1)]], True)
