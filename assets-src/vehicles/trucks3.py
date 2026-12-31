"""Professional cars, motorcycles, tractor and farm wagon."""
import random
from trucks_lib import *
from trucks_core import *
from trucks2 import twotone, panel_front, rear_doors, mirror, tail, group, again, GOLD, CREAM, INK

# ---------------- hearse and ambulance: long-wheelbase straight-eight chassis ----------------
def procar(b, wheelcol, rad=None, y1=2.62, white=True, spare=True, xo=.92, fst='enamel', disc=False):
    fy, ry, wr = -2.12, 1.62, .39; zt = .62; spec('wheel', **{**SPEC['enamel'], 'col': wheelcol, 'dust': .5}); chassis(-2.48, y1, zt, fy, ry, wr, .72, .73, w=.36, h=.16, ex=(-.40, y1 + .02), engine=(-1.55, .98, 1.15) if 0 else (-1.55, .98, .62))
    def w(h):
        k = len(PARTS); tyre(h, wr, .155, .235, kind='rib', name='TRINITY  BALLOON', size='7.00 - 19')
        if white: H = wr - .235; lathe([(.235 + H * .12, .0665), (.235 + H * .24, .0745), (.235 + H * .55, .0790), (.235 + H * .66, .0785)], h, 'x', 40, 'rubber_w', cap=0, ref=(h[0] - 1, h[1], h[2]))
        if disc: wheel_disc(h, wr, .155, .235, .03, 'wheel', 0, 'nickel', cap=.085, lugs=5)
        else: wheel_wire(h, wr, .155, .235, 'wheel', 30, 'nickel', .062, .0036, wide=.052); lathe([(.074, .052), (.070, .075), (.055, .088), (.02, .094), (0, .095)], h, 'x', 20, 'nickel')
    wheels4(fy, ry, .72, .73, wr, w)
    R = dict(y=-2.30, w=.275, z0=.56, z1=1.215, n=5., st='nickel', rim=.030, bars=23, bst='nickel', badge='brass', depth=.12); R.update(rad or {}); radiator(**R); yr = R['y'] + R['depth']; bw, bz = .56, 1.225
    hood(yr - .004, -.90, (R['w'] - .003, .64, R['z1'] - .003), (bw, .66, bz), R['n'], 4.4, 26, lz=(.76, 1.06), side=0); cowl(-.897, -.62, (bw + .002, .66, bz + .002), b.x(-.60, 1.0), 1.235, .52, 4.4, n1=7.)
    sweep([(.31, -2.40, .60), (.33, -1.9, .66), (.46, -1.1, .66), (.55, -.62, .60)], [(-.004, -.12), (.004, -.12), (.004, .10), (-.004, .10)], fst, up=(0, 0, 1)).mir()
    # sweeping clamshell front fender running down into the board, full rear fender
    fender(fst, [(-2.665, .42), (-2.655, .58), (-2.56, .76), (-2.38, .885), (-2.14, .925), (-1.88, .895), (-1.62, .79), (-1.36, .64), (-1.08, .50), (-.80, .425), (-.62, .405)], lambda t: lerp(.46, .345, min(1, t * 5)) if t < .5 else lerp(.345, .58, min(1, (t - .5) * 2.3)), lambda t: xo - .13 * max(0, 1 - t * 5) ** 2, crown=.095, lip=.05, lipi=.02, nx=21, p=2.1)
    fender(fst, [(1.03, .405), (1.08, .55), (1.20, .73), (1.40, .855), (1.62, .89), (1.85, .85), (2.05, .72), (2.17, .56), (2.215, .42)], lambda t: .60, lambda t: xo - .01, crown=.085, lip=.05, lipi=.03, nx=21, p=2.1)
    L0, L1 = -.66, 1.05
    box((.60 + xo) / 2, (L0 + L1) / 2, .395, xo - .60, L1 - L0, .024, fst, .008).mir(); box((.60 + xo) / 2, (L0 + L1) / 2, .410, xo - .64, L1 - L0 - .04, .008, 'mat', .003).mir(); [rod([(x, L0 + .02, .415), (x, L1 - .02, .415)], .004, 'nickel', 5).mir() for x in [lerp(.64, xo - .05, i / 7) for i in range(8)]]; rod([(xo, L0, .397), (xo, L1, .397)], .013, 'nickel', 8).mir(); sweep([(.60, L0, .50), (.60, L1 + .05, .50)], [(-.004, -.10), (.004, -.10), (.004, .08), (-.004, .08)], fst, up=(0, 0, 1)).mir()
    # tie bar, big lamps, horns, double bumper
    rod([(-.62, -2.27, .82), (-.42, -2.315, .885), (0, -2.33, .90), (.42, -2.315, .885), (.62, -2.27, .82)], .015, 'nickel', 9, sm=3); headlamp(.42, -2.42, 1.02, .135, 'nickel', 1.15, post=(.42, -2.315, .89))
    for z in (.50, .59): bumper(-2.79, z, .84, 'nickel', .055, .09, arms=.34, arm=.36)
    for x in (-.34, .34): cyl((x, -2.79 + .0, .545), 'z', .022, .16, 'nickel', 14)
    lathe([(.062, -.03), (.058, -.028), (.030, .03), (.016, .10), (.014, .19), (.03, .20), (.045, .22), (.045, .27), (0, .28)], (.24, -2.40, .80), 'y', 18, 'nickel').mir()
    if spare: # covered wheel in the fender well
        for s in (1, -1): h = (s * .77, -1.36, .86); k = len(PARTS); tyre(h, wr - .01, .15, .235, kind='rib'); lathe([(.24, .070), (.20, .082), (.10, .092), (.05, .10), (0, .102)], h, 'x' if s > 0 else '-x', 26, 'paint'); lathe([(.052, .098), (.05, .112), (.02, .12), (0, .121)], h, 'x' if s > 0 else '-x', 18, 'nickel'); lathe([(.24, -.07), (.1, -.075), (0, -.075)], h, 'x' if s > 0 else '-x', 22, 'enamel'); rod([(s * .77, -1.36, 1.24), (s * .66, -1.30, 1.27), (s * .56, -1.26, 1.20)], .010, 'nickel', 8, sm=2); mx = s * .79; rod([(mx, -1.36, 1.245), (mx, -1.36, 1.30)], .008, 'nickel', 7); lathe([(0, -.012), (.045, -.010), (.055, 0), (.05, .004)], (mx, -1.36, 1.345), 'y', 16, 'nickel'); lathe([(.05, .004), (0, .0045)], (mx, -1.36, 1.345), 'y', 14, 'reflector', cap=0)
def coachlamp(x, y, z, s=1): # carriage lantern
    lathe([(.0, -.13), (.012, -.12), (.018, -.10), (.045, -.085), (.045, -.075), (.040, -.07)], (x, y, z), 'z', 6, 'nickel'); lathe([(.036, -.07), (.044, .06)], (x, y, z), 'z', 6, 'light_lens', cap=0); lathe([(.05, .06), (.052, .07), (.03, .10), (.016, .12), (.018, .135), (0, .15)], (x, y, z), 'z', 6, 'nickel'); [rod([(x + math.cos(a) * .038, y + math.sin(a) * .038, z - .07), (x + math.cos(a) * .046, y + math.sin(a) * .046, z + .06)], .003, 'nickel', 5) for a in [pi * i / 3 for i in range(6)]]; cyl((x, y, z - .02), 'z', .008, .07, 'white', 10); rod([(x, y, z - .10), (x - s * .05, y, z - .09), (x - s * .09, y, z - .06)], .009, 'nickel', 7, sm=2)
def drape(b, y0, y1, z0, z1, s):
    """Carved wooden drapery: swagged curtains parted in the middle, tied, with a fringed pelmet. Real relief."""
    U, W_ = 150, 120; rows = []
    for i in range(U + 1):
        u = i / U; a = abs(2 * u - 1); row = []
        for j in range(W_ + 1):
            v = j / W_; tie = .36; op = .80 * math.sin(min(1, max(0, (v - .0)) / 1.) * pi * .5) ** .8 * (.12 + .88 * abs(v - tie) ** .8 / (1 - tie) ** .8) if v > tie else .10 + .42 * ((tie - v) / tie) ** 1.3
            edge = max(.03, 1 - op) if v > tie else max(.03, .90 - .55 * ((tie - v) / tie) ** .8); edge = 1 - (.24 + .72 * ((v - tie) / (1 - tie)) ** .75 if v >= tie else .24 + .30 * ((tie - v) / tie) ** .9)  # inner boundary of cloth in 'a'
            h = 0.
            if a > edge: q = (a - edge) / max(.02, 1 - edge); h = .016 + .017 * abs(math.sin(q * pi * 5.5 + .5 * math.sin(v * 5))) ** .75 * min(1, q * 9) ** .5; h *= 1 - .45 * math.exp(-((v - tie) / .035) ** 2)
            if abs(v - tie) < .024 and a > edge - .01: h = .040 + .004 * math.sin(a * 90)
            swag = .80 + .10 * abs(math.cos(u * pi * 3)) ** 1.4; fr_ = .035
            if v > swag: q = (v - swag) / max(.02, 1 - swag); h = max(h, .030 + .014 * abs(math.sin(q * pi * 3.2 - .3)) ** .8)
            elif v > swag - fr_: h = max(h, .022 + .008 * abs(math.sin(u * pi * 85)))
            m = min(u, 1 - u, v, 1 - v) ; h = h if m > .012 else 0; y, z = lerp(y0, y1, u), lerp(z0, z1, v); row.append((s * (b.x(y, z) - .026 + h), y, z))
        rows.append(row)
    p = grid(rows, 'carved', ref=(0, (y0 + y1) / 2, 1)); p.uv = 1.1; return p
def hearse():
    b = Body(-.66, 2.62, curve([(-.66, .70), (-.1, .77), (1.6, .79), (2.62, .74)]), .50, 1.235, curve([(-.66, 1.85), (.4, 1.88), (2.62, 1.83)]), tum=.035, low=.03, r=.13, crown=.055, rf=.05, rr=.10, rake=.10, rake2=.03, kf=.5, kr=.3); procar(b, (.012, .012, .013), white=False); sh = b.shell('paint', 'cloth'); wd = (-.50, .16, 1.275, 1.655)
    cells = [(.50, 1.14), (1.24, 1.86), (1.96, 2.46)]; Z = (.80, 1.67); rl = [prism('x', rr(c0, c1, *Z, .07, 10), -2, 2, 'inner') for c0, c1 in cells]; cut(sh, side_windows(b, [wd[:2]], wd[2], wd[3], .05)); cut(sh, rl); panel_front(b, sh, 1.275, 1.665, r=.04, div=False)
    make_door(b, sh, -.57, .26, .54, 1.72, win=wd, r=.06, hz=1.12)
    for s in (1, -1):
        for c0, c1 in cells: drape(b, c0 - .015, c1 + .015, Z[0] - .015, Z[1] + .015, s)
    for c0, c1 in cells: # moulded frames, columns between, carved capitals
        o = dense(rr(c0, c1, *Z, .07, 10)); rod([(b.x(y, z) + .001, y, z) for y, z in o], .011, 'paint', 9, closed=True).mir(); o = dense(rr(c0 - .022, c1 + .022, Z[0] - .022, Z[1] + .022, .085, 10)); rod([(b.x(y, z) + .0045, y, z) for y, z in o], .0055, 'nickel', 7, closed=True).mir()
    for y in (.41, 1.19, 1.91, 2.51):
        for z in (Z[0] + .02, Z[1] - .02): lathe([(.028, 0), (.026, .008), (.016, .012), (.012, .018), (0, .021)], (b.x(y, z), y, z), 'x', 16, 'nickel').mir()
    for z in (1.235, 1.175) : rod(b.line(-.60, .28 if z < 1.2 else .30, z, .001, 8), .007, 'paint', 7).mir()
    for z in (.735, .70): rod(b.line(.30, 2.54, z, .002, 18), .007, 'paint', 7).mir()
    rod([(b.x(y, b.zt(y) - .108) + .006, y, b.zt(y) - .108) for y in [lerp(-.60, 2.54, i / 40) for i in range(41)]], .009, 'enamel', 8).mir()
    rear_doors(b, sh, .60, .58, 1.70, win=(.10, .52, 1.22, 1.60), r=.05); ys = [lerp(-.50, 2.46, i / 10) for i in range(11)]; grid([[(k * .54, y, b.roof(k * .54, y) + .004) for k in [i / 8 - 1 for i in range(17)]] for y in ys], 'topcloth', ref=(0, 0, 1)); q = [(-.54, ys[0]), (.54, ys[0]), (.54, ys[-1]), (-.54, ys[-1])]; rod([(x, y, b.roof(x, y) + .005) for (x0, y0), (x1, y1) in zip(q, q[1:] + q[:1]) for x, y in [(lerp(x0, x1, i / 12), lerp(y0, y1, i / 12)) for i in range(12)]], .007, 'nickel', 6, closed=True)
    for s in (1, -1): coachlamp(s * (b.x(.36, 1.42) + .085), .345, 1.42, s)
    cabin(b, .66, .10, .92, .54, -.56, 1.20, sx=.32, wheel_r=.22, gap=.40, seat='leather'); box(0, .36, 1.18, 1.36, .03, 1.15, 'cloth', .01)
    # casket deck with nickel rollers and a walnut casket
    box(0, 1.45, .66, 1.36, 2.1, .03, 'walnut', .006); [rod([(-.36, y, .69), (.36, y, .69)], .016, 'nickel', 10) for y in (.6, 1., 1.4, 1.8, 2.2, 2.45)]; [rod([(s * .42, .5, .70), (s * .42, 2.5, .70)], .010, 'nickel', 8) for s in (1, -1)]
    cx = lambda k, z0, z1, st: prism('z', [(sx * a * k, 1.45 + c * k) for sx, a, c in [(1, .20, -.98), (1, .33, -.55), (1, .24, .98), (-1, .24, .98), (-1, .33, -.55), (-1, .20, -.98)]], z0, z1, st, .012); cx(1, .71, 1.05, 'walnut'); cx(1.05, 1.05, 1.085, 'walnut'); cx(.96, 1.085, 1.125, 'walnut'); cx(.72, 1.125, 1.15, 'walnut')
    for s in (1, -1): rod([(s * .345, .95, .92), (s * .40, .99, .90), (s * .36, 1.6, .90), (s * .335, 2.15, .90)], .010, 'nickel', 8)
    cy = [lerp(-.62, .62, i / 80) for i in range(81)]
    for y, z0, z1 in ((.52, .74, 1.62),): grid([[(x, y + .012 * math.sin(x * 70), z) for x in cy] for z in (z0, z1)], 'velvet', ref=(0, 9, 1.2), thick=.002)
    tail(.70, 2.655, .62, 'H 6-204', px=0.); bumper(2.88, .55, .74, 'nickel', .055, .07, arms=.36, arm=.3); mirror(b, -.56, 1.40); box(0, 2.68, .50, 1.1, .10, .012, 'nickel', .004)
    PIV_s = V((0, 1.5, .9)); EMPTY['casket'] = PIV_s
    return dict(tags=['hearse', 'funeral', 'car'], note='Carved-panel hearse, casket on rollers inside. trunk_l and trunk_r open sideways.', zoom=[(1.3, .5, .25, (.7, 1.3, 1.2), .42), (.05, 1.5, .3, (0, 2.6, 1.1), .5)])
hearse.paint = (.0075, .0075, .0085)
def ambulance():
    b = Body(-.66, 2.60, curve([(-.66, .70), (-.1, .78), (2.60, .80)]), .50, 1.235, curve([(-.66, 1.905), (.3, 1.97), (2.6, 1.95)]), tum=.035, low=.03, r=.13, crown=.06, rf=.05, rr=.13, rake=.09, rake2=.03, kf=.5, kr=.3); procar(b, (.52, .47, .36), white=False, disc=True, rad=dict(bars=0), fst='enamel'); sh = b.shell('paint', 'white'); wd = (-.50, .16, 1.285, 1.715); cells = [(.50, 1.30), (1.42, 2.22)]; Z = (1.30, 1.72)
    cut(sh, side_windows(b, [wd[:2]], wd[2], wd[3], .05) + side_windows(b, cells, *Z, .05)); panel_front(b, sh, 1.28, 1.73, r=.04, div=False)
    for s in (1, -1):
        for c in cells: b.glass(*c, *Z, node='glass_rl' if s > 0 else 'glass_rr', side=s); patch(lambda u, v: (s * (b.x(lerp(*c, u), lerp(1.29, 1.60, v)) - .024), lerp(*c, u), lerp(1.29, 1.60, v)), 'frost', 2, 2, (0, 0, 1.4))
    make_door(b, sh, -.57, .26, .54, 1.78, win=wd, r=.06, hz=1.12); rear_doors(b, sh, .62, .58, 1.80, win=(.10, .53, 1.30, 1.68), r=.05)
    for c in cells: o = dense(rr(*c, *Z, .05, 10)); rod([(b.x(y, z) - .003, y, z) for y, z in o], .008, 'nickel', 7, closed=True).mir()
    for z, st in ((1.235, 'paint'), (1.20, 'red_line')): rod(b.line(.30, 2.44, z, .002, 16), .007 if st == 'paint' else .004, st, 7).mir()
    rod([(b.x(y, b.zt(y) - .11) + .006, y, b.zt(y) - .11) for y in [lerp(-.60, 2.46, i / 40) for i in range(41)]], .009, 'paint', 8).mir()
    picture('decal:amb', 900, 150, lambda d, F, w, h, K: text(d, F, 'AMBULANCE', 450, 76, 118, (120, 22, 16, 255), 'slab', K=K, sp=14, outline=(GOLD, 2), shadow=((60, 40, 26, 255), 4)), wear=.12); picture('decal:amb2', 640, 80, lambda d, F, w, h, K: text(d, F, 'CITY  HOSPITAL', 320, 40, 52, (46, 34, 26, 255), 'narrow', K=K, sp=8)); picture('decal:amb3', 520, 110, lambda d, F, w, h, K: text(d, F, 'AMBULANCE', 260, 56, 80, (120, 22, 16, 255), 'slab', K=K, sp=6, sq=.9))
    for s in (1, -1): b.panel(.62, 2.12, .93, 1.18, 'decal:amb', side=s, nu=16); b.panel(.34, 1.0, .765, .847, 'decal:amb2', side=s, nu=12)
    yf = b.sy(b.y0, 1.80); lathe([(.085, .02), (.088, 0), (.10, -.005), (.10, .02), (.095, .10), (.05, .15), (0, .16)], (0, yf - .10, 1.95), 'y', 24, 'nickel'); lathe([(.088, .0), (.05, -.022), (0, -.03)], (0, yf - .10, 1.95), 'y', 22, 'siren_light'); rod([(0, yf - .02, 1.85), (0, yf + .04, 1.82)], .014, 'nickel', 8)
    lathe([(.012, .13), (.03, .125), (.055, .10), (.066, .05), (.085, .008), (.09, 0), (.082, 0), (.06, .05), (.045, .09), (0, .10)], (.40, -2.36, 1.20), 'z', 22, 'brass') if 0 else None
    s0 = (.46, -2.36, .74); lathe([(.0, -.10), (.05, -.095), (.068, -.07), (.070, .04), (.055, .09), (.03, .13), (0, .14)], s0, 'y', 22, 'nickel'); [box(s0[0] + math.cos(a) * .045, s0[1] - .098, s0[2] + math.sin(a) * .045, .010, .006, .035, 'dark', 0, rot=(0, -a + HP, 0)) for a in [2 * pi * i / 10 for i in range(10)]]
    cabin(b, .66, .10, .92, .54, -.56, 1.20, sx=.32, gap=.40, seat='leather'); box(0, .37, 1.0, 1.38, .03, .85, 'white', .01); box(0, 1.45, .60, 1.4, 2.1, .02, 'mat', 0)
    # stretcher, attendant's bench, cabinet, lamp
    [rod([(s * .10 + .26, .55, .80), (s * .10 + .26, 2.40, .80)], .014, 'enamel', 8).dup(M.Translation((s * .16, 0, 0))) for s in (1, -1)]; cushion(.26, 1.5, .86, .54, 1.80, .10, 'canvas_w', .04); cushion(.26, .74, .95, .46, .32, .11, 'white', .05); box(.26, 1.75, .93, .57, 1.25, .035, 'blanket', .016, 3); [cyl((x, y, .69), 'x', .06, .025, 'rubber', 16) for x in (.02, .50) for y in (.7, 2.3)]; cushion(-.46, 1.6, .92, .40, 1.3, .12, 'leather', .04); box(-.46, 1.6, .74, .38, 1.28, .24, 'white', .01); box(-.55, .62, 1.42, .24, .36, .50, 'white', .012); lathe([(.05, 0), (.07, -.02), (.05, -.045), (0, -.05)], (0, 1.4, 1.93), 'z', 16, 'light_head')
    tail(.72, 2.63, .62, 'CITY 41', px=0.); bumper(2.86, .55, .74, 'nickel', .055, .07, arms=.36, arm=.3); mirror(b, -.56, 1.42); box(0, 2.76, .47, 1.1, .22, .025, 'enamel', .008); EMPTY['stretcher'] = V((.26, 1.5, .92)); EMPTY['seat_2'] = V((-.46, 1.6, .99))
    return dict(tags=['ambulance', 'service', 'car'], note='Hospital car with red lamp, siren, stretcher and bench. trunk_l and trunk_r open sideways.', zoom=[(.45, 1.5, .3, (0, 2.5, 1.2), .5)])
ambulance.paint = (.56, .50, .38)

# ---------------- motorcycle ----------------
def moto(police=False):
    fy, ry, r, rim = -.785, .765, .335, .235; w = .10
    def wh(h, drum):
        tyre(h, r, w, rim, nt=52, name='CIMARRON  CORD', size='4.00 x 18', depth=.007, kind='knob'); wheel_wire(h, r, w, rim, 'wheel', 20, 'nickel', .042, .0024, drum=False, wide=.045)
        for a_ in range(40): t = 2 * pi * (a_ + .5) / 40; cyl((h[0], h[1] + math.cos(t) * (rim - .030), h[2] + math.sin(t) * (rim - .030)), (0, math.cos(t), math.sin(t)), .0032, .02, 'nickel', 6, .0005) if a_ == 0 else PARTS[-1].dup(M.Translation((0, h[1], h[2])) @ M.Rotation(2 * pi * a_ / 40, 4, 'X') @ M.Translation((0, -h[1], -h[2])))
        if drum: lathe([(.09, -.055), (.098, -.05), (.098, -.02), (.05, -.015), (0, -.015)], h, 'x', 24, 'enamel')
    spec('wheel', **{**SPEC['enamel'], 'dust': .5}); F, R_ = (0, fy, r), (0, ry, r)
    with at(node='wheel_f'): wh(F, True)
    PIV['wheel_f'] = V(F); PAR['wheel_f'] = 'fork'
    with at(node='wheel_r'):
        wh(R_, True); lathe([(.05, .052), (.098, .052), (.098, .058), (.05, .058)], R_, 'x', 30, 'iron'); t0 = cyl((.055, ry + .101, r), 'y', .005, .010, 'iron', 6); [t0.dup(M.Translation((0, ry, r)) @ M.Rotation(2 * pi * i / 38, 4, 'X') @ M.Translation((0, -ry, -r))) for i in range(1, 38)]
    PIV['wheel_r'] = V(R_)
    tb = lambda pts, rr_=.0145, st='paint', sm=0: rod(pts, rr_, st, 12, sm=sm); hd, hu = V((0, -.505, .70)), V((0, -.445, .87)); ax = (hu - hd).normalized()
    # double-loop frame
    tb([hu + V((0, .02, -.02)), (0, -.22, .835), (0, .10, .70), (0, .27, .64)], .016, sm=3); cyl((hd + hu) / 2, ax, .026, .20, 'paint', 20)
    for s in (1, -1): tb([hd + V((s * .02, .01, .02)), (s * .07, -.42, .50), (s * .085, -.36, .26), (s * .09, -.27, .155), (s * .095, -.10, .14), (s * .095, .25, .145), (s * .10, .45, .20), (s * .085, ry - .02, r)], .0135, sm=4); tb([(0, .27, .64), (s * .05, .42, .55), (s * .085, ry - .02, r)], .012, sm=3); box(s * .085, ry, r, .014, .09, .06, 'paint', .006)
    tb([(0, .27, .64), (0, .25, .36), (0, .235, .16)], .016)
    # springer fork, bars, lamp: everything that steers
    with at(node='fork'):
        for s in (1, -1):
            rod([(s * .055, -.465, .905), (s * .062, -.53, .70), (s * .070, -.66, .42), (s * .072, fy + .055, r + .01)], .0125, 'paint', 12, sm=3); rod([(s * .062, -.55, .80), (s * .066, -.60, .62), (s * .078, fy - .045, r + .02)], .011, 'nickel', 12, sm=3); bar((s * .076, fy + .06, r + .012), (s * .080, fy - .05, r + .018), .012, .034, 'nickel', .005); bar((s * .076, fy + .06, r + .012), (s * .076, fy - .002, r - .002), .012, .030, 'nickel', .005); cyl((s * .085, fy, r), 'x', .015, .02, 'nickel', 6)
            for z0, z1 in ((.80, .89), (.70, .785)): c0, c1 = V((s * .062, -.557 + (.80 - z0) * .27, z0)), V((s * .060, -.557 + (.80 - z1) * .27, z1)); d = (c1 - c0).normalized(); _, S_, U_ = basis(d); rod([lerp(c0, c1, i / 90) + (S_ * math.cos(i * .45) + U_ * math.sin(i * .45)) * .017 for i in range(91)], .0032, 'nickel', 6); rod([c0, c1], .008, 'nickel', 8)
        box(0, -.530, .795, .155, .055, .020, 'paint', .008, 3); box(0, -.475, .912, .15, .075, .018, 'paint', .008, 3); lathe([(0, .0), (.022, 0), (.024, .012), (.012, .02), (.012, .03), (.02, .035), (0, .045)], hu + ax * .035, ax, 16, 'nickel')
        for s in (1, -1): rod([(0, -.465, .935), (s * .06, -.465, .935), (s * .14, -.45, .985), (s * .27, -.36, 1.045), (s * .37, -.22, 1.035), (s * .41, -.09, 1.005)], .0125, 'nickel', 12, sm=4); rod([(s * .374, -.205, 1.032), (s * .412, -.085, 1.003)], .0175, 'rubber', 14); lathe([(.021, 0), (.022, .004), (.016, .012), (0, .013)], (s * .413, -.081, 1.002), (s * .28, .9, -.2), 14, 'rubber'); rod([(s * .37, -.23, 1.02), (s * .40, -.23, 1.0), (s * .435, -.10, .975)], .0045, 'nickel', 7, sm=2); rod([(s * .36, -.24, 1.025), (s * .25, -.38, 1.02), (s * .10, -.50, .93), (s * .04, -.52, .80)], .0038, 'rubber', 7, sm=3)
        lathe([(0, .125), (.04, .118), (.075, .08), (.09, .03), (.093, .008), (.099, .002), (.099, -.012), (.09, -.018)], (0, -.655, .845), 'y', 26, 'paint' if not police else 'nickel'); lathe([(.088, -.004), (.07, .03), (.04, .055), (0, .062)], (0, -.655, .845), 'y', 22, 'reflector', ref=(0, 9, .845)); rod([(0, -.57, .82), (0, -.54, .80)], .014, 'enamel', 8)
        with at(node='lamp_l'): lathe([(.090, -.012), (.07, -.022), (.04, -.029), (0, -.032)], (0, -.655, .845), 'y', 24, 'light_lens', cap=0); lathe([(0, -.012), (.007, -.008), (.009, .002), (.006, .02)], (0, -.63, .845), 'y', 12, 'light_head')
        PIV['lamp_l'] = V((0, -.655, .845)); PAR['lamp_l'] = 'fork'
        cyl((-.0, -.665, .705), 'y', .042, .045, 'enamel', 22); lathe([(.040, 0), (.034, -.008), (.012, -.012), (0, -.013)], (0, -.688, .705), 'y', 20, 'nickel')
        fender('paint', [(fy - .245 * math.sin(a) / .245 * (r + .035), r + math.cos(a) * (r + .035)) for a in [lerp(1.0, -1.75, i / 14) for i in range(15)]], -.075, .075, crown=.050, lip=.045, lipi=.045, nx=17, mir=False, inner='enamel', p=2.1); [rod([(s * .078, fy, r + .02), (s * .080, fy + math.cos(a) * (r + .0), r + math.sin(a) * (r + .0))], .0055, 'enamel', 8) for s in (1, -1) for a in (.35, -.05)]
    PIV['fork'] = (hd + hu) / 2; PIV['steering_wheel'] = PIV['fork']; PIV.pop('steering_wheel')
    fender('paint', [(ry - math.sin(a) * (r + .035), r + math.cos(a) * (r + .035)) for a in [lerp(1.35, -1.72, i / 16) for i in range(17)]], -.080, .080, crown=.052, lip=.05, lipi=.05, nx=17, mir=False, inner='enamel', p=2.1); [rod([(s * .09, ry, r + .02), (s * .085, ry + math.cos(a) * (r + .01), r + math.sin(a) * (r + .01))], .0055, 'enamel', 8) for s in (1, -1) for a in (.75, .15)]
    # 45 degree V twin
    e0 = len(PARTS); cr = V((0, -.055, .285)); lathe([(0, -.065), (.095, -.062), (.115, -.05), (.118, .05), (.10, .062), (0, .065)], cr, 'x', 34, 'castal', cap=.008); box(-.085, -.06, .29, .055, .24, .12, 'castal', .028, 4); lathe([(0, 0), (.055, 0), (.058, .006), (.050, .016), (0, .018)], (-.112, -.045, .285), '-x', 22, 'castal'); bolts([(-.114, -.06 + math.cos(a) * .095, .29 + math.sin(a) * .045) for a in [2 * pi * i / 8 for i in range(8)]], '-x', 'steel', .005, 0)
    for k, (tilt, sgn) in enumerate(((-.40, -1), (.40, 1))):
        a = V((0, math.sin(tilt), math.cos(tilt))); o = cr + a * .10; pr = [(.040, 0), (.048, 0), (.048, .012), (.040, .016)]
        for i in range(12): h = .024 + i * .0088; rf = .066 if 1 < i else .056; pr += [(.043, h), (rf, h + .0012), (rf, h + .0032), (.043, h + .0045)]
        pr += [(.043, .135), (.052, .137), (.052, .142)]
        lathe(pr, o, a, 30, 'finned', cap=.0004); H = o + a * .142; pr = [(.055, 0)]
        for i in range(6): h = .004 + i * .0095; rf = .070 - .002 * i; pr += [(.050 - .003 * i, h), (rf, h + .0012), (rf, h + .0034), (.050 - .003 * i, h + .0048)]
        pr += [(.030, .062), (.018, .075), (0, .078)]; lathe(pr, H, a, 30, 'finned', cap=.0004); cyl(H + a * .078 + V((.02, 0, 0)), a, .009, .035, 'white', 10); cyl(H + a * .10 + V((.02, 0, 0)), a, .006, .015, 'brass', 8); rod([H + a * .11 + V((.02, 0, 0)), H + a * .13 + V((.05, 0, .0)), (.08, -.055 + tilt * .1, .50), (.075, -.02, .36)], .004, 'rubber', 7, sm=3)
        for j in (-1, 1): q = V((-.060, 0, 0)) + V((0, math.cos(tilt), -math.sin(tilt))) * j * .020; rod([o + q * 1.05 + a * -.01, o + q * 1.05 + a * .148], .0085, 'nickel', 12); cyl(o + q * 1.05 + a * .002, a, .012, .014, 'nickel', 6)
        rod([H + a * .03 + V((-.045, sgn * .03, 0)), H + a * .03 + V((-.085, sgn * .055, -.01)), (-.105, -.055 + sgn * .10 + .05, .34), (-.108, .10 if sgn < 0 else .16, .20), (-.110, .28, .165)], .0165, 'pipe', 14, sm=4)
        bolts([H + a * .064 + V((math.cos(t) * .034, 0, 0)) + V((0, math.cos(tilt), -math.sin(tilt))) * math.sin(t) * .034 for t in (0.8, 2.4, 3.9, 5.5)], a, 'steel', .0055, 0)
    e1 = len(PARTS); rod([(-.128, .30, .172), (-.120, .5, .172), (-.114, .60, .175)], .0195, 'pipe', 14); lathe([(0, 0), (.03, .002), (.040, .02), (.040, .36), (.03, .39), (.017, .40), (.017, .50), (.013, .50), (.013, .40)], (-.114, .58, .175), (0, 1, .03), 20, 'pipe'); e2 = len(PARTS); EMPTY['exhaust'] = V((-.114, 1.09, .19))
    cyl((-.035, -.055, .455), 'x', .020, .07, 'castal', 14); cyl((-.075, -.055, .45), 'z', .019, .075, 'castal', 14); cyl((-.075, -.055, .405), 'z', .025, .035, 'brass', 16); lathe([(.018, 0), (.022, .01), (.040, .014), (.043, .018), (.043, .034), (.040, .038), (.030, .038), (.028, .035), (.012, .035), (.010, .038), (.006, .043), (0, .044)], (-.090, -.055, .455), '-x', 30, 'nickel', cap=.0015); [box(-.1065, -.055 + math.cos(a) * .0432, .455 + math.sin(a) * .0432, .010, .004, .012, 'dark', 0, rot=(a, 0, 0)) for a in [2 * pi * i / 14 for i in range(14)]]
    # the motor fills the frame, as the big twins did
    m = M.Translation(cr + V((0, .012, .030))) @ M.Scale(1.22, 4) @ M.Translation(-cr)
    [q.xf(m) for q in PARTS[e0:e1] + PARTS[e2:]]
    EMPTY['exhaust'] = V((-.114, 1.09, .19)); box(0, .20, .265, .17, .17, .13, 'castal', .03, 4); lathe([(0, 0), (.05, 0), (.052, .008), (.03, .02), (0, .022)], (-.085, .20, .27), '-x', 18, 'castal'); box(0, .30, .43, .13, .14, .19, 'enamel', .014, 3); [box(0, .30, z, .134, .144, .010, 'enamel', .003) for z in (.36, .50)]
    pc = [(-.055 + math.cos(t) * .078, .285 + math.sin(t) * .078) for t in [HP + pi * i / 16 for i in range(17)]] + [(.205 + math.cos(t) * .092, .272 + math.sin(t) * .092) for t in [-HP + pi * i / 16 for i in range(17)]]; prism('x', pc, .082, .118, 'enamel', .010); prism('x', [((y - .07) * .9 + .07, (z - .28) * .86 + .28) for y, z in pc], .116, .124, 'enamel', .004); bolts([(.118, y, z) for y, z in pc[2::5]], 'x', 'nickel', .005, 0)
    P0, r0, P1, r1 = V((.055, .205, .272)), .042, V((.055, ry, r)), .100; path = [P0 + V((0, math.cos(t) * r0, math.sin(t) * r0)) for t in [HP * 1.02 + pi * i / 12 for i in range(13)]] + [P1 + V((0, math.cos(t) * r1, math.sin(t) * r1)) for t in [-HP * 1.02 + pi * i / 24 for i in range(25)]]; path.append(path[0]); cum = np.cumsum([0] + [(path[i + 1] - path[i]).length for i in range(len(path) - 1)]); N = int(cum[-1] / .0127); at_ = lambda q: V([float(np.interp(q % cum[-1], cum, [p[c] for p in path])) for c in range(3)]); lk = None
    for i in range(N):
        a, c = at_(i * cum[-1] / N), at_((i + 1) * cum[-1] / N); o = (a + c) / 2; an = math.atan2(c.z - a.z, c.y - a.y); mm = M.Translation(o) @ M.Rotation(an, 4, 'X'); ww = .0055 if i % 2 else .0038
        if i < 2: q = [prism('x', rr(-.0098, .0098, -.0042, .0042, .004, 3), s * ww - .0007, s * ww + .0007, 'iron') for s in (1, -1)] + [cyl((0, -.0063, 0), 'x', .0036, .0085, 'iron', 6, .0004)]; [p.xf(mm) for p in q]; lk = (lk or []) + [(q, mm.inverted())]
        else: [p.dup(mm @ lk[i % 2][1]) for p in lk[i % 2][0]]
    sweep([(.058, .27, .405), (.058, .55, .455), (.058, ry, .47), (.058, ry + .10, .44)], [(-.014, -.003), (.014, -.003), (.018, -.012), (.020, -.012), (.016, .002), (-.016, .002)], 'enamel', up=(0, 0, 1)); rod([(-.10, .20, .27), (-.135, .21, .28), (-.14, .33, .38)], .009, 'nickel', 10, sm=2); rod([(-.135, .33, .385), (-.215, .34, .385)], .013, 'rubber', 10)
    # split tanks, dash, saddle on its post springs
    def tk(y): t = (y + .425) / .60; e = min(1, max(0, math.sin(pi * min(1, max(0, t)))) ** .42); zt_ = lerp(.915, .800, t) - .02 * (1 - e); zb = lerp(.715, .645, t) + .06 * (1 - e); return .120 * max(.05, e) * (1 - .30 * t), (zt_ + zb) / 2, (zt_ - zb) / 2 * max(.05, e ** .7)
    def tank(s):
        rows = []
        for i in range(57): y = lerp(-.425, .175, (1 - math.cos(pi * i / 56)) / 2); hw, zm, hh = tk(y); rows.append([(s * (.004 + hw * abs(math.cos(a)) ** .62), y, zm + hh * math.copysign(abs(math.sin(a)) ** .75, math.sin(a))) for a in [lerp(-HP, HP, j / 40) for j in range(41)]])
        p = grid(rows, 'paint', ref=(0, -.12, .78)); lathe([(.030, -.01), (.032, .010), (.030, .016), (0, .019)], (s * .056, -.27, .868), (s * .18, .18, 1), 22, 'nickel'); return p
    tank(1); tank(-1); box(0, -.15, .848, .05, .36, .022, 'enamel', .010, 3, rot=(-.19, 0, 0)); lathe([(0, 0), (.036, 0), (.040, .010), (.036, .014)], (0, -.16, .860), (0, .19, 1), 22, 'nickel'); lathe([(.036, .012), (0, .012)], (0, -.16, .860), (0, .19, 1), 20, 'white', cap=0); rod([(.004, -.185, .878), (0, -.155, .8725)], .0016, 'dark', 4)
    if not police: picture('decal:tank', 420, 130, lambda d, F, w, h, K: text(d, F, 'Pecos', 210, 66, 104, GOLD, 'slabi', K=K, sp=2, outline=(INK, 2)))
    else: picture('decal:tank', 420, 130, lambda d, F, w, h, K: text(d, F, 'POLICE', 210, 66, 92, GOLD, 'slab', K=K, sp=6, outline=(INK, 2), sq=.85))
    def tx(y, z): hw, zm, hh = tk(y); q = min(.98, (abs(z - zm) / hh) ** (1 / .75)); return .0048 + hw * math.sqrt(1 - q * q) ** .62
    for s in (1, -1):
        def dec(u, v): y = yy(u, -.29, .02, s); z = lerp(.752, .848, v) - (y + .135) * .17; return (s * tx(y, z), y, z)
        patch(dec, 'decal:tank', 16, 10, (0, -.12, .79)); q = [(-.13 + .225 * math.copysign(abs(math.cos(t)) ** .7, math.cos(t)), .062 * math.copysign(abs(math.sin(t)) ** .8, math.sin(t))) for t in [2 * pi * i / 72 for i in range(72)]]; rod([(s * (tx(y, .795 + z - (y + .135) * .17) + .0004), y, .795 + z - (y + .135) * .17) for y, z in q], .0011, 'gold', 5, closed=True)
    rows = []
    for i in range(33):
        t = i / 32; y = lerp(.035, .445, t); hw = .034 + (.168 - .034) * min(1, max(0, (t - .16) / .5)) ** 1.3; hw *= math.sqrt(max(.0, 1 - max(0, (t - .72) / .285) ** 2)); hw = max(hw, .012); zc = .775 - .030 * math.sin(pi * min(1, t / .75)) + .035 * max(0, t - .7) / .3; rows.append([(hw * k, y, zc + .012 * (1 - abs(k) ** 2.5) - .030 * abs(k) ** 4 + .010 * abs(k) * (t > .4)) for k in [j / 12 - 1 for j in range(25)]])
    grid(rows, 'saddle', ref=(0, .25, 0), thick=.030, inner='saddle'); rod([rows[i][0] for i in range(2, 33)] + [p for p in rows[-1]] + [rows[i][-1] for i in range(32, 1, -1)], .0045, 'saddle', 7)
    for s in (1, -1): c0, c1 = V((s * .085, .385, .645)), V((s * .085, .385, .745)); rod([lerp(c0, c1, i / 100) + V((math.cos(i * .47), math.sin(i * .47), 0)) * .021 for i in range(101)], .0036, 'nickel', 6); rod([(s * .085, .385, .645), (s * .05, .36, .62), (0, .27, .625)], .010, 'enamel', 9, sm=2)
    rod([(0, .05, .735), (0, .13, .73), (0, .30, .725)], .011, 'enamel', 9); EMPTY['seat_0'] = V((0, .28, .79))
    for s in (1, -1): box(s * .225, -.13, .225, .10, .27, .010, 'enamel', .004); box(s * .225, -.13, .233, .092, .26, .008, 'mat', .003); rod([(s * .09, -.20, .19), (s * .25, -.20, .216)], .010, 'enamel', 8); rod([(s * .09, -.05, .17), (s * .25, -.05, .216)], .010, 'enamel', 8)
    rod([(-.20, -.10, .24), (-.21, -.20, .29), (-.215, -.25, .31)], .007, 'nickel', 8); box(-.215, -.255, .315, .05, .03, .010, 'rubber', .004); rod([(.115, .05, .17), (.16, .16, .05), (.17, .20, .035)], .009, 'iron', 8); rod([(.10, .10, .60), (.115, .02, .80), (.12, .01, .90)], .007, 'nickel', 8); lathe([(0, 0), (.014, .004), (.017, .016), (.010, .030), (0, .032)], (.12, .01, .895), 'z', 14, 'rubber')
    lathe([(0, -.05), (.045, -.05), (.05, -.045), (.05, .045), (.045, .05), (0, .05)], (0, -.375, .42), 'x', 22, 'enamel') ; taillamp(0, ry + r + .075, .60, .034, both=False); n0 = len(PARTS); plate(0, ry + r + .075, .475); pl = PARTS[n0:]; box(0, ry + r + .055, .53, .03, .025, .16, 'enamel', .005); PIV['tail_l'] = V((0, ry + r + .075, .60))
    for p in pl: p.xf(M.Translation((0, ry + r + .075, .475)) @ M.Scale(.62, 4) @ M.Translation((0, -(ry + r + .075), -.475)))
    # leather saddlebags
    for s in (1, -1):
        def bag():
            box(0, 0, 0, .115, .32, .25, 'saddle', .030, 4); box(.008, 0, .075, .125, .335, .13, 'saddle', .030, 4)
            for y in (-.09, .09): box(.066, y, .0, .008, .026, .22, 'saddle', .003); box(.073, y, -.035, .007, .036, .030, 'nickel', .003); 
            rivets([(.0715, y, z) for y in (-.145, .145) for z in (.03, .06, .09)] + [(.0715, y, .022) for y in (-.05, 0, .05)], 'x', 'nickel', .006)
        for p in group(bag): p.xf(M.Translation((s * .172, ry + .06, .50)) @ (M.Rotation(pi, 4, 'Z') if s < 0 else M()))
        rod([(s * .10, ry - .10, .62), (s * .10, ry + .20, .62)], .006, 'nickel', 7)
    if police:
        with at(node='fork'):
            lathe([(0, -.075), (.04, -.072), (.050, -.05), (.050, .02), (.04, .055), (.018, .07), (0, .072)], (.115, -.60, .64), 'y', 22, 'nickel'); [box(.115 + math.cos(a) * .032, -.674, .64 + math.sin(a) * .032, .007, .005, .024, 'dark', 0, rot=(0, -a + HP, 0)) for a in [2 * pi * i / 9 for i in range(9)]]
            for s in (1, -1): lathe([(0, .055), (.03, .05), (.044, .02), (.047, 0), (.045, -.008)], (s * .165, -.60, .845), 'y', 20, 'nickel'); lathe([(.043, -.004), (.02, -.014), (0, -.016)], (s * .165, -.60, .845), 'y', 18, 'siren_light'); rod([(s * .04, -.55, .80), (s * .12, -.56, .80), (s * .165, -.575, .815)], .008, 'nickel', 8, sm=2)
            fw = lambda u, v: ((u - .5) * lerp(.46, .40, v) * (1 if v < .8 else math.sqrt(max(.02, 1 - ((v - .8) / .2) ** 2 * .55))), -.60 + .16 * v - .10 * (1 - (2 * u - 1) ** 2) * .5, lerp(1.0, 1.42, v))
            with at(node='glass_front'): patch(fw, 'glass', 14, 10, (0, 9, 1.2))
            PAR['glass_front'] = 'fork'; PIV['glass_front'] = V((0, -.6, 1.)); rod([fw(0, i / 10) for i in range(11)] + [fw(i / 14, 1) for i in range(1, 14)] + [fw(1, 1 - i / 10) for i in range(11)] + [fw(1 - i / 14, 0) for i in range(1, 14)], .006, 'nickel', 8, closed=True); [rod([(s * .17, -.42, 1.01), fw(.5 + s * .37, .02), fw(.5 + s * .37, .5)], .006, 'nickel', 8) for s in (1, -1)]
        box(0, ry + .06, .765, .20, .24, .14, 'enamel', .02, 3); [box(0, ry + .06 - .121, .74 + i * .018, .14, .004, .007, 'dark', 0) for i in range(4)]; [bar((s * .08, ry + .05, .70), (s * .08, ry + .05, .745), .02, .02, 'enamel') for s in (1, -1)]; rod([(.08, ry + .17, .80), (.08, ry + .20, 1.35)], .0025, 'nickel', 6)
        plate_image('POLICE 7')
    else: plate_image('9-226'); rod([(-.12, .03, .63), (0, 0, 0)], .001, 'dark', 3).drop()
    return dict(tags=['motorcycle'] + (['police'] if police else []), note='Flathead 45 degree twin. Steering turns the fork node (wheel_f, lamp_l are its children).' + (' Siren, pursuit lamps, windscreen and radio.' if police else ''), views=[(-1.1, -1.3, .35), (1.2, 1.2, .5), (1., -.02, .08), (-1., .05, .10)], zoom=[(-1.2, -.3, .12, (-.05, -.03, .42), .42), (1.1, -.5, .5, (0, -.25, .85), .42)], hulls=4)
def motorcycle(): return moto()
def motorcycle_police(): return moto(True)
motorcycle.paint = (.115, .020, .013); motorcycle_police.paint = (.010, .013, .022)

# ---------------- farm ----------------
def strakewheel(h, R, w, spokes_n, st, lugs=0, dish=.05, band=False):
    x, y, z = h; lathe([(R - .010, -w / 2), (R, -w / 2 + .002), (R, w / 2 - .002), (R - .010, w / 2)], h, 'x', 40, st, closed=True, cap=.002); lathe([(R - .035, -.006), (R - .009, -.006), (R - .009, .006), (R - .035, .006)], h, 'x', 40, st, closed=True, cap=.001)
    for s, off in ((1, 0), (-1, .5)):
        for i in range(spokes_n // 2):
            t = 2 * pi * (i + off) / (spokes_n // 2)
            if i == 0: q = [bar((x + s * dish, y + math.cos(t) * .07, z + math.sin(t) * .07), (x + s * .012, y + math.cos(t) * (R - .02), z + math.sin(t) * (R - .02)), .034, .010, st, .003, up=(1, 0, 0)), *bolts([(x + s * .018, y + math.cos(t) * (R - .045), z + math.sin(t) * (R - .045))], (s, 0, 0), 'iron', .008, 0)]; o = 2 * pi / (spokes_n // 2)
            else: [k.dup(M.Translation((0, y, z)) @ M.Rotation(o * i, 4, 'X') @ M.Translation((0, -y, -z))) for k in q]
    lathe([(0, .11), (.05, .11), (.055, .10), (.055, .075), (.095, .070), (.10, .055), (.095, .04), (.065, .035), (.065, -.035), (.095, -.04), (.10, -.055), (.095, -.07), (.055, -.075), (.055, -.11), (0, -.11)], h, 'x', 24, st); cyl((x + .115, y, z), 'x', .028, .03, 'iron', 6); bolts([(x + .072, y + math.cos(t) * .080, z + math.sin(t) * .080) for t in [2 * pi * i / 8 for i in range(8)]], 'x', 'iron', .008, 0)
    if band: lathe([(R - .002, -.012), (R + .032, -.008), (R + .032, .008), (R - .002, .012)], h, 'x', 40, st, cap=.002)
    if lugs: # spade lugs, alternating sides
        L = .105
        for i in range(lugs):
            t = 2 * pi * i / lugs; s = 1 if i % 2 else -1
            if i < 2:
                xa = x + s * w * .25; f = lambda dx, dr, dt: (xa + dx, y + dt, z + R + dr); vs = [f(-.055, -.002, -.02), f(.055, -.002, -.02), f(.032, L, .0), f(-.032, L, .0), f(-.055, -.002, .045), f(.055, -.002, .045), f(.030, L, .012), f(-.030, L, .012)]; p = [raw(vs, [(0, 1, 2, 3), (7, 6, 5, 4), (0, 4, 5, 1), (1, 5, 6, 2), (2, 6, 7, 3), (3, 7, 4, 0)], 'lug'), *bolts([(xa + d, y + .075, z + R + .002) for d in (-.03, .03)], 'z', 'iron', .008, 0), box(xa, y + .055, z + R + .004, .11, .08, .008, 'lug', .003)]; mm = M.Translation((0, y, z)) @ M.Rotation(-t, 4, 'X') @ M.Translation((0, -y, -z)); [k.xf(mm) for k in p]
                if i == 0: E0 = (p, mm.inverted())
                else: E1 = (p, mm.inverted())
            else: src, iv = (E0, E1)[i % 2]; mm = M.Translation((0, y, z)) @ M.Rotation(-t, 4, 'X') @ M.Translation((0, -y, -z)); again_(src, mm @ iv)
def again_(ps, m):
    for p in ps: base = [(M(), p.node)] + [d for d in p.dups if d[0].is_identity or getattr(p, 'n0', None) is None][:p.__dict__.setdefault('n0', len(p.dups))]; p.dups += [(m @ a, n) for a, n in base]
def tractor():
    spec('paint', **{**SPEC['paint'], 'oil': .55, 'rust': .22, 'bump': .05, 'bs': 180, 'fade': .5, 'rough': .5})
    spec('wheel', **{**SPEC['enamel'], 'col': (.20, .022, .010), 'dust': .8, 'rust': .4, 'edge': (.12, .075, .05), 'hz': 1.5}); fy, ry, rf, rr_ = -1.02, .92, .36, .62; RR = rr_ + .10
    with at(node='wheel_fl'): strakewheel((.52, fy, rf), rf, .13, 10, 'wheel', band=True, dish=.04)
    PIV['wheel_fl'] = V((.52, fy, rf)); WHEELS.append(('wheel_fr', 'wheel_fl', V((-.52, fy, rf))))
    with at(node='wheel_rl'): strakewheel((.66, ry, RR), rr_, .26, 16, 'wheel', lugs=24, dish=.09)
    PIV['wheel_rl'] = V((.66, ry, RR)); WHEELS.append(('wheel_rr', 'wheel_rl', V((-.66, ry, RR))))
    # cast backbone: front bolster, engine, clutch housing, gearbox, axle trumpets
    sweep([(0, -1.02, .60), (0, -.70, .60)], [(-.132, -.10), (.132, -.10), (.132, .08), (-.132, .08)], 'paint', up=(0, 0, 1)); lathe([(0, -.44), (.030, -.44), (.034, -.36), (.052, -.1), (.055, 0), (.052, .1), (.034, .36), (.030, .44), (0, .44)], (0, fy, .40), 'x', 16, 'paint'); prism('y', [(-.16, .60), (.16, .60), (.07, .38), (-.07, .38)], fy - .06, fy + .06, 'paint', .015); [rod([(s * .44, fy, .30), (s * .44, fy, .50)], .028, 'paint', 12) for s in (1, -1)]; rod([(-.44, fy + .16, .47), (.44, fy + .16, .47)], .013, 'iron', 9); [bar((s * .44, fy, .49), (s * .44, fy + .17, .47), .03, .018, 'iron') for s in (1, -1)]
    [bar((s * .40, fy + .02, .37), (s * .06, -.15, .40), .035, .03, 'paint') for s in (1, -1)]
    box(0, -.42, .70, .30, .74, .36, 'paint', .022, 3); box(0, -.42, .485, .34, .76, .13, 'paint', .035, 4); box(0, -.42, .92, .29, .74, .085, 'paint', .016, 3); box(0, -.42, .985, .20, .70, .055, 'paint', .024, 4)
    bolts([(x, y, .963) for x in (-.125, .125) for y in [lerp(-.75, -.09, i / 6) for i in range(7)]], 'z', 'iron', .011); bolts([(s * .172, y, .535) for s in (1,) for y in [lerp(-.76, -.08, i / 8) for i in range(9)]], 'x', 'iron', .008); PARTS[-2].mir(); PARTS[-1].mir()
    for i in range(4): y = -.70 + i * .185; box(.165, y, .74, .035, .12, .16, 'paint', .014, 3); bolts([(.184, y + a, .74 + c) for a in (-.045, .045) for c in (-.06, .06)], 'x', 'iron', .007, 0); cyl((-.09, y, 1.01), 'z', .012, .06, 'white', 10); cyl((-.09, y, 1.05), 'z', .007, .03, 'brass', 8); rod([(-.09, y, 1.06), (-.14, y + .02, 1.05), (-.20, y * .8 - .08, .95), (-.215, -.36, .82)], .0055, 'rubber', 8, sm=3)
    # manifold with stack and air cleaner on the right, magneto, governor, carb
    for i in range(4): y = -.70 + i * .185; rod([(.14, y, .90), (.19, y, .91), (.205, y + .02, .93)], .028, 'rust', 12, sm=2)
    rod([(.205, -.74, .935), (.205, -.10, .935)], .036, 'rust', 14); rod([(.205, -.44, .93), (.205, -.44, 1.08), (.205, -.44, 1.78)], .031, 'rust', 16); lathe([(.031, 0), (.055, .02), (.060, .05), (.060, .36), (.055, .39), (.031, .41)], (.205, -.44, 1.22), 'z', 20, 'rust'); rod([(.205, -.44, 1.78), (.205, -.415, 1.83), (.205, -.36, 1.86)], .031, 'rust', 16, sm=3); EMPTY['exhaust'] = V((.205, -.34, 1.87)); lathe([(.0, 0), (.05, 0), (.055, .01), (.055, .10), (.03, .12), (.02, .20), (.02, .40)], (.24, -.16, .62), 'z', 18, 'castal'); lathe([(0, 0), (.075, 0), (.08, .01), (.08, .20), (.075, .21), (.03, .215), (.03, .28), (.05, .285), (.05, .31), (0, .32)], (-.27, .02, .95), 'z', 24, 'paint'); rod([(-.27, .02, .96), (-.27, -.02, .90), (-.20, -.10, .88), (.1, -.13, .90), (.22, -.14, .88)], .022, 'rubber', 12, sm=3)
    box(-.215, -.36, .74, .10, .17, .15, 'enamel', .02, 3); cyl((-.215, -.36, .835), 'z', .045, .05, 'dark', 18); cyl((-.20, -.58, .72), 'y', .045, .16, 'castal', 18); lathe([(0, -.05), (.12, -.05), (.125, -.04), (.115, 0), (.125, .04), (.12, .05), (0, .05)], (-.32, .12, .62), 'x', 28, 'iron'); rod([(-.16, .12, .62), (-.30, .12, .62)], .03, 'iron', 14)
    box(0, .16, .66, .34, .42, .40, 'paint', .035, 4); bolts([(x, -.045, z) for x in (-.13, .13) for z in (.52, .66, .80)], '-y', 'iron', .010); box(0, .66, .72, .40, .62, .42, 'paint', .045, 4); lathe([(.10, -.55), (.095, -.54), (.105, -.42), (.15, -.26), (.19, -.20), (.19, .20), (.15, .26), (.105, .42), (.095, .54), (.10, .55)], (0, ry, RR), 'x', 28, 'paint'); bolts([(s * .235, ry + math.cos(t) * .165, RR + math.sin(t) * .165) for s in (1,) for t in [2 * pi * i / 10 for i in range(10)]], 'x', 'iron', .010); PARTS[-1].mir(); PARTS[-2].mir(); box(0, .62, .942, .26, .40, .03, 'paint', .010); bolts([(x, y, .955) for x in (-.105, .105) for y in (.46, .62, .78)], 'z', 'iron', .009)
    # flanges, cast lettering, hoses and the fuel line
    for y in (-.045, .372): prism('y', rr(-.205, .205, .44, .895, .05, 8), y - .011, y + .011, 'paint', .003); bolts([(x, y - .012, z) for x in (-.187, .187) for z in (.50, .60, .70, .80)], '-y', 'iron', .009, 0)
    for z in (.56, .66, .76): box(.172, .165, z, .014, .36, .016, 'paint', .005, 2).mir()
    for txt, y, z, sz in (('CONCHO  MFG', -.42, .612, .045), ('22 - 36', .165, .71, .055), ('C 1147', .66, .80, .045)):
        x = .150 if y < 0 else (.170 if y < .4 else .200); me = lettering(txt, sz, .008); me.transform(M(((0, 0, 1, x), (1, 0, 0, y), (0, 1, 0, z), (0, 0, 0, 1)))); me.materials.clear(); me.materials.append(mat('paint')); p = Part(me); p.uv = .7; me2 = me.copy(); me2.transform(M(((-1, 0, 0, 0), (0, -1, 0, 2 * y), (0, 0, 1, 0), (0, 0, 0, 1)))); q = Part(me2); q.uv = .7
    rod([(0, -.955, 1.13), (0, -.88, 1.13), (0, -.82, 1.06), (0, -.76, 1.0)], .030, 'rubber', 14, sm=4); [lathe([(.031, -.008), (.034, -.006), (.034, .006), (.031, .008)], c, a, 18, 'steel') for c, a in (((0, -.935, 1.13), 'y'), ((0, -.775, 1.015), (0, .7, -.7)))]; rod([(-.17, -.955, .70), (-.17, -.85, .70), (-.16, -.79, .66)], .026, 'rubber', 14, sm=4)
    rod([(.12, -.02, 1.055), (.16, -.04, .98), (.21, -.10, .86), (.235, -.15, .80)], .005, 'brass', 8, sm=3); cyl((.12, -.02, 1.05), 'z', .014, .03, 'brass', 6); rod([(.17, .10, .84), (.20, -.02, .82), (.235, -.12, .74)], .005, 'steel', 8); cyl((-.17, -.10, .60), (-1, 0, .6), .022, .10, 'paint', 16); cyl((-.215, -.10, .625), (-1, 0, .6), .030, .012, 'brass', 18); [rod([(-.21, -.10, .625), (-.26, -.10, .60)], .004, 'iron', 6)]
    # radiator with cast tanks, bonnet and long fuel tank
    o = lambda W, z0, z1, r_: rr(-W, W, z0, z1, r_, 8); prism('y', o(.245, .62, 1.20, .03), -1.07, -.96, 'paint', .008, holes=(o(.195, .74, 1.06, .015),)); box(0, -1.02, 1.215, .50, .14, .09, 'paint', .030, 4); box(0, -1.02, .665, .50, .14, .10, 'paint', .020, 3); box(0, -1.005, .90, .39, .012, .32, 'dark', 0); f0 = box(0, -1.03, .745, .39, .028, .0012, 'core', 0); [f0.move(0, 0, i * .0046) for i in range(1, 69)]; f1 = box(-.19, -1.03, .90, .003, .03, .32, 'core', 0); [f1.move(i * .0135, 0, 0) for i in range(1, 29)]; lathe([(.04, 0), (.045, .01), (.045, .025), (.03, .035), (0, .038)], (0, -1.02, 1.255), 'z', 20, 'iron'); [cyl((s * .215, -1.075, z), 'y', .010, .015, 'iron', 6) for s in (1, -1) for z in (.68, .80, .92, 1.04, 1.16)]
    picture('decal:trac', 560, 110, lambda d, F, w, h, K: text(d, F, 'CONCHO', 280, 58, 92, (236, 222, 180, 255), 'slab', K=K, sp=16)); flatsign('decal:trac', (0, -1.0912, 1.213), .36, .071, '-y'); cyl((0, -.90, .84), 'y', .035, .10, 'iron', 14)
    for k in range(4): 
        p = box(0, -.93, .97, .055, .008, .20, 'steel', .003, rot=(0, 0, .5)); p.xf(M.Translation((0, 0, .84)) @ M.Rotation(k * HP + .3, 4, 'Y') @ M.Translation((0, 0, -.84)))
    prof = lambda W, z0, z1: full(sup(W, z0, z1, 3.2, 16)); grid([[(x, y, z) for x, z in prof(.225, 1.06, 1.275)] for y in [lerp(-.955, -.52, i / 6) for i in range(7)]], 'paint', ref=(0, -.7, .9), thick=.004, inner='inner'); q = prof(.225, 1.07, 1.285); ys = [-.515, -.505] + [lerp(-.48, .22, i / 10) for i in range(11)] + [.245, .255]; sc = lambda i: (.90 if i in (0, len(ys) - 1) else .975 if i in (1, len(ys) - 2) else 1.); ring = q + [(x, 2 * 1.075 - z if 0 else 1.05) for x, z in [(-.20, 0), (.20, 0)]]
    grid([[(x * sc(i), y, 1.15 + (z - 1.15) * sc(i)) for x, z in ring] for i, y in enumerate(ys)], 'paint', wrap=True, cap=True, ref=(0, -.13, 1.15))
    for y in (-.36, .10): rod([(x * 1.004, y, 1.15 + (z - 1.15) * 1.012) for x, z in q], .006, 'iron', 7)
    lathe([(.05, 0), (.055, .008), (.055, .03), (.03, .04), (0, .042)], (0, -.10, 1.278), 'z', 20, 'iron'); lathe([(.035, 0), (.038, .02), (0, .03)], (0, .15, 1.27), 'z', 18, 'iron'); [patch(lambda u, v, s=s: (s * (.2262 if 1 else 0) * max(0, 1 - ((lerp(1.10, 1.185, v) - 1.07) / .215) ** 3.2) ** (1 / 3.2) + s * .001, yy(u, -.42, .14, s), lerp(1.10, 1.185, v)), 'decal:trac', 12, 6, (0, -.1, 1.1)) for s in (1, -1)]
    # driver's station: wheel, pressed pan seat on a leaf, levers, fenders, drawbar, toolbox
    steering(0, .52, 1.33, .215, -.0 + .62, 'iron', 4, base=.60); rod([(0, .30, 1.02), (0, .2, .95)], .02, 'iron', 10)
    rows = []
    for i in range(21):
        a = lerp(0, 1, i / 20); rows.append([(math.cos(t) * a * .225 * (1 + .12 * math.cos(t) ** 2), 1.13 + math.sin(t) * a * .19 + .02 * a, 1.075 + .085 * a ** 2.2 * (1.25 + math.sin(t) * .95) - .035 * a * abs(math.cos(t)) ** 2 * (1 - a) - .0 ) for t in [2 * pi * j / 48 for j in range(48)]])
    pan = grid(rows, 'paint_in', wrap=True, ref=(0, 1.13, .5), thick=.004); cut(pan, [cyl((x, y, 1.1), 'z', .013, .3, 'paint_in', 10) for x in (-.10, -.05, 0, .05, .10) for y in (1.08, 1.14, 1.20) if abs(x) + abs(y - 1.14) < .14]); sweep([(0, .84, .92), (0, 1.05, .90), (0, 1.22, .95), (0, 1.24, 1.02), (0, 1.13, 1.062)], [(-.032, -.006), (.032, -.006), (.032, .006), (-.032, .006)], 'iron', up=None); EMPTY['seat_0'] = V((0, 1.10, 1.10)); box(0, .98, .63, .62, .44, .02, 'steel', .006) 
    for x, y, zt_, l in ((.09, .58, 1.18, .16), (-.17, .72, 1.12, -.10)): rod([(x, y, .93), (x * 1.05, y + l * .3, 1.02), (x * 1.1, y + l, zt_)], .010, 'iron', 9, sm=2); lathe([(0, -.018), (.016, -.01), (.018, .006), (0, .018)], (x * 1.1, y + l, zt_), 'z', 14, 'rubber')
    for s in (1, -1): box(s * .24, .52, .60, .08, .11, .012, 'iron', .004, rot=(.4, 0, 0)); rod([(s * .24, .54, .59), (s * .20, .62, .56)], .010, 'iron', 8)
    fender('paint', [(ry - math.sin(a) * (RR + .06), RR + math.cos(a) * (RR + .06)) for a in [lerp(1.25, -1.15, i / 12) for i in range(13)]], .47, .82, crown=.012, lip=.035, lipi=.005, nx=9, inner='paint', bead=True); prism('x', [(ry - math.sin(a) * (RR + .055), RR + math.cos(a) * (RR + .055)) for a in [lerp(1.25, -1.15, i / 24) for i in range(25)]] + [(ry + .30, RR + .05), (ry - .30, RR + .05)], .466, .472, 'paint').mir(); rivets([(.475, ry - math.sin(a) * (RR + .02), RR + math.cos(a) * (RR + .02)) for a in [lerp(1.2, -1.1, i / 14) for i in range(15)]], 'x', 'paint', .009); PARTS[-1].mir()
    [bar((s * .20, 1.0, .50), (s * .10, 1.52, .46), .06, .022, 'iron') for s in (1, -1)]; bar((-.34, 1.50, .46), (.34, 1.50, .46), .075, .024, 'iron'); bolts([(x, 1.50, .472) for x in (-.27, -.18, -.09, 0, .09, .18, .27)], 'z', 'iron', .012); box(-.30, .36, .86, .14, .30, .12, 'paint_in', .01); box(-.30, .36, .925, .15, .31, .012, 'paint_in', .004); EMPTY['hitch'] = V((0, 1.52, .47))
    rod([(0, -1.10, .52), (0, -1.16, .52), (.0, -1.17, .40), (.06, -1.17, .40), (.13, -1.17, .40)], .012, 'iron', 10, sm=1)
    return dict(tags=['tractor', 'farm'], note='Standard-tread kerosene tractor on steel. hitch = drawbar pin.', zoom=[(-1.2, -.5, .35, (-.1, -.35, .95), .45), (.8, 1.1, .8, (0, .7, 1.), .45)], hulls=5)
tractor.paint = (.075, .085, .080)
def woodwheel(h, R, n=14, st='gear'):
    x, y, z = h; lathe([(R - .010, -.024), (R, -.022), (R, .022), (R - .010, .024)], h, 'x', 44, 'iron', closed=True, cap=.002); fl = 7
    vs = [[(x + X * 1., y + math.cos(t) * q, z + math.sin(t) * q) for q, X in ((R - .062, -.021), (R - .066, -.012), (R - .066, .012), (R - .062, .021), (R - .010, .022), (R - .010, -.022))] for t in [lerp(.004, 2 * pi / fl - .004, i / 10) for i in range(11)]]; f = grid(vs, st, wrap=True, cap=True); [f.dup(M.Translation((0, y, z)) @ M.Rotation(2 * pi * i / fl, 4, 'X') @ M.Translation((0, -y, -z))) for i in range(1, fl)]
    p = sweep([(x + .018 * (1 - k), y + lerp(.08, R - .058, k), z) for k in [i / 10 for i in range(11)]], lambda t: [(math.cos(a) * lerp(.021, .014, min(1, t * 2.5)) * (1. if t > .12 else 1.), math.sin(a) * lerp(.026, .017, min(1, t * 2.5))) for a in [2 * pi * j / 12 for j in range(12)]], st); [p.dup(M.Translation((0, y, z)) @ M.Rotation(2 * pi * i / n, 4, 'X') @ M.Translation((0, -y, -z))) for i in range(1, n)]
    lathe([(0, -.15), (.055, -.15), (.062, -.13), (.075, -.06), (.095, -.035), (.095, .035), (.075, .06), (.062, .13), (.052, .16), (0, .16)], h, 'x', 24, st); [lathe([(q, a - .012), (q + .005, a - .010), (q + .005, a + .010), (q, a + .012)], h, 'x', 24, 'iron', cap=.001) for a, q in ((-.135, .058), (.135, .058), (-.058, .078), (.058, .078))]; lathe([(.04, .16), (.042, .19), (.036, .20), (0, .20)], h, 'x', 6, 'iron')
    bolts([(x + .023, y + math.cos(t) * (R - .035), z + math.sin(t) * (R - .035)) for t in [2 * pi * (i + .5) / fl + s for i in range(fl) for s in (-.06, .06)]], 'x', 'iron', .006, 0)
def wagon():
    fy, ry, rf, rb, T = -1.02, .98, .56, .66, .76; h0, h1 = (T, fy, rf), (T, ry, rb)
    with at(node='wheel_fl'): woodwheel(h0, rf, 12)
    with at(node='wheel_rl'): woodwheel(h1, rb, 14)
    PIV['wheel_fl'], PIV['wheel_rl'] = V(h0), V(h1); WHEELS.extend([('wheel_fr', 'wheel_fl', V((-T, fy, rf))), ('wheel_rr', 'wheel_rl', V((-T, ry, rb)))])
    for y, r in ((fy, rf), (ry, rb)): box(0, y, r + .01, 1.22, .10, .12, 'gear', .010); cyl((.68, y, r), 'x', .036, .16, 'iron', 16); PARTS[-1].mir(); box(0, y, .80 if y < 0 else .82, 1.16, .10, .10, 'gear', .010); [box(s * .50, y, .80, .05, .115, .32, 'iron', .004) for s in (1, -1)]; bolts([(s * .50, y - .062, z) for s in (1, -1) for z in (.70, .88)], '-y', 'iron', .010)
    lathe([(.0, -.012), (.17, -.010), (.17, .010), (0, .012)], (0, fy, .735), 'z', 26, 'iron'); bar((0, fy, .60), (0, 1.35, .64), .085, .065, 'gear', .008); [bar((s * .05, fy + .75, .61), (s * .46, ry, .72), .05, .05, 'gear', .008) for s in (1, -1)]; [box(s * .30, 0, .885, .07, 3.0, .07, 'gear', .008) for s in (1, -1)]
    # box: tongue-and-groove floor, two-tier sides, cleats, rub irons
    z, L0, L1, W = .925, -1.60, 1.60, .53
    for i in range(8): w = 2 * W / 8; box(-W + w * (i + .5), 0, z + .012, w - .004, L1 - L0, .024, 'wood_bed', .003)
    for s in (1, -1):
        for z0, hh in ((z + .025, .34), (z + .375, .25)): box(s * (W + .012), 0, z0 + hh / 2, .024, L1 - L0, hh - .006, 'wbox', .004)
        for y in (-1.45, -.72, 0, .72, 1.45): box(s * (W + .036), y, z + .31, .026, .06, .66, 'wbox', .005); bolts([(s * (W + .050), y, zz) for zz in (z + .09, z + .28, z + .44, z + .58)], (s, 0, 0), 'iron', .009); 
        bar((s * (W + .012), L0, z + .632), (s * (W + .012), L1, z + .632), .034, .008, 'iron', .002); box(s * (W + .03), fy + .0, z + .20, .012, .50, .16, 'iron', .003)
    for y, nd in ((L0 + .03, 'body'), (L1 - .03, 'trunk')):
        with at(node=nd): [box(0, y, z0 + hh / 2, 2 * W - .008, .024, hh - .006, 'wbox_x', .004) for z0, hh in ((z + .025, .34), (z + .375, .25))]; e = .022 if y > 0 else -.022; [box(x, y + e, z + .32, .06, .022, .60, 'wbox_x', .004) for x in (-.36, .36)]; bolts([(x, y + e * 1.55, zz) for x in (-.36, .36) for zz in (z + .10, z + .28, z + .45, z + .58)], (0, 1 if y > 0 else -1, 0), 'iron', .008)
    PIV['trunk'] = V((0, L1 - .03, z + .025)); [rod([(s * (W + .05), L1 - .10, z + .50), (s * (W + .05), L1 + .02, z + .52), (0, L1 + .03, z + .52)], .007, 'iron', 7) for s in (1, -1)]
    picture('decal:wag', 900, 170, lambda d, F, w, h, K: text(d, F, 'TRINITY', 450, 86, 128, (212, 168, 74, 255), 'slab', K=K, sp=30, outline=((70, 16, 10, 255), 3), shadow=((20, 16, 12, 255), 7)), wear=.42); [flatsign('decal:wag', (s * (W + .0248), -.36, z + .195), .60, .20, 'x' if s > 0 else '-x') for s in (1, -1)]; [flatsign('decal:wag', (s * (W + .0248), .36, z + .195), .60, .20, 'x' if s > 0 else '-x') for s in ()]
    # spring seat, brake, tongue, doubletree, chains, load
    zs = z + .86
    for s in (1, -1):
        for k, dz in ((1, 0), (-1, 0)): sweep([(s * .46, -1.05 + d, zs - .10 + k * .055 * (1 - (d / .30) ** 2)) for d in [lerp(-.30, .30, i / 14) for i in range(15)]], [(-.022, -.004), (.022, -.004), (.022, .004), (-.022, .004)], 'iron', up=(0, 0, 1))
        bar((s * .46, -1.05, zs - .16), (s * (W + .012), -1.05, z + .64), .05, .012, 'iron'); box(s * .49, -1.02, zs + .11, .022, .42, .16, 'gear', .008); box(s * .46, -1.05, z + .66, .05, .30, .03, 'gear', .004)
    box(0, -1.05, zs - .01, 1.0, .40, .028, 'wood_x', .006); box(0, -.85, zs + .16, 1.0, .024, .19, 'wood_x', .006, rot=(-.15, 0, 0)); EMPTY['seat_0'] = V((.24, -1.05, zs + .01)); EMPTY['seat_1'] = V((-.24, -1.05, zs + .01)); cushion(.05, -1.05, zs + .03, .80, .36, .05, 'blanket', .02)
    rod([(-.60, -.62, .72), (-.66, -.66, 1.2), (-.66, -.80, 1.86)], .012, 'iron', 9, sm=1); bar((-.72, ry - .74, .70), (.72, ry - .74, .70), .06, .06, 'gear'); [box(s * T, ry - .705, .70, .06, .035, .20, 'wood_z', .008) for s in (1, -1)]; rod([(-.60, -.62, .72), (-.50, ry - .74, .70)], .010, 'iron', 8)
    with at(node='tongue'):
        bar((0, fy, .60), (0, -4.35, .74), .075, .085, 'gear', .012); bar((0, -4.20, .74), (0, -4.42, .745), .085, .10, 'iron', .010); bar((-.60, -1.78, .715), (.60, -1.78, .715), .055, .075, 'gear', .012)
        for s in (1, -1): rod([(s * .56, -1.78, .70), (s * .56, -1.88, .70)], .010, 'iron', 8); rod([(s * .16, -1.93, .70), (s * .35, -1.90, .70), (s * .56, -1.89, .70), (s * .77, -1.90, .70), (s * .96, -1.93, .70)], lambda t: .017 + .014 * math.sin(pi * t), 'gear', 12, sm=3); [rod([(s * x, -1.92, .70), (s * x, -1.98, .70), (s * x + .02, -2.0, .68)], .007, 'iron', 7) for x in (.17, .95)]
    with at(node='chains'): # trace chains hanging from the singletrees: a part of their own, hidden while a team stands before the wagon
        for s in (1, -1):
            for x in (.17, .95):
                lk = None


                for i in range(12):
                    c = V((s * x, -2.0 - i * .008, .67 - i * .030)); mm = M.Translation(c) @ M.Rotation(HP * (i % 2), 4, 'Z')
                    if i == 0: lk = rod([(math.cos(t) * .010, 0, math.sin(t) * .021) for t in [2 * pi * j / 14 for j in range(14)]], .0038, 'iron', 6, closed=True); lk.xf(mm); iv = mm.inverted()
                    else: lk.dup(mm @ iv)
    PIV['tongue'] = PIV['chains'] = V((0, fy, .60)); EMPTY['hitch_l'] = V((.56, -2.0, .70)); EMPTY['hitch_r'] = V((-.56, -2.0, .70))
    for i, (x, y, r, zz) in enumerate(((.22, -.30, .1, 0), (-.25, -.25, -.2, 0), (0, -.28, .7, .17), (.27, .42, .15, 0))): sack(x, y, z + .12 + zz, r, .70, .42, .20)
    from trucks2 import crate, barrel; crate(-.24, .55, z + .03, .56, .40, .32, .06); barrel(.18, 1.22, z + .03, .24, .74); rod([(-.35 + math.cos(t) * .13, 1.20 + math.sin(t) * .13, z + .05 + .022 * t / (2 * pi)) for t in [i * pi / 14 for i in range(28 * 4)]], .011, 'rope', 7)
    return dict(tags=['wagon', 'horse', 'farm'], note='Two-horse farm wagon; tongue node swings, chains = its loose trace chains, hidden under a team, hitch_l / hitch_r mark the singletrees. trunk = tailboard.', views=[(-1.1, -1.3, .5), (1.2, 1.3, .7), (1., -.02, .10), (-.9, .5, .3)], zoom=[(1.3, -.3, .4, (.4, -.6, .95), .42)], hulls=5)
wagon.paint = (.030, .075, .045)
spec('carved', col=(.0085, .0082, .008), rough=.30, var=.2, dust=.42, edge=(.06, .035, .018), ea=.5); spec('walnut', kind='wood', col=(.085, .038, .017), rough=.28, grain='y', dust=.05, bump=.05, var=.2); spec('velvet', col=(.028, .008, .020), rough=1., var=.2, dust=.1); spec('frost', col=(.62, .64, .62), rough=.75, var=.05, dust=.2); spec('red_line', col=(.28, .02, .012), rough=.3, var=.1, dust=.4); spec('blanket', col=(.085, .095, .12), rough=1., var=.25, dust=.25, bump=.4, bs=220)
spec('pipe', col=(.44, .36, .26), rough=.30, metal=1., var=.35, vs=9, dust=.3, rust=.25); spec('lug', col=(.20, .18, .165), rough=.5, metal=.6, var=.3, dust=.9, hz=2.2, rust=.6, bump=.3); spec('gear', col=(.15, .022, .012), rough=.75, var=.4, dust=.6, hz=1.4, chip=1.5, edge=(.20, .15, .10), ea=.9, bump=.2, bs=120); spec('wbox', kind='wood', col=(.045, .105, .062), rough=.8, grain='y', dust=.45, hz=1.4, chip=1.5, edge=(.24, .19, .14), ea=1., bump=.3); spec('wbox_x', kind='wood', col=(.045, .105, .062), rough=.8, grain='x', dust=.45, hz=1.4, chip=1.5, edge=(.24, .19, .14), ea=1., bump=.3)
hearse.dirt = .28; ambulance.dirt = .4; motorcycle_police.dirt = .5; motorcycle.dirt = .8
tractor.dirt = 1.45; wagon.dirt = 1.2
ALL = dict(hearse=hearse, ambulance=ambulance, motorcycle=motorcycle, motorcycle_police=motorcycle_police, tractor=tractor, wagon=wagon)
