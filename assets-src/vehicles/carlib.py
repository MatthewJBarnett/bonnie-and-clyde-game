"""Car bodies: hood, cowl, body shell, doors, roof, windshield, grille, fenders, running boards. The cars themselves are in cars.py, wheels, chassis, engines and interiors in cars_parts.py.
Car frame: X = left, Y = rearward, Z = up, y = 0 midway between the axles. Side surfaces use (s, z): s = distance back from the windshield pillar along the side and round the tail (panel coordinates in metres)."""
import numpy as np, math
from cars_mesh import *
X_, Y_, Z_ = A([1., 0, 0]), A([0., 1, 0]), A([0., 0, 1]); PI = math.pi
FRONT, REAR, LEFT = rot(PI / 2), rot(-PI / 2), rot(0, PI / 2)   # lathe axes: forward (-Y), rearward (+Y), outward (+X)

class Shell:
    """The painted body as smooth functions."""
    def __init__(c, sp, m):
        c.cab = c
        c.sp, c.m = sp, m; b = c.b = sp['body']; c.yf, c.yr = -sp['wb'] / 2, sp['wb'] / 2; c.wr = sp['wr']; c.y0, c.belt, c.sill, c.yc, c.nr, c.rake = b['y0'], b['belt'], b['sill'], b['yc'], b.get('nr', 3.), b.get('rake', .1)
        c.w, c.prof, c.yrear, c.ztop = curve(b['w']), curve(b['prof']), curve(b['yr']), curve(b['ztop']); c.hp = curve(sp['hood']['prof']) if 'prof' in sp['hood'] else c.prof; c.ztf = float(c.ztop(0)); c.open = sp.get('open', False)
        a = PI / 2 * (1 - np.cos(np.linspace(0, 1, 3000) * PI)) / 2; X = float(c.w(c.yc)); Y = float(c.yrear(c.belt)) - c.yc; x, y = X * np.cos(a) ** (2 / c.nr), Y * np.sin(a) ** (2 / c.nr)
        c.ta = a; c.tl = np.concatenate([[0], np.cumsum(np.hypot(np.diff(x), np.diff(y)))]); c.Ls = c.yc - c.y0; c.S = c.Ls + c.tl[-1]
        h = sp['hood']; c.zc, c.zs, c.nn = curve(h['crown']), curve(h['shoulder']), curve(h.get('n', [(0, 2.6)])); a = np.linspace(0, PI / 2, 800); n = float(c.nn(c.y0 - .4)); q = np.stack([.45 * np.cos(a) ** (2 / n), .16 * np.sin(a) ** (2 / n)], 1); L = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(q, axis=0), axis=1))]); c.arc = (L / L[-1], a); c.hf, c.hr, c.zb = h['front'], h['rear'], h['zb']; c.sh = curve(h.get('shear', [(0, 0)])); c.sy = lambda s: float(c.y0 + s)
    # side of the hood and cowl at (y, z), and the arched top at (y, t): t 0 shoulder .. 1 centre line
    def side(c, y, z): y, z = np.broadcast_arrays(A(y, float), A(z, float)); k = sstep(c.hr, c.y0, y); return np.stack([c.w(y) * lerp(c.hp(z), c.prof(z), k), y + c.sh(y) * (z - .8), z], -1)
    def top(c, y, t):
        y, t = np.broadcast_arrays(A(y, float), np.clip(A(t, float), 0, 1)); th = np.interp(t, *c.arc); n = c.nn(y); zs = c.zs(y); xs = c.side(y, zs)[..., 0]; zz = zs + (c.zc(y) - zs) * np.sin(th) ** (2 / n); return np.stack([xs * np.clip(np.cos(th), 0, 1) ** (2 / n), y + c.sh(y) * (zz - .8), zz], -1)
    def P(c, s, z):
        s, z = np.broadcast_arrays(A(s, float), A(z, float)); f = c.prof(z); sh = c.rake * np.maximum(z - c.belt, 0) * (1 - sstep(0, .45, s)); a = np.interp(s - c.Ls, c.tl, c.ta); xr = float(c.w(c.yc)) * np.clip(np.cos(a), 0, 1) ** (2 / c.nr); yr = c.yc + (c.yrear(z) - c.yc) * np.sin(a) ** (2 / c.nr); sd = s <= c.Ls; ys = c.y0 + s
        return np.stack([np.where(sd, c.w(ys), xr) * f, np.where(sd, ys + sh, yr), z], -1)
    def bx(c, y, z): y, z = A(y, float), A(z, float); q = np.clip((y - c.yc) / np.maximum(c.yrear(z) - c.yc, .01), 0, 1); return np.where(y < c.yc, c.w(np.minimum(y, c.yc)), float(c.w(c.yc)) * (1 - q ** c.nr) ** (1 / c.nr)) * c.prof(z)
    def nrm(c, s, z, fn=None): P, N = c.m.eval(fn or c.P, A([[s, z]])); return P[0], N[0]
    # ---- front ----
    def grille(c):
        m, sp, g = c.m, c.sp, c.sp['grille']; m.sym = True; m.at('body'); yb = c.hf; rake = g.get('rake', .04); z0 = g['low'][0][1]; sst = g.get('shell', 'paint')
        # outline: given lower part, then exactly the hood section
        zz = np.linspace(c.zb, float(c.zs(yb)), 30); up_ = np.vstack([c.side(yb, zz)[:, [0, 2]], c.top(yb, np.linspace(0, 1, 60))[1:, [0, 2]]]); low = spline(g['low'] + [tuple(up_[0])], 40); O = resample(np.vstack([low[:-1], up_]), 161); O[0, 0] = O[-1, 0] = 0
        I = resample(spline(g['open'], 200), 161); I[0, 0] = I[-1, 0] = 0; Yb = lambda Q: yb + float(c.sh(yb)) * (Q[:, 1] - .8); fr = g['front']; c.gy = lambda x, z, d=0: fr + rake * (A(z) - z0) + g.get('vee', 0) * np.abs(A(x)) ** 1 * 1. + d; rad = g.get('r', .022)
        ctr = A([0, (O[:, 1].min() + O[:, 1].max()) / 2]); T = np.gradient(O, axis=0); N = unit(np.stack([T[:, 1], -T[:, 0]], 1)); N[0] = (0, -1); N[-1] = (0, 1); rows = []
        def add(Q, Y): rows.append(np.stack([np.maximum(Q[:, 0], 0), np.broadcast_to(Y, len(Q)), Q[:, 1]], 1))
        F = lambda Q, d=0: c.gy(Q[:, 0], Q[:, 1], d); 
        for t in np.linspace(0, 1, 6): add(O - N * (.004 * sstep(.3, 1, t)), lerp(Yb(O), F(O, rad), t))
        for t in np.linspace(0, 1, 9)[1:]: a = t * PI / 2; add(O - N * (.004 + rad * (1 - math.cos(a))), F(O, rad * (1 - math.sin(a))))
        O2 = O - N * (.004 + rad)
        for t in np.linspace(0, 1, 14)[1:]: add(O2 + (I - O2) * t, F(O2 + (I - O2) * t, -.006 * math.sin(t * PI) + (g.get('dish', .012) * sstep(.55, 1, t))))
        TI = np.gradient(I, axis=0); NI = unit(np.stack([TI[:, 1], -TI[:, 0]], 1))
        for d, o in ((.004, .002), (.010, .003), (.050, .003)): add(I - NI * o, F(I, g.get('dish', .012) + d))
        m.grid(np.stack(rows, 1), sst, out=(0, yb + .6, ctr[1])); c.O, c.I = O, I
        if g.get('trimring'): r = np.stack([I[:, 0], F(I, g.get('dish', .012) - .002), I[:, 1]], 1); m.tube(r, g['trimring'], sp['bright'], k=10, caps=False)
        j = int(np.argmax(I[:, 0])); xm = I[j, 0]; lo = lambda x: np.interp(x, I[:j + 1, 0], I[:j + 1, 1]); hi = lambda x: np.interp(x, I[j:, 0][::-1], I[j:, 1][::-1]); d0 = g.get('inset', .030)
        # radiator core and tank behind
        xs = np.linspace(0, xm * .992, 24); dc = .080 if g.get('bars', 1) else .066; m.grid(np.stack([np.stack([xs, c.gy(xs, z, dc), z], 1) for z in [lo(xs) - .004 + (hi(xs) - lo(xs) + .008) * k for k in np.linspace(0, 1, 12)]], 1), 'core', out=(0, 9, .8)); st = g.get('barstyle', sp['bright']); p = g.get('pitch', .0095); bw = g.get('bar', .0021)
        if g.get('bars', 1):
            k = 0; x = p * (.5 if not g.get('centre') else 1.) + g.get('centre', 0) * .5
            while x < xm - .003:
                z = np.linspace(float(lo(x)) - .004, float(hi(x)) + .004, 14); m.sweep(np.stack([z * 0 + x, c.gy(x, z, d0) - g.get('belly', .0) * np.sin(np.linspace(0, PI, 14)), z], 1), [(-bw, .006), (-bw * .9, .001), (0, -.0015), (bw * .9, .001), (bw, .006)], st, up=(0, 1, 0), key='gbar'); x += p; k += 1
        m.sym = True
        for z in np.linspace(I[:, 1].min(), I[:, 1].max(), g.get('hbars', 4) + 2)[1:-1]:
            k = I[np.argmin(np.where(I[:, 0] > .02, np.abs(I[:, 1] - z), 9)), 0]; x = np.linspace(0, k, 6); thin = g.get('bars', 1); m.tube(np.stack([x, c.gy(x, z, d0 + (.008 if thin else 0)), x * 0 + z], 1), .0022 if thin else g.get('hbar', .003), st, k=6, caps=False, key='hbar')
        if g.get('mesh'): # woven stone guard or honeycomb seen on older radiators
            pass
        m.sym = False
        if g.get('centre'): z = np.linspace(I[0, 1], I[-1, 1], 20); w = g['centre'] / 2; m.sweep(np.stack([z * 0, c.gy(0, z, d0) - .003, z], 1), [(-w, .006), (-w, 0), (-w * .5, -.004), (w * .5, -.004), (w, 0), (w, .006)], g.get('centrestyle', st), up=(0, 1, 0))
        # support shroud between shell and core
        m.sym = True; z = np.linspace(I[:, 1].min(), I[:, 1].max(), 5); m.sym = False
        if g.get('badge'):
            bx, bz, br, bh = g['badge']; m.lathe([(br, -.004), (br, .003), (br * .93, .006), (br * .88, .005)], (bx, c.gy(bx, bz, .001), bz), FRONT * A([1, 1, 1]), sp['bright'], k=40); q = [(sx * br * .9, float(c.gy(0, bz + sz * br * .9, -.0045)), bz + sz * br * .9) for sx, sz in ((-1, -1), (1, -1), (1, 1), (-1, 1))]; c.disc_img((bx, float(c.gy(0, bz)) - .005, bz), br * .9, FRONT, 'badge')
        if g.get('cap'):
            zt = float(c.zc(yb)); y = g['cap']; zt = float(np.interp(y, [fr, yb], [zt, zt])); m.lathe([(.034, -.004), (.034, .004), (.029, .008), None, (.029, .008), (.031, .012), (.031, .022), (.026, .028), (.012, .032), (.009, .040)] + ([(0, .041)] if not g.get('mascot') else [(.009, .05)]), (0, y, zt), None, sp['bright'], k=40)
            if g.get('mascot') == 'gauge': o = A([0, y, zt + .085]); m.lathe([(0, .010), (.030, .010), (.037, .007), (.039, 0), (.037, -.007), (.031, -.009), None, (.031, -.009), (0, -.009)], o, REAR, sp['bright'], k=48); c.disc_img(o + A([0, .0105, 0]), .029, REAR, 'tempgauge')
            if g.get('mascot') == 'bird': c.bird(A([0, y, zt + .05]))
            if g.get('mascot') == 'lady': c.wing(A([0, y, zt + .045]))
        m.sym = True
    def disc_img(c, o, r, M, st):
        """Flat round picture: image coordinates run 0..1 across the disc."""
        a = np.linspace(0, 2 * PI, 41)[:-1]; p = np.stack([np.cos(a), np.sin(a), a * 0], 1); V = np.vstack([[0, 0, 0], p]) * r; W = V @ A(M).T; flip = -1 if (A(M)[:, 0] @ np.cross(Z_, A(M)[:, 2])) < 0 else 1
        n = A(M)[:, 2]; right = np.cross(Z_, n) if abs(n[2]) < .9 else X_; right = unit(right); up_ = np.cross(n, right); uv = np.stack([W @ right, W @ up_], 1) / (2 * r) + .5; old = c.m.dens; c.m.dens = old * .12 * 2 * max(r, .02) / .02 / .3; c.m.dens = old * 2 * r * 2.2; c.m.add(W + A(o, float), np.tile(n, (41, 1)), uv, [(0, i + 1, (i + 1) % 40 + 1) for i in range(40)], st, key='img_' + st); c.m.dens = old
    def bird(c, o): # a swift in flight, our own mascot
        m = c.m; st = c.sp['bright']; m.sym = False; t = np.linspace(0, 1, 24); r = .013 * np.sin(np.clip(t * 1.15, 0, 1) * PI) ** .7 + .001; m.tube(np.stack([t * 0, lerp(-.055, .06, t), .012 - .02 * (t - .5) + .012 * t ** 2], 1) + o, 1., st, k=16, scale=r); m.sym = True; u, v = np.meshgrid(np.linspace(0, 1, 14), np.linspace(-1, 1, 7), indexing='ij'); ch = .030 * (1 - u) ** .7 + .004; m.grid(np.stack([.006 + .085 * u, -.012 + .075 * u ** 1.6 + v * ch, .016 + .045 * u ** .8 + .004 * (1 - v * v)], -1) + o, st, thick=.003, out=o - A([0, 0, .2])); m.sym = False
    def wing(c, o):
        m = c.m; st = c.sp['bright']; m.sym = False; t = np.linspace(0, 1, 30); r = np.interp(t, [0, .15, .35, .55, .7, .8, .9, 1], [.016, .013, .010, .014, .008, .006, .010, .003]); m.tube(np.stack([t * 0, .02 - .055 * t ** 1.3, t * .10], 1) + o, 1., st, k=16, scale=r); m.sym = True; u, v = np.meshgrid(np.linspace(0, 1, 16), np.linspace(0, 1, 8), indexing='ij'); m.grid(np.stack([.006 + .03 * np.sin(u * 2), .0 + .13 * u, .075 - .02 * u - v * .035 * (1 - u * .8)], -1) + o, st, thick=.003, out=o - A([1, 0, 0]) * .3); m.sym = False
    # ---- hood ----
    def hood(c):
        """Butterfly hood: hood carries the hinge, hood_l and hood_r fold up. Tops hinge to the sides."""
        m, sp, h = c.m, c.sp, c.sp['hood']; f, r = c.hf + .004, c.hr - .003; ps = 'paint'; zt = lambda y: c.zs(y); m.sym = False; yy = np.linspace(f, r, 40); ho = c.top(r, 1.) * A([0, 1, 1]); m.at('hood', ho); m.tube(c.top(yy, 1.) * A([0, 1, 1]) + A([0, 0, .0012]), .0045, h.get('hinge', sp['bright']), k=12)
        m.sym = True; m.at('hood_l', ho + A([.004, 0, 0]), 'hood'); U, V = np.meshgrid(yy, np.linspace(0, .992, 44), indexing='ij'); c.hoodtop = c.top(U, V); m.grid(c.hoodtop, ps, out=(0, 0, .5), thick=.0014, back='paint_in'); m.tube(c.top(yy, 0) + A([.0008, 0, 0]), .0035, ps, k=10)
        ys = np.linspace(f, r, 24); zlow = c.zb + .004; ol = [(y, zlow) for y in ys] + [(y, float(zt(y)) - .004) for y in ys[::-1]]; holes = []; L = h.get('louvres'); blades = []
        if L:
            n, y0, y1, z0, z1 = L[:5]; sl = L[5] if len(L) > 5 else 0; rows = L[6] if len(L) > 6 else 1; pitch = (y1 - y0) / (n - 1); lw = min(.018, pitch * .55)
            for i in range(n):
                yc = y0 + i * pitch
                for k in range(rows):
                    a, b = lerp(z0, z1, k / rows) + .008 * (k > 0), lerp(z0, z1, (k + 1) / rows) - .008 * (k < rows - 1); a, b = [q(yc) if callable(q) else q for q in (a, b)]; sh = lambda z, zm=(z0 + z1) / 2: sl * (z - zm); holes.append(rpoly([(yc - lw * .1 + sh(a), a + .004), (yc + lw * .5 + sh(a), a + .004), (yc + lw * .5 + sh(b), b - .004), (yc - lw * .1 + sh(b), b - .004)], 0)); blades.append((yc, a, b, sh))
        D = h.get('doors')
        if D: # hinged ventilator doors
            n, y0, y1, z0, z1 = D; p = (y1 - y0) / n; dd = [rpoly([(y0 + p * i + .02, z0, .015), (y0 + p * (i + 1) - .02, z0, .015), (y0 + p * (i + 1) - .02, z1, .015), (y0 + p * i + .02, z1, .015)], 5) for i in range(n)]; holes += [offset(d, .003) for d in dd]
        m.panel(c.side, ol, holes, .022, ps, edge=.02, flange=.004, thick=.0014, tst='paint_in', out=(0, 0, .8), r=.0015)
        for yc, a, b, sh in blades:
            u = np.linspace(-1, .5, 7); z = np.concatenate([a + (b - a) * np.array([0, .006, .02, .045, .08]), np.linspace(a + (b - a) * .2, b - (b - a) * .2, 4), b - (b - a) * np.array([.08, .045, .02, .006, 0])]); U, Z = np.meshgrid(u, z, indexing='ij'); q = np.clip(np.minimum(Z - a, b - Z) / .020, 0, 1); H = .0105 * np.sin((U + 1) / 1.5 * PI / 2) ** 1.3 * np.sqrt(1 - (1 - q) ** 2); Y = yc + U * lw + sh(Z); P = c.side(Y, Z); m.grid(P + A([1, 0, 0]) * (H + .0004)[..., None], ps, out=(0, 0, .8), thick=.0012, back='paint_in', key='louv')
        if D:
            for d in dd:
                y0_, y1_, z0_, z1_ = d[:, 0].min(), d[:, 0].max(), d[:, 1].min(), d[:, 1].max(); m.panel(c.side, d, [], .008, ps, edge=.009, thick=.0016, tst='paint_in', flange=.007, out=(0, 0, .8), back=-.0035, height=lambda u, v: .0045 * (sstep(0, .012, np.minimum.reduce([u - y0_ - .02, y1_ - .02 - u, v - z0_ - .02, z1_ - .02 - v]))))
                q, N = c.nrm(lerp(y0_, y1_, .8), (z0_ + z1_) / 2, c.side); m.lathe([(.010, 0), (.008, .006), (.005, .008), (.005, .014), (.011, .018), (.011, .022), (0, .025)], q + N * .004, aim(N), sp['bright'], k=20)
        for y in h.get('latch', (lerp(f, r, .5),)): # spring latches or handles
            q, N = c.nrm(y, zlow + .035, c.side); m.box(q + N * .004, (.008, .028, .05), sp['bright'], b=.003); m.lathe([(.011, 0), (.012, .006), (.006, .012), (.006, .02)], q + N * .006 + A([0, 0, .012]), aim(N), sp['bright'], k=20); m.tube([q + N * .024 + A([0, 0, .016]), q + N * .032 + A([0, 0, -.005]), q + N * .030 + A([0, 0, -.045]), q + N * .036 + A([0, 0, -.058])], .0055, sp['bright'], k=10, n=14)
        # lacing strip and rubber bumpers on the shell and cowl edges
        m.at('body')
        for y in (c.hf + .010, c.hr + .004): z = np.linspace(c.zb, float(c.zs(y)), 20); q = np.vstack([c.side(y, z), c.top(y, np.linspace(0, 1, 40))[1:]]); q[:, 0] = np.maximum(q[:, 0] - .004, 0); q[:, 2] -= .004; m.sweep(q, [(-.012, -.002), (.012, -.002), (.012, .001), (-.012, .001)], 'canvasblk', up=(1, 0, 1))
    def cowl(c):
        """Fixed scuttle from the hood to the windshield, with firewall, ventilator and lower side."""
        m, sp = c.m, c.sp; m.sym = True; m.at('body'); r, y0 = c.hr, c.y0; bow = c.b.get('bow', .03); e = lambda x: -bow * (1 - (x / float(c.w(y0))) ** 2)
        U, V = np.meshgrid(np.linspace(0, 1, 22), np.linspace(0, 1, 48), indexing='ij'); Q = c.top(np.full(U.shape, y0), V); Y = r + (y0 + e(Q[..., 0]) - r) * U; m.grid(c.top(Y, V), 'paint', out=(0, y0, .4), thick=.0014, back='paint_in')
        ys = np.linspace(r, y0, 14); zlo = lambda y: float(np.interp(y, [r, y0], [c.sp['hood'].get('cowlz', c.sill + .02), c.sill])); m.panel(c.side, [(y, zlo(y)) for y in ys] + [(y, float(c.zs(y))) for y in ys[::-1]], [], .03, 'paint', out=(0, 0, .8), thick=.0014, tst='paint_in', edge=.03)
        # firewall
        z = np.linspace(zlo(r), float(c.zs(r)), 20); q = np.vstack([c.side(r + .02, z), c.top(r + .02, np.linspace(0, 1, 40))[1:]]); o = A([0, r + .02, .8]); shr = float(c.sh(r + .02)); k = np.linspace(0, 1, 12)[:, None, None]; G = o + (q[None] - o) * k; G = np.concatenate([G]); m.grid(np.maximum(G, [[[0, -9, 0]]]), 'firewall', N=np.tile(-Y_, G.shape[:2] + (1,)), uv=G[..., [0, 2]]); m.grid(G + A([0, .012, 0]), 'mat', N=np.tile(Y_, G.shape[:2] + (1,)), uv=G[..., [0, 2]])
        for z in (.62, .80, .98): m.bead(lambda x, zz: np.stack([x, 0 * x + r + .02 + shr * (zz - .8), zz], -1), [(.02, z), (float(c.w(r)) * .82, z)], [(-.01, 0), (-.004, .006), (.004, .006), (.01, 0)], 'firewall', out=(0, 9, .8))
        v = c.b.get('vent') # cowl ventilator flap
        if v:
            y1, hw, hl = v; f = lambda x, y: np.stack([x, y, np.interp(np.abs(x), c.top(np.full(60, y1), np.linspace(1, .2, 60))[:, 0], c.top(np.full(60, y1), np.linspace(1, .2, 60))[:, 2]) + (c.zc(y) - c.zc(y1))], -1); m.sym = False; d = rpoly([(-hw, y1 - hl, .03), (hw, y1 - hl, .03), (hw, y1 + hl, .03), (-hw, y1 + hl, .03)], 6); m.panel(f, d, [], .02, 'paint', out=(0, 0, 0), edge=.01, flange=.004, back=-.0045, height=lambda u, w: .003 * sstep(0, .02, np.minimum(hw - np.abs(u), hl - np.abs(w - y1)))); m.sym = True
    # ---- body ----
    def window(c, s0, s1, w):
        r = w.get('r', .04); zb = c.belt + w.get('b', .035); t = w.get('t', .055); zt = min(float(c.cab.ztop(s0)), float(c.cab.ztop(s1))) - t; return rpoly([(s0 + w['f'], zb, r * .6), (s1 - w['a'], zb, r * .6), (s1 - w['a'] - w.get('aa', 0), zt, r), (s0 + w['f'] + w.get('ff', 0), zt, r)], 7)
    def doorline(c, d):
        zt = min(float(c.cab.ztop(d['s0'])), float(c.cab.ztop(d['s1']))) - d.get('t', .020); lo = d.get('z0', c.sill + .02); r = d.get('r', .03)
        if c.open: tp = [(s, float(c.ztop(s))) for s in np.linspace(d['s1'], d['s0'], 16)]
        else: tp = [(d['s1'] - d.get('at', 0), zt, r), (d['s0'] + d.get('ft', 0), zt, r)]
        base = [(d['s0'], lo, .035), (d['s1'], lo, .035)]
        if d.get('arch'): # follow the wheel opening
            sa = c.yr - c.y0; ra = c.b.get('ra', c.wr + .075) + .022; th = np.linspace(PI, PI / 2, 60); q = [(sa + ra * math.cos(t), c.wr + ra * math.sin(t)) for t in th]; q = [k for k in q if k[1] > lo and k[0] < d['s1']]; base = [(d['s0'], lo, .035), (q[0][0] - .004, lo, .0)] + q[1::3] + [(d['s1'], q[-1][1] + .01, .02)]
        return rpoly(base + tp, 7)
    def body(c):
        m, b, sp = c.m, c.b, c.sp; g = c.cab = Shell({**sp, 'body': {**b, **b['cab']}}, m) if b.get('cab') else c; m.sym = True; S_ = c.S; gap = .0022; stp = .028; ed = .022; D = b['doors']; zt = c.ztop; soft = b.get('soft'); rw = b.get('rearwin'); ra = b.get('ra', c.wr + .075); sa = c.yr - c.y0; m.at('body')
        arc = [(sa + ra * math.cos(t), c.wr + ra * math.sin(t)) for t in np.linspace(PI - .02, .02, 40)]; arc = [(s, z) for s, z in arc if z > c.sill + .004 and s < S_ - .02]; tail = [(min(S_, p), c.sill) for p in ([arc[-1][0] + .002] if arc and arc[-1][1] < c.sill + .05 else [])]; bot = [(0, c.sill)] + arc + ([(arc[-1][0] + .003, c.sill)] if arc and arc[-1][0] < S_ - .05 else []) + [(S_, c.sill)]
        if c.b.get('tailcut'): bot = [(p if p[1] > c.sill else p) for p in bot]
        seam = c.b.get('beltgap'); mid = []; up_end = soft or S_
        def semi(rw): x, z0, z1, r = rw; k = rpoly([(S_ - x, z1, r), (S_ - x, z0, r), (S_ + x, z0, r), (S_ + x, z1, r)], 8); L = sorted([tuple(p) for p in k if p[0] <= S_ - 1e-4], key=lambda p: math.atan2(S_ - p[0] + 1e-9, -(p[1] - (z0 + z1) / 2))); return [(S_, z0)] + L + [(S_, z1)]
        if c.open or soft: poly = bot + ([(s, c.belt) for s in np.linspace(S_, soft, 60)] if soft else []) + [(s, float(zt(s))) for s in np.linspace(soft or S_, 0, 90 if not soft else 40)]
        else: mid = semi(rw) if rw and g is c else []; poly = bot + mid + ([(s, float(zt(s))) for s in np.linspace(S_, 0, 90)] if g is c else [(s, float(zt(s))) for s in np.linspace(S_, b['split'], 70)] + [(s, float(g.ztop(s))) for s in np.linspace(b['split'], 0, 30)])
        doors = [(d, c.doorline(d)) for d in D]; wins = [c.window(w['s0'], w['s1'], w) for w in b.get('windows', [])]; beads = b.get('press'); H = (lambda u, v: sum(f(u, v) for f in beads)) if beads else None
        if c.open: # doors reach the open edge, so the shell is made of pieces
            cuts = [x for d, _ in doors for x in (d['s0'] - gap, d['s1'] + gap)]; ps = []; tf = lambda a, e: [(s, float(zt(s))) for s in np.linspace(a, e, max(4, int(abs(a - e) / .03)))]
            for i, (d, _) in enumerate(doors):
                a = 0 if i == 0 else doors[i - 1][0]['s1'] + gap; e = d['s0'] - gap; lo = d.get('z0', c.sill + .02) - gap
                if e - a > .01: ps.append([(a, c.sill), (e, c.sill)] + tf(e, a))
                ps.append([(e, c.sill), (d['s1'] + gap, c.sill), (d['s1'] + gap, lo), (e, lo)])
            a = doors[-1][0]['s1'] + gap; ps.append([(a, c.sill)] + [p for p in bot if p[0] > a] + tf(S_, a))
        else: ps = [poly]
        hol = [offset(q, gap) for _, q in doors] + wins if not c.open else []
        for p in ps: m.panel(c.P, p, hol, stp, 'paint', edge=ed, flange=.030, fst='paint_in', thick=.0014, tst='paint_in', height=H)
        c.linings = []
        inn = [offset(h, .010) for h in hol]; cz = c.belt + .0; upper = 'liner' if not c.open else sp['trimst']
        if not c.open:
            line = [(.0, c.sill + .03)] + [(s, z) for s, z in bot[1:-1] if z > c.sill + .03] + [(S_, c.sill + .03)] + ([(S_, c.belt)] + [(s, c.belt) for s in np.linspace(S_, soft, 30)][1:] if soft else mid) + ([(s, float(zt(s)) - .004) for s in np.linspace(up_end, 0, 50)] if g is c else [(s, float(zt(s)) - .004) for s in np.linspace(S_, b['split'], 40)] + [(s, float(g.ztop(s)) - .004) for s in np.linspace(b['split'], 0, 20)]); m.panel(c.P, line, inn, .05, upper, edge=.04, inward=True, back=-.040)
        else:
            for p in ps:
                if np.ptp(A(p)[:, 1]) > .2: m.panel(c.P, p, [], .05, upper, edge=.04, inward=True, back=-.040)
        for w in wins: c.pane(None, w); c.garnish(w)
        if rw and not soft: g.rearpane(rw)
        if g is not c: g.greenhouse(c)
        # jambs: the frame that is seen when a door opens
        for d, q in doors:
            P, N = m.eval(c.P, offset(q, -.012)); m.tube(np.vstack([P - N * .036, (P - N * .036)[:1]]), .006, 'rubber', k=6, closed=True)
        for i, (d, q) in enumerate(doors): c.door(d, q, i)
        m.at('body')
        if soft: # canvas rear quarters
            so = [(soft, c.belt + .004)] + [(s, c.belt + .004) for s in np.linspace(soft, S_, 50)[1:]] + (semi(rw) if rw else []) + [(s, float(zt(s))) for s in np.linspace(S_, soft, 50)]; wr_ = lambda u, v: .0025 * noise1(u * 5 + v * 3, 4) + .004 * noise1(u * 2.2 - v * 6, 5) - .003; m.panel(c.P, so, [], .022, 'canvas', edge=.02, thick=.003, tst='canvasin', height=wr_); 
            if rw: c.rearpane(rw); m.bead(c.P, semi((rw[0] + .010, rw[1] - .010, rw[2] + .010, rw[3] + .008)), [(-.011, .0005), (-.009, .003), (.009, .003), (.011, .0005)], 'canvas')
            t = [(s, c.belt + .010) for s in np.linspace(soft, S_, 80)]; m.bead(c.P, t, [(-.010, 0), (-.008, .006), (-.003, .0075), (.003, .0075), (.008, .006), (.010, 0)], 'canvas')
            for s in np.linspace(soft + .03, S_ - .02, 16): q, N = c.nrm(s, c.belt + .010); m.lathe([(.0055, 0), (.004, .0025), (0, .0035)], q + N * .0072, aim(N), sp['bright'], k=10, key='tack')
        c.beads(gap)
        if not c.open: g.roof(); g.front()
        if b.get('deck'): c.deck()
        # inner wheel housings
        if arc: W = np.linspace(0, PI, 40); m.grid(np.stack([np.stack([np.full(40, x), c.yr - np.cos(W) * (ra + .002), c.wr + np.sin(W) * (ra + .002)], 1) for x in np.linspace(.42, .60, 5)], 1), 'chassis', out=(.5, c.yr, c.wr), inward=True, thick=.0015); r_ = np.linspace(0, ra, 6); m.grid(np.stack([np.stack([np.full(40, .42), c.yr - np.cos(W) * r, c.wr + np.sin(W) * r], 1) for r in r_], 1), 'chassis', N=np.tile(X_, (40, 6, 1)))
        m.sym = False; ye = float(c.yrear(c.sill)); x = float(c.w(c.yc)) * float(c.prof(c.sill)); ysf = np.linspace(c.hr + .02, ye - .03, 60); X = np.array([min(float(c.side(y, c.sill)[0]) if y < c.y0 else float(c.bx(y, c.sill)), 9) - .02 for y in ysf]); X = np.where(np.abs(ysf - c.yr) < ra, np.minimum(X, .45), X); m.grid(np.stack([np.stack([X * k, ysf, X * 0 + c.sill + .004 + b.get('kick', .0) * sstep(c.yr - .45, c.yr - .2, ysf)], 1) for k in np.linspace(-1, 1, 11)], 1), 'floor', out=(0, 0, 0), thick=.003, back='chassis'); m.sym = True
    def beads(c, gap):
        """Raised belt mouldings, cut at the doors, and pinstripes."""
        m, b = c.m, c.b; m.sym = True; D = [(d['s0'] - gap, d['s1'] + gap, ['door_fl', 'door_rl'][i]) for i, d in enumerate(b['doors'])]; F = [(-1, 0), (-.8, .75), (-.45, 1), (.45, 1), (.8, .75), (1, 0)]
        def on(z, hw, ht, st, a0, a1, off=0):
            zz = z if callable(z) else (lambda s: np.zeros(np.shape(s)) + z); run = []; a = a0
            for q0, q1, nd in D:
                if q0 > a and q0 < a1: run.append((a, q0, 'body'))
                if q1 > a0 and q0 < a1: run.append((max(a0, q0 + gap * 2), min(a1, q1 - gap * 2), nd)); a = q1
            run.append((a, a1, 'body'))
            for a, e, nd in run:
                if e - a > .01: m.at(nd); t = np.linspace(a, e, max(3, int((e - a) / .025) + 1)); m.bead(c.P, np.stack([t, zz(t)], 1), [(x * hw, off + y * ht) for x, y in F], st)
            m.at('body')
        for z, hw, ht, st, a0, a1, off in b.get('beads', []): on(z, hw, ht, st, 0 if a0 is None else a0, c.S if a1 is None else a1, off)
        for z, hw, ht, st, off in b.get('hoodbeads', []): # the same line carried along hood and cowl
            for a, e, nd in ((c.hr + .002, c.y0, 'body'), (c.hf + .01, c.hr - .005, 'hood_l')): m.at(nd); t = np.linspace(a, e, 40); zz = z(t) if callable(z) else t * 0 + z; m.bead(c.side, np.stack([t, zz], 1), [(x * hw, off + y * ht) for x, y in F], st, out=(0, 0, .8))
        m.at('body')
    def garnish(c, w, node=None): c.m.bead(c.P, offset(w, .004), [(-.004, -.012), (-.003, .0005), (.0, .002), (.003, .0005), (.004, -.002)], c.sp.get('reveal', 'paint'), closed=True)
    def pane(c, node, w, parent=None, back=.017):
        m = c.m; nd0 = m.node; q0, _ = c.nrm(*w.mean(0))
        if node: m.at(node, q0, parent)
        m.panel(c.P, offset(w, .010), [], .12, 'glass', edge=.05, back=back, thick=.005, r=.001); m.at(nd0); P, N = m.eval(c.P, offset(w, .003)); 
        for d in (.012, .027): m.tube(np.vstack([P - N * d, (P - N * d)[:1]]), .0032, 'rubber', k=6, closed=True)
    def rearpane(c, rw):
        m = c.m; x, z0, z1, r = rw; w = rpoly([(-x, z0, r), (x, z0, r), (x, z1, r), (-x, z1, r)], 8); f = lambda u, v: c.P(c.S - np.abs(u), v) * np.stack([np.where(u < 0, -1, 1), u * 0 + 1, u * 0 + 1], -1); m.sym = False; o = (0, 0, z0); m.at('glass_rear', f(A(0.), A((z0 + z1) / 2))); m.panel(f, offset(w, .008), [], .08, 'glass', edge=.03, back=.012, thick=.005, r=.001, out=(0, 0, 1)); m.at('body'); st = c.sp.get('reveal', 'paint') if not c.b.get('soft') else c.sp['bright']; m.bead(f, w, [(-.006, -.012), (-.005, .001), (0, .004), (.005, .001), (.006, -.006)], st, closed=True, out=(0, 0, 1)); m.sym = True
    def door(c, d, q, i):
        m, sp, b = c.m, c.sp, c.b; nd = ['door_fl', 'door_rl'][i]; hs, ls = (d['s1'], d['s0']) if d.get('suicide') else (d['s0'], d['s1']); sg = 1 if hs == d['s0'] else -1; hy = d.get('hx', .006); piv = c.P(hs, c.belt - .3) + A([hy, 0, 0]); m.at(nd, piv); H = (lambda u, v: sum(f(u, v) for f in b['press'])) if b.get('press') else None
        w = c.window(d['s0'], d['s1'], d['win']) if d.get('win') and not c.open else None; hol = [w] if w is not None else []; m.panel(c.P, q, hol, .028, 'paint_door' if sp.get('doorsign') and i == 0 else 'paint', edge=.020, flange=.034, fst='paint_in', thick=.0014, tst='paint_in', height=H)
        ts = sp['trimst']; q2 = offset(q, -.010); m.panel(c.P, q2, [offset(x, .012) for x in hol], .04, 'paint_in', edge=.03, inward=True, back=-.036); zlo = q[:, 1].min(); ca = [p for p in offset(q, -.026)]; ztc = c.belt - .012 if not c.open else c.belt - .02
        card = A([(s, min(z, ztc)) for s, z in ca]); keep = [0]
        for k in range(1, len(card)):
            if np.linalg.norm(card[k] - card[keep[-1]]) > .004: keep.append(k)
        card = card[keep]; pad = lambda u, v: .006 * sstep(0, .02, np.clip(np.minimum.reduce([u - card[:, 0].min(), card[:, 0].max() - u, v - card[:, 1].min(), card[:, 1].max() - v]), 0, 1)) - .003 * np.exp(-((v - (c.belt - .22)) / .003) ** 2) - .003 * np.exp(-((v - (c.sill + .16)) / .003) ** 2); m.panel(c.P, card, [], .018, ts, edge=.02, inward=True, back=-.040, thick=.004, height=pad)
        if w is not None: m.bead(c.P, offset(w, .012), [(-.016, .0), (-.013, .009), (-.002, .012), (.010, .008), (.014, 0)], 'garnish', closed=True, inward=True) if False else None; P, N = m.eval(c.P, offset(w, .010)); m.sweep(np.vstack([P - N * .040, P[:1] - N[:1] * .040]), rpoly([(-.018, -.005, .004), (.018, -.005, .004), (.018, .007, .006), (-.018, .007, .006)], 3), 'garnish', up=np.vstack([-N, -N[:1]]), closed=True); c.pane('glass_l' if i == 0 else 'glass_l2_l', w, nd); m.at(nd)
        elif w is None and c.open: P, N = m.eval(c.P, [(s, float(c.ztop(s)) - .001) for s in np.linspace(d['s0'] + .006, d['s1'] - .006, 24)]); m.tube(P - N * .018, .022, ts, k=16)
        # outside handle
        hz = d.get('hz', c.belt - .09); q_, N = c.nrm(ls + sg * -.055, hz); st = sp['bright']; m.lathe([(.021, 0), (.021, .002), (.017, .006), (.010, .008), (.0085, .030)], q_, aim(N), st, k=28); dr = A([0, -sg, 0.]); t = np.linspace(0, 1, 16); m.tube(q_ + N * (.034 + .010 * np.sin(t * PI))[:, None] + dr * (-.012 + .105 * t)[:, None] + A([0, 0, -.010]) * (t ** 2)[:, None], .0085, st, k=14, scale=np.interp(t, [0, .06, .5, .9, 1], [.55, 1., .9, .75, .4]))
        # inside handle, winder
        mid = (d['s0'] + d['s1']) / 2
        for s, z, L, a in ((ls - sg * .10, c.belt - .12, .075, 0.2),) + (((mid, c.belt - .20, .095, -1.9),) if not c.open else ()):
            q_, N = c.nrm(s, z); o = q_ - N * .046; m.lathe([(.022, 0), (.021, .004), (.010, .008), (.009, .026)], o, aim(-N), st, k=24); e = o - N * .028 + A([0, -sg * math.cos(a) * L, math.sin(a) * L]); m.tube([o - N * .026, lerp(o - N * .026, e, .5) - N * .006, e], .006, st, k=10, n=10, scale=np.linspace(1.2, .8, 10))
            if a < 0: m.lathe([(.006, 0), (.011, .006), (.012, .018), (.008, .027), (0, .029)], e, aim(-N), 'knob', k=20)
        # hinges: one leaf on the door, one on the pillar
        for z in d.get('hinges', (c.sill + .14, c.belt - .05) if not c.open else (c.sill + .14, c.belt - .08)):
            q_, N = c.nrm(hs, z); o = q_ + N * hy; k = m.key; m.at(nd); m.lathe([(0, -.036), (.005, -.036), (.0085, -.032), (.0085, -.012), None, (.0085, -.012), (0, -.012)], o, None, 'paint', k=16); m.lathe([(0, .012), (.0085, .012), None, (.0085, .012), (.0085, .032), (.005, .036), (0, .036)], o, None, 'paint', k=16); m.box(q_ + A([0, sg * .024, 0]) + N * .003, (.006, .040, .048), 'paint', b=.002); m.at('body'); m.lathe([(0, -.0115), (.0085, -.0115), None, (.0085, -.0115), (.0085, .0115), None, (.0085, .0115), (0, .0115)], o, None, 'paint', k=16); m.box(q_ + A([0, -sg * .022, 0]) + N * .003, (.006, .036, .040), 'paint', b=.002)
        q_, N = c.nrm(ls, c.belt - .13); m.at(nd); m.box(q_ - N * .020 + A([0, -sg * .002, 0]), (.022, .016, .03), 'steel', b=.003); m.at('body')
    # ---- roof ----
    def ring(c, r):
        r = A(r, float); X0 = float(c.P(0, c.ztf)[0]); e = c.P(np.maximum(r, 0), c.ztop(np.maximum(r, 0))); u = np.clip(1 + r / X0, 0, 1); f = c.P(0, c.ztf); fr = np.stack([X0 * u, f[1] - c.b.get('fbow', .04) * (1 - u * u), c.ztf + c.b.get('fcrown', .015) * (1 - u * u)], -1); return np.where((r < 0)[..., None], fr, e)
    def dome(c, r, t, lift=0.):
        r, t = np.broadcast_arrays(A(r, float), np.clip(A(t, float), 0, 1)); E = c.ring(r); cr = curve(c.b['crown']); ya, yb = c.b['spine']; cy = np.clip(E[..., 1], ya, yb) * .7 + (ya + (yb - ya) * sstep(-.1, 1.1, (E[..., 1] - ya) / (yb - ya))) * .3; cz = cr(cy); nn = c.b.get('nroof', 2.4); g = (1 - (1 - t) ** nn) ** (1 / nn); w = 0
        if c.b.get('bows'): yy = E[..., 1] * (1 - t) + cy * t; k = c.b['bows']; d = np.min(np.abs(yy[..., None] - A(k)), -1); w = -.010 * sstep(0, .17, d) * sstep(.02, .35, t) + .0035 * noise1(yy * 9 + E[..., 0] * 4 * (1 - t), 8) * sstep(.05, .3, t) - .004 * np.exp(-((E[..., 0] * (1 - t) - .30) / .004) ** 2) * 0
        return np.stack([E[..., 0] * (1 - t), E[..., 1] * (1 - t) + cy * t, E[..., 2] + (cz - E[..., 2]) * g + w - lift], -1)
    def roof(c):
        m, b, sp = c.m, c.b, c.sp; X0 = float(c.P(0, c.ztf)[0]); soft = b.get('soft'); ti = b.get('insert'); r = np.concatenate([np.linspace(-X0, -.05, 20), np.linspace(-.03, .06, 8), np.linspace(.08, c.S, 110)]); ts = np.sin(np.linspace(0, 1, 34) * PI / 2) ** 0 * np.linspace(0, 1, 34) ** 1.6; m.sym = True; m.at('body')
        def lay(ts, st, L=0, **k): U, V = np.meshgrid(r, ts, indexing='ij'); e = 2e-3; f = lambda a, t: c.dome(a, t, L); N = np.cross(f(U + e, V) - f(U - e, V), f(U, V + e) - f(U, V - e)); N = N * np.sign(np.sum(N * (f(U, V) - A([0, .4, .5])), 2, keepdims=True) + 1e-12); N[:, -1] = N[:, -2]; N[:, 0] = N[:, 1]; m.grid(f(U, V), st, N=unit(N), uv=np.stack([U, V * .65], 2), **k)
        if soft:
            lay(ts, 'canvas', thick=.003, back='canvasin')
            for tt in b.get('seams', (.45,)): m.bead(lambda u, v: c.dome(u, v), [(a, tt) for a in r[2:-1]], [(-.011, .0002), (-.010, .0022), (.010, .0022), (.011, .0002)], 'canvas')
        elif ti: k = int(np.searchsorted(ts, ti)); lay(np.concatenate([ts[:k], [ti]]), 'paint', thick=.0014, back='paint_in'); lay(np.concatenate([[ti], ts[k:]]), 'paint_white' if 'whitetop' in sp.get('extras', ()) else 'topcloth', -.0015); m.bead(lambda u, v: c.dome(u, v), [(a, ti) for a in r], [(-.009, 0), (-.006, .005), (0, .0065), (.006, .005), (.009, 0)], b.get('insertbead', 'paint'))
        else: lay(ts, 'paint', thick=.0014, back='paint_in')
        # headliner with hidden bows
        U, V = np.meshgrid(np.linspace(-X0, c.S, 60), np.linspace(.0, 1, 24), indexing='ij'); P = c.dome(U, V, .030); P[..., 2] -= .006 * (.5 - .5 * np.cos(P[..., 1] / .30 * 2 * PI)) * sstep(0, .3, V); m.grid(P * A([.955, 1, 1]), 'liner' if not soft else 'canvasin', out=(0, .4, .5), inward=True)
        # drip rail
        t = np.linspace(.0, soft or c.S, 130); q = c.P(t, c.ztop(t)); N = m.eval(c.P, np.stack([t, c.ztop(t) - .01], 1))[1]; st = 'paint' if not soft else 'canvas'; m.sweep(q + N * .002, [(-.004, -.003), (.010, -.003), (.014, .004), (.012, .005), (.009, .001), (-.004, .002)] if not b.get('nodrip') else [(-.004, -.003), (.005, -.002), (.005, .002), (-.004, .003)], st if not soft else 'paint', up=(0, 0, 1))
    def F(c, u, z):
        """Windshield plane: u across, z up."""
        b = c.b; X0 = float(c.P(0, c.belt)[0]); t = u / X0; p = c.P(0 * z, np.minimum(z, c.ztf)); k = np.clip((z - c.belt) / (c.ztf - c.belt), 0, 1); return np.stack([t * p[..., 0], p[..., 1] - lerp(b.get('bow', .03), b.get('fbow', .04), k) * (1 - t * t), z], -1)
    def front(c):
        m, b, sp = c.m, c.b, c.sp; w = b['ws']; X0 = float(c.P(0, c.belt)[0]); zT = c.ztf; r = w.get('r', .03); z0, z1, x1 = w['z0'], w['z1'], w['x']; e = .022; m.sym = True; m.at('body'); hw = [tuple(p) for p in rpoly([(-.3, z0, 0), (x1, z0, r), (x1 - w.get('lean', 0), z1, r), (-.3, z1, 0)], 7) if p[0] > 0]; tp = c.top(np.full(40, c.y0), np.linspace(1, 0, 40)); zcow = lambda u: np.interp(u, tp[:, 0], tp[:, 2])
        out = [(0, z0)] + hw + [(0, z1)] + [(u, zT + b.get('fcrown', .015) * (1 - (u / X0) ** 2)) for u in np.linspace(0, X0 - e, 24)] + [(X0 - e, z) for z in np.linspace(zT, float(zcow(X0 - e)), 16)[1:]] + [(u, float(zcow(u)) - .002) for u in np.linspace(X0 - e, 0, 30)[1:]]
        m.panel(c.F, out, [], .025, 'paint', out=(0, 2, .9), edge=.02, flange=.035, fst='paint_in', thick=.0014, tst='paint_in'); z = np.linspace(float(c.zs(c.y0)) - .02, zT, 30); a, d, q = c.F(z * 0 + X0 - e, z), c.P(z * 0 + .004, z), c.P(z * 0, z); t = np.linspace(0, 1, 12)[None, :, None]; m.grid((1 - t) ** 2 * a[:, None] + 2 * t * (1 - t) * q[:, None] + t * t * d[:, None], 'paint', out=(0, 2, .9))
        # windshield frame and glass (hinged at the top on closed cars)
        m.sym = False; full = rpoly([(-x1, z0, r), (x1, z0, r), (x1 - w.get('lean', 0), z1, r), (-x1 + w.get('lean', 0), z1, r)], 7); fr = offset(full, -.003); P, N = m.eval(c.F, fr, (0, 2, .9)); m.at('glass_front', c.F(A(0.), A(z1))); m.panel(c.F, offset(full, -.012), [], .1, 'glass', out=(0, 2, .9), edge=.05, back=.004, thick=.006, r=.001); m.at('body'); m.sweep(np.vstack([P - N * .004, (P - N * .004)[:1]]), rpoly([(-.010, -.010, .003), (.010, -.010, .003), (.010, .008, .004), (-.010, .008, .004)], 4), w.get('frame', sp['bright']), up=np.vstack([N, N[:1]]), closed=True)
        if w.get('split'): zz = np.linspace(z0, z1, 12); m.sweep(c.F(zz * 0, zz), [(-.009, -.010), (.009, -.010), (.009, .006), (-.009, .006)], w.get('frame', sp['bright']), up=(0, -1, 0))
        m.sym = True; m.panel(c.F, out, [], .05, 'garnish', out=(0, 2, .9), inward=True, back=-.040, edge=.03); m.sym = False
        for x in w.get('wipers', (.26,)): # vacuum wiper
            p = c.F(A(x), A(z1 + .016)) + A([0, -.004, 0]); m.lathe([(.015, 0), (.015, .012), (.009, .018), (.006, .028), (0, .029)], p, FRONT, sp['bright'], k=24); d = A([-.10, -c.rake * .0 - .004, -.19]); q = p + A([0, -.022, 0]); m.tube([q, q + d * .5 + A([0, -.006, 0]), q + d], .0025, sp['bright'], k=8, n=8); t = math.atan2(.10, .19); m.box(q + d * .98 + A([0, .010, 0]), (.007, .012, .19), 'rubber', M=rot(-c.rake * .9, t), b=.002); m.box(q + d * .98 + A([0, .002, 0]), (.004, .010, .195), sp['bright'], M=rot(-c.rake * .9, t), b=.001)
        p = c.F(A(0.), A(z1)) + A([0, .075, -.01]); m.cushion(p, (.19, .014, .055), .006, 'enamel', puff=0, res=.03, top=1); m.quad([p + A([sx * .088, .0085, sz * .021]) for sx, sz in ((-1, -1), (1, -1), (1, 1), (-1, 1))], sp['bright'], out=(0, 1, 0)); m.tube([p, p + A([0, -.03, .02]), p + A([0, -.04, .05])], .004, sp['bright'], k=8, n=8); m.sym = True
    # ---- fenders and boards ----
    def fender(c, which):
        m, sp = c.m, c.sp; f = sp['fender_' + which]; ax = c.yf if which == 'f' else c.yr; nt = f.get('nt', 110); C = spline(A(f['spine']) + A([ax, 0]), nt); t = np.linspace(0, 1, nt); T = unit(np.gradient(C, axis=0)); N = np.stack([-T[:, 1], T[:, 0]], 1); fn = lambda k, d: curve(f[k])(t) if isinstance(f.get(k, d), list) else np.full(nt, float(f.get(k, d)))
        xo, xi, Do, Di, bc = fn('xo', .85), fn('xi', .47), fn('do', .09), fn('di', .05), fn('bc', .42); m1, m2 = f.get('po', 2.2), f.get('pi', 2.); nd = f'fender_{which}l'; m.sym = True; m.at(nd, (.62, ax, .8))
        if f.get('hug'): q = C - N * Di[:, None]; xi = np.maximum(c.bx(q[:, 0], np.clip(q[:, 1], c.sill, c.belt)) - .010, f.get('ximin', .40))
        for (e, dx, dz), tt in zip(f.get('tips', ((0, 0, 0), (0, 0, 0))), (t, 1 - t)):
            if e: k = np.clip(tt / e, 0, 1); q = 1 - np.sqrt(1 - (1 - k) ** 2); xo = xo - q * dx; Do = Do * (1 - q * dz)
        bb = np.concatenate([np.linspace(0, 1, 13), 1 + np.linspace(0, 1, 26)[1:]]); G = np.zeros((nt, len(bb), 3)); xc = lerp(xi, xo, bc)
        for j, b in enumerate(bb):
            if b <= 1: th = (1 - b) * PI / 2; x = xc - (xc - xi) * math.sin(th) ** (2 / m2); d = Di * (1 - max(math.cos(th), 0) ** (2 / m2))
            else: th = (b - 1) * PI / 2; x = xc + (xo - xc) * math.sin(th) ** (2 / m1); d = Do * (1 - max(math.cos(th), 0) ** (2 / m1))
            q = C - N * d[:, None]; G[:, j] = np.stack([x, q[:, 0], q[:, 1]], 1)
        if f.get('ridge'): G[..., 2] += f['ridge'] * np.exp(-((bb[None, :] - 1.0) / .10) ** 2)
        c.fend = getattr(c, 'fend', {}); c.fend[which] = G; st = sp['fst']; L = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(C, axis=0), axis=1))]); V = np.concatenate([[0], np.cumsum(np.linalg.norm(np.diff(G, axis=1), axis=2).max(0))]); m.grid(G, st, out=(float(xc.mean()), ax, c.wr), uv=np.stack(np.meshgrid(L, V, indexing='ij'), 2), thick=.0016, back='chassis')
        m.tube(G[:, -1] - A([.0055, 0, 0]), .0058, st, k=12) # wired edge
        if f.get('stripe'): m.bead(lambda u, v: np.stack([np.interp(u, L, G[:, k, 0]) for k in ()], -1), [], [], 'accent') if 0 else m.tube(G[2:-2, f['stripe']] + A([0, 0, .0004]), .0016, 'accent', k=6, caps=False)
        for k in np.linspace(.12, .9, 7): i = int(k * (nt - 1)); m.bolt(G[i, 1] + A([.0, 0, .002]), (0, 0, 1), r=.006, st=st)
        # valance down to the frame
        if which == 'f':
            y = G[:, 0, 1]; hy = np.linspace(c.hf, c.hr, 12); hq = c.side(hy, c.zb - .004); fr = [(q[0], q[1] + .02, q[2]) for q in sorted((tuple(q) for q in (sp.get('horn') or [(sp['frame'][0][0] - .01, sp['frame'][0][1], sp['frame'][0][2] + .045), (sp['frame'][1][0] - .02, sp['frame'][1][1], sp['frame'][1][2] + .055)])), key=lambda q: q[1]) if q[1] < c.hf - .12]; pts = fr + [(q[0] - .010, q[1], q[2]) for q in hq] + [(float(c.side(c.y0 - .02, c.sill)[0]) - .01, c.y0 - .02, c.sp['hood'].get('cowlz', c.sill) - .004)]; vx, vz = curve([(q[1], q[0]) for q in pts]), curve([(q[1], q[2]) for q in pts])
            lo = np.stack([np.minimum(vx(y), G[:, 0, 0] - .02), y, vz(y)], 1); ye = float(y.max()); t_ = sstep(ye - .34, ye - .02, y); lo[:, 2] = lerp(lo[:, 2], np.minimum(lo[:, 2], G[:, 0, 2] + .012), t_); k = np.nonzero((y > fr[0][1]) & (y < c.y0 - .02))[0]; a, b = G[k, 0], lo[k]; s = np.linspace(0, 1, 18)[None, :, None]; Q = a[:, None] * (1 - s) + b[:, None] * s; L_ = np.linalg.norm(a - b, axis=1)[:, None]; Q[..., 2] -= np.sin(s[..., 0] * PI) * .16 * L_ * (1 - t_[k][:, None]); Q[..., 0] -= np.sin(s[..., 0] * PI) * .06 * L_; m.grid(Q, st, out=(-60, c.yf, -40), thick=.0015, back='chassis')
            m.sym = False; f0 = fr[0]; zl = sp['grille']['low'][0][1]; yg = float(c.gy(0, zl)) + .02; X = np.linspace(-1, 1, 30); t = np.linspace(0, 1, 16); U, V = np.meshgrid(X, t, indexing='ij'); m.at('body'); m.grid(np.stack([U * lerp(f0[0] + .005, min(fr[-1][0], f0[0]) + .0, V), lerp(f0[1] - .01, yg, V), lerp(f0[2] - .02, zl + .006, V) + .030 * np.sin(V * PI) * (1 - U ** 4) - .05 * (1 - V) ** 6], 2), st, out=(0, 20, -60), thick=.0015, back='chassis'); m.sym = True
        m.at('body')
    def boards(c):
        m, sp = c.m, c.sp; b = sp['board']; y0, y1, z, x0, x1 = [b[k] for k in ('y0', 'y1', 'z', 'x0', 'x1')]; x0 = min(x0, float(c.side(y0 + .05, c.sill)[0]) - .02); m.sym = True; m.at('board_l', ((x0 + x1) / 2, (y0 + y1) / 2, z)); st = sp['fst']; n = 40; ys = np.linspace(y0, y1, n); taper = curve(b.get('taper', [(0, 0)])); bowz = lambda y: z + 0 * y
        P = [(x0, -.012), (x0, 0), (x0 + .02, .0), (x1 - .022, 0), (x1 - .012, -.002), (x1 - .004, -.008), (x1, -.018), (x1, -.046), (x1 - .004, -.050), (x1 - .02, -.050)]; Q = [spline(P[:3], 5), spline(P[3:], 30)]; pr = np.vstack([A(P[:3]), A([(x, 0) for x in np.linspace(x0 + .03, x1 - .03, 6)]), spline(P[3:], 28)]); G = np.stack([np.stack([pr[:, 0], np.full(len(pr), y), z + pr[:, 1]], 1) for y in ys]); m.grid(G, st, out=(x0 + .1, 0, z - .3), thick=.002, back='chassis')
        if b.get('mat', 1): # ribbed rubber
            w0, w1 = x0 + .018, x1 - .022; k = int((w1 - w0) / .0105); pr = []; q = (w1 - w0) / k
            for i in range(k): a = w0 + i * q; pr += [(a, .002), (a + q * .22, .002), (a + q * .32, .0062), (a + q * .68, .0062), (a + q * .78, .002)]
            pr = A([(w0 - .003, 0)] + pr + [(w1, .002), (w1 + .003, 0)]); m.grid(np.stack([np.stack([pr[:, 0], np.full(len(pr), y), z + .0005 + pr[:, 1]], 1) for y in np.linspace(y0 + .015, y1 - .015, 24)]), 'rubber', out=(x0, 0, z - 3))
            if b.get('trim'):
                for x in (x1 - .017,): m.sweep([(x, y, z + .003) for y in np.linspace(y0 + .01, y1 - .01, 12)], [(-.007, -.002), (-.006, .003), (0, .005), (.006, .003), (.007, -.002)], sp['bright'], up=(0, 0, 1), caps=True)
        for y in np.linspace(y0 + .2, y1 - .25, 3): m.channel([(.40, y, z - .07), (x0 + .03, y, z - .045), (x1 - .04, y, z - .032)], .05, .022, 'chassis'); m.bolt((x0 + .07, y, z + .004), r=.006, st='steel')
        m.at('body')
    # ---- coupes and open cars ----
    def greenhouse(g, tub):
        """Rear wall of a coupe cab standing on the tub."""
        m, b = g.m, g.b; rw = b['rearwin']; x, z0, z1, r = rw; S_ = g.S; k = rpoly([(S_ - x, z1, r), (S_ - x, z0, r), (S_ + x, z0, r), (S_ + x, z1, r)], 8); L = sorted([tuple(p) for p in k if p[0] <= S_ - 1e-4], key=lambda p: math.atan2(S_ - p[0] + 1e-9, -(p[1] - (z0 + z1) / 2))); s0 = b['split']; lo = lambda s: float(np.interp(s, [s0, s0 + .25, S_], [float(tub.ztop(s0)), b['deckz'] + .0, b['deckz'] + .02])) - .03
        m.sym = True; m.at('body'); P = [(s, lo(s)) for s in np.linspace(s0, S_, 40)] + [(S_, z0)] + L + [(S_, z1)] + [(s, float(g.ztop(s))) for s in np.linspace(S_, s0, 50)]; m.panel(g.P, P, [], .028, 'paint', edge=.02, thick=.0014, tst='paint_in', flange=.006); m.panel(g.P, P, [], .05, 'liner', edge=.04, inward=True, back=-.035)
    def deckz(c, x, y):
        """Rear deck height over plan position: rises from the tub edge to the crown line."""
        d = c.b['deck']; cr = curve(d['crown']); x, y = np.broadcast_arrays(A(x, float), A(y, float)); sh = x.shape; q = np.stack([np.abs(x).ravel(), y.ravel()], 1)
        if not hasattr(c, '_ring'): s = np.linspace(d['s'], c.S, 160); E = c.P(s, c.ztop(s)); c._ring = E
        E = c._ring; k = np.argsort(E[:, 1]); Z = np.interp(q[:, 1], E[k, 1], E[k, 2]); a, b = E[:-1, :2], E[1:, :2]; ab = b - a; dm = np.full(len(q), 9.)
        for u, w in zip(a, ab): t = np.clip(((q - u) @ w) / max(w @ w, 1e-12), 0, 1); dm = np.minimum(dm, np.linalg.norm(q - u - t[:, None] * w, axis=1))
        t = np.clip(dm / d.get('D', .40), 0, 1); return (Z + (cr(q[:, 1]) - Z) * (1 - (1 - t) ** d.get('n', 2.6))).reshape(sh)
    def deck(c):
        m, b, d = c.m, c.b, c.b['deck']; f = lambda x, y: np.stack([x, y, c.deckz(x, y)], -1); s = np.linspace(d['s'], c.S, 70); E = c.P(s, c.ztop(s)); r = [(max(x - .0005, 0), y) for x, y, _ in E]; y0 = E[0, 1]; L = d['lid']; y1, y2, w1, w2 = L; lid = rpoly([(-w1, y1, .05), (w1, y1, .05), (w2, y2, .09), (-w2, y2, .09)], 8); out = [(x, y) for x, y in r] + [(-x, y) for x, y in r[::-1][1:]]; o = (0, (y0 + y2) / 2, .2); m.sym = False; m.at('body')
        m.panel(f, out, [offset(lid, .003)], .016, 'paint', out=o, edge=.013, thick=.0014, tst='paint_in', flange=.012); rum = d.get('rumble'); hy = y2 if rum else y1; m.at('trunk', f(A(0.), A(hy)) + A([0, 0, -.01])); m.panel(f, lid, [], .02, 'paint', out=o, edge=.015, flange=.022, thick=.0014, tst='paint_in'); st = c.sp['bright']; hh = y1 + .10 if rum else y2 - .11; p = f(A(0.), A(hh)); m.lathe([(.020, 0), (.020, .003), (.010, .008), (.008, .022)], p, None, st, k=28); m.tube([p + A([-.045, 0, .024]), p + A([0, 0, .030]), p + A([.045, 0, .024])], .007, st, k=12, n=12, scale=np.interp(np.linspace(0, 1, 12), [0, .2, .8, 1], [.6, 1, 1, .6]))
        for x in (-w1 * .7, w1 * .7): q = f(A(x), A(hy)); m.lathe([(0, -.03), (.008, -.03), (.008, .03), (0, .03)], q + A([0, .004 if rum else -.004, .004]), rot(0, PI / 2), 'paint', k=16)
        m.at('body'); m.sym = True; m.tube(E, .006, 'paint', k=10, caps=False); m.sym = False
        if rum: m.box((0, (y1 + y2) / 2, .50), (.9, y2 - y1 + .1, .02), 'floor'); m.cushion((0, y2 - .16, .62), (.86, .36, .13), .04, c.sp['trimst'], pleats=6)
        if c.open: P = np.stack([np.linspace(-1, 1, 60) * r[0][0], np.full(60, y0), c.deckz(np.linspace(-1, 1, 60) * r[0][0], y0)], 1); m.tube(P - A([0, .004, .012]), .018, c.sp['trimst'], k=16)
        m.sym = True
    def windscreen(c):
        """Folding windshield of open cars, one or two panes."""
        m, w = c.m, c.sp['screen']; y, x, z0, z1, rk = w['y'], w['x'], w['z0'], w['z1'], w.get('rake', .12); st = w.get('st', c.sp['bright']); f = lambda u, z: np.stack([u, y + rk * (A(z) - z0) + 0 * A(u), z + 0 * A(u)], -1); m.sym = False; cuts = [z0, w['mid'], z1] if w.get('mid') else [z0, z1]
        for k, (a, b) in enumerate(zip(cuts, cuts[1:])): q = rpoly([(-x, a + .004, .012), (x, a + .004, .012), (x, b - .004, .012), (-x, b - .004, .012)], 5); m.at('glass_front' if k == 0 else 'glass_front2', f(A(0.), A(b if k else a))); m.panel(f, q, [], .3, 'glass', out=(0, 9, 1), edge=.1, thick=.005, r=.001); m.at('body'); P, N = m.eval(f, q, (0, 9, 1)); m.sweep(np.vstack([P, P[:1]]), circ_(.0085), st, up=np.vstack([N, N[:1]]), closed=True)
        m.sym = True; p, N = c.nrm(c.y0 - .02 if False else y - .03, c.belt - .10, c.side); e = [p + N * .008, A(f(A(x + .020), A(z0))) + A([0, 0, -.02]), f(A(x + .020), A(z0 + .05)), f(A(x + .020), A(z1 - .02))]; m.sweep(spline(e, 24), rpoly([(-.013, -.006, .004), (.013, -.006, .004), (.013, .006, .004), (-.013, .006, .004)], 3), st, up=(1, 0, 0), caps=True); m.lathe([(.022, -.014), (.024, -.008), (.024, .012), (.014, .018), (0, .02)], f(A(x + .024), A(cuts[1] if len(cuts) > 2 else z0 + .03)), LEFT, st, k=28); m.lathe([(.016, 0), (.016, .012), (0, .014)], f(A(x + .026), A(z1 - .03)), LEFT, st, k=20); m.sym = False
        p = f(A(.24), A(z1 - .005)); m.box(p + A([0, -.012, .0]), (.05, .03, .03), 'enamel', b=.006); m.box(p + A([-.05, -.016, -.09]), (.007, .010, .17), 'rubber', M=rot(0, .5), b=.002); q = f(A(-x - .05), A(z1 - .10)) + A([0, -.02, 0]); m.lathe([(0, -.012), (.045, -.010), (.050, -.002), (.050, .004), (.046, .006), (0, .006)], q, REAR, st, k=40); m.tube([q, f(A(-x - .02), A(z1 - .14))], .005, st, k=10)
    def top_up(c):
        """Raised folding top: canvas over bows, with side curtains rolled away."""
        m, t = c.m, c.sp['top']; ys, zs, xw = curve(t['z']), None, curve(t['x']); y0, y1 = t['y']; dr = t.get('drop', .10); yb, zb = t['back']; w = t.get('bow', []); Y = np.linspace(0, 1, 90); th = np.linspace(-1, 1, 61); m.sym = False; m.at('body')
        def f(u, v):
            u, v = np.broadcast_arrays(A(u, float), A(v, float)); y = lerp(y0, y1, u); a = v * PI / 2; n = 5.; X = xw(y); z = ys(y); d = np.min(np.abs(y[..., None] - A(w)), -1); sag = .012 * sstep(0, .22, d) * (1 - np.abs(v) ** 4); sx = np.sign(v) * np.abs(np.sin(a)) ** (2 / n); cz = np.abs(np.cos(a)) ** (2 / n); return np.stack([X * sx, y, z - dr + dr * cz - sag + .004 * noise1(y * 8 + v * 5, 6) * np.abs(v)], -1)
        U, V = np.meshgrid(Y, th, indexing='ij'); m.grid(f(U, V), t.get('st', 'canvas'), out=(0, 0, 1), thick=.003, back='canvasin', closed=(False, False)); 
        for v in (-1, 1): q = f(Y, Y * 0 + v); m.tube(q, .006, t.get('st', 'canvas'), k=8)
        # rear curtain with a small window
        e = f(A(1.), th); g = lambda u, v: None; q = np.stack([e[:, 0] * .97, np.full(61, yb), np.full(61, zb)], 1); k = np.linspace(0, 1, 30)[None, :, None]; B_ = e[:, None] * (1 - k) + q[:, None] * k; B_[..., 1] += .02 * np.sin(k[..., 0] * PI) * noise1(e[:, 0] * 12, 3)[:, None]; m.grid(B_, t.get('st', 'canvas'), out=(0, 0, 1.2), thick=.003, back='canvasin')
        zc = lerp(e[30, 2], zb, .38); yc_ = lerp(e[30, 1], yb, .38); rk = (e[30, 1] - yb) / (e[30, 2] - zb); h = lambda u, z: np.stack([u, yc_ + rk * (z - zc) + .012 + 0 * u, z], -1); wq = rpoly([(-.24, zc - .07, .04), (.24, zc - .07, .04), (.24, zc + .07, .04), (-.24, zc + .07, .04)], 6); m.panel(h, wq, [], .1, 'glass', out=(0, 0, 1.2), edge=.03, thick=.003); m.bead(h, wq, [(-.010, 0), (-.008, .003), (.008, .003), (.010, 0)], t.get('st', 'canvas'), closed=True, out=(0, 0, 1.2))
        # wooden bows and irons
        m.sym = True
        for y in w: X = float(xw(y)); z = float(ys(y)); m.tube([(X - .02, y, z - dr - .02), (X - .025, y, z - dr * .5), (X * .8, y, z - .025), (0, y, z - .012)], .013, 'wood', k=10, n=30); px = float(c.w(np.clip(t['pivot'][0], c.y0, c.yc))) + .012; y > t['pivot'][0] - .4 and m.tube([(X - .02, y, z - dr), (px, t['pivot'][0], t['pivot'][1])], .009, 'enamel', k=10)
        if t.get('strap'): m.tube([(float(xw(y0)) - .02, y0 + .02, float(ys(y0)) - dr * .6), (t['strap'][0], t['strap'][1], t['strap'][2])], .006, 'canvasblk', k=8)
        m.sym = False
    def top_down(c):
        """Folded canvas stack in its boot behind the seat."""
        m, t = c.m, c.sp['top']; y, z, w = t['stack']; m.sym = False; a = np.linspace(-1, 1, 80); 
        for i, (dy, dz, r) in enumerate(((0, 0, .050), (.075, -.015, .055), (.035, .055, .045), (.10, .050, .040))): X = a * w; p = np.stack([X * (1 - .02 * i), y + dy + .0 * a - .16 * np.abs(a) ** 6, z + dz - .05 * np.abs(a) ** 6 + .006 * noise1(a * 6, i)], 1); u = np.arange(20) / 20 * 2 * PI; pr = np.stack([np.cos(u) * r * 1.25, np.sin(u) * r * (.8 + .06 * np.sin(u * 5 + i))], 1); m.sweep(p, pr, 'canvas', up=(0, 0, 1), caps=True, scale=1 - .35 * np.abs(a) ** 8)
        for s in (-.45, .45): u = np.linspace(0, 2 * PI, 40); m.sweep(np.stack([u * 0 + s * w * 1.2, y + .05 + .125 * np.cos(u), z + .02 + .098 * np.sin(u)], 1), [(-.014, -.002), (.014, -.002), (.014, .002), (-.014, .002)], 'leather', up=(1, 0, 0), closed=True)
        m.sym = True; m.tube([(w * .98, y + .02, z), (w * .97, y - .20, z - .02), (w * .95, y - .30, z - .10)], .010, 'enamel', k=12, n=14); m.sym = False
def circ_(r, k=12): a = np.arange(k) / k * 2 * PI; return np.stack([np.cos(a), np.sin(a)], 1) * r
