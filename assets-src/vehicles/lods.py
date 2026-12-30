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
    if 'interior' in car.parts or not seats: return car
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
def lighten(car, limit, frac=None):
    """Brings the whole car below the limit; wheels, which repeat, give most."""
    solid = [(p, i) for p in car.parts.values() if not p.name.startswith('UCX') for i, q in enumerate(p.prims) if q.mat != 'UCX']; tot = sum(len(p.prims[i].T) for p, i in solid)
    if tot <= limit: return car
    wheel = lambda p: p.name.startswith(('wheel', 'spare')); cap = limit * .083; goal = {}
    for p, i in solid:
        n = len(p.prims[i].T); share = n / max(1, p.tris); goal[(p.name, i)] = min(n, cap * share) if wheel(p) else n
    fixed = sum(v for (n, i), v in goal.items() if n.startswith(('wheel', 'spare'))); small = {k for k, v in goal.items() if v < 1500 and not k[0].startswith(('wheel', 'spare'))}; fixed += sum(goal[k] for k in small); rest = sum(v for k, v in goal.items() if k not in small and not k[0].startswith(('wheel', 'spare'))); f = max(.05, (limit - fixed) / rest); done = {}
    for p, i in solid:
        q = p.prims[i]; k = (p.name, i); t = int(goal[k] * (1 if wheel(p) or k in small else f))
        if t < len(q.T) * .97: p.prims[i] = S.simplify(q, t, limit=.02)
    return car
def far(car, target, small, first):
    """Body and wheels from outside. The panes are dark and solid, and nothing is behind them."""
    import damage as D
    hide = ('interior', 'engine', 'steering_wheel', 'UCX'); wh = [p.copy() for n, p in car.parts.items() if n.startswith('wheel')]; rest = [q.copy() for n, p in car.parts.items() if not n.startswith(hide + ('wheel',)) for q in p.prims if q.mat != 'cabin' and not (q.mat == 'glass' and n.startswith('lamp'))]
    if first:
        vis = S.seen(rest + [q for p in wh for q in p.prims], cell=.008); k = len(rest); rest = [q.keep(v) for q, v in zip(rest, vis) if v.any()]
        for p in wh:
            for i in range(len(p.prims)): p.prims[i] = p.prims[i].keep(vis[k]); k += 1
    for q in rest:
        if q.mat == 'glass': q.mat = 'pane_dark'
        if q.mat.startswith('light') and target < 10000 and 'tail' not in q.mat: q.mat = 'light_head'
        q.V = q.V if target > 10000 else None
    rest = [S.drop_small(q, small) for q in rest]; last = target < 10000; rest = D.join([q for q in rest if len(q.T)]); each = target * .08 if target > 10000 else target * .085; out = []
    for p in wh:
        p.prims = [S.drop_small(q, small * .5) for q in p.prims]; n = sum(len(q.T) for q in p.prims); p.prims = [S.simplify(q, max(24, int(each * len(q.T) / n)), limit=.06, shade=.05, seam=.35, loose=last) for q in p.prims if len(q.T)]; out.append(p)
    left = target - sum(p.tris for p in out); ar = A([_area(q) ** .6 * len(q.T) ** .4 for q in rest]); g = left * ar / ar.sum(); g = np.minimum(g, [len(q.T) for q in rest]); room = left - g.sum(); g += room * (A([len(q.T) for q in rest]) > g * 1.01) * ar / max(1e-9, (ar * (A([len(q.T) for q in rest]) > g * 1.01)).sum()); out.insert(0, Part('body', (0, 0, 0), [S.simplify(q, max(12, int(t)), limit=.12, shade=.05, seam=.3 if last else .6, loose=last) for q, t in zip(rest, g)]))
    return out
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
        ax, sg, sc, x, y, w, h = s.v[i]; u, v = s.uv(i, X); c, r = np.clip((u - x).astype(int), 0, w - 1), np.clip((v - y).astype(int), 0, h - 1); k = r * w + c; d = X[:, ax] * sg; o = np.argsort(d); idx = np.full(w * h, -1); idx[k[o]] = o; idx = idx.reshape(h, w)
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
    bay = np.clip(np.maximum(under * (.42 + .42 * n2 - .28 * ss(drip2, .56, .66)) + tide * .45 * (n2 > .3) + clod * .5, np.maximum(dr2 * .85, runs2 * .5)), 0, 1)
    # ---- winter road: grey film of cinders and slush, sprayed backwards, dried in runs, salt-pale edges, wheel arches caked
    f = ss(z, .98 + .2 * n1, .38) * (.50 + .35 * n2) + back * .28 + fan * .40 * (1.15 if i == 0 else .85) + up * .07; f = f * (.5 + .65 * wind) * (.55 + .6 * patch); runs3 = ss(drip, .56, .70) * ss(z, .95, .55) * .45; dr3 = drops(ax[0], ax[1], .012, sd + 51, np.clip(fan * .8 + ss(z, .9, .4) * .25, 0, 1), .8, d) * .7; win = np.clip(np.maximum(f - .5 * ss(drip2, .6, .7) * ss(z, .5, .8) + runs3 * .5, np.maximum(dr3, clod * .7 * patch * (.4 + .8 * n2))) + (n3 - .5) * .08, 0, 1)
    return np.stack([red, dust, bay, win], -1)
def dirt(car, name):
    """Gives every outside surface its place in the five views and paints them."""
    parts = [p for p in car.parts.values() if not p.name.startswith(('UCX', 'interior', 'engine', 'steering'))]; prims = [q for p in parts for q in p.prims if q.mat not in ('UCX', 'glass') and not q.mat.startswith('cabin')]; allp = np.concatenate([q.P for q in prims]); lo, hi = allp.min(0) - .01, allp.max(0) + .01; V = Views(lo, hi); xs, ns = [], []
    for q in prims:
        a, b, c = (q.P[q.T[:, i]] for i in range(3)); L = np.maximum(np.linalg.norm(b - a, axis=1), np.linalg.norm(c - a, axis=1)); k = np.clip(np.ceil(np.maximum(L, np.linalg.norm(c - b, axis=1)) / .0035).astype(int), 1, 120); nn = q.N[q.T].mean(1)
        for s in np.unique(k): i = np.nonzero(k == s)[0]; gx, gy = np.meshgrid(np.arange(s), np.arange(s)); f = gx + gy < s; u, v = (gx[f] + 1 / 3) / s, (gy[f] + 1 / 3) / s; xs.append((a[i][:, None] + (b - a)[i][:, None] * u[None, :, None] + (c - a)[i][:, None] * v[None, :, None]).reshape(-1, 3).astype('f4')); ns.append(np.repeat(nn[i], len(u), 0).astype('f4'))
    Xs, Ns = np.concatenate(xs), np.concatenate(ns); im = np.zeros((SIZE, SIZE, 4)); wheels = [p.at for p in parts if p.name.startswith('wheel')]; seed = sum(map(ord, name)) % 997
    for i, (ax, sg, sc, x, y, w, h) in enumerate(V.v): P, n, m = V.points(i, Xs, Ns); im[y:y + h, x:x + w] = places(car, P, n, i, wheels, seed)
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
    near = car
    for i, (n, small, px) in enumerate(FAR): parts = far(near, n, small, i == 0); near = car.sub(parts); G.write(f'{f}_far{i + 1}.glb', parts, car, mats=dark, shrink=px); rows.append(dict(info, name=f'{name}_far{i + 1}', file=f'vehicles/{name}_far{i + 1}.glb', tris=int(sum(p.tris for p in parts)), nodes=[p.name for p in parts], notes=f'Level {i + 1} for the distance.')); print(f'  far{i + 1}: {sum(p.tris for p in parts):,}, {time.time() - t:.0f}s', flush=True)
    D.catalog(rows, 'catalog_lods.json')
if __name__ == '__main__':
    for n in (cars() if sys.argv[1] == 'all' else sys.argv[1].split(',')):
        try: one_car(n)
        except Exception: import traceback; print('FAILED', n, traceback.format_exc(), flush=True)
