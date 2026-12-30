"""Pictures in the shared studio of assets-src/cast/studio.py, in Cycles. First: python pose.py 2048 <ids>. Then
    tools/blender.sh assets-src/characters/portrait.py sheet <out.jpg> <id,id,..> [views] [WxH] [samples]     one row per view
views: any of studio.VIEWS (front three side eye bust chest full ..)"""
import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import pickle; from scene import *; import studio, time
def one(i, views, size, samples):
    s = kit.reset(); studio.setup(s); s.cycles.max_bounces = 5; d = pickle.load(open(os.path.join(TMP, 'cast', i + '.pkl'), 'rb')); stage(d['parts']); fs = []; h = d['head']
    for v in views:
        z, dist, az, up, lens = studio.VIEWS[v]; k = d['height']; keep = studio.VIEWS[v]
        if dist < 2.4 and v not in ('legs', 'shoes', 'hand', 'chest'): studio.VIEWS[v] = ((h[2] + (z - .925) * 1.75 + (.0 if v != 'eye' else .003)) / k, dist, az, up, lens); f = studio.shoot('p_' + i, k, [v], size, samples, out=TMP, head=(h[0], h[1] + .0, 0)) if dist <= 1.61 else studio.shoot('p_' + i, k, [v], size, samples, out=TMP)
        else: studio.VIEWS[v] = (.92 / k, dist + .15, az, up, lens) if v[:4] == 'full' else keep; f = studio.shoot('p_' + i, k, [v], size, samples, out=TMP)
        studio.VIEWS[v] = keep; fs += f
    return fs
if __name__ == '__main__':
    out, who = sys.argv[2], sys.argv[3].split(','); vs = (sys.argv[4] if len(sys.argv) > 4 else 'bust,full').split(','); size = tuple(map(int, (sys.argv[5] if len(sys.argv) > 5 else '300x420').split('x'))); n = int(sys.argv[6]) if len(sys.argv) > 6 else 32; rows = [[] for _ in vs]; from PIL import Image
    for i in who:
        t = time.time()
        for k, v in enumerate(vs): rows[k] += one(i, [v], (size[0], int(size[1] * (1.75 if v[:4] == 'full' else 1))), n)
        print('RENDERED', i, round(time.time() - t), flush=True)
    im = [[Image.open(f).convert('RGB') for f in r] for r in rows]; W = size[0] * len(who); S = Image.new('RGB', (W, sum(r[0].height for r in im))); y = 0
    for r in im: [S.paste(m, (j * size[0], y)) for j, m in enumerate(r)]; y += r[0].height
    q = 92; f = out if os.path.isabs(out) else os.path.join(ROOT, out); S.save(f, quality=q)
    while os.path.getsize(f) > 490000 and q > 60: q -= 4; S.save(f, quality=q)
    print('SHEET', f, os.path.getsize(f) // 1024, 'KB')
