"""Writes the kit: SourceArt/buildings/<name>.glb, catalog.json, materials.json. build.py [words] writes only pieces whose name contains a word (the catalog keeps the rest)."""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from bk import *; import allpieces, time
CAT = ART + '/catalog.json'
def slots():
    groups = {}
    for n, d in M.items():
        if d.get('group'): groups.setdefault(d['group'], []).append(n)
    out = {}
    for n, d in M.items():
        t = d['tex']; e = dict(avg_color_linear=[round(float(c), 4) for c in avg_color(n)], metres_per_tile=d['tile'])
        if t and texfile(t, 'BC'): e.update(base_color='textures/' + os.path.basename(texfile(t, 'BC')), **({'normal': 'textures/' + os.path.basename(texfile(t, 'N')), 'orm': 'textures/' + os.path.basename(texfile(t, 'ORM'))} if texfile(t, 'N') else {}))
        for k in ('tint', 'tint_all', 'palette', 'group', 'chip'):
            if k in d: e[k] = d[k]
        e.update(id_variation=0 if 'palette' in d else d.get('var', .1), roughness=d.get('rough', 1. if t else .8), metallic=d.get('metal', 0.), kind='glass' if d.get('glass') else 'decal' if d.get('decal') else 'emissive' if d.get('night') else 'cloth' if n in ('canvas', 'canvas_b', 'curtain', 'shade') else 'opaque')
        if d.get('night'): e.update(night_emission=d['night'], emission_color=d.get('emit', 'base color'))
        L3 = lambda h: [round(float(v), 4) for v in lin(h)]; pal = d.get('palette', [])
        e['M_BC_Kit'] = dict(Tint=L3(d['tint']) if d.get('tint') else [1, 1, 1], TintAll=L3(d['tint_all']) if d.get('tint_all') else [1, 1, 1], Vary=round(e['id_variation'] / 2, 3) if not pal else .1, RoughnessScale=e['roughness'] if t else 1., PaletteCount=len(pal[:8]), Palettes=[L3(q) for q in pal[:8]], Chip=L3(d.get('chip', '8a8272'))) if e['kind'] in ('opaque', 'cloth', 'emissive') and t else None
        out[n] = e
    return dict(about='Slot name in the GLB -> material. Colours are sRGB hex unless named linear. See KIT.md, "Master material".', groups=groups, palettes=dict(siding=['e6e1d2', 'd9d2bf', 'e2d3a8', 'a9b39a', '7f9078', '8a9aa3', 'cdb06a', '8c3a2a', '7a2a20', '9a9184'], trim=['e4dcc8', 'd9d0b8', '4a5a46', '5a3a2c', 'cfc6ae', '3e4a52'], door_paint=['3d4a3a', '5a2f22', '2f3b45', '6b4a2e', '7a2a20', '4a4038'], metal_trim=['b9ae94', '8d8a7c', '6f7a68', '5b4636', 'a9a08a'], canvas=['5b6b4a', '7a3a2c', '3f5566', '8a6a3a', '6a6a5a'], stucco=['dccdaa', 'd8c4a0', 'c9b393', 'e0d8c4', 'c79f7c'], plaster=['d8ceb4', 'c9b98f', 'a8b09a', 'b99a80', 'b9c0ae'], tin_ceiling=['e0d9c6', 'c9bfa0', 'b8b49c']), slots=out)
def main(words):
    old = {r['name']: r for r in json.load(open(CAT))} if os.path.exists(CAT) else {}; n = 0; t0 = time.time()
    for name in REG:
        if words and not any(w in name for w in words): continue
        p = get(name); f = f'{ART}/{name}.glb'; write_glb(p, f); lo, hi = p.bounds(); u = sorted({m for q in p.nodes.values() for _, _, _, m, _ in q}); n += 1
        old[name] = dict(name=name, file=name + '.glb', size=np.round(hi - lo, 3).tolist(), bounds=[np.round(lo, 3).tolist(), np.round(hi, 3).tolist()], tris=p.tris(), kb=os.path.getsize(f) // 1024, tags=p.tags, sockets=p.sockets, nodes=[k for k in s_order(p) if k != 'body' and p.nodes.get(k)], slots=u, **META.get(name, {}), notes=p.notes); from bk import _C; _C.pop(name, None)
    for k in [k for k in old if k not in REG]:
        old.pop(k); fp = f'{ART}/{k}.glb'; os.path.exists(fp) and os.remove(fp)
    open(CAT, 'w').write('[\n' + ',\n'.join(json.dumps(old[k], separators=(',', ':')) for k in REG if k in old) + '\n]\n'); json.dump(slots(), open(ART + '/materials.json', 'w'), indent=1); import signs; signs.write_index(); print(n, 'written,', len(old), 'in catalog,', sum(r['kb'] for r in old.values()) // 1024, 'MB,', round(time.time() - t0), 's')
if __name__ == '__main__': main(sys.argv[1:])
