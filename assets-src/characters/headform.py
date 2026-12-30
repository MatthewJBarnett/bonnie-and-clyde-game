"""The human head as one quad mesh with loops round the eyes, mouth and ears. Origin: midway between the eye centres in height, over the ear canal in depth."""
from core import *
import math
# ---- neutral parameters. Lengths in cm, factors around 1
P0 = dict(fem=0., eye_x=3.15, eye_f=6.75, eye_r=1.2, fis_w=1.0, fis_h=1.0, tilt=.10, hood=.0, epi=0., socket=0., brow=0., brow_z=0., nose_w=1., nose_l=0., nose_p=0., bump=0., tip_up=0., bridge_w=1., bridge=0., alar=1.,
          lip_u=1., lip_l=1., mouth_w=1., mouth_f=0., phil=0., jaw_w=1., chin_f=0., chin_w=1., chin_z=0., cheek=0., malar=0., fat=0., neck=1., face_w=1., cran_w=1., cran_h=1., cran_d=1., fore=0., ear=1., ear_out=0., temple=0., age=0., jowl=0.)
# horizontal outlines, front to back, (x, forward) at each height
LV = [(5.4, [(0, 9.62), (2, 9.4), (4, 8.2), (5.5, 6.2), (6.6, 3.5), (7.3, .5), (7.6, -2.5), (6.9, -6), (4, -9), (0, -9.9)]),
 (3.4, [(0, 9.9), (2, 9.7), (3.9, 8.72), (5.3, 7.0), (6.25, 4.7), (7.05, 1), (7.55, -2.5), (6.9, -6), (4, -9.1), (0, -10)]),
 (2.0, [(0, 9.98), (1.4, 9.92), (2.9, 9.42), (4.2, 8.5), (5.25, 7.0), (5.95, 5.0), (6.6, 2.6), (7.1, 0), (7.45, -3), (6.7, -6.2), (4, -9), (0, -9.9)]),
 (.95, [(0, 9.38), (1.4, 9.02), (2.9, 8.72), (4.2, 8.0), (5.4, 6.5), (6.15, 4.5), (6.7, 2.4), (7.0, 0), (7.3, -3), (6.6, -6.2), (4, -8.8), (0, -9.7)]),
 (-.4, [(0, 8.95), (1.4, 8.28), (2.9, 7.95), (4.2, 7.45), (5.55, 6.1), (6.4, 4.3), (6.85, 2.4), (7.0, 0), (7.2, -3), (6.5, -6.2), (4, -8.6), (0, -9.4)]),
 (-1.8, [(0, 9.0), (1.4, 8.7), (2.9, 8.55), (4.3, 7.95), (5.65, 6.45), (6.55, 4.3), (6.95, 2.2), (6.95, 0), (6.9, -3), (6.2, -6), (3.8, -8.2), (0, -8.9)]),
 (-3.3, [(0, 9.3), (1.4, 9.1), (2.9, 8.65), (4.35, 7.75), (5.55, 6.15), (6.3, 4.2), (6.65, 2.2), (6.7, 0), (6.6, -3), (5.8, -5.5), (3.5, -7.6), (0, -8.2)]),
 (-5.2, [(0, 9.95), (1.4, 9.62), (2.8, 8.68), (4.15, 7.25), (5.2, 5.5), (5.85, 3.6), (6.2, 1.6), (6.25, 0), (6, -2), (5, -5), (3, -7), (0, -7.6)]),
 (-7.3, [(0, 9.95), (1.4, 9.55), (2.7, 8.55), (3.85, 7.05), (4.8, 5.2), (5.45, 3.2), (5.8, 1.2), (5.75, 0), (5.2, -2), (4.4, -4.6), (2.6, -6.5), (0, -7)]),
 (-9.2, [(0, 9.45), (1.3, 9.2), (2.5, 8.35), (3.5, 6.9), (4.4, 5), (5.05, 3), (5.4, 1), (5.3, 0), (4.8, -2), (4, -4), (2.5, -6), (0, -6.6)]),
 (-10.5, [(0, 9.92), (1.15, 9.6), (2.25, 8.45), (3.2, 6.8), (4.05, 5), (4.75, 3), (5.15, 1), (5.1, 0), (4.6, -2), (4, -4), (2.5, -6), (0, -6.6)]),
 (-12.2, [(0, 9.45), (1.05, 9.1), (2.05, 8.0), (3.0, 6.5), (3.85, 5), (4.55, 3), (5, 1), (5, 0), (4.6, -2), (4, -4), (2.5, -6), (0, -6.6)])]
NT = 181; TH = np.linspace(0, np.pi, NT)
def _level(pts):
    p = A(pts); f = np.r_[p, p[-2:0:-1] * A(-1, 1), p[:1]]; s = np.r_[0, np.cumsum(np.sqrt(np.linalg.norm(np.diff(f, axis=0), axis=1)))]; c = CubicSpline(s, f, bc_type='periodic')(np.linspace(0, s[-1] / 2 * 1.0001, 900)); t = np.arctan2(c[:, 0], c[:, 1]); r = np.hypot(c[:, 0], c[:, 1]); o = np.argsort(t); return np.interp(TH, t[o], r[o])
_Z = A([l[0] for l in LV])[::-1]; _R = np.array([_level(l[1]) for l in LV])[::-1]; _ZZ = np.linspace(-14, 7, 211); _RR = CubicSpline(_Z, _R, axis=0, bc_type='natural')(np.clip(_ZZ, _Z[0], _Z[-1]))
def loft_r(x, y, z):
    t = np.arctan2(np.abs(x), y) / np.pi * (NT - 1); i = np.clip(t.astype(int), 0, NT - 2); a = t - i; w = np.clip((z + 14) / .1, 0, 209.999); j = w.astype(int); b = w - j; return (_RR[j, i] * (1 - a) + _RR[j, i + 1] * a) * (1 - b) + (_RR[j + 1, i] * (1 - a) + _RR[j + 1, i + 1] * a) * b
def head_sdf(H, nose=True):
    fe, fat = H['fem'], H['fat']
    def sdf(p):
        q = p.copy(); q[:, 0] = np.abs(q[:, 0]); x, y, z = q.T
        # warp space instead of the shape: keeps every feature where the parameters put it
        zc = z - H['chin_z'] * ss(-6.5, -11, z); low = ss(-4.0, -8.5, z); X = x / (1 + (H['face_w'] - 1) * ss(4, 0, z) + (H['jaw_w'] - 1 - .055 * fe) * low * ss(-1, 3, x) - .02 * fe)
        Y = y - (H['chin_f'] - .12 * fe) * ss(-8.3, -10.3, z) * ss(4, 8, y) - (H['brow'] - .42 * fe) * ga(z - 1.9, 1.15) * ss(4.5, 8, y) * ss(5.6, 3.5, x) - H['fore'] * ss(1.5, 5, z) * ss(2, 8, y) - .18 * fe * ga(z - 4.6, 2.0) * ss(5, 9, y) - H['mouth_f'] * ga(z + 7.3, 2.4) * ss(4.5, 9, y) * ss(4.5, 2, x)
        Xc = X * (1 + (1 / (H['chin_w'] * (1 - .13 * fe)) - 1) * ss(-8.8, -10.6, z) * ss(4, 8, y))
        rho = np.hypot(Xc, Y); d = (rho - loft_r(Xc, Y, zc)) * .93
        d = smax(d, (-.6 - y) - .9 * (z + 2.5), 1.2)
        jb = (-11.95 + .55 * (8.8 - y) - .012 * (8.8 - y) ** 2 + H['chin_z'] * ss(0, 7, y) - .42 * fat - .35 * H['jowl'] * ga(y - 4.5, 2.5)); d = smax(d, (jb - z) * .86, 1.5 + .7 * fat)
        cw, ch, cd = H['cran_w'], H['cran_h'], H['cran_d']; v = (q - A(0, -.1, 2.9)) / A(7.62 * cw, 1, 8.7 * ch); yy = v[:, 1]; v[:, 1] = np.where(yy > 0, yy / (9.85 + H['fore']), yy / (9.75 * cd)); v[:, 0] /= 1 - .085 * ss(-3, 8, y) + .02 * ss(-1, -4, y)
        e = 2.28; k0 = (np.abs(v) ** e).sum(1) ** (1 / e) + 1e-9; c = (k0 - 1) / k0 * np.linalg.norm(q - A(0, -.1, 2.9), axis=1); d = mix(d, c, ss(3.0, 7.0, z)); d = smin(d, smax(c, 2.5 - z, 2.), 1.0)
        d = smin(d, ell(q, (0, -5.4, -.4), (5.8 * cw, 4.3 * cd, 4.2)), 1.6)
        n = H['neck'] * (1 - .155 * fe); nk = ecap(q, (0, -1.5, -5), (0, -2.9, -21), (5.6 * n + .5 * fat, 5.75 * n + .5 * fat), (5.95 * n + .5 * fat, 5.9 * n + .4 * fat), (0, 1, 0))
        nk = smin(nk, cap(q, (5.6, -2.2, -4.6), (1.1, 3.0 * n - .4, -20.5), .85, .75), 1.7); nk = smin(nk, cap(q, (2.6, -6.4, -4), (4.4, -7.2, -19), 1.7, 2.2), 2.0)
        nk = smin(nk, ell(q, (0, 3.55 * n, -14.7), (.8, .95 - .55 * fe, 1.5)), 1.6); d = smin(d, nk, 1.5)
        if fat > 0: d = smin(d, ell(q, (0, 4.3, -11.2 + H['chin_z']), (3.6, 3.6, 1.2 + .9 * fat)), 1.5)
        m = H['malar'] + .16 * fe; d -= m * ga(np.linalg.norm((q - A(4.2, 7.3, -2.3)) / A(1.5, 1.5, 1.05), axis=1), 1.) - (H['cheek'] + .25 * fat - .06 + .10 * fe) * ga(np.linalg.norm((q - A(4.5, 6.2, -5.2)) / A(1.7, 2.3, 1.9), axis=1), 1.) * -1 * -1
        d += H['temple'] * ga(np.linalg.norm((q - A(6.1, 4.6, 2.6)) / A(1.4, 2, 1.7), axis=1), 1.) + (H['socket'] - .04 * fe) * ga(np.linalg.norm((q - A(2.6, 8.4, .75)) / A(1.9, 1.6, .75), axis=1), 1.)
        if nose: d = nose_join(H, q, d)
        # folds: from the nose wing past the mouth, and the groove above the chin
        ag = H['age']; a0, a1 = A(2.05, 9.3, -4.3), A(3.25 * H['mouth_w'], 8.3, -7.4); t = np.clip((q - a0) @ (a1 - a0) / ((a1 - a0) @ (a1 - a0)), 0, 1); c = a0 + t[:, None] * (a1 - a0); c[:, 0] += .28 * np.sin(np.pi * t); v = q - c; r = np.sqrt((v[:, 0] * .9 + v[:, 2] * .3) ** 2 + (v[:, 1] * .3) ** 2 + (v[:, 2] * .55 - v[:, 0] * .2) ** 2)
        d += (.075 + .15 * ag + .05 * fat) * ga(r, .34) * ss(0, .15, t) * ss(1, .75, t) * (y > 5) - (.07 + .16 * ag + .10 * fat) * ga(np.linalg.norm((q - A(3.1, 8.75, -4.9)) / A(.75, 1.4, 1.1), axis=1), 1.)
        d += .10 * ga(np.linalg.norm((q - A(0, 9.5, -9.05 + H['chin_z'] * .3)) / A(1.7, 1, .5), axis=1), 1.)
        d -= .22 * H['jowl'] * ga(np.linalg.norm((q - A(4.0, 5.9, -9.4)) / A(1.1, 1.7, 1.1), axis=1), 1.) - .12 * H['jowl'] * ga(np.linalg.norm((q - A(2.75, 7.9, -9.8)) / A(.4, 1, .9), axis=1), 1.)
        return d
    return sdf
def nose_pts(H):
    fe = H['fem']; w = H['nose_w'] * (1 - .10 * fe); L = H['nose_l'] - .22 * fe; pr = H['nose_p'] - .12 * fe; b = H['bump'] - .07 * fe; br = H['bridge']; up = H['tip_up'] + .13 * fe; bw = H['bridge_w'] * (1 - .08 * fe)
    return w, L, pr, b, br, up, bw
def nose_join(H, q, d):
    w, L, pr, b, br, up, bw = nose_pts(H); zb = -4.95 - L # base height
    tz = -3.78 - L + up; tip = 11.42 + pr
    n = chain(q, [(0, 8.62 + br, .75, .62 * bw), (0, 9.15 + br, -.45, .60 * bw), (0, 10.0 + b + br * .8 + pr * .4, -1.75, .66 * bw), (0, 10.78 + b * .4 + pr * .8 + br * .3, -2.95 - L * .7, .68 * bw ** .5), (0, tip, tz, .76)], .25)
    n = smin(n, ell(q, (.24, tip + .06, tz - .02), (.60 * w ** .5, .72, .66)), .35)
    wall = ecap(q, (.30, 8.5, .1), (.78 * w, 9.55 + pr * .5, -3.7 - L), (.55 * bw, .8), (.80 * w, .95), (0, 1, 0)); n = smin(n, wall, .75)
    al = H['alar']; a = ell(q, (1.22 * w, 10.22 + pr * .45, -4.22 - L + up * .2), (.55 * al ** .5, .92, .66 * al)); a = smin(a, cap(q, (1.36 * w, 9.75 + pr * .2, -4.55 - L), (1.02 * w, 11.0 + pr * .8, -4.45 - L + up * .5), .33 * al, .26), .4); n = smin(n, a, .28)
    c = cap(q, (0, tip - .12, tz - .72), (0, 10.05, zb - .02), .32, .36); n = smin(n, c, .3)
    n = smax(n, (zb - .25 + up * .4 * ss(10, 12, q[:, 1])) - q[:, 2], .5)
    d = smin(d, n, .62)
    return d
