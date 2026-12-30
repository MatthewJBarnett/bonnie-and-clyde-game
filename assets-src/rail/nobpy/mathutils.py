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
        if isinstance(o,Vector): return Vector((s.m@np.append(o.a,1))[:3]) if len(s.m)==4 else Vector(s.m@o.a)
        return Matrix(s.m@o.m)
    def copy(s): return Matrix(s.m.copy())
    def determinant(s): return float(np.linalg.det(s.m))
noise=types.SimpleNamespace(noise=lambda v: math.sin(v[0]*3.1+v[1]*1.7+v[2]*2.3)*.5)
sys.modules['mathutils.bvhtree']=types.SimpleNamespace(BVHTree=None)
sys.modules['mathutils.noise']=noise
