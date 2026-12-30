"""Hardware, small goods and joinery shared by the sets."""
from fx import *
from math import sin, cos, pi, radians, degrees
def ring(n, r=1., a0=0.): return [(r * cos(2 * pi * i / n + a0), r * sin(2 * pi * i / n + a0), degrees(2 * pi * i / n + a0)) for i in range(n)]
def bail(m, w, pos, r=.0032, drop=.028, rot=None):
    """Swinging drawer pull with two turned posts."""
    with at(*pos, *(rot or (0, 0, 0))):
        for s in (-1, 1): lathe(m, [(.013, 0), (.013, .0015), (.010, .003), (.005, .004), (.005, .011), (.007, .013), (.006, .017), (0, .018)], (s * w / 2, 0, 0), 20, 50, (90, 0, 0), step=None)
        tube(m, [(-w / 2, -.012, 0), (-w * .5, -.014, -drop * .55), (-w * .36, -.017, -drop * .95), (0, -.019, -drop * 1.12), (w * .36, -.017, -drop * .95), (w * .5, -.014, -drop * .55), (w / 2, -.012, 0)], [r * .9, r, r, r * 1.35, r, r, r * .9], 10, smooth=5)
def cup(m, w, pos):
    """Cast bin pull with a screwed flange."""
    with at(*pos):
        surf(m, lambda u, v: ((u - .5) * w * (1 - .06 * v), -.024 * np.sin(np.pi * u) ** .45 * np.sin(v * np.pi / 2) - .002, .034 * np.sin(np.pi * u) ** .35 * np.cos(v * np.pi / 2) ** .8), 24, 8, w, .05, two=.0015)
        extrude(m, fil([(-w * .56, -.004), (w * .56, -.004), (w * .56, .012), (w * .3, .040), (-w * .3, .040), (-w * .56, .012)], .008, 3, True), .002, 'y', (0, -.001, 0))
        for s in (-1, 1): screw(m, .0035, (s * w * .5, -.002, .004))
def escutcheon(m, pos, h=.04):
    with at(*pos): extrude(m, [(.011 * (1 if abs(t) < .5 else .75) * cos(t * pi) ** .3 * s if abs(t) < .5 else 0, t * h) for s, ts in ((1, np.linspace(-.5, .5, 9)), (-1, np.linspace(.5, -.5, 9))) for t in ts], .0018, 'y', (0, -.0009, 0)); cyl('black', .0032, .0006, (0, -.0018, .004), 12, 0, rot=(90, 0, 0)); box('black', (.003, .0006, .011), (0, -.0021, -.008), 1e-5, skip='k')
def plate(m, w, h, d, pos=(0, 0, 0), rot=None, t=.002, screws=True, bg=None):
    """Metal name plate with a decal and corner screws, facing -Y, pos = centre."""
    with at(*pos, *(rot or (0, 0, 0))):
        box(m, (w, t, h), (0, -t / 2, 0), min(.0008, t * .4), center=True); d and pic(d, w * .9, h * .8, (0, -t - .0002, -h * .4))
        if screws: [screw(m, min(.004, h * .07), (s * w * .47, -t, 0)) for s in (-1, 1)]
def dial(pos, r=.045, rot=None, knob_='nickel'):
    """Combination dial: engraved black disc, knurled knob, index ring."""
    with at(*pos, *(rot or (90, 0, 0))):
        lathe('nickel', [(r * 1.30, 0), (r * 1.30, .004), (r * 1.22, .009), (r * 1.06, .010), (r * 1.05, .006)], segs=64, crease=40); lathe('black', [(r, .002), (r, .012), (r * .985, .0135), (r * .97, .0135)], segs=64); disc('dial_safe', r * .985, (0, 0, .0137), segs=64)
        n = 40; R = r * .42; P = [(R * (1 if i % 2 else .95) * cos(pi * i / n), R * (1 if i % 2 else .95) * sin(pi * i / n)) for i in range(2 * n)]; extrude(knob_, P, .020, 'z', (0, 0, .024), 10, cb=.0012); lathe(knob_, [(R * .85, .034), (R * .8, .036), (R * .5, .0365), (R * .45, .035), (0, .035)], segs=32, step=None); box(knob_, (.004, .012, .003), (0, r * 1.16, .009), .0008)
def hinge(m, h, pos, r=.006, rot=None):
    with at(*pos, *(rot or (0, 0, 0))):
        for i in range(5): cyl(m, r, h / 5 - .0006, (0, 0, -h / 2 + i * h / 5), 16, .0006, bottom=True)
        for s in (-1, 1): ball(m, r * .8, (0, 0, s * h / 2), 12, 1, 6)
def wheel(m, r, pos=(0, 0, 0), rot=(90, 0, 0), tr=.011, spokes=5, hub=.04, handles=False):
    with at(*pos, *rot):
        tube(m, [(r * cos(a * 2 * pi / 72), r * sin(a * 2 * pi / 72), 0) for a in range(72)], tr, 14, closed=True); lathe(m, [(hub, -.03), (hub * 1.05, -.02), (hub * 1.05, .012), (hub * .9, .022), (hub * .55, .028), (hub * .5, .036), (0, .038)], segs=40, crease=40, r=.002)
        for x, y, a in ring(spokes, 1, pi / 2):
            with at(rz=a): tube(m, [(hub * .8, 0, 0), (hub * 1.6, 0, 0), (r * .5, 0, 0), (r * .9, 0, 0), (r, 0, 0)], [tr * 1.25, tr * .85, tr * .7, tr * .85, tr * 1.1], 12, caps=False, smooth=4)
            if handles:
                with at(rz=a), at(r, 0, 0, ry=90): turned(m, [(tr * .7, 0), (tr * .8, .012), (tr * .6, .02), (tr * .95, .05), (tr * 1.1, .08), (tr * .8, .105), (.0005, .112)], segs=18)
def caster(m='iron', r=.022, w=.018):
    with at(0, .012, r, rx=90): lathe(m, [(0, -w / 2), (r * .5, -w / 2), (r * .8, -w * .4), (r, -w * .3), (r, w * .3), (r * .8, w * .4), (r * .5, w / 2), (0, w / 2)], segs=28)
    for s in (-1, 1): box(m, (.003, .022, r * 1.5), (s * (w / 2 + .004), .008, r * .75), .001)
    box(m, (w + .012, .026, .004), (0, .004, r * 2.2), .001); cyl(m, .006, .02, (0, 0, r * 2.2), 14)
def legs4(f, dx, dy, cx=0, cy=0):
    for sx in (-1, 1):
        for sy in (-1, 1):
            with at(cx + sx * dx, cy + sy * dy, 0, s=(sx, sy, 1)): f()
# ---------- small goods (origin at the underside)
def can(k, r=.0405, h=.115, dent=0):
    lathe('tinplate', [(0, .003), (r * .90, .003), (r * .93, 0), (r * 1.015, 0), (r * 1.02, .002), (r, .0035), (r, h - .0035), (r * 1.02, h - .002), (r * 1.015, h), (r * .95, h), (r * .93, h - .004), (r * .7, h - .004), (r * .69, h - .0032), (r * .66, h - .0032), (r * .65, h - .004), (0, h - .004)], segs=36, crease=40, gv=False, step=None); wrap('can_' + k, r, h - .011, .0055, segs=36)
def carton(k, w, h, d, seal=True):
    m = dict(oats='pm_red', crackers='paper', soap='pm_blue', starch='pw_green', corn_fl='paper', tea='pm_maroon', salt='pm_blue', match='pm_red', cocoa='pm_maroon', soda='g_amber', shells='pm_green', cigs='paper')[k]; W = wob(.0012, .12, zlib.crc32(k.encode()))
    with warp(W):
        box('card', (w, d, h), (0, 0, 0), .0012, step=.03)
        for rz, a, b in ((0, w, d), (180, w, d), (90, d, w), (-90, d, w)):
            with at(rz=rz): surf('x', lambda u, v: ((u - .5) * (a - .001), 0 * u - b / 2 - .0002, .0005 + v * (h - .001)), 4, 4, a, h, print_=('print', ('box_' + k) if a >= b * .9 or a == w else ('box_' + k, .06, 0, .94, .3)))
        with at(0, 0, h + .0002, rx=-90): surf('x', lambda u, v: ((u - .5) * (w - .001), 0 * u, (v - .5) * (d - .001)), 3, 3, w, d, print_=('print', ('box_' + k, .1, .72, .9, .84)))
GL = dict(rye='g_amber', gin='g_green', bourbon='g_brown', rum='g_clear', brandy='g_brown', tonic='g_amber', iodine='g_brown', aspirin='g_clear', soda='g_green', beer='g_brown', wine='g_green', oil='g_clear')
def bottle(k=None, r=.038, h=.30, sh='round', glass=None, cap='cork'):
    """sh: round shoulder whisky, 'tall' neck, 'jug', 'med' medicine, 'pop'."""
    m = glass or GL.get(k, 'g_green'); P = dict(round=[(.55, 0, .02), (1, .01, .12), (1, .3, .1), (1, .60, .18), (.80, .68, .2), (.38, .735, .15), (.36, .80, .1), (.36, .93, .1)], tall=[(.6, 0, .02), (1, .01, .12), (1, .52, .2), (.75, .63, .2), (.42, .74, .2), (.34, .93, .1)], med=[(.6, 0, .02), (1, .012, .1), (1, .70, .15), (.85, .76, .15), (.46, .79, .1), (.44, .92, .1)], jug=[(.6, 0, .02), (1, .02, .12), (1, .48, .3), (.7, .68, .3), (.3, .78, .2), (.26, .92, .1)], pop=[(.7, 0, .02), (1, .02, .1), (.97, .3, .1), (1, .52, .2), (.7, .68, .2), (.46, .8, .2), (.42, .95, .1)])[sh]; pr = fil([(0, .004)] + [(a * r, b * h) for a, b, _ in P], [.001] + [c * r for *_, c in P], 5); e = P[-1][0] * r
    if m == 'g_clear' and k: m = 'glass'; q = {'oil': 'g_amber', 'aspirin': 'paper_white'}.get(k); q and lathe(q, [(0, .006)] + [(max(a - .003, 0), min(b + .001, h * .70)) for a, b in pr[4:] if b < h * .72] + [(0, h * .69)], segs=28, crease=60, gv=False)
    lathe(m, pr + [(e * 1.18, h * .935), (e * 1.22, h * .95), (e * 1.18, h * .98), (e * .95, h * .985), (e * .8, h * .985)], segs=32, crease=50, gv=False, step=None)
    if cap == 'cork': cyl('cork', e * .78, h * .035, (0, 0, h * .98), 16, .001)
    elif cap == 'crown': extrude('tinplate', [(e * 1.32 * (1 if i % 2 else .94) * cos(pi * i / 21), e * 1.32 * (1 if i % 2 else .94) * sin(pi * i / 21)) for i in range(42)], .006, 'z', (0, 0, h * .985), 10, cb=.0015)
    elif cap == 'tin': cyl('tinplate', e * 1.25, h * .05, (0, 0, h * .955), 24, .001)
    if k: a = {'round': (.10, .46), 'tall': (.08, .38), 'med': (.12, .5), 'jug': (.1, .32), 'pop': (.1, .4)}[sh]; wrap('lab_' + k, r, a[1] * h, a[0] * h, arc=min(140, degrees(a[1] * h * 1.37 / r)), segs=20)
def tumbler(r=.036, h=.09, m='glass'):
    lathe(m, [(0, .008), (r * .74, .008), (r * .96, h), (r, h + .001), (r * 1.02, h), (r * .82, 0), (0, 0)][::-1], segs=32, crease=50, gv=False, step=None)
def cupsaucer(m='china'):
    lathe(m, [(0, 0), (.03, 0), (.036, .003), (.066, .014), (.074, .019), (.073, .021), (.062, .017), (.036, .007), (0, .006)], segs=40, crease=60, gv=False); lathe(m, [(.018, .006), (.02, .010), (.032, .02), (.041, .042), (.043, .062), (.0415, .063), (.039, .045), (.03, .023), (.0, .016)], segs=40, crease=60, gv=False); disc(None, .039, (0, 0, .05), mat='leather_brown', segs=30); tube(m, [(.039, 0, .052), (.058, 0, .055), (.064, 0, .042), (.056, 0, .028), (.037, 0, .026)], .0032, 10, smooth=5, flat=.7)
def plate_(m='china', r=.12): lathe(m, [(0, 0), (r * .55, 0), (r * .6, .004), (r * .75, .012), (r, .021), (r * .995, .0235), (r * .74, .0155), (r * .58, .007), (0, .006)], segs=48, crease=60, gv=False)
def bowl(m='china', r=.07, h=.06): lathe(m, [(0, 0), (r * .5, 0), (r * .52, .005), (r * .85, h * .5), (r, h), (r * .97, h + .001), (r * .8, h * .5), (r * .4, .012), (0, .009)], segs=40, crease=60, gv=False)
def bills(n=5, k=1, h=.012, band=True):
    """Banded pack of notes lying flat."""
    for i in range(3):
        with at(rnd(-.0008, .0008), rnd(-.0008, .0008), i * h / 3, rz=rnd(-.8, .8)): box('paper', (.156, .066, h / 3 - .0002), (0, 0, 0), .0004, grain='x')
    flatpic(f'bill_{k}', .155, .0655, (0, 0, h + .0002), back=0)
    if band: box('card', (.026, .0672, h + .0012), (.004, 0, -.0002), .0003)
def book(w, h, t, i=0, pos=(0, 0, 0), rot=None):
    """Upright cloth book, spine facing -Y."""
    m = ['leather_ox', 'leather_green', 'leather_black', 'leather_brown', 'leather_tan'][i % 5]
    with at(*pos, *(rot or (0, 0, 0))):
        box('paper', (t - .005, w - .006, h - .008), (0, .001, .004), .0004, grain='z')
        for s in (-1, 1): box(m, (.0026, w, h), (s * (t / 2 - .0013), 0, 0), .0008, 'z')
        surf(m, lambda u, v: (t / 2 * np.sin((u - .5) * pi), -w / 2 + .0015 - .0045 * np.cos((u - .5) * pi), v * h), 8, 3, t, h, two=.001)
        a = t / 2 * .9; j = i % 16; surf('x', lambda u, v: (a * np.sin((u - .5) * pi), -w / 2 + .0012 - .0047 * np.cos((u - .5) * pi), h * .04 + v * h * .92), 8, 1, t, h, print_=('print', ('spines', j / 16, 0, (j + 1) / 16, 1)))
def papers(n=6, w=.21, h=.28, kinds=('letter', 'typed', 'form')):
    for i in range(n): flatpic(kinds[(i + n // 3) % len(kinds)], w, h, (rnd(-.012, .012), rnd(-.012, .012), i * .0007), rz=rnd(-7, 7), back=.0005, curl=rnd(0, .012) if i == n - 1 else 0)
def sack(m='burlap', w=.46, d=.28, h=.62, print_=None, full=1., seed=0):
    """Filled sack standing up with a gathered top."""
    W = wob(.012, .2, seed); W2 = wob(.004, .06, seed + 1)
    def prof(v): return np.interp(v, [0, .03, .12, .4, .75, .86, .90, .94, 1], [.60, .86, 1.02, 1.06, .95, .55, .24, .27, .42])
    def f(u, v): a = 2 * pi * u; c, s = np.cos(a), np.sin(a); e = .62; k = prof(v); g = np.clip((v - .7) / .2, 0, 1); q = 1 + .10 * g * np.sin(a * 11 + seed); return (np.sign(c) * np.abs(c) ** e * w / 2 * k * q, np.sign(s) * np.abs(s) ** e * d / 2 * k * q, h * v * (1 - .05 * np.cos(a) * g))
    with warp(lambda P: W2(W(P))):
        surf(m, f, 120, 50, w * 2.4, h, wrapu=True); tube('rope', [(w * .125 * cos(t / 24 * 2 * pi), d * .13 * sin(t / 24 * 2 * pi), h * .90) for t in range(24)], .005, 8, closed=True)
        if print_: a0, a1 = -.5 * pi - .85, -.5 * pi + .85; p = lambda u, v: f((a0 + (a1 - a0) * u) / (2 * pi) % 1, .12 + .58 * v); surf('x', lambda u, v: tuple(q + o_ for q, o_ in zip(p(u, v), (.004 * np.cos(a0 + (a1 - a0) * u), -.0045, 0))), 60, 40, 1, 1, print_=(PRN[print_]['atlas'], print_))
def crate(w=.5, d=.32, h=.28, m='pine', stencil=True, slats=3):
    for s in (-1, 1):
        for i in range(2): box(m, (.018, d - .02, h / 2 - .003), (s * (w / 2 - .012), 0, i * h / 2 + .001), .0015, 'y')
        for i in range(slats): q = h / slats; box(m, (w, .009, q - .008), (0, s * (d / 2 - .005), i * q + .003), .0012, 'x'); [rivet('steel', .0022, (x * (w / 2 - .012), s * (d / 2), i * q + q * z), (90 * -s if s > 0 else 90, 0, 0), .3) for x in (-1, 1) for z in (.3, .65)]
    for i in range(4): box(m, (w - .03, d / 4 - .006, .009), (0, -d / 2 + (i + .5) * d / 4, .001), .001, 'x')
    if stencil: pic('d_crate', w * .8, h * .62, (0, -d / 2 - .0008, h * .19))
def clockhands(pos, r, t=(10, 9), rot=None):
    h = (t[0] + t[1] / 60) * 30; m = t[1] * 6
    with at(*pos, *(rot or (0, 0, 0))):
        for a, l, w, y in ((h, .52, .07, 0), (m, .8, .045, -.002)):
            with at(0, y, 0, ry=a): extrude('black', [(-r * w * .5, -r * .16), (r * w * .5, -r * .16), (r * w * .35, r * l * .55), (r * w * .9, r * l * .7), (0, r * l), (-r * w * .9, r * l * .7), (-r * w * .35, r * l * .55)], .0008, 'y')
        cyl('brass', r * .035, .005, (0, 0, 0), 16, rot=(90, 0, 0))
CYMA = lambda w, h: [(0, 0), (w * .12, h * .02), (w * .16, h * .22), (w * .30, h * .42), (w * .62, h * .56), (w * .78, h * .68), (w * .80, h * .84), (w, h * .86), (w, h)]
