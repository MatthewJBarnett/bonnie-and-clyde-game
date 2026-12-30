"""Shared Blender helpers. Model in Blender axes: Z up, metres, the FRONT of a model faces -Y (it becomes +Z in the game)."""
import bpy, math, os, sys
ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..'))

def reset():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    s = bpy.context.scene
    s.render.engine = 'CYCLES'; s.cycles.device = 'CPU'; s.cycles.samples = 24; s.cycles.use_denoising = True
    s.render.threads_mode = 'FIXED'; s.render.threads = int(os.environ.get('BC_THREADS', 2))
    if s.render.threads == 0 or os.environ.get('BC_THREADS') == '0': s.render.threads_mode = 'AUTO'
    use_gpu(s)
    w = bpy.data.worlds.new('World'); s.world = w
    return s

def use_gpu(s):
    """BC_GPU=METAL (or OPTIX, CUDA, HIP) renders on the graphics chip. Does nothing when it is not set or not there."""
    kind = os.environ.get('BC_GPU')
    if not kind: return
    try:
        c = bpy.context.preferences.addons['cycles'].preferences; c.compute_device_type = kind; c.get_devices()
        for d in c.devices: d.use = d.type == kind
        if any(d.use for d in c.devices): s.cycles.device = 'GPU'
    except Exception as e: print('No GPU:', e)

def material(name, color=(.5, .5, .5), rough=.7, metal=0., **inputs):
    """Plain PBR material (color is linear RGB). Reuse by name; add image textures on the Principled node for detail."""
    m = bpy.data.materials.get(name)
    if m: return m
    m = bpy.data.materials.new(name)
    if not m.node_tree: m.use_nodes = True
    b = principled(m); b.inputs['Base Color'].default_value = (*color[:3], 1); b.inputs['Roughness'].default_value = rough; b.inputs['Metallic'].default_value = metal
    for k, v in inputs.items(): b.inputs[k.replace('_', ' ')].default_value = v
    return m

def principled(m): return next(n for n in m.node_tree.nodes if n.type == 'BSDF_PRINCIPLED')

def mesh(name, verts, faces, mat=None, smooth=True, parent=None):
    me = bpy.data.meshes.new(name); me.from_pydata(verts, [], faces); me.update(); me.validate()
    o = bpy.data.objects.new(name, me); bpy.context.collection.objects.link(o)
    if mat: me.materials.append(mat)
    if smooth: me.shade_smooth()
    o.parent = parent
    return o

def apply_modifiers(o):
    dg = bpy.context.evaluated_depsgraph_get(); me = bpy.data.meshes.new_from_object(o.evaluated_get(dg)); o.modifiers.clear(); o.data = me; return o

def select(objs):
    bpy.context.view_layer.update()
    for o in bpy.context.view_layer.objects: o.select_set(False)
    objs = list(objs)
    for o in objs: o.select_set(True)
    if objs: bpy.context.view_layer.objects.active = objs[0]
    return objs

def lod(o, ratio, suffix):
    """Decimated copy named <name>_LOD<suffix>."""
    c = o.copy(); c.data = o.data.copy(); c.name = f'{o.name}_LOD{suffix}'; bpy.context.collection.objects.link(c)
    d = c.modifiers.new('dec', 'DECIMATE'); d.ratio = ratio; return c

def tris(objs=None):
    dg = bpy.context.evaluated_depsgraph_get(); n = 0
    for o in (objs or bpy.context.scene.objects):
        if o.type == 'MESH': me = o.evaluated_get(dg).to_mesh(); me.calc_loop_triangles(); n += len(me.loop_triangles)
    return n

def export(path, objs=None, animations=False):
    """Writes unreal/BonnieClyde/SourceArt/<path>.glb (modifiers applied, PNG textures)."""
    f = os.path.join(ROOT, 'unreal', 'BonnieClyde', 'SourceArt', path if path.endswith('.glb') else path + '.glb'); os.makedirs(os.path.dirname(f), exist_ok=True)
    if objs: select(objs)
    bpy.ops.export_scene.gltf(filepath=f, export_format='GLB', use_selection=bool(objs), export_apply=not animations, export_yup=True,
        export_animations=animations, export_image_format='AUTO', export_extras=True, export_cameras=False, export_lights=False)
    print('EXPORTED', os.path.relpath(f, ROOT), os.path.getsize(f) // 1024, 'KB', tris(objs), 'tris'); return f

def bake(o, path, size=1024, kind='COMBINED_COLOR', samples=8):
    """Bakes a material channel of o (needs UVs) to an image. kind: COLOR | ROUGHNESS | NORMAL | AO. Returns the image."""
    s = bpy.context.scene; s.cycles.samples = samples
    img = bpy.data.images.new(os.path.basename(path), size, size, alpha=False)
    if kind not in ('COLOR', 'COMBINED_COLOR'): img.colorspace_settings.name = 'Non-Color'
    nodes = []
    for m in o.data.materials:
        n = m.node_tree.nodes.new('ShaderNodeTexImage'); n.image = img; m.node_tree.nodes.active = n; nodes.append((m, n))
    select([o]); kw = dict(margin=8)
    if kind in ('COLOR', 'COMBINED_COLOR'): bpy.ops.object.bake(type='DIFFUSE', pass_filter={'COLOR'}, **kw)
    else: bpy.ops.object.bake(type=kind, **kw)
    for m, n in nodes: m.node_tree.nodes.remove(n)
    f = os.path.join(ROOT, '.tmp', 'bake', path + '.png'); os.makedirs(os.path.dirname(f), exist_ok=True); img.filepath_raw = f; img.file_format = 'PNG'; img.save(); return img

def preview(name, objs=None, size=(900, 600), views=((-1.1, -1.6, .7),), samples=24):
    """Renders shots/blender/<name>_<i>.png. Look at it with the Read tool."""
    import mathutils
    s = bpy.context.scene; s.cycles.samples = samples; s.render.resolution_x, s.render.resolution_y = size
    ms = [o for o in (objs or s.objects) if o.type == 'MESH']; pts = [o.matrix_world @ mathutils.Vector(c) for o in ms for c in o.bound_box]
    lo = mathutils.Vector([min(p[i] for p in pts) for i in range(3)]); hi = mathutils.Vector([max(p[i] for p in pts) for i in range(3)]); mid = (lo + hi) / 2; r = (hi - lo).length / 2
    made = []
    def add(n, d): o = bpy.data.objects.new(n, d); s.collection.objects.link(o); made.append(o); return o
    sun = bpy.data.lights.new('sun', 'SUN'); sun.energy = 3; sun.angle = .05; add('sun', sun).rotation_euler = (.8, .2, .6)
    if not s.world.node_tree: s.world.use_nodes = True
    bg = next((n for n in s.world.node_tree.nodes if n.type == 'BACKGROUND'), None)
    if bg: bg.inputs[0].default_value = (.55, .65, .8, 1); bg.inputs[1].default_value = .6
    fl = mesh('floor_', [(-50, -50, lo.z), (50, -50, lo.z), (50, 50, lo.z), (-50, 50, lo.z)], [(0, 1, 2, 3)], material('floor_', (.35, .32, .28), .9)); made.append(fl)
    cam = bpy.data.cameras.new('cam'); cam.lens = 50; c = add('cam', cam); s.camera = c
    for i, v in enumerate(views):
        d = mathutils.Vector(v).normalized(); c.location = mid + d * r * 3.1; c.rotation_euler = (-d).to_track_quat('-Z', 'Y').to_euler()
        s.render.filepath = os.path.join(ROOT, 'shots', 'blender', f'{name}_{i}.png'); bpy.ops.render.render(write_still=True); print('PREVIEW', s.render.filepath)
    for o in made: bpy.data.objects.remove(o)
    bpy.context.view_layer.update()
