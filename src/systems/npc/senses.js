import {V,clamp,dist,wrap,headingTo,rnd,chance,pick} from './util.js';
import {isGun} from './presets.js';
const a=V(),c=V();
const OUTLAW={clyde:'Clyde Barrow',bonnie:'Bonnie Parker',buck:'Buck Barrow',blanche:'Blanche Barrow',dillinger:'John Dillinger',floyd:'Pretty Boy Floyd',nelson:'Baby Face Nelson',kelly:'Machine Gun Kelly',ma_barker:'Ma Barker',st_clair:'Stephanie St. Clair'};
// Seeing, hearing, recognising, telling.
export function createSenses(S){const {ctx,bus}=S,threats=[];let carT=0,recT=0,hornT=0,bumpT=0,lastReport=-99;const cars=S.cars=[];S.reporters=new Set();
 const eye=(b,o)=>o.set(b.pos.x,b.pos.y+(b.e.data.low?.9:1.55),b.pos.z);
 function sees(b,e,range=45,fov=1.15){const d=dist(b.pos,e.pos);if(d>range)return false;if(d>2.2&&Math.abs(wrap(headingTo(b.pos,e.pos)-b.heading))>fov)return false;eye(b,a);c.set(e.pos.x,e.pos.y+1.25,e.pos.z);return ctx.sys.physics.lineOfSight(a,c,[b.e,e,e.data?.vehicle].filter(Boolean))}
 const los=(b,e)=>{eye(b,a);c.set(e.pos.x,e.pos.y+1.25,e.pos.z);return ctx.sys.physics.lineOfSight(a,c,[b.e,e,e.data?.vehicle].filter(Boolean))};
 // ---- who is waving a gun
 const T=new Map();S.fired=new Map();
 function refreshThreats(){threats.length=0;const act=ctx.sys.player?.entity;for(const e of S.players()){if(!e||e.data.down)continue;const local=e===act,w=local?(ctx.state.equipped??e.data.weapon):e.data.weapon,aim=local?!!ctx.sys.player.aim?.active:!!e.data.net?.aim,gun=isGun(w),shot=S.now-(S.fired.get(e.id)??-99)<4;const t=T.get(e.id)||T.set(e.id,{e}).get(e.id);t.gunOut=gun&&(aim||shot);t.aiming=gun&&aim;t.local=local;t.masked=local?!!ctx.sys.player.isMasked:!!e.data.masked;t.aimingAt=null;
   if(t.aiming){const h=local?ctx.sys.player.aim.hit?.entity||ctx.sys.player.aim.target:null;if(h&&S.byId.has(h.id))t.aimingAt=S.byId.get(h.id);else{let bd=.16;for(const o of ctx.entities.near(e.pos.x,e.pos.z,14,'ped')){const b=S.byId.get(o.id);if(!b||b.dead||b.e.faction==='gang')continue;const yaw=local&&ctx.sys.player.aim.dir?Math.atan2(ctx.sys.player.aim.dir.x,ctx.sys.player.aim.dir.z):e.heading,da=Math.abs(wrap(headingTo(e.pos,o.pos)-yaw));if(da<bd&&los(b,e)){bd=da;t.aimingAt=b}}}}
   threats.push(t)}}
 S.threatNear=(b,r)=>{let q=null,bd=r;for(const t of threats){if(!t.gunOut)continue;const d=dist(t.e.pos,b.pos);if(d<bd){bd=d;q=t}}return q};S.threats=threats;
 // ---- traffic
 function refreshCars(){cars.length=0;for(const p of S.focus)for(const v of ctx.entities.near(p.x,p.z,70,'vehicle')){const s=Math.hypot(v.vel.x,v.vel.z);if(s>2.2&&!cars.includes(v))cars.push(v);if(v.data.horn&&S.now-(v._npcHorn||-9)>1.5){v._npcHorn=S.now;horn(v)}}}
 // Will a car cross the line p->q within three seconds?
 function carComing(p,q){const mx=(p.x+q.x)/2,mz=(p.z+q.z)/2,half=dist(p,q)/2+1;for(const v of cars){const s=Math.hypot(v.vel.x,v.vel.z);if(s<2.2)continue;const ux=v.vel.x/s,uz=v.vel.z/s,ox=mx-v.pos.x,oz=mz-v.pos.z,al=ox*ux+oz*uz;if(al<-2||al>s*3.2+3)continue;if(Math.abs(ox*uz-oz*ux)<half*Math.abs((q.x-p.x)*uz-(q.z-p.z)*ux)/(2*half)+1.6)return true}return false}
 function nearMiss(){for(const v of cars){const s=Math.hypot(v.vel.x,v.vel.z);if(s<4)continue;const ux=v.vel.x/s,uz=v.vel.z/s;for(const e of ctx.entities.near(v.pos.x+ux*s*.6,v.pos.z+uz*s*.6,s*.6+3,'ped')){const b=S.byId.get(e.id);if(!b||b.dead||b.ko||b.puppet||e.data.vehicle||b.beh==='dodge'||b.held||b.beh==='scripted'||b.beh==='sit')continue;const ox=e.pos.x-v.pos.x,oz=e.pos.z-v.pos.z,al=ox*ux+oz*uz;if(al<0||al>s*1.15+2)continue;if(Math.abs(ox*uz-oz*ux)<1.35&&chance(.75))S.brain.set(b,'dodge',{car:v})}}}
 function horn(v){const s=Math.sin(v.heading),k=Math.cos(v.heading);for(const e of ctx.entities.near(v.pos.x+s*8,v.pos.z+k*8,16,'ped')){const b=S.byId.get(e.id);if(!b||b.dead||b.puppet||!S.brain.isCalm(b)||e.data.vehicle)continue;const ox=e.pos.x-v.pos.x,oz=e.pos.z-v.pos.z,al=ox*s+oz*k,lat=Math.abs(ox*k-oz*s);if(al>0&&al<14&&lat<2.2&&ctx.sys.world.surfaceAt&&e.faction!=='gang'){S.brain.set(b,'dodge',{car:v});S.say(b,'horn',1)}else if(chance(.4)){S.peds.lookAt(b,v,2.5);if(chance(.3))S.say(b,'horn',1)}}}
 // ---- things that happen: {type:'shot'|'blast'|'body'|'crime'|'noise'|'gun', pos, radius, source, severity, crime}
 function stimulus(s){if(!S.authority())return;const src=s.source?.kind==='vehicle'?s.source.data?.driver:s.source,crew=src&&S.isCrew(src);const o={reported:false};let gawkers=0;
  for(const e of ctx.entities.near(s.pos.x,s.pos.z,s.radius,'ped')){const b=S.byId.get(e.id);if(!b||b.dead||b.ko||b.puppet||e===src||e===s.victim||e.data.vehicle)continue;const d=dist(e.pos,s.pos);b.alarmT=S.now;
   if(b.goal&&b.beh==='scripted'||b.beh==='scripted'||b.beh==='drive'||b.opts.deaf)continue;
   if(e.faction!=='civilian'){react(b,s,src,d);continue}if(b.beh==='surrender'||b.beh==='held'){continue}
   const fear=(s.severity??1)*(1-d/s.radius)+(s.type==='blast'?.4:0),calm=S.brain.isCalm(b)||b.beh==='guard';
   if(!calm){if(b.beh==='flee'&&d<18&&b.bt>2)S.brain.set(b,'flee',{from:src||s,report:s.crime||s.type});continue}
   if(s.type==='body'){if(d<14&&(d<4||sees(b,{pos:s.pos,data:{}},14,1.4))){if(chance(.5))S.say(b,'body',2);S.brain.set(b,d<7||chance(.6)?'flee':'gawk',{from:src||s,pos:{x:s.pos.x,z:s.pos.z},report:'murder',reported:false})}continue}
   const friend=crew&&S.sympathy(b)>.45;
   if(s.type==='noise'){if(d<12||chance(.25))S.brain.set(b,'gawk',{pos:{x:s.pos.x,z:s.pos.z},stay:true,time:3});continue}
   if(src&&b.weapon&&b.brave>.55&&d<26&&!friend&&S.enemies(b,src)!==false&&chance(.6)){S.say(b,'fight',2);S.brain.set(b,'hostile',{target:src,grudge:true});continue}
   const w={...o,from:src||{pos:{x:s.pos.x,y:s.pos.y||0,z:s.pos.z}},report:s.crime||(s.type==='blast'?'explosion':'gunfire'),at:s.at};
   if(d<9)S.brain.set(b,chance(.55-b.brave*.35)?'cower':'flee',w);else if(d<s.radius*.55||fear>.45)S.brain.set(b,'flee',w);else if(gawkers<4){gawkers++;S.brain.set(b,'gawk',{pos:{x:s.pos.x,z:s.pos.z},from:src})}else S.brain.set(b,'home')}}
 // Lawmen, guards, gunmen and the gang hear the same things and read them differently.
 function react(b,s,src,d){if(b.beh==='hostile'){if(src&&S.enemies(b,src)&&b.c&&!b.c.sees)S.combat.hear(b,src);return}if(b.e.faction==='gang'){if(src&&S.enemies(b,src)&&(s.type==='shot'||s.type==='blast')&&d<60&&b.opts.passive!==true)S.combat.engage(b,src);return}
  if(b.beh==='surrender'||b.beh==='cower'||b.beh==='held')return;if(src&&S.enemies(b,src)&&(s.type!=='noise')&&(sees(b,src,60,2.2)||d<14)){S.combat.engage(b,src);return}
  if(b.beh==='guard'||b.beh==='idle'||b.beh==='wander'||b.beh==='errand'||b.beh==='work'){if(b.e.data.essential&&!b.weapon)return;b.alertPos={x:s.pos.x,z:s.pos.z};b.inv=0;b.path=null;S.say(b,'gawk',1);if(b.beh!=='guard')S.brain.set(b,'guard',{...b.opts,ret:b.beh});b.aware=Math.max(b.aware,.5)}}
 // ---- standing watch: awareness fills while a trespasser is seen or heard, faster close up
 function watchFor(b,dt){const o=b.opts,P=ctx.sys.player;let top=null,gain=0;for(const e of S.players()){if(!e||e.data.down)continue;const D=dist(b.pos,e.pos);if(D>42)continue;const local=e===P?.entity,vis=local?P.visibility??1:.8,noise=local?P.noise??0:.4;let g=0;if(sees(b,e,8+34*vis,1.05))g=clamp(1.7*(1-D/46)*vis+(D<6?1.4:0),.12,3);else if(noise>.35&&D<noise*20)g=.45*(1-D/(noise*20));if(g>gain){gain=g;top=e}}
  const hostileTo=top&&(o.hostile||o.stealth||S.enemies(b,top)===true),inside=top&&(!o.radius||dist(top.pos,b.home)<(o.radius||8)+6);
  if(top&&gain>0&&(hostileTo||inside||o.stealth))b.aware=Math.min(1,b.aware+gain*dt*.8);else b.aware=Math.max(0,b.aware-dt*.12);b.e.data.awareness=b.aware;
  if(b.aware>.4&&!b.warned){b.warned=true;b.alertPos=top?{x:top.pos.x,z:top.pos.z}:b.alertPos;b.inv=0;if(!o.radius||hostileTo)S.say(b,'gawk',1)}if(b.aware<.15)b.warned=false;
  if(top)S.peds.lookAt(b,top,1);const t=top&&threats.find(t=>t.e===top);
  if(b.aware>=1&&top){b.e.data.detected=true;ctx.bus.emit('npc:alert',{id:b.id,target:top.id});if(hostileTo||t?.gunOut){S.combat.engage(b,top)}else if(!b.challenged||S.now-b.challenged>14){b.challenged=S.now;b.strikes=(b.strikes||0)+1;S.say(b,'challenge',2);b.face=headingTo(b.pos,top.pos);S.peds.halt(b);b.aware=.45;if(b.strikes>2&&dist(top.pos,b.home)<(o.radius||6))S.combat.engage(b,top)}}}
 // ---- faces from the papers
 const fame=()=>clamp((ctx.state.fame||0)/100+(ctx.state.bounty||0)/12000,0,1);
 S.sympathy=b=>clamp((ctx.state.sympathy??50)/100+b.sym+(b.grudge?-.6:0)+(b.thanks?.4:0),0,1);
 S.outlawName=e=>OUTLAW[e?.id]||OUTLAW[e?.data?.preset]||e?.data?.name||'Clyde Barrow';
 function recognise(){const f=fame(),heat=ctx.sys.law?.heat||0;for(const t of threats){const e=t.e;for(const o of ctx.entities.near(e.pos.x,e.pos.z,13,'ped')){const b=S.byId.get(o.id);if(!b||b.dead||b.puppet||o.faction!=='civilian'||o.data.vehicle||!S.brain.isCalm(b))continue;const D=dist(o.pos,e.pos);
     if((t.gunOut||t.masked)&&!b.seen.get(e.id+'gun')&&D<11&&sees(b,e,12,1.3)){b.seen.set(e.id+'gun',1);if(t.gunOut){S.say(b,'scared_gun',1);S.sympathy(b)>.62&&!t.aiming?S.brain.set(b,'watch',{target:e,time:3}):S.brain.set(b,'flee',{from:e,report:'armed_man'})}else{S.say(b,'mask',1);S.brain.set(b,b.nosy>.65?'phone':'watch',{target:e,time:4,crime:'suspicion',pos:{x:e.pos.x,z:e.pos.z},suspect:e.id})}continue}
     if(t.masked||b.seen.has(e.id)||D>11||e.data.vehicle&&D>7)continue;const k=(f*.75+heat*.06)*(1-D/14)*(e.data.disguised?.2:1);if(k<=0||!chance(k*.16)||!sees(b,e,11,1))continue;b.seen.set(e.id,S.now);known(b,e,heat)}}}
 function known(b,e,heat){const sy=S.sympathy(b),vars={o:S.outlawName(e)};b.e.data.recognised=true;ctx.bus.emit('npc:recognised',{id:b.id,target:e.id,sympathy:sy});const law=heat>0&&S.lawNear(b.pos,130);
  if(sy>.56){if(law){S.brain.set(b,'watch',{target:e,time:5});S.say(b,'warn',2,{...vars,dir:S.nav.compass(b.pos,law.pos),n:law.n>1?law.n:'A couple of'});ctx.sys.hud?.blip&&tipBlip(law.pos)}else{S.brain.set(b,'cheer',{target:e});S.say(b,'cheer',2,vars)}b.friendly=true}
  else if(sy>.4||b.nosy<.45){S.say(b,'recognise',1,vars);S.brain.set(b,'watch',{target:e,time:3})}
  else{S.say(b,'recognise',1,vars);if(wantsPhone(b,{}))S.brain.set(b,'phone',{crime:'recognised',pos:{x:e.pos.x,z:e.pos.z},suspect:e.id});else S.brain.set(b,'home')}}
 function tipBlip(p){const k=ctx.sys.hud.blip({id:'npc_tip',pos:V(p.x,p.y||0,p.z),type:'police',color:'#5b84c4',label:'Lawmen seen here'});S.later(18,()=>k?.remove?.())}
 S.lawNear=(p,r)=>{let n=0,x=0,z=0,bd=1e9,q=null;for(const e of ctx.entities.near(p.x,p.z,r,'ped'))if(e.alive&&(e.faction==='police'||e.faction==='ranger')){n++;const d=dist(e.pos,p);if(d<bd){bd=d;q=e}}return q?{n,pos:q.pos,e:q}:null};
 const wantsPhone=(b,o)=>S.reporters.size<2&&!b.e.data.silenced&&b.nosy>.3&&(!o.from||!S.isCrew(o.from)||S.sympathy(b)<.6)&&S.now-lastReport>12&&!ctx.sys.law?.disabled;
 function wireCut(p){const L=ctx.sys.law;if(typeof L?.phoneCut==='function')return!!L.phoneCut(p);for(const q of ctx.sys.world.poles||[])if(q.cut&&Math.hypot((q.x??q.pos?.x)-p.x,(q.z??q.pos?.z)-p.z)<160)return true;return false}
 function report(b,o){lastReport=S.now;const pos=V(o.pos.x,ctx.sys.world.heightAt(o.pos.x,o.pos.z),o.pos.z),L=ctx.sys.law,p={id:b.id,crime:o.crime||'suspicion',pos,suspect:o.suspect||null};bus.emit('npc:report',p);if(typeof L?.report==='function')L.report(p);else L?.crime?.('report',{pos,severity:o.crime==='murder'||o.crime==='gunfire'?1:.5,witnesses:[b.e]});ctx.sys.hud?.toast?.('Somebody has telephoned the law',{icon:'phone',time:3})}
 function witnesses(pos,r=35){const out=[];for(const e of ctx.entities.near(pos.x,pos.z,r,'ped')){const b=S.byId.get(e.id);if(!e.alive||S.isCrew(e)||e.data?.silenced||b&&(b.ko||b.beh==='held'))continue;if(b?sees(b,{pos,data:{}},r,2)||dist(e.pos,pos)<8:true)out.push(e)}return out}
 bus.on('weapon:fired',({ped,weapon,pos,loud})=>{if(!ped)return;S.fired.set(ped.id,S.now);const quiet=loud===false||loud===0||weapon==='knife'||weapon==='fists'||weapon==='bat'||weapon==='tear_gas';if(quiet)return;const last=ped._npcShot||-9;if(S.now-last<.5)return;ped._npcShot=S.now;stimulus({type:'shot',pos:pos||ped.pos,radius:75*(typeof loud==='number'?clamp(loud,.3,1.4):1),source:ped})});
 bus.on('explosion',({pos,radius,source})=>pos&&stimulus({type:'blast',pos,radius:Math.max(90,(radius||6)*12),source}));
 bus.on('noise',({pos,radius,source})=>pos&&stimulus({type:'noise',pos,radius:Math.min(radius||15,60),source,severity:.3}));
 bus.on('crime',c=>{if(!c?.pos||c.type==='report'||c.type==='suspicion'||c.type==='gunfire')return;const q=S.nearestPlayer(c.pos);stimulus({type:'crime',crime:c.type,pos:c.pos,radius:10+16*clamp(c.severity??1,.3,1.6),source:c.source||q,severity:.8,victim:c.victim})});
 bus.on('robbery:start',({locationId}={})=>{const p=S.nav.door(locationId);if(p)for(const b of S.peds.list)if(!b.dead&&!b.puppet&&b.e.faction==='civilian'&&ctx.sys.interiors?.get?.(locationId)?.inside?.(b.pos.x,b.pos.z))S.robbery.react(b,S.nearestPlayer(b.pos))});
 bus.on('player:shove',({ped})=>{const b=S.byId.get(ped?.id);if(b&&S.brain.isCalm(b)){S.say(b,'bump',1);S.peds.lookAt(b,S.nearestPlayer(b.pos),2)}});
 function bumps(){for(const t of threats){const e=t.e;if(e.data.vehicle)continue;for(const o of ctx.entities.near(e.pos.x,e.pos.z,.62,'ped')){const b=S.byId.get(o.id);if(!b||b.dead||b.held||b.ko||o.data.vehicle||b.beh==='sit'||b.beh==='scripted')continue;const dx=o.pos.x-e.pos.x,dz=o.pos.z-e.pos.z,l=Math.hypot(dx,dz)||.1;b.push={x:dx/l*1.1,z:dz/l*1.1};const sp=Math.hypot(e.vel.x,e.vel.z);if(S.brain.isCalm(b)&&S.now-(b.bumped||-9)>4){b.bumped=S.now;S.peds.lookAt(b,e,2);S.say(b,'bump',1);if(sp>4)S.peds.act(b,'hit',{})}}}}
 return{sees,los,stimulus,watchFor,witnesses,carComing,wantsPhone,wireCut,report,fame,threats,known,
  update(dt){if((carT-=dt)<=0){carT=.1;refreshThreats();refreshCars();if(S.authority())nearMiss()}if(!S.authority())return;if((bumpT-=dt)<=0){bumpT=.08;bumps()}if((recT-=dt)<=0){recT=.25;recognise()}
   if(ctx.input.wasPressed?.('horn')&&(hornT-=0,S.now-hornT>1)){const v=ctx.sys.player?.inVehicle;if(v){hornT=S.now;if(S.now-(v._npcHorn||-9)>1.5){v._npcHorn=S.now;horn(v)}}}}}}
