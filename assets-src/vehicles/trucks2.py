"""The rest of the commercial fleet on the shared one-and-a-half-ton chassis: moonshine, mail, oil, bank car, bus."""
import random
from trucks_lib import *
from trucks_core import *
GOLD = (222, 184, 92, 255); CREAM = (228, 212, 166, 255); INK = (18, 14, 12, 255)

def twotone(p, fn, st):
    """Repaints the faces of a shell whose centre satisfies fn(x,y,z)."""
    me = p.me; me.materials.append(mat(st)); k = len(me.materials) - 1
    for f in me.polygons:
        if f.material_index == 0 and fn(*f.center): f.material_index = k
    return p
def rear_doors(b, sh, w, z0, z1, win=None, hinges=3, hz=1.25, r=.03):
    """Pair of side-hung doors in the back wall, nodes trunk_l and trunk_r."""
    y = b.y1
    if win: cut(sh, [prism('y', rr(s * (win[0] + win[1]) / 2 - (win[1] - win[0]) / 2, s * (win[0] + win[1]) / 2 + (win[1] - win[0]) / 2, win[2], win[3], .025), y - .15, y + .3, 'rubber') for s in (1, -1)])
    for s, nd in ((1, 'trunk_l'), (-1, 'trunk_r')):
        lo, hi = sorted((s * .002, s * w)); split(sh, lambda g, lo=lo, hi=hi: prism('y', rr(lo - g * .5, hi + g * .5, z0 - g, z1 + g, r), y - .12, y + .3, 'paint_in'), nd, (s * w, y, z0))
        with at(node=nd):
            if win: PAR['glass_' + nd] = nd; PIV['glass_' + nd] = V((s * (win[0] + win[1]) / 2, y, win[2]))
            for i in range(hinges): z = lerp(z0 + .14, z1 - .14, i / (hinges - 1)); Ls = .05 if win else .26; bar((s * w, y + .008, z), (s * (w - Ls), y + .008, z), .034, .007, 'enamel', .002, up=(0, 1, 0)); cyl((s * (w + .004), y + .012, z), 'z', .012, .07, 'enamel', 10); bolts([(s * (w - q), y + .012, z) for q in ((.028,) if win else (.06, .14, .22))], 'y', 'iron', .007)
            if s > 0: cyl((.05, y + .018, hz), 'y', .020, .025, 'nickel', 12); rod([(.05, y + .035, hz), (.05, y + .045, hz - .03), (.05, y + .045, hz - .13)], .009, 'nickel', 8); rod([(.075, y + .012, z0 + .05), (.075, y + .012, z1 - .05)], .007, 'enamel', 7)
        if win:
            with at(node='glass_' + nd): flatsign('glass', (s * (win[0] + win[1]) / 2, y - .012, (win[2] + win[3]) / 2), win[1] - win[0] + .02, win[3] - win[2] + .02, 'y')
def wheelarch(b, sh, y, wr, R=.50, xi=.56, st='enamel', over=.055):
    """Opening over the rear wheel with a steel housing inside and a rolled fender on the outside."""
    [cut(sh, [prism('x', [(y + math.cos(t) * R, wr + math.sin(t) * R) for t in [2 * pi * i / 64 for i in range(64)]], s * xi, s * 1.4, 'paint_in')]) for s in (1, -1)]; a0 = math.asin((b.z0 + .004 - wr) / R); A_ = [lerp(a0, pi - a0, i / 32) for i in range(33)]; X = b.x(y, wr + R)
    grid([[(x, y + math.cos(t) * (R - .001), wr + math.sin(t) * (R - .001)) for t in A_] for x in (xi, X - .01)], 'chassis', ref=(0, y, wr + 5), thick=.003, inner='chassis').mir(); f_ = [(xi, y + math.cos(t) * R, wr + math.sin(t) * R) for t in A_]; raw(f_, [tuple(range(len(f_)))], 'chassis', (0, y, wr)).mir()
    fender(st, [(y - math.cos(t) * (R + .012), wr + math.sin(t) * (R + .012)) for t in [lerp(a0 - .12, pi - a0 + .12, i / 14) for i in range(15)]], X - .035, X + over, crown=.028, lip=.032, lipi=.004, nx=13)
def rowrivets(b, z, y0, y1, step=.07, sides=(1, -1), st='paint', r=.007):
    n = int((y1 - y0) / step)
    for s in sides: rivets([(s * (b.x(lerp(y0, y1, i / n), z)), lerp(y0, y1, i / n), z) for i in range(n + 1)], (s, 0, 0), st, r)
def tail(x, y, z, plate_txt, state='TEXAS', px=.36, **k): taillamp(x, y, z); box(x, y - .02, z + .05, .03, .03, .10, 'chassis', .003).mir(); plate(px, y + .012, z); plate_image(plate_txt, state, **k)
def barrel(x, y, z, r=.27, h=.84, tilt=None):
    ps = []; n = 18; prof = lambda t: r * (1 - .16 * (2 * t - 1) ** 2)
    rows = [[(math.cos(a) * prof(t), math.sin(a) * prof(t), t * h) for a in [2 * pi * j / 14 / n for j in range(-6, 7)]] for t in [i / 10 for i in range(11)]]; p = grid(rows, 'wood_oakz', ref=(0, 0, h / 2), thick=.024); p.uv = .8; [p.dup(M.Rotation(2 * pi * i / n, 4, 'Z')) for i in range(1, n)]; ps.append(p)
    ps += [prism('z', circ(prof(.97) - .012, 14), h - .055, h - .035, 'oak_y'), cyl((0, 0, .04), 'z', prof(.03) - .01, .02, 'oak_y', 14)]
    for t in (.03, .16, .32, .68, .84, .97): q = prof(t); d = prof(min(1, t + .02)) - prof(max(0, t - .02)); ps.append(lathe([(q - .002, -.017), (q + .002 - d, -.017), (q + .002 + d, .017), (q - .002, .017)], (0, 0, t * h), 'z', 20, 'iron', cap=0))
    m = M.Translation((x, y, z)) @ (tilt or M())
    for q in ps:
        q.xf(M()); d = [(m @ a, nd) for a, nd in q.dups]; q.dups = []; me0 = q.me
        if d: q.dups = [(a @ m.inverted(), nd) for a, nd in d]
        q.xf(m)
    return ps
def again(ps, *ms):
    """Repeats a group of parts (with their own copies) under each matrix."""
    for p in ps: base = [(M(), p.node)] + list(p.dups); p.dups += [(m @ a, nd) for m in ms for a, nd in base]
def group(fn): n = len(PARTS); fn(); return PARTS[n:]
def suitcase(x, y, z, l, w, h, st='leather_tan', rot=0):
    def f():
        box(0, 0, h / 2, l, w, h, st, .022, 3); [rod([(-l / 2 - .001, sy * (w / 2 + .001), h * .62), (l / 2 + .001, sy * (w / 2 + .001), h * .62)], .004, 'iron', 6) for sy in (1, -1)]
        for sx in (1, -1): box(sx * l * .30, 0, h / 2, .032, w + .008, h + .008, 'saddle', .006); [box(sx * (l / 2 - .02), sy * (w / 2 - .02), h - .02, .05, .05, .05, 'saddle', .02) for sy in (1, -1)]; box(sx * l * .30, -w / 2 - .007, h * .66, .045, .008, .04, 'brass', .002)
        rod([(-.07, -w / 2 - .004, h * .55), (-.06, -w / 2 - .035, h * .55), (.06, -w / 2 - .035, h * .55), (.07, -w / 2 - .004, h * .55)], .009, 'saddle', 8, sm=2); box(0, -w / 2 - .004, h * .66, .05, .008, .03, 'brass', .002)
    m = M.Translation((x, y, z)) @ M.Rotation(rot, 4, 'Z'); [p.xf(m) for p in group(f)]
def jug(x, y, z, k=1.): lathe([(0, 0), (.085, 0), (.095, .012), (.098, .14), (.085, .20), (.045, .245), (.026, .262), (.026, .30), (.031, .305), (.030, .318), (.02, .32)], (x, y, z), 'z', 16, 'stoneware'); rod([(x + .028, y, z + .295), (x + .07, y, z + .29), (x + .075, y, z + .24), (x + .055, y, z + .225)], .008, 'stoneware', 7, sm=2); cyl((x, y, z + .325), 'z', .017, .035, 'cork', 10)
def crate(x, y, z, l=.44, w=.32, h=.27, rot=0, fill=None):
    def f():
        for k in range(3): [box(0, sy * w / 2, h * (k + .5) / 3, l, .012, h / 3 - .008, 'wood_x', .002) for sy in (1, -1)]; [box(sx * l / 2, 0, h * (k + .5) / 3, .012, w - .012, h / 3 - .008, 'wood_bed', .002) for sx in (1, -1)]
        box(0, 0, .008, l, w, .012, 'wood_x', .002)
        for sx in (1, -1): [box(sx * (l / 2 - .02), sy * (w / 2 - .02), h / 2, .028, .028, h - .01, 'wood_z', .002) for sy in (1, -1)]
        if fill:
            for i in range(4):
                for j in range(3): X, Y = lerp(-l / 2 + .07, l / 2 - .07, i / 3), lerp(-w / 2 + .065, w / 2 - .065, j / 2); lathe([(0, .02), (.040, .02), (.044, .03), (.044, .15), (.034, .175), (.034, .185)], (X, Y, 0), 'z', 12, 'jar'); cyl((X, Y, .195), 'z', .038, .022, 'galv', 12)
    m = M.Translation((x, y, z)) @ M.Rotation(rot, 4, 'Z'); [p.xf(m) for p in group(f)]

def truck_moonshine():
    b = truck(colors=(.055, .05, .045), y1=2.70, louv=16, rad=dict(st='enamel', badge='iron'), lampst='enamel', bump='enamel'); cab(b, seat='leather_tan', visor=False); z = .93; y0, y1, W = .36, 2.74, .96; bed_wood(y0, y1, z, W)
    for s in (1, -1):
        for k in range(3): box(s * (W - .012), (y0 + y1) / 2, z + .10 + k * .155, .022, y1 - y0 - .01, .148, 'wood_bed', .004)
        for i in range(5): y = lerp(y0 + .07, y1 - .07, i / 4); box(s * (W + .010), y, z + .20, .020, .06, .62, 'wood_z', .005); bolts([(s * (W + .020), y, z + q) for q in (.03, .10, .255, .41)], (s, 0, 0), 'iron', .009)
    for k in range(3): box(0, y0 + .012, z + .10 + k * .155, W * 2 - .05, .022, .148, 'wood_x', .004)
    with at(node='trunk'):
        for k in range(2): box(0, y1 - .012, z + .10 + k * .155, W * 2 - .06, .024, .148, 'wood_x', .004)
        for x in (-.7, 0, .7): box(x, y1 + .008, z + .17, .06, .016, .33, 'iron', .003); bolts([(x, y1 + .016, z + q) for q in (.08, .20, .29)], 'y', 'iron', .008)
    PIV['trunk'] = V((0, y1, z + .02))
    for s in (1, -1): rod([(s * (W - .02), y1 + .015, z + .30), (s * (W + .03), y1 - .12, z + .34), (s * (W + .035), y1 - .22, z + .40)], .006, 'iron', 6)
    # tarpaulin pulled over five hickory bows, sagging between them, drawn down with rope
    B5 = [lerp(y0 + .07, y1 - .07, i / 4) for i in range(5)]; top = 2.02; arch = lambda W_, t: sup(W_, z + .30, top, 3.6, 12)
    for y in B5: rod([(x, y, zz) for x, zz in full(sup(W + .005, z + .28, top - .022, 3.6, 12))], .017, 'oak', 8)
    R_ = random.Random(4); ph = [R_.uniform(0, 6.3) for _ in range(9)]; ny, nx = 120, 110; rows = []
    prof = full(sup(1., 0., 1., 3.6, 30)); L = [0]
    for (a, c), (d, e) in zip(prof, prof[1:]): L.append(L[-1] + math.hypot((d - a) * W, (e - c) * (top - z - .3)))
    for i in range(ny + 1):
        y = lerp(y0 - .03, y1 + .05, i / ny); near = min(abs(y - q) for q in B5) / (B5[1] - B5[0]) * 2; sag = near ** 1.6; row = []
        for j in range(nx + 1):
            q = j / nx * L[-1]; u = float(np.interp(q, L, [p[0] for p in prof])); v = float(np.interp(q, L, [p[1] for p in prof])); up_ = v ** 3; sd = 1 - v; d = -.055 * sag * (.35 + .65 * up_)
            d += .010 * math.sin(y * 21 + 5 * u + ph[0]) * sag * up_ + .007 * math.sin(y * 34 - u * 9 + ph[1]) * sag + .012 * sd ** 1.5 * math.sin(y * 26 + v * 3 + ph[2]) + .006 * sd * math.sin(y * 49 + ph[3] - 4 * v) + .004 * math.sin(q * 17 + y * 7 + ph[4]) * sag
            r = 1 + (d + .034) / .95; drop = .05 * sd ** 4 * (1 + math.sin(y * 13.2)) * .5; row.append((u * W * r + .028 * math.copysign(min(1, abs(u) * 3), u) * sd, y, z + .30 + (top - z - .30) * v * (1 + d / .9) - .16 * sd ** 6 - drop))
        rows.append(row)
    grid(rows, 'canvas', ref=(0, 1.5, 1.4), thick=.003, inner='canvas'); [rod([r[k] for r in rows], .006, 'canvas', 6) for k in (0, nx)]
    for s in (1, -1): # lashing down to hooks
        pts = []
        for i in range(15): y = lerp(y0 + .05, y1 - .08, i / 14); pts.append((s * (W + (.068 if i % 2 else .058)), y, z + (.17 if i % 2 else -.01)))
        rod(pts, .0055, 'rope', 6); [cyl((s * (W + .062), p[1], p[2] + .012), (s, 0, 0), .012, .01, 'brass', 10) for p in pts if p[2] > z]; [box(s * (W + .035), p[1], p[2], .04, .012, .02, 'iron', .003) for p in pts if p[2] < z]
    # front curtain and rear flap half drawn
    f = full(sup(W - .01, z + .30, top - .03, 3.6, 12)); raw([(x, y0 + .03, zz) for x, zz in f], [tuple(range(len(f)))], 'canvas', (0, 5, 1.5)); rows = []
    for j in range(25): zz = lerp(top - .03, z + .36, j / 24); rows.append([(lerp(-W + .05, -.06 - .3 * j / 24, i / 40), y1 - .02 + .022 * math.sin(i * .95 + j * .04) * (j / 24) ** .5 + .03 * j / 24, min(zz, z + .30 + (top - z - .35) * max(0, 1 - (abs(lerp(-W + .05, -.06 - .3 * j / 24, i / 40)) / (W - .015)) ** 3.6) ** (1 / 3.6)) - .015 * math.sin(i * .4) * (j > 0) - .12 * (i / 40) * j / 24 ) for i in range(41)])
    grid(rows, 'canvas', ref=(0, 0, 1.5), thick=.003, inner='canvas')
    g = group(lambda: barrel(0, 0, 0)); g0 = [(-.60, .72), (0, .74), (.60, .72), (-.58, 1.34), (.0, 1.36)]; m0 = M.Translation((.60, 1.33, z + .02)); [again([p], *[M.Translation((x - .60, y - 1.33, 0)) @ M.Rotation(i, 4, 'Z') for i, (x, y) in enumerate(g0)]) for p in g]
    for p in g: d = p.dups; p.xf(m0); p.dups = [(m0 @ a @ m0.inverted(), nd) for a, nd in d]
    crate(.62, 1.95, z + .02, rot=.05, fill=1); crate(.60, 1.95, z + .30, rot=-.06, fill=1); crate(.64, 2.36, z + .02, rot=.02, fill=1); crate(.12, 2.38, z + .02, rot=-.04); [jug(x, y, z + .02) for x, y in ((-.72, 2.42), (-.50, 2.50), (-.66, 2.16), (-.42, 2.22), (-.24, 2.02))]; [jug(.02 + i * .2, 2.38, z + .05) for i in range(2)]
    leaf(.42, 1.73, .64, .86, 9, .16, .06); tail(.62, 2.72, .72, 'T 19-407', 'TENN.', yr='32', bg=(170, 160, 128, 255), fg=(28, 34, 52, 255))
    return dict(tags=['truck', 'moonshine', 'runner'], note='Tarpaulin over bows hides barrels, fruit jars and jugs. Extra rear leaves for the load. trunk = tailboard.', zoom=[(.5, 1.5, .35, (0, 2.4, 1.4), .5)])
truck_moonshine.paint = (.070, .017, .012)

def panel_front(b, sh, z0, z1, X=None, div=True, r=.03):
    """Windscreen opening with gasket, nickel frame, optional centre bar and wiper."""
    X = X or b.x(b.y0 + .02, (z0 + z1) / 2) - .085; o = rr(-X, X, z0, z1, r); cut(sh, [prism('y', o, b.y0 - .4, b.y0 + .22, 'rubber')]); y = lambda z: b.sy(b.y0, z) - .002
    rod([(x, y(z), z) for x, z in o], .008, 'nickel', 7, closed=True)
    if div: rod([(0, y(z0), z0), (0, y(z1), z1)], .010, 'nickel', 8)
    with at(node='glass_front'): patch(lambda u, v: (lerp(-X - .01, X + .01, u), y(lerp(z0 - .01, z1 + .01, v)) + .017, lerp(z0 - .01, z1 + .01, v)), 'glass', 1, 1, (0, 9, 1.5))
    for x in ((-X * .5, X * .5) if div else (X * .4,)): rod([(x, y(z1) - .006, z1 + .012), (x - .06, y(z0 + .1) - .010, z0 + .10)], .0045, 'steel', 6); box(x - .065, y(z0 + .09) - .010, z0 + .09, .012, .008, .16, 'rubber', .002, rot=(-.02, .32, 0)); box(x, y(z1) - .006, z1 + .02, .05, .035, .035, 'iron', .010)
def mirror(b, y=-.70, z=1.52, st='enamel', s=1): x = b.x(y, z); rod([(s * x, y, z), (s * (x + .10), y - .07, z + .07), (s * (x + .17), y - .06, z + .05)], .007, st, 8, sm=2); lathe([(0, -.014), (.045, -.011), (.058, -.002), (.058, .003), (.053, .005)], (s * (x + .19), y - .045, z + .05), (.15 * s, 1, 0), 16, st); lathe([(.053, .004), (0, .0042)], (s * (x + .19), y - .045, z + .05), (.15 * s, 1, 0), 16, 'reflector', cap=0)

def truck_mail():
    W = curve([(-.72, .66), (-.05, .90), (9, .92)]); b = Body(-.72, 2.52, W, .60, 1.36, curve([(-.72, 1.95), (.15, 2.13), (9, 2.13)]), tum=.03, low=.015, r=.10, crown=.05, rf=.05, rr=.05, rake=.05); truck(colors=(.05, .05, .035), y1=2.42, body=b, W=.70, cabrear=.05, xo=.95, rad=dict(st='nickel')); sh = b.shell('paint', 'liner'); D = (-.60, .02, .63, 1.83); wn = (-.54, -.04, 1.42, 1.77)
    cut(sh, side_windows(b, [wn[:2]], wn[2], wn[3])); panel_front(b, sh, 1.415, 1.79); make_door(b, sh, *D, win=wn); rear_doors(b, sh, .78, .66, 1.98, win=(.12, .66, 1.42, 1.80))
    wheelarch(b, sh, 1.73, .42)
    for z in (1.36, 1.30): rod(b.line(.06, 2.46, z, .001, 14), .009, 'paint', 7).mir()
    rod([(b.x(y, b.zt(y) - .10) + .006, y, b.zt(y) - .10) for y in [lerp(-.66, 2.48, i / 40) for i in range(41)]], .009, 'enamel', 7).mir(); rod([(x, 2.523, 2.02) for x in (-.86, 0, .86)], .009, 'enamel', 7)
    for y in (.10, .38, 2.18, 2.44): sweep([(b.x(y, z) + .001, y, z) for z in [lerp(.64, 2.0, i / 12) for i in range(13)]], [(-.024, -.002), (.024, -.002), (.024, .008), (-.024, .008)], 'paint', up=(1, 0, 0)).mir(); bolts([(b.x(y, z) + .008, y, z) for z in [lerp(.70, 1.96, i / 7) for i in range(8)]], (1, 0, 0), 'paint', .005, 0); PARTS[-1].mir()
    rowrivets(b, .66, .10, 2.44, .09)
    picture('decal:mail', 640, 150, lambda d, F, w, h, K: text(d, F, 'U. S. MAIL', 320, 76, 120, GOLD, 'slab', K=K, sp=8, outline=(INK, 2), shadow=(INK, 4))); picture('decal:mail2', 640, 90, lambda d, F, w, h, K: text(d, F, 'POST OFFICE DEPARTMENT', 320, 45, 50, GOLD, 'narrow', K=K, sp=3)); picture('decal:mail3', 360, 90, lambda d, F, w, h, K: text(d, F, 'NO. 14', 180, 45, 62, GOLD, 'slab', K=K, sp=4))
    for s, n in ((1, 'door_fl'), (-1, 'door_fr')):
        b.panel(.44, 2.12, 1.51, 1.904, 'decal:mail', side=s); b.panel(.62, 1.94, 1.06, 1.245, 'decal:mail2', side=s)
        with at(node=n): b.panel(-.46, -.12, 1.08, 1.165, 'decal:mail3', side=s)
    box(0, 1.24, .668, 1.7, 2.4, .02, 'wood_bed', 0); cabin(b, .60, -.10, 1.02, .685, -.66, 1.32, two=False, gap=.35, sx=.30); box(0, .28, 1.35, 1.7, .025, 1.35, 'wood_x', .004); mirror(b)
    for x, y, r, zz in ((-.5, 1.9, .3, 0), (.3, 2.0, -.4, 0), (.5, 1.4, .8, 0), (-.3, 1.3, .1, 0), (0, 1.75, .9, .17)): sack(x, y, .77 + zz, r, .78, .46, .22, 'canvas_w')
    # roof vents, rear step, drip
    for y in (.6, 1.7): lathe([(.055, 0), (.055, .05), (.11, .055), (.115, .07), (.06, .10), (0, .108)], (0, y, b.roof(0, y) - .01), 'z', 16, 'enamel')
    box(0, 2.64, .50, 1.3, .24, .03, 'enamel', .008); box(0, 2.64, .517, 1.24, .20, .008, 'mat', .003); [bar((s * .36, 2.35, .58), (s * .36, 2.72, .49), .05, .014, 'chassis') for s in (1, -1)]; tail(.82, 2.545, .80, 'US 3-1477', 'GOV’T', px=-.52, bg=(16, 34, 24, 255), fg=(222, 214, 190, 255))
    return dict(tags=['truck', 'mail', 'service'], note='Government mail van: olive panel body, sacks inside. trunk_l and trunk_r open sideways.', zoom=[(.45, 1.6, .3, (0, 2.3, 1.3), .6)])
truck_mail.paint = (.062, .070, .028)

def truck_oil():
    b = truck(colors=(.42, .33, .16), y1=2.72, rad=dict(st='nickel')); cab(b, visor=True); zc, H, SX = 1.40, .50, 1.62; y0, y1 = .42, 2.80; Lh = y1 - y0
    bar((.36, .3, .765), (.36, 2.76, .765), .09, .13, 'wood_oil', .01).mir(); 
    lathe([(0, -.055), (H * .35, -.048), (H * .7, -.026), (H * .92, -.006), (H - .004, .006), (H, .02), (H, Lh - .02), (H - .004, Lh - .006), (H * .92, Lh + .006), (H * .7, Lh + .026), (H * .35, Lh + .048), (0, Lh + .055)], (0, y0, zc), 'y', 40, 'paint', sx=SX, cap=.012).uv = 1.2
    for t in (0.012, .333, .667, .988): lathe([(H - .002, -.022), (H + .006, -.022), (H + .009, 0), (H + .006, .022), (H - .002, .022)], (0, y0 + Lh * t, zc), 'y', 40, 'paint', sx=SX, cap=.002)
    for t in (.17, .5, .83): # saddles
        y = y0 + Lh * t; prism('y', [(-.70, .83), (.70, .83)] + [(math.sin(a) * H * SX * 1.0, zc - math.cos(a) * (H + .001)) for a in [lerp(1.0, -1.0, i / 20) for i in range(21)]], y - .035, y + .035, 'enamel', .003)
        lathe([(.205, -.03), (.205, .055), (.215, .06), (.215, .085), (.205, .092), (.16, .105), (.06, .118), (0, .12)], (0, y, zc + H - .01), 'z', 22, 'paint'); lathe([(.035, .11), (.035, .15), (.045, .155), (.03, .17), (0, .172)], (0, y, zc + H), 'z', 12, 'brass'); bolts([(math.cos(a) * .19, y + math.sin(a) * .19, zc + H + .088) for a in [2 * pi * i / 10 for i in range(10)]], 'z', 'iron', .008)
        rod([(.2, y - .05, zc + H + .10), (.26, y - .05, zc + H + .13), (.26, y + .05, zc + H + .13), (.2, y + .05, zc + H + .10)], .008, 'iron', 7, sm=2)
    # catwalk with rail, side shelves carrying cans, hose
    for s in (1, -1):
        a = .62; X = math.sin(a) * H * SX + .02; Z = zc + math.cos(a) * H; box(s * (X + .02), (y0 + y1) / 2, Z + .055, .20, Lh - .1, .016, 'enamel', .004); [box(s * (X + .02), lerp(y0 + .2, y1 - .2, i / 3), Z + .02, .18, .03, .06, 'enamel', .004) for i in range(4)]
        rod([(s * (X + .10), y0 + .08, Z + .06), (s * (X + .10), y0 + .08, Z + .20), (s * (X + .10), y1 - .08, Z + .20), (s * (X + .10), y1 - .08, Z + .06)], .011, 'nickel', 8, sm=0); [rod([(s * (X + .10), lerp(y0, y1, k), Z + .06), (s * (X + .10), lerp(y0, y1, k), Z + .20)], .009, 'nickel', 7) for k in (.35, .65)]
        box(s * .80, 1.55, .855, .34, 2.3, .022, 'enamel', .006); rod([(s * .965, .42, .92), (s * .965, 2.68, .92)], .009, 'enamel', 7); [rod([(s * .965, y, .86), (s * .965, y, .92)], .008, 'enamel', 6) for y in (.42, .99, 1.55, 2.12, 2.68)]; [bar((s * .36, y, .78), (s * .95, y, .84), .04, .012, 'chassis') for y in (.6, 1.2, 1.95, 2.55)]
    can = group(lambda: [lathe([(0, 0), (.105, 0), (.11, .006), (.11, .10), (.113, .105), (.113, .115), (.11, .12), (.11, .235), (.10, .25), (.045, .30), (.04, .33), (.048, .335), (.045, .35), (0, .352)], (.80, .60, .867), 'z', 18, 'galv'), rod([(.72, .60, 1.08), (.70, .60, 1.20), (.80, .60, 1.265), (.90, .60, 1.20), (.88, .60, 1.08)], .005, 'iron', 6, sm=2), rod([(.88, .60, .95), (.96, .60, 1.05), (.99, .60, 1.17)], .012, 'galv', 8)])
    again(can, *[M.Translation((0, d, 0)) for d in (.27, .54)], *[M.Translation((-1.6, d, 0)) for d in (0, .27)])
    for r_ in range(4): rod([(-.80 + math.cos(t) * (.10 + .008 * (r_ % 2)), 1.75 + math.sin(t) * .30, .885 + r_ * .034 + .034 * t / (2 * pi)) for t in [2 * pi * i / 40 for i in range(41)]], .017, 'rubber', 9)
    # bucket box with brass faucets at the tail
    with at(node='trunk'): box(0, 2.985, .955, 1.02, .022, .33, 'paint', .008); [cyl((x, 2.99, .80), 'x', .010, .09, 'nickel', 8) for x in (-.36, .36)]; cyl((0, 3.005, 1.06), 'y', .015, .03, 'nickel', 10)
    PIV['trunk'] = V((0, 2.985, .79)); box(0, 2.78, 1.125, 1.05, .43, .02, 'paint', .006); box(0, 2.78, .785, 1.05, .43, .02, 'paint', .006); [box(x, 2.78, .955, .02, .43, .34, 'paint', .006) for x in (.515, -.515)]
    for x in (-.3, 0, .3): cyl((x, 2.80, 1.0), 'y', .028, .12, 'brass', 12); rod([(x, 2.86, 1.0), (x, 2.91, .99), (x, 2.92, .92)], .020, 'brass', 10, sm=2); rod([(x - .05, 2.80, 1.05), (x + .05, 2.80, 1.05)], .007, 'brass', 7); cyl((x, 2.80, 1.035), 'z', .010, .03, 'brass', 8)
    [picture(f'decal:oil_{n}', 400, 250, lambda d, F, w, h, K, a=a, c=c: (text(d, F, a, 200, 92, 122, CREAM, 'slab', K=K, sp=6, outline=(INK, 2), shadow=((20, 14, 10, 255), 6), sq=.86), text(d, F, c, 200, 196, 48, CREAM, 'narrow', K=K, sp=6)), wear=.17) for n, a, c in ((0, 'PECOS', 'GASOLINE'), (1, 'BELL', 'KEROSENE'), (2, 'OIL CO.', 'MOTOR OILS'))]; picture('decal:oil2', 320, 230, lambda d, F, w, h, K: (text(d, F, 'PECOS BELL', 160, 60, 54, CREAM, 'slab', K=K, sq=.9), text(d, F, 'WICHITA FALLS, TEX.', 160, 112, 28, CREAM, 'narrow', K=K, sp=2), text(d, F, 'Truck 6', 160, 170, 38, CREAM, 'slabi', K=K))); picture('decal:flam', 640, 160, lambda d, F, w, h, K: text(d, F, 'INFLAMMABLE', 320, 80, 106, CREAM, 'narrow', K=K, sp=6))
    for s in (1, -1):
        for n, t in enumerate((.17, .5, .83) if s > 0 else (.83, .5, .17)): yc = y0 + Lh * t; patch(lambda u, v: (s * SX * (H + .0015) * math.cos(lerp(-.42, .52, v)), yy(u, yc - .355, yc + .355, s), zc + (H + .0015) * math.sin(lerp(-.42, .52, v))), f'decal:oil_{n}', 10, 14, (0, yc, zc))
    flatsign('decal:flam', (0, 2.857, zc + .13), .86, .215, 'y')
    for s, n in ((1, 'door_fl'), (-1, 'door_fr')):
        with at(node=n): b.panel(-.53, -.08, .92, 1.24, 'decal:oil2', side=s)
    tail(.62, 2.80, .68, 'C 71-330', px=0.); bumper(3.10, .55, .74, 'enamel', .085, .03, arm=.35); mirror(b)
    return dict(tags=['truck', 'oil', 'explosive'], note='Three-compartment petrol tanker; trunk = drop door of the faucet box.', zoom=[(.6, 1.5, .25, (0, 2.6, 1.2), .55)])
truck_oil.paint = (.30, .018, .010)

def bank_car():
    W = curve([(-.72, .66), (-.15, .90), (9, .94)]); b = Body(-.72, 2.55, W, .56, 1.36, curve([(-.72, 1.98), (.1, 2.10), (9, 2.10)]), tum=.025, low=.0, r=.045, crown=.025, rf=.02, rr=.02, rake=.06, thick=.034); fr = lambda h: (tyre(h, .42, .17, .27), wheel_disc(h, .42, .17, .27, .045, 'wheel', 0, cap=.07, lugs=8))
    truck(colors=(.045, .055, .05), y1=2.45, body=b, W=.70, cabrear=.10, xo=.96, rad=dict(st='enamel', bars=9, bst='enamel', badge='brass'), lampst='enamel', louv=8, front=fr, rear=duals(nh=0)); sh = b.shell('paint', 'paint_in'); D = (-.58, .06, .60, 1.86); wn = (-.44, -.10, 1.50, 1.72); ports = [(.62, .98, 1.55, 1.72), (1.66, 2.02, 1.55, 1.72)]
    cut(sh, side_windows(b, [wn[:2]], wn[2], wn[3], .02) + side_windows(b, [p[:2] for p in ports], 1.55, 1.72, .02)); Xf = b.x(-.7, 1.6) - .10
    cut(sh, [prism('y', rr(s * (Xf + .05) / 2 - (Xf - .05) / 2, s * (Xf + .05) / 2 + (Xf - .05) / 2, 1.49, 1.72, .02), -1.2, -.45, 'rubber') for s in (1, -1)])
    with at(node='glass_front'): [patch(lambda u, v, s=s: (s * lerp(.04, Xf + .01, u), b.sy(b.y0, lerp(1.48, 1.73, v)) + .022, lerp(1.48, 1.73, v)), 'glass', 1, 1, (0, 9, 1.5)) for s in (1, -1)]
    make_door(b, sh, *D, win=wn, r=.03, glass='glass_door_l')
    for p in ports: [b.glass(*p, node='glass_' + 'lr'[s < 0], side=s) for s in (1, -1)]
    
    wheelarch(b, sh, 1.73, .42, st='paint', over=.05)
    # heavy window frames, straps over every seam, rivets
    def frame(y0, y1, z0, z1, s, nd='body'):
        with at(node=nd):
            for a, c in (((y0 - .02, z0 - .02), (y1 + .02, z0 - .02)), ((y0 - .02, z1 + .02), (y1 + .02, z1 + .02)), ((y0 - .02, z0 - .02), (y0 - .02, z1 + .02)), ((y1 + .02, z0 - .02), (y1 + .02, z1 + .02))): bar((s * (b.x(a[0], a[1]) + .004), *a), (s * (b.x(c[0], c[1]) + .004), *c), .036, .012, 'paint', .003, up=(1, 0, 0))
            bolts([(s * (b.x(y, z) + .010), y, z) for y, z in [(lerp(y0, y1, i / 3), z) for i in range(4) for z in (z0 - .02, z1 + .02)] + [(y, (z0 + z1) / 2) for y in (y0 - .02, y1 + .02)]], (s, 0, 0), 'paint', .007, 0)
    for s in (1, -1):
        frame(*wn, s, 'door_fl' if s > 0 else 'door_fr'); [frame(*p, s) for p in ports]
        for y, z, nd in ((-.26, 1.24, 'door'), (.80, 1.24, 0), (1.84, 1.24, 0)): # gun ports with swinging covers
            with at(node=('door_fl' if s > 0 else 'door_fr') if nd else 'body'): x = b.x(y, z); lathe([(.058, 0), (.058, .010), (.050, .014), (.030, .014)], (s * x, y, z), (s, 0, 0), 20, 'paint'); cyl((s * (x + .017), y, z - .004), 'x', .038, .008, 'steel', 20); cyl((s * (x + .022), y, z + .044), 'x', .008, .02, 'steel', 8)
        for y in (.12, 1.32, 2.50): sweep([(s * (b.x(y, z)), y, z) for z in [lerp(.60, 2.05, i / 12) for i in range(13)]], [(-.032, -.002), (.032, -.002), (.032, .007), (-.032, .007)], 'paint', up=(s, 0, 0)); [rivets([(s * (b.x(y, z) + .006), y + d, z) for z in [lerp(.64, 2.01, i / 22) for i in range(23)]], (s, 0, 0), 'paint', .008) for d in (-.019, .019)]
    for z in (.64, 1.38, 2.03): rowrivets(b, z, .18, 2.46, .062, r=.008)
    with at(node='door_fl'): rowrivets(b, .66, -.54, .02, .062, (1,), r=.008); rowrivets(b, 1.80, -.54, .02, .062, (1,), r=.008)
    with at(node='door_fr'): rowrivets(b, .66, -.54, .02, .062, (-1,), r=.008); rowrivets(b, 1.80, -.54, .02, .062, (-1,), r=.008)
    for z in (1.76, 1.45): rivets([(x, b.sy(b.y0, z) - .001, z) for x in [lerp(-.56, .56, i / 18) for i in range(19)]], '-y', 'paint', .008)
    box(0, b.sy(b.y0, 1.6) - .004, 1.6, .06, .012, .26, 'paint', .003, rot=(-.06, 0, 0))
    # one vault-like rear door
    y = b.y1; split(sh, lambda g: prism('y', rr(-.38 - g, .38 + g, .66 - g, 1.90 + g, .03), y - .12, y + .3, 'paint_in'), 'trunk', (.38, y, .66))
    with at(node='trunk'):
        for z in (.86, 1.28, 1.70): bar((.40, y + .010, z), (-.30, y + .010, z), .06, .012, 'paint', .003, up=(0, 1, 0)); bolts([(x, y + .016, z) for x in (.3, .18, .06, -.06, -.18)], 'y', 'steel', .010); cyl((.395, y + .018, z), 'z', .017, .10, 'steel', 12)
        cyl((-.27, y + .02, 1.10), 'y', .035, .03, 'nickel', 16); rod([(-.27, y + .035, 1.10), (-.27, y + .055, 1.10), (-.27, y + .06, 1.02), (-.27, y + .06, .96)], .011, 'nickel', 9, sm=2); cyl((-.27, y + .012, 1.20), 'y', .020, .02, 'brass', 12); box(0, y + .012, 1.52, .22, .02, .10, 'steel', .005); box(0, y + .024, 1.52, .16, .004, .035, 'dark', 0)
        rivets([(sx * .355, y + .001, lerp(.70, 1.86, i / 18)) for i in range(19) for sx in (1, -1)], 'y', 'paint', .008)
    rivets([(sx * .43, y + .001, lerp(.62, 2.0, i / 22)) for i in range(23) for sx in (1, -1)] + [(sx * .86, y + .001, lerp(.62, 2.0, i / 22)) for i in range(23) for sx in (1, -1)], 'y', 'paint', .008)
    picture('decal:bank', 640, 230, lambda d, F, w, h, K: (text(d, F, 'RED RIVER', 320, 62, 92, GOLD, 'slab', K=K, sp=10, outline=(INK, 1.5), shadow=(INK, 3)), text(d, F, 'ARMORED MOTOR SERVICE', 320, 140, 50, GOLD, 'narrow', K=K, sp=4, outline=(INK, 1.5)), text(d, F, 'Dallas - Fort Worth', 320, 196, 40, GOLD, 'slabi', K=K)), wear=.18); picture('decal:bank2', 300, 80, lambda d, F, w, h, K: text(d, F, 'CAR  9', 150, 40, 52, GOLD, 'slab', K=K, sp=4, outline=(INK, 1)))
    for s, n in ((1, 'door_fl'), (-1, 'door_fr')):
        b.panel(.22, 1.22, .79, 1.15, 'decal:bank', side=s)
        with at(node=n): b.panel(-.42, -.10, .90, .985, 'decal:bank2', side=s)
    box(0, 1.24, .668, 1.74, 2.4, .02, 'steel', 0); cabin(b, .60, -.08, 1.02, .685, -.65, 1.36, gap=.35, sx=.30); [box(s * .72, 1.45, .92, .34, 1.7, .05, 'leather', .015) for s in (1, -1)]; [box(s * .72, 1.45, .78, .30, 1.66, .22, 'paint_in', .01) for s in (1, -1)]; [box(x, y_, .75, .50, .34, .18, 'enamel', .02) for x, y_ in ((-.05, 2.1), (.1, 1.7))]
    lathe([(.07, 0), (.07, .05), (.14, .055), (.145, .075), (.08, .105), (0, .115)], (0, .5, b.roof(0, .5) - .01), 'z', 18, 'paint').move(0, 1.2, 0); box(0, 1.1, b.roof(0, 1.1) + .008, .62, .62, .022, 'paint', .008); lathe([(0, 0), (.05, 0), (.06, .02), (.06, .08), (.045, .10), (0, .105)], (.45, -.45, b.roof(.45, -.45)), 'z', 16, 'nickel'); box(0, 2.68, .50, .95, .24, .03, 'enamel', .008); [bar((s * .36, 2.35, .56), (s * .36, 2.78, .49), .05, .014, 'chassis') for s in (1, -1)]
    tail(.78, 2.575, .74, 'E 90-018', px=-.555); mirror(b); mirror(b, s=-1); EMPTY.update(seat_2=V((.72, 1.3, .95)), seat_3=V((-.72, 1.3, .95)))
    return dict(tags=['truck', 'bank', 'armoured'], note='Riveted plate body, ports with covers, thick glass. trunk = vault door (target for dynamite or keys).', zoom=[(.45, 1.6, .3, (0, 2.3, 1.3), .55), (-1.3, -.9, .25, (-.8, -.3, 1.4), .42)])
bank_car.paint = (.052, .066, .060)

def bus():
    W = curve([(-.72, .66), (.10, 1.04), (.6, 1.09), (9, 1.09)]); Y1 = 5.55; b = Body(-.72, Y1, W, .56, 1.42, curve([(-.72, 2.18), (.7, 2.42), (5., 2.42), (Y1, 2.36)]), tum=.05, low=.03, r=.20, crown=.07, rf=.06, rr=.34, rake=.07, rake2=.05, kf=.6, kr=.35)
    truck(colors=(.44, .37, .22), y1=Y1 - .05, ry=3.55, body=b, W=.70, cabrear=-.05, xo=1.0, rad=dict(z1=1.29, st='nickel', bars=0, badge='brass'), tr=.86, tf=.82, front=single(.46, .17, .29), rear=duals(.46, .17, .29))
    sh = b.shell('paint', 'liner'); cells = [(.62 + i * .66, .62 + i * .66 + .57) for i in range(7)]; Z = (1.47, 2.00); wd = (-.46, .12, 1.47, 1.98); cut(sh, side_windows(b, cells + [wd[:2]], *Z, .05)); panel_front(b, sh, 1.45, 1.99, r=.04)
    cut(sh, [prism('y', rr(s * .42 - .32, s * .42 + .32, 1.50, 2.0, .06), Y1 - .5, Y1 + .4, 'rubber') for s in (1, -1)])
    with at(node='glass_rear'): [flatsign('glass', (s * .42, Y1 - .038, 1.75), .67, .53, 'y') for s in (1, -1)]
    for c in cells: [b.glass(*c, *Z, node='glass_' + 'lr'[s < 0], side=s) for s in (1, -1)]
    wheelarch(b, sh, 3.55, .46, .54, .60)
    make_door(b, sh, -.54, .20, .60, 2.03, win=wd, node='door_fl', hinge='back', glass='glass_door_l'); twotone(sh, lambda x, y, z: z > 1.42, 'paint2')
    for p in PARTS:
        if p.node.startswith('door_f') and p.me.materials[0].name == 'st_paint' and len(p.me.polygons) > 60: twotone(p, lambda x, y, z: z > 1.42, 'paint2')
    for z, st, r in ((1.42, 'nickel', .012), (1.36, 'paint', .008), (.98, 'stripe', .007), (2.10, 'paint2', .008)): rod(b.line(.24, Y1 - .36, z, .002, 24), r, st, 8).mir()
    for c in cells: # sash frames and half-lowered blinds
        o = rr(c[0], c[1], *Z, .05, 6); rod([(b.x(y, z) - .008, y, z) for y, z in o], .008, 'nickel', 6, closed=True).mir(); rod([(b.x(y, 1.74) - .010, y, 1.74) for y in c], .009, 'nickel', 6).mir()
    R_ = random.Random(2)
    for s in (1, -1):
        for c in cells: k = R_.uniform(.06, .26); patch(lambda u, v: (s * (b.x(lerp(*c, u), lerp(Z[1] - k, Z[1] + .02, v)) - .045), lerp(*c, u), lerp(Z[1] - k, Z[1] + .02, v)), 'cloth', 4, 2, (0, 0, 1.7))
    with at(uv=.6):
        box(0, 2.80, .80, 2.0, 5.3, .02, 'mat', 0); cabin(b, .62, -.02, 1.10, .82, -.64, 1.40, gap=.36, sx=.32, two=False); EMPTY['seat_1'] = V((-.6, .95, 1.22))
        def seat(): cushion(.60, 1.0, 1.17, .82, .44, .14, 'leather', .05); cushion(.60, 1.24, 1.50, .82, .11, .62, 'leather', .05, (-.16, 0, 0)); rod([(.22, 1.28, 1.82), (.25, 1.30, 1.86), (.95, 1.30, 1.86), (.98, 1.28, 1.82)], .011, 'nickel', 7, sm=2); [rod([(x, y_, .81), (x, y_, 1.10)], .014, 'iron', 7) for x in (.28, .92) for y_ in (.84, 1.18)]
        g = group(seat); again(g, *[M.Translation((dx, .66 * i, 0)) for i in range(6) for dx in (0, -1.2) if i or dx])
    k = 2
    for i in range(6):
        for x in (.6, -.6): EMPTY[f'seat_{k}'] = V((x, 1.0 + .66 * i, 1.24)); k += 1
    # roof rack, luggage under a tarpaulin edge, ladder, clearance lamps
    zt = lambda x, y: b.roof(x, y); ya, yb_ = 1.2, 5.0
    for s in (1, -1):
        for h_ in (.10, .20): rod([(s * .80, ya, zt(.8, ya) + h_), (s * .80, yb_, zt(.8, yb_) + h_)], .011, 'nickel', 8)
        for i in range(8): y = lerp(ya, yb_, i / 7); rod([(s * .80, y, zt(.8, y) - .01), (s * .80, y, zt(.8, y) + .20)], .010, 'nickel', 7); lathe([(.028, 0), (.026, .01), (.012, .018)], (s * .80, y, zt(.8, y) - .004), 'z', 12, 'nickel')
    for y in (ya, yb_): [rod([(x, y, zt(.8, y) + h_) for x in (-.8, .8)], .011, 'nickel', 8) for h_ in (.10, .20)]
    for i in range(9): box(lerp(-.70, .70, i / 8), (ya + yb_) / 2, zt(.0, 3) + .012 + .0, .05, yb_ - ya, .02, 'oak_y', .004)
    zr = zt(0, 3) + .025; L = [(-.42, 1.7, .72, .42, .24, 'hide_tan', .1), (.36, 1.75, .66, .40, .20, 'saddle', -.08), (.40, 1.75, .56, .36, .18, 'hide_blk', .1), (-.36, 2.5, .95, .52, .46, 'enamel', .04), (.40, 2.55, .74, .46, .26, 'hide_tan', 1.5), (-.42, 3.35, .62, .40, .20, 'hide_blk', -.2), (.35, 3.45, .80, .46, .24, 'saddle', .06), (-.40, 4.2, .70, .44, .22, 'hide_tan', .15), (.38, 4.25, .64, .42, .20, 'canvas', -.12)]
    for i, (x, y, l, w, h_, st, r) in enumerate(L): suitcase(x, y, zr + (.20 if i == 2 else 0), l, w, h_, st, r)
    for s in (1, -1): rod([(-.55 + s * .17, Y1 + .045, .80), (-.55 + s * .17, Y1 + .05, 1.6), (-.55 + s * .17, Y1 + .02, 2.30), (-.55 + s * .17, Y1 - .16, 2.56), (-.55 + s * .17, 5.0, 2.60)], .012, 'nickel', 8, sm=3)
    for i in range(6): z = .92 + i * .26; rod([(-.72, Y1 + .047, z), (-.38, Y1 + .047, z)], .010, 'nickel', 8)
    picture('decal:bus', 1200, 120, lambda d, F, w, h, K: text(d, F, 'BRAZOS  VALLEY  STAGES', 600, 58, 88, GOLD, 'slab', K=K, sp=12, outline=(INK, 2), shadow=(INK, 4))); picture('decal:bus2', 900, 80, lambda d, F, w, h, K: text(d, F, 'DALLAS  —  WACO  —  AUSTIN  —  SAN ANTONIO', 450, 40, 46, GOLD, 'narrow', K=K, sp=4)); picture('window_lit_dest', 440, 90, lambda d, F, w, h, K: text(d, F, 'DALLAS', 220, 47, 66, (238, 230, 205, 255), 'sans', K=K, sp=14, sq=.8), bg=(14, 14, 14, 255), wear=.05)
    for s in (1, -1): b.panel(1.15, 4.75, 1.08, 1.36, 'decal:bus', side=s, nu=20); b.panel(1.0, 2.9, .80, .92, 'decal:bus2', side=s, nu=12)
    yf = b.sy(b.y0, 2.10); box(0, yf + .02, 2.12, .60, .10, .14, 'paint2', .02, 3); flatsign('window_lit_dest', (0, yf - .0312, 2.12), .50, .10, '-y')
    for x in (-.45, .45): lathe([(.026, 0), (.024, .02), (.012, .034), (0, .037)], (x, b.y0 + .16, zt(x, b.y0 + .16) - .01), '-y', 12, 'light_amber')
    bumper(Y1 + .20, .56, .95, 'nickel', .09, .08, arm=.4); tail(.84, Y1 + .02, .84, 'B 1-226', px=.40); mirror(b); mirror(b, s=-1)
    return dict(tags=['bus', 'passenger'], note='Parlour coach, 14 passenger seats, roof rack with luggage. Entry door front right.', views=[(-1.1, -1.4, .45), (1.25, 1.3, .7), (1., -.02, .10), (.05, -1., .15)], zoom=[(-1., -.9, .2, (-.6, -.8, 1.4), .42), (.9, .8, .9, (0, 3.2, 2.2), .5)])
bus.paint = (.013, .029, .082)
bus.dirt = .6; truck_mail.dirt = .75; truck_oil.dirt = .85; bank_car.dirt = .6
ALL = dict(truck_moonshine=truck_moonshine, truck_mail=truck_mail, truck_oil=truck_oil, bank_car=bank_car, bus=bus)
