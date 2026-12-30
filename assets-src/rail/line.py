"""Track, signals and lineside equipment."""
from parts import *
define('tie', tex.timber, wood=(.23, .18, .135), dust=.5, seed=201, S=1.5, strength=1.3)
define('ballast', tex.gravel, cells=34, S=1.4, tone=(.50, .47, .43), seed=203)
define('stone', tex.gravel, cells=5, S=.9, tone=(.43, .405, .37), seed=205, strength=.35)
define('railside', tex.rusty, bright=.8, seed=207)
define('railtop', tex.bare, color=(.66, .65, .63), rough=.22, seed=209)
define('white', tex.steel, color=(.80, .78, .72), rust=.12, dust=.5, rough=.6, seed=211)
define('redp', tex.steel, color=(.43, .12, .09), rust=.12, dust=.45, rough=.55, seed=213)
define('yellowp', tex.steel, color=(.66, .50, .17), rust=.12, dust=.45, rough=.55, seed=215)
define('grey_iron', tex.steel, color=(.26, .26, .25), rust=.2, dust=.5, rough=.6, seed=217)
define('whitewood', tex.boards, k=8, S=1.2, paint=(.76, .74, .68), peel=.24, seed=219, gap=0)
define('concrete', tex.concrete, seed=221)
RP = [(-.07, 0), (.07, 0), (.07, .011), (.012, .026), (.009, .105), (.034, .122), (.036, .15), (.028, .159), (-.028, .159), (-.036, .15), (-.034, .122), (-.009, .105), (-.012, .026), (-.07, .011)]   # 100 lb rail
LUMP = [(1, 1, 1), (-1, 1, 1), (-1, -1, 1), (1, -1, 1), (1, 1, -1), (-1, 1, -1), (-1, -1, -1), (1, -1, -1), (0, 0, 1.5), (1.5, 0, 0), (-1.5, 0, 0), (0, 1.5, 0), (0, -1.5, 0)]
LF = [(8, 0, 1), (8, 1, 2), (8, 2, 3), (8, 3, 0), (9, 4, 0), (9, 0, 3), (9, 3, 7), (9, 7, 4), (10, 1, 5), (10, 5, 6), (10, 6, 2), (10, 2, 1), (11, 0, 4), (11, 4, 5), (11, 5, 1), (11, 1, 0), (12, 3, 2), (12, 2, 6), (12, 6, 7), (12, 7, 3), (4, 7, 6, 5)]
def stone(b, p, r):
    q = Matrix.Rotation(b.r.uniform(0, 6.3), 3, V((b.r.uniform(-1, 1), b.r.uniform(-1, 1), .4))); sq = V((b.r.uniform(.7, 1.1), b.r.uniform(.7, 1.1), b.r.uniform(.5, .9))); vs = []
    for c in LUMP: a = V(c).normalized() * (r * b.r.uniform(.78, 1.12)); vs.append(V(p) + q @ V((a.x * sq.x, a.y * sq.y, a.z * sq.z)))
    b.add(vs, LF, [[(0, 0), (r, 0), (r, r), (0, r)][:len(t)] for t in LF], False)
def rail(b, x, y0, y1, joint=None):
    b.mat('railside').sweep([(u + 0, v - .159) for u, v in RP], (x, y0, 0), (x, y1, 0), up=Z); b.mat('railtop').box((x, (y0 + y1) / 2, .0004), (.056, y1 - y0, .002), ch=0)
    if joint is not None:
        for s in (-1, 1): b.mat('railside').box((x + s * .021, joint, -.092), (.022, .62, .072), ch=.006); [b.cyl((x + s * .03, joint + (i - 1.5) * .15, -.09), (x + s * .055, joint + (i - 1.5) * .15, -.09), .016, seg=6) for i in range(4)]
def ties(b, L, n, w=2.6, zt=-.178, jitter=1.):
    for i in range(n):
        y = -L / 2 + (i + .5) * L / n; j = b.r.uniform; b.mat('tie').box((j(-.05, .05) * jitter, y + j(-.015, .015) * jitter, zt - .088), (w + j(-.05, .05), .215 + j(-.02, .015), .176), ch=.014, rot=j(-.012, .012) * jitter)
        for s in (-1, 1): b.mat('railside').box((s * (G + .036), y, zt + .009), (.19, .28 - .08, .016), ch=.003); [b.cyl((s * (G + .036) + q * .082, y + q * .05, zt), (s * (G + .036) + q * .082, y + q * .05, zt + .042), .010, seg=6) or b.box((s * (G + .036) + q * .072, y + q * .05, zt + .043), (.034, .024, .012), ch=.003) for q in (-1, 1)]
def bed(b, L, n=5200, top=-.24, w=3.5, h=.42):
    import mathutils; nz = mathutils.noise.noise
    def z(x, y): a = abs(x); return top - max(0, a - 1.45) * .52 + nz(V((x * 2.5, y * 2.5, 1))) * .03 - (.03 if a < 1.35 else 0)
    b.mat('ballast').grid(lambda u, v: ((u - .5) * 2 * (w - .3), (v - .5) * L, max(z((u - .5) * 2 * (w - .3), (v - .5) * L) - .02, -.95)), 44, int(L * 6), wu=2 * w, wv=L); b.mat('stone')
    for _ in range(n): x = b.r.uniform(-1, 1); x = x * (w - .35) if b.r.random() < .8 else b.r.uniform(-w, w); y = b.r.uniform(-L / 2 + .03, L / 2 - .03); stone(b, (x, y, max(z(x, y) + b.r.uniform(-.012, .014), -.93)), b.r.uniform(.016, .036) if b.r.random() < .8 else b.r.uniform(.036, .048))
def track(b, L=10.): bed(b, L, 15000); ties(b, L, 18); [rail(b, s * (G + .036), -L / 2, L / 2, joint=(s * 2.4)) for s in (-1, 1)]; b.col((0, 0, -.45), (5., L, .55)); [b.col((s * (G + .036), 0, -.08), (.07, L, .16)) for s in (-1, 1)]
def track_open(b, L=10.): ties(b, L, 22, w=2.75, jitter=.4); [rail(b, s * (G + .036), -L / 2, L / 2, joint=(s * 2.4)) for s in (-1, 1)]; [b.mat('tie').box((s * 1.24, 0, -.13), (.2, L, .13), ch=.012) for s in (-1, 1)]; b.col((0, 0, -.27), (2.7, L, .2))
def crossing(b):
    """Plank road crossing, 7 m of road, tops level with the rail."""
    L = 7.2; bed(b, L, 8000); ties(b, L, 13); [rail(b, s * (G + .036), -L / 2, L / 2) for s in (-1, 1)]
    for x0, x1 in ((-.60, .60), (-1.55, -.82), (.82, 1.55)):
        k = round((x1 - x0) / .24)
        for i in range(k): x = x0 + (i + .5) * (x1 - x0) / k; b.mat('tie').box((x, b.r.uniform(-.06, .06), -.045 + b.r.uniform(-.008, .003)), ((x1 - x0) / k - .012, L - .5, .085), ch=.012); [b.mat('railside').cyl((x + q * .06, y, -.004), (x + q * .06, y, .003), .014, seg=8) for q in (-1, 1) for y in (-2.9, -1, 1, 2.9)]
    b.col((0, 0, -.3), (3.2, L, .6))
def crossbuck(b):
    b.mat('whitewood').box((0, 0, 1.75), (.15, .15, 3.5), ch=.015); b.mat('tie', (.4, .4, .4)).box((0, 0, .35), (.154, .154, .7), ch=.012); b.mat('whitewood')
    for a, w, y in ((.785, ('RAIL', 'ROAD'), -.10), (-.785, ('CROSS', 'ING'), -.128)):
        b.push(Matrix.Translation((0, y, 3.0)) @ Matrix.Rotation(-a, 4, 'Y')); b.mat('whitewood').box((0, 0, 0), (1.52, .025, .235), ch=.004); [b.text(t, (q * .44, -.0135, -.07), X, Z, .14, key='blackp', gap=.22) for t, q in zip(w, (-1, 1))]; [b.mat('grey_iron').rivet((q * .12, -.014, 0), -Y, .014) for q in (-1, 1)]; b.pop()
    b.mat('whitewood').box((0, -.10, 2.05), (.62, .022, .36), ch=.004); b.text('LOOK OUT', (0, -.112, 2.11), X, Z, .072, key='blackp'); b.text('FOR THE CARS', (0, -.112, 1.95), X, Z, .052, key='blackp'); b.col((0, 0, 1.75), (.2, .2, 3.5))
define('blackp', tex.steel, color=(.10, .10, .10), rust=.05, dust=.4, rough=.6, seed=223, S=1.3)
def semaphore(b):
    H = 7.6; b.mat('concrete').box((0, 0, .1), (.8, .8, .5), ch=.03); b.mat('grey_iron').lathe([(.16, .34), (.16, .37), (.09, .40), (.082, .5), (.07, 3.6), (.075, 3.62), (.075, 3.7), (.06, 3.72), (.052, H), (.07, H + .02), (.03, H + .12), (0, H + .14)], (0, 0, 0), Z, seg=22)
    b.box((0, .17, 1.0), (.42, .30, .9), ch=.02); b.box((0, .015, 1.0), (.36, .02, .8), ch=.008); b.cyl((.14, -.002, 1.0), (.14, .012, 1.0), .02, seg=10); ladder(b, (0, .36, .2), Z, X, Y, 7.0, W=.36, step=.32, off=.0); [b.beam((s * .18, .36, .1), (s * .18, .30, 7.4), .035, .01, up=X) for s in (-1, 1)]; [b.beam((0, .06, z), (0, .34, z), .03, .012) for z in (2.2, 4.2, 6.2)]
    b.beam((-.35, .22, 6.05), (.35, .22, 6.05), .03, .03); [b.box((x, .30, 6.0), (.045, .36, .03)) for x in [-.35 + i * .07 for i in range(11)]]; b.tube([(-.35, .46, 6.0), (-.35, .46, 7.0), (.35, .46, 7.0), (.35, .46, 6.0)], .014, curve=False)
    b.tube([(.10, .02, 1.45), (.10, .0, 4), (.10, -.03, 7.0)], .011); z = 7.1; b.box((.0, -.1, z), (.16, .16, .22), ch=.03); b.box((-.27, -.12, z), (.17, .2, .3), ch=.03); b.mat('lamp').cyl((-.27, -.21, z), (-.27, -.235, z), .07, seg=18); b.mat('grey_iron').lathe([(.075, 0), (.085, .0), (.085, .05), (.075, .05)], (-.27, -.21, z), -Y, seg=18); b.lathe([(.07, 0), (.08, .02), (.04, .08), (0, .1)], (-.27, -.12, z + .15), Z, seg=14)
    b.node('arm', (0, -.2, z)).mat('grey_iron').cyl((0, -.14, z), (0, -.27, z), .05, seg=14, ch=.008); b.mat('redp').prism([(.10, -.09), (1.25, -.115), (1.17, 0), (1.25, .115), (.10, .09)], (0, -.23, z), X, Z, .018); b.mat('white').prism([(.92, -.110), (1.02, -.112), (.95, 0), (1.02, .112), (.92, .110), (.85, 0)], (0, -.241, z), X, Z, .003)
    sp = [(.05, -.12), (.05, .12), (-.12, .36), (-.42, .34), (-.5, .05), (-.42, -.3), (-.15, -.32)]; b.mat('grey_iron')
    for i, (t, k) in enumerate(((0, 'lamp_red'), (.85, 'lamp'), (-.85, 'lamp_green'))): c = V((-.27 * math.cos(t), -.25, z + .27 * math.sin(t) * 1.02)); b.mat('grey_iron').lathe([(.085, -.012), (.105, -.012), (.105, .012), (.085, .012), (.085, -.012)], c, Y, seg=20); b.beam((0, -.25, z), c * .72 + V((0, -.25, z)) * .28, .04, .014, up=Y); b.mat(k).cyl(c - Y * .004, c + Y * .004, .086, seg=20)
    b.node('body'); b.empty('lamp', (-.27, -.26, z)); b.col((0, .1, 3.8), (.5, .6, 7.6))
def switch_stand(b):
    [b.mat('tie').box((q, 0, -.09), (.22, 1.9, .18), ch=.015) for q in (-.27, .27)]; b.mat('grey_iron').box((0, -.2, .015), (.72, .32, .03), ch=.006); b.lathe([(.16, 0), (.12, .06), (.05, .2), (.04, .42), (.06, .45), (.10, .46), (.10, .49), (.03, .5), (.025, 1.5)], (0, -.2, .03), Z, seg=18); b.tube([(0, -.2, .5), (.12, -.2, .52), (.36, -.2, .42), (.38, -.2, .2)], .018); b.beam((0, -.2, .04), (0, .9, -.02), .05, .02)
    b.node('target', (0, -.2, 1.5)); z = 1.62; b.mat('redp').cyl((0, -.212, z), (0, -.2, z), .21, seg=30); b.mat('white').box((.0, -.2, z), (.012, .5, .22), ch=.002); b.mat('grey_iron').box((0, -.2, 1.98), (.17, .17, .22), ch=.02); b.lathe([(.07, 0), (.09, .02), (.05, .07), (0, .08)], (0, -.2, 2.09), Z, seg=14); [b.mat('lamp_red' if a else 'lamp_green').cyl(V((0, -.2, 1.98)) + d * .085, V((0, -.2, 1.98)) + d * .11, .055, seg=16) for d, a in ((Y, 1), (-Y, 1), (X, 0), (-X, 0))]; b.node('body'); b.col((0, -.2, 1), (.4, .4, 2))
def water_crane(b):
    b.mat('concrete').lathe([(.62, -.1), (.6, .12), (0, .13)], (0, 0, 0), Z, seg=24); b.mat('grey_iron').lathe([(.34, .12), (.34, .17), (.24, .2), (.2, .3), (.17, .5), (.16, 2.7), (.19, 2.72), (.19, 2.8), (.16, 2.82), (.15, 3.3), (.18, 3.32), (.18, 3.4), (.05, 3.55), (0, 3.6)], (0, 0, 0), Z, seg=26); b.ring((0, 0, .17), Z, .29, 10, r=.02, out=False)
    b.node('spout', (0, 0, 3.05)).tube([(0, 0, 3.1), (0, -.4, 3.12), (0, -1.6, 3.10), (0, -2.6, 3.05), (0, -2.95, 2.9), (0, -3.02, 2.6)], .12, seg=14); b.mat('canvasbag').lathe([(.125, 0), (.13, -.1), (.12, -.35), (.135, -.6), (.125, -.62)][::-1], (0, -3.02, 2.6), Z, seg=18); b.mat('grey_iron'); b.beam((0, -2.4, 3.18), (0, -.05, 4.0), .03, .03); b.beam((0, 0, 3.4), (0, 0, 4.02), .06, .06); [b.lathe([(.125, -.03), (.16, -.03), (.16, .03), (.125, .03)], (0, y, 3.11), Y, seg=16) for y in (-.6, -1.6)]; b.tube([(.1, -2.7, 2.95), (.1, -2.75, 1.9)], .008); b.tube([(.14, -2.75, 1.9), (.06, -2.75, 1.9), (.06, -2.75, 1.78), (.14, -2.75, 1.78), (.14, -2.75, 1.9)], .008, curve=False); b.node('body'); b.empty('water', (0, -3.02, 1.95)); b.col((0, 0, 1.7), (.45, .45, 3.4))
from passenger import bag, trunk
def baggage_cart(b):
    z = .82; b.mat('floorwood'); [b.box((-.55 + i * .1375 + .07, 0, z), (.13, 2.5, .03), ch=.004, grain=1) for i in range(8)]; b.mat('redp', (1, .8, .5)); [b.beam((s * .5, -1.25, z - .07), (s * .5, 1.25, z - .07), .07, .10) for s in (-1, 1)]; [b.beam((-.55, y, z - .07), (.55, y, z - .07), .06, .10) for y in (-1.2, -.6, 0, .6, 1.2)]
    for y in (-1.25, 1.25): [b.beam((x, y, z), (x, y * 1.06, z + .85), .04, .04) for x in (-.5, 0, .5)]; [b.beam((-.55, y * (1 + .06 * k), z + .85 * k), (.55, y * (1 + .06 * k), z + .85 * k), .035, .07) for k in (.5, 1.)]
    for y, R in ((-.85, .30), (.85, .36)):
        b.mat('grey_iron').cyl((-.66, y, R), (.66, y, R), .02, seg=10); b.beam((-.5, y, R + .04), (.5, y, R + .04), .08, .05)
        for s in (-1, 1): b.beam((s * .45, y, R), (s * .45, y, z - .1), .05, .04, up=X); wheel_spoke(b, (s * .62, y, R), R)
    b.mat('grey_iron').tube([(0, -1.0, .35), (0, -1.5, .38), (0, -1.95, .75)], .016); b.tube([(-.18, -1.95, .75), (.18, -1.95, .75)], .016); trunk(b, -.1, -.6, z + .015, .6, .85, .5); trunk(b, .05, .45, z + .015, .75, .55, .42); trunk(b, .05, .45, z + .435, .55, .4, .22); [bag(b, (x, y, z + .02), .2, .55, b.r, lie=l) for x, y, l in ((-.3, .95, 1), (.25, 1.0, 0))]; b.col((0, 0, .75), (1.2, 2.6, 1.3))
def wheel_spoke(b, c, R, w=.06, n=10, ax=X, tyre='grey_iron', wood='redp__ffcc7f'):
    c = V(c); u, v = (Y, Z) if ax.x else (X, Z); b.mat(tyre).lathe([(R - .012, -w / 2), (R, -w / 2), (R, w / 2), (R - .012, w / 2), (R - .012, -w / 2)], c, ax, seg=30); b.mat(wood).lathe([(R - .065, -w * .4), (R - .013, -w * .45), (R - .013, w * .45), (R - .065, w * .4), (R - .065, -w * .4)], c, ax, seg=30); b.lathe([(.0, -w), (.05, -w * .95), (.065, -w * .4), (.065, w * .4), (.05, w * .95), (0, w)], c, ax, seg=14)
    for i in range(n): t = 2 * pi * i / n; d = u * math.cos(t) + v * math.sin(t); b.cyl(c + d * .05, c + d * (R - .05), .017, r2=.014, seg=8)
def bumper(b):
    for s in (-1, 1): b.mat('tie').box((s * .75, .1, .75), (.32, .32, 2.0), ch=.02); b.beam((s * .75, .2, 1.4), (s * .75, 2.0, -.15), .28, .28); [b.mat('grey_iron').cyl((s * .75, -.10, z), (s * .75, -.03, z), .03, seg=6) for z in (.7, .98)]
    b.mat('tie').box((0, -.18, .84), (2.5, .30, .42), ch=.03); b.mat('redp').box((0, -.335, .84), (2.2, .015, .28), ch=.002); b.mat('white'); [b.prism([(-.12, -.14), (.05, -.14), (.2, .14), (.03, .14)], (x, -.344, .84), X, Z, .004) for x in (-.8, -.4, 0, .4, .8)]; b.col((0, .3, .75), (2.5, 1.1, 1.6))
def signal_wig(b):
    """Wig-wag crossing signal: swinging target with red lamp and bell."""
    b.mat('concrete').box((0, 0, .05), (.7, .7, .4), ch=.03); b.mat('white').lathe([(.14, .25), (.14, .28), (.075, .32), (.065, 3.5), (.08, 3.52), (.03, 3.62), (0, 3.64)], (0, 0, 0), Z, seg=20); b.mat('blackp').lathe([(.0671, .33), (.0671, 1.1)], (0, 0, 0), Z, seg=20); b.mat('grey_iron').tube([(0, 0, 3.3), (.3, 0, 3.42), (.75, 0, 3.42)], .04); b.box((.75, 0, 3.32), (.34, .22, .3), ch=.03); b.box((.75, 0, 3.5), (.4, .28, .03), ch=.01); b.mat('brass').lathe([(.15, 0), (.145, .03), (.09, .08), (0, .1)], (0, 0, 3.66), Z, seg=22)
    b.node('banner', (.75, 0, 3.25)).mat('grey_iron').beam((.75, 0, 3.25), (.75, 0, 2.75), .03, .015, up=Y); b.mat('white').cyl((.75, -.012, 2.5), (.75, .012, 2.5), .28, seg=40, ch=.004); [(b.mat('blackp').lathe([(.20, -.0145 * 1), (.235, -.0145)], (.75, 0, 2.5), Y, seg=40)), b.mat('blackp').beam((.55, q * .0145, 2.5), (.95, q * .0145, 2.5), .003, .06) if (q := 1) else None]; b.lathe([(.235, .0145), (.20, .0145)], (.75, 0, 2.5), Y, seg=40); b.beam((.55, -.0145, 2.5), (.95, -.0145, 2.5), .003, .06); [b.mat('lamp_red').lathe([(.07, 0), (.05, .03), (0, .04)], (.75, q * .02, 2.5), Y * q, seg=18) for q in (-1, 1)]; b.node('body'); b.empty('lamp', (.75, -.1, 2.5)); b.col((0, 0, 1.8), (.2, .2, 3.6))
