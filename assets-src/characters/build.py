"""Builds people for the game. No Blender needed (Python 3 with numpy, scipy, pillow, and a C compiler called cc).
    python assets-src/characters/build.py all [size]            every preset, its variations, all named residents, the clips and catalog.json
    python assets-src/characters/build.py <id> [<id> ..] [size]     only these: farmer, police_3, moses_tate ..
    python assets-src/characters/build.py list
size = picture size of clothes (heads get twice that): 1024 to look at, 2048 for the game. BC_THREADS = people at a time (0 = one per core).
BC_PEOPLE_OUT = another folder in SourceArt to write to, such as characters_next; the clips are left alone then.
Writes unreal/BonnieClyde/SourceArt/characters/<id>/body.glb and two lighter levels, SourceArt/characters_lod/<id>/lod1.glb lod2.glb"""
import sys, os, json, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from wear import *; import story; from glb import Glb
OUT = os.path.join(ROOT, 'unreal', 'BonnieClyde', 'SourceArt', os.environ.get('BC_PEOPLE_OUT', 'characters')); VARIANTS = dict(man_town=6, woman_town=6, worker=5, farmer=5, woman_country=5, police=6, deputy=4, guard=3, gangster=4, waitress=3, banker=3, hobo=3, drifter=3, miner=4, boy=3, girl=3)
def ids():
    o = []
    for p in story.PRESETS:
        if p == 'hamer': continue
        o += [p] + [f'{p}_{i}' for i in range(2, VARIANTS.get(p, 2) + 1)]
    first = [*story.GANG, 'hamer', 'emma_parker', 'cumie_barrow']; return first + o + [r for r in _by_use() if r not in first]
def _by_use():
    """residents, those the missions need most first"""
    import glob, re; t = ' '.join(open(f, encoding='utf8').read() for f in glob.glob(os.path.join(ROOT, 'src', 'content', 'missions', '*.js'))); return sorted(story.records(), key=lambda r: -len(re.findall(r'\b' + r + r'\b', t)))
def _describe(i):
    if i in story.GANG: return story.gang(i)
    if i == 'hamer': D = story.resident('frank_hamer'); D['id'] = i; return D
    if i in story.records(): return story.resident(i)
    p = i.rsplit('_', 1)[0] if i.rsplit('_', 1)[-1].isdigit() else i; return story.describe(i, p)
COAT_AS_BEFORE = ('doctor_2', 'hollis_finch', 'amos_kern') # their coat was drawn with the cloth of the waistcoat, because both had one name; that is how people know them. The doctor of Grapevine wears white
def describe(i):
    import byhand; D = byhand.finish(story.character(story.other_bones(_describe(i))))
    if i in COAT_AS_BEFORE:
        v = next((g for g in D['wear'] if g[0] == 'jacket' and g[1].get('kind') == 'waistcoat'), None)
        if v: D['wear'] = [(g[0], g[1], {**g[2], 0: v[2][0]}, *g[3:]) if g[0] == 'jacket' and g is not v else g for g in D['wear']]
    return D
LEVELS = [dict(body=.85, head=.74, eye=.6, teeth=1, gum=.5, tongue=.5, lash=.55, brow=.6, cloth=.46, shoes=.50, hat=.55, hair=.80, other=.7), dict(body=.30, head=.26, eye=.22, teeth=.40, gum=.2, tongue=.2, lash=.18, brow=.22, cloth=.17, shoes=.16, hat=.25, hair=.26, other=.25), dict(body=.10, head=.075, eye=.08, teeth=0, gum=0, tongue=0, lash=0, brow=.0, cloth=.045, shoes=.05, hat=.09, hair=.085, other=0)]
def _share(L, node, mat):
    if node.startswith('outfit'): return L['shoes' if 'shoes' in node or 'gunbelt' in node else 'hat' if node.endswith('hat') else 'cloth']
    if node == 'body': return L['body']
    if node == 'hair': return L['hair']
    for k, w in (('skin_head', 'head'), ('eye_', 'eye'), ('teeth', 'teeth'), ('gum', 'gum'), ('tongue', 'tongue'), ('lash', 'lash'), ('brow', 'brow')):
        if mat.startswith(k): return L[w]
    return L['other']
BUDGET = (59500, 20000, 6000) # triangles for a whole person close by, to 17 m, beyond (docs/unreal/performance.md, section 16)
PARTS = dict(hair=(10000, 3000, 1000), face=(20000, 7000, 2000), fine=(5000, 1200, 0)) # and for its parts: hair with beard; head, eyes and mouth; brows and lashes as hairs
def _fit(L, lv, ready):
    """shares for one person: every part within its own limit, then everything but the eyes shrinks together until the whole fits"""
    s = {(k, m['name']): [_share(L, k, m['name']), len(x[2])] for k, pr in ready.items() for m, x in pr}; kind = lambda q: 'hair' if q[0] == 'hair' else 'fine' if q[1].startswith(('lash', 'brow')) else 'face' if q[0] == 'head' else ''
    for p, lim in PARTS.items():
        t = sum(a * n for q, (a, n) in s.items() if kind(q) == p); f = min(1, lim[lv] / max(t, 1))
        for q in s:
            if kind(q) == p: s[q][0] *= f
    eye = lambda q: q[1].startswith('eye'); fixed = sum(a * n for q, (a, n) in s.items() if eye(q)); rest = sum(a * n for a, n in s.values()) - fixed; f = min(1, (BUDGET[lv] - fixed) / max(rest, 1)); return {q: a if eye(q) else a * f for q, (a, n) in s.items()}
def _care(node, mat, P, eyes):
    """where a triangle matters most: round eyes and mouth, at the hands"""
    if not mat.startswith('skin_head'): return None
    m = (eyes[0] + eyes[1]) / 2 + A(0, -.02, -.068); d = np.minimum(np.minimum(np.linalg.norm(P - eyes[0], axis=1), np.linalg.norm(P - eyes[1], axis=1)), np.linalg.norm(P - m, axis=1)); return 1 + 30 * np.exp(-(d / .028) ** 2)
def write(i, size=1024, d=None):
    import lod
    t = time.time(); D = d or describe(i); D['fine'] = size >= 1024; ps = outfit(D, size); p = D['person']; g = {}; sizes = {}; rim = p.co[head().ids[head().rim]]; eyes = [eye_place(p, 1)[0], eye_place(p, -1)[0]]
    for q in ps: n = q['name']; k = n if n.startswith(('outfit', 'body')) else 'hair' if n in ('hair', 'beard') else 'head'; g.setdefault(k, []).append(q)
    ready = {}
    for k, qs in g.items():
        pr = []
        for q in qs: F, P = q['F'], q['P']; N = q.get('N'); N = vnormals(P, F if F.shape[1] == 4 else np.c_[F, F[:, 2]]) if N is None else N; pr.append((P, N, F, q.get('uv'), q['mat'], q['W'], q.get('morph', {})))
        ready[k] = [(x[4], lod.split(x[0], x[1], x[2], x[3], x[5], x[6])) for x in _merge(pr)]
    for lv, L in enumerate(LEVELS):
        G = Glb(plain=lv > 0); sk = G.skeleton(rig.places(p)); tr = {}; fit = _fit(L, lv, ready)
        for k, pr in ready.items():
            o = []
            for mat, m in pr:
                s_ = fit[k, mat['name']]
                if s_ <= 0 or (lv == 2 and mat['name'].startswith('eye_wet')): continue
                m = lod.thin(m, s_, min(1.9, (1 / s_) ** .55)) if k == 'hair' or mat['name'].startswith(('lash', 'brow')) else lod.lighter(m, s_, _care(k, mat['name'], m[0], eyes), rim if mat['name'].startswith('skin') else None)
                if len(m[2]): o.append((m[0], m[1], m[2], m[3], mat, m[4], m[5]))
            mk = tuple(MORPHS) if lv < 2 and (k == 'head' or k == 'hair' and any(q['name'] == 'beard' for q in g[k])) else ()
            if o: tr[k] = G.mesh(k, o, mk, sk)
        f = os.path.join(OUT, i, 'body.glb') if lv == 0 else os.path.join(OUT + '_lod', i, f'lod{lv}.glb'); kb = G.save(f) // 1024; sizes[lv] = (tr, kb)
    tr, kb = sizes[0]; r = dict(id=i, name=D.get('name'), preset=D['preset'], sex=D['sex'], age=D['age'], tall=round(p.height, 3), head=round(D.get('head_cm', 0), 1), nose=D.get('nose'), rest=D.get('rest'), hips=round(float(p.bones['hips'][1][2]) * 100, 1), origin=D['origin'], tris=tr, total=sum(tr.values()), lod1=sum(sizes[1][0].values()), lod2=sum(sizes[2][0].values()), kb=kb, clothes=[w[0] + (':' + w[1]['kind'] if 'kind' in w[1] else '') for w in D['wear']], hat=(D['hat'][1].get('kind') if D.get('hat') else None)); print('BUILT', i, r['total'], r['lod1'], r['lod2'], 'tris', kb, 'KB', round(time.time() - t), 's', flush=True); return r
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
        with mp.get_context('spawn').Pool(min(n, len(jobs)), maxtasksperchild=12) as pool: 
            rows = []; it = pool.imap_unordered(one, jobs)
            while len(rows) < len(jobs):
                try: rows.append(it.next(timeout=1500)); catalog(rows[-1:]) # written as people finish; a worker killed for lack of memory never answers
                except mp.TimeoutError: got = {r['id'] for r in rows}; rows += [dict(id=i, failed='no answer, probably out of memory: build again') for i, _ in jobs if i not in got]; pool.terminate()
    else: rows = [one(j) for j in jobs]
    catalog(rows); bad = [r['id'] for r in rows if r.get('failed')]; print('done', len(rows) - len(bad), 'failed', bad)
    if a == ['all'] and 'BC_PEOPLE_OUT' not in os.environ: import clips; clips.main()
