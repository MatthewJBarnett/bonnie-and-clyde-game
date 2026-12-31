#!/usr/bin/env python3
"""The scenes as a film director sees them: is whoever speaks in the picture? Needs numpy; run tools/export-data.mjs before it.
    python3 tools/mission-scenes.py [--all] [--id=st_06_stringtown]      what is wrong, story first
    python3 tools/mission-scenes.py --write                              src/content/missions/_staging.js: where people stand and where cameras hang, then export again
    python3 tools/mission-scenes.py --sheet=st_01_hot_chocolate:0,...    docs/unreal/shots/art/scenes_<mission>_<stage>.jpg: every shot as a simple drawing (needs Pillow)
The picture is worked out as UBCMissionCinema::Film does it: lens, longer lens for faces, eyes on the upper third, a wall behind the camera. Looked at, for each line in a shot:
the speaker's head and shoulders inside the frame, at least a tenth of its height, not seen from behind, nobody in front, for people of 1.55 m and of 1.90 m; and whether the cameras of
a talk between two stay on one side of them. A known face without a mark stands in the game wherever the player happened to stop, or where a stand-in is made: so they get a mark.
Not known: seated people, players who are not in the story and stand in the way, voices that are meant to come from nowhere (they have no actor and are left out)."""
import collections, importlib.util, json, math, os, sys
sp = importlib.util.spec_from_file_location('places', os.path.join(os.path.dirname(os.path.abspath(__file__)), 'mission-places.py')); mp = importlib.util.module_from_spec(sp); sp.loader.exec_module(mp)
FACES = ('clyde', 'bonnie', 'buck', 'blanche', 'wd_jones', 'raymond', 'henry_methvin'); LENSES = (18, 21, 25, 28, 32, 35, 40, 50, 65, 75, 100, 135); OUT = os.path.join(mp.ROOT, 'src', 'content', 'missions', '_staging.js')
STILL = {'sit', 'sleep', 'cower', 'dead', 'work', 'follow', 'hostile', 'drive', 'surrender'}
level = lambda W, q: q.house.z if q.house is not None and q.slot in ('in', 'mark') else W.at(q.x, q.y)


class Camera:
    """One moment of one shot."""
    def __init__(s, W, a, b, cam, f, face, k=0.):
        mv = cam.get('move') or [0, 0, 0]; g = [f[n] + mv[n] * k for n in range(3)]; look = cam.get('look') or cam.get('at')
        tz = level(W, b) + (166 if face else 130 if not (isinstance(look, dict) and look.get('dy')) else 20 + look['dy'] * 100); L = (b.x, b.y, tz); P = [a.x - g[2] * 100, a.y + g[0] * 100, level(W, a) + g[1] * 100]
        d = max(40, math.dist(P, L)); base = 7 / math.tan(math.radians(cam.get('fov', 40) / 2)); longer = 1.6 if face and d < 350 else 1.25 if face and d < 800 else 1; s.focal = min(LENSES, key=lambda q: abs(math.log(q / (base * longer)))); pull = s.focal / base
        aw = [(P[n] - L[n]) / d for n in range(3)]; s.share, s.wall = W.clear(b, tz, (L[0] + aw[0] * d * pull, L[1] + aw[1] * d * pull), L[2] + aw[2] * d * pull)
        if s.share < .999: pull = min(pull, max(.25, (s.share * d * pull - 6) / d)); s.focal = min(135, max(14, base * pull))
        s.p = [L[n] + aw[n] * d * pull for n in range(3)]
        if b.slot == 'open': g0 = W.at(s.p[0], s.p[1]); s.p[2] = max(s.p[2], g0 + 25) if g0 - s.p[2] < 120 else s.p[2]
        half = math.dist(s.p, L) * 7 / s.focal; aim = (L[0], L[1], L[2] - (half * .3 if face else 0)); v = [aim[n] - s.p[n] for n in range(3)]; n = math.hypot(*v); s.f = [q / n for q in v]; h = max(1e-6, math.hypot(s.f[0], s.f[1])); s.r = [-s.f[1] / h, s.f[0] / h, 0]
        s.u = [s.f[1] * s.r[2] - s.f[2] * s.r[1], s.f[2] * s.r[0] - s.f[0] * s.r[2], s.f[0] * s.r[1] - s.f[1] * s.r[0]]; s.u = s.u if s.u[2] > 0 else [-q for q in s.u]
    def raw(s, x, y, z): v = (x - s.p[0], y - s.p[1], z - s.p[2]); return [sum(a * b for a, b in zip(v, q)) for q in (s.r, s.u, s.f)]
    def see(s, x, y, z):
        """(right, up, depth): the edges of the picture are at -1 and 1."""
        r, u, d = s.raw(x, y, z); m = max(d, 1); return r / m * s.focal / 12.445, u / m * s.focal / 7, d


def in_car(cars, a, b):
    """The key of a parked car of the mission between two points, or None."""
    for k, x, y, z, c, s in cars:
        for n in range(41):
            p = [a[i] + (b[i] - a[i]) * n / 40 for i in range(3)]; dx, dy = p[0] - x, p[1] - y; u, v, h = abs(dx * c + dy * s), abs(dy * c - dx * s), p[2] - z
            if h < 90 and u < 215 and v < 85 or h < 168 and u < 115 and v < 77: return k
    return None


def judge(W, cam, who, pos, facing, talk, cars=()):
    """What is wrong with one speaker in one picture: (points, words)."""
    q = pos[who]; z = level(W, q)
    for tall in (155, 190):
        top, neck, foot = cam.see(q.x, q.y, z + tall), cam.see(q.x, q.y, z + tall - 34), cam.see(q.x, q.y, z)
        if top[2] < 25 or abs(top[0]) > .97 or top[1] < -.9 or neck[1] > 1: return 10, 'is not in the picture'
        if top[1] > 1.12: return 7, 'loses the top of the head'
        if neck[1] < -1: return 7, 'is cut at the neck'
        if (top[1] - foot[1]) / 2 < .1: return 5, f'is {(top[1] - foot[1]) * 50:.0f} hundredths of the picture high'
    share, what = W.clear(q, z + 160, cam.p[:2], cam.p[2])
    if share < .92 and what: return 8, f'is hidden by {what}'
    car = in_car(cars, (q.x, q.y, z + 158), cam.p)
    if car: return 8, f'is hidden by the car {car}'
    f = facing.get(who)
    if f:
        a, b = (f[0] - q.x, f[1] - q.y), (cam.p[0] - q.x, cam.p[1] - q.y); c = (a[0] * b[0] + a[1] * b[1]) / max(1, math.hypot(*a) * math.hypot(*b))
        if c < -.5: return 4, 'is seen from behind'
    for k in pos:
        if k == who or k not in talk: continue
        o = pos[k]; dq, do = math.dist(cam.p[:2], (q.x, q.y)), math.dist(cam.p[:2], (o.x, o.y))
        if 30 < do < dq - 20 and abs(cam.see(o.x, o.y, z + 160)[0] - cam.see(q.x, q.y, z + 160)[0]) * 12.445 / cam.focal * dq < 14 * (1 + dq / do): return 6, f'stands behind {k}'
    return 0, ''


def seated(stages, i):
    """The players sit in a car when this scene begins: no mark may take them out of it."""
    if stages[i].get('teleport'): return False
    for x in reversed(stages[:i]):
        if x.get('teleport') or x.get('onFoot') or x['type'] in ('interact', 'collect', 'sneak', 'hold_up', 'rescue', 'defend', 'survive', 'buy', 'plant', 'photograph', 'rob', 'eliminate', 'arm_wrestle') and not x.get('inVehicle') or x['type'] == 'cutscene' and x.get('place'): return False
        if x.get('inVehicle') or x['type'] in ('enter', 'steal', 'race') or x['type'] == 'deliver' and x.get('vehicle'): return True
    return False


class Scene:
    def __init__(s, W, m, i, st, rows):
        s.W, s.m, s.i, s.st, s.rows = W, m, i, st, rows; actors, here = rows[0][4], rows[0][5]; s.marks = {q['key']: q for q in st.get('place') or []}; s.spawn = {}; ever = {}
        for n, x in enumerate(m['stages'][:i + 1]):
            for q in (m.get('spawn') or [] if n == 0 else []) + (x.get('spawn') or []):
                s.spawn[q['key']] = ever[q['key']] = (q, n)
                for k in range(q.get('count') or 0): s.spawn[f"{q['key']}_{k}"] = (q, n)
            if n < i and x.get('key') in s.spawn and x['type'] in ('escort', 'follow', 'chase', 'rescue'): s.spawn.pop(x['key'], None)
        s.cars = []; gone = {k for x in m['stages'][:i + 1] for k in x.get('remove') or []}
        for k, (q, n) in s.spawn.items():
            o = actors.get(k)
            if q['type'] == 'vehicle' and o and k not in gone and q.get('behavior') != 'drive' and not any(x.get('vehicle') == k or x.get('key') == k for x in m['stages'][n:i]): a = math.pi - q['heading'] if isinstance(q.get('heading'), (int, float)) else 0; s.cars.append((k, o.x, o.y, level(W, o), math.cos(a), math.sin(a)))
        a0 = rows[0][3]['cam'].get('at'); s.first = mp.resolve(W, a0, actors) if not (isinstance(a0, dict) and a0.get('spawn')) else None; s.first = s.first or here
        s.vehicle = any(isinstance(p, dict) and p.get('spawn') in s.spawn and s.spawn[p['spawn']][0]['type'] == 'vehicle' for r in rows for p in (r[3]['cam'].get('at'), r[3]['cam'].get('look')))
        s.pos = {}; s.facing = {}; s.free = []; s.talk = []; s.look = []; s.seated = seated(m['stages'], i)
        # "clyde_home" and "bean_clyde" are Clyde: whoever plays him is that actor, and nobody else may be put beside them.
        s.alias = {q[0]['preset']: k for k, q in ever.items() if q[0].get('preset') in FACES and q[0]['type'] == 'ped' and k != q[0]['preset'] and not any(k in (x.get('remove') or []) for x in m['stages'][q[1] + 1:i + 1])}
        for r in rows:
            for l in r[3].get('lines') or []:
                if l[0] not in s.talk and (l[0] in FACES or l[0] in s.spawn and s.spawn[l[0]][0]['type'] == 'ped'): s.talk.append(l[0])
        for r in rows:
            for p in (r[3]['cam'].get('at'), r[3]['cam'].get('look')):
                if isinstance(p, dict) and p.get('spawn') and p['spawn'] not in s.talk + s.look: s.look.append(p['spawn'])
        for k in s.talk + s.look:
            still = k in s.spawn and (s.spawn[k][0].get('behavior') != 'follow' or s.spawn[k][1] == i)
            if k in s.alias and k not in s.spawn: s.pos[k] = actors.get(s.alias[k])
            elif k in s.marks and s.marks[k].get('at') or still and k in actors: s.pos[k] = actors.get(k)
            elif k in FACES and not s.seated: s.free.append(k)
            if s.pos.get(k) is None: s.pos.pop(k, None)
        near = s.first or next(iter(s.pos.values()), None)
        for k in list(s.pos):
            if near and k not in s.marks and math.dist((s.pos[k].x, s.pos[k].y), (near.x, near.y)) > 6000: del s.pos[k]
        s.base = next((s.pos[k] for k in s.talk + s.look if k in s.pos), None) or s.first
        for k, q in s.marks.items():
            f = q.get('face'); p = s.pos.get(f['spawn']) if isinstance(f, dict) and f.get('spawn') else mp.resolve(W, f, actors) if f else None; p = p or s.first
            if p and k in s.pos: s.facing[k] = (p.x, p.y)
    def spots(s, n):
        """The two ends of a shot: what the camera hangs on and what it looks at."""
        c = s.rows[n][3]['cam']; out = []; look = c.get('look') or c.get('at')
        for p in (c.get('at'), look): out.append(s.pos.get(p['spawn']) if isinstance(p, dict) and p.get('spawn') and not p.get('dx') and not p.get('dz') else mp.resolve(s.W, p, {**s.rows[n][4], **s.pos}) if p else None)
        return (*out, isinstance(look, dict) and look.get('spawn') in s.pos and (look['spawn'] in FACES or s.spawn.get(look['spawn'], ({'type': 'ped'},))[0]['type'] == 'ped'))
    def camera(s, n, f=None, k=0.):
        a, b, face = s.spots(n)
        if a is None or b is None or math.dist((a.x, a.y), (b.x, b.y)) > 20000: return None
        c = s.rows[n][3]['cam']; return Camera(s.W, a, b, c, f or c.get('from') or [0, 2, 5], face, k)
    def shot(s, n, f=None):
        """(points, [words]) of one shot, at its beginning or its end, whichever is worse."""
        c = s.rows[n][3]; who = [k for k in dict.fromkeys(l[0] for l in c.get('lines') or []) if k in s.pos]; worst = (0, [])
        for k in (0., 1.) if c['cam'].get('move') else (0.,):
            cam = s.camera(n, f, k)
            if cam is None: return 0, []
            wide = n == 0 and not s.spots(n)[2] and len(who) == 1      # a view of the place while one person tells: the voice is enough
            words = [f'{cam.wall} is in the way'] if cam.share < .6 else []; points = 9 * len(words)
            for w in who:
                p, t = (0, '') if wide else judge(s.W, cam, w, s.pos, s.facing, s.talk, s.cars); points += p
                if p: words.append(f'{w} {t}')
            if points > worst[0]: worst = (points, words)
        return worst
    def side(s, n, f=None):
        """On which side of the two who talk the camera stands: -1, 0 or 1."""
        T = [k for k in s.talk if k in s.pos][:2]; cam = s.camera(n, f)
        if len(T) < 2 or cam is None: return 0
        a, b = s.pos[T[0]], s.pos[T[1]]; ux, uy = b.x - a.x, b.y - a.y; vx, vy = cam.p[0] - (a.x + b.x) / 2, cam.p[1] - (a.y + b.y) / 2; c = (ux * vy - uy * vx) / max(1, math.hypot(ux, uy) * math.hypot(vx, vy))
        return 0 if abs(c) < .25 or math.hypot(vx, vy) > 1500 or math.hypot(ux, uy) < 50 else 1 if c > 0 else -1
    def jumps(s): q = [v for v in (s.side(n) for n in range(len(s.rows))) if v]; return 3 * sum(a != b for a, b in zip(q, q[1:]))
    def total(s): return sum(s.shot(n)[0] for n in range(len(s.rows))) + s.jumps()
    def put(s, x, y, like):
        """A spot where the game would really leave somebody, or None."""
        W = s.W
        if like.house is not None and like.slot in ('in', 'mark'):
            h = like.house; u, v = h.local(x, y); lu, lv = h.local(like.x, like.y); room = lambda a, b: next((q for q in h.b.get('rooms', []) if q['l'] == 0 and q['x0'] <= a <= q['x1'] and q['y0'] <= b <= q['y1']), None)
            if not h.b.get('loc') or max(abs(u), abs(v)) > 1490 or h.outside(x, y) > -60 or room(u, v) is not room(lu, lv) or W.furniture(h, x, y, 60, 30): return None
            p = dict(x=round(y / 100, 2), z=round(-x / 100, 2), indoor=True, ref=['in', h.b['loc'], round(v / 100, 1), round(u / 100, 1)])
        else:
            if W.house(x, y, 60) or W.water(x, y)[0] > 5 or W.slope(x, y) > 30 or W.thing(x, y, 40) or W.tree(x, y, 40) or abs(W.at(x, y) - W.at(like.x, like.y)) > 90: return None
            p = dict(x=round(y / 100, 1), z=round(-x / 100, 1))
        q = mp.resolve(W, p, {}); return (p, q) if q and math.dist((q.x, q.y), (x, y)) < 25 else None


def mend(s):
    """Marks for known faces who have none, then cameras. Returns (marks, cameras)."""
    marks, cams, faces, rows = [], [], {}, []
    if s.base is None or s.seated: return marks, cams
    for k in s.free:
        partner = next((s.pos[o] for o in s.talk + s.look if o in s.pos), None); best = None; like = partner or s.base
        for r in (110, 140, 180, 240) if partner else (0, 100, 200, 350):
            for a in range(0, 360, 20 if r else 360):
                x, y = like.x + r * math.cos(math.radians(a)), like.y + r * math.sin(math.radians(a)); got = s.put(x, y, like)
                if not got or any(math.dist((o.x, o.y), (x, y)) < 85 for o in s.pos.values()): continue
                s.pos[k] = got[1]; cam = None if partner else s.camera(0); s.facing[k] = (partner.x, partner.y) if partner else tuple(cam.p[:2]) if cam else (x + 100, y); lent = [o for o in s.talk if o != k and o in s.pos and o not in s.facing]
                for o in lent: s.facing[o] = (x, y)
                cost = s.total() + abs(r - 140) / 200
                for o in lent: del s.facing[o]
                if best is None or cost < best[0]: best = (cost, got, s.facing[k])
                del s.pos[k], s.facing[k]
        if best: s.pos[k] = best[1][1]; s.facing[k] = best[2]; marks.append([k, best[1][0]])
    new = [q[0] for q in marks]; kind = lambda k: s.spawn.get(k, ({'type': 'ped', 'behavior': 'idle'},))[0]
    for k in s.talk + s.look:      # everybody who talks looks at somebody
        if k not in s.pos or k in s.marks or k in s.alias and k not in s.spawn or k not in new and (kind(k).get('behavior', 'idle') in STILL or kind(k)['type'] != 'ped'): continue
        o = next((o for o in s.talk + s.look if o != k and o in s.pos and kind(o)['type'] == 'ped'), None)
        if not o: continue
        got = None if k in new else s.put(s.pos[k].x, s.pos[k].y, s.pos[k])
        if k in new or got: faces[k] = o; s.facing[k] = (s.pos[o].x, s.pos[o].y)
        if got: marks.append([k, got[0]])
    for k, p in marks: rows.append({'key': k, 'at': p, 'face': {'spawn': faces[k]} if k in faces else dict(x=round(s.facing[k][1] / 100, 1), z=round(-s.facing[k][0] / 100, 1))})
    want = collections.Counter(v for v in (s.side(n) for n in range(len(s.rows))) if v).most_common(1); want = want[0][0] if want else 0
    for n in range(len(s.rows)):
        now = s.shot(n)[0] + (3 if want and s.side(n) == -want else 0)
        if now < 3: continue
        c = s.rows[n][3]['cam']; f = c.get('from') or [0, 2, 5]; d = math.hypot(f[0], f[2]); a0 = math.atan2(f[2], f[0]); best = (now, None); tries = []
        for turn in range(0, 181, 15):
            for sign in ((1, -1) if turn else (1,)):
                for size in (1, .8, .6, .45, .3, 1.3, 1.7, 2.2):
                    for up in (0, -.4, .5, 1.4): tries.append((turn / 60 + abs(math.log(size)) * .8 + abs(up) * .4, turn * sign, size, up))
        for cost, turn, size, up in sorted(tries):
            if cost >= best[0]: break
            if d * size < 1 or f[1] + up < .5: continue
            g = [round(d * size * math.cos(a0 + math.radians(turn)), 1), round(f[1] + up, 2), round(d * size * math.sin(a0 + math.radians(turn)), 1)]; v = s.shot(n, g)[0] + cost + (3 if want and s.side(n, g) == -want else 0)
            if v < best[0]: best = (v, g)
        if best[1] and best[0] < now - 1.5: cams.append([n, f, best[1]]); c['from'] = best[1]
    return rows, cams


def scenes(W, only=None):
    mp.shown.clear(); mp.missions(W, lambda *a: None); by = collections.OrderedDict()
    for r in mp.shown:
        if (not only or r[0]['id'] in only or f"{r[0]['id']}:{r[1]}" in only) and r[0]['id'] != 'gv_opening' and not r[0]['id'].startswith(('sm_mystery', 'sm_showbiz', 'bk_')): by.setdefault((r[0]['id'], r[1]), []).append(r)
    return [Scene(W, q[0][0], q[0][1], q[0][0]['stages'][q[0][1]], q) for q in by.values()]


# ---------------------------------------------------------------- drawings
SHIRTS = ['#b5442e', '#2f5d8a', '#4c7a3d', '#8a5a9c', '#b58a2e', '#3d7a78', '#7a4a3d', '#555']
def draw(s, n, w=640):
    """One shot: houses, walls and things as boxes, people as figures."""
    from PIL import Image, ImageDraw
    W = s.W; h = int(w * 14 / 24.89); im = Image.new('RGB', (w, h), '#c9d6de'); d = ImageDraw.Draw(im); cam = s.camera(n, k=.5)
    if cam is None: d.text((10, 10), 'only known while playing', fill='black'); return im
    def face(pts, fill, line='#555'):
        P = [cam.raw(*p) for p in pts]; Q = []
        for a, b in zip(P, P[1:] + P[:1]):
            if a[2] >= 20: Q.append(a)
            if (a[2] >= 20) != (b[2] >= 20): t = (20 - a[2]) / (b[2] - a[2]); Q.append([a[k] + (b[k] - a[k]) * t for k in range(3)])
        if len(Q) > 2: d.polygon([(w / 2 + q[0] / q[2] * cam.focal / 12.445 * w / 2, h / 2 - q[1] / q[2] * cam.focal / 7 * h / 2) for q in Q], fill=fill, outline=line)
    def box(cx, cy, z, c, q, hx, hy, t, fill):
        P = [(cx + u * c - v * q, cy + u * q + v * c) for u, v in ((-hx, -hy), (hx, -hy), (hx, hy), (-hx, hy))]; sides = [(P[i], P[(i + 1) % 4]) for i in range(4)]
        for i, (a, b) in sorted(enumerate(sides), key=lambda e: -math.dist(cam.p[:2], ((e[1][0][0] + e[1][1][0]) / 2, (e[1][0][1] + e[1][1][1]) / 2))): k = (1, .86, .94, .8)[i]; face([(*a, z), (*b, z), (*b, z + t), (*a, z + t)], tuple(int(v * k) for v in fill))
        face([(*p, z + t) for p in P], tuple(int(v * 1.05) if v < 240 else v for v in fill))
    b = s.spots(n)[1]; g = level(W, b); inside = b.house if b.house is not None and b.slot in ('in', 'mark') else None; R = 60000; face([(cam.p[0] + R * a, cam.p[1] + R * c, g) for a, c in ((-1, -1), (1, -1), (1, 1), (-1, 1))], '#a89a78' if not inside else '#9a7f5e', '#a89a78'); L = []; far = lambda x, y: math.dist(cam.p[:2], (x, y))
    if inside:
        H = inside; u, v = H.local(b.x, b.y); q = next((q for q in H.b.get('rooms', []) if q['l'] == 0 and q['x0'] <= u <= q['x1'] and q['y0'] <= v <= q['y1']), None)
        if q:
            C = [H.world(a, c) for a, c in ((q['x0'], q['y0']), (q['x1'], q['y0']), (q['x1'], q['y1']), (q['x0'], q['y1']))]
            for a, c in zip(C, C[1:] + C[:1]): face([(*a, g), (*c, g), (*c, g + q['h']), (*a, g + q['h'])], '#d9cfb4')
            for e in H.b['doors']:
                if e['l'] == 0 and q['id'] in (e['a'], e['b']): k = e['w'] / 2; A, B = (H.world(e['x'], e['y'] - k), H.world(e['x'], e['y'] + k)) if e['ax'] == 'y' else (H.world(e['x'] - k, e['y']), H.world(e['x'] + k, e['y'])); face([(*A, g), (*B, g), (*B, g + e['h']), (*A, g + e['h'])], '#8d6f4c')
        for name, px, py, pz, a, wd, dp, t in W.items.get(H.id, ()):
            if abs(pz) < 60: X, Y = H.world(px, py); L.append((far(X, Y), lambda X=X, Y=Y, a=a, wd=wd, dp=dp, t=t, pz=pz: box(X, Y, g + pz, math.cos(math.atan2(H.s, H.c) + a), math.sin(math.atan2(H.s, H.c) + a), dp / 2, wd / 2, t, (150, 120, 90))))
    else:
        for H in W.houses:
            if far(H.x, H.y) < 32000 and H is not inside: L.append((max(0, far(H.x, H.y) - min(H.hx, H.hy)), lambda H=H: box(H.x, H.y, H.z, H.c, H.s, H.hx, H.hy, H.h, (196, 176, 150))))
        for cell in W.things.values():
            for name, px, py, c, q, hx, hy, t in cell:
                if far(px, py) < 12000: L.append((far(px, py), lambda px=px, py=py, c=c, q=q, hx=hx, hy=hy, t=t: box(px, py, W.at(px, py), c, q, hx, hy, t, (140, 140, 130))))
        for x, y, r in W.T:
            if far(x, y) < 15000: L.append((far(x, y), lambda x=x, y=y, r=r: (box(x, y, W.at(x, y), 1, 0, r, r, 500, (96, 76, 56)), box(x, y, W.at(x, y) + 350, 1, 0, 220, 220, 420, (104, 128, 84)))))
    for key, (q, _) in s.spawn.items():
        o = s.rows[n][4].get(key)
        if o and q['type'] == 'vehicle' and far(o.x, o.y) < 15000:
            a = math.pi - q['heading'] if isinstance(q.get('heading'), (int, float)) else 0; L.append((far(o.x, o.y), lambda o=o, a=a: (box(o.x, o.y, level(W, o) + 30, math.cos(a), math.sin(a), 210, 80, 60, (60, 60, 70)), box(o.x, o.y, level(W, o) + 90, math.cos(a), math.sin(a), 110, 72, 75, (80, 80, 92)))))
    says = {l[0] for l in s.rows[n][3].get('lines') or []}
    def figure(k, o, i):
        z = level(W, o); tall = 162 if k in ('bonnie', 'blanche', 'emma', 'cumie') else 176; T, S0, F = cam.see(o.x, o.y, z + tall), cam.see(o.x, o.y, z + tall - 30), cam.see(o.x, o.y, z)
        if T[2] < 30: return
        X = lambda v: w / 2 + v * w / 2; Y = lambda v: h / 2 - v * h / 2; px = 24 * cam.focal / 12.445 / T[2] * w / 2; r = max(1.5, (Y(S0[1]) - Y(T[1])) / 2.4); cx = X(T[0]); d.rounded_rectangle([cx - px, Y(S0[1]), cx + px, max(Y(S0[1]) + 2, Y(F[1]))], radius=min(px, 14), fill=SHIRTS[i % 8], outline='black' if k not in says else '#fff', width=1 if k not in says else 2); d.ellipse([cx - r, Y(T[1]), cx + r, Y(T[1]) + 2 * r], fill='#e8c6a0', outline='black')
        f = s.facing.get(k)
        if f:
            a = (f[0] - o.x, f[1] - o.y); m = max(1, math.hypot(*a)); side = (a[0] * cam.r[0] + a[1] * cam.r[1]) / m; front = -(a[0] * cam.f[0] + a[1] * cam.f[1]) / m
            if front > -.2: d.ellipse([cx + side * r * .7 - r * .18, Y(T[1]) + r * .8, cx + side * r * .7 + r * .18, Y(T[1]) + r * 1.15], fill='black')
        d.text((cx - 14, max(2, Y(T[1]) - 13)), k[:12], fill='black')
    names = [k for k in dict.fromkeys(s.talk + s.look) if not (k in s.alias and k not in s.spawn)]
    for q in (s.st.get('spawn') or []) + [x for x in s.marks.values() if x['key'] not in s.pos]:      # extras
        o = s.rows[n][4].get(q['key'])
        if o and q['key'] not in names and s.spawn.get(q['key'], (q,))[0].get('type', 'ped') == 'ped' and far(o.x, o.y) < 15000:
            for k in range(max(1, q.get('count') or 1)): v = mp.Spot(o.x + 90 * (k % 3), o.y + 110 * (k // 3 + k % 2), o.slot, o.house); L.append((far(v.x, v.y), lambda v=v: figure('', v, 7)))
    for i, k in enumerate(names):
        if k in s.pos and s.spawn.get(k, ({'type': 'ped'},))[0]['type'] == 'ped': L.append((far(s.pos[k].x, s.pos[k].y), lambda k=k, i=i: figure(k, s.pos[k], i)))
    for _, f in sorted(L, key=lambda q: -q[0]): f()
    return im


def sheet(W, S):
    from PIL import Image, ImageDraw
    import textwrap
    folder = os.path.join(mp.ROOT, 'docs', 'unreal', 'shots', 'art')
    for s in S:
        w, h, cap, cols = 640, 360, 78, min(3, len(s.rows)); rows = -(-len(s.rows) // cols); im = Image.new('RGB', (cols * w, rows * (h + cap) + 28), 'white'); d = ImageDraw.Draw(im); d.text((8, 8), f"{s.m['title']}   {s.m['id']}, stage {s.i}", fill='black')
        for n in range(len(s.rows)):
            x, y = n % cols * w, n // cols * (h + cap) + 28; im.paste(draw(s, n, w), (x, y)); p, t = s.shot(n); c = s.rows[n][3]; said = '  '.join(f'{l[0]}: {l[1]}' for l in c.get('lines') or []) or '(nobody speaks)'
            d.text((x + 6, y + h + 2), f"{n + 1}  {c['cam'].get('fov', 40)} degrees, {c.get('dur', 4)} s   " + '; '.join(t), fill='#a00' if p else '#333'); [d.text((x + 6, y + h + 16 + 13 * k), q, fill='black') for k, q in enumerate(textwrap.wrap(said, 104)[:4])]
        p = os.path.join(folder, f"scenes_{s.m['id']}_{s.i}.jpg"); im.save(p, quality=82); print(p)
    return 0


def main():
    arg = lambda k: next((a[len(k) + 3:] for a in sys.argv if a.startswith(f'--{k}=')), None); only = (arg('id') or arg('sheet') or '').split(',') if arg('id') or arg('sheet') else None; W = mp.World(False); S = scenes(W, only); S.sort(key=lambda s: s.m['kind'] != 'story')
    if '--write' in sys.argv:
        old = json.loads(open(OUT, encoding='utf-8').read().split('STAGING=')[1].rstrip().rstrip(';')) if os.path.exists(OUT) else {}; n = [0, 0]
        for s in S:
            marks, cams = mend(s) if only or not s.vehicle else ([], [])
            if not marks and not cams: continue
            e = old.setdefault(s.m['id'], {}).setdefault(str(s.i), {'place': [], 'cams': []}); n[0] += len(marks); n[1] += len(cams); have = {q['key'] for q in marks}; e['place'] = [q for q in e['place'] if q['key'] not in have] + marks
            for k, f, g in cams:
                r = next((r for r in e['cams'] if r[0] == k and r[2] == f), None)
                if r: r[2] = g
                else: e['cams'].append([k, f, g])
        with open(OUT, 'w', encoding='utf-8') as f:
            f.write('// Written by tools/mission-scenes.py --write. mission: {stage: {place: marks for people who had none, cams: [[shot, where the author hung the camera, where it hangs now], ...]}}. Not by hand: delete an entry to try again.\n')
            f.write('export const STAGING=' + json.dumps(old, separators=(',', ':')) + ';\n')
        print(n[0], 'marks,', n[1], 'cameras'); return 0
    if arg('sheet'): return sheet(W, S)
    bad = count = loose = 0
    for s in S:
        lines = []; none = [k for k in s.free if k in s.talk]; loose += len(none)
        for n in range(len(s.rows)):
            count += 1; p, w = s.shot(n) if not s.seated else (0, [])
            if p: lines.append(f'  shot {n + 1}: ' + '; '.join(w)); bad += 1
        if s.jumps(): lines.append('  the camera jumps over the line between the two who talk')
        if none: lines.append('  no mark for ' + ', '.join(none))
        if lines and (s.m['kind'] == 'story' or only or '--all' in sys.argv): print(s.m['id'], s.i, '(in or around a car)' if s.vehicle else ''); print('\n'.join(lines))
    print(f'{len(S)} scenes, {count} shots, {bad} with something wrong, {loose} speakers without a mark'); return 0


if __name__ == '__main__': sys.exit(main())
