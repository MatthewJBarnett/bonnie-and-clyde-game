import {V,dist,clamp} from './util.js';
import {LOCATIONS} from '../../data/locations.js';
const a=V(),b=V(),d=V();
// Getting about: a sidewalk graph per town, road shoulders between towns, and a small grid search round obstacles.
export function createNav(S){const {ctx}=S,towns=new Map(),W=()=>ctx.sys.world,P=()=>ctx.sys.physics;
 function town(id){if(towns.has(id))return towns.get(id);const plan=W().townPlan?.(id);if(!plan?.streets?.length){towns.set(id,null);return null}
  const nodes=[],segs=[],ends=new Map(),byNode=new Map(),near=new Map(),edgesAt=new Map();
  for(const e of plan.streets)for(const n of[e.a,e.b])(edgesAt.get(n)||edgesAt.set(n,[]).get(n)).push(e);
  const link=(i,j,cross)=>{if(i===j)return;const l=dist(nodes[i],nodes[j]);nodes[i].adj.push({to:j,len:cross?l*1.5+3:l+.01,cross});nodes[j].adj.push({to:i,len:cross?l*1.5+3:l+.01,cross})};
  for(const e of plan.streets){const p=e.points[0],q=e.points[e.points.length-1],L=dist(p,q)||1,dx=(q.x-p.x)/L,dz=(q.z-p.z)/L,w=e.walk||0,off=e.width/2+(w?w*.55:1.1);
   const ids=[[],[]];for(const s of[1,-1]){const nx=-dz*s,nz=dx*s,trim=n=>{let r=0;for(const o of edgesAt.get(n)){if(o===e)continue;const f=o.a===n?o.points[0]:o.points[o.points.length-1],t=o.a===n?o.points[o.points.length-1]:o.points[0],l=dist(f,t)||1;if(((t.x-f.x)*nx+(t.z-f.z)*nz)/l>.5)r=Math.max(r,o.width/2+(o.walk||2)*.55)}return r};
     const t0=trim(e.a),t1=trim(e.b);if(t0+t1>L-1)continue;const mk=(u,n)=>{const i=nodes.length;nodes.push({i,x:p.x+dx*u+nx*off,z:p.z+dz*u+nz*off,adj:[],n});(byNode.get(n)||byNode.set(n,[]).get(n)).push(i);return i};
     const i=mk(t0,e.a),j=mk(L-t1,e.b);ids[0].push(i);ids[1].push(j);link(i,j,false);segs.push({a:i,b:j,x:nodes[i].x,z:nodes[i].z,dx:nodes[j].x-nodes[i].x,dz:nodes[j].z-nodes[i].z,len:L-t0-t1,nx,nz,walk:w||1.4,main:!!e.main,edge:e.id})}
   for(const k of ids)if(k.length===2)link(k[0],k[1],true)}
  for(const[,l]of byNode)for(let i=0;i<l.length;i++)for(let j=i+1;j<l.length;j++){const g=dist(nodes[l[i]],nodes[l[j]]);if(g<2.6&&!nodes[l[i]].adj.some(q=>q.to===l[j]))link(l[i],l[j],false)}
  const N=nodes.length,t={id,plan,nodes,segs,g:new Float64Array(N),from:new Int32Array(N),fc:new Uint8Array(N),st:new Uint8Array(N)};towns.set(id,t);return t}
 // Nearest sidewalk to a point: {seg,u(0..1),x,z,d}
 function project(t,x,z){let r=null,bd=1e18;for(const s of t.segs){const l2=s.dx*s.dx+s.dz*s.dz||1,u=clamp(((x-s.x)*s.dx+(z-s.z)*s.dz)/l2,0,1),px=s.x+s.dx*u,pz=s.z+s.dz*u,q=(x-px)**2+(z-pz)**2;if(q<bd){bd=q;r={seg:s,u,x:px,z:pz}}}if(r)r.d=Math.sqrt(bd);return r}
 function walkways(t,f,to,avoid){const A=project(t,f.x,f.z),B=project(t,to.x,to.z);if(!A||!B)return null;const out=[{x:A.x,z:A.z}];if(A.seg===B.seg){out.push({x:B.x,z:B.z});return out}
  const{nodes,g,from,fc,st}=t;g.fill(1e18);st.fill(0);from.fill(-1);const open=[];const pen=n=>avoid?Math.max(0,60-Math.hypot(n.x-avoid.x,n.z-avoid.z))*3:0;const put=(i,c,p,x)=>{if(c<g[i]){g[i]=c;from[i]=p;fc[i]=x?1:0;open.push(i)}};
  put(A.seg.a,A.u*A.seg.len,-1);put(A.seg.b,(1-A.u)*A.seg.len,-1);const h=i=>Math.hypot(nodes[i].x-B.x,nodes[i].z-B.z);let end=-1,best=1e18;
  while(open.length){let k=0,kc=1e18;for(let i=0;i<open.length;i++){const c=g[open[i]]+h(open[i]);if(c<kc){kc=c;k=i}}const i=open[k];open[k]=open[open.length-1];open.pop();if(st[i])continue;if(kc>=best)break;st[i]=1;
   if(i===B.seg.a||i===B.seg.b){const c=g[i]+(i===B.seg.a?B.u:1-B.u)*B.seg.len;if(c<best){best=c;end=i}}
   for(const e of nodes[i].adj)if(!st[e.to])put(e.to,g[i]+e.len+pen(nodes[e.to]),i,e.cross)}
  if(end<0)return null;const ch=[];for(let i=end;i>=0;i=from[i])ch.push({x:nodes[i].x,z:nodes[i].z,cross:!!fc[i]&&from[i]>=0});ch.reverse();for(const p of ch)if(dist(p,out[out.length-1])>.7||p.cross)out.push(p);out.push({x:B.x,z:B.z});return out}
 // lane: a personal offset so people do not walk in single file
 const shift=(L,lane)=>{if(!lane)return L;for(let i=L.length-1;i>0;i--){const p=L[i-1],q=L[i],l=dist(p,q);if(l<2||q.cross)continue;q.x+=-(q.z-p.z)/l*lane;q.z+=(q.x-p.x)/l*lane}return L};
 function clear(p,q,h=.6){const L=dist(p,q);if(L<.3)return true;a.set(p.x,(p.y??0)+h,p.z);d.set((q.x-p.x)/L,0,(q.z-p.z)/L);return!P().raycast(a,d,L,RO)}
 const RO={entities:false,terrain:false};
 // Path from a to b as [{x,z,cross?}] without the start.
 function route(f,to,{lane=0,avoid=null}={}){const L=dist(f,to);if(L<9&&clear(f,to))return[{x:to.x,z:to.z}];
  const T=W().townAt?.(f.x,f.z),T2=W().townAt?.(to.x,to.z);if(T){const t=town(T.id);if(t){const goal=T2===T?to:null;if(goal){const w=walkways(t,f,goal,avoid);if(w){let n=0;for(let i=1;i<w.length;i++)n+=dist(w[i-1],w[i]);if(n<L*3+30||L>30){shift(w,lane);w.push({x:to.x,z:to.z});return w}}}}}
  if(L>70&&W().findPath){const r=W().findPath(f,to);if(r?.length>1){const out=[];for(let i=1;i<r.length;i++){const p=r[i-1],q=r[i],l=dist(p,q)||1;out.push({x:q.x-(q.z-p.z)/l*4.6,z:q.z+(q.x-p.x)/l*4.6})}out.push({x:to.x,z:to.z});return out}}
  return[{x:to.x,z:to.z}]}
 // Small A* on a .9 m grid; rays decide what is walkable. At most one of these runs per frame (S.budget.grid).
 const CELL=.9,ALT=[[1,0,1],[-1,0,1],[0,1,1],[0,-1,1],[1,1,1.42],[1,-1,1.42],[-1,1,1.42],[-1,-1,1.42]];
 function grid(f,to,max=230){const y0=f.y,seen=new Map(),open=[],K=(i,j)=>(i+500)*1000+j+500,gi=(to.x-f.x)/CELL,gj=(to.z-f.z)/CELL;if(Math.hypot(gi,gj)>44)return null;const H=(i,j)=>Math.hypot(i-gi,j-gj);
  const add=(i,j,y,g,p)=>{const k=K(i,j),o=seen.get(k);if(o&&o.g<=g)return;const n={i,j,y,g,p,f:g+H(i,j)*1.15,done:false};seen.set(k,n);open.push(n)};add(0,0,y0,0,null);let best=null,n=0;
  while(open.length&&n++<max){let k=0;for(let i=1;i<open.length;i++)if(open[i].f<open[k].f)k=i;const c=open[k];open[k]=open[open.length-1];open.pop();if(c.done)continue;c.done=true;const h=H(c.i,c.j);if(!best||h<best.h)best={c,h};if(h<1.05)break;
   for(const[di,dj,w]of ALT){const i=c.i+di,j=c.j+dj;if(seen.get(K(i,j))?.done)continue;const x=f.x+i*CELL,z=f.z+j*CELL,y=P().groundAt(x,z,c.y+.35);if(Math.abs(y-c.y)>.62)continue;a.set(f.x+c.i*CELL,c.y+.55,f.z+c.j*CELL);d.set(x-a.x,y-c.y,z-a.z);const l=d.length();d.multiplyScalar(1/l);if(P().raycast(a,d,l+.28,RO))continue;add(i,j,y,c.g+w,c)}}
  if(!best||best.h>H(0,0)-.8)return null;const out=[];for(let c=best.c;c.p;c=c.p)out.push({x:f.x+c.i*CELL,z:f.z+c.j*CELL});out.reverse();
  // straighten
  const s=[];let from={x:f.x,y:f.y,z:f.z},i=0;while(i<out.length){let j=Math.min(out.length-1,i+9);for(;j>i;j--)if(clear(from,{x:out[j].x,y:from.y,z:out[j].z},.55))break;s.push(out[j]);from={x:out[j].x,y:P().groundAt(out[j].x,out[j].z,from.y+.5),z:out[j].z};i=j+1}
  if(best.h<1.6)s.push({x:to.x,z:to.z});s.partial=best.h>=1.6;return s}
 const doorCache=new Map();
 // Where people go in and out: the real door when towns has built it, otherwise the lot's frontage.
 function door(locId){const l=W().lotOf?.(locId),b=ctx.sys.towns?.building?.(locId);if(b?.door&&Number.isFinite(b.door.x)){const h=b.heading??l?.heading??0;return{x:b.door.x+Math.sin(h)*.5,z:b.door.z+Math.cos(h)*.5,h}}
  if(doorCache.has(locId))return doorCache.get(locId);let r=null;if(l&&l.w)r=front(l);else{const p=W().spawnPoint?.(locId);if(p)r={x:p.x,z:p.z,h:0}}doorCache.set(locId,r);return r}
 const front=l=>({x:l.x+Math.sin(l.heading)*(l.d/2-.4),z:l.z+Math.cos(l.heading)*(l.d/2-.4),h:l.heading});
 const PHONE=new Set(['store','hotel','cafe','bank','police','doctor','garage','hospital','newspaper','theatre','gunsmith','clothing','train_station','courthouse','motel','jewelry','safehouse']);
 function phone(p,max=280,not){let r=null,bd=max;for(const l of LOCATIONS){if(!PHONE.has(l.type)||l.id===not||l.type==='safehouse')continue;const q=dist(l,p);if(q<bd){bd=q;r=l}}return r}
 const DIR=['south','southeast','east','northeast','north','northwest','west','southwest'];
 return{town,project,route,grid,clear,door,front,phone,compass:(f,t)=>DIR[((Math.round(Math.atan2(t.x-f.x,t.z-f.z)/(Math.PI/4))%8)+8)%8],
  safePoint(p,r=0){const y=P().groundAt(p.x,p.z,(p.y??W().heightAt(p.x,p.z))+1.2);return V(p.x,y,p.z)}}}
