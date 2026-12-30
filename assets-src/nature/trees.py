"""Trees with modelled leaves. Run: tools/blender.sh assets-src/nature/trees.py <species|all> [variant] [--shot] [--noexport]"""
from surfaces import *

# ------------- sprays: unit twigs with leaves, growing along +x, up +z -------------
def twigline(rng, L, wob=.09, n=5, bend=0): return curve((0, 0, 0), (1, 0, 0), L, rng, n, wob, (0, 0, bend))
def sliver(a, b, w, C=(.3, 0, 1, .1), m=0):
    """One triangle twig for far foliage."""
    a = np.asarray(a, float); b = np.asarray(b, float); s = nz(np.cross(b - a, Z + .01)) * w; return make([a - s, a + s, b], [(0, 1, 2)], [(.4, 0), (.5, 0), (.45, .5)], C, m, np.tile(Z, (3, 1)))
def place(x, p, d, up, s): return xf(x, frames(np.asarray(d, float)[None], np.asarray(up, float)[None])[0], p, s)
def spray(rng, lf, L=.35, n=16, ls=(.07, .11), ang=(35, 80), droop=.1, tilt=.35, sub=3, start=.25, wood=0, r=.0022, cluster=1.6, pet=0., bend=0., lite=False):
    """lf: list of unit leaves (material 1). Leaves alternate and crowd toward the end of the twig and its side twigs."""
    out = []; main = twigline(rng, L, bend=bend); tw = [(main, r)]
    for k in range(sub): q, d = at(main, .25 + .6 * k / max(sub, 1)); s = 1 if k % 2 else -1; tw.append((curve(q, d * .75 + np.array([0, s * rng.uniform(.5, .9), rng.uniform(-.1, .35)]), L * rng.uniform(.4, .65), rng, 4, .1, (0, 0, bend)), r * .7))
    if lite: tw = [(c[[0, 2, -1]] if k == 0 else c[[0, -1]], x * 1.3) for k, (c, x) in enumerate(tw)]
    tot = sum(np.linalg.norm(np.diff(t[0], axis=0), axis=1).sum() for t in tw)
    for k, (c, rr) in enumerate(tw):
        ln = np.linalg.norm(np.diff(c, axis=0), axis=1).sum(); out.append(sliver(c[0], c[-1], rr) if lite else tube(c, np.linspace(rr, rr * .5, len(c)), 3, np.c_[np.linspace(0, .5, len(c)), np.zeros(len(c)), np.ones(len(c)), np.zeros(len(c))], wood, .12, cap=False)); m = max(2, round(n * ln / tot))
        for i in range(m):
            t = start * (k == 0) + (1 - start * (k == 0)) * ((i + .7) / m) ** (1 / cluster); q, d = at(c, t); a = math.radians(rng.uniform(*ang)) * (1 if i % 2 else -1) * (.35 if i == m - 1 else 1); side = nz(np.cross(Z, d)); dr = d * math.cos(a) + side * math.sin(a) + Z * (rng.normal(.1, .3) - droop); up = nz(Z + rng.normal(0, tilt, 3)); sz = rng.uniform(*ls)
            if pet: e = q + nz(dr) * sz * pet - Z * sz * pet * droop; lite or out.append(tube([q, e], [rr * .45, rr * .35], 3, (.3, 0, 1, .2), wood, .12, cap=False)); q = e; up = nz(Z + rng.normal(0, tilt * 1.6, 3)); dr = nz(dr) - Z * droop
            out.append(place(lf[rng.integers(len(lf))], q, dr, up, sz))
    return join(out)
def rhomb(W, c):
    P = np.array([(0, 0, 0), (.5, -W / 2, 0), (1, 0, -.05), (.5, W / 2, 0)]); q = np.array([(0, 0), (.5, -1), (1, 0), (.5, 1.)]); return make(P, [(0, 1, 2), (0, 2, 3)], np.c_[(c + .5 + q[:, 1] * .4) / 4, .51 + q[:, 0] * .48], np.c_[q[:, 0] * .1, 0 * P[:, 0], 0 * P[:, 0] + 1, q[:, 0]], 1)
def dia(W, c, t=.45, fold=.16, curl=.1):
    """Two triangle leaf folded on its midrib, for foliage far above the ground."""
    P = np.array([(0, 0, 0), (t, -W / 2, W * fold), (1, 0, -curl), (t, W / 2, W * fold)]); q = np.array([(0, 0), (t, -1), (1, 0), (t, 1.)]); return make(P, [(0, 1, 2), (0, 2, 3)], np.c_[(c + .5 + q[:, 1] * .34) / 4, .51 + q[:, 0] * .48], np.c_[q[:, 0] * .2, 0 * P[:, 0], 0 * P[:, 0] + 1, q[:, 0]], 1)
def compound(rng, lf, L=.3, pairs=5, ll=.1, sweep=55, wood=0, curlz=-.25, term=True, sc=lambda u: .7 + .5 * math.sin(math.pi * (.15 + .7 * u)), lite=False):
    c = curve((0, 0, 0), (1, 0, .1), L, rng, 5, .04, (0, 0, curlz)); out = [sliver(c[0], c[-1], .0012, m=wood) if lite else tube(c, np.linspace(.0016, .0008, 5), 3, (.3, 0, 1, .2), wood, .12, cap=False)]; cell = rng.integers(4)
    for i in range(pairs):
        p, d = at(c, .22 + .76 * i / pairs)
        for s in (-1, 1): a = math.radians(sweep + rng.normal(0, 7)) * s; out.append(place(lf[cell if rng.random() < .8 else rng.integers(4)], p, d * math.cos(a) + np.array([0, 1, 0]) * math.sin(a) - Z * rng.uniform(.05, .35), nz(Z + rng.normal(0, .25, 3)), ll * sc(i / pairs) * rng.uniform(.88, 1.1)))
    if term: p, d = at(c, .999); out.append(place(lf[cell], p, d - Z * .1, Z, ll))
    return join(out)
def on_twig(rng, subs, L, n, wood=0, r=.003, ang=(40, 75), droop=.1, s=(.8, 1.15), start=.15):
    """A twig carrying whole sub meshes (compound leaves), spiral arrangement."""
    c = twigline(rng, L); out = [tube(c, np.linspace(r, r * .5, 5), 3, np.c_[np.linspace(0, .5, 5), np.zeros(5), np.ones(5), np.zeros(5)], wood, .12, cap=False)]
    for i in range(n): q, d = at(c, start + (1 - start) * (i + .6) / n); a = math.radians(rng.uniform(*ang)) * (.3 if i == n - 1 else 1); ph = i * 2.4 + rng.normal(0, .3); side = np.array([0, math.cos(ph), math.sin(ph) * .7]); out.append(place(subs[rng.integers(len(subs))], q, d * math.cos(a) + side * math.sin(a) - Z * droop, nz(Z + rng.normal(0, .3, 3)), rng.uniform(*s)))
    return join(out)
def tuft(rng, n=70, L=(.14, .2), spread=(8, 75), w=.0028, r=.007, stem=.12, lite=False):
    """Loblolly shoot: needles in a brush round the last centimetres of a twig."""
    c = twigline(rng, stem, .06, 4, .3); out = [tube(c[[0, -1]] if lite else c, [r, r * .7] if lite else np.linspace(r, r * .7, 4), 3 if lite else 4, (.4, 0, 1, 0), 0, .12, cap=False)]; P = []; F = []; U = []; N = []; C = []
    for i in range(n):
        t = rng.random() ** .7; q, d = at(c, .15 + .84 * t); a = math.radians(spread[1] + (spread[0] - spread[1]) * t ** 1.3 + rng.normal(0, 9)); ph = rng.random() * 6.28; s = nz(np.cross(d, [0, 0, 1.])); o = np.cross(s, d); ra = s * math.cos(ph) + o * math.sin(ph); dr = d * math.cos(a) + ra * math.sin(a); l = rng.uniform(*L); b = nz(np.cross(dr, rng.normal(0, 1, 3))) * w / 2; k = len(P); m = q + dr * l * .55; e = q + nz(dr + d * .25 - Z * .16) * l; cu = (rng.integers(4) if rng.random() < .35 else rng.integers(3)) / 4 + .125
        if lite: P += [q - b, q + b, e]; F += [(k, k + 1, k + 2)]; N += [nz(ra * .8 + Z * .5)] * 3; U += [(cu - .08, .52), (cu + .08, .52), (cu, .97)]; C += [(.4, 0, 1, 0)] * 2 + [(.6, 0, 1, 1)]; continue
        P += [q - b, q + b, m + b, m - b, e]; F += [(k, k + 1, k + 2), (k, k + 2, k + 3), (k + 3, k + 2, k + 4)]; nn = nz(ra * .8 + Z * .5); N += [nn] * 5; U += [(cu - .08, .52), (cu + .08, .52), (cu + .08, .78), (cu - .08, .78), (cu, .97)]; C += [(.4, 0, 1, 0)] * 2 + [(.5, 0, 1, .5)] * 2 + [(.6, 0, 1, 1)]
    out.append(make(P, F, U, np.array(C), 1, np.array(N)))
    return join(out)
def cypspray(rng, L=.22, n=9, ll=.018, m=13):
    """Bald cypress: flat feathery branchlets with two ranks of tiny leaflets."""
    c = twigline(rng, L, .08, 5, -.4); out = [tube(c, np.linspace(.002, .001, 5), 3, (.3, 0, 1, 0), 0, .12, cap=False)]; P = []; F = []; U = []; N = []; C = []; brs = [c]
    for i in range(n): q, d = at(c, .1 + .85 * i / n); s = 1 if i % 2 else -1; brs.append(curve(q, d * .7 + np.array([0, s * .8, rng.uniform(-.15, .25)]), L * rng.uniform(.35, .6), rng, 4, .06, (0, 0, -.5)))
    for bi, b in enumerate(brs[1:] + [c]):
        cu = (rng.integers(4) if rng.random() < .3 else rng.integers(3)) / 4 + .125
        for i in range(m):
            q, d = at(b, (i + .5) / m); side = nz(np.cross(Z + .2 * np.sin(bi), d)); l = ll * (1 - .5 * abs(i / m - .4))
            for s in (-1, 1): e = q + (d * .45 + side * s) * l * 1.15 - Z * l * .2; k = len(P); v = d * l * (.2 if m > 9 else .3); P += [q - v, q + v, e]; F += [(k, k + 1, k + 2) if s < 0 else (k + 1, k, k + 2)]; N += [nz(Z + d * .1)] * 3; U += [(cu - .06, .55), (cu + .06, .55), (cu, .9)]; C += [(.4, 0, 1, .3)] * 2 + [(.5, 0, 1, 1)]
    out.append(make(P, F, U, np.array(C), 1, np.array(N))); return join(out)
def mosshang(rng, L=.8, n=26, w=.007, m=2):
    """Spanish moss: tangled hanging strands with side curls, material m."""
    out = []
    for i in range(n):
        l = L * rng.uniform(.25, 1) * (1 if i % 3 else 1.1); k = max(4, int(l / .085)); p = np.array([rng.normal(0, .07), rng.normal(0, .07), rng.uniform(0, .05)]); c = curve(p, (rng.normal(0, .3), rng.normal(0, .3), -1), l, rng, k + 1, .32, (0, 0, -5)); cu = rng.integers(4) / 4 + .125; sd = nz(np.cross(np.gradient(c, axis=0), rng.normal(0, 1, 3))) * w / 2 * np.linspace(1.2, .5, k + 1)[:, None]; P = np.concatenate([c - sd, c + sd]); v = np.linspace(.52, .97, k + 1); F = [(j, j + 1, j + k + 2, j + k + 1) for j in range(k)]; t = np.linspace(0, 1, k + 1); out.append(make(P, F, np.c_[np.r_[np.full(k + 1, cu - .09), np.full(k + 1, cu + .09)], np.r_[v, v]], np.c_[np.r_[t, t] * .6, np.zeros(2 * k + 2), np.ones(2 * k + 2), np.r_[t, t]], m, nz(np.r_[c, c] * [1, 1, 0] + [0, 0, .3])))
        for j in range(1, k, 1):
            q = c[j]; e = q + np.array([rng.normal(0, .045), rng.normal(0, .045), -rng.uniform(.01, .07)]); b = nz(rng.normal(0, 1, 3)) * w * .4; g = (q + e) / 2 + rng.normal(0, .012, 3); out.append(make([q - b, q + b, g + b * .8, e], [(0, 1, 2), (0, 2, 3)], [(cu - .07, .6), (cu + .07, .6), (cu + .05, .7), (cu, .9)], np.array([(t[j] * .6, 0, 1, t[j])] * 4), m, np.tile(nz(q * [1, 1, 0] + [0, 0, .3]), (4, 1))))
    return join(out)
def ball(r, seg=8, m=0, sq=(1, 1, 1), uv=(.1, .1), C=(.6, 0, 1, .6), bumps=0., rng=None):
    a, b = np.meshgrid(np.linspace(0, np.pi, seg // 2 + 1), np.linspace(0, 2 * np.pi, seg + 1), indexing='ij'); D = np.stack([np.sin(a) * np.cos(b), np.sin(a) * np.sin(b), np.cos(a)], -1).reshape(-1, 3); w = seg + 1; F = [(i * w + j, (i + 1) * w + j, (i + 1) * w + j + 1, i * w + j + 1) for i in range(seg // 2) for j in range(seg)]; return make(D * r * np.array(sq), F, np.c_[b.ravel() / 6.283 * uv[0], 1 - a.ravel() / np.pi * uv[1]], C, m, D)

# ------------- crown envelopes -------------
def crown(rng, n, c, rad, clusters=40, cs=.16, shell=.55, cut=None, flat=0., low=-.35):
    """Points in an ellipsoid, gathered into foliage masses. shell: how far out masses sit. cut(p)->keep."""
    c = np.asarray(c, float); rad = np.asarray(rad, float); D = nz(rng.normal(0, 1, (clusters, 3))); D[:, 2] = np.where(D[:, 2] < low, -D[:, 2] * .6, D[:, 2]); R = rng.uniform(shell, 1, (clusters, 1)) ** .6; K = D * R * (1 - cs * .8); w = rng.uniform(.5, 1.6, clusters); i = rng.choice(clusters, n, p=w / w.sum()); P = K[i] + rng.normal(0, cs, (n, 3)) * w[i][:, None] ** .4 * np.array([1, 1, .7]); P = P[np.linalg.norm(P, axis=1) < 1.04]
    if flat: P[:, 2] = np.where(P[:, 2] > 0, P[:, 2] * (1 - flat), P[:, 2])
    P = c + P * rad; return P[cut(P)] if cut else P
def trunkline(rng, base, top, n, sway=.2, lean=(0, 0)):
    t = np.linspace(0, 1, n)[:, None]; b = np.asarray(base, float); e = np.asarray(top, float); w = np.sin(t * np.pi * rng.uniform(.8, 1.5)) * rng.normal(0, sway, 3) + np.sin(t * np.pi * rng.uniform(2, 3.4)) * rng.normal(0, sway * .4, 3); w[:, 2] = 0; return b + (e - b) * t + w

def rootflare(k=.7, h=.45, lobes=5, sharp=1.5, deep=.0):
    def f(z, a, lb):
        q = (.5 + .5 * np.cos(a * lobes + lb * 20 + .6 * np.sin(a * 2 + lb * 9))) ** sharp; e = np.exp(-np.clip(z, 0, None) / h); return 1 + k * e * (.35 + 1.1 * q) - deep * np.exp(-np.clip(z, 0, None) / (h * 3)) * (1 - q)
    return f
def roots(rng, r, n=7, L=2.2, mats=0, tile=.8, H=None):
    out = []
    for i in range(n):
        a = i / n * 6.283 + rng.normal(0, .25); d = np.array([math.cos(a), math.sin(a), 0]); l = L * rng.uniform(.45, 1.1); l *= .8; c = curve(d * r * .7 + Z * r * .2, d - Z * .35, l, rng, 12, .13); s = np.linspace(0, 1, 12); c[:, 2] = r * .16 * np.exp(-s * 5) - .03 - s * s * .16 - .025 * np.sin(s * 9 + i); rr = r * .25 * (1 - s) ** .7 + .012; f = np.linspace(0, 1, 40); q = np.stack([np.interp(f, s, c[:, k]) for k in range(3)], -1); out.append(tube(q, np.interp(f, s, rr), 14, (0, .5, 1, 0), mats, tile, disp=(lambda P, A, v, u: (sample(H, u, v) - .6) * .014) if H is not None else None))
    return join(out)

def foliate(rng, S, T, rmax, count, scale=(.8, 1.2), outward=.5, up=.25, side=.8, uprand=.35, zmin=0, far=None, znear=3.6):
    """Sprays on thin nodes: every terminal gets some, the rest is spread along the twigs. Below znear the detailed templates T, above it the light ones."""
    i, p, d, w, g = tips(S, rmax, zmin=zmin); term = np.array([S['main'][k] < 0 for k in i]); wt = np.where(term, 1.6, 1.); mass = rng.random(4096)[(S['limb'][i] * 4095).astype(int)] * .5 + .75; n = rng.poisson(wt * mass * max(count - term.sum(), 0) / (wt * mass).sum()) + term; k = np.repeat(np.arange(len(i)), n); c = np.array([0, 0, S['P'][:, 2].max() * .55]); first = np.r_[True, k[1:] != k[:-1]] & term[k]
    q = p[k] - d[k] * (rng.random((len(k), 1)) * .3) * (~first)[:, None]; o = nz(q - c); dr = nz(d[k] * np.where(first, 1.3, .45)[:, None] + o * outward + rng.normal(0, 1, (len(k), 3)) * np.where(first, .15, side)[:, None] + Z * up); U = nz(Z + rng.normal(0, uprand, (len(k), 3)) + o * .25); R = frames(dr, U); ao = .3 + .7 * occl(q); sc = rng.uniform(*scale, len(k)); ph = g[k] + rng.normal(0, .03, len(k)); near = q[:, 2] < znear if far else np.ones(len(k), bool); out = []
    for t, s in ((T, near), (far, ~near)):
        if s.any(): out.append(scatter(t, rng.integers(0, len(t), s.sum()), R[s], q[s], sc[s], w[k][s], ph[s], ao[s]))
    print('  sprays', len(k), 'near', int(near.sum()), 'terminals', int(term.sum())); return join(out), q
def trunk_ucx(S, zs=(0, 3), n=8, r=None):
    P, main, rr = S['P'], S['main'], S['r']; ch = [0]
    while main[ch[-1]] >= 0: ch.append(main[ch[-1]])
    C = P[ch]; out = []
    for a, b in zip(zs, zs[1:]):
        ia, ib = np.argmin(abs(C[:, 2] - a)), np.argmin(abs(C[:, 2] - b))
        if ib > ia: out.append(prism((C[ia], C[ib]), rr[ch[ia]] * 1.05, rr[ch[ib]] * 1.05, n))
    return out

# ------------- species -------------
def live_oak(rng, v):
    H, W, R = {'young': (6, 3.2, .13), 'mature': (10.5, 7.2, .42), 'old': (12.5, 10.5, .72)}[v]; fine = v != 'old'; bark = ['bark_live_oak', 'young_dark', 'leaf_live_oak'] + (['moss'] if v == 'old' else [])
    split = {'young': 1.6, 'mature': 1.9, 'old': 1.7}[v]; tr = [(trunkline(rng, (0, 0, -.3), (rng.normal(0, .25), rng.normal(0, .25), split), 8, .08), -1)]; nl = {'young': 3, 'mature': 4, 'old': 6}[v]
    for i in range(nl):   # great limbs that leave low, dip and rise again
        a = i / nl * 6.283 + rng.normal(0, .3); d = np.array([math.cos(a), math.sin(a), 0]); reach = W * rng.uniform(.45, .68); rise = H * rng.uniform(.18, .46) if i % 3 else H * .52; t = np.linspace(0, 1, 14)[1:, None]; c = tr[0][0][-1] + d * reach * t ** .95 + Z * (rise * t ** (1.3 if v == 'old' else .9) - .5 * (v == 'old') * np.sin(t * 3.14) * (i % 2)); c += np.cumsum(rng.normal(0, .06, c.shape), 0); tr.append((c, 7))
    A = crown(rng, {'young': 700, 'mature': 2600, 'old': 4200}[v], (0, 0, H * .52), (W, W * rng.uniform(.86, 1), H * .46), {'young': 16, 'mature': 48, 'old': 80}[v], .13 if v != 'young' else .2, .6, lambda p: p[:, 2] > np.maximum(H * .24, 1.7 - .06 * np.hypot(p[:, 0], p[:, 1])), .1); pos, par = tree(rng, tr, A, .27, 2.4, .42, (0, 0, .02), .32)
    S = finish(pos, par, .0045, R, 2.15, 3, .22 if v != 'young' else .1, .5, rng, .5); hb = height('bark_live_oak'); fl = rootflare(.55, .4 * R / .4, 5); w = skin(S, .024 if fine else .036, .8, hb, .024, fl, .03, dr=.09 if fine else .16)
    L = [fan(SH['live_oak'], .42, c, .12, rng.uniform(-.12, .16)) for c in range(4) for _ in range(2)]; T = [spray(rng, L, .34, 26, (.07, .105), tilt=.55, sub=4, r=.0024, cluster=1.3) for _ in range(12)]
    D = [dia(.52, c, .5, .12, rng.uniform(-.1, .14)) for c in range(4) for _ in range(2)]; far = [spray(rng, D, .36, 34, (.085, .13), tilt=.5, sub=4, r=.0024, cluster=1.25, lite=True) for _ in range(14)]
    f, q = foliate(rng, S, T_(T), .0085, {'young': 420, 'mature': 4300, 'old': 5000}[v], (.9, 1.3) if v != 'old' else (1.05, 1.45), .5, .2, side=.9, far=T_(far), znear=4.4); parts = [w, f]
    if v != 'young': parts.append(roots(rng, R * 1.5, 7, 2.6 * R / .5, 0, .8, hb))
    if v == 'old': parts.append(hangmoss(rng, S, 150, .9, 3))
    return join(parts), bark, S, 'broadleaf evergreen shade'
def xm(T, mp):
    """Remap material indices of templates."""
    out = []
    for t in T: a = t.m.copy(); [a.__setitem__(t.m == k, v) for k, v in mp.items()]; out.append(M(t.p, t.n, t.u, t.c, t.f, a))
    return out
def hangmoss(rng, S, n, L, m, rr=(.012, .12), zmin=2.2):
    i = np.nonzero((S['r'] > rr[0]) & (S['r'] < rr[1]) & (S['P'][:, 2] > zmin))[0]; seeds = S['P'][rng.choice(i, 14)]; d = np.min(np.linalg.norm(S['P'][i][:, None] - seeds[None], axis=2), 1); i = rng.choice(i, min(n, len(i)), False, p=np.exp(-d) / np.exp(-d).sum()); T = [mosshang(rng, L * s, 16, m=m) for s in (.5, .8, 1, 1.4)]; R = np.stack([rotz(a) for a in rng.random(len(i)) * 6.28]); return scatter(T, rng.integers(0, 4, len(i)), R, S['P'][i] - Z * S['r'][i][:, None] * .6, rng.uniform(.7, 1.2, len(i)), S['flex'][i], S['limb'][i], np.full(len(i), .8))
def post_oak(rng, v):
    H, W, R = {'young': (6, 2.1, .1), 'mature': (12, 4.6, .27), 'old': (14.5, 6.2, .42)}[v]; tr = [(trunkline(rng, (0, 0, -.3), (rng.normal(0, .45), rng.normal(0, .45), H * .66), 26, .11), -1)]; A = crown(rng, {'young': 500, 'mature': 2100, 'old': 2900}[v], (0, 0, H * .57), (W, W * .92, H * .43), {'young': 18, 'mature': 46, 'old': 62}[v], .13, .45, lambda p: p[:, 2] > np.maximum(H * .19, 1.6), low=-.85)
    pos, par = tree(rng, tr, A, .29, 2.6, .5, (0, 0, -.02), .5); S = finish(pos, par, .006, R, 2.1, 1, .2, .8, rng, .3, np.linspace(R, R * .16, 26), 26); hb = height('bark_post_oak'); w = skin(S, .024, .8, hb, .03, rootflare(.4, .35, 5), .03)
    L = [leafmesh(SH['post_oak'], (.32, .42, .60, .76, .88), True, .12, rng.uniform(0, .2), cell=c, W=.78) for c in range(4)]; L2 = [fan(SH['post_oak'], .78, c, .12, .12, (.42, .64)) for c in range(4)]; T = [spray(rng, L + L2 * 2, .30, 13, (.10, .17), (30, 85), .15, .45, 2, r=.0032, cluster=2.4) for _ in range(12)]
    D = [dia(.72, c, .62, .1, .12) for c in range(4)] + L2; far = [spray(rng, D, .32, 17, (.12, .19), (30, 85), .15, .45, 2, r=.0032, cluster=2., lite=True) for _ in range(14)]
    f, q = foliate(rng, S, T_(T), .0115, {'young': 420, 'mature': 3600, 'old': 4700}[v], (.85, 1.25), .5, .2, far=T_(far), znear=4.2); parts = [w, f] + ([roots(rng, R * 1.35, 5, 1.2, 0, .8, hb)] if v != 'young' else []); return join(parts), ['bark_post_oak', 'young_grey', 'leaf_post_oak'], S, 'broadleaf dry upland'
def cottonwood(rng, v):
    H, W, R = {'young': (9, 2.2, .11), 'mature': (19, 5.6, .42), 'old': (24, 8.2, .75)}[v]; fork = H * .24; tr = [(trunkline(rng, (0, 0, -.3), (rng.normal(0, .3), rng.normal(0, .3), fork), 12, .15), -1)]; nl = 1 if v == 'young' else 3 + (v == 'old')
    for i in range(nl): a = i / nl * 6.283 + rng.normal(0, .3); d = np.array([math.cos(a), math.sin(a), 0]) * (W * (.42 if nl > 1 else .05)); top = np.array([0, 0, H * rng.uniform(.68, .82)]) + d; pi = 11 - 2 * i; b = tr[0][0][pi]; t = np.linspace(0, 1, 30)[1:, None]; c = b + (top - b) * np.c_[t ** .8, t ** .8, t]; c += np.cumsum(rng.normal(0, .035 if v != 'young' else .012, c.shape), 0); tr.append((c, pi))
    A = crown(rng, {'young': 550, 'mature': 2300, 'old': 3300}[v], (0, 0, H * .58), (W, W * .9, H * .43), {'young': 20, 'mature': 54, 'old': 74}[v], .11, .4, lambda p: p[:, 2] > H * .2, low=-.85); pos, par = tree(rng, tr, A, .32, 3, .55, (0, 0, .12), .28)
    S = finish(pos, par, .0055, R, 2.2, 2, .15, .5, rng, .35); hb = height('bark_cottonwood'); w = skin(S, .026 if v != 'old' else .034, 1.1, hb, .045 * min(1, R / .4), rootflare(.45, .5, 5), .035, dr=.1)
    L = [leafmesh(SH['cottonwood'], (.08, .26, .6), True, .10, rng.uniform(-.05, .15), cell=c, W=.98) for c in range(4)] + [fan(SH['cottonwood'], .98, c, .1, .08, (.16, .55)) for c in range(4)] * 3; T = [spray(rng, L, .36, 15, (.085, .125), (35, 85), .5, .55, 3, r=.0028, cluster=1.4, pet=.55, bend=-.3) for _ in range(12)]
    D = [dia(1.0, c, .19, .08, .1) for c in range(4)]; far = [spray(rng, D, .4, 21, (.09, .135), (35, 85), .5, .55, 3, r=.0028, cluster=1.3, pet=.55, bend=-.3, lite=True) for _ in range(14)]
    f, q = foliate(rng, S, T_(T), .0105, {'young': 750, 'mature': 5600, 'old': 6600}[v], (.9, 1.3), .45, .05, far=T_(far), znear=6.5); parts = [w, f] + ([roots(rng, R * 1.4, 6, 2., 0, 1.1, hb)] if v != 'young' else []); return join(parts), ['bark_cottonwood', 'young_grey', 'leaf_cottonwood'], S, 'broadleaf riverside'
def pecan(rng, v):
    H, W, R = {'mature': (17, 5.8, .36), 'old': (21, 8, .55)}[v]; fork = H * .2; tr = [(trunkline(rng, (0, 0, -.3), (0, 0, fork), 11, .1), -1)]; nl = 4
    for i in range(nl): a = i / nl * 6.283 + rng.normal(0, .25); d = np.array([math.cos(a), math.sin(a), 0]) * W * .5; pi = 10 - 2 * i; b = tr[0][0][pi]; t = np.linspace(0, 1, 30)[1:, None]; top = d + Z * H * rng.uniform(.66, .8); c = b + (top - b) * np.c_[t ** .85, t ** .85, t]; c += np.cumsum(rng.normal(0, .03, c.shape), 0); tr.append((c, pi))
    A = crown(rng, 2100 if v == 'mature' else 2900, (0, 0, H * .56), (W, W * .95, H * .44), 60, .115, .42, lambda p: p[:, 2] > H * .17, low=-.85); pos, par = tree(rng, tr, A, .33, 3, .6, (0, 0, .1), .25); S = finish(pos, par, .006, R, 2.2, 3, .12, .4, rng, .5); hb = height('bark_pecan'); w = skin(S, .025 if v != 'old' else .034, .9, hb, .022, rootflare(.4, .45, 6), .035, dr=.09 if v != 'old' else .13)
    L = [kite(.36, c, .4, .1, .16) for c in range(4)]; cm = [compound(rng, L, .27, 5, .115) for _ in range(6)]; T = [on_twig(rng, cm, .28, 7, droop=.25) for _ in range(10)]; D = [dia(.42, c, .42, .1, .16) for c in range(4)]; cm = [compound(rng, D, .29, 5, .125, lite=True) for _ in range(6)]; far = [on_twig(rng, cm, .3, 7, droop=.25) for _ in range(10)]; f, q = foliate(rng, S, T_(T), .0115, 2100 if v == 'mature' else 2500, (.9, 1.3), .4, .1, far=T_(far), znear=5.5); return join([w, f, roots(rng, R * 1.35, 6, 1.6, 0, .9, hb)]), ['bark_pecan', 'young_grey', 'leaf_pecan'], S, 'broadleaf nut farmyard'
def mesquite(rng, v):
    H, W, R = {'shrub': (2.4, 1.9, .06), 'mature': (5.2, 3.9, .15), 'old': (7, 5, .24)}[v]; tr = []; ns = {'shrub': 6, 'mature': 3, 'old': 2}[v]; n0 = 0
    for i in range(ns):
        a = i / ns * 6.283 + rng.normal(0, .4); d = np.array([math.cos(a), math.sin(a), 0]); c = curve(d * R * (.4 if ns > 2 else .2) - Z * .2, d * rng.uniform(.3, .75) + Z, H * .55, rng, 13, .16, d * .4 + Z * .3); tr.append((c, -1 if i == 0 else 0)) 
    A = crown(rng, {'shrub': 500, 'mature': 1300, 'old': 1500}[v], (0, 0, H * .64), (W, W * .9, H * .37), {'shrub': 16, 'mature': 34, 'old': 44}[v], .15, .5, lambda p: p[:, 2] > H * .26); pos, par = tree(rng, tr, A, .2, 2, .32, (0, 0, .0), .55); S = finish(pos, par, .0035, R, 2.2, 1, .2, 1.3, rng, .45); hb = height('bark_mesquite'); w = skin(S, .02 if v != 'old' else .026, .6, hb, .016, rootflare(.3, .2, 4), .018, dr=.06 if v != 'old' else .09)
    L = [rhomb(.26, c) for c in range(4)]; pin = [compound(rng, L, .13, 8, .038, 72, sc=lambda u: 1, term=False, lite=True) for _ in range(4)]
    cm = []
    for k in range(5): cm.append(join([tube([(0, 0, 0), (.035, 0, .004)], [.0011, .0009], 3, (0, 0, 1, 0), 0, .12, cap=False)] + [xf(pin[rng.integers(4)], rotz(s * rng.uniform(.3, .5)), (.035, 0, .004)) for s in (-1, 1)]))
    T = []
    for k in range(10):
        t = on_twig(rng, cm, .26, 7, droop=.3, r=.0024); th = []
        for j in range(5): q = np.array([.05 * j + .03, 0, 0]); d = nz([.3, rng.normal(0, 1), rng.normal(0, 1)]); th.append(sliver(q, q + d * .03, .0014))
        T.append(join([t] + th))
    f, q = foliate(rng, S, T_(T), .0068, {'shrub': 260, 'mature': 1000, 'old': 1000}[v], (1., 1.5) if v != 'old' else (1.2, 1.8), .4, .05); return join([w, f]), ['bark_mesquite', 'young_red', 'leaf_mesquite'], S, 'thorny dry plains'
def loblolly(rng, v):
    H, W, R, cb = {'young': (7, 1.9, .085, .12), 'mature': (21, 3.3, .23, .52), 'old': (28, 4.6, .36, .56)}[v]; n = int(H / .33); tl = trunkline(rng, (0, 0, -.3), (rng.normal(0, .3), rng.normal(0, .3), H * .97), n, .12); A = []
    nb = {'young': 34, 'mature': 40, 'old': 44}[v]
    for i in range(nb):   # foliage clouds at branch ends, stacked irregularly
        t = (i + rng.random()) / nb; z = H * (cb + (.99 - cb) * t); prof = (1 - t) ** .75 * 1.02 + .08 if v == 'young' else math.sin(math.pi * min(1, .22 + .8 * t)) ** .7 * (1.0 - .35 * t) + .05; a = i * 2.4 + rng.normal(0, .4); r = W * prof * rng.uniform(.6, 1.05); c = np.array([math.cos(a) * r, math.sin(a) * r, z + r * (.22 if v != 'old' else .1)]); s = W * (.16 if v != 'young' else .17); k = {'young': 9, 'mature': 26, 'old': 34}[v]; A.append(c + rng.normal(0, 1, (k, 3)) * [s, s, s * .55]); A.append(c * [.55, .55, 1] - Z * r * .1 + rng.normal(0, s * .5, (3, 3)))
    A = np.concatenate(A); pos, par = tree(rng, [(tl, -1)], A, .3, 2.2, .42, (0, 0, .05), .22); taper = R * (1 - np.linspace(0, 1, n)) ** .75 + .012; S = finish(pos, par, .0055, R, 2.4, 2, .0, .5, rng, .25, taper, n); S['r'][n:] = np.minimum(S['r'][n:], R * .33); hb = height('bark_loblolly'); w = skin(S, .022, 1.25, hb, .024 * min(1, R / .2), rootflare(.28, .3, 5), .02)
    T = [tuft(rng, 46, (.15, .21), r=.005) for _ in range(12)]; far = [tuft(rng, 54, (.18, .26), r=.005, w=.0056, lite=True) for _ in range(12)]; f, q = foliate(rng, S, T_(T), .0125, {'young': 800, 'mature': 5600, 'old': 7600}[v], (.9, 1.25), .2, .45, side=.6, uprand=.6, far=T_(far)); parts = [w, f]
    # cones and dead lower stubs
    co = pinecone(rng); i, p, d, wd, g = tips(S, .009); j = rng.choice(len(i), {'young': 4, 'mature': 40, 'old': 60}[v]); parts.append(scatter([co], np.zeros(len(j), int), frames(nz(rng.normal(0, 1, (len(j), 3)) - Z * .6), rng.normal(0, 1, (len(j), 3))), p[j], np.full(len(j), 1.), wd[j], g[j]))
    if v != 'young':
        for i in range(16): z = H * rng.uniform(.18, cb); a = rng.random() * 6.28; k = np.argmin(abs(tl[:, 2] - z)); parts.append(tube(curve(tl[k], (math.cos(a), math.sin(a), rng.uniform(-.25, .2)), rng.uniform(.4, 1.5), rng, 6, .12), np.linspace(.022, .006, 6), 6, (.05, .3, .8, 0), 1, .2))
    return join(parts), ['bark_loblolly', 'young_red', 'leaf_pine'], S, 'conifer pine woods'
def T_(T): return xm(T, {0: 1, 1: 2})
def pinecone(rng, L=.09, m=1):
    out = [ball(.016, 6, m, (1, 1, 2.6))]; n = 46
    for i in range(n):
        t = (i + .5) / n; a = i * 2.4; r = .030 * math.sin(math.pi * (.12 + .8 * t)) ** .7 + .004; z = -L / 2 + L * t; d = np.array([math.cos(a), math.sin(a), .55]); s = nz(np.cross(d, Z)) * .0085; b = np.array([math.cos(a) * r * .35, math.sin(a) * r * .35, z]); e = b + d * r * .75; q = nz(np.cross(s, d)) * .003; out.append(make([b, e - s, e + s, e + d * .004 - Z * .004, e + q], [(0, 1, 4), (0, 4, 2), (1, 3, 4), (4, 3, 2), (0, 2, 3), (0, 3, 1)], [(.1, .1), (.12, .16), (.16, .16), (.14, .2), (.14, .18)], (.5, 0, 1, .3), m))
    return xf(join(out), np.array([[0, 0, 1.], [0, 1, 0], [-1, 0, 0]]), (L * .5, 0, 0))
def cypress(rng, v):
    H, W, R, cb = {'young': (8, 1.6, .14, .12), 'mature': (19, 3.2, .42, .38), 'old': (25, 5.6, .8, .5)}[v]; n = int(H / .33); tl = trunkline(rng, (0, 0, -.4), (rng.normal(0, .3), rng.normal(0, .3), H * .96), n, .14); A = []; nb = {'young': 40, 'mature': 58, 'old': 48}[v]
    for i in range(nb):
        t = (i + rng.random()) / nb; z = H * (cb + (.99 - cb) * t); prof = (1 - t) ** .7 + .07 if v != 'old' else (.75 + .45 * t - .55 * max(0, t - .8) * 4) ; a = i * 2.4 + rng.normal(0, .4); r = W * prof * rng.uniform(.65, 1.05); c = np.array([math.cos(a) * r, math.sin(a) * r, z + r * (.12 if v != 'old' else .2)]); s = W * (.15 if v != 'young' else .18); k = {'young': 9, 'mature': 22, 'old': 40}[v]; A.append(c + rng.normal(0, 1, (k, 3)) * [s, s, s * .4]); A.append(c * [.5, .5, 1] + rng.normal(0, s * .6, (6, 3)) * [1, 1, .4])
    A = np.concatenate(A); pos, par = tree(rng, [(tl, -1)], A, .28, 2.2, .4, (0, 0, -.02), .25); tp = np.linspace(0, 1, n); taper = R * (.62 * (1 - tp) ** (.8 if v != 'old' else .55) + .03); S = finish(pos, par, .0045, R, 2.3, 2, .05, .5, rng, .5, taper, n); S['r'][:n] = taper; S['r'][n:] = np.minimum(S['r'][n:], R * .22); hb = height('bark_cypress')
    fl = lambda z, a, lb: 1 + (1.15 if v != 'young' else .5) * np.exp(-np.clip(z, 0, None) / (H * .055)) * (.25 + 1.0 * (.5 + .5 * np.cos(a * (9 if v != 'young' else 6) + 1.4 * np.sin(a * 2 + 1) + .3 * np.sin(z * 2))) ** .8) - .13 * np.exp(-np.clip(z, 0, None) / (H * .13)) * (.5 - .5 * np.cos(a * (9 if v != 'young' else 6) + 1.4 * np.sin(a * 2 + 1) + .3 * np.sin(z * 2)))
    w = skin(S, .024 if v != 'old' else .032, .9, hb, .018, fl, .02, dr=.075 if v != 'old' else .13); T = [cypspray(rng, .25, 9, .026) for _ in range(12)]; far = [cypspray(rng, .27, 6, .042, 7) for _ in range(12)]; f, q = foliate(rng, S, T_(T), .0095, {'young': 800, 'mature': 3000, 'old': 3200}[v], (.75, 1.15), .3, -.1, uprand=.75, side=.8, far=T_(far)); parts = [w, f]
    if v != 'young': parts += [hangmoss(rng, S, 110 if v == 'mature' else 190, 1.1, 3, zmin=4)] + [xf(knee(rng, h), rotz(rng.random() * 6), (math.cos(a) * q, math.sin(a) * q, 0)) for a, q, h in zip(rng.random(14) * 6.28, rng.uniform(1.8, 4., 14) * R / .55, rng.uniform(.2, .85, 14))]
    return join(parts), ['bark_cypress', 'young_red', 'leaf_cypress'] + (['moss'] if v != 'young' else []), S, 'conifer swamp water'
def knee(rng, h=.6, m=0):
    n = 14; z = np.linspace(-.12, h, n); t = np.clip(z / h, 0, 1); p = np.c_[np.cumsum(rng.normal(0, .008, (n, 2)), 0), z]; r = h * (.10 + .24 * np.exp(-t * 3.2)) * np.sqrt(np.clip(1 - t ** 5, .02, 1)) + .015; k = rng.integers(3, 6); ph = rng.random() * 6; hb = height('bark_cypress'); return tube(p, r, 26, (0, .5, .8, 0), m, .9, disp=lambda P, a, v, u: (np.sin(a * k + ph) * .22 * np.exp(-np.clip(P[:, 2:3], 0, None) / h * 2) * r[:, None] + (sample(hb, u, v) - .6) * .012))
def orchard(rng, v):
    H, W, R = 3.6, 2.2, .1; tr = [(trunkline(rng, (0, 0, -.2), (rng.normal(0, .08), rng.normal(0, .08), .75), 5, .04), -1)]; nl = 4 + (v == 'b')
    for i in range(nl): a = i / nl * 6.283 + rng.normal(0, .2); d = np.array([math.cos(a), math.sin(a), 0]); tr.append((curve(tr[0][0][-1], d + Z * .75, 1.7, rng, 10, .1, Z * 1.2), 4))
    A = crown(rng, 1000, (0, 0, H * .62), (W, W, H * .36), 26, .17, .6, lambda p: (p[:, 2] > 1.1) & (np.hypot(p[:, 0], p[:, 1]) > .45)); pos, par = tree(rng, tr, A, .18, 1.8, .3, (0, 0, .15), .3); S = finish(pos, par, .0035, R, 2.2, 2, .06, 1., rng, .3); hb = height('bark_orchard'); w = skin(S, .016, .6, hb, .009, rootflare(.3, .15, 4), .02, dr=.04)
    if v == 'dead': pass
    L = [leafmesh(SH['peach'], (.25, .6), True, .22, rng.uniform(.05, .3), cell=c, W=.3) for c in range(4)]; T = [spray(rng, L, .3, 17, (.09, .135), (30, 75), .45, .5, 2, r=.0024, cluster=1.2) for _ in range(10)]; f, q = foliate(rng, S, T_(T), .0075, 620, (.85, 1.2), .4, .2); parts = [w, f]
    j = rng.choice(len(q), 90); fr = ball(.031, 12, 3, (1, 1, .95), (1, 1), (.6, 0, .9, .5)); parts.append(scatter([fr], np.zeros(90, int), np.stack([rotz(a) for a in rng.random(90) * 6.28]), q[j] - Z * .045, rng.uniform(.8, 1.15, 90), np.full(90, .7), rng.random(90))); return join(parts), ['bark_orchard', 'young_red', 'leaf_orchard', 'peach'], S, 'orchard farm fruit'
def dead(rng, v):
    H, W, R = {'oak': (9, 5, .34), 'snag': (12, 1.2, .26), 'plains': (6, 3.2, .2), 'swamp': (14, 2.2, .42)}[v]
    if v == 'snag' or v == 'swamp': n = int(H / .33); tr = [(trunkline(rng, (0, 0, -.3), (rng.normal(0, .5), rng.normal(0, .5), H), n, .25), -1)]; A = crown(rng, 60 if v == 'snag' else 160, (0, 0, H * .66), (W, W, H * .3), 14, .1, .6); taper = R * (1 - np.linspace(0, .72, n)); 
    else:
        n = 0; taper = None; tr = [(trunkline(rng, (0, 0, -.3), (.2, .1, H * .2), 7, .12), -1)]
        for i in range(4): a = i / 4 * 6.283 + rng.normal(0, .4); tr.append((curve(tr[0][0][-1], (math.cos(a) * .8, math.sin(a) * .8, 1), H * .5, rng, 14, .16, Z * .3), 6))
        A = crown(rng, 420 if v == 'oak' else 260, (0, 0, H * .62), (W, W * .9, H * .37), 30, .1, .6, lambda p: p[:, 2] > H * .3)
    pos, par = tree(rng, tr, A, .28, 2.8, .5, (0, 0, .05), .45); S = finish(pos, par, .006, R, 1.9, 1, .3, 1., rng, .2, taper, n); drop = rng.random(len(pos)) < 0
    if n: S['r'][:n] = taper
    hb = height('wood_grey') if v != 'oak' else height('bark_dead'); fl = rootflare(.45, .35, 5) if v != 'swamp' else (lambda z, a, lb: 1 + .9 * np.exp(-np.clip(z, 0, None) / .8) * (.3 + (.5 + .5 * np.cos(a * 8 + np.sin(a * 2))))); w = skin(S, .022, .9, hb, .022 if v == 'oak' else .012, fl, 0. if v != 'oak' else .05, dr=.06, minsides=4); parts = [w]
    if v in ('snag', 'swamp', 'plains'):   # plates of bark still clinging to the lower trunk
        for k in range(2 if v == 'plains' else 4): a0 = rng.random() * 6.28; parts.append(barkslab(rng, S, a0, rng.uniform(.7, 1.6), rng.uniform(.1, H * .35), rng.uniform(.6, 1.9), 1))
    if n: parts.append(splinter(rng, S['P'][n - 1], taper[-1], 0))
    if v == 'swamp': parts.append(hangmoss(rng, S, 60, 1., 2, (.008, .2), 3))
    return join(parts), (['bark_dead', 'wood_grey'] if v == 'oak' else ['wood_grey', 'bark_dead']) + (['moss'] if v == 'swamp' else []), S, 'dead bare ' + dict(oak='', snag='pine woods', plains='dust bowl', swamp='water')[v]
def splinter(rng, p, r, m):
    out = []
    for i in range(16): a = i / 16 * 6.28; b = p + np.array([math.cos(a), math.sin(a), 0]) * r * .72 - Z * .15; e = b + np.array([rng.normal(0, .03), rng.normal(0, .03), rng.uniform(.18, .65)]); out.append(tube([b, b * .5 + e * .5, e], [r * .32, r * .2, .003], 5, (.3, .5, 1, 0), m, .4))
    return join(out)
def barkslab(rng, S, a0, width, z0, h, m):
    ch = [0]
    while S['main'][ch[-1]] >= 0: ch.append(S['main'][ch[-1]])
    C = S['P'][ch]; r = S['r'][ch]; ny = int(h / .03); nx = 34; hb = height('bark_dead'); z = np.linspace(z0, z0 + h, ny); rr = np.interp(z, C[:, 2], r); cx = np.interp(z, C[:, 2], C[:, 0]); cy = np.interp(z, C[:, 2], C[:, 1]); e1 = a0 + np.cumsum(rng.normal(0, .05, ny)); e2 = a0 + width + np.cumsum(rng.normal(0, .05, ny)); q = np.linspace(0, 1, nx)[None]; A = e1[:, None] * (1 - q) + e2[:, None] * q; tt = np.linspace(0, 1, ny)[:, None]; shape = np.sin(np.pi * tt) ** .3; A = a0 + width / 2 + (A - a0 - width / 2) * shape; edge = np.minimum(q, 1 - q) * width * rr[:, None] / .02; lift = np.exp(-np.minimum(edge, 6)) * .015; u = A * .3; v = z[:, None] * 1.1 + 0 * q; d = .012 + (sample(hb, u, v) - .3) * .03 + lift; Ro = rr[:, None] * 1.03 + d; Ri = rr[:, None] * .97; f = lambda R: np.stack([cx[:, None] + np.cos(A) * R, cy[:, None] + np.sin(A) * R, z[:, None] + 0 * A], -1).reshape(-1, 3); i, j = np.mgrid[0:ny - 1, 0:nx - 1]; b = (i * nx + j).ravel(); k = ny * nx; F = np.c_[b, b + 1, b + nx + 1, b + nx]; bd = np.r_[np.arange(nx), np.arange(1, ny) * nx + nx - 1, (ny - 1) * nx + np.arange(nx - 2, -1, -1), np.arange(ny - 2, 0, -1) * nx]; bn = np.roll(bd, -1); F = np.r_[F, np.c_[b, b + nx, b + nx + 1, b + 1] + k, np.c_[bd, bd + k, bn + k, bn]]; U = np.c_[u.ravel(), v.ravel()]; return make(np.r_[f(Ro), f(Ri)], F, np.r_[U, U], (0, .5, .9, 0), m)

SP = dict(live_oak=(live_oak, ('young', 'mature', 'old')), post_oak=(post_oak, ('young', 'mature', 'old')), cottonwood=(cottonwood, ('young', 'mature', 'old')), pecan=(pecan, ('mature', 'old')), mesquite=(mesquite, ('shrub', 'mature', 'old')), loblolly=(loblolly, ('young', 'mature', 'old')), cypress=(cypress, ('young', 'mature', 'old')), orchard=(orchard, ('a', 'b')), dead=(dead, ('oak', 'snag', 'plains', 'swamp')))
SEED = {}
def peach():
    if have('peach'): return
    rng = np.random.default_rng(77); n = fbm(1024, 1024, 4, 4, rng, 5); d = fbm(1024, 1024, 60, 60, rng, 4); C = ramp(nrm01(n), (0, 'd9a441'), (.45, 'cf7a35'), (.8, 'a63a28'), (1, '7c2320')) * (1 + (d - .5)[..., None] * .2); texset('peach', C, d * 1.5, 1., .7)
mat('peach')
if __name__ == '__main__':
    a = [x for x in sys.argv[1:] if x[0] != '-']; peach()
    for sp in (SP if not a or a[0] == 'all' else a[0].split(',')):
        fn, vs = SP[sp]
        for v in ([x for x in vs if x in a[1:]] or vs):
            x, mats, S, tags = fn(np.random.default_rng(SEED.get((sp, v), sum(map(ord, sp + v)))), v); name = f'tree_{sp}_{v}'; print(name, x.tris, 'wood', int((x.m < 2).sum()), x.p.min(0).round(1), x.p.max(0).round(1), flush=True)
            record(name, x, f'tree nature {sp} {v} {tags}', f'{sp.replace("_", " ")}, {v}', mats, trunk_ucx(S, (-.2, 1.2, 3.2, 5.5)), None, f'tools/blender.sh assets-src/nature/trees.py {sp} {v}')
