#!/usr/bin/env python3
"""Does everybody who sits in Grapevine have something under them? Every place to sit that the game reads (Data/World/street_spots.json, the marks "seat" of Data/buildings.json) against the things
the town is built from, and against the list of models of the short import (BC_PART=town).     python3 tools/seats-check.py [--all]      --all: every town"""
import json, math, os, sys
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); GAME = os.path.join(ROOT, 'unreal', 'BonnieClyde'); BC = os.path.join(GAME, 'Content', 'Python', 'bc')
sys.dont_write_bytecode = True; sys.path.insert(0, BC)
import world_buildings_compile as compile_, world_buildings_town as town_, world_buildings_pieces as pieces
SEATS = ('bench', 'chair', 'stool', 'sofa', 'booth', 'pew', 'seat', 'swing', 'desk_school', 'bed', 'cot', 'toilet', 'log', 'picnic_table', 'judge', 'jury', 'witness', 'bunk')
LINES = lambda name: any(s in name for s in SEATS)


def main():
    read = lambda *p: json.load(open(os.path.join(GAME, 'Content', 'Data', *p), encoding='utf-8')); every = '--all' in sys.argv; here = lambda t: every or t == 'grapevine'
    data = compile_.world(); street, _ = town_.dress(data); art = pieces.Catalog(os.environ.get('BC_SOURCEART') or pieces.ART); bad, n = [], 0
    outside = [(p['n'], p['x'], p['y'], p['z']) for p in data['props'] + street if LINES(p['n'])]
    for town, kind, x, y, z, *_ in read('World', 'street_spots.json')['spots']:
        if kind != 'sit' or not here(town): continue
        n += 1; near = min(outside, key=lambda p: math.hypot(p[1] - x / 100, p[2] - y / 100)); d = math.hypot(near[1] - x / 100, near[2] - y / 100)
        if d > .75 or abs(near[3] - z / 100) > .4: bad.append('street, %s: somebody sits at (%.1f, %.1f) and nothing is there; the nearest is %s, %.1f m away, %.2f m lower' % (town, x / 100, y / 100, near[0], d, z / 100 - near[3]))
    plans = {b.id: b for b in data['buildings']}; used = {p[0] for p in outside}
    for b in read('buildings.json'):
        if not here(b.get('town')) or not b.get('marks'): continue
        p = plans.get(b['id'])
        if not p: bad.append('%s is in buildings.json and not in the plan' % b['id']); continue
        things = [(i['n'], i['x'], i['y'], i['z']) for r in p.plan.rooms for i in r.items if LINES(i['n'])]; used |= {t[0] for t in things}
        for m in b['marks']:
            if m['t'] != 'seat': continue
            n += 1; x, y, z = m['x'] / 100, m['y'] / 100, m['z'] / 100; own = [t for t in things if abs(t[3] - z) < 1.1]
            near = min(own, key=lambda t: math.hypot(t[1] - x, t[2] - y), default=None); d = math.hypot(near[1] - x, near[2] - y) if near else 99
            if d > .95: bad.append('%s, %s: seat at (%.1f, %.1f) and nothing is there; the nearest is %s, %.1f m away' % (b['id'], m['room'], x, y, near and near[0], d))
    # What is drawn for each kind of seat, and does the short import bring it?
    if os.path.isdir(os.path.join(pieces.ART if not os.environ.get('BC_SOURCEART') else os.environ['BC_SOURCEART'], 'furniture')) and not every:
        brought = set()
        for b in data['buildings']:
            if b.lot['town'] == 'grapevine': brought |= {r['m'].partition(':')[2] for r in pieces.assemble(b, art)[0]}
        rows = pieces.outdoors([p for p in data['props'] + street if LINES(p['n'])], [], art, (0, 0))[0]; brought |= {r['m'].partition(':')[2] for r in rows}
        for name in sorted(used):
            models = [q for q in (name, *pieces.ALIAS.get(name, ())) if q in art.rows]
            if not models: print('  no model, boards instead: ' + name)
            elif not set(models) & brought: bad.append('%s is drawn with %s, which the short import does not bring' % (name, models))
    print('\n'.join(bad)); print('%d places to sit, %d without anything under them' % (n, len(bad))); return bool(bad)


if __name__ == '__main__': sys.exit(main())
