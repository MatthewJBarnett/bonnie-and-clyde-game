import * as THREE from 'three';
import {TOWNS,LOCATIONS,LOC} from '../../data/locations.js';
import {V,d2} from './util.js';
import {terminalGeo,propMat,wireGeo} from './props.js';
// Telephone network: a phone in most buildings, a terminal box on the wall outside each, and one trunk line leaving each town.
const HAS=new Set(['bank','train_station','police','hotel','cafe','newspaper','theatre','gunsmith','clothing','garage','fence','armory','hospital','courthouse','store','jewelry','motel','doctor','airfield','grain','dancehall','bathhouse','racetrack','prison','mine','oilfield','docks']);
const BOXED=new Set(['bank','police','jewelry','store','armory','train_station','hotel','prison','motel','garage']);
export function createPhones(S){
 const {ctx}=S,f=()=>S.f.cut,phones=[],byLoc={};let boxes=[],near=null,nearT=0,mesh=null,hang=new Map();
 const townOf=(x,z)=>{let b=null,bd=1e9;for(const t of TOWNS){const d=Math.hypot(t.x-x,t.z-z)-t.radius;if(d<bd){bd=d;b=t}}return b};
 for(const l of LOCATIONS)if(HAS.has(l.type)){const p={id:l.id,name:l.name,pos:V(l.x,0,l.z),town:townOf(l.x,l.z).id,type:l.type,box:BOXED.has(l.type)};phones.push(p);byLoc[l.id]=p}
 const live=k=>!(f()[k]>S.day());const trunk=t=>live('trunk:'+t),working=p=>live(p.id)&&trunk(p.town);
 S.trunkUp=t=>trunk(t);S.phoneAt=id=>byLoc[id]||null;S.phoneWorks=working;
 S.nearestPhone=(pos,max=420,skip)=>{let b=null,bd=max;for(const p of phones){if(skip?.has(p.id))continue;const d=d2(p.pos,pos);if(d<bd){bd=d;b=p}}return b};
 function place(){const w=ctx.sys.world,ph=ctx.sys.physics;boxes=[];for(const p of phones){const d=w.spawnPoint(p.id);p.door=d;const n=ctx.sys.interiors?.get?.(p.id);p.at=n?.counter||d;if(!p.box)continue;const lot=w.lotOf?.(p.id)||null;let best=null;
   if(lot?.w){const b=ctx.sys.towns?.building?.(p.id),W=(b?.size?.x||lot.w*.86)/2,D=(b?.size?.z||lot.d*.86)/2,h=b?.heading??lot.heading,cx=b?.pos?.x??lot.x,cz=b?.pos?.z??lot.z,s=Math.sin(h),c=Math.cos(h);
    for(const side of[1,-1])for(const k of[.55,.1,-.4]){const lx=side*(W+.42),lz=D*k,x=cx+c*lx+s*lz,z=cz-s*lx+c*lz;const y=w.heightAt(x,z);const g=ph.groundAt?.(x,z,y+4)??y;const score=(Math.abs(g-y)>.6?5:0)+(ph.boxOverlap?.({pos:{x,y:y+1.3,z},half:{x:.3,y:.6,z:.3},heading:h})?.length?2:0)+(1-k)*.4;if(!best||score<best.score)best={x,y,z,h:h+side*Math.PI/2,score}}}
   if(!best){const o=2.6;best={x:d.x+o,y:w.heightAt(d.x+o,d.z),z:d.z,h:Math.PI/2,score:0}}
   boxes.push({kind:'box',key:p.id,name:p.name,pos:V(best.x,best.y,best.z),h:best.h,town:p.town})}
  mesh?.removeFromParent();const g=terminalGeo();mesh=new THREE.InstancedMesh(g,propMat(),boxes.length);mesh.name='law:terminals';mesh.castShadow=true;mesh.receiveShadow=true;const m=new THREE.Matrix4();boxes.forEach((b,i)=>{m.makeRotationY(b.h).setPosition(b.pos);mesh.setMatrixAt(i,m)});mesh.computeBoundingSphere();ctx.scene.add(mesh);
  for(const k in f())if(live(k))dangle(k)}
 // A pole counts as the trunk of the closest town when it stands within 420 m of its edge.
 const poleKey=p=>{const t=townOf(p.x,p.z);return Math.hypot(t.x-p.x,t.z-p.z)-t.radius<420?'trunk:'+t.id:null};
 function dangle(k){if(hang.has(k))return;let at,h;const b=boxes.find(q=>q.key===k);if(b){at=b.pos.clone();at.y+=1.15;h=b.h}else{const c=S.f.cutAt?.[k];if(!c)return;at=V(c.x,c.y+6.6,c.z);h=c.h||0}const o=new THREE.Mesh(wireGeo(b?1.1:6.2),propMat());o.position.copy(at);o.rotation.y=h;ctx.scene.add(o);hang.set(k,o)}
 function cut(target,by){if(!target||!live(target.key))return false;const F=S.f;F.cut[target.key]=S.day()+(target.kind==='box'?1:1.5);(F.cutAt||={})[target.key]={x:+target.pos.x.toFixed(1),y:+target.pos.y.toFixed(1),z:+target.pos.z.toFixed(1),h:target.h||0};if(target.pole)ctx.sys.world.cutWires?.(target.pole);
  ctx.sys.audio?.play?.('wire_cut',{pos:target.pos});ctx.sys.physics?.spawnDebris?.({pos:target.pos.clone().setY(target.pos.y+1.2),count:5,material:'metal',size:.03,velocity:1.5,life:1.5});dangle(target.key);S.stats.cuts++;ctx.sys.profile?.stat?.('phones_cut',1);
  ctx.bus.emit('law:phonecut',{key:target.key,pos:target.pos.clone(),name:target.name});S.say(null,target.kind==='box'?`The line to ${target.name} is dead.`:`${LOC[target.town].name} is cut off. No call gets out of town tonight.`);if(by)S.crime('sabotage',{pos:target.pos.clone(),by});return true}
 function find(pos,r=4){let b=null,bd=r;for(const q of boxes){if(!live(q.key))continue;const d=d2(q.pos,pos);if(d<bd){bd=d;b=q}}if(b)return b;const P=ctx.sys.world.poles;if(P)for(const q of P){if(q.cut&&S.trunkUp(townOf(q.x,q.z).id))q.cut=false;const d=Math.hypot(q.x-pos.x,q.z-pos.z);if(d<bd){const k=poleKey(q);if(!k||!live(k))continue;bd=d;b={kind:'pole',key:k,town:k.slice(6),name:'trunk line',pos:V(q.x,q.y,q.z),h:q.heading,pole:q}}}return b}
 S.cutPhone=pos=>{if(!pos)return false;if(typeof pos==='string')return cut(boxes.find(b=>b.key===pos)||(byLoc[pos]?{kind:'box',key:pos,name:byLoc[pos].name,pos:byLoc[pos].pos,town:byLoc[pos].town}:LOC[pos]?.type==='town'?{kind:'pole',key:'trunk:'+pos,town:pos,name:'trunk line',pos:V(LOC[pos].x,ctx.sys.world.heightAt(LOC[pos].x,LOC[pos].z),LOC[pos].z)}:null));
  const t=find(pos,14);if(t)return cut(t);const p=S.nearestPhone(pos,40);return p?cut({kind:'box',key:p.id,name:p.name,pos:p.pos.clone().setY(ctx.sys.world.heightAt(p.pos.x,p.pos.z)),town:p.town}):false};
 S.phonesReady=()=>{place();const q=V();ctx.sys.player?.addInteraction?.({id:'law_cut_line',pos:()=>near?q.copy(near.pos):q.set(1e6,0,1e6),radius:1.9,height:3,hold:1.8,prompt:()=>near?near.kind==='box'?`Cut the telephone line to ${near.name}`:`Cut the trunk line out of ${LOC[near.town].name}`:'',enabled:()=>!!near&&live(near.key),
   action:()=>{const e=ctx.sys.player?.entity;e?.data?.rig?.play?.('pickup',{upper:true});if(!S.authority)return S.send('law.cut',{x:near.pos.x,z:near.pos.z});cut(near,e)}})};
 const clean=()=>{for(const[k,o]of hang)if(live(k)){o.removeFromParent();o.geometry.dispose();hang.delete(k)}for(const k in f())if(live(k))delete f()[k]};
 return{phones,get boxes(){return boxes},place,find,update(dt){if((nearT-=dt)>0)return;nearT=.3;const e=ctx.sys.player?.entity;near=e?find(e.pos,3):null;if((ctx.frame&63)<20)clean()},reset(){for(const o of hang.values())o.removeFromParent();hang.clear();for(const k in f())if(live(k))dangle(k)}}}
