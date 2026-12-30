from bk import *
import numpy as np, math
_G = {}
def letters(p, s, x, y, z, h, slot, depth=.02, font='serif', spacing=.12, align='c', bev=.0):
    """Raised letters from the fonts' outlines. x centre, y wall plane, z baseline."""
    import bpy, subprocess
    F = dict(serif='Bitstream Charter:bold', sans='FreeSans:bold', black='Inter:style=Black', deco='Inter:style=ExtraBold')[font]
    key = (s, h, font, depth)
    if key not in _G:
        f = subprocess.run(['fc-match', '-f', '%{file}', F], capture_output=True, text=True).stdout; c = bpy.data.curves.new('t', 'FONT'); c.font = bpy.data.fonts.load(f, check_existing=True); c.body = s; c.size = h * 1.38; c.extrude = depth / 2; c.bevel_depth = bev or min(.004, h * .015); c.bevel_resolution = 0; c.resolution_u = 6; c.space_character = 1 + spacing; c.align_x = 'CENTER'; o = bpy.data.objects.new('t', c); bpy.context.collection.objects.link(o); me = bpy.data.meshes.new_from_object(o.evaluated_get(bpy.context.evaluated_depsgraph_get())); me.calc_loop_triangles(); V = np.empty(len(me.vertices) * 3); me.vertices.foreach_get('co', V); T = np.empty(len(me.loop_triangles) * 3, 'i4'); me.loop_triangles.foreach_get('vertices', T); _G[key] = V.reshape(-1, 3), T.reshape(-1, 3); bpy.data.objects.remove(o)
    V, T = _G[key]; V = V[T.ravel()]; F = np.arange(len(V)).reshape(-1, 3); F = np.c_[F, F[:, 2]]; P = np.stack([x + V[:, 0], y - depth / 2 - V[:, 2], z + V[:, 1]], 1); p.add(P, F, p.autouv(P, F, slot), slot); return V[:, 0].min(), V[:, 0].max()
