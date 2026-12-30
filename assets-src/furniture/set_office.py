from hw import *
def pencil(p, rz, m='celluloid'): 
    with at(*p, rz=rz): extrude(m, [(.0036 * cos(i * pi / 3), .0036 * sin(i * pi / 3)) for i in range(6)], .15, 'x', (0, 0, .0036), 10); lathe('pine', [(.0036, 0), (.0009, .012), (0, .015)], (.075, 0, .0036), 6, 80, (0, 90, 0)); cyl('brass', .004, .012, (-.087, 0, .0036), 12, rot=(0, 90, 0)); cyl('enam_red', .0037, .01, (-.097, 0, .0036), 12, rot=(0, 90, 0))
def inkwell(p):
    with at(*p): box('g_clear', (.055, .055, .038), (0, 0, 0), .006, seg=3); cyl('g_ink', .02, .012, (0, 0, .034), 24); lathe('brass', [(.022, 0), (.022, .006), (.015, .013), (.006, .016), (.005, .02), (0, .022)], (0, 0, .045), 28, 40)
def lampbank(p=(0, 0, 0)):
    with at(*p):
        lathe('brass', fil([(0, 0), (.088, 0), (.092, .006), (.088, .014), (.06, .02), (.035, .028), (.016, .038), (.0125, .06), (.0115, .14), (.016, .15), (.0115, .16), (.0105, .30), (.014, .305), (.009, .32), (0, .325)], .004, 3), segs=56, crease=40); tube('brass', [(-.10, 0, .335), (0, 0, .322), (.10, 0, .335)], [.004, .006, .004], 10, smooth=5); [ball('brass', .009, (s * .128, 0, .352), 16) for s in (-1, 1)]
        def sh(u, v, k=1.): a = (v - .5) * 2.7; return ((u - .5) * .25, .062 * np.sin(a) * k - .012, .395 - .045 + .062 * np.cos(a) * k * .8)
        surf('porc_emerald', sh, 20, 20, .25, .2, two=0); surf('milkglass', lambda u, v: sh(u, v, .955), 20, 20, .25, .2, flip=True)
        for s in (-1, 1): surf('porc_emerald', lambda u, v: (s * (.125 + .012 * (1 - v ** 2) ** .5), .062 * np.sin((u - .5) * 2.7) * v - .012, .35 + (.062 * np.cos((u - .5) * 2.7) * .8) * v), 20, 6, .1, .1)
        cyl('window_lit', .016, .12, (-.06, -.010, .368), 20, .008, rot=(0, 90, 0), bottom=True); tube('brass', [(.05, -.03, .345), (.05, -.032, .29)], .0009, 6); ball('brass', .004, (.05, -.032, .288), 10); tube('rubber', [(0, .085, .008), (.02, .14, .004), (-.01, .2, .004)], .003, 8, smooth=6)
@asset('lamp_banker', 'lamp light office bank desk', 'Desk lamp with green glass shade. window_lit is the bulb.', floor=False)
def _(): lampbank(); anchor('light', 0, 0, .34)
def candlestick(p=(0, 0, 0)):
    with at(*p):
        lathe('black', fil([(0, 0), (.066, 0), (.068, .008), (.064, .018), (.04, .026), (.022, .036), (.0145, .055), (.0135, .19), (.017, .2), (.0135, .21), (.0135, .235), (.02, .245), (.02, .262), (0, .266)], .004, 3), segs=56, crease=45); lathe('nickel', [(.069, .003), (.0705, .006), (.069, .010)], segs=56); lathe('nickel', [(.0205, .243), (.022, .247), (.0205, .251)], segs=32)
        with at(0, -.02, .268, rx=72): lathe('black', fil([(0, -.035), (.028, -.035), (.030, -.02), (.028, -.006), (.012, .0), (.012, .018), (.016, .026), (.030, .044), (.031, .047), (.028, .046), (.014, .026), (.0, .022)], .002, 3), segs=40, crease=45); lathe('nickel', [(.0305, -.03), (.0315, -.026), (.0305, -.022)], segs=40)
        tube('nickel', [(.012, 0, .20), (.035, 0, .202), (.052, .012, .212), (.060, .02, .222)], [.004, .004, .0035, .0035], 10, smooth=5); tube('nickel', [(.052, .0, .216), (.058, -.02, .222)], .0035, 8)
        with at(.063, 0, .245, rx=0, ry=8): lathe('black', fil([(0, -.085), (.012, -.085), (.016, -.07), (.014, -.03), (.0145, .02), (.020, .035), (.034, .055), (.035, .066), (.028, .068), (.008, .06), (0, .06)], .003, 3), segs=36, crease=50); lathe('nickel', [(.0155, .018), (.0165, .022), (.0205, .032)], segs=36)
        P = [(.063, 0, .16), (.075, .01, .10), (.09, .04, .03), (.06, .09, .008), (.0, .085, .010), (-.02, .06, .012)]; tube('canvas', P, .0032, 8, smooth=8)
        with at(0, -.050, .052, rx=54): cyl('nickel', .036, .008, (0, 0, -.004), 40, .002); disc('dial_phone', .034, (0, 0, .0043), segs=40); [cyl('black', .0048, .0006, (.0235 * cos(radians(120 - i * 28.5)), .0235 * sin(radians(120 - i * 28.5)), .0044), 14, 0) for i in range(0)]; lathe('nickel', [(.034, .004), (.034, .007), (.031, .008), (.0295, .0075)], segs=40); cyl('nickel', .012, .004, (0, 0, .004), 28); tube('nickel', [(.02, -.028, .006), (.03, -.018, .009)], .002, 6)
@asset('phone_candlestick', 'phone office bank home', 'Candlestick telephone with dial; stands on a desk.', floor=False, views=((-.6, -1.5, .5),))
def _(): candlestick()
@asset('phone_wall', 'phone wall home store', 'Oak wall telephone with bells and crank. Hangs: back at y=0, origin at mid height.', floor=False, views=((-.7, -1.5, .15),))
def _():
    O = 'oak'; box(O, (.24, .022, .64), (0, -.011, -.34), .005, seg=3); extrude(O, fil([(-.12, 0), (.12, 0), (.10, .03), (.05, .035), (0, .055), (-.05, .035), (-.10, .03)], .012, 4, True), .022, 'y', (0, -.011, .30), cb=.003)
    box(O, (.205, .115, .30), (0, -.079, -.02), .003); frame(O, .205, .30, [(0, 0), (0, .012), (.006, .016), (.03, .016), (.036, .010), (.037, .002)], (0, -.137, -.02), r=.002); field(O, .135, .23, [(0, .002), (.02, -.003), (.022, -.004)], (0, -.137, .015)); box(O, (.215, .135, .016), (0, -.086, .28), .005, seg=3)
    for s in (-1, 1): lathe('nickel', [(.032, 0), (.032, .006), (.029, .016), (.020, .024), (.008, .028), (0, .0285)], (s * .042, -.150, .235), 40, 60, (90, 0, 0)); screw('brass', .005, (s * .042, -.178, .235)); lathe('nickel', [(.012, 0), (.012, .016)], (s * .042, -.137, .235), 16, rot=(90, 0, 0))
    ball('nickel', .007, (0, -.165, .225), 16); tube('nickel', [(0, -.165, .225), (0, -.15, .19)], .0018, 6)
    with at(0, -.150, .13): lathe('nickel', [(.045, 0), (.045, .004), (.03, .008), (.018, .010), (.016, .03)], segs=40, crease=40, rot=(90, 0, 0)); bar('nickel', [(0, -.02, 0), (0, -.07, .012), (0, -.10, .012)], .02, .012, .003, smooth=4)
    with at(0, -.255, .142, rx=78): lathe('black', fil([(0, -.03), (.03, -.03), (.032, -.015), (.026, 0), (.012, .006), (.012, .02), (.032, .045), (.030, .047), (.013, .025), (0, .02)], .002, 3), segs=40, crease=45)
    extrude(O, [(-.14, 0), (0, 0), (0, .03), (-.13, .055), (-.145, .05)], .21, 'x', (0, -.022, -.18), cb=.003); extrude(O, [(-.10, 0), (0, 0), (0, -.10), (-.05, -.07)], .015, 'x', (.08, -.022, -.18)); extrude(O, [(-.10, 0), (0, 0), (0, -.10), (-.05, -.07)], .015, 'x', (-.08, -.022, -.18))
    with at(-.155, -.075, .20): tube('nickel', [(.05, 0, .0), (0, 0, 0), (-.012, 0, .008)], .004, 10, smooth=4); tube('nickel', [(-.0, -.016, .004), (-.01, 0, .0), (0, .016, .004)], .003, 8, smooth=4)
    with at(-.157, -.075, .165, ry=180): lathe('black', fil([(0, -.09), (.012, -.09), (.016, -.075), (.014, -.03), (.0145, .015), (.034, .05), (.035, .062), (.028, .064), (0, .056)], .003, 3), segs=36, crease=50)
    tube('canvas', [(-.157, -.075, .255), (-.17, -.08, .18), (-.19, -.09, -.02), (-.175, -.085, -.12), (-.13, -.075, -.08), (-.103, -.07, .0)], .0035, 8, smooth=8)
    with node('crank', (.103, -.075, .14)): lathe('nickel', [(.018, 0), (.018, .004), (.008, .008), (.007, .025)], (.103, -.075, .14), 24, 40, (0, 90, 0)); bar('nickel', [(.126, -.075, .145), (.128, -.075, .10)], .012, .005, .002, up=(0, 1, 0)); turned('ebony', [(.005, 0), (.009, .008), (.010, .025), (.006, .036), (.0004, .038)], (.128, -.075, .10), 20, (0, 90, 0))
def desk(W, D, H, wood, top=True):
    """Double pedestal desk. The sitter is at the front (-Y)."""
    pw = .43; box(wood, (W, D / 3 + .0005, .030), (0, -D / 3, H - .030), .004, 'x', seg=3, skip='k'); box(wood, (W, D / 3, .030), (0, 0, H - .030), .0004, 'x', skip='fk'); box(wood, (W, D / 3 + .0005, .030), (0, D / 3, H - .030), .004, 'x', seg=3, skip='f'); mould(wood, [(-.014, -.026), (-.014, -.01), (-.004, 0)], [(-W / 2, D / 2), (-W / 2, -D / 2), (W / 2, -D / 2), (W / 2, D / 2)], True, pos=(0, 0, H - .030))
    hs = (.285, .155, .135); z0 = .085
    for s in (-1, 1):
        x = s * (W / 2 - .03 - pw / 2); hh = H - .030 - z0
        for a in (-1, 1): box(wood, (.022, D - .07, hh), (x + a * (pw / 2 - .011), 0, z0), .002, 'z', skip='tb')
        mould(wood, [(0, 0), (.012, 0), (.012, .055), (.008, .068), (0, .075)], [(x - pw / 2 + .006, D / 2 - .04), (x - pw / 2 + .006, -D / 2 + .045), (x + pw / 2 - .006, -D / 2 + .045), (x + pw / 2 - .006, D / 2 - .04)], pos=(0, 0, .010)); box(wood, (pw - .03, D - .1, .08), (x, 0, .005), .001, skip='tb')
        z = z0 + .012
        for i, h in enumerate(hs):
            box(wood, (pw - .044, .02, .012), (x, -D / 2 + .046, z - .012), .001, 'x', skip='k')
            slab_drawer(wood, pw - .05, h - .004, (x, -D / 2 + .034, z)); bail('brass_old', .085, (x, -D / 2 + .025, z + h * .62)); i or escutcheon('brass_old', (x, -D / 2 + .0252, z + h - .03), .024); z += h + .012
        with at(s * (W / 2 - .028), 0, z0, rz=90 * s): panels(wood, D - .075, hh, (0, -.012, 0), .07, (), th=.02)
        with at(x, D / 2 - .036, z0, rz=180): panels(wood, pw, hh, (0, 0, 0), .06, (), th=.02)
    kw = W - 2 * pw - .06; box(wood, (kw, .02, .012), (0, -D / 2 + .046, H - .155), .001, 'x'); slab_drawer(wood, kw - .008, .108, (0, -D / 2 + .034, H - .143)); bail('brass_old', .085, (0, -D / 2 + .025, H - .078)); escutcheon('brass_old', (0, -D / 2 + .0252, H - .052), .022); box('pine', (kw - .01, D * .5, .08), (0, -.12, H - .14), .001)
    with at(0, D / 2 - .05, .26, rz=180): panels(wood, kw + .02, H - .30, (0, 0, 0), .06, (), th=.018)
    if top:
        lt = 'leather_green'; w, d = W * .56, D * .60; box(lt, (w, d, .003), (0, -.09, H - .0012), .001); mould('gold', [(.0, .0), (0, .0008), (-.004, .0008)], [(-w / 2 + .02, -d / 2 + .02 - .09), (w / 2 - .02, -d / 2 + .02 - .09), (w / 2 - .02, d / 2 - .02 - .09), (-w / 2 + .02, d / 2 - .02 - .09)], True, pos=(0, 0, H + .0012))
    anchor('seat', 0, -D / 2 - .32, 0); anchor('top', 0, 0, H); col(W, D, .03, 0, 0, H - .03); col(pw, D - .06, H - .03, -(W / 2 - pw / 2 - .03), 0, 0); col(pw, D - .06, H - .03, W / 2 - pw / 2 - .03, 0, 0)
asset('desk_banker', 'office bank desk law hero', 'Double pedestal oak desk with green leather, sitter on the front side.', views=((-.7, -1.5, .7), (-.3, -1, .5, 2.6, .45, -.4, .6)))(lambda: desk(1.60, .88, .775, 'oak'))
asset('desk_mahogany', 'office mansion desk manager', 'Large mahogany desk for the banker, the captain and the mansion.')(lambda: desk(1.86, .98, .785, 'mahogany'))
def clutter_desk():
    with at(-.52, .22, 0, rz=12): lampbank()
    with at(.55, .24, 0, rz=-30): candlestick()
    box('leather_brown', (.56, .40, .006), (0, -.16, 0), .002); [extrude('leather_ox', [(-.28, -.2), (-.22, -.2), (-.28, -.14)], .003, 'z', (0, 0, 0)) for _ in ()]; box('g_green', (.50, .39, .0014), (0, -.16, .006), .0004)
    [box('leather_ox', (.05, .404, .0025), (s * .258, -.16, .0065), .001) for s in (-1, 1)]
    with at(.04, -.15, .0095, rz=-6): papers(3)
    with at(-.36, -.18, 0, rz=9): papers(6)
    with at(.41, -.1, 0, rz=-14): papers(9)
    inkwell((.08, .16, 0)); inkwell((.15, .165, 0)); box('ebony', (.24, .10, .012), (.11, .16, -.0118), .003); pencil((.12, .10, 0), 172); pencil((-.1, -.02, .0095), 34); pencil((.38, .1, 0), -70, 'enam_red')
    with at(-.18, .24, 0, rz=8): box('leather_ox', (.22, .30, .035), (0, 0, 0), .003); box('leather_green', (.20, .27, .028), (.008, 0, .035), .003, rot=(0, 0, 9)); box('leather_black', (.16, .23, .022), (-.005, .01, .063), .003, rot=(0, 0, -11))
    lathe('g_amber', fil([(0, 0), (.055, 0), (.062, .012), (.062, .024), (.055, .026), (.048, .010), (0, .008)], .004, 3), (.33, .24, 0), 40, 60)
    for i in range(3): tube('paper_white', [(.33 + .02 * i - .02, .235 + .012 * i, .012), (.345 + .02 * i - .02, .25 + .008 * i, .019)], .0035, 8)
    with at(.30, -.32, 0, rz=20): cyl('wax', .01, .001, (0, 0, 0), 10) if 0 else None
@asset('clutter_desk', 'clutter office', 'Everything on a working desk: lamp, telephone, blotter, papers, ink. Place at anchor_top of a desk.', floor=False, col=False)
def _(): clutter_desk(); anchor('light', -.52, .22, .34)
@asset('chair_office', 'office chair bank law', 'Swivel armchair in oak with a worn leather pad. Node seat turns.', views=((-.7, -1.5, .55), (.8, 1.4, .5)))
def _():
    O = 'oak'
    for i in range(4):
        with at(rz=45 + i * 90): bar(O, [(.03, 0, .165), (.12, 0, .155), (.22, 0, .115), (.30, 0, .075)], .046, .044, .008, smooth=5, scale=[1, 1, .85, .75]); box(O, (.05, .05, .02), (.29, 0, .058), .006); 
        with at(rz=45 + i * 90), at(.29, 0, 0, rz=rnd(0, 360)): caster('iron', .024, .02)
    lathe('iron', fil([(.058, .13), (.06, .135), (.05, .18), (.03, .20), (.028, .205), (.022, .21)], .004, 3), segs=40); cyl('steel', .016, .2, (0, 0, .2), 32, top=False); lathe('iron', [(.03, .33), (.045, .34), (.045, .36), (.028, .372)], segs=32); [tube('iron', [(cos(a) * .3, sin(a) * .0, .3)] * 1 + [(0, 0, .33)], .01) for a in ()]
    with node('seat', (0, 0, 0)):
        box('iron', (.06, .26, .012), (0, 0, .385), .003); [bar('iron', [(s * .02, 0, .37), (s * .11, 0, .395), (s * .15, 0, .425)], .03, .008, .002, smooth=4) for s in (-1, 1)]; tube('steel', [(.10 * cos(t), .02, .37 + .0) for t in ()] or [(-.09, .06, .36), (.09, .06, .36)], .014, 16)
        def seat(P): Q = P.copy(); r2 = (P[:, 0] / .24) ** 2; k = np.clip((P[:, 2] - .42) / .035, 0, 1); Q[:, 2] -= k * (.016 * np.exp(-((np.abs(P[:, 0]) - .1) ** 2 + (P[:, 1] - .02) ** 2) / .012)); return Q
        with warp(seat): extrude(O, fil([(-.24, -.23), (.24, -.23), (.235, .1), (.17, .225), (-.17, .225), (-.235, .1)], .06, 6, True), .036, 'z', (0, 0, .443), cb=.006, gl=False)
        with warp(seat): cushion('leather_brown', .40, .37, .028, (0, -.015, .458), puff=.016, b=.012, piping='leather_brown', sag=.012, wr=.004)
        for i in range(9):
            t = (i - 4) / 4; a = radians(t * 72); x0, y0 = .205 * sin(a), .215 * cos(a) * .92 - .005; x1, y1 = .262 * sin(a), .268 * cos(a) - .005; turned(O, [(.007, 0), (.010, .08), (.0125, .14), (.0085, .20), (.0075, .262)], (x0, y0, .45), 18, (degrees(math.atan2(-(y1 - y0), .26)), degrees(math.atan2(x1 - x0, .26)), 0))
        A = [(.272 * sin(radians(a)) * (1.03 if abs(a) > 88 else 1), .275 * cos(radians(a)) - .005 if abs(a) <= 90 else -.02 - (abs(a) - 90) * .0062, .712 - .012 * max(0, abs(a) - 80) / 40) for a in range(-126, 127, 9)]
        bar(O, A, .052, .026, .009, smooth=2, scale=[1.12, 1.1] + [1] * (len(A) - 4) + [1.1, 1.12])
        surf(O, lambda u, v: ((.268 + .012 * v) * np.sin((u - .5) * 2.35), (.270 + .012 * v) * np.cos((u - .5) * 2.35) - .005 + .045 * v, .722 + v * (.145 - .075 * np.abs(2 * u - 1) ** 2.6)), 28, 8, .62, .14, two=0); surf(O, lambda u, v: ((.290 + .012 * v) * np.sin((u - .5) * 2.35), (.292 + .012 * v) * np.cos((u - .5) * 2.35) - .005 + .045 * v, .722 + v * (.145 - .075 * np.abs(2 * u - 1) ** 2.6)), 28, 8, .62, .14, flip=True)
        tube(O, [((.281 + .012) * sin((u - .5) * 2.35), (.281 + .012) * cos((u - .5) * 2.35) + .04, .722 + .145 - .075 * abs(2 * u - 1) ** 2.6) for u in np.linspace(0, 1, 29)], .0112, 12); [ball(O, .0115, ((.281) * sin(s * 1.175), .281 * cos(1.175) - .0, .76), 14) for s in ()]
        for s in (-1, 1): turned(O, [(.012, 0), (.015, .05), (.018, .12), (.012, .2), (.011, .255)], (s * .215, -.14, .452), 20, (0, s * 14, 0))
    anchor('sit', 0, -.02, .47)
def filing(wood='oak'):
    W, D, H = .46, .70, 1.36; z0 = .08
    for s in (-1, 1): 
        with at(s * W / 2, 0, z0, rz=90 * s): panels(wood, D, H - z0 - .03, (0, 0, 0), .075, (.62,), th=.02)
    box(wood, (W + .03, D + .025, .028), (0, -.004, H - .028), .006, 'x', seg=3); mould(wood, [(.004, 0), (.014, 0), (.014, .055), (.006, .07), (0, .078)], [(-W / 2, D / 2), (-W / 2, -D / 2), (W / 2, -D / 2), (W / 2, D / 2)], pos=(0, 0, 0)); box(wood, (W - .042, .02, H - .12), (0, D / 2 - .012, z0), .001, 'z')
    for s in (-1, 1): box(wood, (.022, .022, H - z0 - .03), (s * (W / 2 - .011), -D / 2 + .0112, z0), .002, 'z', skip='tb')
    for i in range(5): box(wood, (W - .044, .021, .016), (0, -D / 2 + .012, z0 + i * .3105 - (.0 if i < 4 else .012)), .001, 'x', skip='lr')
    for i in range(4):
        def dr():
            z = z0 + .018 + i * .3105; h = .289; y = -D / 2 - .001; box(wood, (W - .05, .02, h), (0, y + .008, z), .003, 'x'); cup('brass_old', .10, (0, y - .002, z + .10)); frame('brass_old', .10, .055, [(0, 0), (0, .002), (.003, .0035), (.007, .002), (.0075, 0)], (0, y - .002, z + .175)); box('paper', (.088, .0008, .043), (0, y - .0024, z + .181), 1e-5); lab_(['S - Z', 'M - R', 'G - L', 'A - F'][i], (0, y - .0031, z + .2025)); [screw('brass_old', .003, (s * .057, y - .002, z + .2025)) for s in (-1, 1)]
            return z
        if i == 2:
            with node('drawer_1', (0, -D / 2, 0)):
                z = dr(); [box('pine', (.011, D - .08, .22), (s * (W / 2 - .036), .02, z + .01), .001, 'y') for s in (-1, 1)]; box('pine', (W - .07, D - .08, .009), (0, .02, z + .01), .001); [box('card', (W - .09, .0022 + .003 * rnd(), .235 + .02 * (j % 3 == 0)), (0, -D / 2 + .03 + j * .0145, z + .02), .0004, rot=(rnd(-5, 1), 0, 0)) for j in range(38)]
        else: dr()
def lab_(t, pos, r=.012, mat='black'):
    from set_bank import lab; lab(t, r * 1.6, pos, mat, (90, 0, 0))
asset('filing_cabinet', 'office bank law', 'Four drawer oak filing cabinet. drawer_1 slides 0.55 m towards -y, full of files.', views=((-.7, -1.6, .55),))(filing)
@asset('clock_wall', 'wall clock bank school law', 'Drop-octagon regulator. Hangs: back at y=0, origin near the centre; pendulum swings about its top; hands are the nodes hand_h, hand_m.', floor=False, views=((-.5, -1.6, .1),))
def _():
    M = 'walnut'; cz = .13; R = .205
    with at(0, 0, cz, rx=90):
        o = [(R * cos(radians(22.5 + 45 * i)), R * sin(radians(22.5 + 45 * i))) for i in range(8)]; mould(M, [(0, 0), (0, .055), (-.006, .062), (-.012, .062), (-.018, .070), (-.05, .078), (-.056, .072)], [(x * 1.0, y) for x, y in o], True, r=.002); extrude(M, [(x * .9, y * .9) for x, y in o], .06, 'z', (0, 0, .032))
        lathe('brass', fil([(.150, .072), (.150, .082), (.143, .090), (.134, .088), (.131, .078)], .003, 3), segs=72); disc('clock_roman', .134, (0, 0, .0735), segs=72); lathe('glass', [(.133, .083), (.09, .0865), (.04, .088), (0, .0885)], segs=48)
    for n, a, l, w, y in (('hand_h', -52, .52, .09, 0), ('hand_m', 54, .82, .055, -.002)):
        with node(n, (0, -.0755 + y, cz)):
            with at(0, -.0755 + y, cz, ry=a): r = .118; extrude('black', [(-r * w * .4, -r * .16), (r * w * .4, -r * .16), (r * w * .3, r * l * .5), (r * w, r * l * .68), (0, r * l), (-r * w, r * l * .68), (-r * w * .3, r * l * .5)], .0008, 'y')
    cyl('brass', .004, .006, (0, -.074, cz), 16, rot=(90, 0, 0))
    box(M, (.19, .012, .25), (0, -.006, -.31), .002); [box(M, (.012, .07, .25), (s * .089, -.035, -.31), .002) for s in (-1, 1)]; frame(M, .19, .25, [(0, 0), (0, .012), (.004, .016), (.02, .014), (.026, .006), (.026, -.002)], (0, -.07, -.31), r=.002); extrude(M, fil([(-.095, 0), (.095, 0), (.07, -.035), (.03, -.055), (0, -.075), (-.03, -.055), (-.07, -.035)], .008, 3, True), .07, 'y', (0, -.04, -.31), cb=.003)
    quad = surf('glass', lambda u, v: ((u - .5) * .14, 0 * u - .074, -.285 + v * .2), 2, 2, 1, 1); pic('d_gold1', .10, .024, (0, -.0742, -.275))
    for s in (-1, 1):
        with at(s=(s, 1, 1)): extrude(M, fil([(.088, 0), (.135, .015), (.14, -.01), (.118, -.03), (.112, -.06), (.088, -.10)], .008, 4, True), .03, 'y', (0, -.03, -.055), cb=.002)
    with node('pendulum', (0, -.04, .0)): box('brass', (.005, .002, .23), (0, -.04, -.22), .0005); lathe('brass', [(.0, 0), (.034, .001), (.036, .003), (.030, .007), (0, .010)], (0, -.036, -.235), 40, 60, (90, 0, 0))
@asset('typewriter', 'office newspaper desk', 'Upright office typewriter with a letter in it.', floor=False, views=((-.6, -1.4, .8), (.1, -1, .9, 1.9, 0, -.08, .1)))
def _():
    from set_bank import lab
    K = 'pm_black'; [box(K, (.03, .36, .055), (s * .175, 0, .015), .010, seg=4) for s in (-1, 1)]; [cyl('rubber', .015, .016, (x, y, 0), 20) for x in (-.175, .175) for y in (-.16, .16)]; box(K, (.33, .03, .05), (0, .165, .015), .006); box(K, (.33, .02, .03), (0, -.172, .015), .008, seg=4); box('black', (.32, .30, .004), (0, 0, .02), .001)
    for s in (-1, 1): extrude(K, fil([(.18, .06), (.18, .19), (.10, .205), (.02, .20), (-.02, .13), (-.02, .06)], .02, 5, True), .014, 'x', (s * .165, 0, 0), cb=.003)
    extrude(K, fil([(-.03, .165), (.0, .20), (.03, .20), (.03, .19), (.0, .185), (-.03, .15)], .006, 3, True), .32, 'x', cb=.002); pic('d_piano', .17, .03, (0, -.036, .156), (-38, 0, 0)) if 0 else None
    for i in range(43): a = (i - 21) / 21 * 1.12; tube('steel', [(.028 * sin(a) * 1, .02, .10), (.105 * sin(a), -.018 + .05 * (1 - cos(a)), .135 - .02 * cos(a))], [.0011, .0016], 6); box('steel', (.0035, .010, .008), (.108 * sin(a), -.021 + .05 * (1 - cos(a)), .130 - .02 * cos(a)), .0006)
    rows = ['1234567890-', 'QWERTYUIOP$', 'ASDFGHJKL;&', 'ZXCVBNM,.?/']
    for r, t in enumerate(rows):
        for c, ch in enumerate(t):
            x = -.128 + c * .0232 + r * .0062; y = -.068 - r * .0235; z = .088 - r * .0125; tube('steel', [(x, y, z), (x, y + .02, z - .02), (x, .03, z - .015)], .0011, 6); lathe('nickel', [(.0, 0), (.0074, .0005), (.0082, .002), (.0082, .0042), (.0072, .0050), (.0068, .0044)], (x, y, z), 20, 60, (6, 0, 0), step=None); disc(None, .007, (x, y, z + .0043), (6, 0, 0), 20, mat='button_white'); lab(ch, .0062, (x, y, z + .0047), 'black', (6, 0, 0))
    tube('ebony', [(-.09, -.16, .046), (.09, -.16, .046)], .0065, 14); [tube('steel', [(s * .1, -.16, .044), (s * .12, -.02, .04)], .002, 6) for s in (-1, 1)]
    for z, y in ((.222, .06),):  # carriage
        cyl('rubber', .020, .30, (-.15, y, z), 48, .001, rot=(0, 90, 0), bottom=True); [lathe('black', [(.0, 0), (.019, 0), (.021, .004), (.021, .016), (.018, .022), (0, .022)], (s * .163, y, z), 40, 40, (0, 90 * s, 0)) for s in (-1, 1)]; box('nickel', (.36, .012, .006), (0, y + .045, z - .015), .002); box('nickel', (.34, .010, .008), (0, y - .028, z - .012), .002); tube('nickel', [(-.17, y + .01, z + .018), (-.195, y - .02, z + .028), (-.215, y - .075, z + .02)], .003, 10, smooth=5); box(K, (.34, .06, .012), (0, y + .03, z - .032), .004); tube('nickel', [(-.14, y - .006, z + .0235), (.14, y - .006, z + .0235)], .0022, 8); box('nickel', (.30, .0012, .012), (0, y - .021, z + .0), .0004)
    surf('x', lambda u, v: ((u - .5) * .215 - .005, .06 + np.where(v < .25, -.0208 * np.cos((v / .25) * 1.6), .0006 + (v - .25) * .055), .222 + np.where(v < .25, .0208 * np.sin(v / .25 * 1.57), .0208 + (v - .25) * .20)), 6, 24, 1, 1, print_=('print', ('typed', 0, .55, 1, 1))); surf('paper_white', lambda u, v: ((u - .5) * .215 - .005, .0608 + v * .042, .2425 + v * .151), 4, 4, .2, .16)
    for s in (-1, 1): lathe('nickel', [(0, 0), (.027, 0), (.027, .008), (.02, .010), (.006, .010), (.005, .016), (0, .016)], (s * .085, .085, .196), 32, 50); lathe('black', [(.025, .001), (.0255, .004), (.025, .007)], (s * .085, .085, .196), 32)
def bookrow(w, h, d, x0, y, z, seed=0, gap=.12):
    r = np.random.default_rng(seed); x = x0; i = seed
    while x < x0 + w - .045:
        if r.random() < gap: x += r.uniform(.01, .07); continue
        t = r.uniform(.022, .05); hh = h * r.uniform(.72, .96); lean = r.uniform(-1, 1) if r.random() < .8 else 7
        with opts(tone=r.uniform(-.15, .1)): book(d * r.uniform(.75, 1), hh, t, int(r.integers(16)), (x + t / 2 + (hh * .06 if lean == 7 else 0), y + r.uniform(-.006, .012), z), (0, lean, 0)); 
        x += t + .0012 + (hh * .12 if lean == 7 else 0); i += 1
@asset('bookcase_law', 'office law mansion newspaper shelf', 'Sectional bookcase with glass fronts and law books.', views=((-.6, -1.6, .4), (-.1, -1, .2, 2.6, 0, -.1, 1.0)))
def _():
    W, D = .86, .32; O = 'oak_dark'; z = .10; mould(O, [(0, 0), (.012, 0), (.012, .06), (.004, .08), (0, .10)], [(-W / 2, D / 2), (-W / 2, -D / 2), (W / 2, -D / 2), (W / 2, D / 2)]); box(O, (W, D, .02), (0, 0, .08), .002)
    for i, h in enumerate((.36, .34, .32, .30)):
        for s in (-1, 1): box(O, (.022, D, h), (s * (W / 2 - .011), 0, z), .003, 'z')
        box(O, (W - .044, .012, h), (0, D / 2 - .008, z), .001, 'x'); box(O, (W - .044, D - .02, .016), (0, .0, z), .001, 'x'); box('brass_old', (W, .003, .010), (0, -D / 2 - .001, z + h - .012), .0008)
        frame(O, W - .05, h - .03, [(0, 0), (0, .016), (.003, .018), (.028, .018), (.032, .012), (.032, 0)], (0, -D / 2 + .018, z + .014), r=.001); surf('glass', lambda u, v: ((u - .5) * (W - .11), 0 * u - D / 2 + .010, z + .04 + v * (h - .09)), 2, 2, 1, 1); [knob('brass', .008, (s * .3, -D / 2, z + .030)) for s in (-1, 1)]; bookrow(W - .06, h - .05, .2, -W / 2 + .03, .02, z + .016, i * 7 + 1); z += h
    box(O, (W + .02, D + .02, .024), (0, 0, z), .006, 'x', seg=3)
def slatbench(W, O='oak'):
    D = .58
    for x in np.linspace(-W / 2 + .03, W / 2 - .03, max(2, round(W / 1.1) + 1)): extrude(O, fil([(-.28, 0), (-.22, 0), (-.20, .10), (.10, .10), (.20, 0), (.27, 0), (.235, .40), (.30, .92), (.25, .94), (.17, .47), (-.13, .40), (-.255, .43), (-.285, .41)], .02, 4, True), .042, 'x', (x, 0, 0), cb=.005, gl=False)
    for x in (-W / 2 + .03, W / 2 - .03): bar(O, [(x, .235, .66), (x, .05, .665), (x, -.20, .655), (x, -.285, .625)], .058, .030, .010, smooth=5); turned(O, [(.016, 0), (.022, .06), (.014, .12), (.018, .2), (.014, .235)], (x, -.235, .405), 24)
    for i in range(7): t = i / 6; box(O, (W - .02, .058, .019), (0, -.265 + t * .40, .408 + .035 * (2 * t - 1) ** 2 - .012 + .02 * t), .004, 'x', rot=(-8 + 22 * t, 0, 0) if t > .8 else (6 - 10 * t, 0, 0))
    for i in range(6): t = i / 5; box(O, (W - .02, .062, .017), (0, .186 + t * .072, .50 + t * .40), .004, 'x', rot=(80 - 2 * t, 0, 0), center=True)
    for i in range(max(1, round(W / .6))): anchor(f'sit_{i}', -W / 2 + W * (i + .5) / max(1, round(W / .6)), 0, .43)
asset('bench_waiting', 'bench bank station law hospital', 'Slatted oak waiting bench, 1.8 m.')(lambda: slatbench(1.8))
@asset('check_desk', 'bank writing desk', 'Customer writing desk of a bank lobby: marble top, glass pigeonholes, ink and pens.')
def _():
    O = 'oak'; [box(O, (.09, .09, 1.02), (x, y, .06), .006) for x in (-.62, .62) for y in (-.2, .2)]; box('marble_black', (1.42, .58, .06), (0, 0, 0), .006)
    for y, r in ((-.2, 0), (.2, 180)):
        with at(0, y * 1.0, .16, rz=r): panels(O, 1.16, .84, (0, -.03, 0), .08, (), 3)
    for x, r in ((-.62, -90), (.62, 90)):
        with at(x, 0, .16, rz=r): panels(O, .32, .84, (0, -.03, 0), .07)
    mould(O, CYMA(.05, .08), [(-.665, .245), (-.665, -.245), (.665, -.245), (.665, .245)], True, pos=(0, 0, 1.0)); box('marble', (1.50, .66, .03), (0, 0, 1.08), .006, 'x', seg=4)
    box(O, (1.1, .16, .02), (0, 0, 1.11), .002); [box(O, (.012, .15, .16), (-.5 + i * .2, 0, 1.13), .002) for i in range(6)]; box(O, (1.12, .18, .016), (0, 0, 1.29), .004)
    for i in range(5):
        for y in (-1, 1):
            with at(-.4 + i * .2, y * .035, 1.13, rx=-y * 12): [box('paper', (.15, .0014, .10 + .01 * (j % 2)), (0, y * -.016 + j * .0022, 0), .0003) for j in range(6)]; pic('form', .15, .115, (0, -.0185, 0), sub=(0, .5, 1, 1)) if y < 0 else None
    for x in (-.6, .6):
        for y in (-.2, .2): inkwell((x, y, 1.11)); tube('ebony', [(x + .06, y, 1.114), (x + .20, y + .03, 1.118)], [.0025, .004], 10)
    with at(.3, -.2, 1.11, rz=8): papers(3, .16, .21, ('form',))
    anchor('customer', 0, -.7, 0)
@asset('coat_rack', 'office home bar hall', 'Bentwood hat stand with two hats and a raincoat.', views=((-.7, -1.6, .3),))
def _():
    M = 'walnut'; turned(M, [(.022, .12), (.026, .3), (.019, .6), (.024, .9), (.02, 1.4), (.018, 1.75), (.026, 1.79), (.012, 1.83), (.0005, 1.85)], segs=28)
    for i in range(4):
        with at(rz=i * 90 + 20): tube(M, [(.02, 0, .52), (.10, 0, .40), (.19, 0, .16), (.27, 0, .05), (.30, 0, .014)], [.012, .013, .014, .013, .014], 14, smooth=6); tube(M, [(.018, 0, 1.55), (.09, 0, 1.52), (.16, 0, 1.58), (.20, 0, 1.70), (.24, 0, 1.76)], [.010, .011, .011, .010, .013], 14, smooth=6); tube(M, [(.018, 0, 1.48), (.07, 0, 1.43), (.12, 0, 1.46), (.14, 0, 1.51)], [.008, .009, .009, .011], 12, smooth=6)
    tube(M, [(.17 * cos(a * pi / 16), .17 * sin(a * pi / 16), .235) for a in range(32)], .010, 12, closed=True)
    from set_goods import hat, coat
    with at(rz=20): 
        with at(.235, 0, 1.755, ry=16): hat('tweed', 1)
    with at(rz=200):
        with at(.235, 0, 1.755, ry=16): hat('wool_brown', 2)
    with at(rz=110), at(.135, 0, 1.50, rz=90): coat('canvas', 0)
