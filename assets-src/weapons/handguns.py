"""Revolver (.38 double action, 5 inch) and .45 service automatic. tools/blender.sh assets-src/weapons/handguns.py [names]"""
import sys, math, os
sys.path.insert(0, os.path.dirname(__file__))
from wkit import *

def revolver():
    # .38 double action, 5 inch. Bore axis z=0, recoil face f=0, cylinder axis 11.6 mm lower.
    start((0, -36, -52)); ZONES[:] = [(0, 170, 0, 22, .5), (0, -36, -8, 16, .5), (0, 15, -60, 24, .3), (0, 20, 14, 30, .2)]
    S = blued(); W = checkwood(); B = bright(); D = dark(); BR = brass(); cz = -11.6
    CH = mat('casehard', (.23, .21, .18), (.09, .11, .16), rough=.33, metal=1., var=110, contrast=(.42, .58), wear='#b5ada0', wear_amt=.4, scratch=.3, dust=.03, smudge=.1)
    back = cr([(-19, 1.5), (-27, -3), (-33.5, -10), (-35.5, -18), (-35, -27), (-37, -38), (-43, -54), (-51, -71), (-58, -86), (-61, -96)], 5)
    front = cr([(-32, -98), (-28, -86), (-22, -70), (-16.5, -56), (-14, -47), (-13, -40)], 5)
    top = cr([(45.5, 7), (45, 11), (41, 13), (30, 13.6), (8, 13.9), (-5, 13.6), (-11, 11.5), (-15, 6), (-19, 1.5)], 4)
    out = top + back[1:] + [(-59, -98.6)] + front + cr([(-13, -40), (-6, -37), (8, -36.5), (24, -36.4), (38, -35.6), (44, -31), (46, -24)], 4)[1:]
    main = plate(out, 14.6, S, bevel=1.4, seg=4); cut(main, box((0, 20.9, -8.4), (60, 41.8, 30.6), D, keep=False))
    shield = lathe(cr([(-13, 7), (-10.5, 12.5), (-6, 16.8), (-2, 18.6), (0, 18.7)], 4), S, (0, 0, cz), n=72)
    swell = loft([(-31, -15, 5.5, 5), (-26, -16, 7.6, 10), (-16, -19, 9, 15), (-6, -23, 9.7, 15), (0, -24, 8, 13)], S, fine=4)
    yoke = loft([(41.8, -13, 7.3, 21, 0, 3), (47, -13, 7.3, 20.6, 0, 2.8), (49.5, -12.8, 6.6, 18, 0, 2.5), (50.4, -12.6, 5.4, 15, 0, 2.3)], S, fine=3)
    boss = lathe([(41.8, 9.2), (48.5, 9.2), (50.5, 8.6)], S)
    grd = cr([(-13.5, -41), (-14.6, -49), (-11, -57.5), (-2, -63.4), (9, -65.2), (20, -63), (29, -56), (34.4, -46), (37.6, -36)], 6)
    guard = sweep([(0, a, b) for a, b in grd], 1.7, S, n=16)
    v = guard.data.vertices
    for q in v: q.co.x *= 2.35                                                     # flattened strap, wider than thick
    fr = fuse([main, shield, swell, yoke, boss, guard], .34, 3, 52000)
    cut(fr, box((0, 20.9, -8.4), (60, 41.6, 30.4), D, keep=False), box((0, -17, 9), (6.6, 22, 24), D, keep=False), box((0, 8, 14.4), (3, 60, 2.2), D, keep=False), cyl(-8, 1, 1.5, D, keep=False), box((0, 9, -37), (6.6, 22, 9), D, keep=False))
    # barrel: forged round with a flat-topped sight rib and a half-moon blade
    lathe([(47, 8.7), (50, 8.7), (51, 8.4)] + [(52 + i * 11.6, 8.4 - i * .13) for i in range(11)] + [(168.6, 7), (169.8, 6.3), (170.1, 5.4), (169.6, 4.7), (166, 4.45), (150, 4.4), (150, 0)], S, n=72, sharp=30)
    for i in range(6): a = i * PI / 3; box((math.cos(a) * 4.35, 160, math.sin(a) * 4.35), (.5, 16, .5), S, small=True, uvw=.6) if 0 else None
    plate([(143, 6.6), (147, 8.2)] + arc(154, 7.2, 8.6, 2.75, .2, 14) + [(163.4, 6.6)], 2.4, S, bevel=.35, seg=3)
    loft([(47, 7.6, 3.4, 1.6, 0, 3), (60, 7.6, 3, 1.4, 0, 3), (143, 6.9, 2.4, 1.2, 0, 3), (150, 6.4, 1.6, 1, 0, 3)], S, fine=2)
    cyl(50, 97, 2.7, B, (0, 0, cz), n=32); lathe(cr([(87, 2.7), (88.6, 3.7), (90, 3.9)], 3) + [(98, 3.9), (99.2, 3), (99.4, 0)], B, (0, 0, cz), n=40)
    for i in range(20): a = i * PI / 10; box((math.cos(a) * 3.85, 93.6, cz + math.sin(a) * 3.85), (.45, 6.4, .45), B, small=True)
    lug = loft([(98.8, -9.6, 3.6, 6.2, 0, 3), (106, -9, 3.5, 6, 0, 3), (113, -7.4, 2.8, 4, 0, 2.6), (118, -5.8, 1.6, 1.6)], S, fine=4)
    # cylinder: flutes, chambers, stop notches, case heads and ratchet
    c = lathe([(.6, 15.6), (1.2, 17.3), (2.2, 18.35), (39.4, 18.35), (40.7, 17.2), (40.9, 16)], S, (0, 0, cz), n=120, node='cylinder', sharp=35); F = []
    for i in range(6):
        a = PI / 6 + i * PI / 3 + PI / 2; q = (math.cos(a) * 20.9, 0, cz + math.sin(a) * 20.9); F.append(lathe([(15.4, 0), (15.9, 1.9), (17.4, 3.5), (19.6, 4.6), (22, 4.9), (60, 4.9)], D, q, n=40, keep=False))
        b = a - .24; F.append(box((0, 0, 0), (3.2, 5.6, 2.4), D, keep=False)); o = F[-1]; o.data.transform(Matrix.Translation(Vector(P(math.cos(b) * 18.4, 7.4, cz + math.sin(b) * 18.4))) @ Matrix.Rotation(-(b - PI / 2), 4, 'Y') @ Matrix.Translation(-Vector(P(0, 0, 0))))
    for i in range(6): a = i * PI / 3 + PI / 2; F.append(cyl(25, 60, 4.75, D, (math.cos(a) * 11.6, 0, cz + math.sin(a) * 11.6), n=32, keep=False))
    cut(c, *F); c['bevel'] = .25; c['seg'] = 2
    for i in range(6):
        a = i * PI / 3 + PI / 2; o = (math.cos(a) * 11.6, 0, cz + math.sin(a) * 11.6); lathe([(.9, 5.5), (-.5, 5.5), (-.75, 5.2), (-.75, 2.4), (-.55, 2.3), (-.55, 2.2), (-.7, 2.1), (-.7, 0)], BR, o, n=40, node='cylinder', small=True)
        lathe([(25.5, 4.55), (31, 4.5), (35, 3.9), (38.5, 2.6), (39.4, 1.4), (39.4, 0)], mat('lead', (.2, .2, .205), (.13, .13, .135), rough=.5, metal=1., scratch=.4, dust=.05), o, n=32, node='cylinder', small=True)
        t = i * PI / 3; box((math.cos(t) * 4.6, -.3, cz + math.sin(t) * 4.6), (2.2, 1.8, 2.2), S, node='cylinder', small=True, bevel=.2)
    lathe([(-1.4, 0), (-1.4, 2.2), (-.6, 3.6), (1, 4)], B, (0, 0, cz), n=32, node='cylinder')
    # hammer with a checkered spur, trigger with a grooved face
    hm = plate(cr([(-7.5, 4), (-7.4, 9.5), (-9.4, 12.6), (-14, 12.4), (-19, 11.4), (-25, 13.6), (-31, 17.2), (-34, 18.2), (-34.6, 16.6), (-31, 12.4), (-26.4, 8), (-22.6, 3), (-20, -5), (-11, -7), (-8, -2)], 5, True), 6.2, CH, bevel=.9, node='hammer', seg=4)
    sp = loft([(-24, 13.6, 2.6, .9, 0, 3), (-28, 15.9, 4.3, 1, -.4, 3), (-32, 18, 4.6, 1, -.4, 3), (-34.6, 18.4, 3.8, .7, 0, 3)], CH, node='hammer', fine=3)
    for i in range(8): f = -26.6 - i * .95; box((0, f, 16.1 + (-26.6 - f) * .42), (7.6, .5, .7), CH, rot=-.45, node='hammer', small=True, bevel=.15, seg=1)
    for o in [hm, sp] + [ob(n) for n in PARTS[PARTS.index(sp.name) + 1:]]: rotmm(o, (0, -15, -4), 'x', -.26)
    tg = plate(cr([(13.6, -34), (15.4, -40), (15.6, -46), (17, -51.5), (19.6, -56), (18.2, -57.6), (14, -54.6), (10.6, -49), (8.6, -42), (6, -34)], 5, True), 6.4, CH, bevel=1.7, seg=5, node='trigger')
    for x in (-1.8, -.6, .6, 1.8): sweep([(x, a + .1, b) for a, b in cr([(15.3, -40), (15.7, -46), (17, -51)], 5)], .26, CH, n=6, node='trigger', small=True)
    # walnut service grips, cut checkering inside a plain border
    for s in (1, -1):
        reg = cr([(-22, -15.5), (-29, -20), (-31.6, -28), (-33.4, -40), (-39.4, -55), (-47.4, -72), (-55, -88), (-57.4, -95)], 5) + [(-57.4, -97), (-55, -98.2), (-37, -98.2), (-34.6, -96.5)] + cr([(-34.6, -96.5), (-30.6, -84), (-25, -69), (-19.4, -55), (-16.6, -45), (-16.4, -34), (-18, -22)], 5)
        g = plate(reg, 9.6, W, x=s * 10.2, bevel=5.2, seg=8); g = fuse([g], .45, 6, 11000)
        c0 = [sum(p[i] for p in reg) / len(reg) for i in (0, 1)]; ins = []
        for a, b in reg: d = math.hypot(a - c0[0], b - c0[1]); ins.append((a + (c0[0] - a) / max(9, abs(c0[0] - a) + abs(c0[1] - b) * .16) * 3.6, b + (c0[1] - b) / d * 4))
        ins = [p for p in ins if p[1] < -33]
        ck = checker(g, [p for p in ins if math.hypot(p[0] + 41, p[1] + 66) > 0], s, W, 1.45, .5, seed=s + 2)
        md = lathe([(0, 6.2), (s * .5, 6.2), (s * .9, 5.6), (s * 1.1, 4.6), (s * .8, 4.3), (s * 1.5, 0)], nickel(), (s * 14.3, -25.6, -27), 'x', 48, small=True); plate([(-25.6 + math.cos(PI / 2 + i * PI / 5) * (3.6 if i % 2 == 0 else 1.5), -27 + math.sin(PI / 2 + i * PI / 5) * (3.6 if i % 2 == 0 else 1.5)) for i in range(10)], .8, nickel(), x=s * 15.6, bevel=.15, seg=1, small=True)
        lathe([(-1, 4.6), (s * .5, 4.6), (s * .6, 3.4)], BR, (s * 14.5, -39, -62), 'x', 40, small=True); screw(s * 14.7, -39, -62, 3.3, S, s)
    for f, z, r in ((-20, -8.6, 2.5), (3, -30.5, 2.6), (37, -31, 2.4), (27.5, -32.6, 0)):
        h = hit(bvh([fr]), -60, f, z, (1, 0, 0))
        if r and h: screw(h[0].x - .1, f, z, r, S, -1)
    st = kitstamp()
    seam([(-9, a, b) for a, b in cr([(-14, 7), (-21, -.5), (-29, -7), (-31.5, -16), (-24, -22), (-19, -30), (-10, -33.6), (8, -33.4), (22, -33.2), (30, -29.6)], 8)], fr, (1, 0, 0), D, .13)
    stamp('.38 SPECIAL CTG', (9, 95, .4), 3.4, st, [ob(n) for n in PARTS if not ob(n)['node']][1:6], d=(-1, 0, 0)); stamp('BRAZOS ARMS CO.', (-9, 95, .4), 3.4, st, [ob(n) for n in PARTS if not ob(n)['node']][1:6], d=(1, 0, 0)); stamp('FORT WORTH, TEXAS.', (-9, 95, -3.4), 2.1, st, [ob(n) for n in PARTS if not ob(n)['node']][1:6], d=(1, 0, 0))
    lt = plate(cr([(-8.6, -12.4), (-9, -19), (-13, -21.6), (-19, -21), (-19.4, -15.4), (-14, -12)], 4, True), 3.6, S, x=10.4, bevel=1.1, seg=4)       # thumb latch
    checker(lt, [(-10, -13.6), (-10.2, -19), (-13, -20.4), (-17.8, -19.8), (-18, -16.2), (-14, -13.4)], 1, S, 1., .3)
    r = sweep(arc3(-47.5, -101.4, 6.4), 1.1, S, n=16, closed=True) if 0 else None
    COL[:] = [((0, 62, -10), (38, 216, 46)), ((0, -40, -62), (30, 40, 80))]
    finish('revolver', 4096, {'cylinder': (0, 0, cz), 'hammer': (0, -14, -4), 'trigger': (0, 9, -37)}, {'muzzle': (0, 171, 0), 'eject': (0, 0, cz), 'hand_l': (0, -30, -72)}, tags=['weapon', 'gun', 'pistol'], notes='Six-shot .38 double action, 5 inch barrel. Spin cylinder about its long axis, 60 degrees a shot; hammer and trigger turn about X.',
           views=((-1, -.25, .28), (1, -.8, .5)), zoom=[((0, -8, -15), 55, (-1, -.35, .4)), ((0, -20, -30), 65, (1, .7, .5)), ((0, 145, -5), 45, (-.8, -1, .4))])

def colt45():
    # .45 service automatic. Bore axis z=0, breech face f=0.
    start((0, -27, -64)); ZONES[:] = [(0, 137, 0, 20, .55), (0, -50, -30, 16, .35), (0, -40, -112, 22, .35), (0, 40, -46, 20, .25)]
    S = blued(); PK = park(); W = checkwood(); B = bright(); D = dark(); st = kitstamp()
    # slide: flat sides, round top, thinner nose with the recoil spring tunnel under the barrel
    top = [(11.6, -11.6), (11.6, 1.5)] + arc(0, 0, 11.7, .13, PI - .13, 28) + [(-11.6, 1.5), (-11.6, -11.6)]
    sl = prism(top, -52, 92, S, 'f', node='slide')
    cut(sl, box((-8.6, 19.5, 7.8), (16, 40, 15), D, keep=False), box((0, -46, 0), (5, 14, 12), D, keep=False), box((0, 0, -10), (17, 240, 7), D, keep=False), cyl(-10, 100, 7.9, D, keep=False))
    cs = []
    for s in (1, -1):
        for i in range(15): cs.append(box((s * 12, -48.2 + i * 1.75, -2.8), (1.3, .8, 16.4), D, rot=.12, keep=False))
    cut(sl, *cs); sl['bevel'] = .28; sl['seg'] = 2
    sec = arc(0, 0, 11.7, -.42, PI + .42, 32) + arc(0, -12.6, 9.4, PI + .12, 2 * PI - .12, 20)
    nose = prism(sec, 92, 134, S, 'f', node='slide'); nose['bevel'] = .9; cut(nose, cyl(80, 140, 8.6, D, keep=False), cyl(80, 140, 6.9, D, (0, 0, -12.6), keep=False))
    for s in (1, -1): loft([(82, -8, .01, 3.6, 0, 2, s * 11.5), (92, -8, .5, 3.6, 0, 2, s * 11.2)], S, node='slide') if 0 else None
    tube(126, 135.6, 8.7, 7.15, S, node='slide'); lathe([(135.6, 7.15), (136.2, 8.2), (135.6, 9.6), (134, 10)], S, node='slide'); plate([(130, -5), (135.8, -5), (135.8, -16), (130, -16)], 11, S, node='slide', bevel=1.5)
    lathe(cr([(120, 6.7), (134, 6.7), (136.4, 6), (137.4, 3.6), (137.6, 0)], 4), S, (0, 0, -12.6), node='slide'); checker_cap(0, 137.5, -12.6, 5, S, 'slide')
    lathe([(-1, 6.6), (100, 6.7), (134, 7.05), (138.4, 7.05), (139.2, 6.5), (139.3, 6), (138.8, 5.75), (134, 5.72), (112, 5.7), (112, 0)], B, node='barrel', n=72)
    hood = loft([(-1, 3.4, 8.8, 7.3, 0, 2.25), (37, 3.4, 8.8, 7.3, 0, 2.25), (38.6, 3.4, 8.2, 6.7, 0, 2.25)], B, node='barrel'); stamp('.45 AUTO', (-8.7, 20, 4), 3, st, hood, d=(1, 0, 0), node='barrel')
    box((-8.9, 12, -.6), (1.4, 24, 3), S, node='slide', bevel=.4, small=True)
    # sights, firing pin stop, extractor
    plate([(117, 10.6), (120.6, 14.6), (125, 15), (126.4, 14), (128, 10.6)], 1.9, S, node='slide', bevel=.35); rs = plate([(-47, 10.6), (-46, 15.4), (-41, 15.8), (-35.6, 10.6)], 14.6, S, node='slide', bevel=.6); cut(rs, box((0, -40, 15.8), (2.6, 20, 3.4), D, keep=False))
    box((0, -51.6, -.6), (8.6, 1.6, 15.4), S, node='slide', bevel=.2); cyl(-52.8, -50, 2.1, B, (0, 0, 1), node='slide', small=True); cyl(-52.5, -50, 2.6, S, (-7.4, 0, 3.6), node='slide', small=True)
    stamp('BRAZOS ARMS CO.', (12, 66, -.6), 3.6, st, sl, d=(-1, 0, 0), node='slide'); stamp('FORT WORTH TEX. U.S.A.', (12, 66, -5), 2.2, st, sl, d=(-1, 0, 0), node='slide'); stamp('AUTOMATIC  CAL. .45', (-12, 72, -3), 3.2, st, sl, d=(1, 0, 0), node='slide')
    # frame, one casting with guard
    out = [(92, -12), (92, -17)] + cr([(92, -17), (90, -21), (85, -23.6), (74, -24.4)], 4)[1:] + [(50, -24.6)] + cr([(50, -24.6), (49.6, -33), (46.6, -42.6), (39, -49.6), (28, -52.2), (16, -51.6), (7.6, -48.4)], 5)[1:] + [(3.4, -52), (-16, -117)] + [(-60, -111.6)] + cr([(-60, -111.6), (-57.4, -100), (-53, -84), (-47.4, -64), (-45, -46), (-49, -34), (-57, -26), (-62.4, -21), (-58, -17.6), (-52, -16.4)], 5)[1:] + [(-52, -12)]
    f = plate(out, 19.6, S, bevel=1.3, seg=4); sw = loft([(92, -12.8, 8.6, 3, 0, 3), (91.8, -16, 9.6, 7.6, 0, 2.4), (52, -16.4, 9.8, 8, 0, 2.6), (46, -15, 9.6, 5)], S)
    gd = plate(cr([(5.6, -28), (6, -38), (10, -45), (17, -48.6), (28, -49.4), (38, -46.6), (43.6, -40), (46.2, -31), (45, -27.6), (30, -26.8), (12, -26.4)], 5, True), 60, D, keep=False)
    cut(f, gd); fr = fuse([f, sw], .34, 3, 46000)
    cut(fr, box((0, -61, -14), (8.2, 30, 26), D, keep=False), plate([(-10.4, -84), (-23.6, -130), (-53, -130), (-39, -84)], 14.6, D, keep=False), box((0, 40, -10.4), (16, 130, 9), D, keep=False))
    # magazine with witness holes and a lipped floor plate, cartridges on top
    mg = plate([(-1.8, -20), (-3, -26), (-19.6, -117.4), (-50.6, -113), (-34.4, -20)], 13.4, PK, node='magazine', bevel=2, seg=4); cut(mg, box((0, -18, -17), (11, 38, 12), D, keep=False), *[cyl(-20, 20, 1.4, D, (0, -36.6 - i * 2.35, -56 - i * 12.6), 'x', keep=False) for i in range(4)])
    plate(cr([(-13.4, -117.8), (-13.2, -119.6), (-14.6, -120.6), (-53, -115.6), (-54.4, -114.6), (-54, -112.6)], 2, True), 15.6, PK, node='magazine', bevel=.8)
    cartridge(-34, 0, -19.4, 5.7, 23, 5.72, 9.2, 'round', 'magazine', tilt=.16)
    # walnut panels with diamonds left plain round the screws
    for s in (1, -1):
        reg = cr([(-1.6, -47), (-3.6, -54), (-10, -77), (-17.6, -103), (-20, -110.6)], 4) + cr([(-20, -110.6), (-23, -113.4), (-30, -112.8), (-48, -110.4), (-53.4, -108), (-54.4, -103.6)], 4)[1:] + cr([(-54.4, -103.6), (-50, -86), (-44, -66), (-40.6, -52), (-37.6, -46)], 4)[1:] + cr([(-37.6, -46), (-31, -44), (-26, -47.6), (-18, -47.6), (-12, -44), (-1.6, -47)], 3)[1:-1]
        g = plate(reg, 7.4, W, x=s * 12.4, bevel=3.8, seg=6); g = fuse([g], .45, 5, 9000); c0 = (-28, -78)
        ins = [(c0[0] + (a - c0[0]) * .84, c0[1] + (b - c0[1]) * .9) for a, b in reg]; dia = [(-19.6, -53.6), (-37.4, -103.4)]
        def ok(p): return p
        ck = checker(g, ins, s, W, 1.45, .48, seed=5 + s, skip=[(a, b, 7.6, 11.4) for a, b in dia])
        for q in dia: lathe([(-2, 4.4), (s * .35, 4.4), (s * .45, 3.4)], S, (s * 15.9, *q), 'x', 40, small=True); screw(s * 15.6, *q, 3.3, S, s)
    # controls
    tr = plate(cr([(28.4, -27), (26, -33), (25, -39), (26.6, -44.6), (25, -46.2), (21.6, -43.4), (19.6, -38.6), (8, -38.4), (8, -28)], 4, True), 6.6, B, node='trigger', bevel=1, seg=4); cut(tr, *[cyl(-9, 9, 2., D, (0, 14.6, -33.4), 'x', keep=False)])
    hm = plate(cr([(-51, -15), (-52, -4), (-54.6, 2), (-60, 5.4), (-68, 8.6), (-72.6, 9), (-72, 6), (-66, 1.6), (-62.6, -4), (-61, -16)], 6, True), 6.8, S, node='hammer', bevel=.8, seg=4); cut(hm, cyl(-9, 9, 2.1, D, (0, -57.6, -3), 'x', keep=False))
    loft([(-62, 5.6, 3.4, 1.2, 0, 3), (-67, 8, 4.8, 1.2, 0, 3), (-72, 9.2, 4.6, 1, 0, 3)], S, node='hammer', fine=3); [box((0, -65 - i * 1, 8.9 + i * .28), (8, .5, .6), S, rot=-.3, node='hammer', small=True, bevel=.12, seg=1) for i in range(7)]
    gs = [plate(cr([(-40, -22), (-52, -20), (-63, -20.6), (-71, -21.4), (-72, -23.6), (-64, -27), (-56.4, -33), (-51.4, -42), (-50.6, -54), (-51.8, -61), (-46, -61)], 5, True), 13.4, S, bevel=2.4, seg=5), loft([(-54, -21.8, 7, 2.6, 0, 3), (-64, -22, 7.8, 2.4, 0, 2.6), (-72.6, -22.9, 5.6, 1.5, 0, 2.4)], S, fine=3)]; fuse(gs, .4, 4, 9000)
    ms = plate(cr([(-46, -63), (-52, -63), (-56, -74), (-61.4, -88), (-64.4, -101), (-63.6, -113), (-54, -114.4), (-50, -100)], 5, True), 14.4, PK, bevel=2, seg=4); t = bvh([ms])
    for i in range(22): h = hit(t, 0, -120, -68 - i * 1.75, (0, 1, 0)); box((0, h[0].y, -68 - i * 1.75), (12.4, .8, .9), PK, rot=.3, small=True, bevel=.25, seg=1) if h else None
    sweep(cr([(0, -57, -113), (0, -56, -118.6), (0, -58.6, -122.6), (0, -63, -121.6), (0, -64.6, -117), (0, -62, -112.6)], 5), 1.05, PK, n=14)
    plate(cr([(-31, -14.6), (-33, -20), (-45, -22), (-50, -20.4), (-50, -15.6), (-42, -13)], 4, True), 2.6, S, x=11, bevel=.7); loft([(-33, -14.6, 1.6, 1.5, 0, 3, 13), (-24, -14.2, 1.8, 1.7, 0, 3, 13.2), (-20, -14.2, 1.4, 1.2, 0, 3, 13)], S, fine=3)
    plate(cr([(40, -14.6), (40.4, -20), (35, -21.6), (24, -18.6), (4, -18.6), (-3, -18.4), (-4.6, -14.6), (4, -13), (24, -13)], 4, True), 2.4, S, x=11, bevel=.7); lp = box((12.6, -1, -15.6), (2.6, 7, 4.2), S, bevel=.7); [box((13.9, -3.6 + i * 1.25, -15.6), (.5, .6, 3.8), S, small=True) for i in range(5)]
    cyl(-30, -8, 1.9, S, (10.9, 0, -20.6), n=28); cyl(-11.6, 9.6, 3, S, (0, 34.6, -17), 'x', ch=.8)
    mc = cyl(9, 13.2, 3.5, S, (0, .6, -44), 'x', ch=.5); checker_cap(None, 0, 0, 0, S, '') if 0 else None; [box((13.2, .6, -46 + i * 1), (.5, 6 - abs(i - 2) * 1.1, .5), S, small=True) for i in range(5)]
    cyl(-11, 11, 2, S, (0, -57.6, -22.6), 'x', ch=.3, small=True) if 0 else None; stamp('No. 417206', (-10.4, 66, -18), 2.8, st, fr, d=(1, 0, 0)); stamp('UNITED STATES PROPERTY', (10.4, 66, -18), 2.5, st, fr, d=(-1, 0, 0))
    COL[:] = [((0, 33, -6), (26, 210, 42)), ((0, -34, -70), (32, 48, 100))]
    finish('colt45', 4096, {'slide': (0, 0, 0), 'barrel': (0, 0, 0), 'magazine': (0, -25, -62), 'hammer': (0, -56, -12), 'trigger': (0, 14, -30)}, {'muzzle': (0, 139, 0), 'eject': (-12, 18, 6), 'hand_l': (0, -22, -80)}, tags=['weapon', 'gun', 'pistol'],
           notes='.45 service automatic. Slide travels 45 mm along +Y (backwards); magazine drops along the grip rake, 18 degrees.', views=((-1, -.25, .28), (1, -.8, .5)), zoom=[((0, 0, -20), 75, (-1, -.35, .4)), ((0, -30, -35), 75, (1, .7, .5)), ((0, 110, -5), 45, (-.8, -1, .4))])

ALL = dict(revolver=revolver, colt45=colt45)
if __name__ == '__main__': run(ALL, sys.argv[1:])
