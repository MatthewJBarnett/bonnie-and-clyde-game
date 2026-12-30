"""Commercial vehicles. tools/blender.sh assets-src/vehicles/trucks.py <name|all> [final]
Without 'final' only a quick contact sheet is rendered (shots/blender/<name>_draft.png)."""
import sys, os, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from trucks_lib import *
from trucks_core import *

def truck_flatbed():
    b = truck(colors=(.13, .018, .012), y1=2.70); cab(b); z = .93; y0, y1, W = .36, 2.74, 1.0; bed_wood(y0, y1, z, W)
    # stake sides: ash uprights in iron pockets with bolted slats
    def stake(x, y, ax): 
        box(x, y, z + .36, .035 if ax else .06, .06 if ax else .035, .80, 'wood_z', .006); k = .024 if ax else 0; box(x + (math.copysign(k, x) if ax else 0), y + (0 if ax else math.copysign(.024, y - 1.5)), z - .01, .012 if ax else .08, .08 if ax else .012, .07, 'iron', .003)
    for s in (1, -1):
        for i in range(4): stake(s * (W - .005), lerp(y0 + .12, y1 - .12, i / 3), 1)
        for k in range(4): box(s * (W - .034), (y0 + y1) / 2, z + .13 + k * .19, .022, y1 - y0 - .06, .115, 'wood_bed', .005).xf(M.Translation((0, 0, .5)) @ M.Rotation((k * 5 % 3 - 1) * .004, 4, 'X') @ M.Translation((0, 0, -.5)))
        rivets([(s * (W + .0135), lerp(y0 + .12, y1 - .12, i / 3), z + .13 + k * .19) for i in range(4) for k in range(4)], (s, 0, 0), 'iron', .011)
    for x in (-.62, 0, .62): stake(x, y0 + .02, 0)
    for k in range(4): box(0, y0 + .048, z + .13 + k * .19, 1.90, .022, .115, 'wood_x', .005)
    with at(node='trunk'): # rear gate, hinged at deck level
        for x in (-.62, 0, .62): stake(x, y1 - .02, 0)
        for k in range(4): box(0, y1 - .048, z + .13 + k * .19, 1.90, .022, .115, 'wood_x', .005)
    PIV['trunk'] = V((0, y1, z + .02))
    # load: hay bales, feed sacks, milk can, spare, rope
    bale([M.Translation((x, y, z + .20 + zz)) @ M.Rotation(r, 4, 'Z') for x, y, r, zz in ((-.46, .92, 0, 0), (.44, 1.0, .06, 0), (-.40, .95, -.05, .37))])
    for i, (x, y, r, zz) in enumerate(((.5, 1.70, .2, 0), (.42, 2.12, -.3, 0), (.50, 1.90, .5, .17))): sack(x, y, z + .10 + zz, r)
    lathe([(0, 0), (.15, 0), (.155, .02), (.155, .33), (.145, .37), (.085, .43), (.08, .50), (.10, .52), (.10, .54), (.075, .555), (0, .565)], (-.62, 2.32, z + .02), 'z', 16, 'galv'); rod([(-.775, 2.32, z + .36), (-.80, 2.32, z + .33), (-.80, 2.32, z + .25), (-.775, 2.32, z + .22)], .010, 'galv', 5).dup(M.Translation((-.62, 2.32, 0)) @ M.Rotation(pi, 4, 'Z') @ M.Translation((.62, -2.32, 0)))
    taillamp(.62, 2.72, .72, both=True); box(.62, 2.70, .76, .03, .03, .10, 'chassis', .003).mir(); plate(.36, 2.768, .72); plate_image('F 48-162')
    picture('decal:farm', 512, 256, lambda d, F, w, h, K: (text(d, F, 'J. W. TULLOS', 256, 74, 66, (222, 200, 146, 255), 'slab', K=K, shadow=((30, 12, 8, 255), 4), arc=10, sq=.88), text(d, F, 'FEED  &  HAULING', 256, 142, 38, (222, 200, 146, 255), 'narrow', K=K, sp=2), text(d, F, 'Rural Route 2', 256, 200, 36, (222, 200, 146, 255), 'slabi', K=K)), wear=.30)
    for s, n in ((1, 'door_fl'), (-1, 'door_fr')):
        with at(node=n): b.panel(-.56, -.05, .93, 1.185, 'decal:farm', side=s)
    return dict(tags=['truck', 'farm'], note='Stake bed with hay, feed sacks and a milk can. trunk = rear gate, hinged at the deck.', views=VIEWS)
truck_flatbed.paint = (.055, .085, .06)
if __name__ == '__main__':
    import trucks2, trucks3, traceback, time
    ALL = {'truck_flatbed': truck_flatbed, **trucks2.ALL, **trucks3.ALL}; a = sys.argv[1:]; t0 = time.time()
    def make(n, a):
        try:
            fn = ALL[n]; reset(fn.paint, getattr(fn, 'dirt', 1.)); d = fn(); print('=====', n, flush=True)
            if 'geo' in a: print('tris', sum(len(arrays(p)[1]) * (1 + len(p.dups)) for p in PARTS)); return
            finish(n, fn.paint, 'final' in a, d.get('views'), d.get('size', 4096), d.get('note', ''), d.get('tags', ()), zoom=d.get('zoom', ()), hulls=d.get('hulls', 6))
        except Exception: traceback.print_exc(limit=-6)
        print('JOB', n, round(time.time() - t0), 's', flush=True)
    if 'jobs' in a: # one slot in the queue, many short jobs: each line of .tmp/trucks_jobs.txt ("name [final]") gets a fresh process
        import subprocess
        J = os.path.join(kit.ROOT, '.tmp', 'trucks_jobs.txt')
        while time.time() - t0 < 2700:
            L = [l for l in open(J).read().split('\n') if l.strip()]
            if not L: break
            open(J, 'w').write('\n'.join(L[1:])); subprocess.run([sys.executable, os.path.abspath(__file__), *L[0].split()])
    else:
        for n in [n for n in a if n in ALL] or list(ALL): make(n, a)
