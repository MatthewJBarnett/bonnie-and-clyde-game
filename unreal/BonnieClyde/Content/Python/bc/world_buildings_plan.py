"""Turns a design (nested splits of a rectangle, floor by floor) into rooms, doors, windows and stairs. Pure Python.

Building space, in metres: x forwards to the street, y to the right for somebody looking out of the front door, z up,
0,0,0 = centre of the footprint at ground floor level. This is Unreal's own handedness.

A layout is a room kind ('shop', 'bed:Ruby') or a split:
    X((4, 'shop'), (-1, 'back'))   strips from the FRONT to the back
    Y((3, 'hall'), (-1, 'bed'))    strips from LEFT (low y) to right
Positive sizes are metres, negative ones share what is left in proportion.
"""
import heapq
import math

# The kit's grid (SourceArt/buildings/KIT.md): wall pieces are one bay or half a bay wide, openings sit in the middle of a bay.
BAY = 2.5
STEP = BAY / 2
STAIR_W, STAIR_L = 2.5, 5.0
SLAB = 0.3

# How unpleasant it is to have to walk through a room of this kind to reach another one.
THROUGH = dict(hall=1, landing=1, stair=1, lobby=1, shop=2, cafe=2, bar=2, public=2, banking=2, living=3, floor=2, work=3, garage=3, warehouse=2, nave=2, court=3, waiting=2, dining=3, kitchen=4,
               back=4, storage=5, store=5, roof=2, cellar=2, tunnel=2, office=7, bed=14, ward=6, teller=6, press=4, stage=5, gym=3, stable=3, casino=3, barn=2, bunk=6, cellblock=2, guard=5, porch=1,
               manager=12, bath=60, wc=80, closet=70, cell=90, vault=80, booth=40, pantry=40, hidden=70, dressing=20, records=12, armoury=40)


def X(*parts):
    return ('x', parts)


def Y(*parts):
    return ('y', parts)


class PlanError(Exception):
    pass


def snap(v):
    return math.floor(v / STEP + 0.5) * STEP


class Room:
    __slots__ = ('id', 'kind', 'label', 'level', 'x0', 'y0', 'x1', 'y1', 'z', 'h', 'items', 'entry', 'zones', 'dark')

    def __init__(self, rid, kind, label, level, rect, z, h):
        self.id, self.kind, self.label, self.level = rid, kind, label, level
        self.x0, self.y0, self.x1, self.y1 = rect
        self.z, self.h = z, h
        self.items, self.zones = [], []
        self.entry, self.dark = None, False

    @property
    def w(self):
        return self.y1 - self.y0

    @property
    def d(self):
        return self.x1 - self.x0

    @property
    def cx(self):
        return (self.x0 + self.x1) / 2

    @property
    def cy(self):
        return (self.y0 + self.y1) / 2

    @property
    def rect(self):
        return (self.x0, self.y0, self.x1, self.y1)


class Floor:
    def __init__(self, level, z, h):
        self.level, self.z, self.h, self.rooms = level, z, h, []


class Plan:
    """The solved building."""

    def __init__(self, w, d):
        self.w, self.d = w, d
        self.floors, self.doors, self.windows, self.links = [], [], [], []
        self.arches = []

    @property
    def rooms(self):
        return [r for f in self.floors for r in f.rooms]

    def floor(self, level):
        return next((f for f in self.floors if f.level == level), None)

    def room(self, name, level=None):
        for r in self.rooms:
            if name in (r.id, r.label, r.kind) and (level is None or r.level == level):
                return r
        return None


def split(node, rect, out):
    if isinstance(node, str):
        out.append((node, rect))
        return
    axis, parts = node
    x0, y0, x1, y1 = rect
    total = (x1 - x0) if axis == 'x' else (y1 - y0)
    fixed = sum(s for s, _ in parts if s > 0)
    share = -sum(s for s, _ in parts if s < 0)
    rest = total - fixed
    if (share and rest < 1.0) or (not share and abs(rest) > STEP * 0.51):
        raise PlanError('split of %.1f m does not fit: %s' % (total, [(s, n if isinstance(n, str) else '...') for s, n in parts]))
    at, done = 0.0, 0.0
    for i, (size, child) in enumerate(parts):
        done += size if size > 0 else rest * size / -share
        end = total if i == len(parts) - 1 else snap(done)
        if end - at < 0.99:
            raise PlanError('room %s would be %.1f m' % (child if isinstance(child, str) else '...', end - at))
        # x strips are counted from the front (high x) backwards.
        split(child, (x1 - end, y0, x1 - at, y1) if axis == 'x' else (x0, y0 + at, x1, y0 + end), out)
        at = end


def shared(a, b):
    """The wall two rooms share: (axis, constant, lo, hi). axis 'x' means the wall runs along x."""
    for axis, c, lo, hi in (('y', a.x1 if abs(a.x1 - b.x0) < 0.01 else a.x0 if abs(a.x0 - b.x1) < 0.01 else None, max(a.y0, b.y0), min(a.y1, b.y1)),
                            ('x', a.y1 if abs(a.y1 - b.y0) < 0.01 else a.y0 if abs(a.y0 - b.y1) < 0.01 else None, max(a.x0, b.x0), min(a.x1, b.x1))):
        if c is not None and hi - lo > 0.9:
            return axis, c, lo, hi
    return None


def stair_entry(room, lo, hi, axis):
    """Doors into a stair may only stand at the landing end. Returns the allowed part of the wall, or None."""
    e = room.entry
    if not e:
        return lo, hi
    x0, y0, x1, y1 = {'f': (room.x1 - 1.2, room.y0, room.x1, room.y1), 'b': (room.x0, room.y0, room.x0 + 1.2, room.y1),
                      'l': (room.x0, room.y0, room.x1, room.y0 + 1.2), 'r': (room.x0, room.y1 - 1.2, room.x1, room.y1)}[e]
    a, b = (x0, x1) if axis == 'x' else (y0, y1)
    lo, hi = max(lo, a), min(hi, b)
    return (lo, hi) if hi - lo > 0.95 else None


# Outside doors have the sizes of the kit's openings d1, d2 and g1.
WIDTH = dict(inner=0.9, wide=1.4, front=1.04, double=1.667, back=1.04, steel=1.0, cell=0.9, vault=1.2, swing=0.95, garage=2.29, barn=2.29, dock=2.29, hidden=0.8, arch=1.6)
HEIGHT = dict(front=2.2, back=2.2, double=2.6, garage=2.4, barn=2.4, arch=2.4, dock=2.4)


def _place(plan, level, a, b, wall, kind, taken, at=None, **more):
    """Finds room for a door in a wall; returns False when the wall is too short or full."""
    axis, c, lo, hi = wall
    for r in (a, b):
        if r is not None and r.entry:
            fit = stair_entry(r, lo, hi, axis)
            if fit is None:
                return False
            lo, hi = fit
    w = WIDTH[kind]
    if hi - lo < w + 0.1:
        return False
    # Off centre and near a corner leaves the longest wall for furniture.
    span = hi - lo - w
    margin = min(0.35, span / 2)
    if at is None:
        tries = [lo + margin + w / 2, hi - margin - w / 2, (lo + hi) / 2]
    else:
        tries = [lo + w / 2 + 0.05 + (span - 0.1) * at]
    step = lo + w / 2 + 0.05
    while step <= hi - w / 2 - 0.05:
        tries.append(step)
        step += 0.25
    if b is None:
        # Outside doors stand in the middle of a kit bay.
        side = more['side']
        whole = [u for s, u, half in bays(plan) if s == side and not half] or [u for s, u, half in bays(plan) if s == side]
        inside = [u for u in whole if u - w / 2 > lo - 0.01 and u + w / 2 < hi + 0.01]
        tries = sorted(inside, key=lambda u: abs(u - (lo + (hi - lo) * (0.5 if at is None else at))))
    used = taken.setdefault((level, axis, round(c, 2)), [])
    for u in tries:
        if u - w / 2 < lo - 0.001 or u + w / 2 > hi + 0.001:
            continue
        if any(abs(u - v) < (w + q) / 2 + 0.3 for v, q in used):
            continue
        used.append((u, w))
        x, y = (u, c) if axis == 'x' else (c, u)
        plan.doors.append(dict(level=level, kind=kind, axis=axis, x=round(x, 3), y=round(y, 3), w=w, h=HEIGHT.get(kind, 2.1), a=a.id if a else 'out', b=b.id if b else 'out', z=(a or b).z, **more))
        return True
    return False


def connect(plan, floor, start, wanted, taken, arches):
    """Explicit doors first, then the cheapest tree that reaches every room."""
    by = {}
    for r in floor.rooms:
        for key in (r.id, r.label, r.kind):
            by.setdefault(key, r)
    joined = {r.id: {r.id} for r in floor.rooms}

    def link(a, b):
        both = joined[a.id] | joined[b.id]
        for i in both:
            joined[i] = both

    for spec in wanted:
        a, b = by.get(spec[0]), by.get(spec[1])
        if a is None or b is None or a is b:
            continue
        options = dict(spec[2]) if len(spec) > 2 else {}
        kind = options.pop('kind', 'inner')
        wall = shared(a, b)
        if wall and _place(plan, floor.level, a, b, wall, kind, taken, **options):
            link(a, b)
        elif not options.get('optional'):
            raise PlanError('no wall for the door %s - %s' % (spec[0], spec[1]))

    dist, heap, done = {s.id: 0 for s in start}, [(0, s.id, None) for s in start], set()
    heapq.heapify(heap)
    rooms = {r.id: r for r in floor.rooms}
    while heap:
        cost, rid, via = heapq.heappop(heap)
        if rid in done:
            continue
        room = rooms[rid]
        if via is not None and rid not in joined[via]:
            a = rooms[via]
            kind = 'arch' if frozenset((a.kind, room.kind)) in arches else 'cell' if room.kind == 'cell' else 'vault' if room.kind == 'vault' else 'swing' if {a.kind, room.kind} & {'cafe'} and 'kitchen' in (a.kind, room.kind) else 'inner'
            if not _place(plan, floor.level, a, room, shared(a, room), kind, taken):
                if kind == 'inner' or not _place(plan, floor.level, a, room, shared(a, room), 'inner', taken):
                    continue
            link(a, room)
        done.add(rid)
        for other in floor.rooms:
            if other.id in done:
                continue
            wall = shared(room, other)
            if wall is None and other.id not in joined[rid]:
                continue
            if wall and any(q.entry and stair_entry(q, wall[2], wall[3], wall[0]) is None for q in (room, other)) and other.id not in joined[rid]:
                continue
            step = 0.5 if other.id in joined[rid] else THROUGH.get(room.kind, 6)
            heapq.heappush(heap, (cost + step, other.id, rid))
    lost = [r.label for r in floor.rooms if r.id not in done]
    if lost:
        raise PlanError('level %d: no door to %s' % (floor.level, ', '.join(lost)))


STACK = ('stair', 'ladder')


def solve(design):
    """design: w, d, floors [(height, layout)], optional cellar (height, layout), entry {room, at, kind}, doors, arches, side doors."""
    w, d = snap(design['w']), snap(design['d'])
    plan = Plan(w, d)
    rect = (-d / 2, -w / 2, d / 2, w / 2)
    stack = []
    if design.get('cellar'):
        h, layout = design['cellar']
        stack.append((-1, -h, h, layout))
    z = 0.0
    for i, (h, layout) in enumerate(design['floors']):
        stack.append((i, z, h, layout))
        z += h
    plan.top = z
    counts = {}
    for level, z, h, layout in stack:
        floor = Floor(level, z, h)
        cells = []
        split(layout, rect, cells)
        for text, r in cells:
            kind, _, label = text.partition(':')
            n = counts[kind] = counts.get(kind, 0) + 1
            entry = None
            if kind[:-1] in STACK and kind[-1] in 'fblr':
                kind, entry = kind[:-1], kind[-1]
            room = Room('%s%d' % (kind, n) if kind not in STACK else '%s%d_%d' % (kind, n, level + 1), kind, label or kind, level, r, z, h - SLAB)
            room.entry = entry if kind == 'stair' else None
            floor.rooms.append(room)
        plan.floors.append(floor)

    # Stairs: the same shaft on two neighbouring levels. The hatch of a ladder is any overlap of at least a square metre.
    for low, high in zip(plan.floors, plan.floors[1:]):
        for a in low.rooms:
            for b in high.rooms:
                if a.kind == b.kind and a.kind in STACK:
                    ox, oy = min(a.x1, b.x1) - max(a.x0, b.x0), min(a.y1, b.y1) - max(a.y0, b.y0)
                    if ox > 0.9 and oy > 0.9:
                        if a.kind == 'stair' and (a.rect != b.rect or a.entry != b.entry):
                            raise PlanError('stair shafts on level %d and %d differ: %s %s' % (low.level, high.level, a.rect, b.rect))
                        plan.links.append(dict(kind=a.kind, low=a.id, high=b.id, rect=(max(a.x0, b.x0), max(a.y0, b.y0), min(a.x1, b.x1), min(a.y1, b.y1)), z=low.z, rise=high.z - low.z, entry=a.entry))
    for r in plan.rooms:
        if r.kind == 'stair' and (min(r.w, r.d) < STAIR_W - 0.01 or max(r.w, r.d) < STAIR_L - 0.01):
            raise PlanError('stair %s is only %.1f x %.1f m' % (r.id, r.w, r.d))

    taken = {}
    ground = plan.floor(0)
    hd, hw = d / 2, w / 2

    def outer(room, side):
        c, touch, axis, lo, hi = {'f': (hd, room.x1, 'y', room.y0, room.y1), 'b': (-hd, room.x0, 'y', room.y0, room.y1),
                                  'l': (-hw, room.y0, 'x', room.x0, room.x1), 'r': (hw, room.y1, 'x', room.x0, room.x1)}[side]
        return (axis, c, lo, hi) if abs(c - touch) < 0.01 else None

    entries = design.get('entry') or [{}]
    entries = [entries] if isinstance(entries, dict) else entries
    start = []
    for e in entries:
        side = e.get('side', 'f')
        room = plan.room(e['room'], 0) if e.get('room') else None
        if room is None:
            front = [r for r in ground.rooms if outer(r, side)]
            front.sort(key=lambda r: (THROUGH.get(r.kind, 6), abs(r.cy)))
            room = front[0]
        wall = outer(room, side)
        if wall is None:
            raise PlanError('entrance room %s does not touch side %s' % (room.label, side))
        if not _place(plan, 0, room, None, wall, e.get('kind', 'front'), taken, at=e.get('at', 0.5), main=not start, side=side, locked=bool(e.get('locked'))):
            raise PlanError('no room for the entrance of ' + room.label)
        start.append(room)
    arches = [frozenset(a) for a in design.get('arches', ())]
    wanted = design.get('doors', ())
    for floor in plan.floors:
        if floor.level == 0:
            connect(plan, floor, start[:1], [q for q in wanted if q[-1] is not None], taken, arches)
        else:
            if floor.rooms[0].kind == 'solid':
                continue
            shafts = [r for r in floor.rooms if r.kind in STACK and any(r.id in (l['low'], l['high']) for l in plan.links)]
            if not shafts:
                raise PlanError('level %d has no stair' % floor.level)
            connect(plan, floor, shafts[:1], wanted, taken, arches)
    # A way out at the back: into the alley or yard.
    if design.get('back', True):
        order = ['back', 'kitchen', 'storage', 'hall', 'work', 'garage', 'warehouse', 'stair', 'living', 'office', 'floor']
        rear = sorted((r for r in ground.rooms if r.kind in order and outer(r, 'b')), key=lambda r: order.index(r.kind))
        for r in rear:
            if _place(plan, 0, r, None, outer(r, 'b'), design.get('back_kind', 'back'), taken, side='b', locked=design.get('back_locked', False)):
                break
    # Storeys nobody can walk to: windows and a lit room behind them, no furniture.
    for i in range(design.get('dummy_floors', 0)):
        height = design.get('storey', 3.6)
        floor = Floor(len(design['floors']) + i, plan.top, height)
        floor.rooms.append(Room('solid%d' % (i + 1), 'solid', 'solid', floor.level, rect, plan.top, height - SLAB))
        plan.floors.append(floor)
        plan.top += height
    windows(plan, design, outer, taken)
    return plan


# What the kit can put in a bay. w1 1.25 x 2.0, w2 two of 0.83, w3 2.08 wide, w4 0.83 x 1.6 for houses, yards and small rooms, shop = shopfront.
GLAZED = dict(shop='shop', cafe='shop', bath='w4', wc='w4', back='w4', storage='w4', store='w4', closet=None, vault=None, hidden=None, booth=None, stage=None, barn=None, cell='bars', cellblock='bars', armoury='bars',
              guard='bars', dressing='w4', stable='w4', pantry='w4', garage='w3', gym='w3', warehouse='w3', work='w3', nave='church', ladder=None, porch=None, tunnel=None)
WIN = dict(w1=(1.25, 2.0), w2=(2.2, 2.0), w3=(2.083, 2.0), w4=(0.833, 1.6), bars=(0.833, 1.6), church=(0.833, 2.0), shop=(2.3, 2.4))
SILL = dict(w1=0.9, w2=0.9, w3=0.9, w4=1.0, bars=1.3, church=1.2, shop=0.6)


def bays(plan):
    """Every wall piece of the four sides: (side, centre along the wall, half piece?). A left-over half bay goes to the right or back end."""
    out = []
    for side, length, lo in (('f', plan.w, -plan.w / 2), ('b', plan.w, -plan.w / 2), ('l', plan.d, -plan.d / 2), ('r', plan.d, -plan.d / 2)):
        n = int(length / BAY + 0.01)
        half = length - n * BAY > 0.1
        first = STEP if half and side in 'lr' else 0.0
        if first:
            out.append((side, lo + STEP / 2, True))
        for i in range(n):
            out.append((side, lo + first + BAY * (i + 0.5), False))
        if half and side in 'fb':
            out.append((side, lo + n * BAY + STEP / 2, True))
    return out


def side_axis(plan, side):
    return {'f': ('y', plan.d / 2), 'b': ('y', -plan.d / 2), 'l': ('x', -plan.w / 2), 'r': ('x', plan.w / 2)}[side]


def windows(plan, design, outer, taken):
    """One entry in plan.bays per wall piece, with the opening it holds; every glazed one also becomes a window that can break."""
    free, upper, rear = design.get('open_sides', 'fblr'), design.get('window', 'w1'), design.get('window_back', 'w4')
    plan.bays = []
    rhythm = design.get('window_every', 1)
    for floor in plan.floors:
        if floor.level < 0:
            continue
        for index, (side, u, half) in enumerate(bays(plan)):
            axis, c = side_axis(plan, side)
            x, y = (u, c) if axis == 'x' else (c, u)
            bay = dict(level=floor.level, side=side, u=u, x=x, y=y, half=half, hole=None, room=None)
            plan.bays.append(bay)
            door = next((d for d in plan.doors if 'out' in (d['a'], d['b']) and d['level'] == floor.level and d['side'] == side and abs((d['x'] if axis == 'x' else d['y']) - u) < 0.05), None)
            if door:
                bay.update(hole='door', door=door)
                continue
            if half or side not in free:
                continue
            room = next((r for r in floor.rooms if (lambda w: w and w[2] - 0.01 <= u - 0.65 and u + 0.65 <= w[3] + 0.01)(outer(r, side))), None)
            if room is None:
                continue
            bay['room'] = room.id
            code = GLAZED.get(room.kind, 'any')
            if code is None:
                continue
            if code == 'shop' and not (side == 'f' and floor.level == 0 and design.get('shopfront', True)):
                code = 'any'
            if code == 'any':
                code = upper if side == 'f' or design.get('grand') else rear
                if rhythm > 1 and side != 'f' and index % rhythm:
                    continue
            wall = outer(room, side)
            if code != 'shop' and (u - WIN[code][0] / 2 < wall[2] + 0.2 or u + WIN[code][0] / 2 > wall[3] - 0.2):
                code = 'w4'
            w, h = WIN[code]
            bay['hole'] = code
            plan.windows.append(dict(level=floor.level, kind=code, side=side, room=room.id, axis=axis, x=round(x, 3), y=round(y, 3), z=round(floor.z + SILL[code], 3), w=w, h=h))


def reachable(plan):
    """Rooms that can be walked to from the street."""
    graph = {}
    for d in plan.doors:
        graph.setdefault(d['a'], set()).add(d['b'])
        graph.setdefault(d['b'], set()).add(d['a'])
    for l in plan.links:
        graph.setdefault(l['low'], set()).add(l['high'])
        graph.setdefault(l['high'], set()).add(l['low'])
    seen, stack = {'out'}, ['out']
    while stack:
        for n in graph.get(stack.pop(), ()):
            if n not in seen:
                seen.add(n)
                stack.append(n)
    return seen


def turn(x, y, yaw):
    c, s = math.cos(yaw), math.sin(yaw)
    return x * c - y * s, x * s + y * c
