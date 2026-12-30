"""Fast Cycles looks at meshes in the author frame."""
import sys, os; sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'lib'))
import bpy, math, numpy as np, mathutils
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'shots', 'blender', 'characters'); os.makedirs(OUT, exist_ok=True)
from core import bl
def scene(size=(1200, 700), samples=24, bg=.35):
    bpy.ops.wm.read_factory_settings(use_empty=True); s = bpy.context.scene; s.render.engine = 'CYCLES'; s.cycles.device = 'CPU'; s.cycles.samples = samples; s.cycles.use_denoising = True; s.render.threads_mode = 'FIXED'; s.render.threads = 3
    s.render.resolution_x, s.render.resolution_y = size; w = bpy.data.worlds.new('w'); s.world = w; w.use_nodes = True; b = next(n for n in w.node_tree.nodes if n.type == 'BACKGROUND'); b.inputs[0].default_value = (.8, .87, 1, 1); b.inputs[1].default_value = bg; s.view_settings.view_transform = 'AgX'; return s
def mat(name, col=(.55, .5, .46), rough=.55, **k):
    m = bpy.data.materials.new(name); m.use_nodes = True; b = next(n for n in m.node_tree.nodes if n.type == 'BSDF_PRINCIPLED'); b.inputs['Base Color'].default_value = (*col, 1); b.inputs['Roughness'].default_value = rough
    for a, v in k.items(): b.inputs[a.replace('_', ' ')].default_value = v
    return m
def obj(name, P, F, m=None, smooth=True, conv=True):
    me = bpy.data.meshes.new(name); V = bl(P) if conv else np.asarray(P); F = np.asarray(F).tolist()
    me.from_pydata(V.tolist(), [], F); me.update(); o = bpy.data.objects.new(name, me); bpy.context.collection.objects.link(o)
    if m: me.materials.append(m)
    if smooth: me.shade_smooth()
    return o
def light(loc, size, power, target=(0, 0, 0), col=(1, 1, 1)):
    l = bpy.data.lights.new('a', 'AREA'); l.size = size; l.energy = power; l.color = col; o = bpy.data.objects.new('a', l); bpy.context.collection.objects.link(o); o.location = loc; o.rotation_euler = (mathutils.Vector(target) - mathutils.Vector(loc)).to_track_quat('-Z', 'Y').to_euler(); return o
def studio(c, r):
    """key from the upper left front, soft fill, rim; c centre, r radius in metres (Blender axes)"""
    c = np.array(c); light(c + np.array([-2.2, -2.6, 2.0]) * r, r * 1.6, 95 * r * r, c, (1, .96, .9)); light(c + np.array([3.2, -2.2, .4]) * r, r * 3.5, 30 * r * r, c, (.9, .95, 1)); light(c + np.array([1.6, 3, 2.2]) * r, r * 1.5, 70 * r * r, c)
def shoot(name, views, c, r, lens=85, tile=None, crop=None):
    """views = [(yaw deg, pitch deg)]; one image per view, joined side by side"""
    from PIL import Image
    s = bpy.context.scene; cam = bpy.data.cameras.new('c'); cam.lens = lens; o = bpy.data.objects.new('c', cam); bpy.context.collection.objects.link(o); s.camera = o; ims = []
    asp = min(1, s.render.resolution_y / s.render.resolution_x) if s.render.resolution_x > s.render.resolution_y else 1; fov = 2 * math.atan(18 / lens) * asp; c = mathutils.Vector(c)
    if s.render.resolution_x <= s.render.resolution_y: fov = 2 * math.atan(18 / lens) * s.render.resolution_x / s.render.resolution_y
    for i, v in enumerate(views):
        cc, rr = (mathutils.Vector(v[2]), v[3]) if len(v) > 2 else (c, r); y, p = math.radians(v[0]), math.radians(v[1]); d = mathutils.Vector((math.sin(y) * math.cos(p), -math.cos(y) * math.cos(p), math.sin(p))); o.location = cc + d * rr / math.tan(fov / 2); o.rotation_euler = (-d).to_track_quat('-Z', 'Y').to_euler(); cam.clip_start = .01
        f = os.path.join(OUT, f'_{name}_{i}.png'); s.render.filepath = f; bpy.ops.render.render(write_still=True); ims.append(Image.open(f).convert('RGB'))
    W = sum(i.width for i in ims); H = ims[0].height; I = Image.new('RGB', (W, H)); x = 0
    for i in ims: I.paste(i, (x, 0)); x += i.width
    f = os.path.join(OUT, name + '.png'); I.save(f); [os.remove(os.path.join(OUT, f'_{name}_{i}.png')) for i in range(len(views))]; print('SHOT', f)
