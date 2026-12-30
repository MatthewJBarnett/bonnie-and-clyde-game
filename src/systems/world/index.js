import * as THREE from 'three';
import {TOWNS,LOCATIONS,LOC,regionAt} from '../../data/locations.js';
import {N,CELL,HALF,W1,LN,LCELL,L1} from './params.js';
import {newWorld,genTerrain,heightTri,masks,clamp,edit} from './gen-terrain.js';
import {genRoads} from './gen-roads.js';
import {bakeCover,rawField} from './cover.js';
import {createMaterials} from './materials.js';
import {createTerrain} from './terrain.js';
import {buildRoads,buildWater} from './ribbons.js';
import {buildStructures,buildSidewalks} from './structures.js';
import {createGraph} from './graph.js';
import {createMap} from './map.js';
const SURF=['grass','dirt','mud','gravel','sand','rock','wood','water','crop'];

export default{id:'world',order:5,loading:'Surveying the Southwest',
 async init(ctx){const pause=()=>new Promise(r=>setTimeout(r)),msg=t=>{const m=document.getElementById('loadmsg');if(m)m.textContent=t};
  const W=newWorld(),H=W.H,P=globalThis.__game?.perf||{};let t0=performance.now();const lap=n=>{const t=performance.now();P['world:'+n]=Math.round(t-t0);t0=t};
  await genTerrain(W,pause);lap('terrain');msg('Grading the roads');await pause();await genRoads(W,pause);lap('roads');msg('Ploughing the fields');await pause();W.cover=await bakeCover(W,pause);lap('cover');msg('Laying track');await pause();
  // --- queries
  let walks=null,walkGrid=null;const WG=16,WGN=Math.ceil(2*HALF/WG);
  const heightAt=(x,z)=>{const h=heightTri(H,x,z);if(walkGrid){const l=walkGrid.get((((z+HALF)/WG)|0)*WGN+(((x+HALF)/WG)|0));if(l)for(let i=0;i<l.length;i++){const r=l[i];if(x>=r[0]&&x<=r[2]&&z>=r[1]&&z<=r[3])return h+walks.TOP}}return h};
  W.heightAt=heightAt;
  let graph=createGraph(W);W.near=(x,z,R,not)=>{const h=graph.find(x,z,R,not?e=>e.id!==not.id:null);return h?{dist:h.d,edge:W.edges[h.seg.e.id]}:null};
  const idx=(x,z)=>clamp(Math.round((z+HALF)/CELL),0,N)*W1+clamp(Math.round((x+HALF)/CELL),0,N);
  const waterAt=(x,z)=>{const fx=(x+HALF)/LCELL,fz=(z+HALF)/LCELL,i=fx|0,j=fz|0;if(i<0||j<0||i>=LN||j>=LN)return null;const k=j*L1+i,u=fx-i,v=fz-j,a=W.level[k],b=W.level[k+1],c=W.level[k+L1],d=W.level[k+L1+1];let l;if(a>-900&&b>-900&&c>-900&&d>-900)l=(a*(1-u)+b*u)*(1-v)+(c*(1-u)+d*u)*v;else{l=W.level[k+(u>.5?1:0)+(v>.5?L1:0)];if(l<-900)return null}return l>heightTri(H,x,z)?l:null};
  const mats=createMaterials(ctx,W.cover);lap('materials');
  const terrain=createTerrain(ctx,W,mats);walks=buildSidewalks(ctx,W);walkGrid=new Map();for(const r of walks.rects)for(let j=(r[1]+HALF)/WG|0;j<=((r[3]+HALF)/WG|0);j++)for(let i=(r[0]+HALF)/WG|0;i<=((r[2]+HALF)/WG|0);i++){const k=j*WGN+i;(walkGrid.get(k)||walkGrid.set(k,[]).get(k)).push(r)}
  const roads=buildRoads(ctx,W,mats.road),water=buildWater(ctx,W,mats.water,t=>mats.U.tDepth.value=t);await pause();W.lanterns=[];
  const structures=buildStructures(ctx,W);graph=createGraph(W);lap('meshes');
  for(const r of W.rails)r.points=r.P.map((p,i)=>new THREE.Vector3(p[0],r.Y[i]+.25,p[1]));
  const map=createMap(W,graph);
  // bridge decks in a hash of 32 m cells
  const decks=new Map(),dk=(x,z)=>Math.floor((x+HALF)/32)*1000+Math.floor((z+HALF)/32);
  for(const e of [...graph.edges.map(e=>({e,b:e.bridges,w:e.width/2+.3})),...W.rails.map(r=>({e:{points:r.points,s:r.s},b:(r.bridges||[]).map(b=>({...b,y:b.y})),w:1.7,rail:true}))])for(const b of e.b)for(let i=0;i<e.e.points.length-1;i++){if(e.e.s[i+1]<b.s0||e.e.s[i]>b.s1)continue;const a=e.e.points[i],c=e.e.points[i+1],s={ax:a.x,az:a.z,dx:c.x-a.x,dz:c.z-a.z,l2:(c.x-a.x)**2+(c.z-a.z)**2,w:e.w,y:b.y,kind:e.rail?'wood':e.e.kind==='highway'?'asphalt':'wood',t0:(b.s0-e.e.s[i])/(e.e.s[i+1]-e.e.s[i]),t1:(b.s1-e.e.s[i])/(e.e.s[i+1]-e.e.s[i])};const seen=new Set();for(const[u,v]of[[a.x,a.z],[c.x,c.z],[a.x-6,a.z],[a.x+6,a.z],[a.x,a.z-6],[a.x,a.z+6]]){const k=dk(u,v);if(!seen.has(k)){seen.add(k);(decks.get(k)||decks.set(k,[]).get(k)).push(s)}}}
  const deck=(x,z)=>{const l=decks.get(dk(x,z));if(l)for(const s of l){const t=((x-s.ax)*s.dx+(z-s.az)*s.dz)/s.l2;if(t<Math.max(-.05,s.t0)||t>Math.min(1.05,s.t1))continue;const cx=x-s.ax-s.dx*t,cz=z-s.az-s.dz*t;if(cx*cx+cz*cz<s.w*s.w)return s}return null};
  const nrm=new THREE.Vector3();
  const inLot=(l,x,z,m=0)=>{const dx=x-l.x,dz=z-l.z,c=Math.cos(l.heading),s=Math.sin(l.heading);return Math.abs(dx*c-dz*s)<l.w/2+m&&Math.abs(dx*s+dz*c)<l.d/2+m};
  const streamCenter=new THREE.Vector3().copy(ctx.camera.position);
  const townAt=(x,z)=>{for(const t of TOWNS)if((x-t.x)**2+(z-t.z)**2<t.radius*t.radius)return t;return null};
  const fieldAt=(x,z)=>{const k=idx(x,z);return W.cover.surf[Math.min(N-1,Math.round((z+HALF)/CELL))*N+Math.min(N-1,Math.round((x+HALF)/CELL))]===8&&W.roadDist[k]>5?rawField(x,z):null};
  const api={
   heightAt,streamCenter,
   normalAt(x,z,out){const e=1.2;return(out||new THREE.Vector3()).set(heightTri(H,x-e,z)-heightTri(H,x+e,z),2*e,heightTri(H,x,z-e)-heightTri(H,x,z+e)).normalize()},
   surfaceAt(x,z){const w=waterAt(x,z);if(w!==null){const d=deck(x,z);return d?d.kind:w-heightTri(H,x,z)>.08?'water':'mud'}const rd=W.roadDist[idx(x,z)];
    if(rd<6){const h=graph.find(x,z,8,null,true);if(h&&h.d<.4){const k=h.seg.e.kind;const s=k==='highway'||k==='street'?'asphalt':k==='road'?'gravel':'dirt';return s==='dirt'&&api.wetness>.45?'mud':s}if(W.paved[idx(x,z)]===6&&rd<1)return'gravel';if(rd<2.5&&walkGrid.get((((z+HALF)/WG)|0)*WGN+(((x+HALF)/WG)|0))?.some(r=>x>=r[0]&&x<=r[2]&&z>=r[1]&&z<=r[3]))return'asphalt'}
    const d=deck(x,z);if(d)return d.kind;const s=SURF[W.cover.surf[clamp(Math.round((z+HALF)/CELL),0,N-1)*N+clamp(Math.round((x+HALF)/CELL),0,N-1)]];return s==='dirt'&&api.wetness>.45?'mud':s},
   wetness:0,waterAt,
   waterFlow(x,z,out=new THREE.Vector3()){const k=(clamp(Math.round((z+HALF)/LCELL),0,LN)*L1+clamp(Math.round((x+HALF)/LCELL),0,LN))*2;return out.set(W.flow[k],0,W.flow[k+1])},
   deckAt(x,z){return deck(x,z)?.y??null},
   roads:{nodes:graph.nodes,edges:graph.edges},
   nearestRoad:graph.nearestRoad,pointOnEdge:graph.pointOn,findPath:graph.findPath,
   // A road point roughly `dist` metres from x,z (0.75..1.35 of it).
   randomRoadPoint(x,z,dist=100,o={}){const r=o.rng||ctx.rng;let best=null,bs=1e9;for(let i=0;i<14;i++){const a=r()*6.2832,h=graph.nearestRoad(x+Math.sin(a)*dist,z+Math.cos(a)*dist,o);if(!h)continue;const d=Math.hypot(h.point.x-x,h.point.z-z),e=Math.abs(d-dist)/Math.max(dist,1);if(e<bs){bs=e;best=h}if(e<.25)break}return best},
   rail:W.rails.map(r=>({id:r.id,name:r.name,points:r.points,length:(r.points.length-1)*5,stations:r.stations.map(id=>{const l=LOC[id];let b=0;r.points.forEach((p,i)=>{if(Math.hypot(p.x-l.x,p.z-l.z)<Math.hypot(r.points[b].x-l.x,r.points[b].z-l.z))b=i});return{id,name:l.name,s:b*5,index:b,pos:r.points[b]}}),bridges:(r.bridges||[]).map(b=>({s0:b.s0,s1:b.s1,y:b.y})),joins:r.joins||null})),
   crossings:W.crossings.map(c=>({pos:new THREE.Vector3(c.x,c.y,c.z),edge:graph.edges[c.edge.id],s:c.s,rail:c.rail,railS:c.railIndex*5,roadDir:c.roadDir,railDir:c.railDir})),
   railDistance:W.railDist,townAt,regionAt:(x,z)=>regionAt(x,z),
   spawnPoint(q){let x,z;if(typeof q==='string'){const t=TOWNS.find(t=>t.id===q),l=W.lotOf[q];if(t){let b=null,bd=1e9;for(const n of W.nodes)if(n.town===q&&n.edges.length>2){const d=Math.hypot(n.x-t.x,n.z-t.z);if(d<bd){bd=d;b=n}}const e=b.edges[0],w=Math.max(...b.edges.map(e=>e.half))+1.5;x=b.x+w;z=b.z+w}
     else if(l&&l.w){x=l.x+Math.sin(l.heading)*(l.d/2+1.4);z=l.z+Math.cos(l.heading)*(l.d/2+1.4)}else if(q==='red_river_bridge'){x=W.bridgeOut.x+5.2;z=W.bridgeOut.z+58}else if(LOC[q]){const h=graph.nearestRoad(LOC[q].x,LOC[q].z),o=h.width/2+1.8;x=h.point.x-h.dir.z*o;z=h.point.z+h.dir.x*o;if(waterAt(x,z)!==null){x=h.point.x+h.dir.z*o;z=h.point.z-h.dir.x*o}}else{x=0;z=1200}}else{x=q?.x||0;z=q?.z||0}
    if(waterAt(x,z)!==null&&deck(x,z)===null){let ok=false;for(let r=6;r<90&&!ok;r+=6)for(let a=0;a<6.28;a+=.52){const X=x+Math.sin(a)*r,Z=z+Math.cos(a)*r;if(waterAt(X,Z)===null){x=X;z=Z;ok=true;break}}if(!ok){const h=graph.nearestRoad(x,z);x=h.point.x+h.dir.z*(h.width/2+1.5);z=h.point.z-h.dir.x*(h.width/2+1.5)}}
    return new THREE.Vector3(x,heightAt(x,z),z)},
   isFlat(x,z,r=5){let a=1e9,b=-1e9;for(let i=0;i<9;i++){const h=heightTri(H,x+(i?Math.cos(i*.785)*r:0),z+(i?Math.sin(i*.785)*r:0));a=Math.min(a,h);b=Math.max(b,h)}return b-a<Math.max(.25,r*.09)},
   townPlan(id){const t=TOWNS.find(t=>t.id===id);if(!t)return{streets:[],lots:[],y:0};return plans[id]||={town:t,y:W.pads.find(p=>p.id===id).y,streets:graph.edges.filter(e=>e.town===id&&!e.ford),lots:W.townLots[id].map(l=>({...l,y:heightTri(H,l.x,l.z)})),nodes:graph.nodes.filter(n=>n.town===id),gates:W.gates.filter(g=>g.town===id).map(g=>({x:g.n.x,z:g.n.z,dir:g.dir}))}},
   lotOf(id){const l=W.lotOf[id];return l?{...l,y:heightTri(H,l.x,l.z)}:null},siteLots:LOCATIONS.filter(l=>!l._town&&W.lotOf[l.id]?.w).map(l=>({...W.lotOf[l.id],y:heightTri(H,l.x,l.z)})),
   farmLots:W.farms.map(f=>({...f})),lotAt(x,z){const t=townAt(x,z);if(t)return W.townLots[t.id].find(l=>inLot(l,x,z))||null;for(const id in W.lotOf)if(W.lotOf[id].w&&inLot(W.lotOf[id],x,z))return W.lotOf[id];return W.farms.find(l=>inLot(l,x,z))||null},
   fieldAt,masksAt:(x,z,o)=>masks(x,z,o||{}),roadDistance:(x,z)=>W.roadDist[idx(x,z)],waterDistance:(x,z)=>W.wdist[clamp(Math.round((z+HALF)/LCELL),0,LN)*L1+clamp(Math.round((x+HALF)/LCELL),0,LN)],
   // One stop for scattering plants: what belongs here and whether the ground is free.
   vegetationAt(x,z){const m=masks(x,z,VM),k=idx(x,z),f=fieldAt(x,z),wd=api.waterDistance(x,z),wet=waterAt(x,z)!==null,rd=W.roadDist[k];const free=!wet&&rd>2.2&&!townAt(x,z)&&!api.lotAt(x,z);let kind='oak',trees=.06;if(m.pine>.35){kind='pine';trees=.85*m.pine}else if(m.ozark>.3){kind='hardwood';trees=.9*m.ozark}else if(m.ouachita>.3){kind='pine';trees=.85*m.ouachita}else if(m.louisiana>.4){kind=wd<30?'cypress':'hardwood';trees=.55}else if(m.dust>.4){kind='scrub';trees=.04}else if(m.west>.4){kind='mesquite';trees=.14}else if(m.missouri>.4)trees=.28;else if(m.kansas>.4||m.iowa>.4)trees=.03;if(wd<34&&m.dust<.5){trees=Math.max(trees,.45);if(kind==='oak'||kind==='mesquite')kind='cottonwood'}return{free,kind,trees:f?0:trees,field:f,wet,grass:f||!free?0:clamp(1-m.dust*.75,.1,1),slope:1-api.normalAt(x,z,nrm).y}},
   bridges:W.bridges,culverts:W.culverts,bridgeOut:{x:W.bridgeOut.x,z:W.bridgeOut.z,y:W.bridgeOut.y},poles:W.poles,cutWires,rivers:W.rivers.map(r=>({id:r.id,name:r.name,points:r.P.map(p=>new THREE.Vector3(p[0],p[3],p[1])),halfWidth:r.P.map(p=>p[2])})),lakes:W.lakes.map(l=>({id:l.id,name:l.name,x:l.x,z:l.z,rx:l.rx,rz:l.rz,level:l.level})),
   bounds:{min:-3000,max:3000,hard:HALF},...map,
   // Press a crater or a berm into the ground. dy negative digs.
   deform(x,z,r,dy){edit(H,x,z,r,(d,h)=>h+dy*(1-(d/r)**2)**2);terrain.invalidate(x,z,r+CELL)},
   terrainStats:terrain.stats,setQuality(q){terrain.setQuality(q)}};
  const plans={},VM={};
  function cutWires(pole){const p=typeof pole==='object'?pole:W.poles[pole];if(!p||p.cut)return false;p.cut=true;return true}
  api._w=W;api._colliders=structures.colliders;api._cull=[...structures.nearList,...walks.group.children];api._mats=mats;api._terrain=terrain;api._groups={roads,water};lap('api');
  // the player's start and any code running before the first frame needs ground under it
  terrain.update(ctx.camera.position);return api},
 ready(ctx){const w=ctx.sys.world,ph=ctx.sys.physics;if(ph?.addStatic)for(const c of w._colliders)ph.addStatic(c);
  if(ctx.sys.render?.addLight)for(const l of w._w.lanterns)ctx.sys.render.addLight({pos:new THREE.Vector3(l.x,l.y,l.z),color:0xff3a18,intensity:4,range:9,flicker:.15});
  ctx.bus.on('explosion',e=>{if(!e?.pos||!(e.radius>3))return;const{x,z}=e.pos;if(w.roadDistance(x,z)<2||w.townAt(x,z)||w.lotAt(x,z)||Math.abs(w.heightAt(x,z)-e.pos.y)>2.5)return;w.deform(x,z,Math.max(5.7,Math.min(9,e.radius*.8)),-Math.min(1,e.radius*.1))})},
 update(dt,ctx){const w=ctx.sys.world,c=ctx.camera.position;w.streamCenter.copy(c);w._terrain.update(c);w._mats.U.uTime.value=ctx.elapsed%2000;
  const env=ctx.sys.environment,wx=env?.weather,rain=wx==='rain'||wx==='storm';w.wetness=clamp(w.wetness+(rain?dt/40:-dt/150),0,1);
  if((ctx.frame&7)===0||w._last?.distanceToSquared(c)>400){(w._last||=new THREE.Vector3()).copy(c);const k=({low:.7,medium:.85,high:1,ultra:1.35})[ctx.quality]||1;for(const m of w._cull){const b=m.geometry.boundingSphere,d=Math.hypot(b.center.x-c.x,b.center.z-c.z,b.center.y-c.y)-b.radius;m.visible=d<m.userData.cull*k}}}}
