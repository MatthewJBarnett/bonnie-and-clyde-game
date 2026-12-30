"""The words of the brand bible that had no picture yet: small place names, every step of the running jokes, the finds in drain, roofs and cellars.

    python3 tools/worldgen/brands_art.py            about 5 minutes; writes SourceArt/brands/extras/*.jpg|png and extras.json
    python3 tools/worldgen/brands_art.py --look     also docs/unreal/shots/art/brand_extras.jpg

Lettering, inks and wear are those of assets-src/brands (signs.py): our own strokes, no fonts. Words come from Content/Data/brands.json: run the export first."""
import json
import os
import re
import sys
import zlib

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))
sys.path.insert(0, os.path.join(ROOT, 'assets-src', 'brands'))
import numpy as np  # noqa: E402
from PIL import Image  # noqa: E402

import logos as L  # noqa: E402
import logos_draw as D  # noqa: E402
import logos_type as T  # noqa: E402

OUT = os.path.join(ROOT, 'unreal/BonnieClyde/SourceArt/brands/extras')
PAGE = 4096
# family: cell, alpha
FAMILY = dict(notice=(1024, 512, False), bill=(512, 720, False), plate=(1024, 192, False), scrawl=(1024, 512, True), paint=(1024, 192, True))
# Ground, letters, accent by surface; one is taken by the id.
INKS = dict(
    board=[('#e9dfc6', '#8a2a1e', '#26343c'), ('#23382e', '#e8cf8e', '#b8432a'), ('#7a1f1a', '#f0e0b8', '#d9a944'), ('#1f2d44', '#efe3c4', '#c8502f')], banner=[('#e8dfc8', '#7a1f1c', '#1c2c4a'), ('#e6dcc4', '#1c2c4a', '#c8371f')], enamel=[('#f2ecdc', '#1c2c4a', '#7a1f1c'), ('#1d3b32', '#f2ecdc', '#e0b95e')],
    stone=[('#a7a294', '#4a4740', '#6a665c')], billboard=[('#2c6e6b', '#f7f2e6', '#e5c94b')], boards=[('#7a1f1c', '#f7f2e6', '#f0e4c3')], church_board=[('#1b1a18', '#efe9da', '#8a857a')], window_card=[('#f4eddb', '#1d1a18', '#c8371f'), ('#1d1a18', '#f4eddb', '#e5c94b'), ('#ece2c6', '#1c2c4a', '#c8371f')],
    card=[('#f0e6cc', '#241d17', '#7a1f1c')], handbill=[('#eadfc3', '#26241f', '#7a1f1c'), ('#e6d6a8', '#26241f', '#1c2c4a')], poster=[('#d9a944', '#1d1a18', '#7a1f1c'), ('#e9dfc6', '#7a1f1c', '#1c2c4a')], paper=[('#e4dcc6', '#1e1b18', '#1e1b18')], tin=[('#c99a2e', '#1d1a18', '#7a1f1c')], label=[('#e6dcc4', '#24508f', '#7a1f1c')], mailbox=[('#8d9190', '#1d1a18', '#1d1a18')])
LETTERS = dict(board=('gothic', 'egyptian', 'condensed'), banner=('condensed', 'gothic'), enamel=('gothic',), stone=('roman',), billboard=('gothic',), boards=('gothic',), church_board=('gothic',), window_card=('showcard', 'gothic', 'hand'), card=('typewriter', 'hand'), handbill=('egyptian', 'gothic', 'hand'), poster=('condensed', 'gothic', 'egyptian'), paper=('typewriter', 'roman'), tin=('gothic',), label=('gothic',), mailbox=('hand',))
# Family and size in metres by surface.
SIZE = dict(board=('notice', 1.7, .85), banner=('plate', 5.0, .94), enamel=('notice', .8, .4), stone=('notice', 1.0, .5), billboard=('notice', 6.1, 3.05), boards=('plate', 1.6, .3), church_board=('notice', 1.6, .8), window_card=('notice', .56, .28), card=('notice', .36, .18), handbill=('bill', .22, .31), poster=('bill', .5, .7), paper=('notice', .3, .15), tin=('notice', .5, .25), label=('notice', .3, .15), mailbox=('notice', .5, .25), marks=('scrawl', 1.2, .6), ghost=('scrawl', 4.4, 2.2))
SAY = {  # What is painted where the bible describes more than it quotes. None: nothing hangs there.
    ('ott', 5): ["OTTS'"], ('last_first', 2): ['I WILL MEET HIM AT NOON HALF WAY.'], ('last_first', 3): ['UNDER NEW MANAGEMENT.'], ('almost_beer', 4): ['AT LAST', 'WHAT KEPT YOU'], ('second_largest', 1): ['ACCEPT NO SUBSTITUTES.'], ('second_largest', 4): ['THE LARGEST.'], ('mabry', 1): ['ROAD 0. PUMP 0. SCHOOL 0. HANDSHAKES 412.'],
    ('mabry', 3): ['A HANDLE CAME.'], ('mabry', 5): ['PUT IN BY US. C. AND THEM, SINGLETON ROW. DRINK.'], ('hole', 4): ['PURVIS CLODFELTER, WHO NEVER LOOKED BACK.'], ('senator_cat', 3): ['VOTE FOR SENATOR'], ('bonny_blade', 1): None, ('bonny_blade', 4): None, ('ready_when', 3): None, ('hope_field', 1): ['BY WHOM'],
    ('hope_field', 3): ['YES IT IS REAL. YOU MAY TOUCH ONE.'], ('chain', 4): ['ONE DIME, UNCLAIMED.'], ('lem_clem', 4): ["AUNT RHODA'S. ONE PRICE. NO TALKING."], ('gassaway_speech', 4): ['AND FINALLY,'], ('topsoils_season', 4): ['RAINED OFF.'], ('react_fire', 0): None}
# Steps that a drawn billboard, poster or shop sign shows already.
DRAWN = {'prosperity': 'billboard', 'radium': 'billboard'}


def seed(text):
    return zlib.crc32(text.encode())


def rows_of(text, wide, tall, letter=.62):
    """Words broken into the rows that let the letters be largest."""
    words, best = text.split(), None
    for n in range(1, min(8, len(words)) + 1):
        lines, target = [], sum(len(w) + 1 for w in words) / n
        line = ''
        for w in words:
            if line and len(line) + len(w) / 2 > target and len(lines) < n - 1:
                lines.append(line)
                line = w
            else:
                line = (line + ' ' + w).strip()
        lines.append(line)
        size = min(tall / (len(lines) * 1.32), wide / (max(len(q) for q in lines) * letter))
        if best is None or size > best[0]:
            best = (size, lines)
    return best


def spoken(text):
    """What a painter paints: no stage directions."""
    text = re.sub(r'\([^)]*\)?', ' ', text)
    text = re.sub(r'^\s*(Chalk|Pencil[^:]*|Statue base):', '', text)
    return re.sub(r'\s+', ' ', text).strip(' .,') + ('.' if text.strip().endswith('.') else '')


def fill(b, text, style, x, y, w, h, ink=1, **kw):
    size, lines = rows_of(text, w, h, .5 if style in ('condensed', 'typewriter') else .62)
    size = min(size, h * .62, .99 * w / max(T.line(L.cased(q, style), style).w for q in lines))
    top = y + (h - size * (1.32 * len(lines) - .32)) / 2
    for i, line in enumerate(lines):
        b.line(L.cased(line, style), style, x, top + i * size * 1.32, w, size, ink=ink, stretch=len(lines) == 1, **kw)


def opaque(key, text, surface, w, h, small=''):
    k = seed(key)
    # The same painter every time: a sign that changes its words keeps its colours.
    same = seed(key.partition('#')[0] + key.rpartition('.')[2])
    ink = INKS[surface][same % len(INKS[surface])]
    style = LETTERS[surface][(same >> 5) % len(LETTERS[surface])]
    if len(text) > 70 and style in ('egyptian', 'gothic', 'showcard'):
        style = 'condensed' if surface not in ('window_card', 'handbill') else 'hand'
    b = D.Board(w, h, 3, 0)
    b.pale = D.lum(D.hexc(ink[0])) > D.lum(D.hexc(ink[1]))
    m = min(w, h)
    if surface in ('board', 'enamel', 'billboard', 'banner', 'tin', 'poster'):
        r = m * .05
        b.stroke(L.rr(r, r, w - 2 * r, h - 2 * r, m * .05 if surface == 'enamel' else 0), m * .014, 2, True)
    if surface == 'church_board':
        b.stroke(L.rr(14, 14, w - 28, h - 28), 10, 2, True)
    pad = m * (.13 if h > 200 else .15)
    fill(b, text, style, pad, pad, w - 2 * pad, h - 2 * pad)
    if surface == 'poster':
        b.stroke([[pad, h - pad * .8], [w - pad, h - pad * .8]], m * .012, 2)
    a = np.asarray(b.color(D.inks(ink)))[..., :3]
    wear = dict(card=.15, window_card=.2, paper=.2, handbill=.45, poster=.55, church_board=.3, enamel=.5).get(surface, .45)
    if surface in ('enamel', 'tin', 'mailbox'):
        out = D.chips(a, np.full((h, w), 255, 'uint8'), k % 9973, .55)[0]
    else:
        out = D.fade(a, k % 9973, wear, '#8a7a66')[0]
    return Image.fromarray(np.clip(out, 0, 255).astype('uint8'))


def scrawl(key, text, how, w, h):
    k = seed(key)
    style = dict(chalk='chalk', paint='hand', ghost='gothic').get(how, 'hand')
    colour = dict(chalk='#ece6d8', charcoal='#1c1a18', pencil='#34322f', carved='#2a1e14', scratched='#cfc9ba', nails='#3a3632', soap='#eef0ea', dust='#efe6d2', ghost='#ece2ca', paint=('#7a1f1c', '#efe6d0', '#1f2d44')[k % 3]).get(how, '#ece6d8')
    b = D.Board(w, h, 3, 9)
    arrow = 'TO THE RIVER' in text or 'FROM THE RIVER' in text
    m = h * .07
    fill(b, text, style, m, m, w - 2 * m, (h - 2 * m) * (.7 if arrow else 1))
    if arrow:
        s = 1 if text.startswith('TO') else -1
        y, c = h * .86, w / 2
        b.stroke([[c - s * w * .3, y], [c + s * w * .3, y - 6]], h * .035, 1)
        for d in (-1, 1):
            b.stroke([[c + s * w * .3, y - 6], [c + s * w * .22, y - 6 + d * h * .08]], h * .035, 1)
    a = np.asarray(b.color([D.hexc(colour)] * 5))
    al = D.ghost(a[..., 3], k % 9973, dict(chalk=.45, pencil=.3, paint=.35, ghost=.72).get(how, .35))
    return Image.fromarray(np.dstack([a[..., :3], np.clip(al, 0, 255)]).astype('uint8'))


def place(key, r, w, h):
    """The small names of the map: enamel for streets, white boards at creeks, burnt planks over ranch gates, brush letters on boats and engines."""
    kind, k, text = r['kind'], seed(key), r['name'].upper()
    if kind in ('boat', 'train'):
        pal = [D.hexc(c) for c in (('#f0e6cc', '#f0e6cc', '#b8923f', '#1c1a18', '#8a7a5a') if kind == 'boat' else ('#d6ac54', '#d6ac54', '#ece6d6', '#1c1610', '#a9803a'))]
        b = D.Board(w, h, 3, 9)
        b.line(L.cased(r['name'], 'script') if kind == 'boat' and len(text) < 14 else text, 'script' if kind == 'boat' and len(text) < 14 else 'roman' if kind == 'train' else 'hand', 30, 38, w - 60, 112, ink=1, shade=3, off=6)
        a = np.asarray(b.color(pal))
        return Image.fromarray(np.dstack([a[..., :3], np.clip(D.ghost(a[..., 3], k % 9973, .3), 0, 255)]).astype('uint8'))
    look = dict(street=('#1c2c4a', '#f2ecdc', '#f2ecdc', 'gothic'), alley=('#1c2c4a', '#f2ecdc', '#f2ecdc', 'gothic'), lodge=('#1d1a18', '#c9a24a', '#8a6a2c', 'roman'), ranch=('#4a3524', '#e6d6ae', '#2a1e14', 'rope'), farm=('#d8cfb8', '#3a2018', '#4a3b2c', 'hand')).get(kind, ('#efe8d6', '#1d1a18', '#1d1a18', 'gothic'))
    b = D.Board(w, h, 3, 0)
    b.pale = D.lum(D.hexc(look[0])) > 120
    if kind in ('street', 'alley', 'lodge'):
        b.stroke(L.rr(10, 10, w - 20, h - 20, 16), 6, 2, True)
    b.line(L.cased(text, look[3]), look[3], 46, 44, w - 92, 104, ink=1)
    a = np.asarray(b.color(D.inks(look[:3])))[..., :3]
    out = D.chips(a, np.full((h, w), 255, 'uint8'), k % 9973, .5, holes=k % 3 if kind not in ('lodge',) else 0)[0] if kind in ('street', 'alley') else D.fade(a, k % 9973, .55, '#77695a')[0]
    return Image.fromarray(np.clip(out, 0, 255).astype('uint8'))


PLACE_SIZE = dict(street=(.8, .15), alley=(.7, .13), lodge=(1.1, .21), ranch=(3.2, .6), farm=(1.8, .34), boat=(.95, .18), train=(3.2, .6))


def jobs():
    """[(id, family, metres, function, fields)] in a fixed order."""
    with open(os.path.join(ROOT, 'unreal/BonnieClyde/Content/Data/brands.json'), encoding='utf-8') as f:
        records = json.load(f)
    out = []
    for r in records:
        rid = r['id']
        if r['record'] == 'place_name':
            fam = 'paint' if r['kind'] in ('boat', 'train') else 'plate'
            out.append((rid, fam, PLACE_SIZE.get(r['kind'], (1.3, .245)), lambda w, h, r=r: place(r['id'], r, w, h), dict(kind=r['kind'], at=r.get('at', []))))
        elif r['record'] == 'mark' and rid.startswith('mark:find_'):
            size = {'paint': (1.5, .75), 'chalk': (1.1, .55), 'charcoal': (1.1, .55), 'carved': (.6, .3), 'scratched': (.5, .25)}.get(r['how'], (.44, .22))
            out.append((rid, 'scrawl', size, lambda w, h, r=r: scrawl(r['id'], spoken(r['text']) or r['text'], r['how'], w, h), dict(how=r['how'], at=r.get('at', []), when=r['when'])))
        elif r['record'] == 'running':
            name = rid.split(':')[1]
            for i, s in enumerate(r['steps']):
                if DRAWN.get(name) == s['surface']:
                    continue
                say = SAY.get((name, i), 0)
                if say is None:
                    continue
                parts = say or [q for q in (spoken(t) for t in s['text'].split(' / ')) if q]
                fam, mw, mh = SIZE[s['surface']]
                for j, t in enumerate(parts):
                    key = '%s#%d.%d' % (rid, i, j)
                    if fam == 'scrawl':
                        how = 'ghost' if s['surface'] == 'ghost' else 'pencil' if 'pencil' in s['text'].lower() else 'paint' if name == 'react_fire' else 'chalk'
                        fn = lambda w, h, key=key, t=t, how=how: scrawl(key, t, how, w, h)
                    else:
                        fn = lambda w, h, key=key, t=t, s=s: opaque(key, t, s['surface'], w, h)
                    out.append((key, fam, (mw, mh), fn, dict(surface=s['surface'], text=t)))
    return out


def main(argv):
    os.makedirs(OUT, exist_ok=True)
    for old in os.listdir(OUT):
        os.remove(os.path.join(OUT, old))
    todo, table, look = {}, {}, []
    for job in jobs():
        todo.setdefault(job[1], []).append(job)
    for fam, group in todo.items():
        w, h, alpha = FAMILY[fam]
        cols, per = PAGE // w, (PAGE // w) * (PAGE // h)
        for page in range((len(group) + per - 1) // per):
            part = group[page * per:(page + 1) * per]
            tall = (len(part) + cols - 1) // cols * h
            tall = min(PAGE, 2 ** int(np.ceil(np.log2(tall))))
            sheet = Image.new('RGBA' if alpha else 'RGB', (PAGE, tall), (0, 0, 0, 0) if alpha else '#7d7263')
            name = '%s_%d.%s' % (fam, page, 'png' if alpha else 'jpg')
            for n, (key, _, metres, fn, more) in enumerate(part):
                im = fn(w, h)
                x, y = n % cols * w, n // cols * h
                sheet.paste(im, (x, y))
                table[key] = dict(sheet='extras/' + name, rect=[x / PAGE, y / tall, (x + w) / PAGE, (y + h) / tall], m=list(metres), alpha=alpha, **more)
                look.append(im)
            sheet.save(os.path.join(OUT, name), **(dict(compress_level=6) if alpha else dict(quality=91)))
            print(name, len(part), flush=True)
    with open(os.path.join(OUT, 'extras.json'), 'w', encoding='utf-8', newline='\n') as f:
        json.dump(table, f, indent=0, ensure_ascii=False)
    if '--look' in argv:
        D.sheet(look, 14, (200, 100), '#7d5344').save(os.path.join(ROOT, 'docs/unreal/shots/art/brand_extras.jpg'), quality=84)


if __name__ == '__main__':
    main(sys.argv[1:])
