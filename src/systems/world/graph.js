// Spatial queries and pathfinding over the finished road graph.
import * as THREE from 'three';
export function createGraph(W,heightAt){const C=48,OFF=4096,seg=[],grid=new Map();
 const nodes=W.nodes.map(n=>({id:n.id,pos:new THREE.Vector3(n.x,n.y,n.z),edges:n.edges.map(e=>e.id),town:n.town||null,loc:n.loc||null}));
 const edges=W.edges.map(e=>({id:e.id,a:e.a,b:e.b,kind:e.ford?'dirt':e.kind,width:e.half*2,points:e.P.map((p,i)=>new THREE.Vector3(p[0],e.Y[i],p[1])),length:e.len,s:e.s,town:e.town||null,walk:e.walk||0,main:!!e.main,brick:!!e.brick,ford:!!e.ford,blocked:!!e.bridgeOut,bridges:(e.bridges||[]).map(b=>({s0:b.s0,s1:b.s1,y:b.y,overWater:b.water})),route:W.routeNumbers?.[e.id]||null,speed:{highway:27,road:20,dirt:12,street:11}[e.kind]}));
 for(const e of edges)for(let i=1;i<e.points.length;i++){const a=e.points[i-1],b=e.points[i],k=seg.length;seg.push({e,i:i-1,ax:a.x,az:a.z,dx:b.x-a.x,dz:b.z-a.z,l2:(b.x-a.x)**2+(b.z-a.z)**2||1,mark:0});
  for(let j=Math.floor((Math.min(a.z,b.z)+OFF)/C);j<=Math.floor((Math.max(a.z,b.z)+OFF)/C);j++)for(let q=Math.floor((Math.min(a.x,b.x)+OFF)/C);q<=Math.floor((Math.max(a.x,b.x)+OFF)/C);q++){const c=j*256+q;(grid.get(c)||grid.set(c,[]).get(c)).push(k)}}
 let mark=0;const hit={seg:null,t:0,d:0};
 // nearest segment by ring search. filter(edge)->bool
 const find=(x,z,R,filter,edgeBias)=>{mark++;let best=null,bt=0,bd=R;const ci=Math.floor((x+OFF)/C),cj=Math.floor((z+OFF)/C),fx=(x+OFF)-ci*C,fz=(z+OFF)-cj*C,m0=Math.min(fx,fz,C-fx,C-fz);
  for(let r=0;r<=180;r++){if(r>0&&(r-1)*C+m0>bd)break;for(let j=-r;j<=r;j++){const full=Math.abs(j)===r;for(let i=-r;i<=r;i+=full?1:2*r||1){const l=grid.get((cj+j)*256+ci+i);if(!l)continue;for(const k of l){const s=seg[k];if(s.mark===mark)continue;s.mark=mark;if(filter&&!filter(s.e))continue;let t=((x-s.ax)*s.dx+(z-s.az)*s.dz)/s.l2;t=t<0?0:t>1?1:t;const d=Math.hypot(x-s.ax-s.dx*t,z-s.az-s.dz*t)-(edgeBias?s.e.width/2:0);if(d<bd){bd=d;best=s;bt=t}}}}}
  hit.seg=best;hit.t=bt;hit.d=bd;return best?hit:null};
 const result=h=>{const s=h.seg,e=s.e,a=e.points[s.i],b=e.points[s.i+1],l=Math.sqrt(s.l2);return{point:new THREE.Vector3().lerpVectors(a,b,h.t),dir:new THREE.Vector3(s.dx/l,(b.y-a.y)/l,s.dz/l).normalize(),dist:h.d,kind:e.kind,width:e.width,edge:e,t:(e.s[s.i]+(e.s[s.i+1]-e.s[s.i])*h.t)/e.length,index:s.i}};
 const open=e=>!e.blocked;
 const nearestRoad=(x,z,o={})=>{const h=find(x,z,1e9,o.filter||(o.includeBlocked?null:open));return h&&result(h)};
 const pointOn=(e,s,out=new THREE.Vector3())=>{s=Math.min(e.length,Math.max(0,s));let lo=0,hi=e.s.length-1;while(hi-lo>1){const m=lo+hi>>1;e.s[m]<=s?lo=m:hi=m}return out.lerpVectors(e.points[lo],e.points[hi],(s-e.s[lo])/(e.s[hi]-e.s[lo]||1))};
 const n=nodes.length,g=new Float64Array(n),from=new Int32Array(n),fe=new Int32Array(n),st=new Uint8Array(n),hk=[],hv=[];
 const push=(k,v)=>{let i=hk.length;hk.push(k);hv.push(v);while(i){const p=i-1>>1;if(hv[p]<=v)break;hk[i]=hk[p];hv[i]=hv[p];i=p}hk[i]=k;hv[i]=v},pop=()=>{const r=hk[0],k=hk.pop(),v=hv.pop(),m=hk.length;if(m){let i=0;for(;;){let c=2*i+1;if(c>=m)break;if(c+1<m&&hv[c+1]<hv[c])c++;if(hv[c]>=v)break;hk[i]=hk[c];hv[i]=hv[c];i=c}hk[i]=k;hv[i]=v}return r};
 const PEN={highway:1,road:1.12,street:1.25,dirt:1.55};
 // opts: {avoid(edge)->bool, shortest:true ignores road quality, info:{} receives {length}}
 function findPath(a,b,o={}){const f=o.avoid?e=>!e.blocked&&!o.avoid(e):open;let h=find(a.x,a.z,1e9,f);if(!h)return[];const A=result(h);h=find(b.x,b.z,1e9,f);if(!h)return[];const B=result(h),sa=A.t*A.edge.length,sb=B.t*B.edge.length,out=[];
  const cut=(e,s0,s1)=>{if(s0<=s1){out.push(pointOn(e,s0));for(let i=0;i<e.s.length;i++)if(e.s[i]>s0+.5&&e.s[i]<s1-.5)out.push(e.points[i].clone());out.push(pointOn(e,s1))}else{out.push(pointOn(e,s0));for(let i=e.s.length-1;i>=0;i--)if(e.s[i]<s0-.5&&e.s[i]>s1+.5)out.push(e.points[i].clone());out.push(pointOn(e,s1))}};
  const w=e=>o.shortest?1:e.ford?2.2:PEN[e.kind],direct=A.edge===B.edge?Math.abs(sa-sb)*w(A.edge):Infinity;
  g.fill(Infinity);st.fill(0);hk.length=hv.length=0;const tx=B.point.x,tz=B.point.z,H=i=>Math.hypot(nodes[i].pos.x-tx,nodes[i].pos.z-tz);
  const seed=(i,c)=>{if(c<g[i]){g[i]=c;from[i]=-1;push(i,c+H(i))}};seed(A.edge.a,sa*w(A.edge));seed(A.edge.b,(A.edge.length-sa)*w(A.edge));
  let best=direct,end=-1;while(hk.length){const v=hv[0],i=pop();if(st[i])continue;st[i]=1;if(v>=best)break;if(i===B.edge.a&&g[i]+sb*w(B.edge)<best){best=g[i]+sb*w(B.edge);end=i}if(i===B.edge.b&&g[i]+(B.edge.length-sb)*w(B.edge)<best){best=g[i]+(B.edge.length-sb)*w(B.edge);end=i}
   for(const q of nodes[i].edges){const e=edges[q];if(!f(e))continue;const j=e.a===i?e.b:e.a;if(st[j])continue;const c=g[i]+e.length*w(e);if(c<g[j]){g[j]=c;from[j]=i;fe[j]=q;push(j,c+H(j))}}}
  if(best===Infinity)return[];if(end<0){cut(A.edge,sa,sb)}else{const ch=[];for(let i=end;from[i]>=0;i=from[i])ch.push([fe[i],from[i]]);ch.reverse();const first=ch.length?ch[0][1]:end;cut(A.edge,sa,first===A.edge.a&&!(first===A.edge.b&&A.edge.length-sa<sa)?0:A.edge.length);for(const[q,p]of ch){const e=edges[q];e.a===p?cut(e,0,e.length):cut(e,e.length,0)}cut(B.edge,end===B.edge.a&&!(end===B.edge.b&&B.edge.length-sb<sb)?0:B.edge.length,sb)}
  let L=0;const r=[out[0]];for(const p of out)if(p.distanceToSquared(r[r.length-1])>.25){L+=p.distanceTo(r[r.length-1]);r.push(p)}if(o.info)o.info.length=L;return r}
 return{nodes,edges,find,result,nearestRoad,pointOn,findPath}}
