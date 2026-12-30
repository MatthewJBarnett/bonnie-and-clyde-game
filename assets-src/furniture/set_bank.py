from hw import *
@asset('bank_vault_door', 'bank vault door hero', 'Round vault door in a bolted steel front, 2.9 x 2.6 m; back of the front sits on y=0..0.5 inside the wall. Swing door_main about its vertical axis up to 105 degrees; wheel and dials turn; the inside shows the bolt work and time lock.', views=((-.55, -1.6, .25), (.25, -1, .12, 2.6, .1, -.2, 1.1), (-.9, -.9, .5, 2.8, -.95, -.2, 1.5)))
def _():
    W, H, cz, k = 2.9, 2.6, 1.07, 1.08; R = lambda r: r * k
    def sq(u, v): a = 2 * pi * u; c, s = np.cos(a), np.sin(a); q = 1 / np.maximum(np.abs(c), np.abs(s)); X = np.clip(c * q * 1.54, -W / 2, W / 2); Z = np.clip(s * q * 1.54, -cz, H - cz); return (c * R(1.02) * (1 - v) + X * v, 0 * u, cz + s * R(1.02) * (1 - v) + Z * v)
    def sq2(u, v): a = 2 * pi * u; c, s = np.cos(a), np.sin(a); q = 1 / np.maximum(np.abs(c), np.abs(s)); return c * R(.80) * (1 - v) + np.clip(c * q * 1.54, -W / 2, W / 2) * v, 0 * u, (cz + s * R(.80)) * (1 - v) + np.clip(cz + s * q * 1.54, 0, H) * v
    surf('pm_vault', sq, 128, 10, 7, .5, wrapu=True, uvp=(0, 2)); box('pm_vault', (W, .5, H), (0, .2505, 0), .004, skip='fk'); surf('pm_vault', lambda u, v: tuple(np.asarray(q) * k_ + o_ for q, k_, o_ in zip(sq2(u, v), (1, 0, 1), (0, .5, 0))), 128, 10, 7, .5, wrapu=True, uvp=(0, 2), flip=True)
    # riveted cover strips, plinth and cornice
    for s in (-1, 1):
        box('steel_bright', (.14, .035, H - .30), (s * (W / 2 - .07), -.0175, .16), .006); [rivet('steel_bright', .017, (s * (W / 2 - .07 + q * .045), -.035, .24 + i * .155)) for i in range(14) for q in (-1, 1)]
    box('steel_bright', (W + .02, .05, .16), (0, -.02, 0), .006); mould('steel_bright', [(0, 0), (.012, 0), (.02, .02), (.055, .055), (.06, .085), (.085, .09), (.085, .14), (0, .14)], [(-W / 2, .25), (-W / 2, 0), (W / 2, 0), (W / 2, .25)], pos=(0, 0, H - .14), r=.004)
    plate('brass', .72, .11, 'd_pl_vault', (0, -.002, 2.335), t=.006)
    with at(0, 0, cz, rx=90):
        lathe('steel_bright', [(R(1.06), 0), (R(1.06), .03), (R(1.05), .036), (R(.985), .036), (R(.965), .02), (R(.965), -.066), (R(.876), -.066), (R(.876), -.186), (R(.841), -.186), (R(.841), -.306), (R(.80), -.306), (R(.80), -.5)], segs=160, crease=30, r=.003, step=.06); lathe('brass', [(R(1.115), 0), (R(1.115), .012), (R(1.10), .024), (R(1.075), .026), (R(1.06), .02)], segs=160)
        for x, y, a in ring(32, R(1.022)): 
            with at(x, y, .036): lathe('steel_bright', [(.019, 0), (.019, .003)], segs=20); extrude('nickel', [(.0165 * cos(j * pi / 3 + a), .0165 * sin(j * pi / 3 + a)) for j in range(6)], .014, 'z', (0, 0, .010), 10, cb=.002)
    box('steel_bright', (1.2, .42, .012), (0, -.2, .0), .004); [box('steel_bright', (.032, .007, .0035), (-.54 + i * .072 + (j % 2) * .036, -.38 + j * .036, .0115), .0014, rot=(0, 0, 45 if (i + j) % 2 else -45)) for j in range(11) for i in range(15)]
    px, py = -1.2, -.19
    for z in (cz - .55, cz + .55):  # hinge brackets on the frame
        box('steel_bright', (.20, .06, .34), (px - .0, -.03, z - .17), .012, seg=3); box('steel_bright', (.13, .15, .16), (px, -.12, z - .08), .02, seg=3); [extrude('nickel', [(.017 * cos(j * pi / 3), .017 * sin(j * pi / 3)) for j in range(6)], .014, 'y', (px + q * .062, -.066, z + w * .13), 10, cb=.002) for q in (-1, 1) for w in (-1, 1)]
    with node('door_main', (px, py, 0)):
        cyl('nickel', .052, 1.62, (px, py, cz - .81), 48, .012, bottom=True)
        for z in (-.81, .81): lathe('brass', [(.0, -.03), (.03, -.03), (.066, -.015), (.07, .0), (.066, .015), (.03, .03), (0, .03)], (px, py, cz + z), 48, r=.004)
        for z in (-.33, .33):  # crane arms
            cyl('steel_bright', .088, .2, (px, py, cz + z - .1), 48, .012, bottom=True); bar('steel_bright', [(px, py, cz + z), (-1.0, -.215, cz + z), (-.7, -.175, cz + z * .97), (-.42, -.150, cz + z * .92)], .075, .17, .014, smooth=6, scale=[1, 1, .95, .85]); box('steel_bright', (.30, .035, .25), (-.44, -.115, cz + z * .92 - .125), .014, seg=3)
            [extrude('nickel', [(.018 * cos(j * pi / 3), .018 * sin(j * pi / 3)) for j in range(6)], .016, 'y', (-.44 + q * .115, -.140, cz + z * .92 + w * .085), 10, cb=.002) for q in (-1, 1) for w in (-1, 1)]
        with at(0, 0, cz, rx=90):
            lathe('steel_bright', [(0, -.40), (R(.70), -.40), (R(.70), -.42), (R(.785), -.42), (R(.795), -.40), (R(.795), -.30), (R(.835), -.30), (R(.835), -.18), (R(.87), -.18), (R(.87), -.06), (R(.958), -.06), (R(.958), .05), (R(.945), .066), (R(.86), .070), (R(.85), .060), (R(.835), .060), (R(.825), .072), (R(.565), .080), (R(.555), .068), (R(.54), .068), (R(.53), .082), (R(.315), .086), (R(.31), .10), (R(.29), .106), (0, .106)], segs=160, crease=25, r=.003, step=.05)
            with at(0, 0, .0732): disc('d_vault', R(.835), segs=96) if 0 else None
            lathe('brass', [(R(.80), .070), (R(.80), .078), (R(.79), .083), (R(.775), .083), (R(.765), .078), (R(.765), .072)], segs=128); lathe('brass', [(R(.325), .083), (R(.325), .100), (R(.318), .104), (R(.305), .104)], segs=96)
            for x, y, a in ring(24, R(.905)): rivet('nickel', .013, (x, y, .068), (0, 0, 0), .7)
            for x, y, a in ring(12, R(.43)):
                if not (150 < a < 215 or 100 < a < 150 or 210 < a < 260): rivet('steel_bright', .016, (x, y, .083), (0, 0, 0), .5)
            for x, y, a in ring(24, 1):  # locking bolts and the works inside
                with at(rz=a): lathe('nickel', [(.034, 0), (.034, .125), (.030, .131), (0, .131)], (R(.80) - .06, 0, -.24), 32, 40, (0, 90, 0)); tube('nickel', [(.42, 0, -.45), (R(.74), 0, -.45)], .017, 16); box('steel_bright', (.06, .062, .05), (R(.60), 0, -.468), .004); box('brass', (.035, .05, .012), (.45, 0, -.476), .003); [screw('steel_bright', .005, (R(.60) + .018 * q, .022 * w, -.468), (180, 0, 0)) for q in (-1, 1) for w in (-1, 1)]
            lathe('brass', [(.36, -.475), (.44, -.475), (.44, -.455), (.36, -.455), (.36, -.475)][::-1], segs=96, crease=30); lathe('steel_bright', [(R(.70), -.42), (R(.695), -.52), (R(.67), -.525), (R(.665), -.42)][::-1], segs=128)
            for x, y, a in ring(3, .24, .5): 
                with at(x, y, -.43): extrude('brass', [((.115 if i % 4 < 2 else .105) * cos(i * pi / 72), (.115 if i % 4 < 2 else .105) * sin(i * pi / 72)) for i in range(144)], .014, 'z', crease=20, cb=.001); cyl('steel_bright', .02, .05, (0, 0, -.03), 24, bottom=True)
            with at(0, 0, -.40, rx=180):  # time lock: three movements behind glass
                box('brass', (.40, .17, .09), (0, .0, 0), .006); box('black', (.36, .13, .002), (0, 0, .0895), 1e-5)
                for x in (-.118, 0, .118): lathe('brass', [(.054, .09), (.054, .098), (.049, .1), (.047, .094)], (x, 0, 0), 48); disc('clock_arabic', .048, (x, 0, .0945)); tube('black', [(x, 0, .0965), (x + .02, .025, .0965)], .0012, 6)
                [screw('brass', .006, (q * .185, w * .07, .09), (0, 0, 0)) for q in (-1, 1) for w in (-1, 1)]
        with node('wheel', (0, -.15, cz)): lathe('steel_bright', [(.07, .10), (.07, .125), (.045, .135), (.03, .14), (.03, .22)], (0, 0, cz), 48, 35, (90, 0, 0)); wheel('nickel', .245, (0, -.225, cz), tr=.0145, spokes=5, hub=.052, handles=True)
        for i, x in enumerate((-.20, .20)):
            with node(f'dial_{i + 1}', (x, -.09, cz + .40)): dial((x, -.0745, cz + .40), .055)
    anchor('inside', 0, 1.4, 0); anchor('wheel', 0, -.75, 0); col(.6, .5, H, -W / 2 + .3, .25, 0); col(.6, .5, H, W / 2 - .3, .25, 0); col(W, .5, .7, 0, .25, 1.9); col(W, .5, .2, 0, .25, 0)

@asset('teller_cage', 'bank counter teller hero', 'One teller window, 1.5 m module; repeat side by side along x. Customer side is the front; behind are a cash drawer and shelves. Slide drawer 0.35 m towards +y; swing wicket about its hinge.', views=((-.6, -1.6, .35), (.6, 1.6, .5), (-.35, -1, .12, 2.4, .0, -.1, 1.35)))
def _():
    W = 1.5; O = 'oak'
    box('marble_black', (W, .70, .12), (0, 0, 0), .004); box(O, (W, .62, .02), (0, 0, .12), .002, skip='lr')
    for i, x in enumerate((-.465, 0, .465)): panels(O, .465, .845, (x, -.325, .13), .07, (), raised=True)
    for x in (-.70, -.2325, .2325, .70):  # fluted pilasters
        w = .10 if abs(x) > .5 else .07; box(O, (w, .02, .80), (x, -.335, .17), .003, skip='k'); [tube(O, [(x + q * w * .28, -.3455, .22), (x + q * w * .28, -.3455, .90)], .006, 10) for q in (-1, 0, 1)]; box(O, (w + .012, .032, .05), (x, -.336, .13), .005, 'x', skip='k'); mould(O, CYMA(.018, .035), [(x - w / 2, -.325), (x - w / 2, -.345), (x + w / 2, -.345), (x + w / 2, -.325)], pos=(0, 0, .93))
    extrude(O, [(-.325, .965), (-.345, .965), (-.35, .975), (-.365, .982), (-.385, .99), (-.385, 1.0), (-.325, 1.0)], W, 'x', r=.002)
    box('marble', (W, .80, .032), (0, -.02, 1.0), .007, 'x', seg=4)
    for s in (-1, 1): box(O, (.022, .60, .845), (s * (W / 2 - .011), 0, .13), .001)
    for z in (.44, .70): box('pine', (W - .05, .52, .018), (0, .03, z), .001, 'x')
    box(O, (W - .044, .02, .15), (0, .29, .845), .002, 'x', skip='b')
    with node('drawer', (0, .30, .76)):
        box(O, (.52, .022, .13), (0, .312, .855), .004, 'x', seg=3); knob('brass', .013, (-.14, .323, .92), (-90, 0, 0)); knob('brass', .013, (.14, .323, .92), (-90, 0, 0))
        with at(0, .3235, .955, rz=180): escutcheon('brass', (0, 0, 0), .03)
        box('pine', (.49, .44, .01), (0, .085, .86), .001); [box('pine', (.01, .44, .08), (x, .085, .865), .001) for x in (-.24, -.12, 0, .12, .24)]; box('pine', (.49, .01, .08), (0, -.13, .865), .001); box('pine', (.49, .008, .06), (0, .11, .865), .001)
        for i, n in enumerate((1, 5, 10, 20)):
            with at(-.18 + i * .12, -.01, .871, rz=90): bills(k=n, h=.012 + .012 * ((i * 7) % 3), s=1) if 0 else bills(k=n, h=.012 + .009 * ((i * 7) % 3))
        for i in range(4): [cyl(['silver', 'nickel', 'copper', 'silver'][i], .0105 + .0015 * (i % 3), .0018, (-.18 + i * .12 + rnd(-.035, .035), .2 + rnd(-.055, .055), .870 + j * .0004), 20, .0003, rot=(rnd(-6, 6), rnd(-6, 6), 0)) for j in range(16)]
    # bronze screen
    B = 'brass_old'
    for s in (-1, 1): box(O, (.085, .10, 1.02), (s * (W / 2 - .0425), 0, 1.032), .004); [box(O, (.05, .012, .84), (s * (W / 2 - .0425), y, 1.12), .004) for y in (-.052, .052)]; mould(O, CYMA(.02, .04), [(s * (W / 2 - .0425) - .0425, .05), (s * (W / 2 - .0425) - .0425, -.05), (s * (W / 2 - .0425) + .0425, -.05), (s * (W / 2 - .0425) + .0425, .05)], pos=(0, 0, 2.01))
    extrude(O, [(.075, 2.05), (-.075, 2.05), (-.075, 2.075), (-.066, 2.08), (-.066, 2.18), (-.075, 2.185), (-.08, 2.20), (-.095, 2.215), (-.125, 2.225), (-.14, 2.245), (-.14, 2.27), (.14, 2.27), (.14, 2.245), (.125, 2.225), (.095, 2.215), (.08, 2.2), (.075, 2.185), (.066, 2.18), (.066, 2.08), (.075, 2.075)], W, 'x', crease=28, r=.0015); [box(O, (.022, .012, .018), (-W / 2 + .025 + i * .05, -.082, 2.197), .002) for i in range(30)]
    box('pw_black', (.46, .010, .082), (0, -.070, 2.089), .003, 'x'); pic('d_teller', .43, .07, (0, -.0757, 2.095))
    L = W / 2 - .085
    for z, h in ((1.040, .016), (1.42, .014), (1.80, .014), (2.03, .016)): bar(B, [(-L, 0, z), (L, 0, z)], .012, h, .002) if z not in (1.040, 1.42) else [bar(B, [(s * L, 0, z), (s * .235, 0, z)], .012, h, .002) for s in (-1, 1)]
    n = 22
    for i in range(1, n):
        x = -L + 2 * L * i / n; lowz = 1.04 if abs(x) > .235 else 1.425 + .12 * math.sqrt(max(0, 1 - (x / .235) ** 2)) - .12
        tube(B, [(x, 0, lowz), (x, 0, 2.03)], .0052, 12, caps=False); [lathe(B, [(.0052, -.012), (.009, -.008), (.0065, -.004), (.011, 0), (.0065, .004), (.009, .008), (.0052, .012)], (x, 0, z), 16, 60, step=None) for z in ((1.61, 1.915) if lowz > 1.1 else (1.23, 1.61, 1.915))]
    for i in range(n):  # rings in the frieze
        x = -L + 2 * L * (i + .5) / n; tube(B, [(x + .021 * cos(a * pi / 14), 0, 1.838 + .021 * sin(a * pi / 14)) for a in range(28)], .0032, 8, closed=True); tube(B, [(x + .021 * cos(a * pi / 14), 0, 1.992 + .021 * sin(a * pi / 14)) for a in range(28)], .0032, 8, closed=True)
    ar = [(-.235, 0, 1.034), (-.235, 0, 1.2), (-.235, 0, 1.305)] + [(-.235 * cos(a * pi / 14), 0, 1.305 + .12 * sin(a * pi / 14)) for a in range(1, 14)] + [(.235, 0, 1.305), (.235, 0, 1.2), (.235, 0, 1.034)]; bar(B, ar, .02, .02, .004, up=(0, 1, 0))
    with node('wicket', (-.225, -.012, 1.05)):
        bar(B, [(-.222, -.0, 1.05), (.222, 0, 1.05)], .009, .012, .002); bar(B, [(-.222, 0, 1.30), (.222, 0, 1.30)], .009, .012, .002); [bar(B, [(s * .218, 0, 1.05), (s * .218, 0, 1.30)], .009, .009, .002, up=(0, 1, 0)) for s in (-1, 1)]; [tube(B, [(-.2 + i * .05 + (0 if q else 0), 0, 1.05), (-.2 + i * .05, 0, 1.30)], .003, 8, caps=False) for i in range(9) for q in (0,)]; hinge(B, .05, (-.227, -.008, 1.09), .004); hinge(B, .05, (-.227, -.008, 1.26), .004); knob(B, .008, (.21, -.006, 1.17))
    lathe('brass', [(.0, 0), (.085, 0), (.105, .004), (.106, .008), (.098, .0085), (.07, .004), (0, .0025)], (0, -.2, 1.032), 56, 60)
    with at(.43, -.16, 1.032, rz=8): extrude('walnut', [(-.03, 0), (.03, 0), (.012, .045), (.004, .048)], .22, 'x', r=.002); (lambda: None)()
    with at(.4315, -.1735, 1.055, rz=8, rx=-21.5): plate('brass', .19, .032, 'd_pl_cashier', (0, -.0045, 0), t=.0015, screws=False)
    lathe('g_ink', fil([(0, 0), (.026, 0), (.028, .02), (.02, .034), (.012, .036), (.012, .046), (.015, .048), (.015, .052), (0, .052)], .003, 3), (-.45, -.22, 1.032), 32); tube('ebony', [(-.455, -.215, 1.07), (-.50, -.17, 1.2)], [.0028, .0042], 10); box('leather_green', (.2, .14, .004), (-.45, .2, 1.032), .001); 
    with at(-.42, .24, 1.036, rz=95): bills(k=10); 
    with at(-.44, .16, 1.036, rz=84): bills(k=5)
    with at(.35, .2, 1.032, rz=184): flatpic('ledger', .36, .25, (0, 0, .018), back=0); box('paper', (.36, .25, .012), (0, 0, .005), .002); box('leather_ox', (.375, .262, .005), (0, 0, 0), .001)
    anchor('teller', 0, .75, 0); anchor('customer', 0, -.85, 0); anchor('cash', 0, .2, 1.035)
    col(W, .74, 1.03, 0, 0, 0); col(W, .1, 1.24, 0, 0, 1.03)

def safe(W, D, H, dec, pm, casters=True):
    z0 = .075; t = .085; P = pm; hz = z0 + H
    box(P, (t, D, H), (-W / 2 + t / 2, 0, z0), .010, seg=4); box(P, (t, D, H), (W / 2 - t / 2, 0, z0), .010, seg=4); box(P, (W - 2 * t + .02, D - .001, t), (0, 0, hz - t), .010, skip='lr'); box(P, (W - 2 * t + .02, D - .001, t), (0, 0, z0), .010, skip='lr'); box(P, (W - 2 * t, .03, H - .02), (0, D / 2 - .016, z0 + .01), .001)
    mould(P, [(0, 0), (.012, .002), (.016, .012), (.010, .024), (0, .028)], [(-W / 2, D / 2), (-W / 2, -D / 2), (W / 2, -D / 2), (W / 2, D / 2)], pos=(0, 0, hz - .06)); mould(P, [(0, 0), (.010, .0), (.014, .02), (.006, .034), (0, .036)], [(-W / 2, D / 2), (-W / 2, -D / 2), (W / 2, -D / 2), (W / 2, D / 2)], pos=(0, 0, z0 + .004))
    iw, ih = W - 2 * t, H - 2 * t
    for i in range(3): frame('steel', iw - i * .016 + .001, ih - i * .016 + .001, [(0, 0), (.008, 0), (.008, -.03)], (0, -D / 2 + .035 + i * .03, z0 + t + i * .008))
    for z in (.40, .64): box('oak_dark', (iw - .05, D - .26, .014), (0, .06, z0 + H * z), .002, 'x')
    for s in (-1, 1): x = s * (iw - .05) / 4; w = (iw - .06) / 2; slab_drawer('mahogany', w, H * .155, (x, -D / 2 + .155, z0 + H * .655)); box('mahogany', (w - .01, D - .33, H * .13), (x, .02, z0 + H * .66), .001); knob('brass', .008, (x, -D / 2 + .146, z0 + H * .73)); escutcheon('brass', (x, -D / 2 + .1455, z0 + H * .768), .02)
    box('oak_dark', (.008, D - .28, H * .13), (0, .05, z0 + H * .655 - H * .135), .001)
    for sx in (-1, 1):
        for sy in (-1, 1):
            with at(sx * (W / 2 - .085), sy * (D / 2 - .085), 0): caster('iron', .030, .028); box('iron', (.09, .09, .008), (0, 0, z0 - .008), .002)
    X = -W / 2 - .002; Y = -D / 2 - .030; dw, dh = W - .05, H - .06; dz = z0 + .03
    for z in (.2, .8): cyl('nickel', .0165, .115, (X, Y, z0 + H * z - .0575), 28, .004, bottom=True); [ball('nickel', .012, (X, Y, z0 + H * z + s * .06), 16, 1, 8) for s in (-1, 1)]; box(P, (.05, .05, .10), (X + .028, Y + .045, z0 + H * z - .05), .006)
    with node('door_main', (X, Y, 0)):
        F = -D / 2 - .052
        box(P, (dw, .05, dh), (.0, -D / 2 - .027, dz), .007, seg=4); field(P, dw - .09, dh - .09, [(0, -.0006), (0, -.004), (.012, -.006), (.020, -.003), (.022, 0)], (0, F, dz + .045)); pic(dec, dw - .15, dh - .15, (0, F - .0004, dz + .075))
        for i in range(3): box('steel', (iw - .012 - i * .016, .034, ih - .012 - i * .016), (0, -D / 2 + .016 + i * .03, z0 + t + .006 + i * .008), .003)
        box('pm_grey', (iw - .10, .012, ih - .10), (0, -D / 2 + .10, z0 + t + .05), .004); [screw('steel', .005, (a * (iw / 2 - .07), -D / 2 + .106, z0 + t + ih / 2 + b * (ih / 2 - .07)), (-90, 0, 0)) for a in (-1, 1) for b in (-1, 1)]; plate('brass', .12, .05, 'd_safe_a' if 0 else None, (0, -D / 2 + .1065, z0 + H * .5), (0, 0, 180), .001)
        for z in (.3, .5, .7): lathe('nickel', [(.016, 0), (.016, .036), (.013, .04), (0, .04)], (iw / 2 - .025, -D / 2 + .05, z0 + H * z), 24, 40, (0, 90, 0))
        with node('dial', (0, F, z0 + H * .56)): dial((0, F, z0 + H * .56), .046 if W > .6 else .040)
        with node('handle', (0, F, z0 + H * .42)):
            hx = .0; hz_ = z0 + H * .42; lathe('nickel', [(.036, 0), (.036, .004), (.03, .008), (.016, .011), (.015, .04), (.018, .043), (.018, .052), (.012, .056), (0, .057)], (hx, F, hz_), 40, 40, (90, 0, 0)); tube('nickel', [(hx, F - .047, hz_), (hx + .03, F - .05, hz_), (hx + .08, F - .052, hz_ - .002), (hx + .125, F - .048, hz_ - .006), (hx + .14, F - .040, hz_ - .008)], [.010, .008, .0085, .0105, .006], 16, smooth=5)
    with at(-iw / 4, -.02, z0 + t + .001): 
        for i in range(7): 
            with at(rnd(-.02, .02) + (.05 if i % 2 else -.05) * (W > .6), -.03 + rnd(-.02, .05), (i // 2) * .013, rz=rnd(-12, 12) + 90): bills(k=[20, 10, 5, 1][i % 4])
    with at(iw / 4, 0, z0 + H * .40 + .014, rz=-4): box('leather_ox', (.17 if W > .6 else .10, .24, .035), (0, 0, 0), .003); box('leather_green', (.16 if W > .6 else .09, .22, .03), (.004, .002, .035), .003, rot=(0, 0, 7))
    anchor('loot', 0, -.02, z0 + t + .02); col(W, D, hz)
asset('safe', 'safe bank office hero', 'Office safe on casters, 0.72 m wide. Swing door_main about its vertical axis; dial and handle turn; money is inside at anchor_loot.', views=((-.6, -1.6, .5), (-.25, -1, .15, 2.2)))(lambda: safe(.74, .68, 1.02, 'd_safe_a', 'pm_black'))
asset('safe_small', 'safe store home', 'Small store safe. Same moving parts as safe.')(lambda: safe(.50, .48, .62, 'd_safe_b', 'pm_green'))

@asset('cash_register', 'shop bank counter register hero', 'Brass register for a counter, origin at its underside. Slide drawer 0.28 m towards -y; crank turns.', floor=False, views=((-.6, -1.5, .6), (-.2, -1, .55, 2.0, 0, -.12, .27), (.7, 1.3, .5)))
def _():
    W = .46; B = 'brass_old'; M = 'mahogany'
    box(M, (W + .055, .45, .022), (0, 0, .008), .006, 'x', seg=4); [cyl('rubber', .014, .009, (x, y, 0), 16) for x in (-.2, .2) for y in (-.18, .18)]
    for s in (-1, 1): box(M, (.018, .41, .115), (s * (W / 2 + .004), 0, .030), .002, 'y')
    box(M, (W, .014, .115), (0, .198, .030), .002, 'x'); box(M, (W + .035, .43, .013), (0, 0, .145), .005, 'x', seg=4)
    with node('drawer', (0, -.2, .035)):
        box(M, (W - .012, .018, .108), (0, -.2, .0335), .003, 'x'); frame(B, W - .05, .08, [(0, 0), (0, .002), (.004, .003), (.006, 0)], (0, -.209, .048)); cup('brass', .085, (0, -.209, .072)); escutcheon('brass', (.15, -.209, .088), .03); box('pine', (W - .05, .36, .008), (0, -.012, .036), .0008)
        [box('pine', (.007, .36, .058), (-W / 2 + .03 + i * (W - .06) / 5, -.012, .044), .0008) for i in range(6)]; box('pine', (W - .06, .007, .058), (0, -.05, .044), .0008); box('pine', (W - .05, .008, .062), (0, .165, .044), .0008)
        for i, n in enumerate((1, 1, 5, 10, 20)):
            with at(-W / 2 + .07 + i * .08, .06, .045, rz=90): box('paper', (.156, .066, .004 + .006 * (i % 3)), (0, 0, 0), .0006); flatpic(f'bill_{n}', .155, .0655, (0, 0, .0042 + .006 * (i % 3)), back=0)
        for i in range(5): [cyl(['copper', 'nickel', 'silver', 'silver', 'copper'][i], .0095 + .001 * (i % 4), .0017, (-W / 2 + .07 + i * .08 + rnd(-.024, .024), -.12 + rnd(-.05, .05), .0445 + j * .0006), 18, .0003, rot=(rnd(-8, 8), rnd(-8, 8), 0)) for j in range(12)]
    pr = [(.19, .158), (-.196, .158), (-.202, .163), (-.202, .172), (-.19, .180)] + [(-.185 + .135 * (i / 8), .19 + .125 * (i / 8) - .012 * sin(pi * i / 8)) for i in range(9)] + [(-.045, .335), (-.040, .39), (-.025, .43), (.005, .455), (.05, .465), (.11, .460), (.155, .435), (.18, .39), (.19, .33)]
    pr = pr[:14] + [tuple(q) for q in catmull(pr[14:21], 5)] + pr[21:]
    extrude(B, pr, W - .012, 'x', crease=24, step=.03)
    for s in (-1, 1):  # cast end plates with relief scrolls
        with at(s * (W / 2 - .004)): extrude(B, [(a * 1.012, .158 + (b - .158) * 1.02) for a, b in pr], .012, 'x', crease=24, cb=.003)
        for (y, z, r, f) in ((.06, .25, .062, 1), (.075, .385, .038, -1), (-.075, .215, .036, -1), (.155, .20, .026, 1)):
            q = [(s * (W / 2 + .003), y + f * r * (1 - t / 34) * cos(t * .42), z + r * (1 - t / 34) * sin(t * .42)) for t in range(33)]; tube(B, q, [.0052 * (1 - t / 60) for t in range(33)], 8); [ball(B, .007, (s * (W / 2 + .003), y + f * r * 1.12 * cos(t * .42), z + r * 1.12 * sin(t * .42)), 10, 1, 6) for t in (1, 4, 7, 10)]
        tube(B, [(s * (W / 2 + .003), -.185, .185), (s * (W / 2 + .003), -.12, .235), (s * (W / 2 + .003), -.052, .318), (s * (W / 2 + .003), -.045, .39), (s * (W / 2 + .003), .0, .445), (s * (W / 2 + .003), .1, .452), (s * (W / 2 + .003), .165, .40), (s * (W / 2 + .003), .175, .2), (s * (W / 2 + .003), .1, .172), (s * (W / 2 + .003), -.1, .172)], .004, 8, closed=True, smooth=4)
    for i in range(5):  # front frieze in relief
        for f in (-1, 1): x = -W * .4 + i * W * .2; tube(B, [(x + f * (.018 + .014 * (1 - t / 26) * cos(t * .45)), -.203, .1705 + .006 * (1 - t / 26) * sin(t * .45)) for t in range(25)], .0016, 6)
    LB = [['5', '10', '25', '50', '$1', '2', 'NO'], ['5', '10', '25', '50', '$1', '2', 'A'], ['5', '15', '30', '60', '$3', '4', 'B'], ['5', '20', '35', '75', '$5', '10', 'CR']]
    for r in range(4):
        for c in range(7):
            t = (r + .7) / 4.6; y = -.185 + .135 * t; z = .19 + .125 * t; x = -.168 + c * .056; blk = c == 5; red = c == 6
            with at(x, y, z, rx=34):
                tube('nickel', [(0, 0, -.01), (0, 0, .035)], .0034, 8, caps=False); lathe('nickel', [(.0, .030), (.012, .031), (.0165, .034), (.017, .0385), (.0155, .0405), (.0145, .0395)], segs=28, crease=60, step=None); disc(None, .0148, (0, 0, .0392), mat='enam_red' if red else 'black' if blk else 'button_white', segs=24, dome=.0002)
                KEYS.append((x, y, z)) if 0 else None
                lab(LB[r][c], .0145, (0, 0, .0406), 'button_white' if red or blk else 'black')
    box('marble_pink', (W - .03, .05, .009), (0, -.06, .331), .002, 'x', rot=(-14, 0, 0))
    # indicator window
    with at(0, .045, .455):
        box(B, (W * .88, .10, .135), (0, 0, 0), .008, 'x', seg=4)
        for ry in (0, 180):
            with at(rz=ry): frame('brass', W * .84, .115, [(0, 0), (0, .004), (.006, .008), (.012, .006), (.016, 0), (.016, -.012)], (0, -.0502, .010)); box('black', (W * .84 - .03, .002, .085), (0, -.0508, .024), 1e-5); [box('paper_white', (.055, .0015, .07), (-.115 + i * .076, -.0525, .031), .001) for i in range(4)]; [lab(t, .03, (-.115 + i * .076, -.0535, .066), 'black' if i < 3 else 'enam_red', (90, 0, 0)) for i, t in enumerate(('$', '2', '35', 'NO'))]
        extrude('brass', fil([(-W * .40, 0), (W * .40, 0), (W * .36, .018), (W * .27, .024), (W * .22, .058), (W * .1, .070), (-W * .1, .070), (-W * .22, .058), (-W * .27, .024), (-W * .36, .018)], .008, 4, True), .014, 'y', (0, 0, .132), 40, cb=.003); pic('d_pl_dominion', .165, .028, (0, -.0074, .150))
        with at(rz=180): pic('d_pl_dominion', .165, .028, (0, -.0074, .150))
        for s in (-1, 1): turned('brass', [(.016, 0), (.017, .005), (.009, .011), (.014, .024), (.012, .034), (.005, .042), (.0005, .05)], (s * W * .39, 0, .135), 24)
    with node('crank', (W / 2, .05, .27)): lathe('nickel', [(.024, 0), (.024, .008), (.014, .014), (.012, .03)], (W / 2 + .004, .05, .27), 32, 40, (0, 90, 0)); bar('nickel', [(W / 2 + .03, .05, .27), (W / 2 + .034, .02, .30), (W / 2 + .034, -.025, .345)], .010, .018, .003, up=(1, 0, 0), smooth=4); turned('ebony', [(.007, 0), (.010, .01), (.0125, .035), (.011, .06), (.006, .07), (.0005, .073)], (W / 2 + .034, -.025, .345), 24, (0, 90, 0))
    with at(W * .28, .05, .30, rx=90): pass
    anchor('cash', 0, -.1, .06)
_font = {}
def lab(t, r, pos, mat, rot=(0, 0, 0)):
    """Small raised lettering, real geometry from the vector font."""
    k = t
    if k not in _font:
        c = bpy.data.curves.new('t', 'FONT'); c.body = t; c.align_x = 'CENTER'; c.align_y = 'CENTER'; c.resolution_u = 3; c.fill_mode = 'FRONT'; o = bpy.data.objects.new('t', c); bpy.context.collection.objects.link(o); bpy.context.view_layer.update(); me = bpy.data.meshes.new_from_object(o.evaluated_get(bpy.context.evaluated_depsgraph_get())); me.calc_loop_triangles(); V = np.array([v.co for v in me.vertices]); T = np.array([q.vertices for q in me.loop_triangles]); lo, hi = V.min(0), V.max(0); V = V - (lo + hi) / 2; V /= max((hi - lo)[0] * .75, (hi - lo)[1] * 1.0) ; bpy.data.objects.remove(o); _font[k] = (V, T)
    V, T = _font[k]
    with at(*pos, *rot): V = V * r * 1.05; V = np.column_stack([V[:, :2], 0 * V[:, 0]]); emit(mat, V, np.repeat([[0, 0, 1.]], len(V), 0), V[:, :2], T)
