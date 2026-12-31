"""Eyeballs with a bulging cornea, painted irises, tear line, lashes and brow hairs as real strips."""
from core import *; import math
IR = .59
def eyeball(R=1.2, n=32):
    """cm, y forward. rings from the pupil outwards. front = +y. Two shells: the inner white with a sunk iris, and the clear cornea"""
    a = np.linspace(0, 2 * np.pi, n + 1)[:-1]; ca, sa = np.cos(a), np.sin(a); ph = np.r_[np.linspace(0, IR / R, 9) ** 1., np.linspace(IR / R, 2.0, 13)[1:]]; ph[0] = 1e-3; r = np.sin(ph) * R; y = np.cos(ph) * R
    yl = math.cos(math.asin(IR / R)) * R; k = r[:9] / IR; yi = y.copy(); yi[:9] = yl - .055 + .055 * ss(.80, 1.0, k) - .02 * (1 - k); P = np.concatenate([np.stack([ca * q, 0 * a + w, sa * q], 1) for q, w in zip(r, yi)]); m = len(r); F = [(i * n + j, i * n + (j + 1) % n, (i + 1) * n + (j + 1) % n, (i + 1) * n + j) for i in range(m - 1) for j in range(n)]
    uvr = np.minimum(ph / 1.35, 1) * .5; uv = np.concatenate([np.stack([.5 + ca * u, .5 + sa * u], 1) for u in uvr])
    pc = np.linspace(1e-3, .62, 14); rc = np.sin(pc) * (R + .012); yc = np.cos(pc) * (R + .012) + .10 * ss(.55 * 1.2 / R, .12, pc) ; Pc = np.concatenate([np.stack([ca * q, 0 * a + w, sa * q], 1) for q, w in zip(rc, yc)]); Fc = [(i * n + j, i * n + (j + 1) % n, (i + 1) * n + (j + 1) % n, (i + 1) * n + j) for i in range(13) for j in range(n)]
    return P, np.array(F)[:, ::-1], uv, Pc, np.array(Fc)[:, ::-1]
IRIS = dict(brown=((.050, .020, .008), (.115, .048, .016)), dark=((.018, .009, .006), (.042, .019, .010)), blue=((.030, .046, .062), (.100, .122, .132)), grey=((.036, .048, .054), (.100, .112, .112)), green=((.036, .048, .022), (.125, .100, .036)), hazel=((.042, .036, .014), (.115, .054, .016)))
RT = 1.42 # radius the iris picture is drawn for
def iris_tex(col='brown', seed=1, size=1024, age=.3):
    """from the pupil out: black, a warm frill, spokes that sink into shade under the rim of the lid, a dark ring; a white that is not white"""
    g = (np.arange(size) + .5) / size - .5; u, v = np.meshgrid(g, -g); ph = np.hypot(u, v) * 2 * 1.35; r = np.sin(np.minimum(ph, 1.57)) * RT; a = np.arctan2(v, u); k = r / IR; up = np.sin(a) * np.sin(np.minimum(ph, 1.57)) * RT; Q = lambda fa, fr, s: np.stack([np.cos(a) * fa, np.sin(a) * fa, r * fr], -1) + s
    outer, inner = map(A, IRIS[col]); w = .35 * noise3(Q(5, 3, 1), seed); f1 = noise3(Q(17, 1.6, 3) + w[..., None], seed + 1); f2 = noise3(Q(38, 2.6, 5), seed + 2); f3 = np.abs(noise3(Q(11, 6, 9), seed + 3)); pu = .37 - .05 * age
    fib = .5 + .62 * f1 + .42 * f2; C = mix(inner, outer, ss(.44, .78, k + .10 * f1)[..., None]) * np.clip(.28 + 1.25 * fib, .10, 2.)[..., None]; C *= (1 - .62 * ss(.14, .02, f3) * ss(.45, .6, k) * ss(.95, .8, k))[..., None]; C *= (1 + .38 * ga(k - .52 - .07 * f1 - .04 * f2, .07))[..., None]; C *= (1 - .78 * ss(.78, 1.0, k + .05 * f1))[..., None]; C *= (1 + .55 * ss(.15, -.75, up / IR) * ss(.95, .6, k))[..., None]; C = mix(C, A(.0015, .0015, .0015), ss(pu + .025, pu - .015, k + .012 * f2)[..., None])
    P = np.stack([np.sin(np.minimum(ph, 3)) * np.cos(a), np.cos(ph), np.sin(np.minimum(ph, 3)) * np.sin(a)], -1) * 1.2; ve = 0
    for i, fq in enumerate((1.6, 3.2)): q = noise3(P * A(1.3, 2.4, 2.8) * fq + .5 * fbm(P * 3 * fq, 2, seed + 7)[..., None], seed + 20 + i); ve = ve + ss(.045, .0, np.abs(q)) * (.7 if i == 0 else .5)
    ve *= ss(.72, 1.25, ph) * (.35 + .4 * age); S = A(.45, .40, .35) * (1 - .22 * ss(.62, 1.3, ph))[..., None] * mix(np.ones(3), A(1, .92, .80), age * .8); S = mix(S, A(.34, .055, .04), np.clip(ve, 0, .8)[..., None]); S = mix(S, S * A(1, .76, .70), ss(.8, 1.3, ph)[..., None])
    C = mix(C, S, ss(.90, 1.12, k)[..., None]); shade = 1 - .62 * ss(.06, .52, up / RT + .05 * np.abs(u)) - .10 * ss(-.35, -.7, up / RT); return (C * shade[..., None]).astype('f4') # the upper lid and its lashes throw a shadow
def cornea_normals(R, n=32):
    """normals of the clear dome for the points of eyeball(): the iris lies flat below, the light plays on the dome"""
    ph = np.r_[np.linspace(0, IR / R, 9), np.linspace(IR / R, 2.0, 13)[1:]]; ph[0] = 1e-3; q = np.linspace(0, 2.1, 400); y = np.cos(q) * R + .11 * ss(.55 * 1.2 / R, .10, q); x = np.sin(q) * R; dx, dy = np.gradient(x), np.gradient(y); nr = -dy / np.hypot(dx, dy); ny = dx / np.hypot(dx, dy); a = np.linspace(0, 2 * np.pi, n + 1)[:-1]; return np.concatenate([np.stack([np.cos(a) * np.interp(p, q, nr), 0 * a + np.interp(p, q, ny), np.sin(a) * np.interp(p, q, nr)], 1) for p in ph])
def strips(root, d, L, w, curl, seg=4, taper=1., N=None):
    """thin ribbons. root (n,3), d first direction, L length, w width, curl (n,3) is added along the way; N = facing"""
    n = len(root); t = np.linspace(0, 1, seg + 1); c = root[:, None] + (d[:, None] * t[None, :, None] + curl[:, None] * (t ** 2)[None, :, None]) * np.reshape(L, (-1, 1, 1)); tg = np.gradient(c, axis=1); s = nrm(np.cross(tg, (N if N is not None else d)[:, None] * np.ones((1, seg + 1, 1)))); ww = np.reshape(w, (-1, 1)) * (1 - taper * t[None] ** 1.5 * .92); P = np.stack([c - s * ww[..., None] / 2, c + s * ww[..., None] / 2], 2).reshape(-1, 3)
    b = np.arange(n)[:, None] * (seg + 1) * 2 + np.arange(seg)[None] * 2; F = np.stack([b, b + 1, b + 3, b + 2], -1).reshape(-1, 4); uv = np.tile(np.stack(np.meshgrid([0, 1], t), -1).reshape(-1, 2), (n, 1)); return P, F, uv
def eye_place(p, side):
    """centre (Blender metres) and radius (cm) of an eyeball that fits this person's lids"""
    g = 'helper-l-eye' if side > 0 else 'helper-r-eye'; q = p.co[np.unique(p.G[g][0])]; lo, hi = q.min(0), q.max(0); R = (hi[0] - lo[0]) / 2 * .97; c = (lo + hi) / 2; c[1] = lo[1] + R * 1.01; return c, R * 100
def ring_curve(M, C, side, k):
    """ring k round an eye as two curves from the inner to the outer corner: function(t, upper) -> points; also the vertices"""
    ids = np.array([v for v, r in M.eye[side].items() if r == k]); q = C[ids]; m = q.mean(0); inner = q[np.argmin(q[:, 0] * side)]; outer = q[np.argmax(q[:, 0] * side)]; ax = nrm((outer - inner) * A(1, 0, 1)); up = nrm(np.cross(ax, A(0, 1, 0)) ); up = up if up[2] > 0 else -up
    a = np.arctan2((q - m) @ up * 2.2, (q - m) @ ax); o = np.argsort(a); ids, q, a = ids[o], q[o], a[o]; aa = np.r_[a - 2 * np.pi, a, a + 2 * np.pi]; qq = np.concatenate([q, q, q]); ii = np.concatenate([ids] * 3)
    a0 = math.atan2((inner - m) @ up * 2.2, (inner - m) @ ax); a1 = math.atan2((outer - m) @ up * 2.2, (outer - m) @ ax); a0u = a0 if a0 > 0 else a0 + 2 * np.pi; a0l = a0u - 2 * np.pi
    def f(t, upper): b = a0u + (a1 - a0u) * t if upper else a0l + (a1 - a0l) * t; return np.stack([np.interp(b, aa, qq[:, i]) for i in range(3)], -1), ii[np.abs(aa[None] - np.reshape(b, (-1, 1))).argmin(1)]
    return f
def lashes(M, C, side, seed=1, long=1.):
    """real lashes on the outer edge of the lids; C = coarse head vertices. Returns [(P, F, uv, nearest vertex)] in metres"""
    rng = np.random.default_rng(seed + side); r = ring_curve(M, C, side, 4); out = []
    for up, cnt, ln in ((True, 150, .82), (False, 70, .40)):
        t = np.sort(rng.uniform(.10 if up else .16, .985, cnt)); p, near = r(t, up); sg = 1 if up else -1; fan = (t - .42) * 1.5 * side
        d = nrm(np.stack([fan * .75 + rng.normal(0, .17, cnt), 0 * t - 1., sg * (.10 if up else .55) + rng.normal(0, .07, cnt)], 1)); cu = np.stack([fan * .35, .25 + 0 * t, sg * (.70 if up else .10) + 0 * t], 1); L = ln * long * (.60 + .40 * np.sin(np.pi * np.clip(t * .82 + .12, 0, 1))) * rng.uniform(.50, 1.12, cnt) * .01
        P, F, uv = strips(p - d * .0003, d, L, np.full(cnt, .00013 if up else .00009), cu * .8, 4, N=np.tile(A(1, 0, 0), (cnt, 1))); out.append((P, F, uv, np.repeat(near, 10)))
    return out
def tearline(M, C, side, c, R):
    """the wet edge between the lower lid and the eye"""
    t = np.linspace(.06, .96, 26); a, near = ring_curve(M, C, side, 2)(t, False); b, _ = ring_curve(M, C, side, 4)(t, False); e = c + nrm(a - c) * (R * .01 + .00025) + A(0, 0, .0006); m = a * .35 + b * .65 + A(0, -.0001, .0002); n = len(t); P = np.concatenate([e, a + A(0, 0, .0002), m]); F = [(j * n + q, j * n + q + 1, (j + 1) * n + q + 1, (j + 1) * n + q) for j in range(2) for q in range(n - 1)]; F = np.array(F); return P, F if side < 0 else F[:, ::-1], np.concatenate([near] * 3)
