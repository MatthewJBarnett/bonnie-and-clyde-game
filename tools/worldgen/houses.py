"""Where the houses will stand and where people walk in, so that the ground knows it: no grass under floors, bare earth along walls, a trodden path to every door.
The plan of the buildings is the same pure Python that the editor uses (Content/Python/bc/world_buildings_*.py); it is asked with the lots of this run."""
import json, os, shutil, sys, tempfile
import numpy as np
import geo, export

def ask(net, L, log):
    """[(x, z, yaw as in lots, width, depth)], [path from the door to the street: points x, z]. Data metres."""
    export.names(net); tmp = tempfile.mkdtemp(prefix='bcworld'); os.makedirs(os.path.join(tmp, 'World')); dump = lambda n, d: json.dump(d, open(os.path.join(tmp, 'World', n), 'w'))
    dump('lots.json', dict(lots=export.lot_rows(L))); dump('network.json', dict(edges=[dict(id=e['id'], name=e['name'], kind=e['kind'], town=e.get('town'), half=e['half'] * 100, walk=e['walk'] * 100, pts=[export.P(p) for p in e['pts']]) for e in net.edges]))
    for n in ('locations.json', 'world.json'): shutil.copy(os.path.join(geo.DATA, n), tmp)
    here = os.path.join(geo.ROOT, 'unreal', 'BonnieClyde', 'Content', 'Python', 'bc'); sys.path.insert(0, here)
    try:
        import world_buildings_lots as lots_, world_buildings_compile as compile_
        old, lots_.DATA = lots_.DATA, tmp
        try: data = compile_.world()
        finally: lots_.DATA = old
    finally: sys.path.remove(here); shutil.rmtree(tmp, ignore_errors=True)
    walls, feet = [], []
    for b in data['buildings']:
        porch = b.spec.get('porch') or 0; dx, dy = compile_.rot(porch / 2, 0, b.yaw); walls.append((b.y + dy, -(b.x + dx), b.yaw, b.w, b.d + porch))
        if '.' in b.id: continue
        for d in b.plan.doors:
            if not d.get('main'): continue
            l = b.lot; n = {'f': (1, 0), 'b': (-1, 0), 'l': (0, -1), 'r': (0, 1)}[d['side']]; out = porch if d['side'] == 'f' else 0; p = b.world(d['x'] + n[0] * (out + .2), d['y'] + n[1] * (out + .2)); u, v = compile_.rot(p[0] - l['x'], p[1] - l['y'], -l['yaw']); far = l['d'] / 2 + (1. if l['town'] else 6.)
            if far - u < 1.2: continue
            # Straight away from the door for a step, then to the street with a slight bend: people cut corners.
            q = [(u, v), (u + min(1.5, (far - u) * .3), v * .97), (far, v * .8)]; w = [compile_.rot(a, c, l['yaw']) for a, c in q]; feet.append(np.array([(l['y'] + y, -(l['x'] + x)) for x, y in w]))
    log('%d houses, %d paths to doors' % (len(walls), len(feet))); return walls, feet
