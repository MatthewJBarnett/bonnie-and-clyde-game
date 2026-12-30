"""Builds people, stands them in a moment of a clip and keeps the result in .tmp/people/cast, so that Blender only has to render.
    python pose.py <size> <id>[:clip[:seconds]] .."""
import sys, pickle; from lineup import *
def store(i, size, name='idle', t=0.):
    D = describe(i.split('!')[0]); D['fine'] = '!q' not in i
    if '!bare' in i: D['hat'] = None; D['look']['hatline'] = D['look'].get('hatline', 0.)
    if '!old' in i: D['look']['forms'] = 0.
    ps = posed(outfit(D, size), D, name, t); f = os.path.join(TMP, 'cast', i + '.pkl'); os.makedirs(os.path.dirname(f), exist_ok=True); W = rig.names()
    for q in ps:
        [q.pop(k, None) for k in ('W', 'morph', 'bind', 'open')]; m = q['mat'] = dict(q['mat'])
        for k, v in m.items():
            if isinstance(v, np.ndarray) and v.ndim > 1: m[k] = v.astype('f2')
    h = rig.world(rig.places(D['person']), *_l(name, t, D)); H = D['person'].bones['head'][1]; pickle.dump(dict(id=i, name=D.get('name', i), parts=ps, height=D['person'].height, head=h['head'][1] + (h['head'][0] @ rig.axes()['head'].T) @ (eye_place(D['person'], 1)[0] * A(0, 1, 1) - H), preset=D['preset'], age=D['age']), open(f, 'wb')); print('kept', i, round(D['person'].height, 2), flush=True)
def _l(name, t, D): l, mv = CL(name, t); return l, mv * D['person'].height / 1.75
if __name__ == '__main__':
    if len(sys.argv) > 3: # one process each: a person needs up to 1.5 GB
        import subprocess
        for a in sys.argv[2:]: subprocess.call([sys.executable, __file__, sys.argv[1], a])
        sys.exit()
    for a in sys.argv[2:]: b = a.split(':'); store(b[0], int(sys.argv[1]), b[1] if len(b) > 1 else 'idle', float(b[2]) if len(b) > 2 else 0.)
