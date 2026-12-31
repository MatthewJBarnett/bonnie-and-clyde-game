"""Puts the brands on the map: which picture hangs where, and what it says later.

    python3 tools/worldgen/brands.py                 checks and writes Content/Data/brand_placements.json; about 3 minutes, no Unreal
    python3 tools/worldgen/brands.py --map           also docs/unreal/shots/art/brand_map.jpg and brand_streets.jpg

Run it again after a new map, new names (src/content/brands/_assign.mjs) or new pictures (assets-src/brands, brands_art.py). The same input gives the same file.
Reads the plan of all buildings (bc/world_buildings_*.py), the roads and the ground. The editor side is bc/brands.py; the format is described in docs/unreal/brands.md."""
import collections
import json
import math
import os
import re
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from brands_kit import ART, DATA, REGION, ROOT, Art, World, compile_, inside, lots_, quad, read, rot, seeded  # noqa: E402,F401

# No jokes, no advertising: Sailes Road, Dove Road, and the farm where the mail driver lies forty steps from his truck. x north, y east; radius.
SOLEMN = [('ambush_site', 0, 0, 260), ('grapevine_road', 0, 0, 150), ('dust_farm', -34, 34, 75)]
SOLEMN_ROADS = ('Sailes Road', 'Dove Road')
# The records that belong there and are drawn plainly.
PLAIN = {'mark:grape_flowers', 'mark:count_two', 'mark:sod_house', 'mark:sod_house_two'}
# Two of the same picture are never closer than this outdoors, metres.
APART = 130.0
FAR, STREET, SMALL, INSIDE = 'far', 'street', 'small', 'inside'
WALLS = ('brick', 'stone', 'stucco', 'corr', 'clap', 'shack')
TRADE = {'lobby': 'hotel', 'speakeasy': 'bar', 'dancehall': 'bar', 'mercantile': 'general', 'fence': 'pawn', 'safehouse': 'home', 'mill': 'warehouse', 'market': 'grocery'}


def use_of(b):
    use = str(b.spec.get('use') or 'home')
    return TRADE.get(use, use)


def turned(yaw):
    a = math.radians(yaw)
    return math.cos(a), math.sin(a)


class Map:
    def __init__(self):
        self.w, self.art = World(), Art()
        self.bible = {r['id']: r for r in read(DATA, 'brands.json')}
        self.brand = {i: r for i, r in self.bible.items() if r['record'] == 'brand'}
        self.names = {n['id']: n for n in read(DATA, 'building_names.json')}
        self.rows, self.boxes, self.models, self.changing = [], [], [], []
        self.replaced = collections.defaultdict(list)
        self.by_art = collections.defaultdict(list)
        self.outdoor = collections.defaultdict(list)
        self.used_ground = collections.defaultdict(list)
        self.notes, self.count = [], collections.Counter()
        self.spots, self.undrawn = set(), set()
        self.solemn = []
        for place, dx, dy, r in SOLEMN:
            l = self.w.places[place]
            self.solemn.append((l['ux'] / 100 + dx, l['uy'] / 100 + dy, r))

    # --- putting things down -----------------------------------------------------------------------------------------------------
    def grave(self, x, y):
        return any(math.hypot(x - a, y - b) < r for a, b, r in self.solemn)

    def alone(self, art, x, y, apart=APART):
        """No other copy within sight."""
        return all(math.hypot(x - a, y - b) >= apart for a, b in self.by_art[art])

    def put(self, art, at, w, h, kind, layer, town, b=None, d=0.4, apart=APART, pitch=0.0, roll=0.0, read=True, group=None, plain=False):
        """at = x, y, z, yaw of the middle of the back; w, h in metres, d in centimetres. False when a copy is near or the place is one of grief."""
        x, y, z, yaw = at
        if art not in self.art.all:
            self.undrawn.add(art)
            return False
        if (self.grave(x, y) and not plain) or (apart and not self.alone(art, x, y, apart)):
            return False
        self.by_art[art].append((x, y))
        row = dict(a=art, x=x, y=y, z=z, yaw=yaw % 360, w=w, h=h, d=d / 100, k=kind, l=layer, t=town or 'country', p=pitch, r=roll)
        if b is not None:
            row['b'] = b.id
        if group:
            row['g'] = group
        self.rows.append(row)
        self.count[kind] += 1
        if read and layer != INSIDE:
            self.outdoor[int(x // 40), int(y // 40)].append(row)
        return row

    def spot(self, name, states, at, w, h, kind, layer, town, b=None, d=0.4, rotate=0, read=True, plain=False, place=None):
        """A sign that changes. states: [(when, art or None)]; the last one that holds is showing. All must fit w x h; each keeps its own shape."""
        x, y, z, yaw = at
        if self.grave(x, y) and not plain:
            return False
        out = []
        for when, art in states:
            s = dict(when=when)
            if art and art not in self.art.all:
                self.undrawn.add(art)
                art = None
            if art:
                m = self.art[art]['m']
                k = min(w / m[0], h / m[1])
                s.update(a=art, w=m[0] * k, h=m[1] * k)
            out.append(s)
        base, n = name, 2
        while name in self.spots:
            name, n = '%s_%d' % (base, n), n + 1
        self.spots.add(name)
        row = dict(id=name, x=x, y=y, z=z, yaw=yaw % 360, w=w, h=h, d=d / 100, k=kind, l=layer, t=town or 'country', states=out, p=0.0, r=0.0)
        if rotate:
            row['rotate'] = rotate
        if place:
            row['place'] = place
        if b is not None:
            row['b'] = b.id
        self.changing.append(row)
        self.count[kind] += 1
        if read and layer != INSIDE:
            self.outdoor[int(x // 40), int(y // 40)].append(row)
        return row

    def box(self, mat, x, y, z, yaw, sx, sy, sz, layer=STREET, tint=None, pitch=0.0, town=None):
        """A plain piece of wood or iron: middle, size along its own axes."""
        self.boxes.append(dict(m=mat, x=x, y=y, z=z, yaw=yaw % 360, s=(sx, sy, sz), l=layer, tint=tint, p=pitch, t=town or 'country'))

    def post(self, x, y, top, town, thick=0.09, tint=None, mat='rawwood'):
        g = self.w.height(x, y)
        self.box(mat, x, y, (g - 0.4 + top) / 2, 0, thick, thick, top - g + 0.4, STREET, tint, town=town)

    def standing(self, x, y, yaw, w, h, low, town, posts=2, thick=0.09, back=True, mat='rawwood', tint=None, layer=STREET):
        """Posts and a board for a sign of its own. Returns the place of the picture."""
        c, s = turned(yaw)
        g = max(self.w.height(x - s * q * w / 2, y + c * q * w / 2) for q in (-1, 0, 1))
        z = g + low + h / 2
        for q in ((0,) if posts == 1 else (-0.42, 0.42)):
            self.post(x - s * q * w - c * 0.05, y + c * q * w - s * 0.05, z + h / 2 + (0.06 if posts == 2 else -0.05), town, thick, tint, mat)
        if back:
            self.box(mat, x + c * 0.01, y + s * 0.01, z, yaw, 0.03, w, h, layer, tint, town=town)
        self.used_ground[int(x // 40), int(y // 40)].append((x, y, w / 2 + 0.4))
        return x + c * 0.03, y + s * 0.03, z, yaw

    def clear_ground(self, x, y, r, trees=True):
        i, j = int(x // 40), int(y // 40)
        if any(math.hypot(x - a, y - b) < r + q for p in (-1, 0, 1) for s in (-1, 0, 1) for a, b, q in self.used_ground.get((i + p, j + s), ())):
            return False
        return not self.grave(x, y) and self.w.open_ground(x, y, r, trees)

    def choose(self, arts, x, y, rnd, apart=APART):
        """The least used picture that has no copy in sight."""
        arts = [a for a in arts if a in self.art.all]
        rnd.shuffle(arts)
        arts.sort(key=lambda a: len(self.by_art[a]))
        return next((a for a in arts if self.alone(a, x, y, apart)), None)

    def fits_here(self, name, town):
        """A brand is sold here."""
        r = self.brand.get(self.art[name].get('brand') or name.partition(':')[2].partition(':')[0].partition('.')[0]) or self.art[name]
        return r.get('region', 'all') in ('all', REGION.get(town, r.get('region', 'all')))

    def region(self, town, x, y):
        if town in REGION:
            return REGION[town]
        t = min((l for l in self.w.places.values() if l['type'] == 'town'), key=lambda l: math.hypot(l['ux'] / 100 - x, l['uy'] / 100 - y))
        return REGION[t['id']]


# ---------------------------------------------------------------- the fronts, sides and backs of buildings
def films(m, x, y):
    """Forty films in the order they came out, every fifth on one wall, so that five neighbours never show the same."""
    order = sorted(m.art.names('film:'), key=lambda f: (m.art[f]['released'], f))
    near = {o for a, b, o in m.film_spots if math.hypot(a - x, b - y) < APART}
    o = next((i for i in range(5) if i not in near), None)
    if o is None:
        return None
    m.film_spots.append((x, y, o))
    row = order[o::5]
    return [({}, row[0])] + [(dict([('from', m.art[f]['released'])]), f) for f in row[1:]]


def campaign(m, town, region, x, y):
    """The election posters of a town, one after another. Two that stand close show different men."""
    own = [e for e in m.art.names('election:') if m.art[e].get('town') == town or (not m.art[e].get('town') and m.art[e].get('region') == region)]
    own = [e for e in own if m.alone(e, x, y, 90)]
    early = [e for e in own if not (m.art[e].get('when') or {}).get('from')]
    if not early:
        return None
    first = min(early, key=lambda e: (len(m.by_art[e]), e))
    after = sorted((e for e in own if (m.art[e].get('when') or {}).get('from')), key=lambda e: (m.art[e]['when']['from'], len(m.by_art[e])))
    states, last = [((m.art[first].get('when') or {}), first)], ''
    for e in after:
        if m.art[e]['when']['from'] > last:
            states.append((m.art[e]['when'], e))
            last = m.art[e]['when']['from']
    for _, e in states:
        m.by_art[e].append((x, y))
    return states


def seen_from_street(m, wall, u, z):
    """Metres to the nearest street from which this piece of wall is seen, or None."""
    x, y, wz, yaw = wall.at(u, z, 0.3)
    nx, ny = turned(yaw)
    best = None
    i, j = int(x // 40), int(y // 40)
    for a in (-1, 0, 1):
        for c in (-1, 0, 1):
            for p, q, _, e in m.w.seg.get((i + a, j + c), ()):
                dx, dy = p[0] - x, p[1] - y
                n = math.hypot(dx, dy)
                if n < 60 and dx * nx + dy * ny > 0.35 * n and (best is None or n < best) and m.w.sees(p[0], p[1], p[2] + 1.6, x, y, wz):
                    best = n
    return best


def outside(m, b):
    """What hangs on one ordinary or named building, apart from its own name."""
    town = b.lot['town'] or 'country'
    use = use_of(b)
    rnd = seeded('brands', b.id)
    walls = m.w.walls(b)
    region = m.region(b.lot['town'], b.x, b.y)
    named = m.names.get(b.id) or {}
    shop = use not in ('home', 'privy', 'shed', 'barn', 'ruin', 'church', 'house', 'camp', 'ranch', 'cave', 'still')
    main = '.' not in b.id
    if m.grave(b.x, b.y):
        return
    name = (named['text'] + ('|' + named['sub'] if named.get('sub') else '')) if named else ''
    front = walls['f']
    door = next((d for d in b.plan.doors if d.get('main')), None)
    du = door['y'] if door else 0.0

    if named.get('surface') == 'door':
        if use == 'privy':
            x, y = b.world(0.64, 0)
            m.put('privy:' + name, (x, y, b.z + b.plinth + 1.45, b.yaw), 0.62, 0.31, 'privy', SMALL, town, b, apart=0)
        else:
            for side in 'flrb':
                f = walls[side].fit(0.9, 0.45, 1.2, 1.9, rnd, du if side == 'f' else None)
                if f:
                    m.put('privy:' + name, walls[side].at(*f, 0.004), 0.9, 0.45, 'shed', SMALL, town, b, apart=0)
                    break
    if use == 'home' and named.get('surface') == 'mailbox':
        box = next((p for p in m.w.props if p['lot'] == b.lot['id'] and p['n'] == 'mailbox'), None)
        if box and main:
            c, s = turned(box['yaw'])
            m.put('mailbox:' + named['text'], (box['x'] + c * 0.232, box['y'] + s * 0.232, box['z'] + 0.62, box['yaw']), 0.4, 0.1, 'mailbox', SMALL, town, b, d=0.3, apart=0)
        else:
            f = front.fit(0.5, 0.2, 1.35, 1.6, rnd, du + 0.9)
            if f:
                m.put('mailbox:' + named['text'], front.at(*f, 0.004), 0.44, 0.11, 'mailbox', SMALL, town, b, d=0.3, apart=0)
        if named.get('gate') and main:
            lot, c = b.lot, turned(b.lot['yaw'])
            for v in (1.9, -1.9, 2.9, -2.9, 3.8, -3.8):
                for out in (0.35, 0.1, 0.8):
                    x, y = lot['x'] + c[0] * (lot['d'] / 2 + out) - c[1] * v, lot['y'] + c[1] * (lot['d'] / 2 + out) + c[0] * v
                    if m.clear_ground(x, y, 0.45, False):
                        'gate:' + named['gate'] in m.art.all and m.put('gate:' + named['gate'], m.standing(x, y, lot['yaw'], 1.25, 0.23, 0.75, town, thick=0.06), 1.25, 0.23, 'gate', SMALL, town, b, apart=0)
                        break
                else:
                    continue
                break
    if named.get('surface') == 'barn' or (use == 'barn' and rnd.random() < 0.55):
        barn(m, b, walls, named, rnd, town)
    if b.spec.get('boarded') and shop:
        f = front.fit(0.5, 0.7, 0.9, 1.5, rnd)
        states = campaign(m, b.lot['town'], region, b.x, b.y) if f else None
        if states:
            front.block(f[0] - 0.25, f[0] + 0.25, f[1] - 0.35, f[1] + 0.35, 0.1)
            m.spot('vote_' + b.id, states, front.at(*f, 0.004), 0.5, 0.7, 'election', STREET, town, b)

    # Old advertisements high on bare walls.
    # The low corner houses of Grapevine too: from where the game begins one saw nothing but their long bare sides.
    low = b.lot['town'] == 'grapevine' and b.plan.top > 3.2 and shop
    if b.spec.get('wall') in ('brick', 'stucco') and (b.plan.top > 5.5 or low) and b.w > 5:
        for side in rnd.sample('lrb', 3):
            for size in (5.0, 4.0, 3.2, 2.6) + ((2.2, 1.8, 1.5) if low else ()):
                f = walls[side].fit(size, size, 0.5 if low else 1.8, 26, rnd, step=0.25 if low else 0.5)
                if f:
                    far = seen_from_street(m, walls[side], *f)
                    at = walls[side].at(*f, 0.004)
                    ghost = far and m.choose([g for g in m.art.names('ghost:') if m.fits_here(g, b.lot['town']) and g != 'ghost:almost'], at[0], at[1], rnd, 220)
                    if ghost and (low or rnd.random() < 0.75):
                        m.put(ghost, at, size, size, 'ghost', FAR, town, b, apart=0)
                        walls[side].block(f[0] - size / 2, f[0] + size / 2, f[1] - size / 2, f[1] + size / 2, 0.3)
                    break
            else:
                continue
            break
    if not shop and use not in ('church', 'barn'):
        return
    # Pasted paper at eye level: films, elections, circuses, handbills.
    for side in 'lrb':
        wall = walls[side]
        for _ in range(3 if b.d > 12 else 2):
            roll = rnd.random()
            f = wall.fit(0.8, 1.15, 0.75, 1.3, rnd)
            if not f:
                break
            far = seen_from_street(m, wall, *f)
            if not far or far > 45:
                break
            at = wall.at(*f, 0.004)
            wall.block(f[0] - 0.4, f[0] + 0.4, f[1] - 0.6, f[1] + 0.6, 0.05)
            if roll < 0.42:
                s = films(m, at[0], at[1])
                if s:
                    m.spot('film_%s_%s' % (b.id, side), s, at, 0.69, 1.03, 'film', STREET, town, b)
                    continue
            if roll < 0.75:
                s = campaign(m, b.lot['town'], region, at[0], at[1])
                if s:
                    m.spot('vote_%s_%s' % (b.id, side), s, at, 0.6, 0.84, 'election', STREET, town, b)
                    continue
            bill = m.choose([q for q in m.art.names('bill:') if m.art[q].get('town') in (None, b.lot['town'])], at[0], at[1], rnd)
            if bill:
                m.put(bill, at, 0.52, 1.09, 'bill', STREET, town, b)
    # A tin plate by the door, a shape on a bracket, cards and gold leaf in the windows.
    if main and shop:
        if rnd.random() < (0.95 if town != 'dallas' else 0.7):
            f = front.fit(0.9, 0.45, 1.3, 2.3, rnd) or front.fit(0.7, 0.35, 1.2, 2.3, rnd)
            if f:
                at = front.at(*f, 0.004)
                tin = m.choose([a for a in m.art.names('enamel:') if m.fits_here(a, b.lot['town'])], at[0], at[1], rnd, 180)
                if tin and front.free(f[0], f[1], 0.7, 0.35):
                    k = 0.9 if front.free(f[0], f[1], 0.9, 0.45) else 0.7
                    front.block(f[0] - k / 2, f[0] + k / 2, f[1] - k / 4, f[1] + k / 4, 0.1)
                    m.put(tin, at, k, k / 2, 'enamel', STREET, town, b, d=0.6)
        bracket(m, b, front, use, named, rnd, town)
        windows(m, b, use, name, rnd, town, region)


BRACKET = dict(shoes='boot', drugs='tooth', hardware='key', tailor='hat', dry='umbrella', cafe='teapot', butcher='ham', jeweler='glasses', feed='hen', pawn='coin', hotel='bed', laundry='hand', office='padlock', bakery='cup', bar='cup')


def bracket(m, b, front, use, named, rnd, town):
    shapes = {n.partition(':')[2] for n in m.art.names('cutout:')}
    shape = {'ott_east': 'burger_left', 'ott_west': 'burger_right', 'noah_umbrellas': 'umbrella'}.get(named.get('brand')) or BRACKET.get(use)
    if shape not in shapes or b.spec.get('awning') or b.spec.get('boarded') or b.spec.get('porch') or rnd.random() < 0.35:
        return
    z = 3.15 if b.plan.floor(0).h > 4 else 2.75
    for u in (front.hi - 0.35, front.lo + 0.35):
        if front.free(u, z, 0.2, 0.9):
            x, y, wz, yaw = front.at(u, z, 0.62)
            if m.put('cutout:' + shape, (x, y, wz, yaw + 90), 0.8, 0.8, 'bracket', STREET, town, b, d=1.2, apart=45):
                c, s = turned(yaw)
                m.box('iron', x - c * 0.1, y - s * 0.1, wz + 0.41, yaw, 1.05, 0.02, 0.02, STREET, town=town)
                front.block(u - 0.1, u + 0.1, z - 0.5, z + 0.5, 0.2)
            return


EAGLE = 'window_card:blue_eagle'
FILM_USES = ('cafe', 'pool', 'bar', 'barber', 'radio', 'shoes', 'dry', 'laundry')
EAGLE_USES = {'grocery', 'store', 'general', 'cafe', 'drugs', 'barber', 'hardware', 'dry', 'shoes', 'tailor', 'radio', 'garage', 'hotel', 'butcher', 'bakery', 'laundry'}


def windows(m, b, use, name, rnd, town, region):
    """Behind the glass of the shop front: the floor of the window is 61 cm up and 65 cm deep."""
    panes = [q for q in b.plan.windows if q['side'] == 'f' and q['level'] == 0]
    if not panes or b.spec.get('boarded'):
        return
    rnd.shuffle(panes)
    hd = b.plan.d / 2

    def glass(q, du, z, out):
        x, y = b.world(hd + out, q['y'] + du)
        return x, y, b.z + b.plinth + z, b.yaw
    leaf = 'window:' + name if 'window:' + name in m.art.all else None
    if leaf:
        q = panes[0]
        k = min(1.0, (q['w'] - 0.3) / 1.6)
        z = 2.15 if q['kind'] == 'shop' else q['z'] + q['h'] * 0.62
        m.put(leaf, glass(q, 0, z, -0.022), 1.6 * k, 0.6 * k, 'gilt', STREET, town, b, d=0.25, apart=0)
    kinds = {use} | ({'store'} if use in ('general', 'grocery', 'hardware', 'dry', 'feed') else set())
    own = [c for c in m.art.names('window_card:') if kinds & set(m.art[c].get('uses', ())) and m.art[c].get('town') in (None, b.lot['town']) and m.art[c].get('region') in (None, 'all', region) and c not in ('window_card:bank_robbed',)]
    own = [c for c in own if c != EAGLE]
    if kinds & EAGLE_USES:
        # The Blue Eagle of 1933 hung in nearly every shop window from the first of August; in the last spring of the story every second one has taken it down.
        # Its own dice, so that everything else in the window stays where it was.
        dice = seeded('eagle', b.id)
        if dice.random() < 0.85:
            q = panes[-1]
            shop = q['kind'] == 'shop'
            until = {} if dice.random() < 0.5 else {'before': '1934-05-01'}
            # Clear of the film posters, which hang on the left, and of the gilt letters in the upper half of a window.
            side = dice.choice((-1, 1))
            at = glass(q, (q['w'] / 2 - 0.34) * (1 if shop and use in FILM_USES else side), 1.62 if shop else q['z'] + q['h'] * 0.3, -0.03)
            m.spot('eagle_' + b.id, [({}, None), ({'from': '1933-08-01', **until}, EAGLE)], at, 0.42, 0.28, 'window_card', SMALL, town, b, place=None)
    n = 0
    for q in panes[:3]:
        shop = q['kind'] == 'shop'
        if n >= (2 if town != 'dallas' else 1) + (len(panes) > 2):
            break
        at = glass(q, (q['w'] / 2 - 0.36) * rnd.choice((-1, 1)), 0.78 if shop else q['z'] + 0.22, -0.09 if shop else -0.075)
        card = m.choose(list(own), at[0], at[1], rnd, 160)
        if card:
            m.put(card, at, 0.42, 0.28, 'window_card', SMALL, town, b, apart=0)
            n += 1
    if panes[0]['kind'] != 'shop':
        return
    q = panes[-1]
    if use in FILM_USES and rnd.random() < 0.4:
        at = glass(q, -0.55, 1.35, -0.06)
        s = films(m, at[0], at[1])
        if s:
            m.spot('film_window_' + b.id, s, at, 0.6, 0.9, 'film', STREET, town, b)
    # Every pane has something behind it that catches the daylight: at noon a window without goods is a brown blank.
    more = seeded('goods', b.id)
    boxes = dict(grocery='can carton', general='can carton tin', drugs='bottle carton tin', feed='can carton', hardware='can tin carton', bakery='carton', parts='can', butcher='can', cafe='bottle carton', bar='bottle packet', dry='carton', shoes='carton', tailor='carton', radio='carton',
                 laundry='carton', barber='bottle tin').get(use)
    for i, p in enumerate(panes):
        if boxes and p['kind'] == 'shop' and (p is not q or use not in ('grocery', 'general', 'drugs', 'feed', 'hardware', 'bakery', 'parts', 'butcher', 'cafe', 'bar')):
            pyramid(m, b, p['y'] + more.choice((-0.35, 0.0, 0.35)), hd - 0.38, 0.61, b.yaw, boxes.split(), more, town, more.choice((3, 4, 5)), SMALL)
    goods = dict(grocery='can carton', general='can carton bottle', drugs='bottle carton tin', feed='can', hardware='can tin', bakery='carton', parts='can', butcher='can', cafe='bottle', bar='packet').get(use)
    if goods:
        pyramid(m, b, q['y'] + 0.45, hd - 0.42, 0.61, b.yaw, goods.split(), rnd, town, 4 if use in ('grocery', 'general', 'drugs') else 3, STREET)


# form of the label: width, height, depth of the thing in metres, round?
FORM = {'carton': (0.13, 0.18, 0.05, None), 'packet': (0.08, 0.115, 0.025, None), 'tin': (0.12, 0.086, 0.03, None), 'can': (0.084, 0.11, 0.084, 'tin'), 'bottle': (0.064, 0.066, 0.064, 'bottle')}


def form(m, art):
    return m.art[art]['form'].rstrip('0123456789')


def label(m, forms, x, y, rnd, town, apart=0.0):
    own = [a for a in m.labels if form(m, a) in forms and m.fits_here(a, town)] or [a for a in m.labels if form(m, a) in forms]
    return m.choose(own, x, y, rnd, apart) if own else None


def ware(m, art, x, y, z, yaw, town, b, layer):
    """One tin, bottle or packet that stands at x, y, z. The label of a can goes all the way round: the customer sees its first half."""
    w, h, d, round_ = FORM[form(m, art)]
    row = dict(a=art, x=x, y=y, z=z + h / 2 + (0.05 if round_ == 'bottle' else 0.0), yaw=yaw % 360, w=w, h=h, d=d, k='goods', l=layer, t=town, b=b.id, p=0.0, r=0.0)
    if round_:
        row['g'] = round_
    if round_ == 'tin':
        u0, v0, u1, v1 = m.art[art]['rect']
        row['cut'] = (u0, v0, (u0 + u1) / 2, v1)
    m.rows.append(row)
    m.count['goods'] += 1


def pyramid(m, b, yb, xb, z, yaw, forms, rnd, town, base, layer):
    """Tins or packets of one brand in a stack: what every grocer of the time built on Monday. Bottles stand in a row."""
    x, y = b.world(xb, yb)
    art = label(m, forms, x, y, rnd, b.lot['town'], 14.0)
    if not art:
        return
    m.by_art[art].append((x, y))
    w, h, d, round_ = FORM[form(m, art)]
    c, s = turned(yaw)
    for row in range(base if round_ != 'bottle' else 1):
        for i in range(base - row):
            v = (i - (base - row - 1) / 2) * (w + 0.012)
            ware(m, art, x - s * v, y + c * v, b.z + b.plinth + z + (h + 0.002) * row, yaw + rnd.uniform(-5, 5), town, b, layer)


def barn(m, b, walls, named, rnd, town):
    """One long side for the advertisement that paid for the paint, now and then the roof."""
    own = 'barn:%s' % named.get('brand') if named.get('brand') else None
    sides = sorted('lrfb', key=lambda s: -(walls[s].hi - walls[s].lo) + (0 if seen_side(m, walls[s]) else 50))
    for side in sides:
        for w in (7.0, 6.0, 5.0, 4.2, 3.4):
            f = walls[side].fit(w, w / 2, 0.7, 5.0, rnd, 0.0)
            if f:
                at = walls[side].at(*f, 0.005)
                art = own if own in m.art.all else m.choose([a for a in m.art.names('barn:') if m.fits_here(a, b.lot['town'])], at[0], at[1], rnd, 400)
                if art:
                    m.put(art, at, w, w / 2, 'barn', FAR, town, b, apart=0)
                    walls[side].block(f[0] - w / 2, f[0] + w / 2, f[1] - w / 4, f[1] + w / 4, 0.12)
                break
        else:
            continue
        break
    if b.spec.get('roof') == 'gable' and rnd.random() < 0.3 and b.d >= 8.5:
        roof = m.choose(m.art.names('roof:'), b.x, b.y, rnd, 700)
        s = rnd.choice((-1, 1))
        half = b.plan.w / 2
        slope = math.degrees(math.atan2(2, 3))
        long = min(b.plan.d - 1.0, 8.0, half * 1.202 * 2 * 0.86)
        x, y = b.world(0, s * half / 2)
        n = 0.12
        dx, dy = rot(0, s * math.sin(math.radians(slope)) * n, b.yaw)
        if roof:
            m.put(roof, (x + dx, y + dy, b.z + b.plinth + b.plan.top + half / 3 + math.cos(math.radians(slope)) * n, b.yaw + 90 * s), long, long / 2, 'roof', FAR, town, b, pitch=90 - slope, apart=0)


def seen_side(m, wall):
    return seen_from_street(m, wall, 0.0, 2.0) is not None


def neon(m):
    """The thirty signs in glass: over the shops that have the name, the rest on the busy streets of the brand's town."""
    todo = {a.partition(':')[2]: a for a in m.art.names('neon:')}
    order = sorted(m.w.data['buildings'], key=lambda b: b.id)
    for bid, art in sorted(todo.items()):
        r = m.brand[bid]
        own = [b for b in order if b.spec.get('brand') == bid]
        towns = [r['town']] if r.get('town') in REGION else [t for t, q in REGION.items() if q == r.get('region')] or ['dallas', 'joplin']
        rest = [b for b in order if b.lot['town'] in towns and b.plan.top > 6.5 and '.' not in b.id and use_of(b) not in ('home', 'church', 'warehouse', 'privy', 'bank', 'police') and b.lot['district'] not in ('swiss_avenue', 'residential') and not b.spec.get('boarded')]
        rest.sort(key=lambda b: (-(b.lot['street'] or '').startswith(('Elm', 'Main', 'Commerce', 'Broadway')) if b.lot.get('street') else 0, seeded('neon', bid, b.id).random()))
        for b in own + rest:
            if any(math.hypot(b.x - x, b.y - y) < (55 if b not in own else 0) for x, y in m.neons):
                continue
            wall = m.w.walls(b)['f']
            first = b.plan.floor(0).h
            size = 2.2 if b.plan.top > first + 2.6 else 1.6
            z = first + 0.25 + size / 2 if b.plan.top > first + size else b.plan.top - size / 2 - 0.1
            spots = [u for u in (wall.lo + 0.3, wall.hi - 0.3, 0.0) if wall.free(u, z, 0.3, size)]
            if not spots or z - size / 2 < 2.6:
                continue
            x, y, wz, yaw = wall.at(spots[0], z, size / 2 + 0.25)
            if m.put(art, (x, y, wz, yaw + 90), size, size, 'neon', FAR, b.lot['town'] or 'country', b, d=14.0, apart=0, group='neon'):
                c, s = turned(yaw)
                for q in (-0.35, 0.35):
                    m.box('iron', x - c * (size / 2 + 0.1), y - s * (size / 2 + 0.1), wz + q * size, yaw, 0.35, 0.05, 0.05, STREET, town=b.lot['town'])
                wall.block(spots[0] - 0.1, spots[0] + 0.1, z - size / 2, z + size / 2, 0.2)
                m.neons.append((x, y))
                break
        else:
            m.notes.append('no wall for neon ' + bid)


# ---------------------------------------------------------------- roads
class Roads:
    """The way from one place to the next, as somebody drives it."""

    def __init__(self, m):
        self.m, w = m, m.w
        self.nodes = {n['id']: n for n in w.net['nodes']}
        self.adj = collections.defaultdict(list)
        for e in w.edges:
            n = sum(math.dist(a[:2], b[:2]) for a, b in zip(e['pts'], e['pts'][1:]))
            self.adj[e['a']].append((e['b'], n, e, 1))
            self.adj[e['b']].append((e['a'], n, e, -1))

    def node(self, place):
        l = self.m.w.places[place]
        return min(self.nodes.values(), key=lambda n: (n.get('place') != place, math.hypot(n['pos'][0] - l['ux'], n['pos'][1] - l['uy'])))['id']

    def path(self, a, b):
        """[(x, y, z, heading x, heading y, edge)] every 4 m along the shortest way, without the streets of towns."""
        import heapq
        start, goal = self.node(a), self.node(b)
        heap, prev, done = [(0.0, start, None)], {}, set()
        while heap:
            cost, n, via = heapq.heappop(heap)
            if n in done:
                continue
            done.add(n)
            prev[n] = via
            if n == goal:
                break
            for o, d, e, way in self.adj[n]:
                if o not in done:
                    heapq.heappush(heap, (cost + d * (3 if e['town'] else 1), o, (n, e, way)))
        legs, n = [], goal
        while prev.get(n):
            o, e, way = prev[n]
            legs.append((e, way))
            n = o
        out = []
        for e, way in reversed(legs):
            if e['town'] or e['kind'] in ('street', 'alley'):
                continue
            pts = e['pts'] if way > 0 else e['pts'][::-1]
            for p, q in zip(pts, pts[1:]):
                n = math.dist(p[:2], q[:2]) or 1.0
                out.append((p[0], p[1], p[2], (q[0] - p[0]) / n, (q[1] - p[1]) / n, e))
        return out

    def verge(self, p, off, side=1):
        """A point beside the road on the driver's right, `off` metres from the edge."""
        x, y, _, hx, hy, e = p
        k = (e['half'] + off) * side
        return x - hy * k, y + hx * k


def bridges(m):
    out = []
    for b in m.w.struct['bridges']:
        if b.get('edge'):
            (ax, ay, _), (bx, by, _) = b['a'], b['b']
            out.append(((ax + bx) / 200, (ay + by) / 200, math.hypot(ax - bx, ay - by) / 200))
    return out


def in_view(m, x, y, z, hx, hy, dists=(90, 60, 35)):
    """How well a driver sees a board: trees and houses between, from 90 m on."""
    good = 0
    for d in dists:
        vx, vy = x - hx * d, y - hy * d
        n = int(d // 6)
        blocked = 0
        for k in range(1, n):
            t = k / n
            px, py = vx + (x - vx) * t, vy + (y - vy) * t
            blocked += any(math.hypot(q[0] - px, q[1] - py) < 1.3 * q[3] for q in m.w.trees_near(px, py, 2.6) if q[2] not in (11, 12, 13, 14, 15, 17, 18, 19))
        good += blocked == 0 and m.w.sees(vx, vy, z, x, y, z + 1.5)
    return good


def billboard(m, art_states, x, y, yaw, town, name, brand=None):
    """One of the big boards. Its frame is the model `billboard`; the sheet is 6.0 x 3.0 m, 1.40 to 4.40 m above the ground."""
    c, s = turned(yaw)
    g = min(m.w.height(x - s * q, y + c * q) for q in (-3, 0, 3)) + 0.05
    # The model has long legs only at the back; on a slope it stands on the lower end and the posts are carried down.
    m.models.append(dict(m='billboard', area='props', x=x, y=y, z=g, yaw=yaw, l=FAR, t=town or 'country'))
    m.used_ground[int(x // 40), int(y // 40)].append((x, y, 3.6))
    at = (x + c * 0.1, y + s * 0.1, g + 2.9, yaw)
    if len(art_states) == 1:
        return m.put(art_states[0][1], at, 6.0, 3.0, 'billboard', FAR, town, d=0.6, apart=0)
    for _, a in art_states:
        m.by_art[a].append((x, y))
    return m.spot(name, art_states, at, 6.0, 3.0, 'billboard', FAR, town, d=0.6)


def board_states(m, bid):
    r = m.bible[bid]
    states = [({}, bid)]
    for i, l in enumerate(r.get('later') or ()):
        if l.get('when') and '%s#%d' % (bid, i + 1) in m.art.all:
            states.append((l['when'], '%s#%d' % (bid, i + 1)))
    return states


def wrong_side(m, x, y, hx, hy):
    """Near a fork another road may be nearer, and its drivers would have the board on their left."""
    from brands_check import nearest_road
    near = nearest_road(m, x, y)
    if not near:
        return True
    k = 1 if near[1] * hx + near[2] * hy > 0 else -1
    return abs(near[1] * hx + near[2] * hy) < 0.6 or (-near[2] * (x - near[3]) + near[1] * (y - near[4])) * k < 0


def find_board_spot(m, path, start, stop, taken, want=0, gap=75.0):
    """The best place for a board between two distances (in steps of the path): open, seen from afar, right side."""
    best = None
    for i in range(int(start), int(stop), 2):
        if i < 12 or i >= len(path) - 3 or path[i][5]['name'] in SOLEMN_ROADS:
            continue
        p = path[i]
        for off in (4.6, 6.0, 7.5):
            x, y = m.roads.verge(p, off)
            if any(math.hypot(x - a, y - b) < gap for a, b in taken) or not m.clear_ground(x, y, 3.3):
                continue
            hx, hy = p[3], p[4]
            z = m.w.height(x, y)
            if wrong_side(m, x, y, hx, hy):
                continue
            slope = max(abs(m.w.height(x - hy * q, y + hx * q) - z) for q in (-3, 3))
            view = in_view(m, x, y, z + 1.4, hx, hy)
            if slope > 1.1 or not view or abs(z - p[2]) > 3.0:
                continue
            score = view * 3 - slope * 2 - abs(i - want) * 0.015 - off * 0.1
            if best is None or score > best[0]:
                best = (score, x, y, math.degrees(math.atan2(-hy, -hx)) - 14.0, i)
            break
    return best


def on_roads(m):
    """The rhyming boards first, because they need 120 m in a row; then the big boards in the order of the bible, pairs one behind the other."""
    m.big = []
    done_rhymes = collections.defaultdict(list)
    todo = [r for r in m.bible.values() if r['record'] == 'rhyme_boards']
    for r in todo:
        n = len(r['boards'])
        arts = ['%s#%d' % (r['id'], i) for i in range(n)]
        # Its own road, the same road on the way home, then any road of the same country.
        others = [x['road'] for x in m.bible.values() if x['record'] in ('rhyme_boards', 'billboard') and set(x['road']) & set(r['road'])]
        ok = False
        for road in [r['road'], r['road'][::-1]] + [q for x in others for q in (x, x[::-1])] + [['cattle_ranch', 'grapevine_store'], ['drive_diner', 'kansas_racetrack'], ['lumber_mill', 'hot_springs'], ['cotton_gin', 'huntsville_diner'], ['kansas_racetrack', 'stringtown_dance'], ['hot_springs', 'fayetteville_store']]:
            ok = rhyme(m, r['id'].split(':')[1], arts, m.roads.path(*road), done_rhymes[tuple(r['road'])])
            if ok:
                break
        if not ok:
            m.notes.append('no room for the rhyme ' + r['id'])
    widow(m)
    by_road = collections.defaultdict(list)
    for r in m.bible.values():
        if r['record'] == 'billboard':
            by_road[tuple(r['road'])].append(r)
    pairs = [('last_gas', 'first_gas'), ('gassaway_one', 'gassaway_two'), ('lem_owner', 'clem_owner'), ('mabry_for', 'mabry_against'), ('ott_left', 'ott_right'), ('wife_whizz', 'grin_one')]
    after = {b: a for a, b in pairs}
    for road, group in sorted(by_road.items()):
        path = m.roads.path(*road)
        group.sort(key=lambda r: (after.get(r['id'].split(':')[1], r['id'].split(':')[1]), r['id'].split(':')[1] in after))
        step = max(1, (len(path) - 24) / len(group))
        last = {}
        for i, r in enumerate(group):
            key = r['id'].split(':')[1]
            want = 14 + step * (i + 0.5)
            reach = max(step, 40)
            lo, hi = want - reach, want + reach
            if key in after and after[key] in last:
                lo, hi = last[after[key]] + (70 if key == 'first_gas' else 9), last[after[key]] + 130
                want = last[after[key]] + (75 if key == 'first_gas' else 14)
            found = find_board_spot(m, path, max(0, lo), hi, m.big, want, 38 if key in after else 75) or find_board_spot(m, path, 0, len(path), m.big, want, 60)
            if not found:
                # The other way round: people drive home as well.
                back = m.roads.path(road[1], road[0])
                found = find_board_spot(m, back, 0, len(back), m.big, len(back) - want, 55)
            if not found:
                m.left.append(r['id'])
                continue
            _, x, y, yaw, at = found
            last[key] = at
            m.big.append((x, y))
            billboard(m, board_states(m, r['id']), x, y, yaw, None, 'board_' + key)
    # Boards without room at their road go to the lots kept for billboards; other lots get an advertisement of the district.
    lots = sorted((p for p in m.w.props if p['n'] == 'billboard'), key=lambda p: (p['town'] is not None and p['town'] != '', p['lot']))
    for p in lots:
        if m.grave(p['x'], p['y']) or any(math.hypot(p['x'] - a, p['y'] - b) < 45 for a, b in m.big):
            continue
        rnd = seeded('lot', p['lot'])
        if m.left:
            bid = m.left.pop(0)
        else:
            bid = m.choose([a for a in m.art.names('billboard:') if '#' not in a and m.fits_here(a, p['town'])], p['x'], p['y'], rnd, 500)
        if bid:
            m.big.append((p['x'], p['y']))
            billboard(m, board_states(m, bid), p['x'], p['y'], p['yaw'], p['town'], 'board_%s_%s' % (bid.split(':')[1], p['lot']))
    m.notes += ['no place for ' + b for b in m.left]


GAP = 7  # steps of the path between two rhyming boards: 28 m, two seconds at 50 km/h


def rhyme(m, name, arts, path, mine, spots=None):
    """arts: the boards in driving order (or states for each, for the widow). Tries every start until the whole row has free verge."""
    n = len(arts)
    rnd = seeded('rhyme', name)
    order = list(range(12, len(path) - n * GAP - 4, 3))
    middle = len(path) * rnd.uniform(0.2, 0.8)
    order.sort(key=lambda i: abs(i - middle))
    for strict in (2, 1):
        for i in order:
            if any(p[5]['name'] in SOLEMN_ROADS for p in path[i:i + n * GAP]):
                continue
            row = []
            for k in range(n):
                for shift in (0, 1, -1):
                    p = path[i + k * GAP + shift]
                    hit = None
                    for off in (1.7, 2.3, 3.0):
                        x, y = m.roads.verge(p, off)
                        if m.clear_ground(x, y, 0.7) and abs(m.w.height(x, y) - p[2]) < 1.6 and not any(math.hypot(x - a, y - b) < 16 for a, b in m.small_boards):
                            hit = (x, y, p, off)
                            break
                    if hit:
                        break
                if not hit:
                    break
                row.append(hit)
            if len(row) < n:
                continue
            # No other row within reach of the eye.
            x, y = row[n // 2][:2]
            if any(math.hypot(x - a, y - b) < 190 for a, b in m.rhymes):
                continue
            # A bend of more than 60 degrees would show the end before the beginning.
            h0, h1 = row[0][2], row[-1][2]
            if h0[3] * h1[3] + h0[4] * h1[4] < 0.45 or sum(in_view(m, r[0], r[1], m.w.height(r[0], r[1]) + 1.2, r[2][3], r[2][4], (26, 14)) >= strict for r in row) < n:
                continue
            m.rhymes.append((x, y))
            for k, (x, y, p, _) in enumerate(row):
                yaw = math.degrees(math.atan2(-p[4], -p[3])) - 6
                at = m.standing(x, y, yaw, 1.6, 0.4, 1.15, None, thick=0.08)
                m.small_boards.append((x, y))
                if spots:
                    m.spot('%s_%d' % (name, k), arts[k], at, 1.6, 0.4, 'rhyme', STREET, None)
                else:
                    m.put(arts[k], at, 1.6, 0.4, 'rhyme', STREET, None, apart=0)
            m.rhyme_rows.append(dict(id=name, road=path[i][5]['name'], at=[round(row[0][0], 1), round(row[0][1], 1)], boards=n))
            return True
    return False


def steps(m, name, part=None, surface=None):
    """States of a running joke: [(when, art)]. part: which of several signs of the same step. A step without a picture shows nothing."""
    out = []
    for i, s in enumerate(m.bible['running:' + name]['steps']):
        if surface and s['surface'] not in surface:
            continue
        art = 'running:%s#%d.%d' % (name, i, part or 0)
        out.append((s['when'], art if art in m.art.all else None))
    while out and out[0][1] is None:
        out.pop(0)
    return out


def widow(m):
    """The widow who writes the rhymes: four boards that change with her life."""
    path = m.roads.path('stringtown_dance', 'commerce_mine')
    if not rhyme(m, 'widow_lane', [steps(m, 'widow_lane', k) for k in range(4)], path, [], spots=True):
        m.notes.append('no room for the widow')


def place_names(m):
    """The small names beside those of the map."""
    spans = bridges(m)
    for r in sorted((r for r in m.bible.values() if r['record'] == 'place_name'), key=lambda r: r['id']):
        kind, art = r['kind'], r['id']
        l = m.w.places[r['at'][0]]
        px, py = l['ux'] / 100, l['uy'] / 100
        w, h = m.art[art]['m']
        town = next((b.lot['town'] for b in m.w.near(px, py, 2) if b.lot['loc'] == l['id']), None) or (l['id'] if l['id'] in REGION else None)
        if kind == 'train':
            continue
        if kind in ('street', 'alley', 'lodge'):
            blocks = sorted((b for b in m.w.data['buildings'] if math.hypot(b.x - px, b.y - py) < (160 if l['type'] == 'town' else 70) and '.' not in b.id and (kind != 'lodge' or use_of(b) not in ('home', 'bank', 'police'))), key=lambda b: math.hypot(b.x - px, b.y - py))
            for b in blocks:
                f = None
                for side in 'f' if kind != 'lodge' else 'flr':
                    wall = m.w.walls(b)[side]
                    f = f or wall.fit(w, h, 2.3, 3.4, seeded(art), wall.hi) or wall.fit(w, h, 1.2, 3.4, seeded(art), wall.hi)
                    if f:
                        break
                if f and m.put(art, wall.at(*f, 0.005), w, h, 'place_name', STREET, b.lot['town'], b, d=0.6, apart=0):
                    wall.block(f[0] - w / 2, f[0] + w / 2, f[1] - h / 2, f[1] + h / 2, 0.08)
                    break
            else:
                m.notes.append('no wall for ' + art)
            continue
        if kind == 'boat':
            boats = [p for p in m.w.props if p['n'] in ('rowboat', 'pirogue') and p['lot'] and p['lot'] not in m.boats]
            near = sorted(boats, key=lambda p: math.hypot(p['x'] - px, p['y'] - py))
            if near and math.hypot(near[0]['x'] - px, near[0]['y'] - py) < 90 and near[0]['lot'] + str(near[0]['x']) not in m.boats:
                p = near[0]
                m.boats.add(p['lot'] + str(p['x']))
                m.w.props.remove(p)
                for s in (-1, 1):
                    dx, dy = rot(p['d'] * 0.22, s * (p['w'] / 2 + 0.02), p['yaw'])
                    m.put(art, (p['x'] + dx, p['y'] + dy, p['z'] + p['h'] * 0.62, p['yaw'] + 90 * s), w, h, 'boat', SMALL, town, apart=0)
                continue
        # Everything else stands at a road: creeks at their bridge, ranches at their gate.
        cand = []
        spot = min(spans, key=lambda s: math.hypot(s[0] - px, s[1] - py) + (0 if (round(s[0]), round(s[1])) not in m.creeks else 9999)) if kind in ('creek', 'bayou') else None
        if spot:
            m.creeks.add((round(spot[0]), round(spot[1])))
        cx, cy, clear = (spot[0], spot[1], spot[2] + 4) if spot and math.hypot(spot[0] - px, spot[1] - py) < 900 else (px, py, 0)
        for e in m.w.edges:
            if e['town'] or e['name'] in SOLEMN_ROADS:
                continue
            for a, b in zip(e['pts'], e['pts'][1:]):
                d = math.hypot(a[0] - cx, a[1] - cy)
                if clear <= d < 420:
                    n = math.dist(a[:2], b[:2]) or 1
                    hx, hy = (b[0] - a[0]) / n, (b[1] - a[1]) / n
                    # Whoever drives towards it has it on the right.
                    if (cx - a[0]) * hx + (cy - a[1]) * hy < 0:
                        hx, hy = -hx, -hy
                    cand.append((d, a[0], a[1], a[2], hx, hy, e))
        cand.sort(key=lambda c: c[0])
        big = kind == 'ranch'
        for d, x, y, z, hx, hy, e in cand:
            p = (x, y, z, hx, hy, e)
            vx, vy = m.roads.verge(p, 3.2 if big else 1.9)
            if m.clear_ground(vx, vy, 1.9 if big else 0.8) and not any(math.hypot(vx - a, vy - b) < 14 for a, b in m.small_boards):
                yaw = math.degrees(math.atan2(-hy, -hx)) - (40 if big else 8)
                m.small_boards.append((vx, vy))
                m.put(art, m.standing(vx, vy, yaw, w, h, 2.7 if big else 1.3, None, thick=0.16 if big else 0.08), w, h, 'place_name', STREET, None, apart=0)
                break
        else:
            m.notes.append('no verge for ' + art)


# ---------------------------------------------------------------- things with a place of their own
def at_place(m, place):
    return sorted((b for b in m.w.data['buildings'] if b.lot['loc'] == place), key=lambda b: ('.' in b.id, b.id))


def on_wall(m, group, states, w, h, kind, name, lo=1.0, hi=1.6, sides='flrb', town=None, layer=SMALL, plain=False, near=None, place=None, rotate=0):
    """Hangs one picture (or a changing one) on the first wall of these buildings that has room."""
    for b in group:
        walls = m.w.walls(b)
        for side in sides:
            for k in (1.0, 0.8, 0.62):
                f = walls[side].fit(w * k, h * k, lo, hi, seeded(name), near if side == 'f' else None)
                if not f:
                    continue
                if any(math.hypot(walls[side].at(*f)[0] - o[0], walls[side].at(*f)[1] - o[1]) < 0.01 for o in ()):
                    continue
                at = walls[side].at(*f, 0.004)
                walls[side].block(f[0] - w * k / 2, f[0] + w * k / 2, f[1] - h * k / 2, f[1] + h * k / 2, 0.06)
                t = b.lot['town'] or 'country'
                if len(states) == 1 and not states[0][0]:
                    return m.put(states[0][1], at, w * k, h * k, kind, layer, t, b, apart=0, plain=plain)
                return m.spot(name, states, at, w * k, h * k, kind, layer, t, b, plain=plain, place=place, rotate=rotate)
    return False


def near_place(m, place, reach=45, uses=None):
    """The buildings of a place, or of a town, nearest first."""
    l = m.w.places[place] if place in m.w.places else None
    if place in REGION and (not l or l['type'] == 'town'):
        group = [b for b in m.w.data['buildings'] if b.lot['town'] == place and '.' not in b.id]
        group.sort(key=lambda b: (b.lot['loc'] is None, b.id))
        cx, cy = sum(b.x for b in group) / len(group), sum(b.y for b in group) / len(group)
        group.sort(key=lambda b: math.hypot(b.x - cx, b.y - cy))
    else:
        group = at_place(m, place)
        px, py = l['ux'] / 100, l['uy'] / 100
        group += sorted((b for b in m.w.near(px, py, 2) if b not in group and '.' not in b.id and math.hypot(b.x - px, b.y - py) < reach), key=lambda b: math.hypot(b.x - px, b.y - py))
    return [b for b in group if not uses or use_of(b) in uses]


def inner_walls(m, b, room):
    """Free pieces of the walls inside a room: [(side, u from, u to)], and the function from (side, u) to a place."""
    t = 0.17
    x0, y0, x1, y1 = room.x0 + t, room.y0 + t, room.x1 - t, room.y1 - t
    hd, hw = b.plan.d / 2, b.plan.w / 2
    out = 0.32 if b.spec.get('wall') in ('brick', 'stone', 'stucco', None) else 0.17
    x0 = room.x0 + (out if abs(room.x0 + hd) < 0.02 else 0.08)
    x1 = room.x1 - (out if abs(room.x1 - hd) < 0.02 else 0.08)
    y0 = room.y0 + (out if abs(room.y0 + hw) < 0.02 else 0.08)
    y1 = room.y1 - (out if abs(room.y1 - hw) < 0.02 else 0.08)
    hung = [i for i in room.items if re.search(r'picture|mirror|calendar|clock|map_wall|poster|wanted|telephone_wall|shelf_wall|key_rack|board|tack|rack|curtain', i['n'])]
    # Where the furniture hangs is where the plaster is.
    for i in hung:
        a = round(i['r']) % 360
        if a == 180 and abs(i['x'] - x1) < 0.4:
            x1 = min(x1, i['x'])
        elif a == 0 and abs(i['x'] - x0) < 0.4:
            x0 = max(x0, i['x'])
        elif a == 90 and abs(i['y'] - y0) < 0.4:
            y0 = max(y0, i['y'])
        elif a == 270 and abs(i['y'] - y1) < 0.4:
            y1 = min(y1, i['y'])
    face = {'f': (180, 'y', x1, y0, y1), 'b': (0, 'y', x0, y0, y1), 'l': (90, 'x', y0, x0, x1), 'r': (270, 'x', y1, x0, x1)}
    return face, hung


def indoor_spot(m, b, room, w, h, z, rnd, taken):
    """Middle of a free piece of inner wall: a place in the world, or None. z above the floor of the room."""
    import world_buildings_furnish as furnish_
    face, _ = inner_walls(m, b, room)
    for side in rnd.sample('fblr', 4):
        yaw, axis, c, lo, hi = face[side]
        block = []
        for d in b.plan.doors:
            if d['level'] == room.level and room.id in (d['a'], d['b']) and d['axis'] == axis and abs((d['x'] if axis == 'y' else d['y']) - c) < 0.6:
                block.append(((d['y'] if axis == 'y' else d['x']), d['w'] / 2 + 0.14))
        for q in b.plan.windows:
            if q['room'] == room.id and q['side'] == side:
                block.append(((q['y'] if axis == 'y' else q['x']), q['w'] / 2 + 0.2))
        for i in room.items:
            s = furnish_.ITEMS.get(i['n'], (0.5, 0.5, 0.5, 0))
            turnedq = round(i['r'] / 90) % 2
            deep, wide = (s[0], s[1]) if turnedq else (s[1], s[0])
            # deep: along x, wide: along y.
            along_, across = (i['y'], i['x']) if axis == 'y' else (i['x'], i['y'])
            half, reach = (wide / 2, deep / 2) if axis == 'y' else (deep / 2, wide / 2)
            if abs(across - c) < reach + 0.25 and i['z'] - room.z + s[2] > z - h / 2 - 0.03 and i['z'] - room.z < z + h / 2 + 0.03:
                block.append((along_, half + 0.04))
        for q in taken.get((b.id, room.id, side), ()):
            if q[2] < z + h / 2 and q[3] > z - h / 2:
                block.append((q[0], q[1] + 0.05))
        us = []
        u = lo + w / 2 + 0.08
        while u <= hi - w / 2 - 0.08:
            us.append(u)
            u += 0.2
        rnd.shuffle(us)
        for u in us:
            if all(abs(u - v) >= q + w / 2 for v, q in block):
                taken.setdefault((b.id, room.id, side), []).append((u, w / 2, z - h / 2, z + h / 2))
                a = turned(yaw)
                x, y = (c, u) if axis == 'y' else (u, c)
                wx, wy = b.world(x + a[0] * 0.006, y + a[1] * 0.006)
                return wx, wy, b.z + b.plinth + room.z + z, (b.yaw + yaw) % 360
    return None


def in_room(m, group, kinds, states, w, h, kind, name, z=1.5, plain=False, place=None):
    for b in group:
        if not b.enter:
            continue
        for want in kinds:
            for room in b.plan.rooms:
                if want not in (room.kind, room.label) or room.z + b.plinth + z > 40:
                    continue
                for k in (1.0, 0.75, 0.55):
                    at = indoor_spot(m, b, room, w * k, h * k, z, seeded(name, k), m.inner)
                    if at:
                        t = b.lot['town'] or 'country'
                        if len(states) == 1 and not states[0][0]:
                            return m.put(states[0][1], at, w * k, h * k, kind, INSIDE, t, b, apart=0, plain=plain)
                        return m.spot(name, states, at, w * k, h * k, kind, INSIDE, t, b, plain=plain, place=place)
    return False


# mark: kinds of room to look in, height. Marks that are not here go on an outside wall.
IN = dict(count_one=(('cell',), 1.3), count_three=(('cafe', 'wc'), 1.4), of_school=(('shop', 'back'), 1.5), of_self=(('cafe',), 1.5), jail_one=(('cell',), 1.4), jail_two=(('cell',), 1.2), jail_three=(('cell',), 1.4), jail_four=(('cell',), 0.7), stage_wall=(('dressing', 'storage'), 1.5), stage_obscuro=(('dressing', 'storage'), 1.7),
          jazz_wall=(('hall', 'stage', 'dressing'), 1.6), jazz_deacon=(('hall', 'stage', 'dressing'), 1.4), barber_mirror=(('barber',), 1.75), hotel_pipes=(('bath',), 1.3), castle_ball=(('shop',), 1.5), gang_initials=(('garage', 'living', 'storage'), 1.3), mine_wall=(('Hoist House', 'work', 'tunnel'), 1.6), mine_wall_two=(('Hoist House', 'work', 'tunnel'), 1.4), still_revenue=(('still', 'hidden'), 1.3),
          oblig_marriage=(('shop', 'store'), 1.3), air_hangar=(('garage',), 1.8), bench_one=(('waiting', 'Great Hall'), 1.0), sod_house=(('living', 'kitchen'), 1.5), row_wall=(('shack', 'living'), 1.5))
# Later versions that are written over the first: they share one spot.
OVER = dict(bank_wall=['bank_wall_two'], row_wall=['row_wall_two'], bench_one=['bench_two', 'bench_three'])


def marks(m):
    rows = {i.split(':')[1]: r for i, r in m.bible.items() if r['record'] == 'mark'}
    second = {k for v in OVER.values() for k in v}
    for key, r in sorted(rows.items()):
        if key.startswith('find_') or key in second or r['id'] not in m.art.all:
            continue
        art = m.art[r['id']]
        w, h = art['m']
        states = [(r.get('when') or {}, r['id'])] + [(rows[k].get('when') or {}, rows[k]['id']) for k in OVER.get(key, ())]
        plain = r['id'] in PLAIN
        for _, a in states:
            m.by_art[a].append((0, 0))
        if key.startswith('mj_'):
            continue
        if key == 'mj' or r.get('road') or r['at'][0] in ('red_river_bridge', 'eastham_culvert', 'grapevine_road'):
            roadside_mark(m, key, r, states, w, h, plain)
            continue
        place = r['at'][0]
        group = at_place(m, place)
        ok = False
        if key in IN:
            ok = in_room(m, group, IN[key][0], states, w, h, 'mark', 'mark_' + key, IN[key][1], plain, place)
        if not ok:
            tall = r['how'] == 'paint'
            ok = on_wall(m, group + near_place(m, place), states, w, h, 'mark', 'mark_' + key, 0.8, 2.2 if tall else 1.4, seeded(key).choice(('lrbf', 'rlbf', 'brlf')), plain=plain, place=place)
        if not ok:
            l = m.w.places[place]
            ok = stake(m, l['ux'] / 100, l['uy'] / 100, states, w, h, 'mark', 'mark_' + key, plain)
        if not ok:
            m.notes.append('no room for ' + r['id'])
    lake_bench(m, rows)


def stake(m, px, py, states, w, h, kind, name, plain=False, low=0.7, reach=40):
    """A board on two posts at the first open ground round a point, facing the nearest road."""
    for ring in range(1, reach // 2):
        for a in range(0, 360, 30):
            x, y = px + ring * 2 * math.cos(math.radians(a)), py + ring * 2 * math.sin(math.radians(a))
            if not m.w.open_ground(x, y, w / 2 + 0.3) or (m.grave(x, y) and not plain):
                continue
            best = min((math.hypot(p[0] - x, p[1] - y), p) for i in range(-2, 3) for j in range(-2, 3) for p, _, _, _ in m.w.seg.get((int(x // 40) + i, int(y // 40) + j), ()) or [((9e3, 9e3), 0, 0, 0)])
            yaw = math.degrees(math.atan2(best[1][1] - y, best[1][0] - x)) if best[0] < 200 else 0.0
            at = m.standing(x, y, yaw, w, h, low, None, thick=0.07)
            if len(states) == 1 and not states[0][0]:
                return m.put(states[0][1], at, w, h, kind, SMALL, None, apart=0, plain=plain)
            return m.spot(name, states, at, w, h, kind, SMALL, None, plain=plain)
    return False


def roadside_mark(m, key, r, states, w, h, plain):
    """On the end posts of the bridge, at the culvert, or on a post beside a road."""
    if r.get('road'):
        path = m.roads.path(*r['road'])
        for i in range(len(path) // 3, len(path) - 4):
            x, y = m.roads.verge(path[i], 1.9)
            if m.clear_ground(x, y, 0.8):
                p = path[i]
                at = m.standing(x, y, math.degrees(math.atan2(-p[4], -p[3])) - 10, max(w, 0.6), h, 1.0, None)
                return m.spot('mark_' + key, states, at, w, h, 'mark', STREET, None) if states[0][0] else m.put(states[0][1], at, w, h, 'mark', STREET, None, apart=0)
        return False
    l = m.w.places[r['at'][0]]
    px, py = l['ux'] / 100, l['uy'] / 100
    if r['at'][0] == 'red_river_bridge':
        b = min((b for b in m.w.struct['bridges'] if b.get('edge')), key=lambda b: math.hypot((b['a'][0] + b['b'][0]) / 200 - px, (b['a'][1] + b['b'][1]) / 200 - py))
        order = ['bridge_swing', 'bridge_swing_two', 'kild_five', 'bridge_plate']
        k = order.index(key) if key in order else 0
        end, other = (b['a'], b['b']) if k % 2 == 0 else (b['b'], b['a'])
        n = math.hypot(other[0] - end[0], other[1] - end[1])
        hx, hy = (other[0] - end[0]) / n, (other[1] - end[1]) / n
        off = b['half'] / 100 + 0.9 + 1.3 * (k // 2)
        for back in (3.0, 5.0, 7.0, 10.0, 14.0):
            x, y = end[0] / 100 - hx * back - hy * off, end[1] / 100 - hy * back + hx * off
            if m.w.road_gap(x, y) > 0.3:
                at = m.standing(x, y, math.degrees(math.atan2(-hy, -hx)), max(w, 0.5), h, 0.9, None)
                return m.spot('mark_' + key, states, at, w, h, 'mark', STREET, None, plain=plain) if states[0][0] else m.put(states[0][1], at, w, h, 'mark', STREET, None, apart=0, plain=plain)
    if not stake(m, px, py, states, w, h, 'mark', 'mark_' + key, plain):
        m.notes.append('no ground for mark:' + key)


def lake_bench(m, rows):
    """M and J: one bench by the lake, five cuts in its back, each from its own month."""
    l = m.w.places['white_rock']
    px, py = l['ux'] / 100, l['uy'] / 100
    for ring in range(6, 30):
        for a in range(0, 360, 24):
            x, y = px + ring * 1.5 * math.cos(math.radians(a)), py + ring * 1.5 * math.sin(math.radians(a))
            if m.w.open_ground(x, y, 1.3):
                # It looks at the water.
                lake = min((q for q in m.w.struct['lakes']), key=lambda q: math.hypot(q['pts'][0][0] / 100 - x, q['pts'][0][1] / 100 - y))
                cx, cy = sum(p[0] for p in lake['pts']) / len(lake['pts']) / 100, sum(p[1] for p in lake['pts']) / len(lake['pts']) / 100
                yaw = math.degrees(math.atan2(cy - y, cx - x))
                g = m.w.height(x, y)
                m.models.append(dict(m='bench', area='props', x=x, y=y, z=g, yaw=yaw, l=SMALL, t='country'))
                m.used_ground[int(x // 40), int(y // 40)].append((x, y, 1.2))
                c, s = turned(yaw)
                for i, key in enumerate(('mj_one', 'mj_two', 'mj_three', 'mj_four', 'mj_five')):
                    v = (i - 2) * 0.3
                    r = rows[key]
                    # The back of the bench, seen from behind.
                    at = (x - c * 0.315 - s * v, y - s * 0.315 + c * v, g + 0.68 + (0.05 if i % 2 else -0.04), yaw + 180)
                    m.spot('mark_' + key, [(r.get('when') or {}, r['id'])], at, 0.28, 0.14, 'mark', SMALL, None)
                return
    m.notes.append('no bench at the lake')


def churches(m):
    """Letter boards in front of the churches. Boards without a date take turns, a new one each week."""
    group = collections.defaultdict(list)
    for a in m.art.names('church_board:'):
        group[m.bible[a]['church']].append(a)
    lawn = [b for b in m.w.data['buildings'] if b.lot['town'] == 'dallas' and '.' not in b.id and use_of(b) == 'home' and b.lot['district'] == 'residential' and b.lot['w'] > 9]
    pair = min(((math.hypot(a.x - b.x, a.y - b.y), a.id, b.id) for a in lawn for b in lawn if a.id < b.id and abs((a.yaw - b.yaw + 540) % 360 - 180) > 150 and 14 < math.hypot(a.x - b.x, a.y - b.y) < 48 and (b.x - a.x) * turned(a.yaw)[0] + (b.y - a.y) * turned(a.yaw)[1] > 0), default=None)
    for church, arts in sorted(group.items()):
        if church in ('second_chance_church', 'first_chance_church') and pair:
            b = m.w.buildings[pair[1 if church.startswith('second') else 2]]
        elif church in m.w.places and at_place(m, church):
            b = at_place(m, church)[0]
        else:
            town = m.bible[arts[0]].get('town')
            region = m.bible[arts[0]]['region']
            pool = [b for b in m.w.data['buildings'] if (b.lot['town'] == town if town else m.region(b.lot['town'], b.x, b.y) == region) and '.' not in b.id]
            chapels = [b for b in pool if use_of(b) == 'church' and b.id not in m.church_done]
            others = [b for b in pool if use_of(b) in ('home', 'warehouse', 'office') and not b.lot['loc'] and b.id not in m.church_done]
            if not chapels + others:
                continue
            b = (chapels or sorted(others, key=lambda b: seeded(church, b.id).random()))[0]
        m.church_done.add(b.id)
        timed = [a for a in arts if m.art[a].get('when')]
        plain_ = [a for a in arts if a not in timed]
        states = [(dict(), a) for a in plain_] + [(m.art[a]['when'], a) for a in timed]
        name = 'church_' + church
        run = steps(m, 'piano_stool', 0 if church.startswith('second') else 1) if church in ('second_chance_church', 'first_chance_church') else None
        lot, (c, s) = b.lot, turned(b.lot['yaw'])
        ok = False
        for out in (-0.6, 0.4, -1.4, 1.2, -2.4, 2.4, 3.6):
            for v in (3.0, -3.0, 4.2, -4.2, 2.1, -2.1, 5.6, -5.6, 7, -7):
                x, y = lot['x'] + c * (lot['d'] / 2 + out) - s * v, lot['y'] + s * (lot['d'] / 2 + out) + c * v
                if m.clear_ground(x, y, 0.95):
                    at = m.standing(x, y, lot['yaw'], 1.5, 1.0, 0.75, lot['town'], thick=0.1)
                    m.spot(name, states, at, 1.5, 1.0, 'church_board', STREET, lot['town'], b, d=1.0, rotate=7)
                    if run:
                        # The quarrel about the piano hangs below.
                        m.spot(name + '_piano', run, (at[0], at[1], at[2] - 0.66, at[3]), 0.56, 0.28, 'running', STREET, lot['town'], b)
                    ok = True
                    break
            if ok:
                break
        if not ok and not on_wall(m, [b], states, 1.2, 0.8, 'church_board', name, 0.9, 1.6, 'flr', layer=STREET, rotate=7):
            m.notes.append('no room for the board of ' + church)


def stones(m):
    """Graves with something to read, in rows behind the church or in the old burying grounds."""
    group = collections.defaultdict(list)
    for a in m.art.names('epitaph:'):
        group[m.art[a]['at'][0]].append(a)
    yards = [l for l in m.w.lots.values() if l.get('kind') in ('cemetery', 'family_cemetery')]
    taken = set()
    for place, arts in sorted(group.items()):
        l = m.w.places[place]
        px, py = l['ux'] / 100, l['uy'] / 100
        lot = m.w.lots.get(place)
        if place in ('dallas', 'joplin') or lot is None:
            free = [q for q in yards if q['id'] not in taken] or list(m.w.lots.values())
            lot = min(free, key=lambda q: math.hypot(q['x'] - px, q['y'] - py))
            taken.add(lot['id'])
        c, s = turned(lot['yaw'])
        left = list(arts)
        rnd = seeded('stones', place)
        for back in [i * 0.9 for i in range(0, 46)]:
            for v in [q * 1.35 * k for q in range(0, 18) for k in ((1, -1) if q else (1,))]:
                if not left:
                    break
                u = -lot['d'] / 2 + 1.2 + back
                if abs(v) > lot['w'] / 2 + 3:
                    continue
                x, y = lot['x'] + c * u - s * v, lot['y'] + s * u + c * v
                if not m.clear_ground(x, y, 0.45, False) or m.w.trees_near(x, y, 0.8) or abs(m.w.height(x, y) - lot['z']) > 1.4:
                    continue
                art = left.pop(0)
                yaw = lot['yaw'] + rnd.uniform(-4, 4)
                g = m.w.height(x, y)
                a, e = turned(yaw)
                wood = place == 'ghost_town' or art == 'epitaph:ozark_dog'
                m.models.append(dict(m='grave_wood' if wood and art == 'epitaph:ozark_dog' else 'grave_slab', area='props', x=x, y=y, z=g, yaw=yaw, l=STREET, t=lot['town'] or 'country'))
                m.used_ground[int(x // 40), int(y // 40)].append((x, y, 0.7))
                out = 0.058
                m.put(art, (x + a * out - e * -0.018, y + e * out + a * -0.018, g + (0.66 if not wood or art != 'epitaph:ozark_dog' else 0.69), yaw), 0.42 if art != 'epitaph:ozark_dog' else 0.5, 0.38 if art != 'epitaph:ozark_dog' else 0.45, 'stone', SMALL, lot['town'], d=0.3, apart=0)
            if not left:
                break
        m.notes += ['no ground for ' + a for a in left]


def running(m):
    """The jokes that go on. Each has its place; what it says now is decided by the date and by the deeds."""
    def wall(name, place, surfaces=None, part=0, w=None, h=None, lo=1.0, hi=1.9, sides='flrb', uses=None, own=None, kind='running', layer=STREET, tag=''):
        st = steps(m, name, part, surfaces)
        if not st:
            return
        a = m.art[next(q for _, q in st if q)]
        w_, h_ = w or a['m'][0], h or a['m'][1]
        if not on_wall(m, own or near_place(m, place, uses=uses), st, w_, h_, kind, 'run_%s%s' % (name, tag), lo, hi, sides, layer=layer, place=place if place in m.w.places else None):
            m.notes.append('no wall for running:%s%s' % (name, tag))

    def room(name, place, kinds, surfaces=None, z=1.5, tag=''):
        st = steps(m, name, 0, surfaces)
        a = m.art[next(q for _, q in st if q)]
        if not in_room(m, near_place(m, place), kinds, st, a['m'][0], a['m'][1], 'running', 'run_%s%s' % (name, tag), z, place=place):
            wall(name, place, surfaces, tag=tag)

    def by_steps(name):
        """Each step where the bible puts it: one spot per place, the others empty there."""
        r = m.bible['running:' + name]['steps']
        places = []
        for s in r:
            key = (s['at'][0], s['surface'])
            if key not in places:
                places.append(key)
        for n, (place, surface) in enumerate(places):
            st, last = [], None
            for i, s in enumerate(r):
                here = (s['at'][0], s['surface']) == (place, surface)
                art = 'running:%s#%d.0' % (name, i)
                art = art if here and art in m.art.all else None
                if art or last:
                    st.append((s['when'], art))
                last = art
            if not any(a for _, a in st):
                continue
            a = m.art[next(q for _, q in st if q)]
            uses = ('bank',) if place.endswith('bank') else None
            if not on_wall(m, near_place(m, place, uses=uses) or near_place(m, place), st, a['m'][0], a['m'][1], 'running', 'run_%s_%s_%s' % (name, place, surface), 1.1, 1.9, 'flrb', layer=STREET, place=place if place in m.w.places else None):
                m.notes.append('no wall for running:%s at %s' % (name, place))
    otts = {b.spec.get('brand'): b for b in m.w.data['buildings'] if b.spec.get('brand') in ('ott_east', 'ott_west')}
    for part, bid in enumerate(('ott_east', 'ott_west')):
        if bid in otts:
            # The last step is one sign for both; it hangs at the elder's.
            st = steps(m, 'ott', part, ('board',)) if part else steps(m, 'ott', 0, ('board',))
            on_wall(m, [otts[bid]], st, 1.0, 0.5, 'running', 'run_ott_%d' % part, 0.9, 5.2, 'f', layer=STREET)
            card = [(s['when'], 'running:ott#%d.0' % i if s['surface'] == 'window_card' and i == 3 + part else None) for i, s in enumerate(m.bible['running:ott']['steps']) if i >= 3 + part]
            on_wall(m, [otts[bid]], card, 0.56, 0.28, 'running', 'run_ott_card_%d' % part, 1.0, 5.2, 'f')
    lems = {b.spec.get('brand'): b for b in m.w.data['buildings'] if b.spec.get('brand') in ('flivver_king', 'cousin_clem')}
    for part, bid in enumerate(('flivver_king', 'cousin_clem')):
        if bid in lems:
            wall('lem_clem', 'dallas_garage', ('banner',), part, 3.2, 0.6, 2.4, 6.0, own=[lems[bid]], tag='_%d' % part, layer=FAR)
    for name in ('hole', 'last_first', 'mabry', 'second_largest', 'prosperity', 'radium', 'marathon', 'topsoils_season', 'noah', 'salesman_storm', 'robbed_sign', 'impregna', 'sure_pane', 'chain', 'hope_field', 'senator_cat', 'ready_when', 'react_ballot', 'react_fame', 'react_garage', 'react_lunch'):
        by_steps(name)
    wall('gassaway_speech', 'dallas_court', ('banner',), 0, 5.0, 0.94, 2.6, 7.0, tag='_banner', layer=FAR)
    st = [(s['when'], 'running:gassaway_speech#%d.0' % i if s['surface'] == 'window_card' else None) for i, s in enumerate(m.bible['running:gassaway_speech']['steps']) if i]
    on_wall(m, near_place(m, 'dallas_court'), st, 0.56, 0.28, 'running', 'run_gassaway_card', 1.0, 1.8, 'flr')
    # In every town.
    almost = [b for b in near_place(m, 'joplin') if b.spec.get('wall') == 'brick' and b.plan.top > 6]
    wall('almost_beer', 'joplin', None, 0, 4.4, 2.2, 1.9, 12.0, 'lrb', own=almost, layer=FAR)
    for town in ('dallas', 'joplin', 'gibsland', 'boise_city', 'west_dallas', 'grapevine', 'kilgore', 'stringtown'):
        wall('whistling', town, None, 0, 0.8, 0.4, 1.3, 2.4, 'flr', tag='_' + town)
        wall('bonny_blade', town, ('tin',), 0, 0.5, 0.25, 1.2, 2.2, 'flr', uses=('drugs', 'barber', 'general', 'grocery', 'hardware', 'parts'), tag='_' + town)
    # What a bank, a shop or a burnt house says after the players have been there: the same steps, each counting its own robberies.
    for b in m.w.data['buildings']:
        loc = b.lot['loc']
        if not loc or '.' in b.id or m.grave(b.x, b.y) or loc in ('grapevine_bank', 'dust_farm'):
            continue
        use = use_of(b)
        name = 'react_bank' if use == 'bank' else 'react_shop' if use in ('cafe', 'grocery', 'general', 'drugs', 'jeweler', 'pawn', 'tailor', 'guns', 'feed', 'store', 'hotel', 'barber', 'garage', 'bar') else None
        if name:
            st = [(dict(w, at=loc) if w.get('deed') else w, a) for w, a in steps(m, name)]
            if not in_room(m, [b], ('banking', 'shop', 'cafe', 'barber', 'lobby', 'bar', 'garage'), st, 0.5, 0.25, 'react', '%s_%s' % (name, loc), 1.55, place=loc):
                on_wall(m, [b], st, 0.5, 0.25, 'react', '%s_%s' % (name, loc), 1.2, 1.7, 'flrb', place=loc)
        if name == 'react_shop':
            st = [(dict(w, at=loc), a) for w, a in steps(m, 'react_fire') if w.get('deed')]
            on_wall(m, [b], [({}, None)] + st, 1.5, 0.75, 'react', 'react_fire_' + loc, 1.0, 2.4, 'flrb', layer=STREET, place=loc)


# ---------------------------------------------------------------- where nobody goes
def finds(m):
    rows = {i.split(':')[1]: i for i in m.bible if i.startswith('mark:find_')}
    where = collections.defaultdict(list)
    for k in rows:
        where[k.split('_')[1]].append(k)
    when = lambda k: m.bible[rows[k]].get('when') or {}

    def hang(k, at, w, h, layer, town, b=None):
        if when(k):
            return m.spot(k, [(when(k), rows[k])], at, w, h, 'find', layer, town, b)
        return m.put(rows[k], at, w, h, 'find', layer, town, b, apart=0)
    # Tunnels: the wall is `half` from the middle; people walk in the middle.
    for tid, keys, town in (('storm_drain', where['drain'], 'dallas'), ('lead_mine', [k for k in where['mine'] if k != 'find_mine_low'], 'joplin'), ('mine_quarry', ['find_mine_low'], 'joplin')):
        t = next((t for t in m.w.struct['tunnels'] if t['id'] == tid), None)
        if not t:
            continue
        pts = [(p[0] / 100, p[1] / 100, p[2] / 100) for p in t['pts']]
        total = len(pts)
        half = t['half'] / 100
        order = sorted(keys)
        extra = [] if tid != 'storm_drain' else [('election:swin_count', 0.5, 0.7), ('handbill:possum_break', 0.2, 0.27), ('film:thing_attic', 0.69, 1.03), ('logo', 0, 0)][:3]
        n = len(order) + len(extra)
        for i, k in enumerate(order + extra):
            at = total * (i + 0.6) / (n + 0.4)
            j = min(total - 2, max(1, int(at)))
            if k == 'find_drain_bank':
                b = m.w.places['dallas_bank']
                j = min(range(1, total - 1), key=lambda q: math.hypot(pts[q][0] - b['ux'] / 100, pts[q][1] - b['uy'] / 100))
            p, q = pts[j], pts[j + 1]
            d = math.dist(p[:2], q[:2]) or 1
            hx, hy = (q[0] - p[0]) / d, (q[1] - p[1]) / d
            side = 1 if i % 2 else -1
            if isinstance(k, str) and k.endswith('_b'):
                side = 1 if (i - 1) % 2 else -1
            wx, wy = p[0] - hy * side * (half - 0.11), p[1] + hx * side * (half - 0.11)
            yaw = math.degrees(math.atan2(-hx * side, hy * side))
            low = min(1.35, t['height'] / 100 * 0.6)
            if isinstance(k, str):
                w = 0.95
                hang(k, (wx, wy, p[2] + low, yaw), w, w / 2, SMALL, town)
            elif k[0] in m.art.all:
                m.put(k[0], (wx, wy, p[2] + low, yaw), k[1] * 0.8, k[2] * 0.8, 'find', SMALL, town, apart=0)
            m.under.append((wx, wy))
    # Roofs: the inner face of the parapet at the back, where the janitor smokes. Towns with stairs to them.
    for town in ('dallas', 'joplin'):
        keys = sorted(k for k in where['roof'] if m.bible[rows[k]]['at'][0] == town)
        pool = [b for b in m.w.data['buildings'] if b.lot['town'] == town and b.spec.get('roof') == 'flat' and b.spec.get('fire_escape') and b.spec.get('wall') in ('brick', 'stone') and b.w > 6]
        pool.sort(key=lambda b: seeded('roof', b.id).random())
        n = 0
        while keys and n < len(pool):
            b = pool[n]
            n += 1
            two = [k for k in keys if k[:-2] == keys[0][:-2] and keys[0][-2:] in ('_a', '_b')] or [k for k in keys if k == keys[0] or k == keys[0] + '_two']
            for i, k in enumerate(two):
                v = (i - (len(two) - 1) / 2) * 1.6
                x, y = b.world(-b.plan.d / 2 + 0.31, v)
                hang(k, (x, y, b.z + b.plinth + b.plan.top + 0.68, b.yaw), 1.4, 0.7, SMALL, town, b)
                keys.remove(k)
        # And the tanks: names of the house in strips round the wood.
    tanks(m)
    # Cellars, water closets, rented rooms, vaults, barns: the same words never twice in a town.
    kinds = dict(cellar=(('cellar', 'store', 'storage'), 1.45), wc=(('wc', 'bath'), 1.45), room=(('bed', 'waiting'), 1.35), vault=(('vault',), 1.5), barn=(('barn', 'stable'), 1.4))
    for part, (rooms, z) in kinds.items():
        keys = sorted(where[part])
        i = 0
        for b in sorted((b for b in m.w.data['buildings'] if b.enter and not m.grave(b.x, b.y)), key=lambda b: seeded(part, b.id).random()):
            use = use_of(b)
            if part == 'room' and use not in ('hotel', 'motel', 'hospital', 'office', 'train_station') or part == 'cellar' and not any(r.level < 0 for r in b.plan.rooms):
                continue
            if part == 'wc' and use == 'home':
                continue
            got = [r for r in b.plan.rooms if r.kind in rooms and (part != 'cellar' or r.level < 0)]
            if not got:
                continue
            for off in range(len(keys)):
                k = keys[(i + off) % len(keys)]
                if k.endswith('_b') or not m.alone(rows[k], b.x, b.y, 260) or (k.startswith('find_room_wait')) != (got[0].kind == 'waiting') and part == 'room':
                    continue
                rnd = seeded('find', b.id)
                a = m.art[rows[k]]['m']
                pair = [k] + ([k[:-2] + '_b'] if k.endswith('_a') else [])
                for q in pair:
                    at = indoor_spot(m, b, got[0], a[0], a[1], z - 0.25 * pair.index(q), rnd, m.inner)
                    if at:
                        m.by_art[rows[q]].append((b.x, b.y))
                        hang(q, at, a[0], a[1], INSIDE, b.lot['town'], b)
                i += off + 1
                break


def tanks(m):
    """Wooden water tanks on the roofs: the name of a hotel or a brand painted round them, in strips, because the wood is round."""
    for b in m.w.data['buildings']:
        if not b.spec.get('water_tank'):
            continue
        r = next((r for r in m.w.rows(b) if r['m'] == 'kit:water_tank'), None)
        if not r:
            continue
        rnd = seeded('tank', b.id)
        art = m.choose([a for a in m.art.names('painted:') if a.partition(':')[2] in m.brand and len(a) < 30 and m.fits_here(a, b.lot['town'])], b.x, b.y, rnd, 400)
        if not art:
            continue
        cx, cy = b.world(r['x'], r['y'])
        u0, v0, u1, v1 = m.art[art]['rect']
        n, radius, spread = 7, 1.5, 150.0
        wide = 2 * radius * math.sin(math.radians(spread / n / 2)) + 0.012
        m.by_art[art].append((b.x, b.y))
        for i in range(n):
            # The strip nearest to the left of somebody in the street comes first: that is the building's own right.
            a = b.yaw + spread * (0.5 - (i + 0.5) / n)
            c, s = turned(a)
            m.rows.append(dict(a=art, x=cx + c * (radius + 0.02), y=cy + s * (radius + 0.02), z=b.z + b.plinth + r['z'] + 4.5, yaw=a % 360, w=wide, h=0.75, d=0.004, k='tank', l=FAR, t=b.lot['town'], b=b.id, p=0.0, r=0.0, cut=((u0 + (u1 - u0) * i / n), v0, (u0 + (u1 - u0) * (i + 1) / n), v1)))
        m.count['tank'] += 1
        m.outdoor[int(cx // 40), int(cy // 40)].append(dict(a=art, x=cx, y=cy, z=b.z + b.plan.top + 4, yaw=b.yaw, w=3.6, h=0.75))


# ---------------------------------------------------------------- sheets on the walls of rooms
PUBLIC = 'banking public shop cafe barber lobby bar garage waiting court nave ward floor casino pool press newsroom hall office guard cell living kitchen'.split()
OF_USE = {'garage': ('garage', 'parts'), 'jail': ('jail',), 'police': ('police',), 'speakeasy': ('speakeasy',), 'store': ('store', 'general', 'hardware', 'grocery', 'feed', 'drugs', 'dry', 'bakery'), 'house': ('house', 'home'), 'home': ('home',)}


def sheets(m):
    """Notices, calendars, price boards and photographs (records "wall"). Pages: walls_a is Grapevine, walls_b everybody else, so a room asks for one of them. No light, no shadow,
    gone after 26 m like everything indoors. A bare wall gets the large ones first; seven in a room at most, one for every three metres of wall."""
    all_ = [a for a in m.art.names('wall:')]
    if not all_:
        m.notes.append('no sheets for walls: run assets-src/brands/walls.py')
        return
    own = collections.defaultdict(list)
    for a in all_:
        for at in m.art[a].get('at') or ():
            own[at].append(a)

    def hang(b, room, a, rnd):
        w, h = m.art[a]['m']
        town = b.lot['town'] or 'country'
        low = max(h / 2 + 1.08, 1.55) if m.art[a]['rank'] < 3 else 1.5
        z = min(low if h < 0.95 else h / 2 + 0.95, (room.h or 3.0) - h / 2 - 0.12)
        at = indoor_spot(m, b, room, w, h, z, rnd, m.inner)
        if not at:
            return False
        when = m.art[a].get('when') or {}
        if when:
            m.spot('wall_%s_%s' % (b.id, a[5:]), [({}, None), (when, a)], at, w, h, 'wall', INSIDE, town, b, d=0.3)
            m.by_art[a].append((at[0], at[1]))
        else:
            m.put(a, at, w, h, 'wall', INSIDE, town, b, d=0.3, apart=0)
        pad = m.art[a].get('pad')
        if pad:
            x, y, z_, yaw = at
            c, s = turned(yaw)
            v, up = ((pad[0] + pad[2]) / 2 - 0.5) * w, (0.5 - (pad[1] + pad[3]) / 2) * h
            m.months.append(dict(x=x + c * 0.005 + s * v, y=y + s * 0.005 - c * v, z=z_ + up, yaw=yaw, w=(pad[2] - pad[0]) * w, h=(pad[3] - pad[1]) * h, t=town, b=b.id))
        return True
    for b in sorted(m.w.data['buildings'], key=lambda b: b.id):
        if not b.enter or m.grave(b.x, b.y) or b.spec.get('lamps') == 'off' and b.id not in own:
            continue
        rnd = seeded('sheets', b.id)
        use, town = b.spec.get('use') or 'home', b.lot['town']
        kinds = {use, use_of(b)} | {k for k, v in OF_USE.items() if use in v}
        fits = lambda a: not m.art[a].get('at') and kinds & set(m.art[a].get('uses') or ()) and m.art[a].get('town') in (None, town) and m.art[a].get('region') in (None, 'all', m.region(town, b.x, b.y))
        mine = own.get(b.id, []) + own.get(b.lot.get('loc') or '-', [])
        here = set()
        rooms = sorted(b.plan.rooms, key=lambda r: (PUBLIC.index(r.kind) if r.kind in PUBLIC else 99, r.level != 0))
        for a in sorted(set(mine), key=lambda a: (m.art[a]['rank'], -m.art[a]['m'][0] * m.art[a]['m'][1], a)):
            if not any(hang(b, r, a, rnd) for r in rooms if r.kind in PUBLIC and r.level == 0 or r.kind == 'manager' or len(rooms) < 3):
                m.notes.append('no wall for %s in %s' % (a, b.id))
            here.add(a)
        pool = [a for a in all_ if fits(a)]
        for n, room in enumerate(rooms):
            if room.kind not in PUBLIC + ['manager', 'armoury', 'bunk', 'surgery', 'dining', 'bed', 'back', 'work']:
                continue
            long = 2 * (room.x1 - room.x0 + room.y1 - room.y0)
            left = min(7, int(long / 3)) - len(here) if n == 0 else min(3, int(long / 6)) if room.kind in PUBLIC[:16] and use != 'home' else 1 if rnd.random() < (0.55 if use == 'home' else 0.35) else 0
            named = lambda a: any(q.split(':')[-1] == room.kind and q.split(':')[0] in kinds for q in m.art[a].get('rooms') or ())
            can = [a for a in pool if a not in here and (named(a) if m.art[a].get('rooms') else n == 0 or use == 'home' or room.kind in ('hall', 'office', 'waiting', 'guard'))]
            rnd.shuffle(can)
            can.sort(key=lambda a: (m.art[a]['rank'], len(m.by_art[a])))
            for a in can:
                if left <= 0:
                    break
                if m.alone(a, b.x, b.y, 45) and hang(b, room, a, rnd):
                    here.add(a)
                    left -= 1


# ---------------------------------------------------------------- rooms
def interiors(m):
    import world_buildings_furnish as furnish_
    pictures = [p for p in m.art.names('picture:')]
    calendars = m.art.names('calendar:')
    for b in sorted(m.w.data['buildings'], key=lambda b: b.id):
        if not b.enter or m.grave(b.x, b.y):
            continue
        rnd = seeded('rooms', b.id)
        town = b.lot['town'] or 'country'
        use = use_of(b)
        here = set()
        lonely = b.spec.get('lamps') == 'off' or use == 'ruin'

        def world(i, dx=0.0, dy=0.0, dz=0.0, turn=0.0):
            ox, oy = rot(dx, dy, i['r'])
            x, y = b.world(i['x'] + ox, i['y'] + oy)
            return x, y, b.z + b.plinth + i['z'] + dz, (b.yaw + i['r'] + turn) % 360

        def one(arts, x, y, apart):
            a = m.choose([q for q in arts if q not in here], x, y, rnd, apart)
            if a:
                here.add(a)
            return a
        cards = [c for c in m.art.names('window_card:') if use in m.art[c].get('uses', ()) and m.art[c].get('town') in (None, b.lot['town'])]
        shown = 0
        for room in b.plan.rooms:
            goods = 0
            for i in room.items:
                n = i['n']
                key = '%s@%.2f,%.2f,%.2f' % (n, i['x'], i['y'], i['z'])
                if n == 'calendar_wall':
                    x, y, z, yaw = world(i, 0.004, 0, 0.12)
                    a = one([q for q in calendars if m.fits_here(q, b.lot['town'])] or calendars, x, y, 40)
                    if a:
                        m.replaced[b.id].append(key)
                        w, h = m.art[a]['m']
                        m.put(a, (x, y, z + 0.08, yaw), w, h, 'calendar', INSIDE, town, b, apart=0)
                        p = m.art[a]['pad']
                        # The leaf of the month lies on the pad; u runs to the reader's right, which is the wall's own left.
                        c, s = turned(yaw)
                        v = ((p[0] + p[2]) / 2 - 0.5) * w
                        up = (0.5 - (p[1] + p[3]) / 2) * h
                        m.months.append(dict(x=x + c * 0.005 + s * v, y=y + s * 0.005 - c * v, z=z + 0.08 + up, yaw=yaw, w=(p[2] - p[0]) * w, h=(p[3] - p[1]) * h, t=town, b=b.id))
                elif n == 'picture_frame' and not lonely:
                    x, y, z, yaw = world(i, 0.012, 0, 0.3)
                    if rnd.random() < (0.1 if use == 'home' else 0.2) and shown < 2:
                        a = one([p for p in pictures if p != 'picture:black_sunday' or town == 'boise_city'], x, y, 22)
                        if a:
                            shown += 1
                            m.replaced[b.id].append(key)
                            w, h = m.art[a]['m']
                            k = min(1.0, 0.56 / w)
                            w, h = w * k, h * k
                            m.put(a, (x, y, z, yaw), w, h, 'picture', INSIDE, town, b, apart=0)
                            c, s = turned(yaw)
                            tint = ('3a2a1c', '6a4a24', '1f1a16', '8a6a34')[rnd.randrange(4)]
                            for q in (-1, 1):
                                m.box('trim', x - s * q * (w / 2 + 0.015) + c * 0.008, y + c * q * (w / 2 + 0.015) + s * 0.008, z, yaw, 0.026, 0.03, h + 0.06, INSIDE, tint, town=town)
                                m.box('trim', x + c * 0.008, y + s * 0.008, z + q * (h / 2 + 0.015), yaw, 0.026, w, 0.03, INSIDE, tint, town=town)
                elif n in ('counter_shop', 'counter_lunch', 'bar_counter', 'desk_front') and goods < 2:
                    goods += 1
                    top = furnish_.ITEMS[n][2]
                    # The customer stands in front of the counter, where its yaw points.
                    x, y, z, yaw = world(i, 0.2, 0.62, top + 0.14)
                    a = one(cards, x, y, 40) if goods == 1 else None
                    if a and not near_item(room, i, 0.62, 0.3):
                        m.put(a, (x, y, z, yaw), 0.42, 0.28, 'counter_card', INSIDE, town, b, d=0.4, apart=0)
                    if n in ('bar_counter', 'counter_lunch', 'desk_front'):
                        a = one(m.art.names('matchbook:'), x, y, 12)
                        if a:
                            x, y, z, yaw = world(i, 0.18, -0.5, top + 0.004, rnd.uniform(-60, 60))
                            w, h = m.art[a]['m']
                            m.put(a, (x, y, z, yaw), w, h, 'matchbook', INSIDE, town, b, d=0.6, apart=0, pitch=90)
                    elif not near_item(room, i, -0.55, 0.45):
                        forms = dict(drugs=['bottle', 'carton'], hardware=['can'], feed=['can'], parts=['can'], tailor=['carton'], dry=['carton'], shoes=['carton'], radio=['carton'], jeweler=['carton'], laundry=['carton'], barber=['bottle']).get(use, ['can', 'carton'])
                        gx, gy = rot(0.1, -0.55, i['r'])
                        pyramid(m, b, i['y'] + gy, i['x'] + gx, i['z'] + top, b.yaw + i['r'], forms, rnd, town, 4 if forms != ['carton'] else 3, INSIDE)
                elif n == 'shelf_wall':
                    for q in range(3):
                        x, y, z, yaw = world(i, 0.12, -0.32 + 0.27 * q, 0.41, rnd.uniform(-12, 12))
                        a = label(m, (['can'], ['carton', 'packet'], ['bottle', 'tin'])[(q + rnd.randrange(3)) % 3], x, y, rnd, b.lot['town'], 6)
                        if a and rnd.random() < (0.9 if not lonely else 0.3):
                            m.by_art[a].append((x, y))
                            ware(m, a, x, y, z, yaw, town, b, INSIDE)
                elif n == 'pew' and rnd.random() < 0.5:
                    x, y, z, yaw = world(i, 0.0, rnd.uniform(-0.7, 0.7), 0.462, rnd.uniform(-70, 70))
                    a = one(m.art.names('fan:'), x, y, 0)
                    if a:
                        m.put(a, (x, y, z, yaw), 0.26, 0.286, 'fan', INSIDE, town, b, d=0.3, apart=0, pitch=90)
                elif n == 'table_poker':
                    for q in range(9):
                        a = rnd.choice(m.art.names('card:')) if q % 3 else rnd.choice(m.art.names('cardback:'))
                        ang = rnd.uniform(0, 360)
                        x, y, z, yaw = world(i, 0.38 * math.cos(ang), 0.38 * math.sin(ang), 0.765 + 0.0012 * q, rnd.uniform(0, 360))
                        m.put(a, (x, y, z, yaw), 0.0635, 0.0889, 'card', INSIDE, town, b, d=0.1, apart=0, pitch=90)
                elif n in ('desk_banker', 'teller_cage', 'deposit_boxes', 'safe') and n == 'desk_banker':
                    a = one([q for q in m.art.names('note:')], b.x, b.y, 0)
                    if a:
                        x, y, z, yaw = world(i, 0.12, 0.3, 0.79, rnd.uniform(-30, 30))
                        m.put(a, (x, y, z, yaw), 0.18, 0.077, 'note', INSIDE, town, b, d=0.1, apart=0, pitch=90)
            if room.kind in ('shack', 'wc') and use in ('home', 'privy', 'camp', 'shed') or (room.kind in ('office', 'barber', 'newsroom', 'waiting', 'guard') and rnd.random() < 0.3):
                # Newspaper keeps the wind out; the best strip is pinned where the barber can see it.
                paper = m.art.names('comic:') if room.kind not in ('shack', 'wc') else m.art.names('comic:') + m.art.names('ad:')
                for q in range(1 if room.kind not in ('shack',) else 4):
                    a = one(paper, b.x, b.y, 26)
                    if not a:
                        break
                    w, h = m.art[a]['m']
                    k = 1.0 if a.startswith('comic') else 2.2
                    at = indoor_spot(m, b, room, w * k, h * k, rnd.uniform(1.15, 1.75), rnd, m.inner)
                    if at:
                        m.put(a, at, w * k, h * k, 'newsprint', INSIDE, town, b, apart=0, d=0.2)
            if room.kind in ('lobby', 'waiting', 'cafe', 'bar', 'pool', 'barber', 'hall') and use not in ('home', 'police', 'prison') and rnd.random() < (0.5 if room.kind != 'hall' else 0.12):
                a = m.choose([q for q in m.art.names('handbill:') if not m.art[q].get('when') and m.art[q].get('town') in (None, b.lot['town']) and m.art[q].get('region') in ('all', m.region(b.lot['town'], b.x, b.y))], b.x, b.y, rnd, 60)
                at = a and indoor_spot(m, b, room, 0.2, 0.27, 1.5, rnd, m.inner)
                if at:
                    m.put(a, at, 0.2, 0.27, 'handbill', INSIDE, town, b, apart=0, d=0.2)
            if room.label in ('Foyer',) and use in ('theatre',):
                for q in range(4):
                    at = indoor_spot(m, b, room, 0.72, 1.06, 1.55, rnd, m.inner)
                    if at:
                        order = sorted(m.art.names('film:'), key=lambda f: (m.art[f]['released'], f))[q::4]
                        m.spot('foyer_%d' % q, [({}, order[0])] + [({'from': m.art[f]['released']}, f) for f in order[1:]], at, 0.69, 1.03, 'film', INSIDE, town, b)


def near_item(room, i, dy, r):
    """Something else stands on this part of the counter."""
    ox, oy = rot(0.1, dy, i['r'])
    return any(o is not i and o['z'] > i['z'] + 0.5 and math.hypot(o['x'] - i['x'] - ox, o['y'] - i['y'] - oy) < r for o in room.items)


# ---------------------------------------------------------------- nothing without something to read
def reading(m, x, y, z, hx, hy, reach=1.0):
    """Signs somebody at this point, looking this way, can read. A letter is read from about 25 times the width of its sign, at most 130 m."""
    out = []
    i, j = int(x // 40), int(y // 40)
    for a in range(-3, 4):
        for c in range(-3, 4):
            for r in m.outdoor.get((i + a, j + c), ()):
                dx, dy = r['x'] - x, r['y'] - y
                n = math.hypot(dx, dy)
                if n < 1.0 or n > min(130.0, 25.0 * r['w'] * reach + 4) or (dx * hx + dy * hy) < 0.42 * n:
                    continue
                nx, ny = turned(r['yaw'])
                face = -(dx * nx + dy * ny) / n
                if (abs(face) if r.get('g') == 'neon' or r.get('k') == 'bracket' else face) < 0.26:
                    continue
                if m.w.sees(x, y, z, r['x'] + nx * 0.4, r['y'] + ny * 0.4, r['z'], m.w.buildings.get(r.get('b'))) or n < 7:
                    out.append(r)
    return out


def names_as_signs(m):
    """The painted names of the shops count: enter them where the building pieces put them."""
    for b in m.w.data['buildings']:
        sign = b.spec.get('sign')
        if not sign or b.spec.get('boarded') and False:
            continue
        x, y = b.world(b.plan.d / 2 + 0.1 + (b.spec.get('porch') or 0), 0)
        m.outdoor[int(x // 40), int(y // 40)].append(dict(a='name:' + str(sign[1]), x=x, y=y, z=b.z + b.plinth + b.plan.floor(0).h - 0.5, yaw=b.yaw, w=min(4.4, b.plan.w - 0.5), h=0.7, b=b.id, name=True))


def street_points(m, step=14.0):
    for e in m.w.edges:
        if not e['town'] or e['kind'] == 'alley':
            continue
        for x, y, z, hx, hy in walk(e['pts'], step):
            for s in (1, -1):
                yield e, x, y, z + 1.6, hx * s, hy * s


def walk(pts, step, start=5.0):
    at, want = 0.0, start
    for (x0, y0, z0), (x1, y1, z1) in zip(pts, pts[1:]):
        n = math.hypot(x1 - x0, y1 - y0)
        while n and want <= at + n:
            t = (want - at) / n
            yield x0 + (x1 - x0) * t, y0 + (y1 - y0) * t, z0 + (z1 - z0) * t, (x1 - x0) / n, (y1 - y0) / n
            want += step
        at += n


def plates(m, town):
    """Iron plates sold here: the long ones with a motto and the square ones with nothing but the mark."""
    return [a for a in m.art.names('enamel:') + m.art.names('logo:') if m.fits_here(a, town) and m.brand[m.art[a]['brand']]['group'] not in ('spirit', 'vote')]


def plate(m, art, at, wide, town):
    w, h = (wide, wide / 2) if art.startswith('enamel') else (wide * 0.72, wide * 0.72)
    return m.put(art, at, w, h, 'enamel', STREET, town, d=0.6, apart=0)


def fill_streets(m):
    for again in range(3):
        if not fill_once(m, again):
            break


def fill_once(m, again):
    """Where a view has nothing to read, the lamp posts and telegraph poles get plates and handbills, and corners a sign on a post."""
    posts = [p for p in m.w.props if p['n'] in ('street_lamp', 'telegraph_pole') and p['town'] != 'country' and not on_road(m, p['x'], p['y'])]
    cells = collections.defaultdict(list)
    for p in posts:
        cells[int(p['x'] // 40), int(p['y'] // 40)].append(p)
    empty = 0
    for e, x, y, z, hx, hy in street_points(m, 10.0 if not again else 14.0):
        if reading(m, x, y, z, hx, hy, 1.0 if not again else 0.85) or m.grave(x, y):
            continue
        empty += 1
        town = e['town']
        rnd = seeded('fill', e['id'], round(x), round(y), round(hx), round(hy))
        region = REGION[town]
        i, j = int(x // 40), int(y // 40)
        ahead = []
        # One plate on each side of a post.
        way = round(math.degrees(math.atan2(hy, hx)) / 90) % 4
        for a in (-1, 0, 1):
            for c in (-1, 0, 1):
                for p in cells.get((i + a, j + c), ()):
                    dx, dy = p['x'] - x, p['y'] - y
                    n = math.hypot(dx, dy)
                    if 5 < n < 24 and dx * hx + dy * hy > 0.6 * n and (id(p), way) not in m.busy:
                        ahead.append((abs(n - 13), id(p), p))
        ahead.sort(key=lambda q: (round(q[0], 3), q[2]['x'], q[2]['y']))
        done = False
        for _, _, p in ahead[:4]:
            yaw = math.degrees(math.atan2(-hy, -hx))
            c, s = turned(yaw)
            r = 0.13 if p['n'] == 'street_lamp' else 0.17
            if rnd.random() < 0.55 or p['n'] == 'street_lamp':
                art = m.choose(plates(m, town), p['x'], p['y'], rnd, 110)
                if art:
                    done = plate(m, art, (p['x'] + c * r, p['y'] + s * r, p['z'] + 2.45, yaw), 0.8, town)
            if not done and id(p) not in m.papered:
                st = campaign(m, town, region, p['x'], p['y'])
                if st:
                    m.papered.add(id(p))
                    done = m.spot('vote_pole_%s_%d' % (e['id'], int(x)), st, (p['x'] + c * r, p['y'] + s * r, p['z'] + 1.75, yaw), 0.5, 0.7, 'election', STREET, town)
            if done:
                m.busy.add((id(p), way))
                break
        if not done:
            for d in (12, 16, 9, 20, 24, 7) if not again else (6, 9, 13, 18):
                for side in (1, -1):
                    for off in (0.75, 1.3, 2.2, 3.2):
                        k = (e['half'] + e['walk'] * 0 + off) * side
                        px, py = x + hx * d - hy * k, y + hy * d + hx * k
                        q = quad(px, py, 0.8, 0.8, 0)
                        if any(lots_.overlap(q, b.quad(0.3)) for b in m.w.near(px, py)) or any(p['n'] not in compile_.FLAT and math.hypot(p['x'] - px, p['y'] - py) < 0.5 + max(p['w'], p['d']) / 2 for p in m.w.props_near(px, py)):
                            continue
                        if on_road(m, px, py) or any(math.hypot(px - a, py - b) < 1.5 for a, b, _ in m.used_ground.get((int(px // 40), int(py // 40)), ())) or by_door(m, px, py):
                            continue
                        art = m.choose(plates(m, town), px, py, rnd, 90)
                        yaw = math.degrees(math.atan2(-hy, -hx)) - 8 * side
                        if art:
                            at = m.standing(px, py, yaw, 0.9, 0.45, 1.75, town, posts=1, thick=0.07, back=False, mat='iron')
                            done = plate(m, art, at, 0.9, town)
                            break
                    if done:
                        break
                if done:
                    break
        m.count['views filled'] += bool(done)
    m.count['views empty before'] += empty if not again else 0
    return empty


def on_road(m, x, y, margin=0.35):
    """On a carriageway."""
    i, j = int(x // 40), int(y // 40)
    for a in (-1, 0, 1):
        for c in (-1, 0, 1):
            for p, q, _, e in m.w.seg.get((i + a, j + c), ()):
                dx, dy = q[0] - p[0], q[1] - p[1]
                t = max(0.0, min(1.0, ((x - p[0]) * dx + (y - p[1]) * dy) / (dx * dx + dy * dy or 1)))
                if math.hypot(x - p[0] - dx * t, y - p[1] - dy * t) < e['half'] + margin:
                    return True
    return False


def by_door(m, x, y):
    return any(math.hypot(x - p[0], y - p[1]) < 1.4 for b in m.w.near(x, y) for p in compile_.rear_points(b))


def fill_roads(m):
    """Every 250 m of country road at least something: field signs, plates on fence posts, candidates, handbills, a name for nothing much."""
    fields = [a for a in m.art.names('boards:') if a.partition(':')[2] in m.brand]
    for e in m.w.edges:
        if e['town'] or e['name'] in SOLEMN_ROADS or e['kind'] == 'alley':
            continue
        for way in (1, -1):
            pts = e['pts'] if way > 0 else e['pts'][::-1]
            row = [(p[0], p[1], p[2], (q[0] - p[0]) / (math.dist(p[:2], q[:2]) or 1), (q[1] - p[1]) / (math.dist(p[:2], q[:2]) or 1), e) for p, q in zip(pts, pts[1:])]
            since = 34 if way > 0 else 24
            for i in range(2, len(row) - 2):
                x, y, z, hx, hy, _ = row[i]
                since += 1
                if since % 4 == 0 and near_road_thing(m, x, y, hx, hy):
                    since = 0
                if since < 50:
                    continue
                rnd = seeded('road', e['id'], way, i)
                region = m.region(None, x, y)
                town = next(t for t, q in REGION.items() if q == region)
                kind = rnd.choice(('field', 'field', 'plate', 'plate', 'vote', 'bill'))
                w, h, low, off = dict(field=(3.84, 0.72, 1.1, 3.0), plate=(1.1, 0.55, 0.85, 1.9), vote=(0.7, 0.98, 0.55, 1.9), bill=(0.62, 0.9, 0.6, 1.9))[kind]
                x, y = m.roads.verge(row[i], off)
                if not m.clear_ground(x, y, w / 2 + 0.25) or any(math.hypot(x - a, y - b) < 22 for a, b in m.small_boards):
                    continue
                yaw = math.degrees(math.atan2(-hy, -hx)) - 10
                if kind == 'field' or kind == 'plate':
                    art = m.choose([a for a in (fields if kind == 'field' else plates(m, town)) if m.fits_here(a, town)], x, y, rnd, 350)
                    if not art:
                        continue
                    at = m.standing(x, y, yaw, w, h, low, None, back=kind == 'field' or art.startswith('enamel'), mat='rawwood')
                    if kind == 'field':
                        m.put(art, at, w, h, 'field_sign', STREET, None, apart=0, d=0.6)
                    else:
                        plate(m, art, at, w, None)
                else:
                    st = campaign(m, None, region, x, y) if kind == 'vote' else films(m, x, y)
                    if not st:
                        continue
                    m.spot('%s_%s_%d' % (kind, e['id'], i * way), st, m.standing(x, y, yaw, w, h, low, None), w, h, 'election' if kind == 'vote' else 'film', STREET, None)
                m.small_boards.append((x, y))
                since = 0


def near_road_thing(m, x, y, hx, hy, reach=34.0):
    i, j = int(x // 40), int(y // 40)
    for a in (-1, 0, 1):
        for c in (-1, 0, 1):
            for r in m.outdoor.get((i + a, j + c), ()):
                if r['w'] >= 0.4 and math.hypot(r['x'] - x, r['y'] - y) < reach and turned(r['yaw'])[0] * hx + turned(r['yaw'])[1] * hy < 0.5:
                    return True
    return False


def handbills(m):
    """On walls and poles of their town, each with its months."""
    for a in m.art.names('handbill:'):
        r = m.art[a]
        towns = [r['town']] if r.get('town') else [t for t, q in REGION.items() if r.get('region') in ('all', q)]
        for town in towns:
            group = [b for b in m.w.data['buildings'] if b.lot['town'] == town and '.' not in b.id and use_of(b) not in ('home', 'church')]
            group.sort(key=lambda b: seeded(a, b.id).random())
            for b in group[:14]:
                if not m.alone(a, b.x, b.y, 180):
                    continue
                if on_wall(m, [b], [(r.get('when') or {}, a)], 0.24, 0.324, 'handbill', 'bill_%s_%s' % (a.split(':')[1], town), 1.2, 1.7, 'flr'):
                    m.by_art[a].append((b.x, b.y))
                    break
    # Three more copies of each in the city, on the poles.
    poles = [p for p in m.w.props if p['n'] in ('telegraph_pole', 'street_lamp') and p['town'] != 'country']
    for p in sorted(poles, key=lambda p: (p['x'], p['y'])):
        rnd = seeded('pole', round(p['x']), round(p['y']))
        if rnd.random() > 0.3:
            continue
        town = p['town']
        a = m.choose([q for q in m.art.names('handbill:') if not m.art[q].get('when') and m.art[q].get('town') in (None, town) and m.art[q].get('region') in ('all', REGION.get(town))], p['x'], p['y'], rnd)
        if a:
            m.papered.add(id(p))
            yaw = p['yaw'] + rnd.choice((90, 270))
            c, s = turned(yaw)
            r = 0.13 if p['n'] == 'street_lamp' else 0.18
            m.put(a, (p['x'] + c * r, p['y'] + s * r, p['z'] + 1.5, yaw), 0.24, 0.324, 'handbill', SMALL, town, apart=0, d=0.3)


def props_signs(m):
    """Letters on things that stand about: petrol globes, truck doors of the camps, the ranch gate, phone booths."""
    for p in m.w.props:
        c, s = turned(p['yaw'])
        rnd = seeded('prop', round(p['x'], 1), round(p['y'], 1))
        town = p['town']
        if m.grave(p['x'], p['y']):
            continue
        if p['n'] == 'fuel_pump_visible':
            a = m.choose([g for g in m.art.names('globe:') if not g.endswith('.back') and m.fits_here(g, town)] or [g for g in m.art.names('globe:') if not g.endswith('.back')], p['x'], p['y'], rnd, 4)
            for turn, art in ((0, a), (180, a + '.back')):
                k, q = turned(p['yaw'] + turn)
                m.put(art, (p['x'] + k * 0.1, p['y'] + q * 0.1, p['z'] + 3.1, p['yaw'] + turn), 0.42, 0.42, 'globe', STREET, town, apart=0, d=2.0, group='glow')
        elif p['n'] == 'jalopy_camp' and rnd.random() < 0.6:
            a = m.choose(m.art.names('door:'), p['x'], p['y'], rnd, 60)
            if a:
                for q in (-1, 1):
                    dx, dy = rot(-0.2, q * 0.86, p['yaw'])
                    m.put(a, (p['x'] + dx, p['y'] + dy, p['z'] + 0.95, p['yaw'] + 90 * q), 0.7, 0.35, 'door', SMALL, town, apart=0, d=0.3)
        elif p['n'] in ('market_stall', 'crate_stack', 'crate') and rnd.random() < 0.7:
            a = m.choose([q for q in m.art.names('logo:') if m.brand[q[5:]]['group'] in ('drink', 'table', 'home', 'farm', 'remedy', 'smoke', 'motor') and m.fits_here(q, town)], p['x'], p['y'], rnd, 30)
            out = {'market_stall': 0.78, 'crate_stack': 0.52, 'crate': 0.36}[p['n']]
            if a and not any(inside(b.quad(0.1), p['x'] + c * (out + 0.3), p['y'] + s * (out + 0.3)) for b in m.w.near(p['x'], p['y'])):
                out = {'market_stall': 0.78, 'crate_stack': 0.52, 'crate': 0.36}[p['n']]
                m.put(a, (p['x'] + c * out, p['y'] + s * out, p['z'] + (0.55 if p['n'] == 'market_stall' else 0.3), p['yaw']), 0.32, 0.32, 'crate', SMALL, town, apart=0, d=0.3)


# ---------------------------------------------------------------- the whole thing
def make():
    m = Map()
    m.film_spots, m.neons, m.small_boards, m.rhymes, m.rhyme_rows, m.left = [], [], [], [], [], []
    m.boats, m.creeks, m.church_done, m.papered, m.months, m.under = set(), set(), set(), set(), [], []
    m.inner, m.busy = {}, set()
    m.labels = m.art.names('label:')
    m.roads = Roads(m)

    def stage(name, fn):
        t, n = time.time(), len(m.rows) + len(m.changing)
        fn(m)
        print('  %-14s %5d  %.0f s' % (name, len(m.rows) + len(m.changing) - n, time.time() - t), flush=True)
    stage('roads', on_roads)
    stage('names', place_names)
    stage('running', running)
    stage('marks', marks)
    stage('neon', neon)
    stage('handbills', handbills)
    stage('churches', churches)
    stage('stones', stones)
    stage('buildings', lambda m: [outside(m, b) for b in sorted(m.w.data['buildings'], key=lambda b: seeded('order', b.id).random())])
    stage('finds', finds)
    stage('props', props_signs)
    names_as_signs(m)
    stage('streets', fill_streets)
    stage('country', fill_roads)
    stage('rooms', interiors)
    stage('sheets on walls', sheets)
    return m


def press(m):
    """Advertisements for the seven papers: firms of the region first. The interface picks by the number of the day."""
    out = {}
    for p in read(DATA, 'news.json'):
        if p['kind'] == 'paper':
            ads = [a for a in m.art.names('ad:') if (m.brand[m.art[a]['brand']].get('region') in ('all', p['region']))]
            ads.sort(key=lambda a: (m.brand[m.art[a]['brand']].get('town') != p['town'], seeded(p['id'], a).random()))
            out[p['id']] = dict(ads=ads, comics=m.art.names('comic:') if p['issued'] == 'daily' else [], notice=steps(m, 'ready_when', 0, ('paper',)) if p['id'] == 'dallas_dispatch' else [])
    for v in out.values():
        v['notice'] = [dict(when=w, **({'a': a} if a else {})) for w, a in v['notice']]
    return out


def fleet(m):
    """Lettering for vehicles that move: BCVehicles and the trains take it from here."""
    doors = [dict(a=a, brand=a.partition(':')[2], region=m.brand[a.partition(':')[2]].get('region', 'all'), **({'town': m.brand[a.partition(':')[2]]['town']} if m.brand[a.partition(':')[2]].get('town') else {})) for a in m.art.names('door:')]
    trains = [dict(a=r['id'], name=r['name'], station=r['at'][0]) for r in m.bible.values() if r['record'] == 'place_name' and r['kind'] == 'train']
    cars = [dict(a=a, brand=a.partition(':')[2]) for a in m.art.names('painted:') if a.partition(':')[2] in m.brand and m.brand[a.partition(':')[2]]['kind'] in ('railroad', 'railway', 'soda', 'beer', 'food', 'tinned', 'farm', 'coal', 'flour')]
    boxcars = cars or [dict(a=a, brand=a.partition(':')[2]) for a in m.art.names('painted:') if a.partition(':')[2] in m.brand][:24]
    for r in doors + trains + boxcars:  # centimetres, as drawn
        if r['a'] in m.art.all:
            r.update(w=round(m.art[r['a']]['m'][0] * 100), h=round(m.art[r['a']]['m'][1] * 100))
    return dict(doors=doors, trains=trains, boxcars=boxcars)


def write(m):
    used = set()
    cm = lambda v: int(round(v * 100))
    mm = lambda v: round(v * 100, 1)

    def place(r):
        out = dict(x=mm(r['x']), y=mm(r['y']), z=mm(r['z']), yaw=round(r['yaw'], 1), w=mm(r['w']), h=mm(r['h']), d=round(r['d'] * 100, 2), k=r['k'], l=r['l'], t=r['t'])
        for k in ('b', 'g'):
            if r.get(k):
                out[k] = r[k]
        if r.get('p'):
            out['p'] = round(r['p'], 1)
        if r.get('cut'):
            out['cut'] = [round(v, 5) for v in r['cut']]
        return out
    rows = []
    for r in m.rows:
        used.add(r['a'])
        rows.append(dict(a=r['a'], **place(r)))
    changing = []
    for r in m.changing:
        st = []
        for s in r['states']:
            q = dict(when=s['when'])
            if s.get('a'):
                used.add(s['a'])
                q.update(a=s['a'], w=mm(s['w']), h=mm(s['h']))
            st.append(q)
        q = dict(id=r['id'], **place(r))
        for k in ('rotate', 'place'):
            if r.get(k):
                q[k] = r[k]
        changing.append(dict(q, states=st))
    paper, cars = press(m), fleet(m)
    for p in paper.values():
        used |= set(p['ads']) | set(p['comics']) | {s['a'] for s in p['notice'] if s.get('a')}
    for v in cars.values():
        used |= {q['a'] for q in v}
    months = m.art.names('month:')
    used |= set(months)
    # The posters torn in the rain and the cards in a pocket are for others to use: every picture is in the table.
    art = {a: dict(page=q['page'], rect=[round(v, 5) for v in q['rect']]) for a, q in sorted(m.art.all.items()) if a in used}
    tubes = {}
    for r in m.rows:
        if r['k'] == 'neon':
            tubes[r['a']] = [dict(g=t['group'], c=t['gas'], p=[v for q in thin(t['line']) for v in (round(q[0], 4), round(q[1], 4))]) for t in m.art[r['a']]['tubes']]
    data = dict(
        about='Made by tools/worldgen/brands.py; do not edit. Format: docs/unreal/brands.md. Centimetres, Unreal axes; x y z = middle of the back of the picture, yaw = the way it looks.',
        pages={p: q for p, q in sorted(m.art.pages.items()) if any(m.art[a]['page'] == p for a in used)},
        art=art, tubes=tubes, places=rows, changing=changing,
        months=dict(arts={a.split(':')[1]: a for a in months}, places=[{k: (mm(v) if k in 'xyzwh' else round(v, 1) if k == 'yaw' else v) for k, v in q.items()} for q in m.months]),
        boxes=[dict(m=b['m'], x=mm(b['x']), y=mm(b['y']), z=mm(b['z']), yaw=round(b['yaw'], 1), s=[round(v * 100, 1) for v in b['s']], l=b['l'], t=b['t'], **({'tint': b['tint']} if b['tint'] else {})) for b in m.boxes],
        models=[dict(m=q['m'], area=q['area'], x=mm(q['x']), y=mm(q['y']), z=mm(q['z']), yaw=round(q['yaw'], 1), l=q['l'], t=q['t']) for q in m.models],
        replaced={k: v for k, v in sorted(m.replaced.items())}, rhymes=m.rhyme_rows, press=paper, fleet=cars)
    path = os.path.join(DATA, 'brand_placements.json')
    line = lambda v: json.dumps(v, separators=(',', ':'), ensure_ascii=False)
    with open(path, 'w', encoding='utf-8', newline='\n') as f:
        f.write('{\n')
        for n, (k, v) in enumerate(data.items()):
            tail = ',\n' if n < len(data) - 1 else '\n'
            if isinstance(v, list):
                f.write('"%s":[\n' % k + ',\n'.join(line(q) for q in v) + '\n]' + tail)
            elif k in ('art', 'pages', 'replaced', 'press', 'tubes'):
                f.write('"%s":{\n' % k + ',\n'.join('%s:%s' % (json.dumps(a), line(b)) for a, b in v.items()) + '\n}' + tail)
            else:
                f.write('"%s":%s' % (k, line(v)) + tail)
        f.write('}\n')
    return path, data


def thin(line, eps=0.0022):
    """Fewer points for a bent tube (Douglas and Peucker)."""
    if len(line) < 3:
        return line
    (x0, y0), (x1, y1) = line[0], line[-1]
    n = math.hypot(x1 - x0, y1 - y0)
    far, at = 0.0, 0
    for i, (x, y) in enumerate(line[1:-1], 1):
        d = abs((x1 - x0) * (y - y0) - (y1 - y0) * (x - x0)) / n if n > 1e-9 else math.hypot(x - x0, y - y0)
        if d > far:
            far, at = d, i
    if far <= eps:
        return [line[0], line[-1]]
    return thin(line[:at + 1], eps)[:-1] + thin(line[at:], eps)


def main(argv):
    t = time.time()
    m = make()
    import brands_check
    path, data = write(m)
    errors = brands_check.check(m, data)
    print('%s, %.1f MB, %.0f s' % (path, os.path.getsize(path) / 1e6, time.time() - t))
    if '--map' in argv:
        brands_check.pictures(m)
    return 1 if errors else 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
