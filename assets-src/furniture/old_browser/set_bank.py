from parts import *
@asset('teller_cage', 'bank counter', 'One teller window, 1.4 m module; repeat side by side. Customer side is the front.', views=((-.6, -1.6, .35),))
def _():
    W = 1.4
    box(OAK_D, (W, .62, .1), (0, .02, 0), b=.004, skip='bk'); box(OAK, (W, .6, .86), (0, .03, .1), b=0, skip='bkft', paint={}); box(OAK_D, (W, .02, .95), (0, .34, 0), b=0, skip='b')
    for x in (-.46, 0, .46): 
        with share('p'): panel(OAK, .44, .84, RAISED(.075, .0), (x, -.275, .11), frame=.075)
    for x in (-.695, -.23, .23, .695):
        with share('pil'): box(OAK, (.05, .03, .86), (x, -.285, .1), b=.006, skip='kbt')
    extrude(OAK, [(-.33, .99), (-.33, .97), (-.31, .96), (-.29, .93), (-.27, .93), (-.27, .99)], W, 'x', caps='both'); box(MARBLE, (W, .74, .035), (0, -.02, .99), b=.008)
    for s in (-1, 1):
        with share('post'): box(OAK, (.07, .09, 1.02), (s * .665, 0, 1.025), b=.008, skip='bt')
    extrude(OAK, [(.06, 2.02), (-.06, 2.02), (-.06, 2.12), (-.075, 2.13), (-.08, 2.15), (-.11, 2.18), (-.125, 2.2), (-.125, 2.23), (.06, 2.23)], W, 'x', crease=35)
    quad(OAK_D, .62, .085, (0, -.0615, 2.027), paint=[sign_art(['TELLER'], '#24150b', '#dcb458', w=700, h=96)])
    box(BRASS, (1.26, .02, .02), (0, 0, 1.96), b=0); box(BRASS, (1.26, .02, .016), (0, 0, 1.72), b=0)
    for i in range(17):
        x = -.6 + i * .075
        with share('bar'): tube(BRASS, [(x, 0, 1.03 if abs(x) > .235 else 1.42), (x, 0, 1.97)], .0055, 5, caps=False)
    with share('arch'): tube(BRASS, [(-.235, 0, 1.03), (-.235, 0, 1.3)] + [(-.235 * math.cos(a * math.pi / 8), 0, 1.3 + .14 * math.sin(a * math.pi / 8)) for a in range(1, 8)] + [(.235, 0, 1.3), (.235, 0, 1.03)], .011, 6)
    for s in (-1, 1):
        box(BRASS, (.37, .016, .014), (s * .425, 0, 1.36), b=0)
        with share('ros'): dome(BRASS, .022, .014, (s * .36, -.006, 1.728), 8)
    lathe(BRASS, [(.075, 0), (.09, .004), (.085, .012), (.05, .006), (0, .004)], (0, -.12, 1.025), 14); quad(BLACK, .2, .06, (.42, -.03, 1.1), (-12, 0, 0), [sign_art(['MR. A. PELL'], '#1a120c', '#e0c06a', w=300, h=90)]); box(OAK_D, (.21, .03, .02), (.42, -.02, 1.085), b=0)
    anchor('teller', 0, .8, 0); anchor('customer', 0, -.8, 0); anchor('cash', 0, .15, 1.03)
    col(W, .7, 1.03, 0, 0, 0); col(W, .1, 1.2, 0, 0, 1.03)

@asset('bank_vault_door', 'bank vault door', 'Round door in a steel frame, clear opening 1.9 m, floor plate flush. Rotate door_main about its vertical axis by up to -110 degrees (Three.js y) to open; wheel spins on its own.', views=((-.6, -1.6, .3), (.9, -1.3, .3)), size=2048)
def _():
    P = mpaint('6f7672', .5, chips=.05, rough=.35); R = 1.0; cz = 1.12; H = 2.45; W = 2.6
    def ring(u, v):
        a = 2 * math.pi * u; c, s = math.cos(a), math.sin(a); k = 1 / max(abs(c), abs(s)); x, z = c * R * 1.02, s * R * 1.02; X = max(-W / 2, min(W / 2, c * k * 1.32)); Z = max(-cz, min(H - cz, s * k * 1.36)); return (x + (X - x) * v, -.12, cz + z + (Z - z) * v)
    surf(P, ring, 40, 1, 3.2, 1.2, flip=True); box(P, (W, .5, H), (0, .13, 0), b=0, skip='fbk'); 
    with at(0, -.12, cz, 90): lathe(STEEL, [(R * 1.02, 0), (R * 1.02, -.12), (R * .97, -.12), (R * .97, -.24), (R * .92, -.24), (R * .92, -.5)], segs=36, gv=False); lathe(BRASS, [(R * 1.1, 0), (R * 1.1, .02), (R * 1.07, .035), (R * 1.03, .03), (R * 1.02, 0)], segs=36, gv=False)
    for i in range(16):
        a = (i + .5) * math.pi / 8; r = 1.18
        with share('rivet'): dome(STEEL, .028, .018, (r * math.cos(a), -.12, cz + r * math.sin(a) * .985), 8)
    quad(BRASS, .7, .1, (0, -.123, 2.32), paint=[sign_art(['HOLLOWAY & SONS  VAULT WORKS'], None, '#2a190a', w=900, h=128, relief=.001, metal=.5)])
    for z in (cz - .55, cz + .55):
        with share('hb'): box(STEEL, (.16, .1, .3), (-1.2, -.16, z - .15), b=.015, skip='k'); cyl(BRASS_D, .05, .42, (-1.2, -.235, z - .21), 12, b=.012, bottom=True)
    with node('door_main', (-1.2, -.235, 0)):
        with at(0, -.12, cz, 90):
            lathe(STEEL, [(0, -.36), (R * .905, -.36), (R * .905, -.24), (R * .955, -.24), (R * .955, -.12), (R * 1.005, -.12), (R * 1.005, .0), (R * .985, .03), (R * .93, .045), (R * .92, .03), (R * .8, .03), (R * .79, .05), (0, .05)], segs=36, crease=30, gv=False)
            for i in range(20):
                with share('bolt'), at(rz=i * 18): cyl(NICKEL, .035, .10, (R * .87, 0, -.30), 7, rot=(0, 90, 0), b=.008)
            def face(d, w, h):
                c = w / 2
                for r, k in ((.95, 5), (.9, 2), (.5, 2)): d.ellipse((c - c * r, c - c * r, c + c * r, c + c * r), outline='#c49a46', width=k)
                text(d, (c, c * .4), 'HOLLOWAY', c * .15, '#c49a46', 'serif'); text(d, (c, c * 1.66), 'No. 1147', c * .09, '#c49a46', 'serifi')
                for i in range(12): a = i * math.pi / 6; d.line((c + c * .9 * math.cos(a), c + c * .9 * math.sin(a), c + c * .95 * math.cos(a), c + c * .95 * math.sin(a)), fill='#c49a46', width=6)
            disc(P, .785, (0, 0, .0505), 36, paint=[lambda: art(face, 1024, 1024, rough=.35, metal=.7, age=.25)])
            for i in range(16):
                with share('db'), at(rz=i * 22.5 + 11): dome(STEEL, .02, .014, (.86, 0, .03), 7, rot=None)
            cyl(STEEL, .11, .09, (0, 0, .05), 18, b=.015)
        with node('wheel', (0, -.3, cz)): wheel(NICKEL, .27, (0, -.3, cz), .018, 5, hub=.055, seg=24)
        for x in (-.3, .3): dial(BLACK, '#120e0c', .062, (x, -.17, cz + .3))
        for z in (cz - .55, cz + .55):
            with share('strap'): box(STEEL, (.6, .08, .16), (-.92, -.2, z - .08), b=.015, skip='k')
    anchor('inside', 0, 1.2, 0); col(.42, .5, H, -1.12, .13, 0); col(.42, .5, H, 1.12, .13, 0); col(W, .5, .3, 0, .13, 2.15)

def safe(W, D, H, name, key):
    P = mpaint('1f2a26' if key else '231a17', .6, rough=.32, chips=.12); t = .075
    for s in (-1, 1):
        with share('side'): box(P, (t, D, H), (s * (W / 2 - t / 2), 0, .06), b=.008, skip='b', uniq=True)
    box(P, (W - 2 * t, D, t), (0, 0, .06 + H - t), b=.0, skip='lrb'); box(P, (W, D - .01, .03), (0, .0, .06), b=0, skip='lr'); box(P, (W - 2 * t, D, t), (0, 0, .06), b=0, skip='lrb'); box(P, (W - 2 * t, t, H - 2 * t), (0, D / 2 - t / 2, .06 + t), b=0, skip='lrtb')
    for z in (.42, .66):
        with share('sh'), tex(.6): box(OAK_D, (W - 2 * t, D - .2, .015), (0, .03, .06 + H * z), b=0, skip='lrk')
    for i in (-1, 1):
        with share('dr'): panel(WALNUT, (W - 2 * t) / 2 - .008, H * .15, LIP(), (i * (W - 2 * t) / 4, -D / 2 + .13, .06 + H * .68)); knob(BRASS, .008, (i * (W - 2 * t) / 4, -D / 2 + .13, .06 + H * .755))
    legs4(lambda: cyl(IRON, .032, .03, (0, 0, .04), 8) or cyl(IRON, .04, .022, (0, .011, .04), 10, rot=(90, 0, 0), bottom=True), W / 2 - .07, D / 2 - .07, 'cast')
    w, h = W - 2 * t + .03, H - 2 * t + .03; X = -W / 2 + .03
    with node('door_main', (X, -D / 2 - .02, 0)):
        def art_(d, a, b):
            d.rectangle((a * .06, a * .06, a * .94, b - a * .06), outline='#b98f3e', width=5); d.rectangle((a * .085, a * .085, a * .915, b - a * .085), outline='#8c2a1c', width=3); text(d, (a / 2, b * .15), name[0], a * .1, '#c9a04c', 'serif', a * .7); text(d, (a / 2, b * .22), name[1], a * .06, '#c9a04c', 'serifi', a * .7); g = Image.new('L', (1, 1)); text(d, (a / 2, b * .88), 'FIRE PROOF', a * .06, '#c9a04c', 'sans')
        box(P, (w + .03, .05, h + .03), (0, -D / 2 - .025, .06 + t - .03), b=.01, skip='k', paint={'f': [lambda: art(art_, 512, int(512 * h / w), rough=.4, metal=.4, age=.35)]}); box(STEEL, (w - .04, .06, h - .04), (0, -D / 2 + .03, .06 + t + .005), b=.006, skip='f')
        for z in (.3, .5, .7):
            with share('bl'): cyl(NICKEL, .013, .05, (w / 2 - .045, -D / 2 + .035, .06 + H * z), 7, rot=(0, 90, 0))
        dial(BLACK, '#120e0c', .042, (0, -D / 2 - .05, .06 + H * .58)); cyl(NICKEL, .022, .03, (0, -D / 2 - .05, .06 + H * .42), 10, rot=(90, 0, 0)); tube(NICKEL, [(-.01, -D / 2 - .075, .06 + H * .42), (.05, -D / 2 - .08, .06 + H * .42), (.11, -D / 2 - .078, .06 + H * .41)], [.011, .008, .012], 7)
        for z in (.2, .8):
            with share('hg'): cyl(NICKEL, .014, .1, (X, -D / 2 - .035, .06 + H * z - .05), 8, bottom=True, b=.004)
    anchor('loot', 0, -.02, .06 + H * .44)
    col(W, D, H + .06)
asset('safe', 'safe bank office', 'Office safe. Rotate door_main about y to open; put the takings at anchor_loot.', views=((-.6, -1.6, .5),))(lambda: safe(.72, .66, .98, ('HOLLOWAY', 'Safe & Lock Co.  Tulsa'), 1))
asset('safe_small', 'safe store home', 'Small store safe.')(lambda: safe(.46, .44, .56, ('STERLING', 'Saint Louis'), 0))

@asset('cash_register', 'shop bank counter register', 'Stands on a counter, origin at its underside. Slide drawer forward by up to 0.28 m.', floor=False, views=((-.6, -1.5, .6),))
def _():
    B = BRASS_D; W = .44; orn = lambda n: [lambda: art(scroll('#4a3010', n), 256 * n, 256, relief=.0016, metal=.7, rough=.5, age=0)]
    box(WALNUT, (W + .05, .43, .03), (0, 0, 0), b=.008, skip='b'); box(WALNUT, (W + .02, .4, .015), (0, 0, .14), b=.003)
    for s in (-1, 1):
        with share('s'): box(WALNUT, (.02, .4, .11), (s * W / 2, 0, .03), b=0, skip='tb')
    box(WALNUT, (W, .01, .11), (0, .195, .03), b=0, skip='tbl')
    with node('drawer', (0, -.19, .035)):
        box(WALNUT, (W - .03, .018, .1), (0, -.195, .035), b=.004, paint={'f': []}); cup(BRASS, .09, (0, -.205, .08)); box(PINE, (W - .05, .34, .012), (0, -.02, .035), b=0, skip='b')
        for x in (-.19, 0, .19):
            with share('dv'): box(PINE, (.01, .34, .06), (x, -.02, .045), b=0, skip='b')
        for i in range(3):
            with share('bill'): box(plain('8d9a78', .9), (.075, .16, .018), (-.14 + i * .1, .05, .047), b=0, skip='b', paint={'t': [lambda: art(lambda d, w, h: (d.rectangle((12, 12, w - 12, h - 12), outline='#3d4a33', width=5), d.ellipse((w * .3, h * .35, w * .7, h * .65), outline='#3d4a33', width=5)), 160, 340, age=.2)]})
    prof = [(.19, .155), (-.19, .155), (-.195, .17), (-.185, .2), (-.05, .30), (-.03, .33), (-.02, .40), (.0, .435), (.05, .45), (.12, .44), (.17, .40), (.19, .34)]
    extrude(B, prof, W, 'x', crease=28, paint=orn(1))
    quad(B, W - .05, .055, (0, -.189, .16), rot=(0, 0, 0), paint=orn(3)); 
    for r in range(4):
        for c in range(7):
            t = (r + .3) / 4; y = -.185 + .135 * t; z = .2 + .1 * t; k = (r * 7 + c) % 4; col_ = ['e6dcc0', 'e6dcc0', '1a1614', '8f1f18'][k if c == 6 else (0 if c < 5 else 2)]
            lab = ['5', '10', '25', '50', '1', '2', 'NO'][c] if r < 3 else ['CR', 'PD', '5', '10', '20', 'A', 'B'][c]
            with at(-.165 + c * .055, y, z, rx=36):
                with share('st'): cyl(NICKEL, .004, .03, (0, 0, 0), 3, top=False, b=0, lo=3)
                with share('key' + lab + col_): disc(plain(col_, .25), .0155, (0, 0, .034), 8, paint=[(lambda lab=lab, col_=col_: art(lambda d, w, h: (d.ellipse((4, 4, w - 4, h - 4), outline='#b9a670', width=9), text(d, (w / 2, h / 2), lab, w * .5, '#1b1410' if col_[0] == 'e' else '#efe4c4', 'sans', w * .6)), 96, 96, rough=.2, age=.1))])
                with share('krim'): cyl(NICKEL, .0165, .008, (0, 0, .026), 8, b=0, top=False, lo=5)
    box(MARBLE, (W * .96, .06, .012), (0, -.05, .30), b=.003); 
    box(B, (W * .9, .1, .13), (0, .08, .43), b=.012, skip='b', paint={}); panel(BRASS, W * .8, .085, [(0, 0), (.008, -.006), (.012, 0), (.012, .012)], (0, .029, .455), paint=[lambda: art(lambda d, w, h: (d.rectangle((40, 30, w - 40, h - 30), fill='#0f0c0a'), [d.rectangle((80 + i * 150, 48, 200 + i * 150, h - 48), fill='#e9dfc2') for i in range(4)], [text(d, (140 + i * 150, h / 2), s, 74, '#8c1b14' if i == 3 else '#17110d', 'sans') for i, s in enumerate(['$', '2', '35', 'SALE'])]), 720, 190, rough=.35, age=.1)])
    extrude(BRASS, [(-W * .34, 0), (W * .34, 0), (W * .3, .02), (W * .22, .03), (W * .18, .055), (-W * .18, .055), (-W * .22, .03), (-W * .3, .02)], .016, 'y', (0, .05, .558), crease=20, paint=[sign_art(['DOMINION'], None, '#2a170a', False, w=600, h=110, relief=.0015)])
    tube(NICKEL, [(W / 2, .06, .25), (W / 2 + .03, .06, .25), (W / 2 + .035, .05, .25), (W / 2 + .035, -.02, .33)], .008, 6); lathe(EBONY, [(.006, 0), (.014, .02), (.012, .06), (0, .065)], (W / 2 + .035, -.02, .325), 8)
    anchor('cash', 0, -.1, .06)

@asset('filing_cabinet', 'office bank law', 'Four drawer oak filing cabinet. drawer_1 slides forward 0.5 m.')
def _():
    W, D, H = .42, .68, 1.34; box(OAK, (W, D, H - .1), (0, 0, .07), b=.004, skip='fbt'); box(OAK_D, (W - .02, D - .03, .07), (0, .0, 0), b=0, skip='bt'); box(OAK, (W + .04, D + .03, .03), (0, 0, H - .03), b=.008)
    for i in range(4):
        def one():
            z = .085 + i * .305; panel(OAK, W - .03, .295, [(0, .004), (.004, 0), (.035, 0), (.04, .006)], (0, -D / 2 - .005, z), frame=.035); cup(BRASS, .1, (0, -D / 2 + .001, z + .09)); panel(BRASS, .1, .05, [(0, 0), (0, -.004), (.008, -.004), (.01, 0)], (0, -D / 2 + .0, z + .17), paint=[sign_art([['A - F', 'G - L', 'M - R', 'S - Z'][i]], '#dccfa8', '#2a1c10', False, w=200, h=100, k='mono')])
        if i == 2:
            with node('drawer_1', (0, -D / 2, 0)): one(); box(PINE, (W - .05, D - .06, .2), (0, 0, .085 + .305 * 2 + .01), b=0, skip='tb')
        else: one()
        box(OAK, (W - .002, .02, .012), (0, -D / 2 + .012, .078 + i * .305), b=0, skip='kb')
    for s in (-1, 1): box(OAK, (.016, .02, H - .12), (s * (W / 2 - .008), -D / 2 + .008, .08), b=0, skip='ktb')
    with share('sp'):
        with at(-W / 2 - .001, 0, .13, rz=-90): panel(OAK, D - .04, H - .22, FLAT(.07, -.002), frame=.07)
    with share('sp'):
        with at(W / 2 + .001, 0, .13, rz=90): panel(OAK, D - .04, H - .22, FLAT(.07, -.002), frame=.07)

@asset('desk_banker', 'office bank desk law', 'Double pedestal oak desk, user sits on the front (-Y) side.', views=((-.7, -1.5, .7),))
def _():
    W, D, H = 1.52, .84, .77; box(OAK, (W, D, .035), (0, 0, H - .035), b=.008); quad(leather('23402f'), 1.1, .5, (0, .22 - .45, H + .0012), rot=(-90, 0, 0))
    for s in (-1, 1):
        x = s * (W / 2 - .23)
        with share('ped' + str(s)): box(OAK, (.42, D - .08, H - .135), (x, 0, .1), b=0, skip='bt'); box(OAK_D, (.38, D - .12, .1), (x, 0, 0), b=0, skip='bt')
        for i, (h, z) in enumerate(((.27, .11), (.17, .39), (.14, .57))):
            with share('df%d' % i): panel(OAK, .39, h - .01, LIP(), (x, -D / 2 + .028, z)); bail(BRASS_D, .09, (x, -D / 2 + .032, z + h * .6))
        with at(s * (W / 2 - .02) + s * .001, 0, .1, rz=90 * s), share('se'): panel(OAK, D - .09, H - .14, RAISED(.08), frame=.08)
    panel(OAK, .56, .1, LIP(), (0, -D / 2 + .028, .63)); bail(BRASS_D, .09, (0, -D / 2 + .032, .69)); box(OAK, (.64, .02, .6), (0, D / 2 - .06, .12), b=0, skip='tblr')
    for x in (-.47, 0, .47):
        with share('bk'), at(x, D / 2 - .038, .1, rz=180): panel(OAK, .46, H - .14, RAISED(.08), frame=.08)
    # blotter clutter that belongs to every office
    box(BLACK, (.13, .1, .02), (.5, .22, H), b=.004, skip='b')
    with share('ink'): cyl(bottle('10161c'), .02, .035, (.47, .22, H + .02), 8); cyl(bottle('10161c'), .02, .035, (.53, .22, H + .02), 8)
    box(PAPER, (.23, .3, .035), (-.52, .1, H), b=0, skip='b', rot=(0, 0, 8), paint={'t': [lambda: art(lambda d, w, h: [d.line((30, 40 + i * 22, w - 30 - (i * 37) % 60, 40 + i * 22), fill='#5a5148', width=3) for i in range(14)], 260, 360, age=.2)]})
    anchor('seat', 0, -.75, 0); anchor('top', 0, 0, H)

@asset('chair_office', 'office chair bank law', 'Swivel oak armchair. Node seat turns about the post.')
def _():
    for i in range(4):
        with share('spider'), at(rz=45 + i * 90): tube(OAK_D, [(.02, 0, .17), (.16, 0, .13), (.29, 0, .075)], [.03, .026, .02], 6, flat=.8); 
        with share('ca'), at(rz=45 + i * 90): 
            with at(.28, 0, 0): caster(IRON)
    cyl(IRON, .022, .3, (0, 0, .12), 8, top=False); cyl(IRON, .06, .03, (0, 0, .17), 10); lathe(IRON, [(.02, .3), (.045, .33), (.045, .37), (.11, .41), (.11, .42)], segs=10)
    with node('seat', (0, 0, 0)):
        loft(OAK, .47, .46, [(.02, .42), (0, .432), (0, .45), (.008, .458), (.05, .455), (.15, .445)], .09, cs=4)
        for i in range(8):
            t = (i - 3.5) / 3.5; a = t * 62
            with share('spin'): tube(OAK, [(.2 * math.sin(math.radians(a)) * 1.02, .2 * math.cos(math.radians(a)) - .02, .45), (.255 * math.sin(math.radians(a)), .24 * math.cos(math.radians(a)), .7)], [.009, .009], 6, caps=False)
        R = [(.27 * math.sin(math.radians(a)) * (1.0 if abs(a) < 95 else 1), .25 * math.cos(math.radians(a)), .7 + (.03 if abs(a) < 70 else 0)) for a in range(-110, 111, 20)]
        tube(OAK, R, [.028] + [.022] * (len(R) - 2) + [.028], 7, flat=.8)
        with at(0, .02, .72): surf(OAK, lambda u, v: (.27 * math.sin((u - .5) * 2.3), .25 * math.cos((u - .5) * 2.3) + .04 * v, .02 + v * (.13 - .05 * (2 * u - 1) ** 2)), 8, 2, .6, .15, flip=True); surf(OAK, lambda u, v: (.29 * math.sin((u - .5) * 2.3), .27 * math.cos((u - .5) * 2.3) + .04 * v, .02 + v * (.13 - .05 * (2 * u - 1) ** 2)), 8, 2, .6, .15)
        for s in (-1, 1):
            with share('af'), at(s=(s, 1, 1)): tube(OAK, [(.215, -.12, .45), (.25, -.08, .69)], .014, 6, caps=False)

@asset('clock_wall', 'wall clock bank school law', 'Schoolhouse regulator. Hangs: origin at the back, mid height; node pendulum swings about its top.', floor=False, dust=.6)
def _():
    n = 8; cz = .12; R = .2
    with at(0, 0, cz, 90):
        P = [(R * math.cos(math.radians(22.5 + 45 * i)), R * math.sin(math.radians(22.5 + 45 * i))) for i in range(8)]; extrude(WALNUT, P, .09, 'z', (0, 0, .045), crease=10)
        lathe(WALNUT, [(R * .9, .09), (R * .88, .105), (R * .8, .108), (R * .76, .097)], segs=24, gv=False); lathe(BRASS, [(R * .78, .096), (R * .76, .112), (R * .71, .106), (R * .70, .096)], segs=24, gv=False); disc(plain('e9e0c6'), R * .72, (0, 0, .0965), 24, paint=[clockface(True, 'Meridian')])
    with at(0, -.0975, cz): clock_hands((0, 0, 0), R * .66)
    box(WALNUT, (.17, .1, .24), (0, -.05, -.32), b=.005, skip='kf'); panel(WALNUT, .17, .24, [(0, 0), (.022, 0), (.026, .02)], (0, -.1, -.32), frame=.022, fill=False); quad(BLACK, .13, .2, (0, -.04, -.30)); extrude(WALNUT, [(-.085, 0), (.085, 0), (.04, -.05), (-.04, -.05)], .09, 'y', (0, -.05, -.32))
    with node('pendulum', (0, -.06, .02)): box(BRASS, (.006, .003, .22), (0, -.06, -.2), b=0); cyl(BRASS, .032, .008, (0, -.055, -.22), 14, rot=(90, 0, 0), b=.003)
    quad(GLASS, .13, .2, (0, -.085, -.30))
    for s in (-1, 1):
        with share('ear'), at(s=(s, 1, 1)): extrude(WALNUT, [(.085, 0), (.13, 0), (.12, -.05), (.085, -.1)], .03, 'y', (0, -.05, -.08))
