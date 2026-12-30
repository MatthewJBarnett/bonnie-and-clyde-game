"""Street furniture: pump, lamps, pole, booth, mailbox, hydrant, bench, bin, call box, signal, window."""
from plib import *
IRON = lambda **k: M('paint', color=(.018, .030, .024), wear=.30, rough=.5, **k)
STEEL = M('metal', color=(.36, .36, .35), tarnish=.5); BRASS = M('metal', color=(.52, .36, .13), tarnish=.38, tcolor=(.10, .075, .035), rough=.3)
def flute(a, r0, r1, z0, z1, mat, n=12, depth=.07, **k):
    vs = []; tc = []; m = n * 2
    for r, z in ((r0, z0), (r1, z1)):
        for i in range(m): t = 2 * pi * i / m; q = r * (1 if i % 2 else 1 - depth); vs.append((q * math.cos(t), q * math.sin(t), z)); tc.append((z, q * math.cos(t), q * math.sin(t)))
    return a.add(vs, [(i, (i + 1) % m, m + (i + 1) % m, m + i) for i in range(m)], mat, tc=tc, sharp=14, **k)
def discuv(cx, cz, r): return lambda v: (.5 + (v[0] - cx) / (2 * r), .5 + (v[2] - cz) / (2 * r))

def pump_art():
    A = Art(512, 400); cr = (232, 222, 196); A.text('LONE MESA', 256, 92, 78, 'slab', cr, w=450, stroke=10, sfill=(20, 18, 16)); A.d.line([(40, 158), (472, 158)], fill=(214, 160, 40), width=9); A.text('GASOLINE', 256, 214, 56, 'sans', cr, w=390); A.text('HIGH TEST', 256, 306, 34, 'italic', (236, 186, 70), w=250); return A.bpy('pump')
def globe_art():
    A = Art(512, 512, (238, 232, 214)); d = A.d; d.ellipse([10, 10, 502, 502], fill=(168, 30, 22)); d.ellipse([44, 44, 468, 468], fill=(240, 234, 216))
    d.polygon([(110, 330), (170, 210), (225, 210), (250, 262), (285, 190), (345, 190), (402, 330)], fill=(168, 30, 22)); d.rectangle([90, 330, 422, 342], fill=(28, 26, 30)); A.text('LONE MESA', 256, 148, 48, 'slab', (24, 24, 30), w=330); A.text('GASOLINE', 256, 384, 40, 'sans', (24, 24, 30), w=250); return A.bpy('globe')

def pump(name='fuel_pump', broken=False):
    a = Asset(name, 1024 if not broken else 512, 11); r = a.r
    red = M('paint', color=(.30, .018, .012), wear=.42, rough=.32, img=pump_art()); blk = M('paint', color=(.02, .02, .022), wear=.4, rough=.45); src = planar(-.17, .70, .17, .97)
    glass = a.solid('glass', (.75, .85, .82), .06, 0, .22); fuel = a.solid('fuel', (.55, .10, .02), .1, 0, .72); lit = a.solid('window_lit', (1, 1, 1), .25, img=globe_art()); C = lambda i: setattr(a, 'chunk', i if broken else None)
    C(0); a.lathe([(.285, 0), (.29, .03), (.27, .05), (.235, .075), (.215, .12), (.205, .19)], 24, blk, cap=(True, False))
    for i in range(4): t = pi / 4 + i * pi / 2; a.bolt((.262 * math.cos(t), .262 * math.sin(t), .045), (0, 0, 1), .016, STEEL)
    if broken:  # body torn open at mid height
        n = 24; tear = [.62 + r.uniform(-.1, .1) for _ in range(n)]
        for ch, lo in ((0, True), (1, False)):
            C(ch); vs = []; mm = lambda i, z: (.19 * (1 + .12 * math.sin(i * 1.7) * math.exp(-((z - .62) / .16) ** 2)) * math.cos(2 * pi * i / n), .19 * (1 + .12 * math.sin(i * 1.7) * math.exp(-((z - .62) / .16) ** 2)) * math.sin(2 * pi * i / n), z)
            rows = [[.19] * n, [.4] * n, [t - .06 for t in tear], tear] if lo else [tear, [t + .06 for t in tear], [.9] * n, [1.27] * n]
            for row in rows: vs += [mm(i, row[i]) for i in range(n)]
            a.add(vs, [(j * n + i, j * n + (i + 1) % n, (j + 1) * n + (i + 1) % n, (j + 1) * n + i) for j in range(3) for i in range(n)], red, src=src, sharp=50, tc=[(v[2], v[0], v[1]) for v in vs])
        a.cull = False
    else: a.lathe([(.19, .19), (.19, 1.27)], 24, red, src=src, cap=(False, False))
    C(1)
    for z in (.50, 1.05): a.lathe([(.19, z - .02), (.198, z - .012), (.198, z + .012), (.19, z + .02)], 24, blk, cap=(False, False))
    a.lathe([(.198, .188), (.21, .195), (.21, .215), (.192, .225)], 24, blk, cap=(False, False))
    # access door at the back, lever at the right
    C(0); a.lathe([(.192, .24), (.198, .25), (.198, .47), (.192, .48)], 8, red, arc=(pi * .32, pi * .68)); a.lathe([(.196, .34), (.206, .345), (.206, .375), (.196, .38)], 2, STEEL, arc=(pi * .36, pi * .40), lod=0)
    C(2); a.cyl((.17, 0, .86), (.245, 0, .86), .045, blk, seg=12); a.bolt((.245, 0, .86), (1, 0, 0), .02, STEEL); a.tube([(.235, 0, .86), (.24, -.02, .98), (.245, -.05, 1.14), (.25, -.06, 1.34)], [.014, .013, .012, .012], STEEL, 8); a.lathe([(.017, -.06), (.02, 0), (.017, .06), (0, .068)], 10, M('wood', color=(.10, .045, .02), grey=0), loc=(.252, -.062, 1.40))
    C(1 if broken else 0); a.lathe([(.19, 1.25), (.21, 1.27), (.245, 1.30), (.25, 1.325), (.245, 1.345), (.20, 1.35), (0, 1.352)], 24, blk, cap=(False, False))
    if not broken:
        a.lathe([(.18, 1.35), (.18, 2.25)], 24, glass, cap=(False, False)); a.lathe([(.172, 1.352), (.172, 2.02), (0, 2.02)], 20, fuel, cap=(False, False))
    else:
        for i in range(5):
            C(5 if i > 2 else 6); t0 = i * 1.25 + .1; w = r.uniform(.5, .9); z0 = 1.36 + i * .14; h = r.uniform(.2, .34); pts = [(0, 0), (w * .6, -.03), (w, h * .5), (w * .7, h), (w * .2, h * .7)]; a.add([(.18 * math.cos(t0 + p), .18 * math.sin(t0 + p), z0 + q) for p, q in pts], [(0, 1, 2, 3, 4)], glass)
    C(3)
    for i in range(4): t = pi / 4 + i * pi / 2; c, q = .205 * math.cos(t), .205 * math.sin(t); (not broken or i < 2) and a.cyl((c, q, 1.34), (c, q, 2.27), .008, STEEL, seg=6, cap=(False, False)); a.bolt((c, q, 2.315), (0, 0, 1), .014, BRASS)
    if not broken:  # gallon scale
        S = Art(64, 720); 
        for i in range(11):
            y = 40 + i * 64; S.d.line([(0, y), (24, y)], fill=(20, 20, 20), width=5); i and S.text(str(i), 44, y, 24, 'gothic', (150, 20, 14))
        sc = M('plain', color=(.75, .72, .62), img=S.bpy('scale'), rough=.4); a.box((.046, .004, .84), (0, -.158, 1.79), mat=sc, src=planar(-.023, 1.37, .023, 2.21), w=1.8); a.cyl((0, .02, 1.35), (0, .02, 2.1), .016, BRASS, seg=8)
    a.lathe([(0, 2.25), (.225, 2.25), (.245, 2.262), (.245, 2.29), (.225, 2.312), (.17, 2.325), (.11, 2.36), (.075, 2.40), (.07, 2.43), (.085, 2.44), (.085, 2.46), (0, 2.462)], 24, red, cap=(False, False))
    C(4); a.push((0, 0, 2.66), (pi / 2, 0, 0)); rr = .205
    for sg in (1, -1):
        vs = []; tcn = 24
        for (q, y) in ((rr * .98, .052), (rr * .9, .074), (rr * .6, .088), (0.001, .093)):
            for i in range(tcn): t = 2 * pi * i / tcn; vs.append((q * math.cos(t), q * math.sin(t), y * sg))
        fs = [(j * tcn + i, j * tcn + (i + 1) % tcn, (j + 1) * tcn + (i + 1) % tcn, (j + 1) * tcn + i) for j in range(3) for i in range(tcn)]
        if sg < 0: fs = [tuple(reversed(f)) for f in fs]
        a.add(vs, fs, lit, fuv=lambda v, sg=sg: (.5 + sg * v[0] / (2 * rr), .5 + v[1] / (2 * rr)), sharp=60)
    a.pop(); a.lathe([(rr * .97, -.055), (rr + .012, -.055), (rr + .012, .055), (rr * .97, .055)], 24, blk, loc=(0, 0, 2.66), rot=(pi / 2, 0, 0), cap=(False, False)); a.lathe([(.078, 2.45), (.06, 2.47), (.055, 2.50)], 12, blk, cap=(False, False), lod=0)
    # hose and nozzle
    C(2); hose = M('plain', color=(.022, .02, .019), rough=.75, scale=60.); a.tube([(-.20, 0, 1.31), (-.262, 0, 1.30), (-.285, 0, 1.24)], .017, BRASS, 8)
    pts = []; p0, p1 = V((-.285, 0, 1.24)), V((-.272, -.03, 1.0))
    for i in range(15): t = i / 14; pts.append((p0.x + (p1.x - p0.x) * t - .20 * math.sin(pi * t) ** 1.2, -.06 * math.sin(pi * t) - .03 * t, p0.z + (p1.z - p0.z) * t - .78 * math.sin(pi * t) ** .8))
    a.tube(pts, .0165, hose, 8); a.tube([(-.272, -.03, 1.0), (-.268, -.03, 1.04), (-.268, -.03, 1.10), (-.262, -.03, 1.16)], [.02, .017, .014, .010], BRASS, 8); a.tube([(-.285, -.03, 1.01), (-.305, -.03, 1.05), (-.29, -.03, 1.10)], .005, BRASS, 5, lod=0); a.box((.09, .02, .014), (-.225, -.03, 1.085), mat=blk)
    a.finish('fuel street breakable' + (' broken' if broken else ''), 'ten gallon visible-register pump; window_lit = globe, fuel = liquid column' if not broken else 'pump wreck pieces: base, torn body, lever and hose, top, globe, glass', chunks=broken, col=[((.5, .5, 2.86), (0, 0, 1.43))], views=((-.7, -1.6, .25),))

def acorn(a, z, lit, blk, s=1., x=0, y=0):
    L = (x, y, z); a.lathe([(.05 * s, -.02), (.085 * s, 0), (.10 * s, .02), (.10 * s, .035), (.09 * s, .04)], 14, blk, loc=L); a.lathe([(.088 * s, .035), (.135 * s, .10), (.165 * s, .19), (.165 * s, .26), (.135 * s, .34), (.10 * s, .39)], 14, lit, loc=L, cap=(False, False)); a.lathe([(.108 * s, .375), (.112 * s, .39), (.095 * s, .425), (.05 * s, .455), (.02 * s, .465), (.024 * s, .485), (.012 * s, .51), (0, .53)], 12, blk, loc=L)
def lamp(name='street_lamp', kind=0):
    a = Asset(name, 512, 13); blk = IRON(); lit = a.solid('window_lit', (.86, .82, .70), .3)
    H = 3.1; a.lathe([(.21, 0), (.215, .06), (.20, .08), (.185, .11), (.18, .30), (.165, .34), (.135, .38), (.125, .44), (.135, .47), (.135, .50), (.10, .56), (.085, .60)], 8 if kind == 0 else 16, blk, sharp=25); a.box((.16, .01, .16), (0, -.178, .20), mat=blk, lod=0) if kind else None
    for i in range(3): z0, z1 = .6 + (H - .6) * i / 3, .6 + (H - .6) * (i + 1) / 3; flute(a, .078 - .022 * i / 3, .078 - .022 * (i + 1) / 3, z0, z1, blk, 8)
    for z, q in ((.62, .092), (1.15, .082), (H - .12, .07)): a.lathe([(q - .015, z - .025), (q, z - .012), (q, z + .012), (q - .015, z + .025)], 14, blk, cap=(False, False))
    if kind == 0: a.lathe([(.056, H), (.075, H + .03), (.06, H + .06), (.05, H + .1)], 14, blk); acorn(a, H + .1, lit, blk, 1.12); a.empty('light', (0, 0, H + .36))
    else:
        a.lathe([(.056, H), (.08, H + .03), (.07, H + .08), (.05, H + .14), (.05, H + .32)], 14, blk); acorn(a, H + .30, lit, blk, 1.1); a.empty('light_0', (0, 0, H + .55))
        for sx in (-1, 1): a.tube([(sx * .05, 0, H - .02), (sx * .18, 0, H - .10), (sx * .32, 0, H - .06), (sx * .40, 0, H + .04), (sx * .42, 0, H + .09)], .022, blk, 8); a.tube([(sx * .06, 0, H - .22), (sx * .14, 0, H - .19), (sx * .2, 0, H - .1)], .012, blk, 6, lod=0); acorn(a, H + .10, lit, blk, .95, sx * .42); a.empty(f'light_{1 if sx < 0 else 2}', (sx * .42, 0, H + .3))
    a.finish('street light', 'cast iron post, acorn globe' + ('s, three lights' if kind else '') + '; window_lit = globe, empties light*', col=[((.36, .36, H + .5), (0, 0, (H + .5) / 2))], views=((-.6, -1.6, .15),))
def lamp_road(name='road_lamp'):
    a = Asset(name, 512, 14); w = M('wood', color=(.20, .13, .08), grey=.7); lit = a.solid('window_lit', (.9, .85, .7), .3); en = M('paint', color=(.03, .10, .07), wear=.45, rough=.25); wh = M('paint', color=(.72, .71, .66), wear=.3, rough=.25)
    a.cyl((0, 0, 0), (0, 0, 7.2), .125, w, r1=.09, seg=12, split=4); a.tube([(0, -.09, 5.9), (0, -.35, 6.25), (0, -.8, 6.42), (0, -1.25, 6.38), (0, -1.45, 6.24), (0, -1.48, 6.12)], .021, STEEL, 8); a.cyl((0, -.09, 6.55), (0, -.95, 6.42), .006, STEEL, seg=5); a.box((.07, .02, .26), (0, -.115, 5.9), mat=STEEL)
    n = 24; vs = []
    for (q, z) in ((.045, 6.12), (.06, 6.05), (.25, 5.985)):
        for i in range(n): t = 2 * pi * i / n; vs.append((q * math.cos(t), -1.48 + q * math.sin(t), z + (.012 * math.cos(6 * t) * (q > .2))))
    fs = [((j + 1) * n + i, (j + 1) * n + (i + 1) % n, j * n + (i + 1) % n, j * n + i) for j in range(2) for i in range(n)]; a.add(vs, fs, en, sharp=60); a.add([V(v) - V((0, 0, .004)) for v in vs], [tuple(reversed(f)) for f in fs], wh, sharp=60)
    a.lathe([(0, -.17), (.035, -.155), (.045, -.12), (.035, -.08), (.02, -.05)], 10, lit, loc=(0, -1.48, 6.11), cap=(False, False)); a.empty('light', (0, -1.48, 5.96)); a.finish('street light road', 'timber pole with gooseneck and radial-wave reflector', col=[((.26, .26, 7.2), (0, 0, 3.6))])

def pole(name='telegraph_pole'):
    a = Asset(name, 1024, 15); w = M('wood', color=(.17, .105, .065), grey=.62, crack=1.); ar = M('wood', color=(.22, .14, .09), grey=.7); ins = M('plain', color=(.10, .30, .27), rough=.08, dust=.25); H = 8.6
    a.cyl((0, 0, 0), (0, 0, H - .1), .15, w, r1=.105, seg=14, split=5); a.lathe([(.105, H - .1), (.06, H), (0, H + .02)], 14, w); n = 0
    for z, L in ((H - .55, 2.5), (H - 1.2, 2.5)):
        a.box((L, .09, .115), (0, -.135, z), mat=ar, b=.008); a.cyl((0, -.2, z), (0, .14, z), .012, STEEL, seg=6)
        for s in (-1, 1): a.beam((s * .55, -.185, z - .02), (0, -.13, z - .48), .03, .006, STEEL, roll=0)
        for x in (-1.15, -.8, -.42, .42, .8, 1.15):
            i = a.mark(); a.cyl((x, -.135, z + .05), (x, -.135, z + .13), .014, ar, seg=6, lod=1); a.lathe([(.026, .10), (.046, .10), (.045, .13), (.034, .137), (.034, .147), (.043, .153), (.038, .19), (.018, .205), (0, .207)], 10, ins, loc=(x, -.135, z), w=1.5, lod=1); a.empty(f'wire_{n}', (x, -.135, z + .145)); n += 1
    for i in range(7): z = 2.6 + i * .42; s = 1 if i % 2 else -1; r = .15 - .045 * z / H; a.cyl((s * r, 0, z), (s * (r + .12), 0, z), .009, STEEL, seg=5, lod=0)
    a.lathe([(.148, 0), (.17, 0), (.15, .02)], 10, w, lod=0); a.finish('street road pole wires', 'two crossarms, twelve glass insulators; empties wire_0..11 mark where wires attach', col=[((.3, .3, H), (0, 0, H / 2))], views=((-.7, -1.6, .1), ))

def booth(name='phone_booth'):
    a = Asset(name, 1024, 17); A = Art(512, 84); A.text('TELEPHONE', 256, 42, 50, 'slab', (226, 196, 120), w=430); wd = M('wood', color=(.19, .075, .032), grey=.05, crack=.5); wi = M('wood', color=(.19, .075, .032), grey=.05, crack=.5, img=A.bpy('booth')); gl = a.solid('glass', (.70, .80, .80), .05, 0, .18); W, D, H = .86, .86, 2.22; e = W / 2; p = .065
    for sx in (-1, 1):
        for sy in (-1, 1): a.box((p, p, H - .1), (sx * (e - p / 2), sy * (e - p / 2), (H - .1) / 2 + .05), mat=wd, b=.006)
    a.box((W + .05, D + .05, .06), (0, 0, .03), mat=wd, b=.01); a.box((W - .1, D - .1, .01), (0, 0, .066), mat=M('stone', color=(.12, .10, .09), dust=1.))
    a.box((W + .02, D + .02, .20), (0, 0, H - .16), mat=wi, b=.006, src=planar(-.36, H - .22, .36, H - .10, back=True)); a.box((W + .09, D + .09, .035), (0, 0, H - .045), mat=wd, b=.01); a.box((W + .04, D + .04, .06), (0, 0, H + .005), mat=wd, taper=.86)
    def panel(u):   # frame with raised lower panel and tall light; u = (sx, sy) wall
        ang = {'l': pi / 2 * 3, 'r': pi / 2, 'b': pi}[u]; a.push((0, 0, 0), (0, 0, ang)); y = -e + .032; x = W - 2 * p
        for z, h in ((.15, .16), (.92, .09), (H - .30, .08)): a.box((x, .034, h), (0, y, z), mat=wd)
        a.box((x, .016, .66), (0, y, .56), mat=wd); a.box((x - .14, .034, .50), (0, y, .56), mat=wd, b=.012)
        if u == 'b': a.box((x, .016, H - 1.25), (0, y, 1.42), mat=wd)
        else: a.box((x, .005, H - 1.28), (0, y, 1.44), mat=gl); a.box((.025, .024, H - 1.28), (0, y, 1.44), mat=wd); a.box((x, .024, .025), (0, y, 1.45), mat=wd)
        a.pop()
    for u in 'lrb': panel(u)
    def leaf(w):
        for x in (.022, w - .022): a.box((.045, .03, 1.82), (x, 0, 1.0), mat=wd)
        for z, h in ((.14, .10), (.86, .08), (1.87, .08)): a.box((w - .09, .028, h), (w / 2, 0, z), mat=wd)
        a.box((w - .09, .012, .64), (w / 2, 0, .50), mat=wd); a.box((w - .09, .005, .95), (w / 2, 0, 1.36), mat=gl)
    lw = (W - 2 * p) / 2; a.push((-e + p, -e + .035, 0), (0, 0, 1.15)); leaf(lw); a.push((lw, 0, 0), (0, 0, -2.3)); leaf(lw); a.cyl((lw * .8, -.02, 1.02), (lw * .8, -.05, 1.02), .014, BRASS, seg=8); a.pop(); a.pop()
    blk = M('paint', color=(.012, .012, .013), wear=.2, rough=.3); a.box((.24, .15, .40), (0, e - .135, 1.36), mat=blk, b=.018); a.box((.26, .02, .62), (0, e - .062, 1.34), mat=wd, b=.006); a.box((.17, .02, .045), (0, e - .215, 1.535), mat=STEEL, b=.005)
    for x in (-.05, 0, .05): a.cyl((x, e - .2, 1.565), (x, e - .2, 1.578), .016, STEEL, seg=10)
    a.lathe([(.056, 0), (.056, .012), (.02, .022), (0, .022)], 16, STEEL, loc=(0, e - .21, 1.40), rot=(pi / 2, 0, 0)); a.tube([(0, e - .2, 1.27), (0, e - .27, 1.27), (0, e - .30, 1.285)], .014, blk, 8); a.lathe([(.016, 0), (.022, .02), (.04, .05), (.043, .056), (.034, .05), (0, .03)], 12, blk, loc=(0, e - .29, 1.28), rot=(pi / 2 - .3, 0, 0), cap=(True, False))
    a.lathe([(.031, 0), (.031, .012), (.017, .03), (.017, .12), (.022, .15), (.02, .16), (0, .162)], 12, blk, loc=(-.16, e - .16, 1.26)); a.tube([(-.16, e - .16, 1.26), (-.165, e - .17, 1.12), (-.10, e - .19, 1.03), (-.03, e - .17, 1.10), (0, e - .15, 1.17)], .006, M('plain', color=(.05, .035, .025)), 5); a.box((.5, .22, .025), (0, e - .17, .98), mat=wd, b=.005); a.box((.22, .16, .045), (.13, e - .17, 1.015), (0, 0, .15), M('plain', color=(.42, .37, .25), color2=(.20, .10, .05)), lod=0)
    lit = a.solid('window_lit', (.9, .85, .7), .3); a.lathe([(0, -.05), (.05, -.04), (.07, 0)], 12, lit, loc=(0, 0, H - .262), cap=(False, False)); a.empty('light', (0, 0, H - .35)); a.empty('phone', (0, e - .35, 1.35))
    a.finish('street phone', 'varnished oak booth, folding door ajar, coin wall phone inside; empties light, phone', col=[((W, .06, H), (0, e - .03, H / 2)), ((.06, D, H), (-e + .03, 0, H / 2)), ((.06, D, H), (e - .03, 0, H / 2))], views=((-.6, -1.6, .25), (.25, -1.7, .1)))

def mailbox(name='mailbox'):
    a = Asset(name, 512, 19); A = Art(512, 300); g = (206, 190, 140); A.text('U.S. MAIL', 256, 90, 84, 'serif', g, w=400); A.text('LETTERS', 256, 220, 40, 'sans', g, w=210); p = M('paint', color=(.055, .085, .035), wear=.36, rough=.42, img=A.bpy('mail')); W, D = .50, .44; z0, z1 = .30, .98
    prof = [(-D / 2, z0), (D / 2, z0), (D / 2, z1)] + [(D / 2 * math.cos(t), z1 + .24 * math.sin(t)) for t in [pi * i / 14 for i in range(1, 14)]] + [(-D / 2, z1)]
    a.prism(prof, W, p, rot=(0, 0, pi / 2), src=planar(-.17, .62, .17, .82, back=True)); 
    for sx in (-1, 1):
        pr = [(x * 1.03, z0 - .012 + (z - z0) * 1.018) for x, z in prof]; a.prism(pr, .014, p, loc=(sx * W / 2, 0, 0), rot=(0, 0, pi / 2))
        for sy in (-1, 1): a.beam((sx * (W / 2 - .022), sy * (D / 2 - .02), z0 + .04), (sx * (W / 2 + .0), sy * (D / 2 + .012), .02), .045, .012, p); a.box((.08, .06, .02), (sx * (W / 2 + .005), sy * (D / 2 + .015), .01), mat=p); a.bolt((sx * (W / 2 + .007), sy * (D / 2 - .03), z0 + .05), (sx, 0, 0), .009, STEEL)
    n = 7; a.grid(lambda u, v: ((u - .5) * .40, -(D / 2 + .012) * math.cos(.12 + v * .95), z1 + .252 * math.sin(.12 + v * .95)), 1, n, p, th=.012); a.tube([(-.10, -D / 2 - .008, z1 + .045), (-.095, -D / 2 - .045, z1 + .04), (.095, -D / 2 - .045, z1 + .04), (.10, -D / 2 - .008, z1 + .045)], .008, STEEL, 7)
    a.box((.36, .012, .20), (0, -D / 2 - .004, .47), mat=p, b=.004); a.cyl((.13, -D / 2 - .008, .47), (.13, -D / 2 - .018, .47), .014, BRASS, seg=8); a.box((.20, .006, .11), (0, -D / 2 - .003, .88), mat=M('plain', color=(.62, .58, .46), color2=(.45, .40, .30)), lod=0); a.finish('street mail', 'olive street letter box on legs', col=[((.52, .46, 1.24), (0, 0, .62))])

def hydrant(name='fire_hydrant'):
    a = Asset(name, 512, 21); p = M('paint', color=(.34, .022, .012), wear=.5, rough=.4, bevel=.007); q = M('paint', color=(.55, .36, .05), wear=.5, rough=.4)
    a.lathe([(.155, 0), (.155, .03), (.145, .035), (.105, .04), (.10, .07), (.098, .40), (.105, .43), (.135, .44), (.135, .465), (.128, .47), (.128, .475), (.135, .48), (.135, .50), (.12, .51), (.115, .56), (.095, .615), (.06, .655), (.035, .668), (.032, .69), (0, .69)], 18, p)
    a.cyl((0, 0, .685), (0, 0, .73), .021, p, seg=5)
    for i in range(8): t = 2 * pi * i / 8 + .2; c, s = .12 * math.cos(t), .12 * math.sin(t); a.bolt((c, s, .50), (0, 0, 1), .0105, STEEL); a.bolt((.13 * math.cos(t), .13 * math.sin(t), .034), (0, 0, 1), .0105, STEEL)
    for d, r, L in (((-1, 0), .05, .19), ((1, 0), .05, .19), ((0, -1), .066, .20)):
        rz = math.atan2(d[1], d[0]); a.push((0, 0, .345), (0, 0, rz)); mm = Euler((0, pi / 2, 0)).to_matrix().to_4x4(); a.lathe([(r * 1.1, .07), (r, .10), (r, L - .055), (r * 1.18, L - .05), (r * 1.18, L - .012)], 14, p, mx=mm, cap=(False, False)); a.lathe([(r * 1.18, L - .045), (r * 1.3, L - .04), (r * 1.3, L - .015), (r * 1.1, L), (r * .5, L + .012), (0, L + .014)], 14, q, mx=mm, cap=(False, False)); a.cyl((L + .01, 0, 0), (L + .04, 0, 0), .017, q, seg=5); a.pop()
        pts = [(d[0] * (L + .0) + d[1] * .06, d[1] * L, .30), (d[0] * (L - .04), d[1] * (L - .04), .24), (d[0] * .11, d[1] * .11, .27)]; a.tube(pts, .005, STEEL, 4, lod=0)
    a.finish('street hydrant breakable', 'three-outlet cast iron hydrant', col=[((.3, .3, .73), (0, 0, .365))], views=((-.8, -1.5, .5),))

def bench(name='bench'):
    a = Asset(name, 512, 23); ir = IRON(); wd = M('wood', color=(.20, .10, .05), grey=.4, paint=(.035, .075, .04), wear=.75); L = 1.6
    for x in (-L / 2 + .12, L / 2 - .12):
        j = lambda pts, r=.017: a.tube([(x, y, z) for y, z in pts], r, ir, 7)
        j([(-.27, .0), (-.25, .05), (-.235, .22), (-.245, .40), (-.22, .425), (0, .405), (.17, .395), (.21, .43), (.27, .66), (.315, .84)], [.024, .018, .016, .018, .018, .017, .018, .018, .015, .013]); j([(.29, 0), (.27, .05), (.20, .22), (.17, .395)], [.024, .018, .016, .017]); j([(-.235, .20), (-.12, .15), (.02, .16), (.12, .24), (.19, .24)], .010)
        j([(-.225, .42), (-.27, .52), (-.25, .62), (-.18, .655), (-.02, .645), (.16, .645), (.262, .655)], .014); j([(-.10, .16), (-.06, .25), (.02, .27), (.06, .21), (.02, .17)], .008); a.box((.05, .07, .014), (x, -.27, .007), mat=ir); a.box((.05, .07, .014), (x, .29, .007), mat=ir)
    for i in range(6): y = -.225 + i * .07; a.box((L, .058, .026), (0, y, .440 - .0065 * i + (.004 if i == 0 else 0)), (-.06, 0, 0), wd, b=.004)
    for i in range(5): t = i / 4; y, z = .205 + .10 * t, .52 + .29 * t; a.box((L, .058, .024), (0, y - .018, z), (pi / 2 - .28, 0, 0), wd, b=.004)
    a.finish('street park seat', 'cast iron ends, painted slats; seat height 0.45', col=[((L, .55, .46), (0, 0, .23)), ((L, .1, .45), (0, .26, .66))])

def trash(name='trash_can'):
    a = Asset(name, 512, 25); g = M('metal', color=(.38, .39, .39), spangle=1, tarnish=.55, rough=.42); n = 36; vs = []; tc = []; rows = [(.205, .02, 0), (.212, .06, 0), (.214, .075, 1), (.236, .56, 1), (.238, .575, 0), (.242, .64, 0)]
    for r, z, f in rows:
        for i in range(n): t = 2 * pi * i / n; q = r + (.007 * (1 if i % 2 else -1) if f else 0); vs.append((q * math.cos(t), q * math.sin(t), z)); tc.append((z, q * math.cos(t), q * math.sin(t)))
    a.add(vs, [(j * n + i, j * n + (i + 1) % n, (j + 1) * n + (i + 1) % n, (j + 1) * n + i) for j in range(len(rows) - 1) for i in range(n)], g, tc=tc, sharp=60); a.lathe([(.20, 0), (.208, 0), (.208, .022), (.2, .022)], 20, g, cap=(True, False)); a.lathe([(.242, .632), (.25, .64), (.242, .648)], 24, g, cap=(False, False), lod=0)
    a.push((.012, .01, .648), (.05, .03, 0)); a.lathe([(.256, -.03), (.262, -.028), (.262, .002), (.25, .012), (.17, .045), (.16, .06), (.08, .082), (0, .086)], 24, g, cap=(False, False)); a.tube([(-.05, 0, .078), (-.045, 0, .115), (.045, 0, .115), (.05, 0, .078)], .007, g, 6); a.pop()
    for s in (-1, 1): a.tube([(s * .238, -.055, .50), (s * .262, -.05, .50), (s * .268, 0, .47), (s * .262, .05, .50), (s * .238, .055, .50)], .006, g, 6, lod=1)
    a.finish('street bin', 'corrugated galvanised can, lid slightly askew')

def callbox(name='police_call_box'):
    a = Asset(name, 512, 27); A = Art(512, 380); c = (222, 214, 190); A.text('POLICE', 256, 90, 100, 'serif', c, w=420); A.text('TELEPHONE', 256, 220, 54, 'serif', c, w=400); A.text('CALL STATION 14', 256, 318, 30, 'sans', c, w=330); p = M('paint', color=(.012, .035, .11), wear=.34, rough=.36, img=A.bpy('call')); lit = a.solid('window_lit', (.35, .55, .95), .2)
    a.lathe([(.19, 0), (.195, .05), (.17, .08), (.13, .12), (.11, .20), (.085, .26), (.075, .30)], 8, p, sharp=25); flute(a, .072, .058, .30, 1.02, p, 8); a.lathe([(.06, 1.0), (.085, 1.02), (.085, 1.05), (.11, 1.09), (.12, 1.10)], 12, p)
    a.box((.36, .24, .50), (0, 0, 1.35), mat=p, b=.012); a.box((.30, .02, .42), (0, -.125, 1.35), mat=p, b=.006, src=planar(-.125, 1.35, .125, 1.535)); a.box((.41, .29, .03), (0, 0, 1.612), mat=p, b=.008); pr = [(-.2, 0), (.2, 0), (.10, .07), (0, .10), (-.10, .07)]; a.prism(pr, .28, p, (0, 0, 1.625)); a.lathe([(.05, 0), (.05, .03), (.035, .05)], 12, p, loc=(0, 0, 1.70)); a.lathe([(.034, 0), (.058, .03), (.062, .08), (.045, .13), (0, .15)], 14, lit, loc=(0, 0, 1.745), cap=(False, False)); a.empty('light', (0, 0, 1.83))
    a.cyl((.105, -.135, 1.27), (.105, -.15, 1.27), .02, BRASS, seg=10); a.box((.012, .02, .05), (.105, -.158, 1.265), mat=BRASS)
    for z in (1.2, 1.5): a.cyl((-.155, -.135, z - .03), (-.155, -.135, z + .03), .009, BRASS, seg=6, lod=0)
    a.finish('street police phone', 'cast iron call box on a fluted post, blue lamp', col=[((.36, .28, 1.75), (0, 0, .87))])

def signal(name='traffic_signal'):
    a = Asset(name, 512, 29); p = M('paint', color=(.035, .055, .04), wear=.35, rough=.42); lens = [a.solid('signal_red', (.42, .015, .01), .12), a.solid('signal_amber', (.60, .28, .02), .12), a.solid('signal_green', (.02, .30, .14), .12)]; H = 2.35
    a.lathe([(.20, 0), (.205, .05), (.18, .07), (.15, .12), (.14, .34), (.11, .40), (.075, .46)], 8, p, sharp=25); flute(a, .068, .058, .46, H, p, 8); a.lathe([(.058, H - .04), (.10, H), (.12, H + .03), (.05, H + .06)], 14, p); z0 = H + .05; a.box((.27, .27, .88), (0, 0, z0 + .46), mat=p, b=.012); a.box((.31, .31, .03), (0, 0, z0 + .02), mat=p, b=.006); a.box((.33, .33, .03), (0, 0, z0 + .90), mat=p, b=.006); a.box((.28, .28, .10), (0, 0, z0 + .96), mat=p, taper=.25); a.lathe([(.02, 0), (.035, .02), (.02, .05), (0, .06)], 10, p, loc=(0, 0, z0 + 1.0))
    for k in range(4):
        a.push((0, 0, 0), (0, 0, k * pi / 2))
        for i in range(3):
            z = z0 + .74 - i * .275; a.push((0, -.135, z), (pi / 2, 0, 0)); a.lathe([(.108, 0), (.115, .012), (.104, .018)], 16, p, cap=(False, False)); a.lathe([(.10, .008), (.07, .024), (0, .034)], 14, lens[i], cap=(False, False))
            n = 9; vs = []
            for j in range(n + 1): t = -.35 + (pi + .7) * j / n; d = .035 + .115 * max(0, math.sin((t + .35) / (pi + .7) * pi)) ** .6; vs += [(.108 * math.cos(t), .108 * math.sin(t), .01), (.110 * math.cos(t), .110 * math.sin(t), d)]
            a.add(vs, [(2 * j, 2 * j + 2, 2 * j + 3, 2 * j + 1) for j in range(n)], p, sharp=60); a.pop()
        a.pop()
    a.cull = False; a.finish('street traffic light', 'four-way pedestal signal; materials signal_red signal_amber signal_green', col=[((.36, .36, 3.4), (0, 0, 1.7))], views=((-.6, -1.6, .15),))

def window(name='window', broken=False):
    a = Asset(name, 512, 31); r = a.r; p = M('wood', color=(.35, .24, .14), grey=.5, paint=(.60, .57, .48), wear=.5); gl = a.solid('glass', (.72, .82, .80), .05, 0, .25); W, H, z0 = .92, 1.55, 0.; C = lambda i: setattr(a, 'chunk', i if broken else None); C(0)
    a.box((W + .24, .14, .045), (0, -.02, z0 + .022), mat=p, b=.006); a.box((W + .20, .035, .12), (0, 0, z0 + H + .04), mat=p, b=.004); a.box((W + .26, .07, .025), (0, -.01, z0 + H + .112), mat=p, b=.004)
    for s in (-1, 1): a.box((.10, .03, H - .06), (s * (W / 2 + .03), 0, z0 + H / 2 + .015), mat=p, b=.004)
    x = W - .04; hs = (H - .05) / 2
    for i, (zb, y) in enumerate(((z0 + .045, .0), (z0 + .045 + hs - .02, .035))):
        f = .045; C(0 if not broken or i else 1)
        def rail(L, h, th, loc, vert=False, brk=None):
            if vert: loc2 = loc; a.box((L, th, h), loc2, mat=p)
            else: a.box((L, th, h), loc, mat=p)
        for s in (-1, 1): rail(f, hs, .032, (s * (x / 2 - f / 2), y, zb + hs / 2))
        rail(x - 2 * f, f * 1.3, .032, (0, y, zb + f * .65)); rail(x - 2 * f, f, .032, (0, y, zb + hs - f / 2))
        if broken and not i:
            off = (3, 4, 5); a.plank(hs - .1, .022, .026, p, mx=frame((0, y, zb + .05), (0, y, zb + hs)), jag=(0, .03), x0=0, x1=.26, off=off); C(2); a.plank(hs, .022, .026, p, mx=frame((0, y, zb + .05), (0, y, zb + hs)), jag=(.03, 0), x0=.28, x1=hs - .1, off=off)
        else: rail(.022, hs - .1, .026, (0, y, zb + hs / 2))
        g0, g1 = zb + f * 1.3, zb + hs - f; hw = (x - 2 * f) / 2
        for s in (-1, 1):
            xa, xb = (0.011, hw) if s > 0 else (-hw, -.011)
            if not broken: a.add([(xa, y, g0), (xb, y, g0), (xb, y, g1), (xa, y, g1)], [(0, 1, 2, 3)], gl)
            else:
                cx, cz = (xa + xb) / 2 + r.uniform(-.05, .05), (g0 + g1) / 2 + r.uniform(-.1, .1); rim = [(xa, g0), ((xa + xb) / 2, g0), (xb, g0), (xb, (g0 + g1) / 2), (xb, g1), ((xa + xb) / 2, g1), (xa, g1), (xa, (g0 + g1) / 2)]; mid = [(cx + (px - cx) * (f2 := r.uniform(.35, .85)), cz + (pz - cz) * f2) for px, pz in rim]
                for j in range(8):
                    k = (j + 1) % 8; C(0 if i else 1); q = [rim[j], rim[k], mid[j]] if j % 2 else [rim[j], rim[k], mid[k]]; a.add([(u, y, v) for u, v in q], [(0, 1, 2)], gl)
                    C(3 + (j + (s > 0) * 3 + i * 2) % 5); a.add([(u, y, v) for u, v in (mid[j], mid[k], (cx, cz))], [(0, 1, 2)], gl)
    a.finish('building window breakable' + (' broken' if broken else ''), 'double-hung sash with trim, 0.92 x 1.55 opening' + ('; frame, sash and shard clusters' if broken else ''), chunks=broken, floor=False, col=None if broken else [((W, .08, H), (0, 0, H / 2))], views=((-.5, -1.6, .25),))

run(dict(fuel_pump=pump, fuel_pump_broken=lambda: pump('fuel_pump_broken', True), street_lamp=lamp, street_lamp_triple=lambda: lamp('street_lamp_triple', 1), road_lamp=lamp_road, telegraph_pole=pole, phone_booth=booth, mailbox=mailbox, fire_hydrant=hydrant, bench=bench, trash_can=trash, police_call_box=callbox, traffic_signal=signal, window=window, window_broken=lambda: window('window_broken', True)))
