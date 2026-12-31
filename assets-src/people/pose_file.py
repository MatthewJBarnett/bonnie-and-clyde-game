"""One moment of a clip of clips.py on a townsperson in Blender, read back from the file that the game gets."""
import os, kit
from mathutils import Vector as V, Matrix
import bpy
ART = os.path.join(os.environ.get('BC_ART_ROOT', kit.ROOT), 'unreal', 'BonnieClyde', 'SourceArt')

def from_file(a, who, name, t):
    """a clip of clips.py, read back from its file: every bone turned as in the game"""
    import check_clips as c
    b = c.Body(os.path.join(ART, 'characters', who, 'body.glb')); P, M, T = c.clip(os.path.join(ART, 'characters', 'anim', name + '.glb'), b); k = min(len(P) - 1, int(round(t / T * (len(P) - 1)))); up = Matrix(((1, 0, 0), (0, 0, -1), (0, 1, 0))); B = a.arm.pose.bones
    for q in b.order:
        n = b.names[q]
        if n not in B: continue
        W = up @ Matrix((M[k, q] @ b.restM[q].T).tolist()) @ up.transposed(); m = (W @ B[n].bone.matrix_local.to_3x3()).to_4x4(); m.translation = up @ V(P[k, q].tolist()) if n == 'hips' else B[n].matrix.translation; B[n].matrix = m; bpy.context.view_layer.update()
