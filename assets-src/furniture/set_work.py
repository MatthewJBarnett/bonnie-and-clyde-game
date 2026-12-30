from set_civic import *
def hung(x, z):
    return at(x, -.006, z)
def wrench(L, m='steel'):
    """Hanging open-ended spanner, eye at the top."""
    bar(m, [(0, 0, -L * .12), (0, 0, -L * .88)], L * .085, .006, .002, up=(0, 1, 0)); w = L * .11
    for s, z in ((1, 0), (-1, -L)):
        extrude(m, fil([(-w, 0), (-w * .75, -w * 1.3), (w * .75, -w * 1.3), (w, 0), (w * .85, w * .8), (w * .45, w * .8), (w * .45, -w * .1), (-w * .45, -w * .1), (-w * .45, w * .8), (-w * .85, w * .8)], w * .15, 3, True), .008, 'y', (0, 0, z - (0 if s > 0 else 0)), cb=.001, rot=(0, 0 if s > 0 else 180, 0))
def hammer(L=.32):
    turned('pine_old', [(.010, 0), (.016, .02), (.014, .10), (.010, .2), (.012, L - .02), (.010, L)], (0, 0, -L), 18); lathe('steel', [(0, -.05), (.016, -.05), (.017, -.045), (.017, -.03), (.011, -.024), (.013, .012), (0, .012)], (0, 0, -.012), 24, rot=(0, 90, 0)); [bar('steel', [(-.0, s * .006, -.012), (-.04, s * .006, -.010), (-.075, s * .009, -.030)], .008, .018, .003, up=(0, 1, 0), smooth=4, scale=[1, 1, .4]) for s in (-1, 1)]
def saw(L=.62):
    extrude('steel', [(0, 0), (.13, 0), (.055, -L * .78), (0, -L * .78)], .0014, 'y'); extrude('oak', fil([(-.005, .03), (.10, .11), (.14, .08), (.145, -.03), (.10, -.06), (-.005, -.03)], .02, 5, True), .024, 'y', cb=.006, gl=False)
def pliers(m='steel'): [bar(m, [(s * .004, 0, .03), (s * -.006, 0, 0), (s * .02, 0, -.06), (s * .022, 0, -.15)], .012, .010, .003, up=(0, 1, 0), smooth=5) for s in (-1, 1)]; cyl(m, .010, .012, (0, .006, 0), 20, rot=(90, 0, 0))
def screwdriver(L=.24): tube('steel', [(0, 0, 0), (0, 0, -L * .55)], .004, 10); turned('enam_red', [(.006, 0), (.013, .012), (.015, .05), (.012, .09), (.014, .10), (.0005, .108)], (0, 0, 0), 16)
def vise(m='pm_blue'):
    box(m, (.14, .16, .03), (0, 0, 0), .008); extrude(m, fil([(-.10, .03), (.10, .03), (.06, .07), (.055, .13), (.10, .17), (.10, .19), (-.02, .19), (-.06, .10)], .012, 4, True), .10, 'x', cb=.006); extrude(m, fil([(-.105, .06), (-.03, .10), (-.03, .19), (-.10, .19), (-.10, .165), (-.15, .11), (-.15, .07)], .012, 4, True), .10, 'x', (0, -.055, 0), cb=.006); [box('steel', (.12, .012, .03), (0, y, .165), .002) for y in (-.022, -.082)]; cyl('steel', .013, .16, (0, -.17, .095), 24, rot=(90, 0, 0)); lathe('steel', [(0, 0), (.021, 0), (.023, .005), (.023, .025), (.018, .03), (0, .03)], (0, -.32, .095), 24, rot=(90, 0, 0)); tube('steel', [(-.09, -.335, .075), (.09, -.335, .115)], .0055, 12); [ball('steel', .009, (s * .09, -.335, .095 + s * .02), 14) for s in (-1, 1)]; [screw('steel', .009, (x, y, .03), (0, 0, 0)) for x in (-.05, .05) for y in (-.06, .06)]
def benchtop(): 
    with at(-.62, -.24, 0): vise()
    with at(.05, -.02, 0, rz=20): 
        box('rusty', (.40, .19, .012), (0, 0, 0), .002, 'x'); [box('rusty', (.40, .004, .13), (0, s * .093, 0), .001, 'x') for s in (-1, 1)]; [box('rusty', (.004, .19, .16), (s * .20, 0, 0), .001, 'y') for s in (-1, 1)]; tube('steel', [(-.20, 0, .20), (.20, 0, .20)], .010, 14); [bar('rusty', [(s * .2, 0, .15), (s * .2, 0, .21)], .03, .004, .001, up=(1, 0, 0)) for s in (-1, 1)]
        with at(-.05, .02, .14, rx=80, rz=80): hammer()
        with at(-.13, -.04, .13, rx=85, rz=70): wrench(.26)
    with at(.48, .10, 0): G['bottle_oil'][0]()
    with at(.57, .12, 0): G['bottle_oil'][0]()
    with at(.68, .02, 0): oilcan()
    with at(.40, -.18, .006, rx=90, rz=35): wrench(.22)
    with at(.52, -.24, .012, rx=90, rz=-60): screwdriver()
    with at(-.25, -.24, .007, rx=90, rz=100): pliers()
    r = np.random.default_rng(2); [extrude('steel', [(.007 * cos(i * pi / 3), .007 * sin(i * pi / 3)) for i in range(6)], .006, 'z', (.2 + r.normal(0, .05), -.24 + r.normal(0, .03), .003), rot=(0, 0, r.uniform(0, 60)), cb=.001) for _ in range(12)]
    with at(-.28, .12, 0): surf('towel', lambda u, v: ((u - .5) * .26 + .02 * np.sin(v * 9), (v - .5) * .24 + .02 * np.sin(u * 8), .004 + .020 * np.abs(np.sin(u * 7 + v * 5)) * np.sin(u * pi) * np.sin(v * pi)), 40, 40, .26, .24, two=.002)
    lathe('tin', [(0, .002), (.04, .002), (.042, .0), (.043, .10), (.041, .10), (.039, .005), (0, .005)], (.24, .18, 0), 30); [screwdriver_at(.24 + .015 * cos(a), .18 + .015 * sin(a), a) for a in (0, 2, 4)]
def screwdriver_at(x, y, a): 
    with at(x, y, .14, rx=6 * cos(a), ry=8 * sin(a)): screwdriver(.22)
def oilcan(): lathe('copper', catmull([(0, 0), (.05, .001), (.058, .012), (.05, .04), (.025, .062), (.010, .075), (.008, .09)], 5), segs=40, crease=60, gv=False); tube('copper', [(0, 0, .085), (.01, 0, .12), (.06, 0, .20), (.12, 0, .245)], [.006, .005, .0035, .002], 12, smooth=6)
@asset('workbench', 'garage workshop bench hero', 'Heavy workbench 2 m with vise, tools, oil and rags.', views=((-.6, -1.4, .6), (-.4, -1, .7, 2.4, -.4, -.15, .95)), grime=1.4)
def _():
    M = 'rough'; W, D, H = 2.0, .70, .88; [box(M, (W, .17, .055), (0, -.262 + i * .175, H - .055), .006, 'x', step=.05) for i in range(4)]; [box(M, (.10, .10, H - .055), (x, y, 0), .006, 'z') for x in (-W / 2 + .12, W / 2 - .12) for y in (-D / 2 + .09, D / 2 - .09)]; [box(M, (W - .1, .04, .14), (0, y, H - .20), .004, 'x') for y in (-D / 2 + .06, D / 2 - .06)]; [box(M, (.04, D - .2, .10), (x, 0, .16), .004, 'y') for x in (-W / 2 + .12, W / 2 - .12)]; [box(M, (W - .16, .15, .025), (0, -.2 + i * .16, .26), .004, 'x') for i in range(4)]
    with at(0, 0, H): benchtop(); flatpic('d_stain', .3, .3, (.3, -.1, .0004), back=0); flatpic('d_scorch', .24, .24, (-.1, .1, .0004), back=0)
    with at(-.5, .0, .285): crate(.46, .32, .24, 'grey')
    with at(.15, .0, .285): lathe('rusty', fil([(0, 0), (.13, 0), (.135, .01), (.135, .30), (.128, .31), (.128, .02), (0, .02)], .004, 3), segs=48)
    with at(.62, .02, .285, rz=20): box('pm_red', (.44, .22, .20), (0, 0, 0), .008, seg=3); box('pm_red', (.445, .225, .012), (0, 0, .14), .003); tube('steel', [(-.06, 0, .20), (-.06, 0, .235), (.06, 0, .235), (.06, 0, .20)], .005, 10, smooth=4)
    col(W, D, H); anchor('use', 0, -.75, 0)
asset('clutter_workbench', 'clutter garage workshop', 'Vise, toolbox, oil, rags and nuts for a bench top.', floor=False, col=False, grime=1.4)(benchtop)
@asset('tool_wall', 'garage workshop wall tools', 'Tool board 1.6 m with hanging tools. Back at y=0, origin at its centre.', floor=False, views=((-.4, -1.6, .15),), grime=1.3)
def _():
    M = 'grey'; [box(M, (1.6, .02, .148), (0, -.010, -.45 + i * .15), .002, 'x', skip='k') for i in range(6)]
    with at(0, -.022, 0):
        for i in range(8):
            with at(-.70 + i * .072, 0, .36): wrench(.14 + i * .024); rivet('steel', .004, (0, 0, .012))
        for i, L in enumerate((.30, .34)):
            with at(-.62 + i * .16, -.012, -.02): hammer(L)
        with at(-.02, -.004, .32): saw()
        with at(.28, -.012, .33): saw(.5)
        for i in range(4):
            with at(-.30 + i * .06, -.014, -.12): screwdriver(.2 + .03 * i)
        for i in range(3):
            with at(.02 + i * .10, -.008, -.26): pliers()
        tube('rubber', [(.62 + (.14 + .004 * (i // 24)) * cos(i * pi / 12), -.012 - .010 * (i // 24), .20 + (.14 + .004 * (i // 24)) * sin(i * pi / 12)) for i in range(72)], .009, 10); tube('steel', [(.62, 0, .33), (.62, -.05, .335), (.62, -.055, .35)], .005, 8)
        with at(.50, -.006, -.10): [lathe('rubber', [(.085, -.010), (.095, -.004), (.095, .004), (.085, .010), (.080, 0), (.085, -.010)], (0, -.012 * i - .012, -.10 - .012 * i), 48, rot=(90, 0, 0)) for i in range(3)]
        with at(.70, -.004, -.10): [tube('steel', [(.0 + (.008 if i % 2 else 0) * cos(t) + 0, -.008 + (0 if i % 2 else .008) * cos(t), -.02 * i + .0135 * sin(t)) for t in np.linspace(0, 2 * pi, 12, endpoint=False)], .0026, 6, closed=True) for i in range(16)]
def tyre(r=.36, w=.115, rim=True):
    """Car tyre standing on y axis; origin at its centre."""
    P = fil([(r * .66, -w * .32), (r * .74, -w * .48), (r * .90, -w * .47), (r * .985, -w * .34), (r, -w * .15), (r, w * .15), (r * .985, w * .34), (r * .90, w * .47), (r * .74, w * .48), (r * .66, w * .32)], .010, 4); lathe('rubber', P + [(r * .70, 0), P[0]], segs=96, rot=(90, 0, 0), step=.03, gv=False); n = 54
    for i in range(n):
        for s in (-1, 1): a = 2 * pi * (i + .25 * s) / n; bar('rubber', [((r + .001) * cos(a), -s * w * .05, (r + .001) * sin(a)), ((r + .001) * cos(a + .05), -s * w * .20, (r + .001) * sin(a + .05)), ((r - .006) * cos(a + .02), -s * w * .36, (r - .006) * sin(a + .02))], .013, .008, .001, up=(cos(a), 0, sin(a)))
@asset('tire_stack', 'garage tyres cover', 'Stack of four worn tyres.', views=((-.7, -1.4, .6),), grime=1.5)
def _():
    for i, (x, y) in enumerate(((0, 0), (.02, -.03), (-.03, .01), (.05, .03))):
        with at(x, y, .058 + i * .114, rx=90, rz=i * 40): tyre()
@asset('tire_rack', 'garage tyres wall', 'Wall rail with five new tyres. Back at y=0.', floor=False, views=((-.6, -1.5, .2),))
def _():
    [tube('rusty', [(-1.0, y, z), (1.0, y, z)], .020, 16) for y, z in ((-.06, 0), (-.30, 0))]; [(bar('rusty', [(x, 0, .02), (x, -.34, .02), (x, -.36, .08)], .03, .012, .003, up=(1, 0, 0)), bar('rusty', [(x, 0, -.24), (x, -.24, -.005)], .03, .010, .003, up=(1, 0, 0)), box('rusty', (.06, .008, .34), (x, -.004, -.28), .002)) for x in (-.9, 0, .9)]
    for i in range(12):
        with at(-.78 + i * .142, -.18, .325, rz=90 + rnd(-3, 3)): tyre()
@asset('oil_cabinet', 'garage oil pump', 'Lubester oil dispenser with hand pump and cans.', views=((-.7, -1.5, .4),), grime=1.3)
def _():
    P = 'pm_red'; box(P, (.52, .46, .82), (0, 0, .06), .02, 'z', seg=4); box('iron', (.54, .48, .06), (0, 0, 0), .01); box(P, (.55, .49, .03), (0, 0, .88), .010, seg=4); box('black', (.36, .003, .22), (0, -.231, .48), .002); pic('lab_oil', .34, .20, (0, -.2332, .49)); cyl('galvanized', .035, .16, (-.08, .05, .91), 32); lathe('galvanized', [(.045, 1.07), (.045, 1.10), (.02, 1.115), (.012, 1.13)], (-.08, .05, 0), 32); tube('steel', [(-.08, .05, 1.12), (-.08, .05, 1.26)], .008, 12); bar('steel', [(-.16, .05, 1.26), (0, .05, 1.26)], .016, .016, .006); tube('galvanized', [(-.08, .02, 1.02), (-.08, -.12, 1.04), (-.08, -.17, 1.02), (-.08, -.18, .96)], [.016, .014, .012, .010], 14, smooth=6); lathe('galvanized', [(0, .912), (.07, .912), (.085, .93), (.083, .93), (.068, .915)], (-.08, -.16, 0), 32)
    for i in range(3):
        with at(.13 + .0 * i, -.12 + i * .12, .91): G['bottle_oil'][0]()
    col(.54, .48, .92)
@asset('engine_hoist', 'garage hoist engine hero', 'Chain hoist on a timber A-frame holding a V8 engine; origin on the floor.', views=((-.8, -1.4, .3), (-.5, -1, .3, 2.6, 0, 0, 1.0)), grime=1.5)
def _():
    M = 'rough'; 
    for s in (-1, 1): [bar(M, [(s * 1.1, q * .62, 0), (s * 1.02, q * .06, 2.5)], .10, .10, .008, up=(1, 0, 0)) for q in (-1, 1)]; bar(M, [(s * 1.075, -.42, .75), (s * 1.075, .42, .75)], .03, .10, .005); [rivet('rusty', .018, (s * 1.12, q * .10, 2.3), (0, 90 * s, 0)) for q in (-1, 1)]
    box(M, (2.4, .14, .16), (0, 0, 2.48), .010, 'x'); bar('rusty', [(0, -.08, 2.45), (0, -.08, 2.66), (0, .08, 2.66), (0, .08, 2.45), (0, 0, 2.38)], .05, .010, .003, up=(1, 0, 0)); lathe('pm_red', fil([(0, -.05), (.10, -.05), (.11, -.03), (.11, .03), (.10, .05), (0, .05)], .01, 4), (0, 0, 2.24), 48, rot=(90, 0, 0)); tube('iron', [(0, 0, 2.33), (0, 0, 2.38)], .012, 12)
    def chain(x, y, z0, z1): [tube('iron', [(x + (.011 if i % 2 else 0) * cos(t), y + (0 if i % 2 else .011) * cos(t), z1 - .013 - i * .029 + .020 * sin(t)) for t in np.linspace(0, 2 * pi, 10, endpoint=False)], .0036, 6, closed=True) for i in range(int((z1 - z0) / .029))]
    chain(.0, 0, 1.52, 2.14); [chain(q, -.055, .9 + .1 * (q > 0), 2.2) for q in (-.105, .105)]; tube('iron', [(0, 0, 1.55), (0, 0, 1.50), (.03, 0, 1.46), (0, 0, 1.42), (-.03, 0, 1.45)], [.010, .012, .013, .011, .005], 12, smooth=6); [tube('iron', [(0, 0, 1.44), (s * .10, 0, 1.24), (s * .20, 0, 1.13)], .005, 8) for s in (-1, 1)]
    with at(0, 0, .72): v8()
    lathe('galvanized', fil([(0, .0), (.20, .0), (.23, .10), (.222, .10), (.195, .008), (0, .008)], .005, 3), (.05, .02, 0), 48); flatpic('d_scorch', .8, .8, (.02, -.05, .0006), back=0); [col(.12, 1.3, 2.5, s * 1.06, 0, 0) for s in (-1, 1)]; col(.6, .6, .5, 0, 0, .7)
def v8():
    G_ = 'pm_green'; I = 'iron'; L = .56; extrude(G_, fil([(-.11, 0), (.11, 0), (.14, .12), (.25, .22), (.13, .36), (0, .26), (-.13, .36), (-.25, .22), (-.14, .12)], .012, 4, True), L, 'y', cb=.008, gl=False); box(I, (.20, L - .04, .09), (0, 0, -.085), .025, 'y', seg=4)
    for s in (-1, 1):
        with at(s * .19, 0, .29, ry=s * 45): box(I, (.17, L - .02, .045), (0, 0, 0), .010, 'y', seg=3); [extrude('steel', [(.009 * cos(j * pi / 3), .009 * sin(j * pi / 3)) for j in range(6)], .010, 'z', (x, y, .049), cb=.0015) for x in (-.065, 0, .065) for y in np.linspace(-.23, .23, 6)]; [(cyl('china', .010, .03, (0, y, .055), 16), cyl('steel', .012, .014, (0, y, .044), 12), tube('rubber', [(0, y, .085), (-s * .02, y * .8, .15), (-s * .12, -.20, .20)], .0045, 8, smooth=5)) for y in (-.19, -.065, .065, .19)]
        [tube('rusty', [(s * .20, y, .15), (s * .29, y, .13), (s * .30, y * .8, .05)], .024, 14, smooth=5) for y in (-.18, .0, .18)]; tube('rusty', [(s * .30, -.20, .05), (s * .30, .22, .04), (s * .30, .30, .0)], .028, 16, smooth=4); lathe(I, [(.03, 0), (.032, .05), (.036, .06), (.036, .07), (.028, .07)], (s * .17, -L / 2 + .02, .34), 24, rot=(20, 0, 0))
    box('galvanized', (.12, .24, .05), (0, 0, .30), .012, 'y'); lathe('galvanized', fil([(.045, .35), (.05, .36), (.045, .42), (.03, .43), (.03, .45), (.07, .46), (.075, .52), (.05, .55), (0, .56)], .005, 3), segs=40); lathe('black', fil([(0, 0), (.055, 0), (.06, .02), (.05, .06), (0, .07)], .006, 3), (0, -.22, .32), 32); lathe('steel', fil([(0, 0), (.085, 0), (.09, .008), (.08, .018), (.09, .030), (.085, .036), (0, .036)], .002, 2), (0, -L / 2, .05), 48, rot=(90, 0, 0)); [lathe('steel', [(0, 0), (.055, 0), (.06, .008), (.048, .016), (.06, .026), (0, .03)], (s * .12, -L / 2 - .005, .26), 40, rot=(90, 0, 0)) for s in (-1, 1)]; [bar('steel', [(.0, -L / 2 - .05, .30), (.20 * cos(a), -L / 2 - .062 , .30 + .20 * sin(a))], .05, .003, .001, up=(.3 * -sin(a), 1, .3 * cos(a))) for a in np.linspace(.4, .4 + 2 * pi, 5)[:4]]
    lathe(I, [(.20, 0), (.20, .03), (.185, .035), (.17, .14), (.09, .16), (0, .16)], (0, L / 2, .10), 48, rot=(-90, 0, 0)); lathe(I, fil([(0, 0), (.05, 0), (.05, .16), (0, .165)], .008, 3), (-.20, -.24, .06), 28, rot=(-90, 0, 0))
@asset('gas_welder', 'garage scrap workshop', 'Oxy-acetylene cylinders on a hand cart.', views=((-.7, -1.4, .3),), grime=1.3)
def _():
    for x, m, r, h in ((-.13, 'pm_green', .105, 1.32), (.13, 'pm_maroon', .125, 1.05)): lathe(m, catmull([(0, .06), (r * .9, .062), (r, .09), (r, h * .5), (r, h - .14), (r * .8, h - .05), (.035, h), (.032, h + .03)], 5), (x, 0, 0), 48, 60); lathe('brass', [(.018, h + .02), (.018, h + .08), (.012, h + .09), (.012, h + .11), (.03, h + .115), (.03, h + .13), (0, h + .13)], (x, 0, 0), 24); [(lathe('brass', [(0, 0), (.032, 0), (.034, .004), (.034, .02), (.03, .024)], (x + q * .05, -.09, h + .07 + .04 * (q > 0)), 32, rot=(90, 0, 0)), disc('gauge', .029, (x + q * .05, -.1125, h + .07 + .04 * (q > 0)), (90, 0, 0), 28)) for q in (-1, 1)]; tube('brass', [(x, 0, h + .06), (x, -.08, h + .06)], .012, 12)
    [tube('rusty', [(s * .28, .16, .05), (s * .28, .17, 1.0), (s * .26, .28, 1.15)], .013, 12, smooth=4) for s in (-1, 1)]; box('rusty', (.60, .34, .010), (0, -.0, .045), .002); [box('rusty', (.60, .006, .04), (0, .135, z), .001) for z in (.40, .80)]; [tube('steel', [(-.26, .12, z), (-.13, -.12, z), (.13, -.135, z), (.27, .12, z)], .004, 6, smooth=5) for z in (.72,)]; [with_wheel(s * .34, .14) for s in (-1, 1)]
    for i, m in enumerate(('pm_green', 'enam_red')): tube(m, [(.0 + i * .03, -.10, 1.10), (.02 + i * .03, -.22, .9), (.20, -.20 - i * .02, .45), (.05, -.24, .25), (-.15, -.20, .5), (-.05 + i * .02, -.22, .8)], .006, 8, smooth=8)
    col(.68, .36, 1.4)
def with_wheel(x, y): lathe('rubber', [(.10, -.022), (.128, -.018), (.134, 0), (.128, .018), (.10, .022)], (x, y, .134), 40, rot=(0, 90, 0)); lathe('rusty', [(0, -.014), (.10, -.014), (.10, .014), (0, .014)], (x, y, .134), 32, rot=(0, 90, 0))
# ------------------------------------------------------------------ still
@asset('still', 'still moonshine hollow hero', 'Copper pot still on a stone furnace with thumper, worm barrel, jugs. window: glow in the fire.', views=((-.6, -1.5, .45), (-.5, -1, .4, 2.0, -.6, 0, .9)), grime=1.3)
def _():
    r = np.random.default_rng(7)
    for ringi in range(4):  # dry stone furnace
        n = 13
        for i in range(n):
            a = 2 * pi * (i + .5 * (ringi % 2)) / n
            if ringi < 2 and abs((a % (2 * pi)) - 1.5 * pi) < .42: continue
            with at(-.75 + .46 * cos(a), .46 * sin(a), ringi * .135, rz=degrees(a) + 90 + r.uniform(-6, 6)), warp(wob(.02, .13, ringi * 20 + i)): box('concrete', (.215 + r.uniform(-.02, .02), .20, .13), (0, 0, 0), .035, step=.03, seg=3, tone=r.uniform(-.3, .05))
    with at(-.75, -.52, .27), warp(wob(.02, .13, 99)): box('concrete', (.52, .20, .13), (0, .06, 0), .03, step=.04)
    disc(None, .36, (-.75, 0, .012), mat='black'); [tube('char', [(-.75 + r.uniform(-.2, .2), -.45 + r.uniform(-.1, .1), .04 + .03 * (i % 3)), (-.75 + r.uniform(-.2, .2), .2, .05 + .03 * (i % 3))], r.uniform(.025, .04), 10) for i in range(7)]; [ball('glow', r.uniform(.015, .03), (-.75 + r.normal(0, .12), r.normal(-.05, .12), .03), 8, .7, 5) for _ in range(26)]
    K = 'copper'
    with at(-.75, 0, .52): 
        with warp(wob(.006, .15, 3)): lathe(K, catmull([(.36, 0), (.41, .03), (.42, .20), (.41, .42), (.36, .54), (.22, .62), (.15, .645)], 6), segs=80, crease=60, gv=False)
        [rivet(K, .008, (.421 * cos(a), .421 * sin(a), .10), (0, 90, degrees(a))) for a in np.linspace(0, 2 * pi, 40, endpoint=False)]; [lathe(K, [(q + .001, z), (q + .004, z + .003), (q + .004, z + .015), (q + .001, z + .018)], segs=80) for q, z in ((.418, .12), (.402, .43))]; lathe(K, catmull([(.15, .64), (.155, .66), (.15, .70), (.21, .78), (.22, .88), (.15, .97), (.06, 1.02), (.045, 1.06)], 6), segs=56, crease=60, gv=False); lathe('bread', [(.151, .628), (.166, .636), (.163, .662), (.153, .672)], segs=40); [tube(K, [(s * .418, -.05, .30), (s * .47, -.04, .32), (s * .47, .04, .32), (s * .418, .05, .30)], .010, 10, smooth=4) for s in (-1, 1)]
        tube(K, [(0, 0, 1.05), (.02, 0, 1.14), (.12, 0, 1.19), (.45, 0, 1.10), (.66, 0, .92), (.70, 0, .62), (.70, 0, .40)], [.045, .042, .036, .030, .026, .024, .024], 20, smooth=10)
    keg((-.05, 0, .28), .17, .52); [box('concrete', (.18, .16, .27), (-.05 + q * .09, 0, 0), .03) for q in (-1, 1)]
    tube(K, [(.03, 0, .78), (.03, 0, .98), (.12, 0, 1.04), (.40, 0, 1.08), (.62, 0, 1.06), (.70, .0, .98)], .020, 16, smooth=8)
    keg((.80, 0, .0), .36, .98, True); disc(None, .325, (.80, 0, .90), mat='g_ink'); tube(K, [(.80 + .25 * cos(t), .25 * sin(t), .98 - .012 * t) for t in np.linspace(pi * 1.0, 7 * pi, 90)], .016, 12); tube(K, [(.80, -.33, .20), (.80, -.42, .19), (.80, -.46, .15)], .014, 12, smooth=4)
    with at(.80, -.50, 0): G['jug_moonshine'][0]()
    for x, y, a in ((.42, -.42, 20), (.30, -.55, 60)):
        with at(x, y, 0, rz=a): G['jug_moonshine'][0]()
    for i in range(5):
        with at(-.20 + (i % 3) * .11, -.52 + i // 3 * .11, 0): G['jar_mason'][0]()
    with at(-1.35, -.25, 0, rz=40): sack('burlap', .46, .30, .70, 'd_feed', seed=3)
    for i in range(16): a = r.uniform(-14, 14); tube('rough', [(-1.40 + (i % 5) * .055, .35, .05 + i // 5 * .085), (-1.40 + (i % 5) * .055 + r.uniform(-.02, .02), .85, .05 + i // 5 * .085)], r.uniform(.03, .042), 10)
    col(1.0, 1.0, 1.2, -.75, 0, 0); col(.4, .4, .8, -.05, 0, 0); col(.75, .75, 1.0, .8, 0, 0); anchor('fire', -.75, -.1, .15); anchor('work', 0, -1.0, 0); anchor('smoke', -.75, .2, .6)
def keg(p, r, h, open_=False, m='oak_dark'):
    n = max(12, int(2 * pi * r / .10)); pr = lambda v: r * (.86 + .14 * np.sin(np.pi * (v * .86 + .07)) ** .8)
    with at(*p):
        for i in range(n):
            with opts(tone=rnd(-.15, .1)): surf(m, lambda u, v, a=2 * pi * i / n: (pr(v) * np.cos(a + (u - .5) * 2 * pi / n * .982), pr(v) * np.sin(a + (u - .5) * 2 * pi / n * .982), v * h), 4, 14, 2 * pi * r / n, h)
        lathe(m, [(pr(1.), h), (pr(1.) - .004, h + .002), (pr(1.) - .022, h + .002), (pr(1.) - .024, h - .035)] + ([(pr(.5) - .03, h * .5), (pr(0.) - .03, .02), (0, .02)] if open_ else [(0, h - .035)]), segs=n * 3)
        for v in (.04, .22, .74, .92): q0, q1 = float(pr(v)), float(pr(v + .035 / h)); lathe('rusty', [(q0 + .0005, v * h), (q0 + .0035, v * h + .002), (q1 + .0035, v * h + .035), (q1 + .0005, v * h + .037)], segs=n * 3)
asset('keg_whiskey', 'barrel still bar cellar', 'Oak whisky barrel, upright.')(lambda: (keg((0, 0, 0), .29, .82), lathe('cork', [(.02, .40), (.022, .30)], (0, 0, 0), 12) if 0 else None))
@asset('keg_rack', 'barrel still bar cellar warehouse', 'Three barrels lying on a rack with a tap.', views=((-.7, -1.4, .4),))
def _():
    [box('rough', (1.95, .09, .10), (0, y, 0), .006, 'x') for y in (-.26, .26)]
    for i in range(3):
        with at(-.64 + i * .64, .41, .37, rx=90, rz=0): keg((0, 0, 0), .285, .82)
        [box('rough', (.09, .08, .06), (-.64 + i * .64 + s * .17, y, .10), .005, rot=(0, -s * 25, 0)) for s in (-1, 1) for y in (-.26, .26)]; lathe('brass', [(.018, 0), (.018, .02), (.012, .025), (.012, .07), (0, .07)], (-.64 + i * .64, -.375, .18), 20, rot=(90, 0, 0)); tube('brass', [(-.64 + i * .64, -.43, .18), (-.64 + i * .64, -.45, .14)], .009, 10); bar('brass', [(-.67 + i * .64, -.42, .20), (-.61 + i * .64, -.42, .20)], .008, .012, .003)
    col(1.95, .85, .68)
# ------------------------------------------------------------------ barber, school, loose clutter
@asset('barber_chair', 'barber chair shop hero', 'Porcelain and leather barber chair, reclines; node seat turns.', views=((-.8, -1.4, .4), (.8, -1.3, .5)))
def _():
    E = 'porcelain'; N = 'nickel'; lathe(E, fil([(0, 0), (.32, 0), (.33, .02), (.29, .05), (.14, .08), (.10, .14), (.09, .30), (.10, .33)], .02, 5), segs=72, crease=50, gv=False); lathe(N, [(.331, .006), (.336, .012), (.331, .02)], segs=72); cyl(N, .055, .12, (0, 0, .33), 40)
    bar(N, [(.10, .02, .24), (.22, .05, .28), (.36, .08, .36)], .016, .012, .004, smooth=4); turned(E, [(.008, 0), (.014, .02), (.012, .07), (.0005, .08)], (.355, .08, .355), 20, (0, 70, 12))
    with node('seat', (0, 0, 0)):
        box('iron', (.42, .44, .05), (0, 0, .43), .01); box(E, (.56, .54, .055), (0, 0, .475), .025, 'x', seg=5)
        with at(0, -.01, .53): cushion('leather_ox', .47, .47, .09, puff=.035, b=.035, piping='leather_ox', sag=.012, wr=.005, step=.022)
        with at(0, .25, .60, rx=76): cushion('leather_ox', .46, .56, .08, (0, .26, 0), puff=.022, b=.034, tuft=(4, 5, .018), piping='leather_ox', wr=.004, step=.02)
        surf(E, lambda u, v: ((u - .5) * .50, .275 + .14 * v, .58 + v * .57), 8, 10, .5, .58, two=.02); [tube(N, [(s * .10, .40, 1.14), (s * .10, .43, 1.30)], .009, 12) for s in (-1, 1)]
        with at(0, .425, 1.27, rx=78): cushion('leather_ox', .27, .15, .07, (0, .06, .0), puff=.02, b=.03, wr=.003)
        for s in (-1, 1):
            bar(E, [(s * .30, .22, .50), (s * .315, .20, .66), (s * .315, .12, .745), (s * .315, -.18, .75), (s * .31, -.25, .70), (s * .30, -.20, .55), (s * .29, -.16, .50)], .035, .045, .016, up=(1, 0, 0), smooth=7)
            with at(s * .315, -.03, .768, rz=90): cushion('leather_ox', .34, .07, .028, puff=.010, b=.013, wr=.002, step=.02)
        [bar(N, [(s * .19, -.24, .49), (s * .19, -.36, .40), (s * .17, -.48, .20)], .022, .012, .004, up=(1, 0, 0), smooth=5) for s in (-1, 1)]; extrude(N, fil([(-.20, 0), (.20, 0), (.18, .22), (-.18, .22)], .03, 5, True), .012, 'z', (0, -.60, .175), rot=(-14, 0, 0), cb=.003); [box(N, (.32, .008, .008), (0, -.56 + i * .035 , .176 - i * -.009 + .0), .002, rot=(-14, 0, 0)) for i in range(0)]; surf(N, lambda u, v: ((u - .5) * .36, -.30 - .05 * v, .46 - .20 * v), 12, 8, .36, .2, two=.004)
    anchor('sit', 0, 0, .63); anchor('barber', .7, .1, 0); col(.66, .75, .62); col(.5, .2, 1.3, 0, .33, 0)
@asset('barber_station', 'barber mirror shop', 'Marble shelf with mirror, tonics, brushes and razors. Stands against the wall.', views=((-.5, -1.5, .3),))
def _():
    M = 'walnut'; W = 1.5; panels(M, W, .76, (0, -.18, .08), .08, (), 3); box(M, (W, .36, .08), (0, .0, 0), .004, 'x'); [box(M, (.02, .34, .76), (s * (W / 2 - .01), .01, .08), .002, 'z') for s in (-1, 1)]; box('marble', (W + .04, .42, .03), (0, -.01, .84), .007, 'x', seg=4); frame(M, W, 1.10, [(0, 0), (0, .03), (.01, .045), (.05, .036), (.065, .012), (.07, 0)], (0, .19, .87), r=.003); surf('mirror', lambda u, v: ((u - .5) * (W - .12), 0 * u + .186, .93 + v * .98), 2, 2, 1, 1); pic('d_barber', .40, .085, (0, .146, 1.915)); box(M, (W - .16, .10, .018), (0, .13, 1.18), .004, 'x')
    L = ['bottle_tonic', 'bottle_aspirin', 'bottle_gin', 'bottle_iodine']; stock(L, 1.2, .08, -.6, .095, 1.198, .24, 12, .85, rows=1)
    with at(-.45, -.06, .87): lathe('china', fil([(0, 0), (.04, 0), (.045, .01), (.045, .08), (.041, .08), (.038, .01), (0, .008)], .005, 4), segs=36, gv=False); turned('ivory', [(.008, .05), (.016, .07), (.012, .10), (.016, .115)], (.01, 0, 0), 20, (0, 14, 0)); lathe('linen', [(.013, .10), (.017, .14), (0, .15)], (.012, 0, .01), 20, rot=(0, 14, 0))
    for i in range(3):
        with at(-.25 + i * .07, -.08, .872, rz=80 + i * 5): bar('ebony', [(-.07, 0, .005), (.07, .004, .005)], .016, .010, .003); bar('steel', [(.06, .004, .006), (.14, .035, .006)], .018, .003, .0006)
    for i in range(5): cushion('towel', .26, .18, .02, (.25, -.04, .87 + i * .021), puff=.004, b=.008, wr=.003, seed=i, step=.05)
    with at(.55, -.05, .87): lathe('glass', fil([(0, .004), (.045, .004), (.048, .19), (.044, .20)], .006, 4), segs=36, gv=False); lathe('g_blue', [(0, .16), (.0435, .16), (.0435, .008)], segs=30, gv=False); [box('ebony', (.03, .004, .17), (-.012 + i * .014, 0, .05), .001, rot=(0, 6 - 6 * i, 0)) for i in range(3)]; lathe('nickel', [(.05, .198), (.05, .206), (.02, .22), (0, .222)], segs=36)
    col(W, .40, .87)
@asset('desk_school', 'school desk church', 'Iron and oak school desk with folding seat and inkwell.', views=((-.8, -1.3, .5),))
def _():
    I = 'pm_black'; O = 'oak'
    for s in (-1, 1): extrude(I, fil([(.30, 0), (.10, 0), (.12, .04), (.18, .10), (.17, .45), (.05, .66), (.08, .68), (.34, .72), (.36, .70), (.24, .55), (.23, .12), (.32, .03)], .03, 6, True), .016, 'x', (s * .24, 0, 0), cb=.004, gl=False); tube(I, [(s * .24, .19 + .05 * cos(t) * (1 - t / 22), .30 + .05 * sin(t) * (1 - t / 22)) for t in np.linspace(0, 12, 40)], .006, 8); bar(I, [(s * .20, -.40, 0), (s * .20, -.32, .10), (s * .20, -.30, .38), (s * .20, -.40, .72)], .03, .014, .004, up=(1, 0, 0), smooth=5) if 0 else None
    with at(0, .20, .70, rx=8): box(O, (.60, .40, .02), (0, 0, 0), .006, 'x', seg=3); lathe('black', [(.026, .02), (.026, .0225), (.018, .0225), (.017, .008), (0, .008)], (.23, .15, 0), 24); box('black', (.40, .012, .003), (-.03, .17, .0192), .001)
    box(O, (.52, .30, .014), (0, .20, .60), .003, 'x'); box(O, (.54, .014, .12), (0, .34, .59), .003, 'x')
    [box(O, (.50, .066, .018), (0, -.30 + i * .072, .43 + .012 * (2 * i / 3 - 1) ** 2), .005, 'x') for i in range(4)]; [bar(I, [(s * .20, -.06, .42), (s * .20, -.18, .40), (s * .20, -.20, .10), (s * .20, -.34, 0)], .03, .016, .004, up=(1, 0, 0), smooth=5) for s in (-1, 1)]; [bar(I, [(s * .20, .12, .30), (s * .20, -.05, .41)], .03, .012, .004, up=(1, 0, 0)) for s in (-1, 1)]
    with at(-.08, .17, .728, rx=8, rz=6): book(.15, .20, .02, 3, (.10, 0, 0), (0, 90, 90))
    col(.6, .72, .72); anchor('sit', 0, -.2, .45)
@asset('newspapers', 'clutter newspaper office home small', 'Tied bundle and a loose paper.', floor=False, col=False)
def _():
    for i in range(16): cushion('paper', .30, .40, .010, (rnd(-.004, .004), rnd(-.004, .004), i * .0098), puff=.001, b=.0045, wr=.0015, seed=i, step=.08, rot=(0, 0, rnd(-1.5, 1.5)))
    flatpic('news_a', .295, .395, (0, 0, .160), back=0); [bar('rope', [(x, -.203, 0), (x, -.203, .158), (x, 0, .1635), (x, .203, .158), (x, .203, 0)], .004, .004, .0015, up=(1, 0, 0)) for x in (0,)]; bar('rope', [(-.153, 0, 0), (-.153, 0, .158), (0, 0, .1655), (.153, 0, .158), (.153, 0, 0)], .004, .004, .0015, up=(0, 1, 0))
    flatpic('news_b', .30, .41, (.36, .02, .002), 24, curl=.02)
@asset('clutter_dresser', 'clutter home hotel bedroom', 'Bedside things: Bible, watch, coins, letter, photograph, hat.', floor=False, col=False, views=((-.5, -1.2, .8),))
def _():
    with at(-.22, .02, 0): book(.13, .19, .035, 2, (0, 0, .0175), (0, 90, 80))
    flatpic('letter', .15, .20, (.02, -.05, 0), 14, curl=.012); flatpic('photo_river', .11, .08, (.12, -.10, .002), -20)
    with at(.27, .05, .004, rz=20): hat('wool_brown', 4)
    with at(.02, .12, 0, rz=10): alarmclock()
    [cyl(['silver', 'nickel', 'copper'][i % 3], .0105 + .001 * (i % 3), .0018, (-.10 + rnd(-.03, .03), -.10 + rnd(-.03, .03), .0002 * i), 20, .0003) for i in range(7)]
    with at(-.12, .13, 0): tumbler(.033, .09)
