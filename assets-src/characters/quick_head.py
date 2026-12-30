"""One face without Blender: python quick_head.py <name> [size]"""
import sys, time; t0 = time.time()
from people import *; import hair
D = dict(id='t1', build=dict(sex='male', age=46, muscle=.5, weight=.42), tall=1.78, look=dict(seed=3, tone='light', age=.55, sun=.8, hem=1.1, stubble=.8, beard=.8, iris='blue', hair=(.05, .03, .018), bags=.6),
  shape={'head/head-rectangular': .3, 'nose/nose-hump': .5, 'nose/nose-scale-vert': .2, 'cheek/{}-cheek-volume': -.5, 'cheek/{}-cheek-bones': .4, 'chin/chin-width': .2, 'mouth/mouth-laugh-lines': .5, 'ears/{}-ear-wing': .4, 'eyes/{}-eye-bag': .5, 'asym/asym-nose-1-l': .4, 'asym/asym-jaw-1-r': .3, 'asym/asym-eye-3-l': .3})
HAIR = [(('men', dict(style='side')),)]
if len(sys.argv) > 3: HAIR = eval(sys.argv[3])
if __name__ == '__main__':
    n = sys.argv[1]; size = int(sys.argv[2]) if len(sys.argv) > 2 else 1024; parts = face(D, size); parts += [hair.grow(D, D['R'], h) for h in HAIR]; print('built', time.time() - t0); e = eye_place(D['person'], 1)[0]; c = e * A(0, 0, 1) + A(0, -.08, -.012)
    glance(n, parts, [(0, 0), (38, 2), (130, 8)], c, .135); print('done', time.time() - t0)
