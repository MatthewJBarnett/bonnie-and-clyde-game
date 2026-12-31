"""Things of the country and of small yards that stood on the map as plain boxes because nobody had made them. Names and sizes are those of YARD in bc/world_buildings_compile.py
(width across, depth along the front, height), so each takes the place of its box by itself. Same kit and axes as models.py."""
from models import *
S2 = (-1, 1)
def wheel(b, o, R, w=.05, n=12, m='oldwood', axis=X):
    """A wagon wheel."""
    o = V(o); b.mat(m).lathe([(R - .07, -w / 2), (R - .01, -w / 2), (R - .01, w / 2), (R - .07, w / 2), (R - .07, -w / 2)], o, axis, seg=26); b.mat('rusty').lathe([(R - .008, -w / 2), (R, -w / 2), (R, w / 2), (R - .008, w / 2)], o, axis, seg=26); a = V(axis).orthogonal().normalized(); c = V(axis).cross(a)
    b.mat(m); [b.cyl(o + (a * math.cos(t) + c * math.sin(t)) * .06, o + (a * math.cos(t) + c * math.sin(t)) * (R - .05), .017, seg=6) for t in [2 * pi * i / n for i in range(n)]]; b.lathe([(0, -.11), (.07, -.10), (.08, 0), (.07, .10), (0, .11)], o, axis, seg=12)
def heap(b, m, rx, ry, h, seed, power=1.25, n=30, rough=.06):
    r = random.Random(seed); p = [(r.uniform(0, 6.28), r.uniform(.03, .10), k) for k in (2, 3, 5, 7)]
    def f(u, v):
        t = u * 2 * pi; e = 1 + sum(a * math.sin(k * t + q) for q, a, k in p); d = 1 - v; x, y = math.cos(t) * rx * d * e, math.sin(t) * ry * d * e; return x, y, h * max(0, 1 - d ** power) + rough * h * math.sin(x * 3.1 + seed) * math.sin(y * 2.7) * d * (1 - d) * 4 - .12 * d ** 8
    b.mat(m).grid(f, n * 2, n, wu=6.28 * rx * .7, wv=math.hypot(rx, h)); b.col((0, 0, h * .3), (rx * 1.3, ry * 1.3, h * .6))

# ---- yards
def iron_fence(b):
    b.mat('blackp'); [b.box((0, 0, z), (3.0, .035, .035)) for z in (.28, 1.30)]; [b.box((s * 1.48, 0, .82), (.06, .06, 1.64)) or b.lathe([(.05, 1.64), (.06, 1.68), (.02, 1.74), (.045, 1.79), (0, 1.84)], (s * 1.48, 0, 0), Z, seg=10) for s in S2]
    for i in range(20): x = -1.36 + i * .143; b.box((x, 0, .82), (.018, .018, 1.36)); b.lathe([(.016, 1.49), (.028, 1.53), (.0, 1.64)], (x, 0, 0), Z, seg=6)
    b.col((0, 0, .8), (3, .1, 1.6))
def gate_post(b):
    b.mat('brick').box((0, 0, 1.0), (.52, .52, 2.3), ch=.01); b.mat('concrete').box((0, 0, 2.17), (.66, .66, .10), ch=.02); b.lathe([(.16, 2.22), (.10, 2.26), (.13, 2.32), (.19, 2.44), (.13, 2.57), (0, 2.63)], (0, 0, 0), Z, seg=20); b.col((0, 0, 1.1), (.52, .52, 2.3))
def porch_swing(b):
    b.mat('whitewood'); [b.box((0, y, .46), (1.42, .055, .022)) for y in (-.22, -.15, -.08, -.01, .06, .13)]; [b.box((0, .20 + (z - .55) * .22, z), (1.42, .02, .07)) for z in (.58, .68, .78, .88)]; [b.box((s * .70, 0, .43), (.05, .52, .05)) or b.box((s * .70, -.02, .70), (.06, .46, .03)) or b.box((s * .70, -.20, .56), (.04, .04, .26)) or b.beam((s * .70, .18, .44), (s * .70, .29, .95), .04, .05) for s in S2]
    b.mat('railside'); [b.cyl((s * .70, y, .46), (s * .70, .02, 2.35), .006, seg=5) for s in S2 for y in (-.22, .22)]; b.col((0, 0, .6), (1.45, .6, .6))
def water_trough(b):
    b.mat('oldwood').box((0, 0, .12), (2.1, .55, .05)); [b.beam((-1.05, s * .27, .36), (1.05, s * .27, .36), .05, .46) for s in S2]; [b.box((s * 1.03, 0, .36), (.05, .56, .46)) or b.box((s * .8, 0, .05), (.10, .78, .10)) for s in S2]; b.mat('mirror_black').box((0, 0, .50), (2.0, .49, .01), ch=0); b.mat('rusty'); [b.box((x, s * .298, .36), (.04, .006, .46)) for x in (-.7, .7) for s in S2]; b.tube([(.95, .5, -.2), (.95, .5, .95), (.95, .40, 1.05), (.95, .12, 1.02), (.95, .08, .92)], .025); b.col((0, 0, .3), (2.1, .6, .6))
def garden_lamp(b):
    b.mat('blackp').lathe([(.17, 0), (.17, .06), (.11, .14), (.06, .3), (.045, .9), (.055, .95), (.04, 1.0), (.035, 1.95), (.07, 2.0), (.09, 2.06), (.09, 2.09)], seg=18); b.mat('bulb_small').lathe([(.08, 2.09), (.13, 2.16), (.155, 2.27), (.13, 2.39), (.06, 2.47)], seg=20); b.mat('blackp').lathe([(.075, 2.46), (.08, 2.49), (.03, 2.54), (0, 2.6)], seg=14); b.empty('lamp', (0, 0, 2.28)); b.col((0, 0, 1.2), (.2, .2, 2.4))
def chicken_coop(b):
    [T(b, (x, y, 0), (x, y, 1.35 if y < 0 else 1.1), .07, .07) for x in (-.95, .95) for y in (-.6, .6)]; [b.mat('oldwood').box((x, .1 + 0 * x, .62), (.02, 1.4, .58)) if abs(x) > .9 else None for x in (-.97, .97)]
    for i in range(7): b.mat('oldwood').box((-.55 + i * .13, -.62, .72), (.125, .02, .78 + b.r.uniform(-.02, .02))) if i < 6 else None
    b.box((0, .62, .7), (1.94, .02, .72)); b.box((0, 0, .34), (1.94, 1.24, .03)); b.mat('galv')
    for i in range(12): b.cyl((.28 + i * .058, -.62, .35), (.28 + i * .058, -.62, 1.12), .002, seg=4)
    for i in range(14): b.cyl((.26, -.62, .35 + i * .056), (.94, -.62, .35 + i * .056), .002, seg=4)
    corr_roof(b, (-1.1, -.85, 1.42), X, V((0, 1, -.17)), 2.2, 1.72); T(b, (.1, -1.25, .02), (.1, -.62, .34), .22, .02); [T(b, (.0, -1.2 + k * .15, .06 + k * .076), (.2, -1.2 + k * .15, .06 + k * .076), .02, .02) for k in range(4)]; b.col((0, 0, .7), (2, 1.3, 1.4))
def picnic_table(b):
    [T(b, (-.92, y, .74), (.92, y, .74), .14, .04) for y in (-.31, -.155, 0, .155, .31)]; [T(b, (-.92, y + e, .44), (.92, y + e, .44), .13, .04) for y in (-.68, .68) for e in (-.07, .07)]
    for x in (-.65, .65): [T(b, (x, s * .62, 0), (x, s * .16, .72), .05, .10) for s in S2]; T(b, (x + .05, -.78, .39), (x + .05, .78, .39), .05, .10); T(b, (x + .05, -.36, .69), (x + .05, .36, .69), .05, .08)
    b.col((0, 0, .4), (1.85, 1.5, .78))
def news_stand(b):
    b.mat('cabgreen').box((0, .40, 1.1), (2.1, .05, 2.2)); [b.box((s * 1.03, 0, 1.1), (.05, .85, 2.2)) for s in S2]; b.box((0, -.30, .45), (2.1, .06, .9)); b.box((0, -.18, .91), (2.14, .46, .04)); b.box((0, -.12, 2.24), (2.3, 1.15, .06)); b.box((0, -.68, 2.16), (2.3, .04, .22)); r = random.Random(3)
    for j in range(4): b.mat('floorwood').box((0, .30, 1.12 + j * .27), (2.0, .16, .02)); [b.mat('paper' if r.random() < .6 else 'canvasbag').box((-.88 + i * .22, .26, 1.24 + j * .27), (.19, .012, .23), ch=0) for i in range(9)]
    [b.mat('paper').box((-.75 + i * .5, -.18, .96 + .0 * i), (.38, .28, r.uniform(.04, .16)), ch=.003) for i in range(4)]; b.mat('letter_red').text('NEWS', (0, -.705, 2.165), X, Z, .16) if 'letter_red' in DEFS else None; b.col((0, 0, 1.1), (2.1, .9, 2.2))
def well(b):
    r = random.Random(7)
    for j in range(5):
        for i in range(15): t = 2 * pi * (i + (j % 2) * .5) / 15; b.mat('stone').box(turn(.62, t, .09 + j * .165), (.24, .255 + r.uniform(-.02, .02), .155 + r.uniform(-.01, .01)), rot=t + r.uniform(-.05, .05), ch=.02)
    b.mat('mirror_black').cyl((0, 0, .30), (0, 0, .31), .50, seg=24); [T(b, (s * .78, 0, 0), (s * .78, 0, 1.95), .10, .10) for s in S2]; T(b, (-.95, 0, 1.55), (.95, 0, 1.55), .09, .09); b.mat('oldwood').cyl((-.62, 0, 1.55), (.62, 0, 1.55), .085, seg=12); b.mat('rope'); [b.lathe([(.087, -.012), (.10, 0), (.087, .012)], (-.12 + i * .026, 0, 1.55), X, seg=14) for i in range(9)]; b.cyl((0, -.09, 1.5), (0, -.09, .98), .009, seg=5)
    b.mat('oldwood').lathe([(0, .74), (.10, .74), (.125, .96), (.115, .96), (.09, .76)], (0, -.09, 0), Z, seg=16); b.mat('rusty').tube([(.95, 0, 1.55), (1.05, 0, 1.55), (1.05, 0, 1.30), (1.20, 0, 1.30)], .012, curve=False)
    for s in S2: [T(b, (-1.0, s * (.12 + k * .19), 2.32 - k * .135), (1.0, s * (.12 + k * .19), 2.32 - k * .135), .27, .025, up=(0, s * .58, .81)) for k in range(4)]; [T(b, (x, 0, 2.36), (x, s * .75, 1.85), .06, .06) for x in (-.78, .78)]
    b.col((0, 0, .42), (1.45, 1.45, .84))
def log_bench(b):
    b.mat('timber').lathe([(.0, -.98), (.19, -.98), (.20, .98), (0, .98)], (0, 0, .36), X, seg=20, swap=True); [b.lathe([(0, -.02), (.16, 0), (.15, .24), (0, .24)], (s * .62, 0, 0), Z, seg=14) for s in S2]; b.mat('whitewood').box((0, 0, .535), (1.9, .27, .03), ch=.008); b.col((0, 0, .27), (1.95, .4, .55))
def timber_stack(b):
    [T(b, (x, -.7, .06), (x, .7, .06), .12, .12, 'tie') for x in (-1.5, 0, 1.5)]
    for j in range(6):
        for i in range(5): T(b, (-2.0 + b.r.uniform(-.08, .08), -.56 + i * .28, .20 + j * .19), (2.0 + b.r.uniform(-.08, .08), -.56 + i * .28, .20 + j * .19), .25, .15, 'timber' if (i * 7 + j * 3) % 5 else 'whitewood')
        [T(b, (x, -.7, .295 + j * .19), (x, .7, .295 + j * .19), .04, .03) for x in (-1.4, 1.4)] if j < 5 else None
    b.col((0, 0, .65), (4, 1.4, 1.3))
def cotton_wagon(b):
    """High boards, and picked cotton heaped over them. The tongue lies on the ground."""
    [wheel(b, (s * .92, y, R), R, .06, 14) for s in S2 for y, R in ((-1.25, .52), (1.25, .60))]; b.mat('oldwood'); [T(b, (-.95, y, z), (.95, y, z), .11, .11, 'timber') for y, z in ((-1.25, .52), (1.25, .60))]; [T(b, (x, -1.95, .74), (x, 1.95, .74), .10, .14, 'timber') for x in (-.45, .45)]
    [T(b, (-.80 + i * .2, -2.0, .83), (-.80 + i * .2, 2.0, .83), .19, .03) for i in range(9)]; [T(b, (s * .92, -2.02, 1.0 + k * .235), (s * (.92 + .035 * k), 2.02, 1.0 + k * .235), .03, .20) for s in S2 for k in range(6)]; [T(b, (-.92, s * 2.02, 1.0 + k * .235), (.92, s * 2.02, 1.0 + k * .235), .03, .20) for s in S2 for k in range(6)]; [T(b, (s * .97, y, .75), (s * 1.15, y, 2.38), .06, .07) for s in S2 for y in (-1.7, 0, 1.7)]
    r = random.Random(9); q = [(r.uniform(-.8, .8), r.uniform(-1.8, 1.8), r.uniform(.12, .3), r.uniform(.03, .10)) for _ in range(70)]
    b.mat('cotton').grid(lambda u, v: ((u - .5) * 2.05, (v - .5) * 3.95, 2.10 + .42 * (1 - abs(2 * u - 1) ** 3) * (1 - abs(2 * v - 1) ** 4) + sum(h * math.exp(-(((u - .5) * 2.05 - x) ** 2 + ((v - .5) * 3.95 - y) ** 2) / w ** 2) for x, y, w, h in q)), 44, 80, wu=2, wv=4)
    T(b, (0, -2.0, .62), (0, -4.0, .10), .09, .10, 'timber'); b.col((0, 0, 1.5), (2.0, 4.0, 1.8))
def water_barrel(b):
    b.mat('stave').lathe([(.24, .12), (.265, .14), (.31, .45), (.31, .62), (.265, .98), (.25, .98), (.24, .90), (.0, .90)], seg=26, swap=True); b.mat('rusty'); [b.lathe([(R, z - .025), (R + .006, z - .02), (R + .006, z + .02), (R, z + .025)], seg=26) for R, z in ((.272, .20), (.305, .38), (.305, .70), (.274, .92))]; b.mat('mirror_black').cyl((0, 0, .905), (0, 0, .91), .24, seg=24); [T(b, (-.3, y, .06), (.3, y, .06), .09, .12) for y in (-.14, .14)]; b.col((0, 0, .5), (.6, .6, 1))
def swing_frame(b):
    for s in S2: [T(b, (s * 1.85, y, 0), (s * 1.55, y * .06, 2.6), .10, .10, 'timber') for y in (-.8, .8)]; T(b, (s * 1.72, -.42, 1.1), (s * 1.72, .42, 1.1), .06, .08)
    T(b, (-1.75, 0, 2.62), (1.75, 0, 2.62), .11, .13, 'timber'); 
    for x in (-.85, .0, .85): b.mat('rope'); [b.cyl((x + s * .22, 0, 2.58), (x + s * .22, .03, .50), .011, seg=5) for s in S2]; b.mat('floorwood').box((x, .03, .49), (.52, .20, .03), ch=.005)
    b.col((0, 0, 1.3), (3.4, .2, 2.6))
def garden_bench(b):
    b.mat('whitewood'); [b.box((0, y, .44), (1.55, .07, .025)) for y in (-.20, -.11, -.02, .07, .16)]; [b.box((0, .22 + (z - .5) * .2, z), (1.55, .022, .075)) for z in (.60, .73, .86)]; [T(b, (s * .70, -.20, 0), (s * .70, -.20, .62), .06, .06, 'whitewood') or T(b, (s * .70, .20, 0), (s * .70, .31, .94), .06, .06, 'whitewood') or T(b, (s * .70, -.25, .63), (s * .70, .26, .63), .07, .03, 'whitewood') for s in S2]; b.col((0, 0, .45), (1.6, .6, .9))
def rowboat(b):
    def hull(k):
        def f(u, v):
            y = (u - .5) * 3.8; t = 2 * u - 1; w = .62 * max(0, 1 - abs(t) ** 2.6) ** .7 + .03 + (.26 if u > .5 else 0) * max(0, t) ** 6; a = (v - .5) * pi; s = math.sin(a); return s * abs(s) ** -.35 * w * k if s else 0, y * (k if abs(t) > .97 else 1), .62 + .10 * t * t - (.50 - .10 * t * t) * math.cos(a) ** .55 * k
        return f
    b.mat('whitewood').grid(lambda u, v: hull(1.)(u, 1 - v), 40, 22, wu=3.8, wv=1.8); b.mat('oldwood').grid(hull(.955), 40, 22, wu=3.8, wv=1.8); [T(b, (-w, y, .46), (w, y, .46), .24, .03, 'floorwood') for y, w in ((-.95, .50), (0, .60), (1.05, .52))]; [T(b, (s * .30, -1.2, .56), (s * .22, 1.4, .50), .04, .04, 'floorwood') for s in S2]; b.col((0, 0, .35), (1.2, 3.4, .6))
def bell_post(b):
    [T(b, (s * .42, 0, 0), (s * .30, 0, 2.3), .13, .13, 'timber') for s in S2]; T(b, (-.55, 0, 2.35), (.55, 0, 2.35), .13, .13, 'timber'); b.mat('grey_iron').lathe([(.24, 1.86), (.235, 1.90), (.17, 2.02), (.14, 2.17), (.08, 2.25), (0, 2.27)], (0, 0, 0), Z, seg=26); b.lathe([(.225, 1.86), (.15, 2.02), (0, 2.2)], (0, 0, 0), Z, seg=20); b.cyl((0, 0, 2.2), (0, 0, 1.84), .02, seg=8); b.mat('rope').cyl((.12, 0, 2.2), (.14, -.05, .9), .008, seg=5); b.col((0, 0, 1.2), (.9, .2, 2.4))
def mine_cart(b):
    b.mat('rusty'); b.box((0, 0, .42), (.86, 1.35, .05)); [b.wall((-.43, s * .68, .42) if s < 0 else (.43, s * .68, .42), (1, 0, 0) if s < 0 else (-1, 0, 0), Z, .86, .62, .02) for s in S2]; [b.wall((s * .43, -s * .68, .42), (0, s, 0), Z, 1.36, .62, .02) for s in S2]; b.mat('railside'); [b.box((s * .44, 0, 1.03), (.05, 1.42, .05)) for s in S2]; [b.box((0, s * .69, 1.03), (.9, .05, .05)) for s in S2]; b.mat('grey_iron'); [b.lathe([(0, -.03), (.17, -.03), (.17, .02), (.21, .025), (.21, .04), (0, .04)], (sx * .33, y, .19), X if sx > 0 else -X, seg=20) for sx in S2 for y in (-.38, .38)]; [b.cyl((-.38, y, .19), (.38, y, .19), .03, seg=8) for y in (-.38, .38)]; r = random.Random(2); b.mat('stone'); [b.box((r.uniform(-.34, .34), r.uniform(-.56, .56), .94 + r.uniform(-.08, .16)), [r.uniform(.09, .24)] * 3, rot=r.uniform(0, 3), ch=.03) for _ in range(42)]; b.col((0, 0, .6), (.95, 1.45, 1.1))

# ---- work and fairs
def log_pile(b):
    r = random.Random(5)
    for j, n in enumerate((7, 6, 5, 3)):
        for i in range(n): x, z, R = (i - (n - 1) / 2) * .46, .24 + j * .39, r.uniform(.19, .235); d = r.uniform(-.25, .25); b.mat('oldwood').at(0, 0, 0).lathe([(R * .93, -2.9 + d), (R, -2.8 + d), (R * 1.03, 2.8 + d), (R * .95, 2.9 + d)], (0, x, z), X, seg=16, swap=True); b.mat('whitewood'); [b.lathe([(0, 0), (R * .93, 0)], (s * 2.9 + d, x, z), X * s, seg=16) for s in S2]; b.pop()
    [T(b, (x, s * 1.62, 0), (x, s * 1.72, 1.1), .12, .12) for x in (-1.8, 1.8) for s in S2]; b.col((0, 0, .8), (5.8, 3.0, 1.6))
def sawdust_heap(b): heap(b, 'sand', 3.1, 3.0, 3.1, 4)
def chat_pile(b): heap(b, 'gravel', 8.2, 7.4, 9.2, 11, 1.1, 44, .05)
def grain_heap(b): heap(b, 'sand', 2.6, 2.4, 1.7, 6)
def dust_drift_wall(b): heap(b, 'sand', 3.2, 1.0, 1.1, 21, 1.6, 26)
def corral_panel(b):
    [T(b, (x, 0, -.3), (x, 0, 1.6), .13, .13) for x in (-1.75, 1.75)]; [T(b, (-1.8, -.07, z + b.r.uniform(-.03, .03)), (1.8, -.07, z + b.r.uniform(-.03, .03)), .045, .15) for z in (.32, .66, 1.0, 1.36)]; T(b, (0, -.1, .2), (0, -.1, 1.45), .04, .13); b.col((0, 0, .8), (3.6, .2, 1.6))
def ranch_gate(b):
    b.mat('timber'); [b.cyl((s * 2.8, 0, -.4), (s * 2.75, 0, 4.4), .17, .14, seg=16) for s in S2]; b.lathe([(0, -3.4), (.15, -3.4), (.13, 3.4), (0, 3.4)], (0, 0, 4.35), X, seg=16, swap=True); b.mat('oldwood').box((0, 0, 3.72), (2.7, .06, .62), ch=.01); b.mat('railside'); [b.cyl((s * 1.1, 0, 4.0), (s * 1.1, 0, 4.25), .012, seg=6) for s in S2]; b.mat('rusty').lathe([(.24, -.02), (.29, -.02), (.29, .02), (.24, .02), (.24, -.02)], (0, -.05, 3.72), Y, arc=(.6, 5.7), seg=24); [b.col((s * 2.78, 0, 2.2), (.35, .35, 4.4)) for s in S2]
def silo_steel(b):
    b.mat('corr_flat').lathe([(2.4 + (.012 if i % 2 else 0), .1 + i * .13) for i in range(54)], seg=60); b.mat('galv').lathe([(2.50, 6.95), (1.6, 7.75), (.42, 8.55), (.42, 8.72), (.0, 8.8)], seg=48); [b.beam(turn(2.42, t, .1), turn(2.42, t, 7.1), .05, .06) for t in [2 * pi * i / 12 for i in range(12)]]; b.mat('concrete').cyl((0, 0, -.2), (0, 0, .12), 2.6, seg=40); ladder(b.mat('railside'), (-.0, -2.52, .5), Z, X, Y, 6.6, W=.4, step=.33); b.mat('steelgrey').box((1.0, -2.24, 1.2), (.8, .12, 1.5), rot=.42); b.col((0, 0, 4), (4.2, 4.2, 8))
def silo_concrete(b):
    b.mat('concrete').lathe([(3.1, -.3), (3.1, 17.0), (3.25, 17.05), (3.25, 17.35), (3.1, 17.4), (0, 17.9)], seg=56); b.mat('rusty'); [b.lathe([(3.1, z - .02), (3.13, z), (3.1, z + .02)], seg=50) for z in [.8 + i * .9 for i in range(18)]]; ladder(b.mat('railside'), (0, -3.24, .8), Z, X, Y, 16.4, W=.4, step=.33); b.col((0, 0, 8.7), (5.6, 5.6, 17.6))
def smokestack(b):
    b.mat('brick').lathe([(1.45, -.3), (1.45, 2.2), (1.55, 2.3), (1.55, 2.6), (1.32, 2.75), (.86, 26.0), (1.02, 26.4), (1.06, 27.2), (.98, 27.6), (.70, 27.6), (.66, 26.2)], seg=36); b.mat('rusty'); [b.lathe([(R, z - .05), (R + .02, z - .04), (R + .02, z + .04), (R, z + .05)], seg=36) for z in range(5, 26, 3) for R in (1.32 - (z - 2.75) * .0198 + .004,)]; ladder(b.mat('railside'), (0, -1.5, 3.2), V((0, .0198, 1)).normalized(), X, Y, 23.6, W=.4, step=.33); b.empty('smoke', (0, 0, 27.8)); b.col((0, 0, 13.5), (2.2, 2.2, 28))
def kiln_rotary(b):
    ax = V((0, 13.2, -.62)).normalized(); o = V((0, -6.6, 3.95)); b.mat('rusty').lathe([(1.18, 0), (1.25, .02), (1.25, 13.3), (1.18, 13.32), (0, 13.32)], o, ax, seg=40); [b.mat('steelgrey').lathe([(1.25, y - .28), (1.52, y - .28), (1.52, y + .28), (1.25, y + .28)], o, ax, seg=44) for y in (2.6, 10.6)]; b.mat('grey_iron').lathe([(1.25, 6.2), (1.60, 6.2), (1.60, 6.5), (1.25, 6.5)], o, ax, seg=60); [b.ring(o + ax * y, ax, 1.262, 44, .022) for y in (.3, 4.4, 8.6, 13.0)]
    for y in (2.6, 10.6): c = o + ax * y; b.mat('concrete').box((0, c.y, (c.z - 1.55) / 2 - .2), (3.2, 1.5, c.z - 1.55 + .4), ch=.03); b.mat('grey_iron'); [b.cyl((s * .95, c.y - .3, c.z - 1.55), (s * .95, c.y + .3, c.z - 1.55), .33, seg=22) for s in S2]
    b.mat('brick').box((0, -7.0, 2.6), (3.2, 1.1, 5.4), grid=False); b.mat('mirror_black').lathe([(0, 0), (.45, 0)], (0, -7.56, 3.6), -Y, seg=20); b.mat('steelgrey').box((0, 7.1, 3.0), (2.8, 1.3, 6.2), grid=False); b.cyl((0, 7.1, 6.1), (0, 7.1, 9.2), .5, seg=22); b.col((0, 0, 2.8), (3, 14.6, 5.6))
def burner_teepee(b):
    n = 20; H, R0, R1 = 10., 3.1, 1.35; pt = lambda t, z: turn(lerp(R0, R1, z / H), t, z)
    for i in range(n):
        t0, t1 = 2 * pi * i / n, 2 * pi * (i + 1) / n
        for j in range(5): z0, z1 = H * j / 5, H * (j + 1) / 5 + .05; b.mat('rusty' if (i * 3 + j) % 7 else 'corr_flat'); (b.grid(lambda u, v: pt(lerp(t0, t1, u), lerp(z0, z1, v)) + turn(.012 * (j % 2), t0), 2, 3, two=True, wu=.9, wv=2) if not (i in (14, 15) and j == 0) else None)
        b.mat('railside').beam(pt(t0, 0) * 1.012, pt(t0, H), .06, .08)
    b.mat('railside'); [b.lathe([(r_ + .02, z - .03), (r_ + .07, z), (r_ + .02, z + .03)], seg=40) for z in (2, 4, 6, 8, 10) for r_ in (lerp(R0, R1, z / H),)]; b.lathe([(r_, H), (r_ * 1.02, H + .5), (r_ * .75, H + 1.1), (0, H + 1.45)] if (r_ := R1) else [], seg=36); heap(b, 'tar', 2.2, 2.2, .7, 3); b.empty('smoke', (0, 0, 11.6)); b.col((0, 0, 4.5), (4.8, 4.8, 9))
def crane_derrick(b):
    b.mat('timber').cyl((0, 0, 0), (0, 0, 11.6), .24, .18, seg=16); b.cyl((0, -.35, .9), (0, -7.6, 8.2), .18, .13, seg=14); b.mat('tie').box((0, 0, .12), (3.2, 3.2, .3)); b.mat('railside'); [b.cyl((0, 0, 11.4), turn(9.0, t, 0), .012, seg=5) for t in (.6, 1.6, 2.6, 3.8)]; [b.cyl((x, -.1, 11.2), (x, -7.5, 8.15), .009, seg=5) for x in (-.05, .05)]; b.cyl((0, -7.6, 8.1), (0, -7.6, 3.0), .012, seg=5); b.mat('grey_iron').box((0, -7.6, 2.85), (.16, .16, .35), ch=.02); [b.lathe([(.10, -.03), (.16, -.04), (.13, 0), (.16, .04), (.10, .03)], p, X, seg=20) for p in ((0, -7.6, 8.15), (0, -.25, 11.3))]; b.mat('stone').box((0, -7.6, 2.1), (1.3, .9, .9), ch=.04); b.cyl((-.6, .6, .75), (.6, .6, .75), .22, seg=16); b.col((0, 0, 5.8), (.6, .6, 11.6))
def radio_mast(b):
    H, W = 60., .62; c = [turn(W, 2 * pi * i / 3 + .5) for i in range(3)]; b.mat('redp')
    for k in range(20):
        z0, z1 = H * k / 20, H * (k + 1) / 20; b.mat('redp' if k // 3 % 2 == 0 else 'white')
        for i in range(3): p, q = c[i], c[(i + 1) % 3]; b.beam(p + Z * z0, p + Z * z1, .07, .07, 'L'); b.beam(p + Z * z1, q + Z * z1, .045, .045); b.beam(p + Z * z0, q + Z * ((z0 + z1) / 2), .035, .035); b.beam(q + Z * ((z0 + z1) / 2), p + Z * z1, .035, .035)
    b.mat('concrete').box((0, 0, .1), (1.9, 1.9, .5), ch=.04); b.mat('railside'); [b.cyl(turn(W, t, z), turn(26, t, 0), .012, seg=5) for t in (.5, .5 + 2 * pi / 3, .5 + 4 * pi / 3) for z in (20, 40, 58)]; b.mat('bulb_red').lathe([(0, H), (.14, H), (.14, H + .3), (0, H + .4)], seg=14); b.empty('lamp', (0, 0, H + .2)); b.col((0, 0, 30), (1.1, 1.1, 60))
def beacon_tower(b):
    c = [(-1, -1), (1, -1), (1, 1), (-1, 1)]; L = lambda s, z: V((s[0] * lerp(1.35, .5, z / 13), s[1] * lerp(1.35, .5, z / 13), z)); b.mat('steelgrey')
    for i in range(4):
        b.beam(L(c[i], 0), L(c[i], 13), .09, .09, 'L')
        for k in range(6): z0, z1 = 13 * k / 6, 13 * (k + 1) / 6; b.beam(L(c[i], z1), L(c[(i + 1) % 4], z1), .06, .06); b.beam(L(c[i], z0), L(c[(i + 1) % 4], z1), .045, .045); b.beam(L(c[(i + 1) % 4], z0), L(c[i], z1), .045, .045)
    b.mat('floorwood').box((0, 0, 13.05), (1.9, 1.9, .06)); b.mat('railside'); [b.beam(V((x, y, 13)), V((x, y, 14)), .04, .04) for x in (-.9, .9) for y in (-.9, .9)]; [b.beam(V((s * .9, -.9, 14)), V((s * .9, .9, 14)), .04, .04) or b.beam(V((-.9, s * .9, 14)), V((.9, s * .9, 14)), .04, .04) for s in S2]; b.mat('blackp').lathe([(0, -.35), (.42, -.30), (.45, .25)], (0, 0, 14.4), -Y, seg=26); b.mat('bulb_small').lathe([(0, .22), (.44, .22)], (0, 0, 14.4), -Y, seg=26); b.empty('lamp', (0, -.4, 14.4)); b.col((0, 0, 6.5), (2, 2, 13))
def windsock(b):
    b.mat('white').cyl((0, 0, -.3), (0, 0, 6.6), .055, .04, seg=12); b.mat('railside').lathe([(.27, -.01), (.285, 0), (.27, .01)], (.32, 0, 6.35), X, seg=22); b.cyl((0, 0, 6.35), (.32, 0, 6.35), .012, seg=6); f = lambda t, k: (.32 + 1.7 * t, .10 * math.sin(t * 5) * t, 6.35 - .55 * t * t)
    b.mat('sign_red').grid(lambda u, v: tuple(V(f(v, 0)) + V((0, math.cos(u * 2 * pi), math.sin(u * 2 * pi))) * lerp(.275, .12, v)), 22, 16, two=True, wu=1.7, wv=1.7); b.col((0, 0, 3.3), (.15, .15, 6.6))
def dock_pier(b):
    [b.mat('timber').cyl((s * 1.3, y, -3.2), (s * 1.3, y, .75 if (i % 2) else .40), .13, seg=12) for i, y in enumerate((-4.2, -1.4, 1.4, 4.2)) for s in S2]; [T(b, (s * 1.2, -4.5, .38), (s * 1.2, 4.5, .38), .10, .20, 'timber') for s in S2]; [b.mat('floorwood').box((b.r.uniform(-.04, .04), -4.4 + i * .235, .51), (2.9, .215, .05), rot=b.r.uniform(-.01, .01), ch=.005) for i in range(38)]; b.col((0, 0, .45), (2.9, 9, .2))
def dance_platform(b):
    [T(b, (x, -5.4, .16), (x, 5.4, .16), .12, .24, 'timber') for x in (-5.7, -3.8, -1.9, 0, 1.9, 3.8, 5.7)]; [b.mat('floorwood').box((0, -5.4 + i * .154, .37), (11.8, .148, .04), ch=.003) for i in range(71)]; [T(b, (x, y, 0), (x, y, 1.35), .09, .09) for x in (-5.8, -2.9, 0, 2.9, 5.8) for y in (-5.4, 5.4) if not (y < 0 and x == 0)]; [T(b, (-5.8, 5.4, z), (5.8, 5.4, z), .05, .09) for z in (.85, 1.3)]; [T(b, (s * 5.8, -5.4, z), (s * 5.8, 5.4, z), .05, .09) for s in S2 for z in (.85, 1.3)]; [T(b, (s * 5.8, -5.4, z), (s * 2.9, -5.4, z), .05, .09) for s in S2 for z in (.85, 1.3)]; b.mat('floorwood').box((0, -5.75, .18), (2.4, .5, .05)); b.col((0, 0, .2), (11.8, 10.9, .4))
def string_lights(b):
    [T(b, (s * 4.95, 0, -.4), (s * 4.95, 0, 3.3), .09, .09) for s in S2]; f = lambda x: 3.2 - .42 * (1 - (x / 4.95) ** 2); b.mat('blackp').tube([(-4.95 + 9.9 * i / 20, 0, f(-4.95 + 9.9 * i / 20)) for i in range(21)], .006, curve=False); [b.mat('blackp').cyl((x, 0, f(x)), (x, 0, f(x) - .05), .014, seg=8) or b.mat('bulb_small').lathe([(0, -.13), (.026, -.115), (.032, -.09), (.014, -.05)], (x, 0, f(x)), Z, seg=12) for x in [-4.5 + i * .6 for i in range(16)]]
def tent_revival(b):
    """Sixty feet of canvas on three poles; the sides are rolled up, sawdust and benches below."""
    W, D, H, E = 9., 12., 6.6, 2.5; poles = (-6., 0, 6.)
    def top(x, y):
        a = max(0, 1 - abs(x) / W) ** 1.25; q = min(abs(y - p) for p in poles) / 3; e = max(0, min(1, (D - abs(y)) / 6)) ** 1.1; return E + (H - E) * a * e - .55 * min(1, q) ** 2 * a * e - .10 * (abs(math.sin(y * pi / 3)) if abs(x) > W * .9 else 0)
    b.mat('canvas').grid(lambda u, v: ((u - .5) * 2 * W, (v - .5) * 2 * D, top((u - .5) * 2 * W, (v - .5) * 2 * D)), 60, 80, two=True, wu=18, wv=24)
    [b.mat('timber').cyl((0, p, 0), (0, p, H + .5), .10, .07, seg=12) for p in poles]; n = 9
    for i in range(n): y = -D + 2 * D * i / (n - 1); [b.mat('oldwood').cyl((s * W, y, 0), (s * W, y, E), .04, seg=8) or b.mat('rope').cyl((s * W, y, E), (s * (W + 1.8), y, 0), .010, seg=4) or b.mat('canvas').cyl((s * W, y, E - .12), (s * W, y + (3 if i < n - 1 else .1), E - .12), .11, seg=10) for s in S2]
    for i in range(7): x = -W + 2 * W * i / 6; [b.mat('oldwood').cyl((x, s * D, 0), (x, s * D, E), .04, seg=8) or b.mat('rope').cyl((x, s * D, E), (x, s * (D + 1.8), 0), .010, seg=4) for s in S2]
    for j in range(9): [T(b, (s * 1.2, -8.4 + j * 1.6, .43), (s * 6.8, -8.4 + j * 1.6, .43), .28, .04, 'floorwood') or [T(b, (x * s, -8.4 + j * 1.6, 0), (x * s, -8.4 + j * 1.6, .41), .26, .04, 'floorwood') for x in (1.6, 4.0, 6.4)] for s in S2]
    b.mat('floorwood').box((0, 8.6, .25), (7, 3, .5), grid=False); b.mat('inwood').box((0, 7.5, 1.05), (.7, .5, 1.1), ch=.02); [b.col((0, p, 3), (.3, .3, 6)) for p in poles]; b.col((0, 8.6, .25), (7, 3, .5))
def ferris_wheel(b):
    R, c = 6.4, V((0, 0, 7.6)); n = 12
    for s in S2:
        x = s * .95; b.mat('white').lathe([(R - .05, -.04), (R + .05, -.04), (R + .05, .04), (R - .05, .04), (R - .05, -.04)], c + X * x, X, seg=72); b.lathe([(R * .52 - .03, -.03), (R * .52 + .03, -.03), (R * .52 + .03, .03), (R * .52 - .03, .03), (R * .52 - .03, -.03)], c + X * x, X, seg=48)
        for i in range(n): t = 2 * pi * i / n; d = V((0, math.cos(t), math.sin(t))); b.mat('redp').beam(c + X * x + d * .25, c + X * x + d * R, .07, .07); d2 = V((0, math.cos(t + pi / n), math.sin(t + pi / n))); b.mat('railside').cyl(c + X * x + d * R * .52, c + X * x + d2 * R, .012, seg=5)
        [b.mat('steelgrey').beam((s * 1.45, y, 0), (s * 1.25, 0, 7.6), .16, .16, 'C') for y in (-3.2, 3.2)]; b.beam((s * 1.38, -1.7, 3.6), (s * 1.38, 1.7, 3.6), .10, .10)
    b.mat('grey_iron').cyl(c - X * 1.5, c + X * 1.5, .16, seg=20)
    for i in range(n):
        t = 2 * pi * i / n; p = c + V((0, math.cos(t), math.sin(t))) * R; b.mat('railside').cyl(p - X * .95, p + X * .95, .03, seg=8); b.mat(('sign_red', 'cabgreen', 'yellowp' if 'yellowp' in DEFS else 'cream')[i % 3]); b.box(p + V((0, .02, -.95)), (1.35, .55, .06)); b.box(p + V((0, .30, -.66)), (1.35, .05, .55)); b.box(p + V((0, -.30, -.80)), (1.35, .04, .28)); [b.box(p + V((s * .68, 0, -.76)), (.04, .6, .34)) for s in S2]; b.mat('railside'); [b.cyl(p + X * s * .66, p + V((s * .66, .28, -.62)), .012, seg=5) for s in S2]; b.mat('canvas').grid(lambda u, v, p=p: (p.x + (u - .5) * 1.5, p.y + (v - .5) * .95, p.z + .12 - .22 * (2 * v - 1) ** 2), 4, 6, two=True)
    b.mat('floorwood').box((0, -1.4, .28), (3.0, 3.2, .10)); [b.mat('bulb_small').lathe([(0, -.05), (.05, -.02), (.05, .03), (0, .06)], c + X * s * 1.02 + V((0, math.cos(t), math.sin(t))) * R, X, seg=10) for s in S2 for t in [2 * pi * i / 36 for i in range(36)]]; b.col((0, 0, 3.6), (3, 1.2, 7.2)); b.col((0, 0, .2), (3, 6.4, .4))
def carousel(b):
    R = 4.3; b.mat('floorwood').lathe([(R, .28), (R, .40), (1.0, .40)], seg=48); b.mat('redp').lathe([(R + .02, .14), (R + .02, .42)], seg=48); b.mat('white').cyl((0, 0, .4), (0, 0, 4.2), .7, seg=24)
    for i in range(16): t0, t1 = 2 * pi * i / 16, 2 * pi * (i + 1) / 16; b.mat('sign_red' if i % 2 else 'canvas').grid(lambda u, v: turn((R + .35) * (1 - v), lerp(t0, t1, u), 3.55 + 1.5 * v ** .9), 4, 8, two=True, wu=1.7, wv=4.5); b.mat('white').box(turn(R + .30, (t0 + t1) / 2, 3.42), (.05, 1.78, .38), rot=(t0 + t1) / 2)
    b.mat('brass').lathe([(.10, 5.0), (.16, 5.2), (.05, 5.4), (0, 5.7)], seg=16)
    for i in range(12):
        t = 2 * pi * i / 12; r_ = 3.55 if i % 2 else 2.5; o = turn(r_, t, 1.05 + .18 * math.sin(i * 2.3)); b.mat('brass').cyl((o.x, o.y, .4), (o.x, o.y, 3.7), .025, seg=10); b.mat(('white', 'inwood', 'blackp', 'cream')[i % 4]); b.at(o.x, o.y, o.z, rz=t)
        b.lathe([(0, -.55), (.13, -.50), (.19, -.30), (.17, .05), (.20, .32), (.12, .48), (0, .52)], (0, 0, 0), Y, seg=16); b.cyl((0, .38, .06), (0, .66, .50), .12, .085, seg=12); b.cyl((0, .62, .50), (0, .90, .36), .085, .055, seg=12); [b.box((s * .04, .60, .62), (.03, .03, .10)) for s in S2]
        [b.cyl((s * .09, y, -.08), (s * .09, y + k, -.50), .045, .028, seg=8) or b.cyl((s * .09, y + k, -.50), (s * .09, y + k * .2, -.78), .028, .03, seg=8) for s in S2 for y, k in ((.34, .22), (-.38, -.16))]; b.mat('blackp').cyl((0, -.52, .06), (0, -.72, -.35), .035, .02, seg=8); b.mat('sign_red').lathe([(.195, -.16), (.215, -.10), (.215, .10), (.195, .16)], (0, 0, 0), Y, arc=(-.4, 3.54), seg=16); b.pop()
    [b.mat('bulb_small').lathe([(0, -.05), (.05, 0), (0, .06)], turn(R + .36, 2 * pi * i / 32, 3.24), Z, seg=8) for i in range(32)]; b.col((0, 0, .2), (8, 8, .4)); b.col((0, 0, 2.2), (1.4, 1.4, 4))
def burnt_house(b):
    """What a fire left of a farm: two chimneys, foundation stones, a stove, black beams."""
    r = random.Random(17); heap(b, 'tar', 4.6, 3.8, .22, 9, 3., 26, .3)
    for x, y, h, t in ((-2.7, 1.2, 5.2, .1), (2.4, -.4, 4.1, -.2)):
        b.at(x, y, 0, rz=t).mat('brick'); b.box((0, 0, 1.0), (1.35, .75, 2.4), grid=False); b.box((0, .08, 2.2 + (h - 2.2) / 2), (.72, .56, h - 2.2), grid=False); b.mat('mirror_black').box((0, -.38, .55), (.78, .03, .85)); b.mat('brick'); [b.box((r.uniform(-.3, .3), .08 + r.uniform(-.2, .2), h + .04), (.21, .10, .07), rot=r.uniform(0, 3)) for _ in range(6)]; [b.box((r.uniform(-1.3, 1.3), r.uniform(-1.2, .9), r.uniform(.12, .22)), (.21, .10, .07), rot=r.uniform(0, 3)) for _ in range(40)]; b.pop(); b.col((x, y, h / 2), (1.3, .8, h))
    for i in range(18): x, y = (-4 + i * .95, -3.1) if i < 9 else (-4 + (i - 9) * .95, 3.0); b.mat('stone').box((x, y, .08), (.5, .42, .42), rot=r.uniform(-.3, .3), ch=.05)
    b.mat('coal'); [b.beam((x, y, z), (x + math.cos(t) * L, y + math.sin(t) * L, z2), .15, .17) for x, y, z, t, L, z2 in ((-3.5, -2.6, .1, .7, 4.4, 1.5), (-.6, 2.4, .2, -1.0, 4.0, .25), (.5, -2.8, .15, 1.9, 3.8, 1.9), (3.8, 2.6, .1, 3.6, 4.6, .4), (3.4, -2.6, 0, 1.57, .1, 2.2), (-3.9, 2.7, 0, 1.57, .1, 1.7), (-1.5, -1.0, .2, .2, 3.0, .3))]
    b.mat('grey_iron').box((.4, .9, .55), (.8, .6, .55), ch=.03); [b.cyl((.4 + sx * .32, .9 + sy * .22, 0), (.4 + sx * .32, .9 + sy * .22, .3), .03, seg=6) for sx in S2 for sy in S2]; b.cyl((.6, 1.1, .8), (.75, 1.3, 1.9), .08, seg=12); b.mat('rusty'); b.box((-1.0, 1.7, .5), (.05, 1.3, .8)); [b.cyl((-1.0, 1.1 + i * .15, .2), (-1.0, 1.1 + i * .15, .9), .012, seg=5) for i in range(9)]

def brush_arbor(b):
    """Where country people held their meetings in summer: forked poles, cut branches for a roof, slab benches, a box to preach from."""
    r = random.Random(23)
    for x in (-3.4, 0, 3.4):
        for y in (-4.5, -1.5, 1.5, 4.5): b.mat('timber').cyl((x + r.uniform(-.1, .1), y, -.3), (x + r.uniform(-.12, .12), y + r.uniform(-.12, .12), 2.55 + r.uniform(-.08, .08)), .085, .065, seg=10)
        b.cyl((x, -5.0, 2.55), (x + .1, 5.0, 2.6), .075, .055, seg=10)
    [b.cyl((-3.9, -4.9 + i * .75, 2.68), (3.9, -4.9 + i * .75 + r.uniform(-.2, .2), 2.70), .04, .03, seg=7) for i in range(14)]; b.mat('oldwood')
    for i in range(420): x, y, t, L = r.uniform(-3.9, 3.9), r.uniform(-5.1, 5.1), r.uniform(0, 6.28), r.uniform(.5, 1.7); z = 2.76 + r.uniform(0, .30); b.cyl((x, y, z), (x + math.cos(t) * L, y + math.sin(t) * L, z + r.uniform(-.14, .10)), r.uniform(.008, .022), .004, seg=5)
    b.mat('canvasbag'); q = [(r.uniform(-4, 4), r.uniform(-5.2, 5.2), 2.80 + r.uniform(0, .34), r.uniform(0, 6.28), r.uniform(-.5, .5)) for _ in range(2600)]; [b.add([(x + math.cos(t) * .11, y + math.sin(t) * .11, z + h * .08), (x - math.sin(t) * .035, y + math.cos(t) * .035, z), (x - math.cos(t) * .11, y - math.sin(t) * .11, z - h * .08), (x + math.sin(t) * .035, y - math.cos(t) * .035, z + .01)], [(0, 1, 2, 3), (3, 2, 1, 0)], [[(0, 0), (.1, 0), (.1, .1), (0, .1)]] * 2) for x, y, z, t, h in q]
    for j in range(5): [T(b, (s * .7, -3.4 + j * 1.35, .42), (s * 2.9, -3.4 + j * 1.35, .42), .26, .05, 'whitewood') or [T(b, (s * x, -3.4 + j * 1.35, 0), (s * x, -3.4 + j * 1.35, .40), .16, .16, 'timber') for x in (1.0, 2.6)] for s in S2]
    b.mat('floorwood').box((0, 4.0, .45), (.55, .45, .9), ch=.01); b.mat('blackp').box((0, 3.95, .93), (.22, .16, .05)); [b.col((x, y, 1.2), (.2, .2, 2.6)) for x in (-3.4, 0, 3.4) for y in (-4.5, -1.5, 1.5, 4.5)]

U = dict(surfaces='rail/materials.json'); K = dict(surfaces='buildings/materials.json')
def item(fn, r, z, target, tags, notes='', **k): return fn.__name__, (fn, dict(dict(views=VIEW(r, z), target=target, tags=tags.split(), notes=notes or fn.__doc__ or ''), **k))
ITEMS.update([
    item(iron_fence, 4, .8, 20000, 'yard fence modular'), item(gate_post, 4, 1.3, 9000, 'yard'), item(porch_swing, 3.2, 1.0, 12000, 'yard seat'), item(water_trough, 3.4, .4, 12000, 'farm water'), item(garden_lamp, 3.6, 1.3, 12000, 'yard lamp'), item(chicken_coop, 3.8, .7, 26000, 'farm'),
    item(picnic_table, 3.4, .4, 9000, 'yard seat'), item(news_stand, 4, 1.2, 14000, 'street'), item(well, 4.2, 1.1, 30000, 'farm water'), item(log_bench, 3, .3, 8000, 'yard seat'), item(timber_stack, 5.5, .6, 16000, 'wood'), item(cotton_wagon, 7.5, 1.2, 60000, 'farm vehicle'), item(water_barrel, 2.2, .5, 12000, 'farm water'),
    item(swing_frame, 5.5, 1.3, 10000, 'yard'), item(garden_bench, 3, .5, 9000, 'yard seat'), item(rowboat, 5, .4, 14000, 'water vehicle'), item(bell_post, 4, 1.3, 12000, 'church'), item(mine_cart, 3.2, .6, 18000, 'mine'), item(log_pile, 8, .8, 24000, 'wood'), item(sawdust_heap, 9, 1.2, 9000, 'ground', mud=.1),
    item(chat_pile, 24, 3.5, 20000, 'mine ground landmark', mud=.1), item(grain_heap, 7, .7, 7000, 'farm', mud=.1), item(dust_drift_wall, 7, .4, 6000, 'ground', mud=.05), item(corral_panel, 4.6, .8, 7000, 'farm fence modular'), item(ranch_gate, 9, 2.4, 12000, 'farm landmark'), item(silo_steel, 14, 4.4, 50000, 'farm landmark'),
    item(silo_concrete, 27, 9, 40000, 'farm landmark'), item(smokestack, 38, 14, 50000, 'landmark'), item(kiln_rotary, 19, 3.5, 60000, 'work landmark'), item(burner_teepee, 17, 5.5, 40000, 'work landmark'), item(crane_derrick, 18, 5.5, 20000, 'work landmark'), item(radio_mast, 80, 30, 40000, 'landmark'), item(beacon_tower, 21, 7.5, 30000, 'landmark lamp'),
    item(windsock, 9, 4.4, 6000, 'airfield'), item(dock_pier, 11, .1, 20000, 'water', ground=None), item(dance_platform, 15, .6, 30000, 'yard'), item(string_lights, 9, 2, 9000, 'lamp'), item(tent_revival, 27, 3, 60000, 'tent landmark'), item(ferris_wheel, 20, 7.4, 120000, 'fair landmark'), item(carousel, 13, 2.8, 120000, 'fair landmark'), item(brush_arbor, 13, 1.4, 60000, 'camp church landmark'), item(burnt_house, 12, 2, 40000, 'ruin landmark')])
