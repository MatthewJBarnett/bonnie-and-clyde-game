"""Clothes, cut and sewn by us: panels laid over an average body, dropped with gravity (geom.c) so that the folds are real, then moved to any person.
A garment is a list of pieces. Piece: P points (Blender metres), F quads, uv per corner in centimetres (packed later), st per corner = place on the woven cloth in cm (across, along), kind = which look, hem = cm to the nearest edge."""
from anat import *; from geom import Tree, cloth as drop; import rig
SEX = dict(male=dict(sex='male', age=36, muscle=.5, weight=.52), female=dict(sex='female', age=34, muscle=.45, weight=.52)); TALL = dict(male=1.76, female=1.64)
Z = A(0, 0, 1.)
class Bag(dict):
    __getattr__ = dict.__getitem__; __setattr__ = dict.__setitem__
@once
def ref(sex):
    """the average body the clothes are cut on"""
    p = base.person(dict(SEX[sex]), {}, TALL[sex]); f, u, l = islands(); B = Bag(p=p, pl=rig.places(p), W=rig.weights(p), F=f, l=l); B.N = vnormals(p.co, f); keep = ~np.isin(l, (1, 3, 6)); X = p.co.copy(); w = np.zeros(len(X)); j = B.pl; w[np.unique(f[l == 2])] = 1; w *= ss(j['neck'][2] - .05, j['neck'][2] - .12, X[:, 2]) * ss(j['spine'][2] - .25, j['spine'][2] - .1, X[:, 2]) * (np.abs(X[:, 0]) < .16); Ls = lap(f, len(X))
    for _ in range(30): X += (Ls @ X - X) * w[:, None] * .6
    n0 = vnormals(X, f); q = np.maximum(((p.co - X) * n0).sum(1), 0)
    for _ in range(14): q = Ls @ q * .75 + q * .25
    X += n0 * (q * 1.25)[:, None]; B.N = vnormals(X, f); B.tree = Tree(X, f[keep]); B.legs = Tree(X, f[keep & (~np.isin(l, (5, 8)) | (p.co[f][:, :, 2].min(1) > .095 * p.height / 1.75))]); h = p.height / 1.75; B.k = h; B.sex = sex; j = B.pl; B.waist = j['spine'][2] + .015 * h; B.hip = j['upper_leg_l'][2] + .012 * h; B.neck = j['neck']; B.crotch = j['upper_leg_l'][2] - .085 * h; return B
def arm(B, P):
    """0 at the shoulder joint, 1 at the wrist, along the nearer arm; and the turn round it"""
    P = np.asarray(P); s = np.where(P[:, 0] > 0, 1, -1); q = P * np.stack([s, 0 * s + 1, 0 * s + 1], 1); a, e, w = (B.pl[n] for n in ('upper_arm_l', 'lower_arm_l', 'hand_l')); L1, L2 = np.linalg.norm(e - a), np.linalg.norm(w - e); d1, d2 = nrm(e - a), nrm(w - e); t1 = (q - a) @ d1; t2 = (q - e) @ d2; up = t2 < 0; m = nrm(d1 + d2); fore = (q - e) @ m > 0; t = np.where(fore, L1 + t2, t1) / (L1 + L2); c = np.where(fore[:, None], e + t2[:, None] * d2, a + t1[:, None] * d1); d = np.where(fore[:, None], d2, d1); r = q - c; x = nrm(np.cross(d, A(0, -1, 0))); y = np.cross(d, x); return t, np.arctan2((r * y).sum(1), (r * x).sum(1)), np.linalg.norm(r, axis=1), L1 + L2
def leg(B, P):
    s = np.where(P[:, 0] > 0, 1, -1); q = P * np.stack([s, 0 * s + 1, 0 * s + 1], 1); a, k, f = (B.pl[n] for n in ('upper_leg_l', 'lower_leg_l', 'foot_l')); z = P[:, 2]; t = np.clip((a[2] - z) / (a[2] - k[2]), 0, 1); u = np.clip((k[2] - z) / (k[2] - f[2]), 0, 1); c = a + t[:, None] * (k - a) + u[:, None] * (f - k); return np.arctan2(q[:, 0] - c[:, 0], -(q[:, 1] - c[:, 1]) + 1e-9) * s, np.hypot(q[:, 0] - c[:, 0], q[:, 1] - c[:, 1])
def bound(F, n):
    e = edges(F); s = np.sort(e, 1); u, i, c = np.unique(s, axis=0, return_inverse=True, return_counts=True); m = c[i.ravel()] == 1; return e[m] # directed border edges
def loops(F):
    nx = {}; 
    for a, b in bound(F, 0).tolist(): nx[a] = b
    o = []; left = dict(nx)
    while left:
        s, v = left.popitem(); l = [s]
        while v != s and v in left: l.append(v); v = left.pop(v)
        o.append(np.array(l))
    return sorted(o, key=len, reverse=True)
def lap(F, n):
    e = adj(F, n); W = sp.coo_matrix((np.ones(len(e) * 2), (np.r_[e[:, 0], e[:, 1]], np.r_[e[:, 1], e[:, 0]])), (n, n)).tocsr(); return sp.diags(1 / np.maximum(np.asarray(W.sum(1)).ravel(), 1)) @ W
def cut(P, F, uv, keep, fields):
    """keeps the faces where every field is positive and pulls the border onto the lines, so that edges are straight"""
    g = np.stack([f(P) for f in fields], 1); ok = keep & (g[F].mean(1) > 0).all(1)
    for _ in range(3): # drop teeth: corners hanging on by one face
        F1 = F[ok]; cnt = np.bincount(F1.ravel(), minlength=len(P)); b = np.zeros(len(P), bool); b[bound(F1, 0).ravel()] = True; bad = ((cnt[F1] == 1) & b[F1]).sum(1) >= 2; i = np.where(ok)[0]; ok[i[bad]] = False
    F1 = F[ok]; u = np.unique(F1); mp = np.full(len(P), -1); mp[u] = np.arange(len(u)); P1 = P[u].copy(); F2 = mp[F1]; b = np.unique(bound(F2, 0)); N = vnormals(P1, F2)
    for f in fields:
        for _ in range(3):
            v = f(P1[b]); e = 1e-4; G = np.stack([(f(P1[b] + e * np.eye(3)[k]) - v) / e for k in range(3)], 1); G -= N[b] * (G * N[b]).sum(1, keepdims=True); near = np.abs(v) < .03; P1[b] -= (G * (v / np.maximum((G * G).sum(1), 1e-3))[:, None]) * near[:, None]
    return P1, F2, uv[ok], u, ok
def shell(B, fields, ease, smooth=14, parts=(2,)):
    """a panel lying `ease` (function of points, metres) off the body, refined once"""
    f, u, l = islands(); m = np.isin(l, parts); F = f[m]; uv = base.base()[1][u[m]] * 200.; ids = np.unique(F); mp = np.full(len(B.p.co), -1); mp[ids] = np.arange(len(ids)); F = mp[F]; P = B.p.co[ids]; F2, S = catmull(F, len(P)); P2 = S @ P; N2 = vnormals(P2, F2); W = S @ B.W[ids]; ed = (uv + np.roll(uv, -1, 1)) / 2; ce = uv.mean(1); uv2 = np.concatenate([np.stack([uv[:, i], ed[:, i], ce, ed[:, i - 1]], 1) for i in range(4)])
    e = ease(P2); P1, F1, uv1, u_, ok = cut(P2, F2, uv2, np.ones(len(F2), bool), fields); X = P1 + N2[u_] * e[u_][:, None]; L = lap(F1, len(X)); b = np.unique(bound(F1, 0)); fr = np.ones(len(X)); fr[b] = 0; L0_ = X.copy()
    for _ in range(smooth): d = L @ X - X; X = X + d * (fr * .6)[:, None]
    n = vnormals(X, F1); d = ((X - P1) * n).sum(1); X += n * np.maximum(e[u_] * .75 - d, 0)[:, None]; return Bag(P=X, F=F1, uv=uv1, W=W[u_], P0=P1, sk=np.zeros(len(F1), bool))
def skirt_rows(G, loop, rows, step, flare, uv0, front_gap=None):
    """sews a tube to a border loop: rows of `step` m going down, `flare` = outward per row. Returns nothing, extends G"""
    P = G.P; n = len(loop); c = P[loop].mean(0); d = P[loop] - c; d[:, 2] = 0; r = np.linalg.norm(d, axis=1, keepdims=True); d = d / r; base_ = P[loop]; new = [loop]; k = len(P); add = []; Lc = np.r_[0, np.cumsum(np.linalg.norm(base_ - np.roll(base_, -1, 0), axis=1))] * 100; F, U = [], []
    for j in range(1, rows + 1): add.append(base_ + d * flare(j * step)[:, None] - A(0, 0, j * step) if np.ndim(flare(j * step)) else base_ + d * flare(j * step) - A(0, 0, j * step)); new.append(np.arange(k, k + n)); k += n
    for j in range(rows):
        a, b = new[j], new[j + 1]; i = np.arange(n); i2 = (i + 1) % n; F.append(np.stack([a[i2], a[i], b[i], b[i2]], 1)); s0, s1 = Lc[i], Lc[i + 1]; t0, t1 = -j * step * 100, -(j + 1) * step * 100; U.append(np.stack([np.stack([s1, 0 * s1 + t0], 1), np.stack([s0, 0 * s0 + t0], 1), np.stack([s0, 0 * s0 + t1], 1), np.stack([s1, 0 * s1 + t1], 1)], 1) + A(uv0))
    G.P = np.concatenate([P, *add]); G.F = np.concatenate([G.F, *F]); G.uv = np.concatenate([G.uv, *U]); G.W = np.concatenate([G.W] + [G.W[loop]] * rows); G.sk = np.r_[G.sk, np.ones(len(U) * n, bool)]; G.P0 = np.concatenate([G.P0, *add]); return new
def trim(G, field):
    """cuts an existing panel along one more line"""
    P, F, uv, u, ok = cut(G.P, G.F, G.uv, np.ones(len(G.F), bool), [field]); G.P0 = G.P0[u] + (P - G.P[u]); G.P, G.F, G.uv = P, F, uv; G.W = G.W[u]; G.sk = G.sk[ok]; return G
def tie(F, P, along=None, K=(.95, .35, .10), slack=1.):
    """springs: threads, bias, bending. along (function of edge middles and directions) gives extra length"""
    n = len(P); e = adj(F, n); d1 = F[:, [0, 2]]; d2 = F[:, [1, 3]]; nb = {}; far = []
    o = edges(F); nxt = {} # bending: opposite corners across an edge
    fe = np.concatenate([F[:, [0, 1]], F[:, [1, 2]], F[:, [2, 3]], F[:, [3, 0]]]); op = np.concatenate([F[:, [3, 2]], F[:, [0, 3]], F[:, [1, 0]], F[:, [2, 1]]]); s = np.sort(fe, 1); q = np.lexsort((s[:, 1], s[:, 0])); s1 = s[q]; same = (s1[1:] == s1[:-1]).all(1); a, b = q[:-1][same], q[1:][same]; far = np.stack([op[a, 0], op[b, 1]], 1); ff = np.stack([op[a, 1], op[b, 0]], 1); flip = fe[a, 0] != fe[b, 0]; E3 = np.concatenate([np.where(flip[:, None], far, np.stack([op[a, 0], op[b, 0]], 1)), np.where(flip[:, None], ff, np.stack([op[a, 1], op[b, 1]], 1))])
    E = np.concatenate([e, d1, d2, E3]); k = np.r_[np.full(len(e), K[0]), np.full(len(d1) * 2, K[1]), np.full(len(E3), K[2])]; d = P[E[:, 1]] - P[E[:, 0]]; L = np.linalg.norm(d, axis=1) * slack
    if along is not None: L = L * along((P[E[:, 1]] + P[E[:, 0]]) / 2, d)
    r = np.random.default_rng(0).permutation(len(E)); return E[r], L[r], k[r]
def settle(B, G, pin, along=None, gap=.004, steps=110, K=(.95, .35, .10), under=None, iters=14, move=None, tree=None):
    t = tree or B.tree; N = B.N
    if under is not None: PP = np.concatenate([B.p.co] + [u.P for u in under]); FF = np.concatenate([B.F[~np.isin(B.l, (1, 3, 6))]] + [u.F + len(B.p.co) + sum(len(v.P) for v in under[:i]) for i, u in enumerate(under)]); N = vnormals(PP, FF); t = Tree(PP, FF)
    E, L, k = tie(G.F, G.P, along, K); G.P = G.P if move is None else move(G.P); G.P = drop(G.P, 1. - np.clip(pin, 0, 1), E, L, k, t, N, gap, steps, iters); L_ = lap(G.F, len(G.P)); G.P = G.P + (L_ @ G.P - G.P) * .35; return G
def grain(B, G, mode):
    """place on the woven cloth for every corner: straight down the body, along sleeves and legs"""
    P, F = G.P0, G.F; c = P[F].mean(1); sk = G.sk
    if mode == 'leg': a, r = leg(B, P); R = 8.6; s = a * R; t = P[:, 2] * 100; per = 2 * np.pi * R; part = np.where(c[:, 0] > 0, 1, 2)
    else: yc = np.interp(P[:, 2], [B.hip, B.waist, B.pl['chest'][2] + .2, B.neck[2]], [0, .015, .012, .02]); a = np.arctan2(P[:, 0], -(P[:, 1] - yc) * 1.25); R = 16.5; s = a * R; t = P[:, 2] * 100; per = 2 * np.pi * R; part = np.zeros(len(F), int)
    st = np.stack([s[F], t[F]], -1); st[..., 0] = _unwrap(st[..., 0], per)
    if mode != 'leg':
        w = G.W[:, [rig.names().index(n) for n in rig.names() if n[:9] in ('upper_arm', 'lower_arm') or n[:4] == 'hand']].sum(1); sl = (w[F].mean(1) > .56) & ~sk; tt, an, rr, La = arm(B, P); q = np.stack([(an * 6.6)[F], -(tt * La * 100)[F]], -1); q[..., 0] = _unwrap(q[..., 0], 2 * np.pi * 6.6); st[sl] = q[sl]; part[sl] = np.where(c[sl, 0] > 0, 1, 2)
    G.st = st; G.part = part; return G
def even_hem(G, new):
    """after hanging, the hem is cut level, as a dressmaker does"""
    P = G.P; h = P[new[-1], 2]; z = np.percentile(h, 35); r = len(new) - 1
    for j in range(1, r + 1): P[new[j], 2] += (z - h) * (j / r) ** 1.3
    return G
def _unwrap(a, per): m = a[:, :1]; return a - np.round((a - m) / per) * per
# ---------------------------------------------------------------- pieces laid on a garment
def surf(G):
    if 'tree' not in G: G.tree = Tree(G.P, G.F); G.N = vnormals(G.P, G.F); G.T = G.tree.T
    return G.tree
def on(G, Q, off):
    """nearest points on a garment, lifted"""
    f, w, c, d = surf(G).near(Q); n = nrm((G.N[G.T[f]] * w[..., None]).sum(1)); return c + n * np.reshape(off, (-1, 1)), n
def face_on(G, x, z, off, back=False):
    """points on the front (or back) at x, z"""
    x, z = np.ravel(x), np.ravel(z); s = 1 if back else -1; O = np.stack([x, np.full(len(x), s * .6), z], 1); t, f, uv = surf(G).ray(O, A(0, -s, 0), 1.2); bad = f < 0; P = O + A(0, -s, 0) * t[:, None]
    if bad.any() and not bad.all(): i = np.where(~bad)[0]; from scipy.spatial import cKDTree; k = cKDTree(np.stack([x[i], z[i]], 1)).query(np.stack([x[bad], z[bad]], 1))[1]; P[bad, 1] = P[i[k], 1]
    P2, n = on(G, P, off); return P2
def grid(P, nu, nv, kind=0, uv=None, st=None, thick=.0, st0=(0, 0), flip=False, name='', close=False):
    """a rectangular piece from (nv, nu) points, with real thickness: a turned-in edge all round"""
    P = np.asarray(P).reshape(nv, nu, 3); du = np.linalg.norm(np.diff(P, axis=1), axis=2).mean(0); dv = np.linalg.norm(np.diff(P, axis=0), axis=2).mean(1); s = np.r_[0, np.cumsum(du)] * 100; t = -np.r_[0, np.cumsum(dv)] * 100; i = np.arange(nu * nv).reshape(nv, nu); F = np.stack([i[1:, :-1], i[1:, 1:], i[:-1, 1:], i[:-1, :-1]], -1).reshape(-1, 4); S, T = np.meshgrid(s, t); q = np.stack([S, T], -1).reshape(-1, 2); X = P.reshape(-1, 3); N = vnormals(X, F)
    if flip: F = F[:, ::-1]; N = -N
    X0 = X; hem = np.minimum(np.minimum(S - s[0], s[-1] - S), np.minimum(t[0] - T, T - t[-1])).ravel()
    if thick and not close:
        b = np.concatenate([i[0], i[1:, -1], i[-1, -2::-1], i[-2:0:-1, 0]]); m = len(b); k = len(X); X = np.concatenate([X, X[b] - N[b] * thick]); F = np.concatenate([F, np.stack([b, np.arange(k, k + m), k + np.roll(np.arange(m), -1), np.roll(b, -1)], 1) if flip else np.stack([np.roll(b, -1), k + np.roll(np.arange(m), -1), np.arange(k, k + m), b], 1)]); out = np.concatenate([q, q[b] + nrm(q[b] - q.mean(0)) * .25]); q = out; hem = np.r_[hem, np.zeros(m)]
    return Bag(P=X, F=F, uv=q[F], st=q[F] + A(st0), kind=kind, hem=hem, name=name)
def ribbon(C, N, width, nu=5, kind=0, thick=.002, bulge=0., **k):
    """a band along a path C (m,3) with normals N; width scalar or per point"""
    T = nrm(np.gradient(C, axis=0)); S = nrm(np.cross(T, N)); u = np.linspace(-.5, .5, nu); w = np.broadcast_to(np.reshape(width, (-1, 1)), (len(C), 1)); P = C[:, None] + S[:, None] * (u[None] * w)[..., None] + N[:, None] * (bulge * (1 - (2 * u) ** 2))[None, :, None]; return grid(P, nu, len(C), kind, thick=thick, **k)
def button(c, n, r=.0055, kind=2, dome=.35, sides=12):
    """a sewn button: rim, dished middle"""
    n = nrm(n); a = nrm(np.cross(n, A(.1, .2, .97))); b = np.cross(n, a); th = np.linspace(0, 2 * np.pi, sides + 1)[:-1]; pr = [(1., 0), (1.0, .25), (.86, dome), (.62, dome * .72), (.02, dome * .66)]; P = np.concatenate([c + (np.cos(th)[:, None] * a + np.sin(th)[:, None] * b) * r * q + n * r * h for q, h in pr]); m = len(pr); i = np.arange(sides); j = (i + 1) % sides; F = np.concatenate([np.stack([k * sides + i, k * sides + j, (k + 1) * sides + j, (k + 1) * sides + i], 1) for k in range(m - 1)]); uv = np.concatenate([np.stack([np.cos(th), np.sin(th)], 1) * r * 100 * (q + .3 * (k == 0)) for k, (q, h) in enumerate(pr)]); return Bag(P=P, F=F, uv=uv[F], st=uv[F], kind=kind, hem=np.full(len(P), 9.), name='button')
def turned(G, d=.012, t=.0022):
    """folds every open edge of a panel inwards, so that cloth has thickness and a hem"""
    F, P = G.F, G.P; N = vnormals(P, F); e = bound(F, 0); b = np.unique(e); L = lap(F, len(P)); inn = nrm((L @ P - P)[b] + 1e-9); inn = nrm(inn - N[b] * (inn * N[b]).sum(1, keepdims=True)); k = len(P); m = np.full(len(P), -1); m[b] = np.arange(len(b)); P1 = P[b] - N[b] * t; P2 = P1 + inn * d - N[b] * t * .5; r1 = k + m; r2 = k + len(b) + m; F2 = np.concatenate([np.stack([e[:, 1], e[:, 0], r1[e[:, 0]], r1[e[:, 1]]], 1), np.stack([r1[e[:, 1]], r1[e[:, 0]], r2[e[:, 0]], r2[e[:, 1]]], 1)])
    cu = np.zeros((len(P), 2)); cs = np.zeros((len(P), 2)); cu[F.ravel()] = G.uv.reshape(-1, 2); cs[F.ravel()] = G.st.reshape(-1, 2); ie = {}; q = np.concatenate([F[:, [0, 1]], F[:, [1, 2]], F[:, [2, 3]], F[:, [3, 0]]]); fi = np.tile(np.arange(len(F)), 4); co = np.repeat([[0, 1], [1, 2], [2, 3], [3, 0]], len(F), 0); key = {(int(x), int(y)): (int(f), c) for (x, y), f, c in zip(q, fi, co)}; w = [key[(int(x), int(y))] for x, y in e]; fa = np.array([a for a, _ in w]); ca = np.array([c for _, c in w]); ua, ub = G.uv[fa, ca[:, 0]], G.uv[fa, ca[:, 1]]; sa, sb = G.st[fa, ca[:, 0]], G.st[fa, ca[:, 1]]; z = np.stack([ub, ua, ua, ub], 1); z2 = np.stack([sb, sa, sa, sb], 1)
    G.hem = np.r_[edge_cm(P, F), np.zeros(2 * len(b))]; G.P = np.concatenate([P, P1, P2]); G.F = np.concatenate([F, F2]); G.uv = np.concatenate([G.uv, z, z]); G.st = np.concatenate([G.st, z2, z2]); G.part = np.r_[G.part, G.part[fa], G.part[fa]]; G.pop('tree', None); G.lining = len(F2); return G
def edge_cm(P, F):
    e = adj(F, len(P)); w = np.linalg.norm(P[e[:, 0]] - P[e[:, 1]], axis=1); K = sp.coo_matrix((w, (e[:, 0], e[:, 1])), (len(P), len(P))).tocsr(); b = np.unique(bound(F, 0)); return dijkstra(K, False, b, min_only=True, limit=.12).clip(0, .12) * 100
def pack(pieces, pad=.8):
    """lays all pieces of a garment on one square sheet at the same scale; big ones first"""
    big = [q for q in pieces if q.name != 'button']; bt = [q for q in pieces if q.name == 'button']; it = sorted(big, key=lambda q: -np.ptp(q.uv[..., 1])); sz = [np.ptp(q.uv.reshape(-1, 2), 0) + pad for q in it] + ([A(3., 3.)] if bt else []); side = max(math.sqrt(sum(a * b for a, b in sz)) * 1.02, max(max(s) for s in sz))
    while True:
        sky = [(0., 0., side)]; pos = []; ok = True # skyline
        for w, h in sz:
            best = None
            for i in range(len(sky)):
                x = sky[i][0]; y = 0; r = x + w
                if r > side + 1e-6: continue
                for a, b, c in sky[i:]:
                    if a >= r: break
                    y = max(y, b)
                if y + h <= side and (best is None or y < best[1]): best = (x, y)
            if best is None: ok = False; break
            x, y = best; pos.append(best); ns = []
            for a, b, c in sky:
                e = a + c
                if e <= x or a >= x + w: ns.append((a, b, c)); continue
                if a < x: ns.append((a, b, x - a))
                if e > x + w: ns.append((x + w, b, e - x - w))
            ns.append((x, y + h, w)); sky = sorted(ns)
        if ok: break
        side *= 1.04
    for q, (x, y) in zip(it, pos): lo = q.uv.reshape(-1, 2).min(0); q.uvn = (q.uv - lo + A(x, y) + pad / 2) / side
    for q in bt: q.uvn = (q.uv + A(*pos[-1]) + 1.5) / side
    return side
def orient(B, ps):
    """turns every sewn-on piece so that its outside faces away from the body"""
    for q in ps:
        N = vnormals(q.P, q.F); f, w, c, d = B.tree.near(q.P, .4); ok = f >= 0; n = nrm((B.N[B.tree.T[f[ok]]] * w[ok][..., None]).sum(1)); 
        if q.name in ('cuff', 'turnup', 'knot', 'holster', 'grip', 'scarf'): n = nrm(q.P - q.P.mean(0))[ok] if q.name != 'scarf' or np.ptp(q.P[:, 1]) > .06 else n
        if (N[ok] * n).sum() < 0: q.F, q.uv, q.st = q.F[:, ::-1], q.uv[:, ::-1], q.st[:, ::-1]
    return ps
def join(pieces):
    """all pieces as one: P F uv st kind hem part"""
    side = pack(pieces); n = 0; o = Bag(P=[], F=[], uv=[], st=[], kind=[], hem=[], part=[])
    for q in pieces: o.P.append(q.P); o.F.append(q.F + n); n += len(q.P); o.uv.append(q.uvn); o.st.append(q.st); o.kind.append(np.full(len(q.F), q.get('kind', 0))); o.hem.append(q.hem); o.part.append(q.part if 'part' in q else np.full(len(q.F), 9))
    o = Bag({k: np.concatenate(v) for k, v in o.items()}); o.side = side; o.uvn = o.uv; o.nmain = len(pieces[0].P) if len(pieces[0].P) > 1500 else 0; o.nlin = pieces[0].get('lining', 0) if o.nmain else 0; return o
# ---------------------------------------------------------------- from the average body to a person
def plain_skin(p, B):
    """the person's skin with the torso smoothed as on the average body: cloth does not show what lies under it"""
    f = B.F; X = p.co.copy(); k = p.height / 1.75; j = p.bones; w = np.zeros(len(X)); w[np.unique(f[B.l == 2])] = 1; w *= ss(j['neck'][1][2] - .05 * k, j['neck'][1][2] - .12 * k, X[:, 2]) * ss(j['spine'][1][2] - .25 * k, j['spine'][1][2] - .1 * k, X[:, 2]) * (np.abs(X[:, 0]) < .17 * k); L = lap(f, len(X))
    for _ in range(26): X += (L @ X - X) * w[:, None] * .6
    n = vnormals(X, f); q = np.maximum(((p.co - X) * n).sum(1), 0)
    for _ in range(14): q = L @ q * .75 + q * .25
    return X + n * (q * 1.25)[:, None]
def fasten(B, G, k=20, legs=False):
    """how every point follows the body: a smooth mix of nearby skin, both for moving to another person and for bending"""
    from scipy.spatial import cKDTree
    l = B.l; use = np.unique(B.F[~np.isin(l, (1, 3, 6, 5, 8) if legs else (1, 3, 6))]); _, first = np.unique(np.round(B.p.co[use] / .013).astype(int), axis=0, return_index=True); use = use[np.sort(first)]; t = cKDTree(B.p.co[use]); d, i = t.query(G.P, k); w = np.exp(-(d / (d[:, :1] * .9 + .022)) ** 2); w /= w.sum(1, keepdims=True); G.M = sp.csr_matrix((w.ravel(), (np.repeat(np.arange(len(G.P)), k), use[i].ravel())), (len(G.P), len(B.p.co))); G.W = rig.limit(G.M @ B.W); return G
def clear(Y, L, body, under, gap=.0035, rounds=3, far=.055, cap=.022):
    """lifts cloth Y over everything already worn: from the nearest skin, straight out, past the outermost layer"""
    t, N = body[:2]; f, w, c, d = t.near(Y, .14); ok = f >= 0; n = np.zeros_like(Y); n[ok] = nrm((N[t.T[f[ok]]] * w[ok][..., None]).sum(1)); n = nrm(L @ (L @ n) + 1e-9); i = np.where(ok)[0]
    for r in range(rounds):
        need = np.zeros(len(Y))
        for u, UN in under:
            O = Y[i] + n[i] * far; h, g, uv = u.ray(O, -n[i], far + .05); hit = g >= 0; m = (UN[u.T[np.maximum(g, 0)]].mean(1) * n[i]).sum(1) > .15; need[i] = np.maximum(need[i], np.where(hit & m, far - h + gap, 0))
        need = np.minimum(need, cap); q = need.copy()
        co = L.tocoo()
        for _ in range(9): g_ = np.zeros(len(q)); np.maximum.at(g_, co.row, q[co.col]); q = np.maximum(q, g_ * .84) # a lifted edge fades out over a hand's breadth instead of making a step
        for _ in range(3): q = np.maximum(L @ q, need)
        for _ in range(2): q = np.maximum(L @ q, need * .97)
        Y = Y + n * q[:, None]
        if need.max() < .001: break
    return Y
def hug(X, body, under, gap=.0035, far=.07, most=.045):
    """aprons, braces and belts are drawn against what is worn below them; their own thickness is kept"""
    from scipy.spatial import cKDTree
    t, N = body[:2]; f, w, c, d = t.near(X, .2); ok = f >= 0; n = np.zeros_like(X); n[ok] = nrm((N[t.T[f[ok]]] * w[ok][..., None]).sum(1)); k = cKDTree(X).query(X, 24)[1]; n = nrm(n[k].mean(1) + 1e-9); d = np.full(len(X), -9.)
    for u, UN in under: h, g, uv = u.ray(X + n * far, -n, far * 2); m = (g >= 0) & ((UN[u.T[np.maximum(g, 0)]].mean(1) * n).sum(1) > .15); d = np.maximum(d, np.where(m, far - h + gap, -9.))
    none = d < -8; d[none] = 0; d = np.maximum(d, -most); q = d[k].max(1)
    for _ in range(3): q = q[k].mean(1)
    return X + n * np.maximum(q, np.where(none, -9., d - .002))[:, None]
def dress(G, B, p, body, gap=.003, under=(), reach=.06, cap=.022):
    """the garment on person p. body = (Tree of the skin, normals); under = garments already worn. What is sewn on moves with the cloth it is sewn to"""
    from scipy.spatial import cKDTree
    D_ = G.M @ (p.co - B.p.co); m = G.get('nmain', 0) or len(D_)
    if 'skirt' in G: # the way from the average body to this one is smooth across a skirt; thin thighs do not pinch it together in the middle
        L_ = lap(G.F, len(D_)); q_ = (G.skirt * .7)[:, None]
        for _ in range(90): D_ = D_ + (L_ @ D_ - D_) * q_
    X = G.P + D_; Y = X[:m].copy(); fa = G.F[(G.F < m).all(1)]; L = lap(fa, m); t, N, g = body[0], body[1], gap
    for r in range(2):
        f, w, c, d = t.near(Y, reach); ok = f >= 0; n = np.zeros_like(Y); n[ok] = nrm((N[t.T[f[ok]]] * w[ok][..., None]).sum(1)); s = ((Y - c) * n).sum(1); push = np.where(ok & (s < g) & (s > -reach * .85), g - s, 0); q = n * push[:, None]
        for _ in range(3 if r == 0 else 0): q2 = L @ q; q = np.where((np.linalg.norm(q2, axis=1) > np.linalg.norm(q, axis=1))[:, None], q2, q)
        Y = Y + q
    if under and gap > 0:
        Y = clear(Y, L, body, under, cap=cap, gap=.0035 if cap < .03 else .0065); e = m - G.get('nlin', 0)
        if e < m: j = cKDTree(G.P[:e]).query(G.P[e:m])[1]; Y[e:] = X[e:m] + (Y - X[:m])[j] # the turned-in edge goes where its edge goes
    if m == len(X): return Y
    d, i = cKDTree(G.P[:m]).query(G.P[m:], 4); w = 1 / (d + .002); w /= w.sum(1, keepdims=True); Z_ = X[m:] + ((Y - X[:m])[i] * w[..., None]).sum(1)
    return np.concatenate([Y, Z_])
def gusset(X, G, p, turns=110):
    """the cloth in the armpit may not lie folded upon itself: a raised arm would open the fold like a fan. It is drawn smooth between sleeve and side; what is sewn on goes along"""
    from scipy.spatial import cKDTree
    n = G.get('nmain', 0) or len(X); j = p.bones['upper_arm_l'][1]; k = p.height / 1.75; Y = X[:n].copy(); L = lap(G.F[(G.F < n).all(1)], n); w = np.exp(-((np.abs(Y[:, 0]) - j[0] - .012 * k) / (.078 * k)) ** 4 - ((Y[:, 2] - j[2] + .085 * k) / (.090 * k)) ** 4); e = np.unique(bound(G.F[(G.F < n).all(1)], 0)); e = e[np.abs(Y[e, 0]) > j[0] - .02]
    if len(e): w = w * ss(.012, .075, cKDTree(Y[e]).query(Y)[0] / k) # the end of a short sleeve keeps its shape
    w = np.where(w > .02, w, 0)[:, None]
    for _ in range(turns): Y = Y + (L @ Y - Y) * (.75 * w)
    D = Y - X[:n]; X = X.copy()
    if n < len(X): i = np.where(np.linalg.norm(X[n:] - np.stack([np.sign(X[n:, 0]) * j[0], np.full(len(X) - n, j[1]), np.full(len(X) - n, j[2] - .08 * k)], 1), axis=1) < .22 * k)[0] + n; X[i] += D[cKDTree(X[:n]).query(X[i])[1]] if len(i) else 0
    X[:n] = Y; return X
def rest_on(X, G, shoe):
    """trouser hems lie on the shoe in front instead of cutting through it"""
    from scipy.spatial import cKDTree
    X = X.copy(); m = G.nmain; hem = np.unique(bound(G.F[(G.F < m).all(1)], 0)) if False else np.where((np.arange(len(X)) < m) & (X[:, 2] < .12))[0]
    for s in (1, -1):
        h = hem[X[hem, 0] * s > 0]; 
        if not len(h): continue
        c = X[h].mean(0); a = np.arctan2(X[h, 0] - c[0], -(X[h, 1] - c[1])); bins = np.linspace(-np.pi, np.pi, 41); k = np.digitize(a, bins) - 1; low = np.array([X[h[k == b]][np.argmin(X[h[k == b], 2])] if (k == b).any() else c for b in range(40)]); t, f, _ = shoe.ray(low * A(1, 1, 0) + A(0, 0, .3), -Z, .3); top = np.where(f < 0, 0, .3 - t); need = np.clip(top + .004 - low[:, 2], 0, .020); need = np.maximum(need, .012 - low[:, 2]); q = np.r_[need[-4:], need, need[:4]]; q = np.array([q[i:i + 9].max() * .5 + q[i:i + 9].mean() * .5 for i in range(40)]); q = np.maximum(q, need); v = np.where((X[:, 0] * s > 0) & (X[:, 2] < .30))[0]; av = np.arctan2(X[v, 0] - c[0], -(X[v, 1] - c[1])); mid = (bins[1:] + bins[:-1]) / 2; X[v, 2] += np.interp(av, np.r_[mid - 2 * np.pi, mid, mid + 2 * np.pi], np.tile(q, 3)) * ss(.30, .05, X[v, 2])
    return X
