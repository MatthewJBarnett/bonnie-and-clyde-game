"""tools/blender.sh assets-src/animals/clay.py [grid mm] [views] : the horse in grey clay -> shots/blender/animals_clay.jpg"""
import sys, os, math, time; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import bpy, kit, numpy as np, mathutils
from field import normals
V = mathutils.Vector
VIEWS = {'side': (90, 4, 5.6, (0, 0, 1.0), 1.5), 'right': (-90, 4, 5.6, (0, 0, 1.0), 1.5), 'right3': (-38, 8, 5.6, (0, 0, 1.0), 1.5), 'headr': (-70, 5, 2.1, (0, -1.10, 1.75), 1.5), 'front': (0, 4, 5.6, (0, 0, 1.05), 1.0), 'three': (40, 8, 5.6, (0, 0, 1.0), 1.5), 'behind': (180, 6, 5.6, (0, 0, 1.0), 1.0), 'rear3': (145, 10, 5.6, (0, 0, .95), 1.5), 'head': (90, 0, 1.9, (0, -1.22, 1.70), 1.5), 'head3': (35, 5, 1.9, (0, -1.20, 1.72), 1.5), 'headf': (8, -5, 1.9, (0, -1.25, 1.72), 1.0), 'strip': (90, 15, 5.4, (0, 0, .92), 1.35), 'fore': (75, 4, 2.4, (.15, -.52, .45), 1.0), 'hind': (100, 4, 2.4, (.15, .68, .45), 1.0), 'hindb': (170, 4, 2.4, (.0, .72, .45), 1.0), 'foref': (15, 4, 2.4, (.0, -.52, .45), 1.0), 'collar': (55, 8, 2.6, (.05, -.55, 1.25), 1.3), 'rear': (150, 12, 3.4, (0, .5, 1.15), 1.2), 'eye': (75, 3, .7, (.1, -1.17, 1.80), 1.0), 'nose': (60, 0, .8, (.05, -1.40, 1.48), 1.0), 'top': (90, 80, 5.6, (0, 0, 1), 1.5)}
def scene(samples=16, day=False):
    s = kit.reset(); s.cycles.samples = samples; s.cycles.transparent_max_bounces = 48; s.view_settings.view_transform = 'AgX'; s.view_settings.look = 'AgX - Medium High Contrast'; s.world.use_nodes = True; bg = next(n for n in s.world.node_tree.nodes if n.type == 'BACKGROUND'); bg.inputs[0].default_value = (.55, .66, .85, 1); bg.inputs[1].default_value = .75 if day else .22; s.view_settings.exposure = -.55
    d = bpy.data.lights.new('sun', 'SUN'); d.energy = 4.6; d.angle = .01 if day else .08; d.color = (1, .94, .85); s_ = bpy.data.objects.new('sun', d); s.collection.objects.link(s_); s_.rotation_euler = V((-1.0, .75, -1.15)).to_track_quat('-Z', 'Y').to_euler(); s['sun'] = 1
    kit.mesh('ground', [(-30, -30, 0), (30, -30, 0), (30, 30, 0), (-30, 30, 0)], [(0, 1, 2, 3)], kit.material('ground', (.30, .27, .22), .95)); return s
def shoot(views, path, w=520, samples=16, lens=100, table=VIEWS, cols=0):
    from PIL import Image, ImageDraw
    s = bpy.context.scene; cam = bpy.data.cameras.new('cam'); c = bpy.data.objects.new('cam', cam); s.collection.objects.link(c); s.camera = c; s.cycles.samples = samples; ims = []; sun = bpy.data.objects['sun']; base = V((-1.0, .75, -1.15))
    for v in views:
        az, el, dist, t, asp = table[v]; a, e = math.radians(az), math.radians(el); d = V((math.sin(a) * math.cos(e), -math.cos(a) * math.cos(e), math.sin(e))); c.location = V(t) + d * dist; c.rotation_euler = (-d).to_track_quat('-Z', 'Y').to_euler(); cam.sensor_fit = 'VERTICAL'; cam.sensor_height = 24; cam.lens = 53 if dist > 3 else 60
        sun.rotation_euler = (mathutils.Matrix.Rotation(a - math.radians(20), 3, 'Z') @ V((.75, 1.0, -1.25))).to_track_quat('-Z', 'Y').to_euler() # from the front left of the picture
        s.render.resolution_x, s.render.resolution_y = int(w * asp), w; f = f'{path}_{v}.png'; s.render.filepath = f; bpy.ops.render.render(write_still=True); ims.append(Image.open(f).convert('RGB')); os.remove(f)
    rows, x = [[]], 0; lim = 2400
    for i in ims:
        if x + i.width > lim: rows.append([]); x = 0
        rows[-1].append(i); x += i.width
    S = Image.new('RGB', (max(sum(i.width for i in r) for r in rows), w * len(rows)))
    for k, r in enumerate(rows):
        x = 0
        for i in r: S.paste(i, (x, k * w)); x += i.width
    S.save(path + '.jpg', quality=90); print('PICTURE', path + '.jpg', S.size)
def show(name, P, F, mat, N=None):
    q = np.stack([P[:, 1], -P[:, 0], P[:, 2]], 1); me = bpy.data.meshes.new(name); me.vertices.add(len(q)); me.vertices.foreach_set('co', q.astype('f4').ravel()); k = F.shape[1]; me.loops.add(F.size); me.loops.foreach_set('vertex_index', F.astype('i4').ravel()); me.polygons.add(len(F)); me.polygons.foreach_set('loop_start', np.arange(0, F.size, k, dtype='i4')); me.polygons.foreach_set('loop_total', np.full(len(F), k, 'i4')); me.update(calc_edges=True); me.shade_smooth(); me.materials.append(mat); o = bpy.data.objects.new(name, me); bpy.context.collection.objects.link(o); return o
def eyes(c, r):
    for m in (1, -1): bpy.ops.mesh.primitive_uv_sphere_add(segments=32, ring_count=16, radius=r, location=(m * c[1], -c[0], c[2])); bpy.ops.object.shade_smooth(); bpy.context.object.data.materials.append(kit.material('eyeclay', (.08, .07, .06), .15))
if __name__ == '__main__':
    import shape, rig; h = float(sys.argv[1]) / 1000 if len(sys.argv) > 1 else .008; views = (sys.argv[2] if len(sys.argv) > 2 else 'side,three,front,behind').split(','); t = time.time(); P, F = shape.body(h); c = shape.EYE['c']; r = shape.EYE['r'] + .0015; print(len(P), 'points', round(time.time() - t, 1), 's')
    if os.environ.get('MULE'):
        Wt = rig.weights(P, F); print('most bones on a point', (Wt > 0).sum(1).max()); w = np.zeros((1, len(rig.NAMES))); w[0, rig.NAMES.index('head')] = 1; P, J = rig.reshape(np.r_[P, [c]], np.r_[Wt, w]); P, c = P[:-1], P[-1]; r *= .93
    print('withers', P[(np.abs(P[:, 0] - .4) < .1) & (np.abs(P[:, 1]) < .02)][:, 2].max(), 'length', np.ptp(P[np.abs(P[:, 2] - 1.1) < .2][:, 0]))
    scene(); clay = kit.material('clay', (.42, .41, .39), .62); show('horse', P, F, clay); eyes(c, r)
    out = os.path.join(kit.ROOT, 'shots', 'blender'); os.makedirs(out, exist_ok=True); shoot(views, os.path.join(out, sys.argv[3] if len(sys.argv) > 3 else 'animals_clay'), int(os.environ.get('W', 520)))
