"""Signature pieces: classical stone, courthouse tower, theatre, depot, church, filling station."""
from masonry import *; from masonry import _bg; from bk import *; from walls import G, F_, H_, P_, ashlar, stone_sill; from trims import letters; from openings import frame, lights, pane, leaf, knob, hinges, church_window; from signs import neon_text, face, CELLS, cell_uv, PER, clock
from signtext import TEXTS; UPY = A([0, -1., 0])
# ------------------------------------------------------------------ classical stone
def column(p, h, r, order='doric', slot='stone', flutes=20):
    """Tapered shaft with entasis, real flutes. Origin at the centre of the base."""
    p.box(-r * 1.4, r * 1.4, -r * 1.4, r * 1.4, 0, r * .30, slot, .01, grime=.4); b = r * .3; p.lathe([(r * 1.36, b)] + [(r * 1.28 + r * .1 * math.sin(a), b + r * .12 - r * .12 * math.cos(a)) for a in np.linspace(0, np.pi, 8)] + [(r * 1.14, b + r * .28), (r * 1.10, b + r * .36), (r * 1.16, b + r * .42), (r * 1.12, b + r * .52), (r * 1.02, b + r * .56)], slot, seg=48, grime=.35); z0 = b + r * .56; cap = r * (1.25 if order == 'doric' else 1.0); z1 = h - cap; n = 34
    t = np.linspace(0, 1, n); prof = [(r * (1 - .16 * k ** 1.7), z0 + (z1 - z0) * k) for k in t]; fl = lambda a, z: 1 - .055 * np.clip(np.abs(np.sin(a * flutes / 2)), 0, 1) ** .6 * np.clip((z - z0 - r * .15) / (r * .2), 0, 1) * np.clip((z1 - r * .15 - z) / (r * .2), 0, 1); p.lathe(prof, slot, seg=flutes * 10, fn=fl, grime=.1); rt = r * .84
    if order == 'doric': p.lathe([(rt, z1), (rt * 1.06, z1 + r * .04), (rt * 1.06, z1 + r * .10), (rt, z1 + r * .13), (rt, z1 + r * .42), (rt * 1.06, z1 + r * .45), (rt * 1.06, z1 + r * .52), (rt * 1.12, z1 + r * .56), (rt * 1.38, z1 + r * .78), (rt * 1.42, z1 + r * .86)], slot, seg=48); p.box(-rt * 1.5, rt * 1.5, -rt * 1.5, rt * 1.5, z1 + r * .86, h, slot, .008, grime=.2)
    else:
        p.lathe([(rt, z1), (rt * 1.08, z1 + r * .05), (rt * 1.08, z1 + r * .12), (rt * 1.02, z1 + r * .16), (rt * 1.30, z1 + r * .42)], slot, seg=48, fn=lambda a, z: 1 + .05 * np.cos(a * 24) * (z > z1 + r * .2)); q = z1 + r * .44; p.box(-rt * 1.35, rt * 1.35, -rt * 1.15, rt * 1.15, q, q + r * .26, slot, .02); p.box(-rt * 1.5, rt * 1.5, -rt * 1.4, rt * 1.4, q + r * .30, h, slot, .012, grime=.2); p.box(-rt * 1.42, rt * 1.42, -rt * 1.32, rt * 1.32, q + r * .25, q + r * .32, slot, .008)
        for s in (-1, 1):                                                # volutes front and back
            for f in (-1, 1): a = np.linspace(0, 2 * np.pi * 2.6, 60); R = r * .36 * np.exp(-a * .135); cx, cz = s * rt * 1.36, q + r * .0; P = np.c_[cx + s * -1 * R * np.sin(a + np.pi) * -1, np.full(60, f * rt * 1.17), cz + R * np.cos(a)]; p.tube(P, np.maximum(R * .22, r * .02), slot, 8); p.at(cx, f * rt * 1.12, cz, R=rotx(90 if f < 0 else -90)).lathe([(r * .33, -r * .1), (r * .33, 0), (.001, 0)], slot, seg=24); p.stack.pop(); p.dome(cx, f * rt * 1.17, cz, r * .075, slot, 14, full=True)
            p.tube([(s * rt * 1.36, -rt * 1.1, q), (s * rt * 1.36, 0, q + r * .03), (s * rt * 1.36, rt * 1.1, q)], [r * .33, r * .25, r * .33], slot, 20)
        eg = np.linspace(-rt * 1.05, rt * 1.05, 7); [p.dome(x, f * rt * 1.16, q + r * .10, r * .085, slot, 12, h=r * .13, full=True) for x in eg for f in (-1, 1)]
    p.ucx(-r, r, -r, r, 0, h); p.socket('top', 0, 0, h)
for nm, h, r, o in (('column_doric_44', 4.4, .30, 'doric'), ('column_doric_36', 3.6, .25, 'doric'), ('column_ionic_80', 8.0, .46, 'ionic'), ('column_ionic_68', 6.8, .42, 'ionic'), ('column_ionic_56', 5.6, .36, 'ionic')): piece(nm, 'civic', 'column', meta=dict(height=h, radius=r, order=o), h=h, r=r, order=o)(column)
def pilaster(p, h, w=.62): p.box(-w / 2, w / 2, -.12, .0, .30, h - .5, 'stone', .008, grime=.1); p.box(-w / 2 - .08, w / 2 + .08, -.20, 0, 0, .18, 'stone', .01, grime=.4); p.mould(-w / 2 - .05, w / 2 + .05, [(0, 0), (.18, 0), (.18, .04), (.14, .07), (.12, .12), (0, .13)], 'stone', z=.18); p.mould(-w / 2, w / 2, [(0, 0), (.13, 0), (.15, .03), (.13, .06), (.13, .22), (.19, .32), (.19, .40), (.22, .42), (.22, .5), (0, .5)], 'stone', z=h - .5); p.socket('top', 0, 0, h)
for h in (3.6, 4.4, 8.0): piece(f'pilaster_stone_{round(h * 10)}', 'civic', 'pilaster', h=h)(pilaster)
ENT = [(0, 0), (.02, 0), (.02, .16), (.045, .17), (.045, .36), (.07, .38), (.09, .42), (.09, .44), (.03, .45), (.03, .82), (.07, .86), (.09, .90), (.09, 1.0), (.14, 1.03), (.42, 1.06), (.42, 1.20), (.46, 1.22), (.50, 1.29), (.55, 1.34), (.55, 1.38), (0, 1.4)]
def entablature(p, w=2.5, corner=False):
    """1.4 m high; architrave face is y=0, the cornice sticks out 0.55 m. Lies on columns or a wall."""
    if corner: pr = A(ENT); p.sweep([(0, .004, 0), (0, 0, 0), (.004, 0, 0)], np.c_[-pr[:, 0], pr[:, 1]], 'stone', ang=25, grime=.15); return
    x = w / 2; p.mould(-x, x, ENT, 'stone', ang=25, grime=.15); n = round(w / .1786); p.boxes([(-x + (i + .5) * w / n, -.115, .955) for i in range(n)], [[.10, .06, .09]], 'stone', .004); p.box(-x, x, .0, .6, .0, 1.38, 'stone', .003); p.poly([(-x, 0, 0), (-x, .6, 0), (x, .6, 0), (x, 0, 0)], 'stone'); p.socket('top', 0, 0, 1.4); p.socket('sign', 0, -.03, .635); p.ucx(-x, x, -.5, .6, 0, 1.4)
piece('entablature_stone', 'civic')(entablature); piece('entablature_stone_h', 'civic', 'half', w=1.25)(entablature); piece('entablature_stone_corner', 'civic', 'corner', corner=True)(entablature)
def pediment(p, w):
    """Stone gable for a portico of width w (outer faces of the entablature), 0.6 m deep, stands on the entablature."""
    x = w / 2 + .5; rise = w * .19; prof = [(0, 0), (0, .03), (.05, .06), (.05, .34), (.09, .38), (.20, .46), (.20, .54), (.24, .58), (.24, .62), (0, .62)]; T = lambda q: rise * (1 - abs(q) / x); xs = np.linspace(-w / 2, w / 2, 17); p.poly([(-w / 2 - .02, .0, 0), (w / 2 + .02, .0, 0), (0, .0, rise * .98)], 'stone'); p.poly([(w / 2, .6, 0), (-w / 2, .6, 0), (0, .6, rise)], 'stone')
    up = UPY; p.sweep([(-x, 0, 0), (0, 0, rise), (x, 0, 0)], [(a, b) for a, b in [(0, -.6), (0, .03), (.05, .06), (.05, .40), (.09, .43), (.17, .47), (.20, .54), (.24, .56), (.24, -.6)]], 'stone', up=up, ang=25, grime=.2); p.box(-w / 2 + .4, w / 2 - .4, .59, .6, 0, .02, 'stone', .002)
    R = rise * .40; p.at(0, -.0, rise * .40, R=rotx(90)).lathe([(R * .72, 0), (R * .72, .05), (R * .62, .09), (R * .54, .05), (R * .2, .03), (.001, .06)], 'stone', seg=40); p.stack.pop()
    for s in (-1, 1): t = np.linspace(0, 1, 18); P = np.c_[s * (R * .8 + t * w * .20), np.full(18, -.03), rise * .40 - .3 * R * np.sin(t * 5) * (1 - t) - t * rise * .22]; p.tube(P, .055 * (1 - .75 * t) + .01, 'stone', 10); [p.dome(P[i, 0], -.05, P[i, 2] + .05 * (-1) ** i, .05 * (1 - .5 * t[i]), 'stone', 10, h=.09, full=True) for i in range(1, 17, 2)]
    p.ucx(-w / 2, w / 2, -.4, .6, 0, rise * .6); p.socket('flag', 0, .3, rise + .3)
for w in (5, 7.5, 10, 12.5, 15): piece(f'pediment_stone_{int(w * 10):03d}', 'civic', 'hero', meta=dict(width=w), w=w)(pediment)
def balustrade(p, w=2.5):
    p.box(-w / 2, w / 2, -.02, .26, 0, .22, 'stone', .01, grime=.4); p.mould(-w / 2, w / 2, [(-.27, 0), (.04, 0), (.06, .03), (.06, .10), (.04, .13), (-.27, .13), (-.29, .10), (-.29, .03)], 'stone', y=0, z=.90, grime=.4); n = round((w - .3) / .23); [p.lathe([(.07, .22), (.07, .27), (.045, .30), (.05, .33), (.082, .44), (.075, .52), (.04, .68), (.045, .72), (.06, .75), (.05, .79), (.07, .82), (.07, .90)], 'stone', (i - (n - 1) / 2) * .23, .12, 0, 18, grime=.2) for i in range(n)]
    for s in (-1, 1): p.box(s * w / 2 - (.15 if s > 0 else 0), s * w / 2 + (0 if s > 0 else .15), -.01, .25, .2, .92, 'stone', .008)
    p.ucx(-w / 2, w / 2, 0, .25, 0, 1.03)
piece('ashlar_balustrade', 'parapet', 'civic')(balustrade); piece('ashlar_balustrade_h', 'parapet', 'civic', 'half', w=1.25)(balustrade)
def ash_par(p, w=2.5):
    R = [(a, b, k * .5, k * .5 + .5) for k in (0, 1) for a, b in (((-w / 2, 0), (0, w / 2)) if k else ((-w / 2, -w / 6), (-w / 6, w / 6), (w / 6, w / 2)))]; R = A(R); g = grime_fn((), False, 1.0); stones(p, np.c_[R[:, 0] + .003, R[:, 1] - .003, R[:, 2] + .003, R[:, 3] - .003], 'stone', depth=.05, nu=8, nv=5, arris=.004, rough=.0009, grime=g); mortar(p, -w / 2, w / 2, 0, 1.0, (), -.006, g, slot='stone'); p.ucx(-w / 2, w / 2, 0, .3, 0, 1.2); p.socket('top', 0, 0, 1.2); p.mould(-w / 2, w / 2, [(-.33, 0), (.05, 0), (.07, .03), (.07, .13), (.0, .2), (-.33, .2)], 'stone', z=1.0, grime=.4)
piece('ashlar_parapet', 'parapet', 'ashlar')(ash_par); piece('ashlar_parapet_h', 'parapet', 'ashlar', 'half', w=1.25)(ash_par)
piece('stone_urn', 'civic', 'finial')(lambda p: (p.box(-.2, .2, -.2, .2, 0, .15, 'stone', .01), p.lathe([(.12, .15), (.06, .22), (.07, .27), (.05, .30), (.16, .42), (.21, .56), (.20, .66), (.13, .70), (.17, .74), (.17, .78), (.08, .84), (.04, .92), (.06, .96), (.001, 1.02)], 'stone', seg=32, grime=.4)))
def eagle(p):
    """Stone eagle with half-spread wings, 1.6 m wide."""
    s_ = 'stone'; p.box(-.45, .45, -.18, .22, 0, .16, s_, .015); p.lathe([(.10, .16), (.17, .30), (.20, .48), (.17, .66), (.11, .78), (.09, .86), (.10, .92), (.085, .98), (.03, 1.03), (.001, 1.035)], s_, 0, 0, 0, 24); p.bar((0, -.08, .93), (0, -.20, .89), .035, .05, s_, .012); p.bar((0, -.19, .90), (0, -.215, .85), .025, .035, s_, .01)
    for s in (-1, 1):
        for k in range(3):
            for i in range(9): t = i / 8; a = math.radians(62 - 34 * t + k * 5); L = (.62 - .13 * k) * (1 - .25 * abs(t - .3)); x0 = s * (.12 + .50 * t * (1 - .18 * k)); z0 = .74 + .22 * math.sin(t * 2.2) - k * .035; p.bar((x0, .05 - .025 * k, z0), (x0 + s * L * math.cos(a) * .65, .10 - .025 * k, z0 - L * math.sin(a)), .085, .026, s_, .010, up=UPY)
        p.tube([(s * .10, .02, .74), (s * .34, .02, .95), (s * .62, .04, .93), (s * .72, .06, .80)], [.07, .06, .05, .03], s_, 12); p.lathe([(.03, .10), (.06, .18), (.07, .30)], s_, s * .09, -.04, 0, 12)
    for i in range(5): p.bar((0 + (i - 2) * .05, .10, .40), ((i - 2) * .09, .16, .10), .06, .025, s_, .008, up=UPY)
piece('stone_eagle', 'civic', 'hero')(eagle)
def lamp_standard(p, bronze='bronze'): p.box(-.22, .22, -.22, .22, 0, .12, 'stone', .01); p.lathe([(.19, .12), (.17, .2), (.09, .32), (.11, .4), (.07, .5), (.055, 1.1), (.075, 1.2), (.05, 1.3), (.045, 2.1), (.08, 2.2), (.05, 2.28)], bronze, seg=20, fn=lambda a, z: 1 + .06 * np.cos(a * 8) * (z > .5) * (z < 1.1)); [(p.tube([(0, 0, 2.0), (s * .2, 0, 1.92), (s * .38, 0, 2.02), (s * .38, 0, 2.12)], .018, bronze, 10), p.lathe([(.05, 0), (.07, .04)], bronze, s * .38, 0, 2.1, 16), p.dome(s * .38, 0, 2.26, .13, 'bulb', 20, full=True)) for s in (-1, 1)]; p.lathe([(.06, 2.28), (.08, 2.33)], bronze, seg=16); p.dome(0, 0, 2.52, .17, 'bulb', 22, full=True); p.ucx(-.2, .2, -.2, .2, 0, 2.6); p.socket('lamp', 0, 0, 2.5)
piece('lamp_standard_bronze', 'civic', 'lamp')(lamp_standard)
# ------------------------------------------------------------------ courthouse clock tower
def tower(p):
    """5 x 5 m stage, clock stage, belfry, copper dome. 17 m high. Origin at the centre of its base."""
    s_ = 'stone'
    for a in range(4):
        with p.at(*(rotz(a * 90) @ A([0, -2.5, 0])), a * 90):
            stones(p, [(x0 + .004, x1 - .004, z * .4 + .004, z * .4 + .396) for z in range(9) for x0, x1 in ([(-2.5 + i * .8333, -2.5 + (i + 1) * .8333) for i in range(6)] if z % 2 else [(-2.5, -2.0833)] + [(-2.0833 + i * .8333, -2.0833 + (i + 1) * .8333) for i in range(5)] + [(2.0833, 2.5)])], s_, out=0, depth=.05, nu=5, nv=4, arris=.006); _bg(p, [(-2.49, .012, 0), (2.49, .012, 0), (2.49, .012, 3.6), (-2.49, .012, 3.6)], [[0, 1, 2, 3]], 'mortar', None); p.mould(-2.5, 2.5, [(0, 0), (.05, .02), (.10, .10), (.32, .16), (.32, .30), (.38, .36), (.38, .40), (0, .46)], s_, z=3.4, ang=25, grime=.3)
        with p.at(*(rotz(a * 90) @ A([0, -2.0, 3.86])), a * 90):
            p.box(-2., 2., 0, .3, 0, 3.0, s_, .01); [p.box(s * 1.75 - .25, s * 1.75 + .25, -.12, 0, 0, 2.7, s_, .012) for s in (-1, 1)]; p.at(0, -.005, 1.5); clock_static(p, 2.0); p.stack.pop(); p.mould(-2.0, 2.0, [(0, 0), (.14, .02), (.14, .14), (.40, .20), (.40, .34), (.46, .40), (.46, .44), (0, .5)], s_, z=2.7, ang=25, grime=.3)
        with p.at(*(rotz(a * 90) @ A([0, -1.6, 7.06])), a * 90):
            p.box(-1.6, 1.6, 0, .35, 0, .5, s_, .01); [p.box(s * 1.32 - .28, s * 1.32 + .28, 0, .5, .5, 2.9, s_, .012) for s in (-1, 1)]; th = np.linspace(0, np.pi, 18); [(p.poly([(1.04 * math.cos(u), .0, 1.9 + 1.04 * math.sin(u) * .95), (1.04 * math.cos(v), .0, 1.9 + 1.04 * math.sin(v) * .95), (1.04 * math.cos(v), 0, 3.0), (1.04 * math.cos(u), 0, 3.0)][::-1], s_), p.poly([(1.04 * math.cos(u), 0, 1.9 + 1.04 * math.sin(u) * .95), (1.04 * math.cos(v), 0, 1.9 + 1.04 * math.sin(v) * .95), (1.04 * math.cos(v), .5, 1.9 + 1.04 * math.sin(v) * .95), (1.04 * math.cos(u), .5, 1.9 + 1.04 * math.sin(u) * .95)], s_)) for u, v in zip(th, th[1:])]
            for z in np.arange(.6, 2.75, .13): w = 1.0 if z < 1.9 else math.sqrt(max(.01, 1.0 - ((z - 1.9) / .95) ** 2)); p.boxes([[0, .22, z]], [[2 * w, .16, .018]], 'metal_trim', .002, grain=0, R=rotx(35)[None])
            p.mould(-1.6, 1.6, [(0, 0), (.06, .02), (.08, .10), (.30, .16), (.30, .28), (.35, .34), (0, .40)], s_, z=2.95, ang=25, grime=.3)
    p.box(-2.49, 2.49, -2.49, 2.49, 3.70, 3.84, s_, .01); p.box(-2, 2, -2, 2, 6.9, 7.1, s_, .01); p.box(-1.6, 1.6, -1.6, 1.6, 10.2, 10.38, s_, .01)
    t = np.linspace(0, 1, 16); pr = [(1.62 * math.cos(k * 1.45) ** .85, 10.7 + 2.3 * math.sin(k * 1.45)) for k in t]; p.lathe([(1.62, 10.36), (1.62, 10.7)], 'copper', seg=48); p.lathe(pr, 'copper', seg=96, fn=lambda a, z: 1 + .014 * (np.abs(np.cos(a * 8)) > .985)); p.lathe([(.42, 12.9), (.42, 13.1), (.34, 13.14), (.30, 13.9), (.40, 13.96), (.40, 14.05), (.25, 14.3), (.05, 14.6), (.04, 15.6), (.001, 16.8)], 'copper', seg=20); [p.box(.3 * math.cos(a) - .02, .3 * math.cos(a) + .02, .3 * math.sin(a) - .02, .3 * math.sin(a) + .02, 13.1, 13.95, 'metal_trim', .003) for a in np.linspace(0, 2 * np.pi, 9)[:-1]]; p.dome(0, 0, 15.6, .10, 'gilt', 16, full=True); p.ucx(-2.5, 2.5, -2.5, 2.5, 0, 3.8); p.ucx(-2, 2, -2, 2, 3.8, 7.1); p.ucx(-1.6, 1.6, -1.6, 1.6, 7.1, 11.5)
def clock_static(p, d):
    r = d / 2; p.at(0, 0, 0, R=rotx(90)).lathe([(r + .1, 0), (r + .1, .08), (r + .02, .13), (r - .03, .06)], 'bronze', seg=56); p.stack.pop(); u, v, w, h = CELLS['clock_face']['uv']; o = p.cur; face(p, -r, r, -r, r, -.05, 'decals', (u, 1 - v - h, w, h))
    for a, l, wd in ((305, .55, .05), (60, .82, .035)): t = math.radians(a); q = A([math.sin(t), 0, math.cos(t)]); p.bar(q * -.12 * r + (0, -.075, 0), q * l * r + (0, -.075, 0), wd * d, .008, 'iron', .001, up=UPY)
piece('clock_tower_courthouse', 'civic', 'hero', notes='17 m; stands on a flat roof or a 5 m square')(tower)
# ------------------------------------------------------------------ theatre
def marquee(p, t='PALACE', film=('THE LONG DUSTY ROAD', 'VERA LANE · NEWSREEL'), w=7.5, out=2.6):
    """Box marquee with milk-glass letter panels, chaser bulbs and neon. Origin on the wall, z=0 is its underside."""
    x = w / 2; H = 1.15; m = 'metal_trim'; p.box(-x, x, -out, 0, .0, .06, 'tin_ceiling', .004); p.box(-x + .1, x - .1, -out + .1, 0, .06, H + .1, m, .01); P = [(-x, 0, 0), (-x, -out, 0), (x, -out, 0), (x, 0, 0)]
    lo = [(0, 0), (-.03, 0), (-.08, .03), (-.08, .10), (-.03, .13), (-.03, .17), (0, .17)]; p.sweep(P, lo, m, ang=25); p.sweep([(a, b, H - .02) for a, b, _ in P], [(0, 0), (-.03, 0), (-.03, .04), (-.09, .07), (-.09, .16), (-.04, .19), (-.04, .24), (0, .24)], m, ang=25)
    def panel(L):
        p.box(-L / 2 + .03, L / 2 - .03, .0, .02, .17, H - .02, 'milk', .002)
        for z in (.18, .50, .82, H - .03): p.box(-L / 2 + .03, L / 2 - .03, -.022, -.004, z - .008, z + .008, m, .001)
        n = max(2, round(L / 1.25)); [p.box(-L / 2 + L * i / n - .02, -L / 2 + L * i / n + .02, -.025, .0, .17, H - .02, m, .003) for i in range(n + 1)]
        for zz, c in ((.10, 1), (H + .09, 0)): k = round(L / .13); [p.dome(-L / 2 + (i + .5) * L / k, -.085, zz - (.035 if c else -.0), .022, 'bulb', 8, full=True) for i in range(k)]
    with p.at(0, -out, 0): panel(w); letters(p, film[0], 0, -.004, .56, .25, 'letter_black', .012, 'black', .22); letters(p, film[1], 0, -.004, .235, .25, 'letter_black', .012, 'black', .10)
    for s, a in ((-1, 270), (1, 90)):
        with p.at(s * x, -out / 2, 0, a): panel(out); letters(p, 'VERA LANE', 0, -.004, .56, .20, 'letter_black', .012, 'black', .10); letters(p, 'COOL INSIDE', 0, -.004, .245, .17, 'letter_red', .012, 'black', .08)
    n = 7; [p.dome(-x + (i + .5) * w / n, -(j + .5) * out / 4, -.005, .04, 'bulb', 10, full=True) for i in range(n) for j in range(4)]
    with p.at(0, -out + .06, H + .24): W = len(t) * .7 * .62 * 1.36 + .3; p.box(-W / 2, W / 2, 0, .12, 0, .98, m, .03); neon_text(p, t, 0, -.001, .14, .7, 'neon_red'); 
    for s in (-1, 1): p.tube([(s * (x - .5), -out + .4, H + .15), (s * (x - .5), 0, H + 2.4)], .016, 'iron', 8)
    p.ucx(-x, x, -out, 0, 0, H + .2); p.socket('light', 0, -out / 2, -.2)
mat('milk', None, 1., color='ece6d6', rough=.35, night=5., emit='ffdfa8'); mat('letter_black', None, 1., color='15130f', rough=.5); mat('letter_red', None, 1., color='8e2318', rough=.5)
piece('theatre_marquee_palace', 'theatre', 'hero', meta=dict(text='PALACE'))(marquee); piece('theatre_marquee_jazz', 'theatre', 'hero', meta=dict(text='ELM STREET JAZZ HALL'), t='JAZZ HALL', film=('LILA FONTAINE', 'AND HER ORCHESTRA NIGHTLY'))(marquee); piece('theatre_marquee_small', 'theatre', meta=dict(text=''), w=5., out=2.0, film=('TONIGHT', 'DANCING · 25¢'), t='DANCE')(marquee)
def blade_theatre(p, t='PALACE'):
    """Great vertical sign, 9 m, with stepped crown, for the theatre front."""
    H = 8.4; d = .22; y0, y1 = -1.75, -.45; m = 'metal_trim'; p.box(-d, d, y0, y1, 0, H, m, .02)
    for k, (a, b) in enumerate(((.12, .5), (.26, .45), (.42, .4))): p.box(-d + .03 * k, d - .03 * k, y0 + a, y1 - a, H + sum((.5, .45, .4)[:k]), H + sum((.5, .45, .4)[:k + 1]), m, .02)
    p.dome(0, (y0 + y1) / 2, H + 1.42, .16, 'bulb', 20, full=True); p.lathe([(.10, 0), (.32, .4), (.30, .5)], m, 0, (y0 + y1) / 2, -.5, 20)
    for s, a in ((-1, 270), (1, 90)):
        with p.at(s * d, (y0 + y1) / 2, 0, a):
            p.box(-.45, .45, -.02, 0, .35, H - .35, 'sign_red', .006); neon_text(p, t, 0, -.022, H - .55, .92, 'neon_gold', vertical=True)
            for q in (.52, .58): p.tube([(-q, -.03, .15), (-q, -.03, H - .15), (q, -.03, H - .15), (q, -.03, .15)], .010, 'neon_red', 8)
            k = 44; [p.dome(sx * .63, -.01, .1 + (i + .5) * (H - .2) / k, .024, 'bulb', 8, full=True) for sx in (-1, 1) for i in range(k)]
    for z in (.8, 4.2, 7.6): p.box(-.05, .05, y1, 0, z - .06, z + .06, 'iron', .005)
    [p.tube([(0, -1.1, H + .6), (s * 1.6, 0, H + 1.8)], .008, 'iron', 6) for s in (-1, 1)]; p.ucx(-d, d, y0, y1, 0, H)
piece('theatre_blade_palace', 'theatre', 'hero', notes='Hang it above the marquee, 10 m tall')(blade_theatre)
def ticket(p):
    """Octagonal box office."""
    r = .75; n = 8
    for i in range(n):
        a = 360 / n * i; L = 2 * r * math.tan(math.pi / n)
        with p.at(*(rotz(a) @ A([0, -r, 0])), a):
            p.box(-L / 2, L / 2, 0, .04, 0, .12, 'marble', .004); fr = frame(p, -L / 2, L / 2, .12, 1.05, 0, .04, .06, 'bronze'); p.box(fr[0], fr[1], .015, .03, fr[2], fr[3], 'marble_black', .002); p.mould(-L / 2, L / 2, [(-.05, 0), (.05, 0), (.06, .02), (.04, .05), (-.05, .05)], 'bronze', z=1.05)
            if i != 4: p.box(-L / 2, -L / 2 + .025, 0, .035, 1.1, 2.2, 'bronze', .003); p.box(L / 2 - .025, L / 2, 0, .035, 1.1, 2.2, 'bronze', .003); pane(p, (-L / 2 + .02, L / 2 - .02, 1.1, 2.2), .018)
            p.mould(-L / 2, L / 2, [(0, 0), (.04, 0), (.06, .05), (.06, .12), (.10, .18), (.10, .24), (0, .26)], 'bronze', z=2.2, ang=25); [p.dome(-L / 2 + (j + .5) * L / 4, -.07, 2.29, .018, 'bulb', 8, full=True) for j in range(4)]
    p.lathe([(r * 1.1, 2.44), (r * .7, 2.62), (.15, 2.78), (.001, 2.8)], 'bronze', seg=24); p.lathe([(r, .03), (.001, .03)], 'hextile'); face(p, -.17, .17, 1.35, 1.47, -r - .004, 'signs', cell_uv(TEXTS.index('PALACE'))); p.ucx(-r, r, -r, r, 0, 2.7)
piece('theatre_ticket_booth', 'theatre', 'hero')(ticket)
def deco_pier(p, h=8.0): 
    """Fluted cream terracotta pier with a stepped, lit cap."""
    n = 5; w = .9; p.box(-w / 2, w / 2, -.10, 0, 0, .6, 'marble_black', .008); [p.sweep([(-w / 2 + (i + .5) * w / n, -.06, .6), (-w / 2 + (i + .5) * w / n, -.06, h - .7)], [(w / n / 2 * math.cos(a), .12 * math.sin(a)) for a in np.linspace(0, np.pi, 9)], 'terracotta', up=UPY) for i in range(n)]; p.box(-w / 2, w / 2, -.06, 0, .6, h - .7, 'terracotta', .003)
    for z in np.arange(.6, h - .7, .9): p.box(-w / 2 - .002, w / 2 + .002, -.05, -.0, z - .003, z + .003, 'mortar', .001)
    for k in range(4): p.box(-w / 2 + .1 * k, w / 2 - .1 * k, -.26 + .04 * k, 0, h - .7 + .28 * k, h - .7 + .28 * (k + 1), 'terracotta', .012)
    p.at(0, -.26, h - .15, R=rotx(90)).lathe([(.22, 0), (.22, .02), (.16, .04), (.12, .02), (.07, .05), (.001, .06)], 'terracotta', seg=30, fn=lambda a, z: 1 + .06 * np.cos(a * 10)); p.stack.pop()
piece('theatre_pier', 'theatre')(deco_pier); piece('theatre_pier_120', 'theatre', h=12.0)(deco_pier); piece('theatre_pier_44', 'theatre', h=4.4)(deco_pier)
# ------------------------------------------------------------------ depot
def eave_bracket(p, out=1.6, h=1.5):
    """Heavy timber knee brace under a depot eave."""
    s_ = 'trim'; p.box(-.08, .08, -.16, 0, -h - .1, 0, s_, .015, grain=2); p.box(-.08, .08, -out, 0, -.2, 0, s_, .015, grain=1); t = np.linspace(0, np.pi / 2, 14); C_1 = np.c_[np.zeros(14), -.10 - (out - .3) * (1 - np.cos(t)), -h + (h - .15) * np.sin(t)]; [p.bar(a, b, .12, .16, s_, .012) for a, b in zip(C_1, C_1[1:])]; p.dome(0, -out - .01, -.1, .06, s_, 12, full=True); p.bolts([(-.08, -.08, z) for z in (-.3, -h + .1)], 'iron', .02, .012, out=(-1, 0, 0)); p.bolts([(.08, -.08, z) for z in (-.3, -h + .1)], 'iron', .02, .012, out=(1, 0, 0))
piece('depot_bracket', 'depot')(eave_bracket)
def depot_bay(p, h=3.6):
    """Telegrapher's bay window: three sides, 2.5 m wide, sticks out 0.75 m; replaces a wall bay."""
    s_ = 'trim'; di, o = .72, .75; P = [(-1.25, 0), (-di, -o), (di, -o), (1.25, 0)]
    for (a, b), (c, d) in zip(P, P[1:]):
        L = math.hypot(c - a, d - b); an = math.degrees(math.atan2(d - b, c - a))
        with p.at(a, b, 0, an):
            n = max(1, round(L / .55)); u = L / n; p.box(0, L, 0, .10, 0, .16, s_, .004, grain=0, grime=.4)
            for i in range(n): fr = frame(p, i * u, (i + 1) * u, .16, .85, 0, .05, .08, 'door_paint'); p.box(fr[0], fr[1], .02, .04, fr[2], fr[3], 'door_paint', .002, grain=0)
            p.mould(0, L, [(-.1, 0), (.05, 0), (.055, .03), (-.1, .05)], s_, z=.85); m = max(1, round(L / .75)); v = L / m
            for i in range(m): fr = frame(p, i * v + .03, (i + 1) * v - .03, 1.72, 2.55, .02, .05, .045, s_); lights(p, fr, .035, 2, 2, s_, node=f'window_t{int(an)}_{i}'); fr = frame(p, i * v + .03, (i + 1) * v - .03, .9, 1.75, .05, .08, .045, s_, bot=.07); lights(p, fr, .065, 1, 1, s_, node=f'window_b{int(an)}_{i}'); p.box(i * v - .03, i * v + .03, 0, .1, .9, 2.55, s_, .004)
            p.box(0, L, 0, .1, 2.55, h, s_, .003, grain=0); p.mould(0, L, [(0, 0), (.05, 0), (.07, .05), (.07, .12), (0, .14)], s_, z=2.55)
    p.poly([(x, y, .85) for x, y in P], 'darkwood'); p.poly([(x, y, h - .02) for x, y in P][::-1], s_); p.poly([(x, y, h) for x, y in P], 'galv'); p.socket('top', 0, 0, h); p.ucx(-1.0, 1.0, -.75, .1, 0, .9); p.ucx(-1.25, 1.25, -.4, .29, 2.6, h)
piece('depot_bay', 'depot', 'hero', notes='3.6 m storey')(depot_bay)
def platform_canopy(p, w=5., out=3.6, h=3.6):
    """Butterfly platform roof on riveted steel posts, one 5 m section; runs along x."""
    s_ = 'metal_trim'; p.box(-.10, .10, -.10, -.08, 0, h, s_, .002); p.box(-.10, .10, .08, .10, 0, h, s_, .002); p.box(-.008, .008, -.09, .09, 0, h, s_, .001); p.box(-.25, .25, -.25, .25, 0, .35, 'concrete', .02, grime=.5); p.bolts([(x, -.10, z) for x in (-.06, .06) for z in np.arange(.5, h - .3, .15)], s_, .012, .008); p.bolts([(x, .10, z) for x in (-.06, .06) for z in np.arange(.5, h - .3, .15)], s_, .012, .008, out=(0, 1, 0))
    for s in (-1, 1):
        t = np.linspace(0, np.pi / 2, 10); C_1 = np.c_[np.zeros(10), s * (.10 + 1.3 * (1 - np.cos(t))), h - 1.2 + 1.25 * np.sin(t)]; [p.bar(a, b, .05, .09, s_, .004) for a, b in zip(C_1, C_1[1:])]; p.bar((0, 0, h), (0, s * out / 2, h + .28), .07, .16, s_, .004)
        for q in np.linspace(.15, 1, 5): p.box(-w / 2, w / 2, s * out / 2 * q - .04, s * out / 2 * q + .04, h + .28 * q + .03, h + .28 * q + .17, 'trim', .004, grain=0)
        L = math.hypot(out / 2, .28); an = math.degrees(math.atan2(.28, out / 2)); p.at(0, 0, h + .18, rot=0 if s > 0 else 180); p.at(0, 0, 0, R=rotx(an)); p.boxes([(0, (i + .5) * L / 13, 0) for i in range(13)], [[w, L / 13 - .003, .022]], 'trim', .002, grain=0); p.box(-w / 2, w / 2, 0, L, .012, .022, 'tar', .002); p.stack.pop(); p.stack.pop(); p.box(-w / 2, w / 2, s * out / 2 - .015, s * out / 2 + .015, h + .20, h + .52, s_, .004)
    p.ucx(-.12, .12, -.12, .12, 0, h); p.ucx(-w / 2, w / 2, -out / 2, out / 2, h + .1, h + .4)
piece('depot_platform_canopy', 'depot', 'hero')(platform_canopy)
# ------------------------------------------------------------------ church
def steeple(p, spire=6.5):
    """Square belfry and shingled spire on a 2.5 m base; 11 m. Origin on the ridge or tower top, centred."""
    s_ = 'siding'; b = 1.25
    from walls import clap, casing
    for a in range(4):
        with p.at(*(rotz(a * 90) @ A([0, -b, 0])), a * 90): clap(p, 1.2, 2.5); 
        with p.at(*(rotz(a * 90) @ A([0, -b + .1, 1.2])), a * 90):
            p.mould(-b + .1, b - .1, [(0, 0), (.12, 0), (.14, .04), (.14, .08), (0, .14)], 'trim'); [p.box(s * 1.0 - .15, s * 1.0 + .15, -.02, .14, .1, 2.4, 'trim', .006, grain=2) for s in (-1, 1)]; p.box(-.9, .9, 0, .1, .1, .55, 'trim', .004, grain=0)
            for z in np.arange(.65, 2.25, .12): w = .85 if z < 1.6 else math.sqrt(max(.02, .72 - (z - 1.6) ** 2)); p.boxes([[0, .10, z]], [[2 * w, .15, .016]], 'trim', .002, grain=0, R=rotx(38)[None])
            t = np.linspace(0, np.pi, 17); [p.poly([(.85 * math.cos(v), .0, 1.6 + .85 * math.sin(v)), (.85 * math.cos(u), .0, 1.6 + .85 * math.sin(u)), (.85 * math.cos(u), 0, 2.5), (.85 * math.cos(v), 0, 2.5)], 'trim') for u, v in zip(t, t[1:])]; p.mould(-b + .1, b - .1, [(0, 0), (.05, 0), (.07, .05), (.20, .09), (.20, .16), (.24, .22), (0, .25)], 'trim', z=2.4, ang=25)
    p.sockets.clear(); p.cols.clear(); p.box(-1.15, 1.15, -1.15, 1.15, 3.66, 3.86, 'trim', .01); z0 = 3.84; q = p.r; n = round(math.hypot(spire, 1.35) / .15)
    for a in range(8):
        an = a * 45; r1 = 1.30; L = math.hypot(spire, r1); tilt = math.degrees(math.atan2(spire, r1))
        with p.at(0, 0, z0, an):
            with p.at(0, -r1, 0, R=rotx(tilt)):
                hw = r1 * math.tan(math.pi / 8); C = []
                for j in range(n):
                    s = j * L / n; w = hw * (1 - (s + .05) / L); k = max(1, round(2 * w / .13)); C += [(-w + (i + .5) * 2 * w / k, s + .13, .010, 2 * w / k - .004) for i in range(k)]
                C = A(C); p.boxes(C[:, :3], np.c_[C[:, 3], np.full(len(C), .27), np.full(len(C), .010)], 'cedar', .002, grain=1, R=np.tile(rotx(-2.0), (len(C), 1, 1))); p.poly([(-hw, 0, .0), (hw, 0, .0), (0, L, .0)], 'cedar')
    p.dome(0, 0, z0 + spire, .10, 'gilt', 18, full=True); p.box(-.03, .03, -.02, .02, z0 + spire, z0 + spire + 1.0, 'gilt', .006); p.box(-.25, .25, -.02, .02, z0 + spire + .58, z0 + spire + .64, 'gilt', .006); bell(p, 0, 0, 2.2, .42); p.ucx(-b, b, -b, b, 0, z0); p.ucx(-.6, .6, -.6, .6, z0, z0 + spire * .6)
def bell(p, x, y, z, r): p.lathe([(r, -r * 1.05), (r * .98, -r * .98), (r * .72, -r * .62), (r * .58, -r * .2), (r * .50, .1 * r), (r * .3, .22 * r), (.001, .25 * r)], 'bronze', x, y, z, 32); p.lathe([(r * .55, -r * .2), (r * .93, -r * 1.05)][::-1], 'bronze', x, y, z, 32); p.box(x - r * 1.6, x + r * 1.6, y - .06, y + .06, z + r * .2, z + r * .45, 'rawwood', .008); p.dome(x, y, z - r * .95, r * .13, 'iron', 14, full=True)
piece('steeple', 'church', 'hero', notes='2.5 x 2.5 m base, 11.5 m to the cross')(steeple)
def rose(p, r=.7): 
    p.at(0, 0, 0, R=rotx(90)).lathe([(r + .16, 0), (r + .16, .03), (r + .10, .05), (r + .02, .04), (r - .02, .0), (r - .02, -.06)], 'trim', seg=48); p.stack.pop(); t = np.linspace(0, 2 * np.pi, 33); o = p.cur; p.node('window_rose', 0, .03, 0); k = np.linspace(.001, r, 6); P = np.stack([np.c_[q * np.sin(t), np.full(33, -.02), q * np.cos(t)] for q in k], 1); p.grid(P, 'stained', uv=np.stack([.5 + .22 * P[..., 0] / r, .60 + .08 * P[..., 2] / r], -1), flip=True); p.cur = o
    for a in np.arange(0, 2 * np.pi, np.pi / 4): p.bar((.18 * math.sin(a), -.03, .18 * math.cos(a)), (r * math.sin(a), -.03, r * math.cos(a)), .035, .05, 'trim', up=UPY)
    p.at(0, -.03, 0, R=rotx(90)).lathe([(.20, -.03), (.20, .03), (.15, .03), (.15, -.03)], 'trim', seg=30); p.stack.pop()
piece('church_rose', 'church', notes='1.4 m round window set on a gable')(rose)
piece('church_cross', 'church')(lambda p: (p.box(-.06, .06, -.05, .05, 0, 1.6, 'trim', .008, grain=2), p.box(-.42, .42, -.05, .05, 1.02, 1.14, 'trim', .008, grain=0)))
# ------------------------------------------------------------------ filling station and tourist court
def station_canopy(p, w=5., d=5., h=3.0):
    """Drive-under canopy on two brick piers, hipped tile look with neon edge. Origin on the wall, reaches 5 m to -Y."""
    for s in (-1, 1):
        for a in range(4):
            with p.at(s * (w / 2 - .45), -d + .55, 0, a * 90): stones(p, [(u + .004, v - .004, i * C_ + .004, (i + 1) * C_ - .004) for i in range(42) for u, v in (((-.3125, -.1042), (-.1042, .1042), (.1042, .3125)) if (i + a) % 2 else ((-.3125, -.2083), (-.2083, 0), (0, .2083), (.2083, .3125)))], 'brick_red', out=.3125, depth=.32, nu=3, nv=2, grime=grime_fn(())); 
        p.box(s * (w / 2 - .45) - .303, s * (w / 2 - .45) + .303, -d + .55 - .303, -d + .55 + .303, 0, 2.8, 'mortar', .002); p.box(s * (w / 2 - .45) - .36, s * (w / 2 - .45) + .36, -d + .19, -d + .91, 2.8, 2.9, 'concrete', .015); p.box(s * (w / 2 - .45) - .37, s * (w / 2 - .45) + .37, -d + .18, -d + .92, 0, .2, 'concrete', .02, grime=.5); p.ucx(s * (w / 2 - .45) - .33, s * (w / 2 - .45) + .33, -d + .2, -d + .9, 0, h)
    p.box(-w / 2, w / 2, -d, 0, h - .1, h + .12, 'trim', .006, grain=0); n = round(w / .0833); p.boxes([(-w / 2 + (i + .5) * w / n, -d / 2, h - .108) for i in range(n)], [[.080, d - .04, .016]], 'trim', .003, grain=1); p.sweep([(-w / 2, 0, h - .1), (-w / 2, -d, h - .1), (w / 2, -d, h - .1), (w / 2, 0, h - .1)], [(0, 0), (-.03, 0), (-.05, .04), (-.05, .30), (-.09, .33), (-.09, .38), (0, .40)], 'metal_trim', ang=25); z = h + .3
    p.tube([(-w / 2 - .07, 0, h + .12), (-w / 2 - .07, -d - .07, h + .12), (w / 2 + .07, -d - .07, h + .12), (w / 2 + .07, 0, h + .12)], .009, 'neon_red', 8)
    p.poly([(-w / 2, 0, z), (-w / 2, -d, z), (w / 2, -d, z), (w / 2, 0, z)], 'tar'); [p.dome(x, -d / 2, h - .15, .06, 'bulb', 14, full=True) for x in (-1.2, 1.2)]; p.ucx(-w / 2, w / 2, -d, 0, h - .1, h + .3); p.socket('sign', 0, -d - .06, h + .7)
piece('station_canopy', 'station', 'hero')(station_canopy)
def carport(p, w=3.75, d=5.0):
    """Covered car stall between two tourist cabins: roof slab, trellis and gravel drive. Origin at the front, centred."""
    [p.box(x - .06, x + .06, y - .06, y + .06, 0, 2.6, 'trim', .006, grain=2) for x in (-w / 2 + .06, w / 2 - .06) for y in (.08, d / 2, d - .08)]; [p.box(x - .04, x + .04, 0, d, 2.6, 2.78, 'trim', .005, grain=1) for x in (-w / 2 + .06, w / 2 - .06)]; [p.box(-w / 2, w / 2, y - .025, y + .025, 2.78, 2.92, 'rawwood', .003, grain=0) for y in np.arange(.1, d, .6)]; p.boxes([(0, (i + .5) * .15, 2.93) for i in range(round(d / .15))], [[w, .146, .022]], 'rawwood', .002, grain=0); p.box(-w / 2, w / 2, -.12, d, 2.945, 2.955, 'tar', .003); p.box(-w / 2 - .01, w / 2 + .01, -.14, -.11, 2.72, 2.98, 'trim', .003, grain=0); p.box(-w / 2, w / 2, d - .02, d, 0, 2.6, 'rawwood', .002, grain=2); p.ucx(-w / 2, w / 2, 0, d, 2.6, 2.96)
piece('court_carport', 'tourist_court')(carport)
def speak_door(p):
    from openings import door
    door(p, 'd1', 'plank', slot='darkwood', trim='darkwood'); p.node('door_slot', -.10, .0, 1.62); p.box(-.13, .13, .012, .022, 1.55, 1.69, 'iron', .003); p.node('body'); p.box(-.16, .16, .018, .029, 1.52, 1.55, 'iron', .002); p.box(-.16, .16, .018, .029, 1.69, 1.72, 'iron', .002)
piece('door_d1_speakeasy', 'door', 'speakeasy', meta=dict(fits='d1'), notes='The peep slot is the node door_slot: slide it sideways')(speak_door)
def falsefront(p, w=2.5, h=1.6): 
    """Board parapet for wooden shops."""
    from walls import clap; clap(p, h, w); p.sockets.clear(); p.mould(-w / 2, w / 2, [(0, 0), (.04, 0), (.05, .04), (.14, .08), (.14, .14), (.18, .20), (-.16, .22), (-.16, 0)], 'trim', z=h, grime=.2, ang=25); [p.bar((x, .15, h - .2), (x, 1.4, .02), .045, .09, 'rawwood') for x in (-w / 4, w / 4)]
piece('clap_falsefront', 'parapet', 'clapboard')(falsefront); piece('clap_falsefront_h', 'parapet', 'clapboard', 'half', w=1.25)(falsefront)
piece('beam_stone', 'civic', notes='2.5 m architrave, 0.45 high, centred on a column row')(lambda p: (p.box(-1.25, 1.25, -.3, .3, 0, .36, 'stone', .008, grime=.2), p.box(-1.25, 1.25, -.36, .36, .36, .45, 'stone', .012, grime=.3)))

def outhouse(p):
    """Privy, 1.25 m square, plank walls, shed roof, moon in the door."""
    from walls import shack
    for a in range(4):
        with p.at(*(rotz(a * 90) @ A([0, -.6, .08])), a * 90):
            q = p.r; n = 8; H = 2.1 + (.25 if a == 0 else 0); d = a == 0; [p.boxes([[-.6 + (i + .5) * .15, -.01 + q.normal(0, .002), (H if not d or i in (0, 7) else 2.2) / 2 if not d or i in (0, 7) else 2.2]], [[.145, .02, H if not d or i in (0, 7) else .25]], 'rawwood', .003, grain=2, grime=.3) for i in range(n)]; p.box(-.6, .6, 0, .04, .1, .2, 'rawwood', .003, grain=0); p.box(-.6, .6, 0, .04, 1.9, 2.0, 'rawwood', .003, grain=0)
    p.node('door_l', -.44, -.61, .1); leaf(p, -.44, .44, .1, 2.12, 'plank', 'rawwood', t=.045, y=-.62); t = np.linspace(0, 2 * np.pi, 25)[:-1]; R1 = np.c_[.09 * np.cos(t), 0 * t - .6215, 1.72 + .09 * np.sin(t)]; [p.poly([(.09 * math.cos(a) * s_, -.6212, 1.72 + .09 * math.sin(a)) for a in np.linspace(-1.9, 1.9, 14)] , 'dark') for s_ in (1,)]; p.node('body')
    for x, y in ((-.6, -.6), (.6, -.6), (-.6, .6), (.6, .6)): p.box(x - .04, x + .04, y - .04, y + .04, 0, 2.4 if y < 0 else 2.15, 'rawwood', .004, grain=2)
    with p.at(0, 0, 2.36, R=rotx(-10)): p.boxes([(0, -.75 + (i + .5) * .19, 0) for i in range(8)], [[1.45, .185, .022]], 'rawwood', .003, grain=0); p.box(-.72, .72, -.75, .77, .012, .017, 'tar', .002)
    p.box(-.56, .56, .1, .56, .0, .5, 'rawwood', .004, grain=0); p.box(-.13, .13, .22, .46, .5, .502, 'dark', .001); p.ucx(-.6, .6, .55, .62, 0, 2.2); p.ucx(-.62, -.56, -.6, .6, 0, 2.2); p.ucx(.56, .62, -.6, .6, 0, 2.2); p.ucx(-.7, .7, -.7, .7, 2.2, 2.5)
piece('outhouse', 'house', 'prefab')(outhouse)
def fireplace(p):
    """Brick firebox, tile hearth, painted wood mantel. Origin on the wall, middle of the hearth."""
    w = .84; stones(p, [(x0, x1 - .008, z * C_ + .004, (z + 1) * C_ - .004) for z in range(15) for x0, x1 in (((-.62, -.42), (.42, .62)) if z % 2 else ((-.62, -.52), (-.52, -.42), (.42, .52), (.52, .62)))] + [(-.62 + i * .0667 + .003, -.62 + (i + 1) * .0667 - .003, 15 * C_ + .004, 18 * C_ - .004) for i in range(18)], 'brick_red', out=.22, depth=.1); [p.box(a, b, -.212, 0, c, d, 'mortar', .002) for a, b, c, d in ((-.62, -.42, 0, 1.0), (.42, .62, 0, 1.0), (-.62, .62, 1.0, 1.2))]
    p.poly([(-.42, -.2, 0), (-.30, .28, 0), (-.30, .28, 1.0), (-.42, -.2, 1.0)], 'soot_brick'); p.poly([(.42, -.2, 0), (.30, .28, 0), (.30, .28, 1.0), (.42, -.2, 1.0)][::-1], 'soot_brick'); p.poly([(-.30, .28, 0), (.30, .28, 0), (.30, .28, 1.0), (-.30, .28, 1.0)], 'soot_brick'); p.box(-.75, .75, -.72, .3, -.02, .02, 'hextile', .006)
    for s in (-1, 1): p.box(s * .75 - .13, s * .75 + .13, -.26, 0, 0, 1.22, 'trim', .006, grain=2); p.box(s * .75 - .08, s * .75 + .08, -.275, -.25, .2, 1.05, 'trim', .008, grain=2); p.box(s * .75 - .15, s * .75 + .15, -.28, 0, 0, .14, 'trim', .006)
    p.box(-.9, .9, -.27, 0, 1.2, 1.42, 'trim', .006, grain=0); p.mould(-.95, .95, [(0, 0), (.27, 0), (.30, .03), (.36, .06), (.36, .10), (0, .10)], 'trim', z=1.42); [p.bar((x, -.1, .16), (x, .2, .16), .02, .02, 'iron') for x in np.linspace(-.2, .2, 6)]; [p.tube([(-.26, y, .22), (.27, y + .03, .21)], .045, 'log_burnt', 10) for y in (-.02, .10)]; p.ucx(-.9, .9, -.28, 0, 0, 1.5); p.socket('fire', 0, .05, .3)
mat('soot_brick', 'brick', .8, tint_all='3a2f2a', var=.1); mat('log_burnt', 'rawwood', 1.6, tint_all='4a4038', var=.2)
piece('fireplace', 'interior', 'hearth')(fireplace)
