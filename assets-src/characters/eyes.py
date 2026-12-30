"""Eyeballs with a bulging cornea, painted irises, tear line, lashes and brow hairs as real strips."""
from core import *; import math
IR = .59
def eyeball(R=1.2, n=48):
    """rings from the pupil outwards. front = +y. Two shells: the inner white with a sunk iris, and the clear cornea"""
    a = np.linspace(0, 2 * np.pi, n + 1)[:-1]; ca, sa = np.cos(a), np.sin(a); ph = np.r_[np.linspace(0, IR / R, 9) ** 1., np.linspace(IR / R, np.pi, 20)[1:]]; ph[0] = 1e-3; r = np.sin(ph) * R; y = np.cos(ph) * R
    yl = math.cos(math.asin(IR / R)) * R; k = r[:9] / IR; yi = y.copy(); yi[:9] = yl - .055 + .055 * ss(.80, 1.0, k) - .02 * (1 - k); P = np.concatenate([np.stack([ca * q, 0 * a + w, sa * q], 1) for q, w in zip(r, yi)]); m = len(r); F = [(i * n + j, i * n + (j + 1) % n, (i + 1) * n + (j + 1) % n, (i + 1) * n + j) for i in range(m - 1) for j in range(n)]
    uvr = np.minimum(ph / 1.35, 1) * .5; uv = np.concatenate([np.stack([.5 + ca * u, .5 + sa * u], 1) for u in uvr])
    pc = np.linspace(1e-3, .62, 14); rc = np.sin(pc) * (R + .012); yc = np.cos(pc) * (R + .012) + .085 * ss(.55, .15, pc) ; Pc = np.concatenate([np.stack([ca * q, 0 * a + w, sa * q], 1) for q, w in zip(rc, yc)]); Fc = [(i * n + j, i * n + (j + 1) % n, (i + 1) * n + (j + 1) % n, (i + 1) * n + j) for i in range(13) for j in range(n)]
    return P, np.array(F)[:, ::-1], uv, Pc, np.array(Fc)[:, ::-1]
IRIS = dict(brown=((.085, .036, .014), (.16, .075, .028)), dark=((.030, .014, .008), (.06, .028, .014)), blue=((.07, .115, .165), (.19, .23, .255)), grey=((.10, .125, .135), (.21, .22, .21)), green=((.10, .125, .055), (.26, .20, .075)), hazel=((.11, .09, .035), (.22, .11, .035)))
def iris_tex(col='brown', seed=1, size=1024, age=.3):
    g = (np.arange(size) + .5) / size - .5; u, v = np.meshgrid(g, -g); ph = np.hypot(u, v) * 2 * 1.35; r = np.sin(np.minimum(ph, 1.57)) * 1.2; a = np.arctan2(v, u); k = r / IR; Q = lambda fa, fr, s: np.stack([np.cos(a) * fa, np.sin(a) * fa, r * fr], -1) + s
    outer, inner = map(A, IRIS[col]); w = .35 * noise3(Q(5, 3, 1), seed); f1 = noise3(Q(16 + 0 * a, 2.2, 3) + w[..., None], seed + 1); f2 = noise3(Q(34, 4, 5), seed + 2); f3 = np.abs(noise3(Q(11, 6, 9), seed + 3)); pu = .36
    fib = .5 + .5 * f1 + .30 * f2; C = mix(inner, outer, ss(.42, .75, k + .10 * f1)[..., None]) * (.55 + .85 * fib)[..., None]; C *= (1 - .45 * ss(.14, .02, f3) * ss(.45, .6, k) * ss(.95, .8, k))[..., None]; C *= (1 + .5 * ga(k - .50 - .03 * f1, .05))[..., None]; C *= (1 - .75 * ss(.80, 1.0, k + .03 * f1))[..., None]; C = mix(C, A(.004, .004, .004), ss(pu + .02, pu - .02, k + .012 * f2)[..., None])
    P = np.stack([np.sin(np.minimum(ph, 3)) * np.cos(a), np.cos(ph), np.sin(np.minimum(ph, 3)) * np.sin(a)], -1) * 1.2; ve = 0
    for i, fq in enumerate((1.6, 3.2)): q = noise3(P * A(1.3, 2.4, 2.8) * fq + .5 * fbm(P * 3 * fq, 2, seed + 7)[..., None], seed + 20 + i); ve = ve + ss(.045, .0, np.abs(q)) * (.7 if i == 0 else .5)
    ve *= ss(.72, 1.25, ph) * (.45 + .3 * age); S = A(.52, .465, .41) * (1 - .10 * ss(.8, 1.35, ph))[..., None] * mix(np.ones(3), A(1, .93, .84), age * .8); S = mix(S, A(.42, .06, .045), np.clip(ve, 0, .8)[..., None]); S = mix(S, S * A(1, .80, .76), ss(.9, 1.35, ph)[..., None])
    return np.where(k[..., None] > 5, S, mix(C, S, ss(.95, 1.07, k)[..., None])).astype('f4')
def strips(root, d, L, w, curl, seg=4, taper=1., N=None):
    """thin ribbons. root (n,3), d first direction, L length, w width, curl (n,3) is added along the way; N = facing"""
    n = len(root); t = np.linspace(0, 1, seg + 1); c = root[:, None] + (d[:, None] * t[None, :, None] + curl[:, None] * (t ** 2)[None, :, None]) * np.reshape(L, (-1, 1, 1)); tg = np.gradient(c, axis=1); s = nrm(np.cross(tg, (N if N is not None else d)[:, None] * np.ones((1, seg + 1, 1)))); ww = np.reshape(w, (-1, 1)) * (1 - taper * t[None] ** 1.5 * .92); P = np.stack([c - s * ww[..., None] / 2, c + s * ww[..., None] / 2], 2).reshape(-1, 3)
    b = np.arange(n)[:, None] * (seg + 1) * 2 + np.arange(seg)[None] * 2; F = np.stack([b, b + 1, b + 3, b + 2], -1).reshape(-1, 4); uv = np.tile(np.stack(np.meshgrid([0, 1], t), -1).reshape(-1, 2), (n, 1)); return P, F, uv
def lashes(M, seed=1, long=1.):
    """grown from the outer edge of the left lids, mirrored; also returns the vertices they hang from"""
    rng = np.random.default_rng(seed); i = M['info']['eye']; r = M['T'].ring['eye_l']; Pt = M['P']; mar = Pt[r[7]]; low = i['lower']; s = i['s']; C = i['C']; out = []; src = []
    for lo, cnt, ln in ((False, 115, .85), (True, 62, .48)):
        k = np.where(low == lo)[0] if lo else np.where(~low | (s < .001) | (s > .999))[0]; k = k[np.argsort(s[k])]; ss_ = s[k]; t = np.sort(rng.uniform(.13 if lo else .10, .985, cnt)); p = np.stack([np.interp(t, ss_, mar[k, a]) for a in range(3)], 1); near = r[7][k[np.abs(ss_[None] - t[:, None]).argmin(1)]]; sg = -1 if lo else 1; fan = (t - .45) * 1.5
        d = nrm(np.stack([fan * .75 + rng.normal(0, .10, cnt), 0 * t + 1.0, sg * (.18 if not lo else .55) + rng.normal(0, .07, cnt)], 1)); cu = np.stack([fan * .35, -.25 + 0 * t, sg * (.62 if not lo else .10) + 0 * t], 1); L = ln * long * (.62 + .38 * np.sin(np.pi * np.clip(t * .82 + .12, 0, 1))) * rng.uniform(.8, 1.1, cnt); P, F, uv = strips(p - d * .03, d, L, np.full(cnt, .020 if not lo else .015), cu * .8, 5, N=np.tile(A(1, 0, 0), (cnt, 1))); out.append((P, F, uv)); src.append(np.repeat(near, 12))
    return out, src
def browhairs(M, H, sk, seed=1, dens=1., thick=1.):
    from skin import brow_line
    rng = np.random.default_rng(seed); n = int(430 * dens); x = .75 + 4.4 * rng.beta(1.25, 1.35, n); b, h = brow_line(x, H); z = b + h * rng.uniform(-1, 1, n) * .85; o = np.stack([x, 0 * x + 6.0, z], 1); y = np.zeros(n); q = np.stack([x, 0 * x + 11., z], 1); p = q - trace_y(M, q); v = (z - b) / np.maximum(h, .05); inn = ss(2.0, .8, x)
    d = nrm(np.stack([mix(.85, .15, inn) + rng.normal(0, .12, n), 0 * x + .28, mix(.25, 1.0, inn) - v * .45 * (1 - inn) + rng.normal(0, .12, n)], 1)); d[:, 1] -= ss(3, 5, x) * .5; L = (.62 + .25 * rng.uniform(-1, 1, n)) * mix(1, .8, inn) * (1 - .25 * H['fem']); return strips(p, nrm(d), L, .017 * thick * rng.uniform(.8, 1.2, n), np.stack([.18 + 0 * x, -.30 + 0 * x, -.25 - .2 * v], 1), 3, N=np.tile(A(0, .2, 1), (n, 1)))
def trace_y(M, q):
    d = np.zeros(len(q))
    for _ in range(40): d += np.clip(M['sdf'](q - np.stack([0 * d, d, 0 * d], 1)) * .8, -.5, 2)
    return np.stack([0 * d, d, 0 * d], 1)
def tearline(M):
    """the wet edge between the lower lid and the eye"""
    i = M['info']['eye']; r = M['T'].ring['eye_l']; k = np.where(i['lower'])[0]; k = k[np.argsort(i['s'][k])]; a, b = M['P'][r[8][k]], M['P'][r[7][k]]; C = i['C']; e = C + nrm(a - C) * (M['H']['eye_r'] + .03) + A(0, .02, .07); m = (a * .35 + b * .65) + A(0, .0, .015); n = len(k); P = np.concatenate([a + A(0, -.03, -.03), e, m]); F = [(j * n + q, j * n + q + 1, (j + 1) * n + q + 1, (j + 1) * n + q) for j in range(2) for q in range(n - 1)]; return P, np.array(F)[:, ::-1], np.concatenate([r[8][k], r[8][k], r[7][k]])
