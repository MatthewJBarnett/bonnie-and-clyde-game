"""A person kept by pose.py in daylight, without Blender: python quickshot.py <out name> <kept id> [views] [samples]"""
import sys, pickle; from people import *
V_ = dict(three=(24, .36, -.03), front=(0, .36, -.03), side=(80, .36, -.03), close=(16, .17, -.035), eye=(12, .065, 0), mouth=(12, .08, -.07), bust=(20, .62, -.13))
if __name__ == '__main__':
    d = pickle.load(open(os.path.join(TMP, 'cast', sys.argv[2] + '.pkl'), 'rb')); h = d['head']; ps = d['parts']; vs = (sys.argv[3] if len(sys.argv) > 3 else 'three').split(','); n = int(sys.argv[4]) if len(sys.argv) > 4 else 32
    if all(V_[v][1] < .4 for v in vs): ps = [q for q in ps if not q['name'].startswith('outfit') or any(k in q['name'] for k in ('shirt', 'dress', 'hat', 'jacket'))]
    for q in ps: q['mat'] = {k: v.astype('f4') if isinstance(v, np.ndarray) else v for k, v in q['mat'].items()}
    glance(sys.argv[1], ps, [(a, 1, A(h[0], h[1] + .05, h[2] + u), t / 2) for a, t, u in (V_[v] for v in vs)], (0, 0, 0), 1, size=(620, 780), spp=n, lens=85, sky=.55, key=1.15, bg=(.30, .315, .32), keydir=(-1.2, 1.5, 2.0))
