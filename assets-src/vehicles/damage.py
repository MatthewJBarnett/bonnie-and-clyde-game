"""What happens to a car: exchange parts made from the finished GLB of any car (ours or contributor 2's), and the burnt-out wreck.
tools/blender.sh assets-src/vehicles/damage.py <car,car...|all>        needs only numpy and Pillow; first makes <car>_lite.glb (lods.py) if it is missing
Writes SourceArt/vehicles/<car>_damage.glb: nodes <part>_d1 (hurt) and <part>_d2 (ruined) with the pivot of <part>, so that a mesh can be swapped in place;
<car>_burnt.glb: a complete wreck; catalog_damage.json. How the game uses them: docs/unreal/INTEGRATION.md, "Vehicle damage"."""
import sys, os, json, math, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from PIL import Image
import glbio as G, bullets as BL, simplify as S
from glbio import A, unit, Prim, Part
ROOT, VEH, TMP = BL.ROOT, BL.OUT, BL.TMP; ss = BL.ss
X, Y, Z = np.eye(3)

# ================================================================ sheet metal
def _h(i, seed):
    n = (i[..., 0] * 374761393 + i[..., 1] * 668265263 + i[..., 2] * 2147483647 + seed * 69069) & 0xffffffff; n = ((n ^ (n >> 13)) * 1274126177) & 0xffffffff; n ^= n >> 16
    return np.stack([(n & 1023) / 511.5 - 1, ((n >> 10) & 1023) / 511.5 - 1, ((n >> 20) & 1023) / 511.5 - 1], -1)
ROT = np.linalg.qr(np.random.default_rng(5).normal(size=(3, 3)))[0]
def folds(p, lam, seed):
    """A field of flat facets that meet in sharp creases, three numbers from -1 to 1: what thin steel does when it is crushed. Linear inside random tetrahedra."""
    q = (p @ ROT) / lam; q = q + .28 * np.sin(q[:, [1, 2, 0]] * 1.9 + seed) + .11 * np.sin(q[:, [2, 0, 1]] * 4.3 + seed * 2); i = np.floor(q).astype(np.int64); f = q - i; o = np.argsort(-f, 1); fs = np.take_along_axis(f, o, 1); w = np.stack([1 - fs[:, 0], fs[:, 0] - fs[:, 1], fs[:, 1] - fs[:, 2], fs[:, 2]], 1); out = w[:, :1] * _h(i, seed); c = i.copy()
    for k in range(3): c = c.copy(); c[np.arange(len(c)), o[:, k]] += 1; out = out + w[:, k + 1:k + 2] * _h(c, seed)
    return out
def crease(t, at, wide): return np.maximum(0, 1 - np.abs(t - at) / wide)      # a roof shape: one sharp fold
def bell(p, c, r): d = ((p - A(c)) / A(r)); return np.maximum(0, 1 - (d * d).sum(1)) ** 1.6
def dent(p, c, r, push, seed=1, fold=.35):
    """Something hard hit here: a flat bottom, a rim that folds."""
    b = bell(p, c, r); f = folds(p, float(np.min(r)) * .55, seed); return A(push) * (np.minimum(b * 1.35, 1) * (1 + fold * f[:, 0]))[:, None] + f * (np.linalg.norm(push) * .16 * np.sqrt(b))[:, None]

def bend(part, field, name, fine=.014, scuff=None, glass=True, pivot=None, wear=1.):
    """Moves the points of a part by `field` (points -> way), splits triangles where it folds, turns normals along, and marks creases in the vertex colour (alpha below 1: torn paint; red, green and blue stay 1 because glTF multiplies the colour with them)."""
    out = Part(name, part.at if pivot is None else pivot, [], None)
    for q in part.prims:
        clear = q.mat.startswith(('glass', 'light', 'plate'))
        if clear and not glass: continue
        if not clear: # large parts get a coarser net, so that no part grows beyond some 200,000 triangles while it is bent
            e = [q.P[q.T[:, i]] for i in range(3)]; ar = np.linalg.norm(np.cross(e[1] - e[0], e[2] - e[0]), axis=1) / 2; L = np.linalg.norm(e[1] - e[0], axis=1) + np.linalg.norm(e[2] - e[0], axis=1); mv = np.linalg.norm(field(sum(e) / 3), axis=1) > .003; fine_ = max(fine, math.sqrt(2.5 * ar[mv].sum() / 170000), 1.2 * L[mv].sum() / 170000); q = G.refine(q, lambda m: np.where(np.linalg.norm(field(m), axis=1) > .003, fine_, 9.), rounds=5)
        h = .003; D = field(q.P); on = np.linalg.norm(D, axis=1) > 2e-4; J = np.tile(np.eye(3), (len(q.P), 1, 1)); W = q.P[on]
        if on.any(): J[on] += np.stack([(field(W + h * e) - field(W - h * e)) / (2 * h) for e in (X, Y, Z)], 2)
        det = np.linalg.det(J); ok = np.abs(det) > .02; N = q.N.copy(); N[ok] = unit(np.einsum('nji,nj->ni', np.linalg.inv(J[ok]), q.N[ok]) * np.sign(det[ok])[:, None])
        k = fine * .75; lap = np.zeros(len(q.P)); lap[on] = np.linalg.norm(sum(field(W + k * e) + field(W - k * e) for e in (X, Y, Z)) - 6 * D[on], axis=1) if on.any() else 0; w = ss(lap, .0045, .0150) * .52 * wear
        if scuff is not None: w = np.maximum(w, scuff(q.P) * .95 * ss(BL.fbm(q.P[:, 1] / .30 + 9, (q.P[:, 2] + .3 * q.P[:, 0]) / .022 + 9, 17, 3), .36, .64))
        P = q.P + D; out.prims.append(Prim(q.mat, P, N, q.U, q.T, q.V, np.stack([0 * w + 1, 0 * w + 1, 0 * w + 1, 1 - w], 1)))
    for i, q in enumerate(out.prims): # points only where the folds need them
        n = len(part.prims[i].T) if glass else 0
        if n and len(q.T) > max(2500, n * 1.35): out.prims[i] = S.simplify(q, int(max(2500, n * 1.35)), limit=.0015, shade=.08)
    return out
def clip(q, val):
    """Keeps the side of a prim where val > 0 and cuts triangles exactly along the line."""
    v = val; s = v[q.T] > 0; k = s.sum(1); T = [q.T[k == 3]]; n = len(q.P); a_, b_, t_ = [], [], []; add = 0
    for r in range(3):
        i = np.nonzero((k == 1) & s[:, r])[0]; t = np.roll(q.T[i], -r, 1); m = len(i); a_ += [t[:, 0], t[:, 0]]; b_ += [t[:, 1], t[:, 2]]; e = n + add + np.arange(m); T.append(np.stack([t[:, 0], e, e + m], 1)); add += 2 * m
        i = np.nonzero((k == 2) & ~s[:, r])[0]; t = np.roll(q.T[i], -r, 1); m = len(i); a_ += [t[:, 0], t[:, 0]]; b_ += [t[:, 1], t[:, 2]]; e = n + add + np.arange(m); T += [np.stack([e, t[:, 1], t[:, 2]], 1), np.stack([e, t[:, 2], e + m], 1)]; add += 2 * m
    a, b = np.concatenate(a_).astype(int), np.concatenate(b_).astype(int); w = (v[a] / np.where(np.abs(v[a] - v[b]) < 1e-12, 1e-12, v[a] - v[b]))[:, None]; mix = lambda x: None if x is None else np.vstack([x, x[a] * (1 - w) + x[b] * w]); T = np.concatenate(T).astype(int); r = Prim(q.mat, mix(q.P), unit(mix(q.N)), mix(q.U), T, mix(q.V), mix(q.C)); return r.keep(np.ones(len(T), bool))
def zigzag(t, seed, n, lo, hi, period=2 * math.pi):
    """Random broken line over an angle or a length."""
    r = np.random.default_rng(seed); x = np.sort(r.uniform(0, period, n)); y = r.uniform(lo, hi, n); y[::2] = lo + (y[::2] - lo) * .35; return np.interp(np.mod(t, period), np.r_[x[-1] - period, x, x[0] + period], np.r_[y[-1], y, y[0]])
def pieces(part):
    """[(prim, triangles mask, low corner, high corner)] of the separate pieces of a part."""
    out = []
    for q in part.prims:
        c = G.components(q.P, q.T); n = c.max() + 1; lo, hi = np.full((n, 3), 1e9), np.full((n, 3), -1e9)
        for i in range(3): np.minimum.at(lo, c, q.P[q.T[:, i]]); np.maximum.at(hi, c, q.P[q.T[:, i]])
        out += [(q, c == i, lo[i], hi[i]) for i in range(n)]
    return out
def box(part): P = np.vstack([q.P for q in part.prims]); return P.min(0), P.max(0)
def rot(axis, a):
    k = unit(A(axis, float)); K = A([[0, -k[2], k[1]], [k[2], 0, -k[0]], [-k[1], k[0], 0]]); return np.eye(3) + math.sin(a) * K + (1 - math.cos(a)) * K @ K
def turn(part, R, c):
    for q in part.prims: q.P = (q.P - c) @ R.T + c; q.N = q.N @ R.T
    return part

# ================================================================ parts
def fender(p, hub, s, f):
    """s: 1 left, -1 right. f: -1 front, 1 rear."""
    lo, hi = box(p); An = (hi[1] - hub[1]) if f > 0 else (hub[1] - lo[1]); out = hi[0] if s > 0 else lo[0]; top = hi[2]; sd = int(7 + s * 2 + f)
    along = lambda P: (P[:, 1] - hub[1]) * f; wide = lambda P: ss(np.abs(P[:, 0]), abs(out) - .45, abs(out) - .05)
    def one(P):
        a = along(P); d = dent(P, (out - s * .05, hub[1] + f * An * .72, top - .13), (.19, .17, .19), (-s * .030, -f * .042, -.030), sd); d = d + dent(P, (out - s * .02, hub[1] - f * .16, top - .06), (.13, .22, .13), (-s * .034, 0, -.018), sd + 1)
        lip = ss(a, An * .5, An) * ss(np.abs(P[:, 0]), abs(out) - .16, abs(out)) * ss(top - P[:, 2], .10, .3); return d + np.outer(lip, (s * .018, -f * .035, .012)) + folds(P, .10, sd + 2) * (.004 * ss(a, 0, An))[:, None]
    def two(P):
        a = along(P); t = np.clip((a - .22 * An) / (.78 * An), 0, 1); w = .55 + .45 * wide(P); back = .165 * t ** 1.15 * w; up = .085 * crease(t, .42, .40) - .075 * t ** 2; o = s * (.050 * crease(t, .55, .45) - .02 * t)
        d = np.stack([o * w, -f * back, up * w], 1) + folds(P, .135, sd) * (.036 * np.sqrt(t) * w)[:, None] + folds(P, .06, sd + 3) * (.012 * np.sqrt(t))[:, None]
        return d + dent(P, (out, hub[1] - f * .10, top - .08), (.2, .30, .2), (-s * .07, 0, -.045), sd + 5, .5)
    sc = lambda P: ss(along(P), An * .62, An * .95) * wide(P) * .62
    return [bend(p, one, p.name + '_d1', .013, lambda P: sc(P) * .75), bend(p, two, p.name + '_d2', .012, sc)]

def door(p, s):
    lo, hi = box(p); c = (lo + hi) / 2; x = hi[0] if s > 0 else lo[0]; h, w = hi[2] - lo[2], hi[1] - lo[1]; belt = lo[2] + h * .60; hinge = p.at[1]; fwd = np.sign(c[1] - hinge); sd = 23 if s > 0 else 29
    keep = lambda P: ss(np.abs(P[:, 1] - hinge), -.02, .16) * (.45 + .55 * ss(np.minimum(P[:, 1] - lo[1], hi[1] - P[:, 1]), 0, .12)) * (.6 + .4 * ss(P[:, 2] - lo[2], 0, .10))
    def one(P): return (dent(P, (x, c[1] + fwd * w * .12, lo[2] + h * .33), (.3, w * .36, h * .23), (-s * .045, 0, .004), sd, .4) + np.outer(crease(P[:, 2], lo[2] + h * .14, h * .06) * ss(np.abs(P[:, 1] - hinge), .1, .4), (-s * .010, 0, 0))) * keep(P)[:, None]
    def two(P):
        d = dent(P, (x, c[1] + fwd * w * .05, lo[2] + h * .30), (.5, w * .62, h * .44), (-s * .125, 0, .012), sd + 1, .30); r = np.hypot((P[:, 1] - c[1]) / w, (P[:, 2] - lo[2] - h * .3) / h); d = d + folds(P, .17, sd + 2) * (.022 * ss(r, .75, .2))[:, None] + folds(P, .07, sd + 3) * (.006 * ss(r, .7, .2))[:, None]
        z = P[:, 2]; d[:, 0] -= s * .040 * ss(z, belt - .05, hi[2]) * crease(P[:, 1], c[1], w * .6); d[:, 0] += s * .030 * ss(lo[2] + .10 - z, 0, .10) * ss(np.abs(P[:, 1] - hinge), w * .4, w); d = d * keep(P)[:, None]; ax = np.abs(P[:, 0]); d[:, 0] += folds(P, .21, sd + 7)[:, 0] * .016 * ss(r, .85, .3) * keep(P); stop = abs(x) - .128; nx = np.minimum(ax, np.maximum(ax + s * d[:, 0], stop + .22 * (ax - (abs(x) - .16)))); d[:, 0] = s * (nx - ax); return d
    sc = lambda P: bell(P, (x, c[1] + fwd * w * .08, lo[2] + h * .32), (.4, w * .40, h * .16)) * .7
    return [bend(p, one, p.name + '_d1', .016, lambda P: sc(P) * .8), bend(p, two, p.name + '_d2', .015, sc)]

def hood(ps, name):
    lo, hi = np.min([box(p)[0] for p in ps], 0), np.max([box(p)[1] for p in ps], 0); L = hi[1] - lo[1]; H = hi[2] - lo[2]; t_ = lambda P: np.clip((hi[1] - P[:, 1]) / L, 0, 1)
    def one(P): t = t_(P); z = ss(P[:, 2], lo[2] + H * .3, hi[2]); sx = np.sign(P[:, 0]); d = np.zeros_like(P); d[:, 2] = z * (.026 * crease(t, .62, .35) - .010 * crease(t, .30, .2)); d[:, 0] = sx * (1 - z) * .014 * crease(t, .6, .3); d[:, 1] = .018 * t; return d + folds(P, .20, 41) * (.007 * ss(t, .1, .6))[:, None]
    def two(P):
        t = t_(P); z = ss(P[:, 2], lo[2] + H * .25, hi[2] - .02); sx = np.sign(P[:, 0]) * ss(np.abs(P[:, 0]), 0, .12); d = np.zeros_like(P); r = crease(t, .52, .5); d[:, 2] = z * (.105 * r + .070 * crease(t, .52, .16) - .030 * crease(t, .28, .16) - .035 * crease(t, .80, .16)); d[:, 1] = .125 * t; d[:, 0] = sx * (.055 * crease(t, .55, .4) * (1 - .6 * z))
        return d + folds(P, .19, 43) * (.030 * ss(t, .05, .7))[:, None] + folds(P, .08, 45) * (.008 * ss(t, .2, .8))[:, None]
    return [bend(p, f, p.name + n, .016, None) for p in ps for f, n in ((one, '_d1'), (two, '_d2'))]

def bumper(p, f):
    lo, hi = box(p); W = max(-lo[0], hi[0]); mid = (lo[2] + hi[2]) / 2
    def end(s):
        def g(P): t = np.clip((s * P[:, 0] - .22) / (W - .22), 0, 1); d = np.zeros_like(P); d[:, 1] = -f * .21 * t ** 1.5; d[:, 2] = -.075 * t ** 1.3; d[:, 0] = -s * .045 * t ** 2; d[:, 1] += -f * (P[:, 2] - mid) * .8 * t; return d + folds(P, .16, 51) * (.004 * t)[:, None]
        return g
    def two(P):
        x = P[:, 0]; d = np.zeros_like(P); d[:, 1] = -f * (.17 * crease(x, .10, .46) ** 1.1 + .10 * np.clip((-x - .35) / .45, 0, 1) ** 1.3); sag = np.clip((x + .42) / (W + .42), 0, 1); d[:, 2] = -.255 * sag ** 1.2 + .03 * crease(x, .10, .3); d[:, 1] += -f * (P[:, 2] - mid) * 1.3 * crease(x, .1, .4); return d + folds(P, .14, 53) * (.006 * crease(x, .1, .5))[:, None]
    return [bend(p, end(1), p.name + '_d1', .016), bend(p, end(-1), p.name + '_d1r', .016), bend(p, two, p.name + '_d2', .014, lambda P: bell(P, (.10, (lo[1] if f < 0 else hi[1]), mid), (.16, .2, .1)) * .6)]

def board(p, s):
    lo, hi = box(p); L = hi[1] - lo[1]; out = hi[0] if s > 0 else lo[0]
    def one(P): t = (P[:, 1] - lo[1]) / L; o = ss(np.abs(P[:, 0]), abs(out) - .36, abs(out)); d = np.zeros_like(P); d[:, 2] = o * (-.055 * crease(t, .36, .30) + .012 * crease(t, .75, .2)); d[:, 0] = -s * o * .022 * crease(t, .36, .22); return d + folds(P, .15, 61) * (.005 * o)[:, None]
    q = Part('x', p.at, [G.refine(a, .012 if a.mat != 'glass' else 9., rounds=6) for a in p.prims]); jag = lambda P: P[:, 1] - lo[1] - .035 - zigzag(P[:, 0] - lo[0], 63, 14, 0., .085, hi[0] - lo[0] + .01) - .10 * ss(np.abs(P[:, 0]), abs(lo[0] + hi[0]) / 2 - .05, abs(out)); q.prims = [clip(a, jag(a.P)) for a in q.prims]; drop = min(.36, lo[2] - .035); ang = math.asin(min(.6, drop / (L - .08)))
    def two(P):
        # hangs from its rear bracket, front end on the ground, twisted
        t = np.clip((hi[1] - .10 - P[:, 1]) / (L - .1), 0, 1); u = np.maximum(hi[1] - .10 - P[:, 1], 0); d = np.zeros_like(P); k = ss(u, 0, .22); d[:, 2] = -math.tan(ang) * np.maximum(u - .08, 0) * k; tw = (P[:, 0] - (lo[0] + hi[0]) / 2); d[:, 2] += -s * tw * .22 * t; d[:, 0] = s * .05 * t; d[:, 2] = np.maximum(d[:, 2], .006 - lo[2]); d[:, 2] += .045 * ss(t, .86, 1.) * ss(np.abs(P[:, 0]), abs(out) - .2, abs(out)); return d + folds(P, .13, 65) * (.013 * ss(t, .35, 1.))[:, None]
    return [bend(p, one, p.name + '_d1', .015), bend(q, two, p.name + '_d2', .02, lambda P: ss(lo[1] + .20 - P[:, 1], 0, .15) * .8)]

def lens(p, seed, keep):
    """Splinters of a lamp glass that still sit in the rim."""
    out = []
    for q in p.prims:
        if not q.mat.startswith('light'): continue
        c = (q.P.min(0) + q.P.max(0)) / 2; r = np.hypot(q.P[:, 0] - c[0], q.P[:, 2] - c[2]); R = r.max(); q = G.refine(q, R * .06, rounds=5); r, a = np.hypot(q.P[:, 0] - c[0], q.P[:, 2] - c[2]), np.arctan2(q.P[:, 2] - c[2], q.P[:, 0] - c[0]); out.append(clip(q, r / R - zigzag(a, seed, 17, keep, 1.12)))
    return out
def lamp(p, s):
    lo, hi = box(p); R = (hi[2] - lo[2]) / 2; c = (lo + hi) / 2; out = []; sd = 71 if s > 0 else 77; solid = Part('x', p.at, [q for q in p.prims if not q.mat.startswith('light')])
    one = bend(solid, lambda P: dent(P, (c[0] + s * R * .8, lo[1] + .02, c[2] + R * .5), (R * .7, R * .9, R * .7), (-s * .012, .010, -.012), sd), p.name + '_d1', .008); one.prims += lens(p, sd, .30); out.append(one)
    ang = lambda P: np.arctan2(P[:, 2] - c[2], P[:, 0] - c[0])
    def two(P): r = np.hypot(P[:, 0] - c[0], P[:, 2] - c[2]) / R; fr = ss(P[:, 1], lo[1] + R * 1.5, lo[1]); d = dent(P, (c[0] + s * R * .6, lo[1], c[2] + R * .55), (R * 1.15, R * 1.5, R * 1.15), (-s * .055, .055, -.055), sd + 1, .5); return d + folds(P, R * .7, sd + 2) * (.010 * fr * r)[:, None] + np.outer(fr * r * np.cos(2 * ang(P) + .6), (0, .018, 0))
    t = bend(Part('x', p.at, [q for q in solid.prims if q.mat != 'glass']), two, p.name + '_d2', .007, lambda P: ss(P[:, 1], lo[1] + R, lo[1]) * .35); out.append(turn(t, rot(Z, s * .55) @ rot(X, .50), A([c[0], hi[1] - .02, lo[2]]))); return out
def loose_lamp(p, car):
    """Only the glass is a part, the bucket belongs to the body and moves with it."""
    return [bend(Part('x', p.at, lens(p, 73 + i, k)), f, p.name + n, .05, wear=0.) for i, (f, n, k) in enumerate(zip(body(car, False), ('_d1', '_d2'), (.30, .72)))]
def tail(p): q = Part(p.name + '_d1', p.at, [a.copy() for a in p.prims if not a.mat.startswith('light')]); q.prims += lens(p, 81, .35); return [q]

# ================================================================ glass
def hull(p):
    p = p[np.lexsort((p[:, 1], p[:, 0]))]
    def half(q):
        o = []
        for v in q:
            while len(o) > 1 and (o[-1][0] - o[-2][0]) * (v[1] - o[-2][1]) - (o[-1][1] - o[-2][1]) * (v[0] - o[-2][0]) <= 1e-9: o.pop()
            o.append(v)
        return o[:-1]
    return A(half(p) + half(p[::-1]))
def pane_frame(P):
    """Centre, right, up and outward direction of a flat pane."""
    c = (P.min(0) + P.max(0)) / 2; w, v = np.linalg.eigh(np.cov((P - c).T)); n = v[:, 0]; n = n if np.dot(n, c * (1, 1, 0) - (0, .6, 0)) > 0 else -n; u = unit(np.cross(Z, n)); return c, u, np.cross(n, u), n
def inside(h, p): e = np.roll(h, -1, 0) - h; m = np.stack([-e[:, 1], e[:, 0]], 1); m = m / np.linalg.norm(m, axis=1)[:, None]; return ((p[:, None] - h[None]) * m[None]).sum(2).min(1)  # distance to the edge, positive inside
def crackle(h, seed, cell):
    """Cracks over a whole pane from one or two blows. Returns lists of (P2, U, T)."""
    rng = np.random.default_rng(seed); lo, hi = h.min(0), h.max(0); size = hi - lo; out = []; many = 1 if size[0] < .7 or seed % 3 == 0 else 2
    for k in range(many):
        c = lo + size * ((.36, .55), (.70, .42))[k] * A([1, 1]) + rng.uniform(-.04, .04, 2); sc = .95 if k == 0 else .7; P, U, T, paths = BL.star(seed + k, cell, cal=.013, reach=.13 * sc, rays=17, rings=4); P = P[:, :2] + c; ok = (inside(h, P) > 0)[T].all(1); out.append((P, U, T[ok]))
        for pt, r, aa in paths:
            if rng.random() < .30: continue
            L = rng.uniform(.25, 1.3) * size[0] * sc; n = max(6, int(L / .03)); t = np.linspace(0, 1, n); a = aa[-1] + np.cumsum(rng.normal(0, .045, n)) + rng.uniform(-.35, .35) * t; st = np.stack([np.cos(a), np.sin(a)], 1) * (L / n); q = pt[-1] + c + np.r_[[[0, 0]], np.cumsum(st, 0)[:-1]]; ok = inside(h, q) > .001; m = n if ok.all() else int(np.argmin(ok))
            if m > 2: out.append(BL.ribbon(q[:m], .0009 * (1 - .5 * t[:m]) * rng.uniform(.7, 1.4), cell)[:3]); out[-1] = (out[-1][0][:, :2], out[-1][1], out[-1][2])
            if m > 7 and rng.random() < .55: # a crack forks
                j = rng.integers(3, m - 2); b = a[j] + rng.choice([-1, 1]) * rng.uniform(.4, .8); r2 = np.linspace(0, rng.uniform(.06, .25), 7); q2 = q[j] + np.stack([np.cos(b) * r2, np.sin(b) * r2], 1); ok = inside(h, q2) > .001; m2 = 7 if ok.all() else int(np.argmin(ok))
                if m2 > 2: e = BL.ribbon(q2[:m2], .0006, cell); out.append((e[0][:, :2], e[1], e[2]))
    return out
def splinters(h, seed):
    """What stays in the frame when the pane has fallen out: pointed pieces, more below than above. Polygons."""
    rng = np.random.default_rng(seed); per = np.r_[0, np.cumsum(np.linalg.norm(np.roll(h, -1, 0) - h, axis=1))]; hh = np.vstack([h, h[:1]]); at = lambda d: A([np.interp(d % per[-1], per, hh[:, 0]), np.interp(d % per[-1], per, hh[:, 1])]); mid = (h.min(0) + h.max(0)) / 2; size = h.max(0) - h.min(0); out = []; d = 0.
    while d < per[-1] - .03:
        w = min(rng.uniform(.035, .17), per[-1] - d); a, b = at(d), at(d + w); m = (a + b) / 2; low = 1 - (m[1] - h[:, 1].min()) / size[1]; d += w
        if rng.random() > (.93 if low > .8 else .62 if low > .15 else .45): continue
        i = unit((mid - m) * (1, 1.6)); depth = min(rng.uniform(.18, 1.05) * w + .012, size[1] * (.42 if low > .8 else .28)); k = [a] + [at(d - w + w * t) for t in (.25, .5, .75)] + [b]; tip = m + i * depth + (b - a) * rng.uniform(-.35, .35)
        out.append(A(k + ([tip] if rng.random() < .6 else [b + i * depth * rng.uniform(.3, .7) - (b - a) * .1, tip])))
    return out
def pane(p, seed):
    """Cracked and broken-out versions of a pane; also for the quarter panes in the body."""
    cell = BL.CELLS['glass']; res = {'_d1': [], '_d2': []}
    for q in p.prims:
        if q.mat != 'glass': continue
        c = G.components(q.P, q.T); n = c.max() + 1; done = []
        for i in np.argsort(-np.bincount(c)):
            P = q.P[np.unique(q.T[c == i])]; ce = (P.min(0) + P.max(0)) / 2; size = P.max(0) - P.min(0)
            if np.sort(size)[1] < .16 or any(np.linalg.norm(ce - o) < .06 for o in done): continue
            done.append(ce); o, u, v, m = pane_frame(P); d = P - o; h = hull(np.stack([d @ u, d @ v], 1) * .998); thick = max(.004, min(.007, np.ptp(d @ m))); face = np.max(d @ m); cr = crackle(h, seed + len(done), cell); base = 0; PP, UU, TT = [], [], []
            for pp, uu, tt in cr: PP.append(o + pp[:, :1] * u + pp[:, 1:2] * v + m * (face + .0005)); UU.append(uu); TT.append(tt + base); base += len(pp)
            PP = np.concatenate(PP); res['_d1'].append(Prim('bullet', PP, np.tile(m, (len(PP), 1)), np.concatenate(UU), np.concatenate(TT)))
            for poly in splinters(h, seed + 5 + len(done)):
                k = len(poly); a = poly[:, :1] * u + poly[:, 1:] * v + o; f, b = a + m * (face), a + m * (face - thick); t = A([[0, j, j + 1] for j in range(1, k - 1)]); e = np.roll(poly, -1, 0) - poly
                t = t if np.cross(np.r_[poly[1] - poly[0], 0], np.r_[poly[-1] - poly[0], 0])[2] > 0 else t[:, ::-1]; uv = np.zeros((k, 2)); res['_d2'].append(Prim('glass', np.vstack([f, b]), np.vstack([np.tile(m, (k, 1)), np.tile(-m, (k, 1))]), np.vstack([uv, uv]), np.vstack([t, t[:, ::-1] + k])))
                j = np.arange(k); r = (j + 1) % k; en = unit(e[:, :1] * v * -1 + e[:, 1:] * u); en = unit(en * .4 + m); L = np.linalg.norm(e, axis=1); uvw = np.concatenate([cell.uv(0 * L - .02, 0 * L - .003), cell.uv(np.minimum(L, .04) - .02, 0 * L - .003), cell.uv(np.minimum(L, .04) - .02, 0 * L + .003), cell.uv(0 * L - .02, 0 * L + .003)])
                res['_d2'].append(Prim('bullet', np.vstack([f[j], f[r], b[r], b[j]]), np.vstack([en] * 4), uvw, np.vstack([np.stack([j, j + k, j + 2 * k], 1), np.stack([j, j + 2 * k, j + 3 * k], 1)])))
        res['_d1'].append(q.copy())
    def join(L):
        out = []
        for mt in dict.fromkeys(x.mat for x in L):
            s = [x for x in L if x.mat == mt]; o = np.cumsum([0] + [len(x.P) for x in s]); out.append(Prim(mt, np.vstack([x.P for x in s]), np.vstack([x.N for x in s]), np.vstack([x.U for x in s]), np.vstack([x.T + k for x, k in zip(s, o)])))
        return out
    return [Part(p.name + k, p.at, join(v)) for k, v in res.items() if v and k != '_d2' or v]

# ================================================================ wheels
def wheel_pieces(p):
    """tyre, rim, spokes and the rest, told apart by their radius round the hub."""
    c = p.at; L = pieces(p); rad = []
    for q, m, lo, hi in L: P = q.P[np.unique(q.T[m])]; r = np.hypot(P[:, 1] - c[1], P[:, 2] - c[2]); rad.append((r.min(), r.max(), np.ptp(P[:, 0]), P[:, 0].mean()))
    rad = A(rad); R = rad[:, 1].max(); ty = [i for i in range(len(L)) if rad[i, 1] > R * .965 and rad[i, 0] > R * .45 and rad[i, 1] - rad[i, 0] > .02]; Ri = rad[ty, 0].min() if ty else R * .8; ty += [i for i in range(len(L)) if ty and i not in ty and rad[i, 0] > Ri + .3 * (R - Ri)]; sp = [i for i in range(len(L)) if i not in ty and rad[i, 1] > Ri * .72 and rad[i, 0] < Ri * .62 and rad[i, 2] < .12 and np.ptp(L[i][2][1:] - L[i][3][1:]) >= 0 and L[i][1].sum() < 3000 and not (np.abs((L[i][2] + L[i][3])[1:] / 2 - c[1:]) < Ri * .1).all()]
    return L, rad, R, Ri, ty, sp
def join(prims):
    out = []
    for mt in dict.fromkeys(x.mat for x in prims):
        s = [x for x in prims if x.mat == mt]; o = np.cumsum([0] + [len(x.P) for x in s]); cat = lambda k: np.vstack([getattr(x, k) for x in s]) if all(getattr(x, k) is not None for x in s) else None; out.append(Prim(mt, cat('P'), cat('N'), cat('U'), np.vstack([x.T + k for x, k in zip(s, o)]), cat('V'), cat('C')))
    return out
def wheel(p):
    """_d1: standing on the rim, the flat place below. _d1r: the same tyre while it turns, slack all round. _d2: bent and broken."""
    c = p.at; L, rad, R, Ri, ty, sp = wheel_pieces(p); s = 1 if c[0] >= 0 else -1; sd = int(abs(c[1]) * 100) + (3 if s > 0 else 8); tyres = [L[i][0].keep(L[i][1]) for i in ty]; rest = [L[i][0].keep(L[i][1]) for i in range(len(L)) if i not in ty and i not in sp]; spokes = [L[i][0].keep(L[i][1]) for i in sp]
    if not tyres: return []
    xc = (np.vstack([q.P for q in tyres])[:, 0]).mean(); half = np.ptp(np.vstack([q.P for q in tyres])[:, 0]) / 2; dual = half > .13; hgt = Ri + .030
    def slack(standing):
        def g(P):
            y, z = P[:, 1] - c[1], P[:, 2] - c[2]; r = np.hypot(y, z) + 1e-9; a = np.arctan2(y, -z); t = np.clip((r - Ri) / (R - Ri), 0, 1); x = P[:, 0] - xc
            if standing: ca = np.cos(a); Re = np.where(ca > .05, np.minimum(R, hgt / np.maximum(ca, .05)), R); Re = Re - .012 * np.exp(-((a) / .9) ** 2 * 0) * ss(ca, -.6, .4)
            else: Re = Ri + (R - Ri) * (.42 + .07 * np.sin(3 * a + 1) + .05 * np.sin(5 * a))
            k = 1 - (Re - Ri) / (R - Ri); rn = Ri + t * (Re - Ri); b = 4 * t * (1 - t); w = 1 if not dual else .35; xn = x * (1 + w * k * (.62 * b + .16 * t)); wr = folds(P, .09, sd)[:, 0] * k * .010 * b; xn = xn + np.sign(x) * wr + (0 if standing else s * -.012 * k * t); d = np.stack([xn - x, y / r * (rn - r), z / r * (rn - r)], 1); d[r < Ri] = 0
            if standing: low = P[:, 2] + d[:, 2] - (c[2] - hgt); d[:, 2] += np.where((low < .010) & (r > Ri), (.010 - np.minimum(low, .010)) * .8 * 0, 0)
            return d
        return g
    def wob(P): y, z = P[:, 1] - c[1], P[:, 2] - c[2]; r = np.hypot(y, z) + 1e-9; a = np.arctan2(y, -z); k = np.clip(r / Ri, 0, 1.6) ** 2; dr = -.075 * np.exp(-(((a - .5 + math.pi) % (2 * math.pi) - math.pi) / .48) ** 2) * k + .014 * np.cos(2 * a) * k; dx = .050 * np.cos(2 * (a - .5)) * k * s; return np.stack([dx, y / r * dr, z / r * dr], 1) + folds(P, .12, sd + 1) * (.007 * k)[:, None]
    keep = Part('k', c, rest + spokes); out = []
    for st, n in ((True, '_d1'), (False, '_d1r')): t = bend(Part('t', c, tyres), slack(st), 'x', .05, wear=0.); o = Part(p.name + n, c, join([_c(q) for q in keep.prims] + t.prims)); out.append(o)
    rng = np.random.default_rng(sd); sl = slack(False); off = lambda P: np.outer(.045 + .055 * np.cos(np.arctan2(P[:, 1] - c[1], -(P[:, 2] - c[2])) - .4), (s, 0, 0)); bad = bend(Part('t', c, tyres), lambda P: sl(P) * .8 + wob(P + sl(P) * .8) + off(P), 'x', .05, wear=0.); wheel_ = bend(Part('t', c, [q for q in rest if np.hypot(q.P[:, 1] - c[1], q.P[:, 2] - c[2]).max() > Ri * .7]), wob, 'x', .03, lambda P: np.full(len(P), .3)); core = [_c(q) for q in rest if np.hypot(q.P[:, 1] - c[1], q.P[:, 2] - c[2]).max() <= Ri * .7]; ps = []
    for q in spokes:
        P = q.P; m = P.mean(0); a = math.atan2(m[1] - c[1], -(m[2] - c[2])); near = math.cos(a - .5) > .55
        if near and rng.random() < .45: continue
        b = bend(Part('t', c, [q]), wob, 'x', .03).prims[0]; r = np.hypot(b.P[:, 1] - c[1], b.P[:, 2] - c[2])
        if near and rng.random() < .8: b = clip(b, Ri * rng.uniform(.62, .85) - r); r = np.hypot(b.P[:, 1] - c[1], b.P[:, 2] - c[2]); k = np.maximum(r / Ri - .3, 0) ** 2; b.P = b.P + np.outer(k, A([rng.uniform(-.25, .25), rng.uniform(-.3, .3), rng.uniform(-.2, .2)]))
        ps.append(b)
    out.append(Part(p.name + '_d2', c, join(core + bad.prims + wheel_.prims + ps))); return out
def _c(q): q = q.copy(); q.C = np.ones((len(q.P), 4)); return q

# ================================================================ body
def body(car, parts=True):
    """Hurt and ruined body; with parts=False only the two fields, for lamps whose bucket belongs to the body."""
    p = car.parts['body']; lo, hi = box(p); W = hi[0]; w = {k: v.at for k, v in car.parts.items() if k.startswith('wheel_')}; yf = min(v[1] for v in w.values()); yr = max(v[1] for v in w.values()); nose = min([box(v)[0][1] for k, v in car.parts.items() if k.startswith('hood') and v.prims] + [yf]); front = float(nose); cap = max([box(v)[1][2] for k, v in car.parts.items() if k.startswith('hood') and v.prims] + [1.1]); back = hi[1]
    if car.parts.get('spare') is not None: q = [x for x in p.prims if x.mat == 'paint']; back = max(x.P[:, 1].max() for x in q) if q else back
    roof = hi[2]; belt = 1.18 if roof > 1.45 else .95
    def radiator(P, a): # the shell and grille lean back and cave in
        k = ss(P[:, 1], front + .16, front - .02) * ss(P[:, 2], .40, .75); d = np.zeros_like(P); u = np.clip((P[:, 2] - .45) / (cap - .45), 0, 1); d[:, 1] = k * a * (.6 + .7 * u) ; d[:, 1] += k * a * .9 * bell(P, (.08, front, .45 + (cap - .45) * .5), (.24, .5, .30)); d[:, 2] = -k * a * .22 * u; return d + folds(P, .11, 91) * (k * a * .16)[:, None]
    def horns(P, a): k = ss(yf - P[:, 1], .10, .45) * ss(.78, .74, .70) if False else ss(yf - P[:, 1], .08, .45) * ss(P[:, 2], .80, .70); d = np.zeros_like(P); d[:, 1] = a * k; d[:, 2] = -a * .55 * k * ss(P[:, 0], -.4, .4) + a * .3 * crease(yf - P[:, 1], .28, .2) * (k > 0); return d + folds(P, .13, 93) * (a * .12 * k)[:, None]
    def flank(P, s, y, z, a, r): return dent(P, (s * W, y, z), r, (-s * a, 0, .1 * a), int(95 + s + y * 7), .4)
    def one(P): return radiator(P, .012) + flank(P, 1, yr - .52, .86, .032, (.3, .26, .17)) + flank(P, -1, yr + .10, 1.02, .038, (.3, .24, .16)) + flank(P, -1, front + .95, .88, .02, (.2, .16, .15)) + dent(P, (-.12, back, .95), (.30, .3, .18), (0, -.028, 0), 97)
    def two(P):
        d = radiator(P, .095) + horns(P, .11) + flank(P, 1, yr - .45, .90, .095, (.45, .42, .30)) + flank(P, -1, yr + .02, .98, .085, (.45, .38, .27)) + flank(P, 1, front + .95, .90, .055, (.3, .24, .22)) + dent(P, (.12, back, .90), (.55, .5, .32), (0, -.12, .02), 98, .5)
        if roof > 1.45: d = d + dent(P, (.18, (front + back) / 2 + .45, roof), (.55, .75, .28), (0, 0, -.085), 99, .5) + folds(P, .24, 101) * (.014 * ss(P[:, 2], belt + .1, roof))[:, None]
        return d
    if not parts: return one, two
    nog = Part('body', p.at, [q for q in p.prims if q.mat != 'glass']); gl = [q for q in p.prims if q.mat == 'glass']; a, b = bend(nog, one, 'body_d1', .017) if parts != 2 else None, bend(nog, two, 'body_d2', .017) if parts != 1 else None
    for q in b.prims if b else (): # the cloth of the roof lies on the steel, not in it
        if q.mat == 'trim': k = (q.P[:, 2] > roof - .16) & (q.N[:, 2] > .3); q.P[k] += q.N[k] * .007
    if gl:
        g = pane(Part('body', p.at, gl), 151); a and a.prims.extend(q.copy() for q in gl); b and b.prims.extend(next((x.prims for x in g if x.name.endswith('_d2')), []))
    return [x for x in (a, b) if x]
def boil(car):
    """Boiled over: a thin skin over the front of the shell, the grille and the hood sides with the marks of rusty water. Texture from the front."""
    zs = [box(v)[1][2] for k, v in car.parts.items() if k.startswith('hood') and v.prims]; ys = [box(v)[0][1] for k, v in car.parts.items() if k.startswith('hood') and v.prims]
    if not zs: return []
    top, front = max(zs), min(ys); out = []
    for n, own in (('body', 'stain_boil'), ('hood_l', 'hood_l_boil'), ('hood_r', 'hood_r_boil'), ('hood', 'hood_boil')):
        if n not in car.parts: continue
        L = []
        for q in car.parts[n].prims:
            if q.mat in ('glass', 'cabin'): continue
            nn = q.N[q.T].mean(1); c = q.centres(); k = (c[:, 1] < front + (.05 if n == 'body' else .16)) & (c[:, 1] > front - .16) & (c[:, 2] > .52) & ((nn[:, 1] < -.05) | (nn[:, 2] > .15) | (np.abs(nn[:, 0]) > .5)) & (np.abs(c[:, 0]) < .5)
            if n == 'body': k &= G.components(q.P, q.T) >= 0
            if not k.any(): continue
            r = q.keep(k); r.mat = 'decal_boil'; away = np.sqrt(np.maximum(0, 1 - 0)) ; r.P = r.P + r.N * .0012; side = np.abs(r.P[:, 1] - front); u = r.P[:, 0] + np.sign(r.P[:, 0]) * np.maximum(r.P[:, 1] - front, 0) * .75; r.U = np.stack([u / 1.0 + .5, (top + .02 - r.P[:, 2]) / .8], 1); r.V = None; r.C = None; L.append(r)
        if L: out.append(Part(own, car.parts[n].at, join(L)))
    return out
def boil_texture():
    N = 1024; y, x = np.mgrid[0:N, 0:N] / N; u, z = (x - .5), y * .8; n = BL.fbm(x * 8, y * 8, 5); f = BL.fbm(x * 70, y * 70, 6); run = BL.fbm(x * 85 + 2 * n, y * 2.2, 7, 5); run2 = BL.fbm(x * 210 + n, y * 5, 9, 3); w = .10 + .32 * ss(z, 0, .35); fall = ss(np.abs(u) + (n - .5) * .22, w, w * .35); reach = ss(z + (BL.fbm(x * 22, 0 * y, 8, 3) - .5) * .75, .74, .30)
    a = fall * reach * ss(run * .6 + run2 * .4, .43, .66) + .7 * np.exp(-((u / .10) ** 2 + (z / .07) ** 2)) * ss(n, .3, .5); edge = np.exp(-((a - .30) / .16) ** 2); dots = BL.fbm(x * 95, y * 76, 12, 2) > .73; alpha = (a + (f - .5) * .95 > .36) | (dots & (fall > .3) & (z < .6)); rust, chalk = A([.21, .085, .032]), A([.46, .40, .32]); m = np.clip(edge * .75 + (f - .4) * 1.1 + ss(run2, .5, .7) * .4, 0, 1)[..., None]; col = rust * (1 - m) * (.55 + .9 * f[..., None]) + chalk * m * (.6 + .6 * f[..., None])
    bc = np.concatenate([np.where(col <= .0031308, col * 12.92, 1.055 * np.maximum(col, 1e-9) ** (1 / 2.4) - .055), alpha[..., None]], -1); p = os.path.join(TMP, 'T_boil_BC.png'); Image.fromarray((np.clip(bc, 0, 1) * 255).astype('u1')).save(p); return p

# ================================================================ burnt out
def burnt_textures():
    """Two tiles of 1.2 m: sheet steel after a petrol fire (scale, rust, white ash, islands of blistered paint) and the sooty inside."""
    N = 1024; y, x = np.mgrid[0:N, 0:N] / N; out = {}
    def tile(k, seed, n=5):
        o = 0; s = 0
        for i in range(n):
            m = k * 2 ** i; u, v = x * m, y * m; a, b = np.floor(u).astype(int), np.floor(v).astype(int); p, q = u - a, v - b; p, q = p * p * (3 - 2 * p), q * q * (3 - 2 * q); T = np.random.default_rng(seed * 31 + i).random((m, m)); g = lambda c, d: T[d % m, c % m]; o = o + ((g(a, b) * (1 - p) + g(a + 1, b) * p) * (1 - q) + (g(a, b + 1) * (1 - p) + g(a + 1, b + 1) * p) * q) * .5 ** i; s += .5 ** i
        return o / s
    big, mid, fine, grit, ash = tile(3, 1), tile(9, 2), tile(40, 3, 4), tile(130, 4, 2), tile(5, 5); L = lambda c, m, d: c * (1 - np.clip(m, 0, 1)[..., None]) + A(d) * np.clip(m, 0, 1)[..., None]
    c = np.ones((N, N, 3)) * A([.088, .064, .050]) * (.55 + .9 * mid)[..., None]; c = L(c, ss(fine * .5 + big * .5, .50, .66) * .85, (.185, .088, .042)); c = L(c, ss(grit * .3 + mid * .3 + ash * .4, .56, .66) * .6, (.24, .125, .060)); c = L(c, ss(big * .55 + fine * .45, .49, .38) * .85, (.030, .026, .025)); c = L(c, ss(ash * .45 + fine * .55, .57, .70) * .55, (.27, .245, .215)); blist = ss(tile(6, 9) * .5 + fine * .5, .62, .66); c = L(c, blist * .9, (.022, .021, .021)); c = c * (.75 + .5 * grit)[..., None]
    h = .5 * fine + .35 * grit + .8 * blist; r = .82 + .12 * fine - .15 * blist; ao = 1 - .3 * ss(fine, .5, .3)
    d = np.ones((N, N, 3)) * A([.020, .018, .017]) * (.6 + .9 * mid)[..., None]; d = L(d, ss(fine * .5 + big * .5, .55, .72) * .8, (.115, .055, .030)); d = L(d, ss(ash * .5 + fine * .5, .60, .75) * .5, (.19, .18, .17)); d = d * (.7 + .6 * grit)[..., None]
    for n, col, hh, rr in (('burnt', c, h, r), ('burnt_dark', d, .6 * fine + .4 * grit, .9 + 0 * r)):
        k = 2.6; gy = (np.roll(hh, -1, 0) - np.roll(hh, 1, 0)) * k; gx = (np.roll(hh, -1, 1) - np.roll(hh, 1, 1)) * k; nn = unit(np.stack([-gx, gy, np.ones_like(gx)], -1)); f = {t: os.path.join(TMP, f'T_{n}_{t}.{e}') for t, e in (('BC', 'jpg'), ('N', 'png'), ('ORM', 'jpg'))}; Image.fromarray((np.clip(np.where(col <= .0031308, col * 12.92, 1.055 * np.maximum(col, 1e-9) ** (1 / 2.4) - .055), 0, 1) * 255).astype('u1')).save(f['BC'], quality=93); Image.fromarray(((nn * .5 + .5) * 255).astype('u1')).save(f['N']); Image.fromarray((np.stack([ao, np.clip(rr, 0, 1), 0 * ao + .12], -1) * 255).astype('u1')).save(f['ORM'], quality=92); out[n] = dict(bc=f['BC'], n=f['N'], orm=f['ORM'])
    return out
def flat_uv(q, size=1.2):
    """New texture positions from the direction a face looks."""
    T = q.T; P = q.P[T].reshape(-1, 3); N = q.N[T].reshape(-1, 3); f = np.abs(q.N[T].mean(1)); k = np.repeat(np.argmax(f, 1), 3); U = np.where((k == 0)[:, None], P[:, [1, 2]], np.where((k == 1)[:, None], P[:, [0, 2]], P[:, [0, 1]])) * (1, -1) / size + (.13, .37); key = np.concatenate([np.round(P * 1e5), np.round(N * 50), k[:, None]], 1).astype(np.int64); _, i, inv = np.unique(key, axis=0, return_index=True, return_inverse=True); return Prim(q.mat, P[i], N[i], U[i], inv.reshape(-1, 3))
def wire(path, r=.0016, sides=5):
    """A bare steel wire along a line."""
    path = A(path); d = unit(np.gradient(path, axis=0)); a = unit(np.cross(d, unit(A([.31, .17, .93])))); b = np.cross(d, a); t = np.arange(sides) / sides * 2 * math.pi; ring = a[:, None] * np.cos(t)[None, :, None] + b[:, None] * np.sin(t)[None, :, None]; P = (path[:, None] + ring * r).reshape(-1, 3); N = ring.reshape(-1, 3); i, j = np.mgrid[0:len(path) - 1, 0:sides]; q = (i * sides + j).ravel(); w = (i * sides + (j + 1) % sides).ravel(); return Prim('burnt', P, N, np.stack([P[:, 0] + P[:, 1], P[:, 2]], 1), np.concatenate([np.stack([q, w, w + sides], 1), np.stack([q, w + sides, q + sides], 1)]))
def springs(seat, rng, wide=.48, bed=.20):
    """What is left of a seat: coils and border wires. seat: where the hip of a person was."""
    out = []; x0, y0, z0 = seat[0] - wide / 2, seat[1] - .24, seat[2] - bed - .02; n = 6
    for back in (0, 1):
        for i in range(n):
            for j in range(n):
                u, v = (i + .5) / n, (j + .5) / n; h = (.12 if back else .15) * rng.uniform(.65, 1.1); t = np.linspace(0, 1, 34); a = t * 2 * math.pi * 4.2 + rng.uniform(0, 6); r = .024 + .012 * np.abs(2 * t - 1); lean = rng.normal(0, .035, 2) * t[:, None]; q = np.stack([r * np.cos(a) + lean[:, 0], r * np.sin(a) + lean[:, 1], h * t], 1)
                q = q + (x0 + u * wide, y0 + v * .46, z0) if not back else np.stack([x0 + u * wide + q[:, 0], y0 + .50 + v * .10 - q[:, 2] + .06, z0 + .16 + v * .44 + q[:, 1]], 1); out.append(wire(q))
        for z in (0, 1):
            c = A([[0, 0], [1, 0], [1, 1], [0, 1], [0, 0]], float); c = np.concatenate([np.linspace(c[k], c[k + 1], 7)[:-1] for k in range(4)] + [c[-1:]]); wob = rng.normal(0, .004, (len(c), 3)); q = np.stack([x0 + c[:, 0] * wide, y0 + c[:, 1] * .46, np.full(len(c), z0 + z * .135)], 1) if not back else np.stack([x0 + c[:, 0] * wide, y0 + .56 + c[:, 1] * .10 - z * .11, z0 + .16 + c[:, 1] * .44], 1); out.append(wire(q + wob, .0032))
    return out
def burnt(car, full):
    """car: lite version with interior. The tyres, glass, cloth, leather, wood and the fabric of the roof are gone; the steel is warped and stands on its rims."""
    rng = np.random.default_rng(7); out = []; R = Ri = None; zroof = max(box(p)[1][2] for p in car.parts.values() if p.prims); warp = lambda P: folds(P, .34, 121) * (.017 * ss(P[:, 2], .45, 1.0))[:, None] + folds(P, .11, 123) * (.003 * ss(P[:, 2], .45, 1.))[:, None] + np.outer(-.045 * ss(P[:, 2], zroof - .5, zroof) * ss(np.abs(P[:, 0]), .75, .1), (0, 0, 1))
    wh = {k: p for k, p in car.parts.items() if k.startswith('wheel')}
    for k, p in wh.items():
        L, rad, r, ri, ty, sp = wheel_pieces(p); c = p.at; R, Ri = (r, ri) if R is None else (R, Ri); woody = sum(L[i][1].sum() for i in sp) and any(rad[i][2] > .035 for i in sp); prims = [L[i][0].keep(L[i][1]) for i in range(len(L)) if i not in ty]; t = np.linspace(0, 2 * math.pi, 49)
        w_ = Part(k, c - (0, 0, r - ri - .004 if ty else 0), [flat_uv(q) for q in prims])
        for q in w_.prims: q.mat = 'burnt'
        if ty:
            for x in (-.045, .03): a = rng.uniform(0, 6); w_.prims.append(wire(np.stack([c[0] + x + .02 * np.sin(t + a), c[1] + (ri + .012 + .010 * np.sin(2 * t + a)) * np.sin(t), c[2] - (ri + .012 + .010 * np.sin(2 * t + a)) * np.cos(t)], 1), .0025, 6))
        out.append(w_)
    drop = (R - Ri - .004) if wh and any(wheel_pieces(p)[4] for p in wh.values()) else 0
    skip = ('glass', 'light_head', 'light_tail', 'plate', 'light_lens', 'light_amber', 'siren_light')
    for k, p in car.parts.items():
        if k in wh or k.startswith(('glass', 'UCX')): continue
        keep = []
        for q, m, lo, hi in pieces(p) if p.prims else []:
            if q.mat in skip or q.mat.startswith('decal'): continue
            size = hi - lo; soft = q.mat == 'cabin' and k in ('interior', 'body') and not (lo[1] < .02 and hi[1] < .30) and not (size[2] > .8 and size[1] > 1.2)
            if soft or (k == 'interior' and q.mat != 'cabin'): 
                if soft: continue
            if q.mat in ('cabin', 'trim') and lo[2] > zroof - .42 and size[1] > .9 and size[0] > .5: continue      # roof cloth and lining
            if q.mat in ('cabin', 'trim') and k == 'body' and lo[2] > zroof - .55 and size[0] > .85 and size[1] > .30: continue
            if k.startswith('spare') and q.mat != 'paint' and max(size[1:]) > .55 and m.sum() > 6000: continue       # its tyre
            r = q.keep(m); r.mat = 'burnt_dark' if (q.mat in ('trim', 'cabin') and k in ('body', 'interior', 'engine')) or hi[2] < .5 else 'burnt'; keep.append(r)
        if not keep: continue
        b = bend(Part(k, p.at, join(keep)), warp, k, .05, None); b.prims = [flat_uv(q) for q in b.prims]; b.parent = p.parent; out.append(b)
    seats = [v for n, v in sorted(full.empties.items()) if n.startswith('seat')][:8]; sp = [s for v in seats if v[2] > .6 and any(k.startswith('door') for k in car.parts) for s in springs(v, rng)]; bd = next((p for p in out if p.name == 'body'), None)
    if sp and bd: bd.prims += join(sp)
    for p in out:
        for q in p.prims: q.C = None; q.V = None
        if p.name not in wh: p.at = p.at - (0, 0, drop)
        dz = drop if p.name not in wh else (R - Ri - .004 if drop else 0)
        for q in p.prims: q.P = q.P - (0, 0, dz)
        p.prims = join(p.prims)
    return out

# ================================================================ everything for one car
def make(car):
    """All exchange parts of a car as a list."""
    BL.CELLS or BL.build(); P = car.parts; out = []; hub = {k[6:]: v.at for k, v in P.items() if k.startswith('wheel_')}
    jobs = []
    def go(fn, *a): jobs.append((fn, a))
    def run(j):
        try: return j[0](*j[1])
        except Exception: import traceback; print('  FAILED', j[0].__name__, getattr(j[1][0], 'name', ''), traceback.format_exc()[-400:], flush=True); return []
    for k, p in list(P.items()):
        if not p.prims or k.startswith('UCX'): continue
        s = 1 if p.at[0] >= 0 else -1; side = k.rsplit('_', 1)[-1]
        if k.startswith('fender') and side in hub: go(fender, p, hub[side], s, -1 if side[0] == 'f' else 1)
        elif k.startswith('door_') and side in ('fl', 'fr', 'rl', 'rr'): go(door, p, s)
        elif k == 'bumper_f': go(bumper, p, -1)
        elif k == 'bumper_r': go(bumper, p, 1)
        elif k.startswith('board'): go(board, p, s)
        elif k.startswith('lamp_') and any(not q.mat.startswith(('light', 'glass')) for q in p.prims): go(lamp, p, s)
        elif k.startswith('lamp_'): go(loose_lamp, p, car)
        elif k.startswith('tail_'): go(tail, p)
        elif k.startswith('glass'): go(pane, p, 131 + sum(map(ord, k)) % 50)
        elif k.startswith('wheel_'): go(wheel, p)
    h = [P[k] for k in ('hood', 'hood_l', 'hood_r') if k in P and P[k].prims]
    if h: go(hood, h, 'hood')
    go(body, car, 2); go(body, car, 1); go(boil, car); import lods; jobs.sort(key=lambda j: j[0] is not body); return [p for l in lods.pmap(run, jobs) for p in l if p.prims]
def materials(): f = burnt_textures(); return dict(BL.mats(), **f, decal_boil=dict(bc=boil_texture(), rough=.88, alpha='MASK'))
def row(car, f, parts, notes, src):
    r = {k: v for k, v in (src or {}).items() if k in ('paint_color', 'default_paint', 'mask')}; r.update(name=os.path.splitext(os.path.basename(f))[0], file='vehicles/' + os.path.basename(f), tris=int(sum(p.tris for p in parts)), nodes=sorted(p.name for p in parts), tags=['damage'], build=f'tools/blender.sh assets-src/vehicles/damage.py {car}', notes=notes); return r
def catalog(rows, name='catalog_damage.json'):
    f = os.path.join(VEH, name); d = json.load(open(f)) if os.path.exists(f) else []; new = {r['name'] for r in rows}; d = [r for r in d if r['name'] not in new] + rows; json.dump(sorted(d, key=lambda r: r['name']), open(f, 'w'), indent=1)
def one_car(name):
    import lods; t = time.time(); lite = os.path.join(VEH, name + '_lite.glb')
    os.makedirs(BL.TMP, exist_ok=True)
    if not all(os.path.exists(f) for f in (os.path.join(VEH, 'bullet_holes.glb'), os.path.join(BL.TMP, 'T_bullet_BC.png'))): BL.main()  # a fresh machine
    if not os.path.exists(lite) or os.path.getmtime(lite) < os.path.getmtime(os.path.join(VEH, name + '.glb')): lods.one_car(name)
    car = G.read(lite); src = lods.source_row(name); mt = materials(); parts = make(car); f = os.path.join(VEH, name + '_damage.glb'); G.write(f, parts, car, mats=mt); b = burnt(car, car); fb = os.path.join(VEH, name + '_burnt.glb'); G.write(fb, b, car, car.empties, mats=mt)
    catalog([row(name, f, parts, '<part>_d1 hurt, <part>_d2 ruined; swap the mesh of <part>. wheel_*_d1 stands on its rim, wheel_*_d1r is for a turning wheel. bumper_*_d1 left end bent, _d1r right end.', src), row(name, fb, b, 'Burnt-out wreck, complete, stands on its rims.', None)]); print(f'{name}: {len(parts)} exchange parts, {sum(p.tris for p in parts):,} tris; wreck {sum(p.tris for p in b):,} tris; {time.time() - t:.0f}s', flush=True)

# ================================================================ states for the pictures: what the game would show
ALL = 'fender_fl fender_fr fender_rl fender_rr door_fl door_fr door_rl door_rr hood hood_l hood_r bumper_f bumper_r board_l board_r lamp_l lamp_r tail_l tail_r body'.split()
STATES = {'clean': {}, 'lite': {}, 'front1': dict(fender_fl=1, bumper_f='1', lamp_l=1, hood=1, hood_l=1, hood_r=1, glass_front=1, body=1), 'front2': dict(fender_fl=2, fender_fr=1, bumper_f=2, lamp_l=2, lamp_r=2, hood=2, hood_l=2, hood_r=2, glass_front=2, body=2, wheel_fl=1, boil=1),
          'side1': dict(door_fl=1, door_rl=1, board_l=1, body=1, wheel_rl=1, glass_l=1, fender_rl=1), 'side2': dict(door_fl=2, door_rl=1, board_l=2, body=2, wheel_fl=2, wheel_rl=1, glass_l=2, fender_rl=2, fender_fl=2, lamp_l=1, glass_front=1), 'boil': dict(boil=1, hood=0), 'death': dict(holes=150, wheel_fl=1, wheel_rl=1, glass_front=1, glass_l=2, glass_rear=1, lamp_l=1, fender_fl=1), 'burnt': 'burnt',
          'red_mud': dict(place='red_mud'), 'white_dust': dict(place='white_dust'), 'bayou_mud': dict(place='bayou_mud'), 'winter_dirt': dict(place='winter_dirt'), 'far1': 'far1', 'far2': 'far2', 'far3': 'far3', 'full': 'full'}
def shoot_holes(parts, n, seed=3):
    """Scatters bullet holes as an ambush from the left would: rifle and shotgun, mostly the front half. Returns one part."""
    rng = np.random.default_rng(seed); H = {p.name: p for p in BL.meshes(BL.CELLS or BL.build())}; tri, who = [], []; import simplify as S
    for p in parts:
        for q in p.prims:
            if q.mat.startswith('decal') or q.mat == 'bullet': continue
            tri.append(np.concatenate([q.P[q.T], q.N[q.T].mean(1)[:, None]], 1)); who += [(p.name, q.mat)] * len(q.T)
    M = np.concatenate(tri); a, b, c, nm = M[:, 0], M[:, 1], M[:, 2], M[:, 3]; e1, e2 = b - a, c - a; out = []; count = 0
    pane_ = A([w[1] == 'glass' for w in who])
    def whole(p, nn): # glass on four sides of the hit
        g = M[pane_]; X_ = unit(np.cross(nn, Z)); Y_ = np.cross(nn, X_)
        for o in (X_, -X_, Y_, -Y_):
            s = p + o * .075 + nn * .05 - g[:, 0]; a1, a2 = g[:, 1] - g[:, 0], g[:, 2] - g[:, 0]; h = np.cross(-nn, a2); dd = (a1 * h).sum(1); iv = np.where(np.abs(dd) > 1e-12, 1 / np.where(np.abs(dd) > 1e-12, dd, 1), 0); u = (s * h).sum(1) * iv; q = np.cross(s, a1); v = (q @ -nn) * iv; t = (a2 * q).sum(1) * iv
            if not ((iv != 0) & (u >= 0) & (v >= 0) & (u + v <= 1) & (np.abs(t) < .12)).any(): return False
        return True
    while count < n:
        if rng.random() < .22: spread, k, eye = .10, 9, 'pellet'
        else: spread, k, eye = .0, 1, 'entry'
        aim = A([.4, np.clip(rng.normal(-.25, .75), -1.7, 1.75), np.clip(rng.normal(1.0, .24), .45, 1.55)]); src = A([9., rng.uniform(-7, 2.0), rng.uniform(1.5, 2.6)])
        for _ in range(k):
            to = aim + rng.normal(0, 1, 3) * (0, spread, spread); d = unit(to - src); h = np.cross(d, e2); det = (e1 * h).sum(1); ok = np.abs(det) > 1e-12; inv = np.where(ok, 1 / np.where(ok, det, 1), 0); s = src - a; u = (s * h).sum(1) * inv; q = np.cross(s, e1); v = (q * d).sum(1) * inv; t = (e2 * q).sum(1) * inv; hit = np.nonzero(ok & (u >= 0) & (v >= 0) & (u + v <= 1) & (t > 1))[0]
            if not len(hit): continue
            i = hit[np.argmin(t[hit])]; P0 = src + d * t[i]; nn = unit(nm[i]); nn = nn if nn @ d < 0 else -nn; pn, mt = who[i]
            if mt in ('cabin', 'burnt') or pn.startswith(('interior', 'engine')): continue
            if mt == 'glass' and not whole(P0, nn): continue
            kind = 'glass_' + rng.choice(list('abc')) if mt == 'glass' else 'tyre_' + rng.choice(list('ab')) if pn.startswith('wheel') else (eye + '_' + rng.choice(list('ab' if eye == 'pellet' else 'abcd'))) if abs(nn @ d) > .35 else 'graze_' + rng.choice(list('ab')); up = d - nn * (d @ nn) if kind[:2] == 'gr' else rng.normal(size=3); X_ = unit(up - nn * (up @ nn)); Y_ = np.cross(nn, X_); R = np.stack([X_, Y_, nn], 1)
            for g in H['hole_' + kind].prims: out.append(Prim(g.mat, g.P @ R.T + P0 + nn * .0012, g.N @ R.T, g.U, g.T))
            count += 1
    return Part('holes', prims=join(out))
def settle(car, L, st):
    """Lowers a car onto its flat tyres, as its springs do in the game."""
    c, b = [], []
    for k in [k for k in car.parts if k.startswith('wheel_')]: v = st.get(k, 0); p = car.parts[k]; w = wheel_pieces(p); R, Ri = (w[2], w[3]) if v else (0, 0); c.append([p.at[0], p.at[1], 1]); b.append((R - Ri - .030) if v == 1 else (R - Ri + .02) if v == 2 else 0)
    if not any(b): return
    f = np.linalg.lstsq(A(c), A(b), rcond=None)[0]
    for p in L:
        i = [k for k in car.parts if k.startswith('wheel_')].index(p.name) if p.name.startswith('wheel_') else -1
        for q in p.prims: q.P[:, 2] -= b[i] if i >= 0 else q.P[:, :2] @ f[:2] + f[2]
def state_glb(name, state):
    """Writes the car in a state as one file, and says how to light it."""
    f = os.path.join(VEH, name); st = STATES[state]
    if isinstance(st, str): return (f + ('' if st == 'full' else '_' + st) + '.glb'), {}
    if not st: return f + '_lite.glb', {}
    car = G.read(f + '_lite.glb'); dm = G.read(f + '_damage.glb'); parts = dict(car.parts); ex = {}; wasdoor = {k: p.at for k, p in parts.items()}
    for k, v in st.items():
        if k == 'boil':
            for n in ('stain_boil', 'hood_l_boil', 'hood_r_boil', 'hood_boil'):
                if n in dm.parts and not st.get('hood'): parts[n] = dm.parts[n]
                elif n == 'stain_boil' and n in dm.parts and st.get('body', 0) != 2: parts[n] = dm.parts[n]
        elif k in ('holes',): pass
        elif k == 'place': ex.update(place=v, dirt=[f + '_dirt.png'], strength=.8)
        elif v and k in parts and f'{k}_d{v}' in dm.parts: q = dm.parts[f'{k}_d{v}']; q.name, q.parent = k, None; parts[k] = q
    low = [.0]
    L = [p for p in parts.values() if not p.name.startswith('UCX')]; settle(car, L, st)
    if st.get('holes'): L.append(shoot_holes(L, st['holes']))
    for p in L: p.parent = None
    if st.get('body', 0) in (0,) or True:
        for p in L:
            for q in p.prims:
                if q.C is None and not q.mat.startswith(('bullet', 'decal', 'glass')): q.C = np.ones((len(q.P), 4))
    o = os.path.join(TMP, f'state_{name}_{state}.glb')
    def carry(m): return m
    allm = dict(BL.mats(), decal_boil=dict(bc=os.path.join(TMP, 'T_boil_BC.png'), rough=.88, alpha='MASK')); G.write(o, L, car, mats=allm); return o, ex
if __name__ == '__main__':
    import lods
    lods.each(lods.cars() if sys.argv[1] == 'all' else sys.argv[1].split(','), one_car)
