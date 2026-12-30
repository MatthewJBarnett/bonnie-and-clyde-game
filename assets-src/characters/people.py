"""Puts one person together in Blender from a description (see faces.py). Objects are named as docs/unreal/character.md expects."""
from skin import *; from eyes import *; import binder, bpy, kit
def image(name, a, color=True):
    """picture from a float array (h,w,3), linear for colours; packed as PNG into the export"""
    from PIL import Image
    a = np.clip(a, 0, 1); a = np.where(a < .0031308, a * 12.92, 1.055 * a ** (1 / 2.4) - .055) if color else a; f = os.path.join(TMP, 'tex', name + '.png'); os.makedirs(os.path.dirname(f), exist_ok=True); Image.fromarray((a * 255 + .5).astype('u1')).save(f); im = bpy.data.images.load(f, check_existing=False); im.name = name
    if not color: im.colorspace_settings.name = 'Non-Color'
    return im
def textured(name, rgb=None, nrm_=None, rough=None, ao=None, alpha=None, r=.5, sss=0., spec=.5, col=(.8, .8, .8), strength=1.):
    """material with colour, normal (green up, as glTF wants; the importer turns it for Unreal) and occlusion-roughness-metal pictures"""
    m = kit.material(name, col, r); b = kit.principled(m); t = m.node_tree; b.inputs['Specular IOR Level'].default_value = spec
    def tex(im): n = t.nodes.new('ShaderNodeTexImage'); n.image = im; return n
    if rgb is not None:
        a = rgb if alpha is None else np.dstack([rgb, alpha]); n = tex(image(name + '_base', a) if alpha is None else image_a(name + '_base', rgb, alpha)); t.links.new(n.outputs['Color'], b.inputs['Base Color'])
        if alpha is not None: t.links.new(n.outputs['Alpha'], b.inputs['Alpha'])
    if nrm_ is not None: n = tex(image(name + '_normal', nrm_ * .5 + .5, False)); k = t.nodes.new('ShaderNodeNormalMap'); k.inputs['Strength'].default_value = strength; t.links.new(n.outputs['Color'], k.inputs['Color']); t.links.new(k.outputs['Normal'], b.inputs['Normal'])
    if rough is not None: o = np.dstack([np.ones_like(rough) if ao is None else ao, rough, 0 * rough]); n = tex(image(name + '_orm', o, False)); k = t.nodes.new('ShaderNodeSeparateColor'); t.links.new(n.outputs['Color'], k.inputs['Color']); t.links.new(k.outputs['Green'], b.inputs['Roughness'])
    if sss: b.inputs['Subsurface Weight'].default_value = sss; b.inputs['Subsurface Radius'].default_value = (1., .32, .16); b.inputs['Subsurface Scale'].default_value = .0045
    return m
def image_a(name, rgb, alpha):
    from PIL import Image
    a = np.clip(rgb, 0, 1); a = np.where(a < .0031308, a * 12.92, 1.055 * a ** (1 / 2.4) - .055); f = os.path.join(TMP, 'tex', name + '.png'); os.makedirs(os.path.dirname(f), exist_ok=True); Image.fromarray((np.dstack([a, np.clip(alpha, 0, 1)]) * 255 + .5).astype('u1')).save(f); im = bpy.data.images.load(f); im.name = name; return im
def obj(name, P, F, mats, uv=None, mi=None, smooth=True, N=None):
    """mesh object. uv per corner (faces,k,2) or per vertex"""
    P = np.asarray(P); F = np.asarray(F); me = bpy.data.meshes.new(name); me.from_pydata(P.tolist(), [], F.tolist()); o = bpy.data.objects.new(name, me); bpy.context.collection.objects.link(o)
    for m in (mats if isinstance(mats, (list, tuple)) else [mats]): me.materials.append(m)
    if uv is not None: u = np.asarray(uv); u = u if u.ndim == 3 else u[F]; me.uv_layers.new(name='UVMap').data.foreach_set('uv', u.astype('f4').ravel())
    if mi is not None: me.polygons.foreach_set('material_index', np.asarray(mi, 'i4'))
    me.shade_smooth() if smooth else None
    if N is not None: me.normals_split_custom_set_from_vertices(N.tolist())
    me.update(); return o
H0 = dict(brow_z=0., fem=0.)
def wood(D, size=2048):
    """a whole head: skin, eyes, lashes, brows. D: description. Returns dict of objects"""
    M = head(); p = D['person'] if 'person' in D else base.person(D['build'], D.get('shape', {}), D.get('tall'), D.get('edit')); D['person'] = p; C0 = p.co[M.ids]; R = M.S @ C0; C = R[:M.n]; fem = float(D['build'].get('sex') == 'female'); H = dict(H0, fem=fem, **{k: v for k, v in D.items() if k in ('brow_z', 'recede')}); L = D['look']; o = {}
    tx = paint(H, L, size); ao = mix(.35, 1, ss(.1, .75, ground(size)['open'])); sk = textured('skin_head_' + D['id'], tx['rgb'], tx['nrm'], tx['rough'], ao, r=.5, sss=.12 if L.get('tone') not in ('dark', 'deep') else .05, spec=.42)
    N = vnormals(R, M.F2); o['head'] = obj('head', R, M.F2, sk, layout(), N=N)
    ey = textured('eye_' + D['id'], iris_tex(L.get('iris', 'brown'), L.get('seed', 1), 768, L.get('age', .3)), r=.30, spec=.4); wet = kit.material('eye_wet', (1, 1, 1), .03); b = kit.principled(wet); b.inputs['Alpha'].default_value = .07; b.inputs['Specular IOR Level'].default_value = .9; hc = A(L.get('hair', L0['hair'])); g = L.get('grey', 0); la = kit.material('lash_' + D['id'], tuple(hc * .35 + .003), .6)
    for s, n in ((1, 'l'), (-1, 'r')):
        c, Re = eye_place(p, s); P, F, uv, Pc, Fc = eyeball(Re); gz = D.get('gaze', (0, 0)); ca, sa = math.cos(gz[0] + .015 * s), math.sin(gz[0] + .015 * s); q = lambda X: (X * A(1, -1, 1) @ np.array([[ca, sa, 0], [-sa, ca, 0], [0, 0, 1]])) * .01 + c
        o['eye_' + n] = obj('eye_' + n, q(P), F[:, ::-1], ey, uv); o['cornea_' + n] = obj('eyewet_' + n, q(Pc), Fc[:, ::-1], wet)
        for i, (P, F, uv, near) in enumerate(lashes(M, C, s, L.get('seed', 1), 1 + .2 * fem)): o[f'lash_{n}{i}'] = obj(f'lash_{n}{i}', P, F, la, uv)
        P, F, near = tearline(M, C, s, c, Re); o['tear_' + n] = obj('tear_' + n, P, F, wet)
    P, F, uv, bd = brows(int(L.get('seed', 1)), L.get('brow', 1.), fem); P = binder.follow(bd, R); o['brow'] = obj('brow', P, F, kit.material('brow_' + D['id'], tuple(mix(hc, A(.42, .40, .38), g * .8) * .8), .55), uv); return o
def brows(seed, dens, fem):
    rng = np.random.default_rng(seed + 5); n = int(330 * dens); x = .75 + 4.4 * rng.beta(1.25, 1.35, n); side = np.where(rng.random(n) < .5, 1, -1); b, h = brow_line(x, dict(H0, fem=fem)); v = rng.uniform(-1, 1, n) * .85; z = b + h * v; p = binder.front(x * side, z); inn = ss(2.0, .8, x)
    d = nrm(np.stack([side * (mix(.85, .15, inn) + rng.normal(0, .12, n)), 0 * x - .28 + ss(3, 5, x) * .5, mix(.25, 1.0, inn) - v * .45 * (1 - inn) + rng.normal(0, .12, n)], 1)); L = (.60 + .25 * rng.uniform(-1, 1, n)) * mix(1, .8, inn) * (1 - .25 * fem) * .01
    P, F, uv = strips(p, d, L, .00015 * rng.uniform(.8, 1.2, n), np.stack([.18 * side, .30 + 0 * x, -.25 - .2 * v], 1), 3, N=np.tile(A(0, -.2, 1), (n, 1))); bd = binder.surface(np.repeat(p, 8, 0)); bd['off'] = P - np.repeat(p, 8, 0) + A(0, -.0002, 0); return P, F, uv, bd
