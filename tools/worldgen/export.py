"""Writes the files described in docs/unreal/worldgen.md. Unreal centimetres: X = -z * 100, Y = x * 100, Z = y * 100."""
import json, os, struct, zlib
import numpy as np
import geo, num

def ue(a):
    """Data grid [iz, ix] to landscape order [iy, ix] with ix north, iy east."""
    return a[::-1].T
def bcz(name, a, delta=False):
    a = np.ascontiguousarray(a); h, w = a.shape; b = a.dtype.itemsize; raw = a.copy()
    if delta: raw[:, 1:] = a[:, 1:] - a[:, :-1]
    raw = raw.astype(raw.dtype.newbyteorder('<')).tobytes(); z = zlib.compress(raw, 9)
    with open(os.path.join(geo.OUT, name + '.bcz'), 'wb') as f: f.write(b'BCZ1' + struct.pack('<6i', w, h, b, 1 if delta else 0, len(raw), len(z)) + z)
    return len(z)
def readz(name):
    d = open(os.path.join(geo.OUT, name + '.bcz'), 'rb').read(); w, h, b, f, n, z = struct.unpack('<6i', d[4:28]); a = np.frombuffer(zlib.decompress(d[28:28 + z]), '<u2' if b == 2 else 'u1').reshape(h, w).copy()
    return np.cumsum(a, 1, dtype=a.dtype) if f else a
def P(p): return [int(round(-p[1] * 100)), int(round(p[0] * 100)), int(round(p[2] * 100))]
def yaw(a): return round((np.degrees(np.arctan2(np.cos(a), -np.sin(a))) + 180) % 360 - 180, 2)      # a = atan2(dz, dx); north 0, east 90
def dump(name, d):
    s = json.dumps(d, separators=(',', ':'), sort_keys=False).replace('},{"id"', '},\n{"id"'); open(os.path.join(geo.OUT, name + '.json'), 'w').write(s + '\n')

def bridge_type(e, b):
    if b['kind'] == 'rail': return 'rail_truss' if b['hw'] > 20 else 'timber_trestle'
    if b['kind'] == 'low': return 'low_water'
    if e['name'].endswith('Viaduct'): return 'viaduct'
    if b['hw'] > 20: return 'truss_through' if e['kind'] != 'dirt' else 'timber'
    return dict(highway='truss_pony' if b['hw'] > 9 else 'concrete', road='truss_pony' if b['hw'] > 9 else 'timber', street='concrete', dirt='timber')[e['kind']]

def names(net):
    eid = {}; used = {}
    for e in net.edges:
        k = (e.get('town', '') + '_' if e.get('town') else '') + e['name'].lower().replace("'", '').replace(',', '').replace('.', '').replace(' ', '_').replace('&', 'and').replace('__', '_').replace('-', '_'); used[k] = used.get(k, 0) + 1; e['id'] = '%s_%02d' % (k, used[k]); eid[id(e)] = e['id']
    return eid

def lot_rows(L):
    lots = []
    for l in L.lots:
        f = l['front']; d = dict(id=l['id'], town=l['town'], district=l['district'], zone=l['zone'], kind=l['kind'], pos=P((l['x'], l['z'], l['y'])), yaw=yaw(l['a']), w=int(l['w'] * 100), d=int(l['d'] * 100), front=P((f[0], f[1], l['y'])), street=l['edge']['name'], edge=l['edge']['id'], walk=int(l['edge']['walk'] * 100), corner=bool(l['corner']), partyL=bool(l['partyL']), partyR=bool(l['partyR']), floors=l['floors'], drop=int(l['drop'] * 100))
        if l.get('location'): d = dict(id=d.pop('id'), location=l['location'], **d)
        lots.append(d)
    return lots

def write(H, net, rail, rv, L, bridges, cross, levees, paths, tunnels, cov, horizon, log):
    os.makedirs(geo.OUT, exist_ok=True); eid = names(net)
    nodes = [dict(id=i, pos=P((n['x'], n['z'], n['y'])), **({'town': n['town']} if n.get('town') else {}), **({'place': n['place']} if n.get('place') else {})) for i, n in enumerate(net.nodes)]
    edges = [dict(id=e['id'], name=e['name'], kind=e['kind'], surface=e['surface'], a=e['a'], b=e['b'], half=int(e['half'] * 100), walk=int(e['walk'] * 100), speed=e['speed'], **({'town': e['town'], 'main': bool(e['main'])} if e.get('town') else {}), pts=[P(p) for p in e['pts']]) for e in net.edges]
    rl = []
    for k, r in rail.items():
        s = num.arclen(r['pts']); st = []
        for q in r['stations']: l = geo.LOC[q]; d = np.hypot(*(r['pts'] - (l['x'], l['z'])).T); st.append(dict(place=q, s=int(s[d.argmin()] * 100)))
        rl.append(dict(id=k, name=r['name'], gauge=143.5, stations=st, pts=[P((p[0], p[1], z)) for p, z in zip(r['pts'], r['z'])]))
    riv = [dict(id=r['id'], name=r['name'], color=r['color'], dry=bool(r.get('dry')), pts=[P(p) for p in r['line'][::2]], half=[int(p[3] * 100) for p in r['line'][::2]], depth=[int(r['depth'] * 100)] * len(r['line'][::2]), speed=[int(r['speed'] * 100)] * len(r['line'][::2])) for r in rv]
    dump('network', dict(nodes=nodes, edges=edges, rail=rl, rivers=riv, paths=[dict(id=p['id'], kind=p['kind'], half=int(p['half'] * 100), pts=[P(q) for q in p['pts']]) for p in paths], fences=[dict(id=f['id'], kind=f['kind'], pts=[P(q) for q in f['pts']]) for f in cov['fences']]))
    lots = lot_rows(L)
    dump('lots', dict(lots=lots)); br = []; cu = []
    deg = {}; done = set()
    for e in net.edges: deg[e['a']] = deg.get(e['a'], 0) + 1; deg[e['b']] = deg.get(e['b'], 0) + 1
    def grow(b):                                                          # a bridge that ends on a plain node carries on along the next road
        q = b['edge']['pts'][b['i']:b['j'] + 1]; ids = [b['edge']['id']]; e = b['edge']; ends = [e['a'] if b['i'] <= 1 else None, e['b'] if b['j'] >= len(e['pts']) - 2 else None]
        for side in (0, 1):
            n = ends[side]
            while n is not None and deg[n] == 2:
                o = next((c for c in bridges if c.get('edge') is not None and c['edge']['id'] not in ids and c['river'] == b['river'] and (c['edge']['a'] == n and c['i'] <= 1 or c['edge']['b'] == n and c['j'] >= len(c['edge']['pts']) - 2)), None)
                if o is None: break
                f = o['edge']; at_a = f['a'] == n; r = f['pts'][0:o['j'] + 1] if at_a else f['pts'][o['i']:]; r = r if at_a else r[::-1]; r = r if side else r[::-1]
                q = np.vstack([r[:-1], e['pts'][0:b['i']], q]) if side == 0 else np.vstack([q, e['pts'][b['j'] + 1:], r[1:]]); ids.append(f['id']); done.add(id(o)); n = (f['b'] if o['j'] >= len(f['pts']) - 2 else None) if at_a else (f['a'] if o['i'] <= 1 else None); b = dict(b, i=0, j=len(e['pts']) - 1)
        return q, ids
    for k, b in enumerate(bridges):
        if id(b) in done: continue
        e = b.get('edge'); src = np.column_stack([rail[b['rail']]['pts'], rail[b['rail']]['z']]) if e is None else e['pts']; q, eds = (src[b['i']:b['j'] + 1], []) if e is None else grow(b)
        o = dict(id='bridge_%02d_%s' % (k, b['river']), type=bridge_type(e, b), over=b['river'], **({'rail': b['rail']} if e is None else {'edge': e['id'], 'edges': eds}), a=P(q[0]), b=P(q[-1]), half=int((2.4 if e is None else e['half'] + (1.2 if b['kind'] != 'low' else .2)) * 100), deck=int(b['level'] * 100), pts=[P(p) for p in q]); (cu if e is not None and b['hw'] < 3.6 and b['kind'] != 'low' else br).append(o)
    c = geo.LOC['eastham_culvert']; d, e, k = net.nearest((c['x'], c['z'])); cu.append(dict(id='eastham_culvert', type='concrete', over='walnut', edge=e['id'], a=P(e['pts'][max(0, k - 1)]), b=P(e['pts'][min(len(e['pts']) - 1, k + 1)]), half=350, deck=int(e['pts'][k, 2] * 100), pts=[P(p) for p in e['pts'][max(0, k - 1):k + 2]]))
    cr = []
    for q in cross: e = q['edge']; a, b = e['pts'][max(0, q['k'] - 1)], e['pts'][min(len(e['pts']) - 1, q['k'] + 1)]; cr.append(dict(id='crossing_%02d' % len(cr), pos=P(e['pts'][q['k']]), yaw=yaw(np.arctan2(b[1] - a[1], b[0] - a[0])), edge=e['id'], rail=q['rail']))
    import terrain; lakes = []
    for l in geo.LAKES:
        t = np.linspace(0, 2 * np.pi, 49)[:-1]; c, s = np.cos(l['rot']), np.sin(l['rot']); o = []
        for a in t:
            v = np.array([np.cos(a), np.sin(a)]); r = 10.
            for _ in range(24): r *= 1 / max(.2, float(terrain.ellipse(l, np.array(l['x'] + v[0] * r), np.array(l['z'] + v[1] * r)))) ** .7
            o.append(P((l['x'] + v[0] * r, l['z'] + v[1] * r, l['level'])))
        lakes.append(dict(id=l['id'], name=l['name'], color=l['color'], swamp=bool(l.get('swamp')), level=int(l['level'] * 100), depth=int(l['depth'] * 100), pts=o))
    F = [dict(id=f['id'], crop=f['crop'], min=[int(-f['z1'] * 100), int(f['x0'] * 100)], max=[int(-f['z0'] * 100), int(f['x1'] * 100)], rows='y' if f['ew'] else 'x') for f in cov['fields']]
    dump('structures', dict(bridges=br, culverts=cu, levees=[dict(id=v['id'], top=440, pts=[P(p) for p in v['pts']]) for v in levees], crossings=cr, tunnels=tunnels, lakes=lakes, fields=F)); log('json')
    size = bcz('height', ue(np.clip(np.round(H * 256), 0, 65535).astype(np.uint16)), True); import cover
    for i, k in enumerate(cover.LAYERS): size += bcz('weight_' + k, ue(cov['weights'][i]))
    size += bcz('cover', ue(cov['cover'])); size += bcz('hole', ue(cov['hole']).astype(np.uint8) * 255); size += bcz('horizon', np.clip(np.round(ue(horizon) * 32), 0, 65535).astype(np.uint16), True)
    t = cov['trees']; tile = 6400; nt = 79; X = (-t['z'] * 100).astype(np.float32); Y = (t['x'] * 100).astype(np.float32); ti = np.clip((X + geo.HALF * 100) // tile, 0, nt - 1).astype(int) + nt * np.clip((Y + geo.HALF * 100) // tile, 0, nt - 1).astype(int); o = np.lexsort((X, t['sp'], ti)); n = len(o); rng = np.random.default_rng(3)
    rec = np.zeros(n, dtype=[('x', '<f4'), ('y', '<f4'), ('z', '<u2'), ('sp', 'u1'), ('var', 'u1'), ('yaw', 'u1'), ('scale', 'u1'), ('tilt', 'u1'), ('seed', 'u1')]); rec['x'] = X[o]; rec['y'] = Y[o]; rec['z'] = np.round(t['y'][o] * 256); rec['sp'] = t['sp'][o]; rec['scale'] = np.clip(np.round(t['scale'][o] * 100), 1, 255)
    for k in ('var', 'yaw', 'tilt', 'seed'): rec[k] = rng.integers(0, 256, n)
    start = np.searchsorted(ti[o], np.arange(nt * nt + 1)).astype('<i4')
    with open(os.path.join(geo.OUT, 'trees.bin'), 'wb') as f: f.write(b'BCT1' + struct.pack('<3i', n, tile, nt) + start.tobytes() + rec.tobytes())
    log('%d lots, %d plants, grids %.1f MB' % (len(lots), n, size / 1e6))
