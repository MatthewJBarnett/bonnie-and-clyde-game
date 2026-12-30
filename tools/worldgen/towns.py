"""Lots: what stands where. Every place in locations.json gets its ground first, then the streets and roadsides fill up."""
import numpy as np
from scipy.spatial import cKDTree
import geo, num, network
from num import ss

class Rects:
    def __init__(s): s.r = []
    def add(s, c, a, w, d): s.r.append((c[0], c[1], a, w / 2, d / 2))
    def hit(s, c, a, w, d, gap=0.):
        if not s.r: return False
        R = np.array(s.r); f = np.array([np.cos(a), np.sin(a)]); t = np.array([-f[1], f[0]]); D = R[:, :2] - c; near = np.hypot(D[:, 0], D[:, 1]) < np.hypot(w, d) / 2 + np.hypot(R[:, 3], R[:, 4]) + gap; R = R[near]; D = D[near]
        for (x, z), (_, _, b, hw, hd) in zip(D, R):
            g = np.array([np.cos(b), np.sin(b)]); q = np.array([-g[1], g[0]]); ok = False
            for ax, own, oth in ((f, d / 2, None), (t, w / 2, None), (g, None, hd), (q, None, hw)):
                p = abs(x * ax[0] + z * ax[1]); mine = d / 2 * abs(f @ ax) + w / 2 * abs(t @ ax); their = hd * abs(g @ ax) + hw * abs(q @ ax)
                if p >= mine + their + gap - .02: ok = True; break
            if not ok: return True
        return False

class Lots:
    def __init__(s, H, net, rail, rv, levees):
        s.H, s.net, s.rects, s.lots = H, net, Rects(), []; P = []; R = []
        for e in net.edges: P.append(e['pts'][:, :2]); R.append(np.full(len(e['pts']), e['half'] + e['walk']))
        for r in rail.values(): P.append(r['pts'][:, :2]); R.append(np.full(len(r['pts']), 6.))
        for v in levees: P.append(v['pts'][:, :2]); R.append(np.full(len(v['pts']), 11.))
        s.P = np.vstack(P); s.R = np.concatenate(R); s.W = np.vstack([r['line'][:, [0, 1, 3]] for r in rv]); s.tp = cKDTree(s.P); s.tw = cKDTree(s.W[:, :2])
    def blocked(s, c, a, w, d, gap=0.):
        f = np.array([np.cos(a), np.sin(a)])
        r0 = np.hypot(w, d) / 2 + gap
        for T, P, R, m in ((s.tp, s.P, s.R, 12), (s.tw, s.W[:, :2], s.W[:, 2] * 1.15 + 3, 55)):
            k = T.query_ball_point(c, r0 + m)
            if not k: continue
            D = P[k] - c; R = R[k]; u = np.maximum(np.abs(D @ f) - d / 2, 0); v = np.maximum(np.abs(D @ np.array([-f[1], f[0]])) - w / 2, 0)
            if (np.hypot(u, v) < R + gap - .25).any(): return True
        for l in geo.LAKES:
            if np.hypot(c[0] - l['x'], c[1] - l['z']) < max(l['rx'], l['rz']) * .95 + min(w, d) / 2 and not l.get('swamp'): return True
        return s.rects.hit(c, a, w, d, gap)
    def put(s, id, c, a, w, d, y, edge=None, **k):
        """a is the direction the front faces, atan2(dz, dx)."""
        f = np.array([np.cos(a), np.sin(a)]); s.rects.add(c, a, w, d); fr = c + f * d / 2; bk = c - f * d / 2; g = num.sample(s.H, [fr[0], bk[0]], [fr[1], bk[1]], geo.HALF); s.lots.append(dict(id=id, x=float(c[0]), z=float(c[1]), y=float(y), a=float(a), w=float(w), d=float(d), front=fr, edge=edge, drop=float(g[1] - g[0]), **k)); return s.lots[-1]

PLAN = dict(  # width range, depth range, gap between, storeys, (zone, kinds)
    downtown=((11, 24), (20, 34), 0, (3, 8), 'commercial', 'office shop office cafe tailor_shop drugstore bank_office hotel shop newsstand_hall shoe_shop department_store'), deep_ellum=((8, 14), (18, 28), 0, (1, 3), 'commercial', 'shop pawnshop barber cafe tenement shop pool_hall music_shop hotel laundry shoeshine flat'),
    railyards=((16, 30), (20, 34), 1.5, (1, 4), 'warehouse', 'warehouse workshop warehouse cold_store garage flophouse'), market=((16, 32), (20, 36), 1, (1, 4), 'warehouse', 'warehouse wholesaler warehouse feed_store produce_house garage cafe'),
    residential=((13, 17), (24, 32), 2.5, (1, 2), 'residential', 'house house house boarding_house house duplex'), swiss_avenue=((24, 34), (30, 44), 5, (2, 3), 'mansion', 'mansion mansion mansion large_house'), west_dallas=((9, 14), (16, 26), 3, (1, 1), 'shack', 'shack shack shack house shack shed_house'),
    joplin=((8, 15), (18, 28), 0, (1, 3), 'commercial', 'shop saloon shop miners_hall hotel cafe shop pool_hall drygoods hardware flat'), gibsland=((9, 15), (16, 24), 4, (1, 1), 'residential', 'house house shop house feed_store'), boise_city=((9, 16), (18, 26), 3, (1, 2), 'commercial', 'shop_closed shop house shop_closed house garage house_abandoned'),
    grapevine=((10, 15), (18, 26), 3, (1, 1), 'residential', 'house shop house blacksmith'), kilgore=((8, 14), (16, 24), 1, (1, 2), 'commercial', 'shop saloon flophouse cafe supply_store tent_house shop'), stringtown=((10, 15), (16, 24), 5, (1, 1), 'residential', 'house shop house garage'), joplin_side=((11, 15), (20, 28), 2.5, (1, 2), 'residential', 'house miners_cottage house miners_cottage boarding_house'))
PARTY = {'downtown', 'deep_ellum', 'joplin'}
RURAL = dict(texas='farmhouse barn windmill billboard cotton_shed picnic_ground sharecropper_cabin roadside_stand oil_derrick family_cemetery', oklahoma='farmhouse_abandoned windmill dugout billboard barn dead_orchard stranded_truck farmhouse sod_house relief_board', missouri='farmhouse cabin springhouse billboard lookout sawpit barn mine_shaft', arkansas='cabin farmhouse springhouse orchard_stand billboard barn trapper_hut lookout', louisiana='shotgun_house barn bait_shop billboard tobacco_shed farmhouse river_shack chapel cemetery')
RSIZE = dict(farmhouse=(34, 30, 1), farmhouse_abandoned=(32, 28, 1), barn=(26, 24, 1), windmill=(10, 10, 0), billboard=(9, 5, 0), oil_derrick=(16, 16, 0), dugout=(14, 12, 1), cabin=(18, 16, 1), lookout=(14, 12, 0), family_cemetery=(18, 14, 0), cemetery=(26, 20, 0), chapel=(16, 24, 1), stranded_truck=(8, 6, 0), relief_board=(6, 5, 0), roadside_stand=(10, 8, 0), orchard_stand=(20, 14, 0), dead_orchard=(40, 34, 0), picnic_ground=(24, 18, 0), mine_shaft=(18, 16, 0), sawpit=(20, 16, 0))

def surf(e, p):
    k = int(np.hypot(e['pts'][:, 0] - p[0], e['pts'][:, 1] - p[1]).argmin()); return float(e['pts'][k, 2]), k

def build(H, net, rail, rv, levees, log):
    L = Lots(H, net, rail, rv, levees); by = {}
    for e in net.edges:
        if e.get('town'): by.setdefault((e['town'], e['name']), []).append(e)
    for id, l in geo.LOC.items():                                         # 1. named places in towns, on their proper street
        t = network.in_town(id)
        if l['type'] == 'town' or not t: continue
        w, d, fl = network.size(id); p = np.array([l['x'], l['z']], float); es = by[(t, geo.FACE[id])]; e = min(es, key=lambda q: np.hypot(*(q['pts'][:, :2] - p).T).min()); q = e['pts'][:, :2]; u = q[-1] - q[0]; u /= np.linalg.norm(u); n = np.array([-u[1], u[0]]); sd = np.sign((p - q[0]) @ n) or 1.; off = e['half'] + e['walk']; dist = abs((p - q[0]) @ n); want = dist - off
        d = float(np.clip(d, max(6, want + 1), max(d, 6))) if want < d else d; setback = max(0, want - d / 2) if want > d / 2 else 0; setback = min(setback, 22); a = np.arctan2(*(-sd * n)[::-1]); done = False
        for shrink in (0, 3, 6, 9, 12):
            for sh in sorted(np.arange(-26, 26.1, 1), key=abs):
                D = max(10, d - shrink); W = max(8, w - shrink * .6); c = q[0] + u * ((p - q[0]) @ u + sh) + n * sd * (off + setback + D / 2)
                if not L.blocked(c, a, W, D): done = True; break
            if done: break
        if not done: log('no room for ' + id); continue
        y, k = surf(e, c); L.put(id, c, a, W, D, y + .12, e, location=id, town=t, district=geo.district(t, *c), zone=dict(bank='commercial', store='commercial', house='residential', camp='site', church='civic', police='civic', hospital='civic', courthouse='civic', train_station='civic', armory='civic').get(l['type'], 'commercial') if id != 'dallas_mansion' else 'mansion', kind=l['type'], floors=fl, corner=False)
    for id, l in geo.LOC.items():                                         # 2. places in the country
        if l['type'] == 'town' or network.in_town(id) or id in geo.NO_LOT: continue
        w, d, fl = network.size(id); a = net.place[id]['a']; c = np.array([l['x'], l['z']], float); dd, e, k = net.nearest((net.place[id]['x'], net.place[id]['z'])); road = float(e['pts'][k, 2]); ys = num.sample(H, c[0] + np.linspace(-.4, .4, 7)[:, None] * w, c[1] + np.linspace(-.4, .4, 7)[None] * d, geo.HALF); y = float(np.clip(np.median(ys), road - 1.6, road + 2.4))
        if l['type'] in ('quarry', 'docks', 'lake', 'cave', 'camp'): y = float(np.median(ys))
        c, fell = settle(L, c, a, w, d)
        if fell: log('%s overlaps something' % id)
        L.put(id, c, a, w, d, y, e, location=id, town='country', district=geo.region(*c), zone='farm' if l['type'] in ('house', 'ranch') else 'site', kind=l['type'], floors=fl, corner=False)
    fill(L, net); roadside(L, net, log); marks(L); log('%d lots' % len(L.lots)); return L

def settle(L, c, a, w, d):
    for r in (0, 3, 6, 10, 15, 21, 28):
        for t in np.arange(0, 6.28, .785 if r else 7):
            q = c + r * np.array([np.cos(t), np.sin(t)])
            if not L.blocked(q, a, w, d): return q, False
    return c, True

def fill(L, net):
    cnt = {}
    for e in sorted([e for e in net.edges if e['kind'] == 'street'], key=lambda e: (not e.get('main'), e['town'], e['name'], e['pts'][0, 0], e['pts'][0, 1])):
        q = e['pts'][:, :2]; T = num.arclen(q)[-1]; u = q[-1] - q[0]; u /= np.linalg.norm(u); n = np.array([-u[1], u[0]]); off = e['half'] + e['walk']; t = e['town']
        for sd in (1., -1.):
            a = np.arctan2(*(-sd * n)[::-1]); s = 2.; rng = np.random.default_rng(int(abs(q[0, 0]) * 7 + abs(q[0, 1]) * 13 + sd * 5 + T * 3))
            while s < T - 6:
                mid = q[0] + u * (s + 6) + n * sd * (off + 12); ds = geo.district(t, *mid)
                if t == 'joplin' and not (e.get('main') or e['name'] in ('Main Cross', 'Fourth Street')): ds = 'joplin_side'
                (w0, w1), (d0, d1), gap, (f0, f1), zone, kinds = PLAN[ds]; w = round(float(rng.uniform(w0, w1)), 1); d = round(float(rng.uniform(d0, d1)), 1); back = 0. if ds in PARTY or ds in ('railyards', 'market', 'kilgore', 'boise_city') else float(rng.uniform(3, 6)); ok = False
                for ww in (w, w * .8, w0 * .85):
                    for dd in (d, d * .8, d0 * .85, d0 * .65):
                        c = q[0] + u * (s + ww / 2) + n * sd * (off + back + dd / 2)
                        if s + ww <= T + 1 and not L.blocked(c, a, ww, dd): ok = True; break
                    if ok: break
                if not ok: s += 1.5; continue
                if rng.random() < dict(west_dallas=.12, gibsland=.25, boise_city=.2, stringtown=.4, grapevine=.2, railyards=.12).get(ds, .035): s += ww + gap; continue      # an empty lot, on purpose
                y, _ = surf(e, c); key = '%s_%s' % (t, e['name'].lower().replace(' ', '_')); cnt[key] = cnt.get(key, 0) + 1; ks = kinds.split(); z = zone
                kind = ks[int(rng.integers(len(ks)))]; z = 'residential' if any(h in kind for h in ('house', 'cottage')) and zone == 'commercial' and 'pack' not in kind else z
                L.put('%s_%03d' % (key, cnt[key]), c, a, ww, dd, y + (.12 if e['walk'] else .2), e, town=t, district=geo.district(t, *c), zone=z, kind=kind, floors=int(rng.integers(f0, f1 + 1)), corner=False); s += ww + gap + (float(rng.uniform(0, 3)) if gap else 0)

def roadside(L, net, log):
    """Something worth a look every couple of hundred metres."""
    big = [np.array([l['x'], l['z']]) for l in L.lots]; n = 0
    for e in net.edges:
        if e.get('town'): continue
        q = e['pts']; s = num.arclen(q); nn = num.normals(q); rng = np.random.default_rng(int(abs(q[0, 0]) * 3 + abs(q[-1, 1]) * 17)); at = rng.uniform(50, 120)
        while at < s[-1] - 30:
            k = int(np.searchsorted(s, at)); x, z = q[k, :2]; ks = RURAL[geo.region(x, z)].split(); kind = ks[int(rng.integers(len(ks)))]; w, d, f = RSIZE.get(kind, (22, 20, 1)); sd = rng.choice([-1., 1.]); at += rng.uniform(90, 170)
            if max(abs(x), abs(z)) > geo.PLAY - 20: continue
            for side in (sd, -sd):
                v = nn[k] * side; c = q[k, :2] + v * (e['half'] + d / 2 + (5.5 if min(w, d) < 11 else rng.uniform(9, 26))); a = np.arctan2(-v[1], -v[0])
                if min(np.hypot(*(b - c)) for b in big) < (45 if min(w, d) < 11 else 85) or L.blocked(c, a, w, d, 3): continue
                g = num.sample(L.H, c[0] + np.array([-.5, .5, .5, -.5, 0]) * w, c[1] + np.array([-.5, -.5, .5, .5, 0]) * d, geo.HALF)
                if np.ptp(g) > .24 * max(w, d) + .5: continue
                n += 1; L.put('country_%s_%03d' % (kind, n), c, a, w, d, float(np.median(g)), e, town='country', district=geo.region(x, z), zone='farm' if 'farm' in kind or 'barn' in kind else 'site', kind=kind, floors=f, corner=False); big.append(c); break
    log('%d roadside sites' % n)

def marks(L):
    """Party walls and corners. Left and right as seen from the street."""
    N = L.lots; C = np.array([[l['x'], l['z']] for l in N])
    for i, l in enumerate(N):
        f = np.array([np.cos(l['a']), np.sin(l['a'])]); r = np.array([f[1], -f[0]])                          # facing the front from the street, this is to the right
        for key, v in (('partyR', r), ('partyL', -r)):
            p = np.array([l['x'], l['z']]) + v * (l['w'] / 2 + .6) + f * (l['d'] / 2 - 4); near = np.nonzero(np.hypot(*(C - p).T) < 60)[0]; l[key] = any(j != i and inside(N[j], p) for j in near) and l['zone'] in ('commercial', 'warehouse', 'civic')
            q = np.array([l['x'], l['z']]) + v * (l['w'] / 2 + 3); D = np.hypot(*(L.P - q).T) - L.R; l['corner'] = bool(l['corner'] or (l['town'] != 'country' and D.min() < 3 and l['edge'] is not None and np.hypot(*(l['edge']['pts'][:, :2] - q).T).min() > l['edge']['half'] + l['edge']['walk'] + 4))
def inside(l, p):
    f = np.array([np.cos(l['a']), np.sin(l['a'])]); v = p - np.array([l['x'], l['z']]); return abs(v @ f) <= l['d'] / 2 and abs(v @ np.array([-f[1], f[0]])) <= l['w'] / 2

def pads(H, L, log):
    """Level the ground of every lot, with a sloped apron round it."""
    n = geo.N; best = np.full((n, n), 1e9, np.float32); tgt = np.zeros((n, n), np.float32); apron = np.zeros((n, n), np.float32); idx = np.zeros((n, n), np.int16)
    for q, l in enumerate(L.lots):
        ap = 3.5 if l['town'] != 'country' else (4 if l['w'] < 40 else 14); hole = l['kind'] in ('quarry', 'cave', 'lake', 'camp', 'docks') and l['town'] == 'country'; r = np.hypot(l['w'], l['d']) / 2 + ap + 1; i0, i1 = max(0, int(l['z'] - r + geo.HALF)), min(n, int(l['z'] + r + geo.HALF) + 2); j0, j1 = max(0, int(l['x'] - r + geo.HALF)), min(n, int(l['x'] + r + geo.HALF) + 2)
        z, x = np.mgrid[i0:i1, j0:j1].astype(np.float32) - geo.HALF; f = np.cos(l['a']), np.sin(l['a']); u = np.abs((x - l['x']) * f[0] + (z - l['z']) * f[1]) - l['d'] / 2; v = np.abs(-(x - l['x']) * f[1] + (z - l['z']) * f[0]) - l['w'] / 2; d = np.hypot(np.maximum(u, 0), np.maximum(v, 0)); m = d < best[i0:i1, j0:j1]; m &= d < ap
        best[i0:i1, j0:j1][m] = d[m]; tgt[i0:i1, j0:j1][m] = l['y'] - .03; apron[i0:i1, j0:j1][m] = ap; idx[i0:i1, j0:j1][m] = q + 1
        if hole: g = H[i0:i1, j0:j1]; tgt[i0:i1, j0:j1][m] = .45 * l['y'] + .55 * g[m]
    k = np.nonzero(best < 1e8); t = ss(apron[k], .6, best[k]); H[k] = H[k] + (tgt[k] - H[k]) * t; return best, idx

def level(H, net, rail, L, log):
    """Cutting the streets into the land bends the levelled ground of the lots again: a side street that climbs lifts the soil inside the corner
    house, a ditch takes the ground from under a doorstep. Last word for the lots: inside, their own height (a slope is allowed towards their edge);
    under the walls of town buildings no soil higher than the floor, also not in the neighbour's or below the pavement. Carriageways and tracks stay."""
    A, B, W = [], [], []
    for e in net.edges: A.append(e['pts'][:-1, :2]); B.append(e['pts'][1:, :2]); W.append(np.full(len(e['pts']) - 1, e['half'] + .25))
    for r in rail.values(): A.append(r['pts'][:-1, :2]); B.append(r['pts'][1:, :2]); W.append(np.full(len(r['pts']) - 1, 2.6))
    A, B, W = np.vstack(A), np.vstack(B), np.concatenate(W); mid = cKDTree((A + B) / 2); low = []; far = []
    def free(x, z, c, r):
        k = mid.query_ball_point(c, r + 14); out = np.ones(len(x), bool)
        for i in k: v = B[i] - A[i]; t = np.clip(((x - A[i, 0]) * v[0] + (z - A[i, 1]) * v[1]) / max(1e-6, v @ v), 0, 1); out &= np.hypot(x - A[i, 0] - v[0] * t, z - A[i, 1] - v[1] * t) > W[i]
        return out
    for l in L.lots:
        if l['kind'] in ('cave', 'lake'): continue
        rough = l['kind'] in ('quarry', 'camp', 'docks') and l['town'] == 'country'      # keeps its hollows and its shore, but no soil above the floors
        edge = 1. if l['town'] != 'country' else min(10., min(l['w'], l['d']) * .12)      # a wider bank where the houses stand far from the edge
        r = np.hypot(l['w'], l['d']) / 2 + 3; i0, i1 = max(0, int(l['z'] - r + geo.HALF)), min(geo.N, int(l['z'] + r + geo.HALF) + 2); j0, j1 = max(0, int(l['x'] - r + geo.HALF)), min(geo.N, int(l['x'] + r + geo.HALF) + 2)
        z, x = np.mgrid[i0:i1, j0:j1].astype(float) - geo.HALF; f = np.cos(l['a']), np.sin(l['a']); out = np.maximum(np.abs((x - l['x']) * f[0] + (z - l['z']) * f[1]) - l['d'] / 2, np.abs(-(x - l['x']) * f[1] + (z - l['z']) * f[0]) - l['w'] / 2)
        ring = bool(l.get('location')) or l['town'] != 'country' and (l['zone'] in ('commercial', 'warehouse', 'civic')); m = np.nonzero(out < (1.43 if ring else 0)); ok = free(x[m], z[m], (l['x'], l['z']), r); q = m[0][ok] + i0, m[1][ok] + j0; o = out[m][ok]; y = l['y'] - .03; own = o < 0; k = q[0][own], q[1][own]
        g = np.clip(H[k], y - (3. if rough else 0.) - .6 * np.clip(edge + o[own], 0, edge), y).astype(H.dtype); by = float(np.abs(g - H[k]).max(initial=0)); far += [(round(by, 1), l['id'])] if by > 1.5 else []; H[k] = g; low.append((q[0], q[1], y))
    for i, j, y in low: H[i, j] = np.minimum(H[i, j], np.float32(y))
    log('lots levelled again, most: %s' % sorted(far, reverse=True)[:12])
