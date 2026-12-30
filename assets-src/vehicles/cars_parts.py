"""Mechanical and interior parts for the cars: wheels, lamps, bumpers, chassis, engines, seats, dash. See carlib.py for the car frame."""
from carlib import *

def local(m, o, M=None):
    """Work in a local frame placed at o."""
    class L:
        def __enter__(s): s.old = m.xf; m.xf = (np.eye(3) if M is None else A(M), A(o, float))
        def __exit__(s, *a): m.xf = s.old
    return L()
def circ(r, k=12): a = np.arange(k) / k * 2 * PI; return np.stack([np.cos(a), np.sin(a)], 1) * r
def cable(m, pts, r=.0035, st='rubber', n=20, k=8): m.tube(pts, r, st, k=k, n=n)

class Parts(Shell):
    # ---- wheels ----
    def tyre(c, r, rr, tw, st='tyre', seg=None, tread=True):
        """Local frame: axle along +X, outer face +X. Real tread blocks."""
        m, sp = c.m, c.sp; q = sp.get('fine', 1.); seg = seg or int(560 * q) // 2 * 2; hw = tw / 2; h = r - rr; R = LEFT
        side = [(rr - .004, -hw * .60), (rr + .004, -hw * .72), (rr + h * .14, -hw * .86), (rr + h * .32, -hw * .975), (rr + h * .48, -hw), (rr + h * .64, -hw * .965), (rr + h * .80, -hw * .86), (rr + h * .895, -hw * .76)]; crown = [(r - h * .035 - (x / hw) ** 2 * h * .085, x) for x in np.linspace(-hw * .68, hw * .68, int(44 * q))]; a = np.vstack([spline(side, 26)[:-1], crown, spline([(x, -y) for x, y in side[::-1]], 26)[1:]]); W = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(a, axis=0), axis=1))]); th = np.linspace(0, 2 * PI, seg + 1)
        T, I = np.meshgrid(th, np.arange(len(a)), indexing='ij'); rad = np.repeat(a[None, :, 0], len(th), 0); ax = np.repeat(a[None, :, 1], len(th), 0); u = ax / (hw * .68); on = np.abs(u) <= 1.0; ph = T / (2 * PI) * sp.get('blocks', 64)
        if tread:
            zig = .07 * np.abs(((ph * 2) % 2) - 1); gr = np.zeros(u.shape)
            for x in (-.62, -.24, .24, .62): gr = np.maximum(gr, 1 - sstep(.035, .075, np.abs(u - x - zig + .035)))
            lug = np.where(np.abs(u) > .66, 1 - sstep(.10, .20, np.abs(((ph + (u > 0) * .5) % 1) - .5) * 2), 0); mid = np.where((np.abs(u) < .62) & (np.abs(u) > .24), 1 - sstep(.04, .10, np.abs(((ph + np.abs(u) * .6) % 1) - .5) * 2), 0); rad = rad - np.where(on, np.maximum(np.maximum(gr, lug), mid) * .0052, 0)
        for x, w, d in ((.20, .012, .0018), (.86, .010, .0016)): zz = (rad - rr) / h; rad = rad + np.where(~on, 0, 0)
        ax = ax + np.where(~on, np.sign(ax) * (.0016 * np.exp(-(((a[None, :, 0] - rr) / h - .24) / .018) ** 2) + .0016 * np.exp(-(((a[None, :, 0] - rr) / h - .70) / .018) ** 2)), 0); flat = np.exp(-((T - PI) / .12) ** 2) * 0
        P = np.stack([rad * np.cos(T), rad * np.sin(T), ax], 2) @ R.T; rm = rr + h * .5; m.grid(P, st, out=(0, 0, 0) if False else None, closed=(True, False), N=c._tn(P, a, th, R), uv=np.stack([T * rm, np.repeat(W[None], len(th), 0)], 2), key='tyre'); c.tyre_len = (2 * PI * rm, W[-1])
        m.lathe([(rr - .004, -hw * .60), (rr - .006, 0), (rr - .004, hw * .60)], (0, 0, 0), R, 'rubber', k=48, key='tyrein')
    def _tn(c, P, a, th, R):
        N = unit(np.cross(smooth(P, 0, True), smooth(P, 1, False))); mid = np.stack([np.cos(th) * a[:, 0].mean(), np.sin(th) * a[:, 0].mean(), th * 0], 1) @ R.T; s = np.sign(np.sum(N * (P - mid[:, None]), 2)); return N * np.where(np.median(s) < 0, -1, 1)
    def drum(c, r=.165, w=.045, x=-.064):
        m = c.m; m.lathe([(0, x + .012), (r * .55, x + .012), (r * .92, x + .006), (r, x - .004), (r, x - w), (r - .008, x - w)], (0, 0, 0), LEFT, 'chassis', k=64, key='drum'); m.lathe([(r + .004, x - w - .002), (r + .004, x - w - .008), (r * .9, x - w - .014), (r * .3, x - w - .02), (0, x - w - .02)], (0, 0, 0), LEFT, 'chassis', k=64, key='plate_b')
        for i in range(3): m.lathe([(r + .001 - .001 * 0, x - .012 - i * .012), (r + .003, x - .014 - i * .012), (r + .001, x - .016 - i * .012)], (0, 0, 0), LEFT, 'chassis', k=64, key='drumrib')
    def rim(c, rr, w, st, lock=False):
        """Drop-centre rim profile."""
        c.m.lathe([(rr + .010, -w * .5 - .004), (rr + .014, -w * .5 + .002), (rr + .008, -w * .5 + .006), (rr - .002, -w * .5 + .008), (rr - .003, -w * .26), (rr - .022, -w * .18), (rr - .022, w * .18), (rr - .003, w * .26), (rr - .002, w * .5 - .008), (rr + .008, w * .5 - .006), (rr + .014, w * .5 - .002), (rr + .011, w * .5 + .004), (rr + .004, w * .5 + .001), (rr - .004, w * .5 - .003), (rr - .007, w * .26), (rr - .026, w * .17), (rr - .026, -w * .17), (rr - .007, -w * .26), (rr - .003, -w * .5 + .003), (rr + .010, -w * .5 - .004)], (0, 0, 0), LEFT, st, k=112, key='rim')
    def wheel_at(c):
        """One wheel in its local frame."""
        m, sp = c.m, c.sp; W = sp['wheel']; r, rr, tw = c.wr, W['rim'], W['tw']; st = 'wheelpaint'; k = W['kind']; m.sym = False; c.tyre(r, rr, tw); c.rim(rr, tw * .74, W.get('rimst', st)); hx = W.get('dish', .030); hr = W.get('hub', .075); cap = W.get('cap', .066); br = sp['bright']
        if k == 'wire':
            m.lathe([(hr * .70, -.050), (hr * 1.18, -.048), (hr * 1.22, -.040), (hr * 1.05, -.028), (hr * .97, -.005), (hr, hx - .010), (hr * .99, hx), (hr * .90, hx + .004), (cap * .8, hx + .004)], (0, 0, 0), LEFT, st, k=72, key='hub'); n = W.get('spokes', 32); wd = W.get('sr', .0029)
            for i in range(n):
                row = i % 2; ph = i / n * 2 * PI; sw = (1 if (i // 2) % 2 else -1) * W.get('lean', .42); zi, zo, ri = (hx - .010, -.012, hr * .98) if row else (-.040, .010, hr * 1.16); p0 = A([zi, ri * math.sin(ph + sw), ri * math.cos(ph + sw)]); p1 = A([zo, (rr - .024) * math.sin(ph), (rr - .024) * math.cos(ph)]); d = unit(p1 - p0); m.tube([p0 - d * .006, p0 + d * .010, p0 + d * .03, p1 - d * .02, p1 - d * .008, p1 + d * .003], wd, st, k=10, caps=False, scale=[2.2, 1.7, 1, 1, 1.5, 2.1], key='spoke')
        elif k == 'steel': # pressed artillery spokes
            n = W.get('spokes', 12); m.lathe([(hr * 1.45, -.045), (hr * 1.5, -.03), (hr * 1.4, hx - .02), (hr * 1.2, hx), (cap * .8, hx + .004)], (0, 0, 0), LEFT, st, k=72, key='hub')
            for i in range(n):
                ph = i / n * 2 * PI; d = A([0, math.sin(ph), math.cos(ph)]); a = np.linspace(0, 1, 14); rs = lerp(hr * 1.25, rr - .020, a); xx = lerp(hx - .012, .004, a ** 1.2); sc = 1 + .55 * (1 - a) ** 3 + .7 * a ** 6; m.sweep(d * rs[:, None] + X_ * xx[:, None], [(-.017, -.012), (-.015, .0), (-.009, .009), (0, .012), (.009, .009), (.015, 0), (.017, -.012), (0, -.016)], st, up=X_, scale=sc, key='spoke')
        elif k == 'wood':
            n = W.get('spokes', 12); m.lathe([(rr - .022, -.020), (rr - .052, -.018), (rr - .055, -.012), (rr - .055, .012), (rr - .052, .018), (rr - .022, .020)], (0, 0, 0), LEFT, 'woodspoke', k=96, key='felloe'); m.lathe([(0, -.03), (hr * 1.35, -.03), None, (hr * 1.35, -.03), (hr * 1.35, .024), (hr * 1.30, .030), (hr * .62, .033), (hr * .56, .040), (hr * .50, .075), (hr * .44, .082)], (0, 0, 0), LEFT, 'iron', k=64, key='hub')
            for i in range(n):
                ph = i / n * 2 * PI; d = A([0, math.sin(ph), math.cos(ph)]); a = np.linspace(0, 1, 12); rs = lerp(hr * 1.1, rr - .050, a); sc = np.interp(a, [0, .16, .3, .85, 1], [1.25, 1.12, .92, .82, .95]); m.sweep(d * rs[:, None], rpoly([(-.020, -.015, .012), (.020, -.015, .012), (.020, .015, .012), (-.020, .015, .012)], 4), 'woodspoke', up=X_, scale=sc, key='spoke')
                m.bolt(d * (hr * .98) + X_ * .031, X_, r=.006, st='iron') if i % 2 == 0 else None
                m.box(d * (rr - .020), (.03, .03, .012), 'iron', b=.003, M=rot(-ph), key='clip') if i % 3 == 0 else None
        elif k == 'disc': m.lathe([(rr - .024, -.01), (rr - .035, .012), (rr * .72, .020), (rr * .5, .012), (hr * 1.3, .016), (hr * 1.1, hx)], (0, 0, 0), LEFT, st, k=96, key='disc')
        if k in ('wire', 'steel', 'disc'):
            for i in range(5): ph = i / 5 * 2 * PI + .3; m.bolt(A([hx + .003, math.sin(ph) * cap * .72, math.cos(ph) * cap * .72]), X_, r=.007, h=.008, st='steel') if W.get('lugs') else None
            h = W.get('caph', .030); m.lathe([(cap, hx - .004), (cap * 1.03, hx + .002), (cap * 1.0, hx + .008), (cap * .93, hx + .010), (cap * .90, hx + h * .55), (cap * .80, hx + h * .86), (cap * .55, hx + h * .98), (0, hx + h)], (0, 0, 0), LEFT, br, k=72, key='cap')
            if W.get('capimg'): c.disc_img((hx + h + .0006, 0, 0), cap * .52, LEFT, 'capbadge')
        else: m.lathe([(hr * .60, .036), (hr * .60, .066), (hr * .54, .072), (hr * .5, .084), (hr * .30, .092), (0, .094)], (0, 0, 0), LEFT, 'brass', k=48, key='cap')
        v = A([tw * .1, math.sin(.8) * (rr - .024), math.cos(.8) * (rr - .024)]); d = unit(A([.55, -math.sin(.8), -math.cos(.8)])); m.tube([v, v + d * .022, v + d * .034], .0036, 'brass', k=10, scale=[1, 1, 1.25], key='valve')
    def wheels(c):
        m, sp = c.m, c.sp; t = sp['track'] / 2; m.sym = False; o = {'wheel_fl': (t, c.yf), 'wheel_fr': (-t, c.yf), 'wheel_rl': (t, c.yr), 'wheel_rr': (-t, c.yr)}; i0 = len(m.chunks); ctr = A([t, c.yf, c.wr]); m.at('wheel_fl', ctr)
        with local(m, ctr): c.wheel_at(); m.key = None; i1 = len(m.chunks); fb = sp.get('frontbrake', True); c.drum(sp.get('drum', .155)) if fb else None
        i2 = len(m.chunks)
        for n, (x, y) in list(o.items())[1:]:
            m.at(n, (x, y, c.wr)); M = np.eye(3) if x > 0 else rot(0, 0, PI); m.copy(i0, i2, M @ rot({'wheel_fr': .9, 'wheel_rl': 2.1, 'wheel_rr': 4.}[n]), ctr, (x, y, c.wr), n)
            if not fb and y > 0:
                with local(m, (x, y, c.wr), M): c.drum(.15)
        c.wrange = (i0, i1, ctr)
        for q in sp.get('spares', []): # (x, y, z, facing): 'rear' or 'side'
            x, y, z, f, tilt = q; M = {'rear': rot(0, 0, PI / 2) @ rot(0, 0, 0), 'left': np.eye(3), 'right': rot(0, 0, PI)}[f]; M = (rot(tilt) if f == 'rear' else rot(0, tilt if f == 'right' else -tilt)) @ M; nd = 'spare' if f == 'rear' else 'spare_l' if f == 'left' else 'spare_r'; m.at(nd, (x, y, z)); m.copy(i0, i1, M @ rot(1.3), ctr, A([x, y, z]), nd); cv = sp.get('sparecover')
            if cv:
                with local(m, (x, y, z), M): hw = sp['wheel']['tw'] / 2; r = c.wr; m.lathe([(r + .006, -hw * .75), (r + .009, -hw * .4), (r + .009, hw * .45), (r + .003, hw * .85), (r - .015, hw * 1.12), (r - .045, hw * 1.24), (r - .075, hw * 1.26), (sp['wheel']['rim'] + .030, hw * 1.22), (sp['wheel']['rim'] + .012, hw * 1.12), (sp['wheel']['rim'] + .010, hw * .9)], (0, 0, 0), LEFT, 'paint', k=128); m.lathe([(r - .052, hw * 1.262), (r - .056, hw * 1.262 + .003), (r - .064, hw * 1.262 + .003), (r - .068, hw * 1.262)], (0, 0, 0), LEFT, sp['bright'], k=96) if cv == 'trim' else None
            if f == 'rear': m.at('body'); e = sp['frame'][-1]; b = A([x, y, z]) - (M @ X_) * .06; m.lathe([(.075, -.012), (.075, .004), (.03, .008), (.03, .03)], b, aim(M @ X_), 'chassis', k=40); [m.tube([b, (sx * .10, y - .10, z - .14), (sx * .20, e[1] - .02, e[2] + .02)], .016, 'chassis', k=12, n=14) for sx in (1, -1)]
            else: m.at('body'); sg = 1 if f == 'left' else -1; m.tube([(x - sg * .05, y, z), (x - sg * .16, y, z - .02), (sg * .40, y, z - .15)], .018, 'chassis', k=12, n=12); m.tube([(x - sg * .12, y, z + c.wr + .02), (x, y, z + c.wr + .035), (x + sg * .07, y, z + c.wr - .01), (x + sg * .085, y, z + c.wr - .14)], .008, sp['bright'], k=10, n=16)
    # ---- lamps ----
    def lamps(c):
        m, sp, L = c.m, c.sp, c.sp['lamp']; x, y, z, r = L['x'], L['y'], L['z'], L['r']; o = A([x, y, z]); d = L.get('depth', 1.15) * r; st = L.get('st', sp['bright']); m.sym = True; m.at('lamp_l', o); p = L.get('bullet', 2.2); t = np.linspace(0, 1, 26); bowl = [(r * .985 * math.sin(a) ** (2 / p), -d * math.cos(a) ** (2 / 2.0)) for a in t[1:] * PI / 2]; m.lathe([(0, -d)] + bowl + [(r * .985, .004)], o, FRONT, st, k=80)
        m.lathe([(r * .985, .002), (r * 1.035, .003), (r * 1.055, .008), (r * 1.055, .014), (r * 1.03, .022), (r * .985, .026), (r * .945, .024), (r * .94, .018)], o, FRONT, sp['bright'], k=96); c.lens(o, r * .95, .019, .012, 'light_head'); m.lathe([(0, -d * .62), (r * .35, -d * .55), (r * .7, -d * .28), (r * .93, .012)], o, FRONT, 'reflector', k=64); m.lathe([(.007, -.01), (.010, .005), (.014, .016), (.012, .028), (0, .034)], o + A([0, d * .55, 0]), FRONT, 'glass', k=20)
        m.box(o + A([0, -.012, -r * 1.05]), (.016, .016, .012), sp['bright'], b=.003)
        for a in (.5, 2.6): pass
        if L.get('visor'): m.lathe([(r * 1.056, .0), (r * 1.09, .02), (r * 1.08, .045)], o, FRONT, st, k=30, arc=(.15 * PI, .85 * PI))
        m.sym = True; m.at('body'); G = c.fend['f']
        bst = L.get('barst', sp['bright'])
        if L.get('bar'):
            zb = L['bar']; j = int(L.get('bj', 6)); k = int(np.argmin(np.abs(G[:, j, 1] - (y + d * .5)))); e = G[k, j]; q = [(0, y + d * .50, zb - L.get('drop', .012)), (x * .55, y + d * .50, zb - L.get('drop', .012) * .5), (x, y + d * .5, zb), lerp(A([x, y + d * .5, zb]), e, .55) + A([0, 0, .006]), e]; m.tube(q, L.get('br', .0125), bst, k=18, n=40, scale=np.interp(np.linspace(0, 1, 40), [0, .9, 1], [1, 1, 1.35])); m.lathe([(.026, -.002), (.026, .003), (.017, .010)], e, (0, 0, 1) and aim(unit(e - A([.55, e[1], e[2] - .3]))), bst, k=28); m.lathe([(.020, -.016), (.024, -.008), (.024, .010), (.018, .020), (.015, z - zb - r * .86)], (x, y + d * .5, zb), None, bst, k=32); m.lathe([(.013, -.030), (.013, -.016)], (x, y + d * .5, zb), None, bst, k=6)
            if L.get('emblem'): m.sym = False; yy = y + d * .5 - .014; zz = zb - L.get('drop', .012); m.lathe([(.046, -.010), (.048, .0), (.046, .006), (.042, .008)], (0, yy, zz), FRONT, sp['bright'], k=56); c.disc_img((0, yy - .0082, zz), .043, FRONT, 'emblem'); m.sym = True
            cable(m, [(x + .012, y + d * .8, z - r * .4), (x + .03, y + d * .9, zb + .01), (x * .85, y + d + .06, zb - .05), (.30, y + d + .16, zb - .10)], .005, 'rubber')
        else:
            k = int(np.argmin(np.abs(G[:, 12, 1] - (y + d * .45)))); j = int(np.argmin(np.abs(G[k, :, 0] - x - L.get('out', .015)))); e = G[k, j]; top = o + A([0, d * .42, -r * .80]); q = spline([top + A([0, 0, .02]), lerp(top, e, .5) + A([-.004, 0, 0]), e - A([0, 0, .012])], 24); a = np.linspace(0, 2 * PI, 25)[:-1]; pr = np.stack([np.cos(a) * .016, np.sin(a) * .036], 1); m.sweep(q, pr, L.get('postst', sp['fst']), up=(0, 1, 0), scale=np.interp(np.linspace(0, 1, 24), [0, .5, .85, 1], [1., .85, 1.05, 1.7]))
        if L.get('horn'):
            h = A(L['horn']); m.sym = L.get('horns', 1) == 2; m.lathe([(0, -.150), (.020, -.150), (.036, -.144), (.042, -.130), (.042, -.098), (.036, -.084), (.014, -.076), (.0125, -.05), (.014, 0), (.018, .05), (.026, .09), (.038, .118), (.052, .134), (.060, .138), (.061, .141), (.056, .140), (.036, .118), (.018, .08), (.008, .02), (0, .02)], h, FRONT, sp['bright'], k=64); m.box(h + A([-.02, .105, -.045]), (.03, .05, .05), 'chassis', b=.004); m.tube([h + A([-.02, .11, -.05]), h + A([-.03, .13, -.12]), (h[0] - .06, h[1] + .16, .62)], .009, 'chassis', k=10, n=12); m.sym = True
        if L.get('cowl'):
            p = A(L['cowl']); m.at('body'); M = FRONT; m.lathe([(0, -.062), (.012, -.058), (.021, -.044), (.026, -.022), (.0275, -.002)], p, M, sp['bright'], k=40); m.lathe([(.0275, -.002), (.030, 0), (.030, .006), (.026, .009)], p, M, sp['bright'], k=40); c.lens(p, .026, .007, .008, 'light_head'); q, N = c.nrm(p[1] + .012, p[2] - .035, c.side); m.tube([p + A([0, .012, -.02]), lerp(p, q, .6) + A([0, .01, -.02]), q], .0075, sp['bright'], k=12, n=12)
        t = sp['tail']; m.sym = t.get('both', True); p = A([t['x'], t['y'], t['z']]); r = t.get('r', .042); m.at('tail_l', p); m.lathe([(0, -.085), (r * .28, -.083), (r * .55, -.070), (r * .82, -.042), (r * .97, -.010), (r, .002)], p, REAR, t.get('st', sp['bright']), k=56); m.lathe([(r, 0), (r * 1.05, .003), (r * 1.06, .009), (r * .98, .013), (r * .92, .010)], p, REAR, sp['bright'], k=56); c.lens(p, r * .93, .009, .010, 'light_tail', REAR); m.at('body'); a = A(t['arm']); m.tube([p + A([0, -.045, -r * .6]), lerp(p, a, .5) + A([0, -.03, -.02]), a], .011, t.get('armst', sp['fst']), k=14, n=16); m.lathe([(.028, 0), (.028, .003), (.014, .008)], a, aim(unit(p - a)), sp['fst'], k=24)
        if not t.get('both', True): m.sym = False
        m.sym = False
    def lens(c, o, r, x0, dome, st, M=FRONT):
        """Fluted pressed-glass lens; UV 0..1 across the disc."""
        m = c.m; rr = np.linspace(0, 1, 16) * r; a = np.linspace(0, 2 * PI, 65); R_, T_ = np.meshgrid(rr, a, indexing='ij'); X, Y = R_ * np.cos(T_), R_ * np.sin(T_); Z = x0 + dome * (1 - (R_ / r) ** 2) + (.0014 * np.cos(X / r * 30) if st == 'light_head' else .0005 * np.cos(X / r * 14) * np.cos(Y / r * 14)); P = np.stack([X, Y, Z], 2) @ A(M).T + A(o, float); m.grid(P, st, out=A(o) - A(M)[:, 2], uv=np.stack([X, Y], 2) / (2 * r) + .5)
    def bumper(c, which):
        m, sp = c.m, c.sp; b = sp.get('bumper_' + which)
        if not b: return
        sg = -1 if which == 'f' else 1; y, z, w = b['y'], b['z'], b['w']; bow, dip = b.get('bow', .09), b.get('dip', 0); m.sym = False; m.at('bumper_' + which, (0, y, z)); st = b.get('st', sp['bright']); x = np.linspace(-w, w, 81); u = np.abs(x) / w; yy = y - sg * bow * u ** 2.2 - sg * .03 * sstep(.90, 1, u); zz = z - dip * np.exp(-(x / .13) ** 2)
        for dz, h in b['bars']:
            lip = np.linspace(-1, 1, 17); gr = b.get('grooves', 0); pr = np.stack([lip * h, .006 * (1 - np.abs(lip) ** 3) - (.0022 * sum(np.exp(-((lip - g) / .05) ** 2) for g in (-.45, 0, .45)) if gr else 0)], 1); pr = np.vstack([pr, [(h * .97, -.004), (-h * .97, -.004)]]); P = np.stack([x, yy, zz + dz], 1); m.sweep(P, np.stack([pr[:, 0], pr[:, 1]], 1)[:, ::-1] * A([sg * 1, 1]), st, up=(0, 0, 1), caps=True)
            if gr:
                for g in (-.45, 0, .45): m.sweep(P[2:-2] + A([0, sg * .0045, g * h]), [(-.0005, -h * .045), (.0008, 0), (-.0005, h * .045)], 'enamel', up=(0, 0, 1)) 
        if len(b['bars']) > 1:
            hh = max(abs(d) + h for d, h in b['bars'])
            for x0 in b.get('clamps', (0, .52, -.52)): i = int(np.argmin(np.abs(x - x0 * w))); m.box((x[i], yy[i] + sg * .006, zz[i]), (.030, .026, 2 * hh * .92), st, b=.010); m.lathe([(.013, .012), (.012, .018), (0, .021)], (x[i], yy[i] + sg * .004, zz[i]), REAR if sg > 0 else FRONT, st, k=24)
        fr = sp['frame'][0 if which == 'f' else -1]
        for s in (1, -1):
            xb = b.get('arm', .40); i = int(np.argmin(np.abs(x - s * xb))); p = A([x[i], yy[i], zz[i]]); e = A([s * fr[0], fr[1], fr[2]]); q = spline([p - A([0, sg * .008, 0]), p + A([0, -sg * .05, 0]), lerp(p, e, .6), e - A([0, sg * .10, 0])], 24); m.sweep(q, rpoly([(-.004, -.021, .002), (.004, -.021, .002), (.004, .021, .002), (-.004, .021, .002)], 2), 'chassis', up=(0, 0, 1), caps=True)
            if len(b['bars']) == 1: m.lathe([(.015, .004), (.0145, .010), (.009, .014), (0, .015)], p, REAR if sg > 0 else FRONT, st, k=24)
        if b.get('guards'):
            for s in (1, -1): i = int(np.argmin(np.abs(x - s * b['guards']))); m.cushion((x[i], yy[i] + sg * .016, zz[i] + .01), (.045, .04, .17), .018, st, puff=0, res=.02)
        m.at('body')
    def plates(c):
        m, sp = c.m, c.sp; m.sym = False
        for nd, sg, q in (('plate', 1, sp['plate_r']), ('plate_f', -1, sp.get('plate_f'))):
            if not q: continue
            q = A(q); m.at(nd, q); w, h = .350 / 2, .150 / 2; f = lambda u, v, sg=sg, q=q: np.stack([q[0] - sg * u, q[1] + 0 * u, q[2] + v], -1); o = rpoly([(-w, -h, .012), (w, -h, .012), (w, h, .012), (-w, h, .012)], 5); ht = lambda u, v: .0016 * sstep(.003, .006, np.minimum(w - np.abs(u), h - np.abs(v))) * (1 - sstep(.008, .011, np.minimum(w - np.abs(u), h - np.abs(v)))); i0 = len(m.chunks); m.panel(f, o, [], .01, nd, out=q - A([0, sg, 0]), edge=.01, height=ht); ch = m.chunks[i0]; ch.UV = np.stack([(ch.UV[:, 0] * (1) + w) / (2 * w), (ch.UV[:, 1] + h) / (2 * h)], 1); m.grid(np.stack([f(A([-w, w]), A([v, v])) for v in (-h, h)]) - A([0, sg * .0016, 0]), 'steel', out=q + A([0, sg, 0])); [m.bolt(f(A(a), A(h * .80)), (0, sg, 0), r=.005, st='steel', washer=False) for a in (-w * .62, w * .62)]
            m.at('body'); br = A(sp['plate_r_to'] if sg > 0 else sp['plate_f_to'])
            for s in (-.06, .06): m.sweep(spline([q + A([s, -sg * .009, h * .8]), q + A([s, -sg * .010, 0]), q + A([s, -sg * .014, -h * .7]), lerp(q, br, .5) + A([s, 0, 0]), br + A([s, 0, 0])], 16), [(-.010, -.0015), (.010, -.0015), (.010, .0015), (-.010, .0015)], 'chassis', up=(0, -sg, .2), caps=True)
        m.at('body')
    # ---- running gear ----
    def chassis(c):
        m, sp = c.m, c.sp; fr = spline(A(sp['frame']), 60); lim = np.where(fr[:, 1] < c.y0, c.side(np.clip(fr[:, 1], c.hf, c.y0), np.maximum(fr[:, 2], c.sill))[..., 0] - .045, 9.); k = fr[:, 1] > c.hf; fr[k, 0] = np.minimum(fr[k, 0], lim[k]); sp = {**sp, 'frame': fr}; r = c.wr; t = sp['track'] / 2; h = sp.get('frame_h', .10); m.sym = True; m.at('body'); q = fr; outer = sp.get('frameside'); n = len(q); sc = np.interp(np.linspace(0, 1, n), [0, .12, .3, .75, .9, 1], [.55, .85, 1, 1, .85, .6])
        C = [(-.022, -h / 2), (.019, -h / 2), (.022, -h / 2 + .003), (.022, h / 2 - .003), (.019, h / 2), (-.022, h / 2), (-.022, h / 2 - .004), (.017, h / 2 - .004), (.018, h / 2 - .005), (.018, -h / 2 + .005), (.017, -h / 2 + .004), (-.022, -h / 2 + .004)]; s = -1 if True else 1; m.sweep(q, A(C) * A([s, 1]), 'chassis', caps=False, scale=sc)
        fx = curve(fr[:, [1, 0]]); fz = curve(fr[:, [1, 2]]); c.fx, c.fz = fx, fz; m.sym = False
        for y, w in ((fr[0, 1] + .10, .06), (c.yf + 1.05, .09), (c.yr - .42, .08), (c.yr + .02, .10), (fr[-1, 1] - .04, .05)): x = float(fx(y)); z = float(fz(y)); m.channel([(-x + .01, y, z), (0, y, z - .012), (x - .01, y, z)], w, h * .72, 'chassis')
        m.sym = True; [m.sweep([(float(fx(c.yf + 1.05)) - .02, c.yf + 1.05 + s * .02, float(fz(c.yf + 1.05))), (.06, c.yf + 1.05 + s * .42, float(fz(c.yf + 1.05)) - .02)], rpoly([(-.018, -.035, .004), (.018, -.035, .004), (.018, .035, .004), (-.018, .035, .004)], 2), 'chassis') for s in (1, -1)]
        for y in np.linspace(fr[0, 1] + .15, fr[-1, 1] - .1, 16): m.lathe([(.008, 0), (.007, .003), (0, .005)], (float(fx(y)) + .022, y, float(fz(y))), LEFT, 'chassis', k=12, key='rivet')
        # front axle: forged I-beam with spindles
        yf = c.yf; I = [(-.021, -.026), (.021, -.026), (.021, -.018), (.006, -.013), (.006, .013), (.021, .018), (.021, .026), (-.021, .026), (-.021, .018), (-.006, .013), (-.006, -.013), (-.021, -.018)]; m.sweep(spline([(0, yf, r - .115), (.30, yf, r - .115), (.47, yf, r - .10), (t - .13, yf, r - .02)], 30), I, 'chassis', up=(0, 0, 1)); m.lathe([(.021, -.062), (.023, -.055), (.023, .055), (.021, .062), (0, .064)], (t - .115, yf, r - .005), None, 'chassis', k=28); m.lathe([(.034, 0), (.026, .02), (.022, .06)], (t - .105, yf, r), LEFT, 'chassis', k=28)
        ford = sp.get('susp', 'ford') == 'ford'
        def leaves(p, w, n, st='spring', up=(0, 0, 1)):
            p = spline(p, 41); L = np.linspace(-1, 1, 41)
            for i in range(n): k = np.abs(L) <= 1 - i * (.86 / n) + 1e-6; q = p[k] - A(up) * (i * .0072 + .0036); m.sweep(q, rpoly([(-w / 2, -.0034, .0015), (w / 2, -.0034, .0015), (w / 2, .0034, .0015), (-w / 2, .0034, .0015)], 2), st, up=up, caps=True)
        m.sym = False
        if ford:
            zf = float(fz(yf)); leaves([(-.50, yf, r + .035), (-.25, yf, r + .105), (0, yf, r + .125), (.25, yf, r + .105), (.50, yf, r + .035)], .045, 9); zr = r + .15; yq = c.yr + .20; leaves([(-.54, yq, r + .06), (-.28, yq, zr + .02), (0, yq, zr + .05), (.28, yq, zr + .02), (.54, yq, r + .06)], .058, 9); m.sym = True
            for s in (.06,): m.sweep([(.50, yf + .026, r + .045), (.525, yf + .026, r - .035)], [(-.008, -.004), (.008, -.004), (.008, .004), (-.008, .004)], 'chassis', up=(0, 1, 0), caps=True); m.box((.0, yf, r + .12), (.12, .075, .035), 'chassis', b=.006); m.box((.0, yq, zr + .055), (.13, .09, .04), 'chassis', b=.006); m.sweep([(.54, yq, r + .07), (.56, c.yr + .13, r - .0)], [(-.008, -.005), (.008, -.005), (.008, .005), (-.008, .005)], 'chassis', up=(1, 0, 0), caps=True)
            m.tube([(.53, yf + .01, r - .06), (.40, yf + .25, r - .05), (.12, yf + .92, r + .01), (.02, yf + 1.02, r + .02)], .0145, 'chassis', k=14, n=30); m.tube([(.56, c.yr - .03, r - .03), (.40, c.yr - .35, r - .01), (.05, c.yr - 1.0, r + .03)], .016, 'chassis', k=14, n=24)
        else:
            m.sym = True; xs = sp.get('springx', .47)
            for y, l in ((yf, .46), (c.yr, .62)): za = r - (.075 if y == yf else -.045); leaves([(xs, y - l, float(fz(y - l)) - .035), (xs, y - l * .5, za + .035 + .02), (xs, y, za + .03), (xs, y + l * .5, za + .055), (xs, y + l, float(fz(min(y + l, fr[-1, 1]))) - .035)], .050, 8, up=(0, 0, 1)); [m.tube([(xs + s * .032, y, za - .03), (xs + s * .032, y, za + .07)], .0065, 'steel', k=10) for s in (-1, 1)]; [m.lathe([(.014, -.032), (.016, -.028), (.016, .028), (.014, .032), (0, .033)], (xs, y + s * l, float(fz(np.clip(y + s * l, fr[0, 1], fr[-1, 1]))) - .035), LEFT, 'chassis', k=20) for s in (-1, 1)]; m.box((xs, y, za + .045), (.07, .13, .012), 'chassis', b=.003)
        # rear axle housing
        m.sym = True; m.lathe([(.115, 0), (.118, .012), (.112, .03), (.085, .085), (.058, .13), (.046, .22), (.040, .36), (.043, t - .20), (.055, t - .17), (.060, t - .13)], (0, c.yr, r), LEFT, 'chassis', k=48); m.sym = False; [m.bolt((s * .012, c.yr + math.cos(a) * .114, r + math.sin(a) * .114), (s, 0, 0), r=.006, st='chassis') for s in (1, -1) for a in np.arange(10) * PI / 5]; ty = c.yf + sp.get('gearbox', 1.32)
        gz = r + .10; m.tube([(0, c.yr - .05, r), (0, c.yr - .16, r + .01), (0, ty + .1, gz)], .032, 'chassis', k=20, scale=[1.9, 1.15, 1.]); m.lathe([(.05, -.05), (.075, -.03), (.075, .03), (.05, .05)], (0, ty + .05, gz), REAR, 'chassis', k=32)
        # tie rod, drag link, steering box, brake rods or lines
        m.tube([(-(t - .16), yf + .12, r - .035), ((t - .16), yf + .12, r - .035)], .011, 'chassis', k=12); m.sym = True; m.sweep([(t - .115, yf + .01, r - .03), (t - .13, yf + .07, r - .038), (t - .16, yf + .125, r - .036)], circ(.013), 'chassis'); m.tube([(.35, yf + .3, float(fz(yf + .3)) - .07), (.40, c.yr - .1, r - .02)], .0045, 'chassis', k=8); m.tube([(float(fx(yf)) + .03, yf - .12, float(fz(yf)) + .03), (float(fx(yf)) + .06, yf - .04, float(fz(yf)) + .02), (.50, yf - .02, r + .0)], .009, 'chassis', k=10, n=14); m.lathe([(.042, -.02), (.045, 0), (.042, .025), (0, .028)], (float(fx(yf - .12)) + .03, yf - .12, float(fz(yf)) + .03), LEFT, 'chassis', k=32)
        m.tube([(float(fx(c.yr)) + .03, c.yr + .02, float(fz(c.yr)) + .02), (.52, c.yr + .06, r + .1)], .009, 'chassis', k=10); m.lathe([(.042, -.02), (.045, 0), (.042, .025), (0, .028)], (float(fx(c.yr)) + .03, c.yr + .02, float(fz(c.yr)) + .02), LEFT, 'chassis', k=32); m.sym = False
        m.tube([(t - .18, yf + .06, r + .05), (.40, yf + .55, r + .10), (.36, yf + .62, r + .12)], .010, 'chassis', k=10, n=10)
        # exhaust with silencer
        e = sp['exhaust']; m.tube(e, .0215, 'exhaust', k=20, n=90); ex = A(e[-1]); m.lathe([(.0215, -.002), (.0190, .001), (.0185, -.08), (0, -.08)], ex, REAR, 'exhaust', k=24); c.m.empties['exhaust'] = ex; mu = A(sp['muffler']); m.lathe([(.022, -.02), (.058, -.012), (.062, 0), (.062, .52), (.058, .532), (.022, .54)], mu, REAR, 'exhaust', k=40); [m.lathe([(.0625, y), (.066, y + .004), (.066, y + .02), (.0625, y + .024)], mu, REAR, 'exhaust', k=40) for y in (.06, .43)]; [m.box((mu[0], mu[1] + y, mu[2] + .085), (.02, .025, .06), 'chassis', b=.003) for y in (.07, .44)]
        # battery box, brake lines
        m.box((-.22, ty + .35, float(fz(ty)) - .01), (.19, .26, .19), 'chassis', b=.008); cable(m, [(float(fx(y)) - .035, y, float(fz(y)) + .02) for y in np.linspace(c.yf + .4, c.yr - .3, 7)], .003, 'steel', n=40)
        T = sp.get('tank')
        if T:
            y, z, l, w, h_, st = T; m.cushion((0, y, z), (w, l, h_), min(l, h_) * .36, st, puff=.004, res=.025); q = rpoly([(-w / 2 - .012, y - l / 2 - .012, .05), (w / 2 + .012, y - l / 2 - .012, .05), (w / 2 + .012, y + l / 2 + .012, .05), (-w / 2 - .012, y + l / 2 + .012, .05)], 6); m.sweep([(a, b, z) for a, b in dense(np.vstack([q, q[:1]]), .04)], [(-.010, -.0022), (.010, -.0022), (.010, .0022), (-.010, .0022)], st, closed=True); xf = sp.get('filler', (w * .36, y + l * .1, z + h_ * .5, .05)); m.lathe([(.024, 0), (.024, xf[3]), (.034, xf[3] + .002), (.036, xf[3] + .008), (.036, xf[3] + .018), (.030, xf[3] + .024), (0, xf[3] + .027)], xf[:3], None, sp['bright'], k=40)
        if outer: # painted frame side with a pressed reveal, seen between body and running board
            y0, y1, z0, z1, x = outer; y0 -= .32; m.sym = True; xx = x if callable(x) else (lambda y: np.where(A(y, float) < c.y0, c.side(np.minimum(y, c.y0), z1)[..., 0], c.bx(np.maximum(y, c.y0), z1)) - .004) if x is None else (lambda y: 0 * y + x); f = lambda y, z: np.stack([xx(y), y, z], -1); ys = np.linspace(y0, y1, 50); zz0 = curve(z0) if hasattr(z0, '__len__') else (lambda y: 0 * y + z0); zt_ = lambda y: np.where(A(y, float) < c.hr, max(z1, c.zb), np.maximum(z1, np.interp(y, [c.hr, c.y0], [c.sp['hood'].get('cowlz', c.sill + .02), c.sill]))) + .003; H = lambda y, z: -.005 * sstep(.016, .024, np.minimum(z - zz0(y), z1 - .008 - z)) * sstep(y0 + .05, y0 + .06, y) * (1 - sstep(y1 - .06, y1 - .05, y)); ys = np.unique(np.concatenate([ys, [c.hr - .001, c.hr + .001]])); m.panel(f, [(y, float(zz0(y))) for y in ys] + [(y, float(zt_(y))) for y in ys[::-1]], [], .009, sp['fst'], out=(0, 0, (zz0(0.) + z1) / 2), edge=.02, height=H, flange=.012); m.grid(np.stack([np.stack([xx(ys), ys, zt_(ys)], 1), np.stack([xx(ys) - .10, ys, zt_(ys) + .001], 1)], 1), sp['fst'], out=(.3, 0, 0)); m.sym = False
    # ---- engines ----
    def spark(c, p, n, st='white'): M = aim(n); c.m.lathe([(.0115, 0), (.0115, .009), (.0085, .010), (.0075, .012), (.0078, .030), (.0055, .040), (.004, .041), (.004, .050), (0, .051)], p, M, st, k=16, key='spark')
    def pulleyfan(c, p, r, blades=4):
        m = c.m; m.lathe([(0, -.012), (.052, -.012), (.056, -.006), (.045, 0), (.056, .006), (.052, .012), (0, .012)], p, FRONT, 'iron', k=40)
        for i in range(blades): a = i * 2 * PI / blades + .5; M = rot(0, a) @ rot(0, 0, .55); m.box(A(p) + A([0, -.035, 0]) + rot(0, a) @ A([0, 0, r * .56]), (.075, .003, r * .88), 'enamel', M=M, b=.001); m.box(A(p) + A([0, -.03, 0]) + rot(0, a) @ A([0, 0, r * .2]), (.02, .005, r * .35), 'enamel', M=M, b=.001)
    def vbelt(c, y, pts):
        """V-belt round pulleys given as (x, z, r)."""
        from itertools import cycle
        P = [];
        for x, z, r in pts: P += [(x + r * math.cos(a), z + r * math.sin(a)) for a in np.linspace(0, 2 * PI, 40)]
        P = sorted(set(P)); h = []
        def half(ps):
            o = []
            for p in ps:
                while len(o) > 1 and (o[-1][0] - o[-2][0]) * (p[1] - o[-2][1]) - (o[-1][1] - o[-2][1]) * (p[0] - o[-2][0]) <= 0: o.pop()
                o.append(p)
            return o[:-1]
        h = half(P) + half(P[::-1]); q = dense(A(h), .02); q = np.vstack([q, q[:1]]); c.m.sweep(np.stack([q[:, 0], q[:, 0] * 0 + y, q[:, 1]], 1), [(-.004, -.006), (.004, -.007), (.004, .007), (-.004, .006)], 'rubber', up=(0, 1, 0), closed=True)
    def radiator(c, yr, zt, w=.40, zb=.55):
        m = c.m; m.sym = False; m.cushion((0, yr + .03, zt - .075), (w, .085, .10), .03, 'enamel', puff=.004, res=.03); m.box((0, yr + .03, (zt - .12 + zb) / 2), (w, .06, zt - .12 - zb), 'core', b=.002); m.box((0, yr + .03, zb - .02), (w, .075, .06), 'enamel', b=.012); [m.box((s * (w / 2 + .008), yr + .03, (zt + zb) / 2 - .04), (.016, .075, zt - zb), 'chassis', b=.003) for s in (1, -1)]
    def hose(c, pts, r=.022):
        m = c.m; m.tube(pts, r, 'rubber', k=20, n=24); p = spline(pts, 24)
        for i, j in ((2, 1), (-3, -2)): m.lathe([(r + .001, -.006), (r + .004, -.005), (r + .004, .005), (r + .001, .006)], p[i], aim(unit(p[j] - p[i])), 'steel', k=24)
    def firewall_kit(c, y, zt):
        m = c.m; m.sym = False; m.box((-.25, y - .035, zt - .24), (.13, .055, .10), 'enamel', b=.008); [m.lathe([(.006, 0), (.006, .012), (0, .013)], (-.25 + dx, y - .065, zt - .24), FRONT, 'brass', k=12) for dx in (-.04, 0, .04)]; m.lathe([(.032, 0), (.034, .004), (.034, .085), (.028, .095), (.010, .098), (.010, .11), (0, .111)], (.24, y - .045, zt - .30), None, 'brass', k=36); cable(m, [(.24, y - .045, zt - .19), (.15, y - .06, zt - .16), (-.05, y - .05, zt - .18), (-.21, y - .06, zt - .22)], .0045); cable(m, [(.24, y - .045, zt - .30), (.26, y - .06, zt - .45), (.20, y - .10, .62)], .004, 'brass')
    def engine(c):
        """Fills the space between radiator and firewall."""
        m, sp = c.m, c.sp; E = sp['engine']; m.at('engine', (0, 0, 0)); m.sym = False; yr = float(c.gy(0, .8)) + .135; yf = c.hr + .02; zt = float(c.zc(c.hf + .1)); c.radiator(yr, zt - E.get('rt', .03), E.get('radw', .40)); c.firewall_kit(yf, float(c.zc(c.hr))); (c.v8 if E['kind'] == 'v8' else c.inline)(yr, yf, zt, E); m.at('body')
    def v8(c, yr, yf, zt, E):
        m = c.m; y0, y1 = yr + .20, yf - .12; ym, l = (y0 + y1) / 2, y1 - y0; zc = E.get('zc', .60); st = 'engine'; T = rot(0, PI / 4); nrm, ac = T[:, 2], T[:, 0]; m.sym = False; m.box((0, ym, zc - .02), (.30, l, .20), st, b=.025); pan = [(-.15, 0), (.15, 0), (.14, -.05), (.10, -.12), (-.10, -.12), (-.14, -.05)]; m.sweep([(0, y0 + .02, zc - .12), (0, y1 - .02, zc - .12)], rpoly([(*p, .02) for p in pan], 5), st, caps=True); m.box((0, ym, zc - .122), (.33, l * .98, .012), st, b=.003); m.sym = True
        m.box((.115, ym, zc + .055), (.185, l, .15), st, M=T, b=.014); hd = A([.115, ym, zc + .055]) + nrm * .078; f = lambda u, v: hd + u[..., None] * ac + (v)[..., None] * Y_; o = rpoly([(-.098, -l / 2, .03), (.090, -l / 2, .03), (.090, l / 2, .03), (-.098, l / 2, .03)], 6); lobes = lambda u, v: .010 * sstep(0, .02, np.minimum(np.minimum(u + .098, .09 - u), l / 2 - np.abs(v))) + .007 * sum(np.exp(-(((u + .012) / .045) ** 4 + ((v - (i - 1.5) * l / 4.25) / .042) ** 4)) for i in range(4)); m.panel(f, o, [], .010, 'alu' if E.get('alu') else st, edge=.012, out=(0, ym, 0), flange=.028, height=lobes)
        nuts = [(s * (.078 if s > 0 else -.0), 0) for s in ()]; V = [(-.085, (i - 2.5) * l / 5.4) for i in range(6)] + [(.077, (i - 2.5) * l / 5.4) for i in range(6)] + [(-.002, (i - 2) * l / 4.25) for i in range(5)] + [(.04, (i - 1.5) * l / 4.25 + .062) for i in range(4)]
        for u, v in V: m.bolt(hd + ac * u + Y_ * v + nrm * .010, nrm, r=.0075, h=.008, st='steel', stud=True)
        for i in range(4): p = hd + ac * .018 + Y_ * ((i - 1.5) * l / 4.25) + nrm * .016; c.spark(p, nrm); e = p + nrm * .050; cable(m, [e, e + nrm * .025 + A([-.01, -.02, 0]), hd + ac * .10 + Y_ * ((i - 1.5) * l / 4.25 - .04) + nrm * .06, (.17, y0 - .02, zc + .09 + i * .010)], .0036)
        m.sweep([(.175, y0 - .03, zc + .10), (.19, ym, zc + .135), (.19, y1 - .06, zc + .14)], circ(.012), 'enamel', caps=True); m.tube([(.175, y0 - .02, zc + .10), (.13, y0 - .07, zc + .04), (.07, y0 - .09, zc - .01)], .012, 'enamel', k=14, n=14)
        # water pumps, hoses
        p = hd + ac * (-.02) + A([0, -l / 2 + .03, 0]) + nrm * .02; m.lathe([(.032, -.02), (.034, .015), (.026, .03)], p, aim(unit(nrm + A([-.2, -.8, 0]))), st, k=28); c.hose([p + A([.0, -.02, .02]), p + A([-.02, -.07, .05]), (.135, yr + .13, zt - .12), (.13, yr + .055, zt - .10)]); c.hose([(.17, y0 + .02, zc - .03), (.18, y0 - .06, zc - .05), (.15, yr + .10, zc - .02), (.14, yr + .05, zc - .03)], .020)
        # exhaust manifolds along the outside, ending down at the rear
        ye = np.linspace(y0 + .05, y1 - .05, 20); m.tube([(.235, y0 + .02, zc + .0), (.262, y0 + .08, zc - .01), (.268, ym, zc - .02), (.262, y1 - .03, zc - .04), (.245, y1 + .05, zc - .09), (.235, y1 + .09, zc - .20)], .027, 'exhaust', k=22, n=60); [m.box((.215, ym + (i - 1) * l * .37, zc + .005), (.085, .05, .055), 'exhaust', M=rot(0, .3), b=.012) for i in range(3)]; [m.bolt((.240, ym + (i - 1) * l * .37 + s * .035, zc + .035), (.9, 0, .4), r=.006, st='iron') for i in range(3) for s in (-1, 1)]
        m.sym = False
        # valley cover and intake manifold
        m.box((0, ym + .01, zc + .150), (.20, l * .88, .022), 'alu', b=.008); m.box((0, ym + .02, zc + .178), (.085, l * .66, .050), 'alu', b=.022); [m.sweep(spline([(0, ym + .02 + (i - 1) * l * .25, zc + .185), (s * .06, ym + .02 + (i - 1) * l * .29, zc + .180), (s * .11, ym + .02 + (i - 1) * l * .31, zc + .152)], 10), rpoly([(-.028, -.018, .012), (.028, -.018, .012), (.028, .018, .012), (-.028, .018, .012)], 4), 'alu') for i in range(3) for s in (1, -1)]; [m.bolt((s * .088, ym + .01 + (i - 2) * l * .20, zc + .161), r=.006, st='steel') for i in range(5) for s in (1, -1)]
        # carburettor and air cleaner
        q = A([0, ym + .03, zc + .200]); m.box(q + A([0, 0, .006]), (.08, .075, .012), 'alu', b=.004); m.lathe([(.026, .01), (.026, .03), (.034, .034), (.034, .062), (.026, .070), (.030, .078), (.032, .095)], q, None, 'alu', k=36); m.cushion(q + A([0, -.048, .050]), (.055, .05, .055), .012, 'alu', puff=0, res=.02); m.lathe([(.0045, 0), (.0045, .03), (0, .03)], q + A([.032, 0, .05]), LEFT, 'brass', k=10); m.lathe([(.030, .092), (.040, .096), (.082, .100), (.090, .108), (.090, .150), (.084, .160), (.02, .166), (.012, .170), (0, .172)], q, None, 'enamel', k=64); [m.lathe([(.0905, z), (.092, z + .002), (.0905, z + .004)], q, None, 'enamel', k=64) for z in (.116, .128, .140)]
        cable(m, [q + A([.05, 0, .03]), q + A([.12, .06, .03]), (.12, y1, zc + .17), (.14, yf, zc + .20)], .003, 'steel'); cable(m, [(0, y1 - .02, zc + .24), (.03, y1 - .08, zc + .26), q + A([.0, .07, .05]), q + A([0, .03, .055])], .004, 'brass')
        # generator with the fan on its nose, belt, crank pulley, distributor, filler, fuel pump, starter
        g = A([0, y0 + .035, zc + .245]); m.lathe([(0, .105), (.030, .103), (.052, .096), (.054, .085), (.054, -.075), (.050, -.088), (.018, -.094), (.018, -.12)], g, REAR, 'enamel', k=48); [m.lathe([(.0545, z), (.0560, z + .002), (.0560, z + .012), (.0545, z + .014)], g, REAR, 'steel', k=48) for z in (.066, -.07)]; m.box(g + A([0, .02, -.062]), (.05, .09, .03), st, b=.006); yp = y0 - .085; c.pulleyfan((0, yp, g[2]), min(.19, zt - .06 - g[2] + .16)); m.lathe([(0, -.016), (.070, -.016), (.074, -.008), (.062, 0), (.074, .008), (.070, .016), (0, .016)], (0, yp, zc - .06), FRONT, 'iron', k=48); m.lathe([(.018, 0), (.018, .05), (.012, .05), (.012, .02), (0, .02)], (0, yp - .015, zc - .06), FRONT, 'steel', k=20); c.vbelt(yp, [(0, g[2], .052), (0, zc - .06, .069)])
        m.lathe([(.062, 0), (.062, .02), (.050, .028), (.050, .065), (.030, .075), (0, .078)], (0, y0 + .005, zc + .035), FRONT, 'enamel', k=48); [m.lathe([(.010, 0), (.010, .03), (0, .032)], (s * .058, y0 - .045, zc + .035 + dz), LEFT * A([[s, 1, s]]) if s > 0 else rot(0, -PI / 2), 'enamel', k=14) for s in (1, -1) for dz in (-.015, .015)]
        f = A([0, y1 - .055, zc + .165]); m.lathe([(.040, 0), (.032, .012), (.022, .02), (.022, .085), (.034, .090), (.038, .098), (.038, .118), (.030, .126), (0, .128)], f + A([.055, -.01, 0]), None, 'enamel', k=36); m.lathe([(.034, 0), (.030, .02), (.034, .03), (.040, .034), (.040, .042), (.034, .048), (.028, .066), (.010, .074), (0, .075)], f + A([-.04, 0, 0]), None, 'alu', k=36)
        m.lathe([(0, -.09), (.045, -.085), (.048, -.07), (.048, .09), (.03, .10), (0, .10)], (-.20, y1 + .02, zc - .15), REAR, 'enamel', k=36)
        m.lathe([(.17, 0), (.175, .02), (.165, .10), (.11, .16), (.085, .30), (.06, .34)], (0, y1 - .01, zc - .02), REAR, st, k=48)
    def inline(c, yr, yf, zt, E):
        m = c.m; n = E['n']; y1 = yf - E.get('back', .10); y0 = max(yr + .17, y1 - E['len']); ym, l = (y0 + y1) / 2, y1 - y0; zb = E.get('zb', .56); H = E.get('h', .28); zh = zb + H; W = E.get('w', .17); st = 'engine'; m.sym = False; p = l / n; cy = [y0 + p * (i + .5) for i in range(n)]; P = lambda y: y
        m.box((0, ym, (zh + zb) / 2), (W, l, H), st, b=.012); m.box((0, ym, zb - .02), (W * 1.55, l * .99, .12), st, b=.02); pan = [(-W * .78, 0), (W * .78, 0), (W * .72, -.06), (W * .45, -.15), (-W * .45, -.15), (-W * .72, -.06)]; m.sweep([(0, y0 + .02, zb - .08), (0, y1 - .02, zb - .08)], rpoly([(*q, .02) for q in pan], 5), 'enamel', caps=True); m.box((0, ym, zb - .082), (W * 1.68, l * .99, .012), st, b=.003); [m.bolt((s * W * .81, y0 + .03 + (l - .06) * i / 9, zb - .076), r=.006, st='steel') for i in range(10) for s in (1, -1)]
        m.box((0, ym, zh + .003), (W * 1.12, l + .012, .006), 'exhaust', b=.001); m.box((0, ym, zh + .028), (W * 1.10, l + .010, .044), E.get('headst', st), b=.010)
        ohv = E.get('ohv')
        if ohv:
            q = rpoly([(-.062, 0, .004), (.062, 0, .004), (.056, .075, .03), (-.056, .075, .03)], 7); m.sweep([(0, y0 + .025, zh + .050), (0, y1 - .025, zh + .050)], q, 'enamel', caps=True); [m.lathe([(.010, 0), (.010, .006), (.014, .008), (.014, .014), (0, .016)], (0, y, zh + .125), None, 'steel', k=6) for y in (y0 + l * .25, y0 + l * .75)]; m.lathe([(.022, 0), (.022, .03), (.028, .034), (.028, .05), (0, .054)], (0, y0 + .09, zh + .12), None, 'enamel', k=28)
            for y in cy: c.spark((W * .5, y, zh + .01), unit(A([1, 0, .35]))); cable(m, [(W * .5 + .055, y, zh + .025), (W * .5 + .09, y, zh + .06), (W * .5 + .05, lerp(y, ym, .5), zh + .11), (W * .5 + .02, ym, zh + .10)], .0036)
        else:
            for i in range(n + 1): [m.bolt((s * W * .40, min(max(y0 + p * i, y0 + .015), y1 - .015), zh + .050), r=.0075, h=.009, st='steel', stud=True) for s in (1, -1)]
            for y in cy: m.bolt((W * .10 - .05, y, zh + .050), r=.0075, st='steel', stud=True); c.spark((W * .16, y, zh + .050), Z_); cable(m, [(W * .16, y, zh + .10), (W * .22, y, zh + .115), (W * .42, lerp(y, ym, .55), zh + .11), (W * .30, ym + (y - ym) * .06, zh + .10)], .0036)
        # distributor on top or side
        dp = A([W * .30, ym, zh + .05]) if not ohv else A([W * .5 + .05, ym, zh - .02]); m.lathe([(.016, 0), (.016, .03), (.036, .036), (.038, .042), (.038, .060), (.034, .066), (.033, .085), (.020, .095), (.010, .096), (.010, .105), (0, .106)], dp, None, 'enamel', k=36)
        # manifolds on the right (car's left in America is the steering side)
        s = E.get('side', -1); xm = s * (W * .5 + .045); m.tube([(xm + s * .02, y0 + .03, zh - .10), (xm + s * .03, ym, zh - .115), (xm + s * .02, y1 - .06, zh - .12), (xm + s * .03, y1 - .02, zh - .18), (xm + s * .02, y1 - .0, zb - .10)], .030, 'exhaust', k=24, n=60); 
        for i, y in enumerate(cy): m.box((xm - s * .012, y, zh - .085), (.08, .040, .045), 'exhaust', b=.012); m.bolt((xm + s * .0, y + p * .5 * (1 if i < n - 1 else -.8), zh - .07), (s, 0, 0), r=.007, st='brass')
        m.tube([(xm - s * .01, y0 + l * .18, zh - .05), (xm + s * .012, ym, zh - .035), (xm - s * .01, y1 - l * .18, zh - .05)], .024, 'alu' if not E.get('ironint') else st, k=20, n=30); up_ = E.get('updraft', 1); q = A([xm + s * .045, ym, zh - (.16 if up_ else -.02)]); m.lathe([(.034, .0), (.036, .012), (.036, .050), (.026, .056), (.024, .09), (.036, .094), (.036, .102)] if up_ else [(.034, 0), (.028, .02), (.036, .03), (.036, .065), (.03, .075), (.03, .10)], q, None, E.get('carbst', 'alu'), k=36); m.cushion(q + A([s * .03, -.03, .03]), (.05, .055, .05), .012, E.get('carbst', 'alu'), puff=0, res=.02)
        if up_: m.tube([q + A([0, 0, .02]), q + A([s * .02, -.06, .0]), q + A([s * .02, -.13, .01])], .024, 'enamel', k=20, n=14); m.lathe([(.024, 0), (.042, .01), (.044, .02), (.044, .09), (.03, .10), (0, .10)], q + A([s * .02, -.13, .01]), FRONT, 'enamel', k=36)
        else: m.lathe([(.03, .10), (.075, .105), (.080, .115), (.080, .165), (.07, .175), (0, .18)], q, None, 'enamel', k=48)
        cable(m, [q + A([s * .05, -.03, .02]), q + A([s * .06, .05, -.06]), (s * .20, y1 + .04, zb - .02)], .004, 'brass')
        # front: timing cover, water pump, fan, belt, hoses, generator, starter, filler
        zf = zh - .06; m.box((0, y0 - .012, zb + .02), (W * 1.2, .028, .20), st, b=.010); m.lathe([(0, -.014), (.066, -.014), (.070, -.007), (.060, 0), (.070, .007), (.066, .014), (0, .014)], (0, y0 - .06, zb - .04), FRONT, 'iron', k=48); m.lathe([(.044, .0), (.040, .03), (.022, .04), (.020, .07)], (0, y0, zf), FRONT, st, k=36); c.pulleyfan((0, y0 - .06, zf), min(.20, zt - .05 - zf + .15), E.get('blades', 4)); gx = -s * (W * .5 + .075); g = A([gx, y0 + .10, zh - .14]); m.lathe([(0, .10), (.028, .098), (.050, .092), (.052, .082), (.052, -.078), (.048, -.09), (.018, -.095), (.018, -.155)], g, REAR, 'enamel', k=44); m.box(g + A([s * .05, 0, -.03]), (.06, .09, .02), 'iron', b=.004); m.lathe([(0, -.011), (.040, -.011), (.044, -.005), (.034, 0), (.044, .005), (.040, .011), (0, .011)], (gx, y0 - .06, g[2]), FRONT, 'iron', k=40); c.vbelt(y0 - .06, [(0, zf, .052), (0, zb - .04, .066), (gx, g[2], .041)])
        c.hose([(0, y0 + .05, zh + .045), (0, y0 + .02, zh + .085), (0, y0 - .08, zt - .11), (0, yr + .06, zt - .10)], .024); c.hose([(-s * .07, y0 + .0, zf - .06), (-s * .12, y0 - .08, zb + .02), (-s * .13, yr + .07, zb + .0)], .021); m.lathe([(.030, 0), (.024, .012), (.024, .10), (.032, .104), (.034, .12), (.026, .128), (0, .13)], (-s * (W * .5 + .04), y1 - l * .3, zb + .03), None, 'enamel', k=32); m.lathe([(0, -.10), (.046, -.095), (.050, -.08), (.050, .08), (.03, .10), (0, .10)], (-s * (W * .75 + .04), y1 - .05, zb - .05), REAR, 'enamel', k=36); m.lathe([(.17, 0), (.175, .02), (.165, .09), (.11, .15), (.085, .30), (.06, .34)], (0, y1 - .005, zb - .0), REAR, st, k=48)
        if E.get('magcover'): pass
    # ---- cabin ----
    def cabin(c):
        m, sp, b = c.m, c.sp, c.b; I = sp['cabin']; m.sym = False; m.at('body'); y0 = c.y0; fl = I.get('floor', c.sill + .02); X = lambda y: float(c.w(y)) * float(c.prof(c.sill)) - .06; st = sp['trimst']
        yr = I['seats'][-1][0]; k = 14; ys = np.linspace(c.hr + .28, I.get('floor_end', c.yr - .42), 30); m.grid(np.stack([np.stack([np.linspace(-X(y), X(y), k), np.full(k, y), np.full(k, fl) + .03 * np.exp(-(np.linspace(-X(y), X(y), k) / .11) ** 2) * sstep(.9, .1, y - y0)], 1) for y in ys]), 'mat', out=(0, 0, 0)); tb = np.linspace(0, 1, 10); xt = X(c.hr + .1); m.grid(np.stack([np.stack([np.linspace(-xt, xt, k), np.full(k, lerp(c.hr + .28, c.hr + .055, t)), np.full(k, lerp(fl, fl + .24, t))], 1) for t in tb]), 'mat', out=(0, 0, 0))
        def seat(y, z, w, D, H_, back, x=0., pl=None, legs=True, rake=.22, cush=.165):
            rs = .012 / sp.get('fine', 1.) ** .6
            pl = pl or max(3, int(w / .105)); m.cushion((x, y, z + cush / 2), (w, D, cush), .045, st, M=rot(-.10), puff=.022, pleats=pl, sag=.006, seed=int(y * 10) + 3, welt=st, res=rs); t = rake; bm = rot(-t); o = A([x, y + D / 2 + .035, z + cush * .75]); m.cushion(o + bm @ A([0, .02, back / 2]), (w, .13, back), .045, st, M=bm, puff=.020, pleats=pl, sag=.006, seed=int(y * 10) + 5, top=1, welt=None, res=rs)
            m.panel(lambda u, v: (np.stack([u, 0 * u + .092, v], -1) @ bm.T) + o, rpoly([(-w * .47, .02, .04), (w * .47, .02, .04), (w * .47, back * .93, .06), (-w * .47, back * .93, .06)], 6), [], .05, st, out=o, edge=.03, flange=.012, height=lambda u, v: .004 * np.cos(v * 9))
            if legs: m.box((x, y + .02, (z + fl) / 2 - .005), (w * .90, D * .84, z - fl - .02), 'enamel', b=.012); [m.tube([(x + s * w * .44, y - D * .3, fl), (x + s * w * .44, y - D * .3, z + .02), (x + s * w * .44, y + D * .4, z + .02), (x + s * w * .44, y + D * .4, fl)], .010, 'enamel', k=10) for s in (1, -1)]
        for i, (y, kind) in enumerate(I['seats']):
            z = I.get('z', fl + .16) + (.02 if i else 0); w = I['w'] if not i else I.get('w2', I['w']); w = min(w, 2 * (float(np.min(c.bx(A([y - .2, y + .20, y + .42, y + .44]), A([z + .25, z + .25, z + .25, min(z + .58, c.belt + .3)])))) - .068))
            if kind == 'bucket': [seat(y, z, .50, .47, 0, I.get('back', .50), x=s * .275) for s in (1, -1)]
            elif kind == 'bench': seat(y, z, w, .48, 0, I.get('back', .50))
            else: seat(y, z, w, .50, 0, I.get('back2', .52), legs=False); m.box((0, y - .03, (z + fl) / 2), (w * .97, .44, z - fl), st, b=.01)
            for s in (1, -1): c.m.empties[f'seat_{2 * i + (0 if s > 0 else 1)}'] = A([s * I.get('sx', .29), y, z + .165])
        if I.get('shelf'): y, z, d = I['shelf']; m.box((0, y, z), (X(0) * 1.7, d, .012), 'liner', b=.003)
        # dash: pressed panel with rolled lower edge and an instrument insert
        zd, h, yd = I.get('dz', c.belt - .115), I.get('dh', .155), I.get('dy', y0 + .045); xw = float(c.w(yd)) * float(c.prof(zd)) - .018; ds = I.get('dst', 'garnish'); ob = I.get('gauge', (.0, .0, .155, .062, .06)); gx, gz, gw, gh, gr = ob; bowd = lambda x: -.020 * (1 - (x / xw) ** 2)
        F = lambda x, z: np.stack([x, yd + bowd(x) + .25 * (z - zd) * 0 + .018 * np.clip((zd - z) / h, -1, 1) ** 2, z], -1); hol = rpoly([(gx - gw, zd + gz - gh, gr), (gx + gw, zd + gz - gh, gr), (gx + gw, zd + gz + gh, gr), (gx - gw, zd + gz + gh, gr)], 10); out = rpoly([(-xw, zd - h / 2, .03), (xw, zd - h / 2, .03), (xw, zd + h / 2, .01), (-xw, zd + h / 2, .01)], 6); gb = I.get('glovebox'); dh = (lambda x, z: -.002 * np.exp(-((np.abs(np.maximum(np.abs(x - gb[0]) - gb[1], np.abs(z - zd) - gb[2]))) / .0022) ** 2)) if gb else None
        m.panel(F, out, [hol], .012 if gb else .02, ds, out=(0, yd - 1, zd), edge=.015, flange=.024, thick=.0014, height=dh); m.grid(np.stack([F(np.linspace(-xw, xw, 24), np.full(24, zd + h / 2)), c.F(np.linspace(-xw, xw, 24), np.full(24, float(c.zc(y0)) + .012)) + A([0, .02, 0])] if not c.open else [F(np.linspace(-xw, xw, 24), np.full(24, zd + h / 2)), c.top(np.full(24, y0 - .005), 1 - np.abs(np.linspace(-1, 1, 24)) * .999) * np.stack([np.sign(np.linspace(-1, 1, 24)), np.ones(24), np.ones(24)], 1)]), ds, out=(0, yd, zd - 1), thick=.002)
        lo, hi = hol.min(0), hol.max(0); i0 = len(m.chunks); old = m.dens; m.panel(lambda x, z: F(x, z) + A([0, -.006, 0]), offset(hol, .003), [], .02, 'dash', out=(0, yd - 1, zd), edge=.02); ch = m.chunks[i0]; q = (ch.UV - lo) / (hi - lo); q[:, 0] = 1 - q[:, 0]; ch.UV = q; ch.dens = .42 * 3; m.bead(F, hol, [(-.007, -.002), (-.006, .004), (0, .007), (.006, .004), (.007, 0)], sp['bright'], closed=True, out=(0, yd - 1, zd)); m.panel(lambda x, z: F(x, z) + A([0, .004, 0]), offset(hol, -.001), [], .05, 'glass', out=(0, yd - 1, zd), edge=.02)
        for x in I.get('knobs', (gx - gw - .05, gx - gw - .10, gx + gw + .05)): p = F(A(x), A(zd - .02)); m.lathe([(.011, 0), (.011, .003), (.005, .004), (.005, .016), (.010, .018), (.012, .024), (.010, .031), (0, .033)], p, REAR, 'knob', k=28)
        # steering
        sw = I['wheel']; o = A(sw['o']); t = sw.get('tilt', .85); R = rot(-t); ax = R[:, 2]; r = sw.get('r', .215); m.at('steering_wheel', o); a = np.linspace(0, 2 * PI, 145); ring = np.stack([np.cos(a) * r, np.sin(a) * r, a * 0], 1) @ R.T + o; g = 1 + .05 * np.cos(a * 40) * (np.sin(a) < .99); m.sweep(ring, circ(.0125, 16) * A([1, .86]), 'wheelrim', up=ax, closed=True, scale=g); n = sw.get('spokes', 4)
        for i in range(n): th = i / n * 2 * PI + (PI / 4 if n == 4 else PI / 2); d = A([math.cos(th), math.sin(th), 0]) @ R.T; m.sweep(spline([o - ax * .030 + d * .025, o - ax * .026 + d * r * .45, o - ax * .006 + d * r * .85, o + d * (r - .006)], 16), rpoly([(-.012, -.004, .004), (.012, -.004, .004), (.012, .005, .004), (-.012, .005, .004)], 4), sw.get('sst', 'wheelrim'), up=ax, scale=np.linspace(1.25, .8, 16))
        m.lathe([(.022, -.075), (.034, -.050), (.040, -.036), (.040, -.020), (.030, -.010), (.027, -.004), (.020, .004), (.010, .008), (0, .009)], o, R, 'wheelrim', k=48); m.lathe([(.017, -.002), (.017, .009), (.013, .013), (0, .014)], o, R, 'knob', k=32); m.at('body'); tl = (o[2] - fl - .12) / ax[2]; foot = o - ax * tl; m.tube([o - ax * .06, foot, foot - ax * .18], .019, 'enamel', k=20); m.lathe([(.05, 0), (.045, .012), (.022, .02)], foot, R, 'rubber', k=32); q = o - ax * .30; m.box((q[0], (q[1] + yd) / 2 - .01, q[2] + .035), (.055, .07, .035), ds, b=.008)
        if sw.get('lever'): [m.tube([o - ax * .045, o - ax * .040 + A([s * .10, .03, .01]), o - ax * .036 + A([s * .15, .05, .012])], .0045, sp['bright'], k=10, n=10) for s in (1, -1)]
        # pedals, gear lever, handbrake
        px = o[0]; py = c.hr + .17
        for x, w, h_ in ((px + .055, .058, .056), (px - .065, .058, .056)): p = A([x, py + .05, fl + .20]); M = rot(-.85); m.cushion(p, (w, .016, h_), .006, 'rubber', M=M, puff=.002, res=.02, top=1); m.tube([p + A([0, -.012, -.01]), p + A([-.005, -.045, -.05]), p + A([-.015, -.075, -.12])], .009, 'steel', k=12, n=10)
        p = A([px - .16, py + .03, fl + .15]); m.cushion(p, (.042, .012, .15), .005, 'rubber', M=rot(-.85), puff=.001, res=.03, top=1); gy = py + .20; m.lathe([(.075, 0), (.070, .012), (.045, .030), (.030, .060), (.022, .068), (.012, .070)], (0, gy, fl + .02), None, 'rubber', k=40); m.tube([(0, gy, fl + .06), (.004, gy + .05, fl + .22), (.012, gy + .14, fl + .40)], .0075, sp['bright'], k=14, n=24, scale=np.linspace(1.25, .85, 24)); m.lathe([(.008, -.024), (.018, -.014), (.022, 0), (.019, .013), (.010, .021), (0, .022)], (.013, gy + .148, fl + .418), None, 'knob', k=36); m.tube([(.10, gy - .02, fl + .01), (.10, gy + .02, fl + .24), (.10, gy + .05, fl + .34)], .009, 'enamel', k=12, n=12); m.tube([(.10, gy + .045, fl + .32), (.10, gy + .058, fl + .37)], .013, 'rubber', k=14)
        if not c.open and not I.get('novisor'): # sun visor and dome light
            z = c.ztf - .012; y = float(c.F(A(0.), A(z))[1]) + .085; m.cushion((.32, y + .02, z - .035), (.40, .012, .11), .005, 'liner', M=rot(.55), puff=.001, res=.04, top=1); m.tube([(.10, y, z + .02), (.54, y, z + .02)], .004, sp['bright'], k=8)
        if I.get('domelight'): yy = I['domelight']; zz = float(curve(b['crown'])(yy)) - .048; m.lathe([(.055, 0), (.055, -.006), (.045, -.010)], (0, yy, zz), None, sp['bright'], k=40); m.lathe([(.045, -.008), (.03, -.020), (0, -.024)], (0, yy, zz), None, 'glass', k=32)
        # firewall inside: kick panels
        m.at('body')
    def build(c, extras=()):
        m = c.m; c.grille(); c.hood(); c.cowl(); c.body(); c.windscreen() if sp_(c, 'screen') else None; c.top_up() if sp_(c, 'top') == 'up' else c.top_down() if sp_(c, 'top') else None; c.fender('f'); c.fender('r'); c.boards(); c.lamps(); c.wheels(); c.bumper('f'); c.bumper('r'); c.plates(); c.chassis(); c.engine(); c.cabin()
        for f in extras: m.sym = False; m.at('body'); getattr(c, 'x_' + f)()
        return m
    # ---- extras ----
    def x_mesh_radiator(c): pass
    def x_whitetop(c): pass
    def x_spotlight(c):
        m = c.m; p, N = c.nrm(.02, c.belt + .10); o = p + A([.10, -.10, .06]); m.at('spotlight', o); M = rot(PI / 2) ; r = .070; st = c.sp['bright']; m.lathe([(0, -.095), (r * .4, -.09), (r * .75, -.06), (r * .95, -.02), (r, 0)], o, M, 'enamel', k=56); m.lathe([(r, 0), (r * 1.06, .004), (r * 1.06, .012), (r * .93, .016)], o, M, st, k=56); c.lens(o, r * .94, .010, .010, 'light_head'); m.tube([o + A([0, .05, -.05]), o + A([-.01, .06, -.08]), p + A([.02, .0, -.01]), p - A([.05, -.05, .01]), p - A([.10, -.16, .03])], .009, st, k=14, n=30); m.lathe([(.012, 0), (.016, .02), (.015, .09), (0, .10)], p - A([.10, -.16, .03]), aim(A([-.3, .9, -.2])), 'knob', k=20); m.at('body')
    def x_beacon(c):
        m = c.m; y = c.b['crown'][1][0] + .02; z = float(curve(c.b['crown'])(y)); m.at('beacon', (0, y, z)); m.lathe([(.075, -.012), (.075, .004), (.060, .012), (.055, .020), (.055, .034)], (0, y, z), None, 'enamel', k=56); m.lathe([(.050, .032), (.054, .045), (.054, .085), (.044, .115), (.022, .130), (0, .133)], (0, y, z), None, 'light_tail', k=56); [m.tube([(.058 * math.cos(a), y + .058 * math.sin(a), z + .03), (.058 * math.cos(a), y + .058 * math.sin(a), z + .09), (.03 * math.cos(a), y + .03 * math.sin(a), z + .135), (0, y, z + .140)], .003, c.sp['bright'], k=8, n=16) for a in np.arange(4) * PI / 2]; m.at('body')
    def x_siren(c):
        m = c.m; G = c.fend['f']; q = G[40, 14]; o = A(q) + A([0, 0, .115]); st = c.sp['bright']; m.at('siren', o); m.lathe([(.030, -.100), (.055, -.094), (.066, -.075), (.068, -.03), (.060, -.015), (.060, .0), (.074, .012), (.078, .022), (.078, .045), (.070, .052), (.052, .054), (.050, .040), (0, .040)], o, rot(PI / 2), st, k=64); [m.box(o + rot(PI / 2) @ (rot(0, 0, a) @ A([.030, 0, .043])), (.040, .004, .004), 'enamel', M=rot(0, -a), b=.001) for a in np.arange(10) * PI / 5]; m.box(o - A([0, -.02, .085]), (.05, .06, .06), st, b=.012); m.box(o - A([0, -.02, .112]), (.09, .10, .012), st, b=.004); m.at('body')
    def x_visor(c):
        m = c.m; X = float(c.P(0, c.ztf)[0]) - .02; u = np.linspace(-1, 1, 40); v = np.linspace(0, 1, 14); U, V = np.meshgrid(u, v, indexing='ij'); z0 = c.ztf - .015; y0 = float(c.F(A(0.), A(z0))[1]) - .012; P = np.stack([U * X, y0 - .165 * V - .012 * (1 - U * U), z0 + .012 - .075 * V ** 1.2 + .010 * (1 - U * U)], 2); m.at('body'); m.grid(P, c.sp['fst'], out=(0, y0, 0), thick=.004, back='enamel'); m.tube(P[:, -1], .005, c.sp['fst'], k=10); [m.tube([(s * (X - .005), y0 - .14, z0 - .05), (s * (X + .004), y0 + .02, z0 - .10)], .006, c.sp['bright'], k=10) for s in (1, -1)]
    def x_trunk_rack(c):
        m, sp = c.m, c.sp; y0 = float(c.yrear(.95)) + .05; y1 = y0 + .40; z = .635; st = sp['bright']; m.at('trunk', (0, y0, z + .02)); f = [(y0, z + .03), (y1, z + .03), (y1 + .005, z + .30), (y1 - .02, z + .44), (y1 - .10, z + .50), (y0 + .03, z + .52), (y0, z + .50)]; q = rpoly([(a, b, .035) for a, b in f], 7); m.sweep([(-.47, 0, 0), (-.466, 0, 0), (.466, 0, 0), (.47, 0, 0)], np.stack([-q[:, 0], q[:, 1]], 1) if False else np.stack([q[:, 0], q[:, 1]], 1), 'topcloth', up=(0, 0, 1), caps=True) if False else None
        X = np.linspace(-.47, .47, 30); r = np.stack([np.stack([np.full(len(q), x), q[:, 0], q[:, 1]], 1) for x in X]); r = np.concatenate([r, r[:, :1]], 1); cy, cz = (y0 + y1) / 2, z + .27; e = np.clip((np.abs(X) - .45) / .02, 0, 1)[:, None]; k = 1 - .035 * e ** 2; r[..., 1] = cy + (r[..., 1] - cy) * k; r[..., 2] = cz + (r[..., 2] - cz) * k; m.grid(r, 'paint', out=(0, cy, cz), closed=(False, True)); kk = np.linspace(.02, 1, 24)[:, None, None]; cc = lambda s: A([s * .47, cy, cz]); [m.grid(cc(s) + (r[i][None] * A([1, 1, 1]) - cc(s)) * kk, 'paint', N=np.tile((s, 0., 0.), (24, r.shape[1], 1)), uv=(r[i][None] * A([1, 1, 1]) * kk + cc(s) * (1 - kk))[..., 1:]) for s, i in ((-1, 0), (1, -1))]
        for x in (-.30, .30): p = np.stack([np.full(len(q), x), q[:, 0], q[:, 1]], 1); p = np.vstack([p, p[:1]]); m.sweep(cy_scale(p, cy, cz, 1.008), [(-.020, -.002), (.020, -.002), (.020, .003), (-.020, .003)], 'leather', up=(1, 0, 0), closed=True); m.box((x, y1 + .008, z + .26), (.055, .012, .05), st, b=.004)
        m.tube([(s_, y1 + .004, z + .385) for s_ in np.linspace(-.468, .468, 10)], .004, 'enamel', k=8); m.box((0, y1 + .008, z + .37), (.08, .016, .06), st, b=.005); m.at('body')
        for x in (-.42, -.21, 0, .21, .42): m.box((x, (y0 + y1) / 2, z), (.022, y1 - y0 + .04, .012), st, b=.004)
        for y in (y0 - .01, y1 + .02): m.tube([(-.47, y, z - .004), (.47, y, z - .004)], .010, st, k=14)
        for s in (1, -1): m.tube([(s * .45, y1 + .02, z), (s * .46, y0 + .10, z - .04), (s * .46, y0 - .10, z - .06)], .012, 'enamel', k=12, n=14)
def cy_scale(p, cy, cz, k): p = p.copy(); p[:, 1] = cy + (p[:, 1] - cy) * k; p[:, 2] = cz + (p[:, 2] - cz) * k; return p
def sp_(c, k): v = c.sp.get(k); return v.get('state', v) if isinstance(v, dict) else v
