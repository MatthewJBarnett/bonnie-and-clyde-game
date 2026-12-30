"""Street furniture of the towns: lamps, telegraph poles with their wires, hydrants, benches, letter boxes, ash cans. Pure Python.

Everything follows the streets of network.json and keeps clear of buildings, doors, crossings and other streets.
Returns yard props {n, x, y, z, yaw} and wires {x, y, z, x1, y1, z1} in Unreal metres.
"""
import math

try:
    from . import world_buildings_compile as compile_
    from . import world_buildings_lots as lots_
except ImportError:
    import world_buildings_compile as compile_
    import world_buildings_lots as lots_

SIZES = {'street_lamp': (0.5, 0.5, 5.0), 'telegraph_pole': (0.4, 0.4, 9.0), 'hydrant': (0.35, 0.35, 0.8), 'letter_box': (0.5, 0.45, 1.3), 'trash_can': (0.55, 0.55, 0.8), 'bench_wood': (1.7, 0.55, 0.9), 'phone_booth': (0.95, 0.95, 2.3), 'news_stand': (2.2, 1.0, 2.3), 'horse_trough': (1.8, 0.7, 0.7)}
# town: metres between lamps, metres between poles; 0 = none.
STYLE = dict(dallas=(26, 0), west_dallas=(0, 34), joplin=(28, 38), gibsland=(46, 36), boise_city=(44, 38), kilgore=(40, 34), grapevine=(50, 36), stringtown=(0, 36))
POLE_HEIGHT = 8.1


def edges():
    net = lots_.read('World/network.json')
    if not net:
        return []
    return [dict(id=str(e['id']), town=e['town'], kind=e['kind'], half=e['half'] / 100.0, walk=e.get('walk', 0) / 100.0, main=bool(e.get('main')), pts=[(p[0] / 100.0, p[1] / 100.0, p[2] / 100.0) for p in e['pts']]) for e in net['edges'] if e.get('town') in STYLE]


def walk(pts, step, start):
    """Points every `step` metres along a line: (x, y, z, dx, dy)."""
    at, want = 0.0, start
    for (x0, y0, z0), (x1, y1, z1) in zip(pts, pts[1:]):
        n = math.hypot(x1 - x0, y1 - y0)
        while n > 0 and want <= at + n:
            t = (want - at) / n
            yield x0 + (x1 - x0) * t, y0 + (y1 - y0) * t, z0 + (z1 - z0) * t, (x1 - x0) / n, (y1 - y0) / n
            want += step
        at += n


def dress(data):
    """data is the result of world_buildings_compile.world()."""
    streets = edges()
    cells, doors = {}, {}
    for b in data['buildings']:
        cells.setdefault((int(b.x // 40), int(b.y // 40)), []).append(b.quad(0.15))
        for p in compile_.rear_points(b):
            doors.setdefault((int(p[0] // 10), int(p[1] // 10)), []).append(p)
    strips = {}
    for e in streets:
        for a, b in zip(e['pts'], e['pts'][1:]):
            strips.setdefault((int(a[0] // 40), int(a[1] // 40)), []).append((e['id'], a, b, e['half']))
    for p in data['props']:
        cells.setdefault((int(p['x'] // 40), int(p['y'] // 40)), []).append(p['q'])

    def clear(x, y, size, yaw, own):
        q = compile_.quad(x, y, size[0], size[1], yaw)
        ci, cj = int(x // 40), int(y // 40)
        for i in (-1, 0, 1):
            for j in (-1, 0, 1):
                if any(lots_.overlap(q, o) for o in cells.get((ci + i, cj + j), ())):
                    return False
                for other, a, b, half in strips.get((ci + i, cj + j), ()):
                    dx, dy = b[0] - a[0], b[1] - a[1]
                    n = dx * dx + dy * dy or 1.0
                    t = max(0.0, min(1.0, ((x - a[0]) * dx + (y - a[1]) * dy) / n))
                    if math.hypot(x - a[0] - dx * t, y - a[1] - dy * t) < half + (0.25 if other == own else 1.5):
                        return False
        di, dj = int(x // 10), int(y // 10)
        return not any(math.hypot(x - p[0], y - p[1]) < 1.7 + size[0] / 2 for i in (-1, 0, 1) for j in (-1, 0, 1) for p in doors.get((di + i, dj + j), ()))

    props, wires = [], []

    def put(name, x, y, z, yaw, own):
        size = SIZES[name]
        if not clear(x, y, size, yaw, own):
            return None
        p = dict(n=name, x=x, y=y, z=z, yaw=yaw % 360, town=town)
        props.append(p)
        cells.setdefault((int(x // 40), int(y // 40)), []).append(compile_.quad(x, y, size[0] + 0.5, size[1] + 0.5, yaw))
        return p

    for e in streets:
        town = e['town']
        rnd = lots_.seeded('street', e['id'])
        length = sum(math.hypot(b[0] - a[0], b[1] - a[1]) for a, b in zip(e['pts'], e['pts'][1:]))
        lamp, pole = STYLE[town]
        kerb = e['half'] + 0.55
        up = 0.15 if e['walk'] else 0.0
        if e['kind'] == 'alley':
            lamp, pole, kerb = 0, 30 if town in ('dallas', 'joplin') else 0, e['half'] + 0.3
        if lamp and length > 18:
            for i, (x, y, z, dx, dy) in enumerate(walk(e['pts'], lamp / 2, 9.0)):
                side = 1 if i % 2 else -1
                nx, ny = -dy * side, dx * side
                # The arm reaches over the carriageway.
                put('street_lamp', x + nx * kerb, y + ny * kerb, z + up, math.degrees(math.atan2(-ny, -nx)), e['id'])
        if pole and length > 25:
            side = 1 if rnd.random() < 0.5 else -1
            last = None
            for x, y, z, dx, dy in walk(e['pts'], pole, 7.0):
                nx, ny = -dy * side, dx * side
                spot = kerb + (0.0 if e['walk'] else 0.5)
                p = None
                for slide in (0, 1.5, -1.5, 3, -3):
                    p = put('telegraph_pole', x + nx * spot + dx * slide, y + ny * spot + dy * slide, z + up, math.degrees(math.atan2(dy, dx)), e['id'])
                    if p:
                        break
                if p and last and math.hypot(p['x'] - last['x'], p['y'] - last['y']) < 60:
                    wires.append(dict(x=last['x'], y=last['y'], z=last['z'] + POLE_HEIGHT, x1=p['x'], y1=p['y'], z1=p['z'] + POLE_HEIGHT, town=town))
                last = p or last
        if e['walk'] and length > 30:
            busy = town in ('dallas', 'joplin')
            for x, y, z, dx, dy in walk(e['pts'], 21.0, 13.0):
                side = rnd.choice([-1, 1])
                nx, ny = -dy * side, dx * side
                name = rnd.choice(['hydrant', 'trash_can', 'trash_can', 'bench_wood', 'letter_box'] + (['news_stand', 'phone_booth'] if busy and e['main'] else []) + (['horse_trough'] if not busy else []))
                size = SIZES[name]
                off = kerb + size[1] / 2 - 0.1
                put(name, x + nx * off, y + ny * off, z + up, math.degrees(math.atan2(ny, nx)), e['id'])
    return props, wires
