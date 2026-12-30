"""Car construction kit: body shells, doors, hoods, fenders, wheels, engines, interiors. See cars.py for the cars themselves.
Car frame: X = car's left, Y = rearward, Z = up, y = 0 at the middle of the car. Side surfaces use (s, z): s runs from the windshield pillar back along the side and round the tail."""
import numpy as np, math
from cars_mesh import *
CIRC = lambda r, k: np.stack([np.cos(np.arange(k) / k * 2 * math.pi), np.sin(np.arange(k) / k * 2 * math.pi)], 1) * r
X_, Y_, Z_ = A([1., 0, 0]), A([0., 1, 0]), A([0., 0, 1])

class Car:
    def __init__(c, sp, q):
        c.sp = sp; c.q = q; m = c.m = MB(q); m.sym = True; c.wr = sp['wr']; c.yf = -sp['zf']; c.yr = c.yf + sp['wb']; c.track = sp['track']; c.empties = {}
        b = c.b = sp['body']; c.y0, c.belt, c.sill, c.yc, c.nr = b['y0'], b['belt'], b['sill'], b['yc'], b.get('nr', 3.); c.w, c.prof, c.yrear, c.ztop = curve(b['w']), curve(b['prof']), curve(b['yr']), curve(b['ztop']); c.rake = b.get('rake', .04)
        c.ztf = float(c.ztop(0)); t = np.linspace(0, 1, 3000); a = math.pi / 2 * (1 - np.cos(t * math.pi)) / 2; X = float(c.w(c.yc)); Y = float(c.yrear(c.belt)) - c.yc; x, y = X * np.cos(a) ** (2 / c.nr), Y * np.sin(a) ** (2 / c.nr)
        c.ta = a; c.tl = np.concatenate([[0], np.cumsum(np.hypot(np.diff(x), np.diff(y)))]); c.Ls = c.yc - c.y0; c.S = c.Ls + c.tl[-1]
        c.gmat = 'dark' if q == 0 else 'glass'; c.closed = not sp.get('open')
        c.fm = 'paint' if sp.get('fender') == 'body' else 'trim'; c.trim = sp.get('trim', 'chrome')
    n = lambda c, *a: c.m.n(*a)
    # ---- body surface ----
    def P(c, s, z):
        s, z = np.broadcast_arrays(A(s, float), A(z, float)); f = c.prof(z); sh = c.rake * np.clip((z - c.belt) / max(c.ztf - c.belt, .1), 0, 1.2) * (1 - sstep(0, .5, s)); ys = c.y0 + s
        a = np.interp(s - c.Ls, c.tl, c.ta); X = float(c.w(c.yc)); xr = X * np.clip(np.cos(a), 0, 1) ** (2 / c.nr); yr = c.yc + (c.yrear(z) - c.yc) * np.sin(a) ** (2 / c.nr); side = s <= c.Ls
        return np.stack([np.where(side, c.w(ys), xr) * f, np.where(side, ys + sh, yr), z], -1)
    def body_x(c, y, z):
        y, z = A(y, float), A(z, float); f = c.prof(z); q = np.clip((y - c.yc) / np.maximum(c.yrear(z) - c.yc, .01), 0, 1); return np.where(y < c.yc, c.w(y), float(c.w(c.yc)) * (1 - q ** c.nr) ** (1 / c.nr)) * f
    # ---- nose: from the grille outline to the windshield base ----
    def setup_nose(c):
        g = c.sp['grille']; G = spline(g['outline'], 120); c.G = G; T = np.gradient(G, axis=0); z0 = c.sp['hood']['z0']; i0 = int(np.argmax((G[:, 1] >= z0) & (G[:, 0] > .5 * G[:, 0].max()))); U = G[i0:]; t = np.gradient(U, axis=0); k = int(np.argmax(-t[:, 0] > t[:, 1])); k = min(max(k, 5), len(U) - 6)
        f = 33; Ga = np.vstack([resample(U[:k + 1], f), resample(U[k:], f)[1:]]); c.gy = lambda x, z: g['y'] + g.get('rake', .05) * (z - G[0, 1]) + g.get('vee', 0) * np.abs(x)
        c.NA = np.stack([Ga[:, 0], c.gy(Ga[:, 0], Ga[:, 1]), Ga[:, 1]], 1)
        X = float(c.w(c.y0)); zb = c.sp['hood'].get('zb', .56); ct = c.sp['hood']['cowl']; n = c.sp['hood'].get('n', 3.4); zs = c.belt - c.sp['hood'].get('drop', .05); z = np.linspace(zb, zs, 40); side = np.stack([X * c.prof(z), z], 1); a = np.linspace(0, math.pi / 2, 90); xs = X * float(c.prof(zs)); arc = np.stack([xs * np.cos(a) ** (2 / n), zs + (ct - zs) * np.sin(a) ** (2 / n)], 1); B = np.vstack([side, arc[1:]]); t = np.gradient(B, axis=0); k = int(np.argmax((-t[:, 0] > t[:, 1]) & (B[:, 1] > zs))); Bb = np.vstack([resample(B[:k + 1], f), resample(B[k:], f)[1:]]); c.xs = xs
        c.bow = c.sp['hood'].get('bow', .03); c.NB = np.stack([Bb[:, 0], c.y0 - c.bow * (1 - (Bb[:, 0] / X) ** 2), Bb[:, 1]], 1); c.ta2 = np.linspace(0, 1, len(c.NA)); c.zb = zb
    def nose(c, u, a):
        u, a = np.broadcast_arrays(A(u, float), A(a, float)); h = c.sp['hood']; I = lambda M: np.stack([np.interp(a, c.ta2, M[:, k]) for k in range(3)], -1); p = I(c.NA) + (I(c.NB) - I(c.NA)) * u[..., None]; b = np.clip(u * (1 - u), -.2, 1) * 4
        return p + np.stack([p[..., 0] * 0 + b * h.get('bx', .01) * np.interp(a, [0, .7, 1], [1, .7, 0]), 0 * b, b * h.get('bz', .015) * np.interp(a, [0, .5, 1], [0, .4, 1])], -1)
    def hood(c):
        m, h, n = c.m, c.sp['hood'], c.n; uh = h['u']; ua = h.get('ua', .05); aa = np.concatenate([np.linspace(0, .42, n(4, 2, 2)), np.linspace(.42, .66, n(6, 3, 2))[1:], np.linspace(.66, 1, n(4, 2, 2))[1:]]); piv = c.nose(uh, 1.)
        m.sym = False; m.at('hood', piv + A([0, 0, .0]))
        if c.q == 2: m.box(piv + A([0, -.012, -.012]), (.03, .02, .01), 'black')
        m.sym = True; m.at('hood_l', c.nose(uh, 1.), 'hood'); W = 1.1; L = 1.5
        def sheet(u0, u1, k, rect='hood', d=0): U, V = np.meshgrid(np.linspace(u0, u1, k), aa, indexing='ij'); P = c.nose(U, V); return U, V, P
        U, V, P = sheet(ua, uh, n(8, 4, 2)); m.grid(P, 'hood', 'paint', out=(0, c.y0, .7), uv=np.stack([U * L, V * W], 2))
        if c.q:
            hinge = [c.nose(u, .66) + A([.001, 0, .001]) for u in np.linspace(ua + .01, uh - .01, n(8, 3, 2))]; m.tube(hinge, .004, 'paint', k=5); m.tube([c.nose(u, 1.) + A([0, 0, .001]) for u in np.linspace(ua, uh, n(6, 3, 2))], .005, c.trim if h.get('brighthinge', 1) else 'paint', k=5)
        if c.q == 2: # folded edges
            for uu in (ua, uh): R = c.nose(np.full(len(aa), uu), aa); m.grid(np.stack([R, R * A([.965, 1, 1]) - A([0, 0, .015])], 1), 'paint', out=(0, c.y0 if uu == ua else c.yf, .7))
            R = c.nose(np.linspace(ua, uh, 5), np.zeros(5)); m.grid(np.stack([R, R - A([.018, 0, 0])], 1), 'paint', out=(0, 0, 5))
            for u in h.get('latch', (.22, .52)): p = c.nose(u, .05); m.box(p + A([.008, 0, 0]), (.018, .022, .05), c.trim, b=.004); m.tube([p + A([.02, 0, .02]), p + A([.028, 0, .055])], .005, c.trim, k=5, caps=True)
        k = h.get('louvres', 20); lo = h.get('la', (.13, .40)); lu = h.get('lu', (.16, uh - .06)); sl = h.get('slant', 0)
        if c.q == 2 and h.get('style') != 'doors':
            for u in np.linspace(lu[0], lu[1], k):
                aa_ = np.linspace(lo[0], lo[1], 4); wd = .60 * (lu[1] - lu[0]) / k; rise = A([.0, 1, 1, .0]) * .008; ed = c.nose(u + sl * (aa_ - lo[0]), aa_); fr = c.nose(u - wd + sl * (aa_ - lo[0]), aa_); G = np.stack([fr + A([.0008, 0, 0]), ed + A([.0012, 0, 0]) + rise[:, None] * X_], 1); G[0, :, 2] += .004; G[-1, :, 2] -= .004
                m.grid(G, 'paint', out=(0, 0, .8)); m.add(np.vstack([ed[1:3] + X_ * .0092, ed[1:3] + X_ * .0008]), np.tile(Y_, (4, 1)), [(0, 0), (.1, 0), (0, .01), (.1, .01)], [(0, 1, 3), (0, 3, 2)], 'dark')
        elif c.q and h.get('style') == 'doors': # hinged ventilator flaps
            for u in np.linspace(lu[0], lu[1], k):
                w = .36 * (lu[1] - lu[0]) / max(k - 1, 1); f = lambda a, b: c.nose(u + a, .27 + b); q = rpoly([(-w, -.13, .02), (w, -.13, .02), (w, .13, .02), (-w, .13, .02)], n(2, 1, 0)); m.panel(f, q, [], .2, 'paint', back=-.007, flange=.008, edge=.2)
                if c.q == 2: m.bead(f, q * A([.86, .9]), [(-.004, .007), (0, .010), (.004, .007)], c.trim, closed=True); p = f(A(w * .6), A(0.)); m.box(p + A([.016, 0, 0]), (.014, .012, .05), c.trim, b=.003)
        m.at('body'); U, V, P = sheet(uh + .004 / 1.1, 1, n(4, 2, 2)); m.grid(P, 'cowl', 'paint', out=(0, c.y0, .7), uv=np.stack([U * L, V * W], 2))
        # lower cowl, firewall, radiator
        yh = float(c.nose(uh, 0.)[1]); f = lambda t, z: np.stack([lerp(c.nose(uh, 0.)[0], float(c.w(c.y0)) * float(c.prof(c.zb)), t) * c.prof(z) / float(c.prof(c.zb)), lerp(yh, c.y0, t), z], -1); m.surf(f, np.linspace(0, 1, n(4, 2, 2)), np.linspace(c.sill, c.zb, 3), 'cowllow', 'paint', out=(0, 0, .6))
        if c.q:
            for u, rect in ((uh - .003, 'black'), (uh + .03, 'black')):
                R = c.nose(np.full(20, u), np.linspace(0, 1, 20)) * A([.985, 1, .992]); ctr = np.array([0, R[0, 1], .7]); m.add(np.vstack([ctr, R]), np.tile(-Y_, (21, 1)), np.vstack([ctr, R])[:, [0, 2]] + 1, [(0, i, i + 1) for i in range(1, 20)] , rect)
                if c.q == 1: break
                m.box((.22, R[0, 1], .55), (.44, .012, .32), 'black')
        if c.q == 2 and not h.get('novent'): # cowl ventilator
            f = lambda x, y: np.stack([x, y, np.interp(x, c.nose(.94, 1 - np.linspace(0, .3, 9))[:, 0], c.nose(.94, 1 - np.linspace(0, .3, 9))[:, 2]) + .002], -1); yv = float(c.nose(.9, 1.)[1]); m.bead(f, spline([(0, yv - .055), (.09, yv - .05), (.10, yv), (.09, yv + .05), (0, yv + .055)], 14), [(-.006, 0), (0, .006), (.006, 0)], 'paint', out=(0, 0, 0))
    def grille(c):
        m, g, n = c.m, c.sp['grille'], c.n; m.at('body'); G = resample(c.G, n(30, 14, 7)); T = np.gradient(G, axis=0); N = unit(np.stack([T[:, 1], -T[:, 0]], 1)); N[0] = (0, -1); N[-1] = (0, 1); rim, dep = g.get('rim', .03), g.get('depth', .07); sh = g.get('shell', 'paint')
        prof = [(-rim, .030), (-rim * .96, .006), (-rim * .75, -.006), (-rim * .3, -.004), (0, .010), (.004, .03), (.004, dep)] if c.q == 2 else [(-rim, .01), (-rim * .5, -.004), (.004, .02), (.004, dep)] if c.q else [(-rim, 0), (.004, .0), (.004, dep)]
        def at(o, d): Q = G + N * o; Q[:, 0] = np.maximum(Q[:, 0], 0); Q[0, 0] = Q[-1, 0] = 0; return np.stack([Q[:, 0], c.gy(Q[:, 0], Q[:, 1]) + d, Q[:, 1]], 1)
        m.grid(np.stack([at(o, d) for o, d in prof], 1), sh, out=(0, c.yf + .4, float(G[:, 1].mean())))
        I = c.G - unit(np.stack([np.gradient(c.G[:, 1]), -np.gradient(c.G[:, 0])], 1)) * rim; I[:, 0] = np.maximum(I[:, 0], 0); xm = I[:, 0].max(); zlo = lambda x: np.interp(x, I[:np.argmax(I[:, 0]) + 1, 0], I[:np.argmax(I[:, 0]) + 1, 1]); j = np.argmax(I[:, 0]); zhi = lambda x: np.interp(x, I[j:, 0][::-1], I[j:, 1][::-1]); dz = g.get('inset', .028)
        # radiator core close behind the bars
        xs = np.linspace(0, xm * .995, n(9, 5, 3)); B = np.stack([np.stack([xs, c.gy(xs, zlo(xs)) + dz + .03, zlo(xs)], 1), np.stack([xs, c.gy(xs, zhi(xs)) + dz + .03, zhi(xs)], 1)], 1); m.grid(B, 'core', out=(0, 9, .8))
        if c.q:
            bars = g.get('bars', 22); r = g.get('bar', .0045); st = g.get('barstyle', 'chrome'); half = (np.arange(bars // 2) + .5) * (2 * xm / bars) if bars else []
            for x in half if c.q == 2 else half[::2]:
                z = np.linspace(float(zlo(x)), float(zhi(x)), 2); y = c.gy(x, z) + dz; w = r if c.q == 2 else r * 1.8; V = np.concatenate([np.stack([z * 0 + x + dx, y + dy, z], 1) for dx, dy in ((-w, w * 2.2), (0, 0), (w, w * 2.2))]); m.add(V, np.repeat(unit(A([(-1, -.6, 0), (0, -1, 0), (1, -.6, 0)])), 2, 0), np.stack([V[:, 0], V[:, 2]], 1) + 1, [(0, 1, 3), (0, 3, 2), (2, 3, 5), (2, 5, 4)], st)
            for z in np.linspace(I[0, 1], I[-1, 1], g.get('hbars', 0) + 2)[1:-1] if c.q == 2 or not bars else []:
                cr = I[np.argmin(np.where(I[:, 0] > .02, np.abs(I[:, 1] - z), 9)), 0]; k = 3 if g.get('vee') else 2; x = np.linspace(0, cr, k); m.sweep(np.stack([x, c.gy(x, z) + dz + (.004 if bars else 0), x * 0 + z], 1), [(-r, r), (0, -r), (r, r)], st)
            if g.get('centre', 0): m.sym = False; z = np.linspace(I[0, 1], I[-1, 1], 5); m.sweep(np.stack([z * 0, c.gy(0, z) + dz - .004, z], 1), [(-g['centre'], .004), (0, -.007), (g['centre'], .004)], g.get('centrestyle', sh), up=(0, 1, 0)); m.sym = True
        if c.q == 2:
            m.sym = False; zt = G[-1, 1]; y = float(c.gy(0, zt))
            if g.get('badge'): bz = zt - rim * .5 if g['badge'] == 'top' else g['badge']; bw = g.get('bw', .026); m.lathe([(bw, 0), (bw, .004), None, (bw, .004), (0, .007)], (0, c.gy(0, bz) - .004, bz), rot(math.pi / 2), 'badge', k=16)
            if g.get('cap', 1): m.lathe([(.030, 0), (.032, .006), (.030, .016), (.012, .022), (.010, .034), (0, .037)], (0, y + dep * .55, zt + .002), np.eye(3), c.trim, k=14)
            if g.get('mascot') == 'bird': # a stylised swift in flight, our own design
                o = A([0, y + dep * .5, zt + .06]); m.rbox(o, (.022, .10, .026), .011, c.trim, k=3, M=rot(-.25)); m.sym = True; m.add(o + A([(.004, -.02, .004), (.004, .035, .004), (.05, .045, .035), (.075, .075, .05)]), np.tile((-.4, -.2, 1.), (4, 1)), [(0, 0), (.05, 0), (.05, .05), (.08, .08)], [(0, 1, 2), (0, 2, 3)], c.trim); m.sym = False; m.lathe([(.011, -.02), (.008, .02), (.004, .03)], o - A([0, 0, .035]), np.eye(3), c.trim, k=8)
            elif g.get('mascot') == 'gauge': # the round temperature gauge many owners bolted on
                o = A([0, y + dep * .5, zt + .075]); m.lathe([(0, -.008), (.034, -.008), (.038, 0), (.034, .008), None, (.034, .008), (0, .009)], o, rot(math.pi / 2), c.trim, k=16); m.lathe([(.010, -.045), (.007, -.03)], o, np.eye(3), c.trim, k=8)
            m.sym = True
    # ---- greenhouse and lower shell ----
    def wind(c, w, s0, s1, z1):
        """Window outline inside a frame s0..s1."""
        r = w.get('r', .045); zb = c.belt + w.get('b', .03); zt = z1 - w.get('t', .05); return rpoly([(s0 + w['f'], zb, r), (s1 - w['a'], zb, r), (s1 - w['a'] - w.get('aa', 0), zt, r), (s0 + w['f'] + w.get('ff', 0), zt, r)], c.n(4, 2, 1))
    def shell(c):
        m, b, n = c.m, c.b, c.n; m.at('body'); S = c.S; stp = n(.105, .22, .5); edge = n(.08, .2, .5); zt = lambda s: c.ztop(s); s0 = .016 if c.closed else 0.; holes = []; D = b.get('doors', []); gap = .0035
        ra = c.wr + .06; sa = c.yr - c.y0; arc = [(sa + ra * math.cos(t), max(c.sill, .30 + .0) if k in (0,) else c.wr + ra * math.sin(t)) for k, t in enumerate(np.linspace(math.pi - .15, .15, n(9, 5, 3)))]
        arc = [(s, z) for s, z in arc if z > c.sill + .01]; bot = [(s0, c.sill)] + ([(arc[0][0] - .005, c.sill)] + arc + [(arc[-1][0] + .005, c.sill)] if len(arc) else []) + [(S, c.sill)]
        soft = b.get('soft'); rw = b.get('rearwin'); up_end = soft if soft else S
        if c.closed and not soft:
            top = [(s, float(zt(s))) for s in np.linspace(S, s0, n(26, 12, 7))]; mid = []
            if rw: x, z0, z1, r = rw; k = rpoly([(S - x, z1, r), (S - x, z0, r), (S + x, z0, r), (S + x, z1, r)], n(4, 2, 1)); left = [tuple(p) for p in k if p[0] <= S - 1e-6]; i = n(5, 3, 2); mid = [(S, z0)] + sorted(left, key=lambda p: math.atan2(p[1] - (z0 + z1) / 2, S - p[0]) )  + [(S, z1)]
            poly = bot + mid + top
        elif soft: top = [(s, float(zt(s))) for s in np.linspace(soft, s0, n(10, 5, 3))]; poly = bot + [(s, c.belt) for s in np.linspace(S, soft, n(16, 8, 4))] + top
        else: poly = bot + [(s, float(zt(s))) for s in np.linspace(S, s0, n(26, 12, 6))]
        doors = []
        for i, d in enumerate(D):
            z1 = min(float(zt(d['s0'])), float(zt(d['s1']))) - .022 if c.closed else None; r = d.get('r', .03); lo = d.get('z0', c.sill + .03)
            t = [(d['s1'], z1, r), (d['s0'] + d.get('lean', 0) * 0, z1, r)] if c.closed else [(s, float(zt(s)) , 0) for s in np.linspace(d['s1'], d['s0'], n(6, 4, 3))]
            wa = d.get('arch'); base = [(d['s0'], lo, d.get('rb', .05))] + ([(d['s1'] - wa[0], lo, .06), (d['s1'] - wa[0] * .35, lo + wa[1] * .45, .10), (d['s1'], lo + wa[1], .06)] if wa else [(d['s1'], lo, d.get('rb', .05))]); ol = rpoly(base + t, n(4, 2, 1)); doors.append((d, ol, z1))
            if c.closed: holes.append(ol)
        if not c.closed: # doors reach the open top edge: cut the body into pieces between them
            cuts = [0.] + [v for d, _, _ in doors for v in (d['s0'], d['s1'])] + [None]; pieces = []; P0 = poly; topf = lambda a, b: [(s, float(zt(s))) for s in np.linspace(a, b, n(10, 5, 3))]
            for i in range(len(doors)): a, e = (0. if i == 0 else doors[i - 1][0]['s1'] + gap), doors[i][0]['s0'] - gap; (e - a > .02) and pieces.append([(a, c.sill), (e, c.sill)] + topf(e, a))
            a = doors[-1][0]['s1'] + gap; k = [p for p in bot if p[0] > a]; pieces.append([(a, c.sill)] + k + topf(S, a)); 
            for d, ol, _ in doors: pieces.append([(d['s0'] - gap, c.sill), (d['s1'] + gap, c.sill), (d['s1'] + gap, d.get('z0', c.sill + .03) - gap), (d['s0'] - gap, d.get('z0', c.sill + .03) - gap)])
            for p in pieces: m.panel(c.P, p, [], stp, 'side', 'paint', edge=edge, flange=.03 if c.q == 2 else 0); c.q and m.panel(c.P, p, [], stp * 2, 'leather', edge=edge * 2, inward=True, back=-.03) if ((np.ptp(A(p)[:, 1]) > .2)) else None
        else:
            wins = [(w, c.wind(w, w['s0'], w['s1'], float(zt(w['s1'])))) for w in b.get('windows', [])]; holes += [x for _, x in wins]
            m.panel(c.P, poly, [offset(h, gap) if i < len(doors) else h for i, h in enumerate(holes)] if c.q else [], stp, 'side', 'paint', edge=edge, flange=.028 if c.q == 2 else 0)
            for i, (w, x) in enumerate(wins): c.pane(f'glass_l{i + 1 + len(doors)}' if c.q else 'body', x, None); c.q == 2 and c.garnish(x)
            if c.q: # inner lining of the upper body
                line = [(s0, c.belt - .5), (sa - ra, c.belt - .5), (sa - ra + .02, c.belt - .12), (up_end, c.belt - .12)] + ([(S, rw[1])] + mid[1:-1] + [(S, rw[2])] if rw and not soft else []) + [(s, float(zt(s)) + .01) for s in np.linspace(up_end, s0, n(10, 6, 3))]; m.panel(c.P, line, [offset(h, .012) for h in holes], stp * 1.8, 'cloth', edge=edge * 1.8, inward=True, back=-.034)
            if rw and not soft: g = rpoly([(S - rw[0], rw[1], rw[3]), (S, rw[1], 0), (S, rw[2], 0), (S - rw[0], rw[2], rw[3])], n(4, 2, 1)); c.pane('glass_rear', g, None)
        if c.q == 0 and c.closed: # far model: windows are dark patches
            for d, ol, z1 in doors:
                if d.get('win'): c.pane('body', c.wind(d['win'], d['s0'], d['s1'], z1), None, back=-.004)
        for i, (d, ol, z1) in enumerate(doors):
            if c.q == 0 and c.closed: break
            node = ['door_fl', 'door_rl'][i]; hs = d['s0'] if d.get('hinge', 'front') == 'front' else d['s1']; piv = c.P(hs, c.belt - .3) + A([.006, 0, 0]); m.at(node, piv); wo = c.wind(d['win'], d['s0'], d['s1'], z1) if c.closed else None; h = [wo] if wo is not None else []
            m.panel(c.P, ol, h, stp, 'side', 'paint', edge=edge, flange=.030 if c.q == 2 else 0); lat = d['s1'] if hs == d['s0'] else d['s0']; sg = 1 if lat == d['s0'] else -1
            if c.q: # trim panel, handle, winder
                li = offset(ol, -.02); m.panel(c.P, li, [offset(x, .014) for x in h], stp * 1.6, 'cloth' if c.closed else 'leather', edge=edge * 1.7, inward=True, back=-.034)
                hz = d.get('hz', c.belt - .10); p = c.P(lat + sg * .07, hz); _, N = m.eval(c.P, A([[lat + sg * .07, hz]])); N = N[0]
                if c.q == 2:
                    m.lathe([(.018, 0), (.016, .008), (.007, .012), (.007, .034)], p, aim(N), c.trim, k=10); m.tube([p + N * .034 + A([0, -sg * .012, .002]), p + N * .042 + A([0, sg * .03, 0]), p + N * .040 + A([0, sg * .075, -.004]), p + N * .032 + A([0, sg * .098, -.006])], .0075, c.trim, k=6, caps=True, scale=[.9, 1, 1, .7])
                    ip = c.P(lat + sg * .12, c.belt - .13) - N * .04; m.tube([ip, ip - N * .025, ip - N * .03 + A([0, sg * .07, -.01])], .006, c.trim, k=5, caps=True); ip = c.P((d['s0'] + d['s1']) / 2, c.belt - .19) - N * .04
                    if c.closed: m.tube([ip, ip - N * .02, ip - N * .025 + A([0, .05, -.06])], .006, c.trim, k=5); m.lathe([(.011, 0), (.013, .015), (.008, .028), (0, .03)], ip - N * .025 + A([0, .05, -.06]), aim(-N), 'dark', k=8); m.bead(c.P, [(d['s0'] + .05, c.belt - .27), (d['s1'] - .05, c.belt - .27)], [(-.006, 0), (0, .006), (.006, 0)], 'leather', bi=None) if 0 else None
                    # hinges, half on the door
                    for z in d.get('hinges', (c.sill + .12, c.belt - .33, c.belt - .04) if not c.closed or not b.get('hidden') else ()):
                        q = c.P(hs, z); m.lathe([(0, -.030), (.008, -.029), (.010, -.024), (.010, .024), (.008, .029), (0, .030)], q + A([.009, 0, 0]), np.eye(3), 'paint', k=8); m.box(q + A([.004, sg * -.022 if hs != d['s0'] else .022, 0]), (.008, .045, .034), 'paint', b=.003)
                if wo is not None: c.pane('glass_l' if i == 0 else 'glass_l2', wo, node); m.at(node); c.q == 2 and c.garnish(wo)
        m.at('body')
        if soft: # canvas quarters with a small rear light
            f = c.P; so = [(soft, c.belt + .005)] + [(s, c.belt + .005) for s in np.linspace(soft, S, n(14, 7, 4))[1:]] + ([(S, rw[1])] + [tuple(p) for p in rpoly([(S, rw[1], 0), (S - rw[0], rw[1], rw[3]), (S - rw[0], rw[2], rw[3]), (S, rw[2], 0)], n(3, 2, 1))[1:-1]] + [(S, rw[2])] if rw else []) + [(s, float(zt(s))) for s in np.linspace(S, soft, n(14, 7, 4))]
            m.panel(f, so, [], stp, 'canvas_q', 'trim', edge=edge); c.pane('glass_rear', rpoly([(S - rw[0], rw[1], rw[3]), (S, rw[1], 0), (S, rw[2], 0), (S - rw[0], rw[2], rw[3])], n(3, 2, 1)), None); m.at('body'); c.q and m.bead(c.P, [(s, c.belt + .008) for s in np.linspace(soft, S, n(18, 8, 4))], [(-.012, .001), (-.01, .007), (.01, .007), (.012, .001)], 'black')
            if c.q: m.panel(f, so, [], stp * 2, 'cloth', edge=edge * 2, inward=True, back=-.02)
        # belt moulding and reveals
        if c.q:
            for z, h_, r_ in b.get('beads', [(c.belt - .012, .008, 'paint')]):
                zz = z if callable(z) else (lambda s, z=z: z); cuts = sorted([(d['s0'] - gap, d['s1'] + gap, ['door_fl', 'door_rl'][i]) for i, (d, _, _) in enumerate(doors)]); run = []; a = s0
                for q0, q1, nd in cuts: run += [(a, q0, 'body'), (q0 + 2 * gap, q1 - 2 * gap, nd)]; a = q1
                run.append((a, S, 'body'))
                for a, e, nd in run:
                    if e - a > .02: m.at(nd); t = np.linspace(a, e, max(2, int((e - a) / n(.12, .3, 1)) + 1)); m.bead(c.P, np.stack([t, zz(t) * np.ones(len(t))], 1), [(-h_ * 1.5, 0), (-h_ * .9, h_ * .8), (h_ * .9, h_ * .8), (h_ * 1.5, 0)] if c.q == 2 else [(-h_ * 1.5, 0), (0, h_ * .9), (h_ * 1.5, 0)], r_)
            m.at('body')
            if c.closed: t = np.linspace(s0, S if not soft else soft, n(24, 10, 5)); m.bead(c.P, np.stack([t, c.ztop(t) - .004], 1), [(-.012, .000), (-.012, .012), (0, .013), (.004, 0)], 'paint' if not soft else 'black')
        if c.closed: c.roof(); c.front()
        elif b.get('deck'): c.deck()
        # wheel housings
        if c.q and len(arc): W = np.linspace(.0, math.pi, n(9, 5, 3)); f = np.stack([np.stack([np.full(len(W), x), c.yr - np.cos(W) * ra, c.wr + np.sin(W) * ra], 1) for x in (.44, .62)], 1); m.grid(f, 'chassis', out=(.5, c.yr, c.wr), inward=True)
    def garnish(c, wo): c.m.bead(c.P, wo, [(-.009, .0005), (-.005, .005), (.002, .005), (.005, .0)], 'paint' if c.sp.get('garnish') is None else c.sp['garnish'], closed=True)
    def pane(c, node, ol, parent, back=.018):
        m = c.m
        if c.q == 0: node = 'body'; back = -.004
        else: m.at(node, (c.P(ol[0][0], ol[0][1]) if node != 'glass_rear' else A([0, float(c.yrear(c.belt)), c.belt])), parent)
        if node == 'glass_rear': pass
        m.panel(c.P, offset(ol, .006) * A([1, 1]) if not node == 'glass_rear' else ol, [], .25, c.gmat, edge=.2, back=back); m.at('body')
    def ringE(c, r):
        r = A(r, float); X0 = float(c.P(0, c.ztf)[0]); e = c.P(np.maximum(r, 0), c.ztop(np.maximum(r, 0))); u = np.clip(1 + r / X0, 0, 1); fb = c.b.get('fbow', .05); fr = np.stack([X0 * u, c.P(0, c.ztf)[1] - fb * (1 - u * u), c.ztf + c.b.get('fcrown', .02) * (1 - u * u)], -1); return np.where((r < 0)[..., None], fr, e)
    def dome(c, r, t, lift=0.):
        r, t = np.broadcast_arrays(A(r, float), np.clip(A(t, float), 0, 1)); E = c.ringE(r); cr = curve(c.b['crown']); ya, yb = c.b.get('spine', (c.y0 + .35, float(c.yrear(c.ztop(c.S))) - .40)); cy = ya + (yb - ya) * sstep(-.15, 1.15, (E[..., 1] - ya) / (yb - ya)) * 1.0; cy = np.clip(E[..., 1], ya, yb) * .6 + cy * .4; cz = cr(cy); nn = c.b.get('nroof', 2.3); g = (1 - (1 - t) ** nn) ** (1 / nn); w = 0
        if c.b.get('bows') and c.q == 2: yy = E[..., 1] * (1 - t) + cy * t; k = c.b['bows']; ph = (yy - k[0]) / (k[1] - k[0]) * k[2]; w = -.012 * np.sin(np.clip(ph, 0, k[2]) * math.pi) ** 2 * sstep(.05, .4, t)
        return np.stack([E[..., 0] * (1 - t), E[..., 1] * (1 - t) + cy * t, E[..., 2] + (cz - E[..., 2]) * g + w - lift], -1)
    def roof(c):
        m, n = c.m, c.n; X0 = float(c.P(0, c.ztf)[0]); soft = c.b.get('soft'); ti = c.b.get('insert'); r = np.concatenate([np.linspace(-X0, -.08, n(5, 3, 2)), [-.03, 0, .05] if c.q == 2 else [0], np.linspace(.14, c.S, n(26, 12, 7) if not c.b.get('bows') or c.q < 2 else 34)]); ts = A([0, .02, .07, .16, .3, .5, .75, 1]) if c.q == 2 else A([0, .05, .2, .5, 1]) if c.q else A([0, .12, .5, 1])
        def lay(ts, rect, mat, L=0):
            U, V = np.meshgrid(r, ts, indexing='ij'); e = 3e-3; f = lambda a, b: c.dome(a, b, L); N = np.cross(f(U + e, V) - f(U - e, V), f(U, V + e) - f(U, V - e)); N = N * np.sign(np.sum(N * (f(U, V) - A([0, .4, .6])), 2, keepdims=True) + 1e-12); m.grid(f(U, V), rect, mat, N=N, uv=np.stack([U, V * .62], 2))
        if soft: lay(ts, 'canvas_roof', 'trim')
        elif ti and c.q: k = np.searchsorted(ts, ti); a = np.concatenate([ts[:k], [ti]]); b = np.concatenate([[ti], ts[k:]]); lay(a, 'roof', 'paint'); lay(b, 'canvas_ins', 'trim', -.002); c.m.bead(lambda u, v: c.dome(u, v), np.stack([r, r * 0 + ti], 1), [(-.009, 0), (-.005, .006), (.005, .006), (.009, 0)], c.sp.get('insertbead', 'black'))
        else: lay(ts, 'roof', 'paint')
        if c.q: U, V = np.meshgrid(np.linspace(-X0, c.S, n(12, 7, 3)), [0, .2, .55, 1], indexing='ij'); P = c.dome(U, V, .035); m.grid(P * A([.97, 1, 1]), 'cloth', out=(0, .4, .9), inward=True)
    def front(c):
        """Windshield surround, pillars, glass."""
        m, n, b = c.m, c.n, c.b; w = b['ws']; X0 = float(c.P(0, c.belt)[0]); zT = c.ztf; fb = b.get('fbow', .05); fc = b.get('fcrown', .02); ct = c.sp['hood']['cowl']
        def F(u, z): t = u / X0; p = c.P(0 * z, np.minimum(z, zT + .0)); k = np.clip((z - c.belt) / (zT - c.belt), 0, 1); bow = lerp(c.bow, fb, k); return np.stack([t * p[..., 0], p[..., 1] - bow * (1 - t * t), z], -1)
        r = w.get('r', .04); z0, z1, x1 = w['z0'], w['z1'], w['x']; k = [tuple(p) for p in rpoly([(-.3, z0, 0), (x1, z0, r), (x1 - w.get('lean', 0), z1, r), (-.3, z1, 0)], n(4, 2, 1)) if p[0] > 0]; e = .016
        out = [(0, z0)] + k + [(0, z1)] + [(u, zT + fc * (1 - (u / X0) ** 2)) for u in np.linspace(0, X0 - e, n(6, 4, 3))] + [(X0 - e, c.belt - .02)] + [(u, float(np.interp(u, c.NB[::-1, 0], c.NB[::-1, 2])) - .004) for u in np.linspace(X0 - e, 0, n(8, 4, 3))[1:]]
        if c.q: m.panel(F, out, [], n(.09, .2, .4), 'front', 'paint', out=(0, 2, .9), edge=n(.08, .2, .4), flange=.03 if c.q == 2 else 0)
        z = np.linspace(c.belt - .02, zT, n(6, 3, 2)); a, d = F(z * 0 + X0 - e, z), c.P(z * 0 + .016, z); q = c.P(z * 0, z); t = np.linspace(0, 1, n(4, 3, 2))[None, :, None]; m.grid((1 - t) ** 2 * a[:, None] + 2 * t * (1 - t) * q[:, None] + t * t * d[:, None], 'paint', out=(0, 2, .9))
        gl = [(0, z0)] + k + [(0, z1)]; gp = A(gl); m.at('glass_front' if c.q else 'body', F(A(0.), A(z1))); m.panel(F, gp, [], .3, c.gmat, out=(0, 2, .9), edge=.25, back=.014 if c.q else -.003); m.at('body')
        if c.q: # opening windshield frame, wipers, mirror, inner garnish
            path = A(k); path = np.vstack([[0, z0], path, [0, z1]]); m.bead(F, path, [(-.010, -.012), (-.008, .003), (.002, .004), (.006, 0)], w.get('frame', c.trim), out=(0, 2, .9)); m.panel(F, [(p[0], p[1]) for p in out], [], .3, 'cloth', out=(0, 2, .9), inward=True, back=.04, edge=.25)
        if c.q == 2:
            m.sym = False
            for x in w.get('wipers', (.27,)): p = F(A(x), A(z1 + .015)) + A([0, -.012, 0]); m.lathe([(.012, 0), (.012, .015), (0, .018)], p, rot(math.pi / 2), 'black', k=8); d = A([-.09, -.006, -.20]); m.tube([p + A([0, -.014, 0]), p + d * .6 + A([0, -.014, 0])], .003, c.trim, k=4); m.box(p + d * .8 + A([0, -.012, 0]), (.006, .008, .17), 'rubber', M=rot(0, math.atan2(.09, .20)), b=.001)
            p = F(A(0.), A(z1 + .0)) + A([0, .06, -.02]); m.box(p, (.17, .012, .05), 'black', b=.004); m.box(p + A([0, .007, 0]), (.155, .002, .042), 'chrome', b=.0005); m.tube([p, p + A([0, -.03, .045])], .004, c.trim, k=5); m.sym = True
    def deck(c):
        m, n = c.m, c.n; sk, cz = c.b['deck']['s'], c.b['deck']['crown']; cr = curve(cz); yk = float(c.P(sk, c.belt)[1]); ye = float(c.yrear(c.ztop(c.S)))
        def f(r, t): E = c.P(r, c.ztop(r)); cy = np.clip(E[..., 1], yk, ye - .25); g = (1 - (1 - t) ** 2.4) ** (1 / 2.4); return np.stack([E[..., 0] * (1 - t), E[..., 1] * (1 - t) + cy * t, E[..., 2] + (cr(cy) - E[..., 2]) * g], -1)
        r = np.linspace(sk, c.S, n(22, 11, 6)); ts = [0, .03, .1, .25, .5, .75, 1] if c.q == 2 else [0, .1, .4, 1]; U, V = np.meshgrid(r, ts, indexing='ij'); m.grid(f(U, V), 'deck', 'paint', out=(0, yk, .3), uv=np.stack([U, V * .62], 2))
        if c.q == 2: # rumble lid
            ln = [(0, yk + .16), (.40, yk + .16), (.42, yk + .20), (.38, ye - .24), (.32, ye - .16), (0, ye - .14)]
            def g(x, y): E = c.P(np.clip(y - c.y0, 0, c.Ls), c.ztop(np.clip(y - c.y0, 0, c.S))); X = c.body_x(y, E[..., 2]); t = np.clip(1 - x / np.maximum(X, .05), 0, 1); return np.stack([x, y, E[..., 2] + (cr(y) - E[..., 2]) * (1 - (1 - t) ** 2.4) ** (1 / 2.4) + .001], -1)
            m.bead(g, spline(ln, 26), [(-.005, 0), (-.002, .003), (.002, .003), (.005, 0)], 'dark', out=(0, yk, .3))
            m.sym = False; m.tube([(0, ye - .20, float(cr(ye - .2)) + .004), (0, ye - .195, float(cr(ye - .2)) + .03), (0, ye - .15, float(cr(ye - .15)) + .03), (0, ye - .145, float(cr(ye - .15)))], .006, c.trim, k=6); m.sym = True
        # cockpit rim roll
        if c.q: t = np.linspace(0, 1, n(8, 4, 2)); P = f(np.full(len(t), sk), t) + A([0, -.004, 0]); m.tube(P[::1], .014, 'leather', k=6)
    # ---- fenders ----
    def fender(c, which):
        m, n = c.m, c.n; f = c.sp['fender_' + which]; ax = c.yf if which == 'f' else c.yr; nt = n(26, 13, 7); C = spline(A(f['spine']) + A([ax, 0]), nt); t = np.linspace(0, 1, nt); T = unit(np.gradient(C, axis=0)); N = np.stack([-T[:, 1], T[:, 0]], 1); fn = lambda k, d: curve(f[k])(t) if isinstance(f.get(k, d), list) else np.full(nt, f.get(k, d))
        xo, Do, Di, bc = fn('xo', c.sp['xo']), fn('do', .09), fn('di', .06), fn('bc', .42); m1, m2 = f.get('po', 2.3), f.get('pi', 2.); xi = fn('xi', .42) if 'xi' in f else None
        if xi is None: q = C - N * Di[:, None]; xi = np.maximum(c.body_x(q[:, 0], np.clip(q[:, 1], c.sill, c.belt)) - .012, f.get('ximin', .36))
        tip = f.get('tip', (.10, .0)); w = xo - xi
        for e, tt in ((tip[0], t), (tip[1], 1 - t)):
            if e: k = np.clip(tt / e, 0, 1); xo = xo - (1 - np.sqrt(1 - (1 - k) ** 2)) * f.get('tipr', .14)
        bb = np.concatenate([np.linspace(0, 1, n(5, 3, 2)), 1 + np.linspace(0, 1, n(8, 4, 3))[1:]]); G = np.zeros((nt, len(bb), 3)); xc = lerp(xi, xo, bc)
        for j, b in enumerate(bb):
            if b <= 1: th = (1 - b) * math.pi / 2; x = xc - (xc - xi) * math.sin(th) ** (2 / m2); d = Di * (1 - max(math.cos(th), 0) ** (2 / m2))
            else: th = (b - 1) * math.pi / 2; x = xc + (xo - xc) * math.sin(th) ** (2 / m1); d = Do * (1 - max(math.cos(th), 0) ** (2 / m1))
            q = C - N * d[:, None]; G[:, j] = np.stack([x, q[:, 0], q[:, 1]], 1)
        L = float(np.sum(np.linalg.norm(np.diff(C, axis=0), axis=1))); U = np.tile(t[:, None] * L, (1, len(bb))); V = np.tile(np.cumsum(np.concatenate([[0], np.linalg.norm(np.diff(G[nt // 2], axis=0), axis=1)]))[None, :], (nt, 1)); V = V / V.max() * .62; m.at('body'); m.grid(G, 'fender_' + which, c.fm, out=(float(xc.mean()), ax, c.wr), uv=np.stack([U, V], 2)); c.F = getattr(c, 'F', {}); c.F[which] = G
        if c.q: m.tube(G[:, -1] - A([.004, 0, 0]), .0065, 'paint' if c.fm == 'paint' else 'black', k=6)
        if c.q and f.get('stripe'): j = -3; m.tube(G[1:-1, j] + A([.001, 0, .001]), .003, 'accent', k=4)
        if which == 'f': # splash apron down to the frame
            lo = c.nose(np.clip((G[:, 0, 1] - c.NA[0, 1]) / (c.NB[0, 1] - c.NA[0, 1]), -.12, c.sp['hood']['u'] + .02), np.zeros(nt)); lo[:, 1] = np.minimum(np.maximum(G[:, 0, 1], c.NA[0, 1] - .10), 9); lo[:, 0] += .004; lo[:, 2] -= .012; k = (G[:, 0, 1] > c.NA[0, 1] - .16) & (G[:, 0, 1] < c.nose(c.sp['hood']['u'], 0.)[1] + .12); i = np.nonzero(k)[0]; i = i[i > n(1, 0, 0)]
            if len(i) > 1: a, b = G[i, 0], lo[i]; s = np.linspace(0, 1, n(5, 3, 2))[None, :, None]; sag = np.sin(s * math.pi) * .03; Q = a[:, None] * (1 - s) + b[:, None] * s - sag * Z_; m.grid(Q, 'apron_f', c.fm, out=(.5, 0, -3), uv=np.stack([np.tile(np.linspace(0, .9, len(i))[:, None], (1, s.shape[1])), np.tile(s[..., 0] * .22, (len(i), 1))], 2))
    def boards(c):
        m, n = c.m, c.n; b = c.sp['board']; y0, y1, z, x0, x1 = b['y0'], b['y1'], b['z'], b.get('x0', .58), b['x1']; L = y1 - y0; yc = (y0 + y1) / 2; m.at('body'); xs = np.linspace(x0, x1 - .03, 2); ys = np.linspace(y0, y1, n(6, 2, 2)); G = np.stack(np.meshgrid(xs, ys, [z], indexing='ij'), -1)[:, :, 0]; rect = 'low_board' if not c.sp.get('boardmat', 1) else 'mat'
        m.grid(G, 'mat', out=(0, 0, 0), uv=np.stack([G[..., 1] - y0, G[..., 0] - x0], 2)); m.grid(np.stack([A([(x1 - .03, y, z + .001) for y in ys]), A([(x1 - .005, y, z) for y in ys]), A([(x1, y, z - .01) for y in ys]), A([(x1, y, z - .035) for y in ys]), A([(x1 - .02, y, z - .04) for y in ys])], 1), b.get('edge', 'black'), out=(x0, yc, z - .2))
        if c.q: a = A([(float(c.w(np.clip(y, c.y0, 9))) * float(c.prof(c.sill)) + .002, y, c.sill + .01) for y in ys]); d = A([(x0 + .005, y, z) for y in ys]); m.grid(np.stack([a, (a * .45 + d * .55) + A([-.012, 0, 0]), d], 1), 'apron_b', c.fm, out=(0, yc, .2), uv=np.stack([np.stack([ys, ys * 0], 1), np.stack([ys, ys * 0 + .07], 1), np.stack([ys, ys * 0 + .14], 1)], 1))
        if c.q == 2:
            for y in (y0 + .3, y1 - .3): m.box((.46, y, z - .045), (.40, .04, .012), 'chassis')
            if b.get('step'): m.box(((x0 + x1) / 2, b['step'], z + .004), (.20, .14, .008), c.trim, b=.003)
    # ---- wheels ----
    def wheel(c, node, ctr, M=None, kind=None, r=None):
        """Wheel whose outer face looks along +X at ctr."""
        m, n = c.m, c.n; sp = c.sp; r = r or c.wr; tw = sp.get('tw', .14); rr = sp['rim']; kind = kind or sp.get('wheel', 'wire'); R = rot(0, math.pi / 2) if M is None else A(M); o = A(ctr, float); K = n(32, 16, 10); hw = tw / 2; h = r - rr; rc = r - hw * 1.0
        if node: m.at(node, o)
        # tyre: inner bead -> tread -> outer bead
        a = [(rr + .004, -hw * .62), (rr + h * .18, -hw * .90), (rr + h * .45, -hw * 1.0), (rr + h * .74, -hw * .88), (r - .008, -hw * .62), (r, -hw * .34), (r, hw * .34), (r - .008, hw * .62), (rr + h * .74, hw * .88), (rr + h * .45, hw), (rr + h * .18, hw * .90), (rr + .004, hw * .62)] if c.q == 2 else [(rr, -hw * .6), (rr + h * .45, -hw), (r, -hw * .5), (r, hw * .5), (rr + h * .45, hw), (rr, hw * .6)] if c.q else [(rr, -hw * .8), (r, -hw * .7), (r, hw * .7), (rr, hw * .8)]
        a = A(a); T = np.gradient(a, axis=0); nn = unit(np.stack([T[:, 1], -T[:, 0]], 1)); wv = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(a, axis=0), axis=1))]); wv = np.interp(np.arange(len(a)), np.arange(len(a)), wv / wv[-1])
        Q = 4 if c.q else 2
        for q in range(Q):
            th = np.linspace(0, 2 * math.pi / Q, K // Q + 1) + q * 2 * math.pi / Q; cs, sn = np.cos(th)[:, None], np.sin(th)[:, None]; G = np.stack([a[None, :, 0] * cs, a[None, :, 0] * sn, np.tile(a[:, 1], (len(th), 1))], 2); N = np.stack([nn[None, :, 0] * cs, nn[None, :, 0] * sn, np.tile(nn[:, 1], (len(th), 1))], 2); uv = np.stack(np.meshgrid(np.linspace(0, .56, len(th)), wv * .34, indexing='ij'), 2); m.grid(G @ R.T + o, 'tyre', 'trim', N=N @ R.T, uv=uv)
        rim = 'wheel'; hr = sp.get('hub', .062)
        if c.q == 0: m.lathe([(rr + .01, hw * .5), (rr * .55, hw * .30), (0, hw * .55)], o, R, 'wheel' if kind != 'white' else 'wheel', k=K); return
        m.lathe([(rr + .012, -hw * .66), (rr - .004, -hw * .60), (rr - .022, -hw * .30), (rr - .026, hw * .05), (rr - .022, hw * .34), (rr - .002, hw * .58), (rr + .014, hw * .68), (rr + .010, hw * .74), (rr - .008, hw * .66)] if c.q == 2 else [(rr + .01, -hw * .66), (rr - .025, 0), (rr + .012, hw * .72)], o, R, sp.get('rimstyle', rim), k=K)
        hz = sp.get('hubz', .035)
        if kind == 'wire':
            m.lathe([(hr * 1.25, -hw * .75), (hr * 1.3, -hw * .55), (hr * .95, -.01), (hr * 1.0, hz), (hr * .92, hz + .012)] if c.q == 2 else [(hr * 1.3, -hw * .7), (hr, hz + .01)], o, R, rim, k=n(18, 10, 8)); cap = sp.get('cap', (.048, .030)); m.lathe([(cap[0], hz + .008), (cap[0], hz + .014), (cap[0] * .9, hz + cap[1] * .75), (cap[0] * .55, hz + cap[1] + .008), (0, hz + cap[1] + .010)] if c.q == 2 else [(cap[0] * 1.1, hz + .008), (0, hz + cap[1])], o, R, sp.get('capstyle', c.trim), k=n(16, 9, 8))
            sn_ = n(sp.get('spokes', 36), 16, 0); w = n(.0032, .0055, 0); V, NN, F_ = [], [], []
            for i in range(sn_):
                row = i % 3 if sp.get('rows', 3) == 3 else i % 2; ph = i / sn_ * 2 * math.pi; sw = (.34 if (i // 3) % 2 else -.34) * (1 if row < 2 else .15); zi = (hz * .85, -hw * .55, hz * .2)[row]; zo = (-.010, .012, 0)[row]; ri = hr * (.96 if row != 1 else 1.22); p0 = A([ri * math.cos(ph + sw), ri * math.sin(ph + sw), zi]); p1 = A([(rr - .022) * math.cos(ph), (rr - .022) * math.sin(ph), zo]); d = unit(p1 - p0); sx = unit(np.cross(d, Z_)); sy = np.cross(sx, d); k0 = len(V)
                for e in (p0, p1):
                    for ang in (90, 210, 330): v = math.cos(math.radians(ang)) * sx + math.sin(math.radians(ang)) * sy; V.append(e + v * w); NN.append(v)
                F_ += [(k0 + j, k0 + (j + 1) % 3, k0 + 3 + (j + 1) % 3) for j in range(3)] + [(k0 + j, k0 + 3 + (j + 1) % 3, k0 + 3 + j) for j in range(3)]
            V, NN = A(V), A(NN); m.add(V @ R.T + o, NN @ R.T, np.tile([[0, 0], [.02, 0], [.04, 0], [0, .15], [.02, .15], [.04, .15]], (sn_, 1)), F_, rim)
        elif kind == 'wood':
            m.lathe([(hr * 1.2, -.03), (hr * 1.2, .028), None, (hr * 1.2, .028), (hr * .6, .034), (hr * .52, .07), (hr * .45, .085), (0, .088)] if c.q == 2 else [(hr * 1.2, -.03), (hr * 1.2, .03), (hr * .5, .08), (0, .085)], o, R, 'black', k=n(16, 9, 8)); m.lathe([(rr - .024, -.022), (rr - .055, -.020), (rr - .058, .020), (rr - .024, .022)], o, R, 'woodspoke', k=K); ns = 12
            for i in range(ns): ph = i / ns * 2 * math.pi; d = A([math.cos(ph), math.sin(ph), 0]) @ R.T; ax = R[:, 2]; r0, r1 = hr * .9, rr - .05; m.sweep([o + d * r0, o + d * lerp(r0, r1, .35), o + d * r1], [(-.019, 0), (0, .017), (.019, 0), (0, -.017)] if c.q < 2 else [(-.018, -.008), (-.010, -.016), (.010, -.016), (.018, -.008), (.018, .008), (.010, .016), (-.010, .016), (-.018, .008)], 'woodspoke', up=ax, scale=[1.15, .92, .88])
        if c.q == 2: m.lathe([(0, -hw * .9), (.13, -hw * .9), (.14, -hw * .8), (.14, -hw * .45), None, (.14, -hw * .45), (0, -hw * .4)], o, R, 'chassis', k=16); p = o + A([0, math.cos(.7) * (rr - .03), math.sin(.7) * (rr - .03)]) if M is None else o; M is None and m.tube([p, p + A([hw * .6, -.008, -.008])], .0035, 'brass', k=5, caps=True)
        m.at('body')
    # ---- lamps, bumpers, plates ----
    def lamps(c):
        m, n, L = c.m, c.n, c.sp['lamp']; x, y, z, r = L['x'], L['y'], L['z'], L['r']; o = A([x, y, z]); m.at('lamp_l', o); F_ = rot(math.pi / 2); st = L.get('style', c.trim); d = L.get('depth', 1.25) * r; k = n(24, 14, 8)
        m.lathe([(0, -d), (r * .30, -d * .97), (r * .58, -d * .82), (r * .80, -d * .52), (r * .93, -d * .20), (r * .97, 0)] if c.q == 2 else [(0, -d), (r * .6, -d * .8), (r * .97, 0)], o, F_, st, k=k); m.lathe([(r * .97, -.004), (r * 1.04, .002), (r * 1.05, .010), (r * 1.0, .018), (r * .93, .017)] if c.q == 2 else [(r, 0), (r * 1.03, .01), (r * .92, .016)], o, F_, c.trim, k=k)
        m.lathe([(r * .95, .012), (r * .7, .022), (r * .4, .028), (0, .030)] if c.q == 2 else [(r * .95, .012), (0, .026)], o, F_, 'light_head', k=k)
        m.at('body')
        if L.get('bar') and c.q:
            zb = L['bar']; ex = c.F['f'][int(len(c.F['f']) * .42), 2]; yb = y + d * .45; p = spline([(0, yb - .03, zb - .012), (x * .6, yb - .012, zb - .004), (x, yb, zb), (ex[0], yb + .03, ex[2])], n(14, 7, 4)); m.tube(p, .011, c.trim, k=8); m.tube([(x, yb, zb), (x, y + d * .4, z - r * .8)], .016, c.trim, k=8)
            if c.q == 2 and L.get('badge'): m.sym = False; m.lathe([(.044, 0), (.044, .006), None, (.044, .006), (0, .012)], (0, yb - .042, zb - .01), rot(math.pi / 2), 'badge', k=20); m.sym = True
        elif c.q: # post to the fender
            i = int(np.argmin(np.abs(c.F['f'][:, 0, 1] - (y + d * .35)))); q = c.F['f'][i]; j = int(np.argmin(np.abs(q[:, 0] - x - .01))); p = q[j]; m.tube([(x, y + d * .4, z - r * .7), (lerp(x, p[0], .6), y + d * .42, lerp(z - r, p[2], .5)), p - A([0, 0, .01])], L.get('post', .02), 'paint' if c.fm == 'paint' else c.trim, k=8, scale=[1, .8, 1.5])
        if c.q == 2 and L.get('horn'): h = A(L['horn']); m.sym = L.get('horns', 1) == 2; m.lathe([(0, -.17), (.030, -.165), (.032, -.10), (.012, -.09), (.012, -.03), (.022, .03), (.042, .062), (.050, .068), (.046, .069), (.02, .03), (0, .0)], h, F_, st if st != 'paint' else c.trim, k=14); m.tube([h + A([0, .06, 0]), h + A([-.02, .08, -.10])], .008, 'black', k=5); m.sym = True
        if L.get('cowl') and c.q: p = A(L['cowl']); m.lathe([(0, -.055), (.018, -.045), (.027, -.015), (.030, .0), (.026, .008), None, (.026, .008), (0, .014)], p, F_, c.trim, k=n(12, 6, 6)); m.tube([p, (p[0] - .05, p[1] + .01, p[2] - .04)], .007, c.trim, k=5)
        # tail
        t = c.sp['tail']; p = A([t['x'], t['y'], t['z']]); m.sym = t.get('both', True); B = rot(-math.pi / 2); tr = t.get('r', .042); m.at('tail_l', p); m.lathe([(0, -.075), (tr * .5, -.068), (tr * .85, -.035), (tr, 0), (tr * 1.06, .006), (tr * .95, .012)] if c.q == 2 else [(0, -.06), (tr, .01)], p, B, t.get('style', c.trim), k=n(16, 8, 6)); m.lathe([(tr * .95, .010), (tr * .6, .018), (0, .021)] if c.q == 2 else [(tr * .95, .01), (0, .02)], p, B, 'light_tail', k=n(16, 8, 6)); m.at('body')
        if c.q and t.get('arm'): m.tube([p + A([0, -.04, -.02]), p + A([0, -.05, -.10]), A(t['arm'])], .010, 'black' if c.fm == 'trim' else 'paint', k=6)
        m.sym = False
        if not t.get('both', True) and c.q: m.at('tail_r', p * A([-1, 1, 1])); m.lathe([(0, 0), (.004, .004)], p * A([-1, 1, 1]) - A([0, .1, 0]), B, 'black', k=3)
        # plates
        for nd, q, tilt in (('plate', A(c.sp['plate_r']), 0), ('plate_f', c.sp.get('plate_fr'), 0)):
            if q is None: continue
            q = A(q); sg = 1 if nd == 'plate' else -1; m.at(nd if c.q else 'body', q); w, h = .33 / 2, .152 / 2; P = q + A([(-sg * w, 0, -h), (sg * w, 0, -h), (sg * w, 0, h), (-sg * w, 0, h)]) * A([-1, 1, 1]); uv = 'plate' if c.q else 'white'; m.quad(P, uv, out=(0, sg, 0)); c.q == 2 and m.quad(P - A([0, sg * .003, 0]), 'iron', out=(0, -sg, 0))
            if c.q == 2: m.at('body'); m.tube([q - A([0, sg * .006, .0]), q - A([0, sg * .05, .06]), q - A([0, sg * .14, .10])], .007, 'black', k=5)
        m.sym = True; m.at('body')
    def bumper(c, y, z, sg, kind, w=.80, dip=0., bow=.10):
        """sg -1 front, +1 rear."""
        m, n = c.m, c.n; m.at('body'); k = n(16, 8, 4); x = np.linspace(0, w, k); yy = y - sg * bow * (x / w) ** 2.4; zz = z - dip * np.exp(-(x / .10) ** 2); path = np.stack([x, yy, zz], 1); bars = {'single': [(0, .034)], 'double': [(.043, .022), (-.043, .022)], 'triple': [(.05, .016), (0, .016), (-.05, .016)], 'heavy': [(0, .05)]}[kind]
        for dz, h in bars:
            pr = [(-h, -.005), (-h * .72, .008), (-h * .3, .004), (h * .3, .004), (h * .72, .008), (h, -.005)] if c.q == 2 and kind == 'single' else [(-h, -.005), (-h * .5, .007), (h * .5, .007), (h, -.005)]
            G = path[:, None] + A([[0, sg * d, a] for a, d in pr])[None] + A([0, 0, dz]); m.grid(G, c.trim, out=(0, 0, z)); c.q and m.grid(G[:, [0, -1]] - A([0, sg * .003, 0]), c.trim, out=(0, sg * 9, z))
            if c.q == 2: e = G[-1]; m.grid(np.stack([e, e - A([.0, sg * .012, 0])], 0), c.trim, out=(0, 0, z))
        if c.q == 2:
            if len(bars) > 1:
                for xx in (0.0, w * .5, w * .93): i = int(np.argmin(np.abs(x - xx))); p = path[i]; m.box(p + A([0, sg * .006, 0]), (.03, .022, .135), c.trim, b=.008)
            xx = .36; i = int(np.argmin(np.abs(x - xx))); p = path[i]; e = c.yf - .30 if sg < 0 else c.sp['frame_end']; m.tube([p - A([0, sg * .01, 0]), (xx + .03, p[1] - sg * .06, z), (xx, (p[1] + e) / 2, z + .0), (xx, e, c.sp.get('frame_z', .47))], .013, 'black', k=6); m.lathe([(.015, 0), (.013, .009), (0, .011)], p + A([0, sg * .008, 0]), rot(-sg * math.pi / 2), c.trim, k=8)
    # ---- running gear ----
    def chassis(c):
        m, n, sp = c.m, c.n, c.sp
        if not c.q: m.box((0, (c.yf + c.yr) / 2 + .1, c.sill - .06), (.95, sp['wb'] * .9, .14), 'dark'); return
        m.at('body'); fz = sp.get('frame_z', .47); fx = sp.get('frame_x', .36); e = sp['frame_end']; f0 = c.yf - .30; pts = [(fx - .02, f0, fz - .02), (fx - .01, c.yf - .1, fz + .04), (fx + .02, c.yf + .5, fz - .01), (fx + .08, c.yf + 1.2, fz - .04), (fx + .10, c.yr - .6, fz - .03), (fx + .08, c.yr - .05, fz + .10), (fx + .06, e, fz + .02)]; m.sweep(spline(pts, n(18, 8, 4)), [(-.022, -.055), (.022, -.055), (.022, .055), (-.022, .055)], 'chassis', caps=True)
        m.sym = False; r = c.wr
        for y, z in ((c.yf - .02, fz + .02), (c.yf + 1.25, fz - .05), (c.yr - .1, fz + .08), (e - .02, fz)): m.box((0, y, z), (2 * fx + .08, .07, .07), 'chassis')
        m.box((0, c.y0 + .75, c.sill - .015), (1.12, 1.9, .02), 'chassis')
        # rear axle, torque tube, transverse springs, front beam
        m.tube([(-c.track + .08, c.yr, r), (c.track - .08, c.yr, r)], .035, 'chassis', k=8); m.rbox((0, c.yr, r), (.26, .24, .27), .12, 'chassis', k=3); m.tube([(0, c.yr, r), (0, c.yf + 1.1, r + .07)], .035, 'chassis', k=6)
        m.tube([(-c.track + .09, c.yf, r), (-.40, c.yf, r - .07), (.40, c.yf, r - .07), (c.track - .09, c.yf, r)], .026, 'chassis', k=6)
        for y, z in ((c.yf, r + .02), (c.yr + .16, r + .10)): m.sweep(spline([(-.52, y, z), (-.25, y, z + .08), (0, y, z + .11), (.25, y, z + .08), (.52, y, z)], n(9, 5, 3)), [(-.022, -.018), (.022, -.018), (.022, .018), (-.022, .018)], 'chassis')
        if c.q == 2:
            m.tube([(.50, c.yf, r - .06), (0, c.yf + 1.0, r + .0), (-.50, c.yf, r - .06)], .014, 'chassis', k=6); m.tube([(-.62, c.yf + .13, r - .02), (.62, c.yf + .13, r - .02)], .010, 'chassis', k=5)
            m.rbox((-.24, c.yf + 1.65, fz - .13), (.13, .62, .13), .06, 'exhaust', k=3)
        ex = A(sp.get('exhaust', (-.30, e + .16, .30))); m.tube(spline([(-.22, c.yf + .75, fz - .06), (-.24, c.yf + 1.3, fz - .13), (-.24, c.yr - .5, fz - .14), (-.27, c.yr - .1, fz - .10), ex + A([0, -.25, .0]), ex], n(14, 7, 3)), .021, 'exhaust', k=7); c.empties['exhaust'] = ex
        # fuel tank
        t = sp.get('tank')
        if t: y, z, l, w, h = t; m.rbox((0, y, z), (w, l, h), min(l, h) * .42, sp.get('tankstyle', 'chassis'), k=n(4, 2, 2)); c.q == 2 and m.lathe([(.022, 0), (.022, .05), (.032, .052), (.032, .068), (0, .072)], (w * .40, y + .02, z + h * .46), np.eye(3), c.trim, k=12)
        m.sym = True
        if c.q == 2: # shock arms, brake rods
            m.tube([(.46, c.yf + .1, fz - .10), (.48, c.yr - .15, r - .02)], .004, 'chassis', k=4); m.tube([(fx + .06, c.yf - .16, fz + .06), (fx + .10, c.yf - .02, fz + .05), (fx + .14, c.yf, r)], .010, 'chassis', k=5)
    def spare(c, y, z, tilt=0., cover=False):
        m = c.m; m.sym = False; m.at('body'); R = rot(-math.pi / 2 - tilt); c.wheel(None, (0, y, z), M=R) 
        if cover: hw = c.sp.get('tw', .14) / 2; r = c.wr; m.at('body'); m.lathe([(r + .008, -hw * .8), (r + .010, hw * .3), (r - .01, hw * 1.0), (r - .035, hw * 1.12), None, (r - .035, hw * 1.12), (c.sp['rim'] + .02, hw * 1.22), (c.sp['rim'] - .01, hw * 1.05)], (0, y, z), R, 'paint', k=c.n(32, 16, 8))
        if c.q == 2: m.tube([A([.0, y, z]) - R[:, 2] * .05, (0, y - .12, z - .1), (0, c.sp['frame_end'] - .02, c.sp.get('frame_z', .47))], .022, 'black', k=6)
        m.sym = True
    # ---- engines ----
    def engine(c):
        if c.q < 2: return
        m = c.m; m.at('body'); m.sym = False; kind = c.sp.get('engine', 'four'); yr = float(c.gy(0, .8)) + .06; yf = float(c.nose(c.sp['hood']['u'], 1.)[1]); zt = float(c.nose(.4, 1.)[2]); L = yf - yr; E = 'engine'
        # radiator tank and hoses
        m.rbox((0, yr + .035, zt - .07), (.36, .085, .11), .035, 'black', k=3); m.box((0, yr + .035, zt - .32), (.40, .055, .46), 'core', b=.004)
        fan = yr + .115
        for a in range(4): t = a * math.pi / 2 + .5; m.box((math.cos(t) * .11, fan, zt - .28 + math.sin(t) * .11), (.17, .006, .055), 'black', M=rot(0, -t) @ rot(.5), b=.001)
        m.lathe([(.045, -.01), (.045, .03), (0, .035)], (0, fan, zt - .28), rot(-math.pi / 2), 'iron', k=12)
        if kind == 'v8':
            y0, y1 = yr + .20, yf - .14; ym, l = (y0 + y1) / 2, y1 - y0; zc = .66; m.box((0, ym, zc - .10), (.30, l, .26), E, b=.02); m.box((0, ym + .03, zc - .26), (.24, l * .9, .10), 'black', b=.03); m.sym = True; T = rot(0, math.pi / 4)
            m.box((.135, ym, zc + .03), (.19, l, .17), E, M=T, b=.012); hd = A([.205, ym, zc + .10]); m.box(hd, (.18, l + .01, .035), E, M=T, b=.010); nrm = T[:, 2]; ac = T[:, 0]
            for i in range(6):
                for s_ in (-.072, .072): p = hd + ac * s_ + A([0, (i - 2.5) * l / 6.4, 0]) + nrm * .017; m.lathe([(.010, 0), (.010, .010), (.005, .011), (.005, .018), (0, .018)], p, T, 'iron', k=6)
            for i in range(4): p = hd + ac * .02 + A([0, (i - 1.5) * l / 4.4, 0]) + nrm * .017; m.lathe([(.012, 0), (.010, .012), (.007, .014), (.006, .042), (0, .044)], p, T, 'white', k=6); m.tube([p + nrm * .044, p + nrm * .058 + A([-.02, -.02, .01]), (.06, y0 - .02 + i * .01, zc + .13 + i * .012)], .0035, 'dark', k=4)
            m.tube([hd + A([-.02, -l * .3, .03]), (.13, y0 - .01, zt - .10), (.12, yr + .07, zt - .07)], .024, 'rubber', k=8); m.tube([hd + A([.02, -l * .46, -.16]), (.17, yr + .10, zc - .16), (.14, yr + .06, zc - .20)], .022, 'rubber', k=8)
            m.tube([(.23, y0 + .04, zc - .02), (.27, ym, zc - .05), (.26, y1, zc - .08), (.22, y1 + .08, zc - .22)], .030, 'exhaust', k=8); m.sym = False
            m.box((0, ym + .02, zc + .115), (.17, l * .72, .055), 'alu', b=.018); m.box((0, ym + .04, zc + .165), (.085, .12, .05), 'alu', b=.012); m.lathe([(.028, 0), (.030, .03), (.022, .06), (.034, .065), (.034, .078), None, (.034, .078), (0, .08)], (0, ym + .04, zc + .19), np.eye(3), 'alu', k=12)
            m.rbox((0, ym + .01, zc + .295), (.17, .19, .065), .032, 'black', k=3); m.lathe([(0, -.10), (.05, -.095), (.052, .06), (.045, .09), (.018, .095), None, (.045, .098), (.045, .112), (0, .114)], (0, y0 + .02, zc + .21), rot(math.pi / 2), 'black', k=14)
            m.tube([(.045, y0 - .10, zc + .21), (.0, y0 - .10, zc + .255), (-.045, y0 - .10, zc + .21), (-.05, y0 - .10, zc - .02), (0, y0 - .10, zc - .07), (.05, y0 - .10, zc - .02)], .007, 'rubber', k=5, closed=False); m.lathe([(.055, -.012), (.05, 0), (.055, .012), (0, .013)], (0, y0 - .10, zc - .02), rot(math.pi / 2), 'iron', k=14); m.box((0, y0 - .03, zc - .03), (.13, .07, .11), 'iron', b=.02); m.tube([(.06, y1 - .02, zc + .1), (.09, y1 + .02, zc + .2), (.09, yf, zc + .2)], .006, 'brass', k=5)
            m.lathe([(.032, 0), (.034, .05), (.022, .075), (0, .08)], (.04, y1 - .02, zc + .12), np.eye(3), 'black', k=10)
        else:
            cyl = {'four': 4, 'tee': 4, 'six': 6, 'eight': 8}[kind]; y0, y1 = yr + .19, yf - (.12 if L < 1.1 else .16); ym, l = (y0 + y1) / 2, y1 - y0; zh = zt - .20; zb = c.sp.get('frame_z', .47) + .02; m.box((0, ym, (zh + zb) / 2 - .02), (.19, l, zh - zb), E, b=.015); m.box((0, ym, zb + .02), (.30, l * .96, .10), E, b=.03); m.box((0, ym, zb - .08), (.24, l * .9, .12), 'black', b=.03); m.box((0, ym, zh), (.20, l + .015, .05), E if kind != 'tee' else 'iron', b=.012)
            if kind in ('six', 'eight') and c.sp.get('ohv'): m.box((0, ym, zh + .055), (.13, l * .95, .07), 'black', b=.025)
            else:
                for i in range(cyl): p = (.02, y0 + l * (i + .5) / cyl, zh + .025); m.lathe([(.013, 0), (.011, .012), (.007, .014), (.006, .042), (0, .044)], p, np.eye(3), 'white', k=6); m.tube([A(p) + A([0, 0, .044]), A(p) + A([.03, .0, .06]), (.09, ym, zh + .06)], .0035, 'dark', k=4)
                for i in range(cyl + 1):
                    for s_ in (-.08, .08): m.lathe([(.010, 0), (.010, .012), (0, .013)], (s_, y0 + .01 + (l - .02) * i / cyl, zh + .025), np.eye(3), 'iron', k=6)
            m.tube([(-.13, y0 + .02, zh - .10), (-.15, ym, zh - .10), (-.15, y1, zh - .12), (-.18, y1 + .05, zb - .02)], .030, 'exhaust', k=8); m.box((-.125, ym, zh - .06), (.07, l * .7, .05), 'alu', b=.015); m.lathe([(.03, 0), (.032, .05), (.026, .09), (.036, .095), (.036, .115), (0, .118)], (-.19, ym, zh - .13), np.eye(3), 'brass' if kind == 'tee' else 'alu', k=12)
            for i in range(cyl): m.box((-.108, y0 + l * (i + .5) / cyl, zh - .10), (.05, .045, .045), 'exhaust', b=.01)
            m.lathe([(0, -.10), (.048, -.095), (.05, .07), (.04, .09), None, (.04, .092), (.04, .105), (0, .107)], (.16, y0 + .10, zh - .16), rot(math.pi / 2), 'black', k=14); m.lathe([(.034, 0), (.036, .05), (.024, .08), (0, .085)], (.09, ym + .04, zh + .01), np.eye(3), 'black', k=10); m.tube([(0, y0 + .02, zh + .03), (0, y0 - .06, zh + .07), (0, yr + .07, zt - .08)], .024, 'rubber', k=8); m.tube([(.06, y0 + .02, zb + .06), (.08, y0 - .08, zb + .05), (.08, yr + .06, zb + .04)], .022, 'rubber', k=8); m.lathe([(.06, -.012), (.055, 0), (.06, .012), (0, .013)], (0, y0 - .03, zb + .05), rot(math.pi / 2), 'iron', k=14)
        m.box((-.24, yf - .035, zt - .22), (.12, .05, .10), 'black', b=.01); m.lathe([(.03, 0), (.03, .07), (.02, .075), (0, .076)], (.2, yf - .035, zt - .26), np.eye(3), 'brass', k=10); m.sym = True
    # ---- cabin ----
    def cabin(c):
        m, n, sp = c.m, c.n, c.sp; I = sp['cabin']
        if not c.q: m.box((0, c.y0 + .9, (c.sill + c.belt) / 2), (1.0, 1.3, c.belt - c.sill - .1), 'dark'); return
        m.at('body'); m.sym = False; y0 = c.y0; X = float(c.w(y0)); fl = c.sill + .015; m.box((0, y0 + .82, fl), (1.10, 1.75, .02), 'mat', b=.002); m.box((0, y0 - .08, fl + .14), (1.02, .02, .36), 'mat', M=rot(-.75), b=.002); sm = 'seat'; rows = I['seats']; k = n(4, 2, 2); idx = 0
        for (s, kind) in rows:
            y = y0 + s; zc = I.get('zc', c.sill + .33); w = I.get('w', 1.12); D, H, B = .46, .17, .50
            items = [(-1, .50), (1, .50)] if kind == 'bucket' else [(0, w)]
            for sx, ww in items:
                x = sx * .285; m.rbox((x, y - .05, zc), (ww, D, H), .065, sm, k=k, M=rot(-.10), puff=.018); m.rbox((x, y + .235, zc + B / 2 + .03), (ww, .14, B), .06, sm, k=k, M=rot(-.24), puff=.016)
                if c.q == 2:
                    if kind == 'bucket' or kind == 'bench': m.box((x, y + .30, zc + B / 2 + .01), (ww * .94, .02, B * .88), 'leather', M=rot(-.24), b=.008); m.box((x, y - .02, (zc + fl) / 2 - .02), (ww * .92, D * .85, zc - fl - H + .06), 'black', b=.01)
                    if kind == 'bucket': m.tube([(x + ww * .5, y + .2, fl), (x + ww * .52, y + .16, zc), (x + ww * .5, y + .3, zc + B)], .010, 'black', k=5)
            for sx in ((1, -1) if len(rows) < 3 else (1, -1)): c.empties[f'seat_{idx}'] = A([sx * .29, y - .0, zc + H / 2]); idx += 1
            if kind == 'rear' and c.q == 2: m.box((0, y + .05, (zc + fl) / 2 - .02), (w * .96, .44, zc - fl - H + .08), 'cloth', b=.01)
        if c.closed and c.q == 2 and len(rows) == 2 and rows[1][1] == 'rear': m.box((0, y0 + rows[1][0] + .43, c.belt - .08), (1.0, .26, .015), 'cloth', b=.003)
        # dash
        zd = c.belt - I.get('dash', .085); yd = y0 + I.get('dy', .085); m.rbox((0, yd, zd), (2 * X * .955, .05, .17), .024, I.get('dashstyle', 'paint'), k=n(3, 2, 2)); m.box((0, yd - .05, zd + .09), (2 * X * .95, .13, .012), I.get('dashstyle', 'paint'), b=.003)
        q = [A([sx * .20, yd + .0265, zd + sz * .066]) + (A([I.get('gx', 0), 0, 0])) for sx, sz in ((1, -1), (-1, -1), (-1, 1), (1, 1))]; m.quad(q, 'dash', out=(0, 1, 0), size=(.40, .165))
        if c.q == 2:
            for i, x in enumerate((-.32, -.38, .30, .36)): m.lathe([(.006, 0), (.006, .012), (.011, .014), (.010, .024), (0, .026)], (x, yd + .024, zd - .02), rot(-math.pi / 2), 'dark', k=8)
            m.box((-.40, yd + .024, zd + .01), (.24, .008, .11), I.get('dashstyle', 'paint'), b=.004)
        # steering
        sc = A(I.get('wheel', (.34, y0 + .40, c.belt - .055))); t = I.get('tilt', .78); R = rot(-t); ax = R[:, 2]; R0 = I.get('wr', .215); m.at('steering_wheel', sc); a = np.linspace(0, 2 * math.pi, n(28, 12, 6) + 1); ring = np.stack([np.cos(a) * R0, np.sin(a) * R0, a * 0], 1) @ R.T + sc; m.sweep(ring, CIRC(.0125, n(7, 4, 3)), I.get('rim', 'dark'), up=ax, closed=True)
        for i in range(I.get('sp', 4)): t_ = i / I.get('sp', 4) * 2 * math.pi + .785; d = A([math.cos(t_), math.sin(t_), 0]) @ R.T; m.sweep([sc - ax * .03 + d * .02, sc - ax * .018 + d * R0 * .6, sc + d * R0], [(-.012, -.004), (.012, -.004), (.012, .004), (-.012, .004)], I.get('spstyle', 'dark'), up=ax)
        m.lathe([(.034, -.045), (.036, -.02), (.024, -.004), (.014, .004), (0, .006)], sc, R, 'dark', k=n(14, 6, 6)); m.at('body'); foot = sc - ax * ((sc[2] - fl - .10) / ax[2]); m.tube([sc - ax * .04, foot], .017, 'black', k=7)
        if c.q == 2:
            m.box((.0, y0 + .25, fl + .03), (.20, .30, .06), 'iron', b=.02); m.tube([(0, y0 + .28, fl + .05), (.01, y0 + .36, fl + .26), (.02, y0 + .46, fl + .44)], .008, 'black', k=6); m.lathe([(0, -.022), (.018, -.012), (.022, .004), (.014, .018), (0, .022)], (.02, y0 + .465, fl + .45), np.eye(3), 'dark', k=10); m.tube([(.12, y0 + .22, fl + .04), (.12, y0 + .30, fl + .34)], .009, 'black', k=5, caps=True)
            for x in (.48, .36, .27): q = A([x, y0 + .02, fl + .19]); m.box(q, (.07 if x > .3 else .04, .012, .065 if x > .3 else .14), 'rubber', M=rot(-.8), b=.004); m.tube([q + A([0, -.01, -.02]), q + A([0, -.10, -.10])], .007, 'iron', k=5)
        m.sym = True
    def windscreen(c):
        """Free-standing folding windshield of open cars."""
        m, n, w = c.m, c.n, c.sp['wsopen']; y, x, z0, z1, rk = w['y'], w['x'], w['z0'], w['z1'], w.get('rake', .15); m.at('body'); f = lambda u, z: np.stack([u, y + rk * (z - z0) + 0 * u, z], -1); r = w.get('r', .02); st = w.get('style', c.trim); path = A([(0, z0)] + [tuple(p) for p in rpoly([(-.3, z0, 0), (x, z0, r), (x, z1, r), (-.3, z1, 0)], n(4, 2, 1)) if p[0] > 0] + [(0, z1)])
        m.tube(f(path[:, 0], path[:, 1]), .011, st, k=7); m.at('glass_front' if c.q else 'body', f(A(0.), A(z0))); m.panel(f, path, [], .4, c.gmat, out=(0, 9, 1), edge=.4); m.at('body')
        if c.q: b = c.P(.0, c.belt - .10); m.tube([b + A([.004, 0, 0]), f(A(x + .014), A(z0)), f(A(x + .014), A(z1 - .02))], .013, st, k=7, caps=True); c.q == 2 and m.lathe([(.022, -.012), (.024, 0), (.018, .014), (0, .016)], f(A(x + .02), A(lerp(z0, z1, w.get('mid', .06)))), rot(0, math.pi / 2), st, k=10)
        if w.get('mid') and c.q: z = lerp(z0, z1, w['mid']); m.tube(f(A([0, x]), A([z, z])), .008, st, k=6)
