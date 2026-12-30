// Road, street, rail-bed and water surfaces, merged into tiles so culling stays cheap.
import * as THREE from 'three';
import {HALF,LN,L1,LCELL} from './params.js';
import {heightTri} from './gen-terrain.js';
export const TILE=480;const NT=Math.ceil(2*HALF/TILE);export const tileOf=(x,z)=>Math.min(NT-1,Math.max(0,(z+HALF)/TILE|0))*NT+Math.min(NT-1,Math.max(0,(x+HALF)/TILE|0));
export function tileMesh(list,make){const out=[];for(const[k,g]of list){const m=make(g);m.userData.tile=k;out.push(m)}return out}
const KIND={highway:0,road:1,dirt:2,street:3,brick:4,ballast:6,plank:7};
export function buildRoads(ctx,W,mat){const tiles=new Map(),{nodes,edges,rails}=W;const T=k=>tiles.get(k)||tiles.set(k,{p:[],r:[],d:[],n:[],q:[]}).get(k);
 const strip=(P,Y,s,half,kind,o={})=>{// cut in ~120 m pieces for tiling
  const over=kind===3||kind===4||kind===7?0.15:kind===6?.8:1.7,cols=o.bridge?[-1,0,1]:[-1,-.45,0,.45,1],n=P.length;for(let a=0;a<n-1;a+=20){const b=Math.min(n-1,a+20),mid=P[a+b>>1],t=T(tileOf(mid[0],mid[1])),base=t.p.length/3,ord=o.order;const w=cols.length;
   for(let i=a;i<=b;i++){const p=P[i],l=P[Math.max(0,i-1)],r=P[Math.min(n-1,i+1)];let dx=r[0]-l[0],dz=r[1]-l[1];const L=Math.hypot(dx,dz)||1;dx/=L;dz/=L;const gr=o.grade?o.grade(i):0;
    for(const c of cols){const u=c*(half+over),x=p[0]-dz*u,z=p[1]+dx*u;let y=o.bridge||o.useY?Y[i]:heightTri(W.H,x,z);t.p.push(x,y+(o.lift??.04),z);t.r.push(u,s[i],half,kind);t.d.push(dx,dz,o.mark?o.mark(s[i]):0);t.n.push(0,1,0)}}
   for(let i=0;i<b-a;i++)for(let c=0;c<w-1;c++){const q=base+i*w+c;t.q.push([ord,q,q+1,q+w,q+1,q+w+1,q+w])}}};
 const fine=(e,step)=>{// denser rows so ruts and crests follow the ground
  const P=[],Y=[],s=[];for(let i=0;i<e.P.length-1;i++){const a=e.P[i],b=e.P[i+1],k=Math.max(1,Math.round((e.s[i+1]-e.s[i])/step));for(let j=0;j<k;j++){const t=j/k;P.push([a[0]+(b[0]-a[0])*t,a[1]+(b[1]-a[1])*t]);Y.push(e.Y[i]+(e.Y[i+1]-e.Y[i])*t);s.push(e.s[i]+(e.s[i+1]-e.s[i])*t)}}P.push(e.P.at(-1));Y.push(e.Y.at(-1));s.push(e.s.at(-1));return{P,Y,s}};
 const slice=(f,a,b)=>{const at=v=>{let i=0;while(i<f.s.length-2&&f.s[i+1]<v)i++;const t=Math.min(1,Math.max(0,(v-f.s[i])/(f.s[i+1]-f.s[i]||1)));return{i,p:[f.P[i][0]+(f.P[i+1][0]-f.P[i][0])*t,f.P[i][1]+(f.P[i+1][1]-f.P[i][1])*t],y:f.Y[i]+(f.Y[i+1]-f.Y[i])*t}};const A=at(a),B=at(b),P=[A.p],Y=[A.y],s=[a];for(let i=0;i<f.s.length;i++)if(f.s[i]>a+.3&&f.s[i]<b-.3){P.push(f.P[i]);Y.push(f.Y[i]);s.push(f.s[i])}P.push(B.p);Y.push(B.y);s.push(b);return{P,Y,s}};
 for(const e of edges){const kind=e.brick?4:KIND[e.kind],f=fine(e,3.5),A=nodes[e.a],B=nodes[e.b],big=n=>n.edges.length>2&&n.town;const m0=big(A)?e.half+4:-9,m1=big(B)?e.half+4:-9;
  const mark=e.kind==='highway'||(e.kind==='street'&&e.main)?s=>Math.min(1,Math.max(0,Math.min(s-m0,e.len-m1-s)/2)):null;const order=e.kind==='highway'?3:e.kind==='road'?2:e.kind==='dirt'?(e.street?2:1):e.main?5:4;
  let cur=0;for(const b of e.bridges||[]){if(b.s0>cur)strip(...Object.values(slice(f,cur,b.s0+.4)),e.half,kind,{mark,order});const g=slice(f,b.s0,b.s1),wood=e.kind!=='highway';g.Y.fill(b.y);strip(g.P,g.Y,g.s,e.half-.05,wood?7:kind,{mark:wood?null:mark,order:order+.5,bridge:true,lift:.05});cur=b.s1-.4}
  if(cur<e.len)strip(...Object.values(slice(f,cur,e.len)),e.half,kind,{mark,order,useY:e.bridgeOut})}
 // junction pavement in towns covers the crossing edges
 for(const n of nodes){if(!n.town||n.edges.filter(e=>e.street).length<3)continue;const es=n.edges.filter(e=>e.street);let hx=0,hz=0,k=null;for(const e of es){const o=nodes[e.a===n.id?e.b:e.a];if(Math.abs(o.x-n.x)>Math.abs(o.z-n.z))hz=Math.max(hz,e.half);else hx=Math.max(hx,e.half);if(!k||e.main)k=e}hx||=hz;hz||=hx;
  const kind=k.brick?4:KIND[k.kind];if(k.kind==='dirt')continue;strip([[n.x,n.z-hz-.1],[n.x,n.z+hz+.1]],[n.y,n.y],[0,hz*2],hx+.1,kind,{order:6,lift:.045});
  const t=T(tileOf(n.x,n.z));for(let i=t.r.length/4-10;i<t.r.length/4;i++)t.r[i*4+2]=40}
 for(const r of rails){const s=r.P.map((_,i)=>i*5),f={P:r.P,Y:r.Y,s};let cur=0;for(const b of r.bridges||[]){strip(...Object.values(slice(f,cur,b.s0+.4)),2.4,6,{order:0,lift:.05});cur=b.s1-.4}strip(...Object.values(slice(f,cur,s.at(-1))),2.4,6,{order:0,lift:.05})}
 const grp=new THREE.Group();grp.name='roads';for(const[k,t]of tiles){const g=new THREE.BufferGeometry();t.q.sort((a,b)=>a[0]-b[0]);const ix=new Uint32Array(t.q.length*6);t.q.forEach((q,i)=>{for(let j=0;j<6;j++)ix[i*6+j]=q[j+1]});g.setAttribute('position',new THREE.Float32BufferAttribute(t.p,3));g.setAttribute('normal',new THREE.Float32BufferAttribute(t.n,3));g.setAttribute('aR',new THREE.Float32BufferAttribute(t.r,4));g.setAttribute('aD',new THREE.Float32BufferAttribute(t.d,3));
   // indices were wound for +z travel; flip any that face down
   const p=t.p;for(let i=0;i<ix.length;i+=3){const a=ix[i]*3,b=ix[i+1]*3,c=ix[i+2]*3;if((p[b+2]-p[a+2])*(p[c]-p[a])-(p[b]-p[a])*(p[c+2]-p[a+2])<0){const q=ix[i+1];ix[i+1]=ix[i+2];ix[i+2]=q}}
   g.setIndex(new THREE.BufferAttribute(ix,1));smoothNormals(g,W);g.computeBoundingSphere();const m=new THREE.Mesh(g,mat);m.receiveShadow=true;m.renderOrder=-10;m.matrixAutoUpdate=false;m.name='roads';m.userData.noRoof=true;grp.add(m)}
 ctx.scene.add(grp);return grp}
function smoothNormals(g,W){const p=g.attributes.position,n=g.attributes.normal,v=new THREE.Vector3();for(let i=0;i<p.count;i++){const x=p.getX(i),z=p.getZ(i),y=heightTri(W.H,x,z);if(Math.abs(p.getY(i)-y)>.6)continue;v.set(heightTri(W.H,x-4,z)-heightTri(W.H,x+4,z),8,heightTri(W.H,x,z-4)-heightTri(W.H,x,z+4)).normalize();n.setXYZ(i,v.x,v.y,v.z)}}

const WC=[null,[.115,.05,.027],[.028,.036,.022],[.07,.05,.028],[.014,.017,.009]];
export function buildWater(ctx,W,mat,setDepth){const{level,wkind,flow,H}=W,tiles=new Map();const n2=LN*2,dep=new Uint8Array(n2*n2);
 const near=(i,j)=>{let s=0,c=0;for(let b=-1;b<=1;b++)for(let a=-1;a<=1;a++){const k=(j+b)*L1+i+a,l=level[k];if(l>-900){s+=l;c++}}return c?s/c:-999};
 for(let j=1;j<LN-1;j++)for(let i=1;i<LN-1;i++){const k=j*L1+i;if(level[k]<-900&&level[k+1]<-900&&level[k+L1]<-900&&level[k+L1+1]<-900)continue;let wet=false;const lv=[k,k+1,k+L1,k+L1+1].map((q,m)=>level[q]>-900?level[q]:near(i+(m&1),j+(m>>1)));const mx=Math.max(...lv);
  for(let b=0;b<=2&&!wet;b++)for(let a=0;a<=2;a++)if(H[(j*2+b)*(LN*2+1)+i*2+a]<mx+.02){wet=true;break}if(!wet||lv.some(v=>v<-900))continue;
  for(let b=0;b<3;b++)for(let a=0;a<3;a++){const l=(lv[0]*(2-a)*(2-b)+lv[1]*a*(2-b)+lv[2]*(2-a)*b+lv[3]*a*b)/4;dep[(j*2+b)*n2+i*2+a]=Math.max(0,Math.min(255,(l-H[(j*2+b)*(n2+1)+i*2+a]+1)*51))}
  const x=i*LCELL-HALF,z=j*LCELL-HALF,tk=tileOf(x,z);const t=tiles.get(tk)||tiles.set(tk,{p:[],c:[],f:[],i:[],m:new Map()}).get(tk);
  const vi=[0,1,2,3].map(m=>{const q=k+(m&1)+(m>>1)*L1;let v=t.m.get(q);if(v===undefined){v=t.p.length/3;t.m.set(q,v);const X=x+(m&1)*LCELL,Z=z+(m>>1)*LCELL;t.p.push(X,lv[m],Z);const c=WC[(wkind[q]||wkind[k]||wkind[k+1]||wkind[k+L1])&7]||WC[3];t.c.push(...c);const hh=heightTri(H,X,Z);t.f.push(flow[q*2]*(wkind[q]&8?.6:1),flow[q*2+1]*(wkind[q]&8?.6:1),lv[m]-hh,(wkind[q]&7)===4&&!flow[q*2]?1:0)}return v});
  t.i.push(vi[0],vi[2],vi[1],vi[1],vi[2],vi[3])}
 {const t=new THREE.DataTexture(dep,n2,n2,THREE.RedFormat);t.magFilter=t.minFilter=THREE.LinearFilter;t.needsUpdate=true;setDepth(t)}
 const grp=new THREE.Group();grp.name='water';for(const[,t]of tiles){const g=new THREE.BufferGeometry();g.setAttribute('position',new THREE.Float32BufferAttribute(t.p,3));const n=new Float32Array(t.p.length);for(let i=1;i<n.length;i+=3)n[i]=1;g.setAttribute('normal',new THREE.BufferAttribute(n,3));g.setAttribute('color',new THREE.Float32BufferAttribute(t.c,3));g.setAttribute('aF',new THREE.Float32BufferAttribute(t.f,4));g.setIndex(t.i);g.computeBoundingSphere();const m=new THREE.Mesh(g,mat);m.receiveShadow=true;m.matrixAutoUpdate=false;m.name='water';m.userData.noRoof=true;grp.add(m)}
 ctx.scene.add(grp);return grp}
