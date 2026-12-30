"""Shared chassis, cab, bed and load for the truck family."""
import math, random
from trucks_lib import *

def duals(r=.42, w=.155, rim=.27, dish=.02, off=.095, st='wheel', nh=6, nt=30):
    def f(h):
        x, y, z = h; k = len(PARTS); tyre((x + off, y, z), r, w, rim); [q.mirx(x) for q in PARTS[k:]]; wheel_disc((x + off, y, z), r, w, rim, -.045, st, nh, 'iron', cap=.075, lugs=8, back=False)
        lathe([(0, -off - w * .5), (rim * .95, -off - w * .5), (rim * .95, -off + w * .2), (.10, -off + w * .2), (.10, off - .02), (0, off - .02)], h, 'x', 20, 'iron')
    return f
def single(r=.42, w=.15, rim=.27, dish=.035, st='wheel', nh=6, nt=30, cap=.055):
    def f(h): tyre(h, r, w, rim); wheel_disc(h, r, w, rim, dish, st, nh, cap=cap)
    return f

def truck(rad=None, hd=None, wheels=True, colors=None, fender_st='enamel', y1=2.75, lampst='nickel', cabrear=.24, doors=True, W=.70, cabtop=1.92, ry=1.73, louv=18, tr=.76, front=None, rear=None, axle=.36, ex=True, xo=.93, tank=True, bump='enamel', roofst=None, engine=True, tf=.74, body=None):
    """AA-class chassis, front sheet metal and closed cab. Returns the cab body."""
    fy, wr = -1.72, .42; zt = .70; spec('wheel', **{**SPEC['enamel'], 'col': colors or (.16, .02, .012), 'dust': .75, 'edge': (.10, .05, .03), 'rust': .12})
    chassis(-2.10, y1, zt, fy, ry, wr, tf, tr, w=axle, ex=(-.42, min(y1 - .1, ry + .75)) if ex else None, engine=(-1.36, .98, .56) if engine else None)
    if wheels: wheels4(fy, ry, tf, tr, wr, front or single(), rear or duals())
    R = dict(y=-1.80, w=.285, z0=.70, z1=1.255, n=4.2, st='nickel', bars=0, badge='brass'); R.update(rad or {}); radiator(**R); yr = R['y'] + R.get('depth', .10)
    hood(yr - .004, -1.02, (R['w'] - .004, R['z0'] + .06, R['z1'] - .004), (.52, .76, 1.335), R['n'], 3.6, louv, **(hd or {}))
    cowl(-1.017, -.70, (.522, .76, 1.337), W - .04, 1.36, .66)
    b = Body(-.72, cabrear, curve([(-.72, W - .04), (-.35, W), (1, W)]), .60, 1.36, cabtop, tum=.045, low=.02, r=.13, crown=.045, rf=.04, rr=.12, rake=.045, ny=.17) if body is None else body
    # inner splash aprons and the front crossbar with lamps
    sweep([(.31, -1.98, .66), (.33, -1.6, .72), (.44, -1.05, .72), (.50, -.72, .66)], [(-.004, -.10), (.004, -.10), (.004, .12), (-.004, .12)], fender_st, up=(0, 0, 1)).mir()
    fender(fender_st, [(-2.285, .44), (-2.255, .62), (-2.13, .82), (-1.93, .945), (-1.70, .985), (-1.47, .945), (-1.25, .82), (-1.06, .64), (-.88, .50), (-.70, .445)], lambda t: lerp(.50, .37, min(1, t * 4)) if t < .55 else lerp(.37, .56, min(1, (t - .55) * 2.5)), lambda t: lerp(xo - .12, xo, min(1, t * 4)) ** 1., crown=.075, lip=.045, lipi=.02)
    rod([(-.62, -1.86, .90), (-.42, -1.865, .945), (.42, -1.865, .945), (.62, -1.86, .90)], .013, fender_st, 7); headlamp(.44, -1.93, 1.055, .108, lampst, 1.15, post=(.44, -1.865, .945))
    bumper(-2.36, .55, .80, bump, .066, .06, d=.007)
    # valance under the radiator with the crank hole, frame horns and front spring shackles
    prism('y', [(-.31, .70), (.31, .70), (.335, .64), (.30, .50), (.20, .455), (-.20, .455), (-.30, .50), (-.335, .64)], -1.862, -1.854, fender_st, 0, holes=(circ(.032, 14),) if 0 else ()); lathe([(.030, 0), (.045, 0), (.045, .006), (.030, .006)], (0, -1.868, .56), 'y', 18, 'steel', closed=True, cap=.001); cyl((0, -1.866, .56), 'y', .030, .004, 'dark', 16); bolts([(x, -1.863, z) for x in (-.27, .27) for z in (.55, .66)], '-y', 'iron', .008)
    # running boards
    with at(uv=.8):
        box((.56 + xo) / 2, lerp(-.70, cabrear + .06, .5), .435, xo - .56, cabrear + .78, .022, fender_st, .008).mir(); box((.58 + xo) / 2, lerp(-.70, cabrear + .06, .5), .450, xo - .60, cabrear + .72, .010, 'mat', .003).mir(); rod([(xo, -.70, .437), (xo, cabrear + .06, .437)], .012, 'steel', 6).mir()
        sweep([(.545, -.75, .53), (.545, cabrear + .04, .53)], [(-.004, -.09), (.004, -.09), (.004, .10), (-.004, .10)], fender_st, up=(0, 0, 1)).mir()
        for y in (-.5, cabrear - .1): bar((.35, y, .58), (xo - .05, y, .42), .05, .02, 'chassis').mir()
    return b
def cab(b, top='topcloth', win=(-.605, -.005, 1.40, 1.76), door=(-.655, .045, .63, 1.80), seat='leather', rearwin=(.30, 1.44, 1.72), visor=True, sh=None, zs=1.02):
    """Openings, doors, glass, trim and interior for a closed truck cab."""
    sh = sh or b.shell('paint', 'liner'); X = b.x(-.70, 1.6) - .075; zt = b.zt(b.y0 + .1) - .105
    cut(sh, side_windows(b, [win[:2]], win[2], win[3]) + [prism('y', rr(-X, X, 1.405, zt, .03), -1.2, b.y0 + .22, 'rubber')] + ([prism('y', rr(-rearwin[0], rearwin[0], rearwin[1], rearwin[2], .05), b.y1 - .1, b.y1 + .2, 'rubber')] if rearwin else []))
    make_door(b, sh, *door, win=win)
    with at(node='glass_front'): patch(lambda u, v: (lerp(-X - .01, X + .01, u), b.sy(b.y0, lerp(1.395, zt + .01, v)) + .015, lerp(1.395, zt + .01, v)), 'glass', 1, 1, (0, 0, 1.5))
    if rearwin:
        with at(node='glass_rear'): flatsign('glass', (0, b.y1 - .012, (rearwin[1] + rearwin[2]) / 2), rearwin[0] * 2 + .02, rearwin[2] - rearwin[1] + .02, 'y')
    with at(lod=1): # wiper, drip rail, belt moulding, mirror, cowl lights
        rod([(-.1, b.sy(b.y0, zt) - .004, zt - .005), (-.18, b.sy(b.y0, 1.5) - .012, 1.5)], .005, 'steel', 4); box(-.1, b.y0 + .01, zt + .025, .05, .03, .03, 'iron', .008)
        y = -.70; rod([(b.x(y, 1.5), y, 1.55), (b.x(y, 1.5) + .10, y - .07, 1.62), (b.x(y, 1.5) + .17, y - .06, 1.60)], .007, 'enamel', 5); lathe([(0, -.012), (.05, -.008), (.058, 0), (.052, .004), (0, .004)], (b.x(y, 1.5) + .19, y - .045, 1.60), (.15, 1, 0), 14, 'nickel')
    for y0, y1, nd in ((door[0] + .01, door[1] - .01, 'door_fl'), (door[1] + .012, b.y1 - b.rr * .6, 'body')):
        with at(node=nd): rod(b.line(y0, y1, b.belt, .002, 6), .010, 'paint', 6).mir()
    rod(b.line(b.y0 + .03, b.y1 - .05, b.zt(0) - .075, .006, 6), .008, 'paint', 5).mir()
    if visor: grid([[(x, y, z - .02 * (x / .7) ** 2) for x in [lerp(-b.x(-.6, 1.7), b.x(-.6, 1.7), i / 10) for i in range(11)]] for y, z in ((b.y0 + .055, b.zt(0) - .055), (b.y0 - .02, b.zt(0) - .075), (b.y0 - .15, b.zt(0) - .135))], 'enamel', ref=(0, 0, 1.2), thick=.008)
    if top: # fabric roof insert
        ys = [lerp(b.y0 + .14, b.y1 - .14, i / 6) for i in range(7)]; grid([[(k * .47, y, b.roof(k * .47, y) + .004) for k in [i / 6 - 1 for i in range(13)]] for y in ys], top, ref=(0, 0, 1), thick=0)
        q = [(-.47, ys[0]), (.47, ys[0]), (.47, ys[-1]), (-.47, ys[-1])]; rod([(x, y, b.roof(x, y) + .005) for (x0, y0), (x1, y1) in zip(q, q[1:] + q[:1]) for x, y in [(lerp(x0, x1, i / 6), lerp(y0, y1, i / 6)) for i in range(6)]], .008, 'nickel', 5, closed=True)
    box(0, (b.y0 + b.y1) / 2, .665, .62 * 2, b.y1 - b.y0 - .06, .02, 'mat', 0); cabin(b, b.W(0) - .05, b.y1 - .40, zs, .685, b.y0 + .05, 1.34, seat=seat, two=True, gap=.35)
    return sh

def bed_wood(y0, y1, z, W=1.0, n=9, st='wood_bed'):
    """Plank deck on cross sills."""
    w = 2 * W / n
    for i in range(n): box(-W + w * (i + .5), (y0 + y1) / 2, z, w - .008, y1 - y0, .035, st, .005).xf(M.Translation((0, 0, (i * 7 % 3) * .002)))
    with at(uv=.8):
        for i in range(6): box(0, lerp(y0 + .12, y1 - .12, i / 5), z - .06, W * 1.94, .075, .085, 'wood_x', .008)
        bar((.36, y0, z - .145), (.36, y1, z - .145), .075, .09, 'wood_oil', .008).mir()
    for s in (1, -1): box(s * (W + .012), (y0 + y1) / 2, z - .01, .024, y1 - y0 + .02, .09, 'enamel', .005)
    box(0, y1 + .012, z - .01, 2 * W, .024, .09, 'enamel', .005); box(0, y0 - .012, z - .01, 2 * W, .024, .09, 'enamel', .005)

def sack(x, y, z, r, L=.66, W=.40, H=.19, st='burlap'):
    rows = []
    for i in range(9):
        t = i / 8 * 2 - 1; k = max(.02, 1 - abs(t) ** 3.4); g = (1 - abs(t) ** 5 * .35); rows.append([((math.cos(a) * W / 2 * g * abs(math.cos(a)) ** -.25 if abs(math.cos(a)) > .01 else 0) + .008 * math.sin(a * 3 + i), t * L / 2 + .012 * math.cos(a * 2), math.sin(a) * H / 2 * k * (1 + .08 * math.sin(i * 1.7 + a))) for a in [2 * pi * j / 14 for j in range(14)]])
    return grid(rows, st, wrap=True, cap=True).xf(M.Translation((x, y, z)) @ M.Rotation(r, 4, 'Z'))


def bale(ms, L=.94, W=.46, H=.36, seed=1):
    """Wire-tied straw bale: a dense core wrapped in real stalks. ms: one matrix per bale."""
    R = random.Random(seed); core = box(0, 0, 0, L - .03, W - .03, H - .03, 'hay', .04, 3); S = .118; tiles = []
    def clump(along):
        vs, fs = [], []
        for i in range(125):
            c = V((R.uniform(-S, S), R.uniform(-S, S), R.uniform(-.012, .012))); a = R.gauss(0, .42) if along else R.uniform(0, pi); l = R.uniform(.05, .15) if along else R.uniform(.012, .05); t = V((math.cos(a), math.sin(a), R.gauss(0, .13 if along else .7))).normalized(); r = R.uniform(.0011, .0024); s = t.cross(V((0, 0, 1))).normalized(); u = s.cross(t); b = len(vs)
            for e in (-l, l): vs += [tuple(c + t * e + (s * math.cos(q) + u * math.sin(q)) * r) for q in (HP, HP + 2.1, HP + 4.2)]
            fs += [(b, b + 1, b + 4, b + 3), (b + 1, b + 2, b + 5, b + 4), (b + 2, b, b + 3, b + 5), (b, b + 2, b + 1), (b + 3, b + 4, b + 5)]
        p = raw(vs, fs, 'straw', weld=False); p.uv = .5; return p
    kinds = [clump(True), clump(True), clump(False)]; places = [[], [], []]; nx, ny, nz_ = 5, 2, 2
    def tile(n, du, dv, o, k): F = M((du, dv, n)).transposed().to_4x4(); places[k].append(M.Translation(o) @ F)
    X, Y, Z = V((1, 0, 0)), V((0, 1, 0)), V((0, 0, 1))
    for sg in (1, -1):
        for i in range(nx):
            x = lerp(-L / 2 + .09, L / 2 - .09, i / (nx - 1))
            for j in range(ny): v = (j - .5) * W * .5; tile(Z * sg, X, Y * sg, V((x, v, sg * (H / 2 - .008))), (i + j) % 2); v = (j - .5) * H * .5; tile(Y * sg, X, -Z * sg, V((x, sg * (W / 2 - .008), v)), (i + j + 1) % 2)
        for j in range(2):
            for k in range(2): tile(X * sg, Y, Z * sg, V((sg * (L / 2 - .008), (j - .5) * W * .5, (k - .5) * H * .5)), 2)
    ties = [rod([(o, -W / 2 + .004, -H / 2 + .02), (o, -W / 2 + .004, H / 2 - .02), (o, -W / 2 + .02, H / 2 - .003), (o, W / 2 - .02, H / 2 - .003), (o, W / 2 - .004, H / 2 - .02), (o, W / 2 - .004, -H / 2 + .02), (o, W / 2 - .02, -H / 2 + .003), (o, -W / 2 + .02, -H / 2 + .003)], .0022, 'iron', 6, closed=True) for o in (-.2, .2)]
    def put(p, mats): p.xf(mats[0]); iv = mats[0].inverted(); p.dup(*[q @ iv for q in mats[1:]])
    put(core, list(ms)); [put(t, list(ms)) for t in ties]; [put(k, [m @ q for m in ms for q in pl]) for k, pl in zip(kinds, places)]
