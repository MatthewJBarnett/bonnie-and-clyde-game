"""Cycles scenes for looking at the kit: the same master material the game uses, instanced pieces, sun and sky."""
import bpy, numpy as np, math, os, glob
from mathutils import Matrix, Vector
import kit, bk
from bk import M, lin, A
def _img(t, suf):
    f = bk.texfile(t, suf); n = os.path.basename(f); im = bpy.data.images.get(n)
    if not im: im = bpy.data.images.load(f); im.colorspace_settings.name = 'sRGB' if suf in ('BC', 'E') else 'Non-Color'; im.alpha_mode = 'CHANNEL_PACKED'
    return im
class NT:
    def __init__(s, m): s.t = m.node_tree; s.t.nodes.clear(); s.L = s.t.links
    def n(s, k, inp=(), **p):
        o = s.t.nodes.new('ShaderNode' + k)
        for a, b in p.items(): setattr(o, a, b)
        for i, v in (inp.items() if isinstance(inp, dict) else enumerate(inp)):
            if v is None: continue
            if hasattr(v, 'links'): s.L.new(v, o.inputs[i])
            else: o.inputs[i].default_value = v
        return o
    def m(s, op, *a): return s.n('Math', a, operation=op).outputs[0]
    def mix(s, t, a, b, mode='MIX'):
        o = s.t.nodes.new('ShaderNodeMix'); o.data_type = 'RGBA'; o.blend_type = mode; r = [i for i in o.inputs if i.type == 'RGBA']
        for i, v in ((o.inputs[0], t), (r[0], a), (r[1], b)):
            if hasattr(v, 'links'): s.L.new(v, i)
            else: i.default_value = v if not isinstance(v, (tuple, list, np.ndarray)) or len(v) == 4 else (*v, 1)
        return next(q for q in o.outputs if q.type == 'RGBA')
    def smooth(s, x, a, b): return s.n('MapRange', {0: x, 1: a, 2: b, 3: 0., 4: 1.}, interpolation_type='SMOOTHSTEP').outputs[0]
G4 = lambda v: (v, v, v, 1)
def material(slot, tint=None, night=False):
    """The master material. materials.json describes the same graph for Unreal."""
    key = f'{slot}|{tint}|{int(night)}'; m = bpy.data.materials.get(key)
    if m: return m
    d = M[slot]; m = bpy.data.materials.new(key); m.use_nodes = True; T = NT(m); out = T.n('OutputMaterial'); va = T.n('VertexColor', layer_name='Col'); sp = T.n('SeparateColor', [va.outputs[0]]); R, Gc, B = sp.outputs; W = va.outputs[1]; oi = T.n('ObjectInfo'); geo = T.n('NewGeometry')
    idv = T.m('FRACT', T.m('ADD', R, T.m('MULTIPLY', oi.outputs['Random'], 7.13)))
    pos = geo.outputs['Position']; n1 = T.n('TexNoise', {'Vector': pos, 'Scale': .35, 'Detail': 4.}).outputs[0]; streak = T.n('TexNoise', {'Vector': T.n('VectorMath', [pos, (3., 3., .18)], operation='MULTIPLY').outputs[0], 'Scale': 1.3, 'Detail': 5.}).outputs[0]
    rough = d.get('rough', 1. if d['tex'] else .8); normal = None; alpha = None
    if d['tex']:
        uv = T.n('UVMap', uv_map='UV').outputs[0]; bc = T.n('TexImage', [uv], image=_img(d['tex'], 'BC')); c = bc.outputs[0]; mask = bc.outputs[1]
        if bk.texfile(d['tex'], 'ORM'):
            orm = T.n('SeparateColor', [T.n('TexImage', [uv], image=_img(d['tex'], 'ORM')).outputs[0]]).outputs; nt = T.n('SeparateColor', [T.n('TexImage', [uv], image=_img(d['tex'], 'N')).outputs[0]]).outputs; normal = T.n('NormalMap', {1: T.n('CombineColor', [nt[0], T.m('SUBTRACT', 1., nt[1]), nt[2]]).outputs[0], 0: d.get('nrm', 1.)}, uv_map='UV').outputs[0]; rs, metal = T.m('MULTIPLY', orm[1], rough), orm[2]
        else: rs, metal = .55, 0.
        if d.get('decal'): alpha = bc.outputs[1]
        tn = tint if (tint and d.get('tint')) else d.get('tint')
        if tn: c = T.mix(mask, c, T.mix(1., c, lin(tn), 'MULTIPLY'))
        if d.get('tint_all'): c = T.mix(1., c, lin(d['tint_all']), 'MULTIPLY')
        if d.get('palette'):
            p = d['palette']; cr = T.n('ValToRGB', [idv]); cr.color_ramp.interpolation = 'CONSTANT'; e = cr.color_ramp.elements
            while len(e) < len(p): e.new(.5)
            for i, h in enumerate(p): e[i].position = i / len(p); e[i].color = (*lin(h), 1)
            sh = T.m('ADD', .92, T.m('MULTIPLY', .22, T.m('FRACT', T.m('MULTIPLY', idv, 37.7)))); c = T.mix(1., c, cr.outputs[0], 'MULTIPLY'); c = T.mix(1., c, T.n('CombineColor', [sh, sh, sh]).outputs[0], 'MULTIPLY')
        v = d.get('var', .1)
        if v and not d.get('palette'): sh = T.m('ADD', 1 - v * .5, T.m('MULTIPLY', v, idv)); c = T.mix(1., c, T.n('CombineColor', [sh, sh, sh]).outputs[0], 'MULTIPLY')
        if not d.get('atlas') or d.get('decal') is None:
            k = T.n('MapRange', {0: n1, 1: .3, 2: .7, 3: .84, 4: 1.06}).outputs[0]; c = T.mix(1., c, T.n('CombineColor', [k, k, k]).outputs[0], 'MULTIPLY')
            g = T.m('MINIMUM', 1., T.m('MULTIPLY', B, T.m('ADD', .35, T.m('MULTIPLY', 1.5, T.smooth(streak, .35, .7))))); c = T.mix(T.m('MULTIPLY', g, .8), c, T.mix(1., c, lin('5a4f42'), 'MULTIPLY')); cav = T.n('MapRange', {0: Gc, 1: 0., 2: 1., 3: .42, 4: 1.}).outputs[0]; c = T.mix(1., c, T.n('CombineColor', [cav, cav, cav]).outputs[0], 'MULTIPLY')
            ww = T.m('MULTIPLY', W, T.smooth(T.n('TexNoise', {'Vector': pos, 'Scale': 14., 'Detail': 4.}).outputs[0], .42, .62)); c = T.mix(T.m('MULTIPLY', ww, .75), c, lin(d.get('chip', '8a8272')))
    else: c = (*lin(d['color']), 1); rs, metal = rough, d.get('metal', 0.)
    if d.get('glass'):
        g = T.n('BsdfGlass', {'Color': c, 'Roughness': rs, 'IOR': 1.0 if slot == 'glass' else 1.25}); gl = T.n('BsdfGlossy', {'Color': G4(1.), 'Roughness': .02}); fr = T.n('LayerWeight', {0: .35}).outputs[0]; dust = T.n('BsdfDiffuse', {0: (*lin('9a917f'), 1)})
        tr = T.n('BsdfTransparent', {0: (.82, .87, .84, 1)}) if slot == 'glass' else g; a = T.n('MixShader', [T.m('ADD', .07, T.m('MULTIPLY', fr, .75)), tr.outputs[0], gl.outputs[0]]); a = T.n('MixShader', [T.m('ADD', .03, T.m('MULTIPLY', .16, T.smooth(streak, .42, .75))), a.outputs[0], dust.outputs[0]]); T.L.new(a.outputs[0], out.inputs[0]); return m
    b = T.n('BsdfPrincipled', {'Base Color': c, 'Roughness': rs, 'Metallic': metal, 'Specular IOR Level': .4}); 
    if normal is not None: T.L.new(normal, b.inputs['Normal'])
    if alpha is not None: T.L.new(alpha, b.inputs['Alpha'])
    if slot in ('canvas', 'canvas_b', 'curtain', 'shade', 'window_lit'):
        tl = T.n('BsdfTranslucent', {0: c}); sh = T.n('MixShader', [.35, b.outputs[0], tl.outputs[0]]); T.L.new(sh.outputs[0], out.inputs[0])
    elif slot in ('wallpaper', 'plaster'): T.L.new(T.n('MixShader', [geo.outputs['Backfacing'], b.outputs[0], T.n('BsdfTransparent').outputs[0]]).outputs[0], out.inputs[0])     # one-sided, as in the game
    else: T.L.new(b.outputs[0], out.inputs[0])
    if d.get('night'):
        e = lin(d.get('emit', '000000')); b.inputs['Emission Strength'].default_value = d['night'] * (1. if night else (.0 if d['tex'] else .25 if slot.startswith('neon') else .06))
        if d.get('emit'): b.inputs['Emission Color'].default_value = (*e, 1)
        else: T.L.new(c if not isinstance(c, tuple) else bc.outputs[0], b.inputs['Emission Color'])
    return m
def meshes(p):
    """bpy meshes of a piece: [(node, mesh, origin, slots)]"""
    r = []
    for node in bk.s_order(p):
        q = p.mesh_arrays(node)
        if not q: continue
        me = bpy.data.meshes.new(f'{p.name}.{node}'); V = []; N = []; U = []; C = []; T = []; mi = []; b = 0
        for i, (m, (v, n, u, c, t)) in enumerate(q.items()): V.append(v); N.append(n); U.append(u); C.append(c); T.append(t + b); mi.append(np.full(len(t), i)); b += len(v)
        V, N, U, C, T, mi = map(np.concatenate, (V, N, U, C, T, mi)); k = len(T); me.vertices.add(len(V)); me.vertices.foreach_set('co', V.astype('f4').ravel()); me.loops.add(k * 3); me.loops.foreach_set('vertex_index', T.astype('i4').ravel()); me.polygons.add(k); me.polygons.foreach_set('loop_start', np.arange(k, dtype='i4') * 3); me.polygons.foreach_set('material_index', mi.astype('i4')); me.update(calc_edges=True); me.polygons.foreach_set('use_smooth', np.ones(k, bool))
        me.uv_layers.new(name='UV').data.foreach_set('uv', U[T.ravel()].astype('f4').ravel()); me.color_attributes.new('Col', 'FLOAT_COLOR', 'POINT').data.foreach_set('color', C.astype('f4').ravel()); me.normals_split_custom_set_from_vertices(N.astype('f4'))
        r.append((node, me, p.origin.get(node, np.zeros(3)), list(q)))
    return r
class Scene:
    def __init__(s, night=False): kit.reset(); s.cache = {}; s.night = night; s.count = 0; s.tris = 0; s.seed = np.random.default_rng(5)
    def put(s, p, x=0, y=0, z=0, rot=0, swap=None, tint=None, scale=None):
        """Instance of a Piece. swap {'brick': 'brick_buff'}, tint {'trim': 'rrggbb'}."""
        if p.name not in s.cache: s.cache[p.name] = (meshes(p), p.tris())
        ms, n = s.cache[p.name]; X = Matrix.Translation((x, y, z)) @ Matrix.Rotation(math.radians(rot), 4, 'Z') @ Matrix.Diagonal((*(scale or (1, 1, 1)), 1)); s.tris += n; s.count += 1
        for node, me, o, slots in ms:
            names = []
            for q in slots: q2 = (swap or {}).get(M[q].get('group') or q, (swap or {}).get(q, q)) if (swap or {}) else q; q2 = q2 if q2 in M else q; names.append((q2, (tint or {}).get(q2)))
            k = f'{me.name}|{names}'; m2 = s.cache.get(k)
            if m2 is None:
                m2 = me.copy(); ix = np.empty(len(me.polygons), 'i4'); me.polygons.foreach_get('material_index', ix); m2.materials.clear()
                for a, t in names: m2.materials.append(material(a, t, s.night))
                m2.polygons.foreach_set('material_index', ix); s.cache[k] = m2
            ob = bpy.data.objects.new(k[:50], m2); ob.matrix_world = X @ Matrix.Translation(o); bpy.context.collection.objects.link(ob)
    def light(s, sun=(50, 215), strength=1., sky=.9, haze=1.):
        """sun = (elevation, compass azimuth in degrees; 180 = from -Y, the street side)."""
        sc = bpy.context.scene; w = sc.world; w.use_nodes = True; t = w.node_tree; t.nodes.clear(); o = t.nodes.new('ShaderNodeOutputWorld'); b = t.nodes.new('ShaderNodeBackground'); k = t.nodes.new('ShaderNodeTexSky')
        types = [i.identifier for i in k.bl_rna.properties['sky_type'].enum_items]; k.sky_type = 'MULTIPLE_SCATTERING' if 'MULTIPLE_SCATTERING' in types else 'NISHITA'; k.sun_disc = False; k.sun_elevation = math.radians(max(sun[0], 2)); k.sun_rotation = math.radians(sun[1]); t.links.new(k.outputs[0], b.inputs[0]); t.links.new(b.outputs[0], o.inputs[0]); b.inputs[1].default_value = .10 * sky
        if s.night: b.inputs[1].default_value = .0025
        L = bpy.data.lights.new('sun', 'SUN'); L.angle = .0093; L.energy = (3.6 * strength) if not s.night else .02; L.color = (1, .93, .82) if not s.night else (.6, .75, 1); ob = bpy.data.objects.new('sun', L); bpy.context.collection.objects.link(ob); e, a = math.radians(sun[0]), math.radians(sun[1]); d = Vector((math.sin(a) * math.cos(e), math.cos(a) * math.cos(e), math.sin(e))); ob.rotation_euler = d.to_track_quat('Z', 'Y').to_euler()
        sc.view_settings.view_transform = 'AgX'; sc.view_settings.look = 'AgX - Medium High Contrast'; sc.view_settings.exposure = .55 if not s.night else .6
    def ground(s, slot='concrete', z=0, size=60, tile=None):
        P = bk.Piece('ground' + slot); u = size / M[slot]['tile']; P.add([(-size, -size, z), (size, -size, z), (size, size, z), (-size, size, z)], [[0, 1, 2, 3]], [[(-u, -u), (u, -u), (u, u), (-u, u)]], slot); s.put(P)
    def shot(s, name, eye, look, lens=35, size=(900, 600), samples=24, exposure=None, sub=True):
        sc = bpy.context.scene; c = bpy.data.objects.get('cam')
        if not c: c = bpy.data.objects.new('cam', bpy.data.cameras.new('cam')); bpy.context.collection.objects.link(c); sc.camera = c
        c.data.lens = lens; c.location = eye; c.rotation_euler = (Vector(eye) - Vector(look)).to_track_quat('Z', 'Y').to_euler(); c.data.clip_end = 2000
        if exposure is not None: sc.view_settings.exposure = exposure
        sc.cycles.samples = samples; sc.render.use_simplify = True; sc.cycles.texture_limit_render = '2048'; sc.cycles.use_adaptive_sampling = True; sc.cycles.max_bounces = 6; sc.cycles.transparent_max_bounces = 12; sc.cycles.caustics_reflective = sc.cycles.caustics_refractive = False; sc.render.resolution_x, sc.render.resolution_y = size; sc.render.use_persistent_data = False; sc.render.image_settings.file_format = 'JPEG'; sc.render.image_settings.quality = 90; os.makedirs(bk.SHOTS, exist_ok=True); sc.render.filepath = f'{bk.SHOTS}/{name}.jpg'; bpy.ops.render.render(write_still=True); print('SHOT', sc.render.filepath, s.count, 'pieces', s.tris, 'tris', flush=True)
