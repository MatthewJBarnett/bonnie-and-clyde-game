"""Checks the weeds in pavements and at posts (bc/slice.py, weeds): none before a door, on steps, where somebody stands, or in a street, where cars drive and park.
Run alone: python3 tools/worldgen/weeds.py. Needs neither Unreal nor numpy."""
import math, os, sys
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'unreal', 'BonnieClyde', 'Content', 'Python')
sys.path[:0] = [ROOT, os.path.join(ROOT, 'bc')]
CLEAR = 150


def run():
    import slice as cut
    plan = cut.Plan()
    found = cut.weeds(plan, posts())
    all_ = [(name, x, y) for name, rows in found.items() for x, y, *_ in rows]
    cells, bad = {}, []
    for row in all_:
        cells.setdefault((int(row[1] // 500), int(row[2] // 500)), []).append(row)
    near = lambda x, y: (row for i in (-1, 0, 1) for j in (-1, 0, 1) for row in cells.get((int(x // 500) + i, int(y // 500) + j), ()))

    def clear(what, x, y):
        bad.extend('%s: %s %.0f cm away' % (what, name, math.hypot(x - a, y - b)) for name, a, b in near(x, y) if math.hypot(x - a, y - b) < CLEAR)
    doors = 0
    for b in cut.read('buildings.json'):
        c, s = math.cos(math.radians(b['yaw'])), math.sin(math.radians(b['yaw']))
        for d in b.get('doors', ()):
            if 'out' in (d.get('a'), d.get('b')):
                doors += 1
                ax, ay = (math.copysign(1, d['x']), 0) if d.get('ax') == 'y' else (0, math.copysign(1, d['y']))
                for far in (0, 150, 300):
                    x, y = d['x'] + ax * far, d['y'] + ay * far
                    clear('%s, door %s, %d cm before it' % (b['id'], d['i'], far), b['x'] + x * c - y * s, b['y'] + x * s + y * c)
    spots = cut.read('World', 'street_spots.json')['spots']
    for spot in spots:
        clear('%s in %s' % (spot[1], spot[0]), spot[2], spot[3])
    # In a street: nearer to its middle than half its width.
    for e in plan.roads.edges:
        for a, b in zip(e['pts'], e['pts'][1:]):
            dx, dy = b[0] - a[0], b[1] - a[1]
            long = dx * dx + dy * dy or 1.0
            for i in range(int((min(a[0], b[0]) - e['half']) // 500), int((max(a[0], b[0]) + e['half']) // 500) + 1):
                for j in range(int((min(a[1], b[1]) - e['half']) // 500), int((max(a[1], b[1]) + e['half']) // 500) + 1):
                    for name, x, y in cells.get((i, j), ()):
                        t = min(max(((x - a[0]) * dx + (y - a[1]) * dy) / long, 0), 1)
                        if math.hypot(x - a[0] - t * dx, y - a[1] - t * dy) < e['half'] - 5:
                            bad.append('%s stands in %s' % (name, e['id']))
    bad = sorted(set(bad))
    print('%d weeds, %d doors, %d places in the street: %s' % (len(all_), doors, len(spots), 'ok' if not bad else '%d FAIL' % len(bad)))
    for line in bad[:20]:
        print('  ' + line)
    return bad


def posts():
    """As bc/stage.py reckons them, for every town."""
    import world_buildings_compile, world_buildings_town
    data = world_buildings_compile.world()
    street, _ = world_buildings_town.dress(data)
    out = [(p['x'] * 100, p['y'] * 100, p['z'] * 100) for p in street if any(w in p['n'] for w in ('pole', 'lamp', 'post', 'hydrant', 'letter_box'))]
    return out + [(q[0] * 100, q[1] * 100, p['z'] * 100) for p in data['props'] if 'fence' in p['n'] for q in p['q'][:2]]


if __name__ == '__main__':
    sys.exit(1 if run() else 0)
