// Building kit: collects geometry by material in local space, plus colliders, lights, spots, moving parts and usable things.
// Local frame: x right, z towards the street (front), y up from the floor. The same code runs "dry" (no geometry) to answer layout queries.
import * as THREE from 'three';
import {art} from './art.js';
// key -> [library material, options]
export const MAT={wd:['wood_dark'],wp:['wood_plank'],ww:['wood_white'],pl:['plaster'],mt:['metal'],ch:['chrome'],mb:['marble'],tl:['tile'],le:['leather'],cl:['cloth'],br:['brick_red'],bt:['brick_tan'],co:['concrete'],
 rs:['metal_rust'],cr:['metal_corrugated'],ru:['rubber'],pb:['paint_black'],hy:['hay'],dt:['dirt'],sd:['sand'],rk:['rock'],rf:['roof_shingle'],rt:['roof_tar'],gv:['gravel'],bk:['bark'],gd:['gold'],
 fn:['wood_dark',{scale:.45}],en:['plaster',{roughness:.28}],pa:['cloth',{scale:.5}]};
export const C={oak:0x8a5a32,walnut:0x4e2f1c,mahog:0x5c2a1a,pine:0xb58a56,grey:0x857a6a,cream:0xe6dcc0,white:0xe9e6dc,green:0x3f5a46,navy:0x2a3648,red:0x8a2c22,brass:0xd2a24c,steel:0x8e9296,iron:0x33332f,black:0x1c1a18,tan:0xb59a72,rust:0x8a4a2a,wine:0x5a1d22,enamel:0xefece2};
const M4=THREE.Matrix4,V3=THREE.Vector3,cc=new THREE.Color(),v=new V3(),n=new V3();
const lin=new Map(),rgb=h=>{let c=lin.get(h);if(!c){cc.set(h);lin.set(h,c=[cc.r,cc.g,cc.b])}return c};
export const mul=(h,k)=>{const f=s=>Math.max(0,Math.min(255,Math.round((h>>s&255)*k)));return f(16)<<16|f(8)<<8|f(0)};
class Part{constructor(){this.p=[];this.n=[];this.c=[];this.u=[];this.i=[]}}
export class Kit{
 constructor(o={}){this.dry=!!o.dry;this.r=o.rng;this.parts=new Map();this.m=new M4();this.yaw=0;this.stack=[];this.cols=[];this.lights=[];this.spots=[];this.covers=[];this.nodes=[];this.uses=[];this.anchors={registers:[],safes:[],doors:[]};this.jit=.05;this.root=o.root||this;this.tris=0}
 // ---- transforms
 push(x=0,y=0,z=0,h=0){this.stack.push([this.m.clone(),this.yaw]);this.m.multiply(new M4().makeRotationY(h).setPosition(x,y,z));this.yaw+=h;return this}
 tilt(rx,ry=0,rz=0){this.m.multiply(new M4().makeRotationFromEuler(new THREE.Euler(rx,ry,rz)));return this}
 pop(){[this.m,this.yaw]=this.stack.pop();return this}
 at(x,y,z,h,fn){this.push(x,y,z,h);fn(this);return this.pop()}
 W(x,y,z){return new V3(x,y,z).applyMatrix4(this.m)}
 // ---- geometry
 part(k){let p=this.parts.get(k);if(!p)this.parts.set(k,p=new Part());return p}
 tint(col,j=this.jit){const c=rgb(col),q=1+(this.r()-.5)*2*j;return[c[0]*q,c[1]*q,c[2]*q]}
 vert(P,x,y,z,nx,ny,nz,c,s,u=0,w=0){v.set(x,y,z).applyMatrix4(this.m);n.set(nx,ny,nz).transformDirection(this.m);P.p.push(v.x,v.y,v.z);P.n.push(n.x,n.y,n.z);P.c.push(c[0]*s,c[1]*s,c[2]*s);P.u.push(u,w);return P.p.length/3-1}
 // four corners counter-clockwise seen from outside; s = shade per corner
 quad(k,col,a,b,c,d,s,uv){if(this.dry)return;const P=this.part(k),t=Array.isArray(col)?col:this.tint(col);const ux=b[0]-a[0],uy=b[1]-a[1],uz=b[2]-a[2],wx=d[0]-a[0],wy=d[1]-a[1],wz=d[2]-a[2];let nx=uy*wz-uz*wy,ny=uz*wx-ux*wz,nz=ux*wy-uy*wx;const m=Math.hypot(nx,ny,nz)||1;nx/=m;ny/=m;nz/=m;s||=[1,1,1,1];uv||=[0,0,1,1];
  const i=this.vert(P,...a,nx,ny,nz,t,s[0],uv[0],uv[1]);this.vert(P,...b,nx,ny,nz,t,s[1],uv[2],uv[1]);this.vert(P,...c,nx,ny,nz,t,s[2],uv[2],uv[3]);this.vert(P,...d,nx,ny,nz,t,s[3],uv[0],uv[3]);P.i.push(i,i+1,i+2,i,i+2,i+3)}
 // box: centre x, bottom y, centre z. o.b = chamfer, o.f = faces 'fblrtd', o.ao = bottom shade
 box(k,col,x,y,z,w,h,d,o={}){if(this.dry)return;const t=this.tint(col,o.j),x0=x-w/2,x1=x+w/2,z0=z-d/2,z1=z+d/2,y0=y,y1=y+h,g=y<.06&&h>.25?(o.ao??.62):(o.ao??.9),f=o.f||(y<.004?'fblrt':'fblrtd'),b=Math.min(o.b||0,w*.4,h*.4,d*.4),S=[g,g,1,1];
  if(b){const a=x0+b,c=x1-b,e=z0+b,q=z1-b,m=y0+b*(y<.004?0:1),l=y1-b;
   this.quad(k,t,[a,m,z1],[c,m,z1],[c,l,z1],[a,l,z1],S);this.quad(k,t,[c,m,z0],[a,m,z0],[a,l,z0],[c,l,z0],S);this.quad(k,t,[x1,m,q],[x1,m,e],[x1,l,e],[x1,l,q],S);this.quad(k,t,[x0,m,e],[x0,m,q],[x0,l,q],[x0,l,e],S);this.quad(k,t,[a,y1,q],[c,y1,q],[c,y1,e],[a,y1,e]);
   const u=t.map(q=>q*1.12);this.quad(k,u,[a,l,z1],[c,l,z1],[c,y1,q],[a,y1,q]);this.quad(k,u,[c,l,z0],[a,l,z0],[a,y1,e],[c,y1,e]);this.quad(k,u,[x1,l,q],[x1,l,e],[c,y1,e],[c,y1,q]);this.quad(k,u,[x0,l,e],[x0,l,q],[a,y1,q],[a,y1,e]);
   this.quad(k,u,[c,m,z1],[x1,m,q],[x1,l,q],[c,l,z1],S);this.quad(k,u,[x1,m,e],[c,m,z0],[c,l,z0],[x1,l,e],S);this.quad(k,u,[a,m,z0],[x0,m,e],[x0,l,e],[a,l,z0],S);this.quad(k,u,[x0,m,q],[a,m,z1],[a,l,z1],[x0,l,q],S);
   for(const[X,x,Z,z]of[[c,x1,q,z1],[c,x1,e,z0],[a,x0,e,z0],[a,x0,q,z1]]){const s=(x>X)===(z>Z);this.quad(k,u,s?[X,l,z]:[x,l,Z],s?[x,l,Z]:[X,l,z],[X,y1,Z],[X,y1,Z])}
   if(y>=.004)this.quad(k,t,[a,m,e],[c,m,e],[c,m,q],[a,m,q],[.5,.5,.5,.5]);return}
  if(f.includes('f'))this.quad(k,t,[x0,y0,z1],[x1,y0,z1],[x1,y1,z1],[x0,y1,z1],S);if(f.includes('b'))this.quad(k,t,[x1,y0,z0],[x0,y0,z0],[x0,y1,z0],[x1,y1,z0],S);
  if(f.includes('r'))this.quad(k,t,[x1,y0,z1],[x1,y0,z0],[x1,y1,z0],[x1,y1,z1],S);if(f.includes('l'))this.quad(k,t,[x0,y0,z0],[x0,y0,z1],[x0,y1,z1],[x0,y1,z0],S);
  if(f.includes('t'))this.quad(k,t,[x0,y1,z1],[x1,y1,z1],[x1,y1,z0],[x0,y1,z0]);if(f.includes('d'))this.quad(k,t,[x0,y0,z0],[x1,y0,z0],[x1,y0,z1],[x0,y0,z1],[.7,.7,.7,.7])}
 // surface of revolution from [radius,height] pairs, bottom to top
 lathe(k,col,x,y,z,pr,seg=12,o={}){if(this.dry)return;const P=this.part(k),t=this.tint(col,o.j),a0=o.a0||0,a1=o.a1??6.28319,s0=P.p.length/3;const N=pr.length;
  for(let j=0;j<N;j++){const p=pr[Math.max(0,j-1)],q=pr[Math.min(N-1,j+1)];let dr=q[0]-p[0],dy=q[1]-p[1];const m=Math.hypot(dr,dy)||1,ny=-dr/m,nr=dy/m,sh=o.s?o.s[j]:1;for(let i=0;i<=seg;i++){const a=a0+(a1-a0)*i/seg,s=Math.sin(a),c=Math.cos(a);this.vert(P,x+s*pr[j][0],y+pr[j][1],z+c*pr[j][0],s*nr,ny,c*nr,t,sh)}}
  const w=seg+1;for(let j=0;j<N-1;j++)for(let i=0;i<seg;i++){const a=s0+j*w+i;P.i.push(a,a+1,a+w+1,a,a+w+1,a+w)}}
 cyl(k,col,x,y,z,r0,r1,h,seg=10,cap='t',o={}){if(this.dry)return;const g=y<.06&&h>.25?.62:1;this.lathe(k,col,x,y,z,[[r0,0],[r1,h]],seg,{...o,s:[g,1]});if(cap.includes('t')&&r1>.001)this.disc(k,col,x,y+h,z,r1,seg);if(cap.includes('d')&&r0>.001)this.disc(k,col,x,y,z,r0,seg,-1)}
 disc(k,col,x,y,z,r,seg=12,up=1){if(this.dry)return;const P=this.part(k),t=this.tint(col),c0=this.vert(P,x,y,z,0,up,0,t,1);for(let i=0;i<=seg;i++){const a=i/seg*6.28319;this.vert(P,x+Math.sin(a)*r,y,z+Math.cos(a)*r,0,up,0,t,up>0?1:.7)}for(let i=0;i<seg;i++)up>0?P.i.push(c0,c0+1+i,c0+2+i):P.i.push(c0,c0+2+i,c0+1+i)}
 ball(k,col,x,y,z,r,sy=1,seg=10,ri=6,b0=0,b1=Math.PI){const pr=[];for(let j=0;j<=ri;j++){const b=b0+(b1-b0)*j/ri;pr.push([Math.sin(b)*r,-Math.cos(b)*r*sy])}this.lathe(k,col,x,y,z,pr,seg)}
 // round or square bar between two points
 bar(k,col,a,b,r,seg=6,cap=false){if(this.dry)return;const P=this.part(k),t=this.tint(col);let dx=b[0]-a[0],dy=b[1]-a[1],dz=b[2]-a[2];const L=Math.hypot(dx,dy,dz)||1;dx/=L;dy/=L;dz/=L;let ax=0,ay=1,az=0;if(Math.abs(dy)>.9){ax=1;ay=0}let ux=ay*dz-az*dy,uy=az*dx-ax*dz,uz=ax*dy-ay*dx;const m=Math.hypot(ux,uy,uz);ux/=m;uy/=m;uz/=m;const wx=dy*uz-dz*uy,wy=dz*ux-dx*uz,wz=dx*uy-dy*ux;
  if(seg===4){const q=r*1.414;for(let i=0;i<4;i++){const e=i*1.5708+.7854,f=e+1.5708,g=(e+f)/2,p=(o,h)=>[o[0]+(ux*Math.cos(h)+wx*Math.sin(h))*q,o[1]+(uy*Math.cos(h)+wy*Math.sin(h))*q,o[2]+(uz*Math.cos(h)+wz*Math.sin(h))*q];this.quad(k,t,p(a,e),p(a,f),p(b,f),p(b,e))}if(cap)for(const[o,s]of[[a,-1],[b,1]]){const p=h=>[o[0]+(ux*Math.cos(h)+wx*Math.sin(h))*q,o[1]+(uy*Math.cos(h)+wy*Math.sin(h))*q,o[2]+(uz*Math.cos(h)+wz*Math.sin(h))*q];const l=[0,1,2,3].map(i=>p(.7854+s*i*1.5708));this.quad(k,t,...l)}return}
  const s=P.p.length/3;for(const o of[a,b])for(let i=0;i<=seg;i++){const e=i/seg*6.28319,c=Math.cos(e),q=Math.sin(e),nx=ux*c+wx*q,ny=uy*c+wy*q,nz=uz*c+wz*q;this.vert(P,o[0]+nx*r,o[1]+ny*r,o[2]+nz*r,nx,ny,nz,t,1)}for(let i=0;i<seg;i++)P.i.push(s+i,s+i+1,s+i+seg+2,s+i,s+i+seg+2,s+i+seg+1)}
 path(k,col,pts,r,seg=6){for(let i=1;i<pts.length;i++)this.bar(k,col,pts[i-1],pts[i],r,seg)}
 // horizontal tube: centre x,y,z along local x (axis 'x') or z
 tube(k,col,x,y,z,r,L,axis='x',seg=12){if(this.dry)return;this.push(x,y,z,0);axis==='x'?this.tilt(0,0,-Math.PI/2):this.tilt(Math.PI/2,0,0);this.cyl(k,col,0,-L/2,0,r,r,L,seg,'td');this.pop()}
 // printed matter from the shared atlas, facing +z of the current frame (or up when flat)
 pic(name,x,y,z,w,h,o={}){const uv=art.get(name,w,h,o);if(this.dry)return;const c=[1,1,1];if(o.flat)this.quad('art',c,[x-w/2,y,z+h/2],[x+w/2,y,z+h/2],[x+w/2,y,z-h/2],[x-w/2,y,z-h/2],null,uv);else this.quad('art',c,[x-w/2,y,z],[x+w/2,y,z],[x+w/2,y+h,z],[x-w/2,y+h,z],null,uv);
  if(o.frame!==undefined){const f=o.fw??.04;for(const[a,b,e,g]of[[0,-f,w+2*f,f],[0,h,w+2*f,f],[-w/2-f/2,0,f,h],[w/2+f/2,0,f,h]])this.box(o.fk||'fn',o.frame,x+a,y+b,z,e,g,.05)}}
 glass(x,y,z,w,h,d=.012,col=0xb8c8c0){this.box('gl',col,x,y,z,w,h,d,{j:0,ao:1})}
 glow(col,x,y,z,r,sy=1,k=1){this.ball('em',col,x,y,z,r,sy,10,6)}
 // ---- non-visual
 col(x,y,z,w,h,d,o={}){const p=this.W(x,y+h/2,z);const c={type:'box',x:p.x,y:p.y,z:p.z,hx:w/2,hy:h/2,hz:d/2,h:this.yaw,surface:o.s||'wood',tag:o.tag||'furniture',noBullets:!!o.nb};this.cols.push(c);return c}
 ccyl(x,y,z,r,h,o={}){const p=this.W(x,y,z);const c={type:'cylinder',x:p.x,y:p.y,z:p.z,r,hgt:h,surface:o.s||'wood',tag:o.tag||'furniture',noBullets:!!o.nb};this.cols.push(c);return c}
 light(x,y,z,o={}){const p=this.W(x,y,z);const l={x:p.x,y:p.y,z:p.z,color:0xffb56a,intensity:9,range:11,flicker:0,...o};this.lights.push(l);return l}
 spot(role,x,z,h=0,o={}){const p=this.W(x,o.y||0,z);const s={x:p.x,y:p.y,z:p.z,h:this.yaw+h,role,...o};delete s.pos;this.spots.push(s);return s}
 cover(x,z,h=0,o={}){const p=this.W(x,0,z);this.covers.push({x:p.x,y:p.y,z:p.z,h:this.yaw+h,height:o.height||1})}
 anchor(name,x,z,h=0,y=0,o={}){const p=this.W(x,y,z);const a={x:p.x,y:p.y,z:p.z,h:this.yaw+h,...o};if(Array.isArray(this.anchors[name]))this.anchors[name].push(a);else this.anchors[name]??=a;return a}
 // something the player can use: {id,prompt,x,y,z,radius,hold,act}
 use(id,prompt,x,y,z,act,o={}){const p=this.W(x,y,z);this.uses.push({id,prompt,x:p.x,y:p.y,z:p.z,act,radius:o.radius||1.5,...o})}
 // moving part with its own origin. kind+opts tell anim.js what to do with it. fn draws into a child kit.
 node(kind,x,y,z,h,fn,o={}){const p=this.W(x,y,z),k=new Kit({dry:this.dry,rng:this.r,root:this.root});k.jit=this.jit;fn(k);const nd={kind,x:p.x,y:p.y,z:p.z,h:this.yaw+h,kit:k,id:o.id||kind+this.nodes.length,...o};this.nodes.push(nd);return nd}
}
// ---- output
const COL_ATTR={vertexColors:true};
let lamp,artM,glassM,flame;
export function material(ctx,k){const R=ctx.sys.render?.materials;
 if(k==='em')return lamp||=Object.assign(new THREE.MeshBasicMaterial({vertexColors:true}),{name:'interior_lamp'});
 if(k==='fl')return flame||=Object.assign(new THREE.MeshBasicMaterial({vertexColors:true,transparent:true,opacity:.85,depthWrite:false,blending:THREE.AdditiveBlending}),{name:'interior_flame'});
 if(k==='art')return artM||=Object.assign(new THREE.MeshStandardMaterial({map:art.texture(),roughness:.7,alphaTest:.4}),{name:'interior_art'});
 if(k==='gl')return glassM||=Object.assign(new THREE.MeshStandardMaterial({vertexColors:true,transparent:true,opacity:.2,roughness:.06,metalness:0,depthWrite:false,side:THREE.DoubleSide}),{name:'interior_glass'});
 const m=MAT[k];if(!m)throw new Error('interiors: material '+k);if(R)return R.variant(m[0],{...COL_ATTR,...m[1]});
 return FB[k]||=new THREE.MeshStandardMaterial({vertexColors:true,roughness:k==='ch'||k==='gd'?.3:.8,metalness:k==='ch'||k==='gd'||k==='mt'?.8:0})}
const FB={};
export function meshes(ctx,kit,o={}){const g=new THREE.Group();for(const[k,P]of kit.parts){if(!P.i.length)continue;const b=new THREE.BufferGeometry(),N=P.p.length/3;b.setAttribute('position',new THREE.BufferAttribute(new Float32Array(P.p),3));const q=new Int8Array(N*4);for(let i=0;i<N;i++){q[i*4]=P.n[i*3]*127;q[i*4+1]=P.n[i*3+1]*127;q[i*4+2]=P.n[i*3+2]*127}b.setAttribute('normal',new THREE.BufferAttribute(q,4,true));
  if(k!=='art'){const K=k==='em'?5:1;b.setAttribute('color',new THREE.BufferAttribute(new Float32Array(K===1?P.c:P.c.map(c=>c*K)),3))}b.setAttribute('uv',new THREE.BufferAttribute(new Float32Array(P.u),2));b.setIndex(N>65535?new THREE.BufferAttribute(new Uint32Array(P.i),1):new THREE.BufferAttribute(new Uint16Array(P.i),1));b.computeBoundingSphere();
  const m=new THREE.Mesh(b,material(ctx,k));m.name='int:'+k;m.receiveShadow=k!=='em'&&k!=='fl';m.castShadow=!!o.shadow&&!['em','gl','fl','art'].includes(k);if(k==='gl')m.renderOrder=3;if(k==='fl')m.renderOrder=4;if(!o.shadow)m.userData.noTop=true;g.add(m)}
 return g}
