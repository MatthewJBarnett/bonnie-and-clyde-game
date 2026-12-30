"""python3 assets-src/props/check.py [--fix]: checks every GLB of SourceArt/props and SourceArt/rail against its catalog and surfaces.
--fix renames old collision nodes and deletes surface pictures nothing uses."""
import json, struct, os, sys, glob, re
import numpy as np
R = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'unreal', 'BonnieClyde', 'SourceArt'); R = os.path.normpath(R); fix = '--fix' in sys.argv; bad = 0; tot = [0, 0]
def err(*a):
    global bad; bad += 1; print('  !', *a)
for area in ('props', 'rail'):
    C = json.load(open(f'{R}/{area}/catalog.json')); files = {os.path.basename(f)[:-4] for f in glob.glob(f'{R}/{area}/*.glb')}; names = {c['name'] for c in C}
    for n in files ^ names: err(area, n, 'file without entry' if n in files else 'entry without file')
    for c in C:
        f = f"{R}/{c['file']}"
        if not os.path.exists(f): continue
        d = open(f, 'rb').read(); jl = struct.unpack('<I', d[12:16])[0]; j = json.loads(d[20:20 + jl]); B = bytearray(d[28 + jl:]); ch = 0; surf = json.load(open(f"{R}/{c['surfaces']}")); prim = [j['nodes'][i]['name'] for i in range(len(j['nodes'])) if 'mesh' in j['nodes'][i] and not j['nodes'][i]['name'].startswith('UCX_')]; ucx = [n for n in j['nodes'] if n['name'].startswith('UCX_')]
        if 'body' not in prim and ucx and ucx[0]['name'].startswith('UCX_body'):
            for i, n in enumerate(ucx): nm = f'UCX_{prim[0]}_{i + 1:02d}' if len(prim) == 1 else f'UCX_{prim[i]}_01'; j['meshes'][n['mesh']]['name'] = nm; n['name'] = nm
            ch = 1
        for m in j['meshes']:
            for p in m['primitives']:
                q = j['materials'][p['material']] if 'material' in p else {}
                if (surf.get(q.get('name')) or {}).get('kind') == 'flat':
                    a = j['accessors'][p['attributes']['COLOR_0']]; o = j['bufferViews'][a['bufferView']]['byteOffset']; n = a['count'] * 4
                    if min(B[o:o + n]) < 255: B[o:o + n] = b'\xff' * n; ch = 1
        if ch:
            if fix: k = json.dumps(j, separators=(',', ':')).encode(); k += b' ' * (-len(k) % 4); open(f, 'wb').write(struct.pack('<III', 0x46546C67, 2, 28 + len(k) + len(B)) + struct.pack('<II', len(k), 0x4E4F534A) + k + d[20 + jl:28 + jl] + bytes(B))
            else: err(c['name'], 'needs --fix')
        def A(i): a = j['accessors'][i]; v = j['bufferViews'][a['bufferView']]; t = {5126: '<f4', 5121: 'u1', 5125: '<u4'}[a['componentType']]; w = {'SCALAR': 1, 'VEC2': 2, 'VEC3': 3, 'VEC4': 4}[a['type']]; return np.frombuffer(B, t, a['count'] * w, v['byteOffset']).reshape(-1, w)
        t = 0; surf = json.load(open(f"{R}/{c['surfaces']}"))
        for m in j['meshes']:
            for p in m['primitives']:
                P = A(p['attributes']['POSITION']); I = A(p['indices']); 
                if not np.isfinite(P).all() or I.max() >= len(P): err(c['name'], m['name'], 'broken mesh')
                if 'material' in p:
                    t += len(I) // 3; N = A(p['attributes']['NORMAL']); l = np.linalg.norm(N, axis=1)
                    if (abs(l - 1) > .02).mean() > .001: err(c['name'], m['name'], 'normals', float((abs(l - 1) > .02).mean()))
                    mn = j['materials'][p['material']]['name']; e = surf.get(mn)
                    if e is None and not (area == 'rail' or 'rail' in c['surfaces']): err(c['name'], 'surface', mn)
                    for k in ('base_color', 'normal', 'orm'):
                        if e and e.get(k) and not os.path.exists(f"{R}/{os.path.dirname(c['surfaces'])}/{e[k]}"): err(c['name'], 'picture', e[k])
        if t != c['tris']: err(c['name'], 'tris', t, c['tris'])
        tot[0] += 1; tot[1] += t
used = {}
for area in ('props', 'rail'):
    M = json.load(open(f'{R}/{area}/materials.json')); live = {m for a in ('props', 'rail') for c in json.load(open(f'{R}/{a}/catalog.json')) if c['surfaces'].startswith(area + '/') for m in c['materials']}; keep = {k: v for k, v in M.items() if k[0] == '_' or k in live}; pics = {os.path.basename(v[k]) for v in keep.values() if isinstance(v, dict) for k in ('base_color', 'normal', 'orm') if v.get(k)}; have = {os.path.basename(f) for f in glob.glob(f'{R}/{area}/textures/*')}; print(area, len(live), 'surfaces used of', len(M), '; pictures', len(pics), 'of', len(have))
    if fix: json.dump(keep, open(f'{R}/{area}/materials.json', 'w'), indent=1); [os.remove(f'{R}/{area}/textures/{x}') for x in have - pics]
print(tot[0], 'models', tot[1], 'triangles', bad, 'problems'); sys.exit(1 if bad else 0)
