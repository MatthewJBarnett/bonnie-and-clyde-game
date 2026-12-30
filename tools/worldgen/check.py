"""Checks the written files, as a game system would read them. Run alone: python tools/worldgen/check.py"""
import json, os, struct, sys
import numpy as np
import geo, export

def load(n): return json.load(open(os.path.join(geo.OUT, n + '.json')))
def run():
    bad = []; say = lambda ok, s: (print(('ok    ' if ok else 'FAIL  ') + s), bad.append(s) if not ok else None)
    N, S, L = load('network'), load('structures'), load('lots')['lots']; H = export.readz('height').astype(np.float32) / 256; say(H.shape == (5041, 5041), 'height is 5041 x 5041, %.1f to %.1f m' % (H.min(), H.max()))
    at = lambda x, y: H[np.clip(np.round(np.asarray(y) / 100 + 2520).astype(int), 0, 5040), np.clip(np.round(np.asarray(x) / 100 + 2520).astype(int), 0, 5040)]
    nodes = {n['id']: n for n in N['nodes']}; adj = {}; worst = 0; off = []; ln = 0; br = {}
    for b in S['bridges'] + S['culverts']: [br.setdefault(k, []).append(b) for k in (b.get('edges') or [b.get('edge') or b.get('rail')])]
    for e in N['edges']:
        p = np.array(e['pts'], float); adj.setdefault(e['a'], []).append(e['b']); adj.setdefault(e['b'], []).append(e['a']); d = np.hypot(*np.diff(p[:, :2], axis=0).T); ln += d.sum(); worst = max(worst, float((np.abs(np.diff(p[:, 2])) / np.maximum(d, 100)).max()))
        for q, k in ((p[0], e['a']), (p[-1], e['b'])):
            if np.linalg.norm(q - nodes[k]['pos']) > 30: off.append(e['id'])
        g = p[:, 2] / 100 - at(p[:, 0], p[:, 1]); m = np.ones(len(p), bool)
        for b in br.get(e['id'], []): c = (np.array(b['a'][:2]) + b['b'][:2]) / 2; m &= np.hypot(*(p[:, :2] - c).T) > np.hypot(b['a'][0] - b['b'][0], b['a'][1] - b['b'][1]) / 2 + 900
        if m.any() and (g[m].min() < -.12 or np.percentile(g[m], 98) > 1.2): off.append('%s ground %.2f %.2f' % (e['id'], g[m].min(), g[m].max()))
    say(not off, 'roads lie on their ground and meet at nodes %s' % off[:12]); say(worst < .17, 'steepest road %.0f%%, %.1f km of road' % (worst * 100, ln / 1e5))
    seen = {N['edges'][0]['a']}; st = list(seen)
    while st:
        for q in adj[st.pop()]:
            if q not in seen: seen.add(q); st.append(q)
    say(len(seen) == len([n for n in nodes if n in adj]), 'every road can be reached from every other (%d of %d nodes)' % (len(seen), len(adj)))
    ids = [l['id'] for l in L]; say(len(ids) == len(set(ids)), '%d lots with unique ids' % len(ids)); have = {l.get('location') for l in L}; miss = [i for i, l in geo.LOC.items() if l['type'] != 'town' and i not in geo.NO_LOT and i not in have]; say(not miss, 'every place has ground %s' % miss)
    far = [(l['id'], round(np.hypot(l['pos'][0] - geo.LOC[l['location']]['ux'], l['pos'][1] - geo.LOC[l['location']]['uy']) / 100)) for l in L if l.get('location')]; far = [f for f in far if f[1] > 30]; say(not far, 'lots are where locations.json says %s' % far); rough = [l['id'] for l in L if abs(l['pos'][2] / 100 - float(at(*l['pos'][:2]))) > .6 and l['kind'] not in ('quarry', 'cave', 'lake', 'camp', 'docks')]; say(len(rough) < 5, 'lots are level %s' % rough[:8])
    say({l['yaw'] == l['yaw'] and -180 <= l['yaw'] <= 180 for l in L} == {True}, 'yaw in range'); e = {q['id'] for q in N['edges']}; say(all(l['edge'] in e for l in L), 'every lot names its road'); r = np.array([[np.cos(np.radians(l['yaw'])), np.sin(np.radians(l['yaw']))] for l in L]); f = np.array([l['front'][:2] for l in L]) - np.array([l['pos'][:2] for l in L]); say((np.abs(np.einsum('ij,ij->i', r, f) - [l['d'] / 2 for l in L]) < 6).all(), 'fronts agree with yaw')
    short = [b['id'] for b in S['bridges'] if b['type'].startswith('truss') and np.hypot(b['a'][0] - b['b'][0], b['a'][1] - b['b'][1]) < 1500]; say(not short, 'bridges reach across %s' % short)
    mid = [((np.array(b['a'][:2]) + b['b'][:2]) / 2, b['id'], b['over']) for b in S['bridges']]; twin = [(p[1], q[1]) for i, p in enumerate(mid) for q in mid[:i] if p[2] == q[2] and np.hypot(*(p[0] - q[0])) < 4500]; say(not twin, 'no two bridges side by side %s' % twin)
    dam = [b['id'] for b in S['bridges'] if b['type'] != 'low_water' for q in [np.array(b['pts'], float)] if (at(q[2:-2, 0], q[2:-2, 1]) * 100 > q[2:-2, 2] - 60).any()]; say(not dam, 'water passes under every bridge %s' % dam)
    for q in N['rivers']: z = np.array(q['pts'])[:, 2]; say((np.diff(z) <= 1).all(), 'river %s runs downhill' % q['id'])
    for q in N['rail']: p = np.array(q['pts'], float); d = np.hypot(*np.diff(p[:, :2], axis=0).T); say(float((np.abs(np.diff(p[:, 2])) / np.maximum(d, 100)).max()) < .045, 'rail %s climbs gently' % q['id'])
    h = export.readz('hole') > 127; shut = [t['id'] for t in S['tunnels'] for p in t['portals'] if 'top' not in p and h[int(p['pos'][1] / 100 + 2517):int(p['pos'][1] / 100 + 2524), int(p['pos'][0] / 100 + 2517):int(p['pos'][0] / 100 + 2524)].sum() < 8]; say(not shut, 'the ground is open at every tunnel mouth %s' % shut)
    d = open(os.path.join(geo.OUT, 'trees.bin'), 'rb').read(); n, tile, nt = struct.unpack('<3i', d[4:16]); say(len(d) == 16 + 4 * (nt * nt + 1) + 16 * n, '%d plants in trees.bin' % n); W = [export.readz('weight_' + k) for k in __import__('cover').LAYERS]; say((sum(w[::7, ::7].astype(int) for w in W) == 255).all(), 'paint layers add up to 255'); print('%d problems' % len(bad)); return len(bad)
if __name__ == '__main__': sys.path.insert(0, os.path.dirname(__file__)); sys.exit(1 if run() else 0)
