"""Money, jewellery, drink, tools and other things people carry. Things stand on z=0."""
import sys, math, os
sys.path.insert(0, os.path.dirname(__file__))
from wkit import *
import art
V2 = dict(views=((-.7, -1, .6), (1, -.7, .45)), px=(1000, 800))
def zloft(secs, mat, **k): return rotmm(loft(secs, mat, **k), (0, 0, 0), 'x', -PI / 2)
def front(u0, u1, v0, v1, sgn=1):
    """Projects a picture from the front only (faces turned to +f)."""
    def q(c): ok = c[:, 1] * sgn > 0; u = (c[:, 0] - u0) / (u1 - u0); return np.where(ok, u, -1.), (c[:, 2] - v0) / (v1 - v0)
    return q
def twine(): return bpy.data.materials.get('twine') or mat('twine', '#8d6f45', '#6d5230', rough=.95, var=300, bump=.6, bump_scale=1600, dust=.2, dirt=.9)

# ---- money
def canvas(img): return mat('canvas', '#b7a27c', '#9c8762', rough=.92, var=9, contrast=(.35, .7), weave=.9, image=img, multiply=True, bump=.1, dust=.12, dirt=1., ao=.02, spots='#5b4326', spot_amt=.35, wear='#cdbd9b', wear_metal=0., wear_rough=.95, wear_amt=.3, edge=2.5)
def bag_art():
    i = art.Image.new('RGB', (1400, 1200), (255, 255, 255)); d = art.ImageDraw.Draw(i); k = (38, 32, 30)
    art.fit(d, (150, 300, 1250, 470), 'MERCHANTS', art.CAL, k, img=i); art.fit(d, (420, 520, 980, 680), 'BANK', art.CAL, k, img=i); art.fit(d, (260, 740, 1140, 850), 'DALLAS, TEXAS', art.CAL, k, img=i); art.fit(d, (560, 920, 840, 990), 'No. 14', art.CAL, k, img=i)
    return art.save(art.age(i, 12, .1, (255, 255, 255), .75), 'bagart')
def sack(R, neck, zneck, top, mat, open_=False, n=192, m=120, seed=1, folds=13, mouth=None):
    """Cloth tube whose girth stays the same: where it is gathered it pleats."""
    r = np.random.default_rng(seed); L = 2 * PI * R; ph = r.random(8) * 6.28; V = []
    for j in range(m + 1):
        t = j / m; z = top * t
        if z < R * .55: q = z / (R * .55); Rz = R * (.12 + .88 * math.sin(q * PI / 2) ** .55); L_ = 2 * PI * Rz * 1.02
        else:
            L_ = L * 1.015
            if open_: Rz = R * (1 + .06 * math.sin(z * .02))
            else:
                k = min(1, max(0, (z - R * 1.05) / (zneck - R * 1.05))); k = k * k * (3 - 2 * k); Rz = R + (neck - R) * k
                if z > zneck: g = (z - zneck) / (top - zneck); Rz = neck + (mouth or R * .55) * g ** .8
        A = .5 * math.sqrt(max(0, (L_ / (2 * folds)) ** 2 - (PI * Rz / folds) ** 2)) * 1.0; A = min(A, Rz * .8)
        for i in range(n):
            a = 2 * PI * i / n; tri = 2 / PI * math.asin(math.sin(a * folds + ph[0] + .35 * math.sin(a * 2 + ph[1]) * 2)); w = .9 * math.sin(a * 3 + z * .02 + ph[2]) + .7 * math.sin(a * 5 - z * .035 + ph[3]) + .4 * math.sin(a * 11 + z * .05 + ph[4])
            rr = Rz + A * tri * (.8 + .2 * math.sin(a * 4 + ph[5])) + w * min(1, z / 40) * (1 if Rz > neck * 1.5 else .3); V.append((rr * math.cos(a), rr * math.sin(a), z))
    F = [(j * n + i, j * n + (i + 1) % n, (j + 1) * n + (i + 1) % n, (j + 1) * n + i) for j in range(m) for i in range(n)]; V.append((0, 0, 0)); c = len(V) - 1; F += [((i + 1) % n, i, c) for i in range(n)]
    return add(V, F, mat, solid=True)
def money_bag():
    start((0, 0, 0)); C = canvas(bag_art()); o = sack(118, 19, 268, 345, C); bricks = []
    rng = np.random.default_rng(5)
    for k, (x, f, z, a) in enumerate(((-38, 18, 40, .3), (40, -20, 42, -.5), (0, 40, 92, 1.2), (-12, -36, 100, .1), (34, 22, 128, .8), (-40, 8, 140, 1.9), (6, -4, 172, .4))):
        b = box((x, f, z), (150, 66, 34), C, bevel=5, keep=False, rot=.2 * math.sin(k * 2)); rotmm(b, (x, f, z), 'z', a); bricks.append(b)
    settle(o, 34, pressure=.6, mass=.35, stiff=18, bend=1.2, pins=lambda x, f, z: 1 if 255 < z < 282 else 0, shrink=.035, collide=bricks); [bpy.data.objects.remove(b) for b in bricks]
    PROJ[o.name] = front(-105, 105, 25, 205); o['thick'] = 1.1; o['sharp'] = 180; top = max(v.co.z for v in o.data.vertices) * 1000; tw = twine()
    for t in range(4): rope([((22.5 + (t % 2) * .8) * math.cos(a), (22.5 + (t % 2) * .8) * math.sin(a), 261 + t * 3.4 + 1.2 * math.sin(a + t)) for a in [i * PI / 40 for i in range(81)]], 1.9, tw)
    lathe(cr([(-6, 0), (-5, 4), (0, 6), (5, 4), (6, 0)], 5), tw, (0, 27, 266), 'z'); tb = bvh([o])
    for s in (1, -1):
        q = [hit(tb, s * (6 + (250 - z) * (.24 if s > 0 else .36) + 3 * math.sin(z * .09)), 220, z, (0, -1, 0)) for z in range(250, 138 if s > 0 else 166, -7)]; q = [tuple(h[0] + h[1] * 1.7) for h in q if h]; rope(cr(q, 4), 1.9, tw); lathe(cr([(-3, 0), (-2, 2.6), (0, 3.4), (2, 2.6), (3, 0)], 4), tw, q[-1], 'z', small=True)
    TG = paper('tag', art.label('tag', 700, 400, [('$2,000', art.SERB, .14, .5, .7, None), ('TELLER 3', art.SAN, .6, .74, .5, None), ('MAY 16 1933', art.SAN, .8, .9, .5, None)], bg=(214, 186, 128), seed=2)); g = grid(lambda u, v: (-62 + 58 * u, 112 + 5 * math.sin(u * 3) , 128 + 32 * v), 14, 8, TG, thick=.5, proj=planar(-62, -4, 128, 160, 'x', 'z')); rope(cr([(-34, 92, 168), (-34, 104, 160), (-33, 114, 154)], 6), .8, tw, small=True) if 0 else None; PARTS.remove(g.name); bpy.data.objects.remove(g)
    COL[:] = [((0, 0, 110), (240, 240, 220)), ((0, 0, 300), (90, 90, 100))]
    finish('money_bag', 4096, {}, {'hand_r': (0, 0, 275)}, tags=['loot', 'cash', 'carry'], notes='Full canvas bank sack, tied. Carried by the neck.', zoom=[((0, 60, 240), 85, (-.4, -1, .5)), ((0, 110, 110), 80, (.1, -1, .25))], **V2)

def bundle_parts(M, img, strap, seed=1, n=34, node='', th=.32):
    BL = bpy.data.materials.get('banknote') or paper('banknote', img, ao=.003, smudge=.05, rvar=.05); r = np.random.default_rng(seed); out = []
    for k in range(n):
        dx, df, a = r.normal(0, .55), r.normal(0, .4), r.normal(0, .004); c = r.random() * .5; top = k > n - 3; lift = (2.2 if k == n - 1 else 1.) if top else 0
        def fn(u, v, k=k): x = (u - .5) * 156; f = (v - .5) * 66; e = abs(u - .5) * 2; pinch = -1.1 * math.exp(-((u - .5) * 6) ** 2) * (k / n - .5) * 2; return x + dx - a * f, f + df + a * x, k * th * 1.04 + pinch + (k / n) * 1.6 * e ** 2 + lift * e ** 3 * (.6 + c) + .12 * math.sin(u * 9 + k)
        o = grid(fn, 14, 3, BL, node=node, thick=th * .9, small=2 < k < n - 2, uvw=1.1 if top or k == 0 else .5); q = lambda c, k=k: ((c[:, 0] - dx + 78) / 156, np.clip(.5 + .5 * (33 - c[:, 1] + df) / 66, .505, .995)); out.append((o, q))
    ST = bpy.data.materials.get('strap') or mat('strap', '#b9a27a', '#a98f64', rough=.8, var=50, bump=.1, dust=.05, dirt=.4, image=strap, multiply=True); H = n * th * 1.04; z1 = H - .45; b = sweep([(0, f, z) for f, z in cr([(-33.4, .6), (-33.9, H / 2), (-33.2, z1), (-20, H - .5), (20, H - .5), (33.2, z1), (33.9, H / 2), (33.4, .6), (20, -.2), (-20, -.2)], 4, True)], 1, ST, flat=(15, .16), closed=True, node=node); out.append((b, lambda c: (np.clip((c[:, 1] + 33) / 66, .01, .99), np.clip((c[:, 0] + 15) / 30, .01, .99))))
    for o, q in out:                # remember the flat coordinates, then move the bundle to its place
        me = o.data; n_ = len(me.vertices); c = np.empty(n_ * 3); me.vertices.foreach_get('co', c); c = c.reshape(-1, 3) * 1000; c[:, 1] *= -1; at = me.attributes.new('flat', 'FLOAT2', 'POINT'); at.data.foreach_set('vector', np.stack(q(c), 1).astype('f').ravel()); PROJ[o.name] = 'flat'; o.data.transform(M)
def strap_art(t='$2,000'): return art.label('strap', 700, 300, [(t, art.SERB, .2, .62, .6, (30, 60, 110)), ('MERCHANTS & OPTIMISTS BANK', art.SAN, .72, .86, .8, (30, 60, 110))], bg=(255, 255, 255), border=False, stain=.1, wear=.4)
def place(x, f, z, a=0, tilt=0, roll=0): return Matrix.Translation((x / 1000, -f / 1000, z / 1000)) @ Matrix.Rotation(a, 4, 'Z') @ Matrix.Rotation(tilt, 4, 'X') @ Matrix.Rotation(roll, 4, 'Y')
def cash_bundle():
    start((0, 0, 0)); bundle_parts(place(0, 0, .3), art.bill(), strap_art()); finish('cash_bundle', 2048, {}, {}, tags=['loot', 'cash'], notes='One strapped bundle of twenties, 156 x 66 mm.', zoom=[((30, 20, 6), 45, (-.5, -1, .7))], **V2)
def cash_pile():
    start((0, 0, 0)); im, st = art.bill(), strap_art()
    for i, m in enumerate((place(-82, -36, .3, .05), place(78, -40, .3, -.08), place(-60, 40, .3, .2), place(92, 36, .3, -.3), place(-4, -6, 13.4, .5), place(-88, 0, 13.4, 1.4), place(76, 6, 13.4, -.15), place(-14, 4, 26.6, -.2), place(52, 92, .3, 2.6))): bundle_parts(m, im, st, seed=i + 1, n=22, th=.5)
    finish('cash_pile', 4096, {}, {}, tags=['loot', 'cash', 'prop'], notes='Nine strapped bundles in a heap.', zoom=[((0, 30, 20), 80, (-.5, -1, .7))], **V2)
def cash_loose():
    start((0, 0, 0)); BL = paper('banknote', art.bill(), ao=.004, smudge=.05); r = np.random.default_rng(12)
    for k in range(17):
        p = r.random(6); fl = r.random() < .4; wv = 4 + 7 * p[0]; fold = p[4] > .72
        def fn(u, v): x = (u - .5) * 156; f = (v - .5) * 66; z = wv * (abs(u - .5) * 2) ** 2 * (1 if p[1] > .5 else .35) + 1.4 * math.sin(u * 8 + p[2] * 6) + 2. * math.sin(v * 3 + u * 4 + p[3] * 6) + 2.4; z += abs(u - .5) * 26 * p[5] if fold else 0; return x * (.96 if fold else 1), f, z
        o = grid(fn, 26, 10, BL, thick=.14); me = o.data; c = np.array([v.co for v in me.vertices]) * 1000; c[:, 1] *= -1; at = me.attributes.new('flat', 'FLOAT2', 'POINT'); v = (33 - c[:, 1]) / 66; at.data.foreach_set('vector', np.stack([(c[:, 0] + 78) / 156, np.clip(v * .5 + (0 if fl else .5), .003 if fl else .503, .497 if fl else .997)], 1).astype('f').ravel()); PROJ[o.name] = 'flat'
        if fl: at2 = None
        a = r.random() * 6.28; d = r.random() ** .6 * 105; transform(o, place(math.cos(k * 2.4) * d, math.sin(k * 2.4) * d * .8, k * .75, a, r.normal(0, .03), r.normal(0, .03))); o.data.transform(Matrix.Diagonal((1, 1, .42, 1)))
    finish('cash_loose', 2048, {}, {}, tags=['loot', 'cash', 'prop'], notes='Seventeen loose twenties, dropped. Lies flat on the floor.', zoom=[((0, 20, 5), 80, (-.5, -1, .8))], **V2)
def coins():
    start((0, 0, 0)); SV = mat('silver', (.62, .6, .56), (.44, .42, .38), rough=.26, metal=1., scratch=.6, dust=.03, dirt=1.2, wear='#e4dfd2', wear_amt=.5, edge=.3, ao=.002, smudge=.12); r = np.random.default_rng(8); st = mat('relief', (.55, .53, .49), (.36, .34, .3), rough=.3, metal=1., dirt=1.2, dust=.02, ao=.002)
    def coin(M, k):
        pr = [(.36, 0), (.36, 14.6), (.32, 16.4), (0, 17), (0, 18.6), (.3, 19)]; pr = pr + [(2.6 - z, q) for z, q in reversed(pr)]; os_ = [lathe(pr, SV, axis='z', n=120, sharp=25)]
        for i in range(13): a = i * 2 * PI / 13; os_.append(prism([(math.cos(a + j * PI / 5) * (1 if j % 2 else .45) * 1.1 + 14.8 * math.cos(a), math.sin(a + j * PI / 5) * (1 if j % 2 else .45) * .9 + 14.8 * math.sin(a)) for j in range(10)], 2.15, 2.5, st, 'z', small=True))
        q = [(math.sin(j_ * PI / 5) * (8.4 if j_ % 2 == 0 else 3.4), math.cos(j_ * PI / 5) * (8.4 if j_ % 2 == 0 else 3.4)) for j_ in range(10)]
        os_.append(add([(x, f, 2.2) for x, f in q] + [(0, 0, 2.8)], [(j_, (j_ + 1) % 10, 10) for j_ in range(10)], st, solid=False, sharp=5))        # faceted star
        if os_[-1].data.polygons[0].normal.z < 0: os_[-1].data.flip_normals()
        base = os_[0]; os_ += [stamp(ch, (math.sin(a) * 11.6, -math.cos(a) * 11.6, 6), 3., st, base, d=(0, 0, -1), up=(math.sin(a), -math.cos(a), 0), lift=.16) for ch, a in zip('ONE DOLLAR 1922 ', [i_ * 2 * PI / 16 for i_ in range(16)]) if ch != ' ']
        for o in os_: transform(o, M)
    for i in range(9): coin(place(r.normal(0, .6), r.normal(0, .6), i * 2.62, r.random() * 6), i)
    for i in range(5): coin(place(46 + r.normal(0, .6), -8 + r.normal(0, .6), i * 2.62, r.random() * 6), i)
    for x, f, a, t in ((22, 36, .4, 0), (-32, 30, 2, 0), (66, 34, 4, 0), (-6, 52, 1, .1), (40, 44, 3, -.13), (-44, -10, 5, 0)): coin(place(x, f, abs(t) * 22, a, t), 0)
    finish('coins', 2048, {}, {}, tags=['loot', 'cash'], notes='Silver dollars, two stacks and strays. Use for a silver or, tinted, a gold pile.', zoom=[((10, 20, 10), 40, (-.4, -1, .9))], **V2)

# ---- jewellery
def gold(): return bpy.data.materials.get('gold') or mat('gold', (.78, .5, .17), (.62, .38, .12), rough=.16, metal=1., scratch=.45, dust=.02, dirt=1., ao=.002, edge=.3, smudge=.1)
def gem(name='gem', c=(.86, .92, 1.)): return kit.material(name, c, .015, 1.)
def brilliant(o, r, mat, node=''):
    """Round cut stone, table up, girdle at o."""
    n = 8; ring = lambda rr, z, k, off=0: [(o[0] + rr * math.cos((i + off) * 2 * PI / k), o[1] + rr * math.sin((i + off) * 2 * PI / k), o[2] + z) for i in range(k)]
    v = ring(r * .55, r * .33, 8) + ring(r * .78, r * .2, 8, .5) + ring(r, r * .03, 16) + ring(r, -r * .03, 16) + [(o[0], o[1], o[2] - r * .86)]; f = [list(range(8))]
    for i in range(8): j = (i + 1) % 8; a, b = 16 + (2 * i) % 16, 16 + (2 * i + 1) % 16; c = 16 + (2 * i + 2) % 16; f += [(i, 8 + i, j), (i, 8 + (i - 1) % 8, a, 8 + i), (8 + i, a, b), (8 + i, b, c)]
    f += [(16 + i, 16 + (i + 1) % 16, 32 + (i + 1) % 16, 32 + i) for i in range(16)] + [(32 + (2 * i - 1) % 16, 32 + 2 * i, 32 + (2 * i + 1) % 16, 48) for i in range(8)]
    return add(v, f, mat, sharp=2, node=node)
def necklace():
    start((0, 0, 0)); PE = mat('pearl', (.80, .70, .57), (.76, .63, .54), rough=.09, var=160, dust=0, dirt=.7, ao=.002, smudge=.05, rvar=.04); r = np.random.default_rng(2)
    p = cr([(-62, -62), (-84, -20), (-70, 34), (-30, 74), (14, 82), (58, 62), (84, 20), (76, -30), (46, -58), (18, -42), (-6, -58), (-34, -78)], 30, True); L = [0]
    for a, b in zip(p, p[1:] + p[:1]): L.append(L[-1] + math.dist(a, b))
    T = L[-1]; s = 9; pts = []
    while s < T - 9:
        q = 3.1 + 1.5 * math.sin(PI * ((s / T) % 1)) ** 2; i = next(k for k in range(1, len(L)) if L[k] >= s) - 1; f = (s - L[i]) / (L[i + 1] - L[i]); a, b = p[i % len(p)], p[(i + 1) % len(p)]; x, y = a[0] + (b[0] - a[0]) * f, a[1] + (b[1] - a[1]) * f; pts.append((x, y, q)); o = lathe([(-q, 0)] + [(q * .995 * math.sin(t), q * math.cos(t)) for t in np.linspace(-1.35, 1.35, 15)] + [(q, 0)], PE, axis='z', n=28); transform(o, Matrix.Translation((x / 1000, -y / 1000, q / 1000)) @ Matrix.Rotation(r.random() * 3, 4, 'X') @ Matrix.Rotation(r.random() * 3, 4, 'Y')); s += q * 2 + .25
    sweep([(x, y, q) for x, y, q in pts], .35, mat('silk', '#d8cfba', rough=.8), n=6); G_ = gold(); a, b = pts[0], pts[-1]; m = ((a[0] + b[0]) / 2, (a[1] + b[1]) / 2); fuse([lathe(cr([(0, 0), (.6, 5), (2.6, 6.2), (4.4, 4.6), (5, 0)], 5), G_, (*m, 0), 'z'), sweep([(a[0], a[1], 2.6), (*m, 2.6), (b[0], b[1], 2.6)], .9, G_)], .2, 2, 4000); brilliant((*m, 5.4), 2, gem())
    for i in range(10): t = i * PI / 5; lathe([(4.2, 0), (4.2, .8), (5, .7), (5.3, 0)], G_, (m[0] + 3.8 * math.cos(t), m[1] + 3.8 * math.sin(t), 0), 'z', n=16, small=True)
    finish('necklace', 2048, {}, {}, tags=['loot', 'jewellery'], notes='Graduated pearls with a gold clasp, lying on a surface.', zoom=[((-50, -66, 4), 26, (-.5, -1, .8))], **V2)
def diamond_ring():
    start((0, 0, 0)); G_ = gold(); R = 9.2; c = R + 1.1
    V = []; n, m = 160, 24
    for i in range(n):
        a = 2 * PI * i / n; top = max(0, math.cos(a - PI / 2)) ** 6
        for j in range(m): b = 2 * PI * j / m; w = 1.15 + .7 * top; h = .95 + .55 * top; q = R + h * math.cos(b) + (0 if math.cos(b) > 0 else -.1); V.append((w * math.copysign(abs(math.sin(b)) ** .8, math.sin(b)), q * math.cos(a), c + q * math.sin(a)))
    add(V, [(i * m + j, i * m + (j + 1) % m, ((i + 1) % n) * m + (j + 1) % m, ((i + 1) % n) * m + j) for i in range(n) for j in range(m)], G_, sharp=180)
    z = c + R + 3.4; lathe(cr([(z - 3.6, 1.4), (z - 2.6, 2.2), (z - 1.2, 3), (z - .8, 3.05), (z - .8, 2.6), (z - 2.4, 1.7), (z - 3.4, .9)], 3), G_, axis='z', n=48); brilliant((0, 0, z), 3.25, gem())
    for i in range(6): a = i * PI / 3; sweep(cr([(1.6 * math.cos(a), 1.6 * math.sin(a), z - 3), (2.9 * math.cos(a), 2.9 * math.sin(a), z - 1.4), (3.4 * math.cos(a), 3.4 * math.sin(a), z), (2.9 * math.cos(a), 2.9 * math.sin(a), z + .55)], 6), .38, G_, n=12)
    for s in (1, -1): brilliant((0, s * 4.6, z - 1.75), 1.25, gem()); lathe([(z - 3.2, .8), (z - 2, 1.35), (z - 1.7, 1.4), (z - 1.6, 1.2)], G_, (0, s * 4.6, 0), 'z', n=32)
    finish('diamond_ring', 1024, {}, {}, tags=['loot', 'jewellery'], notes='Gold ring with one large and two small stones. The gem material is constant.', views=((-1, -.7, .6), (.4, -1, 1)), px=(900, 800))
def dial_art():
    N = 1024; i = art.Image.new('RGB', (N, N), (240, 234, 218)); d = art.ImageDraw.Draw(i); c = N / 2; k = (26, 22, 20)
    for j in range(60): a = j * PI / 30; r0 = 470 if j % 5 else 452; d.line([(c + r0 * math.sin(a), c - r0 * math.cos(a)), (c + 484 * math.sin(a), c - 484 * math.cos(a))], fill=k, width=5 if j % 5 else 12)
    d.ellipse([c - 487, c - 487, c + 487, c + 487], outline=k, width=4); d.ellipse([c - 468, c - 468, c + 468, c + 468], outline=k, width=2)
    for h in range(1, 13):
        if h == 6: continue
        a = h * PI / 6; t = ['', 'I', 'II', 'III', 'IIII', 'V', 'VI', 'VII', 'VIII', 'IX', 'X', 'XI', 'XII'][h]; f = art.ft(art.SERB, 112); g = art.Image.new('L', (260, 160), 0); art.ImageDraw.Draw(g).text((130, 80), t, 255, f, anchor='mm'); g = g.rotate(-math.degrees(a) + (180 if 3 < h < 9 else 0), expand=True, resample=art.Image.BICUBIC); i.paste(art.Image.new('RGB', g.size, k), (int(c + 380 * math.sin(a) - g.width / 2), int(c - 380 * math.cos(a) - g.height / 2)), g)
    s = (c, c + 235); [d.ellipse([s[0] - q, s[1] - q, s[0] + q, s[1] + q], outline=k, width=w) for q, w in ((118, 3), (104, 2))]; [d.line([(s[0] + 96 * math.sin(j * PI / 6), s[1] - 96 * math.cos(j * PI / 6)), (s[0] + 116 * math.sin(j * PI / 6), s[1] - 116 * math.cos(j * PI / 6))], fill=k, width=4) for j in range(12)]
    art.fit(d, (c - 130, c - 215, c + 130, c - 180), 'WHITLOCK & SON', art.SERB, k, img=i); art.fit(d, (c - 60, c - 165, c + 60, c - 145), 'DALLAS', art.SAN, k, img=i); return art.save(art.age(i, 4, .12, (255, 252, 240), .05), 'dial')
def pocket_watch():
    start((0, 0, 0)); G_ = gold(); R = 25; lathe(cr([(0, 0), (.3, 12), (1.6, 20), (4.6, 24.4), (6.4, 25.2)], 6) + [(7.6, 25.2), (8, 24.8), (8.4, 25.2)] + cr([(9.2, 25.2), (10.6, 24.4), (11.6, 23), (11.6, 22.2), (10.6, 21.8)], 4), G_, axis='z', n=128, cap=False)
    DL = mat('dial', '#efe9d8', rough=.22, image=dial_art(), multiply=True, dust=.02, dirt=.5, rvar=.03); lathe([(9.6, 22), (9.7, 21), (9.7, 0)], DL, axis='z', n=96, proj=planar(-21.6, 21.6, 21.6, -21.6, 'x', 'f')); BLU = mat('bluesteel', (.03, .05, .16), rough=.2, metal=1., dust=0)
    def hand(a, l, w, z, o=(0, 0)): p = prism([(-w * .4, -l * .18), (w * .4, -l * .18), (w * .35, l * .5), (w, l * .68), (w * .25, l * .8), (0, l), (-w * .25, l * .8), (-w, l * .68), (-w * .35, l * .5)], z, z + .22, BLU, 'z', small=False); return rotmm(p, (0, 0, 0), 'z', a) if o == (0, 0) else transform(rotmm(p, (0, 0, 0), 'z', a), Matrix.Translation((o[0] / 1000, -o[1] / 1000, 0)))
    hand(PI - 2.1, 11.5, 1.5, 10); hand(PI - .5, 18, 1.2, 10.4); hand(.6, 4, .5, 9.9, (0, 9.9)); lathe([(9.7, 1), (11, 1), (11.2, 0)], BLU, axis='z', small=True)
    lathe(cr([(10.8, 22), (12, 20.4), (13, 15), (13.4, 7), (13.5, 0)], 4), clear('glass_crystal', (.9, .93, .95), .12, .02), axis='z', n=96)
    cyl(-31, -25, 2.6, G_, (0, 0, 6)); kn = lathe([(-38, 0), (-38, 3), (-37, 4.1), (-32.4, 4.1), (-31.6, 3)], G_, (0, 0, 6)); [box((math.cos(a) * 4.1, -34.6, 6 + math.sin(a) * 4.1), (.5, 4.2, .5), G_, small=True) for a in [i * PI / 14 for i in range(28)]]
    sweep([(8.6 * math.sin(a), -35 - 9 * math.cos(a) * 1. - 2, 6 + 0 * a) for a in [2.3 + i * (6.283 - 4.6) / 40 - PI * 0 + 0 for i in range(41)]], 1.1, G_, n=16) if 0 else sweep([(9 * math.cos(a), -31 - 13 * math.sin(a), 5.4) for a in [-.1 + i * (PI + .2) / 40 for i in range(41)]], 1.1, G_, n=16)
    # curb chain running away over the table
    p = cr([(0, -44, 3), (6, -56, 1.6), (30, -62, 1.5), (52, -44, 1.5), (54, -10, 1.5), (40, 22, 1.5), (52, 50, 1.5), (30, 62, 1.5)], 20); L = [0]
    for a, b in zip(p, p[1:]): L.append(L[-1] + math.dist(a, b))
    s = 2; i = 0
    while s < L[-1] - 2:
        k = next(q for q in range(1, len(L)) if L[q] >= s) - 1; f = (s - L[k]) / (L[k + 1] - L[k]); c = [p[k][j] + (p[k + 1][j] - p[k][j]) * f for j in range(3)]; a = math.atan2(p[k + 1][0] - p[k][0], p[k + 1][1] - p[k][1]); o = sweep([(1.5 * math.cos(t), 2.7 * math.sin(t), 0) for t in [q * PI / 10 for q in range(20)]], .5, G_, n=8, closed=True); transform(o, Matrix.Translation(Vector(P(*c))) @ Matrix.Rotation(a, 4, 'Z') @ Matrix.Rotation(.8, 4, 'Y')); s += 3.6; i += 1
    finish('pocket_watch', 2048, {}, {}, tags=['loot', 'jewellery'], notes='Gold pocket watch with chain, lying face up. Crystal is see-through.', zoom=[((0, -4, 10), 28, (-.3, -.8, 1.2))], **V2)
def brooch():
    start((0, 0, 0)); G_ = gold(); ST = mat('shellstone', '#8e4a34', '#a05a42', rough=.24, dust=.02, dirt=.4); CM = mat('cameo', '#e6d6c2', '#dcc8b0', rough=.32, dust=.02, dirt=1., ao=.0025)
    o = lathe(cr([(2, 0), (2.2, 10), (2.8, 15), (4, 16)], 4) + cr([(4.6, 15.6), (6, 12), (7, 6), (7.3, 0)], 4), ST, axis='z', n=96); o.data.transform(Matrix.Scale(1.3, 4, (0, 1, 0)))
    for i in range(44): t = i * PI / 22; lathe([(-1.2, 0), (-1, .8), (0, 1.25), (1, .8), (1.2, 0)], G_, (17.2 * math.cos(t), 22 * math.sin(t), 4.4), 'z', n=16, small=True)
    rm = sweep([(16.2 * math.cos(t), 21 * math.sin(t), 4) for t in [i * PI / 60 for i in range(120)]], 1., G_, n=14, closed=True); sweep([(18.4 * math.cos(t), 23.2 * math.sin(t), 3.6) for t in [i * PI / 60 for i in range(120)]], .5, G_, n=10, closed=True)
    # carved rose with leaves
    pet = []; rng = np.random.default_rng(3)
    for ring, (n, d, s, z) in enumerate(((7, 6.4, 3.9, 7.2), (6, 4.2, 3.1, 8.), (4, 2.1, 2.2, 8.7), (1, 0, 1.6, 9.2))):
        for i in range(n):
            a = i * 2 * PI / n + ring * .5; q = lathe([(-s * .2, 0), (-s * .15, s * .8), (0, s), (s * .16, s * .9), (s * .05, s * .5), (s * .02, 0)], CM, axis='z', n=28); q.data.transform(Matrix.Translation((d * math.cos(a) / 1000, -(d * math.sin(a) - 4) / 1000, z / 1000)) @ Matrix.Rotation(-a, 4, 'Z') @ Matrix.Rotation(-.45 if n > 1 else 0, 4, 'Y') @ Matrix.Diagonal((1.15, .9, 1, 1))); pet.append(q)
    for a, d, l in ((2.0, 9, 6.6), (1.1, 9, 6.6), (1.57, 11, 7), (.5, 8.4, 5), (2.64, 8.4, 5)): c = (d * math.cos(a), d * math.sin(a) - 1); lf = loft([(-l, 0, .2, .2), (-l * .4, 0, l * .36, .55), (l * .2, 0, l * .34, .55), (l, 0, .2, .2)], CM, fine=6); transform(lf, Matrix.Translation((c[0] / 1000, -c[1] / 1000, .0066)) @ Matrix.Rotation(PI / 2 - a, 4, 'Z')); pet.append(lf)
    fuse(pet, .13, 1, 36000); cyl(-15, 15, .6, G_, (0, 0, 1.4), 'x', ch=.1)
    finish('brooch', 1024, {}, {}, tags=['loot', 'jewellery'], notes='Carved shell cameo of a rose in a gold mount.', views=((-.5, -1, 1.2),), px=(900, 800))

# ---- drink
def whiskey():
    start((0, 0, 0)); S = [(1, 0, 30, 14, 0, 4), (0, 0, 34, 17, 0, 4), (4, 0, 37, 19.4, 0, 4), (20, 0, 38, 20, 0, 4), (120, 0, 38, 20, 0, 4), (134, 0, 34, 18.6, 0, 3.4), (146, 0, 23, 16, 0, 2.6), (156, 0, 14, 13, 0, 2), (166, 0, 12, 12, 0, 2), (186, 0, 11.6, 11.6, 0, 2)]
    zloft(S, clear('glass_clear', (.85, .92, .88), .14, .03), fine=6, n=80); zloft([(7, 0, 33.6, 16.4, 0, 4), (20, 0, 35.4, 17.6, 0, 4), (118, 0, 35.4, 17.6, 0, 4), (131, 0, 32.4, 16.4, 0, 3.6), (141, 0, 23.4, 14, 0, 2.8), (141.5, 0, 24, 14.4, 0, 2.8)], clear('glass_whiskey', (.23, .055, .006), .9, .02), fine=1, n=80)
    lathe([(176, 11.8), (178, 13), (183, 13), (185, 11.8), (188, 11.8), (189, 10.4), (187, 9)], clear('glass_clear', (.85, .92, .88), .14, .03), axis='z'); CK = mat('cork', '#a87b4e', '#7f5733', rough=.85, var=500, bump=.5, dust=.05); BK = mat('bakelite', (.02, .013, .01), (.035, .02, .013), rough=.25, dust=.1, scratch=.3, smudge=.1); lathe([(180, 9), (190, 9.2)], CK, axis='z'); kn = [(190, 9), (190, 13.6), (191, 14)] + [(202, 13.6), (203.4, 12.6), (203.6, 0)]; lathe(kn, BK, axis='z'); [cyl(191.6, 201.4, .6, BK, (math.cos(a) * 13.7, math.sin(a) * 13.7, 0), 'z', n=8, small=True) for a in [i * PI / 24 for i in range(48)]]
    im = art.label('rye', 900, 1200, [('OLD', art.SERB, .06, .13, .2, None), ('TRINITY', art.SERB, .15, .3, .84, (120, 20, 16)), ('STRAIGHT', art.SAN, .34, .39, .5, None), ('RYE WHISKEY', art.SERB, .42, .53, .84, None), ('100 PROOF', art.COND, .6, .67, .4, None), ('BOTTLED IN BOND', art.SAN, .72, .76, .6, None), ('ONE PINT', art.SERB, .8, .86, .4, None), ('FORT WORTH, TEXAS', art.SERB, .9, .94, .6, None)], bg=(226, 208, 162), seed=3, wear=.4, stain=.6); PA = paper('ryelabel', im, spots='#4c3218', spot_amt=.3)
    grid(lambda u, v: ((u - .5) * 64, 20.25 + .35 * (1 if (u > .97 or u < .02) and v > .8 else 0) - max(0, abs(u - .5) * 64 - 27) ** 2 * .055, 22 + 88 * v), 40, 30, PA, thick=.12, proj=planar(-32, 32, 22, 110)); st = art.label('strip', 260, 900, [('TAX PAID', art.SAN, .1, .16, .8, (30, 70, 40)), ('SERIES 112', art.SAN, .8, .85, .8, (30, 70, 40))], bg=(150, 176, 140), seed=6); SP = paper('strip', st)
    sweep([(0, f, z) for f, z in cr([(-14.4, 172), (-14.2, 192), (-13.2, 203.6), (0, 204.2), (13.2, 203.6), (14.2, 192), (14.4, 172)], 6)], 1, SP, flat=(6, .12), proj=planar(-6, 6, 172, 208))
    finish('whiskey', 2048, {}, {'hand_r': (0, 0, 80), 'mouth': (0, 0, 204)}, tags=['loot', 'drink'], notes='Pint of rye. glass_clear and glass_whiskey are constant see-through materials.', views=((-.5, -1, .3), (1, -.8, .5)), px=(900, 1100), zoom=[((0, 0, 175), 40, (-.6, -1, .4))])
def jug():
    start((0, 0, 0)); CR = mat('salt', '#b9ab8c', '#9d8d6c', rough=.24, var=25, bump=.12, bump_scale=700, spots='#6d5230', spot_amt=.55, dust=.12, dirt=.9, scratch=.15, ao=.012, wear='#8f7d5e', wear_metal=0., wear_amt=.25); BR = mat('slip', '#3a1d0e', '#54301a', rough=.16, var=20, bump=.05, dust=.16, dirt=.8, scratch=.15, ao=.012, wear='#7a4c2a', wear_metal=0., wear_amt=.4, wear_rough=.3, edge=1.5)
    bod = lathe(cr([(3, 60), (0, 74), (2, 80), (8, 83), (60, 85.6), (118, 86), (134, 85.6)], 7), CR, axis='z', n=128); lathe([(3, 60), (4, 30), (4, 0)], CR, axis='z')
    top = [lathe(cr([(132, 85.7), (136, 86.6), (150, 85), (176, 76), (200, 57), (216, 38), (226, 25), (232, 20), (240, 17), (246, 17)], 6) + cr([(248, 21), (252, 23), (260, 23), (264, 20), (264.6, 15), (262, 13), (240, 12.4)], 4) + [(240, 0)], BR, axis='z', n=128), sweep(cr([(0, -21, 252), (0, -40, 256), (0, -60, 250), (0, -78, 226), (0, -82, 196), (0, -74, 176)], 8), 9.4, BR, n=24, taper=[1.1, .95, .9, .95, 1.05, 1.35]), lathe([(-7, 0), (-5, 10), (0, 13), (5, 10), (7, 0)], BR, (0, -72, 178), 'f')]; fuse(top, .9, 4, 40000); r = np.random.default_rng(1)
    for v in bod.data.vertices: a = math.atan2(v.co.x, v.co.y); k = 1 + .0035 * math.sin(2 * a + 1) + .002 * math.sin(3 * a + v.co.z * 40); v.co.x *= k; v.co.y *= k
    CB = mat('cobalt', '#1c2c5a', '#33457a', rough=.25, dust=.1); stamp('2', (0, 120, 100), 46, CB, bod, d=(0, -1, 0), lift=.12, font=art.SERI); lathe([(250, 11.6), (276, 12.8), (278, 12.2), (278.4, 0)], mat('cork', '#a87b4e', '#7f5733', rough=.9, var=500, bump=.5, dust=.1, spots='#3f2a16', spot_amt=.5), axis='z', node='cork')
    finish('moonshine_jug', 2048, {'cork': (0, 0, 262)}, {'hand_r': (0, -80, 226), 'mouth': (0, 0, 264)}, tags=['loot', 'drink', 'moonshine'], notes='Two gallon stoneware whisky jug, brown slip over salt glaze.', views=((-1, -.8, .35), (1, -1, .6)), px=(900, 1000), zoom=[((0, -30, 215), 70, (-1, -.5, .5))])

# ---- everyday things
def newspaper():
    start((0, 0, 0)); im = art.newspaper(); NP = mat('newsprint', '#e2d8bf', '#d6caa9', rough=.9, var=40, image=im, multiply=True, dust=.06, dirt=.6, ao=.008, bump=.05, bump_scale=2200); W, H = 432, 280; r = np.random.default_rng(4); K = 7
    for k in range(K):          # each leaf runs from the top edge down to the fold and back underneath
        q = K - k; ph = r.random(5) * 6.28; dx, df = r.normal(0, 1.1), r.normal(0, 1.2) - (k * .5); gap = .75; half = q * gap + .4
        def fn(u, v, k=k):
            x = (u - .5) * W + dx; s = (v - .5) * 2; f = min(1, abs(s)) ** 2; L = H - 4; y = -H / 2 + L * (1 - f); b = math.sqrt(max(0, 1 - max(0, (y - (H / 2 - 4 - half * 1.8)) / (half * 1.8 + .01)) ** 2)); puff = 1 + 2.4 * math.exp(-((H / 2 - y) / 60)) ; wv = 1.6 * math.sin(u * 5 + ph[0]) * math.sin(y * .012 + ph[1]) + 1.1 * math.sin(u * 9 + y * .02 + ph[2]); z = half * b * puff * (1 if s > 0 else -1) + K * gap * 1.9 + (wv * (1.2 if s > 0 else .25) * (.4 + .6 * (1 - k / K))); 
            if s > 0 and k == 0: z += 9 * max(0, (u - .82) / .18) ** 2 * max(0, 1 - (y + H / 2) / 90)
            return x, y + df, max(.3, z)
        o = grid(fn, 40, 72, NP, thick=.11, small=0 < k < K - 1, uvw=1 if k == 0 else .45); me = o.data; n = len(me.vertices); g = np.array([(i / 40, .5 + .5 * math.copysign((j / 36 - 1) ** 2, j - 36)) for j in range(73) for i in range(41)]); o['vs'] = 2.; o['back'] = .3; at = me.attributes.new('flat', 'FLOAT2', 'POINT'); at.data.foreach_set('vector', np.stack([g[:, 0], g[:, 1]], 1).astype('f').ravel()); PROJ[o.name] = 'flat'
    finish('newspaper', 4096, {}, {'hand_l': (-190, 40, 6)}, tags=['prop', 'document'], notes='Dallas Dispatch, folded once, 432 x 280 mm. The front page is legible.', views=((-.25, -1, 1.1), (1, -.8, .45)), px=(1200, 900), zoom=[((60, 60, 10), 110, (-.2, -1, 1.6))])
def lantern():
    start((0, 0, 0)); T = mat('tin', (.30, .30, .29), (.2, .2, .19), rough=.42, metal=1., var=45, contrast=(.35, .6), scratch=.5, dust=.2, dirt=1., ao=.01, spots='#6b3d20', spot_amt=.75, wear='#a9a59a', wear_amt=.4, smudge=.16, bump=.03); BR = brass(); SO = mat('soot', (.02, .018, .016), rough=.9, dust=.05)
    lathe(cr([(4, 0), (4, 60), (1, 74), (0, 79), (1, 81.4), (3, 81.6)], 3) + [(5, 80.6), (6, 79), (7, 79)] + cr([(8, 79), (30, 78.6), (44, 77), (52, 70), (58, 56), (62, 40)], 5) + [(62, 30), (64, 28), (72, 27), (73, 25)], T, axis='z', n=128); fc = lathe([(50, 12), (58, 12), (59, 13), (66, 13), (67, 12), (67, 0)], BR, (52, 30, 0), 'z'); [cyl(59.6, 65.6, .7, BR, (52 + math.cos(a) * 13, 30 + math.sin(a) * 13, 0), 'z', n=8, small=True) for a in [i * PI / 14 for i in range(28)]]
    lathe([(66, 27), (74, 36), (78, 38), (82, 38), (82, 33), (76, 30)], T, axis='z', n=96); pf = lathe([(74, 30), (84, 26), (90, 17), (94, 13), (97, 12), (97, 8), (90, 8)], BR, axis='z', n=80); cut(pf, *[cyl(0, 60, 1.6, SO, (0, 0, 80), 'f', keep=False) for _ in (0,)]); [lathe([(0, 1.3), (.3, 0)], SO, (math.cos(a) * 28.4, math.sin(a) * 28.4, 78.6), 'z', n=12, small=True) for a in [i * PI / 14 for i in range(28)]]
    wk = grid(lambda u, v: ((u - .5) * 16, .5 * math.sin(u * 20), 88 + 14 * v + (1.2 * math.sin(u * 13) if v == 1 else 0)), 16, 6, mat('wick', '#7d7058', '#2c251d', rough=.95, weave=.5), thick=1.4)
    lathe(cr([(82, 33), (84, 35), (92, 40), (112, 47.6), (134, 49.6), (158, 46), (180, 39), (196, 35), (204, 34.6), (206, 34)], 6) + cr([(206, 32), (196, 33), (178, 37), (158, 44), (134, 47.6), (112, 45.6), (92, 38), (84, 33)], 6), clear('glass_clear', (.9, .92, .86), .16, .06), axis='z', n=112)
    FL = kit.material('flame', (1, .62, .2), .5, 0.); b = kit.principled(FL); b.inputs['Emission Color'].default_value = (1, .45, .1, 1); b.inputs['Emission Strength'].default_value = 25.; fl = lathe(cr([(99, 0), (100, 4), (106, 6.6), (114, 5.4), (126, 2.2), (138, .2)], 5), FL, axis='z', n=32, node='flame'); fl.data.transform(Matrix.Diagonal((1.5, .55, 1, 1)))
    lathe(cr([(204, 36), (206, 40), (210, 41), (216, 40)], 3) + [(218, 38), (230, 36), (232, 41), (238, 42), (240, 40), (246, 34)] + cr([(248, 34), (262, 31), (274, 22), (280, 10), (281, 0)], 4), T, axis='z', n=96); [plate([(-2.6, 220), (2.6, 220), (2.6, 228), (-2.6, 228)], 1.2, SO, x=0, small=True).data.transform(Matrix.Rotation(a, 4, 'Z') @ Matrix.Translation((.0373, 0, 0))) for a in [i * PI / 10 for i in range(20)]]
    for s in (1, -1):        # side tubes carry the air down from the hood
        t = sweep(cr([(s * 34, 0, 236), (s * 56, 0, 240), (s * 74, 0, 226), (s * 78, 0, 190), (s * 79, 0, 130), (s * 78, 0, 78), (s * 73, 0, 58), (s * 62, 0, 50)], 9), 7.6, T, n=32); 
        for v in t.data.vertices: v.co.y *= 1.35
        for z in (100, 172): sweep([(s * 78.4 + 8.6 * math.cos(a), 11 * math.sin(a), z) for a in [i * PI / 20 for i in range(40)]], .9, T, n=8, closed=True, small=True)
        lathe([(s * 84, 5), (s * 88, 5), (s * 89, 3.6), (s * 89, 0)], T, (0, 0, 210), 'x')
    W_ = mat('wire', (.2, .19, .18), (.12, .1, .09), rough=.5, metal=1., spots='#6b3d20', spot_amt=.7, scratch=.3)
    for s in (1, -1): sweep(cr([(s * 74, 0, 104), (s * 60, s * 32, 106), (s * 24, s * 52, 108), (-s * 24, s * 52, 108), (-s * 60, s * 32, 106), (-s * 74, 0, 104)], 7), 1.3, W_, n=12); sweep(cr([(s * 74, 0, 168), (s * 60, s * 30, 166), (s * 24, s * 50, 164), (-s * 24, s * 50, 164), (-s * 60, s * 30, 166), (-s * 74, 0, 168)], 7), 1.3, W_, n=12); [sweep(cr([(x, s * 40, 80), (x, s * 51, 108), (x, s * 53, 136), (x, s * 49, 164), (x, s * 38, 196)], 6), 1.3, W_, n=12) for x in (-14, 14)]
    sweep(cr([(-88, 0, 210), (-92, 4, 216), (-88, 30, 250), (-58, 62, 296), (0, 78, 318), (58, 62, 296), (88, 30, 250), (92, 4, 216), (88, 0, 210)], 9), 1.8, W_, n=14, node='bail'); lathe([(-26, 0), (-26, 5.6), (-24, 6.4), (24, 6.4), (26, 5.6), (26, 0)], walnut(), (0, 77, 317), 'x', node='bail') if 0 else None
    sweep(cr([(34, 0, 78), (52, 8, 80), (64, 14, 82), (70, 16, 82)], 6), 1.2, W_, n=12); lathe([(0, 0), (0, 7.4), (1, 8), (3, 8), (4, 7.4), (4, 0)], BR, (70, 16, 82), 'x'); sweep(cr([(-78, 8, 150), (-86, 14, 152), (-90, 20, 140), (-90, 22, 120)], 6), 1.6, W_, n=12)
    fb = lathe([(0, 0), (.4, 14), (0, 15)], BR, (0, 79, 24), 'f', small=True) if 0 else None; stamp('DAYLITE', (0, 120, 28), 11, kitstamp(), [ob(PARTS[0])], d=(0, -1, 0)); stamp('No. 2', (0, 120, 14), 5, kitstamp(), [ob(PARTS[0])], d=(0, -1, 0))
    COL[:] = [((0, 0, 140), (176, 166, 284))]
    finish('lantern', 4096, {'bail': (0, 0, 210), 'flame': (0, 0, 98)}, {'light': (0, 0, 114), 'hand_r': (0, 78, 318)}, tags=['prop', 'light', 'tool'], notes='Cold blast hurricane lantern. Hide flame when out; put the light at socket light. bail turns about X.', views=((-.8, -1, .35), (1, -.8, .5)), px=(900, 1100), zoom=[((0, 0, 85), 70, (-.6, -1, .5)), ((0, 0, 230), 75, (.8, -1, .4))])
def crowbar():
    start((0, 0, 0)); ZONES[:] = [(0, 380, 30, 60, .8), (0, -330, 0, 60, .7), (0, 0, 0, 150, .35)]; I = mat('barpaint', '#1d2a33', '#2a3a42', rough=.45, var=40, wear='#8d8579', wear_amt=.75, wear_metal=1., wear_rough=.45, spots='#6b3d20', spot_amt=.55, scratch=.7, dust=.15, dirt=.6, bump=.12, bump_scale=700, edge=1.6, smudge=.15)
    path = cr([(0, -380, -9), (0, -340, -3), (0, -300, 0), (0, -150, 0), (0, 0, 0), (0, 150, 0), (0, 290, 0), (0, 336, 5), (0, 366, 26), (0, 376, 56), (0, 362, 84), (0, 336, 98), (0, 310, 96)], 14); m = len(path); V = []; k = 48
    for j, c in enumerate(path):
        t = j / (m - 1); a = Vector(path[max(0, j - 1)]); b = Vector(path[min(m - 1, j + 1)]); d = (b - a).normalized(); u = d.cross(Vector((1, 0, 0))).normalized(); e0 = max(0, 1 - t / .13); e1 = max(0, (t - .84) / .16); w = 9.6 + 5 * e0 ** 1.2 + 6 * e1 ** 1.1; h = 9.6 * (1 - .86 * e0 ** .9) * (1 - .84 * e1 ** 1.); flat = max(e0, e1)
        for i in range(k):
            q = 2 * PI * i / k; hx = math.cos(PI / 6) / math.cos((q % (PI / 3)) - PI / 6); hx = 1 + (hx - 1) * .86 - .05; sx = math.copysign(abs(math.cos(q)) ** .55, math.cos(q)); sy = math.copysign(abs(math.sin(q)) ** .55, math.sin(q)); g = min(1, flat * 2.5); x = math.cos(q) * hx * (1 - g) + sx * g; y = math.sin(q) * hx * (1 - g) + sy * g; V.append(tuple(Vector(c) + Vector((1, 0, 0)) * x * w + u * y * h))
    o = add(V, [(j * k + i, j * k + (i + 1) % k, (j + 1) * k + (i + 1) % k, (j + 1) * k + i) for j in range(m - 1) for i in range(k)] + [list(range(k)), list(range((m - 1) * k, m * k))], I, sharp=28)
    cut(o, prism([(-5.6, 300), (0, 346), (5.6, 300)], 60, 130, I, 'z', keep=False)); o['bevel'] = .5; o['seg'] = 2; stamp('DROP FORGED', (0, 60, 30), 7, mat('barstamp', '#141c22', rough=.6, dust=.2), o, d=(0, 0, -1), up=(1, 0, 0)); stamp('24', (0, 110, 30), 7, mat('barstamp', '#141c22'), o, d=(0, 0, -1), up=(1, 0, 0))
    COL[:] = [((0, -20, -2), (30, 720, 26)), ((0, 345, 50), (34, 80, 110))]
    finish('crowbar', 2048, {}, {'tip': (0, 312, 96), 'hand_l': (0, -200, 0)}, tags=['tool', 'melee'], notes='Gooseneck wrecking bar, 760 mm, chipped blue-black paint. Hook points forward and up.', views=((-1, -.4, .5), (1, -1, .5)), px=(1200, 560), zoom=[((0, 345, 55), 60, (-1, -.6, .6)), ((0, -340, 0), 60, (-1, .6, .8))])
def bandage():
    start((0, 0, 0)); GZ = mat('gauze', '#ddd4c0', '#cfc4aa', rough=.95, weave=1.15, var=20, dust=.05, dirt=.8, ao=.006, bump=.05, spots='#b8a27c', spot_amt=.3)
    def roll(u, v): T_ = 14; a = u * T_ * 2 * PI; r = 4 + 1.38 * u * T_ + .5 * math.sin(a * 2.3 + v * 3) + .35 * math.sin(v * 24 + a); return r * math.cos(a), 26 - 52 * v + .9 * math.sin(a * .7), 24.5 + r * math.sin(a)
    g = grid(roll, 760, 12, GZ, thick=.75)
    def tail(u, v): f = 26 - 52 * v; x = 23.4 + 76 * u; z = .7 + 23.4 * max(0, 1 - u * 2.4) ** 2.2 + 3 * math.sin(u * 7 + v) * min(1, u * 3) * (1 if u > .3 else 0) ** 1 + 1.2; return x + 1.2 * math.sin(v * 5), f + 6 * u * u + (1.2 * math.sin(v * 60) if u > .995 else 0), max(.6, z)
    grid(tail, 90, 14, GZ, thick=.5)
    # iodine bottle
    G_ = clear('glass_brown', (.055, .018, .003), .82, .04); q = Matrix.Translation((-.058, .006, 0)); parts = [zloft([(1, 0, 13, 13, 0, 2), (0, 0, 15, 15, 0, 2), (3, 0, 17, 17, 0, 2), (46, 0, 17, 17, 0, 2), (54, 0, 13, 13, 0, 2), (58, 0, 8.4, 8.4, 0, 2), (68, 0, 8, 8, 0, 2)], G_, fine=5, n=64)]
    im = art.label('iodine', 900, 620, [('TINCTURE', art.SERB, .08, .22, .6, None), ('IODINE', art.SERB, .27, .5, .8, (150, 20, 16)), ('POISON', art.SAN, .57, .7, .4, (150, 20, 16)), ("FINCH'S DRUG STORE", art.SERB, .78, .86, .74, None), ('JOPLIN, MO.', art.SAN, .89, .94, .3, None)], bg=(232, 224, 200), seed=8, stain=.7); LB = paper('iodlabel', im, spots='#6b3414', spot_amt=.5)
    def lab(u, v): a = PI / 2 + (.5 - u) * 2.5; return 17.7 * math.cos(a), 17.7 * math.sin(a), 8 + 32 * v
    parts += [grid(lab, 40, 8, LB, thick=.1, proj=lambda c: (.5 - (np.arctan2(c[:, 1] + 6, c[:, 0] + 58) - PI / 2) / 2.5, (c[:, 2] - 8) / 32))]; BK = mat('bakelite', (.02, .013, .01), (.035, .02, .013), rough=.3, dust=.1, scratch=.3); parts += [lathe([(64, 9.6), (65, 10.4), (76, 10.4), (77, 9.4), (77, 0)], BK, axis='z')] + [cyl(65.6, 75.4, .5, BK, (math.cos(a) * 10.3, math.sin(a) * 10.3, 0), 'z', n=8, small=True) for a in [i * PI / 18 for i in range(36)]]
    [transform(p, q) for p in parts]
    [grid(lambda u, v, k=k: (-20 + 56 * u + k * .8 * (-1) ** k, 38 + 50 * v + k * .5, 1.2 + k * 1.1 + 1. * math.sin(u * 6 + k) * math.sin(v * 5) + (4 * max(0, u - .7) if k == 2 else 0)), 40, 36, GZ, thick=.55) for k in range(5)]
    finish('bandage', 2048, {}, {}, tags=['medical', 'pickup'], notes='Gauze roll, folded pads and a bottle of iodine.', zoom=[((0, 10, 26), 45, (-.5, -1, .7))], **V2)
def _plate(name, num, state, year, bg, fg, notes=''):
    """Stamped steel licence plate, 343 x 140 mm, standing, face to the front."""
    start((0, 0, 70)); PT = mat('plate', bg, bg, rough=.5, var=20, scratch=.6, dust=.3, dirt=.9, wear='#7a746a', wear_amt=.55, wear_metal=.7, wear_rough=.6, spots='#6b3d20', spot_amt=.6, edge=1., smudge=.1, bump=.03); FG = mat('digits', fg, fg, rough=.5, scratch=.6, dust=.25, dirt=.7, wear='#7a746a', wear_amt=.7, wear_metal=.7, wear_rough=.6, spots='#6b3d20', spot_amt=.4, edge=.8)
    W, H = 343, 140; r = np.random.default_rng(len(num)); ph = r.random(4) * 6.28
    def warp(x, z): return 1.8 * math.sin(x * .011 + ph[0]) + 1.1 * math.sin(z * .03 + x * .016 + ph[1]) - 5 * max(0, (x - 120) / 50) ** 2 * max(0, (z - 90) / 50)
    def sd(x, z): qx, qz = abs(x) - W / 2 + 12, abs(z - 70) - H / 2 + 12; return math.hypot(max(qx, 0), max(qz, 0)) + min(max(qx, qz), 0) - 12
    def fn(u, v): x, z = (u - .5) * W, v * H; cx, cz = W / 2 - 12, H / 2 - 12; dx, dz = x, z - 70; ex, ez = max(0, abs(dx) - cx), max(0, abs(dz) - cz); l = max(ex, ez); q = math.hypot(ex, ez); k = l / q if q > 0 else 1; x = math.copysign(min(abs(dx), cx) + ex * k, dx); z = 70 + math.copysign(min(abs(dz), cz) + ez * k, dz); d = -sd(x, z); em = 1.5 * math.exp(-((d - 5) / 1.7) ** 2); return x, em + warp(x, z), z
    pl = grid(fn, 260, 110, PT, thick=.9); hs = []
    for x in (-88, 88):
        for z in (124, 16): c = cyl(-20, 20, 3.4, FG, (x, 0, z), 'f', keep=False); hs.append(c); s = loft([(-20, z, 6.5, 3.2, 0, 2, x), (20, z, 6.5, 3.2, 0, 2, x)], FG, keep=False); hs.append(s)
    cut(pl, *hs)
    def text(t, x, z, size, sq, h=1.7):
        cu = bpy.data.curves.new('t', 'FONT'); cu.body = t; cu.size = size; cu.align_x = 'CENTER'; cu.align_y = 'CENTER'; cu.extrude = h * .22; cu.bevel_depth = .8; cu.bevel_resolution = 3; cu.resolution_u = 8; cu.space_character = 1.08; cu.font = bpy.data.fonts.load(art.SAN, check_existing=True); o = bpy.data.objects.new('t', cu); bpy.context.collection.objects.link(o); bpy.context.view_layer.update(); me = bpy.data.meshes.new_from_object(o); bpy.data.objects.remove(o); vs = [(v.co.x * sq + x, v.co.z + .35 + warp(v.co.x * sq + x, v.co.y + z), v.co.y + z) for v in me.vertices]; add(vs, [tuple(f.vertices) for f in me.polygons], FG, node='digits', solid=True, sharp=40)
    text(num, 0, 60, 96, .84 * min(1, 7 / len(num))); text(state, -26, 121, 25, .95, 1.2); text(year, 128, 121, 25, .9, 1.2)
    finish(name, 1024, {}, {}, tags=['prop', 'plate', state.lower()], notes=f'Embossed steel plate, {state} 19{year}. digits is a separate node with the raised lettering, so other numbers can replace it. ' + notes, views=((-.35, -1, .15), (.9, -1, .4)), px=(1000, 560))
def plate_tx(): _plate('plate_tx', '174-853', 'TEXAS', '33', '#1b2a4a', '#e2d9c0')
def plate_ok(): _plate('plate_ok', '62-4097', 'OKLA', '33', '#e0d6bb', '#7a1a14')
def plate_mo(): _plate('plate_mo', '318-560', 'MO', '33', '#26412c', '#e4d8b2')
def plate_la(): _plate('plate_la', '208-914', 'LA', '34', '#d8b23c', '#1d1a18')
def plate_ks(): _plate('plate_ks', '3-17198', 'KANSAS', '34', '#23211e', '#d9a83a')
ALL = dict(money_bag=money_bag, cash_bundle=cash_bundle, cash_pile=cash_pile, cash_loose=cash_loose, coins=coins, necklace=necklace, diamond_ring=diamond_ring, pocket_watch=pocket_watch, brooch=brooch, whiskey=whiskey, moonshine_jug=jug, newspaper=newspaper, lantern=lantern, crowbar=crowbar, bandage=bandage, plate_tx=plate_tx, plate_ok=plate_ok, plate_mo=plate_mo, plate_la=plate_la, plate_ks=plate_ks)
if __name__ == '__main__': run(ALL, sys.argv[1:])
