"""Knife, bat, dynamite, petrol bottle, gas grenade and ammunition."""
import sys, math, os
sys.path.insert(0, os.path.dirname(__file__))
from wkit import *
import art
V2 = dict(views=((-1, -.3, .5), (.8, -1, .6)))

def knife():
    # hunting knife with a clip point: root in the grip, blade forward
    start((0, 0, 0)); ZONES[:] = [(0, 220, 8, 40, .15), (0, -50, 0, 40, .3)]; D = dark()
    BL = mat('blade', (.56, .56, .55), (.44, .44, .43), rough=.2, metal=1., var=60, scratch=.7, dust=.02, dirt=.5, spots='#5d4025', spot_amt=.22, smudge=.14, bump=.03, bump_scale=2400, bump_stretch=(1, .03, 1)); BR = brass()
    n = 90; V = []; m = 14
    for i in range(n + 1):
        t = i / n; f = 62 + 178 * t; top = 13.6 if t < .56 else 13.6 - 17.5 * ((t - .56) / .44) ** 1.0 + 6.2 * math.sin(PI * (t - .56) / .44) * -.55; bot = -15.5 if t < .5 else -15.5 + 13.2 * ((t - .5) / .5) ** 2.3
        if t == 1: top = bot = -3.2
        top = max(top, bot + .05); h = top - bot; th = 2.5 * (1 - .55 * t) * min(1, (1 - t) * 9 + .02); gz = bot + min(h * .62, 17); sw = 0 if t < .56 else min(1, (t - .56) * 9); ft = th * (1 - .82 * sw)
        fu = .55 * min(1, max(0, (t - .02) * 20)) * min(1, max(0, (.60 - t) * 12)); fz = top - 5.4
        prof = [(0.06, bot), (th * .16, bot + min(1.0, h * .1)), (th * .98, gz), (th, gz + (top - gz) * .15), (th, fz - 2.6 if t < .62 else gz + (top - gz) * .3), (th - fu, fz - 1.2 if t < .62 else gz + (top - gz) * .5), (th - fu, fz + 1.2 if t < .62 else gz + (top - gz) * .7), (th, fz + 2.6 if t < .62 else gz + (top - gz) * .85), (max(.12, ft), top)]
        V += [(x, f, z) for x, z in prof] + [(-x, f, z) for x, z in reversed(prof)]
    k = 18; add(V, [(i * k + j, i * k + (j + 1) % k, (i + 1) * k + (j + 1) % k, (i + 1) * k + j) for i in range(n) for j in range(k)] + [list(range(k)), list(range(n * k, (n + 1) * k))], BL, sharp=9)
    box((0, 57, 0), (5, 12, 26), BL, bevel=.4)
    fuse([loft([(48, 0, 6.4, 13.6, 0, 3), (52, 0, 7, 15, 0, 3), (55, 0, 7, 15, 0, 3)], BR), sweep([(0, 52, z) for z in (-14, -20, -25)] + [(0, 53.6, -28.4)], 3.1, BR), sweep([(0, 52, z) for z in (14, 19, 23)] + [(0, 53, 25.6)], 3, BR), lathe(cr([(-4, 0), (-3, 3.2), (0, 4.3), (3, 3.2), (4, 0)], 4), BR, (0, 54, -29), 'z'), lathe(cr([(-4, 0), (-3, 3), (0, 4), (3, 3), (4, 0)], 4), BR, (0, 53.4, 26.4), 'z')], .35, 4, 9000)
    # stacked leather washers, polished by the hand, with fibre and brass spacers
    le = mat('washer', '#4a2814', '#6e4122', rough=.36, var=90, stretch=(1, 3, 1), bump=.12, bump_scale=1200, wear='#91602f', wear_metal=0., wear_rough=.4, wear_amt=.35, smudge=.16, dust=.03, dirt=.8); red = mat('fibre', '#5d1712', rough=.45, dust=.04); bk = black(); r = np.random.default_rng(4)
    def sec(f): t = (f + 52) / 100; w = 10.6 + 1.6 * math.sin(PI * t) + .7 * math.sin(t * 12); return w * .86, w * 1.24
    f = 48; i = 0
    while f > -50:
        sp = i in (0, 1, 2, 3) or f < -44; th = 1.3 if sp else 3.7 + r.random() * .9; m_ = (bk, BR, red, bk)[i % 4] if sp else le; g = f - th; j = r.random() * .22 - (0 if not sp else .05); w0, h0 = sec(f); w1, h1 = sec(g); e = .28
        loft([(f, 0, w0 - e + j, h0 - e + j, 0, 2.3), (f - .25, 0, w0 + j, h0 + j, 0, 2.3), (g + .25, 0, w1 + j, h1 + j, 0, 2.3), (g, 0, w1 - e + j, h1 - e + j, 0, 2.3)], m_, n=56); f = g; i += 1
    loft([(f, 0, 9.4, 13.8, 0, 2.6), (f - 2, 0, 10.4, 15.2, 0, 2.6), (f - 12, 0, 10.8, 16, 0, 2.6), (f - 16, 0, 9.6, 14.6, 0, 2.6), (f - 18, 0, 6, 10, 0, 2.4)], nickel(), fine=4, n=64); lathe([(0, 3.4), (-1, 3.2), (-1.4, 0)], BR, (0, f - 18, 0), small=True)
    stamp('CADDO CUTLERY', (20, 90, 6.6 - 5), 3.2, kitstamp(), [ob(PARTS[0])], d=(-1, 0, 0))
    finish('knife', 2048, {}, {'tip': (0, 240, -3), 'hand_l': (0, -20, 0)}, tags=['weapon', 'melee'], notes='Hunting knife, 178 mm clip point blade, leather washer grip.', zoom=[((0, 60, 0), 45, (-1, .1, .5)), ((0, 170, 0), 55, (-1, -.3, .3))], **V2)

def bat():
    # 34 inch ash bat, handle at the origin
    start((0, 0, 0)); ZONES[:] = [(0, 610, 0, 110, .25), (0, -110, 0, 40, .3)]
    img = art.label('batlabel', 1000, 460, [('LONE STAR', art.SERB, .1, .42, .62, None), ('SECOND GROWTH', art.SAN, .48, .60, .5, None), ('ASH', art.SERB, .64, .86, .2, None)], bg=(255, 255, 255), ink=(34, 18, 8), border=False, stain=0, wear=.5, tone=(255, 255, 255))
    W = mat('ash', '#a9783f', '#c79a5c', rough=.42, var=55, stretch=(1, .035, 1), wood=.75, contrast=(.3, .7), wear='#6d4a28', wear_metal=0., wear_amt=.3, wear_rough=.7, scratch=.6, dust=.16, dirt=.3, bump=.05, smudge=.2, spots='#4a3420', spot_amt=.35)
    pr = cr([(-150, 0), (-149, 14), (-145, 22), (-138, 24), (-131, 20.6), (-124, 14.6), (-112, 12.6), (-60, 12.2), (40, 12.8), (150, 15.4), (260, 20.4), (370, 26.4), (470, 30.4), (560, 32.2), (650, 32.4), (690, 31), (707, 26), (713, 15), (714, 0)], 9); o = lathe(pr, W, n=128)
    rng = np.random.default_rng(6); dents = [(rng.uniform(480, 690), rng.uniform(0, 6.28), rng.uniform(5, 15), rng.uniform(.25, .9)) for _ in range(46)]
    for v in o.data.vertices:
        x, f, z = v.co.x * 1000, -v.co.y * 1000, v.co.z * 1000; a = math.atan2(z, x); r = math.hypot(x, z)
        if r < 1: continue
        d = 0
        for df, da, dr, dd in dents: q = ((f - df) / dr) ** 2 + (((a - da + PI) % (2 * PI) - PI) * r / dr * 1.6) ** 2; d += dd * max(0, 1 - q) ** 2
        k = (r - d) / r; v.co.x *= k; v.co.z *= k
    BT = mat('burn', '#4a2c14', rough=.6, dust=.1); t = bvh([o]); 
    LB = mat('batprint', '#a9783f', '#c79a5c', rough=.42, var=55, stretch=(1, .035, 1), wood=.75, contrast=(.3, .7), wear='#6d4a28', wear_metal=0., wear_amt=.3, wear_rough=.7, scratch=.6, dust=.16, dirt=.3, bump=.05, smudge=.2, spots='#4a3420', spot_amt=.35, image=img, multiply=True)
    def lab(u, v): f = 372 + 116 * u; a = PI / 2 + (.5 - v) * 1.75; h = hit(t, math.cos(a) * 80, f, math.sin(a) * 80, (-math.cos(a), 0, -math.sin(a))); return tuple(h[0] + h[1] * .06)
    lb = grid(lab, 40, 24, LB, proj=None); PROJ[lb.name] = lambda c: ((c[:, 1] - 372) / 116, .5 - (np.arctan2(c[:, 2], c[:, 0]) - PI / 2) / 1.75)
    if lb.data.polygons[0].normal.z < 0: lb.data.flip_normals()
    tape = mat('tape', '#3b3730', '#57503f', rough=.88, var=140, bump=.12, bump_scale=900, dust=.35, wear='#8a7f68', wear_metal=0., wear_rough=.9, wear_amt=.4, weave=.9, edge=.6)
    def g(u, v):
        n = 15; a = u * n * 2 * PI; f = -112 + 205 * (u * .95 + v * .062) + 1.2 * math.sin(a * .5); r = float(np.interp(f, [-124, -112, -60, 40, 150], [14.6, 12.6, 12.2, 12.8, 15.4])) + .45 + .7 * (1 - v) ** 2 + .13 * math.sin(a * 5 + v * 5); return r * math.cos(a), f, r * math.sin(a)
    grid(g, 15 * 48, 6, tape, thick=.3)
    COL[:] = [((0, 60, 0), (40, 420, 40)), ((0, 490, 0), (65, 450, 65))]
    finish('bat', 2048, {}, {'tip': (0, 700, 0), 'hand_l': (0, -90, 0)}, tags=['weapon', 'melee'], notes='34 inch ash bat, cloth taped handle, dented barrel.', px=(1300, 500), views=((-1, -.2, .4), (.6, -1, .5)), zoom=[((0, 430, 0), 110, (-.4, .1, 1)), ((0, -20, 0), 110, (-1, .2, .5))])

def _stick(node='', o=(0, 0), ang=0, img=None, seed=0):
    """One cartridge of dynamite along z, 32 x 200 mm, folded paper ends."""
    PA = bpy.data.materials.get('waxpaper') or mat('waxpaper', '#cfa368', '#b3854b', rough=.38, var=35, contrast=(.3, .7), image=img, multiply=True, bump=.18, bump_scale=420, bump_stretch=(1, 1, .3), dust=.1, dirt=.8, smudge=.15, wear='#d9b98a', wear_metal=0., wear_amt=.3, wear_rough=.6)
    r = np.random.default_rng(seed); a1, a2, a3 = r.random(3) * 6.28; n = 96; V = []; pr = [(-1.6, 4), (-1.2, 9), (.4, 13.6), (2.6, 15.6), (6, 16)] + [(6 + i * 7.83, 16) for i in range(1, 24)] + [(194, 16), (197.4, 15.6), (199.6, 13.6), (201.2, 9), (201.6, 4)]
    for z, R in pr:
        end = max(0, 1 - min(z + 2, 202 - z) / 9)
        for i in range(n):
            a = 2 * PI * i / n; q = R + .16 * math.sin(3 * a + z * .05 + a1) + .12 * math.sin(7 * a - z * .11 + a2) + end * .75 * (abs(math.sin(a * 4.5 + a3)) * 2 - 1) * (R / 16) + (.35 if (a + z * .001) % 6.283 < 3 else 0) * (1 - end); V.append((o[0] + q * math.cos(a + ang), o[1] + q * math.sin(a + ang), z + end * .7 * math.sin(a * 9 + a3)))
    m = len(pr); q = wrap(o[0], o[1], 0, 200, 0); fs = [(j * n + i, j * n + (i + 1) % n, (j + 1) * n + (i + 1) % n, (j + 1) * n + i) for j in range(m - 1) for i in range(n)] + [list(range(n)), list(range((m - 1) * n, m * n))]
    return add(V, fs, PA, node=node, proj=wrap(o[0], o[1], 0, 200, (PI / 2 - ang) + 1.4), sharp=50)
def _dynlabel():
    i = art.Image.new('RGB', (1004, 2000), (255, 255, 255)); d = art.ImageDraw.Draw(i); rd = (140, 26, 18)
    for x0 in (30, 532):
        d.rectangle([x0, 520, x0 + 440, 1480], outline=rd, width=10); art.fit(d, (x0 + 30, 560, x0 + 410, 640), 'RED RIVER', art.SERB, rd, img=i); art.fit(d, (x0 + 30, 660, x0 + 410, 710), 'POWDER WORKS', art.SAN, rd, img=i); art.fit(d, (x0 + 24, 770, x0 + 416, 900), 'HIGH', art.COND, rd, img=i); art.fit(d, (x0 + 24, 920, x0 + 416, 1050), 'EXPLOSIVE', art.COND, rd, img=i); art.fit(d, (x0 + 24, 1090, x0 + 416, 1230), 'DANGER', art.COND, rd, img=i); art.fit(d, (x0 + 60, 1270, x0 + 380, 1320), '40 PER CENT', art.SAN, rd, img=i); art.fit(d, (x0 + 60, 1350, x0 + 380, 1390), 'DENISON, TEXAS', art.SERB, rd, img=i); art.fit(d, (x0 + 60, 1410, x0 + 380, 1450), 'KEEP FROM FIRE', art.SAN, rd, img=i)
    return art.save(art.age(i, 3, .2, (255, 255, 255), .5), 'dynlabel')
def _fuse(pts, node='fuse'):
    fm = mat('fuse', '#c9bfa4', '#a89a78', rough=.9, var=300, bump=.2, dust=.15, dirt=.8); rope(cr(pts, 10), 2.7, fm, strands=4, lay=2.6, node=node, small=True); e = Vector(pts[-1]); ch = mat('char', '#15120f', '#3a332a', rough=.95, bump=.5, dust=0); d = (Vector(pts[-1]) - Vector(pts[-2])).normalized()
    sweep([tuple(e - d * 5), tuple(e), tuple(e + d * 1.6)], 2.95, ch, n=20, node=node, taper=[1, 1, .7], small=True)
def dynamite():
    # one stick, standing; held at the middle
    start((0, 0, 100)); img = _dynlabel(); _stick(img=img, seed=2); cp = mat('capcopper', (.52, .26, .14), (.36, .17, .09), rough=.36, metal=1., scratch=.4, dirt=.7); cyl(196, 208, 3.6, cp, axis='z'); lathe([(206, 3.6), (208.4, 3.1), (210, 3.6), (214, 3.6), (214.4, 3)], cp, axis='z')
    _fuse([(0, 0, 210), (1, 1, 226), (7, -4, 246), (20, -14, 262), (30, -30, 262), (30, -46, 252)])
    finish('dynamite', 2048, {'fuse': (0, 0, 212)}, {'muzzle': (31, -50, 249), 'fuse_tip': (31, -50, 249), 'hand_r': (0, 0, 100)}, tags=['weapon', 'thrown', 'explosive'], notes='One stick, 200 x 32 mm. Put sparks at fuse_tip and scale the fuse node down in Z as it burns.', views=((-1, -.6, .35), (.6, -1, .8)), px=(900, 1000), zoom=[((0, 0, 195), 32, (-1, -.8, .7))])
def dynamite_bundle():
    start((0, 0, 100)); img = _dynlabel(); R = 16.6; c = [(0, 0)] + [(2 * R * math.cos(i * PI / 3 + .1), 2 * R * math.sin(i * PI / 3 + .1)) for i in range(6)]
    for i, o in enumerate(c): _stick(o=o, ang=i * 2.1, img=img, seed=i + 1)
    tw = mat('twine', '#8d6f45', '#6d5230', rough=.95, var=300, bump=.6, bump_scale=1600, dust=.2, dirt=.9)
    for z0 in (46, 150):
        for t in range(3):
            hull = [(math.cos(a) * (2 * R + 16.8 - 2.5 * (1 - abs(math.cos(3 * (a - .1))))), math.sin(a) * (2 * R + 16.8 - 2.5 * (1 - abs(math.cos(3 * (a - .1))))), z0 + t * 3.3 + 1.4 * math.sin(a + t)) for a in [i * PI / 48 for i in range(97)]]; rope(hull, 1.75, tw, small=t > 0)
        a = .1; b = [(math.cos(a) * 52, math.sin(a) * 52, z0 + 3)]; [rope(cr([b[0], (b[0][0] + 5, b[0][1] + s * 9, z0 + 10), (b[0][0] + 3, b[0][1] + s * 22, z0 + 1), (b[0][0] + 1, b[0][1] + s * 30, z0 - 16)], 8), 1.6, tw, small=True) for s in (1, -1)]; lathe(cr([(-4, 0), (-3, 3.4), (0, 4.6), (3, 3.4), (4, 0)], 4), tw, (b[0][0] + 1, b[0][1], z0 + 4), 'z', small=True)
    cp = mat('capcopper', (.52, .26, .14), (.36, .17, .09), rough=.36, metal=1., scratch=.4, dirt=.7); cyl(196, 212, 3.6, cp, axis='z'); _fuse([(0, 0, 208), (1, 2, 232), (12, -8, 262), (34, -22, 276), (54, -40, 266), (62, -58, 246)])
    finish('dynamite_bundle', 2048, {'fuse': (0, 0, 212)}, {'fuse_tip': (63, -62, 242), 'hand_r': (0, 0, 100)}, tags=['weapon', 'thrown', 'explosive', 'prop'], notes='Seven sticks tied with twine, for safes and rail lines.', views=((-1, -.6, .5), (.6, -1, .8)), px=(900, 900), zoom=[((0, 0, 170), 70, (-1, -.8, .7))])

def bottle(prof, wall=2.4, col=(.75, .82, .78), alpha=.2, name='glass', liquid=None, level=0, liqcol=(.3, .12, .03), n=96, base=0):
    """Blown bottle along z. prof [(z, r)] outside; liquid fills to level (mm)."""
    G_ = clear(name, col, alpha, .04); lathe(cr(prof, 6), G_, axis='z', n=n)
    inner = [(z, max(.5, r - wall)) for z, r in cr(prof, 6) if z > prof[0][0] + 5]; 
    if liquid:
        L = clear(liquid, liqcol, .72, .02); q = [(z, r) for z, r in inner if z < level]; r1 = q[-1][1]; lathe([(q[0][0], 0)] + q + [(level, r1), (level + .6, r1 + .3), (level, r1 - 1.2), (level, 0)], L, axis='z', n=64)
def molotov():
    start((0, 0, 95)); ZONES[:] = []
    bottle([(4, 0), (3, 18), (0, 27), (1.4, 33), (6, 35.6), (30, 36), (110, 36), (128, 34.6), (146, 27), (164, 18), (184, 14.4), (216, 13.4), (219, 14.8), (222, 15.4), (230, 15.4), (233, 14.6), (233.6, 12), (232, 10)], col=(.09, .04, .008), alpha=.6, name='glass_brown', liquid='glass_petrol', level=118, liqcol=(.3, .12, .015))
    img = art.label('beer', 1100, 760, [('CADDO', art.SERB, .12, .42, .62, (150, 30, 20)), ('DRY GINGER ALE', art.SAN, .5, .62, .7, None), ('BOTTLED IN SHREVEPORT LA.', art.SERB, .74, .82, .62, None)], bg=(230, 214, 170), stain=.8, wear=.9, seed=5)
    PA = paper('wetlabel', img, spots='#3f2c18', spot_amt=.5); rng = np.random.default_rng(3); jag = rng.random(60)
    a0 = PI - 1.15
    def lab(u, v): e = 1.2 * jag[int(u * 40)] * (1 if v > .5 else -1) * (abs(v - .5) * 2) ** 6; a = a0 + u * 2.3; r = 36.35 + .5 * max(0, u - .85) ** 1 * 20 * v; return r * math.cos(a), r * math.sin(a), 40 + 56 * v + e * 2
    grid(lab, 60, 20, PA, thick=.12, proj=lambda c: (1 - (np.arctan2(-c[:, 1], -c[:, 0]) + 1.15) / 2.3, (c[:, 2] - 40) / 56))
    RG = mat('rag', '#a3957a', '#7a6b50', rough=.93, var=30, weave=.75, bump=.08, dust=.1, dirt=.9, spots='#4a3115', spot_amt=.7); 
    cloth_strand([(0, 0, 90), (2, 1, 150), (0, 0, 190), (0, 0, 226), (0, 0, 236)], 10.2, RG, folds=5, amp=.42, taper=[.6, .7, .8, .95, 1.], n=72, fine=9, seed=2)
    def flap(ang, ln, w0, w1, sd):           # each end of the rag folds over the lip and hangs
        r = np.random.default_rng(sd).random(6) * 6.28; pt = cr([(-3, 224), (0, 236), (7, 246), (16, 243), (21, 228), (23, 228 - ln * .4), (27, 228 - ln * .75), (27, 228 - ln)], 12); m_ = len(pt) - 1; ca, sa = math.cos(ang), math.sin(ang)
        def fn(u, v):
            k = min(m_, int(v * m_)); a, b = pt[k]; a2, b2 = pt[min(m_, k + 1)]; a1, b1 = pt[max(0, k - 1)]; d = math.hypot(a2 - a1, b2 - b1) or 1; nx, nz = (b1 - b2) / -d, (a2 - a1) / d; nx, nz = -nx, nz
            q = v ** 1.3; W = w0 + (w1 - w0) * q; s = (u - .5) * W; A = (1 - q) * 4.6 + 2.2; o = A * math.sin(u * 2 * PI * (2.6 - q * .9) + r[0] + v * 2.4) + 1.2 * math.sin(u * 14 + v * 9 + r[1]) * (1 - .4 * q); fr = (1.6 * math.sin(u * 83) + 2.2 * math.sin(u * 31 + r[2])) * (1 if v == 1 else 0); a += nx * o; b += nz * o + fr + (5 * math.sin(u * 3 + r[3])) * q; a = max(a, 0 if b > 234 else 15.5); s += 2.4 * math.sin(v * 5 + r[4]); return a * ca - s * sa, a * sa + s * ca, b
        grid(fn, 60, m_, RG, thick=.9, sharp=180)
    flap(2.5, 92, 22, 50, 3); flap(-.5, 66, 20, 44, 5)
    rope([(math.cos(a) * 14.7, math.sin(a) * 14.7, 214 - 3.2 * a / 6.28 + .3 * math.sin(a * 2)) for a in [i * PI / 30 for i in range(181)]], 1.3, mat('twine', '#8d6f45', '#6d5230', rough=.95, var=300, bump=.6, dust=.2, dirt=.9), small=True)
    finish('molotov', 2048, {}, {'flame': (-28, 12, 262), 'hand_r': (0, 0, 80)}, tags=['weapon', 'thrown', 'fire'], notes='Beer bottle of petrol with a rag. Materials glass_brown and glass_petrol are constant and see-through; use the flame socket for fire.', views=((-1, -.6, .35), (.6, -1, .6)), px=(900, 1100), zoom=[((-10, 0, 225), 45, (-1, -.8, .5))])

def tear_gas():
    # burning type gas grenade, 60 x 150 mm
    start((0, 0, 72)); ZONES[:] = [(0, 0, 0, 40, .3), (0, 0, 140, 36, .3)]; B = bright(); st = kitstamp(); D = dark()
    i = art.Image.new('RGB', (1900, 1100), (255, 255, 255)); d = art.ImageDraw.Draw(i); rd = (120, 22, 16); bk = (24, 24, 22); d.rectangle([0, 120, 1900, 230], fill=rd)
    for x in (60, 1010): art.fit(d, (x, 290, x + 830, 480), 'TEAR GAS', art.COND, bk, img=i); art.fit(d, (x + 60, 520, x + 770, 590), 'C-N  BURNING TYPE', art.SAN, bk, img=i); art.fit(d, (x + 60, 640, x + 770, 690), 'GULF CHEMICAL LABORATORIES', art.SAN, bk, img=i); art.fit(d, (x + 120, 740, x + 710, 785), 'THROW AT ONCE. DO NOT HOLD.', art.SAN, rd, img=i); art.fit(d, (x + 200, 850, x + 640, 890), 'LOT 7   1932', art.SAN, bk, img=i)
    img = art.save(art.age(i, 9, .1, (255, 255, 255), .7), 'gaslabel'); PT = mat('graypaint', '#7f8580', '#6b716c', rough=.45, var=30, image=img, multiply=True, wear='#6e6a60', wear_amt=.75, wear_metal=.6, wear_rough=.5, scratch=.6, dust=.15, dirt=.8, spots='#5a3a22', spot_amt=.4, edge=1.2, smudge=.12, bump=.05)
    pr = [(4, 0), (4, 27), (1.2, 28.4), (0, 29.4), (0, 30.6), (1, 31.2), (2.4, 31.2), (3.4, 30.4)] + [(4 + i, 30) for i in range(1, 6)] + [(12, 30), (13, 29.2), (15, 29.2), (16, 30), (104, 30), (105, 29.2), (107, 29.2), (108, 30), (114, 30), (115, 30.8), (117, 31.2), (118.4, 30.6), (118.6, 29.4), (117.4, 28.4), (116, 27), (117, 22), (120, 14), (120, 0)]
    can = lathe(pr, PT, axis='z', n=120, proj=wrap(0, 0, 4, 116, 2.2)); 
    for r_, z_, n_ in ((19, 118.4, 8), ): [lathe([(0, 3.2), (.5, 3), (.7, 0)], mat('foil', (.5, .48, .42), (.4, .38, .33), rough=.45, metal=1., bump=.4), (math.cos(a) * r_, math.sin(a) * r_, z_ - .2), 'z', small=True) for a in [i * 2 * PI / n_ for i in range(n_)]]
    ZN = mat('zinc', (.36, .36, .35), (.26, .26, .25), rough=.5, metal=1., bump=.2, dust=.08, dirt=.8, scratch=.4, spots='#8a867a', spot_amt=.4)
    lathe([(118, 11), (121, 11), (122, 10), (127, 9.6), (128, 8.4), (134, 8.2), (135, 7)] + [(141, 7), (142, 6), (142, 0)], ZN, axis='z'); fuse([box((0, 0, 142), (13, 17, 12), ZN, bevel=1.6), cyl(-7, 7, 5.5, ZN, (0, 6, 146), 'x'), cyl(-7, 7, 4.5, ZN, (0, -6, 145), 'x')], .35, 3, 6000); cyl(-8.4, 8.4, 1.8, B, (0, 6, 146), 'x', small=True)
    lev = sweep([(0, f, z) for f, z in cr([(7, 151.4), (-2, 153.4), (-12, 151), (-22, 142), (-29, 128), (-33.4, 112), (-34, 90), (-33.6, 60), (-35.4, 44)], 6)], 1, S_ := park(), flat=(6.4, .7), bevel=.3, seg=2, node='lever'); [sweep([(s * 6, f, z) for f, z in cr([(7, 151.4), (-2, 153.4), (-12, 151), (-22, 142), (-29, 128), (-33.4, 112), (-34, 90)], 6)], .9, S_, n=8, node='lever', small=True) for s in (1, -1)]
    pn = sweep([(x, -6, 147) for x in (-14, 0, 14)], 1.1, B, n=16, node='pin'); sweep([(14, -6, 147), (17, -5, 149)], 1, B, n=12, node='pin', small=True); sweep([(-15.6 - 0 + 1.6 * math.sin(t * 2), -6 + 13.6 * math.sin(t), 134 + 13.6 * math.cos(t)) for t in [i * PI / 24 for i in range(52)]], 1.05, B, n=14, node='pin')
    finish('tear_gas', 2048, {'lever': (0, 6, 146), 'pin': (0, -6, 147)}, {'smoke': (0, 0, 122), 'hand_r': (0, 0, 60)}, tags=['weapon', 'thrown', 'gas'], notes='Burning type gas grenade. Hide pin when armed; lever flies off when thrown.', views=((-1, -.8, .4), (.5, 1, .6)), px=(900, 1000), zoom=[((0, 0, 135), 38, (-1, -.8, .5))])

def _round(name, r, L, br, tot, kind, neck=0, node=True, notes='', head=''):
    start((0, L / 2, 0)); c, b = cartridge(0, 0, 0, r, L, br, tot, kind, '', neck=neck); b['node'] = 'bullet'
    if head: st = kitstamp(); [stamp(ch, (-math.sin(a) * r * .74, -30, math.cos(a) * r * .74), r * .3, st, c, d=(0, 1, 0), spin=a) for ch, a in zip(head, [i * .5 - .5 * (len(head) - 1) / 2 for i in range(len(head))])]
    finish(name, 1024, {'bullet': (0, L, 0)}, {}, tags=['ammo'], notes=notes + ' Hide bullet for the empty case.', views=((-1, .5, .5),), px=(900, 600))
def round_38(): _round('round_38', 4.8, 29.3, 4.55, 10, 'lead', head='.38SPL', notes='.38 Special, revolver.')
def round_45(): _round('round_45', 6., 22.8, 5.74, 9.6, 'round', head='.45AUTO', notes='.45 automatic, pistol and submachine gun.')
def round_3006(): _round('round_3006', 5.96, 63.3, 3.92, 21.5, 'jacket', neck=4.32, head='.30RRA31', notes='.30 calibre, bolt rifle and automatic rifle.')
def round_3030(): _round('round_3030', 5.35, 51.8, 3.92, 13, 'round', neck=4.2, head='.30-30', notes='.30-30, lever carbine.')
def shell_12():
    start((0, 33, 0)); BR = brass(); i = art.Image.new('RGB', (1300, 900), (255, 255, 255)); d = art.ImageDraw.Draw(i)
    for x in (40, 690): art.fit(d, (x, 260, x + 560, 420), 'CADDO', art.SERB, (30, 20, 14), img=i); art.fit(d, (x + 60, 460, x + 500, 540), 'NITRO  No. 00', art.SAN, (30, 20, 14), img=i)
    img = art.save(art.age(i, 2, .1, (255, 255, 255), .6), 'shellprint'); PA = mat('shellpaper', '#8e1f16', '#741810', rough=.5, var=60, image=img, multiply=True, bump=.1, dust=.1, dirt=.7, wear='#b58a72', wear_metal=0., wear_amt=.5, wear_rough=.8, scratch=.3)
    lathe([(0, 0), (0, 3.9), (.5, 4), (.5, 4.2), (0, 4.4), (0, 10.8), (.5, 11.2), (1.4, 11.2), (1.8, 10.5), (3, 10.35)] + [(q + d_, r) for q in (12, 14.4) for d_, r in ((0, 10.4), (.6, 10.65), (1.4, 10.65), (2, 10.4))] + [(17.6, 10.35), (17.8, 10.1)], BR, n=96); lathe([(16, 10.1), (62, 10.05), (64.4, 9.8), (65.4, 8.8), (65.2, 7.8), (63.8, 7.4), (63.4, 7)], PA, n=96, proj=wrap(0, 0, 0, 1, 0), cap=False); PROJ[PARTS[-1]] = lambda c: ((-np.arctan2(c[:, 0], c[:, 2]) / (2 * PI)) % 1, (c[:, 1] - 16) / 49)
    lathe([(63.2, 7.6), (63.4, 7), (63.4, 0)], mat('wad', '#cdbd97', rough=.9, dust=.1), n=64, node='wad'); finish('shell_12', 1024, {'wad': (0, 63, 0)}, {}, tags=['ammo'], notes='12 gauge paper shell with roll crimp. Hide wad for the empty.', views=((-1, -.7, .5), (-1, 1, .5)), px=(900, 600))
def ammo_box():
    """Open pasteboard box of fifty .45 rounds."""
    start((0, 0, 0)); img = art.label('ammobox', 1300, 700, [('RED RIVER', art.SERB, .1, .3, .6, (150, 26, 18)), ('.45 AUTOMATIC', art.COND, .36, .62, .8, None), ('50 METAL CASED CARTRIDGES', art.SAN, .7, .78, .7, None), ('DENISON, TEXAS', art.SERB, .84, .91, .4, None)], bg=(206, 178, 108), seed=6, wear=.5)
    CB = paper('box', img, spots='#5a3f22', spot_amt=.3, wear='#a58c66', wear_metal=0., wear_amt=.6, wear_rough=.9, edge=1.6, smudge=.1); IN = mat('board', '#a5977a', '#8f8064', rough=.9, bump=.3, dust=.15, dirt=.8); w, l, h = 68, 132, 36
    for s in (1, -1): box((s * w / 2, 0, h / 2), (1.1, l, h), CB, bevel=.3, seg=2, proj=planar(l / 2 * s, -l / 2 * s, 0, h, 'f', 'z')); box((0, s * l / 2, h / 2), (w, 1.1, h), CB, bevel=.3, seg=2, proj=planar(-w / 2 * s, w / 2 * s, 0, h, 'x', 'z'))
    box((0, 0, .6), (w, l, 1.1), IN); box((0, 0, 24), (w - 2, l - 2, .8), IN); rng = np.random.default_rng(2)
    for i in range(5):
        for j in range(10):
            if (i, j) in ((4, 9), (4, 8), (3, 9), (2, 9)): continue
            c, b = cartridge(0, 0, 0, 5.95, 22.8, 5.74, 9.6, 'round', '', case=brass()); x, f = -26 + i * 13, -58.5 + j * 13
            for o in (c, b): o.data.transform(Matrix.Rotation(-PI / 2 if 0 else PI / 2, 4, 'X')); o.data.transform(Matrix.Translation((x / 1000, -f / 1000, (.0345))));  o['uvw'] = .5
    # lid lying against the box
    M = Matrix.Translation((.052, .02, .0)) @ Matrix.Rotation(-1.12, 4, 'Y')
    for p in (box((0, 0, 15), (w + 3, l + 3, 1.1), CB, bevel=.3, seg=2, proj=planar(-w / 2, w / 2, -l / 2, l / 2, 'x', 'f'), keep=True),): PROJ[p.name] = lambda c: ((c[:, 1] + l / 2) / l, (c[:, 2] - c[:, 2].min()) / max(1e-6, np.ptp(c[:, 2]))); transform(p, Matrix.Translation((0, 0, -.015))); transform(p, Matrix.Translation((.052, .0, .036)) @ Matrix.Rotation(1.15, 4, 'Y'))
    finish('ammo_box', 2048, {}, {}, tags=['ammo', 'pickup'], notes='Box of .45 rounds, lid off. Pickup for any ammunition.', views=((-1, -1, .9), (1, -.8, .6)), zoom=[((0, -30, 25), 40, (-1, -1, 1))])
ALL = dict(knife=knife, bat=bat, dynamite=dynamite, dynamite_bundle=dynamite_bundle, molotov=molotov, tear_gas=tear_gas, round_38=round_38, round_45=round_45, round_3006=round_3006, round_3030=round_3030, shell_12=shell_12, ammo_box=ammo_box)
if __name__ == '__main__': run(ALL, sys.argv[1:])
