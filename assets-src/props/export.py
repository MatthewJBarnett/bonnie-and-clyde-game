"""Builds small props without Blender: python3 assets-src/props/export.py <script> [name ...] [--look | --look=0] [--noexport] [--hq]
Runs the modelling scripts (street, containers, signs, country, camp) on npa.py. Needs numpy, scipy, Pillow."""
import sys, os, json, runpy, importlib.util
H = os.path.dirname(os.path.abspath(__file__)); sys.path[:0] = [H]; sys.modules['export'] = sys.modules[__name__]
import npa, npx, numpy as np
from PIL import Image
sp = importlib.util.spec_from_file_location('railexport', os.path.join(H, '..', 'rail', 'export.py')); LK = importlib.util.module_from_spec(sp); sys.modules['kit'] = None
class _K(dict): pass
sys.path.insert(0, os.path.join(H, '..', 'rail')); sp.loader.exec_module(LK)
TX = {}
def _tx(key):
    if key not in TX:
        d = npa.DEFS[key]
        op = lambda f: np.asarray((lambda i: i.resize([max(1, x) for x in i.size]))(Image.open(f)), 'f4')[::-1] / 255
        TX[key] = tuple((op(f) ** 2.2 if i == 0 else op(f)) for i, f in enumerate(d['files']))
    return TX[key]
def shader(key):
    """-> None for a flat material, else (maps, entry); hooks the preview of rail/export.py to our surfaces."""
    d = npa.DEFS[key]
    if d.get('solid'):
        k = d['solid'].k; im = None if k['img'] is None else (np.asarray(k['img'].convert('RGB'), 'f4')[::-1] / 255) ** 2.2; return dict(flat=k['color'][:3], alpha=k['alpha'], emit=k['emit'], img=im)
    return dict(maps=_tx(key), entry=npa.entry(key))
LK.SHADER = shader
def buildcmd(n):
    fl = '--broken' in sys.argv; n = n[:-7] if fl else n; return f'python3 assets-src/props/export.py {SCRIPT} {KEY.get(n, n)}' + (' --broken' if fl else '')
def save(b, a, prims, O, info, tags, notes, chunks):
    f = os.path.join(npa.OUT, a.name + '.glb'); npx.glb(f, a.name + ('' if chunks else '_root'), prims, O, {}, b.empties, b.cols, npa.matdef); keys = sorted({p[0] for q in prims.values() for p in q}); sz = [round(float(x), 3) for x in info['hi'] - info['lo']]
    def w():
        mf = os.path.join(npa.OUT, 'materials.json'); d = json.load(open(mf)) if os.path.exists(mf) else {}; d['_about'] = 'Slots used by SourceArt/props. GLBs hold no images; UVs are in tiles, or 0..1 for slots with clamp. Normals DirectX, ORM packed.'; d['_formula'] = LK.rk.FORMULA
        for k in keys: q = npa.DEFS[k]; d[q['name']] = npa.entry(k) if not q.get('solid') else dict(kind='flat', color=list(q['solid'].k['color'][:3]), roughness=q['solid'].k['rough'], opacity=q['solid'].k['alpha'], **({'base_color': 'textures/' + q['file']} if q.get('file') else {}))
        json.dump(d, open(mf, 'w'), indent=1); cf = os.path.join(npa.OUT, 'catalog.json'); c = json.load(open(cf)) if os.path.exists(cf) else []
        e = dict(name=a.name, file=f'props/{a.name}.glb', size=sz, tris=info['tris'], tags=tags.split(), sockets=[x[0] for x in b.empties], notes=notes, nodes=list(prims), materials=[npa.DEFS[k]['name'] for k in keys], surfaces='props/materials.json', build=buildcmd(a.name), collision=len(b.cols)); c = [x for x in c if x['name'] != a.name] + [e]; c.sort(key=lambda x: x['name']); open(cf, 'w').write('[\n' + ',\n'.join(json.dumps(x) for x in c) + '\n]\n')
    LK.locked('rail.lock', w); print('EXPORTED', a.name, info['tris'], 'tris (modelled', info['base'], f") {os.path.getsize(f) // 1024} KB, size {sz}, {len(prims)} nodes, {len(keys)} materials", flush=True)
KEY = {'sign_boise_city': 'sign_boise', 'sign_board_broken': 'sign_board_broken', 'sign_arrow': 'sign_arrow_red_river', 'sign_foreclosure': 'sign_forsale', 'sign_produce': 'sign_fruit', 'market_stall_b': 'market_stall_melons'}
if __name__ == '__main__':
    SCRIPT = sys.argv[1]; sys.modules['plib'] = npa; sys.argv = [SCRIPT + '.py'] + sys.argv[2:]; runpy.run_path(os.path.join(H, SCRIPT + '.py'), run_name='__main__')
