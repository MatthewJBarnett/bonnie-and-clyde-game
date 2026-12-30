"""python assets-src/materials/build.py <res> <name>... | all | list   (run with /opt/blender/bin/python). Then `index` writes materials.json and catalog.json."""
import sys, os, json, importlib, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import mtl
MODS = [m for m in ('masonry', 'ground', 'wood', 'metal', 'interior', 'fabric', 'decals') if os.path.exists(os.path.join(os.path.dirname(os.path.abspath(__file__)), m + '.py'))]
R = {}
for m in MODS:
    M = importlib.import_module(m)
    for k, f in vars(M).items():
        if callable(f) and getattr(f, '__module__', '') == m and k[0] != '_': R[k] = f
if __name__ == '__main__':
    a = sys.argv[1:]
    if a[0] == 'index':
        root = mtl.OUT; S, C, total = {}, [], 0
        for d, _, fs in sorted(os.walk(root)):
            j = os.path.join(d, os.path.basename(d) + '.json')
            if d == root or not os.path.exists(j): continue
            J = json.load(open(j)); n = J['name']
            for f in fs:                          # leftovers of an older format of the same surface
                if f != n + '.json' and os.path.relpath(os.path.join(d, f), root) not in J['maps'].values(): os.remove(os.path.join(d, f))
            S[n] = J; total += J['mb']; C.append(dict(name=n, file=os.path.relpath(j, root), size=J['size_m'], tris=0, tags=J['tags'], sockets=[], notes=J['notes'], build=f'/opt/blender/bin/python assets-src/materials/build.py 4096 {n}'))
        json.dump(dict(about='Tileable surfaces and decals. size_m: width and height of one tile in metres. Colour is sRGB, everything else linear; normal has green pointing down (DirectX); orm = occlusion, roughness, metal; height is 16 bit, 0..1 covers height_m metres and height_zero is the usual surface level.',
                       normal_format='directx', surfaces=S), open(os.path.join(root, 'materials.json'), 'w'), indent=1)
        open(os.path.join(root, 'catalog.json'), 'w').write('[\n' + ',\n'.join(json.dumps(c) for c in C) + '\n]\n'); print(len(S), 'surfaces', round(total), 'MB'); sys.exit()
    if a[0] == 'list': print(' '.join(R)); sys.exit()
    mtl.N = int(a[0])
    for n in (R if a[1:] == ['all'] else a[1:]):
        t = time.time()
        try: R[n](); print(f'  {time.time() - t:.0f}s', flush=True)
        except Exception as e: import traceback; print('FAILED', n, e); traceback.print_exc()
