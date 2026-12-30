"""Shows surfaces in sunlight: tools/blender.sh assets-src/materials/look.py <res> <name>... -> shots/blender/mat_<name>.png (whole tile twice, then close)."""
import bpy, os, sys, json, math
import kit
from PIL import Image
a = sys.argv[1:]; res = int(a[0]); D = os.path.join(kit.ROOT, 'unreal/BonnieClyde/SourceArt/materials') if res == 4096 else os.path.join(kit.ROOT, '.tmp/matprev')
FLOOR = ('ground', 'floor', 'fabric', 'paper')
for name in a[1:]:
    J = json.load(open(f'{D}/{name}/{name}.json')); W = J['size_m'][0]; s = kit.reset(); s.render.threads = 3; s.view_settings.view_transform = 'AgX'; s.view_settings.exposure = .35; m = bpy.data.materials.new('m'); m.use_nodes = True; t = m.node_tree; b = kit.principled(m); L = t.links
    def img(k, col=False):
        n = t.nodes.new('ShaderNodeTexImage'); n.image = bpy.data.images.load(f'{D}/' + J['maps'][k]); n.image.colorspace_settings.name = 'sRGB' if col else 'Non-Color'; return n
    bc, nr, orm = img('basecolor', 1), img('normal'), img('orm'); sep = t.nodes.new('ShaderNodeSeparateColor'); L.new(orm.outputs[0], sep.inputs[0]); L.new(sep.outputs[1], b.inputs['Roughness']); L.new(sep.outputs[2], b.inputs['Metallic'])
    ml = t.nodes.new('ShaderNodeMix'); ml.data_type = 'RGBA'; ml.blend_type = 'MULTIPLY'; ml.inputs[0].default_value = .55; L.new(bc.outputs[0], ml.inputs[6]); L.new(sep.outputs[0], ml.inputs[7]); L.new(ml.outputs[2], b.inputs['Base Color'])
    s2 = t.nodes.new('ShaderNodeSeparateColor'); c2 = t.nodes.new('ShaderNodeCombineColor'); inv = t.nodes.new('ShaderNodeMath'); inv.operation = 'SUBTRACT'; inv.inputs[0].default_value = 1; L.new(nr.outputs[0], s2.inputs[0]); L.new(s2.outputs[0], c2.inputs[0]); L.new(s2.outputs[1], inv.inputs[1]); L.new(inv.outputs[0], c2.inputs[1]); L.new(s2.outputs[2], c2.inputs[2])
    nm = t.nodes.new('ShaderNodeNormalMap'); L.new(c2.outputs[0], nm.inputs['Color']); L.new(nm.outputs[0], b.inputs['Normal'])
    if 'basecolor' in J['maps'] and J['maps']['basecolor'].endswith('png'): L.new(bc.outputs[1], b.inputs['Alpha'])
    q = 1.5; o = kit.mesh('p', [(-q * W, -q * W, 0), (q * W, -q * W, 0), (q * W, q * W, 0), (-q * W, q * W, 0)], [(0, 1, 2, 3)], m); uv = o.data.uv_layers.new(); [setattr(uv.data[i], 'uv', x) for i, x in enumerate(((0, 0), (2 * q, 0), (2 * q, 2 * q), (0, 2 * q)))]
    bk = kit.mesh('bk', [(-9 * W, -9 * W, -.02 * W), (9 * W, -9 * W, -.02 * W), (9 * W, 9 * W, -.02 * W), (-9 * W, 9 * W, -.02 * W)], [(0, 1, 2, 3)], kit.material('bk', (.25, .2, .16), .9))
    # a ball beside it shows the roughness
    bpy.ops.mesh.primitive_uv_sphere_add(segments=96, ring_count=48, radius=.17 * W, location=(.42 * W, .1 * W, .17 * W)); ball = bpy.context.object; ball.data.materials.append(m); ball.data.shade_smooth()
    for l in ball.data.uv_layers[0].data: l.uv = (l.uv[0] * 1., l.uv[1] * .5)
    s.world.use_nodes = True; bg = next(n for n in s.world.node_tree.nodes if n.type == 'BACKGROUND'); bg.inputs[0].default_value = (.45, .6, .9, 1); bg.inputs[1].default_value = .7
    sun = bpy.data.lights.new('s', 'SUN'); sun.energy = 4.2; sun.angle = .01; sun.color = (1, .93, .82); so = bpy.data.objects.new('s', sun); so.rotation_euler = (math.radians(38), math.radians(-42), 0); s.collection.objects.link(so)
    c = bpy.data.cameras.new('c'); co = bpy.data.objects.new('c', c); s.collection.objects.link(co); s.camera = co; s.cycles.samples = 24; ims = []
    import mathutils
    for i, (p, tg, lens) in enumerate((((0, -1.35 * W, 1.05 * W), (0, 0, .02 * W), 42), ((-.18 * W, -.30 * W, .28 * W), (-.12 * W, -.08 * W, 0), 50))):
        s.render.resolution_x, s.render.resolution_y = (800, 640); c.lens = lens; co.location = p; co.rotation_euler = (mathutils.Vector(tg) - mathutils.Vector(p)).to_track_quat('-Z', 'Y').to_euler(); f = os.path.join(kit.ROOT, 'shots/blender', f'.mat{name}{i}.png'); s.render.filepath = f; bpy.ops.render.render(write_still=True); ims.append(Image.open(f).convert('RGB')); os.remove(f)
    r = Image.new('RGB', (1600, 640)); r.paste(ims[0], (0, 0)); r.paste(ims[1], (800, 0)); r.save(os.path.join(kit.ROOT, 'shots/blender', f'mat_{name}.png')); print('LOOK', name)
