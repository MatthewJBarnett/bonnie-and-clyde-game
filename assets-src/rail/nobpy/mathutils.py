"""Small pure Python stand-in for the parts of Blender's mathutils that the modelling scripts use."""
import math, numpy as np, sys, types
class Vector:
    __slots__=('a',)
    def __init__(s,a=(0,0,0)): s.a=np.array([float(x) for x in a])
    def __iter__(s): return iter(s.a.tolist())
    def __len__(s): return len(s.a)
    def __getitem__(s,i): return float(s.a[i])
    def __setitem__(s,i,v): s.a[i]=v
    def __add__(s,o): return Vector(s.a+Vector(o).a)
    __radd__=__add__
    def __sub__(s,o): return Vector(s.a-Vector(o).a)
    def __mul__(s,k): return Vector(s.a*(k.a if isinstance(k,Vector) else float(k)))
    __rmul__=__mul__
    def __truediv__(s,k): return Vector(s.a/k)
    def __neg__(s): return Vector(-s.a)
    x=property(lambda s:float(s.a[0]),lambda s,v:s.a.__setitem__(0,v)); y=property(lambda s:float(s.a[1]),lambda s,v:s.a.__setitem__(1,v)); z=property(lambda s:float(s.a[2]),lambda s,v:s.a.__setitem__(2,v))
    length=property(lambda s:float(np.linalg.norm(s.a)))
    def normalized(s): l=s.length; return Vector(s.a/l) if l>1e-12 else Vector((0,0,0))
    def normalize(s): s.a=s.normalized().a
    def dot(s,o): return float(s.a@Vector(o).a)
    def cross(s,o): return Vector(np.cross(s.a,Vector(o).a))
    def lerp(s,o,t): return Vector(s.a*(1-t)+Vector(o).a*t)
    def copy(s): return Vector(s.a)
    def orthogonal(s): return s.cross((0,0,1)) if abs(s.normalized().z)<.9 else s.cross((0,1,0))
    def angle(s,o,d=0): return math.acos(max(-1,min(1,s.normalized().dot(o.normalized()))))
class Matrix:
    def __init__(s,m=None): s.m=np.eye(4) if m is None else np.array(m,float)
    @staticmethod
    def Translation(t): r=Matrix(); r.m[:3,3]=[float(x) for x in t]; return r
    @staticmethod
    def Rotation(a,n,ax):
        k={'X':(1,0,0),'Y':(0,1,0),'Z':(0,0,1)}.get(ax,ax) if isinstance(ax,str) else ax; k=Vector(k).normalized().a; K=np.array([[0,-k[2],k[1]],[k[2],0,-k[0]],[-k[1],k[0],0]]); R=np.eye(3)+math.sin(a)*K+(1-math.cos(a))*K@K; m=np.eye(n); m[:3,:3]=R; return Matrix(m)
    @staticmethod
    def Diagonal(d): return Matrix(np.diag(d))
    def __matmul__(s,o):
        if not isinstance(o,Matrix): o=Vector(o) if not isinstance(o,Vector) else o; return Vector((s.m@np.append(o.a,1))[:3]) if len(s.m)==4 else Vector(s.m@o.a)
        return Matrix(s.m@o.m)
    def copy(s): return Matrix(s.m.copy())
    def determinant(s): return float(np.linalg.det(s.m))

class Euler:
    def __init__(s,a,order='XYZ'): s.a=a
    def to_matrix(s): x,y,z=s.a; return Matrix((Matrix.Rotation(z,4,'Z')@Matrix.Rotation(y,4,'Y')@Matrix.Rotation(x,4,'X')).m[:3,:3])
Matrix.to_4x4=lambda s:(lambda m:(m.__setitem__((slice(0,3),slice(0,3)),s.m[:3,:3]),Matrix(m))[1])(np.eye(4))
Matrix.inverted=lambda s:Matrix(np.linalg.inv(s.m)); Matrix.transposed=lambda s:Matrix(s.m.T)
def _mi(s,m=None):
    s.m=np.eye(4) if m is None else np.array([list(r) for r in m] if isinstance(m,(tuple,list)) and isinstance(m[0],Vector) else m,float)
Matrix.__init__=_mi
Matrix.translation=property(lambda s:Vector(s.m[:3,3]),lambda s,v:s.m.__setitem__((slice(0,3),3),[float(x) for x in v]))
Vector.xy=property(lambda s:(s.x,s.y)); Vector.__eq__=lambda s,o:bool(np.allclose(s.a,Vector(o).a)); Vector.__hash__=None
import random as _r
_g=_r.Random(4); _p=list(range(256)); _g.shuffle(_p); _p+=_p
def _grad(h,x,y,z):
    h&=15; u=x if h<8 else y; v=y if h<4 else (x if h in (12,14) else z); return (u if h&1==0 else -u)+(v if h&2==0 else -v)
def _noise(v):
    x,y,z=v[0],v[1],v[2]; X,Y,Z=math.floor(x),math.floor(y),math.floor(z); x-=X;y-=Y;z-=Z; X&=255;Y&=255;Z&=255
    u=x*x*x*(x*(x*6-15)+10); w=y*y*y*(y*(y*6-15)+10); t=z*z*z*(z*(z*6-15)+10); A=_p[X]+Y;AA=_p[A]+Z;AB=_p[A+1]+Z;B=_p[X+1]+Y;BA=_p[B]+Z;BB=_p[B+1]+Z; l=lambda k,a,b:a+k*(b-a)
    return l(t,l(w,l(u,_grad(_p[AA],x,y,z),_grad(_p[BA],x-1,y,z)),l(u,_grad(_p[AB],x,y-1,z),_grad(_p[BB],x-1,y-1,z))),l(w,l(u,_grad(_p[AA+1],x,y,z-1),_grad(_p[BA+1],x-1,y,z-1)),l(u,_grad(_p[AB+1],x,y-1,z-1),_grad(_p[BB+1],x-1,y-1,z-1))))
noise=types.SimpleNamespace(noise=_noise)
sys.modules['mathutils.bvhtree']=types.SimpleNamespace(BVHTree=None); sys.modules['mathutils.noise']=noise
