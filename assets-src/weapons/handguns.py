"""Revolver (.38 double action, 5 inch) and .45 service automatic. tools/blender.sh assets-src/weapons/handguns.py [names]"""
import sys, math, os
sys.path.insert(0, os.path.dirname(__file__))
from wkit import *

def revolver():
    # bore axis z=0, recoil face f=0
    start((0, -34, -50)); S = blued(); W = checkwood(); B = bright(); D = dark(); cz = -11.6
    # frame: one plate with cylinder window and trigger guard opening
    out = [(43, 11), (39, 14.2), (6, 15.6), (-6, 15.4), (-13, 12), (-17, 4), (-25, -2)] + cr([(-25, -2), (-33, -10), (-36, -18), (-36, -30), (-42, -52), (-53, -78), (-56, -91)], 3)[1:] + [(-30, -95)] + cr([(-30, -95), (-26, -80), (-17, -60), (-13.5, -48)], 3)[1:] + \
        cr([(-13.5, -48), (-10, -58), (0, -64.5), (14, -66), (27, -61), (34, -50), (37.5, -39.5)], 3)[1:] + [(43, -35), (45, -28)]
    fr = plate(out, 14.4, S, bevel=1.5)
    cut(fr, box((0, 21.2, -11.8), (60, 42.4, 41), D, keep=False), plate(cr([(-10, -46), (-7, -56), (1, -61.4), (14, -62.8), (25, -58.4), (31, -49), (33, -41), (15, -38.5), (-4, -38.5)], 3, True), 40, D, keep=False), box((0, -15, 14), (5, 16, 16), D, keep=False))
    lathe([(-10, 11), (-7.5, 16.5), (-3, 18.7), (0, 18.7)], S, (0, 0, cz), n=24)                              # recoil shield
    loft([(-26, -20, 7.3, 10), (-14, -22, 9.2, 15), (-6, -23, 9.6, 14.6), (0, -24, 8, 12)], S, n=16)               # frame swell behind the cylinder
    loft([(42, -13, 7.2, 19, 0, 3), (46.5, -13, 7, 18, 0, 2.6), (49, -12.6, 5.2, 14, 0, 2.2)], S, n=16)               # crane and yoke
    # barrel
    lathe([(41, 8.6), (48, 8.6), (50, 8.1), (168, 7.1), (170, 6.4), (170.2, 4.6), (150, 4.5), (150, 0)], S, n=20)
    plate([(140, 6.4), (143, 7.5)] + arc(152, 7, 9.5, PI, .25, 6)[1:] + [(163, 6.4)], 2.6, S, bevel=.4, seg=1)
    box((0, 100, 8.4), (4.6, 110, 1.8), S, bevel=.4, seg=1)
    cyl(48, 97, 2.6, B, (0, 0, cz - 1.6), n=10); lathe([(88, 2.6), (90, 3.6), (98, 3.6), (99, 2.8)], B, (0, 0, cz - 1.6), n=12)
    loft([(98.5, -10.8, 4.2, 5.2), (108, -10.4, 3.8, 5), (113, -8, 2.4, 2.6)], S, n=10)
    # cylinder with flutes and chambers
    c = lathe([(1, 17.2), (2.2, 18.4), (39.6, 18.4), (41, 17.4)], S, (0, 0, cz), n=36, node='cylinder', sharp=35)
    F = []
    for i in range(6):
        a = PI / 6 + i * PI / 3 + PI / 2; F.append(lathe([(17, 0), (18.5, 2.4), (22, 4.3), (60, 4.3)], D, (math.cos(a) * 20.4, 0, cz + math.sin(a) * 20.4), n=14, keep=False))
    for i in range(6): a = i * PI / 3 + PI / 2; F.append(cyl(28, 60, 4.7, D, (math.cos(a) * 11.6, 0, cz + math.sin(a) * 11.6), n=12, keep=False))
    cut(c, *F)
    for i in range(6): a = i * PI / 3 + PI / 2; cyl(.2, 2, 5.3, brass(), (math.cos(a) * 11.6, 0, cz + math.sin(a) * 11.6), n=10, node='cylinder', small=True)
    # lockwork
    plate(cr([(-6, 6), (-7, 16), (-13, 20), (-24, 21.5), (-31, 25), (-32.5, 23), (-26, 17.5), (-20, 13.5), (-17, 7), (-17, -3), (-8, -3)], 2, True), 6.6, S, bevel=.8, seg=1, node='hammer')
    for i in range(4): box((0, -30.5 + i * 2, 24.2 - i * .9), (7.4, .9, .8), S, rot=-.4, node='hammer', small=True)
    plate(cr([(13, -37), (15.5, -44), (15, -51), (18, -58), (15.6, -58.6), (11, -52), (9, -44), (5, -37)], 3, True), 7, B, bevel=1.4, node='trigger')
    # grips
    for s in (1, -1):
        g = loft([(-27, -22, 3, 8, .9, 2.2, s * 6), (-27, -30, 6.6, 12, 1.15, 2.4, s * 6), (-29, -46, 7.6, 13.4, 1.27, 2.4, s * 6), (-34.5, -64, 8.6, 14.8, 1.27, 2.4, s * 6), (-40, -80, 9.8, 16, 1.25, 2.4, s * 6), (-44, -92.5, 10.4, 16.4, 1.22, 2.5, s * 6), (-44.6, -94, 9.4, 15.4, 1.22, 2.5, s * 6)], W, n=16)
        lathe([(0, 4.2), (s * 1.2, 4.2), (s * 1.7, 2.5)], brass(), (s * 11.4, -29.5, -35), 'x', 12, small=True); screw(s * 14.4, -36, -68, 3, S, s)
    screw(-7, -4, -31, 2.6, S, -1, ang=1); screw(-7, 36, -36, 2.4, S, -1, ang=.2); screw(-7, -19, -14, 2.4, S, -1, ang=2)
    plate([(-9, -14), (-9, -21), (-18, -22), (-18, -15)], 3.4, S, x=9.2, bevel=1)                              # thumb latch, left side
    finish('revolver', 1024, {'cylinder': (0, 0, cz), 'hammer': (0, -13, -4), 'trigger': (0, 8, -38)}, {'muzzle': (0, 171, 0), 'eject': (0, 0, cz), 'hand_l': (0, -30, -72)}, tags=['weapon', 'gun', 'pistol'], notes='Six-shot .38 double action, 5 inch barrel. Spin cylinder about its long axis; hammer and trigger turn about X.',
           zoom=[((0, -5, -15), 60, (-1, -.35, .5)), ((0, -5, -15), 60, (1, .5, .5))])

def colt45():
    # bore axis z=0, breech face f=0
    start((0, -25, -62)); S = blued(); W = checkwood(); B = bright(); D = dark()
    top = [(11.4, -12), (11.4, 2)] + arc(0, 0, 11.6, .18, PI - .18, 10) + [(-11.4, 2), (-11.4, -12)]
    sl = prism(top, -52, 90, S, 'f', node='slide', bevel=.6, seg=1)
    fr = prism(arc(0, 0, 11.6, -.25, PI + .25, 10) + arc(0, -13, 9.6, PI + .1, 2 * PI - .1, 8), 90, 135, S, 'f', node='slide', bevel=1, seg=2)
    cut(fr, cyl(120, 140, 7.6, D, n=20, keep=False), cyl(125, 140, 6.6, D, (0, 0, -13.2), n=16, keep=False)); 
    cut(sl, box((-8, 19, 7), (16, 40, 13), D, keep=False), box((0, -48, 9), (5, 12, 8), D, keep=False))
    for s in (1, -1):
        for i in range(13): box((s * 11.5, -47 + i * 2.5, -4), (.9, 1.25, 14), S, rot=.12, node='slide', small=True)
    tube(131, 136.5, 9.2, 7, S, node='slide', n=20); cyl(126, 134, 5.6, S, (0, 0, -13.2), n=14, node='slide'); lathe([(-1, 6), (134, 7), (138, 7), (138.6, 6.4), (138.6, 5.8), (118, 5.8), (118, 0)], B, n=18, node='barrel')
    box((-3, 19, 4.2), (15, 39, 9.4), B, node='barrel', bevel=2.6, seg=2); plate([(118, 11), (121, 15), (126, 15), (129, 11)], 2, S, node='slide', bevel=.3, seg=1)
    rs = plate([(-46, 11), (-45, 15.6), (-39, 15.6), (-35, 11)], 14, S, node='slide', bevel=.5, seg=1); cut(rs, box((0, -40, 15.4), (3, 20, 4), D, keep=False)); cyl(-52.6, -40, 3.6, B, (0, 0, -2), node='slide', n=12)
    # frame
    out = [(90, -12), (90, -20)] + cr([(90, -20), (86, -24), (74, -25)], 3)[1:] + [(52, -25)] + cr([(52, -25), (50, -40), (42, -51), (28, -54.6), (14, -53), (6, -47)], 3)[1:] + [(2, -56), (-15, -118), (-65, -112)] + cr([(-65, -112), (-56, -82), (-49, -60), (-46, -44), (-50, -33), (-60, -24), (-62, -20), (-54, -17.5)], 3)[1:] + [(-54, -12)]
    f = plate(out, 20, S, bevel=1.2); cut(f, plate(cr([(6, -33), (6, -44), (15, -50), (28, -51.4), (40, -48), (46.6, -39), (48, -29), (30, -27), (12, -27)], 3, True), 50, D, keep=False), box((-0, -60, -14), (8.5, 26, 26), D, keep=False), plate([(-5, -90), (-21, -130), (-52, -130), (-41, -90)], 14.5, D, keep=False))
    plate([(-4, -30), (-19.5, -118.5), (-50, -115.5), (-34, -30)], 13.6, B, node='magazine', bevel=1.2); plate([(-13.6, -117), (-14.6, -121.5), (-55, -116.8), (-54, -112.6)], 17, S, node='magazine', bevel=1)
    for i in range(3): cyl(-29 + i * 2.6, -2 + i * .9, 4.6, brass(), (0, 0, -29.8 + i * .1 - i * 0), n=10, node='magazine', small=True) if i == 0 else None
    # grip panels
    for s in (1, -1):
        pts = cr([(-3, -52), (-5, -60), (-12, -85), (-19, -110), (-24, -113.5), (-50, -110.5), (-56, -106), (-48, -80), (-41, -60), (-37, -50), (-30, -46), (-10, -46)], 3, True); plate(pts, 5.6, W, x=s * 12.6, bevel=2.6, seg=3)
        for q in ((-20, -54), (-37, -103)): lathe([(0, 5), (s * 1, 5), (s * 1.6, 3.6)], walnut(), (s * 14.4, q[0], q[1]), 'x', 4, small=True); screw(s * 15.6, q[0], q[1], 3, S, s)
    tr = plate(cr([(27, -28), (24, -36), (25.5, -45), (22, -46), (19, -40), (8, -39), (8, -30)], 2, True), 7, B, node='trigger', bevel=.8, seg=1); cut(tr, cyl(-9, 9, 2.4, D, (0, 17, -35), 'x', n=10, keep=False))
    hm = plate(cr([(-50, -14), (-52, -2), (-56, 4), (-68, 9), (-71, 6), (-65, -2), (-61, -14)], 3, True), 7.4, S, node='hammer', bevel=.9, seg=1); cut(hm, cyl(-9, 9, 2, D, (0, -57.5, -4), 'x', n=8, keep=False))
    plate(cr([(-40, -20), (-54, -20), (-68, -21.5), (-69, -24), (-58, -30), (-51, -40), (-48, -52), (-42, -50)], 3, True), 13, S, bevel=1.6)      # grip safety with spur
    for i in range(8): box((0, -52.4 - i * 1.35, -72 - i * 4.4), (15, 1.4, 1.7), S, rot=.3, small=True)
    plate([(-30, -14), (-31, -19), (-49, -21), (-50, -15), (-44, -13)], 4, S, x=11.6, bevel=1); plate(cr([(38, -13), (39, -20), (33, -22), (20, -17), (4, -17), (2, -13), (20, -12)], 2, True), 3, S, x=11.3, bevel=.8, seg=1)
    cyl(-2, 12.6, 3.4, S, (0, 7, -45), 'x', n=12, small=True); cyl(-11, -9, 3, S, (0, 34, -17), 'x', n=10, small=True)
    lathe(cr([(0, 0), (1, 5), (3, 5), (4, 0)], 1), S, (0, -57, -116), 'x', 10, small=True)
    finish('colt45', 1024, {'slide': (0, 0, 0), 'barrel': (0, 0, 0), 'magazine': (0, -25, -62), 'hammer': (0, -55, -14), 'trigger': (0, 14, -30)}, {'muzzle': (0, 139, 0), 'eject': (-12, 18, 6), 'hand_l': (0, -22, -80)}, tags=['weapon', 'gun', 'pistol'],
           notes='.45 service automatic. Slide travels 45 mm along +Y (backwards); magazine drops along the grip rake.', zoom=[((0, -5, -20), 75, (-1, -.3, .5)), ((0, -20, -20), 75, (1, .6, .6))])
run(dict(revolver=revolver, colt45=colt45), sys.argv[1:])
