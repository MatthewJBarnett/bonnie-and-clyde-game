#!/usr/bin/env python3
"""Where people stay in the streets of the towns: on the benches and chairs that stand there, against the walls, in the doors of the shops, and in twos on the pavement.
    python3 tools/street-spots.py            writes Content/Data/World/street_spots.json (needs numpy). Run it again after houses or street furniture have changed; --check only compares.
Every machine reads the same file, so everybody sees the same people in the same places. Beside parked cars the game finds spots by itself (BCLaneGraph.cpp, BuildSpots).
At the rails for horses: hitch, horse_pet. The game leaves these out as long as there are no horses (bHorses in the settings of BCAI).
A spot is [town, kind, x, y, z of the ground, yaw they look, number of the one they talk to or -1]; centimetres, as in Unreal."""
import importlib.util, json, math, os, sys, zlib
HERE = os.path.dirname(os.path.abspath(__file__)); OUT = os.path.join(HERE, '..', 'unreal', 'BonnieClyde', 'Content', 'Data', 'World', 'street_spots.json')
spec = importlib.util.spec_from_file_location('mission_places', os.path.join(HERE, 'mission-places.py')); mp = importlib.util.module_from_spec(spec); spec.loader.exec_module(mp)
SEATS = {'bench_wood': (-42, 42), 'chair_ladder': (0,), 'chair_kitchen': (0,), 'rocking_chair': (0,), 'garden_bench': (-40, 40)}
# Shops whose keeper stands in the door when there is nobody to serve
SHOPS = {'general', 'mercantile', 'shop', 'bakery', 'feed', 'hardware', 'parts', 'cafe', 'butcher', 'barber', 'laundry', 'drugs', 'dry', 'grocery', 'shoes', 'tailor', 'pawn', 'radio', 'jeweler', 'pool'}
BODY = 32.


def roll(*words): return zlib.crc32('/'.join(map(str, words)).encode()) / 4294967295.


def main():
    W = mp.World(False); spots = []
    import world_buildings_compile as c, world_buildings_town as t
    get = lambda o, k: o[k] if isinstance(o, dict) else getattr(o, k)
    towns = {l['id']: l['town'] for l in mp.load('World/lots')['lots'] if l['town'] != 'country'}
    seen = []

    def add(town, kind, x, y, z, yaw, mate=-1):
        spots.append([town, kind, round(x), round(y), round(z), round(yaw) % 360, mate]); seen.append((x, y)); return len(spots) - 1

    def free(x, y, own=None, room=BODY):
        return not W.thing(x, y, room) and all(h is own or h.outside(x, y) > room for h in [W.house(x, y, 200)] if h) and all((x - a) ** 2 + (y - b) ** 2 > 78 ** 2 for a, b in seen)
    # On the pavement where the street has one (16 cm, as in BCLaneGraph.cpp), on the bare ground where it has none.
    kerb = {str(e['id']): 16. if (e.get('walk') or 0) > 60 else 0. for e in mp.load('World/network')['edges']}
    street, _ = t.dress(c.world())
    for o in street:
        n = get(o, 'n')
        if n not in SEATS or not get(o, 'town'): continue
        x, y, yaw = get(o, 'x') * 100, get(o, 'y') * 100, get(o, 'yaw'); a = math.radians(yaw); z = get(o, 'z') * 100
        r = W.roads.near(x, y, 3000)
        # On a high porch, or behind the house: nobody walks there from the pavement.
        if not r or r[0] > r[1] + 420 or z > r[3][2] + 45: continue
        for side in SEATS[n]: add(get(o, 'town'), 'sit', x - math.sin(a) * side, y + math.cos(a) * side, z, yaw)
    for h in W.houses:
        town = h.b.get('town'); lot = h.b.get('lot') or h.id
        if town not in t.STYLE or '.' in h.id or not h.b['doors']: continue
        ex, ey, ox, oy = h.entrance
        # The front: towards the street, along the wall that has the main door.
        out = math.degrees(math.atan2(oy, ox)) + h.b['yaw']; half = h.hy if ox else h.hx; face = (h.hx if ox else h.hy)
        X, Y = h.world(ex, ey); r = W.roads.near(X, Y, 2500)
        if not r or r[0] > r[1] + 420: continue
        lift = kerb.get(str(r[2]), 0.)
        # Beyond the pavement the yard may lie higher or, without a pavement, lower than the street.
        ground = lambda x, y: max(W.at(x, y), r[3][2] + lift) if lift else W.at(x, y)
        front = lambda along, off: h.world(*((ox * (face + off), along) if ox else (along, oy * (face + off))))
        door = (ey if ox else ex); guarded = h.b.get('use') == 'bank'
        if h.b.get('use') in SHOPS and not guarded:
            # Beside the opening and not in it: whoever goes in needs all of it.
            wide = next((d['w'] for d in h.b['doors'] if d.get('main')), 100) / 2 + 62; side = wide if roll(h.id, 'd') < .5 else -wide; x, y = front(door + side, 45)
            if free(x, y, h, 24): add(town, 'door', x, y, ground(x, y), out)
        gaps = [d for d in h.b['doors'] if d.get('b') == 'out' or d.get('a') == 'out']
        for i in range(int(half * 2 // 170)):
            along = -half + 60 + (i + roll(h.id, 'l', i) * .5) * 170
            if along > half - 45 or any(abs((d['y'] if ox else d['x']) - along) < d['w'] / 2 + 55 for d in gaps if d['ax'] == ('y' if ox else 'x')): continue
            if guarded and abs(along - door) < 400: continue
            what = roll(h.id, 'w', i)
            if what < .3:
                x, y = front(along, 33)
                if free(x, y, h, 24): add(town, 'lean', x, y, ground(x, y), out)
            elif what < .62:
                p, q = front(along - 47, 72), front(along + 47, 72)
                if free(*p, h) and free(*q, h):
                    a = math.degrees(math.atan2(q[1] - p[1], q[0] - p[0])); one = add(town, 'talk', *p, ground(*p), a); two = add(town, 'talk', *q, ground(*q), a + 180, one); spots[one][6] = two
            elif what < .74:
                # In front of the window, looking in
                x, y = front(along, 70)
                if h.b.get('use') in SHOPS and free(x, y, h): add(town, 'look', x, y, ground(x, y), out + 180)
    # Last, so that the numbers of all others stay. The horse stands across the rail on the side of the road, its head over the rail.
    for o in street:
        if get(o, 'n') != 'hitching_rail' or not get(o, 'town'): continue
        x, y, a = get(o, 'x') * 100, get(o, 'y') * 100, math.radians(get(o, 'yaw')); r = W.roads.near(x, y, 3000)
        if not r: continue
        ax, ay = math.cos(a), math.sin(a); nx, ny = -ay, ax
        if nx * (r[3][0] - x) + ny * (r[3][1] - y) < 0: nx, ny = -nx, -ny
        if roll(round(x), round(y), 'horse') < .4: add(get(o, 'town'), 'hitch', x - nx * 50, y - ny * 50, get(o, 'z') * 100, math.degrees(math.atan2(ny, nx)))
        else: s = 1 if roll(round(x), round(y), 'side') < .5 else -1; add(get(o, 'town'), 'horse_pet', x + nx * 75 + ax * s * 64, y + ny * 75 + ay * s * 64, r[3][2], math.degrees(math.atan2(-ay * s, -ax * s)))
    text = '{"about": "Where people stay in the street. Made by tools/street-spots.py; do not edit.", "spots": [\n' + ',\n'.join(json.dumps(s) for s in spots) + '\n]}\n'
    if '--check' in sys.argv:
        same = os.path.exists(OUT) and open(OUT, encoding='utf-8').read() == text; print('street_spots.json is ' + ('current' if same else 'old: run tools/street-spots.py')); return not same
    open(OUT, 'w', encoding='utf-8').write(text)
    import collections; count = collections.Counter((s[0], s[1]) for s in spots); print(len(spots), 'spots;', '; '.join('%s: %s' % (o, ', '.join('%s %d' % (k, n) for (q, k), n in sorted(count.items()) if q == o)) for o in sorted({s[0] for s in spots})))
    return 0


if __name__ == '__main__': sys.exit(main())
