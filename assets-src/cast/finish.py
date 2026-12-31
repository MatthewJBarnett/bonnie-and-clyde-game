"""From the modelled person to the files Unreal reads: UVs, baked textures, the shared skeleton, export and a check of the result.
Writes SourceArt/cast/<id>/body.glb (body, head, hair, clothes, one skeleton) and SourceArt/cast/<id>/hat_<name>.glb (rigid, in the space of the `hat` bone). Contract: docs/unreal/character.md and people.md. Lighter versions: levels.py."""
import bpy, math, os, sys, time, json, numpy as np, kit
from mathutils import Matrix
OUT = os.environ.get('CAST_OUT') or os.path.join(kit.ROOT, 'unreal', 'BonnieClyde', 'SourceArt', 'cast')  # CAST_OUT: another folder, for a trial
SIZE = {'head': 4096, 'body': 2048, 'jacket': 2048, 'trousers': 2048, 'waistcoat': 2048, 'shirt': 1024, 'tie': 1024, 'shoes': 1024, 'boots': 1024, 'hat': 1024, 'top': 2048, 'skirt': 2048, 'breeches': 2048, 'belt': 512, 'scarf': 1024, 'stockings': 512}

def axes():
    """how each bone is turned, the same for everybody: assets-src/characters/axes.json (docs/unreal/people.md)"""
    for f in (os.path.join(kit.ROOT, 'assets-src', 'characters', 'axes.json'), os.path.join(kit.ROOT, '.tmp', 'rig', 'axes.json')):
        if os.path.exists(f): return {n: np.array(m, float) for n, m in json.load(open(f)).items()}
    raise SystemExit('assets-src/characters/axes.json is missing: it is on swarm-wip until that is merged')

def rig(p):
    """the shared skeleton, as in assets-src/characters/rig.py but without scipy, which the Blender app does not have"""
    n_ = lambda v: v / np.linalg.norm(v); R = axes(); o = {n: np.array(p.bones[n][1]) for n in p.bones}; tab = [(b[0], b[1]) for b in __import__('base').bone_table()] + [('weapon', 'hand_r'), ('hat', 'head')]
    h, k1, k2, k4 = (o[n] for n in ('hand_r', 'finger1_r', 'finger2_r', 'finger4_r')); o['weapon'] = h * .30 + k2 * .70 + n_(np.cross(k1 - h, k4 - h)) * .030
    q = p.co[p.bodyv]; m = q[(np.abs(q[:, 0]) < .02 * p.height / 1.75) & (q[:, 2] > o['head'][2])]; t = m[m[:, 2].argmax()]; o['hat'] = np.array([0, t[1], t[2]])
    d = bpy.data.armatures.new('people'); a = bpy.data.objects.new('people', d); bpy.context.collection.objects.link(a); kit.select([a]); bpy.ops.object.mode_set(mode='EDIT')
    for n, par in tab:
        e = d.edit_bones.new(n); L = .06 if n not in p.bones else max(.012, float(np.linalg.norm(np.array(p.bones[n][2]) - o[n]))); M = np.eye(4); M[:3, :3] = R[n].T; M[:3, 3] = o[n]; e.tail = (0, L, 0); e.matrix = Matrix(M.tolist()); e.parent = d.edit_bones[par] if par else None; e.use_deform = n not in ('weapon', 'hat')
    bpy.ops.object.mode_set(mode='OBJECT'); return a

def edit(o, fn):
    kit.select([o]); bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='SELECT'); fn(); bpy.ops.object.mode_set(mode='OBJECT')

def unwrap(o, keep):
    """keep: the base's own layout, evened out so that every part of the skin gets the same number of pixels; otherwise cut by angle"""
    if keep: edit(o, lambda: (bpy.ops.uv.select_all(action='SELECT'), bpy.ops.uv.average_islands_scale(), bpy.ops.uv.pack_islands(margin=.004)))
    else: edit(o, lambda: bpy.ops.uv.smart_project(angle_limit=math.radians(80), island_margin=.0015, area_weight=.6))

def even_uv(p, faces, tfaces, weight=None):
    """a new layout for the head on the base's seams, stretched as little as possible. Returns (tfaces, uvs) for figure.piece"""
    ids = np.unique([i for f in faces for i in f]); mp = np.full(len(p.co), -1); mp[ids] = np.arange(len(ids)); o = kit.mesh('uv_', p.co[ids].tolist(), [[int(mp[i]) for i in f] for f in faces]); me = o.data; l = me.uv_layers.new(name='UVMap'); l.data.foreach_set('uv', np.array([p.T[i] for f in tfaces for i in f], 'f4').ravel())
    edit(o, lambda: (bpy.ops.uv.select_all(action='SELECT'), bpy.ops.uv.seams_from_islands(), bpy.ops.uv.unwrap(method='MINIMUM_STRETCH', iterations=40, no_flip=True, margin=.004)))
    q = np.empty(len(me.loops) * 2, 'f4'); me.uv_layers[0].data.foreach_get('uv', q); q = q.reshape(-1, 2); bpy.data.objects.remove(o); k = 0; T = []
    for f in faces: T.append(list(range(k, k + len(f)))); k += len(f)
    return T, q

def picture(o, kind, size, samples):
    """bakes one channel of all materials of o into one picture"""
    s = bpy.context.scene; s.cycles.samples = samples; im = bpy.data.images.new('bake', size, size, alpha=False, float_buffer=False); undo = []
    if kind != 'color': im.colorspace_settings.name = 'Non-Color'
    for m in o.data.materials:
        t = m.node_tree; b = kit.principled(m); out = next(n for n in t.nodes if n.type == 'OUTPUT_MATERIAL'); n = t.nodes.new('ShaderNodeTexImage'); n.image = im; t.nodes.active = n; undo.append((t, n, None, None, None))
        if kind in ('color', 'rough'):
            e = t.nodes.new('ShaderNodeEmission'); k = b.inputs['Base Color' if kind == 'color' else 'Roughness']
            if k.is_linked: t.links.new(k.links[0].from_socket, e.inputs[0])
            else: v = k.default_value; e.inputs[0].default_value = tuple(v) if kind == 'color' else (v, v, v, 1)
            t.links.new(e.outputs[0], out.inputs[0]); undo[-1] = (t, n, e, b, out)
    kit.select([o]); bpy.ops.object.bake(type='NORMAL' if kind == 'normal' else 'EMIT', margin=max(4, size // 256), use_clear=True)
    for t, n, e, b, out in undo:
        t.nodes.remove(n)
        if e: t.links.new(b.outputs[0], out.inputs[0]); t.nodes.remove(e)
    a = np.empty(size * size * 4, 'f4'); im.pixels.foreach_get(a); bpy.data.images.remove(im); return a.reshape(size, size, 4)

def keep(name, a, folder, srgb, quality=93):
    """writes the picture next to the build and loads it back, so that the export carries the small file"""
    h, w = a.shape[:2]; im = bpy.data.images.new(name, w, h, alpha=False); im.colorspace_settings.name = 'sRGB' if srgb else 'Non-Color'; im.pixels.foreach_set(a.astype('f4').ravel()); im.file_format = 'JPEG'; im.filepath_raw = os.path.join(folder, name + '.jpg'); im.save(quality=quality); f = im.filepath_raw; bpy.data.images.remove(im); im = bpy.data.images.load(f); im.name = name; im.colorspace_settings.name = 'sRGB' if srgb else 'Non-Color'; return im

def relief_of(high, low, size):
    """what the fine mesh shows and the light one has not, as a normal map for the light one (same layout)"""
    s = bpy.context.scene; s.cycles.samples = 2; im = bpy.data.images.new('bake', size, size, alpha=False, float_buffer=False); im.colorspace_settings.name = 'Non-Color'; m = bpy.data.materials.new('light_'); m.use_nodes = True; n = m.node_tree.nodes.new('ShaderNodeTexImage'); n.image = im; m.node_tree.nodes.active = n; low.data.materials.clear(); low.data.materials.append(m)
    kit.select([high, low]); bpy.context.view_layer.objects.active = low; bpy.ops.object.bake(type='NORMAL', margin=max(4, size // 256), use_clear=True, use_selected_to_active=True, cage_extrusion=.0012, max_ray_distance=.0030); a = np.empty(size * size * 4, 'f4'); im.pixels.foreach_get(a); bpy.data.images.remove(im); bpy.data.materials.remove(m); return a.reshape(size, size, 4)

def bake(o, matname, size, folder, sss=None, spec=.4, low=None):
    """replaces the painted materials of o by one with textures"""
    t0 = time.time(); c = picture(o, 'color', size, 2); q = min(size, 2048); r = picture(o, 'rough', q, 2)[..., 0]; n = relief_of(o, low, size) if low else picture(o, 'normal', size, 2); orm = np.ones((q, q, 4), 'f4'); orm[..., 1] = r; orm[..., 2] = 0
    base = o.name.replace('.', '_'); C, N, M = keep(base + '_color', c, folder, True), keep(base + '_normal', n, folder, False, 96), keep(base + '_orm', orm, folder, False); old = bpy.data.materials.get(matname)
    if old: old.name = matname + '_painted'  # or the new one would be called .001
    if low: q = o.name; bpy.data.objects.remove(o); o = low; o.name = o.data.name = q
    o.data.materials.clear(); m = bpy.data.materials.new(matname); m.use_nodes = True; t = m.node_tree; b = kit.principled(m); tx = []
    for im in (C, N, M): q = t.nodes.new('ShaderNodeTexImage'); q.image = im; tx.append(q)
    t.links.new(tx[0].outputs[0], b.inputs['Base Color']); nm = t.nodes.new('ShaderNodeNormalMap'); t.links.new(tx[1].outputs[0], nm.inputs[1]); t.links.new(nm.outputs[0], b.inputs['Normal']); sp = t.nodes.new('ShaderNodeSeparateColor'); t.links.new(tx[2].outputs[0], sp.inputs[0]); t.links.new(sp.outputs[1], b.inputs['Roughness']); t.links.new(sp.outputs[2], b.inputs['Metallic'])
    b.inputs['Specular IOR Level'].default_value = spec
    if sss: b.inputs['Subsurface Weight'].default_value = 1; b.inputs['Subsurface Radius'].default_value = sss[0]; b.inputs['Subsurface Scale'].default_value = sss[1]
    o.data.materials.append(m); o.data.polygons.foreach_set('material_index', np.zeros(len(o.data.polygons), 'i4')); print('BAKED', o.name, size, round(time.time() - t0, 1), 's'); return o

def join_keyed(name, objs):
    """joins parts that have expressions; every part keeps its own share of each"""
    names = [k.name for o in objs if o.data.shape_keys for k in o.data.shape_keys.key_blocks]; names = list(dict.fromkeys(names)); parts = []
    for o in objs:
        n = len(o.data.vertices); r = np.empty(n * 3, 'f4'); o.data.vertices.foreach_get('co', r); K = {}
        if o.data.shape_keys:
            for k in o.data.shape_keys.key_blocks: c = np.empty(n * 3, 'f4'); k.data.foreach_get('co', c); K[k.name] = c
            o.shape_key_clear()
        parts.append((r, K))
    kit.select(objs); bpy.ops.object.join(); o = objs[0]; o.name = o.data.name = name + '_'; [bpy.data.meshes.remove(m) for m in list(bpy.data.meshes) if m.users == 0]; o.name = o.data.name = name
    for k in names: b = o.shape_key_add(name=k); b.value = 0; b.data.foreach_set('co', np.concatenate([K.get(k, r) for r, K in parts]))
    return o

def limit_weights(o, n=8):
    lone = [v.index for v in o.data.vertices if sum(g.weight for g in v.groups) < .01]  # a vertex that hangs on no bone makes the exporter add one of its own, and then the mesh refuses the shared skeleton
    if lone:
        from mathutils.kdtree import KDTree
        ok = [v for v in o.data.vertices if sum(g.weight for g in v.groups) >= .01]; k = KDTree(len(ok)); [k.insert(v.co, i) for i, v in enumerate(ok)]; k.balance(); names = {g.index: g for g in o.vertex_groups}
        for i in lone:
            for g in [(q.group, q.weight) for q in ok[k.find(o.data.vertices[i].co)[1]].groups]: names[g[0]].add([i], g[1], 'REPLACE')
        print(o.name, len(lone), 'vertices without a bone, given their neighbour\'s')
    kit.select([o]); bpy.ops.object.vertex_group_limit_total(group_select_mode='ALL', limit=n); bpy.ops.object.vertex_group_normalize_all(group_select_mode='ALL', lock_active=False)

def export(who, p, parts, hats, scale=1.):
    """parts: name -> object. Textures at `scale` of their full size"""
    folder = os.path.join(kit.ROOT, '.tmp', 'cast', who); os.makedirs(folder, exist_ok=True); dst = os.path.join(OUT, who); os.makedirs(dst, exist_ok=True); arm = rig(p); arm.name = who; skin = ((1., .42, .25), .0012); t0 = time.time()
    extra = parts.pop('_with_head'); near, far = parts.pop('_coarse'); import levels; levels.trim(parts, extra); names = list(parts)
    for n in names:
        o = parts[n]
        k = 'head' if n == 'head' else 'body' if n == 'body' else n.split('_')[-1]
        if n.startswith('hair'): continue
        if k in ('glasses', 'fur'): continue  # plain or see-through materials, nothing to bake
        if n != 'head': unwrap(o, n == 'body')
        parts[n] = bake(o, {'head': 'skin_head', 'body': 'skin_hands', 'shirt': 'cotton_shirt', 'tie': 'silk_tie', 'shoes': 'leather_shoes', 'boots': 'leather_boots', 'belt': 'leather_belt', 'top': 'cloth_top', 'skirt': 'cloth_skirt', 'scarf': 'silk_scarf', 'stockings': 'nylon_stockings'}.get(k, 'wool_' + k), max(256, int(SIZE.get(k, 1024) * scale)), folder, skin if k in ('head', 'body') else None, low=near if n == 'head' else None)
    light = levels.lighter(parts, extra, far)
    levels.palette(extra, 'teeth', lambda m, o: m.startswith(('teeth', 'tongue'))); levels.palette(extra, 'hair_brow', lambda m, o: m.startswith(('hair_', 'lash'))); parts['head'] = join_keyed('head', [parts['head'], *extra])
    for n, o in parts.items():
        o.parent = arm; m = o.modifiers.new('Armature', 'ARMATURE'); m.object = arm; limit_weights(o)
    f = os.path.join(dst, 'body.glb'); kit.select([arm, *parts.values()]); arg = dict(export_format='GLB', use_selection=True, export_yup=True, export_image_format='AUTO', export_cameras=False, export_lights=False)
    bpy.ops.export_scene.gltf(filepath=f, export_apply=False, export_animations=False, export_skins=True, export_morph=True, export_morph_normal=True, export_all_influences=True, export_def_bones=False, export_attributes=False, **arg); print('EXPORTED', os.path.relpath(f, kit.ROOT), os.path.getsize(f) // 1024, 'KB', kit.tris(parts.values()), 'tris')
    for n, o in hats.items():
        levels.fewer(o, levels.NEAR['hat']); unwrap(o, False); o = bake(o, 'felt_hat', max(256, int(SIZE['hat'] * scale)), folder); h = arm.data.bones['hat'].head_local; o.vertex_groups.clear(); o.data.transform(Matrix.Translation(-h)); o.name = o.data.name = n; g = os.path.join(dst, n + '.glb'); kit.select([o]); bpy.ops.export_scene.gltf(filepath=g, export_apply=False, export_animations=False, export_attributes=False, **arg); print('EXPORTED', os.path.relpath(g, kit.ROOT), os.path.getsize(g) // 1024, 'KB')
    for lv, L in enumerate(light, 1):
        for o in list(parts.values()): o.name = o.name + '_near' if not o.name.endswith('_near') else o.name
        done = []
        for n, bits in L.items():
            keyed = any(o.data.shape_keys for o in bits)
            if keyed: o = join_keyed(n, bits)
            else: kit.select(bits); len(bits) > 1 and bpy.ops.object.join(); o = bits[0]; o.name = o.data.name = n
            o.parent = arm; m = o.modifiers.new('Armature', 'ARMATURE'); m.object = arm; limit_weights(o); done.append(o)
        stand, own = {}, None  # materials of the near file go out by name only, without their pictures; the picture of plain colours stays
        for o in done:
            for q in o.material_slots:
                m = q.material
                if m.name.startswith('cloth_plain'): own = m; continue
                if m not in stand: n = m.name; m.name = n + '_near'; stand[m] = bpy.data.materials.new(n); stand[m].use_nodes = True
                q.material = stand[m]
        if own: im = bpy.data.images[own.name + '_color']; own.name, im.name = 'cloth_plain', 'cloth_plain_color'
        d = os.path.join(OUT + '_lod', who); os.makedirs(d, exist_ok=True); g = os.path.join(d, f'lod{lv}.glb'); kit.select([arm, *done]); bpy.ops.export_scene.gltf(filepath=g, export_apply=False, export_animations=False, export_skins=True, export_morph=True, export_morph_normal=True, export_all_influences=True, export_def_bones=False, export_attributes=False, **arg); print('EXPORTED', os.path.relpath(g, kit.ROOT), os.path.getsize(g) // 1024, 'KB', kit.tris(done), 'tris')
        for o in done: bpy.data.objects.remove(o)
        if own: own.name, im.name = f'done_{lv}', f'done_{lv}_color'
        for m, q in stand.items(): n = q.name; bpy.data.materials.remove(q); m.name = n
    print('finished in', round(time.time() - t0), 's'); return arm
