"""Copy in numpy of the dust wall in bc/environment_shaders.py, to look at it without Unreal. Change both together.
Writes docs/unreal/reference/dust_wall_shader.jpg: 650 m away at a sun of 38 degrees, 250 m at 60, 1500 m at 8."""
import numpy as np, os
from PIL import Image
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'); MADE = []
D = os.path.join(ROOT, 'unreal/BonnieClyde/SourceArt/environment/T_CloudNoise.png')
V=(np.asarray(Image.open(D)).reshape(8,128,8,128,4).transpose(0,2,1,3,4).reshape(64,128,128,4)/255.).astype('f4')
def tex(P):
    s=np.array([128,128,64],'f4');q=P*s-.5;i=np.floor(q).astype(int);f=(q-i).astype('f4');o=0
    for a in(0,1):
        for b in(0,1):
            for c in(0,1):
                w=np.abs(1-a-f[...,0])*np.abs(1-b-f[...,1])*np.abs(1-c-f[...,2]);o=o+w[...,None]*V[(i[...,2]+c)%64,(i[...,1]+b)%128,(i[...,0]+a)%128]
    return o
sat=lambda x:np.clip(x,0,1);SIZE=(1700.,2200.,700.);T=.13
def wall(Q):
    Big=tex(Q/960+np.array([-4*T,2*T,-8*T]))[...,0];Mid=tex(Q/320+np.array([-14*T,0,-30*T]))[...,1];Sm=tex(Q/96+np.array([-50*T,0,-110*T]))[...,1];K=sat(Q[...,2]/SIZE[2])
    Face=Q[...,0]+70*np.sin(K*3)-190*K**3+(Big-.5)*270+(Mid-.45)*130+(Sm-.45)*34
    Roof=SIZE[2]*(.74+.46*Big)+(Mid-.45)*160+(Sm-.45)*40-Q[...,2];Ends=SIZE[0]-np.abs(Q[...,1])+(Big-.5)*500
    return np.minimum(np.minimum(Face,Roof),np.minimum(Ends,SIZE[1]-Q[...,0]))
def go(name,dist,alt,az,look=0,W=640,H=360,steps=32,ev=13):
    x,y=np.meshgrid((np.arange(W)+.5)/W*2-1,1-(np.arange(H)+.5)/H*2);t=np.tan(np.radians(40));R=np.stack([np.ones_like(x),x*t,y*t*H/W+.22],-1);R/=np.linalg.norm(R,axis=-1,keepdims=True)
    O=np.array([-dist,0,1.7]);Q=R # +x of Q = deeper behind
    a,b=np.radians(alt),np.radians(az);S=np.array([-np.cos(a)*np.cos(b),np.cos(a)*np.sin(b),np.sin(a)])
    from math import pi
    lux={60:1e5,38:7e4,8:9e3}[alt]*.85;sun=np.array([1,.94,.86] if alt>30 else [1,.62,.33])*lux;sky=np.array([.8,.93,1.15])*{60:4300,38:3700,8:1500}[alt]
    inv=1/(Q+1e-9);lo=np.array([-260,-SIZE[0],-80]);hi=np.array([SIZE[1],SIZE[0],SIZE[2]*1.35]);A,B=(lo-O)*inv,(hi-O)*inv;t0=np.maximum(0,np.minimum(A,B).max(-1));t1=np.maximum(A,B).min(-1)
    down=Q[...,2]<0;g=np.where(down,1.7/np.maximum(-Q[...,2],1e-6),1e9);t1=np.minimum(t1,g);rng=np.random.default_rng(0);TT=t0+rng.random(t0.shape)*14;L=np.ones_like(t0);C=np.zeros(t0.shape+(3,));cos=(Q*S).sum(-1)
    G=.45;Ph=(1-G*G)/(12.566*np.maximum(1+G*G-2*G*cos,.02)**1.5)*.6+.4/12.566
    for i in range(steps):
        on=(TT<t1)&(L>.012)
        if not on.any():break
        P=O+Q*TT[...,None];p=P[on];d=wall(p);out=d<0;ds=np.where(out,np.maximum(-d*.62,3+(TT[on]-t0[on])*.004),(5+29*(1-L[on]))*(1+TT[on]*.0006));den=.055*sat(d/22+.06)*~out;gone=1-np.exp(-den*ds)
        d1=wall(p+S*38);d2=wall(p+S*130);lit=np.exp(-.03*np.maximum(d1,0)-.01*np.maximum(d2,0));K=sat(p[:,2]/SIZE[2]);soil=np.array([.24,.145,.08])+(np.array([.66,.44,.26])-np.array([.24,.145,.08]))*sat(K*1.25+.12)[:,None]
        op=(.22+.78*K)*np.exp(-.012*np.maximum(d,0));C[on]+=(L[on]*gone)[:,None]*soil*(sun*(lit*Ph[on]*2.2+.01*K)[:,None]+sky*np.array([1.35,.95,.58])*op[:,None]);L[on]*=1-gone;TT[on]+=ds
    bg=np.where(down[...,None],np.array([.25,.2,.14])*lux*np.sin(a)/pi+sky*.2,sky*(1+.6*np.exp(-np.maximum(Q[...,2:],0)*6)));air=(1-np.exp(-TT/30000))[...,None];C=C+(sky*1.1*(1-L)[...,None]-C)*air;I=bg*L[...,None]+C
    I=I/(1.2*2**ev);I=(I*(2.51*I+.03))/(I*(2.43*I+.59)+.14);MADE.append(Image.fromarray((sat(I)**(1/2.2)*255).astype('u1')))
go('w1',650,38,150);go('w2',250,60,100);go('w3',1500,8,120,ev=11)
o = Image.new('RGB', (640, 1080)); [o.paste(m, (0, 360 * i)) for i, m in enumerate(MADE)]; o.save(os.path.join(ROOT, 'docs/unreal/reference/dust_wall_shader.jpg'), quality=90)
