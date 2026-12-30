"""Typewriter, saxophone, folding camera and candlestick telephone."""
import sys, math, os
sys.path.insert(0, os.path.dirname(__file__))
from wkit import *
import art
def enamel(): return bpy.data.materials.get('enamel') or mat('enamel', (.010, .010, .011), (.018, .017, .016), rough=.17, var=20, scratch=.45, dust=.22, dirt=.6, wear='#6e675c', wear_amt=.5, wear_metal=.8, wear_rough=.45, edge=.9, smudge=.16, ao=.008)
def bakelite(): return bpy.data.materials.get('bakelite') or mat('bakelite', (.014, .011, .009), (.028, .02, .014), rough=.22, dust=.15, scratch=.3, smudge=.16, dirt=.5, wear='#3a3028', wear_metal=0., wear_amt=.3)
def tilt(objs, M): [transform(o, M) for o in (objs if isinstance(objs, list) else [objs])]; return objs
def dome(r, h, mat, o, axis='z', n=40, **k): return lathe(cr([(0, r), (h * .55, r * .86), (h * .9, r * .5), (h, 0)], 4), mat, o, axis, n=n, **k)

def telephone():
    start((0, 0, 0)); E = enamel(); B = bakelite(); N = nickel(); BR = brass(); D = dark(); FT = mat('felt', '#2c3a2a', rough=1., dust=.2); cyl(0, 3, 62, FT, axis='z', n=96)
    lathe([(3, 63), (4, 66), (9, 67), (12, 66), (13, 65)], N, axis='z', n=128); lathe(cr([(13, 64), (20, 63.6), (28, 60), (36, 52), (44, 40), (52, 28), (62, 20), (78, 15.6), (96, 14)], 6), E, axis='z', n=128)
    # dial housing leaning back on the base
    M = Matrix.Translation(Vector(P(0, 40, 50))) @ Matrix.Rotation(.62, 4, 'X'); dl = [lathe(cr([(-34, 30), (-16, 35), (-4, 39), (2, 40)], 4) + [(5, 40), (6, 39), (6, 37.4), (4.6, 36.6), (4.6, 0)], E, n=96)]
    i = art.Image.new('RGB', (1024, 1024), (226, 220, 200)); d = art.ImageDraw.Draw(i); c = 512; L3 = ['', '', 'ABC', 'DEF', 'GHI', 'JKL', 'MN', 'PRS', 'TUV', 'WXY']
    for k in range(10): a = math.radians(60 - 28.5 * k); n_ = (k + 1) % 10; x, y = c + 344 * math.cos(a), c - 344 * math.sin(a); d.text((x, y + (18 if 1 < n_ else 0)), str(n_), (20, 18, 16), art.ft(art.SAN, 92 if n_ > 1 else 116), anchor='mm'); d.text((x, y - 48), L3[n_] if n_ > 1 else '', (130, 24, 18), art.ft(art.SAN, 40), anchor='mm')
    DP = mat('dialplate', '#e4dcc4', rough=.25, image=art.save(art.age(i, 5, .2, (250, 244, 226), .15), 'phonedial'), multiply=True, dust=.05, dirt=.7, scratch=.3); dl.append(lathe([(4.7, 36.4), (4.8, 36), (4.8, 0)], DP, n=96, proj=planar(-36.4, 36.4, -36.4, 36.4)))
    fw = lathe([(7, 36), (7.6, 36.4), (8.6, 36.2), (9, 35), (9.2, 14), (9.2, 0), (7.4, 0), (7.2, 34)], B, n=128, node='dial'); cut(fw, *[cyl(0, 20, 6.4, D, (24.4 * math.cos(math.radians(60 - 28.5 * k)), 0, 24.4 * math.sin(math.radians(60 - 28.5 * k))), keep=False) for k in range(10)]); fw['bevel'] = .5; dl.append(fw)
    pc = art.label('phonecard', 500, 500, [('RIVERSIDE', art.SERB, .3, .4, .6, None), ('4172', art.SERB, .46, .64, .46, None)], border=False, seed=4); dl += [lathe([(9.2, 13.6), (10.4, 13.4), (10.8, 12.6), (10.4, 12)], N, n=64, node='dial', small=True), lathe([(9.9, 12.2), (10, 0)], paper('phonecard', pc), n=48, node='dial', small=True, proj=planar(-12.2, 12.2, -12.2, 12.2)), fuse([sweep([(28, 8, -26), (24, 11.2, -22), (18, 11.4, -18)], 1.5, N), lathe([(4, 3), (9, 2.6), (10, 0)], N, (30, 0, -27))], .3, 2, 2500)]
    PJ = {o.name: PROJ.pop(o.name) for o in dl if o.name in PROJ}
    for nme, q in PJ.items():
        me = ob(nme).data; n_ = len(me.vertices); c_ = np.empty(n_ * 3); me.vertices.foreach_get('co', c_); c_ = c_.reshape(-1, 3) * 1000; c_[:, 1] *= -1; me.attributes.new('flat', 'FLOAT2', 'POINT').data.foreach_set('vector', np.stack(q(c_), 1).astype('f').ravel()); PROJ[nme] = 'flat'
    tilt(dl, M)
    # stem, switch hook and the transmitter on its ball joint
    lathe(cr([(94, 14.6), (100, 15), (108, 13), (150, 11.6), (214, 11), (222, 12.6)], 5), E, axis='z', n=80); lathe([(92, 14.4), (93, 16), (98, 16), (99, 14.6)], N, axis='z', n=80); lathe([(220, 12.6), (221, 14), (228, 14), (229, 12), (236, 11), (240, 0)], N, axis='z', n=80); cut(ob(PARTS[-3]), box((-10, 0, 196), (16, 9, 22), D, keep=False))
    fuse([sweep(cr([(-6, 0, 197), (-20, 0, 197), (-32, 0, 198), (-40, 0, 200)], 5), 3.2, N), sweep(cr([(-46, 21, 206), (-45, 20, 199), (-40, 12, 197), (-38, 0, 198), (-40, -12, 197), (-45, -20, 199), (-46, -21, 206)], 7), 2.7, N)], .32, 3, 9000, node='hook')
    J = Matrix.Translation(Vector(P(0, 8, 262))) @ Matrix.Rotation(.12, 4, 'X'); T = [lathe(cr([(-27, 0), (-26, 14), (-20, 24), (-8, 30), (4, 31)], 5) + [(6, 32.6), (11, 32.6), (12, 31.4), (12.6, 28)], E, n=112), lathe([(5, 32.6), (5.4, 33.4), (10.4, 33.4), (11, 32.6)], N, n=112), lathe(cr([(12, 27), (13.4, 20), (20, 14.4), (30, 17), (42, 25), (50, 31)], 7) + [(51.4, 32), (52, 31.4)] + cr([(51, 30), (43, 23.4), (31, 15.2), (22, 12.4), (18, 12), (18, 0)], 5), B, n=112), sweep([(-9, -10, -18), (-9, -10, -30)], 4, N) if 0 else cyl(-12, 12, 5.6, N, (0, -8, -30), 'x')]
    for r_, k in ((3.6, 6), (7.4, 12)): T += [cyl(17.9, 18.5, .95, D, (r_ * math.cos(a), 0, r_ * math.sin(a)), n=12, small=True) for a in [q * 2 * PI / k for q in range(k)]]
    for a in (.8, 2.4, 3.9, 5.5): T.append(lathe([(11.8, 2), (12.8, 1.8), (13.2, 0)], N, (29.6 * math.cos(a), 0, 29.6 * math.sin(a)), n=20, small=True))
    T.append(plate(cr([(-14, -24), (-2, -24), (-3, -38), (-13, -38)], 3, True), 5, N, x=8.6, bevel=1)); T.append(plate(cr([(-14, -24), (-2, -24), (-3, -38), (-13, -38)], 3, True), 5, N, x=-8.6, bevel=1)); tilt(T, J)
    # receiver hanging in the fork
    Rr = [lathe(cr([(-32, 10.5), (-20, 11.4), (20, 12.6), (52, 14.2), (62, 16)], 6) + cr([(66, 21), (72, 27), (80, 29.6), (88, 29.8), (92, 28), (93.4, 24)], 5) + cr([(92, 20), (88, 10), (86, 4)], 3) + [(80, 3.6), (80, 0)], B, axis='z', n=96, node='receiver'), lathe([(-34, 0), (-34, 9), (-32, 10.8), (-26, 11.4), (-25, 11)], B, axis='z', node='receiver'), lathe([(60, 16.6), (61, 17.6), (64, 18.4), (65, 18)], N, axis='z', node='receiver', n=80)]
    tilt(Rr, Matrix.Translation(Vector(P(-46, 0, 196 + 24))) @ Matrix.Rotation(PI, 4, 'X') @ Matrix.Translation((0, 0, -.034))); CD = mat('cord', '#3b2a1c', '#5a4430', rough=.92, var=600, contrast=(.45, .55), weave=.9, bump=.4, dust=.25, dirt=.8)
    rope(cr([(-46, 0, 288), (-48, -4, 300), (-60, -16, 300), (-74, -26, 250), (-82, -34, 160), (-80, -44, 70), (-70, -58, 14), (-50, -72, 4), (-24, -76, 5), (0, -66, 8), (0, -58, 12)], 12), 2.5, CD, strands=3, lay=3) if 0 else rope(cr([(-46, 0, 236 + 20), (-46, -2, 266), (-56, -14, 270), (-76, -26, 236), (-86, -36, 150), (-84, -48, 64), (-72, -62, 10), (-48, -76, 3.4), (-22, -76, 4), (-4, -68, 8), (0, -58, 12)], 12), 2.5, CD, strands=3, lay=3); rope(cr([(6, -60, 11), (12, -76, 4), (30, -96, 3), (70, -98, 3), (92, -66, 3), (112, -56, 3), (136, -76, 3)], 12), 2.7, CD, strands=3, lay=3); [lathe([(-60, 5), (-66, 5), (-68, 4), (-68, 2)], BR, (x, 0, 12), small=True) for x in (0, 6)]
    COL[:] = [((0, 0, 30), (134, 134, 60)), ((0, 10, 180), (70, 90, 240)), ((-46, 0, 200), (62, 62, 140))]
    finish('telephone', 4096, {'dial': (0, 40, 50), 'receiver': (-46, 0, 200), 'hook': (0, 0, 197)}, {'mouth': (0, 60, 256), 'cord': (136, -76, 3)}, tags=['prop', 'phone', 'interactive'], notes='Candlestick telephone with dial. receiver lifts off, hook rises 0.25 rad, dial turns about its own axis, tilted 35 degrees.', views=((-.7, -1, .4), (1, -.9, .5)), px=(900, 1100), zoom=[((0, 45, 55), 55, (-.4, -1, .8)), ((-10, 20, 255), 65, (-.8, -1, .35))])

def camera():
    # folding roll film camera, open. lens forward, standing upright
    start((0, 0, 0)); LT = mat('morocco', (.018, .016, .015), (.03, .027, .024), rough=.55, var=25, bump=.7, bump_scale=700, dust=.12, scratch=.15, wear='#5e4a38', wear_metal=0., wear_amt=.6, wear_rough=.8, edge=1.4, smudge=.1); N = nickel(); E = enamel(); D = dark(); BR = brass(); W, H, T = 86, 172, 34
    def rr(w, h, r, n=10): return [q for cx, cz, a in ((w / 2 - r, h / 2 - r, 0), (-w / 2 + r, h / 2 - r, PI / 2), (-w / 2 + r, -h / 2 + r, PI), (w / 2 - r, -h / 2 + r, 3 * PI / 2)) for q in arc(cx, cz, r, a, a + PI / 2, n)]
    zc = H / 2 + 1; sh = lambda pts: [(x, z + zc) for x, z in pts]; bd = prism(sh(rr(W, H, 15)), -T / 2, T / 2, LT, 'f'); cut(bd, prism(sh(rr(72, 122, 4)), 0, 40, D, 'f', keep=False)); bd['bevel'] = 1.2
    for f in (-T / 2 + .3, T / 2 - .3): sweep([(x, f, z) for x, z in sh(rr(W + .4, H + .4, 15))], 1.15, N, n=12, closed=True)
    prism(sh(rr(70, 120, 3)), 1, 1.6, D, 'f'); bk = prism(sh(rr(W - 5, H - 5, 13)), -T / 2 - 1.4, -T / 2 + .4, LT, 'f', bevel=.7); lathe([(-T / 2 - 1.4, 5), (-T / 2 - 2, 4.8), (-T / 2 - 1.8, 4), (-T / 2 - 1.7, 0)], mat('redwin', (.25, .01, .008), rough=.08, dust=.05), (0, 0, 60))
    # bed: the door, hinged at the bottom front, with rails and a nickel edge
    zb = zc - 61 + 0; dr = box((0, 17 + 57, zb - 2), (72, 114, 3), LT, bevel=1); box((0, 74, zb + .1), (68, 110, 1), E, bevel=.4); [box((s * 13, 74, zb + 1.6), (3, 104, 2.2), N, bevel=.5) for s in (1, -1)]; sweep([(x, f, zb - 2) for x, f in [(-36, 18), (-36, 128), (-33, 131), (33, 131), (36, 128), (36, 18)]], 1.1, N, n=12); cyl(-36, 36, 1.8, N, (0, 17.6, zb - 2), 'x')
    for s in (1, -1): sweep([(s * 36.6, 88, zb), (s * 37, 50, zb + 34), (s * 37, 18, zb + 62)], 1, N, flat=(.7, 2.6), bevel=.3, seg=2); lathe([(s * 36.6, 2.4), (s * 38.4, 2.2), (s * 38.8, 0)], N, (0, 88, zb), 'x', small=True); lathe([(s * 36.6, 2.4), (s * 38.4, 2.2), (s * 38.8, 0)], N, (0, 50, zb + 34), 'x', small=True)
    box((22, 122, zb + 1.4), (12, 8, 1), BR, bevel=.3); [box((17 + i * 1.6, 122, zb + 2), (.3, 6, .3), D, small=True) for i in range(7)]
    # leather bellows, folded
    zl = zc; BL = mat('bellows', (.014, .012, .011), (.03, .024, .02), rough=.6, bump=.4, bump_scale=900, dust=.18, wear='#6a4a34', wear_metal=0., wear_amt=.75, wear_rough=.85, edge=.9, dirt=.9); np_ = 15; V = []; F_ = []; rings = np_ * 2 + 1; k = 0
    for j in range(rings):
        t = j / (rings - 1); f = 4 + 90 * t; w = 66 + (40 - 66) * t; h = 116 + (42 - 116) * t; o = 0 if j % 2 else -5.4; r = rr(w + o, h + o, 5 + o * .3, 4); k = len(r); V += [(x * (1 + 0 * j), f + .5 * math.sin(i * .7 + j), z + zl) for i, (x, z) in enumerate(r)]
    add(V, [(j * k + i, j * k + (i + 1) % k, (j + 1) * k + (i + 1) % k, (j + 1) * k + i) for j in range(rings - 1) for i in range(k)], BL, thick=.5, bevel=0, solid=False, sharp=25)
    # front standard with shutter and lens
    prism(sh(rr(46, 48, 4)), 94, 96.4, E, 'f', bevel=.5); [sweep([(s * 25, 95, zb + 3), (s * 25.4, 95, zl), (s * 24.6, 95, zl + 22), (s * 20, 95, zl + 27)], 1, N, flat=(1.6, 1.8), bevel=.4, seg=2) for s in (1, -1)]; box((0, 95, zb + 4), (54, 9, 5), N, bevel=1)
    im = art.Image.new('RGB', (1024, 1024), (18, 18, 18)); d = art.ImageDraw.Draw(im); wt = (225, 222, 210)
    def curved(txt, r, a0, size, step, col=wt):
        for i, ch in enumerate(txt): a = a0 + i * step; g = art.Image.new('L', (size * 2, size * 2), 0); art.ImageDraw.Draw(g).text((size, size), ch, 255, art.ft(art.SAN, size), anchor='mm'); g = g.rotate(-math.degrees(a), resample=art.Image.BICUBIC); im.paste(art.Image.new('RGB', g.size, col), (int(512 + r * math.sin(a) - size), int(512 - r * math.cos(a) - size)), g)
    curved('T  B  25  50  100', 440, -.72, 62, .092); curved('PRAIRIE ANASTIGMAT  F.6.3', 335, -1.32, 50, .108); curved('6.3  8  11  16  22  32', 440, 2.2, 54, .09); [d.line([(512 + 470 * math.sin(a), 512 - 470 * math.cos(a)), (512 + 495 * math.sin(a), 512 - 495 * math.cos(a))], fill=wt, width=4) for a in [i * PI / 40 for i in range(80)]]
    FP = mat('faceplate', (.02, .02, .02), (.03, .03, .03), rough=.35, image=None, dust=.08); FP2 = mat('shutterface', '#ffffff', rough=.38, image=art.save(im, 'shutter'), multiply=True, dust=.06, dirt=.4, scratch=.2)
    lathe([(96, 25), (97, 26), (103, 26), (104, 25.2)], N, (0, 0, zl), n=112); lathe([(104, 25.2), (104.2, 24), (104.2, 11)], FP2, (0, 0, zl), n=96, proj=planar(-25.2, 25.2, zl - 25.2, zl + 25.2)); ln = [(103, 11.6), (108, 11.6), (108.6, 11), (109, 11.6)]
    for i in range(6): ln += [(109.4 + i * .8, 11.8), (109.8 + i * .8, 11.4)]
    lathe(ln + [(115, 11.6), (115.6, 10.8), (114.6, 9.6), (112, 8.6), (111.6, 8.4)], N, (0, 0, zl), n=96); lathe(cr([(111, 8.8), (112.6, 6), (113.2, 0)], 5), kit.material('lens_glass', (.02, .025, .05), .03, 0., Coat_Weight=1.) if 0 else mat('lens', (.012, .016, .035), (.03, .015, .04), rough=.05, dust=.02, rvar=.0), (0, 0, zl), n=64); lathe([(105, 6), (109, 6), (109, 0)], D, (0, 0, zl)) if 0 else None
    for a, l in ((.9, 9), (-1.1, 8)): o = fuse([sweep([(0, 101, 24), (0, 101, 24 + l)], 1.2, N), lathe([(99, 2.4), (103, 2.4)], N, (0, 0, 24 + l))], .25, 2, 1500); tilt(o, Matrix.Translation(Vector(P(0, 0, zl))) @ Matrix.Rotation(a, 4, 'Y')) 
    sweep(cr([(-25, 100, zl + 6), (-34, 102, zl + 8), (-44, 106, zl - 10), (-42, 112, zl - 34), (-34, 118, zl - 44)], 8), 1.2, mat('cable', (.02, .02, .02), rough=.7, bump=.5, weave=.7), n=12); cyl(116, 128, 2.6, N, (-34, 0, zl - 45), n=32)
    # brilliant finder, winding key, catch, strap
    fn = box((20, 101, zl + 36), (15, 14, 13), E, bevel=1); cyl(107, 109.6, 4.6, N, (20, 0, zl + 36), n=40); dome(4, 1.4, mat('lens', (.01, .01, .01)), (20, 109, zl + 36), 'f'); box((20, 101, zl + 43), (11, 10, 1), mat('lens', (.01, .01, .01)), bevel=.3); sweep([(14, 98, zl + 28), (20, 97, zl + 31)], 1.6, N)
    lathe([(W / 2, 9), (W / 2 + 1.6, 9), (W / 2 + 2, 8), (W / 2 + 2, 3), (W / 2 + 4, 3)], N, (0, 0, 24), 'x', n=64); fuse([lathe([(W / 2 + 3, 3.4), (W / 2 + 8, 3)], N, (0, 0, 24), 'x'), box((W / 2 + 9, 0, 24), (7, 2.4, 17), N, bevel=1, rot=.4)], .28, 3, 4000); [lathe([(W / 2, 8), (W / 2 + 1, 7.8), (W / 2 + 1.4, 6)], N, (0, 0, zc + 62), 'x', n=48)]
    ST = leather(); sweep(cr([(-W / 2 - .6, 0, zc + 48), (-W / 2 - 7, 0, zc + 42), (-W / 2 - 13, 0, zc + 10), (-W / 2 - 13, 0, zc - 12), (-W / 2 - 7, 0, zc - 44), (-W / 2 - .6, 0, zc - 50)], 8), 1, ST, flat=None, n=12) if 0 else None
    p = cr([(-W / 2, zc + 52), (-W / 2 - 6, zc + 45), (-W / 2 - 11, zc + 12), (-W / 2 - 11, zc - 12), (-W / 2 - 6, zc - 45), (-W / 2, zc - 52)], 8); V = [(x + a, f, z) for x, z in p for a, f in ((-1, -7), (-1, 7), (1, 7), (1, -7))]; m = len(p); add(V, [(j * 4 + i, j * 4 + (i + 1) % 4, (j + 1) * 4 + (i + 1) % 4, (j + 1) * 4 + i) for j in range(m - 1) for i in range(4)] + [(0, 1, 2, 3), tuple(range(m * 4 - 4, m * 4))], ST, bevel=.6, seg=3); [box((-W / 2 - .8, 0, zc + s * 50), (2, 17, 8), N, bevel=.8) for s in (1, -1)]
    lathe([(17, 3.4), (19, 3.2), (19.6, 0)], N, (0, 0, zc + 73), n=32); stamp('PRAIRIE', (0, 140, zb - 30), 4, brass(), [bd], d=(0, -1, 0))
    COL[:] = [((0, 0, zc), (W + 8, T + 4, H)), ((0, 70, zc - 15), (76, 120, 100))]
    finish('camera', 4096, {}, {'lens': (0, 116, zl), 'eye': (20, 90, zl + 60), 'hand_r': (-W / 2 - 6, 0, zc)}, tags=['prop', 'camera', 'loot'], notes='Folding roll film camera, opened. Leather bellows, nickel standard.', views=((-.8, -1, .35), (1, -.7, .4)), px=(1000, 1000), zoom=[((0, 100, zl), 45, (-.4, -1, .25)), ((0, 60, zl), 70, (-1, -.2, .5))])

def saxophone():
    # alto. body upright along z, bell forward (+f), neck back over the player
    start((0, 0, 0)); L = mat('lacquer', (.62, .39, .12), (.5, .28, .085), rough=.2, metal=1., var=28, contrast=(.38, .66), scratch=.4, dust=.06, dirt=.9, wear='#7d4e2a', wear_amt=.55, wear_metal=1., wear_rough=.42, spots='#4d2f16', spot_amt=.4, edge=1.6, smudge=.16, ao=.01); N = nickel(); D = dark(); BK = bakelite(); PL = mat('pearlkey', (.72, .72, .68), (.6, .64, .62), rough=.14, var=300, dust=.02, dirt=.7)
    top, bot = 250, -232; r_ = lambda z: 11.4 + (top - z) / (top - bot) * 15.6
    path = [(0, 0, z) for z in np.linspace(top, bot, 26)]; rad = [r_(p[2]) for p in path]; cx = 41; 
    for i in range(1, 25): a = PI * i / 24; path.append((0, cx - cx * math.cos(a), bot - cx * math.sin(a))); rad.append(27 + 6.4 * i / 24)
    bz = bot; path += [(0, 2 * cx + q * q * 6, z) for q, z in [(k / 8, bz + k / 8 * 120) for k in range(1, 9)]]; rad += [33.4 + 4.4 * (k / 8) for k in range(1, 9)]; body = sweep(path, 1, L, n=72, taper=rad)
    for z in (bot, ): [lathe([(-3.6, R), (-3, R + 1.4), (3, R + 1.4), (3.6, R)], L, (0, f, z), 'z', n=80) for f, R in ((0, 27), (2 * cx, 33.6))]
    # bell with a rolled rim, open
    b0 = bz + 120; fl = cr([(0, 37.8), (30, 39.6), (62, 43), (90, 48.4), (108, 55), (118, 62)], 9); bell = lathe(fl + [(119, 63.6), (118, 64.8), (116.6, 64.4), (116.8, 62.6)] + [(z - .4, r - 1.2) for z, r in reversed(fl)], L, axis='z', n=144); ax = Matrix.Translation(Vector(P(0, 2 * cx + 6, b0))) @ Matrix.Rotation(.1, 4, 'X'); tilt(bell, ax); lathe([(b0 + 4, 36.6), (b0 + 5, 0)], D, (0, 2 * cx + 6, 0), 'z', n=64)
    lathe([(b0 - 3, 37.8), (b0 - 2, 39.4), (b0 + 3, 39.6), (b0 + 4, 38.4)], L, (0, 2 * cx + 6, 0), 'z', n=96); br = fuse([sweep([(0, r_(b0 + 20) - 2, b0 + 14), (0, 2 * cx - 34, b0 + 14)], 3, L), lathe([(-1.4, 9), (1.4, 9)], L, (0, r_(b0 + 14) + 1, b0 + 14), 'f')], .5, 3, 4000)
    # neck, octave key, cork and mouthpiece
    lathe([(top - 6, 13), (top - 4, 14.6), (top + 10, 14.6), (top + 12, 13)], L, axis='z', n=80); nk = cr([(0, 0, top + 6), (0, -1, top + 30), (0, -12, top + 56), (0, -38, top + 72), (0, -72, top + 72), (0, -112, top + 58), (0, -134, top + 48)], 9); m = len(nk); sweep(nk, 1, L, n=56, taper=[11.6 - 5.2 * i / (m - 1) for i in range(m)]); d = Vector((0, -22, -10)).normalized(); e = Vector(nk[-1]); sweep([tuple(e - d * 6), tuple(e + d * 14)], 7.4, mat('cork', '#a87b4e', '#7f5733', rough=.85, var=500, bump=.5), n=40)
    mp = [tuple(e + d * t) for t in (0, 4, 30, 50, 66, 78, 88)]; mo = sweep(mp, 1, BK, n=56, taper=[10.6, 11.4, 11.2, 10.4, 9.4, 8.2, 7.4]); up = Vector((0, d.z, -d.y))
    for v in mo.data.vertices:      # beak slopes down to the tip, table is flat for the reed
        q = Vector((v.co.x * 1000, -v.co.y * 1000, v.co.z * 1000)); t = (q - e).dot(d); h = (q - e).dot(up); s = 1 if up.z > 0 else -1; h *= s; lim = 12 if t < 46 else 12 - (t - 46) * .36; h2 = max(-7.6, min(h, lim - (0 if t < 46 else 1))); q = q + up * s * (h2 - h); v.co = (q.x / 1000, -q.y / 1000, q.z / 1000)
    s = 1 if up.z > 0 else -1; RD = mat('reed', '#c8a562', '#ad8644', rough=.6, stretch=(1, .1, 1), var=300, dust=.05); rp = [tuple(e + d * t - up * s * (8.4 - (.9 if t > 70 else 0))) for t in (24, 40, 60, 76, 87)]; sweep(rp, 1, RD, flat=(6, .9), taper=[1, 1, 1, 1.05, 1.02], bevel=.3)
    for t in (32, 44): sweep([tuple(e + d * t + Vector((11.6 * math.cos(a), 0, 0)) + up * 11.4 * math.sin(a)) for a in [i * PI / 24 for i in range(48)]], 1, L, n=12, closed=True); cyl(-6, 6, 1.6, N, tuple(e + d * t - up * s * 13)) if 0 else None
    [sweep([tuple(e + d * t + Vector((11.8 * math.cos(a), 0, 0)) + up * 11.6 * math.sin(a)) for t in (30, 46)], .9, L, n=8, small=True) for a in (.4, 1.2, 2., 2.8, 3.6, 5.8)]
    # tone holes with padded cups, on stacks of rods, posts and arms
    def cup(z, R, ang, base=None, arm=0, pearl=False, lift=7.5, node='', cf=0, rb=None):
        """ang: direction round the body, 0 = front (+f), positive towards +x."""
        ux, uf = math.sin(ang), math.cos(ang); rb = rb if rb is not None else r_(z); M = Matrix.Translation(Vector(P(ux * rb, cf + uf * rb, z))) @ Matrix.Rotation(ang, 4, 'Z'); q = [lathe([(-6, R - 1), (2.6, R - 1), (3, R - 1.4), (3, R - 2.2), (-6, R - 2.4)], L, n=64), lathe([(lift - 3.4, R - 2), (lift - 3.4, R), (lift - 1, R + .5), (lift + .4, R + .2)] + cr([(lift + 1, R - .8), (lift + 1.4, R * .7), (lift + 2, R * .55), (lift + 1.4, R * .4), (lift + 1.4, 0)], 4), L, n=72), lathe([(lift - 4.4, 0), (lift - 4.4, R - 1.6), (lift - 3.2, R - 1.4)], mat('pad', '#8a6038', '#6d4826', rough=.8, bump=.2), n=48)]
        if pearl: q += [lathe([(lift + 1, 6.6), (lift + 4, 6.6), (lift + 4.6, 6), (lift + 4.4, 5.4)], L, n=48), lathe([(lift + 4, 5.5), (lift + 4.2, 4), (lift + 3.8, 0)], PL, n=40)]
        if arm: q.append(fuse([sweep(cr([(arm * (R * .2), lift + 1.6, 0), (arm * R * .7, lift + 3, 0), (arm * (R + 5), lift + 1.6, 0), (arm * (R + 10), lift - 1, 0)], 5), 1.7, L, taper=[1.3] + [1] * 15), lathe([(lift + .6, 3.4), (lift + 2.4, 2.8)], L)], .3, 2, 2500))
        tilt(q, M); return M
    def rod(x, f, z0, z1, r=2.1, node=''):
        cyl(z0, z1, r, L, (x, f, 0), 'z', n=28)
        k = max(2, int(abs(z1 - z0) / 62) + 1)
        for i in range(k):
            z = z0 + (z1 - z0) * i / (k - 1); lathe(cr([(-3.2, 1.8), (-2.4, 3.2), (0, 3.8), (2.4, 3.2), (3.2, 1.8)], 3), L, (x, f, z), 'z', n=28); rb = r_(z); d_ = math.hypot(x, f); sweep([(x, f, z), (x * (rb - 1) / d_, f * (rb - 1) / d_, z)], 1.7, L, n=16); t = math.atan2(x, f); lathe([(-1, 4.6), (1, 4.4), (1.6, 2.4)], L, (0, 0, 0), n=28); o = ob(PARTS[-1]); tilt(o, Matrix.Translation(Vector(P(x * rb / d_, f * rb / d_, z))) @ Matrix.Rotation(t, 4, 'Z'))
    # upper and lower stacks, side keys, palm keys, bell keys
    for z, R, p in ((206, 7.6, 0), (184, 8.4, 1), (160, 9.6, 0), (136, 10.4, 1), (111, 11, 1), (84, 11.6, 0)): cup(z, R, .18, arm=-1, pearl=p)
    for z, R, p in ((44, 13, 1), (12, 14, 1), (-22, 14.6, 1), (-60, 15.6, 0)): cup(z, R, .18, arm=-1, pearl=p)
    cup(-104, 16.4, .5, arm=-1, lift=8); cup(-152, 17.4, .5, arm=-1, lift=8); cup(-198, 18, -.3, arm=1, lift=8)
    for z, a in ((226, 1.5), (196, 1.75), (168, 1.35)): cup(z, 6.8, a, arm=0)
    for z, a in ((214, -1.5), (182, -1.7)): cup(z, 7, a, arm=0)
    rod(-17.4, 21, 76, 214); rod(-20.6, 26, -72, 58); rod(-23, 27, -208, -90); rod(30, 6, -190, 40, 1.9); rod(26, 12, 96, 222, 1.8); rod(-27, 2, -60, 150, 1.8)
    for i, (x, z) in enumerate(((-34, 120), (-34, 96), (-34, 74))): fuse([loft([(-3 + 0, z, 5, 10, 0, 2.6, x), (0, z, 5.4, 10.6, 0, 2.6, x), (3, z, 4.4, 9.4, 0, 2.6, x)], L, fine=3), sweep([(x, 0, z), (-27, 2, z)], 2, L)], .35, 3, 3000)
    for i, (x, z, s) in enumerate(((34, 70, 1), (40, 58, 1), (33, 50, 1), (38, 40, 1))): fuse([loft([(4 - 8, z, 6.6, 4.8, 0, 3, x), (6 - 8, z, 7, 5.2, 0, 3, x), (9 - 8, z, 6, 4.4, 0, 3, x)], L, fine=3), sweep([(x, 4 - 6, z), (28, 4, z - 6)], 1.8, L)], .35, 3, 3000)
    for z, R in ((b0 + 6 - 60, 20), (b0 + 6 - 4, 21)):
        cf = 2 * cx + (4 if z > b0 - 20 else 1); rb = 37 if z > b0 - 20 else 34.6; cup(z, R, -1.15, arm=0, lift=8, cf=cf, rb=rb); ux, uf = math.sin(-1.15), math.cos(-1.15); g = [sweep([((rb + 14) * ux + uf * (R + 3) * math.cos(a), cf + (rb + 14) * uf - ux * (R + 3) * math.cos(a), z + (R + 3) * math.sin(a)) for a in [i * PI / 28 for i in range(56)]], 1.6, L, n=14, closed=True)] + [sweep([((rb + 14) * ux + uf * (R + 3) * math.cos(a), cf + (rb + 14) * uf - ux * (R + 3) * math.cos(a), z + (R + 3) * math.sin(a)), ((rb - 1) * ux + uf * (R + 9) * math.cos(a), cf + (rb - 1) * uf - ux * (R + 9) * math.cos(a), z + (R + 9) * math.sin(a))], 1.6, L, n=14) for a in (.6, 2.6, 4.7)]
    sweep(cr([(0, -12, top - 26), (0, -20, top - 20), (0, -22, top + 10), (0, -16, top + 40), (0, -24, top + 72), (0, -50, top + 82), (0, -84, top + 80)], 8), 1.7, L, n=16); lathe([(top + 82 - 9, 5), (top + 82 - 5, 5), (top + 82 - 4, 4)], L, (0, -84, 0), 'z'); lathe([(-3, 6), (0, 6), (1, 5)], BK, (0, -20, 118), 'f') if 0 else None
    sweep([(0, -(r_(20) + 2) - 6 * math.sin(a), 20 + 7 * math.cos(a)) for a in [i * PI / 20 for i in range(41)]], 1.4, L, n=14); fuse([sweep(cr([(0, -r_(-40) + 2, -40), (0, -r_(-40) - 10, -38), (0, -r_(-40) - 20, -44), (0, -r_(-40) - 22, -54)], 6), 3, L), lathe([(-1, 9), (1, 9)], L, (0, -r_(-40), -40), 'f')], .4, 3, 4000)
    # engraving on the bell
    st = mat('engraved', (.26, .15, .05), rough=.5, metal=1., dust=.05); tb = [bell]
    for s in (1, -1):
        for k in range(5): a0 = PI / 2 + s * (.12 + k * .16); seam([(120 * math.cos(a0 + s * .1 * math.sin(t * 5)), 2 * cx + 6 + 120 * math.sin(a0 + s * .1 * math.sin(t * 5)), b0 + 24 + 66 * t - k * 7) for t in [i / 20 for i in range(21)]], tb, (-math.cos(a0), -math.sin(a0), 0), st, .22)
    stamp('CRESCENT CITY', (0, 200, b0 + 66), 8, st, bell, d=(0, -1, 0), lift=.05, font=art.SERI); stamp('New Orleans', (0, 200, b0 + 54), 6, st, bell, d=(0, -1, 0), lift=.05, font=art.SERI)
    COL[:] = [((0, 0, 0), (76, 60, 540)), ((0, 84, -80), (130, 100, 330)), ((0, -70, 315), (30, 170, 50))]
    finish('saxophone', 4096, {}, {'mouth': (0, -200, 283), 'hand_l': (0, 24, 150), 'hand_r': (0, 26, 0), 'strap': (0, -26, 20)}, tags=['prop', 'instrument', 'loot'], notes='Alto saxophone, worn lacquer. Bell faces forward, mouthpiece towards the player.', views=((-.9, -.9, .25), (1, -.6, .3)), px=(900, 1200), zoom=[((0, 30, 20), 110, (-.4, -1, .2)), ((0, 90, 0), 95, (-.5, -1, .7))])

POEM = ['Dear Mama,', '', 'We are fine and eating regular. Do not', 'believe the papers. They have us in four', 'towns the same night, and no car made', 'goes that fast, not even a Ford.', '', 'I have been putting down some verses.', 'He says they rhyme too well to be true.', 'Tell Buster to keep the dog in.', '', 'We will come by when the cotton is up.', 'Leave the porch lamp off if it is not', 'safe.', '', '                       Your']
def typewriter():
    # upright office machine. keyboard at the front (+f)
    start((0, 0, 0)); E = enamel(); N = nickel(); D = dark(); B = bright(); RB = mat('rubber', (.014, .013, .012), (.026, .024, .022), rough=.62, dust=.2, dirt=.5, scratch=.2, smudge=.12); GD = mat('decal', '#b08a3c', '#8c6a28', rough=.35, metal=.7, dust=.1); ST = bright()
    prof = [(176, 12), (177, 24), (160, 34), (128, 46), (106, 58), (96, 74), (90, 110), (80, 150), (66, 176), (46, 188), (-146, 188), (-160, 178), (-166, 160), (-168, 12)]; pr = cr(prof[:12], 5) + [(-166, 160), (-168, 12)]
    for s in (1, -1):
        p = plate(pr, 9, E, x=s * 138, bevel=2.4, seg=5); cut(p, plate(cr([(70, 60), (66, 120), (40, 160), (-20, 164), (-110, 164), (-138, 140), (-140, 60), (-120, 40), (40, 40)], 6, True), 40, D, x=s * 138, keep=False)); p['bevel'] = .8
        plate(cr([(72, 58), (68, 121), (41, 162), (-20, 166), (-111, 166), (-140, 141), (-142, 59), (-121, 38), (41, 38)], 6, True), 1, E, x=s * 134.6); [lathe([(0, 9), (1, 11), (9, 11), (11, 9)], RB, (s * 132, f, 0), 'z') for f in (150, -140)]
        seam([(s * 160, f, z) for f, z in cr([(166, 24), (128, 40), (100, 52), (88, 74), (80, 116), (70, 156), (44, 180), (-140, 180), (-158, 160), (-160, 24), (0, 20)], 7, True)], p, (-s, 0, 0), GD, .3)
    box((0, -164, 96), (268, 6, 164), E, bevel=2); box((0, 172, 17), (276, 9, 15), E, bevel=2.4, seg=4); box((0, 0, 14), (268, 330, 4), E, bevel=1); sl = plate([(166, 18), (90, 44), (90, 47), (166, 21)], 266, E)
    # front plate with the type basket opening, lettering in gold
    a = [(-134, 58), (134, 58), (134, 150), (110, 154), (100, 150)] + [(100 * math.cos(t), 150 - 62 * math.sin(t)) for t in [i * PI / 40 for i in range(1, 40)]] + [(-100, 150), (-110, 154), (-134, 150)]; fp = prism(a, 88, 92, E, 'f', bevel=1.2); stamp('WHITCOMB', (0, 200, 74), 15, GD, fp, d=(0, -1, 0), lift=.06, font=art.SERB); [stamp(t, (x, 200, 100), 7, GD, fp, d=(0, -1, 0), lift=.06, font=art.SERI) for t, x in (('Standard', -112), ('No. 6', 113))]
    seam([(103.5 * math.cos(t), 200, 150 - 65.5 * math.sin(t)) for t in [i * PI / 40 for i in range(1, 40)]], fp, (0, -1, 0), GD, .3)
    # type basket: 42 bars fanned from the segment
    sg = prism([(66 * math.cos(t), 146 - 56 * math.sin(t)) for t in [i * PI / 40 for i in range(41)]] + [(40 * math.cos(t), 146 - 32 * math.sin(t)) for t in [PI - i * PI / 40 for i in range(41)]], 2, 12, B, 'f', bevel=.6)
    for i in range(42):
        t = .16 + (PI - .32) * i / 41; c, s = math.cos(t), math.sin(t); a0 = Vector((50 * c, 8, 146 - 42 * s)); a1 = Vector((90 * c, 74, 162 - 52 * s)); dn = (a1 - a0).normalized(); sd = dn.cross(Vector((c, 0, -s))).normalized(); nn = sd.cross(dn); mid = a0.lerp(a1, .5) - nn * 2; q = [a0, mid, a1]
        v = [tuple(p + sd * x * .62 + nn * y * 2.) for p in cr([tuple(w) for w in q], 5) for x, y in ((-1, -1), (1, -1), (1, 1), (-1, 1)) for p in (Vector(p),)]; m = len(v) // 4; add(v, [(j * 4 + k, j * 4 + (k + 1) % 4, (j + 1) * 4 + (k + 1) % 4, (j + 1) * 4 + k) for j in range(m - 1) for k in range(4)] + [(0, 1, 2, 3), tuple(range(m * 4 - 4, m * 4))], ST, node='', small=True, bevel=.2, seg=1)
        o = box((0, 0, 0), (2.4, 4, 9), B, bevel=.5, small=True); R3 = Matrix((sd, dn, nn)).transposed(); M = Matrix.Translation(Vector(P(*(a1 + nn * 2)))) @ (Matrix.Diagonal((1, -1, 1, 1)) @ R3.to_4x4() @ Matrix.Diagonal((1, -1, 1, 1))); transform(o, M)
    # ribbon spools and ribbon through the type guide
    RI = mat('ribbon', (.012, .011, .013), (.04, .012, .012), rough=.9, weave=.6, dust=.05)
    for s in (1, -1): x = s * 104; lathe([(160, 25), (161, 26), (162, 25), (162, 8)], N, (x, 44, 0), 'z', n=72); lathe([(162, 19), (173, 19)], RI, (x, 44, 0), 'z', n=64); sp = lathe([(173, 6), (173, 26), (174, 27), (175.4, 26.4), (175.4, 7), (179, 6), (180, 4), (180, 0)], N, (x, 44, 0), 'z', n=72); cut(sp, *[cyl(170, 190, 4.4, D, (x + 16.4 * math.cos(q), 44 + 16.4 * math.sin(q), 0), 'z', keep=False) for q in [i * 2 * PI / 5 for i in range(5)]]); v = [(s * 86, 37), (s * 60, 14), (s * 30, -24), (s * 12, -32), (0, -32.6)]; rb = [(x_, f_, z_ + d_) for x_, f_ in v for d_, z_ in ((-5.6, 0), (5.6, 0)) for z_ in (168 + (18 if abs(x_) < 40 else 6 if abs(x_) < 70 else 0),)]; add(rb, [(j * 2, j * 2 + 1, j * 2 + 3, j * 2 + 2) for j in range(len(v) - 1)], RI, solid=False, thick=.3)
    fuse([box((s * 6.6, -31, 186), (2, 3, 16), N, bevel=.6) for s in (1, -1)] + [box((0, -29, 178), (15, 4, 4), N, bevel=.8)], .3, 2, 2500)
    # keys: four stepped rows, nickel rims, printed legends
    KEY = mat('keytop', '#e3dcc6', '#d6cdb2', rough=.12, dust=.05, dirt=.7, smudge=.14, scratch=.2); LG = mat('legend', '#17130f', rough=.3, dust=.03); rows = ['234567890-', 'QWERTYUIOP', 'ASDFGHJKL;', 'ZXCVBNM,./']; k = 0
    def key(x, f, z, t, r=7.4, mt=None):
        nonlocal k; lathe([(-3.4, 5), (-3, r - .6), (-1.6, r + .5), (.8, r + .5), (1.5, r), (1.4, r - .7)], N, (x, f, z), 'z', n=48, node='keys'); kt = lathe([(.8, r - .5), (1.3, r - 1.4), (1.4, r - 3), (1.1, 0)], mt or KEY, (x, f, z), 'z', n=40, node='keys'); 
        if t: stamp(t, (x, f, z + 20), 8.4 if len(t) == 1 else 3., LG, kt, d=(0, 0, -1), up=(0, -1, 0), node='keys', lift=.05)
        a = plate([(f - .9, z - 3), (f + .9, z - 3), (f + 1.4, z - 14), (90, 60 + (z - 56) * .25), (90, 54 + (z - 56) * .25), (f - 2, z - 18)], 1.5, ST, x=x, node='keys', small=True); k += 1
    for j, row in enumerate(rows):
        f = 98 + j * 19.2; z = 92 - j * 11.4; off = -90 + (0, 4.8, 9.6, 14.4)[j]
        for i, ch in enumerate(row): key(off + i * 19.2, f, z, ch)
    key(-108, 158, 57.4, 'SHIFT', 8.6, KEY); key(108 + 8, 158, 57.4, 'SHIFT', 8.6, KEY); key(-106, 137, 69, 'LOCK', 7.4, KEY); key(112, 98, 92, 'BACK', 7.4, KEY); key(-110, 98, 92, 'TAB', 7.4, KEY); sb = fuse([loft([(171, 49, 66, 3.6, 0, 4), (174, 49.6, 70, 4.6, 0, 4), (183, 49.6, 70, 4.6, 0, 4), (186, 49, 66, 3.4, 0, 4)], E, fine=3)], .5, 3, 7000, node='keys'); [sweep([(s * 56, 178, 46), (s * 56, 166, 34), (s * 56, 120, 34)], 2, ST, n=14) for s in (1, -1)]
    # carriage: rails, platen, knobs, return lever, paper table, scale
    CR = 'carriage'; zp, fp_ = 222, -58
    for f, z in ((-96, 192), (-28, 192)): box((0, f, z), (290, 9, 8), N, bevel=1, node=CR)
    for s in (1, -1): plate(cr([(-104, 188), (-108, 220), (-92, 246), (-62, 250), (-34, 238), (-22, 206), (-26, 188)], 6, True), 5, E, x=s * 137, bevel=1.4, node=CR, seg=4)
    cyl(-131, 131, 19.6, RB, (0, fp_, zp), 'x', ch=1, n=96, node='platen'); cyl(-160, 160, 4, N, (0, fp_, zp), 'x', node='platen')
    for s in (1, -1): p = [(s * 143, 6), (s * 144, 16), (s * 146, 18.4)] + [(s * (147 + i * 2), 18.4 - .5 * (i % 2)) for i in range(7)] + [(s * 161, 17.6), (s * 163, 14), (s * 163.6, 0)]; lathe(p, E, (0, fp_, zp), 'x', n=72, node='platen'); [cyl(s * 147, s * 160, 1.1, E, (0, fp_ + 18.2 * math.cos(q), zp + 18.2 * math.sin(q)), 'x', n=10, node='platen', small=True) for q in [i * PI / 18 for i in range(36)]] if s > 0 else [cyl(-160, -147, 1.1, E, (0, fp_ + 18.2 * math.cos(q), zp + 18.2 * math.sin(q)), 'x', n=10, node='platen', small=True) for q in [i * PI / 18 for i in range(36)]]
    fuse([sweep(cr([(-140, -40, 236), (-146, -20, 244), (-150, 6, 248), (-150, 34, 250), (-146, 46, 251)], 7), 2.6, N), lathe([(-150 + 4, 7), (-150 + 9, 7)], N, (0, -40, 236), 'x')], .4, 3, 6000, node=CR); pt = grid(lambda u, v: ((u - .5) * 236, -84 - 34 * v - 4 * math.sin(v * PI), 234 + 62 * v), 30, 12, E, thick=1.6, node=CR); cyl(-128, 128, 2, N, (0, -86, 238), 'x', node=CR)
    cyl(-126, 126, 1.8, N, (0, -36, 246), 'x', node=CR); [cyl(x - 9, x + 9, 4.2, RB, (0, -36, 246), 'x', node=CR) for x in (-70, 70)]; [sweep([(s * 126, -36, 246), (s * 131, -46, 240)], 1.8, N, node=CR) for s in (1, -1)]; sc = box((0, -34, 208), (250, 1.4, 9), N, bevel=.3, node=CR); [box((-120 + i * 2.54 * 1.25, -33.2, 210 if i % 5 else 209), (.4, .5, 3 if i % 5 else 5), LG, small=True, node=CR) for i in range(76)]
    lathe([(-128, 13), (-127, 14), (-110, 14), (-109, 13)], N, (0, -150, 196), 'x') if 0 else None; bl = dome(17, 12, N, (0, -120, 176), 'z', n=64)
    # a letter half written, curling back over the table
    i = art.Image.new('RGB', (1700, 2200), (255, 255, 255)); d = art.ImageDraw.Draw(i); rn = np.random.default_rng(2); ff = art.ft('/usr/share/fonts/truetype/freefont/FreeMonoBold.ttf', 50)
    for r, t in enumerate(POEM):
        for q, ch in enumerate(t): g = int(30 + 60 * rn.random()); d.text((210 + q * 30.6 + rn.normal(0, 1), 260 + r * 74 + rn.normal(0, 1.6)), ch, (g, g, g + 6), ff)
    PG = paper('letter', art.save(art.age(i, 7, .12, (246, 240, 222), .1), 'letter'), ao=.02); lh = 26 * 0 + (260 + 15 * 74 + 30) / 2200 * 279
    def sheet(u, v):          # v 0 at the typing line, 1 at the top edge
        s = v * lh; R = 20.2; a1 = 1.35; 
        if s < R * a1: a = s / R; f, z = fp_ + R * math.cos(a), zp + R * math.sin(a)
        else: q = s - R * a1; a = a1; f0, z0 = fp_ + R * math.cos(a), zp + R * math.sin(a); th = .34 + q * .0042; f, z = f0 - q * math.sin(th) * .92, z0 + q * math.cos(th * .9)
        return (u - .5) * 216 + 6, f - 2 * math.sin(u * PI) * v ** 2, z
    pg = grid(sheet, 40, 80, PG, thick=.12, node=CR); g = np.array([(i_ / 40, 1 - lh / 279 + lh / 279 * (j_ / 80)) for j_ in range(81) for i_ in range(41)]); pg.data.attributes.new('flat', 'FLOAT2', 'POINT').data.foreach_set('vector', g.astype('f').ravel()); PROJ[pg.name] = 'flat'
    COL[:] = [((0, 0, 100), (290, 340, 190)), ((0, -60, 225), (326, 110, 70))]
    finish('typewriter', 4096, {CR: (0, -60, 192), 'platen': (0, fp_, zp), 'keys': (0, 130, 60)}, {'paper': (0, -100, 330)}, tags=['prop', 'loot', 'interactive'], notes='Upright office typewriter with a letter in it. carriage slides along X (platen follows it), platen turns about X.', views=((-.7, -1, .75), (1, -.9, .6)), px=(1100, 950), zoom=[((0, 128, 75), 95, (-.3, -1, 1)), ((0, 20, 170), 110, (-.4, -.9, 1.1))])
ALL = dict(telephone=telephone, camera=camera, saxophone=saxophone, typewriter=typewriter)
if __name__ == '__main__': run(ALL, sys.argv[1:])
