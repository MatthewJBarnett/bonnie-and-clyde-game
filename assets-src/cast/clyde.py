"""Clyde Barrow, 23: face, hair, hands, three-piece suit, fedora.
tools/blender.sh assets-src/cast/clyde.py draft [views]   portraits in shots/blender/clyde.jpg (views: studio.py; HAT=0, MORPH=smile, SIZE, SAMPLES, OUT)
tools/blender.sh assets-src/cast/clyde.py final           textures, skeleton and export to SourceArt/cast/clyde (TEX=.25 for a quick quarter-size run)"""
import sys, os, numpy as np, bpy, kit
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import base, figure as fig, studio, clyde_shape as C
from figure import ss, nrm

class Comb:
    """parted on his left, combed over to the right and back, short round the sides: a West Dallas barber's 1932 cut"""
    def __init__(s, p): s.p = p; s.L = p.L; s.part = .030; s.top = p.height; s.ez = p.L['eye'][2]
    def side(s, R): return np.clip(ss(s.top - .030, s.top - .075, R[:, 2]), 0, 1)
    def density(s, P): return (1 + .8 * ss(.0, -.09, P[:, 1])) * (1 + 1.6 * ss(s.L['ear'][2] + .06, s.L['ear'][2] + .02, P[:, 2]))
    def size(s, R):
        d = s.side(R); low = ss(s.L['ear'][2] + .045, s.L['ear'][2] - .035, R[:, 2]); left = R[:, 0] > s.part; L = .078 * (1 - d) + .034 * d; L = np.where(left, np.minimum(L, .045), L) * (1 - .72 * low); vol = (.0125 * (1 - d) + .0050 * d) * (1 - .75 * low); near = np.exp(-((R[:, 0] - s.part) / .006) ** 2) * (R[:, 1] < .02); return L, np.maximum(vol * (1 - .45 * near), .0011)
    def flow(s, S, N, R, t):
        left = (R[:, 0] > s.part)[:, None]; d = s.side(S)[:, None]; back = ss(-.03, .04, S[:, 1])[:, None]; over = np.array([-1., .62, .15]) * (1 - back) + np.array([-.30, .75, -.75]) * back; down = np.array([0, .85, -.62]) * (1 - back) + np.array([0, .15, -1.]) * back
        lf = np.array([.75, .75, -.25]) * (1 - d) + down * d; rf = over * (1 - d) + down * d; f = np.where(left, lf, rf); wave = np.sin(S[:, 1] * 95 + S[:, 0] * 60)[:, None] * .22; return nrm(f) + wave * np.array([.4, .1, .5])

def head(p, final=False):
    F, TF = p.G['body']; L = fig.landmarks(p); p.hairline = dict(fore=.058, temple=.010, side=.030, nape=.040, burn=.004); A, B = fig.masks(p)
    zc = np.array([p.co[f, 2].mean() for f in F]); xc = np.array([np.abs(p.co[f, 0]).max() for f in F]); hd = np.where((zc > p.height * .842) & (xc < .088))[0]; sel = [F[i] for i in hd]; ts = [TF[i] for i in hd]
    uvs = None
    if final: import finish; ts, uvs = finish.even_uv(p, sel, ts, None)
    o = [fig.piece('head', p, sel, ts, fig.skin('skin_head', C.TONE, beard=.85), 2, fig.MORPHS, dict(mA=A, mB=B), uvs)]; o += fig.eyes(p, 'brown')
    print('ear', L['ear'].round(3), p.eartop.round(3), 'eye', L['eye'].round(3), 'nose', L['nose'].round(3)); surf = fig.Surface(p, sel); dark = kit.material('hair_lash', (.012, .008, .006), .5); bm = kit.material('hair_brow', (.045, .027, .017), .6); hm = fig.hair_material('hair_clyde')
    o.append(fig.lashes(p, dark, .92)); o.append(fig.brows(p, surf, bm, dict(line=[(.0125, .0160, .0026), (.021, .0178, .0030), (.031, .0196, .0026), (.041, .0198, .0019), (.0505, .0160, .0008)], dens=430, long=.0085)))
    o.append(fig.groom('hair_clyde', p, surf, hm, Comb(p))); return o

def body(p):
    """hands and forearms; everything the clothes hide has its own slot, which the game switches off"""
    F, TF = p.G['body']; m = p.isle; big = p.isl['face'][0]; hid = np.ones(len(F), int); hw = sum(p.weights[n] for n in p.weights if n[:4] in ('hand', 'fing', 'thum')); A = np.zeros((len(p.co), 4)); ids = [i for i in range(len(F)) if min(p.co[f, 2].mean() for f in [F[i]]) < p.height * .85 and hw[F[i]].mean() > .02]
    kn = np.zeros(len(p.co))
    for n, (par, h, t) in p.bones.items():
        if n[:4] in ('fing', 'thum'): kn = np.maximum(kn, np.exp(-((p.co - h) ** 2).sum(1) / .011 ** 2) * .8)
    nail = np.zeros(len(p.co)); hand = p.k * 10
    for s_ in 'lr':
        for q in ['thumb3_' + s_] + [f'finger{i}_3_{s_}' for i in (1, 2, 3, 4)]:
            _, h, t = p.bones[q]; d = nrm(t - h); up = p.co[p.weights[q] > .5]; bk = nrm(np.array([(.6 if s_ == 'l' else -.6), 0, .8]) if q[0] == 'f' else np.array([(.2 if s_ == 'l' else -.2), -.85, .5])); bk = nrm(bk - d * (bk @ d)); sd = np.cross(d, bk); L = ((up - h) @ d).max(); v = p.co - h; a = (v @ d - L + .0065 * hand) / (.0062 * hand); b = (v @ sd) / (.0056 * hand); nail = np.maximum(nail, ss(1.15, .75, np.hypot(a, b)) * ss(.0010, .0030, v @ bk) * (p.weights[q] > .5))
    A[:, 1] = kn; A[:, 3] = nail; B = np.zeros((len(p.co), 4)); return fig.piece('body', p, [F[i] for i in ids], [TF[i] for i in ids], fig.skin('skin_hands', C.TONE, beard=0, face=False), 2, None, dict(mA=A, mB=B))

def dressed(p, hat=True):
    import wardrobe as W
    cloth = W.wool('wool_suit', (.030, .026, .024), (.066, .056, .048), ((.20, .18, .15), .0105, .22)); w, o = W.suit(p, cloth, W.cotton('cotton_shirt'), W.silk('silk_tie', (.060, .010, .012), (.17, .12, .070)))
    if hat: o.append(W.fedora(w, W.felt('felt_hat', (.050, .040, .033), (.092, .074, .060)), kit.material('grosgrain_band', (.012, .010, .009), .7)))
    return o

if __name__ == '__main__':
    a = sys.argv[1:] + ['draft', 'front,three,side'][len(sys.argv) - 1:]; views = a[1].split(','); env = os.environ.get
    s = kit.reset(); studio.setup(s); p = base.person(C.BUILD, C.SHAPE, C.TALL, getattr(C, 'edit', None)); fig.landmarks(p); parts = head(p, a[0] == 'final')
    if env('BARE') is None: parts += [body(p)] + dressed(p, env('HAT', '1') == '1')
    if a[0] == 'final':
        import finish; by = {o.name: o for o in parts}; hat = by.pop('hat_fedora'); extra = [by.pop(n) for n in list(by) if n.startswith(('eye', 'lashes', 'hair_brows'))]; by['_with_head'] = extra
        finish.export('clyde', p, by, {'hat_fedora': hat}, float(env('TEX', 1))); sys.exit()
    print('tris', kit.tris(parts), {o.name: kit.tris([o]) for o in parts})
    for o in parts:
        for k in (o.data.shape_keys.key_blocks if o.data.shape_keys else []): k.value = float(k.name in env('MORPH', '').split(','))
        if o.name == 'hair_clyde' and env('HAIR') == '0': o.hide_render = True
    fs = studio.shoot('clyde', p.height, views, size=tuple(map(int, env('SIZE', '460x560').split('x'))), samples=int(env('SAMPLES', 20)), head=(0, -.07, 0)); studio.sheet(fs, os.path.join(kit.ROOT, 'shots', 'blender', env('OUT', 'clyde') + '.jpg'))
