"""The wardrobe: each function cuts one garment for the average man or woman and returns its pieces. Heights in metres on that body; B.k scales them.
Kinds: 0 main cloth, 1 second cloth, 2 buttons, 3 metal, 4 leather, 5 white cloth, 6 lining and shadow."""
from cloth import *
K = rig.names
def neckline(B, drop=0., scoop=0.):
    n = B.neck; k = B.k; return lambda P: (n[2] + (.018 - drop) * k) + .62 * (P[:, 1] - n[1] - .035 * k) - P[:, 2] - scoop * ss(.10, .0, np.abs(P[:, 0])) * (P[:, 1] < n[1])
def above_z(z): return lambda P: P[:, 2] - z
def below_z(z): return lambda P: z - P[:, 2]
def sleeve_to(B, t0): return lambda P: np.where(np.abs(P[:, 0]) > .19 * B.k, (t0 - arm(B, P)[0]) * .5, .1)
def armhole(B, t0=-.030, deep=.098):
    """a round hole: just inside the point of the shoulder, down to a little below the armpit; the side of the body stays"""
    def f(P): t, a, r, L = arm(B, P); u, v = (t0 - t) * L, r - deep * B.k; return np.where(np.abs(P[:, 0]) > .08 * B.k, np.maximum(u, v) + np.maximum(.03 - np.abs(u - v), 0) ** 2 / .12, .1)
    return f
def wool(L): return (.95, .45, L)
def slack(B, arms=1.03, body=1.02):
    ax = nrm(B.pl['hand_l'] - B.pl['upper_arm_l'])
    def f(M, d): t, a, r, L = arm(B, M); l = np.maximum(np.linalg.norm(d, axis=1), 1e-9); q = np.abs(np.where(M[:, 0] > 0, 1, -1) * d[:, 0] * ax[0] + d[:, 1] * ax[1] + d[:, 2] * ax[2]) / l; return np.where((np.abs(M[:, 0]) > .20 * B.k) & (t > .04) & (r < .10), 1 + (arms - 1) * q ** 2, 1 + (body - 1) * (np.abs(d[:, 2]) / l) ** 2)
    return f
def panel(sex, sleeve=.985, bottom=None, full=.016, arms=.013, drop=0., scoop=0., smooth=14, sleeveless=False, rows=0, step=.02, flare=None, fit=.0, pad=0.):
    """neck, two arms, body; ends in a ring at height `bottom`, from which a skirt of rows can hang"""
    B = ref(sex); k = B.k; z0 = B.hip if bottom is None else bottom
    def ease(P): t, a, r, L = arm(B, P); f = ss(.02, .22, t) * (np.abs(P[:, 0]) > .15 * k); w = ga((P[:, 2] - B.waist) / (.10 * k), 1); sh = B.pl['upper_arm_l']; pd = pad * ga(np.sqrt((np.abs(P[:, 0]) - sh[0] + .01) ** 2 + ((P[:, 2] - sh[2] - .05 * k) * 1.2) ** 2 + (P[:, 1] - sh[1]) ** 2) / (.055 * k), 1); nk = ss(B.neck[2] - .07 * k, B.neck[2] + .01 * k, P[:, 2]); return pd + mix(mix(full * (1 + (.6 - fit) * w), arms * (1 + .3 * ss(.3, .7, t) - .3 * ss(.86, 1, t)), f), .006, nk)
    G = shell(B, [neckline(B, drop, scoop), above_z(z0), armhole(B, -.080, .118) if sleeveless else sleeve_to(B, sleeve)], ease, smooth)
    if rows:
        l = min((q for q in loops(G.F) if G.P[q, 2].mean() < z0 + .03 and abs(G.P[q, 0].mean()) < .03), key=lambda q: G.P[q, 2].mean()); lo = G.uv.reshape(-1, 2).min(0); G.rows = skirt_rows(G, l, rows, step, flare or (lambda d: .10 * d), (lo[0], lo[1] - 2.))
    return B, G
def neck_ring(G, B):
    l = max(loops(G.F), key=lambda q: G.P[q, 2].mean()); q = G.P[l]; q = q[q[:, 2] > B.neck[2] - .16 * B.k] if len(q) else q; c = A(0, q[:, 1].mean(), 0); a = np.arctan2(q[:, 0], -(q[:, 1] - c[1])); o = np.argsort(a); a, q = a[o], q[o]; aa = np.r_[a - 2 * np.pi, a, a + 2 * np.pi]; qq = np.concatenate([q] * 3); return lambda f: np.stack([np.interp(f, aa, qq[:, i]) for i in range(3)], -1), c
def edge_w(G, mask, v=1.): w = np.zeros(len(G.P)); b = np.unique(bound(G.F, 0)); w[b[mask(G.P[b])]] = v; return w
def low(z): return lambda P: P[:, 2] < z
def is_cuff(B): return lambda P: (np.abs(P[:, 0]) > .24 * B.k) & (arm(B, P)[2] < .11) & (P[:, 2] > B.hip - .10)
def is_neck(B): return lambda P: (P[:, 2] > B.neck[2] - .14 * B.k) & (np.abs(P[:, 0]) < .15 * B.k)
# ---- parts
def _lie(B, G, mask, gap, soft=9):
    """draws an edge in until it lies `gap` off the body, and the cloth behind it softly with it"""
    P = G.P; b = np.unique(bound(G.F, 0)); b = b[mask(P[b])]; w = np.zeros(len(P)); w[b] = 1; L = lap(G.F, len(P))
    for _ in range(soft): q = L @ w; q[b] = 1; w = np.maximum(w, q)
    f, u, c, d = B.tree.near(P, .16); ok = f >= 0; n = np.zeros_like(P); n[ok] = nrm((B.N[B.tree.T[f[ok]]] * u[ok][..., None]).sum(1)); sd = ((P - c) * n).sum(1); mv = np.where(ok, np.minimum(gap - sd, 0), 0) * ss(0, 1, w); G.P = P + n * mv[:, None]
def _iron(B, G, z0, n=26, amount=.9):
    """presses pinched folds out of chest and back; edges and sleeves stay"""
    P = G.P; L = lap(G.F, len(P)); b = np.zeros(len(P)); b[np.unique(bound(G.F, 0))] = 1; q = b.copy()
    for _ in range(2): q = np.maximum(q, L @ q)
    t, a, r, La = arm(B, P); m = ss(z0 - .09, z0 + .07, P[:, 2]) * ss(B.neck[2] + .02, B.neck[2] - .05, P[:, 2]) * (1 - ss(-.02, .10, t) * (np.abs(P[:, 0]) > .17 * B.k)) * (1 - b); S = P.copy()
    for _ in range(n): S = S + (L @ S - S) * (.6 * m)[:, None]
    f, u, c, d = B.tree.near(S, .16); ok = f >= 0; nn = np.zeros_like(P); nn[ok] = nrm((B.N[B.tree.T[f[ok]]] * u[ok][..., None]).sum(1)); sd = ((S - c) * nn).sum(1); S = S + nn * np.where(ok, np.maximum(.017 - sd, 0), 0)[:, None]; G.P = mix(P, S, (amount * ss(0, .9, m))[:, None])
def _hang(B, G, z1, pressed):
    """trouser legs hang straight from the seat and break once over the shoe; pressed ones carry a crease front and back"""
    k = B.k; L = lap(G.F, len(G.P)); zz = G.P[:, 2]; S = G.P.copy(); m = ss(.05 * k, .10 * k, zz) * ss(B.crotch - .02 * k, B.crotch - .12 * k, zz) * (.6 if not pressed else 1) ; up = ss(z1 - .05, z1 - .12, zz) if pressed else 0 * zz
    for _ in range(46): S = S + (L @ S - S) * (.6 * np.maximum(m, up * ss(.05 * k, .10 * k, zz)))[:, None]
    G.P = mix(G.P, S, ((.94 if pressed else .86) * ss(.05 * k, .11 * k, zz))[:, None]); a, r = leg(B, G.P); zz = G.P[:, 2]; fr = np.clip(np.cos(a), 0, 1) ** 1.5; one = ss(.30 * k, .22 * k, zz)
    G.P[:, 1] += one * fr * (.012 * np.exp(-((zz - .118 * k) / (.016 * k)) ** 2) - .007 * np.exp(-((zz - .158 * k) / (.024 * k)) ** 2))
    if pressed: v = ss(B.hip + .02 * k, B.crotch - .02 * k, zz) * ss(.045, .10 * k, zz); d = np.abs(a) * r; e = (np.pi - np.abs(a)) * r; G.P[:, 1] += -.0085 * np.exp(-(d / .013) ** 1.3) * v + .0065 * np.exp(-(e / .013) ** 1.3) * v
def collar(G, B, stand=.030, fall=.044, point=.072, gap=.10, spread=.020, m=44, kind=0, lean=.10, thick=.0016, out=.004, wide_end=None, lie=0., snug=.0070):
    """band and turned-down fall; point = length in front"""
    ring, c = neck_ring(G, B); f = np.linspace(gap, 2 * np.pi - gap, m); r = ring(np.where(f > np.pi, f - 2 * np.pi, f)); L = lap(G.F, 1) if False else None; r = np.stack([np.convolve(np.pad(r[:, i], 3, 'edge'), np.ones(7) / 7, 'valid') for i in range(3)], 1); o = r - c; o[:, 2] = 0; o = nrm(o); up = nrm(A(0, -.22, .97)); k = B.k; fr = np.abs(np.cos(f / 2)) ** 5; P = []; h = stand * k * (1 - .25 * fr)
    def neck(Q, v): # the band follows the neck, which narrows upwards
        g, w_, cc, d = B.tree.near(Q, .12); ok = g >= 0; n = np.zeros_like(Q); n[ok] = nrm((B.N[B.tree.T[g[ok]]] * w_[ok][..., None]).sum(1)); n[:, 2] = 0; n = nrm(n + 1e-9); sd = ((Q - cc) * n).sum(1); return Q + n * (np.where(ok, np.clip(snug - sd, -.035, .02), 0) * v)[:, None]
    if stand > .012: P1 = [neck(r + up * (h * v)[:, None] - o * (lean * h * v)[:, None] + o * .0015, v) for v in np.linspace(0, 1, 4)]; P.append(grid(np.stack(P1), m, 4, kind, thick=thick, name='band', flip=True))
    t = neck(r + up * h[:, None] - o * (lean * h)[:, None], 1.); ln = mix(fall, point, fr) * k; s = np.sign(np.sin(f)); rows = []
    for v in np.linspace(0, 1, 8): q = t + up * (.0025 * np.sin(min(v * 6, 1) * np.pi / 2)) - up * (ln * v)[:, None] * .93 + o * (out * min(v * 5, 1) + (.30 * ln * v + .0 * fr))[:, None] + np.stack([s * fr * spread * v * k, -fr * .012 * v, 0 * f], 1); rows.append(q)
    Q = np.stack(rows).reshape(-1, 3); g, w, cc, d = surf(G).near(Q, .08); ok = g >= 0; n = np.zeros_like(Q); n[ok] = nrm((G.N[G.T[g[ok]]] * w[ok][..., None]).sum(1)); sd = ((Q - cc) * n).sum(1); v = np.repeat(np.linspace(0, 1, 8), m); need = .0075 * ss(.06, .40, v); Q = Q + n * np.where(ok & (sd < need), need - sd, 0)[:, None]; Q = Q - n * (np.where(ok, np.maximum(sd - need - .002, 0), 0) * ss(.25, .75, v) * lie)[:, None]; P.append(grid(Q, m, 8, kind, thick=thick, name='fall', flip=True)); return P
def placket(G, B, z0, z1, w=.032, kind=0, x0=0., n=26, off=.0028, buttons=6, br=.0055, bk=2, first=.02, **k):
    z = np.linspace(z1, z0, n); x = np.linspace(-w / 2, w / 2, 5); X, ZZ = np.meshgrid(x0 + x, z); P = [grid(face_on(G, X, ZZ, off), 5, n, kind, thick=.0014, name='placket', **k)]
    if buttons: zb = np.linspace(z1 - first, z0 + .02, buttons); c, nn = on(G, face_on(G, x0 + 0 * zb, zb, off), off + .0012); P += [button(a, b, br, bk) for a, b in zip(c, nn)]
    return P
def patch(G, x0, x1, z0, z1, kind=0, off=.003, nu=9, nv=9, shape=None, back=False, thick=.0014, name='pocket', bag=.0):
    """a flat piece sewn on the front. shape(u, v) -> (du, dv) moves points, u v in 0..1"""
    u, v = np.meshgrid(np.linspace(0, 1, nu), np.linspace(1, 0, nv)); du, dv = shape(u, v) if shape else (0, 0); X = x0 + (x1 - x0) * u + du; ZZ = z0 + (z1 - z0) * v + dv; o = off + bag * np.sin(np.pi * u) * np.sin(np.pi * np.clip(v * 1.0, 0, 1)); return grid(face_on(G, X, ZZ, o.ravel(), back), nu, nv, kind, thick=thick, name=name, flip=back)
def pointed(d): return lambda u, v: (0 * u, -d * (1 - np.abs(2 * u - 1)) * (1 - v))
def pocket(G, x, z, w=.115, h=.125, flap=0., kind=0, k=1., bk=2, bag=.003, tip=.014):
    P = [patch(G, x - w / 2 * k, x + w / 2 * k, z - h * k, z, kind, shape=pointed(tip), bag=bag)]
    if flap: P.append(patch(G, x - w / 2 * k - .002, x + w / 2 * k + .002, z - flap * k, z + .006, kind, off=.0062, shape=pointed(.018), name='flap'))
    if bk is not None: q = face_on(G, [x], [z - (flap * .8 if flap else .012)], .008); c, n = on(G, q, .0082 if flap else .0045); P.append(button(c[0], n[0], .005, bk))
    return P
def cuffs(G, B, t0, t1, off=.004, kind=0, grow=1.0, n=26, thick=.0018, btn=True, flare=.0):
    """a band round each wrist (or a rolled sleeve) from t0 to t1 along the arm"""
    P = []; t, an, r, L = arm(B, G.P)
    for s in (1, -1):
        m = (G.P[:, 0] * s > .2 * B.k) & (np.abs(t - (t0 + t1) / 2) < abs(t1 - t0) / 2 + .03); q = G.P[m]; ts = t[m]; a_, e, w = (B.pl[x + ('_l' if s > 0 else '_r')] for x in ('upper_arm', 'lower_arm', 'hand')); L1 = np.linalg.norm(e - a_); d = nrm(w - e) if t0 * L > L1 else nrm(e - a_); cen = lambda u: (e + d * (u * L - L1)) if t0 * L > L1 else (a_ + d * u * L); x = nrm(np.cross(d, A(0, -1, 0))); y = np.cross(d, x); rr = np.median(np.linalg.norm((q - cen(t0)) - ((q - cen(t0)) @ d)[:, None] * d, axis=1)); c0 = (q - ((q - cen(t0)) @ d)[:, None] * d).mean(0); th = np.linspace(0, 2 * np.pi, n) + 1.2; Rw = []
        for v in np.linspace(0, 1, 5): u = t0 + (t1 - t0) * v; Rw.append(c0 + d * ((u - t0) * L) + (np.cos(th)[:, None] * x + np.sin(th)[:, None] * y) * (rr * grow + off + flare * v + .0015 * np.sin(v * np.pi)))
        P.append(grid(np.stack(Rw), n, 5, kind, thick=thick, name='cuff', flip=s < 0))
        if btn: v = .5; q = Rw[2][1]; P.append(button(q + nrm(q - (c0 + d * ((t1 - t0) * .5 * L))) * .001, q - (c0 + d * ((t1 - t0) * .5 * L)), .0055))
    return P
def band(G, B, z0, z1, off=.005, kind=0, n=72, thick=.0025, name='belt', tilt=0., a0=0., full=True):
    """a belt or waistband round the body"""
    zz = np.linspace(z1, z0, 4); th = np.linspace(-np.pi, np.pi, n) + np.pi; c = A(0, G.P[np.abs(G.P[:, 2] - (z0 + z1) / 2) < .03][:, 1].mean(), 0); R = []
    for z in zz: d = np.stack([np.sin(th), -np.cos(th), 0 * th], 1); rm = .30 * B.k; O = c + d * rm + A(0, 0, z); t, f, _ = surf(G).ray(O, -d, rm); r = rm - t; r = np.where(f < 0, np.nan, r); R += [np.interp(th, th[~np.isnan(r)], r[~np.isnan(r)])] if (~np.isnan(r)).sum() > n // 2 else []
    def sm_(r, w): r = np.r_[r[:-1], r[:1]]; q = np.convolve(np.concatenate([r[:-1]] * 3), np.ones(w) / w, 'same')[n - 1:2 * n - 2]; return np.r_[q, q[:1]], r
    R = R if len(R) == len(zz) else [np.max(R, 0)] * len(zz); top_ = np.max(R, 0); rows = []
    for r0 in R: q, r = sm_(mix(r0, np.minimum(top_, r0 + .012), .3), 7); rows.append(np.maximum(q, r - .001) + off) # follows the waist at every height, it is not a hoop
    return grid(np.stack([c + np.stack([np.sin(th), -np.cos(th), 0 * th], 1) * r[:, None] + A(0, 0, z) for r, z in zip(rows, zz)]), n, 4, kind, thick=thick, name=name, flip=True)
def buckle(G, z, kind=3, w=.045, h=.036, off=.012):
    c = face_on(G, [0], [z], off)[0]; o = []; b = .005
    for x0, x1, z0, z1 in ((-w / 2, w / 2, h / 2 - b, h / 2), (-w / 2, w / 2, -h / 2, -h / 2 + b), (-w / 2, -w / 2 + b, -h / 2, h / 2), (w / 2 - b, w / 2, -h / 2, h / 2), (-w / 2, w / 4, -b / 3, b / 3)): u = np.linspace(0, 1, 4); X, V = np.meshgrid(x0 + (x1 - x0) * u, z1 + (z0 - z1) * u); o.append(grid(np.stack([c[0] + X, c[1] - .002 * np.cos(X / w * 3) - 0 * X, c[2] + V], -1), 4, 4, kind, thick=.003, name='buckle'))
    return o
def path_on(G, pts, off=.004, n=40):
    """a smooth way over a garment through given points; returns places and normals"""
    p = np.array(pts, 'f8'); t = np.r_[0, np.cumsum(np.linalg.norm(np.diff(p, axis=0), axis=1))]; from scipy.interpolate import PchipInterpolator; q = PchipInterpolator(t, p)(np.linspace(0, t[-1], n)); c, nn = on(G, q, off); k = np.ones(5) / 5
    for _ in range(2): c = np.stack([np.r_[c[:2, i], np.convolve(c[:, i], k, 'valid'), c[-2:, i]] for i in range(3)], 1); nn = nrm(np.stack([np.r_[nn[:2, i], np.convolve(nn[:, i], k, 'valid'), nn[-2:, i]] for i in range(3)], 1))
    return c, nn
def straps(G, B, z_front, z_back, xf=.075, xb=.045, w=.034, kind=0, cross=True, off=.0045, clip=3):
    """over both shoulders, joined at the back"""
    P = []; k = B.k; sh = B.pl['shoulder_l'][2] + .02 * k
    for s in (1, -1):
        pts = [face_on(G, [s * xf], [z_front], 0)[0], face_on(G, [s * (xf + .012)], [(z_front + sh) / 2 + .02], 0)[0], A(s * .095 * k, -.02, sh + .02), face_on(G, [s * .085], [sh - .07], 0, True)[0], face_on(G, [s * .035 if cross else s * .06], [B.waist + .24 * k], 0, True)[0], face_on(G, [-s * xb if cross else s * xb], [z_back], 0, True)[0]]; c, n = path_on(G, pts, off, 46); P.append(ribbon(c, n, w, 4, kind, .0018, name='strap'))
        if clip: P += [Bag(b) for b in _clip(c[1], n[1], clip, w)]
    return P
def _clip(c, n, kind, w): x = nrm(np.cross(n, A(0, 0, 1))); y = np.cross(n, x); u = np.linspace(-.5, .5, 4); X, Y = np.meshgrid(u, u[::-1]); return [grid(c + n * .004 + X[..., None] * x * (w + .006) + Y[..., None] * y * .028, 4, 4, kind, thick=.003, name='clip', flip=False)]
def necktie(G, B, z_end, w=.080, kind=1, front=None, loose=0.):
    ring, c = neck_ring(G, B); k = B.k; q = ring(np.array([0.]))[0] + A(0, -.004, .012); P = []; sides_ = []
    if loose: # pulled down: the knot lies on the chest, both ends run up under the collar
        z_ = q[2] - loose * k; q = face_on(G, [0.], [z_], .006)[0]
        for s_ in (1, -1): r_ = ring(np.array([s_ * .62]))[0]; c_, n_ = path_on(G, [q + A(s_ * .010, 0, .004), (q + r_) / 2 + A(s_ * .012, 0, .004), r_ + A(s_ * .002, 0, .004)], .0045, 12); sides_.append(ribbon(c_, n_, .019, 3, kind, .002)); sides_[-1].name = 'tie'
    th = np.linspace(0, 2 * np.pi, 15); R = []
    for v in np.linspace(0, 1, 6): R.append(q + A(0, -.010 - .006 * v, .014 - .040 * v) + np.stack([np.cos(th) * mix(.021, .013, v), -np.sin(th) * mix(.010, .009, v) - .002 * np.sin(v * np.pi), 0 * th], 1))
    P.append(grid(np.stack(R), 15, 6, kind, thick=0, name='knot', flip=True)); z = np.linspace(q[2] - .022, z_end, 30); v = (z - z[0]) / (z[-1] - z[0]); W = np.interp(v, [0, .06, .85, .93, 1], [.026, .034, w, w * .92, .004]); u = np.linspace(-.5, .5, 7); X = u[None] * W[:, None]; Y = np.repeat(z[:, None], 7, 1); P.append(grid(face_on(G, X, Y, (.004 + .004 * (1 - (2 * u) ** 2) + .007 * ga(v, .12)[:, None]).ravel()), 7, 30, kind, thick=.002, name='tie')); return P + sides_
def bowtie(G, B, kind=1):
    ring, c = neck_ring(G, B); q = ring(np.array([0.]))[0] + A(0, -.016, .014); P = []
    for s in (1, -1): u, v = np.meshgrid(np.linspace(0, 1, 9), np.linspace(1, -1, 7)); h = np.interp(u, [0, .35, .8, 1], [.007, .013, .021, .019]); P.append(grid(np.stack([q[0] + s * (.004 + .052 * u), q[1] - .006 * np.sin(u * 3) * (1 - v ** 2) - .003 * np.cos(v * 6) * (1 - u) + .010 * u, q[2] + v * h - .003 * u], -1), 9, 7, kind, thick=.004, name='bow', flip=s < 0))
    th = np.linspace(0, 2 * np.pi, 11); P.append(grid(np.stack([q + A(0, -.004, 0) + np.stack([np.cos(th) * .008, -np.sin(th) * .008, 0 * th + y], 1) for y in (.010, 0, -.010)]), 11, 3, kind, name='knot', flip=True)); return P
def neckerchief(G, B, kind=1, size=1.):
    ring, c = neck_ring(G, B); f = np.linspace(0, 2 * np.pi, 41); r = ring(np.where(f > np.pi, f - 2 * np.pi, f)); o = r - c; o[:, 2] = 0; o = nrm(o); R = []
    for a in np.linspace(0, 2 * np.pi, 9): rr = .012 * (1 + .25 * np.sin(f * 7 + a * 2)); R.append(r + o * (.004 + rr * np.cos(a))[:, None] + A(0, 0, 1) * (.018 + rr * 1.3 * np.sin(a))[:, None])
    P = [grid(np.stack(R), 41, 9, kind, name='scarf')]; q = r[0]
    P.append(patch(G, -.11 * size, .11 * size, q[2] - .15 * size, q[2] + .012, kind, off=.006, nu=15, nv=11, shape=lambda u, v: ((.5 - u) * .22 * size * (1 - v) * .95, 0 * u), name='scarf', bag=.006)); return P
SPREAD = .15; import os as _o; SLV = float(_o.environ.get("SLV", .155))
def skirted(B, J):
    """skirts, coat tails, aprons: one cloth round both legs. It follows left and right in a smooth change across the whole front, never two legs meeting at a line"""
    nm = rig.names(); k = B.k; X = J.P; q = ss(B.hip - .01 * k, B.hip - .13 * k, X[:, 2]) * (np.abs(X[:, 0]) < .32 * k)
    if (q > .5).sum() > 40:
        left = ss(-SPREAD, SPREAD, X[:, 0] / k); low_ = ss(B.pl['lower_leg_l'][2] + .10 * k, B.pl['lower_leg_l'][2] - .22 * k, X[:, 2]); leg_ = .90 * ss(B.hip + .05 * k, B.hip - .22 * k, X[:, 2]); V = np.zeros_like(J.W); V[:, nm.index('hips')] = 1 - leg_
        for s_, w_ in (('_l', left), ('_r', 1 - left)): l_ = .50 * low_ * ss(.55, .95, w_); V[:, nm.index('upper_leg' + s_)] = leg_ * w_ * (1 - l_); V[:, nm.index('lower_leg' + s_)] = leg_ * w_ * l_ # never five bones at a point: the fifth would be cut off and the cloth would jump
        J.W = np.array(J.W) * (1 - q)[:, None] + V * q[:, None]; J.skirt = q
def finish(B, main, *more, turn=True, mode='top'):
    """hem, grain and all parts together, fastened to the average body"""
    if 'st' not in main: grain(B, main, mode)
    ps = []; main.kind = 0; main.name = 'main'
    if turn: turned(main)
    elif 'hem' not in main: main.hem = edge_cm(main.P, main.F)
    for m in more: ps += m if isinstance(m, list) else [m]
    J = join([main] + orient(B, ps)); J.sex = B.sex; fasten(B, J, legs=mode == 'leg'); W00 = np.array(J.W)
    if mode == 'top': # the cloth under the arm shares its movement softly between chest and sleeve, or it folds into a flap when the arm hangs
        from scipy.spatial import cKDTree
        j = B.pl['upper_arm_l']; k = B.k; X = J.P; w = np.exp(-((np.abs(X[:, 0]) - j[0] - .005) / (.055 * k)) ** 2 - ((X[:, 2] - j[2] + .085 * k) / (.075 * k)) ** 2); i = np.where(w > .02)[0]
        if len(i) > 30:
            q, _ = cKDTree(X[i]).query(X[i], 13)[1], 0; V = np.array(J.W)[i]; V0 = V.copy()
            for _ in range(9): V = V[q].mean(1)
            J.W = np.array(J.W); J.W[i] = mix(V0, V, np.minimum(w[i] * 1.5, 1)[:, None]); J.W = rig.limit(J.W)
    if mode == 'top': # a raised arm takes the cloth with it at the seam and nothing any more a hand's breadth below (as off_arm in assets-src/cast/wardrobe.py)
        nm = rig.names(); X = J.P; top_ = B.pl['upper_arm_l'][2]; d_ = armhole(B, .02)(X); k_ = ss(.0, .095, d_) * ss(top_ + .02, top_ - .06, X[:, 2]) * ss(.045, .075, arm(B, X)[2]); J.W = np.array(J.W); ia = [nm.index(n) for n in nm if n[:9] in ('upper_arm', 'lower_arm')]; it = [nm.index(n) for n in ('chest', 'spine', 'hips')]; took = J.W[:, ia].sum(1) * k_; J.W[:, ia] *= (1 - k_)[:, None]; rest = J.W[:, it].sum(1); to = took * np.where(rest > .02, .85, 0)
        for n in it: J.W[:, n] += to * J.W[:, n] / np.maximum(rest, 1e-6)
        for s_, m_ in (('_l', X[:, 0] > 0), ('_r', X[:, 0] <= 0)): J.W[:, nm.index('shoulder' + s_)] += (took - to) * m_
    if mode == 'top': skirted(B, J)
    if main.get('noarm'): # a waistcoat hangs on the chest; the arm moves in its hole and does not take it along
        nm = rig.names(); J.W = np.array(J.W)
        for s_ in ('_l', '_r'):
            for n_, to, q in (('upper_arm', 'chest', .85), ('lower_arm', 'chest', 1.)): a_, b_ = nm.index(n_ + s_), nm.index(to); mv = J.W[:, a_] * q; J.W[:, a_] -= mv; J.W[:, b_] += mv
    if 'pad' in main:
        nm = rig.names(); m = np.zeros(len(J.P)); q = np.resize(main.pad, len(main.pad)); m[:len(q)] = q; J.W = np.array(J.W)
        if len(main.P) > len(q): pass
        for s_ in ('_l', '_r'): u_, h_, c_ = nm.index('upper_arm' + s_), nm.index('shoulder' + s_), nm.index('chest'); mv = J.W[:, u_] * m * .92; J.W[:, u_] -= mv; J.W[:, h_] += mv; mv = J.W[:, h_] * m * .70; J.W[:, h_] -= mv; J.W[:, c_] += mv
    if mode == 'top': # last: under the arm the weights change slowly along the cloth itself; what is sewn on does as the cloth below it
        from scipy.spatial import cKDTree
        j = B.pl['upper_arm_l']; k = B.k; X = J.P; n0 = len(main.P) if J.get('nmain', 0) else 0
        if n0 and not main.get('noarm'):
            from scipy.sparse.linalg import factorized
            X0 = X[:n0]; t_, a_, r_, La = arm(B, X0); along = t_ * La; ax = np.abs(X0[:, 0]); W0 = W00[:n0]; V = np.array(J.W)[:n0]
            dz_ = nrm(B.pl['lower_arm_l'] - j)[2]; below_ = ss(.0, .8, (j[2] + dz_ * np.clip(along, 0, None) - X0[:, 2]) / np.maximum(r_, .01)); b_ = np.unique(bound(J.F[(J.F < n0).all(1)], 0)); b_ = b_[ax[b_] > j[0]]; end_ = np.percentile(along[b_], 20) if len(b_) else 1.; from_ = np.minimum(SLV * k + .065 * k * below_, end_ - .038 * k); sleeve_ = (along > from_) & (r_ < .17 * k) & (ax > j[0]); free = (X0[:, 2] < j[2] + .012 * k) & (X0[:, 2] > j[2] - .27 * k) & (ax > .115 * k) & ~sleeve_ & (ax < j[0] + .26 * k); V[sleeve_] = W0[sleeve_]
            fa = J.F[(J.F < n0).all(1)]; e = adj(fa, n0); ln = np.maximum(np.linalg.norm(X0[e[:, 0]] - X0[e[:, 1]], axis=1), .003); C_ = sp.coo_matrix((np.r_[1 / ln, 1 / ln], (np.r_[e[:, 0], e[:, 1]], np.r_[e[:, 1], e[:, 0]])), (n0, n0)).tocsr(); K_ = sp.diags(np.asarray(C_.sum(1)).ravel() + 1e-6) - C_; f_ = np.where(free)[0]; o_ = np.where(~free)[0]
            solve = factorized(K_[f_][:, f_].tocsc()); rhs = -(K_[f_][:, o_] @ V[o_]); cols = np.where(np.abs(rhs).sum(0) > 0)[0]; N_ = np.zeros((len(f_), V.shape[1]))
            for c_ in cols: N_[:, c_] = solve(rhs[:, c_]) # as even as the cloth allows between sleeve, shoulder and waist
            V[f_] = np.clip(N_, 0, None); V = V / np.maximum(V.sum(1, keepdims=True), 1e-9); J.W = np.array(J.W); J.W[:n0] = rig.limit(V); near = (np.abs(X[n0:, 0]) > .10 * k) & (np.abs(X[n0:, 0]) < j[0] + .24 * k); q = np.where(near & (X[n0:, 2] > j[2] - .27 * k))[0] + n0
            if len(q): J.W[q] = J.W[cKDTree(X0).query(X[q])[1]]
    return J
# ---- garments
@once
def shirt(sex='male', sleeve='long', pockets=1, collar_='point', full=.009, uniform=False, tie=None, open_=False, tails=False):
    t0 = dict(long=.985, rolled=.50, short=.36)[sleeve]; B, G = panel(sex, t0, full=full, arms=.0085 if not uniform else .008); k = B.k; w = edge_w(G, lambda P: is_neck(B)(P) | is_cuff(B)(P) | low(B.waist)(P)); w[np.abs(G.P[:, 2] - (B.waist + .02)) < .012] = .5; settle(B, G, w, slack(B, 1.045 if not uniform else 1.02, 1.022)); grain(B, G, 'top'); zt = neck_ring(G, B)[0](np.array([0.]))[0][2]; ps = [collar(G, B, .030, .042, dict(point=.068, small=.052, spread=.06, none=.02)[collar_], gap=.10 if not open_ else .34, spread=.018 if not open_ else .05, lean=.42), placket(G, B, B.hip + .01, zt - .004, buttons=7)]
    if sleeve == 'long': ps.append(cuffs(G, B, .925, 1.0, .003))
    elif sleeve == 'rolled': ps.append(cuffs(G, B, t0 - .055, t0 + .045, .007, btn=False, thick=.004)); ps.append(cuffs(G, B, t0 - .035, t0 + .040, .0115, btn=False, thick=.004))
    else: ps.append(cuffs(G, B, t0 - .05, t0 + .006, .004, btn=False))
    zp = B.pl['chest'][2] + .145 * k; f = .045 if uniform else 0
    if pockets: ps.append(pocket(G, .085 * k, zp, flap=f, k=k))
    if pockets > 1: ps.append(pocket(G, -.085 * k, zp, flap=f, k=k))
    if uniform: sh = B.pl['upper_arm_l']; ps += [_epaulette(G, B, s) for s in (1, -1)]
    if tie in ('tie', 'loose'): ps.append(necktie(G, B, B.waist + (.02 if tie == 'tie' else -.005) * k, loose=0. if tie == 'tie' else .058))
    if tie == 'bow': ps.append(bowtie(G, B))
    if tie == 'scarf': ps.append(neckerchief(G, B))
    return finish(B, G, *ps, turn=False)
def _epaulette(G, B, s): k = B.k; a = B.pl['upper_arm_l'] * A(s, 1, 1); c, n = path_on(G, [A(s * .075 * k, B.neck[1] + .01, a[2] + .10 * k), A(s * .12 * k, B.neck[1] + .005, a[2] + .075 * k), A(s * .172 * k, a[1], a[2] + .05 * k)], .005, 12); r = ribbon(c, n, np.r_[.030, np.linspace(.036, .048, 11)], 5, 0, .002, name='strap'); return [r, button(c[1] + n[1] * .002, n[1], .006, 3)]
def _legs(B, wide, top_, cuffed, long_, flat=False, tuck=None):
    k = B.k; zk = B.pl['lower_leg_l'][2]; ft = B.pl['foot_l']
    def ease(P): z = P[:, 2]; h = ss(top_, top_ - .07 * k, z); return .006 + h * (.012 + .012 * ss(B.crotch + .05 * k, B.crotch - .15 * k, z))
    G = shell(B, [below_z(top_), above_z(.085 * k), lambda P: np.where(P[:, 2] > B.hip, .27 * k - np.abs(P[:, 0]), .2)], ease, 36); P = G.P; a, r = leg(B, P); s = np.where(P[:, 0] > 0, 1, -1); c = np.stack([P[:, 0], P[:, 1]], 1); an = nrm(np.stack([np.sin(a) * s * r * s, -np.cos(a) * r], 1)) if False else None; below = ss(B.crotch - .06 * k, zk + .02 * k, P[:, 2]); R = np.interp(P[:, 2], [0, .12 * k, zk, B.crotch], [wide * .80, wide * .83, wide * .95, wide + .012]) * k; ax = np.stack([np.interp(P[:, 2], [ft[2], zk, B.pl['upper_leg_l'][2]], [B.pl['foot_l'][0], B.pl['lower_leg_l'][0], B.pl['upper_leg_l'][0]]) * s, np.interp(P[:, 2], [ft[2], zk, B.pl['upper_leg_l'][2]], [ft[1] - .012, B.pl['lower_leg_l'][1], B.pl['upper_leg_l'][1]])], 1); d = c - ax; rr = np.linalg.norm(d, axis=1); q = nrm(d); want = np.maximum(rr, R * (1 + .16 * q[:, 1] ** 2)) if not tuck else rr + .004; new = ax + q * mix(rr, want, below)[:, None]; G.P = np.stack([new[:, 0], new[:, 1], P[:, 2]], 1)
    if not tuck: # let the hems fall to the shoe: lower at the heel than on the instep
        z = G.P[:, 2]; t = ss(zk, .085 * k, z); G.P[:, 2] = z - t * (.034 * k + .010 * np.clip(G.P[:, 1] - ft[1], -.1, .1) / .1)
    m = G.P[:, 2]; w = np.zeros(len(P)); w[m > top_ - .03 * k] = 1; b = np.unique(bound(G.F, 0)); hm = b[m[b] < .2 * k]; hz = m[hm].max(); w = np.maximum(w, ss(hz + .10 * k, hz + .05 * k, m)) # hung from the waist, the hem held where the shoe carries it: the spare length breaks into folds above
    more = lambda M, d: 1 + (np.abs(d[:, 2]) / np.maximum(np.linalg.norm(d, axis=1), 1e-9)) ** 2 * ((long_ - 1.02) * .4 * ss(B.crotch, zk, M[:, 2]) - .012 + .009 * ga((M[:, 2] - .20 * k) / (.06 * k), 1) + .008 * ga((M[:, 2] - zk) / (.09 * k), 1))
    settle(B, G, w, more, gap=.006, steps=60, K=(.98, .5, .22), tree=B.legs, iters=30)
    return G
def _hemcuffs(G, B, h=.042, off=.0045):
    P = []
    for l in loops(G.F):
        q = G.P[l]
        if q[:, 2].mean() > .3: continue
        c = (q.min(0) + q.max(0)) / 2; th = np.linspace(-np.pi, np.pi, 33); d = np.stack([np.sin(th), -np.cos(th), 0 * th], 1); a = np.arctan2(q[:, 0] - c[0], -(q[:, 1] - c[1])); o = np.argsort(a); zl = np.interp(th, np.r_[a[o] - 2 * np.pi, a[o], a[o] + 2 * np.pi], np.tile(q[o, 2], 3)); R = []
        for v in np.linspace(1, 0, 5): O = c * A(1, 1, 0) + d * .2 + (zl + .004 + h * v)[:, None] * Z; t, f, _ = surf(G).ray(O, -d, .2); r = np.where(f < 0, np.nan, .2 - t); g = ~np.isnan(r); R.append(np.interp(th, th[g], r[g]) if g.sum() > 5 else R[-1])
        r = np.max(R, 0); r = np.convolve(np.r_[r[-4:-1], r, r[1:4]], np.ones(7) / 7, 'valid'); r = np.maximum(r, np.max(R, 0) - .002); P.append(grid(np.stack([c * A(1, 1, 0) + d * (np.minimum(r, R[i] + .012) + off)[:, None] + (zl + .003 + h * v)[:, None] * Z for i, v in enumerate(np.linspace(1, 0, 5))]), 33, 5, 0, thick=.003, name='turnup', flip=True))
    return P
def fly(G, B, z1): u = np.linspace(0, 1, 5); return [patch(G, -.003, .030, z1 - .17 * B.k, z1 - .005, 0, off=.0025, nu=4, nv=12, shape=lambda u, v: (-.020 * u * ss(.25, 0, v), 0 * u), name='fly')]
def side_pockets(G, B, z1, kind=0):
    P = []
    for s in (1, -1): x = np.linspace(.118, .150, 9) * B.k * s; z = np.linspace(z1 - .015, z1 - .165 * B.k, 9); c, n = on(G, face_on(G, x, z, 0), .003); P.append(ribbon(c, n, .010, 3, kind, .0016, name='pocket'))
    return P
@once
def trousers(sex='male', wide=.084, cuffed=True, belt='belt', long_=1.02, tuck=None, rise=.045, seat=1, crease=True):
    B = ref(sex); z1 = B.waist + rise * B.k; G = _legs(B, wide, z1, cuffed, long_, tuck=tuck)
    if tuck is None: _hang(B, G, z1, crease)
    grain(B, G, 'leg'); ps = [band(G, B, z1 - .036, z1 + .004, .003, 0, name='waistband'), fly(G, B, z1), side_pockets(G, B, z1 - .02)]
    if belt == 'belt': W = Bag(ps[0]); ps += [band(G, B, z1 - .032, z1 - .001, .0075, 4), buckle(G, z1 - .016)]; ps += [patch(G, x - .006, x + .006, z1 - .040, z1 + .004, 0, off=.0125, nu=3, nv=5, name='loop', back=bk) for x, bk in ((.085, False), (-.085, False), (.07, True), (-.07, True))]
    else: ps += [button(*[q[0] for q in on(G, face_on(G, [x], [z1 - .016], 0), .008)]) for x in (0, .075, -.075)]
    if cuffed: ps.append(_hemcuffs(G, B))
    if seat: ps += [patch(G, s * .075 - .055, s * .075 + .055, z1 - .21 * B.k, z1 - .085 * B.k, 0, back=True, shape=pointed(.015)) for s in (1, -1)]
    return finish(B, G, *ps, mode='leg')
@once
def overalls(sex='male', wide=.094, patched=True):
    B = ref(sex); k = B.k; z1 = B.waist + .055 * k; G = _legs(B, wide, z1, False, 1.025); _hang(B, G, z1, False); grain(B, G, 'leg'); S = _smooth_front(sex); zt = B.pl['chest'][2] + .165 * k
    bib = patch(S, -.142 * k, .142 * k, z1 - .025, zt, 0, off=.008, nu=19, nv=17, shape=lambda u, v: (-(u - .5) * .075 * k * ss(.15, 1, v), 0 * u), name='bib', thick=.002); ps = [bib, band(G, B, z1 - .038, z1 + .004, .003, 0, name='waistband')]; F_ = Bag(P=bib.P, F=bib.F); ps += [pocket(F_, 0, zt - .035 * k, .16, .13, k=k, bk=None), pocket(F_, 0, zt - .035 * k, .05, .11, k=k, bk=None, tip=0)]
    ps += straps(S, B, zt - .012, z1 - .01, .072 * k, .06, .036, 0, True, .0105); ps += [patch(G, s * .115 - .062, s * .115 + .062, z1 - .20 * k, z1 - .045 * k, 0, bag=.004, shape=lambda u, v, s=s: (0 * u, -.05 * (1 - np.abs(2 * u - 1)) * (1 - v) * .3 - .035 * v * (u if s > 0 else 1 - u))) for s in (1, -1)]; ps += [patch(G, s * .08 - .06, s * .08 + .06, z1 - .23 * k, z1 - .085 * k, 0, back=True, shape=pointed(.02)) for s in (1, -1)]; ps += [patch(G, .175 * k, .215 * k, .55 * k, .72 * k, 0, name='rule', nu=4)]
    for s in (1, -1): ps += [button(*[q[0] for q in on(G, face_on(G, [s * .165 * k], [z], 0), .005)], .006, 3) for z in (z1 - .02, z1 - .075)]
    if patched: ps.append(patch(G, .075 * k, .185 * k, .44 * k, .56 * k, 1, off=.0035, name='patch', nu=8, nv=8)); 
    return finish(B, G, *ps, mode='leg')
@once
def _smooth_front(sex):
    """a plain torso a little off the shirt, to lay bibs, straps and aprons on"""
    B, G = panel(sex, .10, full=.020, smooth=60); return G
def _front(B, stance, z_low, vee=.062, cutaway=.05, over=.0, neck_w=None):
    """where the two fronts end: a V above the top button, apart again below the last one"""
    nz = B.neck[2]
    def f(P): x, y, z = P.T; up = np.clip((z - stance) / (nz + .01 - stance), 0, 1.3); w = np.where(z > stance, vee * up ** .85, 0) + np.where(z < z_low, cutaway * np.clip((z_low - z) / .16, 0, 2) ** 1.7, 0) - .002; return np.where(y < B.neck[1] + .03, np.abs(x) - w, .1)
    return f
def lapels(G, B, stance, vee, width=.082, kind=0, notch=.80, shawl=False, peak=False):
    k = B.k; nz = B.neck[2]; P = []; zt = stance + (nz - stance) * (.99 if shawl else .90)
    for s in (1, -1):
        v, u = np.meshgrid(np.linspace(1, 0, 20), np.linspace(0, 1, 8), indexing='ij'); zz = stance + (zt - stance) * v; up = np.clip((zz - stance) / (nz + .01 - stance), 0, 1.3); xc = vee * up ** .85 + .003; w = width * k * (ss(0, .30, v) ** .8 * .35 + .65 * np.clip(v / (notch if not shawl else .6), 0, 1)) * (1 if not shawl else mix(1, .75, ss(.6, 1, v))); drop = (0 if shawl else (.040 * ss(.86, 1., v) * u * (-1 if not peak else 1.1))); X = s * (xc + w * u); off = .0035 + .010 * np.sin(np.pi * np.clip(u * .95 + .05, 0, 1)) * ss(0, .2, v) * (1 - u * .5) + .003 * (u < .01); P.append(grid(face_on(G, X, zz + drop, off.ravel()), 8, 20, kind, thick=.003, name='lapel', flip=s < 0))
    return P
def _tailor(B, G, strong=1.):
    """what canvas, wadding and the iron do: a straight padded shoulder, a sleeve that hangs clean, a marked waist"""
    k = B.k; P = G.P; L = lap(G.F, len(P)); b = np.zeros(len(P), bool); b[np.unique(bound(G.F, 0))] = True; t, an, r, La = arm(B, P); x = np.abs(P[:, 0]); on_arm = ss(.10, .22, t) * (x > .20 * k) * (r < .13) * ~b
    for _ in range(int(14 * strong)): P = P + (L @ P - P) * (.6 * on_arm)[:, None]
    j = B.pl['upper_arm_l']; xt, zt = j[0] + .030 * k, j[2] + .066 * k; xn, zn = .062 * k, zt + .036 * k; f = np.clip((x - xn) / (xt - xn), 0, 1); line = zn + (zt - zn) * f - 1.9 * np.clip(np.abs(P[:, 1] - j[1] - .004) - .018, 0, None) ** 2 / k * 4; past = np.clip(x - xt, 0, None); line = line - past * 1.2 - 10 * past ** 2; m = (x > xn - .004) & (x < xt + .05 * k) & (np.abs(P[:, 1] - j[1]) < .085 * k) & (P[:, 2] > j[2] - .02) & ~b; up = np.where(m, np.maximum(line - P[:, 2], 0), 0) * ss(xn - .004, xn + .03, x) * strong
    for _ in range(2): up = np.maximum(up * .8, (L @ up))
    P[:, 2] += np.where(b, 0, up); w = ga((P[:, 2] - B.waist - .012) / (.075 * k), 1) * (x < .26 * k) * (1 - on_arm); c = A(0, P[np.abs(P[:, 2] - B.waist) < .03][:, 1].mean()); P[:, 0] *= 1 - .070 * strong * w; P[:, 1] += (c[1] - P[:, 1]) * .035 * strong * w; h = ga((P[:, 2] - B.hip - .01) / (.07 * k), 1) * (x < .30 * k) * (1 - on_arm); P[:, 0] *= 1 + .018 * strong * h; mid = (~b) * (.35 + 0 * t)
    P = P + (L @ P - P) * mid[:, None]
    G.P = P
def _narrow(B, G):
    """a narrow sleeve that falls straight: a finger's breadth off the arm, a little more at the elbow"""
    P = G.P; L = lap(G.F, len(P)); x = np.abs(P[:, 0]); k = B.k
    f_, u_, c_, d_ = B.tree.near(P, .16); ok = f_ >= 0; n_ = np.zeros_like(P); n_[ok] = nrm((B.N[B.tree.T[f_[ok]]] * u_[ok][..., None]).sum(1)); sd = ((P - c_) * n_).sum(1); t, an, r, La = arm(B, P); q = ss(.02, .16, t) * (x > .19 * k) * (r < .14); room = .0085 + .0045 * ga(t - .58, .20) + .004 * ss(.85, 1., t); mv = np.where(ok, np.minimum(room - sd, 0), 0) * q
    for _ in range(3): mv = .5 * mv + .5 * (L @ mv)
    P = P + n_ * mv[:, None]
    G.P = P
@once
def jacket(sex='male', kind='suit', long_=None, stance=None, full=.024, lap_=None):
    """suit: single breasted. double. work: buttoned to the neck. waistcoat, cardigan. uniform: tunic. coat: long"""
    B = ref(sex); k = B.k; vest = kind in ('waistcoat',); L = dict(suit=.17, double=.17, work=.13, waistcoat=.02, cardigan=.10, uniform=.17, coat=.52, tails=.5, lab=.46, leather=.05)[kind] if long_ is None else long_; stance = dict(suit=B.waist + .055 * k, double=B.waist + .02 * k, waistcoat=B.waist + .20 * k, cardigan=B.waist + .20 * k, coat=B.waist + .05 * k, tails=B.waist + .05 * k, lab=B.waist + .13 * k, uniform=9, work=9, leather=B.waist + .24 * k)[kind] if stance is None else stance
    closed = stance > 3; full = dict(waistcoat=.011, cardigan=.018, coat=.032, work=.026, leather=.022, uniform=.018).get(kind, full); bottom = B.hip + .02 * k; rows = int(round(L / .02)) if not vest else 0; B, G = panel(sex, 1.0, bottom if not vest else B.hip + .035 * k, full, .0175 if kind != 'coat' else .024, sleeveless=vest, rows=rows, flare=lambda d: .02 + (.10 if kind not in ('coat', 'lab', 'tails') else .16) * d if d > 0 else 0, smooth=40, drop=.004, fit=.35, pad=0 if kind in ('waistcoat', 'cardigan', 'work') else .016)
    zl = bottom - .02 * k if not vest else B.waist - .01 * k; vee = (.060 if not closed else 0) * k; cw = 0 if kind in ('double', 'coat', 'lab', 'work', 'leather', 'cardigan') else (.012 if kind == 'uniform' else .055); fr = _front(B, stance if not closed else 8, zl, vee, cw); trim(G, fr); z = G.P[:, 2]; w = np.zeros(len(G.P)); b = np.unique(bound(G.F, 0)); bp = G.P[b]; w[b[(np.abs(bp[:, 0]) < .12 * k) & (bp[:, 1] < B.neck[1] + .02) & (bp[:, 2] > zl - .03)]] = 1; w[b[is_neck(B)(bp)]] = 1; w[b[is_cuff(B)(bp)]] = .9
    if vest: w[b] = 1
    G.cutP = G.P.copy(); G.gap = .010; settle(B, G, w, slack(B, 1.012, 1.004), gap=.011 if not vest else .007, steps=90, K=(.95, .5, .28 if kind != 'cardigan' else .12))
    if sex == 'female': _bodice(B, G, B.waist - .03, .016)
    if kind in ('suit', 'double', 'coat', 'tails', 'uniform', 'lab'): _tailor(B, G, dict(lab=.5, uniform=.8).get(kind, 1.) * (.75 if sex == 'female' else 1))
    if kind in ('cardigan', 'work', 'leather'): _tailor(B, G, .45)
    if not vest: _narrow(B, G)
    _iron(B, G, B.hip - .02 * k)
    if vest: _lie(B, G, lambda P: P[:, 2] > B.waist + .06 * k, .0085, 6)
    _lie(B, G, lambda P: (np.abs(P[:, 0]) < .17 * k) & (P[:, 2] > (min(stance, B.neck[2] - .14 * k) + .012)) & ~is_cuff(B)(P), .0125 if not vest else .009)
    _lie(B, G, is_neck(B), .0065, 6)
    grain(B, G, 'top'); ps = []; bs = lambda xs, zs, r=.0095, kd=2, o=.0042: [button(*[q[0] for q in on(G, face_on(G, [x], [zz], 0), o)], r, kd) for x in xs for zz in zs]
    if kind in ('suit', 'double', 'coat', 'tails', 'lab'): ps += lapels(G, B, stance, vee, .080 if kind != 'coat' else .095, 0, peak=kind in ('double', 'tails')); ps += collar(G, B, lie=.9, snug=.0135, stand=.016, fall=.046, point=.040, gap=.52, spread=.045, thick=.0025, out=.004)
    if kind == 'work': ps += collar(G, B, lie=.9, snug=.0135, stand=.020, fall=.062, point=.075, gap=.16, spread=.03, thick=.0028)
    if kind == 'leather': ps += collar(G, B, lie=.9, snug=.0135, stand=.016, fall=.070, point=.095, gap=.36, spread=.05, thick=.004)
    if kind == 'uniform': ps += collar(G, B, lie=.9, snug=.0135, stand=.034, fall=.045, point=.062, gap=.10, spread=.022, thick=.003); ps += [x for s in (1, -1) for x in _epaulette(G, B, s)]
    top_ = min(stance, neck_ring(G, B)[0](np.array([.12]))[0][2]) - .012; bot = bottom - (L if kind in ('coat', 'lab', 'work', 'cardigan', 'leather') else .02 * k) + .01; n = dict(suit=2, waistcoat=5, cardigan=6, work=5, uniform=5, coat=4, lab=4, leather=1, double=1, tails=2)[kind]
    if kind != 'double': ps += placket(G, B, bot if kind != 'suit' else zl + .0, top_, .030 if kind != 'cardigan' else .038, 0 if kind != 'cardigan' else 1, x0=-.004, n=24, off=.0045, buttons=0); ps += bs([-.004], np.linspace(top_ - .012, zl + (.02 if kind not in ('coat', 'lab') else -.12), n), .009 if kind not in ('waistcoat', 'cardigan') else .0065, 3 if kind == 'uniform' else 2, .0062)
    else: ps += placket(G, B, bot - .10, top_, .11, 0, x0=-.03, n=24, off=.005, buttons=0); ps += bs([-.075, .055], [B.waist + .015, B.waist - .075, B.waist + .10], .010, 2, .007)
    zp = B.hip + .035 * k
    if kind in ('suit', 'double', 'coat', 'lab', 'tails'): ps += [patch(G, s * .125 * k - .066, s * .125 * k + .066, zp - .052, zp, 0, off=.0045, nu=9, nv=5, name='flap', thick=.0024) for s in (1, -1)]; ps.append(patch(G, .070 * k, .150 * k, B.pl['chest'][2] + .115 * k, B.pl['chest'][2] + .137 * k, 0, off=.0035, nu=7, nv=4, shape=lambda u, v: (0 * u, .012 * u), name='welt'))
    if kind in ('work', 'uniform', 'leather'): zc = B.pl['chest'][2] + .15 * k; ps += [p_ for s in (1, -1) for p_ in pocket(G, s * .092 * k, zc, .115, .13, .045, k=k, bk=3 if kind == 'uniform' else 2)]; 
    if kind in ('work', 'uniform'): ps += [p_ for s in (1, -1) for p_ in pocket(G, s * .115 * k, zp + .01, .15, .15, .05, k=k, bk=3 if kind == 'uniform' else 2)]
    if vest: ps += [patch(G, s * .095 * k - .045, s * .095 * k + .045, zz, zz + .018, 0, off=.003, nu=6, nv=4, name='welt') for s in (1, -1) for zz in (B.waist - .005, B.pl['chest'][2] + .13 * k)]
    if kind == 'cardigan': ps += cuffs(G, B, .93, 1.0, .002, 1, btn=False); zh = np.percentile(G.P[G.P[:, 2] < B.hip, 2], 3); ps.append(band(G, B, zh - .004, zh + .050, .003, 1, name='rib'))
    if kind in ('suit', 'double', 'coat', 'tails', 'uniform', 'lab', 'work'): ps += _armseams(G, B)
    if kind not in ('cardigan', 'waistcoat', 'leather'): ps += [button(q, d, .0065, 3 if kind == 'uniform' else 2) for q, d in _sleeve_buttons(G, B)]
    if vest: G.noarm = True
    return finish(B, G, *ps)
def _sleeve_buttons(G, B):
    o = []
    for s in (1, -1):
        e, w = B.pl['lower_arm_l'] * A(s, 1, 1), B.pl['hand_l'] * A(s, 1, 1)
        for t in (.86, .915, .97): q = e + (w - e) * t + A(s * .02, .08, .05); c, n = on(G, q[None], .001); o.append((c[0], n[0]))
    return o
def _armseams(G, B):
    """where the sleeve is set into the shoulder: a narrow raised seam from the front of the armpit over the shoulder point to the back"""
    k = B.k; j = B.pl['upper_arm_l']; o = []; T = surf(G)
    for s in (1, -1):
        f = np.linspace(np.radians(-8), np.radians(188), 30); d = np.stack([0 * f, -np.cos(f), np.sin(f)], 1); x = (j[0] + .026 * k - .030 * k * (1 - np.sin(np.clip(f, 0, np.pi))) - .012 * k * np.clip(-np.sin(f), 0, 1)) * s; O = np.stack([x, 0 * f + j[1] + .004, 0 * f + j[2] + .010], 1) + d * .22; t, g, uv = T.ray(O, -d, .22); ok = g >= 0
        if ok.sum() < 20: continue
        r = np.interp(np.arange(len(f)), np.where(ok)[0], (.22 - t)[ok]); r = np.convolve(np.pad(r, 2, 'edge'), np.ones(5) / 5, 'valid'); C = O - d * .22 + d * (r + .0003)[:, None]; N = nrm(d + A(s * .55, 0, 0)); o.append(ribbon(C, N, .0045, 3, 0, .0007)); o[-1].name = 'seam'
    return o
def _press(G, zw):
    """a skirt spans the gap between the legs instead of diving into it"""
    P = G.P; L = lap(G.F, len(P)); m = ss(zw - .10, zw - .30, P[:, 2]); hem = P[:, 2].copy()
    for _ in range(26): P = P + (L @ P - P) * (.55 * m)[:, None]
    P[:, 2] = hem; G.P = P
def _bodice(B, G, zw, gap=.009):
    """pressing: takes the hanging folds out of the front between bust and waist"""
    k = B.k; P = G.P; L = lap(G.F, len(P)); m = ss(zw + .004, zw + .030, P[:, 2]) * ss(B.pl['chest'][2] + .17 * k, B.pl['chest'][2] + .08 * k, P[:, 2]) * ss(.20 * k, .15 * k, np.abs(P[:, 0])) * ss(.05, 0, P[:, 1])
    P = mix(P, G.cutP, m[:, None]) # as cut, before the cloth dropped into folds here
    for r in range(25): P = P + (L @ P - P) * (.7 * ss(0, .3, m))[:, None]
    f, w, c, d = B.tree.near(P, .1); n = nrm((B.N[B.tree.T[f]] * w[..., None]).sum(1)); s = ((P - c) * n).sum(1); G.P = P + n * np.maximum(gap - s, 0)[:, None] * (m > 0)[:, None]
@once
def dress(kind='day', sleeve='short', long_=.62, collar_='flat', belt=True, full=.012, buttons=6, flare=.30, neck='round', apron=None, tie=None):
    """bodice, waist seam and a skirt cut wide enough to fall in folds"""
    B = ref('female'); k = B.k; t0 = dict(short=.27, elbow=.47, long=.985, puff=.24, none=.05)[sleeve]; zw = B.waist + .015 * k; fl = flare; rows = int(round(long_ / .02)); vee = neck == 'vee'
    B, G = panel('female', t0, zw, full, .020 if sleeve == 'puff' else .013, drop=-.010, scoop=.080 if vee else .020, rows=rows, flare=lambda d: .035 * ss(0, .18, d) + fl * .5 * d, sleeveless=sleeve == 'none', smooth=26, fit=1.1); w = edge_w(G, lambda P: is_neck(B)(P) | ((np.abs(P[:, 0]) > .15 * k) & (arm(B, P)[2] < .11) & (P[:, 2] > (B.hip - .1 if sleeve == 'long' else zw + .05)))); w[np.abs(G.P[:, 2] - zw) < .006] = 1
    if sleeve == 'none': b = np.unique(bound(G.F, 0)); w[b[G.P[b, 2] > zw + .05]] = 1
    G.cutP = G.P.copy(); settle(B, G, w, slack(B, 1.03, .985), gap=.005, steps=150, K=(.95, .22, .05)); even_hem(G, G.rows); _bodice(B, G, zw); _press(G, zw); grain(B, G, 'top'); ps = []; zt = neck_ring(G, B)[0](np.array([0.]))[0][2]
    if collar_ == 'flat': ps += collar(G, B, .004, .055, .070, gap=.10, spread=.012, kind=1, out=.004)
    if collar_ == 'point': ps += collar(G, B, .012, .050, .085, gap=.20, spread=.04, kind=1)
    if collar_ == 'high': ps += collar(G, B, .035, .012, .012, gap=.05, spread=0, kind=1)
    if collar_ == 'bow': ps += collar(G, B, .004, .020, .020, gap=.10, spread=.01, kind=1); q = bowtie(G, B); ps += q
    if buttons: ps += placket(G, B, zw + .015, zt - .008, .026, 0, buttons=buttons, br=.0058, off=.0026)
    if sleeve in ('short', 'elbow', 'puff'): ps += cuffs(G, B, t0 - .05, t0 + .012, .0085, 1 if collar_ == 'flat' else 0, btn=False)
    if sleeve == 'long': ps += cuffs(G, B, .92, 1.0, .003, 1 if collar_ in ('flat', 'high') else 0)
    ps.append(band(G, B, zw - .016, zw + .016, .005, 1 if belt == 'sash' else 0, name='belt')); 
    if belt is True: ps += buckle(G, zw, 2, .042, .034, .011)
    if kind == 'house': ps += [patch(G, s * .115 * k - .06, s * .115 * k + .06, zw - .27, zw - .13, 0, off=.004, bag=.006, shape=pointed(.012)) for s in (1, -1)]
    return finish(B, G, *ps)
@once
def skirt(long_=.64, flare=.22):
    B = ref('female'); k = B.k; zw = B.waist + .02 * k; B, G = panel('female', .1, zw, .008, rows=int(long_ / .02), flare=lambda d: .035 * ss(0, .18, d) + flare * .5 * d); keep = G.P[:, 2]; ok = (keep[G.F] <= zw + 1e-4).all(1); u = np.unique(G.F[ok]); mp = np.full(len(G.P), -1); mp[u] = np.arange(len(u)); G = Bag(P=G.P[u], F=mp[G.F[ok]], uv=G.uv[ok], W=G.W[u], P0=G.P0[u], sk=G.sk[ok]); w = (np.abs(G.P[:, 2] - zw) < .004).astype('f8'); settle(B, G, w, None, gap=.005, steps=150, K=(.95, .25, .07)); return finish(B, G, band(G, B, zw - .034, zw + .003, .004, 0, name='waistband'), patch(G, .06, .09, zw - .2, zw - .19, 0, name='pocket', nv=3))
@once
def apron(sex='female', bib=True, long_=.50, kind='house', half=False):
    """laid over a dress: bib, skirt, strings"""
    k = ref(sex).k
    if sex == 'female': B = ref(sex); _, S = panel(sex, .10, B.waist + .015 * k, full=.018, smooth=40, fit=1.0, rows=34, flare=lambda d: .045 * ss(0, .16, d) + .20 * d)
    else: B = ref(sex); _, S = panel(sex, .10, B.hip, full=.030, smooth=60, rows=30, flare=lambda d: .02 + .05 * d)
    zw = B.waist + .02 * k; wv = lambda u, v: (0 * u, -.045 * (2 * u - 1) ** 2 * 0); nu = 31; u, v = np.meshgrid(np.linspace(-1, 1, nu), np.linspace(0, 1, 26)); ww = mix(.125, .205, v ** .7) * k; X = ww * u; ZZ = zw - long_ * k * v + .05 * k * ss(.75, 1, v) * np.abs(u) ** 4; fold = .0035 * np.sin(u * 14 + .6 * np.sin(v * 3)) * ss(.05, .6, v); M = grid(face_on(S, X, ZZ, (.010 + fold).ravel()), nu, 26, 0, thick=.0014, name='main'); c, n = None, None; ps = [band(S, B, zw - .018, zw + .018, .006, 0, name='strings')]
    if bib: ps.append(patch(S, -.105 * k, .105 * k, zw + .01, B.pl['chest'][2] + .13 * k, 0, off=.009, nu=13, nv=13, name='bib', shape=lambda u, v: (-(u - .5) * .03 * v, 0 * u))); ps += straps(S, B, B.pl['chest'][2] + .125 * k, zw, .085 * k, .05, .028, 0, True, .009, clip=None)
    ps.append(patch(S, .03 * k, .15 * k, zw - .24 * k, zw - .11 * k, 0, off=.0135, name='pocket', bag=.005)); q = [Bag(M)] + ps
    for x in (1, -1): cc, nn = path_on(S, [face_on(S, [x * .01], [zw], 0, True)[0], face_on(S, [x * .035], [zw - .10], 0, True)[0], face_on(S, [x * .045], [zw - .30], 0, True)[0]], .012, 14); q.append(ribbon(cc, nn, np.linspace(.014, .032, 14), 4, 0, .0015, name='strings')) 
    for g in q: g.setdefault('part', np.full(len(g.F), 9))
    J = join(orient(B, q)); J.sex = sex; fasten(B, J); skirted(B, J); return J
@once
def suspenders(sex='male'):
    B = ref(sex); S = _smooth_front(sex); q = straps(S, B, B.waist + .035 * B.k, B.waist + .03 * B.k, .078 * B.k, .06 * B.k, .030, 0, True, .0045); J = join(orient(B, q)); J.sex = sex; return fasten(B, J)
@once
def gunbelt(sex='male', cross=False):
    B = ref(sex); k = B.k; S = panel(sex, .10, B.hip - .0, full=.032, smooth=60, rows=6, flare=lambda d: .02 + .02 * d)[1]; z = B.waist - .015 * k; q = [band(S, B, z - .026, z + .024, .006, 0, thick=.004)] + buckle(S, z, 3, .058, .056, .016); hx = -.178 * k; c, n = on(S, A(hx, -.02, z - .05)[None], .012); u, v = np.meshgrid(np.linspace(0, 2 * np.pi, 13), np.linspace(0, 1, 8)); r = np.interp(v, [0, .3, 1], [.034, .032, .017]); cx = c[0] + n[0] * .016; q.append(grid(np.stack([cx[0] + np.cos(u) * .017, cx[1] - .010 + np.sin(u) * r - .012 * v, cx[2] + .045 - .20 * v], -1), 13, 8, 0, thick=0, name='holster', flip=False)); q.append(grid(np.stack([cx[0] + np.cos(u) * np.interp(v, [0, 1], [.012, .014]), cx[1] - .012 + np.sin(u) * .018 + .05 * (1 - v), cx[2] + .125 - .09 * v], -1), 13, 8, 1, thick=0, name='grip', flip=False))
    q += [patch(S, x - .022, x + .022, z - .055, z + .012, 0, off=.014, nu=6, nv=6, name='pouch', bag=.010) for x in (.07, -.075)]
    if cross: cc, nn = path_on(S, [face_on(S, [-.13 * k], [z + .01], 0)[0], face_on(S, [-.02], [B.pl['chest'][2] + .08], 0)[0], A(.09 * k, -.02, B.pl['shoulder_l'][2] + .05), face_on(S, [.06], [B.pl['chest'][2] + .1], 0, True)[0], face_on(S, [-.10 * k], [z + .01], 0, True)[0]], .008, 50); q.append(ribbon(cc, nn, .024, 4, 0, .003, name='sam_browne'))
    J = join(orient(B, q)); J.sex = sex; return fasten(B, J)
