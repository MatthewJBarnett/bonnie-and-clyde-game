"""Builds people for the game. No Blender needed (Python 3 with numpy, scipy, pillow, and a C compiler called cc).
    python assets-src/characters/build.py all [size]            every preset, its variations, all named residents, the clips and catalog.json
    python assets-src/characters/build.py <id> [<id> ..] [size]     only these: farmer, police_3, moses_tate ..
    python assets-src/characters/build.py list
size = picture size of clothes (heads get twice that): 1024 to look at, 2048 for the game. BC_THREADS = people at a time (0 = one per core).
Writes unreal/BonnieClyde/SourceArt/characters/<id>/body.glb"""
import sys, os, json, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from wear import *; import story; from glb import Glb
OUT = os.path.join(ROOT, 'unreal', 'BonnieClyde', 'SourceArt', 'characters'); VARIANTS = dict(man_town=6, woman_town=6, worker=5, farmer=5, woman_country=5, police=6, deputy=4, guard=3, gangster=4, waitress=3, banker=3, hobo=3, drifter=3, miner=4, boy=3, girl=3)
def ids():
    o = []
    for p in story.PRESETS:
        if p == 'hamer': continue
        o += [p] + [f'{p}_{i}' for i in range(2, VARIANTS.get(p, 2) + 1)]
    return o + list(story.records())
def describe(i):
    if i in story.records(): return story.resident(i)
    p = i.rsplit('_', 1)[0] if i.rsplit('_', 1)[-1].isdigit() else i; return story.describe(i, p)
def write(i, size=1024, d=None):
    t = time.time(); D = d or describe(i); ps = outfit(D, size); p = D['person']; G = Glb(); sk = G.skeleton(rig.places(p)); g = {}; tris = {}
    for q in ps: n = q['name']; k = n if n.startswith(('outfit', 'body')) else 'hair' if n in ('hair', 'beard') else 'head'; g.setdefault(k, []).append(q)
    for k, qs in g.items():
        pr = []
        for q in qs:
            F, uv = q['F'], q.get('uv'); N = q.get('N'); P = q['P']; W = q['W']; mo = q.get('morph', {}); Fq = F if F.shape[1] == 4 else np.c_[F, F[:, 2]]; N = vnormals(P, Fq) if N is None else N; pr.append((P, N, F, uv, q['mat'], W, mo))
        mk = tuple(MORPHS) if k in ('head', 'hair') and any(x[6] for x in pr) and k == 'head' or (k == 'hair' and any(q['name'] == 'beard' for q in qs)) else (); mk = tuple(MORPHS) if mk else (); tris[k] = G.mesh(k, _merge(pr), mk, sk)
    f = os.path.join(OUT, i, 'body.glb'); kb = G.save(f) // 1024; r = dict(id=i, name=D.get('name'), preset=D['preset'], sex=D['sex'], age=D['age'], tall=round(p.height, 3), origin=D['origin'], tris=tris, total=sum(tris.values()), kb=kb, clothes=[w[0] + (':' + w[1]['kind'] if 'kind' in w[1] else '') for w in D['wear']], hat=(D['hat'][1].get('kind') if D.get('hat') else None)); print('BUILT', i, r['total'], 'tris', kb, 'KB', round(time.time() - t), 's', flush=True); return r
def _merge(pr):
    """parts with the same material become one"""
    o = {}
    for x in pr: o.setdefault((x[4]['name'], x[2].shape[1], x[3] is None), []).append(x)
    r = []
    for xs in o.values():
        if len(xs) == 1: r.append(xs[0]); continue
        n = np.cumsum([0] + [len(x[0]) for x in xs]); uv = None if xs[0][3] is None else np.concatenate([x[3] if np.ndim(x[3]) == 3 else np.asarray(x[3])[x[2]] for x in xs]); ks = {k for x in xs for k in x[6]}; r.append((np.concatenate([x[0] for x in xs]), np.concatenate([x[1] for x in xs]), np.concatenate([x[2] + a for x, a in zip(xs, n)]), uv, xs[0][4], np.concatenate([x[5] for x in xs]), {k: np.concatenate([x[6].get(k, np.zeros_like(x[0])) for x in xs]) for k in ks}))
    return r
def one(a):
    try: return write(*a)
    except Exception as e: import traceback; traceback.print_exc(); print('FAILED', a[0], e, flush=True); return dict(id=a[0], failed=str(e))
def catalog(rows):
    f = os.path.join(OUT, 'catalog.json'); c = json.load(open(f)) if os.path.exists(f) else dict(people=[]); by = {r['id']: r for r in c['people']}; by.update({r['id']: r for r in rows if not r.get('failed')}); c = dict(note='People made by assets-src/characters/build.py. Morph targets on head: ' + ' '.join(MORPHS), skeleton='assets-src/cast/base.py with axes.json', people=[by[k] for k in sorted(by)]); os.makedirs(OUT, exist_ok=True); json.dump(c, open(f, 'w'), indent=0, separators=(',', ':'))
if __name__ == '__main__':
    a = sys.argv[1:] or ['list']; size = int(a.pop()) if a[-1].isdigit() else 1024
    if a == ['list']: print(' '.join(ids())); sys.exit()
    todo = ids() if a == ['all'] else a; n = int(os.environ.get('BC_THREADS', 1)) or os.cpu_count(); jobs = [(i, size) for i in todo]
    if n > 1 and len(jobs) > 1:
        outfit(describe('farmer'), 256, False) # fills the shared caches before the others start
        import multiprocessing as mp
        with mp.get_context('spawn').Pool(min(n, len(jobs)), maxtasksperchild=12) as pool: rows = list(pool.imap_unordered(one, jobs))
    else: rows = [one(j) for j in jobs]
    catalog(rows); bad = [r['id'] for r in rows if r.get('failed')]; print('done', len(rows) - len(bad), 'failed', bad)
    if a == ['all']: import clips; clips.main()
