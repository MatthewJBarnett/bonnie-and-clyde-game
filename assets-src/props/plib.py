"""Prop builder without Blender (numpy). Every part keeps grain-aligned coordinates; every material recipe becomes one tiling surface;
lettering is composed into one decal surface per asset; dents, warps, chamfers and wear masks are added when it finishes. Run through export.py."""
import sys, os, math, json, random, hashlib, time
H = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.dirname(os.path.dirname(H)); sys.path[:0] = [os.path.join(H, '..', 'rail', 'nobpy'), os.path.join(H, '..', 'rail'), H]
import numpy as np, ptex, tex, npx
from mathutils import Vector as V, Matrix as Mx, Euler, noise as mnoise
from PIL import Image
pi = math.pi; OUT = os.path.join(ROOT, 'unreal', 'BonnieClyde', 'SourceArt', 'props'); TEX = os.path.join(OUT, 'textures'); TMP = os.path.join(ROOT, '.tmp', 'props'); os.makedirs(TEX, exist_ok=True); os.makedirs(TMP, exist_ok=True)
def M(kind, **p): return (kind, p)
def T(loc=(0, 0, 0), rot=(0, 0, 0)): return Mx.Translation(loc) @ Euler(rot).to_matrix().to_4x4()
def frame(a, b):
    x = (V(b) - V(a)).normalized(); up = V((0, 0, 1)) if abs(x.z) < .95 else V((0, 1, 0)); y = up.cross(x).normalized(); z = x.cross(y); m = np.eye(4); m[:3, 0], m[:3, 1], m[:3, 2] = x.a, y.a, z.a; m[:3, 3] = V(a).a; return Mx(m)
def smooth_path(pts, k=4, lim=None):
    P = [V((*p, 0)) if len(p) == 2 else V(p) for p in pts]; n = len(P); dim = len(pts[0])
    if n < 3: return [tuple(p) for p in pts]
    def ang(i): a, b = P[i] - P[i - 1], P[i + 1] - P[i]; return a.angle(b, 0.) if a.length > 1e-6 and b.length > 1e-6 else 9.
    hard = [i in (0, n - 1) or (lim is not None and ang(i) > lim) for i in range(n)]; out = [P[0]]
    for i in range(n - 1):
        a, b = P[i], P[i + 1]; L = (b - a).length
        if L < 1e-6: continue
        ta = (b - a) if hard[i] else (b - P[i - 1]).normalized() * L; tb = (b - a) if hard[i + 1] else (P[i + 2] - a).normalized() * L; st = hard[i] and hard[i + 1]; kk = 1 if st else k
        for j in range(1, kk + 1):
            t = j / kk; t2, t3 = t * t, t ** 3; q = a * (2 * t3 - 3 * t2 + 1) + ta * (t3 - 2 * t2 + t) + b * (3 * t2 - 2 * t3) + tb * (t3 - t2)
            if j == kk and lim is not None and hard[i + 1] and 0 < i + 1 < n - 1:
                c = P[i + 2]; d = min(.0035, L * .3, (c - b).length * .3); u, w = b + (a - b).normalized() * d, b + (c - b).normalized() * d; out += [u, b.lerp((u + w) / 2, .42), w]
            else: out.append(q)
    return [tuple(p)[:dim] for p in out]
class Solid:
    def __init__(s, name, **k): s.name = name; s.k = k
class Asset:
    def __init__(s, name, tex=1024, seed=1): s.name, s.r = name, random.Random(seed); s.parts = []; s.keepm = {}; s.st = [Mx()]; s.chunk = None; s.empties = []; s.names = {}; s.hq = 3; s.target = 60000; s.dent = 1.; s.seed = seed; s.cull = True
    def push(s, loc=(0, 0, 0), rot=(0, 0, 0)): s.st.append(s.st[-1] @ (loc if isinstance(loc, Mx) else T(loc, rot)))
    def pop(s): s.st.pop()
    def u(s, a, b): return s.r.uniform(a, b)
    def mark(s): return len(s.parts)
    def empty(s, name, loc): s.empties.append((name, tuple(s.st[-1] @ V(loc))))
    def solid(s, name, color, rough=.4, metal=0., alpha=1., emit=None, img=None, mask=False):
        if name not in s.keepm: s.keepm[name] = Solid(name, color=color, rough=rough, metal=metal, alpha=alpha, emit=emit, img=img)
        return s.keepm[name]
    def add(s, vs, fs, mat, mx=None, tc=None, tco=None, smooth=True, sharp=35, w=1., src=None, mi=None, mats=None, lod=None, fuv=None, off=None, bev=0., uvs=None):
        W = (s.st[-1] @ (mx or Mx())).m; L = np.array([tuple(v) for v in vs], float); P = L @ W[:3, :3].T + W[:3, 3]; ex = np.ptp(L, axis=0); ax = list(tco) if tco else sorted(range(3), key=lambda i: -ex[i]); tc = np.array([tuple(t) for t in tc], float) if tc is not None else L[:, ax]; o = off or (s.u(0, 30), s.u(0, 30), s.u(0, 30)); fs = [list(f) for f in fs]
        if len(fs) < 900:   # a closed part that is inside out is turned round
            _, iv = np.unique(np.round(L / 1e-6).astype(np.int64), axis=0, return_inverse=True); iv = iv.ravel().tolist(); E = {}; vol = 0.; c = L.mean(0)
            for f in fs:
                g = [iv[i] for i in f]
                for x, y in zip(g, g[1:] + g[:1]):
                    if x != y: E[x, y] = E.get((x, y), 0) + 1
                for i in range(1, len(f) - 1): vol += np.dot(L[f[0]] - c, np.cross(L[f[i]] - c, L[f[i + 1]] - c))
            if vol < -1e-13 and all(E.get((y, x), 0) == n for (x, y), n in E.items()): fs = [f[::-1] for f in fs]; uvs = [u[::-1] for u in uvs] if uvs else None
        if np.linalg.det(W[:3, :3]) < 0: fs = [f[::-1] for f in fs]; uvs = [u[::-1] for u in uvs] if uvs else None
        s.parts.append(dict(P=P, f=fs, tc=tc, o=o, mats=mats or [mat], mi=mi or [0] * len(fs), src=src, fuv=[tuple(fuv(v)) for v in vs] if fuv else None, chunk=s.chunk or 0, rnd=s.r.random(), smooth=smooth, uvs=uvs))
    def box(s, sz, loc=(0, 0, 0), rot=(0, 0, 0), mat=None, b=0., mx=None, taper=1., **k):
        h = [a / 2 for a in sz]; c = min(b or .003, min(sz) * .3, (min(sz) * .14 + .0002) if not b else 9); vs = []; fs = []; ids = {}
        for a in range(3):
            p, q = [i for i in range(3) if i != a]
            for sg in (-1, 1):
                for sp in (-1, 1):
                    for sq in (-1, 1):
                        v = [0, 0, 0]; v[a] = h[a] * sg; v[p] = (h[p] - c) * sp; v[q] = (h[q] - c) * sq; t = 1 + (taper - 1) * (v[2] / sz[2] + .5); ids[a, sg, sp, sq] = len(vs); vs.append((v[0] * t, v[1] * t, v[2]))
        def face(l, n): a, b_, d = [np.array(vs[i]) for i in l[:3]]; return list(l) if np.dot(np.cross(b_ - a, d - a), n) > 0 else list(l)[::-1]
        for a in range(3):
            for sg in (-1, 1): n = [0, 0, 0]; n[a] = sg; fs.append(face([ids[a, sg, x, y] for x, y in ((-1, -1), (1, -1), (1, 1), (-1, 1))], n))
        idx = lambda a, sg: ids[(a, sg[a], *[sg[i] for i in range(3) if i != a])]
        for a in range(3):
            p, q = [i for i in range(3) if i != a]
            for sp in (-1, 1):
                for sq in (-1, 1):
                    g = lambda sa: [sa if i == a else sp if i == p else sq for i in range(3)]; n = [0, 0, 0]; n[p] = sp; n[q] = sq; fs.append(face([idx(p, g(-1)), idx(p, g(1)), idx(q, g(1)), idx(q, g(-1))], n))
        for g in [(x, y, z) for x in (-1, 1) for y in (-1, 1) for z in (-1, 1)]: fs.append(face([idx(0, g), idx(1, g), idx(2, g)], g))
        s.add(vs, fs, mat, mx or T(loc, rot), **k)
    def beam(s, a, b, w, t, mat, roll=0., **k): L = (V(b) - V(a)).length; s.plank(L, w, t, mat, mx=frame(a, b) @ Euler((roll, 0, 0)).to_matrix().to_4x4() @ Mx.Translation((L / 2, 0, 0)), **k)
    def plank(s, L, W, Th, mat, loc=(0, 0, 0), rot=(0, 0, 0), mx=None, jag=(0, 0), bend=None, n=1, wf=None, x0=None, x1=None, **k):
        """Board along X with worn arrises; jag: splintered ends."""
        x0 = -L / 2 if x0 is None else x0; x1 = L / 2 if x1 is None else x1; c = min(.003, Th * .22, W * .2); m = 9 if max(jag) > 0 else 1; ys = [-W / 2 + c + (W - 2 * c) * i / m for i in range(m + 1)]; ring = [(y, -Th / 2) for y in ys] + [(W / 2, -Th / 2 + c), (W / 2, Th / 2 - c)] + [(y, Th / 2) for y in ys[::-1]] + [(-W / 2, Th / 2 - c), (-W / 2, -Th / 2 + c)]; N = len(ring); xs = [x0 + (x1 - x0) * i / n for i in range(n + 1)]; vs = []; fs = []; mi = []
        def jags(d): p = [(s.r.random() ** 1.6) * d for _ in range(m + 1)]; q = [max(0, z - s.r.random() * d * .35) for z in p]; return p + [p[-1], q[-1]] + q[::-1] + [q[0], p[0]]
        e0 = jags(jag[0]) if jag[0] else [0] * N; e1 = jags(jag[1]) if jag[1] else [0] * N
        for i, x in enumerate(xs):
            for j, (y, z) in enumerate(ring): X = x - e0[j] if i == 0 else x + e1[j] if i == n else x; vs.append((X, y * (wf(X) if wf else 1), z))
        for i in range(n):
            for j in range(N): q = (j + 1) % N; fs.append((i * N + j, i * N + q, (i + 1) * N + q, (i + 1) * N + j)); mi.append(0)
        for e, o, jg in ((0, 0, jag[0]), (1, n * N, jag[1])):
            K = 1 if jg else 0
            def f(l): fs.append(tuple(o + i for i in (l[::-1] if e == 0 else l))); mi.append(K)
            top = lambda j: m + 3 + (m - j)
            f([N - 1, 0, top(0), N - 2]); f([m, m + 1, m + 2, top(m)]); [f([j, j + 1, top(j + 1), top(j)]) for j in range(m)]
        tc = [tuple(v) for v in vs]; vs = [bend(*v) for v in vs] if bend else vs; s.add(vs, fs, mat, mx or T(loc, rot), tc=tc, mats=[mat, FRESH], mi=mi, **k)
    def lathe(s, prof, seg=16, mat=None, loc=(0, 0, 0), rot=(0, 0, 0), mx=None, arc=(0, 2 * pi), cap=(True, True), sq=None, jit=0., **k):
        full = abs(arc[1] - arc[0] - 2 * pi) < 1e-4; wood = isinstance(mat, tuple) and mat[0] == 'wood'
        if s.hq > 1 and not jit:
            if seg >= 9 or not full: seg = int(seg * (s.hq if seg < 30 else 2))
            if len(prof) > 2: prof = smooth_path(prof, 4, .62)
        prof = [p for i, p in enumerate(prof) if i == 0 or math.dist(p, prof[i - 1]) > 1e-6]; ns = seg if full else seg + 1; vs = []; tc = []; fs = []; uv = []; ln = [0]; Rm = max(p[0] for p in prof); ids = []
        for i in range(1, len(prof)): ln.append(ln[-1] + math.dist(prof[i], prof[i - 1]))
        for (r, z) in prof:
            if r < 1e-5: ids.append([len(vs)] * (seg + 1)); vs.append((0, 0, z)); continue
            i0 = len(vs); ids.append([i0 + (i % ns if full else i) for i in range(seg + 1)]); vs += [(r * (1 + (s.u(-jit, jit) if jit else 0)) * math.cos(a), r * math.sin(a), z) for a in [arc[0] + (arc[1] - arc[0]) * i / seg for i in range(ns)]]
        da = (arc[1] - arc[0]) * Rm / seg
        for j in range(len(prof) - 1):
            for i in range(seg):
                q = [ids[j][i], ids[j][i + 1], ids[j + 1][i + 1], ids[j + 1][i]]; t = [(da * i, ln[j]), (da * (i + 1), ln[j]), (da * (i + 1), ln[j + 1]), (da * i, ln[j + 1])]; k_ = [z for z in range(4) if q[z] != q[z - 1]]
                if len(k_) < 3: continue
                fs.append([q[z] for z in k_]); uv.append([(t[z][1], t[z][0]) if wood else t[z] for z in k_])
        if full:
            for e, on in ((0, cap[0]), (-1, cap[1])):
                if on and prof[e][0] > 1e-5: l = ids[e][:-1]; l = l[::-1] if e == 0 else l; fs.append(l); uv.append([(vs[i][0], vs[i][1]) for i in l])
        s.add(vs, fs, mat, mx or T(loc, rot), uvs=uv, **k)
    def cyl(s, a, b, r0, mat, r1=None, seg=10, cap=(True, True), split=1, jag=(0, 0), **k):
        r1 = r0 if r1 is None else r1; L = (V(b) - V(a)).length; m = frame(a, b) @ Euler((0, pi / 2, 0)).to_matrix().to_4x4(); k['off'] = k.get('off') or tuple(s.u(0, 30) for _ in range(3))
        if split > 1 and '--broken' in sys.argv and mat[0] == 'wood':
            for i in range(split): s.cyl(V(a).lerp(V(b), i / split), V(a).lerp(V(b), (i + 1) / split - (.004 if i < split - 1 else 0)), r0 + (r1 - r0) * i / split, mat, r1=r0 + (r1 - r0) * (i + 1) / split, seg=seg, jag=(.10 if i else 0, .10 if i < split - 1 else 0), **k)
            return
        if not max(jag): c = min(r0, r1) * .12; pr = [(r0 - c, 0), (r0, c)] + [(r0 + (r1 - r0) * i / split, L * i / split) for i in range(1, split)] + [(r1, L - c), (r1 - c, L)] if L > c * 3 else [(r0, 0), (r1, L)]; h = s.hq; s.lathe(pr, seg, mat, mx=m, cap=cap, **k); return
        seg = max(14, seg * 2); vs = []; fs = []; mi = []; uv = []; rows = [(r0, 0, jag[0], -1), (r0 * .75 + r1 * .25, L * .25, 0, 1), (r0 * .25 + r1 * .75, L * .75, 0, 1), (r1, L, jag[1], 1)]
        for r, z, d, sg in rows: vs += [(r * math.cos(2 * pi * i / seg), r * math.sin(2 * pi * i / seg), z + sg * d * s.r.random() ** 1.5) for i in range(seg)]
        for j in range(3):
            for i in range(seg): q = (i + 1) % seg; fs.append([j * seg + i, j * seg + q, (j + 1) * seg + q, (j + 1) * seg + i]); mi.append(0); uv.append([(vs[z][2], 2 * pi * r0 * t / seg) for z, t in zip(fs[-1], (i, i + 1, i + 1, i))])
        for e, d, z in ((0, jag[0], 0), (3, jag[1], L)):
            c = len(vs); vs.append((0, 0, z + (d * .3 if e else -d * .3)))
            for i in range(seg): q = (i + 1) % seg; f = [e * seg + i, e * seg + q, c]; f = f if e else f[::-1]; fs.append(f); mi.append(1 if d else 0); uv.append([(vs[t][0], vs[t][1]) for t in f])
        s.add(vs, fs, mat, m, uvs=uv, mats=[mat, FRESH], mi=mi, **k)
    def tube(s, pts, r, mat, seg=6, closed=False, cap=True, **k):
        if s.hq > 1:
            seg = max(10, seg * 2) if seg > 4 else max(5, seg)
            if len(pts) > 3 and not closed:
                q = smooth_path([tuple(V(p)) for p in pts], 4)
                if isinstance(r, (list, tuple)): m = len(q) - 1; r = [float(np.interp(i / m * (len(r) - 1), range(len(r)), r)) for i in range(len(q))]
                pts = q
        P = np.array([tuple(V(p)) for p in pts]); n = len(P); t = (np.roll(P, -1, 0) - np.roll(P, 1, 0)) if closed else np.gradient(P, axis=0); t /= np.linalg.norm(t, axis=1, keepdims=True) + 1e-12; up = np.array([0, 0, 1.]) if abs(t[0, 2]) < .9 else np.array([1., 0, 0]); vs = []; fs = []; uv = []; d = np.r_[0, np.cumsum(np.linalg.norm(np.diff(P, axis=0), axis=1))]
        for i in range(n):
            x = np.cross(t[i], up); x /= np.linalg.norm(x) + 1e-12; up = np.cross(x, t[i]); rr = r[i] if isinstance(r, (list, tuple)) else r; vs += [tuple(P[i] + (x * math.cos(2 * pi * j / seg) + up * math.sin(2 * pi * j / seg)) * rr) for j in range(seg)]
        rm = max(r) if isinstance(r, (list, tuple)) else r; c = 2 * pi * rm / seg; nn = n if closed else n - 1; dl = np.linalg.norm(P[0] - P[-1])
        for i in range(nn):
            d1 = d[i + 1] if i + 1 < n else d[-1] + dl
            for j in range(seg): a, b = i * seg, ((i + 1) % n) * seg; fs.append([a + j, b + j, b + (j + 1) % seg, a + (j + 1) % seg]); uv.append([(d[i], c * j), (d1, c * j), (d1, c * (j + 1)), (d[i], c * (j + 1))])
        # orientation: x cross up runs with the path, so flip to face out
        fs = [f[::-1] for f in fs]; uv = [u[::-1] for u in uv]
        if cap and not closed: fs += [list(range(seg)), [(n - 1) * seg + j for j in range(seg - 1, -1, -1)]]; uv += [[(0, 0)] * seg] * 2
        A = np.array(vs); f0 = fs[0]; nrm = np.cross(A[f0[1]] - A[f0[0]], A[f0[2]] - A[f0[0]])
        if nrm @ (A[f0].mean(0) - (P[0] + P[1]) / 2) < 0: fs = [f[::-1] for f in fs]; uv = [u[::-1] for u in uv]
        s.add(vs, fs, mat, uvs=uv, **k)
    def prism(s, pts, th, mat, loc=(0, 0, 0), rot=(0, 0, 0), mx=None, bev=None, **k):
        """Outline (x, z) counter-clockwise seen from the front, th thick along Y, edges eased."""
        pts = [tuple(p) for i, p in enumerate(pts) if math.dist(p, pts[i - 1]) > 1e-6]; ar = sum(pts[i - 1][0] * p[1] - p[0] * pts[i - 1][1] for i, p in enumerate(pts)); pts = pts if ar > 0 else pts[::-1]; n = len(pts); c = min(bev or .003, th * .25); ins = []
        for i in range(n):
            p, a, b = V((*pts[i], 0)), V((*pts[i - 1], 0)), V((*pts[(i + 1) % n], 0)); u, w = (p - a).normalized(), (b - p).normalized(); n1, n2 = V((-u.y, u.x, 0)), V((-w.y, w.x, 0)); d = (n1 + n2); l = d.length; d = d / l if l > 1e-6 else n1; q = p + d * min(c * 1.6, c / max(.4, d.dot(n1))); ins.append((q.x, q.y))
        vs = [(x, -th / 2, z) for x, z in ins] + [(x, -th / 2 + c, z) for x, z in pts] + [(x, th / 2 - c, z) for x, z in pts] + [(x, th / 2, z) for x, z in ins]; fs = [list(range(n)), list(range(4 * n - 1, 3 * n - 1, -1))] + [[r * n + (i + 1) % n, r * n + i, (r + 1) * n + i, (r + 1) * n + (i + 1) % n] for r in range(3) for i in range(n)]; s.add(vs, fs, mat, mx or T(loc, rot), **k)
    def grid(s, fn, nu, nv, mat, th=0., **k):
        if s.hq > 1: nu, nv = (nu * 3 if nu > 1 else nu), (nv * 3 if nv > 1 else nv)
        P = np.array([tuple(fn(i / nu, j / nv)) for i in range(nu + 1) for j in range(nv + 1)], float); q = lambda i, j: i * (nv + 1) + j; G = P.reshape(nu + 1, nv + 1, 3); du = np.linalg.norm(np.diff(G[:, nv // 2], axis=0), axis=1).sum(); dv = np.linalg.norm(np.diff(G[nu // 2], axis=0), axis=1).sum(); fs = [[q(i, j), q(i + 1, j), q(i + 1, j + 1), q(i, j + 1)] for i in range(nu) for j in range(nv)]; tc = [(du * i / nu, dv * j / nv, 0) for i in range(nu + 1) for j in range(nv + 1)]; vs = P
        if th:
            a = np.gradient(G, axis=0); b = np.gradient(G, axis=1); N = np.cross(a, b); N /= np.linalg.norm(N, axis=2, keepdims=True) + 1e-12; vs = np.concatenate([P, P - N.reshape(-1, 3) * th]); m = len(P); rim = [q(i, 0) for i in range(nu)] + [q(nu, j) for j in range(nv)] + [q(i, nv) for i in range(nu, 0, -1)] + [q(0, j) for j in range(nv, 0, -1)]; fs = fs + [[i + m for i in f[::-1]] for f in fs] + [[rim[(i + 1) % len(rim)], rim[i], rim[i] + m, rim[(i + 1) % len(rim)] + m] for i in range(len(rim))]; tc = tc + tc
        s.add(vs, fs, mat, tc=tc, **k)
    def blob(s, sz, mat, loc=(0, 0, 0), rot=(0, 0, 0), e=.6, nz=.06, nf=3., nu=12, nv=8, flat=0., mx=None, **k):
        if s.hq > 1: nu, nv = nu * 3, nv * 3
        sp = lambda x: math.copysign(abs(x) ** e, x); o = V((s.u(0, 90), s.u(0, 90), s.u(0, 90))); vs = []; ids = []
        for j in range(nv + 1):
            ph = -pi / 2 + pi * j / nv; pole = j in (0, nv); row = []
            for i in range(1 if pole else nu): a = 2 * pi * i / nu; c = 0 if pole else sp(math.cos(ph)); v = V((sz[0] / 2 * c * sp(math.cos(a)), sz[1] / 2 * c * sp(math.sin(a)), sz[2] / 2 * sp(math.sin(ph)))); f = 1 + nz * 2 * mnoise.noise(V((v.x / sz[0], v.y / sz[1], v.z / sz[2])) * nf + o); w = v * f; w.z = max(w.z, -sz[2] / 2 * (1 - flat)); row.append(len(vs)); vs.append(tuple(w))
            ids.append(row * nu if pole else row)
        fs = []
        for j in range(nv):
            for i in range(nu): q = [ids[j][i], ids[j][(i + 1) % nu], ids[j + 1][(i + 1) % nu], ids[j + 1][i]]; q = [z for t, z in enumerate(q) if z != q[t - 1]]; fs.append(q)
        s.add(vs, fs, mat, mx or T(loc, rot), **k)
    def ring(s, r, z, mat, rb=.004, w=.03, seg=16, taper=0., **k): s.lathe([(r, z - w / 2), (r + rb, z - w / 2), (r + rb + taper, z + w / 2), (r + taper, z + w / 2)], seg, mat, cap=(False, False), **k)
    def bolt(s, p, d, r, mat, h=None, seg=6, **k): p = V(p); d = V(d).normalized(); h = h or r * .7; q = s.hq; s.hq = 1; s.cyl(p, p + d * h, r, mat, r1=r * .86, seg=seg, cap=(False, True), **k); s.hq = q
    def finish(s, tags='', notes='', col=None, views=None, chunks=False, floor=True, **_): finish(s, tags, notes, col, views, chunks, floor)
FRESH = M('wood', color=(.46, .33, .19), grey=0., crack=.4, dust=.15)
def seedof(spec): return int(hashlib.md5(repr((spec[0], sorted((k, v) for k, v in spec[1].items() if k != 'img'))).encode()).hexdigest()[:6], 16)
DEFS = {}; FRACTURE = dict(phone_booth=(11, 'parts'), bench=(6, 'parts'), fire_hydrant=(6, 'faces'), street_lamp=(6, 'faces'), street_lamp_triple=(8, 'faces'), road_lamp=(5, 'parts'), telegraph_pole=(7, 'parts'), mailbox=(5, 'faces'), police_call_box=(6, 'faces'), traffic_signal=(7, 'faces'), pushcart=(9, 'parts'), farm_wagon=(12, 'parts'), sandwich_board=(4, 'parts'), grave_cross=(5, 'faces'), milk_can=(2, 'faces'), trash_can=(4, 'faces'), farm_gate=(6, 'parts'), scarecrow=(5, 'parts'), hay_bale=(5, 'faces'), shop_sign_hanging=(4, 'parts'), billboard=(14, 'parts'))
def tidy(spec): return (spec[0], {k: v for k, v in spec[1].items() if k in ('color', 'color2', 'paint', 'wear', 'grey', 'crack', 'soil', 'soot', 'tarnish', 'tcolor', 'spangle', 'metal', 'rough', 'weave', 'stain', 'lichen', 'streak', 'depth')})
def surface(spec):
    spec = tidy(spec); key = f'{spec[0]}_{seedof(spec) & 0xffff:04x}'
    if key in DEFS: return key
    p = dict(spec[1]); p['seed'] = seedof(spec) % 9973; fs = [os.path.join(TEX, f'T_{key}_{x}.jpg') for x in ('BC', 'ORM', 'N')]; jf = os.path.join(TMP, 'tex', key + '.json'); ver = 'p6'
    if os.path.exists(jf) and all(map(os.path.exists, fs)) and json.load(open(jf))['v'] == ver: d = json.load(open(jf))
    else:
        c, r, m, h, S, _k = ptex.KIND[spec[0]](p, 1024); st = 1.; avg = writemaps(fs, c, r, m, h, S / 1024, S / 1024); d = dict(v=ver, S=S, avg=avg); os.makedirs(os.path.dirname(jf), exist_ok=True); json.dump(d, open(jf, 'w'))
    DEFS[key] = dict(S=d['S'], avg=d['avg'], spec=spec, files=fs, kind=spec[0], name=key); return key
def writemaps(fs, c, r, m, h, px, py):
    gx = (np.roll(h, -1, 1) - np.roll(h, 1, 1)) / px / 2; gy = (np.roll(h, -1, 0) - np.roll(h, 1, 0)) / py / 2; N = np.dstack([-gx, gy, np.ones_like(gx)]); N /= np.linalg.norm(N, axis=2, keepdims=True); o = np.clip(1 + (h - ptex.noise(h.shape[0], 1) * 0 - h.mean()) * 60, .5, 1) if h.shape[0] == h.shape[1] else np.ones_like(h); one = np.ones_like(h)
    for f, a, q in zip(fs, (c, np.dstack([o, np.clip(r, .04, 1) * one, np.clip(m, 0, 1) * one]), N * .5 + .5), (88, 86, 90)): Image.fromarray((np.clip(a, 0, 1) * 255 + .5).astype(np.uint8)[::-1]).save(f, quality=q, subsampling=0 if f.endswith('_N.jpg') else 2)
    return [*[float(x) for x in (np.clip(c, 0, 1) ** 2.2).mean((0, 1))], float(np.mean(r)), float(np.mean(m))]
def decal(a, spec, items):
    """One picture holding the base surface with the lettering worn into it. items: [(uv list, physical scale)] in art space. -> key, (u0, v0, w, h)"""
    im = spec[1]['img']; art = np.asarray(im, 'f4') / 255; U = np.array([p for u, _ in items for p in u]); lo = np.maximum(U.min(0), -4); hi = np.minimum(U.max(0), 5); sx, sy = np.sqrt(np.maximum(np.linalg.lstsq(np.concatenate([q[0] for _, q in items]), np.concatenate([q[1] for _, q in items]), rcond=None)[0], 1e-4)); w, h = hi - lo; W, H_ = w * sx, h * sy; dens = min(im.size[0] / sx, 4096 / max(W, H_), 2400); nx, ny = [max(64, int(round(d * dens / 4) * 4)) for d in (W, H_)]
    b = tidy(spec); p = dict(b[1]); p['seed'] = seedof(b) % 9973 + a.seed; n = 2048; c, r, m, hh, S, _ = ptex.KIND[b[0]](p, n); keep = tex.LAST; yy, xx = np.mgrid[0:ny, 0:nx]; X = xx / nx * W; Y = yy / ny * H_; i = (Y / S * n).astype(int) % n, (X / S * n).astype(int) % n; C_, R_, M_, h_, K = c[i], r[i], m[i], hh[i], keep[i]
    u = lo[0] + (xx + .5) / nx * w; v = lo[1] + (yy + .5) / ny * h; inside = (u >= 0) & (u < 1) & (v >= 0) & (v < 1); ax = np.clip(u * im.size[0], 0, im.size[0] - 1).astype(int); ay = np.clip((1 - v) * im.size[1], 0, im.size[1] - 1).astype(int); t = art[ay, ax]; al = t[..., 3] * inside; g = tex.noise(1024, a.seed + 77, 1.5); f = tex.noise(1024, a.seed + 78, .9); j = (yy * 1024 // max(nx, ny)) % 1024, (xx * 1024 // max(nx, ny)) % 1024; full = (art[..., 3] > .98).mean() > .9
    wear = tex.ss(.90, .72, .6 * g[j] + .4 * f[j]) if not full else tex.ss(1.02, .86, .55 * g[j] + .45 * f[j]); k = (al * K * (.35 + .62 * wear))[..., None] if b[0] in ('wood', 'cloth') else (al * K * (.55 + .42 * wear))[..., None]
    if full: k = (al * K * (.25 + .75 * wear))[..., None]
    fade = t[..., :3] * (.88 + .16 * g[j])[..., None] + .03; C_ = C_ * (1 - k) + fade * k; R_ = R_ * (1 - k[..., 0] * .3) + k[..., 0] * .18; key = f'decal_{a.name}' + (f'_{len(a.decals)}' if a.decals else ''); fs = [os.path.join(TEX, f'T_{key}_{x}.jpg') for x in ('BC', 'ORM', 'N')]; avg = writemaps(fs, C_, R_, M_, h_, W / nx, H_ / ny); DEFS[key] = dict(S=0, size=(W, H_), avg=avg, spec=b, files=fs, kind=b[0], name=key); a.decals.append(key); return key, (lo[0], lo[1], w, h)
CHIP = dict(wood=(.40, .33, .24), paint=(.17, .115, .08), metal=(.30, .27, .25), cloth=(.5, .46, .38), stone=(.55, .53, .5), plain=(.4, .36, .3))
def matdef(key):
    d = DEFS[key]
    if d.get('solid'):
        k = d['solid'].k; m = dict(name=d['name'], extras=dict(flat=1), pbrMetallicRoughness=dict(baseColorFactor=[*k['color'][:3], k['alpha']], metallicFactor=k['metal'], roughnessFactor=k['rough']))
        if k['alpha'] < 1: m['alphaMode'] = 'BLEND'; m['doubleSided'] = True
        if k['emit']: m['emissiveFactor'] = [min(1, x) for x in k['emit'][:3]]
        return m
    v = d['avg']; return dict(name=key, doubleSided=d.get('two', False), pbrMetallicRoughness=dict(baseColorFactor=[*[min(1, x) for x in v[:3]], 1], metallicFactor=min(1, v[4]), roughnessFactor=min(1, v[3])))
def entry(key):
    d = DEFS[key]; r = dict(base_color=f'textures/T_{key}_BC.jpg', orm=f'textures/T_{key}_ORM.jpg', normal=f'textures/T_{key}_N.jpg', kind=d['kind'], tint=[1, 1, 1], chip=list(CHIP[d['kind']]), grime=.55 if d['kind'] in ('plain', 'cloth') else 1.)
    r['size_m'] = [d['S']] * 2 if d['S'] else [round(x, 3) for x in d['size']]; r['clamp'] = not d['S']; return r
def finish(a, tags, notes, col, views, chunks, floor):
    import export; t0 = time.time(); a.decals = []; nodes = {}; base_name = a.name; fr = None
    if '--broken' in sys.argv and not chunks: fr = FRACTURE.get(a.name, (6, 'parts')); a.name += '_broken'; tags += ' broken'; notes = f'{notes}; broken into {fr[0]} pieces, one node each, in place'; chunks = True; col = None; a.names = {}; a.cull = False
    if fr and fr[1] == 'parts':   # whole boards and fittings fall apart in clumps
        c = np.array([p['P'].mean(0) for p in a.parts]); w = np.array([np.ptp(p['P'], axis=0).max() for p in a.parts]); rg = np.random.default_rng(a.seed); big = np.argsort(-w)[:max(fr[0] * 2, 1)]; K = c[rg.permutation(big)[:fr[0]]].copy()
        for _ in range(8):
            l = np.argmin(((c[:, None] - K[None]) ** 2).sum(2), 1)
            for i in range(len(K)):
                if (l == i).any(): K[i] = np.average(c[l == i], axis=0, weights=w[l == i])
        u = {v: i for i, v in enumerate(sorted(set(l.tolist())))}; [p.__setitem__('chunk', u[int(q)]) for p, q in zip(a.parts, l)]
    elif fr: [p.__setitem__('chunk', 0) for p in a.parts]
    O = {}; dec = {}
    nm = (lambda c: a.names.get(c, f'chunk_{c}')) if chunks else (lambda c: a.name)
    fuv = {}
    for pi_, p in enumerate(a.parts):     # collect lettered faces first
        if not p['src']: continue
        for fi, f in enumerate(p['f']):
            Q = p['P'][f]; n = np.cross(Q, np.roll(Q, -1, 0)).sum(0)
            n = V(n / (np.linalg.norm(n) + 1e-12)); uv = [p['src'](V(q), n) for q in Q]
            if any(x is None for x in uv): continue
            uv = np.array(uv, float); sp = p['mats'][p['mi'][fi]]
            if not (isinstance(sp, tuple) and sp[1].get('img') is not None) or uv.max(0).min() < -.3 or uv.min(0).max() > 1.3: continue
            e = np.roll(Q, -1, 0) - Q; d = np.roll(uv, -1, 0) - uv; L = np.linalg.norm(e, axis=1); A = np.c_[d[:, 0] ** 2, d[:, 1] ** 2]; s2 = (A, L ** 2); fuv[pi_, fi] = uv; dec.setdefault(id(sp[1]['img']), [sp, []])[1].append((uv.tolist(), s2, np.ptp(uv[:, 0]) * np.ptp(uv[:, 1])))
    done = {}
    for k, (sp, it) in dec.items(): big = max(x[2] for x in it); done[k] = decal(a, sp, [(u, s) for u, s, _ in it]) if 1 else 0; key, (u0, v0, w, h) = done[k]; al = np.array([q for u, _, _ in it for q in u])
    for pi_, p in enumerate(a.parts):
        c = p['chunk']; k = nm(c); nd = nodes.setdefault(k, dict(o=(0, 0, 0), v=[], f=[], uv=[], m=[], c=[], sm=[], parent=None)); b0 = len(nd['v']); nd['v'] += [tuple(x) for x in p['P']]; tc = p['tc']; o = p['o']
        for fi, f in enumerate(p['f']):
            sp = p['mats'][p['mi'][fi]]
            if isinstance(sp, Solid):
                key = sp.name + ('@' + a.name if sp.k['img'] is not None else '')
                if key not in DEFS:
                    DEFS[key] = dict(solid=sp, name=sp.name, S=1, kind='plain')
                    if sp.k['img'] is not None: fn = f'T_{sp.name}_{a.name}_BC.png'; sp.k['img'].save(os.path.join(TEX, fn)); DEFS[key]['file'] = fn; DEFS[key]['name'] = sp.name + '_' + a.name
                uv = [p['fuv'][i] for i in f] if p['fuv'] else [(0, 0)] * len(f)
            elif (pi_, fi) in fuv and id(sp[1]['img']) in done:
                key, (u0, v0, w, h) = done[id(sp[1]['img'])]; uv = [((u - u0) / w, (v - v0) / h) for u, v in fuv[pi_, fi]]
            else:
                key = surface(sp); S = DEFS[key]['S']
                if p['uvs']: uv = [(u / S + o[0], v / S + o[1]) for u, v in p['uvs'][fi]]
                else:
                    t = tc[f]; ex = np.ptp(t, axis=0); q = 2 if ex[2] > ex[1] else 1; uv = [((x[0] if ex[0] > 1e-5 or 1 else 0) / S + o[0], x[q] / S + o[1]) for x in t] if ex[0] > .02 * max(ex[1], ex[2]) else [(x[1] / S + o[0], x[2] / S + o[1]) for x in t]
            if isinstance(sp, tuple) and not a.cull: DEFS[key]['two'] = True
            nd['f'].append(tuple(i + b0 for i in f)); nd['uv'].append(uv); nd['m'].append(key); nd['c'].append(p['rnd']); nd['sm'].append(p['smooth'])
    if fr and fr[1] == 'faces':   # cast iron and stone: shells crack along rough lines
        nd = next(iter(nodes.values())); ks = {}; P, N_, U_, m_, r_, A_ = npx.densify(npx.soup(nd, ks), max(.012, float(np.ptp(np.array(nd['v']), axis=0).max()) / 70), 90000); kn = list(ks); ct = P.mean(1); rg = np.random.default_rng(a.seed + 1); sd = [ct[rg.integers(len(ct))]]
        while len(sd) < fr[0]: d = np.min([((ct - q) ** 2).sum(1) for q in sd], 0); sd.append(ct[rg.choice(len(ct), p=d / d.sum())])
        z = np.stack([npx.noise3(ct * 22, 1., k, 2) - .5 for k in range(3)], 1) * .10 * min(1, np.ptp(ct, axis=0).max()); l = np.argmin(np.stack([((ct + z - q) ** 2).sum(1) for q in sd], 1), 1); nodes = {}
        for j, k in enumerate(sorted(set(l.tolist()))):
            f = l == k; q = np.c_[np.round(P[f].reshape(-1, 3) / 2e-6), np.repeat(np.round(r_[f] * 1e7), 3)].astype(np.int64); _, fi, iv = np.unique(q, axis=0, return_index=True, return_inverse=True); iv = iv.ravel().reshape(-1, 3); ok = (iv[:, 0] != iv[:, 1]) & (iv[:, 1] != iv[:, 2]) & (iv[:, 0] != iv[:, 2]); nodes[f'chunk_{j}'] = dict(o=(0, 0, 0), v=[tuple(x) for x in P[f].reshape(-1, 3)[fi]], f=[tuple(x) for x in iv[ok].tolist()], uv=[[tuple(p) for p in t] for t in U_[f][ok].tolist()], m=[kn[x] for x in m_[f][ok]], c=r_[f][ok].tolist(), sm=[True] * int(ok.sum()), parent=None)
    pts = np.concatenate([np.array(n['v']) for n in nodes.values()]); size = np.ptp(pts, axis=0); dg = float(np.linalg.norm(size))
    if chunks:
        for k, n in nodes.items(): q = np.array(n['v']); c = (q.min(0) + q.max(0)) / 2; c[2] = q[:, 2].min() if a.names else c[2]; n['v'] = [tuple(x) for x in q - c]; n['o'] = tuple(c)
    if '--texonly' in sys.argv: print('textures', a.name, flush=True); return
    # gentle deformation: boards warp, sheet metal dents
    class B: pass
    b = B(); b.nodes = nodes; b.name = a.name; b.empties = a.empties; r = random.Random(a.seed); ds = [(np.array(pts[r.randrange(len(pts))]), r.uniform(.03, .09), r.uniform(.001, .0045) * a.dent) for _ in range(int(min(50, 5 + dg * 9)))]; am = min(.0022, .0016 * dg + .0004)
    def field(P, rnd):
        q = P * 3.1 + rnd[:, None] * 40; d = np.stack([npx.noise3(q, 1., k * 7, 2) - .5 for k in range(3)], 1) * 2 * am
        for c, R, h in ds:
            e = np.linalg.norm(P - c, axis=1) / R; i = e < 1
            if i.any(): v = c - pts.mean(0); v[2] *= .3; v /= np.linalg.norm(v) + 1e-9; d[i] -= v * (h * (1 - e[i] ** 2) ** 2)[:, None]
        return d
    reach = min(1.3, max(.12, dg * .35)); reach = .12 if chunks else reach; prims, O, info = npx.finish(b, a.target, .75, min(1.2, max(.10, size[2] * .28)), None if (chunks or not floor) else 0., reach, lmin=.004, pxmin=.0012, field=field, cavmin=.35 if chunks else .0)
    if chunks: b.cols = [((O[k] + (np.min([p[1].min(0) for p in pr], 0) + np.max([p[1].max(0) for p in pr], 0)) / 2), np.maximum(.01, np.max([p[1].max(0) for p in pr], 0) - np.min([p[1].min(0) for p in pr], 0))) for k, pr in prims.items()]
    else: b.cols = [(c, z) for z, c in col] if col is not None else [((info['lo'] + info['hi']) / 2, info['hi'] - info['lo'])]
    if '--noexport' not in sys.argv: export.save(b, a, prims, O, info, tags, notes, chunks)
    if any(x.startswith('--look') for x in sys.argv):
        mid = V((info['lo'] + info['hi']) / 2); rad = np.linalg.norm(info['hi'] - info['lo']) / 2; vs = [(tuple(mid + V(v).normalized() * rad * 4.1), tuple(mid), 55) if not hasattr(v[0], '__len__') else v for v in (views or ((-.9, -1.5, .55),))]; export.LK.look(a.name, prims, O, list(enumerate(vs)), info['lo'][2] if chunks or not floor else 0.)
    print('done', a.name, f'{time.time() - t0:.0f}s', flush=True)
def planar(x0, z0, x1, z1, back=False, axis='x', only=None):
    def f(co, n):
        if axis == 'x':
            if n.y < -.15: return ((co.x - x0) / (x1 - x0), (co.z - z0) / (z1 - z0))
            if back and n.y > .15: return ((-co.x - x0) / (x1 - x0), (co.z - z0) / (z1 - z0))
        elif axis == 'y':
            if n.x > .15: return ((co.y - x0) / (x1 - x0), (co.z - z0) / (z1 - z0))
            if back and n.x < -.15: return ((-co.y - x0) / (x1 - x0), (co.z - z0) / (z1 - z0))
        elif axis == 'z' and n.z > .3: return ((co.x - x0) / (x1 - x0), (co.y - z0) / (z1 - z0))
        return None
    return f
FN = '/usr/share/fonts/truetype/'; FONTS = dict(sans=FN + 'freefont/FreeSansBold.ttf', serif=FN + 'freefont/FreeSerifBold.ttf', slab=FN + 'dejavu/DejaVuSerif-Bold.ttf', italic=FN + 'freefont/FreeSerifBoldItalic.ttf', gothic=FN + 'liberation/LiberationSans-Bold.ttf', stencil=FN + 'liberation/LiberationMono-Bold.ttf', oblique=FN + 'freefont/FreeSansBoldOblique.ttf')
class Art:
    """Transparent (or filled) canvas; px coordinates from the top left."""
    def __init__(s, w, h, bg=None):
        from PIL import Image, ImageDraw
        s.w, s.h = w, h; s.im = Image.new('RGBA', (w, h), bg or (0, 0, 0, 0)); s.d = ImageDraw.Draw(s.im)
    def text(s, t, cx, cy, h, font='sans', fill=(20, 20, 20), w=None, stroke=0, sfill=None, shadow=None, spacing=0):
        """Text centred at cx,cy with cap height h, stretched to width w if given."""
        from PIL import Image, ImageDraw, ImageFont
        f = ImageFont.truetype(FONTS[font], 200); W = int(sum(f.getlength(c) + spacing * 200 for c in t)) + 80; L = Image.new('L', (W, 320), 0); S = Image.new('L', (W, 320), 0); d = ImageDraw.Draw(L); d2 = ImageDraw.Draw(S); x = 40
        if spacing == 0: d.text((40, 40), t, 255, f); d2.text((40, 40), t, 255, f, stroke_width=int(stroke))
        else:
            for c in t: d.text((x, 40), c, 255, f); d2.text((x, 40), c, 255, f, stroke_width=int(stroke)); x += f.getlength(c) + spacing * 200
        cap = f.getbbox('H'); bb = L.getbbox(); k = h / (cap[3] - cap[1]); nw = int(w or (bb[2] - bb[0]) * k); box = (bb[0] - stroke, 40 + cap[1] - 60, bb[2] + stroke, min(320, 40 + cap[3] + 60)); sx = nw / (bb[2] - bb[0])
        siz = (max(1, int((box[2] - box[0]) * sx)), max(1, int((box[3] - box[1]) * k))); L = L.crop(box).resize(siz, Image.LANCZOS); S = S.crop(box).resize(siz, Image.LANCZOS); p = (int(cx - siz[0] / 2), int(cy - siz[1] / 2))
        def put(m, col, q): s.im.paste(Image.new('RGBA', siz, (*col, 255)), q, m)
        if shadow: put(S if stroke else L, shadow[0], (p[0] + shadow[1], p[1] + shadow[1]))
        if stroke: put(S, sfill, p)
        put(L, fill, p); return s
    def bpy(s, name): return s.im
def run(table):
    a = [x for x in sys.argv[1:] if not x.startswith('--')]
    for n, f in table.items():
        if a and n not in a: continue
        try: f()
        except Exception: import traceback; print('FAILED', n, flush=True); traceback.print_exc(); sys.stderr.flush()
