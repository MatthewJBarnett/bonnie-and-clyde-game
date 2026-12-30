"""Checks the exported files without Blender: python check.py   (node names, finite numbers, texture files, sizes, catalog)"""
import json, struct, os, sys, glob, re
import numpy as np
H = os.path.dirname(os.path.abspath(__file__)); D = os.path.join(H, '..', '..', 'unreal', 'BonnieClyde', 'SourceArt', 'furniture'); cat = {e['name']: e for e in json.load(open(os.path.join(D, 'catalog.json')))}; bad = 0; tot = tris = 0
for f in sorted(glob.glob(os.path.join(D, '*.glb'))):
    n = os.path.basename(f)[:-4]; b = open(f, 'rb').read(); tot += len(b); jl = struct.unpack('<I', b[12:16])[0]; J = json.loads(b[20:20 + jl]); B = b[28 + jl:]; e = []
    if n not in cat: e.append('not in catalog')
    for i in J.get('images', []):
        if not os.path.exists(os.path.join(D, i['uri'])): e.append('missing ' + i['uri'])
    for m in J['meshes']:
        for p in m['primitives']:
            a = J['accessors'][p['attributes']['POSITION']]; v = J['bufferViews'][a['bufferView']]; q = np.frombuffer(B, np.float32, a['count'] * 3, v['byteOffset']); k = J['accessors'][p['indices']]; kv = J['bufferViews'][k['bufferView']]; ix = np.frombuffer(B, np.uint16 if k['componentType'] == 5123 else np.uint32, k['count'], kv['byteOffset']); tris += k['count'] // 3 if 'material' in p else 0
            if not np.isfinite(q).all() or ix.max() >= a['count']: e.append('bad data ' + m['name'])
    if not any(x['name'] == 'body' for x in J['nodes']): e.append('no body')
    if e: bad += 1; print(n, e)
miss = [n for n in cat if not os.path.exists(os.path.join(D, n + '.glb'))]; src = set()
for f in glob.glob(os.path.join(H, 'set_*.py')): src |= set(re.findall(r"asset\('([a-z_0-9]+)'", open(f).read()))
print(len(cat), 'assets', round(tot / 1e6), 'MB', tris, 'triangles;', bad, 'with problems; missing files', miss, '; not built yet', sorted(s for s in src - set(cat) if not s.endswith('_')))
