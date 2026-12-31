"""Offline check of the whole building plan. Run: python3 Content/Python/bc/world_buildings_check.py [--write] [--map file.png]

Errors stop the build: buildings that overlap each other or a street, outside doors that do not reach a street, rooms that cannot be
walked to, markers and doors blocked by furniture, places without a building, too few enterable buildings. --write saves Content/Data/buildings.json.
"""
import json
import math
import os
import sys
import time

if __package__ in (None, ''):
    sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
    import world_buildings_compile as compile_
    import world_buildings_design as design_
    import world_buildings_lots as lots_
    import world_buildings_plan as plan_
    import world_buildings_furnish as furnish_
else:
    from . import world_buildings_compile as compile_
    from . import world_buildings_design as design_
    from . import world_buildings_lots as lots_
    from . import world_buildings_plan as plan_
    from . import world_buildings_furnish as furnish_

# What a place must offer to the systems that use it.
NEEDS = {'bank': ('counter', 'register', 'safe', 'guard', 'phone', 'hostage'), 'store': ('counter', 'register'), 'cafe': ('counter', 'register', 'seat', 'stove'), 'police': ('guard', 'bed', 'phone', 'loot'), 'hotel': ('counter', 'register', 'bed', 'phone'), 'safehouse': ('bed', 'stash', 'stove'), 'speakeasy': ('counter', 'register', 'seat'),
         'theatre': ('seat', 'register'), 'courthouse': ('seat', 'cover'), 'hospital': ('bed', 'loot'), 'train_station': ('seat', 'counter'), 'armory': ('loot', 'guard'), 'jewelry': ('counter', 'register', 'safe'), 'church': ('seat', 'work'), 'house': ('bed',), 'garage': ('work',), 'prison': ('bed', 'guard', 'loot'), 'fence': ('counter', 'register')}


def check(data):
    errors, notes = list(data['errors']), []
    buildings = data['buildings']
    lots = {l['id']: l for l in data['lots']}
    cells = {}
    for b in buildings:
        b.q = b.quad(-0.02)
        cells.setdefault((int(b.x // 50), int(b.y // 50)), []).append(b)

    def near(x, y):
        return [o for i in (-1, 0, 1) for j in (-1, 0, 1) for o in cells.get((int(x // 50) + i, int(y // 50) + j), ())]

    pcells = {}
    for p in data['props']:
        pcells.setdefault((int(p['x'] // 50), int(p['y'] // 50)), []).append(p)

    def props_near(x, y):
        return [o for i in (-1, 0, 1) for j in (-1, 0, 1) for o in pcells.get((int(x // 50) + i, int(y // 50) + j), ())]

    done = set()
    for b in buildings:
        for o in near(b.x, b.y):
            if o is not b and (o.id, b.id) not in done and lots_.overlap(b.q, o.q, 0.03):
                errors.append('overlap: %s and %s' % (b.id, o.id))
            done.add((b.id, o.id))

    # Streets.
    for s in data['streets']:
        for quad in s['quads']:
            cx, cy = sum(p[0] for p in quad) / 4, sum(p[1] for p in quad) / 4
            reach = max(math.hypot(p[0] - cx, p[1] - cy) for p in quad)
            for i in range(int((cx - reach) // 50) - 1, int((cx + reach) // 50) + 2):
                for j in range(int((cy - reach) // 50) - 1, int((cy + reach) // 50) + 2):
                    for b in cells.get((i, j), ()):
                        if lots_.overlap(b.q, quad, 0.1):
                            errors.append('in the street: %s on %s' % (b.id, s['id']))

    # Only the lot itself has been levelled.
    for b in buildings:
        out = 0.0
        for p in b.quad(porch=False):
            x, y = compile_.rot(p[0] - b.lot['x'], p[1] - b.lot['y'], -b.lot['yaw'])
            out = max(out, abs(x) - b.lot['d'] / 2, abs(y) - b.lot['w'] / 2)
        if out > 1.0:
            errors.append('outside its lot by %.1f m: %s (%.0f x %.0f)' % (out, b.id, b.lot['w'], b.lot['d']))

    # Yard props: hand-placed ones may not stand inside buildings.
    for p in data['props']:
        if p['n'] not in compile_.YARD:
            errors.append('unknown yard prop %s at %s' % (p['n'], p['lot']))
        x, y = compile_.rot(p['x'] - lots[p['lot']]['x'], p['y'] - lots[p['lot']]['y'], -lots[p['lot']]['yaw'])
        if max(abs(x) - lots[p['lot']]['d'] / 2, abs(y) - lots[p['lot']]['w'] / 2) > 6.0 and p['n'] not in ('dock_pier', 'rowboat'):
            errors.append('%s is far outside %s' % (p['n'], p['lot']))
        if p['n'] in compile_.FLAT:
            continue
        for b in near(p['x'], p['y']):
            if lots_.overlap(p['q'], b.quad(-0.05, porch=p['n'] != 'bench_wood')):
                errors.append('%s of %s stands in %s' % (p['n'], p['lot'], b.id))
    for s in data['streets']:
        for quad in s['quads']:
            cx, cy = sum(p[0] for p in quad) / 4, sum(p[1] for p in quad) / 4
            for p in props_near(cx, cy):
                if p['n'] not in compile_.FLAT and lots_.overlap(p['q'], quad, 0.1):
                    errors.append('%s of %s stands in %s' % (p['n'], p['lot'], s['id']))
    by_lot = {}
    for p in data['props']:
        by_lot.setdefault(p['lot'], []).append(p)
    for lot, props in by_lot.items():
        solid = [p for p in props if p['n'] not in compile_.FLAT]
        for i, p in enumerate(solid):
            for o in solid[:i]:
                if lots_.overlap(p['q'], o['q'], 0.05):
                    errors.append('%s and %s of %s overlap' % (p['n'], o['n'], lot))

    # Outside doors reach the street over open ground.
    groups = {}
    for b in buildings:
        groups.setdefault(b.lot['town'] or b.lot['id'], []).append(b)
    for name, group in groups.items():
        ground = {b.lot['id']: b.lot for b in group}.values()
        r = compile_.Raster(min(l['x'] - max(l['w'], l['d']) for l in ground) - 12, min(l['y'] - max(l['w'], l['d']) for l in ground) - 12, max(l['x'] + max(l['w'], l['d']) for l in ground) + 12, max(l['y'] + max(l['w'], l['d']) for l in ground) + 12)
        for b in group:
            r.fill(b.quad(porch=False))
        for b in group:
            for p in by_lot.get(b.lot['id'], ()):
                if p['n'] not in compile_.FLAT and min(compile_.YARD[p['n']][:2]) > 0.8:
                    r.fill(p['q'])
        reached = bytearray(r.nx * r.ny)
        seeds = []
        for l in ground:
            dx, dy = compile_.rot(l['d'] / 2 + 1.6, 0, l['yaw'])
            seeds.append(r.cell(l['x'] + dx, l['y'] + dy))
        r.flood(seeds, 1, reached)
        for b in group:
            points = compile_.rear_points(b)
            if not points:
                errors.append('no outside door: ' + b.id)
            for i, p in enumerate(points):
                c = r.cell(*p)
                if c is None or not (reached[c] or any(0 <= c + k < len(reached) and reached[c + k] for k in (1, -1, r.ny, -r.ny))):
                    (errors if i == 0 or b.loc else notes).append('door %d of %s does not reach the street' % (i, b.id))

    # Inside.
    for b in buildings:
        seen = plan_.reachable(b.plan)
        lost = [r.id for r in b.plan.rooms if r.kind != 'solid' and r.id not in seen]
        if lost:
            errors.append('%s: rooms that cannot be reached: %s' % (b.id, lost))
        for r in b.plan.rooms if b.enter else ():
            # Whoever comes in turns on the light (ABCBuildingPart::LightFor); so every room needs lamps that are strong enough and reach its walls.
            lm = sum(l['lm'] for l in b.lights if l.get('room') == r.id)
            if r.kind != 'solid' and lm < furnish_.LUX * 0.97 * 1.2 * (r.w * r.d + r.w * r.h + r.d * r.h):
                errors.append('%s: dark room %s, %d lumens' % (b.id, r.id, lm))
        for room, flaw in b.flaws:
            errors.append('%s: %s blocks %s' % (b.id, room, flaw))
        if b.enter and not b.markers and b.spec.get('use') not in ('shed', 'privy'):
            notes.append('no markers in ' + b.id)

    # Places.
    locations = {l['id']: l for l in lots_.read('locations.json') if l['type'] != 'town'}
    sites = {}
    for b in buildings:
        if b.lot['loc']:
            sites.setdefault(b.lot['loc'], []).append(b)
    for lid, l in locations.items():
        if lid in design_.OPEN:
            continue
        if lid not in design_.NAMED:
            errors.append('no design for ' + lid)
        if not any(b.loc == lid and b.enter for b in sites.get(lid, ())):
            errors.append('no building at ' + lid)
            continue
        have = {m['t'] for b in sites[lid] for m in b.markers}
        missing = [t for t in NEEDS.get(l['type'], ()) if t not in have]
        if missing:
            errors.append('%s (%s) lacks %s' % (lid, l['type'], ', '.join(missing)))
    dallas = [b for b in buildings if b.lot['town'] == 'dallas']
    if sum(b.enter for b in dallas) < 60:
        errors.append('only %d enterable buildings in Dallas' % sum(b.enter for b in dallas))
    for b in buildings:
        if not b.enter and b.lot['town'] != 'dallas' and b.spec.get('use') != 'privy':
            errors.append('cannot be entered: ' + b.id)
    return errors, notes


def picture(data, path):
    from PIL import Image, ImageDraw
    towns = ['dallas', 'west_dallas', 'joplin', 'gibsland', 'boise_city']
    tiles = []
    for town in towns:
        group = [b for b in data['buildings'] if b.lot['town'] == town]
        if not group:
            continue
        x0, x1, y0, y1 = min(b.x for b in group) - 20, max(b.x for b in group) + 20, min(b.y for b in group) - 20, max(b.y for b in group) + 20
        s = min(1500 / (y1 - y0), 1500 / (x1 - x0))
        im = Image.new('RGB', (int((y1 - y0) * s), int((x1 - x0) * s)), (222, 214, 190))
        d = ImageDraw.Draw(im)
        at = lambda p: ((p[1] - y0) * s, (x1 - p[0]) * s)
        for st in data['streets']:
            for q in st['quads']:
                d.polygon([at(p) for p in q], fill=(150, 145, 138))
        for b in group:
            d.polygon([at(p) for p in b.quad()], fill=(214, 120, 40) if b.lot['loc'] else (110, 150, 110) if b.enter else (170, 170, 186), outline=(40, 40, 40))
            if b.enter:
                for door in b.plan.doors:
                    if door['level'] == 0 and 'out' in (door['a'], door['b']):
                        px, py = at(b.world(door['x'], door['y']))
                        d.ellipse((px - 2, py - 2, px + 2, py + 2), fill=(190, 0, 0))
        for p in data['props']:
            if p['q'] and x0 < p['x'] < x1 and y0 < p['y'] < y1:
                d.polygon([at(q) for q in p['q']], fill=(120, 90, 40))
        tiles.append((town, im))
    for town, im in tiles:
        im.save(path.replace('.png', '_%s.png' % town))


def write(data):
    path = os.path.join(lots_.DATA, 'buildings.json')
    rows = compile_.export(data)
    with open(path, 'w', encoding='utf-8', newline='\n') as f:
        f.write('[\n' + ',\n'.join(json.dumps(r, separators=(',', ':'), ensure_ascii=False) for r in rows) + '\n]\n')
    return path, len(rows)


def main(argv):
    start = time.time()
    data = compile_.world()
    errors, notes = check(data)
    bs = data['buildings']
    print('%s lots: %d buildings, %d enterable, %d rooms, %d doors, %d windows, %d markers, %d lamps, %d pieces of furniture, %d yard props, %.0f s' % (
        data['source'], len(bs), sum(b.enter for b in bs), sum(len(b.plan.rooms) for b in bs if b.enter), sum(len(b.plan.doors) for b in bs), sum(len(b.plan.windows) for b in bs), sum(len(b.markers) for b in bs), sum(len(b.lights) for b in bs),
        sum(len(r.items) for b in bs for r in b.plan.rooms), len(data['props']), time.time() - start))
    towns = {}
    for b in bs:
        t = towns.setdefault(b.lot['town'] or 'country', [0, 0])
        t[0] += 1
        t[1] += b.enter
    print('  '.join('%s %d/%d' % (k, v[1], v[0]) for k, v in sorted(towns.items())))
    for e in errors[:int(os.environ.get('BC_SHOW', 60))]:
        print('ERROR', e)
    print('%d errors, %d notes' % (len(errors), len(notes)))
    if '--notes' in argv:
        print('\n'.join(notes))
    if '--map' in argv:
        picture(data, argv[argv.index('--map') + 1])
    if '--write' in argv:
        print(*write(data))
    return 1 if errors else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
