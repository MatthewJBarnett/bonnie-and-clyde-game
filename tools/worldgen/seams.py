"""Where does a road stop in the air or meet another at a different height? Reads the data as BCRoadBuilder.cpp does.
    python3 tools/worldgen/seams.py [--all]        (standard library only)
Three rules: a node with one road is an end (the mesh has to run out into the ground there); roads that meet must have the height of their node; a road and its bridge must meet."""
import collections, json, math, os, sys
ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')); sys.path.append(os.path.join(ROOT, 'unreal/BonnieClyde/Content/Python/bc'))
import world_buildings_compile as compile_
W = os.path.join(ROOT, 'unreal/BonnieClyde/Content/Data/World'); J = lambda n: json.load(open(os.path.join(W, n + '.json'), encoding='utf-8'))
G = compile_.Ground(); at = lambda x, y: G.at(x / 100, y / 100) * 100


def along(pts, x, y):
    """(distance sideways, height there) of the nearest place on a line."""
    best = (1e9, 0)
    for a, b in zip(pts, pts[1:]):
        dx, dy = b[0] - a[0], b[1] - a[1]; t = min(1, max(0, ((x - a[0]) * dx + (y - a[1]) * dy) / max(1, dx * dx + dy * dy))); d = math.hypot(x - a[0] - dx * t, y - a[1] - dy * t); best = min(best, (d, a[2] + (b[2] - a[2]) * t))
    return best


def run():
    N, S = J('network'), J('structures'); node = {n['id']: n for n in N['nodes']}; arms = collections.defaultdict(list)
    for e in N['edges']: arms[e['a']].append((e, e['pts'])); arms[e['b']].append((e, e['pts'][::-1]))
    ends, steps = [], []
    for k, v in arms.items():
        p = node[k]['pos']
        if len(v) == 1:
            e, q = v[0]; d = math.dist(q[0][:2], q[1][:2]); ux, uy = (q[0][0] - q[1][0]) / d, (q[0][1] - q[1][1]) / d
            if max(abs(p[0]), abs(p[1])) < 219000: ends.append((round(q[0][2] - at(q[0][0] + ux * 30, q[0][1] + uy * 30)), e['id'], p, node[k].get('place') or ''))
        for e, q in v:
            if abs(q[0][2] - p[2]) > 2 or math.dist(q[0][:2], p[:2]) > 5: steps.append((round(q[0][2] - p[2]), 'junction', e['id'], p))
    by = {e['id']: e for e in N['edges']}
    for b in S['bridges'] + S['culverts']:
        lines = [by[i]['pts'] for i in b.get('edges') or [b.get('edge')] if i in by] or [r['pts'] for r in N['rail'] if r['id'] == b.get('rail')]
        for q in (b['pts'][0], b['pts'][-1]):
            d, z = min((along(l, q[0], q[1]) for l in lines), default=(0, q[2]))
            if abs(z - q[2]) > 3 or d > 30: steps.append((round(q[2] - z), 'bridge', b['id'], q))
    return sorted(ends, reverse=True), sorted(steps, key=lambda s: -abs(s[0]))


if __name__ == '__main__':
    ends, steps = run()
    for h, i, p, k in ends if '--all' in sys.argv else ends[:12]: print('end   %4d cm over the ground  %s  (%d, %d) %s' % (h, i, p[0], p[1], k))
    for q in steps: print('step  %4d cm  %s %s  (%d, %d)' % (q[0], q[1], q[2], q[3][0], q[3][1]))
    print('%d roads end, %d of them 5 cm or more over the ground; %d steps between roads, or road and bridge' % (len(ends), sum(e[0] >= 5 for e in ends), len(steps)))
