"""Heads, eyes, skin and hair on the shared body (base.py). Everything visible here is ours: skin, eyes, lashes, brows and hair.
Strands are rebuilt from the deformed face for each expression, so they always follow it."""
import bpy, math, numpy as np, kit, base
from mathutils import Vector
from mathutils.bvhtree import BVHTree
ss = lambda a, b, x: (lambda t: t * t * (3 - 2 * t))(np.clip((np.asarray(x, float) - a) / (b - a), 0, 1))
nrm = lambda v: v / np.maximum(np.linalg.norm(v, axis=-1, keepdims=True), 1e-12)
X = 'expression/units/caucasian/'
MORPHS = {  # the first nine are those BCFaceComponent uses; the last four are for fear and grief, a real smile or distrust, irony
 'blink': {X + 'eye-left-closure': 1, X + 'eye-right-closure': 1}, 'smile': {X + 'mouth-corner-puller': .85, X + 'mouth-elevation': .12, X + 'eye-left-slit': .25, X + 'eye-right-slit': .25},
 'frown': {X + 'mouth-depression': .8, X + 'eyebrows-left-inner-up': .25, X + 'eyebrows-right-inner-up': .25}, 'brow_up': {X + 'eyebrows-left-up': .7, X + 'eyebrows-right-up': .7},
 'brow_down': {X + 'eyebrows-left-down': .7, X + 'eyebrows-right-down': .7, X + 'nose-compression': .3}, 'eyes_wide': {X + 'eye-left-opened-up': .9, X + 'eye-right-opened-up': .9},
 'jaw_open': {X + 'mouth-open': .72}, 'lips_round': {X + 'mouth-pursing': .7, X + 'mouth-protusion': .4}, 'lips_wide': {X + 'mouth-retraction': .8, X + 'mouth-part-later': .4},
 'brow_sad': {X + 'eyebrows-left-inner-up': .9, X + 'eyebrows-right-inner-up': .9, X + 'eyebrows-left-down': .12, X + 'eyebrows-right-down': .12}, 'lids_narrow': {X + 'eye-left-slit|rise': .95, X + 'eye-right-slit|rise': .95, X + 'eye-left-slit': .10, X + 'eye-right-slit': .10},
 'mouth_corner_l': {X + 'mouth-corner-puller|l': .75, X + 'eye-left-slit': .12}, 'mouth_corner_r': {X + 'mouth-corner-puller|r': .75, X + 'eye-right-slit': .12}}  # name|l or |r: that side of the face alone; |rise: only what goes up, here the lower lids

def linear_delta(p, names):
    side = lambda n: (base.target(n.split('|')[0])[:, 1:2] > 0) * 1. if n.endswith('|rise') else ss(-.10, .16, base.base()[0][:, 0] * (1 if n.endswith('|l') else -1))[:, None] if '|' in n else 1.; d = sum(base.target(n.split('|')[0]) * side(n) * w for n, w in names.items()) * p.k; d = np.stack([d[:, 0], -d[:, 2], d[:, 1]], 1); return d + shut(p, d) if names is MORPHS['blink'] and hasattr(p, 'lidring') else d

def shut(p, d):
    """larger eyes do not close all the way with the common blink: what is missing between the edges of the lids, three parts from above, one from below"""
    c = p.co + d; out = np.zeros_like(c)
    for sg in (1, -1):
        q = np.where((p.lidring == 2) & (p.co[:, 0] * sg > 0))[0]; mid = np.median(p.co[q, 2]); line = lambda i: (lambda j: np.interp(xs, c[j, 0], c[j, 2]))(i[np.argsort(c[i, 0])]); xs = np.linspace(c[q, 0].min(), c[q, 0].max(), 25)
        need = np.clip(line(q[p.co[q, 2] > mid]) - line(q[p.co[q, 2] <= mid]) + .0005, 0, .004) * np.sin(np.linspace(0, np.pi, 25)) ** .4; near = np.where((p.lidring <= 9) & (p.co[:, 0] * sg > 0))[0]; w = np.exp(-(np.maximum(p.lidring[near] - 2, 0) / 3.) ** 2) * np.interp(c[near, 0], xs, need, 0, 0); out[near, 2] = np.where(p.co[near, 2] > mid, -.75, .25) * w
    return out

# ---------------------------------------------------------------- landmarks and paint masks, one value per base vertex
def landmarks(p):
    """finds eyes, nose, mouth, chin, ears and the loops round lips and lids"""
    F, TF = p.G['body']; par = np.arange(len(p.T))
    def find(a):
        while par[a] != a: par[a] = par[par[a]]; a = par[a]
        return a
    for t in TF:
        for k in t[1:]: par[find(k)] = find(t[0])
    p.isle = np.array([find(t[0]) for t in TF]); info = {}
    for r in set(p.isle.tolist()):
        fs = np.where(p.isle == r)[0]; v = np.unique([i for f in fs for i in F[f]]); info[r] = (fs, v, p.co[v].min(0), p.co[v].max(0))
    face = max((r for r in info if info[r][3][2] > p.height * .99), key=lambda r: len(info[r][0])); mouth = next(r for r in info if 350 < len(info[r][0]) < 450); sock = [r for r in info if 250 < len(info[r][0]) < 330]
    p.isl = dict(face=info[face], mouth=info[mouth], sockets=[info[r] for r in sock]); fv = set(info[face][1].tolist()); nb = {}
    for f in info[face][0]:
        for a, b in zip(F[f], F[f][1:] + F[f][:1]): nb.setdefault(a, set()).add(b); nb.setdefault(b, set()).add(a)
    def rings(seed, n):
        d = np.full(len(p.co), 99); fr = [i for i in seed if i in fv]; d[fr] = 0
        for r in range(1, n):
            fr = [j for i in fr for j in nb[i] if d[j] == 99]; d[fr] = r
        return d
    p.lipring = rings(info[mouth][1], 14); p.lidring = rings([i for r in sock for i in info[r][1]], 10)
    m = p.co[p.lipring == 3]; L = {'mouth': m.mean(0), 'mouthw': np.ptp(p.co[p.lipring <= 6][:, 0]) / 2, 'eye': p.bones['eye_l'][1]}
    c = p.co[info[face][1]]; q = c[(np.abs(c[:, 0]) < .004) & (c[:, 2] > L['mouth'][2] + .012) & (c[:, 2] < L['eye'][2])]; L['nose'] = q[q[:, 1].argmin()]
    e = np.linalg.norm(base.target('ears/l-ear-wing-incr') + base.target('ears/r-ear-wing-incr'), axis=1); p.ear = (e > e.max() * .004) * 1.; q = p.co[(p.ear > .08) & (p.co[:, 0] > 0) & (p.co[:, 2] > 0)]; L['ear'] = (q.max(0) + q.min(0)) / 2; p.eartop = q[:, 2].max(); L['chin'] = c[(np.abs(c[:, 0]) < .004) & (c[:, 2] < L['mouth'][2] - .02)]; L['chin'] = L['chin'][L['chin'][:, 1].argmin()]
    p.L = L; return L

def lid_edges(p, P):
    """how near each point lies to the edge of the upper and of the lower lid, 1 on the edge itself: the root line of the lashes, and the moist pink rim"""
    out = [np.zeros(len(P)), np.zeros(len(P))]; k = p.height / 1.68
    for sg in (1, -1):
        q = p.co[(p.lidring == 0) & (p.co[:, 0] * sg > 0)]; q = q[q[:, 1] < p.L['eye'][1]]; mid = (q[:, 2].max() + q[:, 2].min()) / 2; near = np.linalg.norm(P - q.mean(0), axis=1) < .03
        for i, e in enumerate((q[q[:, 2] > mid], q[q[:, 2] <= mid])):
            d = np.full(len(P), 9.); d[near] = np.linalg.norm(P[near][:, None] - e[None], axis=2).min(1); out[i] = np.maximum(out[i], ss(.0026 * k, .0009 * k, d))
    return out

def close_lips(p):
    """brings the lower lip up to the upper one along the whole mouth: shapes for thin or crooked lips leave gaps, most of all at the corners"""
    d = linear_delta(p, {X + 'mouth-open': 1})[:, 2]; M = p.L['mouth']; near = p.lipring <= 9; side = np.interp(np.abs(p.co[:, 0]), [0, p.L['mouthw'] * .7, p.L['mouthw'] * 1.05], [-.0025, -.0012, -.0003]); low = near & (d < side * p.k * 10); up = near & ~low & (np.abs(p.co[:, 0]) < p.L['mouthw'] * 1.15); c = p.co; w = p.L['mouthw']; xs = np.linspace(-w * 1.02, w * 1.02, 41); front = c[near & (p.lipring > 2), 1].min(); gap = np.zeros(41); zl = np.zeros(41)
    for i, x in enumerate(xs):
        n = (np.abs(c[:, 0] - x) < .0024) & (p.lipring >= 1) & (p.lipring <= 6); a, b = c[up & n, 2], c[low & n, 2]; gap[i], zl[i] = (a.min() - b.max(), b.max()) if len(a) and len(b) else (np.nan, np.nan)
    ok = ~np.isnan(gap)
    if ok.sum() < 8: return
    gap, zl = (np.interp(xs, xs[ok], v[ok]) for v in (gap, zl)); shift = np.maximum(gap + .0006, 0); shift = np.convolve(np.pad(shift, 2, 'edge'), [.1, .2, .4, .2, .1], 'valid'); s, z0 = np.interp(c[:, 0], xs, shift), np.interp(c[:, 0], xs, zl); k = low * np.exp(-(np.maximum(z0 - c[:, 2], 0) / .0085) ** 2); p.co = c + np.stack([0 * s, 0 * s, s * k], 1); c = p.co
    # the corners are small rings of points: pinch them shut on the line where the lips meet
    seam = np.interp(c[:, 0], xs, np.convolve(np.pad(zl + shift, 3, 'edge'), np.ones(7) / 7, 'valid')); r = np.abs(c[:, 0]) / w; seam = seam - .0021 * (p.k * 10) * ss(.35, 1., r); tight = ss(-.05, .30, r) * np.clip((6.5 - p.lipring) / 3.5, 0, 1) * near; inside = np.zeros(len(c), bool); inside[p.isl['mouth'][1]] = True; tight = np.where(inside & (c[:, 1] < M[1] + .010) & (np.abs(c[:, 2] - seam) < .006), np.maximum(tight, ss(-.05, .30, r)), tight); p.co = c + np.stack([0 * r, 0 * r, (seam - c[:, 2]) * .97 * tight], 1)
    print('lips closed by up to', round(float(shift.max()) * 1000, 2), 'mm')

def clear_eyes(p, gap=.0010):
    """the lids and the skin round them always lie in front of the eyeball (same place as in eyes())"""
    for side, sg in (('l', 1), ('r', -1)):
        h = p.co[np.unique(np.array(p.G[f'helper-{side}-eye'][0]))]; c = np.array([(h[:, 0].max() + h[:, 0].min()) / 2, h[:, 1].min() + .0139 + .0009, (h[:, 2].max() + h[:, 2].min()) / 2]); v = p.co - c; r = np.linalg.norm(v, axis=1); over = gap + .0007 * ss(.0, .004, v[:, 2]); k = (p.lidring >= 1) & (p.lidring <= 12) & (p.co[:, 0] * sg > 0) & (r < .0139 + over) & (v[:, 1] < .004)
        if k.any(): p.co[k] = c + v[k] / r[k, None] * (.0139 + over[k, None]); print('eye', side, 'covered at', int(k.sum()), 'points')

def masks(p):
    L = p.L; c = p.co; ax = np.abs(c[:, 0]); g = lambda q, r: np.exp(-((ax - abs(q[0])) ** 2 + (c[:, 1] - q[1]) ** 2 + (c[:, 2] - q[2]) ** 2) / r ** 2); mz = L['mouth'][2]; ez = L['eye'][2]; front = ss(.0, -.04, c[:, 1])
    lower = linear_delta(p, {X + 'mouth-open': 1})[:, 2] < np.interp(ax, [0, L['mouthw'] * .7, L['mouthw'] * 1.05], [-.0025, -.0012, -.0003]) * p.k * 10; ring = np.where(p.lipring < 90, p.lipring, 99)
    p.lipzones = np.stack([np.interp(ring, [0, 2, 4], [1., .7, 0]), np.interp(ring, [6, 7, 8], [1., .7, 0]) * ~lower, 0 * ax, 0 * ax], 1)  # where the lips meet; the upper lip, which lies in shade
    lip = np.interp(ring, [5, 6, 7, 8], [1., 1., .72, 0]) * (1 - .75 * ss(.74, 1.02, ax / L['mouthw'])); inner = np.zeros(len(c)); inner[p.isl['mouth'][1]] = 1; inner[p.lipring <= 6] = 0; lip = np.maximum(lip, inner)
    cheek = np.array([L['eye'][0] * 1.45, L['eye'][1] + .008, (mz * .45 + ez * .55)]); red = .60 * g(L['nose'], .013) + .45 * g(cheek, .024) + .5 * p.ear + .35 * g(L['chin'], .016) + .25 * g(L['mouth'] + [0, 0, .018], .02)
    xe = L['ear'][0]; line = mz + .014 + np.clip(ax / xe, 0, 1.1) ** 2.2 * (L['ear'][2] - mz - .004); beard = ss(line + .001, line - .024, c[:, 2]) * ss(mz - .100, mz - .060, c[:, 2]) * ss(L['ear'][1] + .012, L['ear'][1] - .012, c[:, 1]) * (1 - lip)
    nb = L['nose'][2] - .010; beard = np.maximum(beard * (1 - .5 * g(L['mouth'] + [.034, .01, .004], .012)), ss(nb + .002, nb - .004, c[:, 2]) * ss(L['mouthw'] * 1.12, L['mouthw'] * .8, ax) * (c[:, 2] > mz) * (1 - lip) * front)
    lid = np.maximum(g(L['eye'] + [0, -.012, -.010], .012) * .8, np.clip(1 - p.lidring / 6, 0, 1) * (p.lidring < 90)) ; oil = np.maximum(g(np.array([L['eye'][0] * 1.35, L['eye'][1] - .004, ez - .020]), .013) * .75, g(L['nose'] + [0, .01, .012], .022), .7 * np.exp(-((ax / .04) ** 2 + ((c[:, 2] - ez - .05) / .03) ** 2)) * front)
    # zones for blood, sun and shadow (after assets-src/characters/skin.py): nose and wings, cheeks, what the sun reaches, under the eyes
    al = p.k * 10; wing = g(L['nose'] + [.0145 * al, .014 * al, -.004 * al], .0070 * al); nz = np.clip(g(L['nose'] + [0, .004, .001], .0135 * al) + .7 * g(L['nose'] + [0, .012 * al, .020 * al], .012 * al) + 1.1 * wing, 0, 1); ch = np.clip(g(np.array([L['eye'][0] * 1.20, L['eye'][1] + .002, ez - .028 * al]), .020 * al) + .18 * g(np.array([L['eye'][0] * 1.8, L['eye'][1] + .018, ez - .022 * al]), .02 * al), 0, 1)
    fore = ss(ez + .020 * al, ez + .036 * al, c[:, 2]) * front; hatline = ss(ez + .046 * al, ez + .053 * al, c[:, 2] + .002 * np.sin(ax * 90)) * front; und = np.exp(-(((ax - L['eye'][0] + .003 * al) / (.014 * al)) ** 2 + ((c[:, 2] - ez + .0125 * al) / (.0052 * al)) ** 2)) * front
    out = np.clip(.40 + .45 * fore + .60 * nz + .60 * ch + .40 * g(L['chin'], .018) + .4 * p.ear - .35 * lid - .25 * und - .75 * hatline * (0 if getattr(p, 'who', '') in ('blanche', 'bonnie') else 1), 0, 1); p.zones = np.stack([nz, ch, out, und], 1)
    cor = np.exp(-(((ax - L['mouthw'] * 1.10) / .0075) ** 2 + ((c[:, 2] - mz + .001) / .0085) ** 2)) * front  # the little ridge beside the corner of the mouth is dry: shining, it draws a bright line
    A = np.stack([lip, red, beard, lid], 1); B = np.stack([scalp(p, c), .5 + .5 * np.clip(oil, 0, 1) * (1 - cor) - .5 * cor, inner, p.ear], 1); return np.clip(A, 0, 1), np.clip(B, 0, 1)

def hairline(p, c):
    """how far above the edge of the hair a point lies, metres. The edge runs round the head by the angle seen from above (0 front, 90 the ear): a small peak in the middle,
    back at the temples, forward again to a point behind the end of the brow, and from there down the front of the ear. Never straight, never the same on both sides."""
    L = p.L; H = p.hairline; k = p.height / 1.68; ez = L['eye'][2]; ear = L['ear']; x, y = c[:, 0], c[:, 1]; a = np.degrees(np.arctan2(np.abs(x), -(y - ear[1] + .020 * k))); f = H['fore']; t = H['temple'] + .004
    A_ = [0, 9, 20, 31, 39, 47, 54, 60, 66, 73, 81, 89]; Z_ = [f - .0035, f - .001, f + .25 * t, f + .85 * t, f + t, f + .35 * t, .043 * k, .029 * k, .017 * k, .006 * k, -.006 * k, ear[2] - ez - H['burn'] - .004]
    g = np.linspace(0, 89, 90); q = np.interp(g, A_, Z_); q = np.convolve(np.pad(q, 4, 'edge'), np.array([1, 2, 3, 4, 5, 4, 3, 2, 1]) / 25, 'valid'); w = np.where(x > 0, 1., -1.)
    return c[:, 2] - ez - np.interp(a, g, q) + .0021 * np.sin(x * 210 + w) * np.sin(c[:, 2] * 260 + 2 * w) + .0016 * np.sin(x * 520 + 1) * np.sin(y * 410 + 1) + .0011 * np.sin(np.abs(x) * 1130 + y * 900)

def scalp(p, c, off=0.):
    """1 where hair grows: hairline, sideburns, round the ears, nape. It thins out over a centimetre, as real hair does."""
    L = p.L; ear = L['ear']; H = p.hairline; top = p.eartop; y = c[:, 1]; z = c[:, 2] + .0022 * np.sin(np.abs(c[:, 0]) * 520) * np.sin(y * 410 + 1); yb = ear[1] - .012
    f = ss(-.004, .010, hairline(p, c)) * ss(yb + .010, yb + .002, y); over = ss(top + .002, top + .008, z) * ss(yb - .003, yb + .003, y); back = ss(ear[1] + .012, ear[1] + .018, y) * ss(ear[2] - H['nape'] - .014, ear[2] - H['nape'] + .010, z)
    return np.maximum.reduce([f, over, back]) * (1 - (p.ear if len(c) == len(p.ear) else 0))

# ---------------------------------------------------------------- shader helper
class NT:
    def __init__(s, name):
        s.m = kit.material(name); s.t = s.m.node_tree; s.b = kit.principled(s.m); s.out = next(n for n in s.t.nodes if n.type == 'OUTPUT_MATERIAL')
    def n(s, kind, out=0, props={}, **inp):
        n = s.t.nodes.new('ShaderNode' + kind)
        for k, v in props.items(): setattr(n, k, v)
        for k, v in inp.items(): s.set(n.inputs[int(k[1:])] if k[0] == 'i' and k[1:].isdigit() else n.inputs[k.replace('_', ' ')], v)
        return n.outputs[out]
    def set(s, sock, v):
        if hasattr(v, 'is_output'): s.t.links.new(v, sock)
        elif sock.type == 'RGBA': sock.default_value = (*v, 1) if hasattr(v, '__len__') and len(v) == 3 else v if hasattr(v, '__len__') else (v, v, v, 1)
        else: sock.default_value = v
    def attr(s, n): a = s.t.nodes.new('ShaderNodeAttribute'); a.attribute_name = n; r = s.t.nodes.new('ShaderNodeSeparateXYZ'); s.set(r.inputs[0], a.outputs[1]); return [r.outputs[i] for i in range(3)] + [a.outputs[3]]
    def math(s, op, a, b=0., c=0.): return s.n('Math', 0, dict(operation=op), i0=a, i1=b, i2=c)
    def mul(s, a, b): return s.math('MULTIPLY', a, b)
    def add(s, a, b): return s.math('ADD', a, b)
    def ramp(s, v, a, b, lo=0., hi=1.): return s.n('MapRange', 0, dict(interpolation_type='SMOOTHSTEP'), Value=v, From_Min=a, From_Max=b, To_Min=lo, To_Max=hi)
    def mix(s, f, a, b, mode='MIX'):
        n = s.t.nodes.new('ShaderNodeMix'); n.data_type = 'RGBA'; n.blend_type = mode; s.set(n.inputs[0], f); s.set(n.inputs[6], a); s.set(n.inputs[7], b); return n.outputs[2]
    def pos(s, sc=(1, 1, 1)): return s.n('Mapping', 0, Vector=s.n('Attribute', 1, dict(attribute_name='rest')), Scale=sc)
    def noise(s, scale, detail=3., rough=.55, sc=(1, 1, 1), dist=0.): return s.n('TexNoise', 0, Vector=s.pos(sc), Scale=scale, Detail=detail, Roughness=rough, Distortion=dist)
    def voro(s, scale, sc=(1, 1, 1), feature='F1', out=0, rnd=1.): return s.n('TexVoronoi', out, dict(feature=feature), Vector=s.pos(sc), Scale=scale, Randomness=rnd)
    def put(s, **k):
        for a, v in k.items(): s.set(s.b.inputs[a.replace('_', ' ')], v)
        return s.m

def skin(name, tone=(.50, .285, .195), stubble=(.055, .048, .045), beard=.5, sun=.35, face=True, lips=None, hairc=None, browc=None, blotch=None, freckles=0., age=0.):
    """tone: linear colour of the cheek. Pores, fine creases, blotches, capillaries, shaved beard, lips; oil on nose and forehead."""
    s = NT(name); lip, red, brd, lid = s.attr('mA'); sc, oil, inner, ear = s.attr('mB'); nz, chk, out, und = s.attr('mC'); deep, lashl, rim_, lidu = s.attr('mD'); meet, upl = s.attr('mE')[:2]; M_ = s.mul; P_ = s.add; dev = lambda n, k: M_(P_(n, -.5), k * 1.15); clip = lambda v, a=0., b=1.: s.n('Clamp', 0, Value=v, Min=a, Max=b)
    # the same skin as the townspeople's (assets-src/characters/skin.py): melanin and blood as two absorbing layers over one pale ground
    G = np.array([.665, .535, .430]); mel0 = float(np.clip(np.log(.500 / tone[1]) / .82, .05, 3.5)); dk = min(1., mel0 / 2.2); km = np.array([.50, .82, 1.12]) * (1 - dk) + np.array([.60, .79, .93]) * dk; kh = np.array([.10, .68, .56]) * .95; T = G * np.exp(-mel0 * km - .29 * (1 - .45 * dk) * kh); t = lambda *k: tuple(np.clip(T * k, 0, 1))
    n0, n1, n2, n3, n4 = s.noise(24, 3, .5), s.noise(62, 4), s.noise(220, 3, .6), s.noise(600, 2, .5), s.noise(1400, 1, .5); bt = blotch or (.75 if beard else .55)
    if not face: nz, chk, out, und, meet, upl, deep = 0., M_(red, .5), .45, 0., 0., 0., 0.
    skin_ = P_(1., M_(lip, -1.)); uneven = P_(P_(dev(n1, .16 * bt), dev(n2, .34 * bt)), P_(dev(n3, .16), dev(n4, .10)))
    mel = P_(P_(mel0 * (1 + 0.), M_(uneven, .55 + .45 * mel0)), M_(M_(P_(out, -.40), sun), P_(.40, P_(dev(n1, .35 * bt), dev(n2, .7 * bt))))); mel = P_(mel, P_(M_(und, .10), M_(lid, .06 + .20 * dk)))
    patch = clip(P_(P_(.95, dev(n2, 2.0 * bt)), P_(dev(n1, 1.5 * bt), dev(n3, .8))), .2, 1.9)
    hem = P_(P_(.29, P_(P_(dev(n1, .16 * bt), dev(n2, .42 * bt)), P_(dev(n3, .24), dev(n4, .14)))), P_(M_(M_(chk, patch), .26 + .20 * sun), M_(M_(nz, P_(.85, dev(n2, 1.6 * bt))), .22 + .17 * sun)))
    hem = P_(hem, P_(P_(M_(ear, P_(.40, dev(n2, .55))), M_(red, .08)), P_(M_(lid, .20), P_(M_(und, .12), M_(deep, .08))))); net = s.ramp(s.math('ABSOLUTE', P_(s.noise(420, 2, .5), -.5)), .030, .0); hem = P_(hem, M_(M_(M_(net, clip(P_(.35, dev(n1, 2.4)))), P_(.5, P_(chk, nz))), .11)); hem = M_(P_(hem, M_(lip, (.36 if beard else .52) * (1 - .3 * age))), 1 - .45 * dk); mel = P_(mel, M_(lip, .06 + .12 * dk))
    ab = lambda i: M_(float(G[i]), s.math('EXPONENT', P_(M_(mel, -float(km[i])), M_(hem, -float(kh[i]))))); c = s.n('CombineXYZ', 0, X=ab(0), Y=ab(1), Z=ab(2)); c = s.mix(M_(und, .30 * (1 - .5 * dk)), c, s.mix(1., c, (.90, .90, .97), 'MULTIPLY')); c = s.mix(M_(deep, .20), c, s.mix(1., c, (.80, .66, .62), 'MULTIPLY'))
    if not face: c = s.mix(s.mul(lid, .9), c, t(1.22, 1.02, .98))
    fk = s.mul(s.ramp(s.voro(300), .20, .08), s.ramp(s.noise(35, 2), .50, .66)); c = s.mix(M_(M_(fk, skin_), sun * .8), c, t(.66, .48, .36))
    if freckles: f2 = s.add(s.mul(s.ramp(s.voro(330), .34, .20), s.ramp(s.noise(60, 2), .40, .54)), s.mul(s.ramp(s.voro(520), .30, .16), s.ramp(s.noise(80, 2), .42, .56))); where = s.n('Clamp', 0, Value=P_(M_(nz, .75), M_(chk, 1.05)), Min=0., Max=1.); c = s.mix(M_(M_(f2, where), freckles), c, t(.56, .37, .26))
    mole = s.mul(s.ramp(s.voro(38), .055, .035), s.ramp(s.noise(17, 1), .60, .64)); c = s.mix(M_(M_(mole, skin_), .75), c, t(.30, .18, .14))
    spot = s.mul(s.ramp(s.voro(75), .10, .05), s.ramp(s.noise(23, 1), .57, .61)); c = s.mix(M_(M_(spot, skin_), .45), c, t(1.0, .52, .44))  # a few small blemishes
    hs = s.voro(2350, rnd=1.); hair = s.mul(s.ramp(hs, .42, .12), s.ramp(s.noise(700, 3, .7), .34, .62)); sb = s.mul(brd, beard); c = s.mix(s.mul(sb, .44), c, t(.72, .74, .78)); c = s.mix(s.mul(s.mul(sb, hair), .85), c, stubble)  # the shade of a shaved beard is hardly a colour: single hairs under the skin
    c = s.mix(s.mul(s.ramp(P_(sc, dev(n3, .85)), .30, 1.15), .86), c, tuple(np.array(hairc or stubble) * .8)); crack = s.ramp(s.math('ABSOLUTE', P_(s.noise(620, 2, .5, (1., .10, .12), .4), -.5)), .055, .0)
    if lips: pig = s.ramp(P_(lip, dev(n3, .8)), .25, 1.); c = s.mix(M_(M_(pig, P_(.72, P_(dev(n2, .5), M_(crack, -.14)))), .85), c, tuple(np.array(lips) * 1.12))
    if face: c = s.mix(M_(M_(lip, crack), .13), c, s.mix(1., c, (.72, .55, .55), 'MULTIPLY'))
    c = s.mix(inner, c, (.22, .045, .04));
    if face: c = s.mix(M_(upl, .75), c, s.mix(1., c, (.84, .76, .78), 'MULTIPLY')); c = s.mix(M_(meet, .80), c, s.mix(1., c, (.34, .22, .22), 'MULTIPLY'))
    if face: c = s.mix(M_(lidu, .85), c, s.mix(1., c, (.83, .68, .66), 'MULTIPLY')); c = s.mix(M_(M_(lidu, net), .38 * (1 - dk)), c, t(.70, .40, .46))  # the thin skin of the upper lid: blood and small veins show; most of it is hidden until the eye closes
    if face and browc: br, mo = s.attr('mF')[:2]; hairs = s.ramp(s.noise(620, 3, .7, (.55, 1., 1.6)), .30, .62, .35, 1.); c = s.mix(M_(P_(M_(br, .62), M_(mo, .55)), hairs), c, tuple(np.array(browc) * 1.1))  # what lies under the hairs, and all there is of them from five metres
    c = s.mix(M_(lashl, .72), c, t(.16, .10, .09)) if face else c; c = s.mix(M_(rim_, .22), c, t(.92, .52, .48)) if face else c
    rough = s.add(s.ramp(s.noise(160, 3), .3, .7, .40, .60), s.add(s.mul(oil, -.34), .17) if face else 0.); rough = s.add(rough, s.mul(s.ramp(s.noise(620, 3, .7), .35, .65), -.04)); rough = s.add(rough, M_(P_(lip, M_(upl, -1.)), -.17)) if face else rough;  # only the lower lip is wet
    rough = s.mix(inner, rough, .18); rough = rough if face else s.mix(lid, rough, .28)
    pore = s.ramp(s.voro(1150), .05, .42); fine = s.voro(1700, (1, 1.5, .8), 'DISTANCE_TO_EDGE'); fine = s.ramp(fine, 0, .10); mid = s.noise(700, 3, .6); crease = s.noise(520, 2, .5, (1.6, 1.6, .22)) if not face else s.noise(150, 3, .6, (.5, .5, 2.2))
    big = s.ramp(s.voro(820), .04, .40); reg = s.n('Clamp', 0, Value=P_(nz, M_(chk, .55)), Min=0., Max=1.) if face else 0.
    h = s.add(s.add(s.mul(pore, .34), s.mul(fine, .20)), s.add(s.mul(mid, .50), s.mul(crease, .45))); h = s.add(h, M_(M_(big, reg), .95)); h = s.mix(M_(lid, .6), h, M_(h, .35)) if face else s.mix(lid, h, M_(h, .06)); h = s.mix(lidu, h, P_(M_(h, .10), M_(s.noise(300, 3, .6, (.40, .40, 2.6)), .55))) if face else h; lips = s.add(s.mul(s.noise(300, 4, .65, (1.5, .35, .45)), .95), s.mul(s.noise(900, 2), .35)); h = s.mix(lip, h, P_(lips, M_(crack, -.45))); h = s.add(h, s.mul(s.mul(sb, hair), .35))
    c = s.mix(s.mul(s.ramp(pore, .75, .05), .30), c, s.mix(1., c, (.74, .60, .54), 'MULTIPLY')); c = s.mix(M_(s.ramp(big, .6, .05), M_(reg, .55)), c, s.mix(1., c, (.70, .52, .46), 'MULTIPLY')); c = s.mix(s.mul(s.ramp(fine, .5, 0), .10), c, t(.72, .58, .52)); 
    if age: wr = [s.ramp(s.voro(k, v, 'DISTANCE_TO_EDGE'), 0, .09) for k, v in ((330, (1., 1., .42)), (420, (.5, .5, 1.)))]; on = M_(M_(s.n('Clamp', 0, Value=P_(chk, M_(out, .55)), Min=0., Max=1.), P_(1., M_(lip, -1.))), age); h = P_(h, M_(P_(wr[0], M_(wr[1], .7)), M_(on, .50))); c = s.mix(M_(s.ramp(s.math('MINIMUM', wr[0], wr[1]), .6, 0), M_(on, .10)), c, t(.74, .56, .50))
    bump = s.n('Bump', 0, Strength=1., Distance=.0009, Height=h)
    return s.put(Base_Color=c, Roughness=rough, Normal=bump, Specular_IOR_Level=.5, Subsurface_Weight=1., Subsurface_Radius=(1., .42, .25), Subsurface_Scale=.0012 if face else .0011)

# ---------------------------------------------------------------- mesh building with weights and expressions
def set_attr(me, name, data):
    d = np.asarray(data, 'f4')
    if d.shape[1] == 3: a = me.attributes.new(name, 'FLOAT_VECTOR', 'POINT'); a.data.foreach_set('vector', d.ravel())
    else: a = me.attributes.new(name, 'FLOAT_COLOR', 'POINT'); a.data.foreach_set('color', d.ravel())

def add_weights(o, W):
    for n, w in W.items():
        i = np.where(w > .002)[0]
        if len(i):
            g = o.vertex_groups.new(name=n)
            for k in i.tolist(): g.add([k], float(w[k]), 'REPLACE')

def piece(name, p, faces, tfaces, mat, sub=1, morphs=None, attrs=None, uvs=None, mats=None, relief=None):
    """a part of the body: chosen faces, smoothed by `sub` steps, with weights, paint masks and expressions. uvs: optional replacement table"""
    ids = np.unique([i for f in faces for i in f]); mp = np.full(len(p.co), -1); mp[ids] = np.arange(len(ids)); fs = [[int(mp[i]) for i in f] for f in faces]; T = p.T if uvs is None else uvs
    o = kit.mesh(name, p.co[ids].tolist(), fs, mat); me = o.data; uv = me.uv_layers.new(name='UVMap'); uv.data.foreach_set('uv', np.array([T[i] for f in tfaces for i in f], 'f4').ravel())
    if mats: 
        for m in mats[1]: me.materials.append(m)
        me.polygons.foreach_set('material_index', np.asarray(mats[0], 'i4'))
    set_attr(me, 'rest', p.co[ids])
    for k, v in (attrs or {}).items(): set_attr(me, k, v[ids])
    add_weights(o, {n: w[ids] for n, w in p.weights.items()})
    def smooth(co):
        me.vertices.foreach_set('co', co.astype('f4').ravel()); me.update(); dg = bpy.context.evaluated_depsgraph_get(); dg.update(); e = o.evaluated_get(dg); m = e.to_mesh(); q = np.empty(len(m.vertices) * 3, 'f4'); m.vertices.foreach_get('co', q); e.to_mesh_clear(); return q.reshape(-1, 3)
    if sub:
        d = o.modifiers.new('s', 'SUBSURF'); d.levels = d.render_levels = sub; d.uv_smooth = 'PRESERVE_BOUNDARIES'
        shapes = {n: smooth(p.co[ids] + linear_delta(p, m)[ids]) for n, m in (morphs or {}).items()}; rest = smooth(p.co[ids]); kit.apply_modifiers(o)
    else: rest = p.co[ids]; shapes = {n: rest + linear_delta(p, m)[ids] for n, m in (morphs or {}).items()}
    if relief: move = relief(o, rest); rest = rest + move; shapes = {n: c + move for n, c in shapes.items()}; o.data.vertices.foreach_set('co', rest.astype('f4').ravel()); o.data.update()
    keys(o, rest, shapes); o.data.shade_smooth(); return o

def keys(o, rest, shapes):
    if not shapes: return
    o.shape_key_add(name='Basis')
    for n, c in shapes.items():
        if np.abs(c - rest).max() < 1e-5: continue
        k = o.shape_key_add(name=n); k.data.foreach_set('co', np.asarray(c, 'f4').ravel()); k.value = 0

# ---------------------------------------------------------------- eyes
IRIS = dict(brown=((.062, .026, .011), (.140, .062, .022)), dark=((.024, .012, .008), (.054, .025, .013)), blue=((.040, .062, .086), (.128, .158, .175)), grey=((.047, .063, .070), (.130, .145, .145)), green=((.047, .062, .028), (.160, .130, .046)), hazel=((.055, .047, .018), (.150, .070, .021)))
def eye_rough(size=256):
    """dull iris under the clear cornea, wet white: otherwise the iris mirrors every lamp and eyes look blind from afar"""
    g = (np.arange(size) + .5) / size * 2 - 1; u, v = np.meshgrid(g, g); k = np.hypot(u, v) / .29; a = np.ones((size, size, 3), 'f4'); a[..., 1] = .85 - .67 * ss(.98, 1.10, k); a[..., 2] = 0; return a
def eyeball_tex(col, size=1024, seed=3):
    """equal-angle picture of the eye seen from the front: iris fibres, limbal ring, veins towards the corners"""
    g = (np.arange(size) + .5) / size * 2 - 1; u, v = np.meshgrid(g, g); r = np.hypot(u, v); a = np.arctan2(v, u); rng = np.random.default_rng(seed); k = r / .29; outer, inner = map(np.array, IRIS[col])
    def ring_noise(n, amp=1.):  # noise that runs along the radius
        t = rng.normal(size=(9, n)); t = np.concatenate([t, t[:, :1]], 1); x = (a / (2 * np.pi) + .5) * n; y = np.clip(k, 0, 1) * 7.99; i, j = x.astype(int), y.astype(int); f, h = x - i, y - j; return amp * ((t[j, i] * (1 - f) + t[j, i + 1] * f) * (1 - h) + (t[j + 1, i] * (1 - f) + t[j + 1, i + 1] * f) * h)
    wide = ring_noise(38); fib = .5 + .20 * ring_noise(150) + .22 * ring_noise(72) + .10 * ring_noise(320) + .10 * wide; C = inner + (outer - inner) * ss(.42, .80, k + .08 * wide)[..., None]; C = C * np.clip(.34 + 1.35 * fib, .10, 2.2)[..., None]; C *= (1 - .55 * ss(.16, .02, np.abs(ring_noise(26))) * ss(.45, .60, k) * ss(.95, .80, k))[..., None]; C *= (1 + .75 * ss(.02, -.24, v) * ss(.96, .55, k))[..., None]; C *= (1 + .45 * np.exp(-((k - .47 - .02 * ring_noise(30)) / .05) ** 2))[..., None]
    C *= (1 - .88 * ss(.76, .99, k + .04 * wide))[..., None]; C *= ss(.31, .36, k + .008 * ring_noise(90))[..., None] * .985 + .004
    W = np.ones((size, size, 3)) * np.array([.43, .375, .325]); W = W * (1 - .13 * ss(.45, 1., r))[..., None]; W = W * (1 - ss(.34, .72, r)[..., None] * np.array([.06, .22, .25])); vein = np.zeros((size, size))
    for _ in range(46):
        b = rng.choice([0, np.pi]) + rng.normal(0, .55); q = 1.0; w = rng.uniform(.6, 1.5)
        while q > rng.uniform(.36, .62):
            x, y = (np.cos(b) * q + 1) / 2 * size, (np.sin(b) * q + 1) / 2 * size; xi, yi = int(x), int(y); R = 4
            if R < xi < size - R and R < yi < size - R: Y, Z = np.mgrid[yi - R:yi + R + 1, xi - R:xi + R + 1]; vein[yi - R:yi + R + 1, xi - R:xi + R + 1] = np.maximum(vein[yi - R:yi + R + 1, xi - R:xi + R + 1], np.exp(-((Z - x) ** 2 + (Y - y) ** 2) / w ** 2) * ss(.34, .8, q))
            q -= .0016; b += rng.normal(0, .012)
    W = W + (np.array([.45, .10, .075]) - W) * (vein * .42)[..., None]; P = C + (W - C) * ss(.94, 1.08, k)[..., None]; lidshade = ss(-.02, .24, v) * .62 + ss(.30, .72, np.abs(u)) * .34 + ss(-.10, -.30, v) * .12; P = P * (1 - np.clip(lidshade, 0, .80))[..., None] * np.array([1, .98, .97]); return P.astype('f4')  # the upper lid and the corners throw shade

def image(name, arr, srgb=True):
    """linear picture -> packed image. arr[0] is the bottom row"""
    h, w = arr.shape[:2]; im = bpy.data.images.new(name, w, h, alpha=arr.shape[2] == 4); a = np.ones((h, w, 4), 'f4'); a[..., :arr.shape[2]] = arr
    if srgb: c = np.clip(a[..., :3], 0, 1); a[..., :3] = np.where(c <= .0031308, c * 12.92, 1.055 * c ** (1 / 2.4) - .055)
    else: im.colorspace_settings.name = 'Non-Color'
    im.pixels.foreach_set(a.ravel()); im.pack(); return im

def plain(name, c, rough=.55, **k):
    """one colour, but as a small picture: the game's materials are fed by pictures"""
    if bpy.data.materials.get(name): return bpy.data.materials[name]
    s = NT(name); rng = np.random.default_rng(3); a = np.ones((16, 16, 4)); a[..., :3] = np.array(c) * rng.uniform(.80, 1.2, (16, 16, 1)); t = s.t.nodes.new('ShaderNodeTexImage'); t.image = image(name + '_color', a); s.put(Base_Color=t.outputs[0], Roughness=rough, **k); return s.m

CROWNS = {1: ((8.6, 10.2, 0.), (6.6, 9.0, .7), (7.6, 9.8, .0), (6.9, 8.2, .6), (6.7, 7.8, .8), (9.8, 7.2, 1.0)), -1: ((5.3, 8.6, 0.), (5.8, 8.6, .1), (6.8, 9.4, -.4), (6.9, 8.0, .5), (7.0, 7.6, .8), (10.5, 7.0, 1.0))}  # width, height, how much shorter than the front ones, mm: upper and lower, from the middle outwards
def dental(p, up):
    """a row of single teeth on an arch, and the gum they stand in. up: 1 upper, -1 lower. Returns two (points, faces)"""
    k = p.height / 1.68; mm = .001 * k; M = p.L['mouth']; v = p.co[np.unique(np.array(p.G['helper-upper-teeth'][0]))]; front = v[:, 1].min() + (.4 if up > 0 else 3.2) * mm; a, D = (24.5 if up > 0 else 23.) * mm, 38 * mm; edge = M[2] + (-1.6 if up > 0 else -.6) * mm
    xs = np.linspace(0, a, 400); ys = D * (xs / a) ** 2.3; run = np.r_[0, np.cumsum(np.hypot(np.diff(xs), np.diff(ys)))]; rng = np.random.default_rng(len(p.who) * 7 + up)
    def at(l, sg): x, y = np.interp(l, run, xs), np.interp(l, run, ys); e = .0004; t = nrm(np.array([np.interp(l + e, run, xs) - np.interp(max(l - e, 0), run, xs), np.interp(l + e, run, ys) - np.interp(max(l - e, 0), run, ys)])); return np.array([sg * x, front + y]), np.array([sg * t[0], t[1]]), np.array([sg * t[1], -t[0]])
    P, F, n = [], [], 10; ang = np.linspace(0, 2 * np.pi, n + 1)[:-1]; sq = lambda c: np.sign(c) * np.abs(c) ** .62; H = (0, .10, .42, .80, 1.12); WID = (.84, .96, .99, .88, .76); TH = (.20, .42, .66, .92, 1.)
    for sg in (1, -1):
        l = .05 * mm
        for j, (w, h, less) in enumerate(CROWNS[up]):
            c, t, o = at(l + w * mm / 2, sg); l += (w + .12) * mm; deep = (6.2 if j < 3 else 8.5) * mm; lean = rng.normal(0, .25) * mm; high = (less + rng.normal(0, .18)) * mm; b = len(P) * 1
            for q, wi, th in zip(H, WID, TH):
                r = sq(np.cos(ang))[:, None] * t * w * mm / 2 * wi; back = (1 - sq(np.sin(ang)))[:, None] / 2 * -o * deep * th; z = edge + up * (high + q * h * mm) + (up * .9 * mm * np.abs(np.cos(ang)) if j == 2 and q < .05 else 0); xy = c + o * (lean - (.5 if q < .05 else .0) * mm) + r + back; P += [np.array([*g, zz]) for g, zz in zip(xy, np.broadcast_to(z, n))]
            F += [(b + i * n + m, b + i * n + (m + 1) % n, b + (i + 1) * n + (m + 1) % n, b + (i + 1) * n + m)[::sg * up] for i in range(len(H) - 1) for m in range(n)] + [tuple(range(b, b + n))[::-sg * up]]
    G, GF = [], []; N = 73; ends = np.cumsum([0] + [w + .12 for w, _, _ in CROWNS[up]]) * mm; tall = CROWNS[up][0][1] * mm; ls = np.linspace(-ends[-1], ends[-1], N)
    for l in ls:
        sg = 1 if l >= 0 else -1; c, t, o = at(abs(l), sg); j = np.clip(np.searchsorted(ends, abs(l)) - 1, 0, 5); u = np.clip((abs(l) - ends[j]) / (ends[j + 1] - ends[j]), 0, 1); neck = (CROWNS[up][j][1] + CROWNS[up][j][2]) * mm * .86 - 1.7 * mm * abs(2 * u - 1) ** 2
        for out, z in ((-.9, neck), (.45, neck + .7 * mm), (.9, tall + 2.5 * mm), (-1.0, tall + 8 * mm), (-9., tall + 9 * mm)): G.append([*(c + o * out * mm), edge + up * z])
    GF = [(i * 5 + m, (i + 1) * 5 + m, (i + 1) * 5 + m + 1, i * 5 + m + 1)[::up] for i in range(N - 1) for m in range(4)]; return (np.array(P), F), (np.array(G), GF)

def mouth(p):
    """teeth, gums and tongue. The lower ones hang on the jaw and follow the open mouth"""
    out = []; gum = np.array([.42, .115, .105]); move = lambda g: linear_delta(p, MORPHS['jaw_open'])[np.unique(np.array(p.G[g][0]))]
    for g, up, bone in (('upper-teeth', 1, 'head'), ('lower-teeth', -1, 'jaw')):
        ids = np.unique(np.array(p.G['helper-' + g][0])); X = np.c_[p.co[ids], np.ones(len(ids))]; how = np.linalg.lstsq(X, move('helper-' + g), rcond=None)[0]
        for part, (c, F), mat in zip(('', '_gum'), dental(p, up), (plain('teeth', (.60, .53, .41), .18), plain('teeth_gum', tuple(gum), .30))):
            o = kit.mesh('mouth_' + g + part, c.tolist(), F, mat); o.data.uv_layers.new(name='UVMap'); set_attr(o.data, 'rest', c); add_weights(o, {bone: np.ones(len(c))}); keys(o, c, {'jaw_open': c + np.c_[c, np.ones(len(c))] @ how}); o.data.shade_smooth(); out.append(o)
    F, TF = p.G['helper-tongue']; ids = np.unique([i for f in F for i in f]); mp = {int(a): i for i, a in enumerate(ids)}; c = p.co[ids]; o = kit.mesh('mouth_tongue', c.tolist(), [[mp[i] for i in f] for f in F]); me = o.data; me.uv_layers.new(name='UVMap').data.foreach_set('uv', np.array([p.T[i] for f in TF for i in f], 'f4').ravel()); set_attr(me, 'rest', c)
    me.materials.append(plain('tongue', tuple(gum), .28)); add_weights(o, {'jaw': np.ones(len(ids))}); keys(o, c, {'jaw_open': c + move('helper-lower-teeth').mean(0) * .92}); me.shade_smooth(); out.append(o); return out  # the tongue goes down with the jaw

def eyes(p, col='brown', look=(0, 0)):
    out = []; n = 40; R = .0139; IR = .0060; m = NT('eye_ball'); rt = m.n('TexImage', 0, dict(image=image('eye_rough', eye_rough(), False))); sp = m.t.nodes.new('ShaderNodeSeparateColor'); m.t.links.new(rt, sp.inputs[0]); m.put(Base_Color=m.n('TexImage', 0, dict(image=image('eye_' + col, eyeball_tex(col)))), Roughness=sp.outputs[1], Metallic=sp.outputs[2], Specular_IOR_Level=.35, Subsurface_Weight=.15, Subsurface_Radius=(.6, .3, .2), Subsurface_Scale=.002)
    g = kit.material('eye_cornea', (0, 0, 0), .03, 0, Alpha=.09, IOR=1.5, Specular_IOR_Level=1.); g.surface_render_method = 'BLENDED'
    a = np.linspace(0, 2 * np.pi, n + 1)[:-1]; pi = math.asin(IR / R)
    for side in 'lr':
        h = p.co[np.unique(np.array(p.G[f'helper-{side}-eye'][0]))]; c = np.array([(h[:, 0].max() + h[:, 0].min()) / 2, 0, (h[:, 2].max() + h[:, 2].min()) / 2]); c[1] = h[:, 1].min() + R + .0009; b = math.atan(c[0] / 1.4); turn = np.array([[math.cos(b), -math.sin(b), 0], [math.sin(b), math.cos(b), 0], [0, 0, 1]])  # both look at one point, as far away as somebody one talks to
        ph = np.r_[np.linspace(.004, pi, 10), np.linspace(pi, math.pi - .01, 22)[1:]]; r = R * np.sin(ph); d = R * np.cos(ph); k = r / IR; d = np.where(ph <= pi, math.cos(pi) * R - .0009 + .0009 * ss(.8, 1., k), d); r[0] = 0
        P = np.concatenate([np.stack([np.cos(a) * q, 0 * a - w, np.sin(a) * q], 1) for q, w in zip(r, d)]) @ turn + c; F = [(i * n + j, i * n + (j + 1) % n, (i + 1) * n + (j + 1) % n, (i + 1) * n + j) for i in range(len(ph) - 1) for j in range(n)]
        uvr = np.where(ph <= pi, k * .29, .29 + (ph - pi) / (1.9 - pi) * .71); UV = np.concatenate([np.stack([.5 + np.cos(a) * min(q, 1) / 2, .5 + np.sin(a) * min(q, 1) / 2], 1) for q in uvr])
        o = kit.mesh('eyeball_' + side, P.tolist(), [f[::-1] for f in F], m.m); l = o.data.uv_layers.new(name='UVMap'); idx = np.empty(len(o.data.loops), 'i4'); o.data.loops.foreach_get('vertex_index', idx); l.data.foreach_set('uv', UV[idx].astype('f4').ravel())
        pc = np.linspace(.004, .60, 14); rc = np.sin(pc) * (R + .0001); dc = np.cos(pc) * (R + .0001) + .0010 * ss(.56, .12, pc); rc[0] = 0; Pc = np.concatenate([np.stack([np.cos(a) * q, 0 * a - w, np.sin(a) * q], 1) for q, w in zip(rc, dc)]) @ turn + c
        k2 = kit.mesh('eyecornea_' + side, Pc.tolist(), [(i * n + j, (i + 1) * n + j, (i + 1) * n + (j + 1) % n, i * n + (j + 1) % n) for i in range(13) for j in range(n)], g)
        for q in (o, k2): add_weights(q, {'eye_' + side: np.ones(len(q.data.vertices))}); out.append(q)
        p.eyec = getattr(p, 'eyec', {}); p.eyec[side] = (c, R)
    return out

def wetline(p):
    """tears standing on the lower lid: a thin clear bead between lid and eye. It is most of what makes an eye look alive"""
    V, F = [], []
    for e, sg in (('l', 1), ('r', -1)):
        c, R = p.eyec[e]; q = p.co[(p.lidring == 0) & (p.co[:, 0] * sg > 0)]; q = q[q[:, 2] < c[2] - .0005]; q = q[np.argsort(q[:, 0])]; t = np.linspace(.04, .96, 26); u = np.linspace(0, 1, len(q)); C = np.stack([np.interp(t, u, np.convolve(np.pad(q[:, k], 1, 'edge'), [.25, .5, .25], 'valid')) for k in range(3)], 1); d = nrm(C - c); r = (.00042 * np.sin(np.pi * t) ** .5 + .00008) * np.clip(ss(.0042, .0018, np.linalg.norm(C - c, axis=1) - R), .02, 1); C = c + d * (R + .00025); tg = nrm(np.gradient(C, axis=0)); up = np.cross(tg, d); a = np.linspace(0, 2 * np.pi, 8, endpoint=False); b = len(V) * 8 if False else sum(len(v) for v in V)
        V.append((C[:, None] + (d[:, None] * np.cos(a)[None, :, None] * .7 + up[:, None] * np.sin(a)[None, :, None]) * r[:, None, None]).reshape(-1, 3)); F += [[b + i * 8 + j, b + i * 8 + (j + 1) % 8, b + (i + 1) * 8 + (j + 1) % 8, b + (i + 1) * 8 + j] for i in range(25) for j in range(8)]
    V = np.concatenate(V); g = kit.material('eye_wet', (.55, .42, .38), .02, 0, Alpha=.30, IOR=1.34, Specular_IOR_Level=1.); g.surface_render_method = 'BLENDED'; o = kit.mesh('eyewet', V.tolist(), F, g); o.data.uv_layers.new(name='UVMap'); add_weights(o, {'head': np.ones(len(V))}); return o

# ---------------------------------------------------------------- strands
def ribbons(path, N, width):
    """path (n,k,3), N facing (n,3) or (n,k,3), width (n,) or (n,k) -> vertices (n,k,2,3)"""
    t = np.gradient(path, axis=1); N = N[:, None] if N.ndim == 2 else N; s = nrm(np.cross(t, N * np.ones_like(t))); w = np.reshape(width, (len(path), -1, 1)); return np.stack([path - s * w / 2, path + s * w / 2], 2)

def strand_object(name, V, mat, weights, shapes=None, uvu=None, normals=None):
    n, k = V.shape[:2]; b = np.arange(n)[:, None] * k * 2 + np.arange(k - 1)[None] * 2; F = np.stack([b, b + 1, b + 3, b + 2], -1).reshape(-1, 4); o = kit.mesh(name, V.reshape(-1, 3).tolist(), F.tolist(), mat); me = o.data
    u0, u1 = (np.zeros(n), np.ones(n)) if uvu is None else uvu; uv = np.empty((n, k, 2, 2)); uv[:, :, 0, 0] = u0[:, None]; uv[:, :, 1, 0] = u1[:, None]; uv[..., 1] = np.linspace(0, 1, k)[None, :, None]; idx = np.empty(len(me.loops), 'i4'); me.loops.foreach_get('vertex_index', idx); me.uv_layers.new(name='UVMap').data.foreach_set('uv', uv.reshape(-1, 2)[idx].astype('f4').ravel())
    add_weights(o, weights)
    if normals is not None: me.normals_split_custom_set_from_vertices(np.repeat(normals.reshape(-1, 3), 2, 0).tolist())
    keys(o, V.reshape(-1, 3), {a: v.reshape(-1, 3) for a, v in (shapes or {}).items()}); return o

def lashes(p, mat, long=1., seed=5):
    """single thin hairs along the outer edge of the lids: forward and a little down, then curving up. Rooted on the lids' own points, so that they follow every blink"""
    rng = np.random.default_rng(seed); spec = []; k = p.height / 1.68
    for sg, s in ((1, 'l'), (-1, 'r')):
        for up, n, L in ((1, 165, .0088), (-1, 80, .0050)):
            c, R = p.eyec[s]; edge = lambda r: (lambda q: q[np.argsort(p.co[q, 0] * sg)])(np.where((p.lidring == r) & (p.co[:, 0] * sg > 0) & ((p.co[:, 2] - c[2] + .0012) * up > 0) & (np.abs(p.co[:, 0] - c[0]) < .0165 * k))[0]); A, B = edge(1), edge(2)
            u = np.sort(np.clip((np.arange(n) + rng.uniform(.0, 1., n)) / n, 0, 1)) * .90 + .07; spec.append((A, B, u, L * long * (.50 + .50 * np.sin(np.pi * np.clip(u * .80 + .10, 0, 1))) * rng.uniform(.62, 1.12, n), up, rng.normal(0, .10, (n, 3)), (u - .40) * sg, rng.uniform(.2, .8, (n, 1))))
    def along(q, u):
        l = np.r_[0, np.cumsum(np.linalg.norm(np.diff(q, axis=0), axis=1))]; l /= l[-1]; q = np.concatenate([q[:1], (q[:-2] + 2 * q[1:-1] + q[2:]) / 4, q[-1:]]); return np.stack([np.interp(u, l, q[:, i]) for i in range(3)], 1)
    def build(co, down=0.):
        out = []
        for A, B, u, L, up, jit, fan, deep in spec:
            a = along(co[A], u) * (1 - deep) + along(co[B], u) * deep; a[:, 1] -= .0009 * down * (up > 0); d = np.stack([fan * .95, -.92 + 0 * u, (-.16 - .52 * down if up > 0 else -.42) + 0 * u], 1) + jit; lift = np.stack([fan * .15, .16 * (1 - down) + 0 * u, (.78 - .74 * down if up > 0 else .10) + 0 * u], 1); t = np.linspace(0, 1, 6)[None, :, None]
            out.append(a[:, None] + (d[:, None] * t + lift[:, None] * t ** 2) * L[:, None, None])
        return np.concatenate(out)
    thick = np.concatenate([rng.uniform(.7, 1.2, len(x[2])) * (1. if x[4] > 0 else .75) for x in spec])[:, None]; w = np.array([[1, .92, .78, .58, .34, .06]]) * .000125 * thick; mk = lambda co, down=0.: (lambda P: ribbons(P, np.tile(nrm(np.array([0, -.75, .66])), (len(P), 1)), w))(build(co, down))
    V = mk(p.co); shapes = {n: mk(p.co + linear_delta(p, m), float(n == 'blink')) for n, m in MORPHS.items()}; return strand_object('lashes', V, mat, {'head': np.ones(V.shape[0] * 12)}, shapes)

class Surface:
    """the head's own triangles: closest points that keep their place when the face moves"""
    def __init__(s, p, faces):
        s.tri = np.array([t for f in faces for t in ((f[0], f[1], f[2]), (f[0], f[2], f[3]))]); s.p = p; s.bvh = BVHTree.FromPolygons([Vector(v) for v in p.co], s.tri.tolist())
    def bary(s, P):
        T = np.empty(len(P), int); B = np.empty((len(P), 3))
        for i, q in enumerate(P):
            c, n, t, d = s.bvh.find_nearest(Vector(q)); T[i] = t; a, b, e = s.p.co[s.tri[t]]; v0, v1, v2 = b - a, e - a, np.array(c) - a; d00, d01, d11, d20, d21 = v0 @ v0, v0 @ v1, v1 @ v1, v2 @ v0, v2 @ v1; k = d00 * d11 - d01 * d01 + 1e-18; y = (d11 * d20 - d01 * d21) / k; z = (d00 * d21 - d01 * d20) / k; B[i] = 1 - y - z, y, z
        return T, B
    def at(s, val, T, B): return np.einsum('nk,nkj->nj', B, val[s.tri[T]])
    def ray(s, x, z):
        out = []
        for a, b in zip(x, z): h = s.bvh.ray_cast(Vector((a, -1, b)), Vector((0, 1, 0))); out.append(h[0] if h[0] else (a, -.1, b))
        return np.array(out)

def painted(p, P, line, moustache=None):
    """where brows and moustache are painted into the skin, at points P"""
    K = np.array(line); x = np.abs(P[:, 0]); front = ss(.0, -.02, P[:, 1] - p.L['eye'][1] - .012); z = P[:, 2] - p.L['eye'][2]; mid, half = np.interp(x, K[:, 0], K[:, 1]), np.interp(x, K[:, 0], K[:, 2]); b = ss(1.35, .35, np.abs(z - mid) / np.maximum(half, .0006)) * ss(K[0, 0] - .003, K[0, 0] + .004, x) * ss(K[-1, 0] + .001, K[-1, 0] - .006, x) * front; m = 0 * b
    if moustache: top = p.co[p.lipring == 7]; top = top[top[:, 2] > p.L['mouth'][2]]; o = np.argsort(top[:, 0]); e = np.abs(P[:, 0]) / p.L['mouthw']; h = moustache.get('high', .0036) * (1 - .55 * np.clip(e, 0, 1) ** 2); q = (P[:, 2] - np.interp(P[:, 0], top[o, 0], top[o, 2]) - .0014) / h; m = ss(0, .3, q) * ss(1.1, .6, q) * ss(1., .8, e) * ss(.02, .06, e) * front
    return np.stack([b, m, 0 * b, 0 * b], 1)

def brows(p, surf, mat, spec, seed=8):
    """spec: rows of (x beyond the nose, height over the eye, half thickness) along the brow, metres; dens = hairs each side"""
    rng = np.random.default_rng(seed); K = np.array(spec['line']); sf = spec.get('soft', 0.); n = int(spec['dens'] * (1 - .22 * sf)); edge, thin = [], [];  # soft: fewer hairs, single ones beyond the edge, longer at the inner end
    roots, dirs, L = [], [], []
    for s in (1, -1):
        t = np.sort(rng.beta(1.55, 1.70, n)); t = np.where(rng.random(n) < .16, rng.uniform(-.06, .5, n), t); t = np.sort(t); x = np.interp(t, np.linspace(0, 1, len(K)), K[:, 0]) + rng.normal(0, .0011, n) - .0030 * rng.random(n) ** 3 * (t < .12); mid = np.interp(t, np.linspace(0, 1, len(K)), K[:, 1]); half = np.interp(t, np.linspace(0, 1, len(K)), K[:, 2]); x = x + sf * np.abs(rng.normal(0, .0050, n)) * ss(.24, .0, t); v = np.clip(rng.normal(0, .62 + .20 * sf, n) * (1 + .25 * sf * ss(.24, .0, t)) + .35 * np.sin(t * 23 + s) * rng.random(n), -1.25 - .6 * sf, 1.25 + .6 * sf); edge.append(np.abs(v)); q = surf.ray(s * x, p.L['eye'][2] + mid + v * half); roots.append(q)
        inn = ss(.30, .0, t); thin.append(inn); ang = np.radians(18 + 62 * inn - v * 26 * (1 - inn) - 34 * ss(.6, 1, t)) + rng.normal(0, .13, n); dirs.append(np.stack([s * np.cos(ang), .25 * t, np.sin(ang)], 1)); L.append(spec['long'] * (np.clip(.45 + t / .16, .45, 1) * (1 - sf) + (1.15 - .25 * np.clip(t / .3, 0, 1)) * sf) * (.62 + .38 * np.sin(np.pi * np.clip(t + .12, 0, 1))) * rng.uniform(.45, 1.25, n))
    R, D, L = np.concatenate(roots), np.concatenate(dirs), np.concatenate(L); T, B = surf.bary(R); tt = np.linspace(0, 1, 5); wide = rng.uniform(.6, 1.35, (len(R), 1)) * (1 - .30 * sf * np.clip(np.concatenate(edge) - .5, 0, 1) - .34 * sf * np.concatenate(thin))[:, None]
    def mk(co):
        r = surf.at(co, T, B); v = co[surf.tri[T]]; N = nrm(np.cross(v[:, 1] - v[:, 0], v[:, 2] - v[:, 0])); d = nrm(D - N * (D * N).sum(1, keepdims=True)); P = r[:, None] + d[:, None] * (tt * 1.)[None, :, None] * L[:, None, None] + N[:, None] * ((.0002 + .00075 * np.sin(np.pi * tt * .9))[None, :, None]); P[..., 2] -= (tt ** 2)[None] * L[:, None] * .10
        return ribbons(P, N, np.array([.8, 1, .8, .5, .12])[None] * .000074 * wide)
    return strand_object('hair_brows', mk(p.co), mat, {'head': np.ones(len(R) * 10)}, {n: mk(p.co + linear_delta(p, m)) for n, m in MORPHS.items()})

def hair_material(name, root=(.020, .012, .008), tip=(.060, .034, .020), rough=.46):
    """a lock of parallel hairs with gaps, darker at the root; the picture's alpha cuts it out"""
    rng = np.random.default_rng(1); w, h = 256, 512; y = np.linspace(0, 1, h)[:, None]; x = np.arange(w)[None]; locks = []
    for tone, hairs in ((.62, 26), (.90, 20), (1.18, 15), (1.55, 9)):  # from deep shade to sun-bleached; the last ones are nearly single hairs
        A = np.zeros((h, w)); S = np.zeros((h, w))
        for _ in range(hairs): c = rng.uniform(10, w - 10); bend = rng.normal(0, 12) * y ** 2 + rng.normal(0, 4) * np.sin(y * rng.uniform(3, 8)); half = rng.uniform(1.1, 2.5) * (1 - .6 * y ** 2.5); end = rng.uniform(.62, 1.02); a = np.clip(half + .5 - np.abs(x - c - bend), 0, 1) * (y < end); S = np.where(a > .4, rng.uniform(.6, 1.4), S); A = np.maximum(A, a)
        col = (np.array(root) + (np.array(tip) - np.array(root)) * (.15 + .85 * y)[..., None]) * np.maximum(S, .6)[..., None] * tone; locks.append(np.concatenate([col, A[..., None]], 2))
    im = image(name, np.concatenate(locks, 1)); s = NT(name); t = s.t.nodes.new('ShaderNodeTexImage'); t.image = im; s.put(Base_Color=t.outputs[0], Alpha=t.outputs[1], Roughness=rough, Specular_IOR_Level=.36); s.m.surface_render_method = 'DITHERED'; return s.m

def moustache(p, surf, mat, dens=1700, width=.000085, high=.0062, seed=11):
    """a clipped line along the upper lip, parted in the middle: single hairs, thinner and shorter towards its edges. high: how far up it reaches, metres"""
    rng = np.random.default_rng(seed); m, w = p.L['mouth'], p.L['mouthw']; top = p.co[p.lipring == 7]; top = top[top[:, 2] > m[2]]; o = np.argsort(top[:, 0]); n = dens; t = (.015 + .985 * rng.beta(1.1, 1.4, n)) * rng.choice([-1, 1], n); e = np.abs(t); q = np.clip(rng.normal(.45, .30, n), -.2, 1.3); x = t * w * .96; z = np.interp(x, top[o, 0], top[o, 2]) + .0026 + q * high * (1 - .55 * e ** 2); R = surf.ray(x, z); D = np.stack([np.sign(t) * (.45 + .5 * e), 0 * t, -.85 + .3 * e], 1) + rng.normal(0, .20, (n, 3)); L = rng.uniform(.0030, .0062, n) * (1 - .45 * np.abs(q - .5)) * (1 - .3 * e); T, B = surf.bary(R); tt = np.linspace(0, 1, 5); wide = width * rng.uniform(.6, 1.3, (n, 1))
    def mk(co):
        r = surf.at(co, T, B); v = co[surf.tri[T]]; N = nrm(np.cross(v[:, 1] - v[:, 0], v[:, 2] - v[:, 0])); d = nrm(D - N * (D * N).sum(1, keepdims=True)); P = r[:, None] + d[:, None] * tt[None, :, None] * L[:, None, None] + N[:, None] * (.0002 + .0007 * np.sin(np.pi * tt * .9))[None, :, None]; return ribbons(P, N, np.array([.8, 1, .85, .6, .15])[None] * wide)
    return strand_object('hair_brows_lip', mk(p.co), mat, {'head': np.ones(n * 10)}, {k: mk(p.co + linear_delta(p, v)) for k, v in MORPHS.items()})

def groom(name, p, surf, mat, plan, n=9000, steps=9, width=.0017, seed=2, wild=.0):
    """plan(root, normal, rng) -> direction field f(point, normal, root)->(n,3), length, volume (metres), all vectorised. Strands are combed along the scalp."""
    steps, width = getattr(plan, 'steps', None) or steps, width * getattr(plan, 'wide', 1.); rng = np.random.default_rng(seed); tri = surf.tri; v = p.co[tri]; ar = np.linalg.norm(np.cross(v[:, 1] - v[:, 0], v[:, 2] - v[:, 0]), axis=1); m = scalp(p, p.co)[tri].mean(1); w = ar * (m > .25) * plan.density(v.mean(1)); T = np.sort(rng.choice(len(tri), n, p=w / w.sum())); r = rng.random((n, 2)); f = r.sum(1) > 1; r[f] = 1 - r[f]; B = np.stack([1 - r.sum(1), r[:, 0], r[:, 1]], 1); R = surf.at(p.co, T, B); keep = np.einsum('nk,nk->n', B, scalp(p, p.co)[tri[T]]) > rng.uniform(.12, .62, n); R = R[keep]; n = len(R)
    def near(P): h = [surf.bvh.find_nearest(Vector(q)) for q in P]; return np.array([a[0] for a in h]), np.array([a[1] for a in h])
    _, N0 = near(R); L, vol = plan.size(R); edge = np.clip(hairline(p, R) / .016, 0, 1) if not getattr(plan, 'set', False) else np.ones(n); edge = np.where(R[:, 1] < p.L['ear'][1] - .012, .34 + .66 * edge, 1.); edge = np.maximum(edge, plan.astray(R)) if hasattr(plan, 'astray') else edge; L = L * edge; lay = rng.uniform(getattr(plan, 'lay', .25), 1, n); L = L * rng.uniform(.82, 1.08, n); clump = np.array([math.sin(q[0] * 310) + math.sin(q[1] * 270 + 1.3) + math.sin(q[2] * 290 + 2.1) for q in R]) / 3; S, N = R.copy(), N0.copy(); path = [R - N0 * .0008]; nor = [N0]; prev = None
    for k in range(1, steps):
        t = k / (steps - 1); d = plan.flow(S, N, R, t) + clump[:, None] * .16 * np.cross(N, plan.flow(S, N, R, t)) + rng.normal(0, .05 + wild, (n, 3)); d -= N * (d * N).sum(1, keepdims=True); d = nrm(d); d = d if prev is None else nrm(d + prev * .8); prev = d; S, N = near(S + d * (L / (steps - 1))[:, None]); rise = vol * lay * (1 - np.exp(-t * L / np.maximum(vol, .002) * .9)) * (1 - .35 * t ** 2); path.append(S + N * (rise + .0004 + (plan.lift(S, N, R, t) if hasattr(plan, 'lift') else 0))[:, None]); nor.append(N)
    P = np.stack(path, 1); NN = nrm(np.stack(nor, 1) + .0); W = width * rng.uniform(.7, 1.25, n)[:, None] * np.interp(np.linspace(0, 1, steps), [0, .1, .7, 1], [.7, 1, .9, .45])[None] * np.clip(L / .03, .35, 1)[:, None] * (.58 + .42 * np.clip(edge, 0, 1))[:, None]; tilt = rng.normal(0, .33, (n, 1, 1)) * np.cross(nrm(np.gradient(P, axis=1)), NN); V = ribbons(P, nrm(NN + tilt), W); lock = rng.choice(4, n, p=(.34, .34, .22, .10)); return strand_object(name, V, mat, {'head': np.ones(n * steps * 2)}, None, (lock / 4 + .004, lock / 4 + .246), nrm(NN + tilt * .8))
