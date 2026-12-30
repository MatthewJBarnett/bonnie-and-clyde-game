"""Blender side: turns the plain parts of people.py into objects with materials, rigs and files."""
from people import *; import bpy, kit
def image(name, a, color=True):
    """picture from a float array (h,w,3), linear for colours; packed as PNG into the export"""
    from PIL import Image
    a = np.clip(np.asarray(a, 'f4'), 0, 1); a = np.where(a < .0031308, a * 12.92, 1.055 * a ** (1 / 2.4) - .055) if color else a; f = os.path.join(TMP, 'tex', name + '.png'); os.makedirs(os.path.dirname(f), exist_ok=True); Image.fromarray((a * 255 + .5).astype('u1')).save(f); im = bpy.data.images.load(f, check_existing=False); im.name = name
    if not color: im.colorspace_settings.name = 'Non-Color'
    return im
def textured(name, rgb=None, nrm=None, rough=None, ao=None, alpha=None, r=.5, sss=0., spec=.5, col=(.8, .8, .8), strength=1., sheen=0., alpha1=1., metal=0.):
    """material with colour, normal (green up, as glTF wants; the importer turns it for Unreal) and occlusion-roughness-metal pictures"""
    m = bpy.data.materials.get(name)
    if m: return m
    ma = None if np.isscalar(metal) else metal; m = kit.material(name, col, r, metal if ma is None else 0.); b = kit.principled(m); t = m.node_tree; b.inputs['Specular IOR Level'].default_value = spec
    if sheen: b.inputs['Sheen Weight'].default_value = sheen; b.inputs['Sheen Roughness'].default_value = .5
    if alpha1 < 1: b.inputs['Alpha'].default_value = alpha1
    def tex(im): n = t.nodes.new('ShaderNodeTexImage'); n.image = im; return n
    if rgb is not None:
        a = rgb if alpha is None else np.dstack([rgb, alpha]); n = tex(image(name + '_base', a) if alpha is None else image_a(name + '_base', rgb, alpha)); t.links.new(n.outputs['Color'], b.inputs['Base Color'])
        if alpha is not None: t.links.new(n.outputs['Alpha'], b.inputs['Alpha'])
    if nrm is not None: n = tex(image(name + '_normal', nrm * .5 + .5, False)); k = t.nodes.new('ShaderNodeNormalMap'); k.inputs['Strength'].default_value = strength; t.links.new(n.outputs['Color'], k.inputs['Color']); t.links.new(k.outputs['Normal'], b.inputs['Normal'])
    if rough is not None: o = np.dstack([np.ones_like(rough) if ao is None else ao, rough, 0 * rough if ma is None else ma]); n = tex(image(name + '_orm', o, False)); k = t.nodes.new('ShaderNodeSeparateColor'); t.links.new(n.outputs['Color'], k.inputs['Color']); t.links.new(k.outputs['Green'], b.inputs['Roughness']); ma is not None and t.links.new(k.outputs['Blue'], b.inputs['Metallic'])
    if sss: b.inputs['Subsurface Weight'].default_value = 1.; b.inputs['Subsurface Radius'].default_value = (1., .42, .25); b.inputs['Subsurface Scale'].default_value = .0019 # as assets-src/cast/figure.py
    return m
def image_a(name, rgb, alpha):
    from PIL import Image
    a = np.clip(np.asarray(rgb, 'f4'), 0, 1); a = np.where(a < .0031308, a * 12.92, 1.055 * a ** (1 / 2.4) - .055); f = os.path.join(TMP, 'tex', name + '.png'); os.makedirs(os.path.dirname(f), exist_ok=True); Image.fromarray((np.dstack([a, np.clip(alpha, 0, 1)]) * 255 + .5).astype('u1')).save(f); im = bpy.data.images.load(f); im.name = name; return im
def obj(name, P, F, mats, uv=None, mi=None, smooth=True, N=None):
    """mesh object. uv per corner (faces,k,2) or per vertex"""
    P = np.asarray(P); F = np.asarray(F); me = bpy.data.meshes.new(name); me.from_pydata(P.tolist(), [], F.tolist()); o = bpy.data.objects.new(name, me); bpy.context.collection.objects.link(o)
    for m in (mats if isinstance(mats, (list, tuple)) else [mats]): me.materials.append(m)
    if uv is not None: u = np.asarray(uv); u = u if u.ndim == 3 else u[F]; me.uv_layers.new(name='UVMap').data.foreach_set('uv', u.astype('f4').ravel())
    if mi is not None: me.polygons.foreach_set('material_index', np.asarray(mi, 'i4'))
    me.shade_smooth() if smooth else None
    if N is not None: me.normals_split_custom_set_from_vertices(N.tolist())
    me.update(); return o
def stage(parts):
    """parts -> {name: object}"""
    return {q['name']: obj(q['name'], q['P'], q['F'], textured(**q['mat']), q.get('uv'), N=q.get('N')) for q in parts}
