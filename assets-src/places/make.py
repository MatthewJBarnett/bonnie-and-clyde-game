"""Builds the models of models.py and country.py without Blender: python3 assets-src/places/make.py <name>... | all [--look | --look=0,2] [--noexport] [--size=900x600]
Writes SourceArt/props/<name>.glb and SourceArt/props/catalog_places.json (a table of its own: catalog.json belongs to assets-src/props). BC_SOURCEART: another SourceArt folder.
Materials are slots of rail/materials.json or, where the item says so, of buildings/materials.json; mud and soil_brown are tileable surfaces. Pictures go to .tmp/props."""
import json, os, sys, tempfile
HERE = os.path.dirname(os.path.abspath(__file__)); ROOT = os.path.dirname(os.path.dirname(HERE)); sys.path[:0] = [os.path.join(HERE, '..', 'rail'), HERE]
import export as rail                       # the rail kit's exporter: builder, masks, glb, quick look
from importlib import util
rk, npx = rail.rk, rail.npx
ART = os.environ.get('BC_SOURCEART') or os.path.join(ROOT, 'unreal', 'BonnieClyde', 'SourceArt'); os.makedirs(os.path.join(ROOT, '.tmp', 'props'), exist_ok=True)
# The pictures of the rail kit exist already. What this run needs of them (tile sizes, average colours, the quick look) is made in a folder of its own.
rk.TEX = os.path.join(ROOT, '.tmp', 'places_textures')
spec = util.spec_from_file_location('country', os.path.join(HERE, 'country.py')); models = util.module_from_spec(spec)

# Slots that other tables hold: colour for the quick look, metres of one tile. rk does not know them.
OTHER = dict(mud=((.075, .052, .034), 2.5, .35), soil_brown=((.16, .105, .065), 2.0, .9), mirror_black=((.012, .013, .015), 1., .12), stone=((.40, .335, .235), 1.6, .8), stone_dark=((.16, .125, .085), 1.6, .8), claytile=((.30, .11, .06), 1.2, .8), tar=((.04, .038, .035), 2.5, .9), brick_buff=((.36, .26, .15), .8, .85),
             iron=((.017, .018, .014), 1.2, .5), canvas=((.09, .13, .07), .8, .95), canvas_b=((.62, .56, .44), .8, .95), curtain=((.50, .42, .28), .6, .95), sign_red=((.30, .02, .02), 1., .9), sign_blue=((.02, .035, .12), 1., .9), rope=((.35, .27, .16), 1., .9), copper=((.14, .25, .19), 1.5, .6), metal_trim=((.30, .26, .19), 1.2, .6), window_lit=((.8, .5, .2), .6, .6), bulb_small=((1., .86, .62), 1., .3), bulb_red=((1., .06, .03), 1., .3), cotton=((.72, .69, .61), 1., 1.), sand=((.42, .30, .17), 3., .95), gravel=((.30, .27, .23), 2., .95), flame=((1., .45, .08), 1., 1.))
def define(): [rk.DEFS.__setitem__(k, ('const', dict(color=c, rough=r, **({'emit': (*c, 6.)} if k in ('window_lit', 'flame', 'bulb_small', 'bulb_red') else {})), 1., k, None, 1.)) for k, (c, _, r) in OTHER.items()]
plain = rk.mat
def mat(key):
    if key in OTHER: rk.META[key] = (OTHER[key][1], 1); return
    plain(key)
rk.mat = mat; define(); spec.loader.exec_module(models); define()

def one(name, a):
    fn, kw = models.ITEMS[name]; ground = kw.get('ground', 0.); b = rk.Builder(name); fn(b); prims, O, info = npx.finish(b, kw.get('target', 60000), kw.get('dust', .8), kw.get('mud', 1.), ground, kw.get('ao', 1.3))
    if '--noexport' not in a:
        def matdef(k):
            d = rail.matdef(k)
            if k in OTHER and k not in ('flame', 'bulb_small', 'bulb_red', 'cotton'): d['extras'] = {}      # these are real surfaces: they keep the masks
            return d
        f = os.path.join(ART, 'props', name + '.glb'); npx.glb(f, name, prims, O, {k: n['parent'] for k, n in b.nodes.items()}, b.empties, b.cols, matdef); keys = sorted({p[0] for q in prims.values() for p in q}); size = [round(float(v), 2) for v in info['hi'] - info['lo']]
        t = os.path.join(ART, 'props', 'catalog_places.json'); rows = json.load(open(t)) if os.path.exists(t) else []
        rows = [r for r in rows if r['name'] != name] + [dict(name=name, file=f'props/{name}.glb', size=size, tris=info['tris'], tags=kw['tags'], sockets=[e[0] for e in b.empties], notes=kw['notes'], nodes=list(prims), materials=keys, surfaces=kw.get('surfaces', 'rail/materials.json'), build=f'python3 assets-src/places/make.py {name}', collision=len(b.cols))]
        json.dump(sorted(rows, key=lambda r: r['name']), open(t, 'w'), indent=1); print('EXPORTED', name, info['tris'], 'triangles', os.path.getsize(f) // 1024, 'KB', size, keys, flush=True)
    k = next((x for x in a if x.startswith('--look')), None)
    if k: v = list(enumerate(kw['views'])); s = k.partition('=')[2]; W, H = map(int, next((x[7:] for x in a if x.startswith('--size=')), '900x600').split('x')); rail.look(name, prims, O, [v[int(i)] for i in s.split(',')] if s else v, ground, W, H)

if __name__ == '__main__':
    a = sys.argv[1:]; names = [x for x in a if not x.startswith('--')]
    for n in list(models.ITEMS) if names == ['all'] else names: one(n, a)
