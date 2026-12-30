"""Tunnels: floors, portals cut into the slope, holes in the landscape. And the far horizon."""
import numpy as np
from scipy.ndimage import gaussian_filter1d
import geo, num
from num import ss
from export import P, yaw

def outward(H, c, s, floor0, drop, hgt, over=.7):
    """Walk inwards along c until there is enough ground overhead. Returns index and floor heights."""
    g = num.sample(H, c[:, 0], c[:, 1], geo.HALF); f = floor0 - s * drop; ok = g > f + hgt + over
    for k in range(3, len(c) - 4):
        if ok[k:k + 14].all(): return k, f, g
    return min(8, len(c) - 1), f, g

def build(H, rv, road, log):
    n = geo.N; hole = np.zeros((n, n), bool); out = []; done = {}
    for t in geo.TUNNELS:
        c = num.catmull(t['pts'], 2.); s = num.arclen(c); g = num.sample(H, c[:, 0], c[:, 1], geo.HALF); kind = t['kind']; hgt = t['height']; roof = dict(storm_drain=.7, mine=5., cave=3.)[kind]; grade = dict(storm_drain=.035, mine=.14, cave=.2)[kind]
        cap = gaussian_filter1d(g, 3, mode='nearest') - hgt - roof; portals = []; i0, i1 = 0, len(c); fixed = {}
        for idx, typ in t['portals']:
            if typ not in ('outfall', 'adit', 'cave_mouth'): continue
            rev = idx == -1; q = c[::-1] if rev else c; sq = num.arclen(q)
            if typ == 'outfall':
                r = next(r for r in rv if r['id'] == 'trinity')['line']; k = int(np.hypot(*(r[:, :2] - q[0]).T).argmin()); w = np.hypot(*(q - r[k, :2]).T); st = int(np.argmax(w > r[k, 3] * 1.1 + 1)); q = q[st:]; sq = num.arclen(q); fl = r[k, 2] + .35; drop = -.004
            else: st = 0; fl = float(num.sample(H, q[0, 0], q[0, 1], geo.HALF)) - .05; drop = .17 if typ == 'adit' else .1
            k, f, gg = outward(H, q, sq, fl, drop, hgt, .35 if typ == 'outfall' else .7); k0 = k + st; u = q[max(0, k - 2)] - q[min(len(q) - 1, k + 2)]; a = np.arctan2(u[1], u[0]); half = t['half']
            # The hole starts a metre in front of the mouth, where the portal mesh has a floor.
            d = np.full((n, n), 1e9, np.float32); T = np.zeros((1, n, n), np.float32); tr = q[:k + 5]; num.stamp(d, T, tr.astype(np.float32), f[:k + 5, None].astype(np.float32), geo.HALF, 1., half + 9); m = np.nonzero(d < half + 8)      # approach cutting, then the hole over the mouth
            u2 = (geo_x(m[1]) - q[k, 0]) * np.cos(a) + (geo_x(m[0]) - q[k, 1]) * np.sin(a); side = np.maximum(d[m] - half - .4, 0); cut = T[0][m] - .08 + side / .8; out_ = u2 > -.2; H[m] = np.where(out_ & (road[m] > 1.5), np.minimum(H[m], cut), H[m]); face = (u2 <= 1.3) & (u2 > -4.4) & (d[m] < half + 1.05); hole[m[0][face], m[1][face]] = True
            portals.append(dict(k=k0 if not rev else len(c) - 1 - k0, typ=typ, a=a, z=f[k], half=half)); fixed[portals[-1]['k']] = f[k]
            if rev: i1 = len(c) - k0
            else: i0 = k0
        if t.get('joins'): j = done[t['joins']]; k = int(np.hypot(*(j[:, :2] - c[0]).T).argmin()); fixed[0] = j[k, 2]
        c = c[i0:i1]; cap = cap[i0:i1]; s = num.arclen(c); fx = {k - i0: v for k, v in fixed.items() if 0 <= k - i0 < len(c)}; v = cap.copy(); deep = dict(storm_drain=0., mine=9., cave=1.)[kind]; v -= deep * np.sin(np.pi * s / s[-1]) ** .6
        for k, z in fx.items(): v = np.minimum(v, z + grade * np.abs(s - s[k]))
        v = np.min(v[None] + grade * np.abs(s[:, None] - s[None]), 1) if len(s) < 1500 else v; v = gaussian_filter1d(v, 4, mode='nearest')
        for k, z in fx.items(): v += (z - v[k]) * np.exp(-np.abs(s - s[k]) / 25)
        line = np.column_stack([c, v]); done[t['id']] = line; ps = []; near = lambda i: int(np.hypot(*(c - t['pts'][i]).T).argmin())
        for q in portals: k = min(max(q['k'] - i0, 0), len(c) - 1); ps.append(dict(pos=P(line[k]), yaw=yaw(q['a']), type=q['typ']))
        for idx, typ in t['portals']:
            if typ in ('cellar', 'manhole'): k = near(idx); ps.append(dict(pos=P(line[k]), yaw=0., type=typ, top=P((c[k, 0], c[k, 1], float(num.sample(H, c[k, 0], c[k, 1], geo.HALF)))), **({'location': next((i for i, l in geo.LOC.items() if l['type'] != 'town' and np.hypot(l['x'] - c[k, 0], l['z'] - c[k, 1]) < 30), None)})))
        lad = []
        for idx, nm in t['ladders']: k = near(idx); lad.append(dict(name=nm, bottom=P(line[k]), top=P((c[k, 0], c[k, 1], float(num.sample(H, c[k, 0], c[k, 1], geo.HALF))))))
        out.append(dict(id=t['id'], name=t['name'], kind=kind, half=int(t['half'] * 100), height=int(hgt * 100), **({'joins': t['joins']} if t.get('joins') else {}), portals=ps, ladders=lad, chambers=[dict(name=nm, r=int(r * 100), pos=P(line[near(i)])) for i, r, nm in t['chambers']], pts=[P(p) for p in line]))
        gg = num.sample(H, c[:, 0], c[:, 1], geo.HALF); log('tunnel %s %.0f m, least cover %.1f m, steepest %.2f' % (t['id'], s[-1], (gg - v - hgt)[4:-4].min(), np.abs(np.diff(v) / np.maximum(np.diff(s), .1)).max()))
    return out, hole

def geo_x(i): return i.astype(np.float32) - geo.HALF

def horizon(H):
    """641 x 641 samples, 125 m apart: the land goes on for 40 km."""
    n, cell, half = 641, 125., 40000.; g = (-half + np.arange(n) * cell); X, Z = np.meshgrid(g, g); f = lambda w, s, **k: num.fbm(n, cell, half, w, s, **k); r = np.hypot(X, Z)
    oz = ss(-2000, 9000, X - .3 * Z) * ss(3000, -4000, Z); low = ss(-3000, 12000, X) * ss(-1000, 7000, Z); west = ss(0, -14000, X); F = 85 + west * 75 + oz * 95 - low * 62 + f(9000, 301, octaves=5) * (16 + 45 * oz) + (f(4200, 311, octaves=6, ridged=True) - .4) * (oz * 210 + 10 * west) + ss(12000, 40000, r) * oz * 120
    cx, cz = np.clip(X, -geo.HALF, geo.HALF), np.clip(Z, -geo.HALF, geo.HALF); E = num.sample(H, cx, cz, geo.HALF); d = np.hypot(X - cx, Z - cz); w = ss(3500, 0, d); return np.maximum(5, (F + (E - F) * w)).astype(np.float32)
