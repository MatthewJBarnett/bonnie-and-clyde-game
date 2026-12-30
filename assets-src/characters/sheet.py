"""The line-up picture from people kept by pose.py, without Blender: python sheet.py <out.jpg> <id,id,..> [width of one person]
Heads above, whole figures below, everybody in the same light. portrait.py makes the same picture in Cycles."""
import sys, pickle; from people import *
def one(i, w):
    d = pickle.load(open(os.path.join(TMP, 'cast', i + '.pkl'), 'rb')); ps = d['parts']; h = d['head']
    for q in ps: q['mat'] = {k: v.astype('f4') if isinstance(v, np.ndarray) else v for k, v in q['mat'].items()}
    floor = part('floor', A([[-1.6, -2, 0], [1.6, -2, 0], [1.6, 2, 0], [-1.6, 2, 0]]), np.array([[0, 1, 2, 3]]), dict(name='floor', col=(.20, .19, .18), r=.9)); k = dict(bg=(.135, .13, .12), sky=.30, key=1.25, exp=.95, spp=14)
    glance('s1_' + i, ps, [(24, 2, h + A(0, .045, -.020), .165)], (0, 0, 0), 1, size=(w, int(w * 1.25)), **k); glance('s2_' + i, ps + [floor], [(20, 4, A(0, 0, .935), 1.02)], (0, 0, 0), 1, size=(w, int(w * 2.0)), lens=135, **k); print('done', i, flush=True)
if __name__ == '__main__':
    out, who = sys.argv[1], sys.argv[2].split(','); w = int(sys.argv[3]) if len(sys.argv) > 3 else 330
    if len(sys.argv) > 4: one(who[0], w); sys.exit()
    import subprocess; from PIL import Image; import quick
    for i in who: subprocess.call([sys.executable, __file__, out, i, str(w), 'one'])
    a, b = w * 5 // 4, w * 2; S = Image.new('RGB', (w * len(who), a + b))
    for k, i in enumerate(who): S.paste(Image.open(os.path.join(quick.OUT, f's1_{i}.png')), (k * w, 0)); S.paste(Image.open(os.path.join(quick.OUT, f's2_{i}.png')), (k * w, a))
    if S.width > 2700: S = S.resize((2700, round(S.height * 2700 / S.width)), Image.LANCZOS)
    f = out if os.path.isabs(out) else os.path.join(ROOT, out); q = 92; S.save(f, quality=q)
    while os.path.getsize(f) > 480000: q -= 3; S.save(f, quality=q)
    print('SHEET', f, S.size, os.path.getsize(f) // 1024, 'KB')
