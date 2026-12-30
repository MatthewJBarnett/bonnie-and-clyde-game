"""One face in the shared studio: tools/blender.sh assets-src/characters/quick_head.py <name> [size] [views,..]"""
import sys, time; t0 = time.time()
from people import *; import studio
D = dict(id='t1', build=dict(sex='male', age=46, muscle=.5, weight=.42), tall=1.78, look=dict(seed=3, tone='light', age=.55, sun=.8, hem=1.1, stubble=.8, beard=.8, iris='blue', hair=(.05, .03, .018), bags=.6),
  shape={'head/head-rectangular': .3, 'nose/nose-hump': .5, 'nose/nose-scale-vert': .2, 'cheek/{}-cheek-volume': -.5, 'cheek/{}-cheek-bones': .4, 'chin/chin-width': .2, 'mouth/mouth-laugh-lines': .5, 'ears/{}-ear-wing': .4, 'eyes/{}-eye-bag': .5, 'asym/asym-nose-1-l': .4, 'asym/asym-jaw-1-r': .3, 'asym/asym-eye-3-l': .3})
if __name__ == '__main__':
    n = sys.argv[1]; size = int(sys.argv[2]) if len(sys.argv) > 2 else 1024; vs = (sys.argv[3] if len(sys.argv) > 3 else 'front,three').split(','); s = kit.reset(); studio.setup(s); wood(D, size); print('built', time.time() - t0); p = D['person']
    fs = studio.shoot(n, p.height, vs, (520, 640), 24, out=TMP, head=(0, 0, 0)); studio.sheet(fs, os.path.join(TMP, n + '.jpg')); print('SHEET', time.time() - t0)
