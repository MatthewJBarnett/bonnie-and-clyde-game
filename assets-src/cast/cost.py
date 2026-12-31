"""Writes assets-src/cast/COST.md from exported files. Plain Python: python3 assets-src/cast/cost.py [folder of the ten, default unreal/BonnieClyde/SourceArt/cast]; the lighter files lie beside it in <folder>_lod."""
import json, os, re, struct, sys
ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..')); D = os.path.abspath(sys.argv[1]) if len(sys.argv) > 1 else os.path.join(ROOT, 'unreal', 'BonnieClyde', 'SourceArt', 'cast')
WHO = 'clyde bonnie buck blanche dillinger floyd nelson kelly ma_barker st_clair'.split()

def read(f):
    """triangles by [node][material], pictures [(name, bytes, width, height)]"""
    with open(f, 'rb') as h: d = h.read()
    n = struct.unpack_from('<I', d, 12)[0]; j = json.loads(d[20:20 + n]); b = 28 + n; T = {}; P = []
    for q in j['nodes']:
        if 'mesh' in q:
            for p in j['meshes'][q['mesh']]['primitives']: t = T.setdefault(q['name'], {}); m = j['materials'][p['material']]['name']; t[m] = t.get(m, 0) + j['accessors'][p['indices']]['count'] // 3
    for i in j.get('images', []):
        v = j['bufferViews'][i['bufferView']]; o = b + v.get('byteOffset', 0); P.append((i['name'], v['byteLength'], *size(d[o:o + v['byteLength']])))
    return T, P
def size(d):
    if d[:4] == b'\x89PNG': return struct.unpack('>II', d[16:24])
    at = 2
    while at < len(d):
        k, n = d[at + 1], struct.unpack('>H', d[at + 2:at + 4])[0]
        if 0xC0 <= k <= 0xCF and k not in (0xC4, 0xC8, 0xCC): h, w = struct.unpack('>HH', d[at + 5:at + 9]); return w, h
        at += 2 + n
def total(T): return sum(sum(t.values()) for t in T.values())
def calls(*T): return sum(len(t) for q in T for t in q.values())
def row(*c): return '| ' + ' | '.join(str(x) for x in c) + ' |\n'
SHARE = .5, .25, .12
f3 = lambda n: f'{n:,}'

near, lod, hats, pics = {}, {}, {}, {}
for w in WHO:
    d = os.path.join(D, w)
    if not os.path.exists(os.path.join(d, 'body.glb')): continue
    near[w], pics[w] = read(os.path.join(d, 'body.glb')); hats[w] = {}
    for h in sorted(os.listdir(d)):
        if h.startswith('hat_'): t, p = read(os.path.join(d, h)); hats[w].update(t); pics[w] += p
    lod[w] = [read(g)[0] if os.path.exists(g) else None for g in (os.path.join(D + '_lod', w, f'lod{i}.glb') for i in (1, 2, 3))]
s = """# What the ten cost in the game
Written by `cost.py` from the exported files; how the versions are made: `levels.py`. Triangles; a material is a draw call (more with shadows). The hat is included.

"""
s += row('', 'near', 'from 2.4 m', 'from 5 m', 'from 13 m', 'materials drawn, in the same order', 'pictures on disk', 'in the card, compressed') + row(*['---'] * 8)
for w in near:
    h = total(hats[w]); gpu = sum(x * y * 4 / 3 for _, _, x, y in pics[w]) / 2 ** 20; L = lod[w]; s += row(w, f3(total(near[w]) + h), *[f3(total(l) + int(h * q)) if l else 'missing' for l, q in zip(L, SHARE)], ' / '.join(str(calls(l, hats[w])) if l else '-' for l in [near[w], *L]), f'{sum(p[1] for p in pics[w]) / 2 ** 20:.0f} MB', f'{gpu:.0f} MB')
s += '\nThe hat has no lighter file: the importer makes them (50, 25 and 12 percent), which is counted here. "In the card" is a reckoning: one byte a pixel (BC7, BC5) and a third for the smaller copies.\n'
part = lambda T, k: sum(n for a, t in T.items() for m, n in t.items() if k(a, m)); isbrow = lambda m: 'brow' in m; islash = lambda m: 'lash' in m
for title, get in (('Near', lambda w: near[w]), ('From 2.4 m', lambda w: lod[w][0]), ('From 5 m', lambda w: lod[w][1]), ('From 13 m', lambda w: lod[w][2])):
    s += f'\n## {title}\n' + row('', 'head and eyes', 'hair', 'brows, moustache', 'lashes', 'body', 'clothes', *(['hat'] if title == 'Near' else [])) + row(*['---'] * (8 if title == 'Near' else 7))
    for w in near:
        T = get(w)
        if not T: continue
        cl = ', '.join(f'{a.split("_")[-1]} {f3(sum(t.values()))}' for a, t in sorted(T.items()) if a.startswith('outfit')); s += row(w, f3(part(T, lambda a, m: a == 'head' and not isbrow(m) and not islash(m))), f3(part(T, lambda a, m: a.startswith('hair'))), f3(part(T, lambda a, m: a in ('head', 'facehair') and isbrow(m))), f3(part(T, lambda a, m: a in ('head', 'facehair') and islash(m))), f3(part(T, lambda a, m: a == 'body')), cl, *([f3(total(hats[w])) if hats[w] else '-'] if title == 'Near' else []))
t = os.path.join(D + '_test', 'result.json')  # written by contract.py
if os.path.exists(t):
    R = json.load(open(t)); s += '\n## Test of the files\nEvery file was loaded again by `contract.py`. Names: the bones and expressions the game asks for, read from its source. Budget (performance.md, section 16): 250,000 / 60,000 / 25,000 / 10,000 triangles and 16 / 12 / 8 / 6 materials, hat included.\n\n' + row('', 'seconds to make', 'MB: near, lod1, lod2, lod3, hat', 'materials', 'pictures', 'bones, expressions', 'faults') + row(*['---'] * 7)
    for w in near:
        r = R.get(w)
        if not r: continue
        n = [total(near[w]) + total(hats[w])] + [total(l) + int(total(hats[w]) * q) if l else 0 for l, q in zip(lod[w], SHARE)]; over = [f'{a} has {f3(x)} triangles' for a, x, m in zip(('near', 'lod1', 'lod2', 'lod3'), n, (250000, 60000, 25000, 10000)) if x > m] + [f'{a} is drawn in {x} materials' for a, x, m in zip(('near', 'lod1', 'lod2', 'lod3'), [calls(l, hats[w]) if l else 0 for l in [near[w], *lod[w]]], (16, 12, 8, 6)) if x > m]
        s += row(w, r['seconds'], ' / '.join(f'{x:.1f}' for x in r['mb']), r['materials'], r['pictures'], f"{r['bones']}, {r['shapes']}", '; '.join(r['faults'] + over) or 'none')
s += '\n## Pictures\nEach baked piece has three: colour, normal, and roughness with metal.\n\n' + row('piece', 'pixels', 'MB on disk, the three together, over all who wear it') + row(*['---'] * 3); G = {}
for w in pics:
    for n, b, x, y in pics[w]: k = re.sub(r'_(color|normal|orm)$', '', n); k = 'hair' if k == 'hair_' + w else 'hat' if k.startswith('hat') else k.split('_')[-1] if k.startswith('outfit') else 'eyes' if k.startswith('eye') else 'plain colours' if x <= 16 else k; q = G.setdefault(k, {}); q.setdefault(w, [0, set()]); q[w][0] += b; q[w][1].add((x, y))
for k, q in sorted(G.items(), key=lambda a: -max(x[0] for x in a[1].values())): v = [x[0] / 2 ** 20 for x in q.values()]; s += row(k, ', '.join(f'{x} x {y}' for x, y in sorted(set().union(*[x[1] for x in q.values()]), reverse=True)), f'{min(v):.1f} to {max(v):.1f}')
note = os.path.join(ROOT, 'assets-src', 'cast', 'COST_notes.md'); s += '\n' + open(note).read() if os.path.exists(note) else ''
open(os.path.join(ROOT, 'assets-src', 'cast', 'COST.md'), 'w').write(s); print(s)
