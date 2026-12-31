"""Does cloth tear when people move? python stretch.py <clip,clip> <id,id,..>: edges of each garment that grow over 2.5 and 4 times their length in any quarter second of a clip"""
import sys; from lineup import *
if __name__ == '__main__':
    for i in sys.argv[2].split(','):
        D = describe(i); ps = [q for q in outfit(D, 64, False) if q['name'].startswith('outfit') and not q['name'].endswith(('hat', 'shoes'))]; pl = rig.places(D['person'])
        for c in sys.argv[1].split(','):
            sec = clips.CLIPS[c]['sec']; o = {}; W_ = {}
            for t in np.arange(0, sec, max(.12, sec / 9)):
                l, mv = CL(c, t); w = rig.world(pl, l, mv * D['person'].height / 1.75)
                for q in ps: e = np.unique(np.sort(edges(np.asarray(q['F'])), 1), axis=0); a = np.linalg.norm(q['P'][e[:, 0]] - q['P'][e[:, 1]], axis=1); X = rig.bend(q['P'], q['W'], pl, w); b = np.linalg.norm(X[e[:, 0]] - X[e[:, 1]], axis=1); r = b / np.maximum(a, .002); p = o.setdefault(q['name'][15:], [0, 0, 0]); p[0] = max(p[0], round(float(r.max()), 1)); p[1] = max(p[1], int((r > 2.5).sum())); p[2] = max(p[2], int((r > 4).sum())); far = np.where(r > 4)[0]; W_.setdefault(q['name'][15:], []).extend([(round(float(a[f]) * 1000, 1), *np.round(q['P'][e[f, 0]], 2)) for f in far[:3]] if len(far) else [])
            print(i, c, {k: f'worst {v[0]}x, {v[1]} over 2.5, {v[2]} over 4' for k, v in o.items() if v[1]} or 'nothing over 2.5', {k: sorted(set(v))[:7] for k, v in W_.items() if v} if '-w' in sys.argv else '', flush=True)
