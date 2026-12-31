"""What makes a face a person's: the folds, pads, tendons and small unevenness that a smooth base body does not have. Worked in millimetres along the surface, after smoothing.
strength per feature comes from looks.py ('sculpt'); 1 is a man of about thirty."""
import numpy as np
from figure import ss, nrm
A = np.array
def dist(P, C):
    """distance to a line through the points C, and how far along it (0..1)"""
    C = np.asarray(C, float); best = np.full(len(P), 9.); at = np.zeros(len(P)); n = len(C) - 1
    for i in range(n):
        a, b = C[i], C[i + 1]; d = b - a; t = np.clip((P - a) @ d / max(d @ d, 1e-12), 0, 1); r = np.linalg.norm(P - a - t[:, None] * d, axis=1); k = r < best; best[k] = r[k]; at[k] = (i + t[k]) / n
    return best, at
g = lambda d, w: np.exp(-(d / w) ** 2)
def waves(P, scale, seed, n=14):
    """smooth noise without a library: a few random waves"""
    r = np.random.default_rng(seed); K = nrm(r.normal(size=(n, 3))) * r.uniform(.6, 1.5, (n, 1)) * 2 * np.pi / scale; f = r.uniform(0, 6.28, n); return np.sin(P @ K.T + f).sum(1) / np.sqrt(n / 2)

def offsets(p, P, N, S=None):
    """P, N: points and normals of the smoothed head, metres. Returns how far each point moves along its normal, metres"""
    S = dict(dict(fold=1., lid=1., under=1., philtrum=1., chin=1., nose=1., cheek=1., neck=1., brow=1., uneven=1., age=0., larynx=1., corner=1.), **(S or {})); L = p.L; k = p.height / 1.68; h = np.zeros(len(P)); mm = .001 * k; M, E, No, W = L['mouth'], L['eye'], L['nose'], L['mouthw']; front = ss(.02, -.02, P[:, 1] - (E[1] + .045 * k))
    Q = P.copy(); fr = np.where((P[:, 1] < E[1] + .03 * k) & (N[:, 1] < .15))[0]; near = lambda x, z: (lambda w: A([x, (P[fr, 1] * w).sum() / w.sum(), z]))(np.exp(-((P[fr, 0] - x) ** 2 + (P[fr, 2] - z) ** 2) / (.0016 * k) ** 2) + 1e-12)  # a place on the front of the face
    lidv = p.co[(p.lidring <= 1) & (p.co[:, 0] > 0)]; ex, ez = E[0], E[2]
    for sg, m in ((1, 1.), (-1, .86)):  # the two sides are never quite equal
        c = lambda *q: [near(sg * x, z) for x, z in q]; al = .0165 * k; az = No[2] - .003 * k
        d, t = dist(P, c((al, az + .006 * k), (al + .006 * k, az - .003 * k), (W + .002 * k, (az + M[2]) / 2 - .001 * k), (W + .006 * k, M[2] + .001 * k), (W + .007 * k, M[2] - .008 * k))); s = S['fold'] * m; prof = np.interp(t, [0, .18, .45, .8, 1], [.35, 1., .9, .35, .0]); h -= 1.15 * mm * s * g(d, .0030 * k) * prof; h += 1.25 * mm * s * g(d - .0065 * k, .0050 * k) * prof * ss(-.0015 * k, .0035 * k, (P[:, 0] * sg) - np.interp(P[:, 2], [M[2] - .01 * k, M[2], az], [W + .007 * k, W + .006 * k, al]))
        up = lidv[lidv[:, 2] > ez]; up = up[np.argsort(up[:, 0])]; lo = lidv[lidv[:, 2] <= ez]; lo = lo[np.argsort(lo[:, 0])]; fl = lambda C, dz, n=9: [near(sg * x, z + dz) for x, z in zip(np.interp(np.linspace(.03, .97, n), np.linspace(0, 1, len(C)), C[:, 0]), np.interp(np.linspace(.03, .97, n), np.linspace(0, 1, len(C)), C[:, 2]))]
        if len(up) > 3 and len(lo) > 3:
            d, t = dist(P, fl(up, .0050 * k)); e = np.sin(np.pi * np.clip(t, .02, .98)) ** .4; h -= 1.15 * mm * S['lid'] * g(d, .0013 * k) * e; d2, t2 = dist(P, fl(up, .0088 * k)); h += .75 * mm * S['lid'] * g(d2, .0030 * k) * e
            d, t = dist(P, fl(lo, -.0020 * k)); e = np.sin(np.pi * np.clip(t, .02, .98)) ** .5; h += .80 * mm * S['lid'] * g(d, .0015 * k) * e; d, t = dist(P, fl(lo, -.0050 * k)); h -= .38 * mm * S['under'] * g(d, .0012 * k) * e
            d, t = dist(P, c((ex - .0135 * k, ez - .004 * k), (ex - .010 * k, ez - .0105 * k), (ex - .001 * k, ez - .0155 * k), (ex + .010 * k, ez - .0165 * k))); h -= .85 * mm * S['under'] * m * g(d, .0026 * k) * (1 - .75 * t); q = A(near(sg * (ex - .001 * k), ez - .0095 * k)); h += .45 * mm * S['under'] * g(np.linalg.norm(P - q, axis=1), .0065 * k)
            for i, a in enumerate((-.5, .0, .45)): d, t = dist(P, c((ex + .0185 * k, ez + a * .004 * k), (ex + .0255 * k, ez + a * .012 * k))); h -= .36 * mm * S['brow'] * g(d, .0009 * k) * (1 - t)  # outer corner
        d, t = dist(P, c((al + .001 * k, az + .0085 * k), (al + .0025 * k, az + .002 * k), (al, az - .0045 * k))); h -= .45 * mm * S['nose'] * g(d, .0020 * k) * np.sin(np.pi * np.clip(t, .05, .95))
        z = A(near(sg * .0535 * k, ez - .024 * k)); h += 1.5 * mm * S['cheek'] * g(np.linalg.norm(P - z, axis=1), .0135 * k); z = A(near(sg * .0530 * k, M[2] + .010 * k)); h -= 1.9 * mm * S['cheek'] * m * g(np.linalg.norm(P - z, axis=1), .0165 * k)
        cor = A(near(sg * (W + .0015 * k), M[2] - .001 * k)); h -= S['corner'] * m * mm * (.75 * g(np.linalg.norm(P - cor, axis=1), .0055 * k) + .35 * g(np.linalg.norm(P - cor, axis=1), .0026 * k)); d, t = dist(P, c((.0036 * k, No[2] - .0125 * k), (.0050 * k, M[2] + .0075 * k))); h += .50 * mm * S['philtrum'] * g(d, .0017 * k)
        o = np.linalg.norm(P - A([sg * .070 * k, E[1] + .036 * k, ez + .022 * k]), axis=1); h -= 1.1 * mm * S['cheek'] * g(o, .017 * k)  # temple
        ear = L['ear']; nb = p.bones['neck'][1]; d, t = dist(P, [A([sg * ear[0] * .80, ear[1] + .014 * k, ear[2] - .034 * k]), A([sg * .045 * k, nb[1] - .030 * k, nb[2] + .050 * k]), A([sg * .016 * k, nb[1] - .062 * k, nb[2] - .012 * k])]); h += 2.3 * mm * S['neck'] * m * g(d, .0085 * k) * ss(0, .15, t)
    x = P[:, 0]; f = lambda z0, z1: ss(z0, z0 + .003 * k, P[:, 2]) * ss(z1, z1 - .003 * k, P[:, 2]); h -= .55 * mm * S['philtrum'] * g(x, .0019 * k) * f(M[2] + .0065 * k, No[2] - .010 * k) * front
    d, t = dist(P, [near(q * k, M[2] - .0165 * k - abs(q) * .10 * k) for q in (-.016, -.008, 0, .008, .016)]); h -= 1.0 * mm * S['chin'] * g(d, .0036 * k); ch = near(.0008 * k, M[2] - .031 * k); h += .9 * mm * S['chin'] * g(np.linalg.norm(P - A(ch), axis=1), .010 * k); h -= .30 * mm * S['chin'] * g(x - .0006 * k, .0016 * k) * f(M[2] - .040 * k, M[2] - .025 * k) * front
    for i, z in enumerate((.034, .042, .0505)): w = ez + z * k + .0016 * k * np.sin(x * 95 + i * 2) + .0012 * k * np.sin(x * 260 + i); h -= .22 * mm * S['brow'] * g(P[:, 2] - w, .0009 * k) * ss(.040, .026, np.abs(x)) * front
    for q in (-.0048, .0056): h -= .45 * mm * S['brow'] * g(x - q * k - .06 * (P[:, 2] - ez - .012 * k), .0011 * k) * f(ez + .004 * k, ez + .022 * k) * front  # between the brows
    nb = p.bones['neck'][1]; h += 2.2 * mm * S['neck'] * S['larynx'] * g(np.linalg.norm((P - A([0, nb[1] - .055 * k, nb[2] + .052 * k])) * A([1, .3, .8]), axis=1), .0085 * k)  # larynx
    if S['age']:
        rng = np.random.default_rng(4); top, bot = No[2] - .0125 * k, M[2] + .0062 * k
        for q in np.arange(-5, 6) * .0044 + rng.uniform(-.0011, .0011, 11):  # creases above the upper lip, fanning out a little
            if abs(q) < .003: continue
            zt = bot + (top - bot) * rng.uniform(.45, .95) * (1 - .3 * abs(q) / .022); w = 1 + .22 * (P[:, 2] - bot) / (.012 * k); h -= .85 * mm * S['age'] * rng.uniform(.5, 1.) * g(P[:, 0] - q * k * w, .00085 * k) * ss(bot - .0015 * k, bot + .001 * k, P[:, 2]) * ss(zt, zt - .004 * k, P[:, 2]) * front
    inside = ss(.10, .16, np.clip(p.keep(P), 0, 1)) if hasattr(p, 'keep') else 1.
    h -= 2.6 * mm * np.clip(S['neck'], .5, 1.) * g(np.hypot(x, (P[:, 2] - nb[2] + .018 * k) * .8), .0095 * k) * front  # the hollow between the collarbones
    soft = ss(L['ear'][1] + .002 * k, L['ear'][1] - .030 * k, P[:, 1]) * (1 - .85 * ss(ez - .022 * k, ez - .002 * k, P[:, 2]))  # flesh is uneven, the skull is not
    h += (.40 * waves(P, .062 * k, 5) + .07 * waves(P, .022 * k, 6) + .03 * waves(P, .0055 * k, 7)) * mm * S['uneven'] * soft; return h * inside
