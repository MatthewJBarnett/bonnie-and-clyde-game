"""Which steps of the whole map have to run again after a change? Compares what every part of the map is made of now with what it was made of at an older commit.
    python3 tools/worldgen/changed.py OLD_COMMIT [--new-art catalog_places.json,...]        (standard library, git; about two minutes; changes nothing)
OLD_COMMIT: what the finished map was built from. --new-art: lists in SourceArt/props whose models were not there then (they were boxes).
Prints the line for the build computer. Steps whose result is the same are left alone, even when a script or a file has changed (KEEP_DONE=1)."""
import collections, hashlib, io, json, os, subprocess, sys, tarfile, tempfile
ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')); GAME = 'unreal/BonnieClyde/'; ART = os.environ.get('BC_SOURCEART') or os.path.join(ROOT, GAME, 'SourceArt')
PY = GAME + 'Content/Python/bc/'; DATA = GAME + 'Content/Data/'; ROADS = GAME + 'Source/BCWorldGen/Private/BCRoadBuilder.cpp'      # the shape of the road surface is made there


def parts(root, without):
    """In a process of its own, because both versions have modules of the same names: {step: digests of its houses and street squares, or of its signs}."""
    sys.dont_write_bytecode = True; sys.path.insert(0, os.path.join(root, PY)); os.environ['BC_SOURCEART'] = ART
    import world_buildings_compile as compile_, world_buildings_pieces as pieces, world_buildings_town as town
    data = compile_.world(); cat = pieces.Catalog(ART); placements = json.load(open(os.path.join(root, DATA, 'brand_placements.json'), encoding='utf-8')); cat.replaced = placements.get('replaced', {})
    for f in without:
        for r in json.load(open(os.path.join(ART, 'props', f), encoding='utf-8')): cat.rows.pop(r['name'], None)
    def chunk(t, x, y):      # as chunk_of in bc/world_buildings.py, which needs the editor
        if t == 'dallas': return 'dallas_' + ('n' if x >= -688 else 's') + ('e' if y >= 138 else 'w')
        return t if t and t != 'country' else 'country_' + ('n' if x >= 0 else 's') + ('e' if y >= 0 else 'w')
    def plain(v): return [plain(q) for q in v] if isinstance(v, (list, tuple)) else {str(k): plain(q) for k, q in v.items()} if isinstance(v, dict) else round(v, 3) + 0. if isinstance(v, float) else v
    h = collections.defaultdict(list); put = lambda k, *v: h[k].append(json.dumps(plain(v), sort_keys=True, default=str))
    for b in data['buildings']:
        rows, doors = pieces.assemble(b, cat); put('town ' + chunk(b.lot['town'], b.lot['x'], b.lot['y']), b.id, b.x, b.y, b.z, b.yaw, b.spec.get('lamps'), b.spec.get('boarded'), b.spec.get('landmark'), rows, doors, b.lights)
    street, wires = town.dress(data); lots = {l['id']: l for l in data['lots']}; cells = collections.defaultdict(lambda: ([], []))
    for p in data['props']: l = lots[p['lot']]; cells[chunk(l['town'], l['x'], l['y']), int(p['x'] // 64), int(p['y'] // 64)][0].append(p)
    for p in street: cells[chunk(p.get('town'), p['x'], p['y']), int(p['x'] // 64), int(p['y'] // 64)][0].append(p)
    for w in wires: cells[chunk(w.get('town'), w['x'], w['y']), int(w['x'] // 64), int(w['y'] // 64)][1].append(w)
    for k in sorted(cells): put('town ' + k[0], k, pieces.outdoors(*cells[k], cat, k[1:]))
    look = {k: placements[k] for k in ('art', 'tubes') if k in placements}
    for k in ('places', 'changing', 'boxes', 'models'):
        for r in placements.get(k, ()): put('signs ' + chunk(r['t'], r['x'] / 100, r['y'] / 100), k, r, look['art'].get(r.get('a')))
    W = os.path.join(root, DATA, 'World'); J = lambda n: json.load(open(os.path.join(W, n + '.json'), encoding='utf-8')); net, st = J('network'), J('structures')
    shape = lambda rows, *keys: [[r.get(k) for k in ('pts', *keys)] for r in rows]; B = json.load(open(os.path.join(root, DATA, 'buildings.json'), encoding='utf-8')); raw = lambda *n: [hashlib.sha1(open(os.path.join(W, f), 'rb').read()).hexdigest() for f in n]
    weights = sorted(f for f in os.listdir(W) if f.startswith('weight_')); ground = raw('height.bcz')
    put('landscape', ground, raw('hole.bcz', *weights), sorted(b['cut'] for b in B if b.get('cut'))); put('horizon', ground, raw('horizon.bcz')); put('roads', hashlib.sha1(open(os.path.join(root, ROADS), 'rb').read()).hexdigest(), shape(net['edges'], 'half', 'walk', 'surface', 'kind', 'a', 'b'), st['bridges'], st.get('crossings')); put('rail', shape(net['rail']), st, ground); put('bridges', st, ground)
    put('tunnels', st); put('fences', shape(net['fences'], 'kind'), ground); put('water', shape(net['rivers'], 'half', 'depth', 'speed', 'color', 'dry'), st['lakes']); put('managers', raw('scatter.json', 'trees.bin'))
    return {k: sorted(hashlib.sha1(q.encode()).hexdigest()[:12] for q in v) for k, v in h.items()}


def main(a):
    old = a[0]; without = (a[a.index('--new-art') + 1].split(',') if '--new-art' in a else [])
    with tempfile.TemporaryDirectory() as t:
        blob = subprocess.run(['git', '-C', ROOT, 'archive', old, PY, DATA, ROADS], check=True, stdout=subprocess.PIPE).stdout
        with tarfile.open(fileobj=io.BytesIO(blob)) as f: f.extractall(t, filter='data')
        run = lambda root, w: json.loads(subprocess.run([sys.executable, os.path.abspath(__file__), '--parts', root, ','.join(w)], check=True, stdout=subprocess.PIPE).stdout.splitlines()[-1])
        was, now = run(t, without), run(ROOT, [])
    count = {k: sum((collections.Counter(v) - collections.Counter(was.get(k, ()))).values()) + sum((collections.Counter(was.get(k, ())) - collections.Counter(v)).values()) for k, v in now.items()}
    again = sorted((k for k in now if count[k]), key=lambda k: -count[k]); land = [k for k in again if not k.startswith(('town ', 'signs '))]
    print('The same as before (%d): %s\n\nAgain (%d), with the number of houses, street squares or signs that are new or gone:' % (len(now) - len(again), ', '.join(sorted(k for k in now if not count[k])), len(again)))
    for k in again: print('  %-22s %5d of %d' % (k, count[k], len(now[k])))
    # The sky is one actor and takes seconds; its script is not compared.
    print('\nKEEP_DONE=1 ONLY="%s" Scripts/world.sh all' % ','.join(land + [k for k in again if k not in land] + ['populate environment']))

if __name__ == '__main__':
    if '--parts' in sys.argv: i = sys.argv.index('--parts'); print(json.dumps(parts(sys.argv[i + 1], [q for q in sys.argv[i + 2].split(',') if q])))
    else: main(sys.argv[1:])
