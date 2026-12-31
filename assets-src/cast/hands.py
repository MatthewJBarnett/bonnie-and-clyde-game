"""Hands: knuckles, tendons, veins, the creases over the joints, nails with their bed, the lines of the palm. Worked in millimetres on the subdivided skin, placed by the bones of the fingers.
hands=1. in looks.py: how bony and used they are (a girl's .4, a farm hand's 1.3)."""
import numpy as np
from figure import ss, nrm, set_attr
A = np.array; g = lambda d, w: np.exp(-(d / w) ** 2)
def frames(p, s):
    """per finger bone: root, direction, back, side, length; and the back of the hand"""
    sx = 1 if s == 'l' else -1; H = {n: (h, t) for n, (_, h, t) in p.bones.items()}; w = H['hand_' + s][0]; k1, k4 = H['finger1_' + s][0], H['finger4_' + s][0]; along = nrm((k1 + k4) / 2 - w); across = k1 - k4; up = nrm(np.cross(along, across)); up = up if up @ A([.6 * sx, 0, .8]) > 0 else -up; B = {}
    for f in range(5):
        for j in (1, 2, 3):
            n = f'thumb{j}_{s}' if f == 0 else f'finger{f}_{s}' if j == 1 else f'finger{f}_{j}_{s}'; h, t = H[n]; d = nrm(t - h); b = up if f else nrm(A([.2 * sx, -.85, .5])); b = nrm(b - d * (b @ d)); B[f, j] = (h, d, b, np.cross(d, b), np.linalg.norm(t - h))
    return B, w, along, up, nrm(across)
def way(P, C):
    """distance to a line through points, and how far along it"""
    C = A(C); best = np.full(len(P), 9.); at = np.zeros(len(P)); n = len(C) - 1
    for i in range(n): e = C[i + 1] - C[i]; t = np.clip((P - C[i]) @ e / (e @ e), 0, 1); r = np.linalg.norm(P - C[i] - t[:, None] * e, axis=1); m = r < best; best[m] = r[m]; at[m] = (i + t[m]) / n
    return best, at
def offsets(p, P, N, S=1.):
    """how far each point moves along its normal, metres; and masks: red over the joints, creases, nails"""
    k = p.height / 1.68; mm = .001 * k; h = np.zeros(len(P)); red = np.zeros(len(P)); deep = np.zeros(len(P)); nail = np.zeros(len(P)); rng = np.random.default_rng(4)
    for s in 'lr':
        B, w, along, up, across = frames(p, s); mine = np.linalg.norm(P - (w + along * .08 * k), axis=1) < .16 * k; Q, M = P[mine], N[mine]
        if not len(Q): continue
        o = np.zeros(len(Q)); r_ = np.zeros(len(Q)); c_ = np.zeros(len(Q)); n_ = np.zeros(len(Q)); keys = list(B); D = []
        for key in keys: a, d, b, e, l = B[key]; t = np.clip((Q - a) @ d, 0 if key[1] > 1 or key[0] == 0 else -.004, l * (1.3 if key[1] == 3 else 1)); D.append(np.linalg.norm(Q - a - t[:, None] * d, axis=1))
        D = A(D); who = D.argmin(0); fing = A([key[0] for key in keys])[who]; back = ss(-.10, .45, M @ up); wrist = w + up * .012 * k
        for f in (1, 2, 3, 4):
            a, d, b, e, l = B[f, 1]; top = a + up * .010 * k  # the big knuckle, its tendon, the valley beside it
            o += (1.5 * g(np.linalg.norm((Q - top) - ((Q - top) @ up)[:, None] * up * .6, axis=1), .0068 * k) * S + .5 * (1 - S) * 0) * back; r_ = np.maximum(r_, .75 * g(np.linalg.norm(Q - top, axis=1), .0085 * k) * back)
            dd, t = way(Q - ((Q - w) @ up)[:, None] * up, [x - ((x - w) @ up) * up for x in (a, a * .55 + w * .45 + across * (2.5 - f) * .0006 * k, w * .85 + a * .15)]); o += .85 * S * g(dd, .0021 * k) * back * ss(1., .55, t) * ss(.0, .12, t)
            if f < 4: v = (a + B[f + 1, 1][0]) / 2; dd, t = way(Q - ((Q - w) @ up)[:, None] * up, [x - ((x - w) @ up) * up for x in (v, v * .6 + w * .4)]); o -= .95 * S * g(dd, .0042 * k) * back * ss(1., .2, t)
        X = lambda u, v: w + along * u * k + across * v * k; flat = Q - ((Q - w) @ up)[:, None] * up; n0 = [X(.012, .012), X(.030, .016), X(.046, .010), X(.062, .015), X(.076, .021)], [X(.030, .016), X(.044, .021), X(.058, .029)], [X(.014, -.012), X(.034, -.016), X(.050, -.010), X(.066, -.013), X(.080, -.010)], [X(.046, .010), X(.054, .000), X(.050, -.010)]
        for q in n0: x = np.linspace(0, 1, 25); u = np.linspace(0, 1, len(q)); C = np.stack([np.interp(x, u, A(q)[:, i]) for i in range(3)], 1); C = np.concatenate([C[:1], (C[:-2] + 2 * C[1:-1] + C[2:]) / 4, C[-1:]]); C += across * (.0013 * k * np.sin(x * 9 + q[0][0] * 900))[:, None]; dd, t = way(flat, C); o += .62 * S * g(dd, .00125 * k) * back * ss(0, .1, t) * ss(1, .85, t)
        for key, ix in zip(keys, range(len(keys))):
            f, j = key; a, d, b, e, l = B[key]; me = fing == f; v = Q - a; x, y, z = v @ d, v @ e, v @ b; bk = ss(-.15, .5, M @ b) * me; fw = (.0076 if f else .0092) * k
            if j > 1:  # the two upper joints: a small knob, folded skin over it, a crease in front
                big = 1. if j == 2 else .6; o += .75 * big * S * g(x, .0055 * k) * bk; r_ = np.maximum(r_, (.62 if j == 2 else .40) * g(x, .0070 * k) * bk)
                for i, q in enumerate((-.0036, -.0014, .0008, .0030) if j == 2 else (-.0016, .0006, .0026)): bow = q * k + (.05 + .06 * i) * (abs(y) ** 1.6) * 6 * (1 if q > 0 else -1) + .0003 * k * np.sin(y * 1500 + i * 2 + f); gr = g(x - bow, .00042 * k) * bk * ss(fw * 1.0, fw * .55, np.abs(y)); o -= (.40 if j == 2 else .26) * (.5 + .5 * S) * gr; c_ = np.maximum(c_, .55 * gr)
                fr = ss(-.05, -.5, M @ b) * me
                for q in (-.0010, .0012) if j == 2 else (.0,): gr = g(x - q * k - .0002 * k * np.sin(y * 900 + f), .00055 * k) * fr; o -= .55 * gr; c_ = np.maximum(c_, .7 * gr)
            if j == 3:
                tip = x[me].max() if me.any() else l; nl, nw = ((.0062, .0050) if f else (.0072, .0066)); nl *= k * (.92 if f == 4 else 1); nw *= k * (.86 if f == 4 else 1); u = (x - (tip - nl - .0006 * k)) / nl; q = y / nw; rim = (np.abs(u) ** 3.2 + np.abs(q) ** 3.2) ** (1 / 3.2); on = me * ss(.0, .25, M @ b)
                n_ = np.maximum(n_, ss(1.02, .93, rim) * on); o += (.34 * ss(1.0, .90, rim) - .55 * g((rim - 1.07) * nw, .00050 * k) * ss(1.1, .6, u) + .42 * g((rim - 1.24) * nw, .00090 * k) * ss(.7, .2, u)) * on; c_ = np.maximum(c_, .6 * g((rim - 1.07) * nw, .0005 * k) * on * ss(1.1, .6, u))
        pal = ss(.05, .55, -(M @ up)) * (fing > 0)  # palm: heart, head and life line
        for q, dp in (([X(.070, -.034), X(.070, -.012), X(.082, .012)], .8), ([X(.056, -.028), X(.062, .000), X(.068, .030)], .7), ([X(.066, .031), X(.050, .012), X(.028, .008), X(.012, .012)], .9)): x = np.linspace(0, 1, 25); C = np.stack([np.interp(x, np.linspace(0, 1, len(q)), A(q)[:, i]) for i in range(3)], 1); dd, t = way(flat, C); gr = g(dd, .0011 * k) * pal; o -= dp * gr; c_ = np.maximum(c_, .8 * gr)
        for i, x in enumerate((-.002, .0015)): gr = g((Q - w) @ along - x * k - .0006 * k * np.sin((Q @ across) * 200), .0008 * k) * ss(.2, .7, -(M @ up)); o -= .5 * gr; c_ = np.maximum(c_, .6 * gr)  # wrist
        h[mine] += o * mm; red[mine] = r_; deep[mine] = c_; nail[mine] = n_
    return h, red, deep, nail
def relief(p, o, rest, S=1.):
    me = o.data; N = np.empty(len(me.vertices) * 3, 'f4'); me.vertices.foreach_get('normal', N); N = N.reshape(-1, 3); h, red, deep, nail = offsets(p, rest, N, S); z = 0 * red; set_attr(me, 'mA', np.stack([z, red, z, nail], 1)); set_attr(me, 'mD', np.stack([deep, z, z, z], 1)); return N * h[:, None]
