"""What does a walker find on the main streets of each town? Counted in the data, for every 100 m.
    python3 tools/worldgen/streets.py [--weak] [--all TOWN] [--json FILE] [--parts]        (standard library only; 15 seconds, with --parts two minutes)
--weak: the weakest stretches, ten of Dallas and three of each other town, with what is wrong there; --all TOWN: every stretch; --parts: instances round the bank of Dallas, against docs/unreal/performance.md.
A stretch is about 100 m of a street, both sides, the houses to it that turn a face to it. Things at a corner count for both streets. Main streets are those marked `main` in network.json; where they are
shorter than 400 m the streets with a pavement are counted too. Points, 0 to 100: how much of a full street (FULL, about the best third of all) each kind of thing reaches, less what is empty, blank or repeated."""
import collections, json, math, os, sys
ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')); DATA = os.path.join(ROOT, 'unreal', 'BonnieClyde', 'Content', 'Data')
sys.dont_write_bytecode = True; sys.path.append(os.path.join(ROOT, 'unreal', 'BonnieClyde', 'Content', 'Python', 'bc'))
import world_buildings_compile as compile_, world_buildings_lots as lots_, world_buildings_town as town_
load = lambda n: json.load(open(os.path.join(DATA, n + '.json'), encoding='utf-8'))
KEYS = ['enter', 'signs', 'jokes', 'goods', 'jobs', 'people', 'cars', 'lamps', 'things', 'rob', 'missions']
NAMES = dict(enter='houses to enter', signs='signs', jokes='notes and jokes', goods='goods in windows', jobs='people at work', people='people standing', cars='parked cars', lamps='lamps', things='things on the walk', rob='to rob', missions='missions begin', gap='% of the front empty', blank='longest blank wall, m', twins='same houses side by side')
FULL = dict(enter=6, signs=20, jokes=2, goods=20, jobs=8, people=10, cars=5, lamps=6, things=20, rob=8, missions=1)
WEIGHT = dict(enter=2, signs=1, jokes=1, goods=1.5, jobs=1.5, people=1, cars=.5, lamps=.5, things=1.5, rob=1, missions=.5)
JOKES = {'handbill', 'mark', 'note', 'find', 'running', 'react', 'rhyme', 'privy'}; ROB = {'register', 'safe', 'loot'}; IDLE = {'customer', 'home', 'camp', 'idle', 'stock'}
STREET = {'news_stand', 'phone_booth', 'market_stall', 'market_stall_b', 'fuel_pump_visible'}
FURNITURE = {'street_lamp', 'telegraph_pole', 'street_drain', 'picket_fence', 'iron_fence', 'hedge', 'fence_rail', 'dust_drift_wall'}


def line(pts):
    out = [0.0]
    for a, b in zip(pts, pts[1:]): out.append(out[-1] + math.hypot(b[0] - a[0], b[1] - a[1]))
    return out


def at(pts, long, s):
    for i in range(len(pts) - 1):
        if s <= long[i + 1] or i == len(pts) - 2:
            n = long[i + 1] - long[i] or 1; t = (s - long[i]) / n; a, b = pts[i], pts[i + 1]
            return a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, (b[0] - a[0]) / n, (b[1] - a[1]) / n


def near(pts, long, x, y):
    best = (1e9, 0)
    for i, (a, b) in enumerate(zip(pts, pts[1:])):
        dx, dy = b[0] - a[0], b[1] - a[1]; t = min(1, max(0, ((x - a[0]) * dx + (y - a[1]) * dy) / (dx * dx + dy * dy or 1))); best = min(best, (math.hypot(x - a[0] - dx * t, y - a[1] - dy * t), long[i] + t * (long[i + 1] - long[i])))
    return best


def chains(edges):
    by = collections.defaultdict(list); out = []
    for e in edges: by[e['town'], e['name']].append(e)
    for (town, name), left in by.items():
        while left:
            e = left.pop(0); pts = list(e['pts']); ends = [e['a'], e['b']]; go = True
            while go:
                go = False
                for q in left:
                    if q['a'] == ends[1]: pts += q['pts'][1:]; ends[1] = q['b']
                    elif q['b'] == ends[1]: pts += q['pts'][::-1][1:]; ends[1] = q['a']
                    elif q['b'] == ends[0]: pts = q['pts'][:-1] + pts; ends[0] = q['a']
                    elif q['a'] == ends[0]: pts = q['pts'][::-1][:-1] + pts; ends[0] = q['b']
                    else: continue
                    left.remove(q); go = True; break
            out.append(dict(town=town, name=name, half=e['half'] / 100, walk=e.get('walk', 0) / 100, main=bool(e.get('main')), pts=[(p[0] / 100, p[1] / 100, p[2] / 100) for p in pts]))
    return out


def measure():
    data = compile_.world(); street, _ = town_.dress(data); net = [e for e in load('World/network')['edges'] if e.get('town') and (e.get('main') or e.get('walk')) and e['kind'] != 'alley']
    done = {b['id']: b for b in load('buildings')}; placed = load('brand_placements'); spots = load('World/street_spots')['spots']; places = {l['id']: l for l in load('locations')}
    work = collections.Counter(r.get('work') for r in load('residents')); begin = collections.Counter((m.get('giver') or {}).get('location') for m in load('missions'))
    cells = collections.defaultdict(list)
    for b in data['buildings']: cells[int(b.x // 30), int(b.y // 30)].append(b)
    rows = chains(net); length = collections.Counter()
    for c in rows: c['long'] = line(c['pts']); length[c['town']] += c['long'][-1] if c['main'] else 0
    all_roads = [(e['id'], [(p[0] / 100, p[1] / 100) for p in e['pts']], e['half'] / 100 + e.get('walk', 0) / 100, e.get('name')) for e in load('World/network')['edges'] if e.get('town')]
    grid = collections.defaultdict(list)
    def item(x, y, *what): grid[int(x // 40), int(y // 40)].append((x, y) + what)
    for r in placed['places'] + placed['changing']:
        if r['l'] != 'inside' and r['k'] != 'tank': item(r['x'] / 100, r['y'] / 100, 'jokes' if r['k'] in JOKES else 'goods' if r['l'] == 'small' and r['k'] in ('goods', 'window_card', 'crate') else 'signs')
    for s in spots: item(s[2] / 100, s[3] / 100, 'people')
    for p in street + data['props']:
        n = p['n']
        if n == 'street_lamp': item(p['x'], p['y'], 'lamps')
        elif not n.startswith('mark_') and n not in town_.FLAT and n not in FURNITURE and n not in town_.FLOWERS and not n.startswith(('weed', 'grass', 'fern', 'ivy', 'bramble', 'shrub', 'tumble', 'litter', 'yucca', 'oxeye', 'palmetto')): item(p['x'], p['y'], 'things', n)
    big = collections.defaultdict(list)      # what fills a front without being a house: fences, hedges, stalls, wagons, tents
    for p in street + data['props']:
        w, d, _ = town_.SMALL.get(p['n']) or town_.SIZES.get(p['n']) or compile_.YARD.get(p['n']) or (0, 0, 0)
        if max(w, d) >= 1.5 and p['n'] not in town_.FLAT: big[int(p['x'] // 30), int(p['y'] // 30)].append((p['x'], p['y'], w / 2 + .8, d / 2 + .8, p['yaw']))
    def filled(x, y):
        for i in (-1, 0, 1):
            for j in (-1, 0, 1):
                for q in big.get((int(x // 30) + i, int(y // 30) + j), ()):
                    u, v = compile_.rot(x - q[0], y - q[1], -q[4])
                    if abs(u) < q[3] and abs(v) < q[2]: return True
    def read(x, y): return any(q[2] == 'signs' and abs(q[0] - x) + abs(q[1] - y) < 1.6 for i in (-1, 0, 1) for j in (-1, 0, 1) for q in grid.get((int(x // 40) + i, int(y // 40) + j), ()))
    out = []
    for c in rows:
        if not c['main'] and length[c['town']] >= 400: c['side'] = True
        parts = max(1, round(c['long'][-1] / 100)); back = c['half'] + c['walk']
        for k in range(parts):
            s0, s1 = c['long'][-1] * k / parts, c['long'][-1] * (k + 1) / parts; n = collections.Counter(); mid = at(c['pts'], c['long'], (s0 + s1) / 2); reach = back + (3 if c['walk'] else 12); seen = {}
            i0, j0 = int(mid[0] // 40), int(mid[1] // 40)
            for i in range(-3, 4):
                for j in range(-3, 4):
                    for q in grid.get((i0 + i, j0 + j), ()):
                        d, s = near(c['pts'], c['long'], q[0], q[1])
                        if d < reach and s0 <= s < s1: n[q[2]] += 1; n['rob'] += q[2] == 'things' and q[3] in STREET
            empty = total = 0; blank = worst = 0; gaps = []; bad = None; row = {1: [], -1: []}; where = None; hole = 0
            for side in (1, -1):
                blank = hole = 0
                for t in range(int(s0), int(s1)):
                    x, y, dx, dy = at(c['pts'], c['long'], t + .5); nx, ny = -dy * side, dx * side; hit = None
                    px, py = x + nx * (back + 1), y + ny * (back + 1)
                    if any(name != c['name'] and near(p, line(p), px, py)[0] < h for _, p, h, name in all_roads if abs(p[0][0] - px) < 400 and abs(p[0][1] - py) < 400): blank = hole = 0; continue
                    for far in range(0, 13 if c['walk'] else 22):
                        px, py = x + nx * (back + .3 + far), y + ny * (back + .3 + far)
                        for i in (-1, 0, 1):
                            for j in (-1, 0, 1):
                                for b in cells.get((int(px // 30) + i, int(py // 30) + j), ()):
                                    u, v = compile_.rot(px - b.x, py - b.y, -b.yaw)
                                    if abs(u) <= b.plan.d / 2 + .05 and abs(v) <= b.plan.w / 2 + .05: hit = (b, u, v); break
                                if hit: break
                            if hit: break
                        if hit: break
                    total += 1
                    if not hit:
                        blank = 0
                        if any(filled(x + nx * (back + o), y + ny * (back + o)) for o in range(-1, 12)): hole = 0; continue
                        empty += 1; hole += 1
                        if hole == 8: gaps.append((round(px), round(py)))
                        continue
                    hole = 0; b, u, v = hit; seen[b.id] = b
                    if not row[side] or row[side][-1] is not b: row[side].append(b)
                    f = compile_.rot(-nx, -ny, -b.yaw); face = ('f' if f[0] > 0 else 'b') if abs(f[0]) > abs(f[1]) else ('r' if f[1] > 0 else 'l'); place = v if face in 'fb' else u
                    holes = [(q['y'] if face in 'fb' else q['x'], q['w']) for q in b.plan.windows if q['side'] == face and q['level'] == 0 and not (b.spec.get('boarded'))] + [(q['y'] if face in 'fb' else q['x'], q['w']) for q in b.plan.doors if 'out' in (q['a'], q['b']) and q['side'] == face]
                    if any(abs(place - q) < w / 2 + 1 for q, w in holes) or read(px, py): blank = 0
                    else:
                        blank += 1
                        if blank > worst: worst, where = blank, b.id
                alike = lambda a, b: (a.spec.get('use'), a.plan.w, round(a.plan.top)) == (b.spec.get('use'), b.plan.w, round(b.plan.top)) and a.spec.get('use') not in ('shed', 'privy') or a.spec.get('name') == b.spec.get('name') != 'House' and a.spec.get('use') != 'home'
                n['twins'] += sum(alike(a, b) for a, b in zip(row[side], row[side][1:]))
            for i, b in seen.items():
                e = done.get(i, {}); marks = e.get('marks', ()); live = b.enter and not b.spec.get('boarded')
                if b.spec.get('use') in ('shed', 'privy'): continue
                n['enter'] += bool(live); n['jobs'] += work.get(b.loc, 0) if b.loc else 0; n['missions'] += begin.get(b.loc, 0) if b.loc else 0
                if live: n['jobs'] += sum(q['t'] in ('work', 'guard') and q.get('role') not in IDLE or q['t'] == 'stand' and q.get('role') not in IDLE for q in marks); n['rob'] += sum(q['t'] in ROB for q in marks)
            # As in BuildParking of BCLaneGraph.cpp: two lanes, a car every 26 m in a city and 52 elsewhere, 62 in 100 of them there.
            size = (s1 - s0) / 100; n['cars'] = 2 * 100 * size / (26 if c['town'] in ('dallas',) else 52) * .62 if c['walk'] and c['half'] >= 3.9 else 0
            r = dict(town=c['town'], street=c['name'], no=k + 1, of=parts, side=bool(c.get('side')), m=round(s1 - s0), x=round(mid[0], 1), y=round(mid[1], 1), **{q: round(n[q] / size, 1) for q in KEYS}, gap=round(100 * empty / max(1, total)), blank=worst, blank_at=where, twins=n['twins'], gaps=gaps, houses=[b.id for s in (1, -1) for b in row[s]])
            r['points'] = max(0, round(100 * sum(WEIGHT[q] * min(1, r[q] / FULL[q]) for q in KEYS) / sum(WEIGHT.values()) - r['gap'] * .25 - max(0, worst - 8) * .7 - r['twins'] * 2)); out.append(r)
    return out, data, street


def table(rows):
    by = collections.defaultdict(list)
    for r in rows: r['side'] or by[r['town']].append(r)
    out = ['| Town | m | ' + ' | '.join(NAMES[k] for k in KEYS + ['gap', 'blank', 'twins']) + ' | points | weakest |', '|' + '---|' * (len(KEYS) + 7)]
    for t, v in sorted(by.items(), key=lambda q: -sum(r['points'] * r['m'] for r in q[1]) / sum(r['m'] for r in q[1])):
        L = sum(r['m'] for r in v); mean = lambda k: sum(r[k] * r['m'] for r in v) / L
        out.append('| %s | %d | ' % (t.replace('_', ' ').title(), L) + ' | '.join('%.1f' % mean(k) if mean(k) < 10 else '%.0f' % mean(k) for k in KEYS) + ' | %.0f | %d | %.1f | **%.0f** | %d |' % (mean('gap'), max(r['blank'] for r in v), mean('twins'), mean('points'), min(r['points'] for r in v)))
    return '\n'.join(out)


def weak(rows):
    out = []
    for t in sorted({r['town'] for r in rows}): out += sorted((r for r in rows if r['town'] == t and not r['side']), key=lambda r: r['points'])[:10 if t == 'dallas' else 3]
    return out


def parts(data, street, at_=(-639.5, 188.0)):
    import world_buildings_pieces as pieces
    cat = pieces.Catalog(os.environ.get('BC_SOURCEART') or os.path.join(ROOT, 'unreal/BonnieClyde/SourceArt')); cat.replaced = load('brand_placements').get('replaced', {}); n = collections.Counter(); cells = collections.defaultdict(list)
    far = lambda x, y: math.hypot(x - at_[0], y - at_[1])
    for b in data['buildings']:
        if far(b.x, b.y) < 800:
            rows, _ = pieces.assemble(b, cat)
            for lim in (100, 200, 400, 600, 800): n[lim] += len(rows) if far(b.x, b.y) < lim else 0
            n['inside'] += sum(r['layer'] == 'interior' for r in rows)
    for p in data['props'] + street:
        if far(p['x'], p['y']) < 800: cells[int(p['x'] // 64), int(p['y'] // 64)].append(p)
    for k, v in cells.items():
        for lim in (100, 200, 400, 600, 800):
            w = [p for p in v if far(p['x'], p['y']) < lim]
            if w: n[lim] += len(pieces.outdoors(w, [], cat, k))
    return dict(n)


if __name__ == '__main__':
    a = sys.argv[1:]; rows, data, street = measure(); print(table(rows)); show = weak(rows) if '--weak' in a else [r for r in rows if '--all' in a and r['town'] == a[a.index('--all') + 1]]
    for r in show: print('%-12s %-18s %2d/%-2d (%d, %d) %3d m %3d points%s: %s' % (r['town'], r['street'], r['no'], r['of'], r['x'], r['y'], r['m'], r['points'], ' side' if r['side'] else '', ', '.join('%s %g' % (k, r[k]) for k in KEYS + ['gap', 'blank', 'twins'])), r['blank_at'] if r['blank'] > 12 else '', r['gaps'] or '')
    if '--json' in a: json.dump(rows, open(a[a.index('--json') + 1], 'w'))
    if '--parts' in a: print('Instances round the bank of Dallas:', parts(data, street))
