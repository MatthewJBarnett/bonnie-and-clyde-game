import sys, time; from geo import *; import head as h, splat as s
PAL = dict(tone=(.62,.40,.29), hair=(.06,.035,.02), eye=(.10,.16,.22))
def painted(p, B, kind):
    P = p.pos(B); a, n = p.bake(B); w, hh = p.px; G = bilinear(P.reshape(p.nv+1,p.nu+1,3), (np.arange(w)+.5)/w*p.nu, (np.arange(hh)+.5)/hh*p.nv); N0 = norm(bilinear(p.normals(P), (np.arange(w)+.5)/w*p.nu, (np.arange(hh)+.5)/hh*p.nv)); du = np.gradient(G,axis=1); dv = np.gradient(G,axis=0); T = norm(du-np.sum(du*N0,2,keepdims=True)*N0); Bt = norm(dv-np.sum(dv*N0,2,keepdims=True)*N0); x = n[...,:1]*2-1; y = n[...,1:2]*2-1; N = norm(T*x+Bt*y+N0*np.sqrt(np.maximum(0,1-x*x-y*y))); tone=A(PAL['tone']); hair=A(PAL['hair']); L=a[...,:1]*2; g=a[...,1:2]; b=a[...,2:]
    if kind=='eye': C = L*mix(A([.62,.58,.54]), A(PAL['eye']), g)
    else:
        C = tone*L; C = mix(C, C*A([1.12,.55,.50]), g); m = np.where(b>.65, (b-.7)/.3, np.where(b>.32,(b-.35)/.25*.75, b/.3*.35)); C = mix(C, hair*L, np.clip(m,0,1))
    return s.dense(G,2).reshape(-1,3), norm(s.dense(N,2)).reshape(-1,3), s.dense(C,2).reshape(-1,3)
import os; PAINT = os.environ.get('PAINT')
for w in (sys.argv[1:] or ['m']):
    t = time.time(); fem = 1. if w[0] == 'f' else 0.; H = h.params(fem); k = w[2:]
    if k: H = h.morph_params(H, (h.FACES_F if fem else h.FACES_M)[k])
    if PAINT:
        old = H['age']; hp = Patch('h','s',h.head_f(H),h.NU,h.NV,(1024,1024),paint=h.head_paint(H,1,old),bump=h.head_bump(H,1,old)); ep = Patch('e','s',h.eye_f(H['eye']),24,8,(256,256),paint=h.eye_paint); ea = Patch('e','s',h.ear_patch(0),24,8,(256,128),paint=h.ear_paint); q=A([-1,1,1]); c=[painted(hp,None,'skin')]
        for p,k in((ep,'eye'),(ea,'skin')): x=painted(p,None,k); c+=[x,(x[0]*q,x[1]*q,x[2])]
        s.render(c,[0,40,90],(520,640),2100,(0,-.03,0),'headp_'+w); print(time.time()-t); continue
    c = s.cloud(h.head_f(H), h.NU * 4, h.NV * 4, up=3) + s.cloud(h.eye_f(H['eye']), 40, 30, up=2, col=(.7, .7, .66), mirror=True) + s.cloud(h.ear_patch(0), 48, 24, up=5, col=(.62, .38, .28), mirror=True)
    s.render(c, [0, 40, 90, (0, -30)], (400, 520), 1650, (0, -.04, 0), 'head_' + w); print(w, time.time() - t)
