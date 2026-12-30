"""Honest look-dev: physical sky and sun, dirt ground, AgX. Views: direction tuples (fitted) or (eye, look, lens)."""
import bpy, math, os
from mathutils import Vector as V
import kit
def ground_mat():
    m = bpy.data.materials.get('stage_ground')
    if m: return m
    m = bpy.data.materials.new('stage_ground'); m.use_nodes = True; nt = m.node_tree; b = kit.principled(m); L = nt.links
    def n(t, **k): x = nt.nodes.new(t); [setattr(x, a, c) for a, c in k.items()]; return x
    g = n('ShaderNodeNewGeometry'); a = n('ShaderNodeTexNoise'); a.inputs['Scale'].default_value = .9; a.inputs['Detail'].default_value = 9; f = n('ShaderNodeTexNoise'); f.inputs['Scale'].default_value = 38; f.inputs['Detail'].default_value = 6; v = n('ShaderNodeTexVoronoi'); v.inputs['Scale'].default_value = 60
    for x in (a, f, v): L.new(g.outputs['Position'], x.inputs['Vector'])
    r = n('ShaderNodeValToRGB'); r.color_ramp.elements[0].color = (.12, .085, .055, 1); r.color_ramp.elements[1].color = (.30, .235, .165, 1); r.color_ramp.elements[0].position = .35; r.color_ramp.elements[1].position = .68; L.new(a.outputs[0], r.inputs[0])
    mx = n('ShaderNodeMath', operation='MULTIPLY_ADD'); L.new(f.outputs[0], mx.inputs[0]); mx.inputs[1].default_value = .6; L.new(v.outputs[0], mx.inputs[2]); bp = n('ShaderNodeBump'); bp.inputs['Distance'].default_value = .004; L.new(mx.outputs[0], bp.inputs['Height']); L.new(bp.outputs[0], b.inputs['Normal']); L.new(r.outputs[0], b.inputs['Base Color']); b.inputs['Roughness'].default_value = .95; return m
def shoot(name, objs, views=None, ctx=None, size=(900, 600), samples=24, sun=(.62, 2.35), ground=True, z0=None):
    s = bpy.context.scene; s.cycles.samples = samples; s.render.resolution_x, s.render.resolution_y = size; s.view_settings.view_transform = 'AgX'; s.view_settings.look = 'AgX - Medium High Contrast'; s.view_settings.exposure = float(next((a[5:] for a in __import__('sys').argv if a.startswith('--ev=')), 0)); made = []; keep = set(objs); hid = [o for o in s.objects if o.type == 'MESH' and o not in keep and not o.hide_render]
    for o in hid: o.hide_render = True
    bpy.context.view_layer.update(); pts = [o.matrix_world @ V(c) for o in objs for c in o.bound_box]; lo = V([min(p[i] for p in pts) for i in range(3)]); hi = V([max(p[i] for p in pts) for i in range(3)]); mid = (lo + hi) / 2; r = (hi - lo).length / 2
    w = s.world; w.use_nodes = True; nt = w.node_tree; nt.nodes.clear(); out = nt.nodes.new('ShaderNodeOutputWorld'); bg = nt.nodes.new('ShaderNodeBackground'); nt.links.new(bg.outputs[0], out.inputs[0]); sky = nt.nodes.new('ShaderNodeTexSky')
    try: sky.sky_type = 'MULTIPLE_SCATTERING'
    except Exception: pass
    sky.sun_elevation = sun[0]; sky.sun_rotation = sun[1]; sky.sun_disc = False; bg.inputs[1].default_value = .11; nt.links.new(sky.outputs[0], bg.inputs[0])
    l = bpy.data.lights.new('sun', 'SUN'); l.energy = 4.2; l.angle = .009; l.color = (1, .90, .76); so = bpy.data.objects.new('sun', l); s.collection.objects.link(so); made.append(so); d = V((-.55 if sun[1] < 3 else .55, -.62, .72)).normalized(); so.rotation_euler = d.to_track_quat('Z', 'Y').to_euler()
    if ground:
        g = kit.mesh('floor_', [(-900, -900, 0), (900, -900, 0), (900, 900, 0), (-900, 900, 0)], [(0, 1, 2, 3)], ground_mat()); g.location.z = (lo.z if z0 is None else z0) - .001; made.append(g)
    cam = bpy.data.cameras.new('cam'); c = bpy.data.objects.new('cam', cam); s.collection.objects.link(c); s.camera = c; made.append(c); cam.clip_end = 3000; fs = []
    for i, v in enumerate(views or ((-.9, -1.5, .55),)):
        if hasattr(v[0], '__len__'): e, t, f = v; c.location = V(e); cam.lens = f; q = V(t) - V(e)
        else: q = -V(v).normalized(); cam.lens = 55; c.location = mid - q * r * 3.75
        c.rotation_euler = q.to_track_quat('-Z', 'Y').to_euler(); f = os.path.join(kit.ROOT, 'shots', 'blender', f'{name}_{i}.png'); s.render.filepath = f; bpy.ops.render.render(write_still=True); print('SHOT', f, flush=True); fs.append(f)
    for o in made: bpy.data.objects.remove(o)
    for o in hid: o.hide_render = False
    return fs
