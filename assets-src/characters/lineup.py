"""Several people side by side. python lineup.py <name> <id,id,..> [size]   quick look without Blender (shots/blender/characters/<name>.png)"""
import sys; from build import *; import clips
def posed(ps, D, name='idle', t=0.):
    """stands a person in a moment of a clip"""
    pl = rig.places(D['person']); l, mv = CL(name, t); w = rig.world(pl, l, mv * D['person'].height / 1.75)
    for q in ps: q['P'] = rig.bend(q['P'], q['W'], pl, w); q['N'] = None if q.get('N') is None or q['name'] == 'head' and False else _turn(q, pl, w)
    return ps
def _turn(q, pl, w): X = rig.axes(); o = np.zeros_like(q['N']); W = q['W']; [o.__iadd__(W[:, k, None] * (q['N'] @ (w[n][0] @ X[n].T).T)) for k, n in enumerate(rig.names()) if W[:, k].any()]; return nrm(o)
def CL(name, t): c = clips.CLIPS[name]; return c['fn'](t % c['sec'], c['sec']).local()
if __name__ == '__main__':
    n, who = sys.argv[1], sys.argv[2].split(','); size = int(sys.argv[3]) if len(sys.argv) > 3 else 512; full = '-f' in sys.argv; parts = []; vs = []
    for k, i in enumerate(who):
        D = describe(i); ps = posed(outfit(D, size), D, ('idle', 'idle_2', 'idle', 'idle_3', 'idle')[k % 5], k * 1.7); h = D['person'].height
        for q in ps: q['P'] = q['P'] + A(k * 2., 0, 0)
        parts += ps; vs.append((22, 3, A(k * 2., -.03, h * .915), .165) if not full else (22, 3, A(k * 2., 0, .92), 1.0)); print(i, D['preset'], D['origin'], D['age'], flush=True)
    
    if '-b' in sys.argv: # black outlines, as from far away
        for q in parts: q['mat'] = dict(name='ink', col=(.001, .001, .001), r=1., spec=0.)
    glance(n, parts, vs, (0, 0, 0), 1, size=(330, 420) if not full else (420, 800), spp=6)
