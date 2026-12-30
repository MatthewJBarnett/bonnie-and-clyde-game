"""Commercial vehicles. tools/blender.sh assets-src/vehicles/trucks.py <name|all> [final]
Without 'final' only a quick contact sheet is rendered (shots/blender/<name>_draft.png)."""
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from trucks_lib import *

def duals(r=.42, w=.155, rim=.27, dish=.02, off=.095, st='wheel', nh=6, nt=30):
    def f(h):
        x, y, z = h; tyre((x + off, y, z), r, w, rim, n=28, nt=nt); PARTS[-1].dup(M.Translation((-2 * off, 0, 0))); wheel_disc((x + off, y, z), r, w, rim, -.045, st, nh, 'iron', cap=.075, lugs=8, back=False)
        lathe([(0, -off - w * .5), (rim * .95, -off - w * .5), (rim * .95, -off + w * .2), (.10, -off + w * .2), (.10, off - .02), (0, off - .02)], h, 'x', 20, 'iron')
    return f
def single(r=.42, w=.15, rim=.27, dish=.035, st='wheel', nh=6, nt=30, cap=.055):
    def f(h): tyre(h, r, w, rim, nt=nt); wheel_disc(h, r, w, rim, dish, st, nh, cap=cap)
    return f

def truck(rad=None, hd=None, wheels=True, colors=None, fender_st='enamel', y1=2.75, lampst='nickel', cabrear=.24, doors=True, W=.70, cabtop=1.92, ry=1.73, louv=18, tr=.76, front=None, rear=None, axle=.36, ex=True, xo=.93, tank=True, bump='enamel', roofst=None, engine=True, tf=.74, body=None):
    """AA-class chassis, front sheet metal and closed cab. Returns the cab body."""
    fy, wr = -1.72, .42; zt = .70; spec('wheel', **{**SPEC['enamel'], 'col': colors or (.16, .02, .012), 'dust': .75, 'edge': (.10, .05, .03), 'rust': .12})
    chassis(-2.10, y1, zt, fy, ry, wr, tf, tr, w=axle, ex=(-.42, min(y1 - .1, ry + .75)) if ex else None, engine=(-1.36, .98, .56) if engine else None)
    if wheels: wheels4(fy, ry, tf, tr, wr, front or single(), rear or duals())
    R = dict(y=-1.80, w=.285, z0=.70, z1=1.255, n=4.2, st='nickel', bars=0, badge='brass'); R.update(rad or {}); radiator(**R); yr = R['y'] + R.get('depth', .10)
    hood(yr - .004, -1.02, (R['w'] - .004, R['z0'] + .06, R['z1'] - .004), (.52, .76, 1.335), R['n'], 3.6, louv, **(hd or {}))
    cowl(-1.017, -.70, (.522, .76, 1.337), W - .04, 1.36, .66)
    b = Body(-.72, cabrear, curve([(-.72, W - .04), (-.35, W), (1, W)]), .60, 1.36, cabtop, tum=.045, low=.02, r=.13, crown=.045, rf=.04, rr=.12, rake=.045, ny=.17) if body is None else body
    # inner splash aprons and the front crossbar with lamps
    sweep([(.31, -1.98, .66), (.33, -1.6, .72), (.44, -1.05, .72), (.50, -.72, .66)], [(-.004, -.10), (.004, -.10), (.004, .12), (-.004, .12)], fender_st, up=(0, 0, 1)).mir()
    fender(fender_st, [(-2.285, .44), (-2.255, .62), (-2.13, .82), (-1.93, .945), (-1.70, .985), (-1.47, .945), (-1.25, .82), (-1.06, .64), (-.88, .50), (-.70, .445)], lambda t: lerp(.50, .37, min(1, t * 4)) if t < .55 else lerp(.37, .56, min(1, (t - .55) * 2.5)), lambda t: lerp(xo - .12, xo, min(1, t * 4)) ** 1., crown=.075, lip=.045, lipi=.02)
    rod([(-.62, -1.86, .90), (-.42, -1.865, .945), (.42, -1.865, .945), (.62, -1.86, .90)], .013, fender_st, 7); headlamp(.44, -1.93, 1.055, .108, lampst, 1.15, post=(.44, -1.865, .945))
    bumper(-2.36, .55, .80, bump, .085, .05)
    # running boards
    with at(uv=.8):
        box((.56 + xo) / 2, lerp(-.70, cabrear + .06, .5), .435, xo - .56, cabrear + .78, .022, fender_st, .008).mir(); box((.58 + xo) / 2, lerp(-.70, cabrear + .06, .5), .450, xo - .60, cabrear + .72, .010, 'mat', .003).mir(); rod([(xo, -.70, .437), (xo, cabrear + .06, .437)], .012, 'steel', 6).mir()
        sweep([(.545, -.75, .53), (.545, cabrear + .04, .53)], [(-.004, -.09), (.004, -.09), (.004, .10), (-.004, .10)], fender_st, up=(0, 0, 1)).mir()
        for y in (-.5, cabrear - .1): bar((.35, y, .58), (xo - .05, y, .42), .05, .02, 'chassis').mir()
    return b
def cab(b, top='topcloth', win=(-.605, -.005, 1.40, 1.76), door=(-.655, .045, .63, 1.80), seat='leather', rearwin=(.30, 1.44, 1.72), visor=True, sh=None, zs=1.02):
    """Openings, doors, glass, trim and interior for a closed truck cab."""
    sh = sh or b.shell('paint', 'liner'); X = b.x(-.70, 1.6) - .075; zt = b.zt(b.y0 + .1) - .105
    cut(sh, side_windows(b, [win[:2]], win[2], win[3]) + [prism('y', rr(-X, X, 1.405, zt, .03), -1.2, b.y0 + .22, 'rubber')] + ([prism('y', rr(-rearwin[0], rearwin[0], rearwin[1], rearwin[2], .05), b.y1 - .1, b.y1 + .2, 'rubber')] if rearwin else []))
    make_door(b, sh, *door, win=win)
    with at(node='glass_front'): patch(lambda u, v: (lerp(-X - .01, X + .01, u), b.sy(b.y0, lerp(1.395, zt + .01, v)) + .015, lerp(1.395, zt + .01, v)), 'glass', 1, 1, (0, 0, 1.5))
    if rearwin:
        with at(node='glass_rear'): flatsign('glass', (0, b.y1 - .012, (rearwin[1] + rearwin[2]) / 2), rearwin[0] * 2 + .02, rearwin[2] - rearwin[1] + .02, 'y')
    with at(lod=1): # wiper, drip rail, belt moulding, mirror, cowl lights
        rod([(-.1, b.sy(b.y0, zt) - .004, zt - .005), (-.18, b.sy(b.y0, 1.5) - .012, 1.5)], .005, 'steel', 4); box(-.1, b.y0 + .01, zt + .025, .05, .03, .03, 'iron', .008)
        y = -.70; rod([(b.x(y, 1.5), y, 1.55), (b.x(y, 1.5) + .10, y - .07, 1.62), (b.x(y, 1.5) + .17, y - .06, 1.60)], .007, 'enamel', 5); lathe([(0, -.012), (.05, -.008), (.058, 0), (.052, .004), (0, .004)], (b.x(y, 1.5) + .19, y - .045, 1.60), (.15, 1, 0), 14, 'nickel')
    for y0, y1, nd in ((door[0] + .01, door[1] - .01, 'door_fl'), (door[1] + .012, b.y1 - b.rr * .6, 'body')):
        with at(node=nd): rod(b.line(y0, y1, b.belt, .002, 6), .010, 'paint', 6).mir()
    rod(b.line(b.y0 + .03, b.y1 - .05, b.zt(0) - .075, .006, 6), .008, 'paint', 5).mir()
    if visor: grid([[(x, y, z - .02 * (x / .7) ** 2) for x in [lerp(-b.x(-.6, 1.7), b.x(-.6, 1.7), i / 10) for i in range(11)]] for y, z in ((b.y0 + .055, b.zt(0) - .055), (b.y0 - .02, b.zt(0) - .075), (b.y0 - .15, b.zt(0) - .135))], 'enamel', ref=(0, 0, 1.2), thick=.008)
    if top: # fabric roof insert
        ys = [lerp(b.y0 + .14, b.y1 - .14, i / 6) for i in range(7)]; grid([[(k * .47, y, b.roof(k * .47, y) + .004) for k in [i / 6 - 1 for i in range(13)]] for y in ys], top, ref=(0, 0, 1), thick=0)
        q = [(-.47, ys[0]), (.47, ys[0]), (.47, ys[-1]), (-.47, ys[-1])]; rod([(x, y, b.roof(x, y) + .005) for (x0, y0), (x1, y1) in zip(q, q[1:] + q[:1]) for x, y in [(lerp(x0, x1, i / 6), lerp(y0, y1, i / 6)) for i in range(6)]], .008, 'nickel', 5, closed=True)
    box(0, (b.y0 + b.y1) / 2, .665, .62 * 2, b.y1 - b.y0 - .06, .02, 'mat', 0); cabin(b, b.W(0) - .05, b.y1 - .40, zs, .685, b.y0 + .05, 1.34, seat=seat, two=True, gap=.35)
    return sh

def bed_wood(y0, y1, z, W=1.0, n=9, st='wood_bed'):
    """Plank deck on cross sills."""
    w = 2 * W / n
    for i in range(n): box(-W + w * (i + .5), (y0 + y1) / 2, z, w - .008, y1 - y0, .035, st, .005).xf(M.Translation((0, 0, (i * 7 % 3) * .002)))
    with at(uv=.8):
        for i in range(6): box(0, lerp(y0 + .12, y1 - .12, i / 5), z - .06, W * 1.94, .075, .085, 'wood_x', .008)
        bar((.36, y0, z - .145), (.36, y1, z - .145), .075, .09, 'wood_oil', .008).mir()
    for s in (1, -1): box(s * (W + .012), (y0 + y1) / 2, z - .01, .024, y1 - y0 + .02, .09, 'enamel', .005)
    box(0, y1 + .012, z - .01, 2 * W, .024, .09, 'enamel', .005); box(0, y0 - .012, z - .01, 2 * W, .024, .09, 'enamel', .005)

def truck_flatbed():
    b = truck(colors=(.13, .018, .012), y1=2.70); cab(b); z = .93; y0, y1, W = .36, 2.74, 1.0; bed_wood(y0, y1, z, W)
    # stake sides: ash uprights in iron pockets with bolted slats
    def stake(x, y, ax): 
        box(x, y, z + .36, .035 if ax else .06, .06 if ax else .035, .80, 'wood_z', .006); k = .024 if ax else 0; box(x + (math.copysign(k, x) if ax else 0), y + (0 if ax else math.copysign(.024, y - 1.5)), z - .01, .012 if ax else .08, .08 if ax else .012, .07, 'iron', .003)
    for s in (1, -1):
        for i in range(4): stake(s * (W - .005), lerp(y0 + .12, y1 - .12, i / 3), 1)
        for k in range(4): box(s * (W - .034), (y0 + y1) / 2, z + .13 + k * .19, .022, y1 - y0 - .06, .115, 'wood_bed', .005).xf(M.Translation((0, 0, .5)) @ M.Rotation((k * 5 % 3 - 1) * .004, 4, 'X') @ M.Translation((0, 0, -.5)))
        rivets([(s * (W + .0135), lerp(y0 + .12, y1 - .12, i / 3), z + .13 + k * .19) for i in range(4) for k in range(4)], (s, 0, 0), 'iron', .011)
    for x in (-.62, 0, .62): stake(x, y0 + .02, 0)
    for k in range(4): box(0, y0 + .048, z + .13 + k * .19, 1.90, .022, .115, 'wood_x', .005)
    with at(node='trunk'): # rear gate, hinged at deck level
        for x in (-.62, 0, .62): stake(x, y1 - .02, 0)
        for k in range(4): box(0, y1 - .048, z + .13 + k * .19, 1.90, .022, .115, 'wood_x', .005)
    PIV['trunk'] = V((0, y1, z + .02))
    # load: hay bales, feed sacks, milk can, spare, rope
    for x, y, r, zz in ((-.46, .92, 0, 0), (.44, 1.0, .06, 0), (-.40, .95, -.05, .37)):
        p = box(0, 0, 0, .94, .46, .36, 'hay', .035, 2); p.xf(M.Translation((x, y, z + .20 + zz)) @ M.Rotation(r, 4, 'Z'))
        for o in (-.22, .22): rod([(o, -.235, -.18), (o, -.235, .18), (o, .235, .18), (o, .235, -.18)], .005, 'rope', 4, closed=True).xf(M.Translation((x, y, z + .20 + zz)) @ M.Rotation(r, 4, 'Z'))
    for i, (x, y, r, zz) in enumerate(((.5, 1.70, .2, 0), (.42, 2.12, -.3, 0), (.50, 1.90, .5, .17))): sack(x, y, z + .10 + zz, r)
    lathe([(0, 0), (.15, 0), (.155, .02), (.155, .33), (.145, .37), (.085, .43), (.08, .50), (.10, .52), (.10, .54), (.075, .555), (0, .565)], (-.62, 2.32, z + .02), 'z', 16, 'galv'); rod([(-.775, 2.32, z + .36), (-.80, 2.32, z + .33), (-.80, 2.32, z + .25), (-.775, 2.32, z + .22)], .010, 'galv', 5).dup(M.Translation((-.62, 2.32, 0)) @ M.Rotation(pi, 4, 'Z') @ M.Translation((.62, -2.32, 0)))
    taillamp(.62, 2.72, .72, both=True); box(.62, 2.70, .76, .03, .03, .10, 'chassis', .003).mir(); plate(.36, 2.735, .72); plate_image('F 48-162')
    picture('decal:farm', 512, 256, lambda d, F, w, h, K: (text(d, F, 'J. W. TULLOS', 256, 70, 58, (226, 208, 160, 255), 'serif', shadow=((40, 14, 8, 255), 3), arc=10), text(d, F, 'FEED  &  HAULING', 256, 140, 34, (226, 208, 160, 255)), text(d, F, 'Rural Route 2', 256, 194, 32, (226, 208, 160, 255), 'serif', False, True)), wear=.30)
    for s, n in ((1, 'door_fl'), (-1, 'door_fr')):
        with at(node=n): b.panel(-.56, -.05, .93, 1.185, 'decal:farm', side=s)
    return dict(paint=(.055, .085, .06), tags=['truck', 'farm'], note='Stake bed with hay, feed sacks and a milk can. trunk = rear gate, hinged at the deck.', views=VIEWS)
def sack(x, y, z, r, L=.66, W=.40, H=.19, st='burlap'):
    rows = []
    for i in range(9):
        t = i / 8 * 2 - 1; k = max(.02, 1 - abs(t) ** 3.4); g = (1 - abs(t) ** 5 * .35); rows.append([((math.cos(a) * W / 2 * g * abs(math.cos(a)) ** -.25 if abs(math.cos(a)) > .01 else 0) + .008 * math.sin(a * 3 + i), t * L / 2 + .012 * math.cos(a * 2), math.sin(a) * H / 2 * k * (1 + .08 * math.sin(i * 1.7 + a))) for a in [2 * pi * j / 14 for j in range(14)]])
    return grid(rows, st, wrap=True, cap=True).xf(M.Translation((x, y, z)) @ M.Rotation(r, 4, 'Z'))

if __name__ == '__main__':
    import trucks2
    from trucks2 import ALL
    ALL = {'truck_flatbed': truck_flatbed, **ALL}; a = sys.argv[1:]; fin = 'final' in a; names = [n for n in a if n in ALL] or list(ALL)
    for n in names:
        reset((.1, .1, .1)); import inspect
        d = ALL[n](); TM.PAINT[0] = d['paint']
        for m in bpy.data.materials:
            if m.name.startswith('st_paint'):
                for q in m.node_tree.nodes:
                    if q.type == 'MIX' and tuple(round(v, 4) for v in q.inputs[7].default_value[:3]) == (.1, .1, .1): q.inputs[7].default_value = (*d['paint'], 1)
        finish(n, d['paint'], fin, d.get('views'), d.get('size', 2048), d.get('note', ''), d.get('tags', ()), zoom=d.get('zoom', ()))
