"""Offline checks of brand_placements.json, and pictures of the result. Called by brands.py.

Fails on: a picture that does not exist; two signs over each other; a sign in a wall, in a street or in the air; a road board on the wrong side or turned away;
rhyming boards out of order; the same picture twice within sight; anything at the places of grief; a view in a town without anything to read; more than 400 m of road without anything."""
import collections
import math
import os

from brands import PLAIN, SOLEMN_ROADS, on_road, reading, street_points, turned
from brands_kit import ART, REGION, ROOT, inside, lots_, quad

# These hang in twos on purpose, or lie in heaps.
MANY = {'goods', 'card', 'globe', 'boat', 'door', 'tank', 'react', 'matchbook', 'note', 'privy', 'shed', 'mailbox', 'crate', 'film', 'election', 'running', 'bracket', 'find'}
FREE = {'billboard', 'rhyme', 'field_sign'}
FLAT = {'matchbook', 'fan', 'card', 'note'}


def check(m, data):
    errors = []
    rows = m.rows + m.changing
    out = [r for r in rows if r['l'] != 'inside' and r['k'] not in ('goods', 'tank')]
    for r in m.rows:
        if r['a'] not in m.art.all:
            errors.append('no picture ' + r['a'])
    for r in m.changing:
        for s in r['states']:
            if s.get('a') and s['a'] not in m.art.all:
                errors.append('no picture %s in %s' % (s['a'], r['id']))
        dates = [s['when'].get('from', '') for s in r['states'] if s['when'].get('from')]
        if dates != sorted(dates):
            errors.append('steps out of order in ' + r['id'])
        if not any(s.get('a') for s in r['states']) and not m.undrawn:
            errors.append('never shows anything: ' + r['id'])
    for q in m.art.all.values():
        if not all(-1e-6 <= v <= 1 + 1e-6 for v in q['rect']):
            errors.append('outside its page: %s' % q)

    # Two over each other, on one plane.
    cells = collections.defaultdict(list)
    for r in rows:
        if r['k'] in ('goods', 'tank') or r['k'] in FLAT:
            continue
        cells[int(r['x'] // 4), int(r['y'] // 4)].append(r)
    done = 0
    for (i, j), group in cells.items():
        other = [o for a in (-1, 0, 1) for c in (-1, 0, 1) for o in cells.get((i + a, j + c), ())]
        for r in group:
            c, s = turned(r['yaw'])
            for o in other:
                if id(o) <= id(r) or math.cos(math.radians(o['yaw'] - r['yaw'])) < 0.94:
                    continue
                dx, dy, dz = o['x'] - r['x'], o['y'] - r['y'], o['z'] - r['z']
                if abs(dx * c + dy * s) < 0.2 and abs(-dx * s + dy * c) < (r['w'] + o['w']) / 2 - 0.02 and abs(dz) < (r['h'] + o['h']) / 2 - 0.02:
                    errors.append('over each other: %s and %s at %.0f %.0f' % (label(r), label(o), r['x'], r['y']))
    # In the open, on a wall, not in one.
    for r in out:
        c, s = turned(r['yaw'])
        x, y = r['x'] + c * 0.25, r['y'] + s * 0.25
        for b in m.w.near(x, y):
            if r['z'] < b.roof + 0.4 and r['z'] > b.z - 0.5 and inside(b.quad(-0.05, porch=False), x, y) and r['k'] not in ('gilt', 'window_card', 'roof') and not (r['k'] == 'film' and str(r.get('id', '')).startswith('film_window')) and r['k'] != 'find':
                errors.append('inside %s: %s' % (b.id, label(r)))
        if r['k'] in FREE or ('b' not in r and r['k'] in ('enamel', 'election', 'film', 'place_name') and r['l'] == 'street'):
            if on_road(m, r['x'], r['y'], 0.05):
                errors.append('on the road: %s at %.0f %.0f' % (label(r), r['x'], r['y']))
        if r['k'] in ('billboard', 'rhyme', 'field_sign') and r['t'] == 'country':
            near = nearest_road(m, r['x'], r['y'])
            if not near or near[0] > 16:
                errors.append('far from any road: %s, %.0f m' % (label(r), near[0] if near else 99))
            elif abs(c * near[1] + s * near[2]) < 0.5 and r['k'] == 'rhyme':
                errors.append('turned away: ' + label(r))
            else:
                # Somebody who drives towards its face must have it on the right.
                hx, hy = (near[1], near[2]) if c * near[1] + s * near[2] < 0 else (-near[1], -near[2])
                side = -hy * (r['x'] - near[3]) + hx * (r['y'] - near[4])
                if side < 0 and '_country_' not in str(r.get('id', '')) and not lot_board(m, r):
                    errors.append('on the left of the road: %s at %.0f %.0f' % (label(r), r['x'], r['y']))
        g = m.w.height(r['x'], r['y'])
        if 'b' not in r and r['k'] != 'find' and not -0.6 < r['z'] - g < 9:
            errors.append('%.1f m above the ground: %s' % (r['z'] - g, label(r)))
        if m.grave(r['x'], r['y']) and r.get('a', (r.get('states') or [{}])[0].get('a')) not in PLAIN and r['k'] != 'mark':
            errors.append('at a place of grief: ' + label(r))
    # Rhymes in driving order.
    for q in m.rhyme_rows:
        row = [r for r in m.rows if r['a'].startswith('rhyme_boards:%s#' % q['id'])] or [r for r in m.changing if r['id'].startswith(q['id'] + '_')]
        for a, b in zip(row, row[1:]):
            c, s = turned(a['yaw'])
            d = math.hypot(b['x'] - a['x'], b['y'] - a['y'])
            if not 17 < d < 38 or (b['x'] - a['x']) * -c + (b['y'] - a['y']) * -s < 0.4 * d:
                errors.append('rhyme %s: board out of order, %.0f m' % (q['id'], d))
    # Twins.
    seen = collections.defaultdict(list)
    for r in out:
        if r['k'] in MANY or not r.get('a') or r.get('g') == 'neon':
            continue
        for x, y in seen[r['a']]:
            if math.hypot(r['x'] - x, r['y'] - y) < 85:
                errors.append('twice within sight: %s at %.0f %.0f' % (r['a'], r['x'], r['y']))
        seen[r['a']].append((r['x'], r['y']))
    # Something to read in every view.
    views = collections.defaultdict(lambda: [0, 0, []])
    for e, x, y, z, hx, hy in street_points(m, 14.0):
        if m.grave(x, y):
            continue
        v = views[e['town']]
        v[0] += 1
        n = len(reading(m, x, y, z, hx, hy))
        v[2].append(n)
        if not n:
            v[1] += 1
    longest, km = [], 0.0
    for e in m.w.edges:
        if e['town'] or e['name'] in SOLEMN_ROADS:
            continue
        pts, gap = e['pts'], 0.0
        for a, b in zip(pts, pts[1:]):
            n = math.dist(a[:2], b[:2])
            km += n / 1000
            gap = 0.0 if beside(m, a[0], a[1]) else gap + n
            longest.append((gap, e['name']))
    m.views = {t: dict(views=v[0], empty=v[1], median=sorted(v[2])[len(v[2]) // 2]) for t, v in views.items()}
    for t, v in m.views.items():
        if v['empty'] > max(1, 0.01 * v['views']):
            errors.append('%s: %d of %d views have nothing to read' % (t, v['empty'], v['views']))
    worst = {}
    for g, n in longest:
        worst[n] = max(worst.get(n, 0), g)
    m.gaps = sorted(worst.items(), key=lambda q: -q[1])
    for n, g in m.gaps:
        if g > 400:
            errors.append('%s: %.0f m with nothing' % (n, g))

    table = collections.defaultdict(collections.Counter)
    for r in rows:
        b = m.w.buildings.get(r.get('b'))
        where = (b.lot['district'] if b is not None and b.lot['town'] == 'dallas' else r['t']) or 'country'
        table[where]['inside' if r['l'] == 'inside' else 'outside'] += 1
        table[where]['changing'] += 'states' in r
    named = collections.Counter((b.lot['district'] if b.lot['town'] == 'dallas' else b.lot['town'] or 'country') for b in m.w.data['buildings'] if b.spec.get('brand_sign'))
    print('%-14s %8s %8s %8s %8s' % ('', 'outside', 'inside', 'changing', 'names'))
    for t in sorted(table, key=lambda t: -sum(table[t].values())):
        print('%-14s %8d %8d %8d %8d' % (t, table[t]['outside'], table[t]['inside'], table[t]['changing'], named[t]))
    print('by kind:', ', '.join('%s %d' % q for q in m.count.most_common()))
    print('%d different pictures of %d are used; %d changing signs with %d states; %d boxes, %d models' % (len(data['art']), len(m.art.all), len(m.changing), sum(len(r['states']) for r in m.changing), len(m.boxes), len(m.models)))
    print('views in towns:', '  '.join('%s %d of %d empty, median %d' % (t, v['empty'], v['views'], v['median']) for t, v in sorted(m.views.items())))
    print('longest road without anything:', ', '.join('%s %.0f m' % q for q in m.gaps[:4]), '(%.0f km of road)' % km)
    if m.undrawn:
        print('%d pictures are not drawn yet (run assets-src/brands first), for example %s' % (len(m.undrawn), sorted(m.undrawn)[:4]))
    for n in m.notes[:40]:
        print('note:', n)
    kinds = collections.Counter(e.split(':')[0].split(' at ')[0][:40] for e in errors)
    for e in errors[:int(os.environ.get('BC_SHOW', 25))]:
        print('ERROR', e)
    print(len(errors), 'errors', dict(kinds.most_common(12)) if errors else '')
    return errors


def lot_board(m, r):
    """Boards on the lots kept for them face the road square on, from either side."""
    return any(p['n'] == 'billboard' and math.hypot(p['x'] - r['x'], p['y'] - r['y']) < 1 for p in m.w.props)


def label(r):
    return '%s %s' % (r['k'], r.get('a') or r.get('id'))


def beside(m, x, y):
    i, j = int(x // 40), int(y // 40)
    return any(math.hypot(r['x'] - x, r['y'] - y) < 32 for a in (-1, 0, 1) for c in (-1, 0, 1) for r in m.outdoor.get((i + a, j + c), ()) if r['w'] >= 0.35)


def nearest_road(m, x, y):
    best = None
    i, j = int(x // 40), int(y // 40)
    for a in (-1, 0, 1):
        for c in (-1, 0, 1):
            for p, q, _, e in m.w.seg.get((i + a, j + c), ()):
                dx, dy = q[0] - p[0], q[1] - p[1]
                n = math.hypot(dx, dy) or 1
                t = max(0.0, min(1.0, ((x - p[0]) * dx + (y - p[1]) * dy) / (n * n)))
                px, py = p[0] + dx * t, p[1] + dy * t
                d = math.hypot(x - px, y - py) - e['half']
                if best is None or d < best[0]:
                    best = (d, dx / n, dy / n, px, py)
    return best


# ---------------------------------------------------------------- pictures
COLOUR = dict(billboard=(200, 40, 30), rhyme=(230, 140, 20), field_sign=(220, 180, 30), place_name=(40, 80, 170), barn=(150, 60, 30), roof=(150, 60, 30), ghost=(150, 100, 80), neon=(220, 30, 160), film=(30, 130, 110), election=(60, 60, 150), mark=(20, 20, 20), stone=(110, 110, 110), running=(120, 20, 140), react=(120, 20, 140))


def pictures(m):
    from PIL import Image, ImageDraw
    out = os.path.join(ROOT, 'docs', 'unreal', 'shots', 'art')
    s = 0.46
    size = int(4400 * s)
    at = lambda x, y: ((y + 2200) * s, (2200 - x) * s)
    im = Image.new('RGB', (size, size), (226, 219, 198))
    d = ImageDraw.Draw(im)
    for r in m.w.net['rivers']:
        d.line([at(p[0] / 100, p[1] / 100) for p in r['pts']], fill=(150, 180, 190), width=5)
    for l in m.w.struct['lakes']:
        d.polygon([at(p[0] / 100, p[1] / 100) for p in l['pts']], fill=(150, 180, 190))
    for r in m.w.net['rail']:
        d.line([at(p[0] / 100, p[1] / 100) for p in r['pts']], fill=(120, 110, 100), width=1)
    for e in m.w.edges:
        d.line([at(*p[:2]) for p in e['pts']], fill=(255, 252, 240), width=5 if e['kind'] == 'highway' else 3)
    for b in m.w.data['buildings']:
        d.polygon([at(*p) for p in b.q], fill=(188, 180, 160))
    for r in m.rows + m.changing:
        if r['l'] == 'inside' or r['k'] in ('goods', 'tank'):
            continue
        x, y = at(r['x'], r['y'])
        big = 5 if r['k'] in ('billboard', 'neon') else 3 if r['k'] in ('rhyme', 'field_sign', 'place_name', 'barn', 'roof', 'running') else 1.6
        d.ellipse((x - big, y - big, x + big, y + big), fill=COLOUR.get(r['k'], (70, 120, 60)))
    for x, y, r in m.solemn:
        px, py = at(x, y)
        d.ellipse((px - r * s, py - r * s, px + r * s, py + r * s), outline=(60, 60, 60), width=2)
    x, y = 16, 16
    from PIL import ImageFont
    font = ImageFont.load_default(18)
    for k, c in COLOUR.items():
        n = m.count.get(k, 0)
        if n:
            d.rectangle((x, y, x + 16, y + 16), fill=c)
            d.text((x + 24, y - 2), '%s %d' % (k.replace('_', ' '), n), fill=(30, 30, 30), font=font)
            y += 23
    im.save(os.path.join(out, 'brand_map.jpg'), quality=86)
    streets(m, os.path.join(out, 'brand_streets.jpg'))


class Pages:
    def __init__(self, m):
        self.m, self.open, self.made = m, {}, {}

    def cut(self, name, w, h, rect=None):
        from PIL import Image
        q = self.m.art[name]
        if q['page'] not in self.open:
            Image.MAX_IMAGE_PIXELS = None
            self.open[q['page']] = Image.open(os.path.join(ART, *self.m.art.pages[q['page']]['file'].split('/'))).convert('RGBA')
        im = self.open[q['page']]
        u0, v0, u1, v1 = rect or q['rect']
        return im.crop((round(u0 * im.width), round(v0 * im.height), max(round(u1 * im.width), round(u0 * im.width) + 1), max(round(v1 * im.height), round(v0 * im.height) + 1))).resize((max(1, int(w)), max(1, int(h))), Image.LANCZOS)


def elevation(m, pages, x, y, yaw, wide, tall, date='1932-06', s=26, back=30.0):
    """What somebody sees who looks square at a row of houses: every wall in its colour, every sign with its own picture. Reading runs as in the game."""
    from PIL import Image, ImageDraw
    c, q = turned(yaw)
    base = m.w.height(x, y)
    im = Image.new('RGB', (int(wide * s), int(tall * s)), (176, 196, 206))
    d = ImageDraw.Draw(im)
    # Right of the viewer, who looks along -yaw, is (s, -c).
    right = lambda px, py: (px - x) * q - (py - y) * c
    deep = lambda px, py: (px - x) * c + (py - y) * q
    X = lambda v: (v + wide / 2) * s
    Z = lambda z: (tall - 1.5 - (z - base)) * s
    d.rectangle((0, Z(base), im.width, im.height), fill=(150, 142, 126))
    todo = []
    for b in m.w.data['buildings']:
        v = [right(*p) for p in b.q]
        e = [deep(*p) for p in b.q]
        if max(e) < -back or min(e) > 1.5 or max(v) < -wide / 2 or min(v) > wide / 2:
            continue
        todo.append((max(e), 0, b))
    for r in m.rows + m.changing:
        v, e = right(r['x'], r['y']), deep(r['x'], r['y'])
        if -back < e < 9 and abs(v) < wide / 2 + 4 and r['l'] != 'inside' and math.cos(math.radians(r['yaw'] - yaw)) > 0.5:
            todo.append((e + 0.3, 1, r))
    wall = dict(brick_red=(142, 78, 62), brick_brown=(112, 78, 60), brick_buff=(186, 160, 118), brick_white=(206, 200, 186))
    for _, kind, o in sorted(todo, key=lambda t: (t[0], t[1])):
        if kind == 0:
            v = [right(*p) for p in o.q]
            col = wall.get(o.spec.get('brick'), (142, 78, 62)) if o.spec.get('wall') == 'brick' else dict(stone=(180, 172, 156), stucco=(204, 192, 164), clap=(206, 200, 184), corr=(140, 138, 132), shack=(128, 112, 92)).get(o.spec.get('wall'), (150, 140, 120))
            top = o.roof + (1.2 if o.spec.get('roof', 'flat') == 'flat' else 0)
            d.rectangle((X(min(v)), Z(top), X(max(v)), Z(o.z)), fill=col, outline=(60, 50, 44))
            side = min('fblr', key=lambda k: abs((o.yaw + {'f': 0, 'r': 90, 'b': 180, 'l': 270}[k] - yaw + 540) % 360 - 180))
            for w in o.plan.windows:
                if w['side'] == side:
                    px = right(*o.world(w['x'], w['y']))
                    z = o.z + o.plinth + w['z']
                    d.rectangle((X(px - w['w'] / 2), Z(z + w['h']), X(px + w['w'] / 2), Z(z)), fill=(52, 58, 64), outline=(220, 212, 190))
            for w in o.plan.doors:
                if w.get('side') == side and 'out' in (w['a'], w['b']):
                    px = right(*o.world(w['x'], w['y']))
                    z = o.z + o.plinth
                    d.rectangle((X(px - w['w'] / 2), Z(z + w['h']), X(px + w['w'] / 2), Z(z)), fill=(78, 48, 34))
            if side == 'f':
                for r in m.w.rows(o):
                    if r.get('data') and str(r.get('mat', '')).startswith('atlas:') and r.get('sign'):
                        px = right(*o.world(r['x'], r['y']))
                        z = o.z + o.plinth + r['z']
                        name = r['mat'].split(':')[1].split('_')[0] + ':' + r['sign']
                        paste(im, pages.cut(name, r['s'][1] * s, r['s'][2] * s), X(px), Z(z))
                    elif r['m'].startswith('kit:blade_') or r['m'].startswith('kit:awning'):
                        px = right(*o.world(r['x'], r['y']))
                        z = o.z + o.plinth + r['z']
                        if 'blade' in r['m']:
                            d.rectangle((X(px - 0.12), Z(z + 2.4), X(px + 0.12), Z(z - 1.6)), fill=(170, 40, 50))
                        else:
                            d.polygon([(X(px - 1.25), Z(z)), (X(px + 1.25), Z(z)), (X(px + 1.25), Z(z - 1.1)), (X(px - 1.25), Z(z - 1.1))], fill=(90, 108, 84))
        else:
            a, w, h = o.get('a'), o['w'], o['h']
            if 'states' in o:
                now = [q_ for q_ in o['states'] if q_['when'].get('from', '') <= date and not q_['when'].get('deed') and not q_['when'].get('after') and date < q_['when'].get('before', '9')]
                if not now or not now[-1].get('a'):
                    continue
                a, w, h = now[-1]['a'], now[-1]['w'], now[-1]['h']
            k = abs(math.cos(math.radians(o['yaw'] - yaw)))
            px = right(o['x'], o['y'])
            paste(im, pages.cut(a, w * s * k, h * s, o.get('cut')), X(px), Z(o['z']))
    return im


def paste(im, sign, x, y):
    im.paste(sign, (int(x - sign.width / 2), int(y - sign.height / 2)), sign)


def streets(m, path):
    from PIL import Image
    pages = Pages(m)

    def front(place_or_id, wide, tall=11.0, **more):
        b = m.w.buildings[place_or_id]
        x, y = b.world(b.plan.d / 2, 0)
        return elevation(m, pages, x, y, b.yaw, wide, tall, **more)
    row = []
    otts = next(b for b in m.w.data['buildings'] if b.spec.get('brand') == 'ott_east')
    row.append(front(otts.id, 76))
    cafe = max((b for b in m.w.data['buildings'] if b.lot['district'] == 'deep_ellum' and b.spec.get('brand_sign')), key=lambda b: sum(math.hypot(r['x'] - b.x, r['y'] - b.y) < 30 for r in m.rows if r['l'] == 'street'))
    row.append(front(cafe.id, 76))
    row.append(front(next(b.id for b in m.w.data['buildings'] if b.lot['town'] == 'grapevine' and b.spec.get('brand_sign')), 76, 8.0))
    row.append(front(next(b.id for b in m.w.data['buildings'] if b.lot['town'] == 'joplin' and b.spec.get('neon_word')), 76))
    row.append(front(next(b.id for b in m.w.data['buildings'] if b.lot['town'] == 'boise_city' and b.spec.get('brand_sign')), 76, 8.0))
    ghost = [r for r in m.rows if r['k'] == 'ghost'][:3] + [r for r in m.rows if r['k'] == 'barn'][:3]
    strip = [elevation(m, pages, r['x'], r['y'], r['yaw'], 12.4, 12.0, back=4.0) for r in ghost]
    wide = row[0].width
    line = Image.new('RGB', (wide, strip[0].height), (40, 36, 32))
    for i, q in enumerate(strip):
        line.paste(q, (int(i * wide / len(strip)), 0))
    row.append(line)
    # The wall with most paper on it, close to.
    walls = collections.Counter((r.get('b'), round(r['yaw'])) for r in m.rows + m.changing if r['l'] == 'street' and r['k'] in ('film', 'election', 'bill', 'enamel', 'ghost') and r.get('b'))
    line = Image.new('RGB', (wide, 416), (40, 36, 32))
    for i, ((bid, yaw), _) in enumerate(walls.most_common(3)):
        r = next(r for r in m.rows + m.changing if r.get('b') == bid and round(r['yaw']) == yaw and r['k'] in ('film', 'election', 'bill'))
        line.paste(elevation(m, pages, r['x'], r['y'], r['yaw'], 7.6, 4.8, s=86, back=4.0), (i * (wide // 3 + 4), 0))
    row.append(line)
    im = Image.new('RGB', (wide, sum(r.height + 8 for r in row)), (40, 36, 32))
    y = 0
    for r in row:
        im.paste(r, (0, y))
        y += r.height + 8
    im.save(path, quality=86)
