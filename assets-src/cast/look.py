"""Exported files beside each other at a given distance, in daylight, as big as they are on a screen of 1080 lines at 90 degrees across.
tools/blender.sh assets-src/cast/look.py <id> <metres> <out.jpg> <folder of the ten>:<level 0-3> [more ...]     CROP=320x400 pixels, ZOOM=2 enlarges the picture afterwards"""
import sys, os, math, bpy, kit; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import studio; from mathutils import Vector; from PIL import Image
who, far, out, *what = sys.argv[1:]; far = float(far); os.environ['LIGHT'] = 'day'; W, H = map(int, os.environ.get('CROP', '320x400').split('x')); Z = float(os.environ.get('ZOOM', 1)); pics = []
for i, w in enumerate(what):
    D, lv = w.rsplit(':', 1); lv = int(lv); os.environ['CAST_OUT'] = D; os.environ['HAT'] = os.environ.get('HAT', '0'); s = kit.reset(); studio.setup(s); import importlib, check; importlib.reload(check); a = check.Actor(who, 'stand')
    if lv:  # the lighter file has no pictures: it takes those of the near one, as in the game
        mats = {m.name: m for o in a.objs if o.type == 'MESH' for m in o.data.materials}; hair = next((o for o in a.objs if o.name.startswith('hair_')), None); f = os.path.join(D + '_lod', who, f'lod{lv}.glb'); old = set(s.objects); bpy.ops.import_scene.gltf(filepath=f); new = [o for o in s.objects if o not in old]; [setattr(o, 'hide_render', True) for o in a.objs if o.type == 'MESH']
        for o in new:
            if o.type == 'MESH':
                for q in o.material_slots:
                    n = q.material.name.split('.')[0]
                    if n in mats and n != 'cloth_plain': q.material = mats[n]
                for m in o.modifiers:
                    if m.type == 'ARMATURE': m.object = a.arm
                o.parent = a.arm
    check.skins(); hd = a.arm.matrix_world @ a.arm.pose.bones['head'].head; at = Vector((hd.x, hd.y - .03, hd.z + float(os.environ.get('UP', .06)))); g = math.radians(float(os.environ.get('SIDE', 22))); c = bpy.data.objects.new('c', bpy.data.cameras.new('c')); s.collection.objects.link(c); s.camera = c; c.location = at + Vector((math.sin(g), -math.cos(g), .02)) * min(far, 5.5); c.rotation_euler = (at - c.location).to_track_quat('-Z', 'Y').to_euler(); c.data.sensor_fit = 'VERTICAL'; c.data.sensor_height = 36; c.data.lens = 18 / (9 / 16 * H / 1080) * min(far, 5.5) / far  # the studio ends at 7 m: further away means a wider lens
    s.render.resolution_x, s.render.resolution_y = W, H; s.cycles.samples = int(os.environ.get('SAMPLES', 16)); f = out + f'.{i}.png'; s.render.filepath = os.path.abspath(f); bpy.ops.render.render(write_still=True); m = Image.open(f).convert('RGB'); pics.append(m.resize((int(W * Z), int(H * Z)), Image.NEAREST if Z > 1 else Image.LANCZOS)); os.remove(f)
S = Image.new('RGB', (sum(m.width for m in pics), pics[0].height)); x = 0
for m in pics: S.paste(m, (x, 0)); x += m.width
S.save(out, quality=93); print('SAVED', out)
