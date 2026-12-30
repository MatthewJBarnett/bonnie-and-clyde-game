"""People from the shared CC0 base body (terms: docs/ASSETS.md). Used by the ten playable characters; everybody else may use it too.

person(shape) -> Person: the body in Blender axes (metres, Z up, front -Y, the person's left is +X), feet on the ground, with
  .co (all base vertices, helpers included), .faces/.uvs per group, .joints, .bones (name -> parent, head, tail), .weights (name -> array over all vertices).
The base data (body, shapes, skeleton) is fetched once from github.com/makehumancommunity/makehuman at a fixed commit, into .tmp/. Only its CC0 data is read: no code, clothes, hair, skins or poses.
"""
import json, os, subprocess, numpy as np
ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))
COMMIT = 'a8bc2d54ff0ac92e78ff71431b1023eda42bf482'

def data_dir():
    d = os.environ.get('BC_BASEBODY') or os.path.join(ROOT, '.tmp', 'basebody')
    if not os.path.exists(os.path.join(d, 'makehuman', 'data', '3dobjs', 'base.obj')):
        os.makedirs(d, exist_ok=True); g = lambda *a: subprocess.check_call(['git', '-C', d, *a])
        g('init', '-q'); g('fetch', '-q', '--depth', '1', 'https://github.com/makehumancommunity/makehuman', COMMIT)
        g('checkout', '-q', 'FETCH_HEAD', '--', 'LICENSE.md', 'LICENSE.ASSETS.md', 'makehuman/data/3dobjs', 'makehuman/data/targets', 'makehuman/data/rigs')
    return os.path.join(d, 'makehuman', 'data')

_base = None
def base():
    """raw mesh: vertices (decimetres, Y up, Z forward), uv table, and per group the faces as vertex and uv indices"""
    global _base
    if _base: return _base
    V, T, G, g = [], [], {}, None
    for l in open(os.path.join(data_dir(), '3dobjs', 'base.obj')):
        p = l.split()
        if not p: continue
        if p[0] == 'v': V.append([float(x) for x in p[1:4]])
        elif p[0] == 'vt': T.append([float(x) for x in p[1:3]])
        elif p[0] == 'g': g = p[1]; G.setdefault(g, ([], []))
        elif p[0] == 'f':
            q = [x.split('/') for x in p[1:]]; G[g][0].append([int(x[0]) - 1 for x in q]); G[g][1].append([int(x[1]) - 1 for x in q])
    _base = (np.array(V), np.array(T), G); return _base

_t = {}
def target(name):
    """a shape as a full displacement field, in decimetres"""
    if name not in _t:
        d = np.zeros_like(base()[0]); f = os.path.join(data_dir(), 'targets', name + '.target')
        for l in open(f):
            if l[0] not in '#\n': i, x, y, z = l.split()[:4]; d[int(i)] = float(x), float(y), float(z)
        _t[name] = d
    return _t[name]

def macro(sex='male', age=25, muscle=.5, weight=.5, height=.5, ideal=.5, ancestry=None):
    """the general build. muscle, weight, height, ideal run 0..1 with .5 as the average. age 18..90"""
    out = {}; old = np.clip((age - 25) / 65, 0, 1); ages = {'young': 1 - old, 'old': old}
    tri = lambda v, a, b, c: {a: max(0, 1 - 2 * v), b: 1 - abs(2 * v - 1), c: max(0, 2 * v - 1)}
    mu = tri(muscle, 'minmuscle', 'averagemuscle', 'maxmuscle'); we = tri(weight, 'minweight', 'averageweight', 'maxweight'); he = {'minheight': max(0, 1 - 2 * height), 'maxheight': max(0, 2 * height - 1)}; pr = {'uncommonproportions': max(0, 1 - 2 * ideal), 'idealproportions': max(0, 2 * ideal - 1)}
    add = lambda n, w: w > 1e-4 and out.__setitem__('macrodetails/' + n, w)
    for a, wa in ages.items():
        for r, wr in (ancestry or {'caucasian': 1}).items(): add(f'{r}-{sex}-{a}', wa * wr)
        for m, wm in mu.items():
            for k, wk in we.items():
                w = wa * wm * wk; add(f'universal-{sex}-{a}-{m}-{k}', w)
                for h, wh in he.items(): add(f'height/{sex}-{a}-{m}-{k}-{h}', w * wh)
                for p, wp in pr.items(): add(f'proportions/{sex}-{a}-{m}-{k}-{p}', w * wp)
    return out

def signed(shape):
    """'nose/nose-hump': .4 means nose-hump-incr by .4, -.4 means -decr. 'x/{}-name' does both sides."""
    ends = (('incr', 'decr'), ('up', 'down'), ('out', 'in'), ('forward', 'backward'), ('convex', 'concave'), ('uncompress', 'compress'), ('square', 'round'))
    have = lambda n: os.path.exists(os.path.join(data_dir(), 'targets', n + '.target'))
    for k, w in shape.items():
        for n in ([k.format('l'), k.format('r')] if '{}' in k else [k]):
            if have(n): yield n, w; continue
            for a, b in ends:
                if have(f'{n}-{a}') and have(f'{n}-{b}'): yield (f'{n}-{a}', w) if w > 0 else (f'{n}-{b}', -w); break
            else: raise KeyError(n)

# our skeleton (docs/BLENDER.md) <- the base's. head joint, tail joint, and which base bones give their weights
SIDE = lambda s: s.replace('$', 'L'), lambda s: s.replace('$', 'R')
def bone_table():
    B = [('hips', None, 'spine05.head', 'spine04.head', ['root', 'spine05', 'pelvis.L', 'pelvis.R']), ('spine', 'hips', 'spine04.head', 'spine02.head', ['spine04', 'spine03']),
         ('chest', 'spine', 'spine02.head', 'neck01.head', ['spine02', 'spine01', 'breast.L', 'breast.R']), ('neck', 'chest', 'neck01.head', 'head.head', ['neck01', 'neck02', 'neck03']),
         ('head', 'neck', 'head.head', 'head.tail', ['head', '*']), ('jaw', 'head', 'jaw.head', 'jaw.tail', ['jaw', 'special04', 'oris01', 'oris02', 'oris06.L', 'oris06.R', 'oris07.L', 'oris07.R'] + ['tongue0' + x for x in ('0', '1', '2', '3', '4', '5.L', '5.R', '6.L', '6.R', '7.L', '7.R')])]
    for S, s in (('L', 'l'), ('R', 'r')):
        q = lambda n: f'{n}.{S}'
        B += [('shoulder_' + s, 'chest', q('clavicle') + '.head', q('upperarm01') + '.head', [q('clavicle'), q('shoulder01')]), ('upper_arm_' + s, 'shoulder_' + s, q('upperarm01') + '.head', q('lowerarm01') + '.head', [q('upperarm01'), q('upperarm02')]),
              ('lower_arm_' + s, 'upper_arm_' + s, q('lowerarm01') + '.head', q('wrist') + '.head', [q('lowerarm01'), q('lowerarm02')]), ('hand_' + s, 'lower_arm_' + s, q('wrist') + '.head', q('finger3-1') + '.head', [q('wrist')] + [q(f'metacarpal{i}') for i in (1, 2, 3, 4)]),
              ('upper_leg_' + s, 'hips', q('upperleg01') + '.head', q('lowerleg01') + '.head', [q('upperleg01'), q('upperleg02')]), ('lower_leg_' + s, 'upper_leg_' + s, q('lowerleg01') + '.head', q('foot') + '.head', [q('lowerleg01'), q('lowerleg02')]),
              ('foot_' + s, 'lower_leg_' + s, q('foot') + '.head', q('toe2-1') + '.head', [q('foot')]), ('toe_' + s, 'foot_' + s, q('toe2-1') + '.head', q('toe2-3') + '.tail', [q(f'toe{i}-{j}') for i in (1, 2, 3, 4, 5) for j in (1, 2, 3)]), ('eye_' + s, 'head', q('eye') + '.head', q('eye') + '.tail', [q('eye')])]
        for f in range(5):
            for j in range(3):
                n = (f'thumb{j+1}_{s}' if f == 0 else f'finger{f}_{s}' if j == 0 else f'finger{f}_{j+1}_{s}'); p = f'hand_{s}' if j == 0 else (f'thumb{j}_{s}' if f == 0 else f'finger{f}_{s}' if j == 1 else f'finger{f}_{j}_{s}')
                B.append((n, p, q(f'finger{f+1}-{j+1}') + '.head', q(f'finger{f+1}-{j+1}') + '.tail', [q(f'finger{f+1}-{j+1}')]))
    return B

class Person: pass
def person(build, shape, tall=None, edit=None):
    """build: macro() arguments; shape: signed() face and body shapes; tall: height in metres, scales everything; edit(co)->co: own sculpting, in decimetres, before scaling"""
    V, T, G = base(); co = V.copy()
    for n, w in macro(**build).items(): co += target(n) * w
    for n, w in signed(shape): co += target(n) * w
    if edit: co = edit(co)
    bodyv = np.unique([i for f in G['body'][0] for i in f]); lo, hi = co[bodyv, 1].min(), co[bodyv, 1].max(); k = .1 if not tall else tall / (hi - lo)
    rig = json.load(open(os.path.join(data_dir(), 'rigs', 'default.mhskel'))); wj = json.load(open(os.path.join(data_dir(), 'rigs', 'default_weights.mhw')))['weights']
    p = Person(); p.k = k; p.G, p.T, p.bodyv = G, T, bodyv; tob = lambda c: np.stack([c[..., 0] * k, -c[..., 2] * k, (c[..., 1] - lo) * k], -1); p.tob = tob; p.co = tob(co); p.height = (hi - lo) * k
    J = {n: p.co[i].mean(0) for n, i in rig['joints'].items()}; at = lambda s: J[rig['bones'][s.rsplit('.', 1)[0]][s.rsplit('.', 1)[1]]]
    p.bones, p.weights, used = {}, {}, set(); tab = bone_table()
    for n, par, h, t, src in tab: used |= set(src)
    for n, par, h, t, src in tab:
        src = [s for s in src if s != '*'] + ([b for b in wj if b not in used] if '*' in src else []); w = np.zeros(len(co))
        for s in src:
            if s in wj and len(wj[s]): a = np.array(wj[s]); w[a[:, 0].astype(int)] += a[:, 1]
        p.bones[n] = (par, at(h), at(t)); p.weights[n] = w
    tot = sum(p.weights.values()); tot[tot == 0] = 1
    for n in p.weights: p.weights[n] = p.weights[n] / tot
    return p
