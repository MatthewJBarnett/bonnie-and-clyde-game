"""Drives every road between the towns once in the data, at 80 km/h: how long is there nothing worth looking at?
    python3 tools/worldgen/drive.py [--strong] [--list ROAD] [--json FILE]        (standard library only; a second)
--strong counts only what one remembers: no painted boards, no plain crossings of roads, and none of the kinds in COMMON, of which there are many alike.
Reads what the map is made from, as bc/world_buildings*.py works it out. Worth looking at is what one notices from a moving car: a house or a site near the road, a painted board,
a bridge, a crossing of roads or rails, a river or a lake beside it, a named thing of SITES. Not counted: trees, fields, fences, poles, mailboxes, and what only happens in play
(traffic, encounters). Roads are joined by name; each part in a town counts as one sight without a break. Time: from one sight to the next, the ends of the road included."""
import collections, json, math, os, sys
ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')); DATA = os.path.join(ROOT, 'unreal', 'BonnieClyde', 'Content', 'Data')
sys.path.append(os.path.join(ROOT, 'unreal', 'BonnieClyde', 'Content', 'Python', 'bc'))
import world_buildings_lots as lots_
load = lambda n: json.load(open(os.path.join(DATA, n + '.json'), encoding='utf-8'))
SPEED, GOAL, PLAY = 80 / 3.6, 25.0, 2200
# How far from the middle of the road (m) each kind is still noticed. The rest: 70 for lots with a house, 45 for things in a field.
FAR = dict(oil_derrick=130, windmill=90, grain=200, radio=250, prison=200, oilfield=200, mill=150, mine=150, quarry=90, airfield=150, racetrack=150, billboard=45, relief_board=20, mine_shaft=35, springhouse=35, family_cemetery=40, cemetery=50, dead_orchard=50, stranded_truck=30, picnic_ground=40, lookout=40, sawpit=40, still=15, cave=25, dugout=40)


COMMON = set('billboard windmill barn farmhouse sharecropper_cabin cabin picnic_ground roadside_stand relief_board family_cemetery cotton_shed'.split())
STRONG = '--strong' in sys.argv


def chains(edges):
    """The edges of one road joined end to end: [(name, kind, [points], [is town])]."""
    by = collections.defaultdict(list)
    for e in edges: by[e['name']].append(e)
    out = []
    for name, es in by.items():
        left = list(es)
        while left:
            e = left.pop(0); run = [(p, bool(e.get('town'))) for p in e['pts']]; ends = [e['a'], e['b']]; kind = e['kind']; go = True
            while go:
                go = False
                for q in left:
                    for end in (1, 0):
                        if ends[end] in (q['a'], q['b']):
                            pts = [(p, bool(q.get('town'))) for p in q['pts']]
                            if end: pts = pts if q['a'] == ends[1] else pts[::-1]; run += pts[1:]
                            else: pts = pts if q['b'] == ends[0] else pts[::-1]; run = pts[:-1] + run
                            ends[end] = q['b'] if q['a'] == ends[end] else q['a']; left.remove(q); go = True; break
                    if go: break
            out.append((name, kind, [r[0] for r in run], [r[1] for r in run]))
    return out


def sights():
    """[(x, y, reach, what)] in metres, Unreal axes."""
    out = []; plan = lots_.from_generator()
    for l in plan['lots']:
        k = l['kind']
        if STRONG and not l['loc'] and k in COMMON: continue
        reach = FAR.get(k, 45 if l['zone'] == 'site' and not l['loc'] else 70); out.append((l['x'], l['y'], reach + min(l['w'], l['d']) / 2, l['id'], bool(l['town'])))
    for r in load('brand_placements')['places']:
        if not STRONG and r['t'] == 'country' and r['k'] in ('billboard', 'field_sign'): out.append((r['x'] / 100, r['y'] / 100, 45, 'board %s' % r['a'].split(':')[-1], False))
    s = load('World/structures')
    for l in s['lakes']:
        for p in l['pts'][::3]: out.append((p[0] / 100, p[1] / 100, 45, l['name'], False))
    return out


def drive():
    net = load('World/network'); st = load('World/structures'); S = sights(); rows = []; cells = collections.defaultdict(list)
    for q in S: cells[int(q[0] // 100), int(q[1] // 100)].append(q)
    nodes = collections.defaultdict(set); where = {n['id']: n['pos'] for n in net['nodes']}
    for e in net['edges']: nodes[e['a']].add(e['name']); nodes[e['b']].add(e['name'])
    rivers = [(p[0] / 100, p[1] / 100, h / 100, r['id']) for r in net['rivers'] if not r.get('dry') for p, h in zip(r['pts'], r['half'])]; rc = collections.defaultdict(list)
    for r in rivers: rc[int(r[0] // 100), int(r[1] // 100)].append(r)
    bridges = [(q[0] / 100, q[1] / 100, b['id']) for b in st['bridges'] for q in (b['pts'][len(b['pts']) // 2],)]; cross = [(c['pos'][0] / 100, c['pos'][1] / 100, c['id']) for c in st['crossings']]
    for name, kind, pts, town in chains(net['edges']):
        if all(town): continue
        keep = [i for i, p in enumerate(pts) if max(abs(p[0]), abs(p[1])) < PLAY * 100]      # nobody gets beyond the edge of the map
        if len(keep) < 2: continue
        pts, town = pts[keep[0]:keep[-1] + 1], town[keep[0]:keep[-1] + 1]
        P = [(p[0] / 100, p[1] / 100) for p in pts]; at = [0.]
        for a, b in zip(P, P[1:]): at.append(at[-1] + math.dist(a, b))
        best = {}
        def see(key, i, d):
            if key not in best or d < best[key][1]: best[key] = (at[i], d)
        for i, (x, y) in enumerate(P):
            if town[i]: see('town %d' % (at[i] // 40), i, 0); continue
            c = int(x // 100), int(y // 100)
            for dx in range(-3, 4):
                for dy in range(-3, 4):
                    for q in cells.get((c[0] + dx, c[1] + dy), ()):
                        d = math.hypot(q[0] - x, q[1] - y)
                        if d < q[2] or q[4] and d < 60: see(q[3], i, d)
            for dx in (-1, 0, 1):
                for dy in (-1, 0, 1):
                    for r in rc.get((c[0] + dx, c[1] + dy), ()):
                        if math.hypot(r[0] - x, r[1] - y) < r[2] + 22: see('river %s %d' % (r[3], at[i] // 120), i, 0)
            for bx, by, b in bridges:
                if math.hypot(bx - x, by - y) < 14: see(b, i, 0)
            for bx, by, b in cross:
                if math.hypot(bx - x, by - y) < 12: see(b, i, 0)
        for n, names in nodes.items() if not STRONG else ():
            if name in names and len(names) > 1:
                x, y = where[n][0] / 100, where[n][1] / 100; i = min(range(len(P)), key=lambda k: math.hypot(P[k][0] - x, P[k][1] - y))
                if math.hypot(P[i][0] - x, P[i][1] - y) < 15: see('crossing of ' + ', '.join(sorted(names - {name})), i, 0)
        seen = sorted((v[0], k) for k, v in best.items()); stops = [0.] + [s for s, _ in seen] + [at[-1]]; gaps = sorted(((b - a) / SPEED, a, b) for a, b in zip(stops, stops[1:]))[::-1]
        point = lambda s: P[min(range(len(at)), key=lambda k: abs(at[k] - s))]
        rows.append(dict(road=name, kind=kind, metres=round(at[-1]), sights=len(seen), longest=round(gaps[0][0], 1), over=sum(g[0] > GOAL for g in gaps), gaps=[dict(s=round(g[0], 1), frm=[round(v) for v in (point(g[1])[1], -point(g[1])[0])], to=[round(v) for v in (point(g[2])[1], -point(g[2])[0])], a=round(g[1]), b=round(g[2])) for g in gaps[:4]], seen=[(round(s), k) for s, k in seen]))
    return sorted(rows, key=lambda r: -r['longest'])


if __name__ == '__main__':
    rows = drive(); a = sys.argv
    if '--json' in a: json.dump(rows, open(a[a.index('--json') + 1], 'w'))
    if '--list' in a:
        for r in rows:
            if a[a.index('--list') + 1].lower() in r['road'].lower(): print(r['road'], r['metres'], 'm'); [print('  %5d m  %s' % q) for q in r['seen']]
        sys.exit()
    print('| Road | Kind | m | Sights | Longest without, s | From (x, z) | To |\n|---|---|---|---|---|---|---|')
    for r in rows: g = r['gaps'][0]; print('| %s | %s | %d | %d | %.0f | %d, %d | %d, %d |' % (r['road'], r['kind'], r['metres'], r['sights'], r['longest'], *g['frm'], *g['to']))
    print('%d roads, %d stretches over %.0f s, longest %.0f s' % (len(rows), sum(r['over'] for r in rows), GOAL, rows[0]['longest']))
