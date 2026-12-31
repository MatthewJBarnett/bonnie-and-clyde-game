"""Things the law puts in the world: telephone terminal box, road barrier, nail board. Goes into the props area; built with the props library.
python3 assets-src/props/export.py ../law/build [names...] [--look]"""
import os, sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'props'))
from plib import *

STEEL = M('metal', color=(.36, .36, .35), tarnish=.6); BRASS = M('metal', color=(.52, .36, .13), tarnish=.45, tcolor=(.10, .075, .035), rough=.3)

def phone_box(name='law_phone_box'):
    """Middle of the back on the origin, front to -Y. A cable terminal on the outside of a building: cast case, hinged lid, conduit down, lead cable up."""
    a = Asset(name, 1024, 71); a.target = 24000; A = Art(512, 300); c = (206, 200, 178)
    A.text('SOUTHWEST PLAINS', 256, 70, 34, 'sans', c, w=430); A.text('TELEPHONE CO.', 256, 130, 40, 'sans', c, w=400); A.text('CABLE TERMINAL', 256, 212, 26, 'gothic', c, w=300)
    p = M('paint', color=(.055, .075, .06), wear=.5, rough=.5, img=A.bpy('terminal')); lead = M('metal', color=(.20, .20, .21), tarnish=.8, rough=.65); wood = M('wood', color=(.20, .13, .08), grey=.6); iron = M('metal', color=(.18, .17, .16), tarnish=.9, rough=.7)
    a.plank(.56, .36, .03, wood, loc=(0, -.015, 0), rot=(pi / 2, pi / 2, 0), n=3)
    a.box((.27, .11, .38), (0, -.085, 0), mat=p, b=.012)                                   # case
    a.box((.29, .022, .40), (0, -.150, .002), mat=p, b=.008, src=planar(-.12, .02, .12, .16))  # lid
    a.box((.32, .15, .016), (0, -.10, .212), rot=(.10, 0, 0), mat=p, b=.005)               # drip hood
    for z in (-.12, .13): a.cyl((-.150, -.146, z - .035), (-.150, -.146, z + .035), .009, iron, seg=12); a.box((.045, .008, .055), (-.128, -.164, z), mat=iron, b=.002)
    a.cyl((.10, -.160, .0), (.10, -.172, .0), .017, BRASS, seg=14); a.box((.006, .004, .016), (.10, -.173, .0), mat=iron)   # lock
    a.tube([(.10, -.176, -.075), (.082, -.178, -.055), (.082, -.178, -.03), (.10, -.176, -.018), (.118, -.178, -.03), (.118, -.178, -.055), (.10, -.176, -.075)], .0045, STEEL, 6); a.box((.046, .018, .044), (.10, -.178, -.095), mat=BRASS, b=.005)
    for x in (-.115, .115):
        for z in (-.17, .175): a.bolt((x, -.160, z), (0, -1, 0), .0075, STEEL)
    for x in (-.15, .15):
        for z in (-.22, .22): a.bolt((x, -.030, z), (0, -1, 0), .009, iron)
    a.lathe([(.030, 0), (.034, .006), (.034, .03), (.026, .036)], 14, iron, loc=(-.05, -.085, .19)); a.tube([(-.05, -.085, .22), (-.052, -.082, .34), (-.045, -.05, .47), (-.045, -.03, .62), (-.05, -.03, .95), (-.04, -.03, 1.25)], .015, lead, 10)
    for z in (.66, 1.05): a.box((.075, .006, .022), (-.047, -.047, z), mat=iron, b=.002); [a.bolt((-.047 + s * .029, -.050, z), (0, -1, 0), .005, STEEL) for s in (-1, 1)]
    a.lathe([(.026, -.036), (.034, -.03), (.034, -.006), (.03, 0)], 14, iron, loc=(.05, -.085, -.19)); a.cyl((.05, -.085, -.22), (.05, -.085, -.62), .017, iron, seg=14); a.tube([(.05, -.085, -.60), (.05, -.082, -.70), (.05, -.045, -.76), (.052, -.03, -.86), (.05, -.03, -1.20)], .017, iron, 12)
    for i in range(4):   # bridle wires that leave the side through porcelain
        z = .10 - i * .055; a.lathe([(.0095, 0), (.0115, .006), (.0095, .016), (.005, .017)], 10, M('plain', color=(.62, .60, .54), rough=.15), loc=(.135, -.085, z), rot=(0, pi / 2, 0)); a.tube([(.148, -.085, z), (.175, -.080 + i * .004, z - .012), (.19, -.05, z + .03), (.196 + i * .006, -.012, z + .12), (.20 + i * .006, -.010, .42 + i * .03), (.20 + i * .006, -.010, .98)], .0032, M('cloth', color=(.035, .03, .026)), 6)
    a.finish('law telephone wall', 'cable terminal on a backboard, hinged lid with padlock', col=[], floor=False, views=((-.6, -1.5, .35), (.9, -1.2, .1)))

def barrier(name='law_barrier'):
    """3 m sawhorse barrier across X, sign to -Y, stands on the origin. Built in an hour by county road men."""
    a = Asset(name, 2048, 72); a.target = 60000; r = a.r; red = (150, 26, 18)
    B = Art(2048, 200, (214, 206, 186)); 
    for i in range(-1, 12): B.d.polygon([(i * 200, 200), (i * 200 + 100, 200), (i * 200 + 200, 0), (i * 200 + 100, 0)], fill=red)
    S = Art(1024, 420, (222, 214, 192)); S.text('STOP', 512, 150, 170, 'gothic', red, w=640); S.text('STATE POLICE', 512, 330, 66, 'gothic', (24, 24, 26), w=800)
    board = M('paint', color=(.66, .62, .52), wear=.55, rough=.7, img=B.bpy('stripes')); sign = M('paint', color=(.70, .66, .56), wear=.4, rough=.65, img=S.bpy('stop')); raw = M('wood', color=(.36, .25, .15), grey=.5); iron = M('metal', color=(.16, .15, .14), tarnish=.9, rough=.7)
    for z, y in ((.92, -.045), (.52, -.115)): a.plank(3.0, .20, .028, board, loc=(r.uniform(-.02, .02), y, z), rot=(pi / 2 - .15, r.uniform(-.006, .006), 0), n=8, src=planar(-1.5, z - .1, 1.5, z + .1))
    a.beam((-1.42, 0, 1.0), (1.42, 0, 1.0), .09, .045, raw, n=6)                          # ridge
    for x in (-1.15, 1.15):
        for s in (-1, 1): a.beam((x + s * .015, s * .015, 1.04), (x + s * .05, s * .30, 0), .09, .035, raw, roll=pi / 2, n=5)
        a.beam((x, -.20, .36), (x, .20, .36), .07, .022, raw, roll=pi / 2); a.beam((x + .03, .05, .92), (x - .32 * (1 if x > 0 else -1), .0, .985), .05, .02, raw)
        for z, y in ((.92, -.068), (.52, -.136)): [a.bolt((x + q * .03, y, z + q * .045), (0, -1, 0), .009, iron) for q in (-1, 1)]
        a.box((.26, .16, .085), (x, .02, .05), rot=(0, 0, r.uniform(-.2, .2)), mat=M('cloth', color=(.34, .28, .18)), b=.03) if x < 0 else a.blob((.40, .24, .15), M('cloth', color=(.36, .30, .20)), (x, .03, .078), (0, 0, .2), flat=.8)
    a.prism([(-.46, -.19), (.46, -.19), (.46, .19), (-.46, .19)], .016, sign, (0, -.145, .73), (-.15, 0, .012), src=planar(-.46, .54, .46, .92))
    for x in (-.40, .40):
        for z in (.60, .86): a.bolt((x, -.160 + (z - .73) * .15, z), (0, -1, 0), .010, iron)
    a.tube([(1.28, -.06, 1.02), (1.30, -.09, 1.05), (1.30, -.12, 1.03), (1.30, -.125, .985)], .005, iron, 8)   # lantern hook
    # red kerosene lantern, hanging at the end the light sits on
    a.push((1.30, -.14, .70)); g = a.solid('signal_red', (.45, .015, .01), .1, emit=(1, .12, .04, 3)); a.lathe([(.062, 0), (.066, .006), (.066, .05), (.045, .066), (.03, .075)], 20, STEEL, cap=(True, False)); a.lathe([(.034, .075), (.058, .11), (.060, .14), (.046, .185), (.034, .20)], 20, g, cap=(False, False))
    a.lathe([(.036, .198), (.042, .205), (.040, .235), (.028, .25), (.03, .262), (0, .27)], 18, STEEL, cap=(False, False)); 
    for s in (-1, 1): a.tube([(s * .060, 0, .02), (s * .078, 0, .06), (s * .078, 0, .19), (s * .04, 0, .235)], .006, STEEL, 8)
    a.tube([(-.076, 0, .19), (-.06, 0, .27), (0, 0, .315), (.06, 0, .27), (.076, 0, .19)], .0028, iron, 6); a.pop()
    a.finish('law road barrier breakable', 'sawhorse barrier, STOP board, sandbags on the feet, red lantern', col=[((3.0, .6, 1.05), (0, 0, .52))], views=((-.5, -1.5, .3), (.9, -.7, .5)))

def nail_board(name='law_nail_board'):
    """2.8 m of plank along X with nails through it, points up, a rope to pull it across."""
    a = Asset(name, 1024, 73); a.target = 40000; r = a.r; w = M('wood', color=(.30, .20, .12), grey=.55, crack=1.); nail = M('metal', color=(.34, .33, .32), tarnish=.55, rough=.45); rope = M('cloth', color=(.42, .34, .22))
    for i, y in enumerate((-.085, .085)): a.plank(1.42, .16, .028, w, loc=(-.69, y, .016), rot=(0, 0, r.uniform(-.006, .006)), n=5); a.plank(1.40, .16, .028, w, loc=(.70, y, .016), rot=(0, 0, r.uniform(-.006, .006)), n=5)
    for x in (-1.25, -.02, 1.24): a.plank(.36, .09, .022, w, loc=(x, 0, .041), rot=(0, 0, pi / 2 + r.uniform(-.03, .03)))
    for i in range(46):
        x = -1.33 + (i + .5) * 2.66 / 46 + r.uniform(-.012, .012); y = (-.105, .02, .11, -.045)[i % 4] + r.uniform(-.015, .015); t = (x + r.uniform(-.012, .012), y + r.uniform(-.012, .012), .105 + r.uniform(-.008, .006))
        if min(abs(x - q) for q in (-1.25, -.02, 1.24)) < .05: continue
        a.cyl((x, y, .006), t, .0030, nail, seg=8, cap=(False, False)); b = V(t); d = (b - V((x, y, .006))).normalized(); a.cyl(tuple(b), tuple(b + d * .010), .0030, nail, r1=.0002, seg=8, cap=(False, False))
    a.tube([(1.37, .0, .034), (1.43, .01, .05), (1.50, .04, .018), (1.62, .10, .010), (1.78, .07, .010), (1.92, .16, .010), (1.86, .28, .010), (1.70, .26, .012), (1.72, .15, .024), (1.95, .06, .011), (2.12, .12, .010)], .008, rope, 8); a.blob((.05, .05, .045), rope, (1.38, 0, .05), e=.9)
    a.finish('law road nails', 'two layers of plank, forty nails, a pull rope', col=[], views=((-.5, -1.3, .8), (.7, -.5, .35)))

run(dict(law_phone_box=phone_box, law_barrier=barrier, law_nail_board=nail_board))
