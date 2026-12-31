"""Streets, roads, railways and paths: where they run, how they climb, and the ground they are cut into."""
import numpy as np
from scipy.ndimage import gaussian_filter1d, gaussian_filter
from scipy.sparse import coo_matrix, diags
from scipy.sparse.linalg import spsolve
import geo, num
from num import ss

CELL = 8.; GN = 631
def cellof(p): return int(round((p[0] + geo.HALF) / CELL)), int(round((p[1] + geo.HALF) / CELL))

class Net:
    def __init__(s): s.nodes = []; s.edges = []; s.place = {}; s.water = np.zeros((0, 3))
    def node(s, x, z, **k):
        for i, n in enumerate(s.nodes):
            if abs(n['x'] - x) < 2.5 and abs(n['z'] - z) < 2.5: n.update({a: b for a, b in k.items() if b}); return i
        s.nodes.append(dict(x=float(x), z=float(z), **{a: b for a, b in k.items() if b})); return len(s.nodes) - 1
    def edge(s, a, b, pts, **k):
        e = dict(a=a, b=b, pts=np.asarray(pts, float), **k); s.edges.append(e); return e
    def nearest(s, p, ok=lambda e: True):
        best = (1e9, None, 0)
        for e in s.edges:
            if not ok(e): continue
            d = np.hypot(*(e['pts'][:, :2] - p).T); k = int(d.argmin())
            if d[k] < best[0]: best = (float(d[k]), e, k)
        return best
    def split(s, e, k):
        """Node on an edge near point k, never on a bridge; ends are reused when close."""
        if k <= 3: return e['a']
        if k >= len(e['pts']) - 4: return e['b']
        if len(s.water): d = np.array([(np.hypot(*(s.water[:, :2] - p[:2]).T) - s.water[:, 2]).min() for p in e['pts']]); dry = np.nonzero(d > 42)[0]; k = int(dry[np.abs(dry - k).argmin()]) if len(dry) else k
        if k <= 3: return e['a']
        if k >= len(e['pts']) - 4: return e['b']
        x, z = e['pts'][k, :2]; n = len(s.nodes); s.nodes.append(dict(x=x, z=z)); f = dict(e); f['pts'] = e['pts'][k:].copy(); f['a'] = n; s.edges.append(f); e['pts'] = e['pts'][:k + 1].copy(); e['b'] = n; return n

def streets(net):
    for t, S in geo.STREETS.items():
        V = S['v']; Hh = S['h']
        for hz, L, O in ((0, V, Hh), (1, Hh, V)):
            for name, c, a, b, cls in L:
                cuts = {a, b} | {o[1] for o in O if min(a, b) - 3 <= o[1] <= max(a, b) + 3 and o[2] - 3 <= c <= o[3] + 3}; cuts = sorted(cuts); cuts = [q for i, q in enumerate(cuts) if i == 0 or q - cuts[i - 1] > 4]
                half = dict(main=S['main_half'], alley=1.9).get(cls, S['half']); al = cls == 'alley'
                for u, v in zip(cuts, cuts[1:]):
                    p, q = ((u, c), (v, c)) if hz else ((c, u), (c, v)); w = S['wobble']
                    j = [(o[0] + (w * (2 * num.hash01(int(o[0]), int(o[1]), 5) - 1)), o[1] + w * (2 * num.hash01(int(o[0]), int(o[1]), 6) - 1)) for o in (p, q)]; A, B = (net.node(*o, town=t) for o in j)
                    if A == B: continue
                    mid = [((j[0][0] + j[1][0]) / 2 + w * .8 * (2 * num.hash01(A, B, 7) - 1), (j[0][1] + j[1][1]) / 2 + w * .8 * (2 * num.hash01(A, B, 8) - 1))] if w else []
                    P = num.catmull(np.array([j[0], *mid, j[1]]), 4)
                    net.edge(A, B, P, name=name, kind='alley' if al else 'street', surface=S['surface'], half=half, walk=0 if al else S['walk'], town=t, main=cls == 'main', speed=10 if al else 25)

def access(id):
    """Where the road meets a place in the country: beside its ground, on the side its neighbours come from."""
    l = geo.LOC[id]
    if id in geo.NO_LOT: return (l['x'], l['z']), None
    w, d, _ = size(id); to = [m for a, b, _ in list(geo.WORLD['roads']) + geo.EXTRA_LINKS for m in ((b,) if a == id else (a,) if b == id else ())]; v = np.zeros(2)
    for m in to: q = (geo.LOC.get(m) or dict(zip('xz', geo.GATES[m][0]))) if isinstance(m, str) else dict(x=m[0], z=m[1]); u = np.array([q['x'] - l['x'], q['z'] - l['z']]); v += u / (np.linalg.norm(u) + 1)
    v = v / (np.linalg.norm(v) + 1e-6) if np.linalg.norm(v) > .15 else np.array([0, 1.]); a = np.arctan2(v[1], v[0]); a = np.round(a / (np.pi / 12)) * np.pi / 12
    if l['type'] in ('airfield', 'racetrack', 'prison'): a = np.round(a / (np.pi / 2)) * np.pi / 2
    f = np.array([np.cos(a), np.sin(a)]); r = d / 2 + 8; return (l['x'] + f[0] * r, l['z'] + f[1] * r), a

def size(id):
    l = geo.LOC[id]; return geo.SIZE_ID.get(id) or geo.SIZE.get(l['type'], (18, 24, 1))

def rasterise(D, pts, R, fn):
    d = np.full((GN, GN), 1e9, np.float32); num.stamp(d, np.zeros((0, GN, GN), np.float32), np.asarray(pts, np.float32)[:, :2], np.zeros((len(pts), 0), np.float32), geo.HALF, CELL, R); fn(D, d)

def rail_lines(rv, log):
    out = {}
    for r in geo.RAILS: p = num.catmull(r['pts'], 4); out[r['id']] = dict(r, pts=p)
    for r in out.values():
        if r.get('joins'):
            m = out[r['joins']]['pts']; k = np.argmin(np.hypot(*(m - r['pts'][0]).T)); r['pts'][0] = m[k]
    return out

def build(H, rv, log):
    net = Net(); streets(net); net.water = np.vstack([r['line'][:, [0, 1, 3]] for r in rv]); rail = rail_lines(rv, log); low = gaussian_filter(H, 3)[::8, ::8].astype(np.float64)
    cost = np.ones((GN, GN)); g = -geo.HALF + np.arange(GN) * CELL; X, Z = np.meshgrid(g, g)
    for r in rv: rasterise(cost, r['line'], 60, lambda C, d, hw=float(r['line'][:, 3].mean()): np.copyto(C, np.maximum(C, np.where(d < hw + 4, 9 + 5 * (hw > 16), np.where(d < hw + 26, 2.2, 1)))))
    for l in geo.LAKES: e = np.hypot(X - l['x'], Z - l['z']); cost[e < max(l['rx'], l['rz']) + 14] = 60
    for x, z, r, _ in geo.CHAT_PILES + geo.MESAS: cost[np.hypot(X - x, Z - z) < r + 10] = 60
    cost[np.hypot(X - 1565, Z + 1612) < 84] = np.maximum(cost[np.hypot(X - 1565, Z + 1612) < 84], 6)
    acc = {}
    for id, l in geo.LOC.items():
        if l['type'] == 'town' or in_town(id): continue
        (x, z), a = access(id); w, d, _ = size(id); acc[id] = (x, z)
        if a is not None:
            f = np.array([np.cos(a), np.sin(a)]); u = (X - l['x']) * f[0] + (Z - l['z']) * f[1]; v = -(X - l['x']) * f[1] + (Z - l['z']) * f[0]; cost[(np.abs(u) < d / 2 + 3) & (np.abs(v) < w / 2 + 5)] = 120
        net.place[id] = dict(x=x, z=z, a=a)
    for id, (x, z) in acc.items(): i, j = cellof((x, z))[::-1]; cost[i, j] = 1
    for t in geo.STREETS:
        P = np.array([(n['x'], n['z']) for n in net.nodes if n.get('town') == t]); x0, z0 = P.min(0) - 34; x1, z1 = P.max(0) + 34; m = (X > x0) & (X < x1) & (Z > z0) & (Z < z1); cost[m] = np.maximum(cost[m], 25)
        for gx, gz in geo.GATES[t]:                                       # an open corridor from each gate outwards
            c = P.mean(0); dv = np.array([gx, gz]) - c; dv = np.array([np.sign(dv[0]), 0]) if abs(dv[0]) / (x1 - x0) > abs(dv[1]) / (z1 - z0) else np.array([0, np.sign(dv[1])])
            for k in range(0, 52, 4): i, j = cellof((gx + dv[0] * k, gz + dv[1] * k))[::-1]; cost[max(0, i - 0):i + 1, max(0, j - 0):j + 1] = 1
    for r in rail.values(): rasterise(cost, r['pts'], 20, lambda C, d: np.copyto(C, np.where(d < 7, np.maximum(C, 7), C)))
    base_cost = cost.copy()
    def ends(q):
        if not isinstance(q, str): return [(q, None)]
        q = geo.VIA_TOWN.get(q, q); q = in_town(q) or q
        if q in geo.STREETS: return [(gt, q) for gt in geo.GATES[q]]
        return [(acc[q], None)]
    links = [tuple(l) for l in geo.WORLD['roads'] if tuple(l[:2]) not in geo.COVERED_LINKS] + list(geo.EXTRA_LINKS) + [(a, b, k) for a, b, k in geo.EXITS]; rank = dict(highway=0, road=1, dirt=2); links = sorted(links, key=lambda l: rank[l[2]]); used = {}
    for a, b, kind in links:
        ea, eb = ends(a), ends(b); via = geo.VIA.get((a, b)) or (geo.VIA.get((b, a)) or [])[::-1]; mid0 = via[0] if via else np.mean([e[0] for e in eb], 0); mid1 = via[-1] if via else np.mean([e[0] for e in ea], 0)
        pick = lambda E, m, o: min(E, key=lambda e: np.hypot(e[0][0] - m[0], e[0][1] - m[1]) + 25 * used.get(tuple(e[0]), 0))[0]; pa, pb = pick(ea, mid0, 0), pick(eb, mid1, 0)
        if not via: pb = pick(eb, pa, 0); pa = pick(ea, pb, 0)
        for p in (pa, pb): used[tuple(p)] = used.get(tuple(p), 0) + 1
        stops = [pa, *via, pb]; pts = []; half, surf, sp = geo.KINDS[kind]
        for u, v in zip(stops, stops[1:]):
            (sx, sz), (gx, gz) = cellof(u), cellof(v); path = num.astar(cost, low, CELL, min(sx, GN - 1), min(sz, GN - 1), min(gx, GN - 1), min(gz, GN - 1), dict(highway=3.2, road=2.6, dirt=1.6)[kind], dict(highway=.06, road=.08, dirt=.11)[kind], dict(highway=2.4, road=1.6, dirt=1.)[kind])
            if not path: log('no path %s %s' % (a, b)); continue
            q = np.array([(c % GN * CELL - geo.HALF, c // GN * CELL - geo.HALF) for c in path]); q[0] = u; q[-1] = v; pts.append(q if not pts else q[1:])
        if not pts: continue
        q = np.vstack(pts); add(net, q, a, b, kind, half, surf, sp)
        for e in net.edges:
            if not e.get('town'): rasterise(cost, e['pts'], 12, lambda C, d: np.copyto(C, np.where(d < 6, np.minimum(C, .33), C)))
    for i, n in enumerate(net.nodes):                                     # name the ends that serve a place
        for id, (x, z) in acc.items():
            if np.hypot(n['x'] - x, n['z'] - z) < 14: n.setdefault('place', id)
    names(net); log('%d nodes, %d edges, %.1f km of road' % (len(net.nodes), len(net.edges), sum(num.arclen(e['pts'])[-1] for e in net.edges) / 1000)); return net, rail, base_cost, low, acc

def in_town(id):
    l = geo.LOC.get(id)
    if l is None: return id if id in geo.STREETS else None
    if id in geo.STREETS: return id
    return geo.IN_TOWN.get(id) or next((t for t in ('dallas', 'west_dallas', 'joplin', 'gibsland', 'boise_city') if id in geo.FACE and np.hypot(l['x'] - geo.LOC[t]['x'], l['z'] - geo.LOC[t]['z']) < geo.LOC[t]['radius']), None)

def add(net, q, a, b, kind, half, surf, sp):
    """Keep only the new parts of a route and join them to what is already there."""
    exist = [e for e in net.edges]; ok = lambda e: not e.get('town'); near = np.array([net.nearest(p, ok)[0] if exist else 1e9 for p in q]); free = near > 9; free[0] |= near[0] > 5; runs = []; i = 0
    while i < len(q):
        if free[i]:
            j = i
            while j + 1 < len(q) and free[j + 1]: j += 1
            if j - i >= 2 or i == 0 and j > 0: runs.append((i, j))
            i = j + 1
        else: i += 1
    for i, j in runs:
        p = [tuple(c) for c in q[i:j + 1]]; A = B = None
        if i > 0: d, e, k = net.nearest(q[i], ok); A = net.split(e, k); p.insert(0, (net.nodes[A]['x'], net.nodes[A]['z']))
        if j < len(q) - 1: d, e, k = net.nearest(q[j], ok); B = net.split(e, k); p.append((net.nodes[B]['x'], net.nodes[B]['z']))
        A = net.node(*p[0]) if A is None else A; B = net.node(*p[-1]) if B is None else B
        if A == B: continue
        p = np.array(p); p[0] = net.nodes[A]['x'], net.nodes[A]['z']; p[-1] = net.nodes[B]['x'], net.nodes[B]['z']; c = num.resample(p, 4); sg = dict(highway=9, road=6.5, dirt=4.5)[kind]; k = np.arange(len(c)); w = np.minimum(1, np.minimum(k, len(c) - 1 - k) / 9)[:, None]
        base = np.linspace(0, 1, len(c))[:, None] * (c[-1] - c[0]) + c[0]; s = gaussian_filter1d(c - base, sg, axis=0, mode='constant'); s = base + s; s[0] = c[0]; s[-1] = c[-1]
        s = gaussian_filter1d(c, 2.5, axis=0, mode='nearest') * (1 - w) + s * w; s[0] = c[0]; s[-1] = c[-1]
        net.edge(A, B, num.resample(num.catmull(s[np.unique(np.r_[0:len(s):4, len(s) - 1])], 4), 4), name='', kind=kind, surface=surf, half=half, walk=0, speed=sp, link=(a, b))

def names(net):
    hw = {('dallas', 'west_dallas'): 'Commerce Street Viaduct', ('dallas', 'stringtown_dance'): 'Highway 75', ('stringtown_dance', 'commerce_mine'): 'Highway 73', ('commerce_mine', 'joplin'): 'Highway 66', ('joplin', 'red_crown'): 'Highway 71', ('red_crown', 'platte_store'): 'Highway 71', ('dallas', 'kilgore_field'): 'Highway 80', ('kilgore_field', 'shreveport_docks'): 'Highway 80', ('shreveport_docks', 'gibsland'): 'Highway 80', ('dallas', 'huntsville_diner'): 'Highway 75', ('enid_armory', 'boise_city'): 'Highway 64', ('grapevine_store', 'red_river_bridge'): 'Dove Road', ('gibsland', 'ambush_site'): 'Sailes Road', ('west_dallas', 'grapevine_store'): 'Grapevine Road'}
    for e in net.edges:
        if e['name']: continue
        a, b = e['link']; nm = hw.get((a, b)); q = next((o for o in (b, a) if isinstance(o, str)), 'Back'); e['name'] = nm or geo.LOC.get(q, dict(name=q))['name'].split(',')[0] + dict(highway=' Highway', road=' Road', dirt=' Track')[e['kind']]

# ---------- height profiles ----------
def profile(H, chains, nn, fixed, lam):
    """Least squares over all lines at once: stay near the ground, bend gently, share a height at every joint.
    chains: [(points, node a, node b, {k: (z, weight)}, lam)]; returns a height array per chain."""
    ids = []; n = nn; rows = []; cols = []; vals = []; rhs = []; r = 0
    for pts, a, b, pin, lm, _ in chains:
        m = len(pts); k = np.empty(m, int); k[0] = a; k[-1] = b; k[1:-1] = np.arange(n, n + m - 2); n += m - 2; ids.append(k); g = num.sample(H, pts[:, 0], pts[:, 1], geo.HALF)
        for i in range(m):
            z, w = pin.get(i, (g[i], 1.)); rows.append(r); cols.append(k[i]); vals.append(w); rhs.append(w * z); r += 1
        for i in range(1, m - 1): rows += [r] * 3; cols += [k[i - 1], k[i], k[i + 1]]; vals += [lm, -2 * lm, lm]; rhs.append(0); r += 1
        for i in range(m - 1): rows += [r] * 2; cols += [k[i], k[i + 1]]; vals += [-lm * .06, lm * .06]; rhs.append(0); r += 1
    for k, z, w in fixed: rows.append(r); cols.append(k); vals.append(w); rhs.append(w * z); r += 1
    A0 = coo_matrix((vals, (rows, cols)), shape=(r, n)).tocsr(); b0 = np.array(rhs); used = np.asarray(abs(A0).sum(0)).ravel() > 0; I = diags(np.where(used, 0, 1.)); N0 = A0.T @ A0 + I; y0 = A0.T @ b0; x = spsolve(N0.tocsc(), y0)
    I0 = np.concatenate([k[:-1] for k in ids]); I1 = np.concatenate([k[1:] for k in ids]); L = np.concatenate([np.maximum(.5, np.hypot(*np.diff(c[0][:, :2], axis=0).T)) for c in chains]); cap = np.concatenate([np.full(len(c[0]) - 1, c[5]) for c in chains]) * L; act = np.zeros(len(I0), bool)
    for it in range(14):                                                  # hold every stretch to its steepest allowed grade
        d = x[I1] - x[I0]; act |= np.abs(d) > cap * 1.03
        if not (np.abs(d) > cap * 1.05).any(): break
        k = np.nonzero(act)[0]; w = 14. + 5 * it; t = np.clip(d[k], -cap[k], cap[k]); m = len(k); G = coo_matrix((np.r_[np.full(m, -w), np.full(m, w)], (np.r_[np.arange(m), np.arange(m)], np.r_[I0[k], I1[k]])), shape=(m, n)).tocsr(); x = spsolve((N0 + G.T @ G).tocsc(), y0 + G.T @ (w * t))
    return [x[k] for k in ids]

def crossings_of(pts, rv, extra=4):
    """Runs of a line that lie over water: (first, last, river, level, widest half)."""
    out = []
    for r in rv:
        c = r['line']; box = (pts[:, 0].min() - 60, pts[:, 0].max() + 60, pts[:, 1].min() - 60, pts[:, 1].max() + 60); c = c[(c[:, 0] > box[0]) & (c[:, 0] < box[1]) & (c[:, 1] > box[2]) & (c[:, 1] < box[3])]
        if not len(c): continue
        d = np.hypot(pts[:, None, 0] - c[None, :, 0], pts[:, None, 1] - c[None, :, 1]); k = d.argmin(1); d = d.min(1); wet = d < c[k, 3] * 1.12 + extra; i = 0
        while i < len(pts):
            if wet[i]:
                j = i
                while j + 1 < len(pts) and wet[j + 1]: j += 1
                m = (i + j) // 2; out.append((i, j, r, float(c[k[m], 2]), float(c[k[m], 3]))); i = j + 1
            else: i += 1
    return out

def elevate(H, net, rail, rv, log):
    bridges = []; nr = 0; ch = []; keys = list(rail)
    for id in keys:                                                       # railways first: gentle grades
        r = rail[id]; a = nr; b = nr + 1; nr += 2; pin = {}
        for i, j, rr, lev, hw in crossings_of(r['pts'], rv, 6):
            top = lev + (6 if hw > 12 else 3.6); pin.update({k: (top, 6.) for k in range(max(1, i - 2), min(len(r['pts']) - 1, j + 3))}); bridges.append(dict(rail=id, i=max(0, i - 2), j=min(len(r['pts']) - 1, j + 2), river=rr['id'], hw=hw, level=lev, kind='rail'))
        ch.append([r['pts'], a, b, pin, 60., .022])
    zs = profile(H, ch, nr, [], 60.); rail[keys[0]]['z'] = zs[0]
    for q, id in enumerate(keys):
        r = rail[id]
        if r.get('joins'): m = rail[r['joins']]; k = np.argmin(np.hypot(*(m['pts'] - r['pts'][0]).T)); z = m['z'][k]; ch[q][3][1] = (z, 50.); r['z'] = profile(H, [ch[q]], nr, [(ch[q][1], z, 80.)], 60.)[0]
    cross = []; ch = []
    for ei, e in enumerate(net.edges):
        pin = {}; P = e['pts']; n = len(P); town = bool(e.get('town'))
        for i, j, rr, lev, hw in crossings_of(P, rv):
            ford = e['kind'] == 'dirt' and hw < 9.5 and not town; top = lev + (.35 if ford else 9.5 if e['name'].endswith('Viaduct') else 5.8 if hw > 12 else 2.3); ex = 14 if e['name'].endswith('Viaduct') else 1; lo, hi = max(0, i - ex), min(n - 1, j + ex); pin.update({k: (top, 8.) for k in range(lo, hi + 1) if 0 < k < n - 1})
            bridges.append(dict(edge=e, i=lo, j=hi, river=rr['id'], hw=hw, level=lev, kind='low' if ford else e['kind']))
        for id, r in rail.items():
            d = np.hypot(P[:, None, 0] - r['pts'][None, :, 0], P[:, None, 1] - r['pts'][None, :, 1]); k = d.min(1); m = (k < 4.5); i = 0
            while i < n:
                if m[i]:
                    j = i
                    while j + 1 < n and m[j + 1]: j += 1
                    c = i + int(k[i:j + 1].argmin()); q = int(d[c].argmin()); z = r['z'][q]
                    if k[c] < 3.2 and not any(abs(o['x'] - P[c, 0]) + abs(o['z'] - P[c, 1]) < 12 for o in cross) and not any(b.get('edge') is e and b['i'] - 2 <= c <= b['j'] + 2 for b in bridges): cross.append(dict(edge=e, k=c, rail=id, q=q, x=float(P[c, 0]), z=float(P[c, 1]))); pin.update({w: (z, 10.) for w in range(max(1, c - 2), min(n - 1, c + 3))})
                    i = j + 1
                else: i += 1
        lm = dict(highway=14., road=9., dirt=5., street=16., alley=8.)[e['kind']]; ch.append((P, e['a'], e['b'], pin, lm, dict(highway=.075, road=.095, dirt=.14, street=.09, alley=.12)[e['kind']]))
    zs = profile(H, ch, len(net.nodes), [], 0)
    for e, z in zip(net.edges, zs): e['pts'] = np.column_stack([e['pts'][:, :2], z])
    for i, n in enumerate(net.nodes): n['y'] = next((float(e['pts'][0, 2] if e['a'] == i else e['pts'][-1, 2]) for e in net.edges if i in (e['a'], e['b'])), 0.)
    log('%d bridges, %d level crossings' % (len(bridges), len(cross))); return bridges, cross

def cutfill(H, lines, R, fn):
    """fn(d, values, ground) gives the new ground within R metres of the nearest line."""
    n = geo.N; D = np.full((n, n), 1e9, np.float32); m = lines[0][1].shape[1]; T = np.zeros((m, n, n), np.float32)
    for p, v in lines: num.stamp(D, T, p[:, :2].astype(np.float32), v.astype(np.float32), geo.HALF, 1., R)
    k = np.nonzero(D < R); H[k] = fn(D[k], [T[q][k] for q in range(m)], H[k]); return D, T

def levee_lines(rv):
    out = []
    for id, rid, a, b, off, top, side in geo.LEVEES:
        c = next(r for r in rv if r['id'] == rid)['line']; c = c[int(a * len(c)):int(b * len(c))]; nn = num.normals(c) * side; q = c[:, :2] + nn * off; q = gaussian_filter1d(q, 12, axis=0, mode='nearest'); w = np.minimum(1, np.minimum(np.arange(len(q)), np.arange(len(q))[::-1]) / 14)
        for r in rv:                                                      # let side streams through
            if r['id'] != rid: d = np.min(np.hypot(q[:, None, 0] - r['line'][None, :, 0], q[:, None, 1] - r['line'][None, :, 1]) - r['line'][None, :, 3], 1); w = np.minimum(w, ss(22, 60, d))
        z = c[:, 2] + (2.2 + top) * w - 2.5 * (1 - w); k = np.nonzero(w > .02)[0]
        for i, run in enumerate(np.split(k, np.nonzero(np.diff(k) > 1)[0] + 1)):
            if len(run) > 12: out.append(dict(id=id + ('' if i == 0 else '_%d' % (i + 1)), pts=np.column_stack([q[run], z[run]])))
    return out

def grade(H, net, rail, bridges, rv, levees, log):
    """Cut the lines into the land: embankments, cuttings, shoulders and ditches; open under bridges."""
    cutfill(H, [(l['pts'], l['pts'][:, 2:3]) for l in levees], 30, lambda d, v, g: np.maximum(g, v[0] - np.maximum(d - 2.2, 0) / 2.4))
    span = lambda P, runs: np.array([1. if any(i < k < j for i, j in runs) else 0. for k in range(len(P))])
    over = lambda p: (np.hypot(*(net.water[:, :2] - p[:2]).T) < net.water[:, 2] + 2).any()
    # A bridge may go on in the next road: then there is no bank at this end.
    ends = lambda b, P: (b['i'] - (b['i'] == 0 and over(P[0])), b['j'] + (b['j'] == len(P) - 1 and over(P[-1])))
    L = [(r['pts'], np.column_stack([r['z'], span(r['pts'], [(b['i'], b['j']) for b in bridges if b.get('rail') == id])])) for id, r in rail.items()]
    def rf(d, v, g): t = v[0] - .62 - .3 * ss(2.3, 4.2, d) * (d < 6); bl = ss(3.6, 5 + np.clip(np.abs(g - t) * 1.7, 2, 20), d); return np.where(v[1] > .25, g, t + (g - t) * bl)
    cutfill(H, L, 26, rf)
    rail_d = np.full((geo.N, geo.N), 1e9, np.float32); [num.stamp(rail_d, np.zeros((0, geo.N, geo.N), np.float32), r['pts'].astype(np.float32), np.zeros((len(r['pts']), 0), np.float32), geo.HALF, 1., 14) for r in rail.values()]
    L = []
    for e in net.edges: P = e['pts']; runs = [ends(b, P) for b in bridges if b.get('edge') is e and b['kind'] != 'low']; L.append((P, np.column_stack([P[:, 2], np.full(len(P), e['half'] + e['walk']), np.full(len(P), 0. if e.get('town') and (e['walk'] or e['kind'] == 'alley') else dict(highway=.62, road=.5, dirt=.26, street=.16)[e['kind']]), span(P, runs)])))
    def of(d, v, g):
        z, half, ditch, br = v; x = d - half; t = z - .16 - .05 * np.clip(d / half, 0, 1) ** 2; dt = z - .16 - ditch * np.exp(-((x - 2.1) / .95) ** 2) - .1 * ss(.3, 1.2, x); t = np.where(x > 0, dt, t); start = np.where(ditch > 0, 3.6, 1.); reach = start + np.clip(np.abs(g - t) * 1.6, 2.5, 19); return np.where(br > .25, g, t + (g - t) * ss(start, reach, x))
    keep = H.copy(); D, T = cutfill(H, L, 32, of); m = rail_d < 2.6; H[m] = keep[m]; return levees, D, T, rail_d

def paths(H, cost, low, acc, net, tunnels, log):
    out = []; c = cost.copy(); pos = {t['id']: t['pts'][0] for t in geo.TUNNELS}
    for a, b, kind in geo.PATHS:
        P = [acc.get(q) or pos.get(q) or ((geo.LOC[q]['x'], geo.LOC[q]['z']) if isinstance(q, str) else q) for q in (a, b)]; (sx, sz), (gx, gz) = map(cellof, P); path = num.astar(np.minimum(c, 14), low, CELL, sx, sz, gx, gz, .9, .22, .5)
        if len(path) < 3: continue
        q = np.array([(k % GN * CELL - geo.HALF, k // GN * CELL - geo.HALF) for k in path]); q[0], q[-1] = P; away = np.array([net.nearest(p)[0] for p in q]) > 6; i = 0                                                              # leave out stretches that simply use a road
        while i < len(q):
            if away[i]:
                j = i
                while j + 1 < len(q) and away[j + 1]: j += 1
                u, v = max(0, i - 1), min(len(q) - 1, j + 1)
                if v - u >= 4: s = num.resample(q[u:v + 1], 4); w = gaussian_filter1d(s, 2.4, axis=0, mode='nearest'); t = np.linspace(0, len(s) / 6, len(s)); w += np.stack([np.sin(t * 1.7 + u), np.cos(t * 1.3 + v)], 1) * .8; w[0], w[-1] = s[0], s[-1]; z = num.sample(H, w[:, 0], w[:, 1], geo.HALF); out.append(dict(id='path_%02d' % len(out), kind=kind, half=.45 if kind != 'farm_track' else 1.3, pts=np.column_stack([w, z])))
                i = j + 1
            else: i += 1
    log('%d paths' % len(out)); return out
