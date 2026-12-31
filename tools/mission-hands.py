#!/usr/bin/env python3
"""Every task that is done with the key E: can a person stand where it can be done, and does the key do this and not something else?
    python3 tools/mission-hands.py [--id=st_01_hot_chocolate] [--all] [--words]
Needs numpy, and tools/export-data.mjs before it. The rules are those of UBCInteractorComponent::Scan and UBCInteractionSubsystem::CanReach: 2.6 m, a free line from the eyes to the thing (whatever is
within 85 cm of it does not count), and the nearest thing before the eyes wins. The floor is laid out in squares of 20 cm with walls, doors, furniture, cars, props and people who stand still;
the way begins at the doors to the street that are not locked. A job (order -10) wins against people, and against a door, a counter, a stash, a bed, a pump or a car unless that is much nearer and more in view (0.6 points).
FAULT: nobody can stand anywhere to do it. OTHER: something else takes the key from every such place. TIGHT: fewer than one place in five is left. LATE: the time given is hardly enough for the way at a run and for holding the key.
--words lists objective, prompt and seconds of every task, to be read. Not known: what a player climbs over, doors on the way that a mission opens, people who walk about."""
import collections, importlib.util, math, os, sys
sp = importlib.util.spec_from_file_location('places', os.path.join(os.path.dirname(os.path.abspath(__file__)), 'mission-places.py')); mp = importlib.util.module_from_spec(sp); sp.loader.exec_module(mp)
STEP = 20; STILL = {'idle', 'work', 'sit', 'sleep', 'guard', 'cower', 'scripted', 'surrender', 'dead', None}
LISTED = ('sm_mystery', 'sm_showbiz', 'bk_'); PLAYED = ('clyde', 'bonnie', 'player')


class Ground:
    """Where a person can stand around one point, and what is in the line of sight."""
    def __init__(s, W, r, cars, props, people, level):
        s.W, s.r, s.h, s.cars, s.props, s.people = W, r, r.house if r.slot in ('in', 'mark', 'below') and r.house is not None else None, cars, props, people; s.l = level; s.over = 0
        if s.h is None: s.z = W.at(r.x, r.y); return
        R = [q for q in s.h.b['rooms'] if q['l'] == level]; s.rooms = R; s.z = R[0]['z'] if R else 0; s.items = [(n, px, py, math.cos(a), math.sin(a), d / 2, w / 2, pz - s.z, pz - s.z + t) for n, px, py, pz, a, w, d, t in W.items.get(s.h.id, ()) if s.z - 10 <= pz < s.z + 260]
        s.doors = [q for q in s.h.b['doors'] if q['l'] == level]
    def room(s, u, v): return next((q for q in s.rooms if q['x0'] <= u <= q['x1'] and q['y0'] <= v <= q['y1']), None)
    def gap(s, u, v, room=0):
        """In the opening of a door."""
        for q in s.doors:
            a, b = (u - q['x'], v - q['y']) if q['ax'] == 'y' else (v - q['y'], u - q['x'])
            if abs(a) < 45 and abs(b) < q['w'] / 2 - room: return q
    def item(s, u, v, z, room=0, tall=0):
        for n, px, py, c, q, hx, hy, lo, hi in s.items:
            if not (lo <= z < hi if not tall else lo < 130 and hi > tall): continue
            dx, dy = u - px, v - py
            if abs(dx * c + dy * q) < hx + room and abs(-dx * q + dy * c) < hy + room: return n
    def body(s, x, y):
        for k, px, py, c, q in s.cars:
            dx, dy = x - px, y - py
            if abs(dx * c + dy * q) < 235 and abs(-dx * q + dy * c) < 105: return 'the car ' + k
        for k, px, py in s.props:
            if math.hypot(x - px, y - py) < 60: return k
        for k, px, py in s.people:
            if math.hypot(x - px, y - py) < 55: return k
    def stand(s, x, y):
        """None when a person fits here, else what is in the way."""
        b = s.body(x, y)
        if b: return b
        if s.h is None:
            if s.W.house(x, y, 25): return 'a house'
            if s.W.water(x, y)[0] > 110:
                q = s.W.bridges.near(x, y, 1500)
                if not (q and q[0] < q[1] + 50): return 'deep water'
            t = s.W.thing(x, y, 25); return t[0] if t else 'a slope' if s.W.slope(x, y) > 48 else 'a tree' if s.W.tree(x, y, 25) else None
        u, v = s.h.local(x, y)
        if s.gap(u, v, 20): return None
        q = s.room(u, v)
        if q is None or min(u - q['x0'], q['x1'] - u, v - q['y0'], q['y1'] - v) < 34: return 'a wall'
        return s.item(u, v, 0, 26, 32)
    def floor(s):
        """All squares that can be reached: from the doors to the street, or from the stairs."""
        if s.h is None: return None
        ok = {}
        def free(i, j):
            if (i, j) not in ok: ok[i, j] = s.stand(*s.h.world(i * STEP, j * STEP)) is None
            return ok[i, j]
        Q = []
        for q in s.doors:
            if 'out' in (q['a'], q['b']) and s.l == 0 and not q.get('lock'):
                Q += [(round(q['x'] / STEP) + a, round(q['y'] / STEP) + b) for a in range(-4, 5) for b in range(-4, 5) if s.room((round(q['x'] / STEP) + a) * STEP, (round(q['y'] / STEP) + b) * STEP)]
        if s.l != 0: Q = [(i, j) for q in s.rooms if q['k'].startswith(('stair', 'ladder', 'hall')) or 'ladder' in q.get('n', '') for i in range(int(q['x0'] // STEP), int(q['x1'] // STEP) + 1) for j in range(int(q['y0'] // STEP), int(q['y1'] // STEP) + 1)]
        if s.l != 0 and not Q: Q = [(i, j) for q in s.rooms[:1] for i in range(int(q['x0'] // STEP), int(q['x1'] // STEP) + 1) for j in range(int(q['y0'] // STEP), int(q['y1'] // STEP) + 1)]
        Q = [p for p in Q if free(*p)]; seen = set(Q)
        shut = [q for q in s.doors if q.get('lock') and q['k'] in ('vault', 'steel', 'cell')]
        while Q:
            i, j = Q.pop()
            for a, b in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                p = i + a, j + b
                if p in seen or abs(p[0]) * STEP > s.h.hx + 40 or abs(p[1]) * STEP > s.h.hy + 40 or not free(*p): continue
                if s.room(p[0] * STEP, p[1] * STEP) is None and not s.gap(p[0] * STEP, p[1] * STEP): continue
                if any(abs(p[0] * STEP - q['x']) < 45 + (q['w'] / 2 if q['ax'] == 'x' else 0) and abs(p[1] * STEP - q['y']) < 45 + (q['w'] / 2 if q['ax'] == 'y' else 0) for q in shut): continue
                seen.add(p); Q.append(p)
        return [s.h.world(i * STEP, j * STEP) for i, j in seen if s.room(i * STEP, j * STEP)]
    def sight(s, e, to, tz):
        """What stands between the eyes at e and a point, unless it is within 85 cm of the point."""
        D = math.dist(e, to); n = max(2, int(D / 10)); home = None
        for i in range(n):
            k = i / n; x, y, z = e[0] + (to[0] - e[0]) * k, e[1] + (to[1] - e[1]) * k, 160 + (tz - 160) * k; hit = None
            if s.h is not None:
                u, v = s.h.local(x, y); q = s.room(u, v); g = s.gap(u, v); home = home or q
                if q is not home:
                    if g: home = q or home
                    else: hit = 'a wall'
                hit = hit or s.item(u, v, z)
            else:
                o = s.W.house(x, y); t = s.W.thing(x, y, 0); hit = o.id if o else t[0] if t and t[3] > 0 and t[0] and z < 130 else None
            if hit: return None if math.hypot(D * (1 - k), z - tz) < 85 else hit


SIZES = {'counter': (-8, 200, 'the counter of the shop'), 'stash': (8, 150, 'a stash'), 'loot': (8, 150, 'something to steal'), 'fuel': (-5, 260, 'the pump'), 'bed': (-4, 260, 'the bed')}
def rivals(G):
    """Other things that take the key: (x, y, reach, what)."""
    out = [(px + 85 * -q * w + 25 * c, py + 85 * c * w + 25 * q, 260, 'the door of the car ' + k) for k, px, py, c, q in G.cars for w in (1, -1)]; H = [G.h] if G.h is not None else [h for h in [G.W.house(G.r.x, G.r.y, 700)] if h]
    for h in H:
        shop = 'hours' in h.b
        for q in h.b['doors']:
            if q['l'] == G.l and q['k'] not in ('arch', 'wide'): out.append((*h.world(q['x'], q['y']), 190, f"the {q['k']} door"))
        for m in h.b.get('marks', []):
            if m.get('l', 0) == G.l and m['t'] in SIZES and (m['t'] != 'counter' or shop) and (m['t'] != 'bed' or h.b['use'] == 'hotel') and G.h is not None or m['t'] == 'fuel' and G.h is None: out.append((*h.world(m['x'], m['y']), SIZES[m['t']][1], SIZES[m['t']][2]))
    return [q for q in out if math.dist(q[:2], (G.r.x, G.r.y)) < 520]


def judge(W, r, cars, props, people, tz=110, reach=260):
    """(kind, words, share of the places from which it works, places)"""
    level = -1 if r.slot == 'below' and r.house is not None else 0
    if r.slot == 'below' and r.house is None: return 'OK', '', 1, 0
    if r.slot == 'roof': return 'FAULT', 'is on a roof: nobody climbs higher than 2.6 m', 0, 0
    level = level or r.level
    if r.slot == 'mark' and r.house is not None:
        u, v = r.house.local(r.x, r.y); q = [m.get('l', 0) for m in r.house.b.get('marks', []) if abs(m['x'] - u) < 6 and abs(m['y'] - v) < 6]; level = q[0] if q else 0
    G = Ground(W, r, cars, props, people, level); to = (r.x, r.y)
    if G.h is not None and not G.rooms: return 'FAULT', f'{G.h.id} has no plan', 0, 0
    if G.h is None: C = [(r.x + i * 40, r.y + j * 40) for i in range(-6, 7) for j in range(-6, 7)]; C = [c for c in C if G.stand(*c) is None]
    else: C = G.floor()
    near = [c for c in C if math.dist(c, to) <= reach]
    if not near:
        if not C: return 'FAULT', 'there is no way into ' + G.h.id if G.h else 'no room for a person around it', 0, 0
        return 'FAULT', f'the nearest place where somebody can stand is {min(math.dist(c, to) for c in C) / 100:.1f} m away', 0, 0
    what = collections.Counter(); ok = []
    for c in near:
        t = G.sight(c, to, tz)
        if t: what[t] += 1
        else: ok.append(c)
    if not ok: return 'FAULT', f'{what.most_common(1)[0][0]} is in front of it from everywhere', 0, len(near)
    O = rivals(G); free = 0; who = collections.Counter()
    for c in ok:
        d = math.dist(c, to); dx, dy = (to[0] - c[0]) / max(d, 1), (to[1] - c[1]) / max(d, 1); ex, ey = c[0] - dx * 220, c[1] - dy * 220; mine = d / 250; best = None
        for x, y, far, name in O:
            e = math.dist(c, (x, y))
            if e > far: continue
            f = math.dist((ex, ey), (x, y)); face = ((x - ex) * dx + (y - ey) * dy) / max(f, 1); score = e / 250 + (1 - face) * 4
            if face >= (.2 if e < 80 else .6) and score + .6 < mine: best = name
        if best: who[best] += 1
        else: free += 1
    share = free / len(ok)
    if not free: return 'OTHER', f'{who.most_common(1)[0][0]} takes the key', 0, len(ok)
    if share < .2 or len(ok) < 6: return 'TIGHT', f'works from {free} of {len(near)} places' + (f'; else {who.most_common(1)[0][0]} takes the key' if who else f"; {what.most_common(1)[0][0]} is in the way" if what else ''), share, len(ok)
    return 'OK', '', share, len(ok)


def tasks(W):
    """Every thing done with E: mission, stage, kind, spot, words, hold, cars, props, people."""
    for m in mp.load('missions'):
        A = {}; Q = {}; gone = set(); here = None; setup = m.get('setup') or {}; follow = set(setup.get('companions') or [])
        def put(rows):
            for q in rows or []:
                s = mp.resolve(W, q.get('at'), A) if q.get('at') else None
                if s is not None:
                    for k in [q['key']] + [f"{q['key']}_{i}" for i in range(q.get('count') or 0)]: A[k] = s
                    Q[q['key']] = q; gone.discard(q['key'])
        put(m.get('spawn'))
        for i, st in enumerate(m['stages']):
            for k in st.get('remove') or []: gone.add(k)
            put(st.get('spawn')); t = st['type']; key = st.get('key') or st.get('vehicle')
            for q in st.get('place') or []:
                p = mp.resolve(W, q.get('at'), A) if q.get('at') else None
                if p: A[q['key']] = p
            def around(me):
                cars, props, people = [], [], []
                for k, q in Q.items():
                    if k in gone or k == me or k not in A: continue
                    o = A[k]
                    if q['type'] == 'vehicle' and q.get('behavior') != 'drive': a = math.pi - q['heading'] if isinstance(q.get('heading'), (int, float)) else 0; cars.append((k, o.x, o.y, math.cos(a), math.sin(a)))
                    elif q['type'] == 'prop': props.append((q.get('label') or q.get('prop') or q.get('model') or k, o.x, o.y))
                    elif q['type'] == 'ped' and q.get('behavior') in STILL and k not in follow and k not in PLAYED: people.append((k, o.x, o.y))
                return cars, props, people
            rows = []
            if t == 'interact' and not st.get('inVehicle') and not st.get('desk'): rows.append(('use', st.get('key'), st.get('at'), st.get('prompt') or 'Use', st.get('hold', 0), 110))
            if t == 'plant': rows.append(('plant', None, st.get('at'), st.get('prompt') or 'Put it there', 2, 110))
            if t == 'minigame' and st.get('at'): rows.append(('game', None, st['at'], st.get('objective') or 'Begin', 0, 110))
            if t == 'collect': rows += [('take', k, None, 'Take ' + (Q.get(k, {}).get('label') or k), 0, 30) for k in st.get('keys') or []]
            for j in st.get('friends') or []: rows += [('friend', q['at'].get('spawn') if isinstance(q['at'], dict) else None, q['at'], (q.get('prompt') or '') + '  [' + j['task'] + ']', q.get('hold', 0), 110) for q in j['steps'] if q.get('prompt')]
            for kind, k, at, words, hold, tz in rows:
                r = A.get(k) if k else mp.resolve(W, at, A) if at else None
                yield m, i, st, kind, k, r, words, hold, tz, around(k) if r else None, Q.get(k, {}) if k else {}, here
            p = mp.resolve(W, st['teleport'], A) if st.get('teleport') else None; p = (mp.resolve(W, st['at'], A) if st.get('at') and not isinstance(st['at'], bool) else A.get(st.get('key'))) or p
            here = None if t in ('label', 'jump', 'lose', 'race', 'chase', 'follow', 'escort', 'deliver', 'survive', 'escape') else p or here
            if t in ('steal', 'enter', 'deliver', 'race', 'chase', 'escort', 'follow', 'lose') and key: gone.add(key)       # it has been driven away or has gone
            if t == 'collect': gone.update(st.get('keys') or [])


def main():
    arg = lambda k: next((a[len(k) + 3:] for a in sys.argv if a.startswith(f'--{k}=')), None); only = (arg('id') or '').split(',') if arg('id') else None; W = mp.World(False); n = collections.Counter(); rows = []
    for m, i, st, kind, k, r, words, hold, tz, near, q, here in tasks(W):
        if only and m['id'] not in only: continue
        n[kind] += 1
        if '--words' in sys.argv: print(f"{m['id']} {i} {kind}{' @' + k if k else ''} | {st.get('objective', '')} | {words} | {hold}"); continue
        if r is None or q.get('type') == 'vehicle': n['unknown' if r is None else 'car'] += 1; continue
        v, t, share, places = judge(W, r, *near, tz); n[v] += 1
        if v == 'OK' and kind == 'use' and st.get('timeLimit') and here:
            d = math.dist((here.x, here.y), (r.x, r.y)) / 100; need = (d / 4.5 if d < 250 else d / 14 + 15) + hold
            if need > st['timeLimit'] * .7: v, t = 'LATE', f"{st['timeLimit']} s for {d:.0f} m and {hold} s of holding"
        if v != 'OK': rows.append((['FAULT', 'OTHER', 'LATE', 'TIGHT'].index(v), m['id'].startswith(LISTED), m['kind'] != 'story', m['id'], i, f"{v:5} {m['id']} [{i} {kind}] \"{words[:70]}\": {t}  ({r.house.id if r.house is not None else 'open'}, x {r.y / 100:.1f}, z {-r.x / 100:.1f})"))
    for q in sorted(rows): print(q[-1])
    print(', '.join(f'{v} {k}' for k, v in n.items())); return int(any(q[0] == 0 and not q[1] for q in rows))


if __name__ == '__main__': sys.exit(main())
