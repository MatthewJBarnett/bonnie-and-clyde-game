"""Does an exported person keep what the game expects? Plain Python: python3 assets-src/cast/contract.py <folder of the ten> [id,id]   writes <folder>_test/result.json; cost.py puts it into COST.md.
Bones and expressions are read from the source of the game, not from a list here. Whoever adds a name there sees at once who lacks it."""
import glob, json, os, re, struct, sys
ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..')); UE = os.path.join(ROOT, 'unreal', 'BonnieClyde')
BONE = re.compile(r'^(hips|spine|chest|neck|head|jaw|hat|weapon|(eye|shoulder|clavicle|upper_arm|lower_arm|forearm|elbow|hand|upper_leg|lower_leg|thigh|calf|knee|foot|toe|ball|thumb\d|finger\d(_\d)?)_[lr])$')
def asked():
    """names of bones and expressions the game uses, with a place where each is used"""
    B, face = {}, open(os.path.join(UE, 'Source', 'BCCharacter', 'Private', 'BCFaceComponent.cpp')).read(); M = re.findall(r'TEXT\("(\w+)"\)', re.search(r'MorphNames\[\] = \{(.*?)\}', face, re.S)[1])
    for f in glob.glob(os.path.join(UE, 'Source', 'BCCharacter', '**', '*.*'), recursive=True) + glob.glob(os.path.join(UE, 'Source', 'BCAI', '**', '*.*'), recursive=True) + [os.path.join(UE, 'Content', 'Python', 'bc', x) for x in ('characters.py', 'people_glb.py')]:
        if f.endswith(('.cpp', '.h', '.py')):
            for q in re.findall(r"""TEXT\("(\w+)"\)""" if not f.endswith('.py') else r"""['"](\w+)['"]""", open(f, errors='replace').read()):
                if BONE.match(q): B.setdefault(q, os.path.basename(f))
    return B, M
def glb(f):
    d = open(f, 'rb').read(); assert d[:4] == b'glTF' and struct.unpack_from('<I', d, 8)[0] == len(d), 'cut off'; n = struct.unpack_from('<I', d, 12)[0]; return json.loads(d[20:20 + n])
def shapes(j, node): return [m for q in j['nodes'] if q.get('name') == node and 'mesh' in q for m in j['meshes'][q['mesh']].get('extras', {}).get('targetNames', [])]

def test(D, who, B, M):
    d = os.path.join(D, who); fault = []; files = [os.path.join(d, 'body.glb')] + [os.path.join(D + '_lod', who, f'lod{i}.glb') for i in (1, 2, 3)] + sorted(glob.glob(os.path.join(d, 'hat_*.glb'))); J = {}
    for f in files:
        try: J[os.path.basename(f)] = glb(f)
        except Exception as e: fault.append(f'{os.path.basename(f)}: {e or type(e).__name__}')
    r = dict(faults=fault, seconds='?', mb=[os.path.getsize(f) / 2 ** 20 if os.path.exists(f) else 0 for f in files], materials=0, pictures=0, bones=0, shapes=0)
    if 'body.glb' not in J: return r
    j = J['body.glb']; first = None; mats = {m['name'] for m in j['materials']} | {m['name'] for n, x in J.items() if n.startswith('hat') for m in x['materials']}; r['materials'] = len(mats); r['pictures'] = sum(len(x.get('images', [])) for x in J.values())
    for n, x in J.items():
        if n.startswith('hat'): continue
        joints = [x['nodes'][i]['name'] for s in x['skins'] for i in s['joints']]; bones = set(joints); lack = sorted(set(B) - bones); lack and fault.append(f'{n} lacks the bones {", ".join(lack)}'); first = first or bones
        if bones != first: fault.append(f'{n} has other bones than body.glb')
        have = set(shapes(x, 'head')); lack = [m for m in M if m not in have]
        if n != 'lod3.glb' and lack: fault.append(f'{n}: head lacks {", ".join(lack)}')
        for a in x['accessors']:
            if any(v != v or abs(v) > 1e6 for v in a.get('max', []) + a.get('min', [])): fault.append(f'{n}: a number that is none'); break
    r['bones'], r['shapes'] = len(first), len([m for m in M if m in set(shapes(j, 'head'))]); used = {}
    for m in j['materials'] + [m for n, x in J.items() if n.startswith('hat') for m in x['materials']]: used[m['name']] = m
    for name, m in used.items():  # baked pieces have three pictures
        p = m.get('pbrMetallicRoughness', {}); has = ('baseColorTexture' in p) + ('normalTexture' in m) + ('metallicRoughnessTexture' in p)
        if name.split('.')[0].startswith(('skin', 'wool', 'cotton', 'silk', 'felt', 'cloth_top', 'cloth_skirt', 'leather_shoes', 'leather_boots', 'leather_belt', 'nylon')) and has < 3: fault.append(f'{name} has {has} of 3 pictures')
        if re.search(r'\.\d{3}$', name): fault.append(f'material with a number at the end: {name}')
    near = {m['name'] for m in j['materials']}
    for n in ('lod1.glb', 'lod2.glb', 'lod3.glb'):
        odd = sorted({m['name'] for m in J[n].get('materials', [])} - near - {'cloth_shell'}) if n in J else []
        if odd: fault.append(f'{n} has materials the near one lacks: {", ".join(odd)}')
    pts = lambda x: {q['name']: sum(x['accessors'][p['attributes']['POSITION']]['count'] for p in x['meshes'][q['mesh']]['primitives']) for q in x['nodes'] if 'mesh' in q}; last = pts(j); pieces = set(last)  # docs/ASSETS.md: the same nodes, fewer points each time, no pictures
    for n in ('lod1.glb', 'lod2.glb', 'lod3.glb'):
        if n not in J: continue
        now = pts(J[n]); odd = sorted(set(now) - pieces); odd and fault.append(f'{n} has pieces the near one lacks: {", ".join(odd)}'); lack = sorted(pieces - set(now)); lack and fault.append(f'{n} lacks {", ".join(lack)}'); same = [a for a in now if now[a] >= last.get(a, 9e9)]; same and fault.append(f'{n} is not lighter in {", ".join(same)}'); last = now
        if J[n].get('images'): fault.append(f'{n} has pictures')
    if shapes(J.get('lod3.glb', dict(nodes=[], meshes=[])), 'head'): fault.append('lod3.glb has expressions')
    return r

if __name__ == '__main__':
    D = os.path.abspath(sys.argv[1]); who = sys.argv[2].split(',') if len(sys.argv) > 2 else sorted(x for x in os.listdir(D) if os.path.isdir(os.path.join(D, x))); T = D + '_test'; os.makedirs(T, exist_ok=True); f = os.path.join(T, 'result.json'); R = json.load(open(f)) if os.path.exists(f) else {}; B, M = asked(); print(len(B), 'bones and', len(M), 'expressions are asked for')
    for w in who:
        R[w] = test(D, w, B, M); t = os.path.join(T, w + '.seconds'); R[w]['seconds'] = int(open(t).read()) if os.path.exists(t) else '?'; load = os.path.join(T, w + '.jpg'); os.path.exists(load) or R[w]['faults'].append('no picture: it did not load again'); print(w, R[w])
    json.dump(R, open(f, 'w'), indent=1); sys.exit(any(r['faults'] for r in R.values()))
