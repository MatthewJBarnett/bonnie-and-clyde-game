// Tree growth. Each variant becomes two meshes sharing one texture and a baked far view.
import * as THREE from 'three';
import {cell,cuv} from './atlas.js';
const V=(x=0,y=0,z=0)=>new THREE.Vector3(x,y,z),UP=V(0,1,0);
class Mesher{constructor(){this.p=[];this.n=[];this.u=[];this.c=[];this.w=[];this.i=[]}
 v(p,n,uv,c,w){this.p.push(p.x,p.y,p.z);this.n.push(n.x,n.y,n.z);this.u.push(uv[0],uv[1]);this.c.push(c[0],c[1],c[2]);this.w.push(w[0],w[1],w[2]);return this.p.length/3-1}
 geo(){const g=new THREE.BufferGeometry(),f=(a,k)=>new THREE.Float32BufferAttribute(a,k);g.setAttribute('position',f(this.p,3));g.setAttribute('normal',f(this.n,3));g.setAttribute('uv',f(this.u,2));g.setAttribute('color',f(this.c,3));g.setAttribute('aW',f(this.w,3));g.setIndex(this.i);g.computeBoundingSphere();g.computeBoundingBox();return g}}
// limb: {pts:[V],r:[...],lv}
function tube(m,l,sides,bend,bc,shade){const P=l.pts,t=V(),a=V(),b=V(),q=V(),n=V();let base=-1;for(let k=0;k<P.length;k++){t.subVectors(P[Math.min(k+1,P.length-1)],P[Math.max(0,k-1)]).normalize();if(k===0)a.crossVectors(t,Math.abs(t.y)>.9?V(1,0,0):UP).normalize();else a.addScaledVector(t,-a.dot(t)).normalize();b.crossVectors(t,a);const row=m.p.length/3;
  for(let s=0;s<=sides;s++){const A=s/sides*Math.PI*2;n.copy(a).multiplyScalar(Math.cos(A)).addScaledVector(b,Math.sin(A));const fl=l.flare&&k<2?1+l.flare[k]*(.5+.5*Math.cos(A*l.lobes)):1;q.copy(P[k]).addScaledVector(n,l.r[k]*fl);const sh=shade*(l.lv?.8:k===0?.62:.95);m.v(q,n,cuv(bc,s/sides*.98+.01,k%2?.985:.015),[sh,sh,sh],[0,bend(q),0])}
  if(k)for(let s=0;s<sides;s++){const x=base+s,y=row+s;m.i.push(x,x+1,y,y,x+1,y+1)}base=row}}
function card(m,p,x,y,cl,w,h,nc,col,bend,flut,dec,anchor){ // anchor .5 = centred, 0 = hangs up from the point
 const q=V(),n=V(),ids=[];for(const[s,t]of[[0,0],[1,0],[1,1],[0,1]]){q.copy(p).addScaledVector(x,(s-.5)*w).addScaledVector(y,(t-anchor)*h);n.subVectors(q,nc).normalize();ids.push(m.v(q,n,cuv(cl,s,t),col,[flut*(.4+t),bend(q),dec]))}const[a,b,c,d]=ids;m.i.push(a,b,c,a,c,d)}
export const SPECIES={
 pine:{n:3,bark:'bark',leaf:'pine',dec:0,flex:.55,shade:.95,col:[1,1,1]},
 oak:{n:3,bark:'bark',leaf:'oak',dec:1,flex:.35,shade:.95,col:[1,1,1]},
 hardwood:{n:2,bark:'barkpale',leaf:'cottonwood',dec:1,flex:.42,shade:.85,col:[.82,.9,.8]},
 cottonwood:{n:2,bark:'barkpale',leaf:'cottonwood',dec:1,flex:.6,shade:1.15,col:[1.12,1.1,1]},
 cypress:{n:2,bark:'barkpale',leaf:'cypress',dec:.6,flex:.4,shade:.8,col:[.95,.95,.9]},
 mesquite:{n:3,bark:'bark',leaf:'mesquite',dec:.3,flex:.5,shade:.85,col:[1.1,1.08,1]},
 cedar:{n:2,bark:'bark',leaf:'cedar',dec:0,flex:.35,shade:.9,col:[1,1,1]},
 dead:{n:3,bark:'barkpale',leaf:'twig',dec:0,flex:.25,shade:.98,col:[1,1,1],dead:true},
 orchard:{n:2,bark:'bark',leaf:'cottonwood',dec:1,flex:.4,shade:.9,col:[.86,.98,.8]},
};
const wob=(R,a)=>(R()-.5)*2*a;
function skeleton(kind,R,vi){const limbs=[],cl=[];const limb=(pts,r,lv,x={})=>{limbs.push({pts,r,lv,...x});return pts};const path=(p,d,L,n,gn,lift)=>{const out=[p.clone()],dd=d.clone().normalize(),q=p.clone();for(let i=0;i<n;i++){dd.x+=wob(R,gn);dd.y+=wob(R,gn)+lift;dd.z+=wob(R,gn);dd.normalize();q.addScaledVector(dd,L/n);out.push(q.clone())}out.dir=dd.clone();return out};
 const rad=(a,b,n)=>Array.from({length:n+1},(_,i)=>a+(b-a)*(i/n)**.8);let H,crown;
 if(kind==='pine'||kind==='cypress'){const cy=kind==='cypress';H=(cy?14:17)+R()*(cy?3:6)-(vi===2?6:0);const r0=cy?.42:.27+.08*R(),n=6;const pts=[V()];for(let i=1;i<=n;i++)pts.push(V(wob(R,.12)*i*.5,H*(i===1?.07:(i/n)**.95)*.97,wob(R,.12)*i*.5));const rr=pts.map((p,i)=>r0*(1-.86*p.y/H));limb(pts,rr,0,{flare:cy?[1.9,.5]:[.45,.08],lobes:cy?7:5});
  const y0=cy?.36:vi===2?.25:.46+R()*.08,whorls=cy?12:13;for(let w=0;w<whorls;w++){const t=w/(whorls-1),y=H*(y0+(1-y0)*t*.97),L=cy?(3.4+R()*1.5)*(1-t*.55):(3.1+R()*.9)*Math.pow(1-t,.65)*(.62+.6*Math.sin(Math.min(1,t*2.2+.25)*1.57))+.35;const k=cy?4:t>.85?3:5;const at=V();for(let q=0;q<k;q++){const a=w*2.4+q/k*6.283+wob(R,.4),i=Math.min(n-1,Math.floor(((y/H/.97))**(1/.95)*n)),f=(y-pts[i].y)/(pts[i+1].y-pts[i].y||1);at.lerpVectors(pts[i],pts[i+1],Math.min(1,Math.max(0,f)));const p=path(at,V(Math.sin(a),cy?.18:.32+t*.55,Math.cos(a)),L*(.8+R()*.4),2,.12,cy?.02:.07);limb(p,rad(r0*.2*(1-t*.6),.018,2),1);
     const e=p[2];cl.push({p:e.clone(),s:(cy?2.1:2.2)*(.72+.32*(1-t)),d:p.dir,mid:false});cl.push({p:p[1].clone().lerp(e,.35),s:(cy?1.9:1.9)*(.7+.3*(1-t)),d:p.dir,mid:true});if(cy&&R()<.55)cl.push({moss:true,p:p[1].clone().lerp(e,R()*.8),s:1.4+R()*1.3})}}cl.push({p:V(pts[n].x,H-.1,pts[n].z),s:cy?1.7:1.5,d:UP.clone()});crown=V(0,H*(y0+.5*(1-y0)),0)}
 else if(kind==='cedar'){H=5+R()*2.5;limb([V(),V(wob(R,.1),H*.5,wob(R,.1)),V(0,H*.95,0)],[.17,.1,.02],0,{flare:[.4,0],lobes:4});const n=54;for(let i=0;i<n;i++){const t=(i+.5)/n,y=.35+t*(H-.45),r=(1-t)**.8*1.75*(.72+R()*.3)*(t<.08?.75:1),a=i*2.4;cl.push({p:V(Math.sin(a)*r*.72,y,Math.cos(a)*r*.72),s:1.05+1.1*(1-t),d:V(Math.sin(a),.75,Math.cos(a)).normalize()})}crown=V(0,H*.38,0)}
 else{const S={oak:{H:10,r:.42,fork:.24,n:4,sp:1.02,len:.36,d:3,gn:.2,lift:.05,cs:1.95},hardwood:{H:15,r:.33,fork:.36,n:4,sp:.66,len:.29,d:3,gn:.13,lift:.09,cs:2.1},cottonwood:{H:17,r:.55,fork:.24,n:4,sp:.72,len:.33,d:3,gn:.14,lift:.07,cs:2.3},mesquite:{H:4.6,r:.15,fork:.07,n:4,sp:.85,len:.44,d:3,gn:.32,lift:.03,cs:1.15},dead:{H:8,r:.3,fork:.3,n:3,sp:.8,len:.36,d:3,gn:.26,lift:.03,cs:1.5},orchard:{H:4.6,r:.15,fork:.26,n:4,sp:.88,len:.31,d:2,gn:.18,lift:.08,cs:1.35}}[kind];
  H=S.H*(.86+R()*.3)*(kind==='dead'&&vi===2?.56:1);const fk=H*S.fork,r0=S.r*(kind==='dead'&&vi===2?.6:1)*(.9+R()*.25),lean=kind==='mesquite'?.2:.06;const tp=path(V(),V(wob(R,lean),1,wob(R,lean)),fk,3,.05,0);limb(tp,[r0*1.08,r0*.92,r0*.86,r0*.82],0,{flare:[.5,.1],lobes:5});
  const grow=(p,d,L,r,dep)=>{const q=path(p,d,L,dep>1?3:2,S.gn,S.lift),n=q.length-1;limb(q,rad(r,r*.52,n),S.d-dep+1);if(dep<=0){cl.push({p:q[n].clone(),s:S.cs*(.8+R()*.4),d:q.dir});if(R()<.8)cl.push({p:q[1].clone(),s:S.cs*(.7+R()*.35),d:q.dir,mid:true});return}
   const k=dep===S.d?3:2+(R()<.62?1:0),ph=R()*6.283;for(let i=0;i<k;i++){const a=ph+i/k*6.283+wob(R,.5),ax=V(Math.sin(a),0,Math.cos(a)),nd=q.dir.clone().addScaledVector(ax,.72+R()*.35).normalize();nd.y=Math.max(nd.y,-.05);grow(i===k-1&&dep>1?q[n-1]:q[n],nd,L*(.6+R()*.16),r*.56,dep-1)}
   if(dep===1)cl.push({p:q[n].clone(),s:S.cs*.95,d:q.dir,mid:true})};
  const nb=S.n+(R()<.4?1:0),ph=R()*6.283;for(let i=0;i<nb;i++){const a=ph+i/nb*6.283+wob(R,.35),el=i===0?.28:S.sp;grow(tp[i%2?3:2],V(Math.sin(a)*el,1,Math.cos(a)*el),H*S.len*(.85+R()*.3),r0*.6,S.d-1)}
  let y=0;for(const c of cl)y+=c.p.y;crown=V(0,y/(cl.length||1)*.86,0)}
 return{limbs,cl,H,crown}}
export function buildSpecies(ctx,kind,vi){const S=SPECIES[kind],R=ctx.makeRng('tree:'+kind+vi),sk=skeleton(kind,R,vi),bc=cell(S.bark),lc=cell(S.leaf),mc=cell('moss'),H=sk.H;const bend=q=>S.flex*H*Math.pow(Math.max(0,q.y)/H,1.6);
 let rad=1;for(const c of sk.cl)rad=Math.max(rad,c.p.distanceTo(sk.crown));const x=V(),y=V(),z=V();
 const make=lod=>{const m=new Mesher(),Q=ctx.makeRng('leaf:'+kind+vi);for(const l of sk.limbs){if(lod&&l.lv>(S.dead?2:1))continue;tube(m,lod&&l.lv?{...l,pts:[l.pts[0],l.pts.at(-1)],r:[l.r[0],l.r.at(-1)]}:l,lod?(l.lv?3:5):l.lv===0?9:l.lv===1?5:3,bend,bc,S.shade)}
  sk.cl.forEach((c,i)=>{if(c.moss){if(lod&&i%2)return;const a=Q()*3.14;x.set(Math.cos(a),0,Math.sin(a));y.set(0,1,0);for(const k of lod?[0]:[0,1]){if(k)x.set(-x.z,0,x.x);card(m,c.p,x,y,mc,c.s*.55,c.s,V(c.p.x*.2,c.p.y-1,c.p.z*.2),[1.05,1.08,1],bend,1.3,0,1)}return}
   const thin=lod&&(kind==='cedar'?i%3:i%2);if(thin)return;const out=c.p.distanceTo(sk.crown)/rad,ao=.5+.5*Math.min(1,out*1.15),up=.86+.18*(c.p.y/H),f=ao*up*(.9+Q()*.2),col=[S.col[0]*f,S.col[1]*f,S.col[2]*f*(.95+Q()*.1)];const n=lod?1:S.dead?2:kind==='cedar'?2:c.mid?2:3,s=c.s*(lod?kind==='cedar'?1.75:1.5:1);
   for(let k=0;k<n;k++){ // spray points along the branch, cards twist around it
    y.copy(c.d).multiplyScalar(.75);y.x+=wob(Q,.55);y.y+=wob(Q,.35)+(kind==='pine'||S.dead?.4:.15);y.z+=wob(Q,.55);y.normalize();const a=k/n*3.14+Q()*.9;z.set(Math.sin(a),.35,Math.cos(a));x.crossVectors(y,z).normalize();const nc=V().copy(sk.crown).lerp(c.p,.25);nc.y-=rad*.25;card(m,c.p,x,y,lc,s,s,nc,col,bend,S.dead?.15:1,S.dec,S.dead?.05:.36)}});return m.geo()};
 const g0=make(0),g1=make(1),b=g0.boundingBox,r=Math.max(-b.min.x,b.max.x,-b.min.z,b.max.z);return{kind,vi,S,H:b.max.y,R:r,geo:[g0,g1],trunk:sk.limbs[0].r[1],dec:S.dec}}
// far views: 8 headings per variant, colour plus object-space normal
export function bakeImpostors(ctx,vars,map){const R=ctx.renderer,C={low:96,medium:128}[ctx.quality]||192,nv=vars.length,rt=new THREE.WebGLRenderTarget(C*8,C*nv,{count:2,depthBuffer:true,type:THREE.UnsignedByteType,generateMipmaps:false,minFilter:THREE.LinearFilter,magFilter:THREE.LinearFilter});for(const t of rt.textures){t.generateMipmaps=true;t.minFilter=THREE.LinearMipmapLinearFilter}rt.textures[0].colorSpace=THREE.SRGBColorSpace;rt.textures[0].anisotropy=2;
 const m=new THREE.ShaderMaterial({glslVersion:THREE.GLSL3,side:THREE.DoubleSide,toneMapped:false,fog:false,blending:THREE.NoBlending,uniforms:{t:{value:map}},vertexShader:'in vec3 color;out vec2 vU;out vec3 vN,vC;void main(){vU=uv;vN=normal;vC=color;gl_Position=projectionMatrix*modelViewMatrix*vec4(position,1.);}',fragmentShader:'precision highp float;layout(location=0) out vec4 o0;layout(location=1) out vec4 o1;uniform sampler2D t;in vec2 vU;in vec3 vN,vC;void main(){vec4 c=texture(t,vU);if(c.a<.35)discard;o0=vec4(c.rgb*vC,1.);o1=vec4(normalize(vN)*.5+.5,1.);}'});
 const sc=new THREE.Scene(),me=new THREE.Mesh(vars[0].geo[0],m);me.frustumCulled=false;sc.add(me);const cam=new THREE.OrthographicCamera(-1,1,1,-1,.1,200),old=R.getRenderTarget(),ac=R.autoClear,oc=R.getClearColor(new THREE.Color()),oa=R.getClearAlpha(),sm=R.shadowMap.autoUpdate;R.shadowMap.autoUpdate=false;R.autoClear=false;R.setClearColor(0x000000,0);R.setRenderTarget(rt);R.clear();const uV=[];
 rt.scissorTest=true;vars.forEach((v,i)=>{const hw=v.R*1.04,H=v.H*1.03;uV.push(new THREE.Vector4(hw,H,-.12,v.dec));me.geometry=v.geo[0];cam.left=-hw;cam.right=hw;cam.bottom=-.12;cam.top=H-.12;cam.updateProjectionMatrix();for(let k=0;k<8;k++){const a=k/8*Math.PI*2;cam.position.set(Math.sin(a)*60,0,Math.cos(a)*60);cam.lookAt(0,0,0);cam.updateMatrixWorld();rt.viewport.set(k*C+1,i*C+1,C-2,C-2);rt.scissor.copy(rt.viewport);R.setRenderTarget(rt);R.render(sc,cam)}});
 rt.scissorTest=false;R.setRenderTarget(old);R.autoClear=ac;R.setClearColor(oc,oa);R.shadowMap.autoUpdate=sm;m.dispose();return{rt,uV,C}}
