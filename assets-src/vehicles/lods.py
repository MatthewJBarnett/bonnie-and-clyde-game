"""Lighter versions of finished cars, and the dirt of four places. tools/blender.sh assets-src/vehicles/lods.py <car,car...|all>    needs only numpy and Pillow
Reads SourceArt/vehicles/<car>.glb (any builder). Writes
<car>_lite.glb   the car of the game: same parts and pivots, `interior` and `engine` apart, second UV set for the dirt; below 600,000 (the two Fords) or 400,000 triangles
<car>_far1/2/3.glb   body and wheels only, about 60,000 / 18,000 / 5,000 triangles, small pictures, dark panes
<car>_dirt.png   red Texas mud, white dust of the plains, bayou mud, winter road dirt in R G B A, seen from all sides through the second UV set
catalog_lods.json"""
import sys, os, json, math, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from PIL import Image
import glbio as G, simplify as S, bullets as BL
from glbio import A, unit, Prim, Part
VEH, ss = BL.OUT, BL.ss
HERO = {'ford_v8_b400': 590000, 'ford_v8_sedan': 590000}; LIMIT = 390000; FAR = ((60000, .028, 2048), (18000, .07, 1024), (5000, .16, 512))
OUTPUT = ('_lite', '_damage', '_burnt', '_far1', '_far2', '_far3')
def cars(): return sorted(f[:-4] for f in os.listdir(VEH) if f.endswith('.glb') and not f[:-4].endswith(OUTPUT) and f != 'bullet_holes.glb')
def source_row(name):
    for f in sorted(os.listdir(VEH)):
        if f.startswith('catalog') and f.endswith('.json') and f not in ('catalog_lods.json', 'catalog_damage.json'):
            d = json.load(open(os.path.join(VEH, f))); r = next((r for r in (d if isinstance(d, list) else d.values()) if r.get('name') == name), None)
            if r:
                r = dict(r)
                if 'mask' not in r and r.get('paint_mask'): r['mask'] = r['paint_mask'].replace('SourceArt/', '')
                if r.get('default_paint') and 'paint_color' not in r: r['paint_color'] = r['default_paint'].lstrip('#')
                return r
    return {}

# ================================================================ parts
def split(car):
    """Moves what is inside the cab out of the body into a part of its own."""
    import damage as D
    b = car.parts['body']; seats = [v for k, v in car.empties.items() if k.startswith('seat') and v[2] > .5]
    if 'interior' in car.parts or not seats or not any(k.startswith('door') for k in car.parts): return car
    se = A(seats); gf = car.parts.get('glass_front'); y0 = (gf.at[1] if gf else se[:, 1].min() - .7) - .40; y1 = se[:, 1].max() + .60; x = max(.45, np.abs(se[:, 0]).max() + .33); z0, z1 = se[:, 2].min() - .42, se[:, 2].max() + .78; inn = []; out = []; whole = any(q.mat == 'cabin' for q in b.prims)
    for q in b.prims:
        if q.mat in ('glass', 'UCX') or q.mat.startswith(('light', 'decal', 'plate', 'siren')): out.append(q); continue
        if whole: (inn if q.mat == 'cabin' else out).append(q); continue
        c = G.components(q.P, q.T); n = c.max() + 1; lo, hi = np.full((n, 3), 1e9), np.full((n, 3), -1e9)
        for i in range(3): np.minimum.at(lo, c, q.P[q.T[:, i]]); np.maximum.at(hi, c, q.P[q.T[:, i]])
        k = ((lo > (-x, y0, z0)) & (hi < (x, y1, z1))).all(1)[c] & (q.mat != 'paint')
        if k.any(): inn.append(q.keep(k))
        if (~k).any(): out.append(q.keep(~k))
    if inn: b.prims = D.join(out); car.parts['interior'] = Part('interior', b.at, D.join(inn))
    return car
def pmap(fn, items, jobs=None):
    """Runs fn over items on several cores (BC_THREADS, else 4), in order. Large results come back through the pipe, which is still far quicker."""
    import multiprocessing as mp; global _FN; _FN = fn; items = list(items); n = min(len(items), jobs or int(os.environ.get('BC_THREADS') or 4) or os.cpu_count())
    if n < 2: return [fn(x) for x in items]
    from concurrent.futures import ProcessPoolExecutor; from concurrent.futures.process import BrokenProcessPool
    try:
        with ProcessPoolExecutor(n, mp_context=mp.get_context('fork')) as p: return list(p.map(_call, items))
    except BrokenProcessPool: print('  a helper ran out of memory: going on with one', flush=True); return [fn(x) for x in items]
def each(names, fn):
    """One process per car, so that its memory is given back."""
    import multiprocessing as mp
    def one(n):
        try: fn(n)
        except Exception: import traceback; print('FAILED', n, traceback.format_exc(), flush=True)
    for n in names: p = mp.get_context('fork').Process(target=one, args=(n,)); p.start(); p.join()
_FN = None
def _call(x): return _FN(x)
def lighten(car, limit, frac=None):
    """Brings the whole car below the limit; wheels, which repeat, give most."""
    solid = [(p, i) for p in car.parts.values() if not p.name.startswith('UCX') for i, q in enumerate(p.prims) if q.mat != 'UCX']; tot = sum(len(p.prims[i].T) for p, i in solid)
    if tot <= limit: return car
    wheel = lambda p: p.name.startswith(('wheel', 'spare')); cap = limit * .083; goal = {}
    for p, i in solid:
        n = len(p.prims[i].T); share = n / max(1, p.tris); goal[(p.name, i)] = min(n, cap * share) if wheel(p) else n
    fixed = sum(v for (n, i), v in goal.items() if n.startswith(('wheel', 'spare'))); small = {k for k, v in goal.items() if v < 1500 and not k[0].startswith(('wheel', 'spare'))}; fixed += sum(goal[k] for k in small); rest = sum(v for k, v in goal.items() if k not in small and not k[0].startswith(('wheel', 'spare'))); f = max(.05, (limit - fixed) / rest)
    todo = [(p, i, int(goal[(p.name, i)] * (1 if wheel(p) or (p.name, i) in small else f))) for p, i in solid]; todo = sorted([x for x in todo if x[2] < len(x[0].prims[x[1]].T) * .97], key=lambda x: -len(x[0].prims[x[1]].T))
    for (p, i, t), q in zip(todo, pmap(lambda x: S.simplify(x[0].prims[x[1]], x[2], limit=.02), todo)): p.prims[i] = q
    return car
def lathe(prof, seg, c, uv, mat, axis=0, s=1.):
    """A turned shape: prof = [(radius, along the axis)], round x (axis 0) or y (axis 1)."""
    a = np.arange(seg) / seg * 2 * math.pi; r, h = A(prof, float).T; n = len(r); e = lambda k: np.outer(k, np.ones(seg)); C, Sn = np.outer(r, np.cos(a)), np.outer(r, np.sin(a)); t = np.gradient(np.stack([r, h], 1), axis=0); nr, nh = t[:, 1], -t[:, 0]; L = np.hypot(nr, nh) + 1e-9; nr, nh = nr / L, nh / L; P = np.stack([e(h) * s, C, Sn] if axis == 0 else [C, e(h) * s, Sn], -1).reshape(-1, 3) + c; N = np.stack([e(nh) * s, np.outer(nr, np.cos(a)), np.outer(nr, np.sin(a))] if axis == 0 else [np.outer(nr, np.cos(a)), e(nh) * s, np.outer(nr, np.sin(a))], -1).reshape(-1, 3)
    i, j = np.mgrid[0:n - 1, 0:seg]; q = (i * seg + j).ravel(); w = (i * seg + (j + 1) % seg).ravel(); T = np.concatenate([np.stack([q, w, w + seg], 1), np.stack([q, w + seg, q + seg], 1)]); T = T[np.linalg.norm(np.cross(P[T[:, 1]] - P[T[:, 0]], P[T[:, 2]] - P[T[:, 0]]), axis=1) > 1e-9]; f = np.cross(P[T[:, 1]] - P[T[:, 0]], P[T[:, 2]] - P[T[:, 0]]); bad = (f * N[T].mean(1)).sum(1) < 0; T[bad] = T[bad][:, ::-1]; return Prim(mat, P, unit(N), np.tile(uv, (len(P), 1)), T)
PIC = {}
def picture(car, mat):
    """The colours of a material, small, or None."""
    k = (car.name, mat)
    if k not in PIC:
        import io; m = next((m for m in car.j['materials'] if m.get('name') == mat), {}); t = m.get('pbrMetallicRoughness', {}).get('baseColorTexture')
        if t is None: PIC[k] = None
        else: im = car.j['images'][car.j['textures'][t['index']]['source']]; v = car.j['bufferViews'][im['bufferView']]; o = v.get('byteOffset', 0); PIC[k] = A(Image.open(io.BytesIO(car.blob[o:o + v['byteLength']])).convert('RGB').resize((1024, 1024), Image.BOX), float)
    return PIC[k]
def tone(car, q, mask=None):
    """The place in the picture whose colour is nearest to the mean of a piece: one colour for all of it."""
    T = q.T if mask is None else q.T[mask]; a, b, c = (q.P[T[:, i]] for i in range(3)); w = np.linalg.norm(np.cross(b - a, c - a), axis=1) + 1e-12; uv = q.U[T].mean(1); im = picture(car, q.mat)
    if im is None: return uv[np.argmax(w)]
    p = np.clip((uv * 1024).astype(int), 0, 1023); col = im[p[:, 1], p[:, 0]]; return uv[np.argmin(np.linalg.norm(col - (col * w[:, None]).sum(0) / w.sum(), axis=1) - 2 * np.sqrt(w / w.max()))]
def blades(car, L, sp, every=1):
    """Spokes as flat blades, seen from both sides, at their real places."""
    out = []
    for i in sp[::every]:
        q, m = L[i][0], L[i][1]; P = q.P[np.unique(q.T[m])]; c = P.mean(0); w, v = np.linalg.eigh(np.cov((P - c).T)); d = v[:, 2]; t = (P - c) @ d; e = unit(np.cross(d, (1., 0, 0))); h = max(.0028 * every, np.ptp((P - c) @ e) / 2); a, b = c + d * t.min(), c + d * t.max(); V = A([a - e * h, a + e * h, b + e * h, b - e * h]); out.append(Prim(q.mat, V, np.tile([np.sign(c[0]) or 1., 0, 0], (4, 1)), np.tile(tone(car, q, m), (4, 1)), [[0, 1, 2], [0, 2, 3], [2, 1, 0], [3, 2, 0]]))
    return out
def plain_wheel(car, p, seg, every):
    """Tyre, rim, hub and spokes turned anew with one colour each."""
    import damage as D
    L, rad, R, Ri, ty, sp = D.wheel_pieces(p); c = p.at; s = 1 if c[0] >= 0 else -1; big = lambda ix: max(ix, key=lambda i: L[i][1].sum()); allx = np.vstack([q.P for q in p.prims])[:, 0]; t = big(ty) if ty else int(np.argmax(rad[:, 1])); q = L[t]; w = np.ptp(q[0].P[np.unique(q[0].T[q[1]])][:, 0]) / 2 if ty else np.ptp(allx) / 2; xc = rad[t][3]; u = tone(car, q[0], q[1]); rest = [i for i in range(len(L)) if i not in ty and i not in sp]; rim = big([i for i in rest if rad[i][1] > Ri * .8] or [t]); ur = tone(car, L[rim][0], L[rim][1]); mt = q[0].mat; mr = L[rim][0].mat; at = A([xc, c[1], c[2]]); k = s
    out = [lathe([(Ri, -w * .75), (Ri + (R - Ri) * .5, -w), (R * .985, -w * .7), (R, 0), (R * .985, w * .7), (Ri + (R - Ri) * .5, w), (Ri, w * .75), (Ri * .9, w * .3), (Ri * .9, -w * .3), (Ri, -w * .75)], seg, at, u, mt, 0, k)]
    out.append(lathe([(Ri * 1.01, w * .76), (Ri * .86, w * .5), (Ri * .86, w * .1)], seg, at, ur, mr, 0, k)); hub = [max(L[i][2][0] * s, L[i][3][0] * s) for i in rest if rad[i][1] < Ri * .5]; xh = min(max(hub, default=0) - s * xc, w * 1.05) if hub else w * .6; out.append(lathe([(Ri * .30, w * .1), (Ri * .27, xh * .7), (Ri * .18, xh), (0, xh)], max(8, seg // 2), at, ur, mr, 0, k)); out.append(lathe([(Ri * .62, -w * .5), (Ri * .60, -w * .1), (0, -w * .1)], max(8, seg // 2), at, u, mt, 0, k))
    out += blades(car, L, sp, every)
    if not sp: out.append(lathe([(Ri * .87, w * .45), (Ri * .6, w * .30), (Ri * .3, w * .45), (0, w * .45)], seg, at, ur, mr, 0, k))
    return Part(p.name, c, D.join(out))
def plain_lamp(car, p, seg):
    """A bucket and a lens."""
    import damage as D
    P = np.vstack([q.P for q in p.prims]); lens = [q for q in p.prims if q.mat.startswith('light')]
    if not lens: return []
    l = np.vstack([q.P for q in lens]); c = (l.min(0) + l.max(0)) / 2; r = max(np.ptp(l[:, 0]), np.ptp(l[:, 2])) / 2; s = -1 if np.abs(P[:, 1].min() - c[1]) < np.abs(P[:, 1].max() - c[1]) else 1; deep = np.ptp(P[:, 1]); q = max((q for q in p.prims if q not in lens), key=lambda q: len(q.T), default=lens[0]); u = tone(car, q)
    return [lathe([(r, 0), (r * 1.08, -deep * .06), (r * 1.02, -deep * .30), (r * .75, -deep * .7), (0, -deep * .98)], seg, c, u, q.mat, 1, s), lathe([(r, 0), (r * .6, deep * .05), (0, deep * .07)], seg, c, lens[0].U.mean(0), next((q.mat for q in lens if q.mat == 'light_lens'), lens[0].mat), 1, s)]
def near(q, lo, hi): p = q.P[q.T]; return ((p > lo - 1e-6) & (p < hi + 1e-6)).all((1, 2)) & (np.abs(q.N[q.T].mean(1)[:, 1]) < 2)
def far(car, base, target, small, level):
    """Body and wheels from outside. The panes are dark and solid, and nothing is behind them. Returns the parts and the body without lamps, from which the next level is made."""
    import damage as D
    hide = ('interior', 'engine', 'steering_wheel', 'UCX', 'wheel', 'lamp_', 'tail_'); wh = [p.copy() for n, p in car.parts.items() if n.startswith('wheel') and p.prims]; lamps = [p for n, p in car.parts.items() if n.startswith(('lamp_', 'tail_'))]; last = level == 2; out = []
    if base is None:
        base = []; car.plates = []; front = min([q.P[:, 1].min() for n, p in car.parts.items() if n.startswith('hood') for q in p.prims], default=-9)
        for n, p in car.parts.items():
            if n.startswith(hide): continue
            for q in p.prims:
                if q.mat in ('cabin', 'UCX'): continue
                q = q.copy()
                if n.startswith('fender') and q.mat == 'trim': q.P = q.P + q.N * .012      # the underside must not come through the coarser outside
                if n == 'body' and q.mat not in ('paint', 'glass'): # the bars of the grille become one plate
                    for q2, m, lo, hi in D.pieces(Part('x', prims=[q])):
                        s = hi - lo
                        if m.sum() > 1200 and s[1] < .09 and s[2] > .35 and s[0] > .12 and s[0] < .8 and abs(lo[1] - front) < .16: g = q2.keep(m); h = D.hull(g.P[:, [0, 2]]); y = g.P[:, 1].min() + .004; V = np.stack([h[:, 0], np.full(len(h), y), h[:, 1]], 1); k = np.arange(1, len(h) - 1); car.plates.append(Prim(q.mat, V, np.tile([0, -1., 0], (len(h), 1)), np.tile(tone(car, g), (len(h), 1)), np.stack([0 * k, k, k + 1], 1))); q = Prim(q.mat, q.P, q.N, q.U, q.T[~near(q, lo, hi)], q.V)
                if len(q.T): base.append(q)
        base = [q.keep(v) for q, v in zip(base, S.seen(base, cell=.009)) if v.any()]
    rest = [q.copy() for q in base]
    for q in rest:
        if q.mat == 'glass': q.mat = 'pane_dark'
        if level: q.V = None
    if level == 0:
        out = []
        for p in wh: L, rad, R, Ri, ty, sp = D.wheel_pieces(p); r = D.join([L[i][0].keep(L[i][1]) for i in range(len(L)) if i not in sp]); n = sum(len(q.T) for q in r); out.append(Part(p.name, p.at, D.join([S.simplify(q, max(24, int((target * .08 - 4 * len(sp)) * len(q.T) / n)), limit=.06, shade=.05, seam=.35) for q in r] + blades(car, L, sp)))); ls = [q.copy() for p in lamps for q in p.prims if q.mat != 'glass']; ls = [S.simplify(q, max(24, int(len(q.T) * .22)), limit=.02) for q in ls]
    else: out = [plain_wheel(car, p, (0, 28, 16)[level], level) for p in wh]; ls = [q for p in lamps for q in plain_lamp(car, p, ((0, 16, 9) if p.name.startswith('lamp') else (0, 8, 6))[level])]
    rest = [S.drop_small(q, small, (0, .030, .065)[level]) for q in rest]; rest = D.join([q for q in rest if len(q.T)]); left = max(target * .4, target - sum(p.tris for p in out) - sum(len(q.T) for q in ls)); n = A([len(q.T) for q in rest], float); ar = A([_area(q) ** .7 for q in rest]) * n ** .3; g = np.minimum(left * ar / ar.sum(), n)
    for _ in range(4): free = g < n * .999; room = left - g.sum(); g = np.minimum(n, g + (room * ar * free / max(1e-9, (ar * free).sum()) if free.any() and room > 0 else 0))
    first = rest
    rest = [S.simplify(q, max(12, int(t)), limit=.25 if last else .12, shade=.03 if last else .05, seam=4. if last else 1., loose=last) for q, t in zip(rest, g)]
    over = sum(len(q.T) for q in rest) / max(left, 1)
    if last and over > 1.35: # still too many: the small things go, and edges count less
        rest = [q for q in (S.drop_small(q, small * 2.2, .10) for q in first) if len(q.T)]; ar = A([_area(q) ** .7 for q in rest]); rest = [S.simplify(q, max(12, int(left * a / ar.sum())), limit=.4, shade=.01, seam=.8, loose=True) for q, a in zip(rest, ar)]
    if level: [setattr(q, 'V', None) for p in out for q in p.prims]; [setattr(q, 'V', None) for q in ls]
    for q in rest + ls:
        if q.V is None and level == 0: q.V = np.zeros((len(q.P), 2))
    out.insert(0, Part('body', (0, 0, 0), D.join(rest + ls + [Prim(q.mat, q.P, q.N, q.U, q.T, np.zeros((len(q.P), 2)) if level == 0 else None) for q in car.plates]))); return out, rest
def _area(q): a, b, c = (q.P[q.T[:, i]] for i in range(3)); return .5 * np.linalg.norm(np.cross(b - a, c - a), axis=1).sum()

# ================================================================ dirt of a place
SIZE = 2048
class Views:
    """Left, right, front, rear and top on one square. For every texel the point of the car that is seen there."""
    def __init__(s, lo, hi):
        L, W, H = hi[1] - lo[1], hi[0] - lo[0], hi[2] - lo[2]; k = min((SIZE - 16) / L, 690 / H); j = min(504 / W, 630 / H); t = min(1000 / L, 630 / W); s.lo, s.hi = lo, hi; s.v = [] # (right axis, up axis, sign of the outward axis, axis, scale, x, y, w, h)
        for ax, sg, sc, x, y, w, h in ((0, 1, k, 0, 0, SIZE, 700), (0, -1, k, 0, 702, SIZE, 700), (1, -1, j, 0, 1406, 510, 640), (1, 1, j, 512, 1406, 510, 640), (2, 1, t, 1026, 1406, 1020, 640)): s.v.append((ax, sg, sc, x, y, w, h))
    def uv(s, i, P):
        ax, sg, sc, x, y, w, h = s.v[i]; a, b = ((P[:, 1] - s.lo[1], P[:, 2] - s.lo[2]) if ax == 0 else (P[:, 0] - s.lo[0], P[:, 2] - s.lo[2]) if ax == 1 else (P[:, 1] - s.lo[1], P[:, 0] - s.lo[0])); return x + 6 + a * sc, y + h - 6 - b * sc
    def points(s, i, X, N):
        """Depth picture filled with the nearest known point where nothing is seen."""
        ax, sg, sc, x, y, w, h = s.v[i]; k = N[:, ax] * sg > .05; X, N = X[k], N[k]; u, v = s.uv(i, X); c, r = np.clip((u - x).astype(int), 0, w - 1), np.clip((v - y).astype(int), 0, h - 1); k = r * w + c; d = X[:, ax] * sg; o = np.argsort(d); idx = np.full(w * h, -1); idx[k[o]] = o; idx = idx.reshape(h, w)
        for _ in range(40):
            m = idx < 0
            if not m.any(): break
            for dy, dx in ((0, 1), (0, -1), (1, 0), (-1, 0)): z = np.roll(idx, (dy, dx), (0, 1)); idx = np.where((idx < 0) & (z >= 0), z, idx)
        gy, gx = np.mgrid[0:h, 0:w]; a, b = (gx + .5 - 6) / sc, (h - 6 - gy - .5) / sc; P = np.zeros((h, w, 3)); P[..., {0: 1, 1: 0, 2: 1}[ax]] = a + s.lo[{0: 1, 1: 0, 2: 1}[ax]]; P[..., {0: 2, 1: 2, 2: 0}[ax]] = b + s.lo[{0: 2, 1: 2, 2: 0}[ax]]; m = idx >= 0; P[..., ax] = np.where(m, X[np.maximum(idx, 0)][..., ax], s.hi[ax] if sg > 0 else s.lo[ax]); n = np.where(m[..., None], N[np.maximum(idx, 0)], np.eye(3)[ax] * sg); return P, n, m
def drops(u, v, cell, seed, dense, tail=0., along=None, rough=0.):
    """Splashes of many sizes on a plane in metres. dense: 0 to 1 for every texel; tail: how far they are drawn out."""
    if along is not None: c, s = along; u, v = (u * c + v * s) / (1 + tail), -u * s + v * c
    i, j = np.floor(u / cell).astype(np.int64), np.floor(v / cell).astype(np.int64); best = np.zeros(u.shape)
    def h(a, b, k): n = (a * 374761393 + b * 668265263 + (seed + k) * 69069) & 0xffffffff; n = ((n ^ (n >> 13)) * 1274126177) & 0xffffffff; return ((n ^ (n >> 16)) & 0xffff) / 65535.
    for a in (-1, 0, 1):
        for b in (-1, 0, 1):
            p, q = i + a, j + b; r = h(p, q, 2) ** 2.2 * .62 + .07; on = h(p, q, 3) < dense; d = np.hypot(u / cell - p - h(p, q, 0), v / cell - q - h(p, q, 1)) + rough * r; best = np.maximum(best, on * ss(d, r, r * .72))
    return best
def places(car, P, N, i, wheels, seed):
    """Four amounts from 0 to 1 at points of the surface. i: view, 0 left and 1 right are never alike."""
    x, y, z = P[..., 0], P[..., 1], P[..., 2]; side = 1. if i == 0 else -1. if i == 1 else 0.; sd = seed * 97 + i * 13; ax = (y, z) if i < 2 else (x, z) if i < 4 else (y, x); fb = lambda k, a, b, n=5: BL.fbm(ax[0] * a + 31, ax[1] * b + 31, sd + k, n); up = np.clip(N[..., 2], 0, 1); n1, n2, n3 = fb(1, 1.7, 1.7), fb(2, 9, 9), fb(3, 60, 60, 4); drip = fb(4, 38, 1.4, 4); drip2 = fb(5, 90, 2.2, 3); wind = fb(6, 1.1, 26, 4)
    fan = np.zeros_like(x); clod = np.zeros_like(x); ang = np.zeros_like(x); W = np.abs(x)
    for w in wheels:
        if side and np.sign(w[0]) != side: continue
        dy = y - w[1]; reach = 1.15 if w[1] < 0 else .75; f = ss(dy, -.05, .30) * ss(dy, reach * 1.5, reach * .55) * ss(z, .40 + .62 * ss(dy, .1, 1.) + .18, .30 + .1); fan = np.maximum(fan, f); r = np.hypot(dy, z - w[2]); clod = np.maximum(clod, ss(r, .62, .40) * ss(r, .30, .36) * ss(z, w[2] - .25, w[2] + .10)); a = np.arctan2(z - .15, dy + 1e-6); ang = np.where(f >= fan - 1e-9, a, ang)
    back = ss(y, 1.2, 1.9) * (i != 2); d = (np.cos(ang), np.sin(ang)); big = 1.2 if i == 0 else .75 if i == 1 else 1.
    # ---- red clay of East Texas: thick below, thrown up behind the wheels, dries lighter and cracks off
    rag = (n3 - .5) * 1.3; patch = ss(n2 * .55 + n1 * .45, .36, .56); edge = .36 + .22 * (n1 - .5) * 2 + .16 * (n2 - .5) + .06 * big; low = ss(z + (n3 - .5) * .05, edge + .05, edge - .07); thick = np.clip(low * (.28 + .85 * patch) * (.75 + .4 * n2) + clod * patch * (.10 + .55 * n2) * big, 0, 1); sp = np.clip(fan * big * 1.15 + .16 * ss(z, .95, .45) + (.30 if i == 3 else 0) * ss(z, 1.1, .4), 0, 1)
    dr = np.maximum.reduce([drops(ax[0], ax[1], .040, sd, sp * .50, .7, d, rag), drops(ax[0], ax[1], .017, sd + 9, sp * .75, .5, d, rag), drops(ax[0], ax[1], .008, sd + 17, np.clip(sp * .85 + .04, 0, 1), .2, d)]); film = np.clip(sp * .5 * n2 + ss(z, .85, .35) * .32 * n1, 0, .45); chips = ss(n2 * .6 + n3 * .4, .66, .72) * .7; red = np.clip(np.maximum(np.maximum(thick * (1 - chips * .5), dr * .9), film + ss(drip, .62, .74) * .35 * ss(z, 1.0, .5) * (z > edge)) + up * .10 * n1, 0, 1)
    # ---- white caliche dust: lies on everything flat, clings to the back, combed by the wind of the drive, run by a few drops of rain
    f = ss(z, 1.35, .30) * (.34 + .30 * n1) + back * .42 + up ** 2 * (.46 + .20 * n2) + fan * .22 * big; f = f * (.72 + .5 * wind) + (n3 - .5) * .10; f = f * (1 - .5 * (i == 2) * ss(z, .5, .9)); runs = ss(drip2, .60, .68) * ss(n1, .42, .58) * (1 - up) * ss(z, .3, .8); hand = ss(np.hypot((y - .62 + .1 * side) / .16, (z - 1.03) / .07) + (n2 - .5) * .9, 1.1, .6) * (side != 0); f = f * (.62 + .55 * ss(n1 * .5 + n2 * .5, .30, .66)); dust = np.clip(f * .92 * (1 - .62 * runs) * (1 - .75 * hand), 0, 1)
    # ---- bayou: driven through standing water. A tide mark, slime below it, long runs, black spatter
    line = .60 - .035 * y + .05 * side + (n1 - .5) * .05 + (n3 - .5) * .012; under = ss(z, line + .006, line - .012); tide = np.exp(-((z - line + .012) / .012) ** 2) + .6 * np.exp(-((z - line + .07 + .02 * (n1 - .5)) / .008) ** 2); w2 = np.clip(fan * (1.25 if i == 1 else .7) + ss(z, line + .30, line) * .30, 0, 1); dr2 = np.maximum(drops(ax[0], ax[1], .027, sd + 31, w2 * .5, .8, d, rag), drops(ax[0], ax[1], .011, sd + 37, w2 * .7, .4, d, rag)); runs2 = ss(drip, .55, .66) * ss(z, line + .20 * n2 + .12, line)
    bay = np.clip(np.maximum(under * (.22 + .50 * patch * (.6 + .7 * n2) + .12 * n3 - .28 * ss(drip2, .56, .66)) + tide * .45 * (n2 > .3) + clod * .5, np.maximum(dr2 * .85, runs2 * .5)), 0, 1)
    # ---- winter road: grey film of cinders and slush, sprayed backwards, dried in runs, salt-pale edges, wheel arches caked
    f = ss(z, .98 + .2 * n1, .38) * (.50 + .35 * n2) + back * .28 + fan * .40 * (1.15 if i == 0 else .85) + up * .07; f = .82 * f * (.5 + .65 * wind) * (.40 + .75 * patch); runs3 = ss(drip, .56, .70) * ss(z, .95, .55) * .45; dr3 = drops(ax[0], ax[1], .012, sd + 51, np.clip(fan * .8 + ss(z, .9, .4) * .25, 0, 1), .8, d) * .7; win = np.clip(np.maximum(f - .5 * ss(drip2, .6, .7) * ss(z, .5, .8) + runs3 * .5, np.maximum(dr3, clod * .7 * patch * (.4 + .8 * n2))) + (n3 - .5) * .08, 0, 1)
    return np.stack([red, dust, bay, win], -1)
def dirt(car, name):
    """Gives every outside surface its place in the five views and paints them."""
    parts = [p for p in car.parts.values() if not p.name.startswith(('UCX', 'interior', 'engine', 'steering'))]; prims = [q for p in parts for q in p.prims if q.mat not in ('UCX', 'glass') and not q.mat.startswith('cabin')]; allp = np.concatenate([q.P for q in prims]); lo, hi = allp.min(0) - .01, allp.max(0) + .01; V = Views(lo, hi); xs, ns = [], []
    for q in prims: p, t = S.sample(q, .0045); xs.append(p); ns.append(q.N[q.T].mean(1)[t].astype('f4'))
    Xs, Ns = np.concatenate(xs), np.concatenate(ns); im = np.zeros((SIZE, SIZE, 4)); wheels = [p.at for p in parts if p.name.startswith('wheel')]; seed = sum(map(ord, name)) % 997
    def paint(i): P, n, m = V.points(i, Xs, Ns); return places(car, P, n, i, wheels, seed).astype('f4')
    for (ax, sg, sc, x, y, w, h), r in zip(V.v, pmap(paint, range(5), 2)): im[y:y + h, x:x + w] = r
    Image.fromarray((im * 255 + .5).astype('u1'), 'RGBA').save(os.path.join(VEH, name + '_dirt.png'), optimize=False); del Xs, Ns
    for q in prims:
        n = q.N[q.T].mean(1); a = np.abs(n); a[:, 0] *= 1.25; k = np.argmax(a, 1); view = np.where(k == 0, np.where(n[:, 0] >= 0, 0, 1), np.where(k == 1, np.where(n[:, 1] < 0, 2, 3), 4)); down = (k == 2) & (n[:, 2] < 0); view = np.where(down, np.where(q.centres()[:, 0] >= 0, 0, 1), view); key = (q.T * 5 + view[:, None]).ravel(); uk, inv = np.unique(key, return_inverse=True); i, w = uk // 5, uk % 5; q.P, q.N, q.U = q.P[i], q.N[i], q.U[i]; q.T = inv.reshape(-1, 3); uv = np.zeros((len(i), 2))
        for j in range(5): s = w == j; uv[s] = np.stack(V.uv(j, q.P[s]), 1) / SIZE
        q.V = uv; q.C = None if q.C is None else q.C[i]
    for p in car.parts.values(): # every slot of a part needs both sets
        for q in p.prims:
            if q.V is None and q.mat != 'UCX': q.V = np.zeros((len(q.P), 2))
    return car

def one_car(name):
    import damage as D
    t = time.time(); f = os.path.join(VEH, name); car = G.read(f + '.glb'); before = car.tris(); src = source_row(name); rows = []; car = split(car); lighten(car, HERO.get(name, LIMIT)); print(f'  {name}: {before:,} -> {car.tris():,} tris, {time.time() - t:.0f}s', flush=True)
    full = os.path.exists(f + '.glb'); dirt(car, name); print(f'  dirt painted, {time.time() - t:.0f}s', flush=True)
    G.write(f + '_lite.glb', car.parts.values(), car, car.empties); keep = {k: v for k, v in src.items() if k not in ('name', 'file', 'tris', 'build', 'notes', 'nodes', 'mb')}; info = dict(keep, dirt=f'vehicles/{name}_dirt.png', build=f'tools/blender.sh assets-src/vehicles/lods.py {name}'); rows.append(dict(info, name=name + '_lite', file=f'vehicles/{name}_lite.glb', tris=int(car.tris()), nodes=sorted(car.parts), notes='The car of the game. Leave out `interior` and `engine` beyond 40 m.')); dark = {'pane_dark': dict(color=(.012, .015, .016), rough=.07)}
    levels(name, car, info, rows, t); D.catalog(rows, 'catalog_lods.json')
def far_only(name):
    """New distant levels from the lite version. lods.py far <car,...>"""
    import damage as D
    f = os.path.join(VEH, 'catalog_lods.json'); old = {r['name']: r for r in json.load(open(f))}; info = {k: v for k, v in old[name + '_lite'].items() if k not in ('name', 'file', 'tris', 'nodes', 'notes')}; rows = []; levels(name, G.read(os.path.join(VEH, name + '_lite.glb')), info, rows, time.time()); D.catalog(rows, 'catalog_lods.json')
def levels(name, car, info, rows, t):
    f = os.path.join(VEH, name); dark = {'pane_dark': dict(color=(.012, .015, .016), rough=.07)}; base = None
    for i, (n, small, px) in enumerate(FAR): parts, base = far(car, base, n, small, i); G.write(f'{f}_far{i + 1}.glb', parts, car, mats=dark, shrink=px); rows.append(dict(info, name=f'{name}_far{i + 1}', file=f'vehicles/{name}_far{i + 1}.glb', tris=int(sum(p.tris for p in parts)), nodes=[p.name for p in parts], notes=f'Level {i + 1} for the distance.')); print(f'  far{i + 1}: {sum(p.tris for p in parts):,}, {time.time() - t:.0f}s', flush=True)
if __name__ == '__main__':
    a = sys.argv[1:]; fn = far_only if a[0] == 'far' else one_car; a = a[1:] if a[0] == 'far' else a; each(cars() if a[0] == 'all' else a[0].split(','), fn)
