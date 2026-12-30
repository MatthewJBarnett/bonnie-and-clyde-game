// The towns system: streams detailed buildings around the camera, keeps cheap far models of everything else, owns colliders, doors, lamps and glass.
import * as THREE from 'three';
import {LOCATIONS,LOC,TOWNS} from '../../data/locations.js';
import {rng} from '../../core/rng.js';
import {Writer} from './builder.js';
import {Kit} from './kit.js';
import {Signs} from './signs.js';
import {buildArrays,LID} from './textures.js';
import {makeMaterials,U} from './material.js';
import {BUILD} from './landmarks.js';
import {reg,loadSmall,merge} from './registry.js';
import {townPlans,townOf} from './plan.js';
import {furnish} from './furnish.js';
import {dressTown} from './street.js';
import dallas from './dallas.js';
import west from './west_dallas.js';
import {defaults} from './generic.js';
import {createModels} from './models.js';
const CELL=96,RADIUS={low:105,medium:135,high:175,ultra:240},FAR={low:900,medium:1300,high:2000,ultra:3200};
const cl=(x,a=0,b=1)=>x<a?a:x>b?b:x,ss=(a,b,x)=>{x=cl((x-a)/(b-a));return x*x*(3-2*x)};

export default{id:'towns',order:25,loading:'Raising the towns',async init(ctx){return createTowns(ctx)},ready(ctx){ctx.sys.towns._ready?.()},update(dt,ctx){ctx.sys.towns._update?.(dt)}};

async function createTowns(ctx){
 const Q=ctx.quality,pause=()=>new Promise(r=>setTimeout(r)),group=new THREE.Group();group.name='towns';ctx.scene.add(group);
 const signs=new Signs(4096,4096,Q==='low'?.5:1),mats=makeMaterials(),tex=buildArrays(Q==='low'?256:512);U.uA.value=tex.A;U.uB.value=tex.B;U.uSign.value=signs.tex;U.uTex.value=Q==='low'?256:512;await pause();
 merge(dallas);merge(west);await loadSmall();const models=createModels(ctx);await models.ready;
 const W=ctx.sys.world,H=(x,z)=>W.heightAt(x,z),K=new Kit(signs),sites=[],records=[],byLoc=new Map(),cells=new Map(),towns=townPlans(ctx);
 const flags=()=>{const f=ctx.state.flags.towns||={};f.win||={};f.prop||={};f.lamp||={};f.board||={};f.burnt||={};return f};
 // --- sites -------------------------------------------------------------
 // Ground level of a site: the street side decides, so doors meet the pavement; `dep` carries foundations down any slope.
 const ground=s=>{const c=Math.cos(s.heading),n=Math.sin(s.heading),at=(x,z)=>H(s.x+x*c+z*n,s.z-x*n+z*c);let lo=1e9;for(const a of[-.5,0,.5])for(const b of[-.5,0,.5])lo=Math.min(lo,at(a*s.w*.96,b*s.d*.96));const y=s.y??Math.max(at(0,s.d/2-.4),at(0,0));s.y=y;s.dep=1.6+Math.max(0,y-lo)};
 const addSite=o=>{const s={heading:0,w:20,d:20,...o};s.id||=(s.town||'site')+'_'+Math.round(s.x)+'_'+Math.round(s.z);if(s.y==null||s.slope!==false)ground(s);s.seed='t'+s.id;s.i=sites.length;sites.push(s);return s};
 const seen=new Set();const place=(l,lot,town)=>{if(seen.has(l.id))return;const fn=reg.locations[l.id]||defaults[l.id]||BUILD[l.type]||defaults[l.type];if(!fn){seen.add(l.id);return}seen.add(l.id);addSite({id:l.id,locationId:l.id,name:l.name,use:l.type,town:town?.id,x:lot.x,z:lot.z,heading:lot.heading||0,w:lot.w||24,d:lot.d||24,loc:l,build:fn,prio:1})};
 for(const t of towns){t.rng=rng('town'+t.id);t.height=H;const T=reg.towns[t.id]||{};t.def=T;T.prepare?.(t);
  for(const lot of t.plan.lots)if(lot.locationId&&LOC[lot.locationId])place(LOC[lot.locationId],lot,t);
  t.plan.lots.forEach((lot,i)=>{if(lot.locationId)return;const b=T.lot?T.lot({...lot,i},i,t):defaults.lot({...lot,i},i,t);if(b?.build)addSite({...b,id:b.id||t.id+'_'+i,town:t.id,x:b.x??lot.x,z:b.z??lot.z,heading:b.heading??lot.heading,w:b.w??lot.w,d:b.d??lot.d,zone:lot.zone,lot})});
  const add=o=>addSite({town:t.id,...o});try{T.extra?.(t,add)}catch(e){ctx.reportError('towns:extra:'+t.id,e)}try{dressTown(t,add,ctx)}catch(e){ctx.reportError('towns:street:'+t.id,e)}}
 for(const l of W.siteLots||[])if(LOC[l.locationId])place(LOC[l.locationId],l,townOf(l));
 for(const l of LOCATIONS)if(!seen.has(l.id)){const lot=W.lotOf?.(l.id);if(lot&&!lot.w&&!['roadside','bridge'].includes(l.type))continue;place(l,lot||{x:l.x,z:l.z,heading:0,w:0,d:0},townOf(l))}
 for(const f of W.farmLots||[])addSite({...defaults.farm(f),x:f.x,z:f.z,heading:f.heading,w:f.w,d:f.d,use:'farm',name:'Farm'});
 for(const f of reg.sites)try{for(const s of(typeof f==='function'?f({world:W,height:H,rng}):f))addSite(s)}catch(e){ctx.reportError('towns:sites',e)}
 // --- building ----------------------------------------------------------
 const D=new Writer(1<<16),G=new Writer(1<<11),L=new Writer(1<<10),S=new Writer(1<<14);const clear=w=>{w.n=0;w.ni=0;return w};
 const run=(s,d,far,g,l,first)=>{K.reset(d,far,g,l);K.first=first;K.cols=[];K.meta=null;K.st=[];K.models=models;K.inst=[];K.site=s;K.dep=s.dep;K.r=rng(s.seed);K.rv=rng(s.seed+'v');K.at(s.x,s.y,s.z,s.heading);let r=null;
  try{r=s.build(K,s.w,s.d,s.loc||s);const u=s.use;if((s.meta||K.meta)&&u&&!s.locationId){K.st=[];K.r=rng(s.seed+'f');K.at(s.x,s.y,s.z,s.heading);furnish(K,s,s.meta||K.meta)}}catch(e){ctx.reportError('towns:build:'+s.id,e)}return r};
 const cellOf=(x,z)=>{const i=Math.floor(x/CELL),j=Math.floor(z/CELL),k=i*4096+j;let c=cells.get(k);if(!c){c={k,i,j,sites:[],x0:1e9,x1:-1e9,z0:1e9,z1:-1e9,far:null,det:null,state:0,lamps:[],wins:[],lights:[],doors:[],ranges:new Map(),vr:new Map()};cells.set(k,c)}return c};
 for(const s of sites){const c=cellOf(s.x,s.z);c.sites.push(s);s.cell=c;const r=Math.hypot(s.w,s.d)/2;c.x0=Math.min(c.x0,s.x-r);c.x1=Math.max(c.x1,s.x+r);c.z0=Math.min(c.z0,s.z-r);c.z1=Math.max(c.z1,s.z+r)}
 const mesh=(w,m,shadow=true)=>{if(!w.ni)return null;const q=new THREE.Mesh(w.geometry(),m);q.matrixAutoUpdate=false;q.castShadow=shadow;q.receiveShadow=shadow;group.add(q);return q};
 const cols=[],lampAll=[],escapes=[],roofs=[];let T0=performance.now();
 const grid=new Map(),GK=(x,z)=>Math.floor(x/24)*4096+Math.floor(z/24);
 const register=(s,ret)=>{const m=K.meta;s.meta=m;s.h=ret?.h||4;s.cols=K.cols;for(const e of K.escapes)escapes.push({...e,id:s.id});
  if(s.deco)return;const V=p=>new THREE.Vector3(p.x,p.y,p.z),dir={x:Math.sin(s.heading),z:Math.cos(s.heading)};
  const rec={id:s.id,locationId:s.locationId||null,interiorId:s.locationId||(m?s.id:null),name:s.name||'',use:s.use||null,district:s.district||null,town:s.town||null,pos:new THREE.Vector3(s.x,m?.floorY??s.y,s.z),heading:m?.interior.heading??s.heading,door:m?V(m.door):new THREE.Vector3(s.x+dir.x*s.d/2,s.y,s.z+dir.z*s.d/2),doorDir:m?.doorDir||dir,doorSize:m?.doorSize||{w:1.2,h:2.3},size:{x:s.w,y:s.h,z:s.d},floorY:m?.floorY??s.y,interior:m?.interior?{...m.interior,center:V(m.interior.center)}:null,openings:(m?.openings||[]).map(o=>({...o,pos:V(o.pos)})),enterable:!!m,furnished:!!m&&!s.locationId,spots:(m?.spots||[]).map(q=>({...q,pos:V(q.pos)})),counter:m?.counter?V(m.counter):null,register:m?.register?V(m.register):null,site:s};
  s.rec=rec;records.push(rec);if(s.locationId)byLoc.set(s.locationId,rec);const R=Math.hypot(s.w,s.d)/2;for(let x=Math.floor((s.x-R)/24);x<=Math.floor((s.x+R)/24);x++)for(let z=Math.floor((s.z-R)/24);z<=Math.floor((s.z+R)/24);z++){const k=x*4096+z;(grid.get(k)||grid.set(k,[]).get(k)).push(rec)}};
 // far pass: everything once. Landmarks first, so they get their lettering in the sign atlas before anyone else.
 const order=[...sites].sort((a,b)=>(b.prio||0)-(a.prio||0));for(const s of order)if(s.prio){clear(S);const st=run(s,null,S,null,null,false)}
 let n=0;for(const c of cells.values()){clear(S);for(const s of c.sites){const v0=S.n,ret=run(s,null,S,null,null,true);register(s,ret);s.fr=[v0,S.n];for(const q of K.cols){q.site=s;cols.push(q)}}
  c.far=mesh(S,mats.main);if((++n&7)===0)await pause()}
 const P=globalThis.__game?.perf||{};P['towns:far']=Math.round(performance.now()-T0);signs.flush();
 // --- detail ------------------------------------------------------------
 const tmpC=new THREE.Color();
 const unload=c=>{if(!c.det)return;for(const m of c.det){group.remove(m);if(!m.isInstancedMesh)m.geometry.dispose();else m.dispose()}c.det=null;c.state=0;for(const l of c.lights)l.h?.remove?.();c.lights=[];c.wins=[];c.ranges.clear();c.vr.clear();for(const d of c.doors)group.remove(d.obj);c.doors=[];if(c.far)c.far.visible=true};
 let job=null;
 const start=c=>{clear(D);clear(G);clear(L);job={c,i:0,wires:[],inst:[]};c.state=1};
 const work=()=>{const{c}=job;if(job.i<c.sites.length){const s=c.sites[job.i++],v0=D.n;run(s,D,null,G,L,false);const f=flags();
   K.wins.forEach((w,i)=>{w.key=s.id+':'+i;w.s=s;c.wins.push(w)});for(const l of K.lamps){l.key=s.id+':'+l.id;c.lights.push(l);l.s=s}job.wires.push(...K.wires);job.inst.push(...K.inst);K.ranges.forEach((r,i)=>{if(r)c.ranges.set(s.id+':'+i,[...r])});c.vr.set(s.id,[v0,D.n]);return true}
  // finish
  c.det=[];const m=mesh(D,mats.main);if(m){m.name='towns_detail';c.det.push(m);c.main=m}const g=mesh(G,mats.glass,false);c.glass=g;if(g){g.renderOrder=3;c.det.push(g)}const l=mesh(L,mats.glow,false);c.glow=l;if(l){l.renderOrder=2;c.det.push(l)}
  if(job.wires.length){const q=new THREE.LineSegments(new THREE.BufferGeometry().setAttribute('position',new THREE.BufferAttribute(new Float32Array(job.wires),3)),mats.wire);q.matrixAutoUpdate=false;group.add(q);c.det.push(q)}
  for(const q of models.build(job.inst)){group.add(q);c.det.push(q)}
  c.state=2;if(c.far)c.far.visible=false;const f=flags();
  c.wins.forEach(w=>{if(f.win[w.key])crack(c,w)});for(const[k,r]of c.ranges)if(f.prop[k])collapse(c,r);
  for(const l of c.lights){if(f.lamp[l.key])continue;l.h=ctx.sys.render?.addLight?.({pos:l,color:l.c,intensity:(l.street?26:15)*l.i,range:l.r});if(l.h)l.h.visible=night>.12}
  for(const s of c.sites){if(f.burnt[s.id])scorch(s,true);if(s.meta?.door&&!s.meta.doorSize.garage)hang(c,s)}
  signs.flush();job=null;return false};
 // --- glass, props, fire --------------------------------------------------
 const touch=(a,i,n)=>{a.addUpdateRange(i*a.itemSize,n*a.itemSize);a.needsUpdate=true};
 function crack(c,w){w.broken=true;const m=w.glass?c.glass:c.main;if(!m)return;const a=m.geometry.attributes.aF;for(let i=0;i<4;i++)a.array[(w.vs+i)*4+2]=1;touch(a,w.vs,4)}
 function collapse(c,[a,b,l0,l1]){const p=c.main?.geometry.attributes.position;if(!p)return;for(let i=a;i<b;i++){p.array[i*3]=p.array[a*3];p.array[i*3+1]=p.array[a*3+1]-30;p.array[i*3+2]=p.array[a*3+2]}touch(p,a,b-a);if(l1>l0&&c.glow){const q=c.glow.geometry.attributes.aF;for(let i=l0;i<l1;i++)q.array[i*4+2]=1;touch(q,l0,l1-l0)}}
 function scorch(s,on){for(const[m,r]of[[s.cell.main&&s.cell.state===2?s.cell.main:null,s.cell.vr.get(s.id)],[s.cell.far,s.fr]]){if(!m||!r)continue;const c=m.geometry.attributes.color,f=m.geometry.attributes.aF;for(let i=r[0]*4;i<r[1]*4;i+=4){for(let j=0;j<3;j++)c.array[i+j]=c.array[i+j]*(on?.24:1);f.array[i]=0}touch(c,r[0],r[1]-r[0]);touch(f,r[0],r[1]-r[0])}}
 const nearCells=(p,r)=>{const o=[];for(const c of cells.values())if(p.x>c.x0-r&&p.x<c.x1+r&&p.z>c.z0-r&&p.z<c.z1+r)o.push(c);return o};
 function breakWindow(t,r=.9){const p=t?.point||t;if(!p||!Number.isFinite(p.x))return 0;if(t?.tag==='lamp')breakLamp(p,1.5);let n=0;const f=flags();
  for(const c of nearCells(p,r))for(const w of c.wins){if(w.broken)continue;const dx=p.x-w.x,dy=p.y-w.y,dz=p.z-w.z,out=Math.abs(dx*w.nx+dz*w.nz),along=Math.abs(dx*w.nz-dz*w.nx);if(out>Math.max(.45,r*.8)||along>w.w/2+r*.35||Math.abs(dy)>w.h/2+r*.35)continue;
   crack(c,w);f.win[w.key]=1;n++;for(const q of w.s.cols||[])if(q.isGlass&&q.h&&Math.hypot(q.pos.x-w.x,q.pos.y-w.y,q.pos.z-w.z)<.6){q.h.remove();q.h=null;q.gone=true}
   if(n<7){const v={x:w.x,y:w.y,z:w.z};ctx.sys.physics?.spawnDebris?.({pos:v,count:Math.min(16,4+w.w*w.h*3|0),material:'glass',color:0xc8d8d6,size:.07,velocity:{x:w.nx*1.6,y:1.2,z:w.nz*1.6},spread:w.w*.5,life:5});if(n===1)ctx.sys.audio?.play?.('glass',{pos:v,volume:.9})}}
  if(n)ctx.bus.emit('noise',{pos:p,radius:28});return n}
 function breakLamp(p,r=1){let n=0;for(const c of nearCells(p,r))for(const l of c.lights){if(l.dead||Math.hypot(l.x-p.x,l.y-p.y,l.z-p.z)>r)continue;l.dead=true;l.h?.remove?.();l.h=null;flags().lamp[l.key]=1;n++;const g=c.ranges.get(l.key);if(g){const a=c.main.geometry.attributes.aF;for(let i=g[0];i<g[1];i++)a.array[i*4]=0;touch(a,g[0],g[1]-g[0]);if(g[3]>g[2]&&c.glow){const q=c.glow.geometry.attributes.aF;for(let i=g[2];i<g[3];i++)q.array[i*4+2]=1;touch(q,g[2],g[3]-g[2])}}ctx.sys.physics?.spawnDebris?.({pos:l,count:8,material:'glass',color:0xffe6b8,size:.06,life:3})}return n}
 function smash(q,info){const s=q.site,b=q.brk,key=s.id+':'+b.id;if(b.gone)return;b.gone=true;for(const o of s.cols)if(o.brk&&o.brk.id===b.id&&o.h){o.h.remove();o.h=null}flags().prop[key]=1;const r=s.cell.state===2&&s.cell.ranges.get(key);if(r)collapse(s.cell,r);for(const l of s.cell.lights)if(l.key===key){l.h?.remove?.();l.dead=true;flags().lamp[key]=1}
  const pos={x:q.pos.x,y:q.pos.y,z:q.pos.z};ctx.sys.physics?.spawnDebris?.({pos,count:10,material:b.frag||'wood',size:.16,velocity:info?.dir?{x:info.dir.x*4,y:2.5,z:info.dir.z*4}:{x:0,y:2,z:0},life:8});ctx.bus.emit('prop:destroyed',{type:b.kind,pos});ctx.bus.emit('noise',{pos,radius:16});
  for(const p of pumps)if(p.key===key&&p.entity&&!p.entity.removed)blow(p)}
 // --- fuel pumps are live props ---------------------------------------------
 const pumps=[];function blow(p){if(p.done)return;p.done=true;const e=p.entity,pos=new THREE.Vector3(p.pos.x,p.pos.y+.8,p.pos.z);ctx.entities.remove(e);if(ctx.sys.multiplayer?.isAuthority!==false)ctx.sys.combat?.explode?.(pos,{radius:7,damage:140,source:p.by||null})}
 // --- doors -----------------------------------------------------------------
 const leaves=new Map(),claimed=new Set(),locked=new Set(),open=new Map();
 function leaf(w,h){const k=w.toFixed(1)+h.toFixed(1);if(leaves.has(k))return leaves.get(k);const q=new Writer(64),t=0x5a3a26,uv=[0,0,1,1],l=[LID.door,90,w*10,h*10];q.quad([0,0,.025],[w,0,.025],[w,h,.025],[0,h,.025],t,l,uv);q.quad([w,0,-.025],[0,0,-.025],[0,h,-.025],[w,h,-.025],t,l,uv);q.box(0,0,-.025,w,h,.025,'trim',t,'lrt');const g=q.geometry();leaves.set(k,g);return g}
 function hang(c,s){const m=s.meta,id=s.rec?.interiorId;if(claimed.has(id)||claimed.has(s.id))return;const o=new THREE.Mesh(leaf(m.doorSize.w,m.doorSize.h),mats.main);o.castShadow=o.receiveShadow=true;const h=Math.atan2(m.doorDir.x,m.doorDir.z),cx=Math.cos(h),sx=Math.sin(h);o.position.set(m.door.x-cx*m.doorSize.w/2-sx*.12,m.door.y,m.door.z+sx*m.doorSize.w/2-cx*.12);o.rotation.y=h;group.add(o);c.doors.push({obj:o,h,s,a:0,id})}
 const lockCols=new Map();
 function setLocked(id,on){const r=byId(id);if(!r?.enterable)return false;if(on&&!locked.has(r.id)){locked.add(r.id);lockCols.set(r.id,ctx.sys.physics?.addStatic?.({type:'box',pos:{x:r.door.x-r.doorDir.x*.12,y:r.door.y+r.doorSize.h/2,z:r.door.z-r.doorDir.z*.12},half:{x:r.doorSize.w/2,y:r.doorSize.h/2,z:.05},heading:Math.atan2(r.doorDir.x,r.doorDir.z),surface:'wood',tag:'door'}))}else if(!on&&locked.delete(r.id)){lockCols.get(r.id)?.remove?.();lockCols.delete(r.id)}return true}
 // --- boards over the glass, for robbed and foreclosed places ------------------
 const boards=new Map();function setBoarded(id,on=true){const r=byId(id);if(!r)return false;const f=flags();if(on)f.board[r.id]=1;else delete f.board[r.id];boards.get(r.id)?.parent?.remove(boards.get(r.id));boards.delete(r.id);if(!on)return true;const q=new Writer(256),R=rng('b'+r.id);for(const o of r.openings){if(o.kind!=='window'||o.side!=='f')continue;const a=r.heading;q.xf(o.pos.x,o.pos.y,o.pos.z,a);for(let y=.05;y<o.height-.1;y+=.32){const t=R.range(-.04,.04),w=o.width/2+.12;q.poly([[-w,y+t,.22],[w,y-t,.22],[w,y+.25-t,.22],[-w,y+.25+t,.22]],R.pick([0xa08a6e,0x8d7a62,0xb09a78]),'plankh')}}if(!q.ni)return true;const m=new THREE.Mesh(q.geometry(),mats.main);m.castShadow=m.receiveShadow=true;group.add(m);boards.set(r.id,m);return true}
 function setBurnt(id,on=true){const r=byId(id);if(!r)return false;const f=flags(),was=!!f.burnt[r.id];if(on&&!was){f.burnt[r.id]=1;scorch(r.site,true);const c=r.site.cell;for(const w of c.wins)if(w.s===r.site&&!w.broken){crack(c,w);f.win[w.key]=1}}else if(!on&&was){delete f.burnt[r.id];const c=r.site.cell;if(c.far){c.far.geometry.dispose();group.remove(c.far);clear(S);for(const s of c.sites){const v=S.n;run(s,null,S,null,null,false);s.fr=[v,S.n]}c.far=mesh(S,mats.main)}for(const s of c.sites)if(f.burnt[s.id])scorch(s,true);unload(c)}return true}
 // --- queries -----------------------------------------------------------------
 const recById=new Map(records.map(r=>[r.id,r])),byId=id=>byLoc.get(id)||recById.get(id)||null;
 const inside=(r,x,z,m=0)=>{const s=r.site,c=Math.cos(s.heading),n=Math.sin(s.heading),dx=x-s.x,dz=z-s.z;return Math.abs(dx*c-dz*n)<s.w/2+m&&Math.abs(dx*n+dz*c)<s.d/2+m};
 const buildingAt=(x,z)=>{const l=grid.get(GK(x,z));let b=null;if(l)for(const r of l)if(inside(r,x,z)&&(!b||r.size.x*r.size.z<b.size.x*b.size.z))b=r;return b};
 const isInside=p=>{const r=buildingAt(p.x,p.z);if(!r?.interior)return null;const i=r.interior,c=Math.cos(i.heading),n=Math.sin(i.heading),dx=p.x-i.center.x,dz=p.z-i.center.z;return Math.abs(dx*c-dz*n)<i.width/2+.1&&Math.abs(dx*n+dz*c)<i.depth/2+.1&&p.y>r.floorY-.5&&p.y<r.floorY+i.height?r:null};
 const R=RADIUS[Q]||140,dist=(c,p)=>Math.hypot(Math.max(c.x0-p.x,0,p.x-c.x1),Math.max(c.z0-p.z,0,p.z-c.z1));
 const loadAround=(x,z,r=110)=>{const p={x,z};if(job)while(work());for(const c of[...cells.values()].filter(c=>c.state===0&&dist(c,p)<r).sort((a,b)=>dist(a,p)-dist(b,p))){start(c);while(work());}};
 let night=0,forced=null,litF=.6,timer=0,last=new THREE.Vector3(1e9,0,0),tick=0,scan=0;
 const nightAt=h=>Math.max(ss(18.3,19.6,h),1-ss(5,6.3,h)),litAt=h=>h<1?.32:h<4.5?.1:h<6.5?.36:h<17?.25:h<18.5?.5:h<22?.74:h<23.5?.52:.38;
 const api={group,sites,records,buildings:records,cells,towns,escapes,pumps,materials:mats,signs,kit:K,buildingAt,building:id=>byId(id),isInside,loadAround,breakWindow,breakLamp,setLocked,isLocked:id=>locked.has(byId(id)?.id),setBoarded,setBurnt,
  enterables:town=>records.filter(r=>r.enterable&&(!town||r.town===town)),get lamps(){const o=[];for(const c of cells.values())for(const l of c.lights)if(!l.dead)o.push(l);return o},
  setNight(v){forced=v},get litFraction(){return litF},get night(){return night},districtAt:(x,z)=>{const t=towns.find(t=>Math.hypot(x-t.town.x,z-t.town.z)<t.town.radius+20);return t?.def.districtOf?.(x,z)||null},
  claimDoor(id){claimed.add(id);for(const c of cells.values())c.doors=c.doors.filter(d=>{if(d.id===id||d.s.id===id){group.remove(d.obj);return false}return true})},
  setDoor(id,a){open.set(byId(id)?.id,a)},claimInterior(id){const r=byId(id);if(!r||r.site.noFurnish)return false;r.site.use=null;r.furnished=false;unload(r.site.cell);return true},
  _ready(){const ph=ctx.sys.physics;const f=flags();for(const q of cols){if(q.brk){const k=q.site.id+':'+q.brk.id;if(f.prop[k]){q.brk.gone=true;continue}q.breakSpeed=q.brk.speed;q.onBreak=i=>smash(q,i)}q.h=ph?.addStatic?.(q)||null}
   ctx.bus.on('explosion',e=>{if(!e?.pos)return;breakWindow(e.pos,(e.radius||5)*1.6);breakLamp(e.pos,e.radius||5);for(const c of nearCells(e.pos,2))for(const s of c.sites)for(const q of s.cols)if(q.brk&&!q.brk.gone&&Math.hypot(q.pos.x-e.pos.x,q.pos.y-e.pos.y,q.pos.z-e.pos.z)<(e.radius||5)*.7)smash(q)});
   ctx.bus.on('state:loaded',()=>{const f=flags();for(const q of cols){const b=q.brk;if(b){const gone=!!f.prop[q.site.id+':'+b.id];if(gone&&q.h){q.h.remove();q.h=null}else if(!gone&&!q.h)q.h=ph?.addStatic?.(q);b.gone=gone}else if(!q.h){q.gone=false;q.h=ph?.addStatic?.(q)}}for(const c of cells.values())unload(c);for(const id of[...boards.keys()])if(!f.board[id]){boards.get(id).parent?.remove(boards.get(id));boards.delete(id)}for(const id in f.board)setBoarded(id,true)});
   // glaziers and street crews put small damage right after a few days
   ctx.bus.on('day',()=>{const f=flags();for(const k of['win','prop','lamp'])for(const id in f[k]){if(f.burnt[id.split(':')[0]])continue;if(++f[k][id]>3)delete f[k][id]}});
   for(const s of sites)for(const q of s.cols||[])if(q.tag==='pump'&&q.brk){const e=ctx.entities.add({kind:'prop',pos:new THREE.Vector3(q.pos.x,s.y,q.pos.z),radius:.34,height:1.6,health:35,maxHealth:35,faction:'prop',data:{type:'pump',building:s.id}});const p={pos:e.pos,entity:e,key:s.id+':'+q.brk.id};e.onDamage=(a,i)=>{p.by=i?.source||null};pumps.push(p)}
   ctx.bus.on('death',({entity})=>{const p=pumps.find(p=>p.entity===entity);if(p){const q=cols.find(q=>q.brk&&q.site.id+':'+q.brk.id===p.key);if(q)smash(q);else blow(p)}});
   for(const id in f.board)setBoarded(id,true);const c=ctx.camera.position;loadAround(c.x,c.z,Math.min(70,R))},
  _update(dt){const cam=ctx.camera.position,h=ctx.sys.environment?.hour??ctx.state.time.hour;U.uTime.value=ctx.elapsed%3600;const nv=forced??nightAt(h);litF=forced!=null?(forced>.5?.7:.2):litAt(h);
   if(Math.abs(nv-night)>.002||tick===0){night=nv;U.uNight.value=night;for(const c of cells.values())if(c.state===2)for(const l of c.lights)if(l.h)l.h.visible=night>.12}U.uLit.value+=(litF-U.uLit.value)*(tick===0?1:Math.min(1,dt*.3));const w=ctx.sys.environment?.weather;U.uWind.value=w==='storm'||w==='duststorm'?2.6:w==='fog'?.4:1;tick++;
   if(last.distanceToSquared(cam)>6400)loadAround(cam.x,cam.z,45);last.copy(cam);
   timer-=1;if(timer<=0){timer=6;const F=FAR[Q]||1300;for(const c of cells.values()){const d=dist(c,cam);if(c.state===2&&d>R+70)unload(c);if(c.far)c.far.visible=c.state!==2&&d<F}if(!job){let b=null,bd=R;for(const c of cells.values())if(c.state===0){const d=dist(c,cam);if(d<bd){bd=d;b=c}}if(b)start(b)}}
   if(job){const t=performance.now();while(work()&&performance.now()-t<4);if(!job)timer=0}
   // doors swing for whoever walks through
   if((scan=(scan+1)%5)===0)for(const c of cells.values())if(c.state===2&&dist(c,cam)<30)for(const d of c.doors){const m=d.s.meta.door,fx=open.get(d.s.id);d.t=fx!=null?fx:locked.has(d.s.id)?0:ctx.entities.near(m.x,m.z,1.7,e=>e.kind==='ped'&&Math.abs(e.pos.y-m.y)<2).length?1:0}
   for(const c of cells.values())if(c.state===2)for(const d of c.doors){const t=d.t||0;if(Math.abs(d.a-t)>.002){d.a+=(t-d.a)*Math.min(1,dt*7);d.obj.rotation.y=d.h+d.a*1.65}}}};
 P['towns:sites']=sites.length;P['towns:cols']=cols.length;return api}
