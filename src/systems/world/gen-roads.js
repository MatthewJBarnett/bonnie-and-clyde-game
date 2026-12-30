// Streets, highways, back roads, rail: routing, junction graph, vertical profiles, and grading them into the terrain.
import {noise2,rng} from '../../core/rng.js';
import {TOWNS,LOCATIONS,LOC,ROAD_LINKS} from '../../data/locations.js';
import {N,CELL,HALF,W1,LOT_SIZE,LOT_OVERRIDE,STREETS,EXTRA_LINKS,VIA,KINDS,RAILS} from './params.js';
import {clamp,mix,smooth,catmull,heightTri,lidx,flatten} from './gen-terrain.js';
const G=256,GC=30;const gi=v=>clamp(Math.floor((v+HALF)/GC),0,G-1),gp=i=>i*GC-HALF+GC/2;
const lerp2=(a,b,t)=>[a[0]+(b[0]-a[0])*t,a[1]+(b[1]-a[1])*t],dist=(a,b)=>Math.hypot(a[0]-b[0],a[1]-b[1]);
export const resample=(P,step)=>{let L=0;for(let i=1;i<P.length;i++)L+=dist(P[i-1],P[i]);const n=Math.max(1,Math.round(L/step)),d=L/n,out=[P[0].slice(0,2)];let i=1,acc=0;for(let k=1;k<n;k++){const s=k*d;while(i<P.length-1&&acc+dist(P[i-1],P[i])<s){acc+=dist(P[i-1],P[i]);i++}out.push(lerp2(P[i-1],P[i],clamp((s-acc)/(dist(P[i-1],P[i])||1),0,1)))}out.push(P[P.length-1].slice(0,2));return out};
const closest=(p,a,b)=>{const dx=b[0]-a[0],dz=b[1]-a[1],t=clamp(((p[0]-a[0])*dx+(p[1]-a[1])*dz)/(dx*dx+dz*dz||1),0,1);return{t,d:Math.hypot(p[0]-a[0]-dx*t,p[1]-a[1]-dz*t),x:a[0]+dx*t,z:a[1]+dz*t}};
const cross=(a,b,c,d)=>{const r=[b[0]-a[0],b[1]-a[1]],s=[d[0]-c[0],d[1]-c[1]],k=r[0]*s[1]-r[1]*s[0];if(Math.abs(k)<1e-9)return null;const q=[c[0]-a[0],c[1]-a[1]],t=(q[0]*s[1]-q[1]*s[0])/k,u=(q[0]*r[1]-q[1]*r[0])/k;return t>=0&&t<=1&&u>=0&&u<=1?{t,u}:null};

export function solveProfile(t,fix,a){const n=t.length,c=new Float64Array(n),d=new Float64Array(n);for(let i=0;i<n;i++){let A,B,C,D;if(!Number.isNaN(fix[i])){A=C=0;B=1;D=fix[i]}else{const l=i>0?a:0,r=i<n-1?a:0;A=-l;C=-r;B=1+l+r;D=t[i]}const m=B-(i?A*c[i-1]:0);c[i]=C/m;d[i]=(D-(i?A*d[i-1]:0))/m}
 const y=new Float64Array(n);y[n-1]=d[n-1];for(let i=n-2;i>=0;i--)y[i]=d[i]-c[i]*y[i+1];return y}

export async function genRoads(W,pause=()=>{}){
 const nodes=[],edges=[];let streetsDone=false;
 const node=(x,z,o={})=>{const n={id:nodes.length,x,z,edges:[],...o};nodes.push(n);return n};
 const edge=(a,b,P,kind,o={})=>{const e={id:edges.length,a:a.id,b:b.id,P,kind,half:o.half??KINDS[kind].half,...o};edges.push(e);a.edges.push(e);b.edges.push(e);bb(e);return e};
 const bb=e=>{let a=1e9,b=1e9,c=-1e9,d=-1e9;for(const p of e.P){a=Math.min(a,p[0]);b=Math.min(b,p[1]);c=Math.max(c,p[0]);d=Math.max(d,p[1])}e.box=[a,b,c,d]};
 const drop=(n,e)=>{const i=n.edges.indexOf(e);if(i>=0)n.edges.splice(i,1)};
 const split=(e,i,x,z)=>{const n=node(x,z),b=nodes[e.b];const {id,a:_a,b:_b,P,kind,box,...rest}=e;const tail=[[x,z],...P.slice(i+1)];e.P=[...P.slice(0,i+1),[x,z]];drop(b,e);e.b=n.id;n.edges.push(e);bb(e);edge(n,b,tail,kind,rest);return n};
 const nearest=(p,R,f)=>{let best=null;for(const e of edges){if(f&&!f(e))continue;const b=e.box;if(p[0]<b[0]-R||p[0]>b[2]+R||p[1]<b[1]-R||p[1]>b[3]+R)continue;for(let i=1;i<e.P.length;i++){const c=closest(p,e.P[i-1],e.P[i]);if(c.d<(best?best.d:R))best={...c,e,i:i-1}}}return best};
 const joinAt=(p,R=40)=>{const h=nearest(p,R,e=>!e.street&&!e.noJoin);if(!h)return null;const A=nodes[h.e.a],B=nodes[h.e.b];if(Math.hypot(A.x-h.x,A.z-h.z)<20)return A;if(Math.hypot(B.x-h.x,B.z-h.z)<20)return B;return split(h.e,h.i,h.x,h.z)};

 // --- rail polylines first: they are the stiffest thing on the map
 const rails=RAILS.map(r=>({...r,P:resample(catmull(r.pts,8),5)}));
 const railDist=(x,z)=>{let m=1e9;for(const r of rails)for(let i=2;i<r.P.length;i+=2){const p=r.P[i];const d=Math.abs(p[0]-x)+Math.abs(p[1]-z);if(d<m*1.5+12)m=Math.min(m,closest([x,z],r.P[i-2],p).d)}return m};

 // --- town streets
 const gates=[];
 for(const t of TOWNS){const S=STREETS[t.id],nm=new Map(),get=(x,z)=>{const k=Math.round(x*4)+','+Math.round(z*4);let n=nm.get(k);if(!n){n=node(x,z,{town:t.id});nm.set(k,n)}return n};
  const pad=W.pads.find(p=>p.id===t.id);for(const [axis,list,other] of[['v',S.v,S.h],['h',S.h,S.v]])for(const[c,a,b,main]of list){const cuts=[a,b];for(const[c2,a2,b2]of other)if(c>=a2-1&&c<=b2+1&&c2>=a-1&&c2<=b+1)cuts.push(clamp(c2,a,b));cuts.sort((p,q)=>p-q);
    const pt=v=>axis==='v'?[c,v]:[v,c];const u=cuts.filter((v,i)=>!i||v-cuts[i-1]>.6);
    for(let i=1;i<u.length;i++){const p=pt(u[i-1]),q=pt(u[i]);edge(get(...p),get(...q),resample([p,q],12),S.kind,{half:S.half+(main&&S.kind==='street'?.5:0),street:true,town:t.id,walk:S.walk,main:!!main,brick:!!S.brick&&(!main||t.id!=='dallas'),y:pad.y})}
    for(const v of[a,b]){const p=pt(v);if(dist(p,[t.x,t.z])>t.radius*.84){const s=v===a?-1:1;gates.push({town:t.id,n:get(...p),dir:axis==='v'?[0,s]:[s,0],main:!!main,used:0})}}}}
 streetsDone=true;

 // --- site lots outside towns
 const lots=[],lotOf={};
 const site=l=>{if(l._site)return l._site;const[w,d]=LOT_OVERRIDE[l.id]||LOT_SIZE[l.type]||[24,24];return l._site={l,w,d,heading:null,gate:null}};
 const siteFace=(l,to)=>{const s=site(l);if(s.gate)return s;if(!s.w){s.gate=node(l.x,l.z,{loc:l.id});s.heading=0;return s}
  let h=Math.atan2(to[0]-l.x,to[1]-l.z);if(s.w>60||l.type==='train_station'||l.type==='grain')h=l.type==='grain'?0:l.type==='train_station'?-Math.PI/2:Math.round(h/(Math.PI/2))*Math.PI/2;if(l.id==='kansas_grain')h=Math.PI;s.heading=h;const D=s.d/2+10;s.gate=node(l.x+Math.sin(h)*D,l.z+Math.cos(h)*D,{loc:l.id});
  lotOf[l.id]={x:l.x,z:l.z,w:s.w,d:s.d,heading:h,frontage:s.w,zone:zoneOf(l.type),locationId:l.id};return s};

 // --- routing grid
 const cost=new Float32Array(G*G),near=new Float32Array(G*G),block=new Uint8Array(G*G);const padIdx=new Map();
 for(let j=0;j<G;j++)for(let i=0;i<G;i++){const x=gp(i),z=gp(j),k=j*G+i;const hx=heightTri(W.H,x+15,z)-heightTri(W.H,x-15,z),hz=heightTri(W.H,x,z+15)-heightTri(W.H,x,z-15),sl=Math.hypot(hx,hz)/30;let c=1+sl*11+sl*sl*50+noise2(x/210,z/210,303)*.9;
  let w=99;for(const[a,b]of[[0,0],[10,10],[-10,10],[10,-10],[-10,-10]])w=Math.min(w,W.wdist[lidx(x+a,z+b)]);const small=W.wkind[lidx(x,z)]&8;if(w<3)c+=small?2:15;else if(w<26)c+=small?.5:3;
  if(Math.max(Math.abs(x),Math.abs(z))>2930)c+=60;cost[k]=c}
 W.pads.forEach((p,pi)=>{if(p.loc&&!LOT_SIZE[p.loc.type]?.[0])return;const R=p.town?p.town.radius-8:Math.min(p.r+8,Math.hypot(p.w,p.d)/2+8);for(let j=gi(p.z-R);j<=gi(p.z+R);j++)for(let i=gi(p.x-R);i<=gi(p.x+R);i++){const x=gp(i),z=gp(j);let inside;if(p.town)inside=Math.hypot(x-p.x,z-p.z)<R;else inside=Math.abs(x-p.x)<p.w/2+16&&Math.abs(z-p.z)<p.d/2+16;if(inside)block[j*G+i]=pi+1}});
 const stamp=(P,r,v)=>{for(const p of P)for(let j=gi(p[1]-r);j<=gi(p[1]+r);j++)for(let i=gi(p[0]-r);i<=gi(p[0]+r);i++)if(Math.hypot(gp(i)-p[0],gp(j)-p[1])<r)near[j*G+i]=Math.max(near[j*G+i],v)};
 for(const r of rails)stamp(r.P,48,2.2);
 const g=new Float32Array(G*G),from=new Int32Array(G*G),stampN=new Int32Array(G*G);let run=0;const DIR=[];for(let a=-2;a<=2;a++)for(let b=-2;b<=2;b++)if((a||b)&&!(Math.abs(a)%2===0&&Math.abs(b)%2===0))DIR.push([a,b,Math.hypot(a,b)]);
 const heapK=[],heapV=[];const push=(k,v)=>{let i=heapK.length;heapK.push(k);heapV.push(v);while(i){const p=i-1>>1;if(heapV[p]<=v)break;heapK[i]=heapK[p];heapV[i]=heapV[p];i=p}heapK[i]=k;heapV[i]=v},pop=()=>{const r=heapK[0],k=heapK.pop(),v=heapV.pop(),n=heapK.length;if(n){let i=0;for(;;){let c=2*i+1;if(c>=n)break;if(c+1<n&&heapV[c+1]<heapV[c])c++;if(heapV[c]>=v)break;heapK[i]=heapK[c];heapV[i]=heapV[c];i=c}heapK[i]=k;heapV[i]=v}return r};
 const route=(A,B,okCell)=>{run++;heapK.length=heapV.length=0;const s=gi(A[1])*G+gi(A[0]),e=B?gi(B[1])*G+gi(B[0]):-1,ei=B?gi(B[0]):0,ej=B?gi(B[1]):0;g[s]=0;stampN[s]=run;from[s]=-1;push(s,0);const closed=new Uint8Array(G*G);
  while(heapK.length){const k=pop();if(closed[k])continue;closed[k]=1;if(B?k===e:okCell(k)){const o=[];for(let c=k;c>=0;c=from[c])o.push([gp(c%G),gp(c/G|0)]);o.reverse();o[0]=A.slice();if(B)o[o.length-1]=B.slice();return o}
   const i=k%G,j=k/G|0;for(const[a,b,l]of DIR){const x=i+a,z=j+b;if(x<0||z<0||x>=G||z>=G)continue;const q=z*G+x;if(closed[q])continue;let c=(cost[k]+cost[q])*.5+(near[k]+near[q])*(B?.5:.2);if(l>1.5){const m1=(j+(b/2|0))*G+i+(a/2|0);c=c*.7+cost[m1]*.3+(block[m1]?80:0)}if(block[q]&&q!==e)c+=80;const v=g[k]+c*l;if(stampN[q]!==run||v<g[q]){g[q]=v;stampN[q]=run;from[q]=k;push(q,v+(B?Math.hypot(x-ei,z-ej)*1.02:0))}}}return null};
 const keepOut=(p,half,ends)=>{for(const q of W.pads){if(q.town){const R=q.town.radius+half+4,d=Math.hypot(p[0]-q.x,p[1]-q.z);if(d<R&&!ends.some(e=>dist(e,p)<70&&Math.hypot(e[0]-q.x,e[1]-q.z)<R+75)){p[0]=q.x+(p[0]-q.x)/d*R;p[1]=q.z+(p[1]-q.z)/d*R}}
   else if(q.w){const s=q.loc._site,h=s?.heading??0,c=Math.cos(h),sn=Math.sin(h),dx=p[0]-q.x,dz=p[1]-q.z;let u=dx*c-dz*sn,v=dx*sn+dz*c;const U=q.w/2+half+7,V=q.d/2+half+6;if(Math.abs(u)<U&&Math.abs(v)<V){if(U-Math.abs(u)<V-Math.abs(v))u=Math.sign(u||1)*U;else v=Math.sign(v||1)*V;p[0]=q.x+u*c+v*sn;p[1]=q.z-u*sn+v*c}}}};
 const relax=(P,half,it,hold,ends)=>{P=resample(P,12);const F=P.map(p=>hold.some(h=>dist(h,p)<13));for(const h of hold){let b=0;P.forEach((p,i)=>{if(dist(p,h)<dist(P[b],h))b=i});if(dist(P[b],h)<13)P[b]=h.slice(0,2)}
  for(let k=0;k<it;k++){const Q=P.map(p=>p.slice());for(let i=1;i<P.length-1;i++)if(!F[i]||k>it-22){P[i][0]=(Q[i-1][0]+Q[i+1][0])*.4+Q[i][0]*.2;P[i][1]=(Q[i-1][1]+Q[i+1][1])*.4+Q[i][1]*.2;if(k>it*.5||k%5===0)keepOut(P[i],half,ends)}}
  P=resample(P,6);for(let k=0;k<3;k++)for(let i=1;i<P.length-1;i++)if(!hold.some(h=>dist(h,P[i])<4))keepOut(P[i],half,ends);return P};
 // Lay a finished polyline into the graph. Stretches that hug an existing road are dropped and reuse it; crossings become junctions.
 const lay=(P,kind,a,b,o={})=>{const half=KINDS[kind].half,T=17;const nr=P.map(p=>nearest(p,T,e=>!e.street&&!e.noJoin));const runs=[];for(let i=0;i<P.length;){const v=!!nr[i];let j=i;while(j+1<P.length&&!!nr[j+1]===v)j++;runs.push([v,i,j]);i=j+1}
  let cur=a,pts=[[a.x,a.z]];const flush=n=>{pts.push([n.x,n.z]);let L=0;for(let i=1;i<pts.length;i++)L+=dist(pts[i-1],pts[i]);if(n!==cur&&L>2)edge(cur,n,pts,kind,{half,...o});cur=n;pts=[[n.x,n.z]]};
  runs.forEach(([v,i,j],ri)=>{const last=ri===runs.length-1;if(!v){for(let k=i;k<=j;k++)if(dist(P[k],pts[pts.length-1])>5&&!(last&&dist(P[k],[b.x,b.z])<5))pts.push(P[k]);return}
   if(ri===0){if(!a.edges.some(e=>!e.street)&&!a.town){for(let k=i;k<=j;k++)pts.push(P[k]);return}if(last)return;const n=joinAt(P[j]);cur=n;pts=[[n.x,n.z]];return}
   if(last){const n=joinAt(P[i]);flush(n);cur=null;return}
   if(j-i<9){const h=joinAt(P[i+j>>1]);flush(h)}else{const n=joinAt(P[i]);flush(n);const m=joinAt(P[j]);cur=m;pts=[[m.x,m.z]]}});
  if(cur&&cur!==b)flush(b);stamp(P,50,2.6)};
 const endPoint=(q,to)=>{if(Array.isArray(q)){const n=nodes.find(n=>Math.hypot(n.x-q[0],n.z-q[1])<8)||node(q[0],q[1]);return{n,p:[n.x,n.z],c:q}}
  const l=LOC[q];if(l.type==='town'){let best=null,bs=1e9;const L=dist([l.x,l.z],to),d=[(to[0]-l.x)/L,(to[1]-l.z)/L];for(const g of gates)if(g.town===q){const s=(1-(g.dir[0]*d[0]+g.dir[1]*d[1]))*1.5+g.used*.5+(g.main?0:.4)+dist([g.n.x,g.n.z],to)/L*.8;if(s<bs){bs=s;best=g}}best.used++;return{n:best.n,p:[best.n.x,best.n.z],dir:best.dir,c:[l.x,l.z]}}
  const s=siteFace(l,to);return{n:s.gate,p:[s.gate.x,s.gate.z],c:[l.x,l.z]}};
 const center=q=>Array.isArray(q)?q:[LOC[q].x,LOC[q].z];
 const link=(A,B,kind)=>{const key=A+'|'+B,via=(VIA[key]||[]);const a=endPoint(A,via[0]||center(B)),b=endPoint(B,via[via.length-1]||center(A));const S=a.dir?[a.p[0]+a.dir[0]*32,a.p[1]+a.dir[1]*32]:a.p,E=b.dir?[b.p[0]+b.dir[0]*32,b.p[1]+b.dir[1]*32]:b.p;
  let P=a.dir?[a.p]:[],c=S;for(const v of[...via,E]){const r=route(c,v);P.push(...(P.length&&c!==S?r.slice(1):r));c=v}if(b.dir)P.push(b.p);const hold=[a.p,b.p,...via];
  lay(relax(P,KINDS[kind].half,46,hold,[a.p,b.p]),kind,a.n,b.n)};
 await pause();

 // --- the Wellington bridge is out: two stubs and the ford people really used
 const BR=LOC.red_river_bridge,bS=node(BR.x,BR.z+84),bN=node(BR.x,BR.z-84),aS=node(BR.x,BR.z+31),aN=node(BR.x,BR.z-31);
 edge(bS,aS,resample([[bS.x,bS.z],[aS.x,aS.z]],12),'road',{noJoin:true,bridgeOut:true});edge(bN,aN,resample([[bN.x,bN.z],[aN.x,aN.z]],12),'road',{noJoin:true,bridgeOut:true});
 edge(bS,bN,resample(catmull([[bS.x,bS.z],[BR.x+42,BR.z+58],[BR.x+58,BR.z],[BR.x+42,BR.z-58],[bN.x,bN.z]],8),6),'dirt',{noJoin:true,ford:true});
 const bridgeEnds={wellington:[bS.x,bS.z+30],boise_city:[bN.x,bN.z-30]};
 const order=k=>({highway:0,road:1,dirt:2})[k];const L=[...ROAD_LINKS].sort((a,b)=>order(a[2])-order(b[2]));
 for(const[A,B,k]of L){if(A==='red_river_bridge'||B==='red_river_bridge'){const o=A==='red_river_bridge'?B:A,n=o==='wellington'?bS:bN,q=bridgeEnds[o];const a=endPoint(o,q);const S=[a.p[0]+a.dir[0]*45,a.p[1]+a.dir[1]*45];const P=[a.p,...route(S,q),[n.x,n.z]];lay(relax(P,3.9,46,[a.p,S,q,[n.x,n.z]],[a.p]),k,a.n,n)}
  else link(A,B,k)}
 await pause();for(const[A,B,k]of EXTRA_LINKS)link(A,B,k);await pause();
 // --- every place outside town gets a dirt access road
 for(const l of LOCATIONS){if(l._town||l.type==='bridge'||l._site?.gate)continue;const s=site(l),h0=nearest([l.x,l.z],1600,e=>!e.street&&!e.noJoin);const roadside=!s.w;if(roadside&&h0.d<25){s.gate=joinAt([l.x,l.z]);s.heading=0;s.gate.loc=l.id;continue}
  siteFace(l,[h0.x,h0.z]);const a=[s.gate.x,s.gate.z];const h=nearest(a,1600,e=>!e.street&&!e.noJoin);let P;
  if(h.d<75)P=[a,[h.x,h.z]];else{const cells=new Set();for(const e of edges)if(!e.street&&!e.noJoin&&e.P.length>3)for(const p of e.P){const k=gi(p[1])*G+gi(p[0]);if(!block[k]&&cost[k]<12)cells.add(k)}P=route(a,null,k=>cells.has(k))||[a,[h.x,h.z]]}
  const e=nearest(P[P.length-1],60,e=>!e.street&&!e.noJoin)||h;if(P.length>2)P[P.length-1]=[e.x,e.z];
  P=relax(P,2.8,20,[a,P[P.length-1]],[a]);let cut=P.findIndex((p,i)=>i>0&&nearest(p,15,e=>!e.street&&!e.noJoin));if(cut<1)cut=P.length-1;const j=joinAt(P[cut])||joinAt([h.x,h.z],80);
  const Q=P.slice(0,cut);if(dist(Q[Q.length-1],[j.x,j.z])>4)Q.push([j.x,j.z]);else Q[Q.length-1]=[j.x,j.z];if(j!==s.gate)edge(s.gate,j,Q,'dirt',{access:l.id});stamp(P,50,2)}
 // Wellington bridge "lot" bookkeeping so spawn and interiors have something sane
 lotOf.red_river_bridge={x:BR.x,z:BR.z,w:0,d:0,heading:0,frontage:0,zone:'roadside',locationId:'red_river_bridge'};

 // --- town lots
 const rects=[];const townLots={};const R=rng('lots');
 for(const t of TOWNS){const S=edges.filter(e=>e.town===t.id),out=[];const st=S.map(e=>{const a=e.P[0],b=e.P[e.P.length-1],m=e.half+(e.walk||0);return{x0:Math.min(a[0],b[0])-m,x1:Math.max(a[0],b[0])+m,z0:Math.min(a[1],b[1])-m,z1:Math.max(a[1],b[1])+m,e,v:Math.abs(a[0]-b[0])<.1,c:Math.abs(a[0]-b[0])<.1?a[0]:a[1],m}});
  const hit=(r,q,m)=>r.x0<q.x1-m&&r.x1>q.x0+m&&r.z0<q.z1-m&&r.z1>q.z0+m;
  const placed=[];
  for(const l of LOCATIONS){if(l._town!==t)continue;const[w,d]=LOT_OVERRIDE[l.id]||LOT_SIZE[l.type]||[24,24];let best=null;
   for(const[h,vx,vz]of[[0,0,1],[Math.PI,0,-1],[Math.PI/2,1,0],[-Math.PI/2,-1,0]]){const ax=vx?d/2:w/2,az=vx?w/2:d/2,r={x0:l.x-ax,x1:l.x+ax,z0:l.z-az,z1:l.z+az};let bad=0;for(const s of st)if(hit(r,s,.3))bad++;for(const p of placed)if(hit(r,p,.3))bad++;
    let gap=1e9;for(const s of st){if(s.v!==!!vx)continue;const c=vx?l.x:l.z,o=vx?l.z:l.x,lo=vx?s.z0:s.x0,hi=vx?s.z1:s.x1;if(o<lo+2||o>hi-2)continue;const g=((s.c-c)*(vx||vz))-s.m-d/2;if(g>-.5&&g<gap)gap=g}
    const score=bad*200+gap+(l.type==='train_station'&&h===Math.PI?-500:0);if(!best||score<best.score)best={score,h,r,w,d,gap,bad}}
   const lot={x:l.x,z:l.z,w:best.w,d:best.d,heading:best.h,frontage:best.w,zone:zoneOf(l.type),locationId:l.id,setback:Math.max(0,best.gap)};if(best.bad||best.gap>60)(W.warn||=[]).push(`lot ${l.id} bad=${best.bad} gap=${best.gap}`);out.push(lot);lotOf[l.id]=lot;placed.push(best.r);l._gap=best.gap;
   if(best.gap<60&&best.gap>.5){const f=best.h,sx=Math.round(Math.sin(f)),sz=Math.round(Math.cos(f)),k=best.d/2+best.gap/2;placed.push({x0:l.x+sx*k-(sx?best.gap/2:3),x1:l.x+sx*k+(sx?best.gap/2:3),z0:l.z+sz*k-(sz?best.gap/2:3),z1:l.z+sz*k+(sz?best.gap/2:3)})}}
  const city=t.size==='city',town=t.size==='town';
  const clear=r=>{for(const s of st)if(hit(r,s,.05))return false;for(const p of placed)if(hit(r,p,.05))return false;const cx=(r.x0+r.x1)/2,cz=(r.z0+r.z1)/2;if(Math.hypot(cx-t.x,cz-t.z)>t.radius+6)return false;
   for(const[x,z]of[[r.x0,r.z0],[r.x1,r.z0],[r.x0,r.z1],[r.x1,r.z1],[cx,cz]]){if(W.wdist[lidx(x,z)]<14)return false;if(railDist(x,z)<9)return false;const n=nearest([x,z],14,e=>!e.street);if(n&&n.d<n.e.half+4)return false}return true};
  const sorted=[...st].sort((a,b)=>(b.e.main-a.e.main));
  for(const s of sorted){const a=s.e.P[0],b=s.e.P[s.e.P.length-1],lo=Math.min(s.v?a[1]:a[0],s.v?b[1]:b[0]),hi=Math.max(s.v?a[1]:a[0],s.v?b[1]:b[0]);
   for(const side of[-1,1])for(let u=lo+2;u<hi-10;){const mid=s.v?[s.c,u+8]:[u+8,s.c],cd=dist(mid,[t.x,t.z])/t.radius,rd=railDist(...mid);
     const zone=rd<48&&(city||town||t.id==='stringtown')&&R()<.75?'industrial':(cd<(city?.55:town?.4:.32)&&(s.e.main||cd<(city?.4:.2)))&&t.id!=='west_dallas'?'commercial':'residential';
     let w=zone==='commercial'?R.int(city?13:10,city?21:15):zone==='industrial'?R.int(24,36):R.int(17,24),ok=false;
     for(const d of zone==='commercial'?[26,20,15]:zone==='industrial'?[34,24,18]:[30,24,18]){for(const ww of[w,Math.max(10,w*.7|0)]){if(u+ww>hi+(s.v?0:0))continue;const o0=s.m+.1,o1=o0+d,r=s.v?{z0:u,z1:u+ww,x0:side>0?s.c+o0:s.c-o1,x1:side>0?s.c+o1:s.c-o0}:{x0:u,x1:u+ww,z0:side>0?s.c+o0:s.c-o1,z1:side>0?s.c+o1:s.c-o0};
       if(!clear(r))continue;placed.push(r);out.push({x:(r.x0+r.x1)/2,z:(r.z0+r.z1)/2,w:ww,d,heading:s.v?(side>0?-Math.PI/2:Math.PI/2):(side>0?Math.PI:0),frontage:ww,zone});u+=ww+(zone==='residential'?1.5:.2);ok=true;break}if(ok)break}
     if(!ok)u+=2.5}}
  townLots[t.id]=out}
 await pause();

 // ease the corner where two roads simply continue into each other
 for(const n of nodes){if(n.town||n.edges.length!==2||n.edges.some(e=>e.street||e.noJoin)||(n.loc&&lotOf[n.loc]?.w))continue;const[a,b]=n.edges;if(a===b)continue;const A=a.a===n.id?[...a.P].reverse():a.P.slice(),B=b.a===n.id?b.P.slice():[...b.P].reverse();const k0=Math.min(9,A.length-1),k1=Math.min(9,B.length-1),Q=[...A.slice(-k0-1),...B.slice(1,k1+1)].map(p=>p.slice());for(let k=0;k<26;k++){const q=Q.map(p=>p.slice());for(let i=1;i<Q.length-1;i++)for(const c of[0,1])Q[i][c]=q[i][c]*.4+(q[i-1][c]+q[i+1][c])*.3}
  for(let i=0;i<=k0;i++)A[A.length-1-k0+i]=Q[i];for(let i=0;i<=k1;i++)B[i]=Q[k0+i].slice();[n.x,n.z]=Q[k0];a.P=a.a===n.id?A.reverse():A;b.P=b.a===n.id?B:B.reverse();bb(a);bb(b)}
 // --- final geometry: heights
 for(const e of edges){if(e.street)e.P=resample(e.P,8);else e.P=resample(e.P,6);e.n=e.P.length}
 const H=W.H,ty=(x,z)=>heightTri(H,x,z);
 // rail profile
 for(const r of rails){const n=r.P.length,t=new Float64Array(n),f=new Float64Array(n).fill(NaN),span=new Uint8Array(n);r.P.forEach((p,i)=>{t[i]=ty(...p)+.35;const q=lidx(...p);if(W.wdist[q]<5&&!(W.wkind[q]&8))span[i]=1;for(const P of W.pads)if(P.town&&Math.hypot(p[0]-P.x,p[1]-P.z)<P.town.radius)f[i]=P.y+.12});
  if(r.joins){const m=rails.find(q=>q.id===r.joins);let b=0;m.P.forEach((p,i)=>{if(dist(p,r.P[0])<dist(m.P[b],r.P[0]))b=i});r.P[0]=m.P[b].slice(0,2);f[0]=m.Y[b]}
  dry(r.P,t,W);spans(r,t,f,span,W,6,3);gully(r,t,f,900,5.5);r.Y=solveProfile(solveProfile(t,f,900),f,120);polish(r.Y,f,6)}
 // junction heights
 for(const n of nodes){const pad=n.town&&W.pads.find(p=>p.id===n.town);if(pad){n.y=pad.y;continue}let s=0;for(const[a,b]of[[0,0],[18,0],[-18,0],[0,18],[0,-18]])s+=ty(n.x+a,n.z+b);n.y=s/5;const q=lidx(n.x,n.z);if(W.wdist[q]<30)n.y=Math.max(n.y,W.level[q]+(W.wkind[q]&8?1.2:2.4))}
 aS.y=aN.y=bS.y=bN.y=Math.max(...[aS,bS,aN,bN].map(n=>W.level[lidx(n.x,n.z)]<-900?-1e9:W.level[lidx(n.x,n.z)]+4.6));
 const crossings=[];
 for(const e of edges){const n=e.P.length,t=new Float64Array(n),f=new Float64Array(n).fill(NaN),span=new Uint8Array(n);e.s=[0];for(let i=1;i<n;i++)e.s.push(e.s[i-1]+dist(e.P[i-1],e.P[i]));
  e.P.forEach((p,i)=>{t[i]=ty(...p);if(e.street)f[i]=e.y;const q=lidx(...p);if(!e.ford&&!e.street&&!e.bridgeOut&&W.wdist[q]<4){if(W.wkind[q]&8){(e.culverts||=[]).push(i);t[i]=Math.max(t[i],W.level[q]+1.9)}else span[i]=1}});
  if(e.ford)e.P.forEach((p,i)=>{const q=lidx(...p);if(W.wdist[q]<3)f[i]=W.level[q]-.38});
  f[0]=nodes[e.a].y;f[n-1]=nodes[e.b].y;if(e.bridgeOut)f.fill(aS.y);
  if(!e.ford&&!e.bridgeOut)dry(e.P,t,W);
  for(const r of rails)for(let k=1;k<r.P.length;k++){const A=r.P[k-1],B=r.P[k],b=e.box;if(Math.max(A[0],B[0])<b[0]||Math.min(A[0],B[0])>b[2]||Math.max(A[1],B[1])<b[1]||Math.min(A[1],B[1])>b[3])continue;for(let i=1;i<n;i++){const c=cross(e.P[i-1],e.P[i],A,B);if(!c)continue;const y=mix(r.Y[k-1],r.Y[k],c.u);f[i-1]=f[i]=y+.02;const x=mix(e.P[i-1][0],e.P[i][0],c.t),z=mix(e.P[i-1][1],e.P[i][1],c.t);crossings.push({x,z,y,edge:e,rail:r.id,railIndex:k,s:mix(e.s[i-1],e.s[i],c.t),half:e.half,roadDir:Math.atan2(e.P[i][0]-e.P[i-1][0],e.P[i][1]-e.P[i-1][1]),railDir:Math.atan2(B[0]-A[0],B[1]-A[1])})}}
  const a=e.kind==='highway'?140:e.kind==='road'?70:44;if(!e.street&&!e.ford&&!e.bridgeOut){spans(e,t,f,span,W,e.kind==='highway'?5:e.kind==='road'?4:2.6,2);if(e.kind!=='dirt')gully(e,t,f,a,5.5)}
  f[0]=nodes[e.a].y;f[n-1]=nodes[e.b].y;e.Y=solveProfile(solveProfile(t,f,a),f,a*.3);polish(e.Y,f,5);e.len=e.s[n-1]}
 await pause();

 // --- farmsteads along the back roads
 const farms=[],FR=rng('farms');for(const e of edges){if(e.street||e.ford||e.bridgeOut||e.len<160)continue;for(let s=70+FR()*200;s<e.len-60;s+=230+FR()*420){let i=0;while(e.s[i+1]<s)i++;const p=e.P[i],q=e.P[i+1],l=dist(p,q),dx=(q[0]-p[0])/l,dz=(q[1]-p[1])/l,sd=FR()<.5?1:-1,w=38,d=42,o=e.half+4+d/2,x=p[0]-dz*o*sd,z=p[1]+dx*o*sd,y=e.Y[i];
   if(Math.max(Math.abs(x),Math.abs(z))>2850||W.wdist[lidx(x,z)]<45||railDist(x,z)<45||(e.bridges||[]).some(b=>s>b.s0-40&&s<b.s1+40))continue;if(W.pads.some(P=>Math.hypot(P.x-x,P.z-z)<P.r+55)||farms.some(f=>Math.hypot(f.x-x,f.z-z)<200))continue;let m=0;for(const[a,b]of[[24,0],[-24,0],[0,24],[0,-24]])m=Math.max(m,Math.abs(ty(x+a,z+b)-y));if(m>3.2)continue;const c=nearest([x,z],36,E=>E!==e);if(c)continue;
   farms.push({x,z,w,d,heading:Math.atan2(dz*sd,-dx*sd),frontage:w,zone:'farm',y})}}
 for(const f of farms)flatten(W,{x:f.x,z:f.z,r:28,blend:22,y:f.y});

 // --- grade everything into the ground
 const w=new Float32Array(W1*W1),wy=new Float32Array(W1*W1),dm=new Float32Array(W1*W1).fill(99),co=new Float32Array(W1*W1);W.roadDist=dm;W.paved=new Uint8Array(W1*W1);
 const grade=(P,Y,half,core,code,o)=>{const inSpan=i=>o.bridges?.some(b=>i>=b.i0&&i<b.i1),R=core+44;for(let i=0;i<P.length-1;i++){if(inSpan(i))continue;const a=P[i],b=P[i+1],open0=i>0&&inSpan(i-1)||(o.dead0&&i===0),open1=inSpan(i+1)||(o.dead1&&i===P.length-2),dx=b[0]-a[0],dz=b[1]-a[1],l2=dx*dx+dz*dz||1;
   const i0=Math.max(0,Math.ceil((Math.min(a[0],b[0])-R+HALF)/CELL)),i1=Math.min(N,Math.floor((Math.max(a[0],b[0])+R+HALF)/CELL)),j0=Math.max(0,Math.ceil((Math.min(a[1],b[1])-R+HALF)/CELL)),j1=Math.min(N,Math.floor((Math.max(a[1],b[1])+R+HALF)/CELL));
   for(let j=j0;j<=j1;j++){const z=j*CELL-HALF;for(let q=i0;q<=i1;q++){const x=q*CELL-HALF;let t=((x-a[0])*dx+(z-a[1])*dz)/l2;if((t<0&&open0)||(t>1&&open1))continue;t=t<0?0:t>1?1:t;const ex=x-a[0]-dx*t,ez=z-a[1]-dz*t,d2=ex*ex+ez*ez;if(d2>R*R)continue;const d=Math.sqrt(d2),k=j*W1+q,e=Math.max(0,d-core)+.35,g=1/(e*e*e);w[k]+=g;wy[k]+=g*(Y[i]+(Y[i+1]-Y[i])*t);const dd=d-half;if(dd<dm[k]){dm[k]=dd;W.paved[k]=code;co[k]=core-half}}}}};
 for(const e of edges)grade(e.P,e.Y,e.half,e.half+(e.street?4:e.kind==='dirt'?3.4:4.6),e.ford?5:e.kind==='highway'?1:e.kind==='road'?2:e.kind==='dirt'?3:4,{bridges:e.bridges,dead0:nodes[e.a]===aS||nodes[e.a]===aN,dead1:nodes[e.b]===aS||nodes[e.b]===aN});
 for(const r of rails)grade(r.P,r.Y,2.4,5,6,{bridges:r.bridges});
 for(let j=0;j<=N;j++)for(let i=0;i<=N;i++){const k=j*W1+i;if(!w[k])continue;const y=wy[k]/w[k],h=H[k],d=dm[k]-co[k];let b=1-smooth(0,Math.min(44,6+Math.abs(y-h)*2.6),d);if(b<=0)continue;const q=lidx(i*CELL-HALF,j*CELL-HALF),wd=W.wdist[q];if(wd<0&&!(W.wkind[q]&8)&&W.paved[k]!==5)b*=smooth(-7,0,wd);H[k]=mix(h,y,b)}
 return Object.assign(W,{nodes,edges,rails,crossings,gates,lotOf,townLots,farms,railDist,bridgeOut:{x:BR.x,z:BR.z,y:aS.y,south:aS,north:aN}})}

const dry=(P,t,W)=>{P.forEach((p,i)=>{const q=lidx(p[0],p[1]);if(W.wdist[q]<12&&W.level[q]>-900)t[i]=Math.max(t[i],W.level[q]+1.7)})};
const polish=(Y,f,n)=>{for(let k=0;k<n;k++)for(let i=1;i<Y.length-1;i++)if(Number.isNaN(f[i]))Y[i]=(Y[i-1]+2*Y[i]+Y[i+1])/4};
// Turn runs of over-water points into level bridge spans.
function spans(e,t,f,span,W,clear,pad){const n=t.length;for(let i=0;i<n;i++)if(span[i])for(let k=1;k<=2;k++)if(i-k>=0&&span[i-k]===0&&false)span[i-k]=2;
 const runs=[];for(let i=0;i<n;i++)if(span[i]){let j=i;while(j+1<n&&(span[j+1]||span[j+2]||span[j+3]||span[j+4]))j++;runs.push([Math.max(1,i-pad),Math.min(n-2,j+pad)]);i=j}
 for(let k=1;k<runs.length;k++)if(runs[k][0]-runs[k-1][1]<5){runs[k-1][1]=runs[k][1];runs.splice(k--,1)}
 for(const[i0,i1]of runs){let L=-1e9;for(let i=i0;i<=i1;i++){const q=lidx(e.P[i][0],e.P[i][1]);if(W.wdist[q]<20)L=Math.max(L,W.level[q])}const y=Math.max(L+clear,Math.min((t[i0]+t[i1])/2,L+clear+2.5));for(let i=i0;i<=i1;i++)f[i]=y;const S=e.s||e.P.map((_,i)=>i*5);(e.bridges||=[]).push({i0,i1,s0:S[i0],s1:S[i1],y,water:true})}}
// A trestle wherever the smoothed line would need a very tall embankment.
function gully(e,t,f,a,lim){const y=solveProfile(solveProfile(t,f,a),f,a*.3),n=t.length,S=e.s||e.P.map((_,i)=>i*5),near=(a,b)=>{for(let q=Math.max(0,a);q<=Math.min(n-1,b);q++)if(!Number.isNaN(f[q]))return true;return false};let i=2;while(i<n-2){if(y[i]-t[i]>lim&&Number.isNaN(f[i])){let j=i;while(j<n-3&&y[j+1]-t[j+1]>lim*.45&&Number.isNaN(f[j+1]))j++;let k=i;while(k>2&&y[k-1]-t[k-1]>lim*.45&&Number.isNaN(f[k-1]))k--;if(j-k>=3&&!near(k-12,j+12)){const Y=(y[k]+y[j])/2;if(Math.abs(y[k]-y[j])<3){for(let q=k;q<=j;q++)f[q]=Y;(e.bridges||=[]).push({i0:k,i1:j,s0:S[k],s1:S[j],y:Y,water:false})}}i=j+4}else i++}
 e.bridges?.sort((p,q)=>p.i0-q.i0)}
export const zoneOf=t=>({bank:'commercial',train_station:'civic',police:'civic',hotel:'commercial',cafe:'commercial',newspaper:'commercial',theatre:'commercial',gunsmith:'commercial',clothing:'commercial',garage:'commercial',speakeasy:'commercial',fence:'industrial',armory:'civic',hospital:'civic',courthouse:'civic',church:'civic',docks:'industrial',jewelry:'commercial',doctor:'commercial',store:'commercial',dancehall:'commercial',prison:'civic',oilfield:'industrial',mine:'industrial',quarry:'industrial',grain:'industrial'})[t]||'residential';
