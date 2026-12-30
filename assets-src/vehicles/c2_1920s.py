"""The 1920s cars. tools/blender.sh assets-src/vehicles/c2_1920s.py <name|all> [draft|final] [shot,shot...]
Built on the shared car library (carlib, cars_parts, cars_mat). This file adds what the older cars need: a coupe's rear deck and an outside sun visor.
Same frame as carlib: X = left, Y = rearward from the middle of the wheelbase, Z = up, metres."""
import sys, os
import bpy  # first: it provides mathutils
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from cars_parts import *
import cars_specs, cars

# ---- parts the library does not have ----
class Deck:
    """Rounded rear deck of a coupe. Skin coordinates: u = distance across from the centre, over the rounded shoulder and down the side; v = distance back along the centre line."""
    def __init__(d, c, line, half, r=.055, base=.66, n=2.):
        L = spline(line, 400); d.v = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(L, axis=0), axis=1))]); d.L = L; d.half = curve(half); d.r = r; d.base = base; d.V = d.v[-1]
        T = unit(np.gradient(L, axis=0)); d.N = np.stack([-T[:, 1], T[:, 0]], 1); d.N *= np.sign(d.N[0, 1]); d.crown = .018
    def at(d, v): return np.stack([np.interp(v, d.v, d.L[:, k]) for k in (0, 1)], -1), unit(np.stack([np.interp(v, d.v, d.N[:, k]) for k in (0, 1)], -1))
    def w(d, v): return d.half(d.at(v)[0][..., 0])
    def edge(d, v): return d.w(v) - d.r + d.r * PI / 2
    def __call__(d, u, v):
        u, v = np.broadcast_arrays(A(u, float), A(v, float)); (p, n), w = d.at(v), d.w(v); a = np.abs(u); f = w - d.r; t = np.clip((a - f) / d.r, 0, PI / 2); x = np.where(a < f, a, f + d.r * np.sin(t)); drop = np.where(a < f, 0, d.r * (1 - np.cos(t))) + d.crown * (np.minimum(a, f) / f) ** 2; q = p - n * drop[..., None]
        return np.stack([np.sign(u) * x, q[..., 0], q[..., 1]], -1)

def rear_deck(c):
    """Deck, side panels, lid with hinges and handle, and the tail pan."""
    m, sp = c.m, c.sp; q = sp['deck']; d = Deck(c, q['line'], q['half'], q.get('r', .055), q.get('base', .66)); m.sym = False; m.at('body'); vs = np.linspace(0, d.V, 70); E = d.edge(vs); out = (0, 1.2, .3); v0, v1, wl, r = q['lid']; g = .0024
    lid = rpoly([(-wl, v0, r), (wl, v0, r), (wl, v1, r), (-wl, v1, r)], 8); skin = [(-e, v) for e, v in zip(E, vs)] + [(e, v) for e, v in zip(E[::-1], vs[::-1])]
    m.panel(d, skin, [offset(lid, g)], .03, 'paint', out=out, edge=.024, flange=.022, fst='paint_in', thick=.0014, tst='paint_in')
    P, N = m.eval(d, offset(lid, -.014), out); m.sweep(np.vstack([P - N * .024, (P - N * .024)[:1]]), [(-.016, -.004), (.016, -.004), (.016, .004), (-.016, .004)], 'paint_in', up=np.vstack([N, N[:1]]), closed=True)
    m.at('trunk', d(0., v0)); m.panel(d, lid, [], .03, 'paint', out=out, edge=.02, flange=.020, fst='paint_in', thick=.0014, tst='paint_in'); i = offset(lid, -.05); m.panel(d, i, [], .05, 'paint_in', out=out, inward=True, back=-.020, edge=.04)
    for x in (-wl * .62, wl * .62): # strap hinges
        P, N = m.eval(d, [(x, v0 + .012), (x, v0 + .05)], out); m.sweep(np.vstack([P + N * .004, P[-1:] + N[-1:] * .001 + (P[1] - P[0]) * .15]), [(-.016, -.003), (.016, -.003), (.014, .002), (-.014, .002)], 'paint', up=(0, .2, 1), caps=True); o = P[0] + N[0] * .005 - (P[1] - P[0]) * .36; m.lathe([(0, -.024), (.0055, -.024), (.0065, -.021), (.0065, .021), (.0055, .024), (0, .024)], o, LEFT, 'paint', k=16)
        m.at('body'); P, N = m.eval(d, [(x, v0 - .040), (x, v0 - .008)], out); m.sweep(P + N * .003, [(-.016, -.003), (.016, -.003), (.014, .002), (-.014, .002)], 'paint', up=(0, .2, 1), caps=True); m.at('trunk')
    P, N = m.eval(d, [(0, v1 - .055)], out); o, n = P[0], N[0]; st = sp['bright']; M = aim(n); m.lathe([(.022, 0), (.022, .003), (.017, .007), (.009, .010), (.008, .024), (0, .025)], o, M, st, k=32); t = np.linspace(-1, 1, 21); m.tube(o + n * (.026 + .004 * (1 - t ** 2))[:, None] + X_ * (.048 * t)[:, None], .0075, st, k=14, scale=np.interp(np.abs(t), [0, .3, .85, 1], [1.25, .95, .85, .35]))
    # sides: from the rounded shoulder straight down to the sill
    m.at('body'); m.sym = True; k = np.linspace(0, 1, 16); S = d(E, vs); zb = np.minimum(S[:, 2] - .001, q.get('base', .66)); B = np.stack([S[:, 0] - .010 * (S[:, 2] > zb + .05), S[:, 1], zb], 1); h = k[None, :, None]; G = S[:, None] * (1 - h) + B[:, None] * h; G[..., 0] += .012 * np.sin(h[..., 0] * PI) * np.clip((S[:, 2] - zb) / .3, 0, 1)[:, None]; keep = S[:, 2] > q.get('base', .66) + .004; m.grid(G[keep], 'paint', out=(0, 1.3, .85), thick=.0014, back='paint_in')
    y0, y1 = d.L[0, 0], float(S[keep][-1, 1]); ys = np.linspace(y0, y1, 24); X = d.half(ys) - .012; m.sym = False; z = q.get('base', .66); m.grid(np.stack([np.stack([X * s, ys, X * 0 + z + .003], 1) for s in np.linspace(-1, 1, 9)], 1), 'floor', out=(0, 1.3, 2), thick=.003, back='chassis')
    # moulding where the deck meets the cabin
    v = q.get('join')
    if v: u = np.linspace(-float(d.edge(v)), float(d.edge(v)), 90); m.bead(d, np.stack([u, u * 0 + v], 1), [(-.010, 0), (-.006, .005), (0, .0065), (.006, .005), (.010, 0)], 'paint', out=out)

def sun_visor(c):
    """Fixed outside visor above the windshield, on two side brackets."""
    m, sp = c.m, c.sp; L, dr, th = sp.get('visor', (.17, .085, .010)); zt = c.ztf - .012; X0 = float(c.P(0, c.ztf)[0]) - .035; m.sym = False; m.at('body'); u, t = np.meshgrid(np.linspace(-1, 1, 41), np.linspace(0, 1, 12), indexing='ij'); Q = c.F(u * X0, np.full(u.shape, zt)); Q[..., 1] -= .006 + L * t; Q[..., 2] += .012 * (1 - u ** 2) - dr * t ** 1.35 + .004; m.grid(Q, 'topcloth', out=(0, 0, 1.2), thick=th, back='topcloth')
    e = Q[:, -1] - A([0, 0, th * .5]); m.tube(e, .0065, 'topcloth', k=12); m.sym = True
    for a, b in (((X0 - .004, 0.02), (X0 - .004, 1.)),): p = c.F(A(X0 + .012), A(zt - .16)); q = Q[-1, 7] + A([0, 0, -th]); m.tube([p, lerp(p, q, .5) + A([.004, 0, -.012]), q], .0055, sp['bright'], k=10, n=16); m.lathe([(.014, 0), (.014, .003), (.006, .007)], p, FRONT, sp['bright'], k=20)
    m.sym = False

def splash_apron(c):
    """Sheet between the lower edge of the hood and cowl and the inner edge of the front fender and running board."""
    m, sp = c.m, c.sp; G = c.fend['f'][:, 0]; i = np.nonzero(G[:, 1] > c.yf - .02)[0]; g = G[i]; b = sp['board']; y = np.linspace(c.yf + .02, c.y0 - .02, 60); on = y < g[-1, 1]; X = np.where(on, np.interp(y, g[:, 1], g[:, 0]), b['x0'] + .02); Z = np.where(on, np.interp(y, g[:, 1], g[:, 2]), b['z'] - .004); zt = np.where(y < c.hr, c.zb + .010, np.interp(y, [c.hr, c.y0], [sp['hood'].get('cowlz', c.sill + .02), c.sill]) + .010); T = np.stack([c.side(q, z).reshape(3) - A([.006, 0, 0]) for q, z in zip(y, zt)]); B = np.stack([X + .006, y, Z - .002], 1); k = Z < zt - .01; t = np.linspace(0, 1, 18)[None, :, None]; P = T[k][:, None] * (1 - t) + B[k][:, None] * t; h = (T[k][:, 2] - B[k][:, 2])[:, None]; P[..., 0] -= .10 * h * np.sin(t[0, :, 0] * PI); m.sym = True; m.at('body'); m.grid(P, sp['fst'], out=(0, c.yf + .5, .60), thick=.0014, back='chassis')
    for a in np.linspace(.12, .88, 5): q = P[int(a * (len(P) - 1)), -2]; m.bolt(q + A([.0, 0, .003]), (.4, 0, 1), r=.006, st=sp['fst'])
    m.sym = False

def one_piece_core(c):
    """A radiator core without a seam in the middle, for grilles without bars."""
    m, I = c.m, c.I; m.sym = False; m.at('body'); w, z0, z1 = I[:, 0].max(), I[:, 1].min(), I[:, 1].max(); m.box((0, float(c.gy(0, .8)) + .074, (z0 + z1) / 2), (2 * w + .03, .010, z1 - z0 + .03), 'core', b=.001)

def doors_open(objs, sp, shot):
    """Poses parts for a picture: doors swing outward, the left half of the hood folds up, the deck lid lifts."""
    undo = []
    def turn(n, ax, a):
        if n in objs: undo.append((objs[n], objs[n].rotation_euler.copy())); objs[n].rotation_euler[ax] = a
    if shot in ('cabin', 'open'): s = 1 if sp['body']['doors'][0].get('suicide') else -1; turn('door_fl', 2, 1.15 * s); turn('door_rl', 2, 1.1 * s)
    if shot in ('engine', 'open'): turn('hood_l', 1, -1.35)
    if shot == 'open': turn('trunk', 0, .95)
    return undo
cars.openup = doors_open

# ---- the cars ----
C = cars_specs.CARS; MINE = []
def car(name, **sp): C[name] = sp; MINE.append(name)

# 1926 Chevrolet Superior two-passenger coupe: upright cabin, separate deck, disc wheels, flat windshield, nickel radiator shell, 171 cubic inch overhead-valve four
car('chevrolet_superior', wb=2.616, track=1.422, wr=.368, bright='nickel', trimst='cloth', fst='fender',
    body=dict(y0=-.12, belt=1.165, sill=.625, yc=.38, nr=5.2, rake=.0, bow=.010, fbow=.012, fcrown=.012, ra=.01, w=[(-1.40, .262), (-1.0, .322), (-.55, .415), (-.12, .572), (.25, .632), (.7, .645), (1.1, .645)],
        prof=[(.45, .925), (.625, .945), (.85, .985), (1.05, .999), (1.165, 1.), (1.4, .990), (1.76, .960)], yr=[(.5, .975), (.625, .985), (.9, 1.005), (1.165, 1.015), (1.5, 1.0), (1.76, .955)],
        ztop=[(0, 1.742), (.6, 1.762), (1.1, 1.756), (1.8, 1.742)], crown=[(-.12, 1.772), (.08, 1.815), (.40, 1.832), (.70, 1.822), (.96, 1.768)], spine=(.06, .80), nroof=2.7, insert=.24, ws=dict(z0=1.212, z1=1.655, x=.500, lean=.004, r=.016, frame='paint', wipers=(.24,)), vent=(-.30, .115, .062),
        doors=[dict(s0=.075, s1=.800, z0=.648, r=.030, win=dict(f=.055, a=.052, r=.022, t=.075, b=.036))], windows=[dict(s0=.812, s1=1.095, f=.045, a=.050, r=.022, t=.075, b=.036)], rearwin=(.290, 1.300, 1.560, .030),
        beads=[(1.166, .013, .0055, 'paint', None, None, 0.), (1.108, .0045, .0030, 'paint', None, None, 0.), (1.137, .0018, .0007, 'accent', None, None, 0.)]),
    hood=dict(front=-1.268, rear=-.545, zb=.700, cowlz=.645, crown=[(-1.42, 1.100), (-1.268, 1.106), (-.545, 1.158), (-.12, 1.196)], shoulder=[(-1.42, .930), (-.545, 1.000), (-.12, 1.070)], n=[(-1.3, 2.35), (-.55, 2.5), (-.12, 3.0)], prof=[(.5, .935), (.7, .965), (.9, .992), (1.0, 1.), (1.3, 1.)], louvres=(18, -1.120, -.680, .765, .945), latch=(-1.10, -.70), hinge='nickel'),
    grille=dict(front=-1.352, rake=.004, r=.020, low=[(0, .585), (.12, .586), (.205, .600), (.244, .655)], open=[(0, .628), (.14, .628), (.186, .645), (.200, .690), (.206, .80), (.206, .92), (.186, .985), (.11, 1.034), (0, 1.050)], shell='nickel', bars=0, hbars=0, dish=.008, trimring=.0022, badge=(0, 1.074, .019, 0), cap=-1.315, mascot='gauge'),
    fender_f=dict(spine=[(-.455, .500), (-.440, .600), (-.372, .716), (-.245, .800), (-.060, .838), (.130, .818), (.300, .742), (.455, .632), (.610, .520), (.790, .448)], xo=[(0, .800), (.15, .820), (1, .820)], xi=[(0, .56), (.2, .50), (.6, .49), (1, .55)], do=[(0, .030), (.12, .058), (.75, .060), (1, .012)], di=[(0, .02), (.2, .035), (.8, .035), (1, .004)], bc=.46, po=2.0, tips=((.10, .07, .4), (0, 0, 0))),
    fender_r=dict(spine=[(-.500, .446), (-.468, .545), (-.385, .672), (-.245, .775), (-.060, .832), (.115, .828), (.265, .772), (.385, .672), (.455, .555), (.478, .470)], xo=.820, xi=.575, do=[(0, .012), (.15, .058), (.85, .058), (1, .03)], di=.022, bc=.42, po=2.0, tips=((0, 0, 0), (.10, .07, .4))),
    valance_x=[(-1.62, .31), (-1.40, .29), (-1.268, .262), (-.545, .405), (0, .54)], valance_z=[(-1.62, .565), (-1.40, .600), (-1.268, .690), (-.545, .690), (0, .640)],
    board=dict(y0=-.545, y1=.835, z=.436, x0=.50, x1=.820, trim=1), frameside=(-.60, .86, .430, .624, None),
    lamp=dict(x=.355, y=-1.475, z=.905, r=.106, depth=1.45, bullet=7., st='enamel', bar=.775, bj=7, drop=.004, br=.0115), tail=dict(x=.500, y=1.900, z=.735, r=.036, both=False, st='enamel', arm=(.46, 1.78, .700)),
    plate_r=(.30, 1.930, .690), plate_r_to=(.30, 1.830, .640), plate_f=(0, -1.500, .665), plate_f_to=(0, -1.470, .765),
    frame=[(.34, -1.690, .500), (.345, -1.500, .548), (.355, -1.15, .562), (.40, -.50, .545), (.425, .20, .535), (.43, .80, .552), (.43, 1.15, .622), (.43, 1.50, .622), (.43, 1.800, .560)], frame_h=.105, susp='semi', springx=.445, gearbox=1.16, tank=(1.640, .575, .27, .60, .150, 'enamel'), filler=(.36, 1.640, .640, .030), exhaust=[(-.235, -.42, .47), (-.25, -.05, .385), (-.26, .3, .365), (-.27, .85, .365), (-.31, 1.12, .43), (-.33, 1.36, .50), (-.33, 1.60, .41), (-.33, 1.86, .345)], muffler=(-.26, .20, .365),
    spares=[(0, 1.985, .830, 'rear', .07)], wheel=dict(kind='disc', rim=.267, tw=.112, hub=.070, cap=.052, dish=.040, caph=.034, lugs=1, capimg=1, rimst='enamel'), blocks=58, tyretext='BRAZOS  BALLOON', tyresize='29 x 4.40', engine=dict(kind='inline', n=4, ohv=1, len=.50, zb=.625, h=.195, w=.155, radw=.38),
    cabin=dict(seats=[(.395, 'bench')], floor=.648, floor_end=.93, z=.795, w=1.02, sx=.26, back=.47, wheel=dict(o=(.300, .175, 1.140), tilt=.78, r=.208, spokes=4, lever=1), gauge=(0, 0, .125, .050, .030), dials='one', dst='garnish', shelf=(.900, 1.120, .12), domelight=.50, dz=1.055, dh=.150),
    deck=dict(line=[(.600, 1.100), (.900, 1.098), (1.10, 1.092), (1.35, 1.066), (1.58, 1.012), (1.72, .944), (1.795, .850), (1.822, .740), (1.826, .655)], half=[(.6, .634), (1.0, .632), (1.35, .618), (1.62, .588), (1.83, .556)], r=.060, base=.655, lid=(.500, 1.130, .400, .055), join=None), visor=(.165, .080, .008), extras=(rear_deck, sun_visor, splash_apron, one_piece_core),
    colors=dict(body=0x2d4a5a, fender=0x0b0b0c, accent=0xd8c9a0, wheel=0x2d4a5a, trim=0x6d6a62, liner=0x7d776b, garnish=0x33281c, engine=0x595b58, fade=.45), palette=[0x2d4a5a, 0x3d4a35, 0x5a2a22, 0x55504a, 0x1a1b1d], plate=dict(no='412-706', state='TEXAS 1932', bg=(28, 34, 52), fg=(222, 212, 184)), marks=dict(badge=['C'], font='serif', size=.62, cap=['C']),
    tags=['car', 'civilian', 'coupe', '1920s', '1926'], notes='1926 Chevrolet Superior two-passenger coupe.')

# The other cars start from the Chevrolet's running gear, stretched to their own wheelbase and wheel size.
import copy
GEAR = 'fst fender_f fender_r valance_x valance_z board frameside lamp tail plate_r plate_r_to plate_f plate_f_to frame frame_h susp springx gearbox tank filler exhaust muffler blocks bright trimst'.split()
def gear(wb, wr):
    """Chassis, fenders, boards and lamps for another wheelbase and tyre radius."""
    g = {k: copy.deepcopy(C['chevrolet_superior'][k]) for k in GEAR}; d, k = (wb - 2.616) / 2, wr / .368; Y = lambda y: float(y + np.interp(y, [-.50, .80], [-d, d])); Z = lambda z: z + (wr - .368); g.update(wb=wb, wr=wr)
    for f in ('fender_f', 'fender_r'): g[f]['spine'] = [(a * k, b * k) for a, b in g[f]['spine']]
    g['valance_x'] = [(Y(y), x) for y, x in g['valance_x']]; g['valance_z'] = [(Y(y), z * k) for y, z in g['valance_z']]; b = g['board']; b.update(y0=-wb / 2 + .763 * k, y1=wb / 2 - .473 * k, z=.436 * k); a = g['frameside']; g['frameside'] = (b['y0'] - .05, b['y1'] + .03, b['z'] - .006, a[3], None)
    g['lamp']['y'] = Y(g['lamp']['y']); t = g['tail']; t['y'] = Y(t['y']); t['arm'] = (t['arm'][0], Y(t['arm'][1]), t['arm'][2])
    for n in ('plate_r', 'plate_r_to', 'plate_f', 'plate_f_to', 'filler'): q = list(g[n]); q[1] = Y(q[1]); g[n] = tuple(q)
    g['frame'] = [(x, Y(y), Z(z)) for x, y, z in g['frame']]; g['exhaust'] = [(x, Y(y), z) for x, y, z in g['exhaust']]; g['tank'] = (Y(g['tank'][0]),) + g['tank'][1:]; return g
def like(g, **over):
    """g with changes; dictionaries are merged."""
    return cars_specs.merge(g, over)
CLOSED = (sun_visor, splash_apron)

def travel_trunk(c):
    """Fitted trunk on a folding rack behind the body."""
    m, sp = c.m, c.sp; y, z, w, dp, h = sp['trunkbox']; m.sym = False; m.at('trunk_box', (0, y, z)); m.box((0, y, z + h / 2), (w, dp, h), 'topcloth', b=.022); m.box((0, y, z + h * .70), (w + .006, dp + .006, .012), sp['bright'], b=.002)
    for x in (-w * .30, w * .30): m.sweep(spline([(x, y - dp / 2 - .004, z + .02), (x, y - dp / 2 - .004, z + h - .03), (x, y - dp / 2 + .03, z + h + .004), (x, y + dp / 2 - .03, z + h + .004), (x, y + dp / 2 + .004, z + h - .03), (x, y + dp / 2 + .004, z + .02)], 60), [(-.016, -.002), (.016, -.002), (.016, .003), (-.016, .003)], 'leather', up=(1, 0, 0) and (0, .3, 1), caps=True); m.box((x, y + dp / 2 + .008, z + h * .50), (.040, .008, .034), sp['bright'], b=.003)
    m.lathe([(.022, 0), (.022, .004), (.012, .008), (0, .009)], (0, y + dp / 2 + .003, z + h * .70), REAR, sp['bright'], k=28); [m.box((sx * (w / 2 - .012), y + sy * (dp / 2 - .012), z + sz), (.045, .045, .045), sp['bright'], b=.006) for sx in (1, -1) for sy in (1, -1) for sz in (.018, h - .018)]
    m.at('body')
    for x in (-w * .36, -w * .12, w * .12, w * .36): m.sweep([(x, y - dp / 2 - .02, z - .006), (x, y + dp / 2 + .05, z - .006)], [(-.014, -.004), (.014, -.004), (.014, .004), (-.014, .004)], 'enamel', caps=True)
    e = sp['frame'][-1]; m.sym = True; m.tube([(e[0], e[1] - .06, e[2] + .02), (e[0] * .95, y, z - .06), (w * .40, y + dp / 2 + .04, z - .014)], .012, 'enamel', k=12, n=14); m.sym = False; m.tube([(-w * .42, y + dp / 2 + .05, z - .006), (w * .42, y + dp / 2 + .05, z - .006)], .010, 'enamel', k=12)

# 1926 Essex Six coach: the cheap closed car. Two wide doors, wood wheels, radiator shutters
car('essex_coach', **like(gear(2.807, .371), track=1.422,
    body=dict(y0=-.20, belt=1.175, sill=.630, yc=.88, nr=4.8, rake=.0, bow=.010, fbow=.012, fcrown=.014, w=[(-1.50, .255), (-1.05, .330), (-.63, .410), (-.20, .578), (.20, .640), (.75, .658), (1.4, .650)], prof=[(.45, .915), (.63, .940), (.85, .984), (1.05, .999), (1.175, 1.), (1.4, .990), (1.80, .955)],
        yr=[(.5, 1.60), (.63, 1.645), (.9, 1.705), (1.175, 1.720), (1.5, 1.700), (1.79, 1.640)], ztop=[(0, 1.765), (.7, 1.790), (1.6, 1.782), (2.6, 1.760)], crown=[(-.20, 1.795), (.05, 1.845), (.55, 1.866), (1.1, 1.852), (1.66, 1.785)], spine=(.02, 1.36), nroof=2.7, insert=.22, ws=dict(z0=1.225, z1=1.675, x=.505, lean=.004, r=.016, frame='paint', wipers=(.24,)), vent=(-.40, .115, .062),
        doors=[dict(s0=.080, s1=.985, z0=.652, r=.030, win=dict(f=.055, a=.052, r=.022, t=.075, b=.036))], windows=[dict(s0=1.000, s1=1.665, f=.050, a=.060, r=.022, t=.075, b=.036)], rearwin=(.300, 1.330, 1.590, .030), beads=[(1.176, .015, .0060, 'paint', None, None, 0.), (1.112, .0050, .0032, 'paint', None, None, 0.)]),
    hood=dict(front=-1.366, rear=-.630, zb=.705, cowlz=.650, crown=[(-1.52, 1.128), (-1.366, 1.134), (-.630, 1.176), (-.20, 1.208)], shoulder=[(-1.52, .950), (-.630, 1.015), (-.20, 1.080)], n=[(-1.4, 2.6), (-.63, 2.6), (-.20, 3.0)], prof=[(.5, .935), (.7, .965), (.9, .992), (1.0, 1.), (1.3, 1.)], louvres=(20, -1.215, -.760, .775, .960), latch=(-1.20, -.78), hinge='nickel'),
    grille=dict(front=-1.450, rake=.004, r=.018, low=[(0, .590), (.12, .591), (.200, .604), (.238, .655)], open=[(0, .634), (.14, .634), (.184, .650), (.196, .695), (.202, .82), (.202, .950), (.188, 1.012), (.12, 1.060), (0, 1.076)], shell='nickel', bars=1, pitch=.0185, bar=.0066, barstyle='enamel', hbars=1, dish=.008, trimring=.0022, badge=(0, 1.104, .017, 0), cap=-1.415, mascot='gauge'),
    lamp=dict(st='enamel', r=.108), spares=[(0, 1.905, .850, 'rear', .06)], tail=dict(x=.52, y=1.840, z=.740, r=.036, both=False, st='enamel', arm=(.46, 1.760, .690)), plate_r=(.31, 1.870, .700), plate_r_to=(.31, 1.780, .640),
    wheel=dict(kind='wood', rim=.267, tw=.114, hub=.078, cap=.05, dish=.03, spokes=12, rimst='enamel'), tyretext='LONE STAR  CORD', tyresize='31 x 5.25', engine=dict(kind='inline', n=6, ohv=0, len=.60, zb=.625, h=.190, w=.150, radw=.38),
    cabin=dict(seats=[(.430, 'bucket'), (1.180, 'rear')], floor=.654, floor_end=.98, z=.800, w=1.06, w2=1.08, sx=.27, back=.47, back2=.50, wheel=dict(o=(.310, .110, 1.150), tilt=.78, r=.210, spokes=4, lever=1), gauge=(0, 0, .150, .052, .030), dials='two', dst='garnish', domelight=.80, dz=1.065, dh=.150),
    visor=(.165, .080, .008), extras=CLOSED, colors=dict(body=0x4a5238, fender=0x0b0b0c, accent=0xc8b98a, wheel=0x8a5a2a, trim=0x5d5442, liner=0x7a705c, garnish=0x3a2816, engine=0x3b4b3e, fade=.55), palette=[0x4a5238, 0x26364a, 0x4a2420, 0x4d463c, 0x17181a], plate=dict(no='268-119', state='TEXAS 1932', bg=(28, 34, 52), fg=(222, 212, 184)), marks=dict(badge=['E'], font='serif', size=.6, cap=['E']),
    tags=['car', 'civilian', 'sedan', '1920s', '1926'], notes='1926 Essex Six coach, two doors, five seats.'))

# 1928 Studebaker Commander sedan: the respectable car. Four doors, long hood, bumpers, cowl lamps
car('studebaker_commander', **like(gear(3.073, .381), track=1.435,
    body=dict(y0=-.36, belt=1.170, sill=.625, yc=1.00, nr=4.2, rake=.02, bow=.012, fbow=.016, fcrown=.016, w=[(-1.65, .258), (-1.2, .335), (-.80, .420), (-.36, .586), (.10, .655), (.75, .676), (1.5, .668)], prof=[(.45, .910), (.625, .936), (.85, .982), (1.05, .999), (1.17, 1.), (1.4, .988), (1.80, .945)],
        yr=[(.5, 1.72), (.625, 1.775), (.9, 1.845), (1.17, 1.865), (1.5, 1.835), (1.77, 1.750)], ztop=[(0, 1.730), (.8, 1.762), (1.8, 1.752), (2.9, 1.722)], crown=[(-.36, 1.765), (-.05, 1.820), (.50, 1.846), (1.1, 1.832), (1.75, 1.745)], spine=(-.08, 1.44), nroof=2.6, insert=.22, ws=dict(z0=1.222, z1=1.640, x=.515, lean=.006, r=.018, frame='nickel', wipers=(.24,)), vent=(-.56, .115, .062),
        doors=[dict(s0=.085, s1=.850, z0=.648, r=.032, win=dict(f=.055, a=.050, r=.026, t=.072, b=.036)), dict(s0=.905, s1=1.700, z0=.648, r=.032, arch=(.30, .36), win=dict(f=.050, a=.058, r=.026, t=.072, b=.036))], windows=[], rearwin=(.310, 1.330, 1.565, .035), beads=[(1.171, .016, .0065, 'paint', None, None, 0.), (1.100, .0050, .0032, 'paint', None, None, 0.), (1.136, .0020, .0007, 'accent', None, None, 0.)]),
    hood=dict(front=-1.502, rear=-.800, zb=.705, cowlz=.645, crown=[(-1.66, 1.138), (-1.502, 1.144), (-.800, 1.180), (-.36, 1.206)], shoulder=[(-1.66, .955), (-.800, 1.020), (-.36, 1.080)], n=[(-1.5, 2.3), (-.80, 2.5), (-.36, 2.9)], prof=[(.5, .930), (.7, .962), (.9, .991), (1.0, 1.), (1.3, 1.)], louvres=(26, -1.400, -.900, .775, .965), latch=(-1.34, -.94), hinge='nickel'),
    grille=dict(front=-1.588, rake=.010, r=.024, low=[(0, .585), (.12, .586), (.205, .602), (.243, .660)], open=[(0, .634), (.14, .634), (.180, .652), (.193, .700), (.199, .82), (.199, .955), (.176, 1.030), (.10, 1.076), (0, 1.088)], shell='nickel', bars=0, hbars=0, dish=.010, trimring=.0025, badge=(0, 1.112, .017, 0), cap=-1.550, mascot='lady'),
    lamp=dict(st='nickel', r=.118, depth=1.30, bullet=2.6, x=.375, z=.930, bar=.785, cowl=(.545, -.52, 1.175)), bumper_f=dict(y=-2.020, z=.500, w=.780, bars=[(-.052, .022), (.052, .022)], bow=.070, arm=.36), bumper_r=dict(y=2.230, z=.505, w=.740, bars=[(-.052, .022), (.052, .022)], bow=.055, arm=.40), plate_f=(0, -2.045, .500), plate_f_to=(0, -2.000, .500),
    spares=[(0, 2.045, .860, 'rear', .07)], tail=dict(x=.540, y=1.990, z=.730, r=.040, both=False, st='nickel', arm=(.50, 1.900, .680)), plate_r=(.33, 2.020, .690), plate_r_to=(.33, 1.930, .640),
    wheel=dict(kind='wood', rim=.267, tw=.132, hub=.080, cap=.05, dish=.03, spokes=12, rimst='enamel'), tyretext='BRAZOS  BALLOON', tyresize='31 x 6.00', engine=dict(kind='inline', n=6, ohv=0, len=.68, zb=.625, h=.205, w=.165, radw=.40),
    cabin=dict(seats=[(.330, 'bench'), (1.190, 'rear')], floor=.650, floor_end=1.06, z=.800, w=1.10, w2=1.04, sx=.28, back=.48, back2=.46, wheel=dict(o=(.325, -.030, 1.150), tilt=.76, r=.215, spokes=4, lever=1), gauge=(0, 0, .190, .058, .035), dials='four', dst='wood', domelight=.75, dz=1.060, dh=.155),
    visor=(.150, .080, .008), extras=CLOSED + (one_piece_core,), colors=dict(body=0x3b1f22, fender=0x0b0b0c, accent=0xc9a24a, wheel=0x3b1f22, trim=0x6a5a48, liner=0x85775f, garnish=0x3a2414, engine=0x42505a, fade=.30), palette=[0x3b1f22, 0x1f2f3c, 0x2c3a2c, 0x4f473a, 0x141517], plate=dict(no='90-354', state='TEXAS 1932', bg=(28, 34, 52), fg=(222, 212, 184)), marks=dict(badge=['S'], font='serif', size=.6, cap=['S']),
    tags=['car', 'civilian', 'sedan', 'upper', '1920s', '1928'], notes='1928 Studebaker Commander four-door sedan.'))

# 1928 Cadillac 341 town sedan: big, low and heavy. V8, blind rear quarters, two side-mounted spares, trunk on a rack
car('cadillac_341', **like(gear(3.556, .406), track=1.460,
    body=dict(y0=-.44, belt=1.195, sill=.640, yc=1.05, nr=3.8, rake=.05, bow=.016, fbow=.024, fcrown=.018, w=[(-1.95, .272), (-1.4, .350), (-.98, .432), (-.44, .606), (.05, .688), (.75, .710), (1.5, .700)], prof=[(.45, .905), (.64, .934), (.86, .982), (1.07, .999), (1.195, 1.), (1.43, .986), (1.82, .938)],
        yr=[(.5, 1.70), (.64, 1.765), (.9, 1.850), (1.195, 1.875), (1.5, 1.835), (1.77, 1.735)], ztop=[(0, 1.722), (.8, 1.760), (1.8, 1.748), (3.0, 1.712)], crown=[(-.44, 1.756), (-.10, 1.815), (.50, 1.846), (1.1, 1.830), (1.74, 1.735)], spine=(-.12, 1.42), nroof=2.5, insert=.24, ws=dict(z0=1.250, z1=1.632, x=.535, lean=.008, r=.020, frame='nickel', wipers=(.26,)), vent=(-.66, .120, .064),
        doors=[dict(s0=.090, s1=.930, z0=.664, r=.034, win=dict(f=.055, a=.050, r=.030, t=.070, b=.038)), dict(s0=.985, s1=1.760, z0=.664, r=.034, win=dict(f=.050, a=.060, r=.030, t=.070, b=.038))], windows=[], rearwin=(.330, 1.345, 1.560, .045), beads=[(1.196, .019, .0080, 'paint', None, None, 0.), (1.118, .0055, .0035, 'paint', None, None, 0.), (1.158, .0022, .0007, 'accent', None, None, 0.)]),
    hood=dict(front=-1.738, rear=-.980, zb=.725, cowlz=.660, crown=[(-1.92, 1.180), (-1.738, 1.186), (-.980, 1.218), (-.44, 1.238)], shoulder=[(-1.92, .985), (-.980, 1.050), (-.44, 1.110)], n=[(-1.8, 2.3), (-.98, 2.5), (-.44, 2.9)], prof=[(.5, .925), (.7, .958), (.9, .989), (1.02, 1.), (1.3, 1.)], louvres=(30, -1.640, -1.080, .795, 1.000), latch=(-1.60, -1.12), hinge='nickel'),
    grille=dict(front=-1.830, rake=.012, r=.028, low=[(0, .590), (.12, .591), (.215, .610), (.258, .680)], open=[(0, .645), (.15, .645), (.190, .665), (.204, .715), (.211, .84), (.211, .985), (.190, 1.060), (.11, 1.112), (0, 1.126)], shell='nickel', bars=0, hbars=0, dish=.012, trimring=.0028, badge=(0, 1.152, .018, 0), cap=-1.790, mascot='bird'),
    lamp=dict(st='nickel', r=.150, depth=1.12, bullet=2.2, x=.405, y=-1.985, z=.965, bar=.800, bj=7, drop=.010, br=.0135, emblem=1, horn=(.250, -1.94, .705), horns=2, cowl=(.560, -.62, 1.205)), bumper_f=dict(y=-2.300, z=.520, w=.850, bars=[(-.056, .024), (.056, .024)], bow=.080, arm=.38), bumper_r=dict(y=2.560, z=.525, w=.800, bars=[(-.056, .024), (.056, .024)], bow=.060, arm=.42), plate_f=(0, -2.328, .520), plate_f_to=(0, -2.280, .520),
    spares=[(.745, -.855, .790, 'left', .06), (-.745, -.855, .790, 'right', .06)], tail=dict(x=.600, y=2.180, z=.760, r=.046, both=True, st='nickel', arm=(.560, 2.080, .690)), plate_r=(0, 2.545, .640), plate_r_to=(0, 2.420, .620), trunkbox=(2.190, .690, .920, .420, .430), tank=(1.950, .560, .30, .66, .160, 'enamel'), filler=(.40, 2.05, .600, .030),
    fender_f=dict(xo=[(0, .815), (.15, .862), (1, .862)], xi=[(0, .57), (.2, .505), (.6, .49), (1, .56)], do=[(0, .030), (.12, .078), (.75, .082), (1, .012)]), fender_r=dict(xo=.868, hug=True, ximin=.53, do=[(0, .012), (.15, .078), (.85, .078), (1, .04)]), board=dict(x1=.862),
    wheel=dict(kind='wood', rim=.267, tw=.168, hub=.090, cap=.055, dish=.03, spokes=12, rimst='enamel'), blocks=62, tyretext='REPUBLIC  HEAVY DUTY', tyresize='32 x 6.75', engine=dict(kind='v8', zc=.640),
    cabin=dict(seats=[(.300, 'bench'), (1.180, 'rear')], floor=.666, floor_end=1.05, z=.815, w=1.16, w2=1.04, sx=.29, back=.48, back2=.46, wheel=dict(o=(.345, -.080, 1.170), tilt=.74, r=.222, spokes=4, lever=1), gauge=(0, 0, .215, .062, .040), dials='five', dst='wood', domelight=.72, dz=1.080, dh=.165),
    visor=(.140, .075, .008), extras=CLOSED + (one_piece_core, travel_trunk), colors=dict(body=0x1d3328, fender=0x0a0a0b, accent=0xc9b27a, wheel=0x1d3328, trim=0x5a5044, liner=0x8a7c66, garnish=0x3a2212, engine=0x2c2e30, fade=.15), dirty=.7, palette=[0x1d3328, 0x121315, 0x2a1518, 0x1c2536, 0x4a4438], plate=dict(no='7-021', state='TEXAS 1932', bg=(28, 34, 52), fg=(222, 212, 184)), marks=dict(badge=['V8'], font='serif', size=.42, cap=['V8'], emblem=['V', '8']),
    tags=['car', 'gangster', 'sedan', 'luxury', '1920s', '1928'], notes='1928 Cadillac 341 town sedan with side-mounted spares and trunk.'))

# ---- open cars ----
def coaming(c):
    """Rolled trim along the open edge of the body, between and behind the doors."""
    m = c.m; m.sym = True; m.at('body'); cuts = [(d['s0'], d['s1']) for d in c.b['doors']]; a = 0.
    for lo, hi in cuts + [(c.S, c.S)]:
        if lo - a > .02: t = np.linspace(a + .004, lo - .004, max(3, int((lo - a) / .03))); P, N = m.eval(c.P, np.stack([t, c.ztop(t) - .001], 1)); m.tube(P - N * .018, .022, c.sp['trimst'], k=16)
        a = hi
    m.sym = False

def windshield(c, y=None, w=None, st=None):
    """Standing windshield: two posts, a two-piece frame, glass in the node glass_front."""
    m, sp = c.m, c.sp; W = sp['c2screen']; h, rake, st = W['h'], W.get('rake', .06), st or sp['bright']; y0 = c.y0 + W.get('dy', .012); x = W.get('x', float(c.P(0, c.belt)[0]) - .035); zb = W.get('z0', float(c.zc(c.y0)) + .012); f = lambda u, v: np.stack([A(u, float), y0 + rake * (A(v, float) - zb) + 0 * A(u, float), A(v, float)], -1); m.sym = False; m.at('body')
    zs = float(c.side(c.y0, c.belt - .03)[2]); zt = zb + h; mid = zb + h * W.get('split', .60)
    for s in (1, -1): m.tube([f(s * (x + .012), zs - .02), f(s * (x + .012), zb + .02), f(s * (x + .012), zt)], .0115, st, k=16, n=20, scale=np.linspace(1.35, .85, 20)); m.lathe([(.030, -.004), (.030, .003), (.018, .012)], f(s * (x + .012), zs - .015), LEFT * A([[1, 1, 1]]) if s > 0 else rot(0, -PI / 2), st, k=28); m.lathe([(.016, -.014), (.019, -.008), (.019, .008), (.016, .014), (0, .015)], f(s * (x + .020), mid), LEFT if s > 0 else rot(0, -PI / 2), st, k=24)
    for i, (a, b) in enumerate(((zb + .004, mid - .003), (mid + .003, zt))):
        q = rpoly([(-x, a, .010), (x, a, .010), (x, b, .010), (-x, b, .010)], 5); P = f(q[:, 0], q[:, 1]); m.sweep(np.vstack([P, P[:1]]), rpoly([(-.008, -.007, .003), (.008, -.007, .003), (.008, .007, .003), (-.008, .007, .003)], 3), st, up=(0, 1, 0), closed=True); m.at('glass_front', f(0., mid)); m.panel(f, offset(q, .004), [], .15, 'glass', out=(0, 9, 1.2), edge=.06, thick=.006, back=.0, r=.001); m.at('body')
    p = f(W.get('wiper', .24), zt + .004); m.lathe([(.013, -.012), (.014, 0), (.010, .014), (0, .016)], p, FRONT, st, k=20); m.tube([p + A([0, -.016, 0]), p + A([-.05, -.020, -.10]), p + A([-.09, -.016, -.17])], .0024, st, k=8, n=8); m.box(p + A([-.09, -.010, -.17]), (.005, .010, .17), 'rubber', M=rot(-rake, .48), b=.002)

def raised_top(c):
    """Canvas top on bows, with rear quarters and a back window. sp['c2top'] holds its outline, used as if it were a closed roof."""
    m, sp = c.m, c.sp; T = sp['c2top']; q = copy.deepcopy({k: v for k, v in sp.items() if k != 'extras'}); q['open'] = False; q['body'].update(T); t = Parts(q, m); t.roof(); m.sym = True; m.at('body'); soft, S_ = T['soft'], t.S; rw = T['rearwin']; x, z0, z1, r = rw
    k = rpoly([(S_ - x, z1, r), (S_ - x, z0, r), (S_ + x, z0, r), (S_ + x, z1, r)], 8); L = [(S_, z0)] + sorted([tuple(p) for p in k if p[0] <= S_ - 1e-4], key=lambda p: math.atan2(S_ - p[0] + 1e-9, -(p[1] - (z0 + z1) / 2))) + [(S_, z1)]
    low = [(s, float(c.ztop(min(s, c.S))) + .006) for s in np.linspace(soft, S_, 50)]; slant = T.get('slant', .16); so = low + L + [(s, float(t.ztop(s))) for s in np.linspace(S_, soft - slant, 50)]; w = lambda u, v: .003 * noise1(u * 5 + v * 3, 4) + .005 * noise1(u * 2.2 - v * 6, 5) - .003; m.panel(t.P, so, [], .022, 'canvas', edge=.02, thick=.003, tst='canvasin', height=w); t.rearpane(rw); m.sym = True; m.at('body')
    m.bead(t.P, [(s, z + .008) for s, z in low], [(-.010, 0), (-.008, .006), (-.003, .0075), (.003, .0075), (.008, .006), (.010, 0)], 'canvas')
    for s in np.linspace(soft + .03, S_ - .02, 16): p, N = t.nrm(s, float(c.ztop(min(s, c.S))) + .014); m.lathe([(.0055, 0), (.004, .0025), (0, .0035)], p + N * .0072, aim(N), sp['bright'], k=10, key='tack')
    s = np.linspace(0, soft - slant, 60); V = np.linspace(0, .075, 6); U, W_ = np.meshgrid(s, V, indexing='ij'); m.grid(t.P(U, t.ztop(U) - W_ * (1 + .05 * np.sin(U * 9))) + A([.004, 0, 0]), 'canvas', out=(0, .5, 1.6), thick=.0025, back='canvasin') # side flap
    for y, j in T['irons']: p = c.P(j, float(c.ztop(j)) - .02) + A([.012, 0, 0]); e = t.P(y, float(t.ztop(y)) - .02) - A([.018, 0, 0]); m.sweep(spline([p, lerp(p, e, .55) + A([.012, 0, .02]), e], 30), [(-.004, -.011), (.004, -.011), (.004, .011), (-.004, .011)], 'enamel', up=(1, 0, 0), caps=True)
    j = T['irons'][0][1]; p = c.P(j, float(c.ztop(j)) - .02); m.lathe([(.020, 0), (.020, .010), (.014, .018), (0, .020)], p, LEFT, sp['bright'], k=28); m.sym = False

def folded_top(c):
    """The top folded down under its boot behind the seat."""
    m, sp = c.m, c.sp; y, z, w, d, h = sp['c2boot']; m.sym = False; m.at('top_folded', (0, y, z)); bend = lambda P: np.stack([P[..., 0], P[..., 1] - .16 * (np.abs(P[..., 0]) / (w / 2)) ** 3, P[..., 2] - .025 * (P[..., 0] / (w / 2)) ** 2], -1); m.cushion((0, y, z), (w, d, h), min(d, h) * .46, 'canvas', puff=.012, res=.02, sag=.016, seed=9, bend=bend)
    for zz in (-.22, .16): t = np.linspace(-1, 1, 50); m.tube(np.stack([t * w * .49, y + d * .5 * math.sqrt(1 - (zz * 2) ** 2 * .6) + .004 - .16 * np.abs(t) ** 3, z + h * zz - .025 * t ** 2], 1), .005, 'canvas', k=8)
    for x in (-w * .33, 0, w * .33): yy = y - .16 * (abs(x) / (w / 2)) ** 3; m.sweep(spline([(x, yy + d * .52, z - h * .35), (x, yy + d * .5, z + h * .28), (x, yy + d * .1, z + h * .535), (x, yy - d * .4, z + h * .40)], 24), [(-.013, -.0015), (.013, -.0015), (.013, .002), (-.013, .002)], 'leather', up=(1, 0, 0) and (0, .3, 1), caps=True)
    m.at('body')

def second_cowl(c):
    """Rear cowl of a dual-cowl phaeton, with its own folding windshield."""
    m, sp = c.m, c.sp; ya, yb, rise = sp['cowl2']; m.at('cowl_rear', (0, ya, c.belt)); m.sym = False; u, v = np.meshgrid(np.linspace(-1, 1, 61), np.linspace(0, 1, 16), indexing='ij'); Y = lerp(ya, yb, v) + .05 * (1 - u ** 2) * v; X = np.array([[float(c.P(y - c.y0, c.belt - .02)[0]) - .012 for y in r] for r in Y]); Zt = np.array([[float(c.ztop(y - c.y0)) for y in r] for r in Y]); g = 1 - np.abs(u) ** 3.2; P = np.stack([X * u, Y, Zt - .012 + rise * g * np.sin(lerp(.25, 1, v) * PI / 2)], -1); m.grid(P, 'paint', out=(0, 0, .5), thick=.0016, back='paint_in')
    m.tube(P[2:-2, -1] - A([0, .004, .012]), .017, sp['trimst'], k=14); m.tube(P[2:-2, 0] + A([0, 0, .002]), .006, sp['bright'], k=10); e = P[:, -1]
    y, x, z = yb - .05, .46, c.belt + rise - .025; f = lambda a, b: np.stack([A(a, float), y + .30 * (A(b, float) - z) + 0 * A(a, float), A(b, float)], -1); m.at('glass_rear_screen', f(0., z))
    for s in (1, -1): q = rpoly([(s * .010, z, .02), (s * x, z, .02), (s * (x - .03), z + .24, .05), (s * .010, z + .25, .02)], 6); W = f(q[:, 0], q[:, 1]); m.sweep(np.vstack([W, W[:1]]), rpoly([(-.006, -.006, .002), (.006, -.006, .002), (.006, .006, .002), (-.006, .006, .002)], 3), sp['bright'], up=(0, 1, 0), closed=True); m.panel(f, offset(q, .003 if s > 0 else .003), [], .15, 'glass', out=(0, 9, 1.2), edge=.06, thick=.006, r=.001)
    m.at('body')

def police_gear(c):
    """Siren on the left fender, spotlight on the windshield post, and a bell-shaped warning lamp."""
    m, sp = c.m, c.sp; G = c.fend['f']; k = int(np.argmin(np.abs(G[:, 12, 1] - (c.yf - .02)))); p = G[k, 14] + A([0, 0, .055]); m.sym = False; m.at('siren', p); st = sp['bright']; m.lathe([(0, -.115), (.030, -.112), (.050, -.095), (.055, -.060), (.055, .010), (.060, .016), (.060, .030), None, (.060, .030), (.078, .075), (.092, .090), (.095, .092), (.094, .096), (.088, .094), (.070, .072), (.052, .034), (0, .034)], p, FRONT, st, k=64); [m.box(p + A([math.cos(a) * .052, -.022, math.sin(a) * .052]), (.012, .022, .012), 'enamel', b=.002) for a in np.arange(12) * PI / 6]; m.lathe([(.030, -.058), (.026, -.040), (.018, -.020)], p, None, 'enamel', k=24)
    W = sp['c2screen']; x = W.get('x', float(c.P(0, c.belt)[0]) - .035) + .085; q = A([x, c.y0 - .03, float(c.zc(c.y0)) + W['h'] * .62]); m.at('spotlight', q); r = .068; m.lathe([(0, -.115), (.022, -.112), (.048, -.085), (.064, -.040), (r, -.004), (r, .010), (r * 1.06, .012), (r * 1.06, .022), (r * .95, .024)], q, FRONT, st, k=56); c.lens(q, r * .94, .016, .010, 'light_head'); m.lathe([(0, -.05), (r * .5, -.035), (r * .93, .008)], q, FRONT, 'reflector', k=40); m.at('body'); m.tube([q + A([0, .06, 0]), q + A([-.03, .075, -.005]), q + A([-.085, .055, -.01])], .010, st, k=12, n=10); m.tube([q + A([0, .10, 0]), q + A([0, .16, -.02])], .009, 'knob', k=12)
    m.sym = False; q = A([0, c.hf + .10, float(c.zc(c.hf + .10))])

OPEN = (coaming, windshield, splash_apron)
def open_body(**k): return k

# 1925 Dodge Brothers touring: the tough country car. Canvas top up, wood wheels, side-valve four
car('dodge_touring', **like(gear(2.946, .385), track=1.422, open=True, trimst='leather',
    body=dict(y0=-.24, belt=1.165, sill=.625, yc=1.00, nr=3.6, rake=.0, bow=.010, fbow=.020, fcrown=.016, w=[(-1.58, .258), (-1.1, .330), (-.68, .410), (-.24, .575), (.2, .640), (.8, .660), (1.5, .650)], prof=[(.45, .905), (.625, .932), (.85, .980), (1.05, .999), (1.165, 1.), (1.4, .985), (1.82, .960)], yr=[(.5, 1.66), (.625, 1.715), (.9, 1.785), (1.165, 1.800), (1.5, 1.790), (1.82, 1.760)],
        ztop=[(0, 1.168), (.5, 1.150), (1.2, 1.150), (1.8, 1.165), (3.0, 1.170)], crown=[(-.24, 1.2), (1.8, 1.2)], spine=(0, 1.5), ws=dict(z0=1.2, z1=1.6, x=.5), doors=[dict(s0=.160, s1=.760, z0=.655, r=.040), dict(s0=1.000, s1=1.640, z0=.655, r=.040, arch=(.24, .30))], windows=[], beads=[(1.108, .0050, .0032, 'paint', None, None, 0.)]),
    hood=dict(front=-1.436, rear=-.670, zb=.700, cowlz=.645, crown=[(-1.60, 1.118), (-1.436, 1.124), (-.670, 1.160), (-.24, 1.194)], shoulder=[(-1.60, .940), (-.670, 1.005), (-.24, 1.070)], n=[(-1.4, 2.5), (-.67, 2.5), (-.24, 2.9)], prof=[(.5, .935), (.7, .965), (.9, .992), (1.0, 1.), (1.3, 1.)], louvres=(16, -1.290, -.810, .765, .945), latch=(-1.27, -.83), hinge='nickel'),
    grille=dict(front=-1.520, rake=.004, r=.020, low=[(0, .585), (.12, .586), (.205, .600), (.244, .655)], open=[(0, .630), (.14, .630), (.182, .647), (.196, .692), (.202, .81), (.202, .935), (.186, 1.002), (.115, 1.048), (0, 1.064)], shell='enamel', bars=0, hbars=0, dish=.008, trimring=.0022, badge=(0, 1.092, .018, 0), cap=-1.480, mascot='gauge'),
    lamp=dict(st='enamel', r=.112), spares=[(0, 2.075, .850, 'rear', .07)], c2screen=dict(h=.500, rake=.03, split=.62),
    c2top=dict(ztop=[(0, 1.742), (.8, 1.790), (1.8, 1.780), (3.0, 1.745)], crown=[(-.24, 1.765), (.1, 1.826), (.8, 1.850), (1.4, 1.836), (1.80, 1.765)], spine=(-.02, 1.52), nroof=2.8, soft=1.700, slant=.10, bows=[-.10, .50, 1.05, 1.52], seams=(.55,), rearwin=(.250, 1.330, 1.520, .030), irons=((.95, 1.58), (1.50, 1.66), (.20, 1.50)), vent=None),
    wheel=dict(kind='wood', rim=.267, tw=.122, hub=.080, cap=.05, dish=.03, spokes=12, rimst='enamel'), tyretext='LONE STAR  CORD', tyresize='30 x 5.77', engine=dict(kind='inline', n=4, ohv=0, len=.56, zb=.625, h=.200, w=.165, radw=.38),
    cabin=dict(seats=[(.420, 'bench'), (1.240, 'rear')], floor=.650, floor_end=1.06, z=.790, w=1.06, w2=1.04, sx=.27, back=.44, back2=.44, wheel=dict(o=(.315, .080, 1.125), tilt=.74, r=.215, spokes=4, lever=1), gauge=(0, 0, .150, .052, .030), dials='two', dst='wood', dz=1.045, dh=.150),
    extras=OPEN + (one_piece_core, raised_top), dirty=1.35, colors=dict(body=0x23282b, fender=0x0b0b0c, accent=0xb9a878, wheel=0x6d4a28, trim=0x1d1815, canvas=0x2a2724, garnish=0x3a2616, engine=0x3f4a3c, fade=.65), palette=[0x23282b, 0x2f3a2c, 0x33251c, 0x3d3a33], plate=dict(no='551-208', state='TEXAS 1932', bg=(28, 34, 52), fg=(222, 212, 184)), marks=dict(badge=['D'], font='serif', size=.6, cap=['D']),
    tags=['car', 'civilian', 'rural', 'open', '1920s', '1925'], notes='1925 Dodge Brothers touring with the canvas top up.'))

BIG_FENDERS = dict(fender_f=C['cadillac_341']['fender_f'], fender_r=C['cadillac_341']['fender_r'], board=dict(x1=.862))
def big(wb, wr):
    """Running gear for the large cars: deeper, wider fenders."""
    g = gear(wb, wr); k = wr / .368
    for f in ('fender_f', 'fender_r'): g[f] = {**copy.deepcopy(C['cadillac_341'][f]), 'spine': g[f]['spine']}
    g['board']['x1'] = .862; return g

# 1927 Lincoln Model L police flyer: open touring with a V8, siren and spotlight
car('lincoln_l_police', **like(big(3.454, .406), track=1.460, open=True, trimst='leather',
    body=dict(y0=-.44, belt=1.190, sill=.640, yc=1.05, nr=3.4, rake=.0, bow=.012, fbow=.024, fcrown=.018, w=[(-1.92, .270), (-1.4, .345), (-.95, .430), (-.44, .600), (.05, .680), (.75, .702), (1.5, .692)], prof=[(.45, .900), (.64, .930), (.86, .980), (1.07, .999), (1.19, 1.), (1.43, .985), (1.85, .955)], yr=[(.5, 1.82), (.64, 1.885), (.9, 1.965), (1.19, 1.980), (1.5, 1.970), (1.85, 1.935)],
        ztop=[(0, 1.194), (.6, 1.176), (1.4, 1.176), (2.1, 1.192), (3.4, 1.198)], crown=[(-.44, 1.2), (2.0, 1.2)], spine=(-.2, 1.6), ws=dict(z0=1.2, z1=1.6, x=.5), doors=[dict(s0=.170, s1=.830, z0=.668, r=.045), dict(s0=1.120, s1=1.800, z0=.668, r=.045, arch=(.22, .30))], windows=[], beads=[(1.128, .0060, .0036, 'paint', None, None, 0.)]),
    hood=dict(front=-1.690, rear=-.940, zb=.725, cowlz=.660, crown=[(-1.88, 1.168), (-1.690, 1.174), (-.940, 1.204), (-.44, 1.228)], shoulder=[(-1.88, .980), (-.940, 1.045), (-.44, 1.105)], n=[(-1.7, 2.7), (-.94, 2.6), (-.44, 2.9)], prof=[(.5, .925), (.7, .958), (.9, .989), (1.02, 1.), (1.3, 1.)], louvres=(24, -1.560, -1.040, .795, .990), latch=(-1.53, -1.06), hinge='nickel'),
    grille=dict(front=-1.780, rake=.004, r=.022, low=[(0, .590), (.12, .591), (.218, .606), (.258, .670)], open=[(0, .642), (.15, .642), (.196, .660), (.210, .710), (.216, .84), (.216, .985), (.200, 1.054), (.13, 1.100), (0, 1.114)], shell='nickel', bars=1, pitch=.0165, bar=.0050, barstyle='enamel', hbars=0, dish=.010, trimring=.0025, badge=(0, 1.140, .018, 0), cap=-1.740, mascot='gauge'),
    lamp=dict(st='nickel', r=.135, depth=1.40, bullet=6., x=.395, z=.955, bar=.800, cowl=(.560, -.60, 1.195)), bumper_f=dict(y=-2.230, z=.520, w=.840, bars=[(-.056, .024), (.056, .024)], bow=.075, arm=.37), plate_f=(0, -2.258, .520), plate_f_to=(0, -2.210, .520),
    spares=[(0, 2.300, .900, 'rear', .07)], tail=dict(x=.560, y=2.200, z=.760, r=.044, both=True, st='nickel', arm=(.520, 2.060, .690)), plate_r=(.36, 2.300, .700), plate_r_to=(.36, 2.160, .640), tank=(2.020, .560, .28, .66, .150, 'enamel'), c2screen=dict(h=.480, rake=.05, split=.60),
    c2top=dict(ztop=[(0, 1.760), (.9, 1.812), (2.1, 1.800), (3.4, 1.762)], crown=[(-.44, 1.785), (-.05, 1.850), (.8, 1.876), (1.5, 1.860), (1.97, 1.785)], spine=(-.2, 1.66), nroof=2.7, soft=2.000, slant=.10, bows=[-.28, .40, 1.05, 1.60], seams=(.55,), rearwin=(.270, 1.350, 1.545, .035), irons=((1.05, 1.86), (1.72, 1.95), (.25, 1.05)), vent=None),
    wheel=dict(kind='disc', rim=.267, tw=.168, hub=.085, cap=.060, dish=.045, caph=.036, lugs=1, capimg=1, rimst='enamel'), blocks=62, tyretext='REPUBLIC  HEAVY DUTY', tyresize='32 x 6.75', engine=dict(kind='v8', zc=.640),
    cabin=dict(seats=[(.300, 'bench'), (1.360, 'rear')], floor=.666, floor_end=1.16, z=.805, w=1.14, w2=1.10, sx=.29, back=.45, back2=.45, wheel=dict(o=(.340, -.070, 1.155), tilt=.74, r=.222, spokes=4, lever=1), gauge=(0, 0, .215, .060, .035), dials='five', dst='wood', dz=1.070, dh=.160),
    extras=OPEN + (raised_top, police_gear), dirty=.85, colors=dict(body=0x0e0f11, fender=0x0b0b0c, accent=0xb9a878, wheel=0x0e0f11, trim=0x17130f, canvas=0x1d1b19, garnish=0x3a2616, engine=0x2f3a34, fade=.25), palette=[0x0e0f11, 0x18233a, 0x1f2b22], plate=dict(no='POLICE 14', state='CITY OF DALLAS', bg=(222, 214, 190), fg=(24, 26, 34)), marks=dict(badge=['L'], font='serif', size=.6, cap=['L']),
    tags=['car', 'police', 'open', 'fast', '1920s', '1927'], notes='1927 Lincoln Model L police flyer with siren and spotlight.'))

# 1929 Packard Eight roadster: the rich end of Dallas. Top down, long hood, straight eight
car('packard_roadster', **like(big(3.391, .400), track=1.448, open=True, trimst='leather',
    body=dict(y0=-.34, belt=1.150, sill=.625, yc=.42, nr=3.4, rake=.0, bow=.014, fbow=.02, fcrown=.02, ra=.01, w=[(-1.86, .266), (-1.35, .342), (-.86, .430), (-.34, .588), (.10, .652), (.6, .664), (1.2, .660)], prof=[(.45, .905), (.625, .934), (.85, .982), (1.04, .999), (1.15, 1.), (1.4, .985)], yr=[(.5, .98), (.625, 1.00), (.9, 1.03), (1.15, 1.045), (1.4, 1.03)],
        ztop=[(0, 1.158), (.35, 1.130), (.9, 1.122), (1.3, 1.146), (2.4, 1.158)], crown=[(-.34, 1.2), (1.0, 1.2)], spine=(-.1, .8), ws=dict(z0=1.2, z1=1.6, x=.5), doors=[dict(s0=.150, s1=.930, z0=.648, r=.050)], windows=[], beads=[(1.082, .0100, .0045, 'paint', None, None, 0.), (1.104, .0020, .0007, 'accent', None, None, 0.)]),
    hood=dict(front=-1.655, rear=-.860, zb=.710, cowlz=.645, crown=[(-1.84, 1.140), (-1.655, 1.146), (-.860, 1.172), (-.34, 1.192)], shoulder=[(-1.84, .960), (-.860, 1.018), (-.34, 1.070)], n=[(-1.7, 2.05), (-.86, 2.3), (-.34, 2.8)], prof=[(.5, .925), (.7, .958), (.9, .989), (1.0, 1.), (1.3, 1.)], doors=(4, -1.600, -.920, .780, .930), latch=(), hinge='chrome'),
    grille=dict(front=-1.745, rake=.014, r=.030, low=[(0, .580), (.12, .581), (.208, .600), (.250, .665)], open=[(0, .636), (.14, .636), (.180, .655), (.193, .705), (.199, .82), (.199, .945), (.172, 1.020), (.095, 1.068), (0, 1.086)], shell='chrome', bars=1, pitch=.0150, bar=.0044, barstyle='chrome', hbars=0, dish=.014, trimring=.0028, badge=(0, 1.112, .016, 0), cap=-1.705, mascot='lady'),
    lamp=dict(st='chrome', r=.140, depth=1.18, bullet=2.2, x=.400, z=.950, bar=.795, br=.0135, horn=(.245, -1.890, .700), horns=2, cowl=(.552, -.50, 1.160)), bumper_f=dict(y=-2.200, z=.510, w=.830, bars=[(-.054, .023), (.054, .023)], bow=.085, dip=.0, arm=.37), bumper_r=dict(y=2.440, z=.510, w=.790, bars=[(-.054, .023), (.054, .023)], bow=.065, arm=.41), plate_f=(0, -2.228, .510), plate_f_to=(0, -2.180, .510),
    spares=[(.735, -.790, .775, 'left', .06), (-.735, -.790, .775, 'right', .06)], tail=dict(x=.600, y=2.150, z=.735, r=.044, both=True, st='chrome', arm=(.540, 2.060, .680)), plate_r=(0, 2.420, .650), plate_r_to=(0, 2.260, .600), c2screen=dict(h=.330, rake=.22, split=.52, wiper=.20), c2boot=(1.150, 1.175, 1.120, .270, .135),
    deck=dict(line=[(.700, 1.112), (1.00, 1.110), (1.30, 1.096), (1.60, 1.052), (1.86, .972), (2.04, .860), (2.115, .730), (2.125, .640)], half=[(.7, .642), (1.1, .640), (1.5, .618), (1.85, .570), (2.13, .505)], r=.085, base=.640, lid=(.640, 1.420, .400, .070), join=None),
    wheel=dict(kind='wire', rim=.254, tw=.165, hub=.082, cap=.070, dish=.040, spokes=40, capimg=1, rimst='wheelpaint'), blocks=62, bright='chrome', tyretext='REPUBLIC  BALLOON', tyresize='32 x 6.50', engine=dict(kind='inline', n=8, ohv=0, len=.80, zb=.630, h=.200, w=.160, radw=.41),
    cabin=dict(seats=[(.420, 'bench')], floor=.650, floor_end=.92, z=.780, w=1.10, sx=.28, back=.42, wheel=dict(o=(.330, .040, 1.110), tilt=.72, r=.215, spokes=4, lever=1), gauge=(0, 0, .215, .060, .035), dials='five', dst='wood', dz=1.030, dh=.155),
    extras=OPEN + (rear_deck, folded_top), dirty=.45, colors=dict(body=0xb7a77c, fender=0x3a2016, accent=0x5a1c16, wheel=0x6d1f18, trim=0x5b3a22, canvas=0x9c8b69, garnish=0x4a2c18, engine=0x2f4a3a, fade=.12), palette=[0xb7a77c, 0x7d1f1a, 0x25364a, 0x1c1d20, 0x6f7a66], plate=dict(no='3-118', state='TEXAS 1932', bg=(28, 34, 52), fg=(222, 212, 184)), marks=dict(badge=['P'], font='serif', size=.6, cap=['8']),
    tags=['car', 'civilian', 'luxury', 'open', 'fast', '1920s', '1929'], notes='1929 Packard Eight roadster, top down, rumble deck.'))

# 1929 Duesenberg Model J dual-cowl phaeton: one in the whole world
car('duesenberg_j', **like(big(3.619, .412), hero=True, track=1.470, open=True, trimst='leather',
    body=dict(y0=-.46, belt=1.165, sill=.630, yc=1.15, nr=2.9, rake=.0, bow=.018, fbow=.02, fcrown=.02, w=[(-2.02, .270), (-1.5, .346), (-1.04, .432), (-.46, .596), (.05, .676), (.8, .700), (1.6, .690)], prof=[(.45, .895), (.63, .928), (.85, .981), (1.05, .999), (1.165, 1.), (1.4, .985)], yr=[(.5, 2.02), (.63, 2.10), (.85, 2.19), (1.05, 2.18), (1.165, 2.13), (1.4, 2.05)],
        ztop=[(0, 1.172), (.45, 1.134), (.9, 1.138), (1.3, 1.150), (1.75, 1.132), (2.3, 1.158), (3.6, 1.176)], crown=[(-.46, 1.2), (2.1, 1.2)], spine=(-.2, 1.7), ws=dict(z0=1.2, z1=1.6, x=.5), doors=[dict(s0=.180, s1=.880, z0=.656, r=.055), dict(s0=1.360, s1=1.960, z0=.656, r=.055, arch=(.26, .32))], windows=[], beads=[(1.092, .0110, .0050, 'accent', None, None, 0.)]),
    hood=dict(front=-1.780, rear=-1.040, zb=.720, cowlz=.650, crown=[(-2.0, 1.182), (-1.780, 1.186), (-1.040, 1.204), (-.46, 1.216)], shoulder=[(-2.0, .990), (-1.040, 1.040), (-.46, 1.088)], n=[(-1.8, 2.25), (-1.04, 2.4), (-.46, 2.8)], prof=[(.5, .920), (.7, .955), (.9, .988), (1.02, 1.), (1.3, 1.)], louvres=(34, -1.710, -1.100, .790, .985), latch=(-1.70, -1.10), hinge='chrome'),
    grille=dict(front=-1.872, rake=.020, r=.028, low=[(0, .600), (.12, .601), (.212, .618), (.256, .685)], open=[(0, .652), (.15, .652), (.190, .672), (.204, .722), (.210, .85), (.210, .990), (.190, 1.066), (.11, 1.116), (0, 1.130)], shell='chrome', bars=1, pitch=.0195, bar=.0068, barstyle='chrome', hbars=0, dish=.012, trimring=.0030, badge=(0, 1.156, .017, 0), cap=-1.835, mascot='bird'),
    lamp=dict(st='chrome', r=.158, depth=1.12, bullet=2.1, x=.405, y=-2.020, z=.985, bar=.805, bj=7, drop=.012, br=.014, horn=(.250, -1.990, .700), horns=2, cowl=(.562, -.64, 1.182)), bumper_f=dict(y=-2.360, z=.520, w=.860, bars=[(-.060, .025), (.060, .025)], bow=.100, dip=.018, arm=.38), bumper_r=dict(y=2.600, z=.520, w=.810, bars=[(-.060, .025), (.060, .025)], bow=.075, dip=.018, arm=.42), plate_f=(0, -2.390, .505), plate_f_to=(0, -2.340, .505),
    spares=[(.750, -.940, .800, 'left', .06), (-.750, -.940, .800, 'right', .06)], tail=dict(x=.620, y=2.330, z=.760, r=.048, both=True, st='chrome', arm=(.560, 2.230, .690)), plate_r=(0, 2.575, .650), plate_r_to=(0, 2.420, .600), c2screen=dict(h=.330, rake=.28, split=.50, wiper=.20), cowl2=(.560, .900, .070), c2boot=(2.080, 1.200, 1.000, .270, .140), tank=(2.090, .555, .28, .66, .150, 'enamel'), filler=(.36, 2.16, .600, .03),
    wheel=dict(kind='wire', rim=.248, tw=.178, hub=.088, cap=.078, dish=.042, spokes=48, capimg=1, rimst='chrome'), blocks=62, bright='chrome', tyretext='REPUBLIC  HIGH SPEED', tyresize='7.00 - 19', engine=dict(kind='inline', n=8, ohv=1, len=.86, zb=.640, h=.215, w=.185, radw=.42, headst='alu'),
    cabin=dict(seats=[(.240, 'bench'), (1.520, 'rear')], floor=.656, floor_end=1.30, z=.790, w=1.12, w2=1.10, sx=.29, back=.42, back2=.42, wheel=dict(o=(.340, -.110, 1.130), tilt=.70, r=.222, spokes=4, lever=1, sst='chrome'), gauge=(0, 0, .240, .062, .035), dials='five', panel='turned', dst='wood', dz=1.045, dh=.160),
    extras=OPEN + (second_cowl, folded_top), dirty=.25, colors=dict(body=0x6b1518, fender=0x0c0c0e, accent=0xb9bcbf, wheel=0x9a1f20, trim=0x9a7748, canvas=0xa39674, garnish=0x4a2814, engine=0x2f5a3c, fade=.05), palette=[0x6b1518, 0xc2b58e, 0x1f3a2c, 0x23304a, 0x8f959a], plate=dict(no='1', state='TEXAS 1932', bg=(28, 34, 52), fg=(222, 212, 184)), marks=dict(badge=['J'], font='serif', size=.6, cap=['8']),
    tags=['car', 'unique', 'luxury', 'open', 'fast', '1920s', '1929'], notes='1929 Duesenberg Model J dual-cowl phaeton. Only one in the world.'))

# ---- trucks ----
def plank(m, a, b, size, st='wood_out', seed=0):
    """One board between two points: size = (width, thickness), slightly uneven."""
    a, b = A(a, float), A(b, float); r = np.random.default_rng(seed); e = r.uniform(-.0015, .0015, 6); d = unit(b - a); up = (0, 0, 1) if abs(d[2]) < .9 else (0, 1, 0); w, t = size[0] / 2, size[1] / 2; m.sweep(np.linspace(a + e[:3], b + e[3:], 6), rpoly([(-w, -t, .003), (w, -t, .003), (w, t, .003), (-w, t, .003)], 2), st, up=up, caps=True, key=f'plank{seed % 5}_{size[0]:.2f}_{np.linalg.norm(b - a):.2f}')

def stake_bed(c):
    """Wooden farm bed: deck on sills, iron pockets, slatted sides, tailgate in the node trunk, and a light load."""
    m, sp = c.m, c.sp; y0, y1, z, W, H = sp['bed']; m.sym = False; m.at('body'); n = 9; w = 2 * W / n
    for i in range(n): plank(m, (-W + w * (i + .5), y0, z), (-W + w * (i + .5), y1, z), (w - .006, .030), seed=i)
    for i, y in enumerate(np.linspace(y0 + .10, y1 - .10, 6)): plank(m, (-W, y, z - .055), (W, y, z - .055), (.07, .075), seed=20 + i)
    m.sym = True; m.box((.38, (y0 + y1) / 2, z - .135), (.07, y1 - y0, .085), 'wood_out', b=.006); m.box((W + .008, (y0 + y1) / 2, z - .012), (.014, y1 - y0 + .02, .085), 'enamel', b=.003); ys = np.linspace(y0 + .10, y1 - .10, 4); T = np.linspace(z + .10, z + H - .05, 4)
    for i, y in enumerate(ys): plank(m, (W - .020, y, z - .05), (W - .020, y, z + H), (.055, .034), seed=30 + i); m.box((W + .018, y, z - .012), (.012, .085, .075), 'iron', b=.003); [m.bolt((W + .024, y + s * .028, z - .012), X_, r=.007, st='iron') for s in (1, -1)]
    for j, zz in enumerate(T):
        plank(m, (W - .048, y0 + .01, zz), (W - .048, y1 - .01, zz + (j % 2) * .004), (.022, .10), seed=40 + j)
        for y in ys: m.bolt((W - .001, y, zz), X_, r=.006, st='iron')
    m.sym = False
    for nd, y, sg in (('body', y0 + .02, 1), ('trunk', y1 - .02, -1)):
        m.at(nd, (0, y1, z)) if nd == 'trunk' else m.at(nd)
        for i, x in enumerate((-W * .62, 0, W * .62)): plank(m, (x, y, z + (.02 if nd == 'trunk' else -.05)), (x, y, z + H), (.055, .034), seed=50 + i)
        for j, zz in enumerate(T): plank(m, (-W + .06, y + sg * .028, zz), (W - .06, y + sg * .028, zz), (.022, .10) if False else (.022, .10), seed=60 + j)
    m.at('body'); r = np.random.default_rng(4)
    for i, (x, y, t) in enumerate(((-.42, y0 + .42, .05), (.36, y0 + .40, -.04), (-.05, y0 + .95, 1.5))): # feed sacks and milk cans
        M = rot(0, 0, t); m.cushion((x, y, z + .125), (.46, .72, .22), .085, 'burlap', M=M, puff=.018, res=.03, sag=.03, seed=70 + i)
    for x, y in ((.52, y1 - .34), (.24, y1 - .30), (.50, y1 - .66)): m.lathe([(0, 0), (.13, 0), (.135, .010), (.135, .30), (.130, .33), (.085, .41), (.080, .47), (.095, .485), (.097, .50), (.080, .515), (0, .525)], (x, y, z + .016), None, 'steel', k=40, key='can'); [m.tube([(x + s * .134, y, z + .34), (x + s * .165, y, z + .32), (x + s * .165, y, z + .24), (x + s * .134, y, z + .22)], .007, 'steel', k=10, n=14) for s in (1, -1)]

class Yard(cars.Parts):
    """Cars whose spec names a builder are put together by that function instead of the standard car."""
    def build(c, extras=()):
        b = c.sp.get('builder')
        if not b:
            super().build([f for f in extras if isinstance(f, str)])
            for f in extras:
                if callable(f): c.m.sym = False; c.m.at('body'); f(c)  # my own extras are functions; the library knows only names
            return c.m
        b(c); return c.m
cars.Parts = Yard
_material = cars.material
def material(sp, ims, axles):
    """Adds outdoor wood, sacking and solid rubber to the library's surfaces."""
    f = _material(sp, ims, axles); L = cars.MT.lin; S = lambda n, k, **q: cars.MT.surface(n, k, axles, dirty=sp.get('dirty', 1.), **q)
    mine = {'wood_out': lambda: S('wood_out', 'wood', col=L(sp['colors'].get('wood', 0x8a7a64)), rough=.35), 'burlap': lambda: S('burlap', 'canvas', col=L(0x9a7f55)), 'paint2': lambda: S('paint2', 'paint', col=L(sp['colors'].get('second', 0x3a3a3a)), fade=.6, wear=1.6)}
    return lambda st: mine[st]() if st in mine else f(st)
cars.material = material

def lamp_at(c, o, r=.10, d=.15):
    m = c.m; m.sym = True; m.at('lamp_l', o); o = A(o, float); m.lathe([(0, -d), (r * .80, -d), (r * .94, -d + .012), (r * .985, -d + .04), (r * .985, .004)], o, FRONT, 'enamel', k=64); m.lathe([(r * .985, .002), (r * 1.05, .006), (r * 1.05, .016), (r * .95, .022)], o, FRONT, c.sp['bright'], k=72); c.lens(o, r * .94, .015, .008, 'light_head'); m.lathe([(0, -d * .7), (r * .5, -d * .55), (r * .92, .008)], o, FRONT, 'reflector', k=48); m.at('body')

def mack(c):
    """Chain-drive truck with a sloping hood, the radiator behind the engine, an open C-shaped cab, solid tyres and a steel dump body."""
    m, sp = c.m, c.sp; st = 'paint'; c.wheels(); m.sym = False; m.at('body'); c.chassis(); r = c.wr; yf, yr = c.yf, c.yr
    # hood: rounded nose, sloping up to the dash, lifts as one piece
    ya, yb, zb = yf - .30, -1.02, .98; t = np.linspace(0, 1, 60) ** 1.35; y = lerp(ya, yb, t); nose = np.sqrt(1 - (1 - np.clip((y - ya) / .22, 0, 1)) ** 2); hw = lerp(.350, .455, sstep(0, 1, t)) * lerp(.72, 1, nose); top = lerp(1.330, 1.745, ((y - ya) / (yb - ya)) ** .85); top = zb + (top - zb) * lerp(.30, 1, nose); a = np.linspace(0, PI / 2, 44); G = []
    for q, w, z in zip(y, hw, top): zs = lerp(zb, z, .60); x = w * np.sin(a) ** (2 / 3.); zz = zs + (z - zs) * np.maximum(np.cos(a), 0) ** (2 / 2.4); G.append(np.vstack([np.stack([x, x * 0 + q, zz], 1), np.stack([np.full(14, w), np.full(14, q), np.linspace(zs, zb, 15)[1:]], 1)]))
    G = np.stack(G); m.sym = True; m.at('hood', (0, yb, 1.74)); m.grid(G, st, out=(0, (ya + yb) / 2, 1.2), thick=.002, back='paint_in'); m.tube(np.stack([G[:, 0, 0] * 0, G[:, 0, 1], G[:, 0, 2] + .003], 1)[4:], .007, st, k=10); f = lambda q, z: np.array([np.interp(q, y, hw), q, z])
    for q in np.linspace(yf + .10, yb - .14, 11): # side vents
        P = np.stack([f(q + dy, z) + A([hh, 0, 0]) for z in np.linspace(1.12, 1.33, 9) for dy, hh in ((-.018, .0), (-.006, .011), (.010, .014), (.012, .001))]).reshape(9, 4, 3); m.grid(P, st, out=(0, q, 1.2), thick=.0012, back='enamel', key='vent')
    m.tube([f(q, zb + .004) for q in np.linspace(ya + .24, yb - .01, 20)], .008, st, k=10); [m.box(f(q, 1.045) + A([.006, 0, 0]), (.012, .035, .06), sp['bright'], b=.003) for q in (yf + .05, yb - .18)]; m.sym = False; m.at('body')
    # radiator behind the engine, showing on both sides, and the dash
    m.sym = True; m.box((.30, yb + .075, 1.38), (.52, .10, .70), 'core', b=.004); m.sweep([(0, yb + .075, 1.765), (.53, yb + .075, 1.765), (.575, yb + .075, 1.72), (.575, yb + .075, 1.02), (0, yb + .075, 1.02)], rpoly([(-.065, -.014, .006), (.065, -.014, .006), (.065, .014, .006), (-.065, .014, .006)], 3), st, up=(0, 1, 0)); m.sym = False; m.box((0, yb + .165, 1.42), (1.30, .035, .74), 'enamel', b=.006); m.lathe([(.040, 0), (.040, .02), (.050, .026), (.050, .040), (.030, .050), (0, .052)], (0, yb + .075, 1.775), None, sp['bright'], k=40)
    # crank, front cross member, tow hooks
    m.box((0, yf - .33, .90), (1.02, .09, .17), 'enamel', b=.012); m.lathe([(.05, 0), (.05, .03), (.022, .04), (.022, .12)], (0, yf - .375, .93), FRONT, 'iron', k=32); m.tube([(0, yf - .47, .93), (0, yf - .49, .80), (0, yf - .50, .78), (0, yf - .60, .78)], .012, 'iron', k=12); m.sym = True; m.tube([(.40, yf - .37, .92), (.40, yf - .45, .93), (.40, yf - .47, .89), (.40, yf - .44, .86)], .016, 'iron', k=12, n=14); lamp_at(c, (.520, yb - .10, 1.555), .105, .16); m.sym = True; m.tube([(.520, yb - .02, 1.44), (.520, yb - .02, 1.30), (.44, yb + .02, 1.24)], .013, 'enamel', k=12, n=10)
    # cab: floor, C-shaped sides, back, arched roof, half windshield
    X, y0, y1, z0, zt = .755, yb + .17, .06, 1.10, 2.36; m.sym = False; m.box((0, (y0 + y1) / 2, z0 - .02), (2 * X, y1 - y0, .04), 'mat', b=.004); m.sym = True; g = lambda u, v: np.stack([X - .010 * ((v - z0) / (zt - z0)) + 0 * u, u, v], -1)
    side = rpoly([(y1, z0, .01), (y1, zt, .02), (y0 + .02, zt, .02), (y0 + .02, zt - .085, .03), (-.34, 2.20, .16), (-.20, 1.86, .20), (-.32, 1.52, .16), (y0 + .16, 1.46, .10), (y0, 1.42, .03), (y0, z0, .01)], 8); m.panel(g, side, [], .05, st, out=(0, -.4, 1.7), edge=.025, flange=.030, fst=st, thick=.0016, tst='paint_in'); P, N = m.eval(g, side, (0, -.4, 1.7)); m.tube(np.vstack([P, P[:1]]) + A([-.004, 0, 0]), .011, st, k=12, closed=True)
    m.sym = False; bk = lambda u, v: np.stack([u, y1 + 0 * u, v], -1); o = rpoly([(-X, z0, .02), (X, z0, .02), (X - .01, zt, .03), (-X + .01, zt, .03)], 5); hole = rpoly([(-.30, 1.92, .04), (.30, 1.92, .04), (.30, 2.16, .04), (-.30, 2.16, .04)], 6); m.panel(bk, o, [hole], .08, st, out=(0, -1, 1.7), edge=.03, flange=.03, thick=.0016, tst='paint_in'); m.at('glass_rear', (0, y1, 2.04)); m.panel(bk, offset(hole, .008), [], .1, 'glass', out=(0, -1, 1.7), back=.012, thick=.005, r=.001); m.at('body')
    u, v = np.meshgrid(np.linspace(-1, 1, 41), np.linspace(0, 1, 24), indexing='ij'); m.grid(np.stack([u * (X + .035), lerp(y0 - .12, y1 + .05, v), zt + .085 * (1 - u ** 2) - .006 * np.cos(v * 4 * PI) * (1 - u ** 4)], -1), 'topcloth', out=(0, -.4, 1.5), thick=.022, back='wood_out')
    for q in np.linspace(y0 - .06, y1 - .02, 5): uu = np.linspace(-1, 1, 25); m.sweep(np.stack([uu * X, uu * 0 + q, zt + .055 * (1 - uu ** 2) + .002], 1), [(-.018, -.016), (.018, -.016), (.018, .012), (-.018, .012)], 'wood_out', caps=True)
    ws = lambda u, v: np.stack([u, y0 - .004 + 0 * u, v], -1)
    for nd, a, b in (('body', 1.80, 2.06), ('glass_front', 2.07, 2.34)): q = rpoly([(-X + .03, a, .012), (X - .03, a, .012), (X - .03, b, .012), (-X + .03, b, .012)], 5); P = ws(q[:, 0], q[:, 1]); m.at('body'); m.sweep(np.vstack([P, P[:1]]), rpoly([(-.010, -.009, .003), (.010, -.009, .003), (.010, .009, .003), (-.010, .009, .003)], 3), 'enamel', up=(0, 1, 0), closed=True); m.at('glass_front', (0, y0, 2.34)); m.panel(ws, offset(q, .005), [], .2, 'glass', out=(0, 1, 2), edge=.08, thick=.006, r=.001); m.at('body')
    m.sym = True; m.tube([(X - .015, y0, 1.42), (X - .015, y0, zt)], .014, 'enamel', k=14); m.sym = False
    # bench, wheel, levers, pedals
    m.cushion((0, -.17, 1.50), (1.34, .44, .15), .045, 'leather', puff=.022, pleats=9, sag=.02, seed=3, welt='leather'); m.cushion((0, .015, 1.76), (1.34, .10, .40), .04, 'leather', M=rot(-.08), puff=.018, pleats=9, sag=.02, seed=5, top=1); m.box((0, -.16, 1.27), (1.36, .42, .30), st, b=.012); o = A([.34, -.50, 1.80]); R = rot(-.42); q = np.linspace(0, 2 * PI, 121); m.at('steering_wheel', o); m.sweep(np.stack([np.cos(q) * .235, np.sin(q) * .235, q * 0], 1) @ R.T + o, circ(.0145, 16), 'wheelrim', up=R[:, 2], closed=True); [m.tube([o, o + A([math.cos(h), math.sin(h), 0]) @ R.T * .23], .011, 'iron', k=12) for h in (.8, .8 + PI / 2, .8 + PI, .8 + PI * 1.5)]; m.lathe([(.045, -.03), (.045, .008), (.03, .016), (0, .018)], o, R, 'iron', k=32); m.at('body'); m.tube([o - R[:, 2] * .03, o - R[:, 2] * .72], .022, 'enamel', k=18)
    for x, h in ((-.02, .52), (.07, .58)): m.tube([(x, -.52, z0), (x, -.50, z0 + h * .7), (x + .01, -.45, z0 + h)], .010, 'iron', k=12, n=14); m.lathe([(0, -.02), (.020, -.012), (.022, .004), (.012, .02), (0, .022)], (x + .01, -.447, z0 + h + .012), None, 'knob', k=24)
    for x in (.24, .40): m.box((x, y0 + .16, z0 + .13), (.075, .016, .085), 'iron', b=.004, M=rot(-.8))
    m.empties.update(seat_0=A([.34, -.17, 1.58]), seat_1=A([-.34, -.17, 1.58]))
    # fenders and steps
    m.sym = True; C_ = spline([(yf - .56, .62), (yf - .50, .86), (yf - .30, 1.035), (yf, 1.085), (yf + .32, 1.035), (yf + .56, .84), (yf + .72, .64), (yf + .84, .60)], 70); ac = np.linspace(-1, 1, 18); x0 = sp['track'] / 2; m.at('fender_fl', (x0, yf, 1.0)); m.grid(np.stack([np.stack([x0 + .02 + ac * .165, np.full(18, p), q + .018 * (1 - ac ** 4) - .030 * np.clip(np.abs(ac) - .88, 0, 1) / .12], 1) for p, q in C_]), 'fender', out=(x0, yf, .4), thick=.003, back='chassis'); m.at('body'); [m.tube([(.40, y_, .86), (x0 + .02, y_, z_)], .012, 'chassis', k=10) for y_, z_ in ((yf - .25, 1.03), (yf + .30, 1.02))]; m.at('board_l', (.70, -.42, .60)); m.box((.80, yf + 1.12, .585), (.30, .58, .028), 'steel', b=.004); m.at('body'); [m.sweep([(.42, y_, .92), (.66, y_, .60), (.92, y_, .575)], [(-.022, -.005), (.022, -.005), (.022, .005), (-.022, .005)], 'chassis', caps=True) for y_ in (yf + .92, yf + 1.32)]
    # chain drive
    jy, jz, sx = yr - 1.05, r + .22, x0 - .185; m.lathe([(0, -.02), (.085, -.02), (.092, -.008), (.092, .008), (.085, .02), (0, .02)], (sx, jy, jz), LEFT, 'iron', k=36); m.lathe([(.10, -.02), (.245, -.012), (.255, -.008), (.255, .008), (.245, .012), (.10, .02)], (sx, yr, r), LEFT, 'iron', k=72); m.tube([(0, jy, jz), (sx + .03, jy, jz)], .034, 'chassis', k=20)
    d = A([yr - jy, r - jz]); L = np.linalg.norm(d); base = math.atan2(d[1], d[0]); off = math.acos((.092 - .258) / L); loop = [A([jy, jz]) + .094 * A([math.cos(h), math.sin(h)]) for h in np.linspace(base + off, base + 2 * PI - off, 16)] + [A([yr, r]) + .258 * A([math.cos(h), math.sin(h)]) for h in np.linspace(base - off, base + off, 40)]; Q = dense(A(loop), .034)
    for i, q in enumerate(Q): n = Q[(i + 1) % len(Q)] - q; h = math.atan2(n[1], n[0]); m.box((sx, q[0], q[1]), (.040 if i % 2 else .028, .040, .024), 'iron', b=.004, M=rot(h), key=f'link{i % 2}')
    # dump body
    m.sym = False; b0, b1, bz, W, H = .22, 3.05, 1.17, 1.00, .56; m.at('dump_body', (0, b1 - .25, bz)); m.box((0, (b0 + b1) / 2, bz), (2 * W, b1 - b0, .05), 'paint2', b=.006); m.box((0, b0 + .015, bz + H / 2 + .06), (2 * W, .03, H + .14), 'paint2', b=.006); m.sym = True; m.box((W - .012, (b0 + b1) / 2, bz + H / 2), (.024, b1 - b0, H), 'paint2', b=.006); m.sweep([(W, b0, bz + H + .012), (W, b1, bz + H + .012)], rpoly([(-.035, -.022, .008), (.035, -.022, .008), (.035, .022, .008), (-.035, .022, .008)], 4), 'paint2', caps=True)
    for q in np.linspace(b0 + .06, b1 - .06, 7): m.box((W + .022, q, bz + H / 2), (.046, .055, H), 'paint2', b=.006); [m.lathe([(.013, 0), (.011, .006), (0, .010)], (W + .001, q + e, z), LEFT, 'paint2', k=12, key='riv') for e in (-.045, .045) for z in np.linspace(bz + .07, bz + H - .06, 6)]
    m.sym = False; [m.box((0, q, bz - .05), (2 * W * .96, .07, .06), 'paint2', b=.006) for q in np.linspace(b0 + .15, b1 - .15, 6)]; m.at('trunk', (0, b1, bz + H)); m.box((0, b1 - .012, bz + H / 2 + .01), (2 * W - .05, .024, H - .02), 'paint2', b=.006); [m.box((x, b1 + .014, bz + H / 2), (.055, .030, H - .04), 'paint2', b=.006) for x in (-.62, 0, .62)]; m.at('body'); m.sym = True; m.box((.36, (b0 + b1) / 2 + .1, bz - .115), (.08, b1 - b0 - .2, .07), 'chassis', b=.008); m.sym = False
    f = np.meshgrid(np.linspace(-1, 1, 70), np.linspace(0, 1, 90), indexing='ij'); rr_ = np.random.default_rng(8); nz = sum(np.sin(f[0] * a_ + f[1] * b_ + p_) * w_ for a_, b_, p_, w_ in zip(rr_.uniform(3, 30, 16), rr_.uniform(4, 40, 16), rr_.uniform(0, 6, 16), 1 / np.linspace(2, 9, 16))); m.at('load', (0, 1.6, bz)); m.grid(np.stack([f[0] * (W - .03), lerp(b0 + .04, b1 - .04, f[1]), bz + .20 + .30 * (1 - f[0] ** 2) * np.sin(f[1] * PI) ** .6 + nz * .012], -1), 'gravel', out=(0, 1.6, 0)); m.at('body')
    # tail lamp and plate
    m.at('tail_l', (.62, 3.02, .93)); m.lathe([(0, -.06), (.035, -.055), (.040, 0), (.043, .006), (.037, .012)], (.62, 3.02, .93), REAR, 'enamel', k=40); c.lens((.62, 3.02, .93), .036, .008, .008, 'light_tail', REAR); m.at('body'); m.tube([(.62, 2.98, .93), (.52, 2.94, .96), (.43, 2.90, .95)], .010, 'enamel', k=10, n=8); c.plates()

_m1 = cars.material
def _with_gravel(sp, ims, axles): f = _m1(sp, ims, axles); return lambda st: cars.MT.surface('gravel', 'iron', axles, dirty=1.6) if st == 'gravel' else f(st)
cars.material = _with_gravel

# 1925 Ford TT farm truck: the Model T's front end on a one-ton chassis, with a closed cab and a stake bed
car('ford_tt_truck', **like(gear(3.150, .385), track=1.422, susp='ford', trimst='leather', bright='nickel',
    body=dict(y0=-.52, belt=1.215, sill=.660, yc=.02, nr=6.0, rake=.0, bow=.008, fbow=.010, fcrown=.012, ra=.01, w=[(-1.8, .225), (-1.4, .290), (-.94, .375), (-.52, .555), (-.1, .610), (.6, .612)], prof=[(.45, .935), (.66, .955), (.9, .988), (1.1, .999), (1.215, 1.), (1.5, .994), (1.90, .980)], yr=[(.5, .360), (.66, .365), (.9, .372), (1.215, .375), (1.6, .372), (1.90, .362)],
        ztop=[(0, 1.870), (.5, 1.885), (1.1, 1.880), (1.9, 1.870)], crown=[(-.52, 1.895), (-.35, 1.930), (-.05, 1.942), (.20, 1.930), (.36, 1.890)], spine=(-.32, .20), nroof=2.8, insert=.22, ws=dict(z0=1.262, z1=1.790, x=.480, lean=.002, r=.014, frame='paint', wipers=()),
        doors=[dict(s0=.075, s1=.690, z0=.684, r=.026, win=dict(f=.050, a=.048, r=.018, t=.078, b=.040))], windows=[], rearwin=(.250, 1.400, 1.660, .025), beads=[(1.216, .012, .0050, 'paint', None, None, 0.)]),
    hood=dict(front=-1.490, rear=-.940, zb=.745, cowlz=.690, crown=[(-1.66, 1.140), (-1.490, 1.146), (-.940, 1.200), (-.52, 1.246)], shoulder=[(-1.66, .985), (-.940, 1.045), (-.52, 1.120)], n=[(-1.5, 2.5), (-.94, 2.5), (-.52, 3.0)], prof=[(.5, .935), (.7, .965), (.9, .992), (1.0, 1.), (1.3, 1.)], louvres=(6, -1.330, -1.090, .820, .985), latch=(-1.36, -1.04), hinge='enamel'),
    grille=dict(front=-1.572, rake=.0, r=.014, low=[(0, .640), (.12, .640), (.188, .652), (.212, .695)], open=[(0, .676), (.13, .676), (.164, .690), (.175, .730), (.180, .85), (.180, .980), (.165, 1.040), (.11, 1.085), (0, 1.098)], shell='enamel', bars=0, hbars=0, dish=.006, cap=-1.535, mascot='gauge'),
    lamp=dict(st='enamel', r=.100, depth=1.35, bullet=5., x=.330, y=-1.640, z=.985, bar=.835), bumper_f=None, tail=dict(x=.62, y=2.560, z=.760, r=.034, both=False, st='enamel', arm=(.52, 2.470, .800)), plate_f=(0, -1.690, .705), plate_f_to=(0, -1.640, .800), plate_r=(.36, 2.575, .800), plate_r_to=(.36, 2.500, .840),
    fender_f=dict(xo=[(0, .795), (.15, .812), (1, .812)], do=[(0, .020), (.12, .034), (.75, .036), (1, .010)]), fender_r=dict(xo=.812, xi=.600, do=[(0, .010), (.15, .034), (.85, .034), (1, .02)]), board=dict(x1=.812, y1=.420), frameside=(-.80, .380, .450, .660, None),
    frame=[(.33, -1.900, .555), (.335, -1.75, .590), (.345, -1.40, .600), (.38, -.70, .600), (.40, .10, .600), (.40, 1.0, .610), (.40, 1.7, .640), (.40, 2.560, .640)], tank=(-.08, .640, .30, .56, .16, 'enamel'), filler=(.20, -.08, .720, .02), exhaust=[(-.235, -.72, .49), (-.25, -.30, .42), (-.26, .3, .40), (-.27, .90, .40), (-.30, 1.30, .45), (-.33, 1.62, .53), (-.33, 1.95, .46), (-.33, 2.35, .42)], muffler=(-.26, .20, .40), gearbox=1.10,
    spares=[], wheel=dict(kind='wood', rim=.292, tw=.105, hub=.080, cap=.05, dish=.03, spokes=12, rimst='enamel'), blocks=54, tyretext='LONE STAR  CORD', tyresize='30 x 5', engine=dict(kind='inline', n=4, ohv=0, len=.42, zb=.690, h=.185, w=.160, radw=.33),
    cabin=dict(seats=[(-.055, 'bench')], floor=.688, floor_end=.30, z=.880, w=1.04, sx=.26, back=.46, wheel=dict(o=(.300, -.290, 1.215), tilt=.60, r=.200, spokes=4, lever=1), gauge=(0, 0, .085, .042, .020), dials='one', dst='garnish', dz=1.110, dh=.120, novisor=1),
    bed=(.460, 2.620, .800, .860, .560), visor=(.150, .070, .008), extras=(sun_visor, splash_apron, one_piece_core, stake_bed), dirty=1.5, colors=dict(body=0x15171a, fender=0x0c0c0d, accent=0x888070, wheel=0x6d4a28, wood=0x8d7d66, trim=0x1f1a16, liner=0x6d6250, garnish=0x141414, engine=0x4a4f4a, fade=.75), palette=[0x15171a, 0x2c3a2e, 0x3a2018, 0x24303a], plate=dict(no='T 71-440', state='TEXAS 1932 TRUCK', bg=(28, 34, 52), fg=(222, 212, 184)), marks=dict(badge=['T'], font='serif', size=.6, cap=['T']),
    tags=['truck', 'civilian', 'rural', '1920s', '1925'], zoom=1.12, notes='1925 Ford TT farm truck with stake bed, feed sacks and milk cans. trunk = tailgate.'))

# 1926 Mack AC: docks, rail yard and building sites
car('mack_ac', wb=3.960, track=1.640, wr=.500, builder=mack, bright='nickel', trimst='leather', fst='fender', open=True,
    body=dict(y0=-.85, belt=1.40, sill=1.10, yc=-.3, w=[(-3, .5), (3, .75)], prof=[(0, 1), (3, 1)], yr=[(0, 3.05), (1, 3.05), (2, 3.05), (3, 3.05)], ztop=[(0, 1.4), (6, 1.4)], crown=[(-1, 2.40), (0, 2.40)], doors=[{}]), hood=dict(front=-2.20, rear=-1.02, zb=.98, crown=[(-3, 1.4), (0, 1.75)], shoulder=[(-3, 1.2), (0, 1.5)]),
    frame=[(.40, -2.330, .900), (.42, -1.8, .905), (.44, -.6, .905), (.44, .8, .905), (.44, 2.0, .905), (.44, 2.950, .905)], frame_h=.170, susp='semi', springx=.52, gearbox=1.45, tank=(-.17, 1.200, .34, .62, .10, 'enamel'), filler=(.20, -.12, 1.24, .02), exhaust=[(-.26, -1.25, .85), (-.28, -.70, .74), (-.30, .2, .72), (-.30, 1.2, .72), (-.34, 1.8, .74), (-.36, 2.55, .72)], muffler=(-.30, .35, .72),
    plate_r=(.28, 3.030, .900), plate_r_to=(.28, 2.940, .900), plate_f=(0, -2.390, 1.060), plate_f_to=(0, -2.330, .960), spares=[], wheel=dict(kind='steel', rim=.415, tw=.150, hub=.105, cap=.075, dish=.055, spokes=10, caph=.050), drum=.21, blocks=90, tyretext='REPUBLIC  SOLID', tyresize='40 x 6',
    cabin=dict(gauge=(0, 0, .12, .05, .03), dials='one', seats=[(-.17, 'bench')]), colors=dict(body=0x2a3d2c, second=0x6b2a1a, fender=0x0d0d0e, accent=0xc9b27a, wheel=0x6b2a1a, wood=0x6d5a42, trim=0x231a14, garnish=0x141414, engine=0x333, fade=.7), dirty=1.6, palette=[0x2a3d2c, 0x1f2c3c, 0x5a2018, 0x4b4a3e], plate=dict(no='C 12-905', state='TEXAS 1932 TRUCK', bg=(28, 34, 52), fg=(222, 212, 184)), tags=['truck', 'industrial', 'heavy', '1920s', '1926'], zoom=1.55, sizes={'paint': 4096, 'trim': 4096, 'cabin': 2048},
    shots={'fq': ((-5.0, -7.2, 2.3), (0, .10, 1.10), 48), 'rq': ((5.4, 7.0, 2.6), (0, .3, 1.10), 48), 'side': ((12, 0, 1.5), (0, .2, 1.15), 58)}, notes='1926 Mack AC "Bulldog" chain-drive dump truck. dump_body tips about its own origin; trunk = tailgate, hinged at the top; hood lifts as one piece.')

if os.environ.get('QUICK'): # small pictures for checking shapes
    _shoot = cars.MT.shoot; cars.MT.shoot = lambda name, views, size=0, samples=0, ev=0.: _shoot(name, views, (660, 440), 10, ev)

if __name__ == '__main__':
    a = sys.argv[1:]; mode = a[1] if len(a) > 1 else 'draft'; shots = a[2].split(',') if len(a) > 2 else ['fq', 'rq']
    for n in (MINE if a[0] == 'all' else a[0].split(',')): cars.main(n, mode, shots)
