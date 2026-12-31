"""Do trousers come through the tails of a coat? Reads finished files:  python tails.py <folder with <id>/body.glb> <folder with clips> <id,id,..>
For every clip: how many cm2 of trousers that lie under the tails at rest show outside of them in some moment, more than when standing still."""
import sys; from glbview import *; from geom import Tree
CLIPS_ = 'walk run sprint crouch_idle crouch_walk aim_pistol aim_rifle fire_pistol reload melee sit cower hands_up throw_wallet idle idle_2 climb carry hit'.split()
def tri(F): F = np.asarray(F); return F if F.shape[1] == 3 else np.concatenate([F[:, [0, 1, 2]], F[:, [0, 2, 3]]])
def look(folder, anim, i):
    f = os.path.join(folder, i, 'body.glb'); q = {x['mat']['name']: x for x in parts(f)}; coat = [n for n in q if n.startswith('cloth_jacket')]; leg = [n for n in q if n.startswith(('cloth_trousers', 'cloth_overalls'))]
    if not coat or not leg: return None
    c = min(coat, key=lambda n: q[n]['P'][:, 2].min()); t = leg[0]; hem = q[c]['P'][:, 2].min(); P, F = q[t]['P'], tri(q[t]['F']); m = P[F].mean(1); k = max(x['P'][:, 2].max() for x in q.values()) / 1.8; under = (m[:, 2] > hem + .06 * k) & (np.abs(m[:, 0]) > .085 * k)
    if not under.any(): return {}
    o = {}
    for clip in CLIPS_:
        a = os.path.join(anim, clip + '.glb')
        if not os.path.exists(a): continue
        for s in (.05, .3, .6, .9):
            g = {x['mat']['name']: x for x in parts(f, a, s)}; X = g[t]['P']; G = F[under]; n = nrm(np.cross(X[G[:, 1]] - X[G[:, 0]], X[G[:, 2]] - X[G[:, 0]])); d, h, _ = Tree(g[c]['P'], tri(g[c]['F'])).ray(X[G].mean(1) + n * .0015, n, .30); area = np.linalg.norm(np.cross(X[G[:, 1]] - X[G[:, 0]], X[G[:, 2]] - X[G[:, 0]]), axis=1) / 2; o[clip] = max(o.get(clip, 0), round(float(area[h < 0].sum()) * 1e4))
    still = min(o.get('idle', 0), o.get('idle_2', 9e9)); return {k_: v - still for k_, v in o.items() if v - still >= 25} # what shows between the open fronts even when standing still does not count
if __name__ == '__main__':
    for i in sys.argv[3].split(','):
        r = look(sys.argv[1], sys.argv[2], i); print(i, 'no coat over trousers' if r is None else 'clean' if not r else ' '.join(f'{a}:{b}' for a, b in sorted(r.items(), key=lambda z: -z[1])) + ' (cm2 showing)', flush=True)
