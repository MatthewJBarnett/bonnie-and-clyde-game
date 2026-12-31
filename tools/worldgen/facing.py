"""Does everything with a front look the right way? Seats, beds, shelves, cupboards, counters and benches of all houses that can be entered, and the benches in the streets.
    python3 tools/worldgen/facing.py [--all] [--town grapevine] [--models] [--picture out.png] [--window x0,y0,x1,y1]        (standard library; the picture needs Pillow)
At yaw 0 a thing looks along +X of its house (to the street). The rules: nothing stands with its face to a wall; what belongs at a wall has its back there; a chair at a table looks at it; a bench outside has its
back to a house or looks at the street; whoever sits looks the way the seat does (marks in buildings.json, World/street_spots.json).
--models: which way the front of each seat model looks in its own file: the backrest has to be behind (front -Y in Blender, +Z in the GLB)."""
import collections, json, math, os, struct, sys
ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')); DATA = os.path.join(ROOT, 'unreal/BonnieClyde/Content/Data'); sys.dont_write_bytecode = True; sys.path.append(os.path.join(ROOT, 'unreal/BonnieClyde/Content/Python/bc'))
import world_buildings_compile as compile_, world_buildings_furnish as furnish_, world_buildings_pieces as pieces, world_buildings_town as town_
SEATS = {'armchair', 'sofa', 'chair_wood', 'chair_office', 'chair_kitchen', 'chair_ladder', 'rocking_chair', 'waiting_bench', 'bench_wood', 'pew', 'barber_chair', 'theatre_seats', 'garden_bench', 'porch_swing', 'toilet'}
AT_WALL = {'bookcase', 'cupboard', 'dresser', 'wardrobe', 'shelf_goods', 'shelf_dry', 'shelf_tools', 'shelf_drugs', 'shelf_bottles', 'shelf_shoes', 'shelf_storage', 'filing_cabinet', 'icebox', 'stove_kitchen', 'sink_kitchen', 'sink_bath', 'washstand', 'piano_upright', 'radio_cabinet', 'back_bar',
           'medicine_cabinet', 'mirror_wall', 'clock_wall', 'telephone_wall', 'key_rack', 'safe', 'safe_small', 'bed_double', 'bed_single', 'toilet', 'locker', 'fireplace', 'mirror_tall'}
TABLES = {'table_dining', 'table_square', 'table_round', 'table_poker', 'desk_plain', 'desk_banker', 'table_kitchen', 'writing_stand'}
turned = lambda a, b: abs((a - b + 180) % 360 - 180)


def front_of_model(path):
    """Mean place of the upper third of a model along its depth: under 0 the backrest is behind."""
    b = open(path, 'rb').read(); n = struct.unpack('<I', b[12:16])[0]; j = json.loads(b[20:20 + n]); o = 28 + n; P = []
    for m in j['meshes']:
        if m.get('name', '').startswith(('UCX', 'UBX')): continue
        for r in m['primitives']:
            a = j['accessors'][r['attributes']['POSITION']]
            if a['componentType'] != 5126: continue
            v = j['bufferViews'][a['bufferView']]; s = o + v.get('byteOffset', 0) + a.get('byteOffset', 0); st = v.get('byteStride') or 12; P += [struct.unpack_from('<3f', b, s + k * st) for k in range(0, a['count'], max(1, a['count'] // 4000))]
    lo, hi = min(p[1] for p in P), max(p[1] for p in P); z0, z1 = min(p[2] for p in P), max(p[2] for p in P); top = [p[2] for p in P if p[1] > lo + .65 * (hi - lo)]
    return (sum(top) / len(top) - (z0 + z1) / 2) / max(.01, (z1 - z0) / 2)


def inside(b):
    out = []
    for r in b.plan.rooms:
        for i in r.items:
            n = i['n']; size = furnish_.ITEMS.get(n)
            if not size or n not in SEATS | AT_WALL: continue
            a = math.radians(i['r']); fx, fy = math.cos(a), math.sin(a); half = size[1] / 2; gap = {}
            for name, s in (('front', 1), ('back', -1)):
                x, y = i['x'] + fx * half * s, i['y'] + fy * half * s; d = [((r.x1 if fx * s > 0 else r.x0) - x) / (fx * s)] if abs(fx) > .5 else []; d += [((r.y1 if fy * s > 0 else r.y0) - y) / (fy * s)] if abs(fy) > .5 else []; gap[name] = min(d)
            wrong = None
            if n in SEATS and gap['front'] < .28: wrong = 'its face is %.2f m from the wall' % gap['front']
            elif n in AT_WALL and gap['back'] > .5 and gap['front'] < .3: wrong = 'front to the wall, back into the room'
            if n in ('chair_wood', 'chair_kitchen', 'chair_office', 'chair_ladder') and not wrong:
                near = [(math.hypot(t['x'] - i['x'], t['y'] - i['y']), t) for t in r.items if t['n'] in TABLES and math.hypot(t['x'] - i['x'], t['y'] - i['y']) < max(furnish_.ITEMS[t['n']][:2]) / 2 + 1.0]
                if any(d < 1.1 for d, _ in near) and all(turned(math.degrees(math.atan2(t['y'] - i['y'], t['x'] - i['x'])), i['r']) > 80 for _, t in near): wrong = 'looks away from its table'
            out.append((b, r, i, wrong))
    for m in b.markers:
        if m['t'] != 'seat': continue
        base = min((i for r in b.plan.rooms if r.id == m.get('room') for i in r.items if i['n'] in SEATS), key=lambda i: math.hypot(i['x'] - m['x'], i['y'] - m['y']), default=None)
        if base and math.hypot(base['x'] - m['x'], base['y'] - m['y']) < .15 and turned(base['r'], m['r']) > 45: out.append((b, None, dict(n='seat mark', x=m['x'], y=m['y'], r=m['r']), 'looks another way than the seat'))
    return out


def outside(data, street):
    cells = collections.defaultdict(list); out = []; edges = town_.edges()
    for b in data['buildings']: cells[int(b.x // 40), int(b.y // 40)].append(b)
    for p in street + data['props']:
        if p['n'] not in ('bench_wood', 'garden_bench', 'waiting_bench', 'chair_ladder', 'chair_kitchen', 'rocking_chair', 'porch_swing'): continue
        a = math.radians(p['yaw']); wall = {}
        for name, s in (('front', 1), ('back', -1)):
            wall[name] = 9.
            for k in range(1, 18):
                x, y = p['x'] + math.cos(a) * s * k * .1, p['y'] + math.sin(a) * s * k * .1
                if any(compile_.inside(q.quad(porch=False), x, y) for i in (-1, 0, 1) for j in (-1, 0, 1) for q in cells.get((int(x // 40) + i, int(y // 40) + j), ())): wall[name] = k * .1; break
        way = min(((math.hypot(p['x'] - q[0], p['y'] - q[1]), q) for e in edges if e['town'] == p.get('town') and min(math.hypot(p['x'] - e['pts'][k][0], p['y'] - e['pts'][k][1]) for k in (0, len(e['pts']) // 2, -1)) < 150 for q in town_.walk(e['pts'], 2., 0.)), key=lambda q: q[0], default=None)
        wrong = None
        if wall['front'] < 1.1 and wall['back'] > wall['front']: wrong = 'face to a house, %.1f m' % wall['front']
        elif p['n'] == 'bench_wood' and wall['back'] > 1.2 and way and way[0] < 14 and turned(math.degrees(math.atan2(way[1][1] - p['y'], way[1][0] - p['x'])), p['yaw']) > 100: wrong = 'back to the street'
        out.append((p, wrong))
    spots = json.load(open(os.path.join(DATA, 'World/street_spots.json')))['spots']; seats = [p for p, _ in out]; near = collections.defaultdict(list)
    for p in seats: near[int(p['x'] // 4), int(p['y'] // 4)].append(p)
    for s in spots:
        if s[1] != 'sit': continue
        x, y = s[2] / 100, s[3] / 100; q = [p for i in (-1, 0, 1) for j in (-1, 0, 1) for p in near.get((int(x // 4) + i, int(y // 4) + j), ()) if math.hypot(p['x'] - x, p['y'] - y) < .8]
        if not q or min(turned(p['yaw'], s[5]) for p in q) > 30: out.append((dict(n='sitter', x=x, y=y, yaw=s[5], town=s[0]), 'no seat that looks this way: python3 tools/street-spots.py'))
    return out


def picture(file, box, data, street, out):
    from PIL import Image, ImageDraw
    x0, y0, x1, y1 = box; k = min(1900 / (y1 - y0), 1500 / (x1 - x0)); I = Image.new('RGB', (int((y1 - y0) * k), int((x1 - x0) * k)), '#cfc5ae'); D = ImageDraw.Draw(I); at = lambda x, y: ((y - y0) * k, (x1 - x) * k)      # north is up
    for e in town_.edges():
        for a, b in zip(e['pts'], e['pts'][1:]):
            n = math.hypot(b[0] - a[0], b[1] - a[1]) or 1; h = e['half'] + e['walk']
            for w, c in ((h, '#a99f8c'), (e['half'], '#8d7f6c')): nx, ny = -(b[1] - a[1]) / n * w, (b[0] - a[0]) / n * w; D.polygon([at(a[0] + nx, a[1] + ny), at(b[0] + nx, b[1] + ny), at(b[0] - nx, b[1] - ny), at(a[0] - nx, a[1] - ny)], fill=c)
    def arrow(x, y, yaw, bad, seat):
        a = math.radians(yaw); L = .75; p, q = at(x - math.cos(a) * .25, y - math.sin(a) * .25), at(x + math.cos(a) * L, y + math.sin(a) * L); c = '#e01010' if bad else '#1c62b8' if seat else '#5d6b3a'
        D.line([p, q], fill=c, width=2); D.polygon([q, at(x + math.cos(a + .5) * L * .6, y + math.sin(a + .5) * L * .6), at(x + math.cos(a - .5) * L * .6, y + math.sin(a - .5) * L * .6)], fill=c)
    for b in data['buildings']:
        if x0 - 20 < b.x < x1 + 20 and y0 - 20 < b.y < y1 + 20:
            D.polygon([at(*p) for p in b.quad(porch=False)], fill='#f5efe0', outline='#3a3024')
            for r in b.plan.rooms:
                if r.level == 0: D.polygon([at(*b.world(x, y)) for x, y in ((r.x0, r.y0), (r.x1, r.y0), (r.x1, r.y1), (r.x0, r.y1))], outline='#b9ae98')
    for q in out:
        if len(q) == 4:
            b, r, i, bad = q
            if r is not None and r.level == 0 and x0 < b.x < x1 and y0 < b.y < y1: arrow(*b.world(i['x'], i['y']), b.yaw + i['r'], bad, i['n'] in SEATS)
        elif x0 < q[0]['x'] < x1 and y0 < q[0]['y'] < y1: arrow(q[0]['x'], q[0]['y'], q[0]['yaw'], q[1], True)
    D.rectangle([8, 8, 640, 26], fill='#ffffff'); D.text((14, 11), 'North is up. An arrow points where a seat (blue) or a cupboard, shelf, bed (green) looks. Red: the wrong way.', fill='#000000')
    I.save(file)


if __name__ == '__main__':
    a = sys.argv[1:]; opt = lambda n, d=None: a[a.index(n) + 1] if n in a else d; data = compile_.world(); street, _ = town_.dress(data); bad = 0
    if '--models' in a:
        art = os.environ.get('BC_SOURCEART') or os.path.join(ROOT, 'unreal/BonnieClyde/SourceArt'); cat = pieces.Catalog(art)
        for n in ('armchair', 'sofa', 'chair_bentwood', 'chair_cane', 'chair_kitchen', 'chair_ladder', 'chair_painted', 'chair_office', 'rocking_chair', 'bench', 'bench_waiting', 'bench_broken', 'garden_bench', 'porch_swing', 'pew', 'barber_chair', 'theatre_seats', 'bed_wood', 'bed_iron', 'dresser_mirror', 'cabinet_hoosier'):
            v = front_of_model(os.path.join(art, cat.rows[n]['file'])); bad += v > -.15 and n != 'porch_swing'; print('%-16s %+.2f %s' % (n, v, 'BACK TO FRONT' if v > .15 else ''))
    town = opt('--town'); rows = [q for b in data['buildings'] if b.enter and (not town or b.lot['town'] == town) for q in inside(b)]; streets = [q for q in outside(data, street) if not town or q[0].get('town') == town]; tally = collections.Counter(); show = collections.Counter()
    for b, r, i, w in rows:
        if w: tally[i['n'], w.split(',')[0][:24]] += 1; show[i['n']] += 1; ('--all' in a or show[i['n']] <= 3) and print('WRONG %s %s: %s at (%.1f, %.1f) turned %d: %s' % (b.id, r.id if r else '', i['n'], i['x'], i['y'], i['r'], w))
    for p, w in streets:
        if w: tally[p['n'], w.split(',')[0][:24]] += 1; show[p['n'] + ' outside'] += 1; ('--all' in a or show[p['n'] + ' outside'] <= 5) and print('WRONG outside, %s: %s at (%d, %d): %s' % (p.get('town'), p['n'], p['x'] * 100, p['y'] * 100, w))
    for k, v in tally.most_common(): print('%5d  %s: %s' % (v, *k))
    print('%d things with a front, %d the wrong way round' % (len(rows) + len(streets), sum(tally.values())))
    if opt('--picture'): picture(opt('--picture'), [float(v) for v in opt('--window', '-100,-772,-30,-590').split(',')], data, street, rows + streets)
    sys.exit(bool(sum(tally.values()) + bad))
