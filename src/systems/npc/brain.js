import {V,clamp,wrap,dist,rnd,chance,pick,headingTo} from './util.js';
import {isGun} from './presets.js';
import {BEHAVIORS} from './ped.js';
// What people decide to do. Each behaviour: enter(b), think(b,dt) a few times a second, leave(b).
const CALM=new Set(['idle','wander','sit','work','errand','chat','linger','gawk','watch','cheer']);
const tmp=V();
export function createBrain(S){const {ctx}=S,B={},ped=()=>S.peds;
 const go=(b,p,o)=>S.peds.go(b,p,o),loop=(b,c,o)=>S.peds.loop(b,c,o),halt=b=>S.peds.halt(b);
 function set(b,name,opts={}){if(b.dead||b.gone)return;const def=B[name];if(!def){ctx.reportError('npc:behaviour',new Error('unknown behaviour '+name));return}
  const old=b.beh;if(CALM.has(old)&&!CALM.has(name)&&name!=='scripted')b.resume={beh:old,opts:b.opts,pos:{x:b.pos.x,z:b.pos.z}};
  B[old]?.leave?.(b,name);if(name!=='hostile'){b.aim=false;b.crouch=false;if(S.peds&&b.drawn&&name!=='follow'&&name!=='guard'&&name!=='scripted')S.peds.draw(b,false)}
  b.beh=name;b.opts=opts||{};b.bt=0;b.st=0;b.face=null;b.think=Math.random()*.12;b.e.data.behavior=BEHAVIORS.has(name)?name:PUBLIC[name]||'idle';b.e.data.surrendered=name==='surrender';if(!b.goal&&name!=='surrender'){b.path=null;b.want=0}loop(b,null);def.enter?.(b,b.opts)}
 const PUBLIC={errand:'wander',chat:'idle',linger:'idle',gawk:'idle',watch:'idle',cheer:'idle',phone:'flee',home:'flee',held:'surrender',dodge:'flee',hideout:'work'};
 const resume=b=>{const r=b.resume;b.resume=null;if(r)set(b,r.beh,r.opts);else set(b,b.ambient?'errand':b.e.faction==='civilian'?'wander':'guard',{})};
 const say=(b,ev,prio,vars)=>S.say(b,ev,prio,vars);

 // ---- calm
 B.idle={enter(b,o){if(o.clip)loop(b,o.clip);if(o.heading!=null)b.face=o.heading},think(b){if(!b.opts.still&&b.lookT<=0&&chance(.12)){const p=S.nearestPlayer(b.pos);if(p&&dist(p.pos,b.pos)<7)S.peds.lookAt(b,p,rnd(1.5,3))}}};
 B.scripted={};
 B.sit={enter(b,o){const s=o.seat;if(s&&dist(s,b.pos)>.9){go(b,s,{stop:.45});b.st=0}else b.st=1},think(b){const s=b.opts.seat;if(b.st===0){if(!b.path){if(s&&dist(s,b.pos)>1.6){resume2(b);return}b.st=1}else return}
   if(b.st===1){b.st=2;b.sepOff=true;if(s){b.pos.x=s.x;b.pos.z=s.z;if(Number.isFinite(s.y))b.pos.y=s.y;if(s.heading!=null)b.heading=b.face=s.heading}halt(b);loop(b,b.opts.clip||'sit');b.sitFor=b.opts.time||rnd(40,140)}
   if(b.ambient&&b.bt>b.sitFor)resume2(b);small(b)}};
 const resume2=b=>b.ambient?S.pop.next(b):set(b,'idle',{});
 // Work at a spot: a repeated action, a pause, sometimes a trip to another station.
 const JOBS={farmer:['crank','pickup'],worker:['carry','crank','pickup'],banker:['write'],waitress:['carry','write'],doctor:['write'],preacher:['talk'],moonshiner:['crank','carry','drink'],man_town:['write','talk'],woman_town:['write','talk']};
 B.work={enter(b,o){b.home={x:o.pos?.x??b.pos.x,z:o.pos?.z??b.pos.z,h:o.heading??b.heading};b.st=0;b.face=b.home.h;b.phase=rnd(4,12)},think(b,dt){const o=b.opts;if(b.st===1){if(!b.path){b.st=0;b.face=b.arriveH??rnd(-3,3);b.phase=rnd(5,14)}return}
   if(!b.clip&&b.phase>0)loop(b,o.clip||pick(JOBS[b.preset]||['write']));if((b.phase-=dt)<=0){const r=o.radius??(o.clip?0:3.5),list=o.stations;loop(b,null);if(list?.length||r>0){const p=list?.length?pick(list):{x:b.home.x+rnd(-r,r),z:b.home.z+rnd(-r,r)};if(list?.length||S.nav.clear(b.pos,{...p,y:b.pos.y})){b.arriveH=p.heading;go(b,p,{direct:!list?.length});b.st=1;if(b.preset==='worker'||b.preset==='farmer')if(chance(.4))loop(b,'carry')}else b.phase=2}else{b.phase=rnd(6,16);b.face=b.home.h}}small(b)}};
 B.wander={enter(b,o){b.home=b.home||{x:b.pos.x,z:b.pos.z};if(o.pos)b.home={x:o.pos.x,z:o.pos.z};b.pause=rnd(.2,2)},think(b,dt){if(b.path)return small(b);if((b.pause-=dt)>0)return small(b);const o=b.opts,T=ctx.sys.world.townAt?.(b.pos.x,b.pos.z),t=T&&S.nav.town(T.id);b.pause=rnd(1.5,9);loop(b,null);
   if(t&&!(o.radius<25)){const n=t.nodes.filter(n=>{const d=dist(n,b.home);return d<(o.radius||90)&&dist(n,b.pos)>12});if(n.length){go(b,pick(n),{});return}}
   const r=o.radius||12;for(let i=0;i<5;i++){const p={x:b.home.x+rnd(-r,r),z:b.home.z+rnd(-r,r),y:b.pos.y};if(ctx.sys.world.waterAt?.(p.x,p.z)==null&&S.nav.clear(b.pos,p)){go(b,p,{direct:true});return}}}};
 // Small life while calm: glances, a smoke, a word.
 function small(b){if(b.lod>1||(b.talkT-=.3)>0)return;b.talkT=rnd(9,30);const p=S.nearestPlayer(b.pos),env=ctx.sys.environment;if(p&&dist(p.pos,b.pos)<9){S.peds.lookAt(b,p,2);if(b.role==='vendor'||b.vendor){say(b,b.vendor,0);return}if(chance(.35)){const w=env?.weather;say(b,w==='duststorm'?'dust':w==='rain'&&chance(.5)?'rain':S.isNight()?'greet_night':'greet',0)}}else if(b.vendor)say(b,b.vendor,0)}

 // ---- ambient errands (population hands these out)
 B.errand={enter(b,o){if(o.to){go(b,o.to,{speed:o.speed||b.walk});if(o.carry)loop(b,'carry')}else S.pop.next(b)},think(b){small(b);const o=b.opts;if(b.path)return;if(!b.arrived)return;b.arrived=false;if(o.linger){set(b,'linger',{time:o.linger,clip:o.clip,face:o.face,then:o})}else if(o.enter)S.pop.enterDoor(b,o);else S.pop.next(b)}};
 B.linger={enter(b,o){b.face=o.face??b.heading;if(o.clip)loop(b,o.clip)},think(b){small(b);if(b.bt>(b.opts.time||8)){const o=b.opts.then;if(o?.enter)S.pop.enterDoor(b,o);else S.pop.next(b)}}};
 // Two or three people talking. The first one owns the conversation.
 B.chat={enter(b,o){b.face=headingTo(b.pos,o.center);b.turnT=rnd(1,4)},think(b,dt){const g=b.opts.group;if(!g||g.over||g.members.some(m=>m.gone||m.beh!=='chat')){if(g)g.over=true;S.pop.next(b);return}if(g.members[0]!==b)return;if((b.turnT-=dt)>0)return;const n=g.members.length;g.turn=(g.turn??-1)+1;const sp=g.members[g.turn%n];for(const m of g.members)if(m!==sp){loop(m,null);S.peds.lookAt(m,sp,4)}else S.peds.act(m,'talk',{upper:true});
   if(!g.lines&&chance(.5)){g.lines=S.barks.chat();g.li=0}let d=0;if(g.lines&&g.li<g.lines.length){d=S.speech.say(sp.e,g.lines[g.li++],0);if(!d)g.lines=null}else if(g.lines)g.lines=null;b.turnT=(d||rnd(2,4))+.5;if(b.bt>g.time&&!g.lines)g.over=true}};
 B.gawk={enter(b,o){halt(b);b.face=headingTo(b.pos,o.pos);if(chance(.35))say(b,'gawk',1)},think(b){if(b.bt>1.2&&!b.st){b.st=1;if(b.nosy>.6&&dist(b.pos,b.opts.pos)>25&&!b.opts.stay)go(b,b.opts.pos,{stop:rnd(10,18)})}if(b.bt>(b.opts.time||rnd(5,9)))resume(b)}};
 B.watch={enter(b,o){halt(b);b.face=headingTo(b.pos,o.target.pos)},think(b){const t=b.opts.target;b.face=headingTo(b.pos,t.pos);S.peds.lookAt(b,t,1);if(b.bt>(b.opts.time||4)||t.removed)resume(b)}};
 B.cheer={enter(b,o){halt(b);b.face=headingTo(b.pos,o.target.pos);loop(b,'wave',{upper:true})},think(b){const t=b.opts.target;b.face=headingTo(b.pos,t.pos);if(b.bt>3.2)resume(b)}};

 // ---- trouble
 function away(b,from,min=45){const T=ctx.sys.world.townAt?.(b.pos.x,b.pos.z),t=T&&S.nav.town(T.id);let best=null,bs=-1e9;const fx=b.pos.x-from.x,fz=b.pos.z-from.z,fl=Math.hypot(fx,fz)||1;
  if(t){for(let i=0;i<14;i++){const n=pick(t.nodes),d=dist(n,from),m=dist(n,b.pos);if(m<12||m>150)continue;const c=((n.x-b.pos.x)*fx+(n.z-b.pos.z)*fz)/(m*fl),s=c*40+Math.min(d,90)*.6-m*.2;if(s>bs){bs=s;best=n}}if(best&&bs>5)return best}
  const h=Math.atan2(fx,fz);bs=-1e9;for(const o of[0,.5,-.5,1,-1,1.5,-1.5]){const r=min*rnd(.6,1),p={x:b.pos.x+Math.sin(h+o)*r,z:b.pos.z+Math.cos(h+o)*r,y:b.pos.y};if(ctx.sys.world.waterAt?.(p.x,p.z)!=null)continue;const s=-Math.abs(o)*10+(S.nav.clear(b.pos,{x:b.pos.x+Math.sin(h+o)*8,z:b.pos.z+Math.cos(h+o)*8,y:b.pos.y})?25:0)+Math.random()*4;if(s>bs){bs=s;best=p}}return best||{x:b.pos.x+fx/fl*25,z:b.pos.z+fz/fl*25}}
 const fromOf=o=>{const f=o.from;if(!f)return null;return f.pos||f};
 B.flee={enter(b,o){const f=fromOf(o)||b.pos;b.fleeFrom={x:f.x,z:f.z};b.crouch=false;go(b,away(b,f),{speed:rnd(4.2,5.2),avoid:f});b.e.rig?.face?.('fear');if(chance(o.quiet?0:.4))say(b,'flee',1)},
  think(b){const o=b.opts,f=fromOf(o)||b.fleeFrom,d=dist(f,b.pos);if(b.path){if(b.bt>4&&d>30&&!b.told&&b.nosy>.45&&o.report&&!o.reported){o.reported=true;if(S.senses.wantsPhone(b,o)){set(b,'phone',{crime:o.report,pos:{x:b.fleeFrom.x,z:b.fleeFrom.z},suspect:o.from?.id});return}}return}
   if(d<38&&b.bt<40){go(b,away(b,f),{speed:4.6,avoid:f});return}if(b.bt>(o.time||14)||d>60){b.want=0;if(b.ambient&&!S.visible(b.pos)&&d>55){S.pop.retire(b);return}if(chance(.4))say(b,'calm',0);if(b.ambient)set(b,'errand',{});else resume(b)}}};
 B.cower={enter(b,o){halt(b);loop(b,'cower');b.e.rig?.face?.('fear');if(chance(.6))say(b,'cower',1);b.cowerFor=o.time||rnd(8,16)},think(b){if(S.now-(b.alarmT||0)<5)b.cowerFor=Math.max(b.cowerFor,b.bt+4);const p=S.threatNear(b,9);if(p&&p.aimingAt===b)b.cowerFor=b.bt+3;if(b.bt>b.cowerFor){loop(b,null);const f=b.opts.from;if(f&&dist(fromOf(b.opts),b.pos)<30)set(b,'flee',{from:f,quiet:true,report:b.opts.report});else resume(b)}}};
 B.home={enter(b){const t=S.pop.nearestDoor(b.pos,60);if(t)go(b,t,{speed:3.4});b.st=t?0:1},think(b){if(b.st===1||!b.path){if(b.ambient&&(b.arrived||!S.visible(b.pos)))S.pop.retire(b);else resume(b)}}};
 // Run to a telephone and report. Anyone can be stopped on the way.
 B.phone={enter(b,o){const l=S.nav.phone(b.pos,300,o.at);const p=l&&S.nav.door(l.id);if(!p){b.st=9;return}b.phone=l;b.st=0;go(b,p,{speed:4.4});S.reporters.add(b);say(b,'phone',2);if(ctx.sys.hud?.blip)b.blip=ctx.sys.hud.blip({id:'npc_witness_'+b.id,entity:b.e,type:'witness',color:'#e8b23a',label:'Witness'})},
  leave(b){S.reporters.delete(b);b.blip?.remove?.();b.blip=null},
  think(b){if(b.st===9||b.e.data.silenced){resume(b);return}if(b.st===0){if(b.path)return;if(b.failed){b.failed=false;resume(b);return}b.st=1;b.callT=0;loop(b,'talk');b.face=headingTo(b.pos,b.phone);say(b,'phone_talk',1);b.callAt=S.now+rnd(4.5,7)}
   if(b.st===1&&S.now>b.callAt){b.told=true;loop(b,null);if(S.senses.wireCut(b.pos)){say(b,'phone_dead',2);ctx.bus.emit('npc:report_failed',{id:b.id})}else S.senses.report(b,b.opts);set(b,'home')}}};
 B.dodge={enter(b,o){const c=o.car,s=Math.sin(c.heading),k=Math.cos(c.heading),side=(b.pos.x-c.pos.x)*k-(b.pos.z-c.pos.z)*s>=0?1:-1;b.path=[{x:b.pos.x+k*side*3.2,z:b.pos.z-s*side*3.2}];b.pi=0;b.want=5.6;b.stopAt=.4;b.arrived=false;if(chance(.7))say(b,'nearmiss',1)},think(b){if(!b.path||b.bt>1.1){halt(b);resume(b)}}};
 B.hideout={enter(b,o){b.face=o.heading},think(){}};
 B.surrender={enter(b,o){halt(b);b.aim=false;S.peds.draw(b,false);if(b.weapon){S.dropWeapon(b)}loop(b,'hands_up');b.face=o.to?headingTo(b.pos,o.to.pos||o.to):b.heading;b.e.rig?.face?.('fear');if(!o.quiet)say(b,o.wounded||b.e.faction!=='civilian'?'surrender':'plead',2);ctx.bus.emit('npc:surrender',{id:b.id,to:o.to?.id||null})},
  think(b){const p=S.threatNear(b,14);if(p){b.face=headingTo(b.pos,p.e.pos);S.peds.lookAt(b,p.e,1);if(p.gunOut)b.calmT=0}b.calmT=(b.calmT||0)+.3;if(b.e.data.essential&&!b.opts.release)return;const wait=b.opts.time||(p?14:6);if(b.calmT>wait&&!b.opts.stay){b.robT=0;const f=p?.e||b.opts.to;if(f)set(b,'flee',{from:f,report:'armed_robbery',quiet:true});else resume(b)}}};
 B.held={enter(b){halt(b);loop(b,'hands_up');b.e.rig?.face?.('fear')},leave(b){b.held=false},think(b){if(chance(.03))say(b,'hostage',1)}};
 B.follow={enter(b,o){b.slot=o.slot??0;loop(b,null)},think(b,dt){const t=typeof b.opts.target==='string'?ctx.entities.get(b.opts.target):b.opts.target||S.nearestPlayer(b.pos);if(!t||t.removed)return;S.gang.followStep(b,t,dt)}};
 B.guard={enter(b,o){b.home=b.home||{x:b.pos.x,z:b.pos.z,h:b.heading};if(o.pos)b.home={x:o.pos.x,z:o.pos.z,h:o.heading??b.heading};b.pt=0;b.pauseT=rnd(1,5);if(b.weapon&&isGun(b.weapon)&&(o.drawn??(b.weapon!=='revolver'&&b.weapon!=='colt45')))S.peds.draw(b,true)},think(b,dt){const o=b.opts,h=b.home;S.senses.watchFor(b,dt);if(b.beh!=='guard')return;if(b.alertPos){if(!b.path&&!b.inv){b.inv=S.now+9;go(b,b.alertPos,{speed:b.walk*1.4,stop:1.5})}else if(!b.path){b.face=b.heading+Math.sin(S.now*1.3)*.5;if(S.now>b.inv){b.alertPos=null;b.inv=0;b.face=null}}return}
   if(b.path)return;if((b.pauseT-=dt)>0){if(chance(.05))b.face=(h.h||0)+rnd(-.9,.9);return}const pts=o.patrol||o.path;if(pts?.length){go(b,pts[b.pt++%pts.length],{speed:1.15});b.face=null;b.pauseT=rnd(2,6)}else if(dist(b.pos,h)>1.2){go(b,h,{});b.face=null;b.pauseT=2}else{b.face=h.h;b.pauseT=rnd(4,10);if(o.radius>2&&chance(.5)){const p={x:h.x+rnd(-o.radius,o.radius),z:h.z+rnd(-o.radius,o.radius),y:b.pos.y};if(S.nav.clear(b.pos,p)){go(b,p,{direct:true,speed:1.1});b.face=null}}}}};
 B.drive={enter(b,o){b.st=0;b.driveV=typeof o.vehicle==='string'?ctx.entities.get(o.vehicle):o.vehicle||b.e.data.vehicle||ctx.sys.vehicles?.nearestEnterable?.(b.pos,30);if(!b.driveV)b.st=9},
  leave(b){if(b.driveV&&b.e.data.vehicle===b.driveV)ctx.sys.vehicles?.aiStop?.(b.driveV)},
  think(b){const v=b.driveV,Vs=ctx.sys.vehicles,o=b.opts;if(b.st===9||!Vs||!v||v.removed||!v.alive){if(b.e.data.vehicle)Vs?.exit?.(b.e);set(b,b.e.faction==='civilian'?'flee':'idle',{from:b.pos});return}if(b.e.data.vehicle!==v){if(b.st===2){set(b,'idle');return}if(!b.path||dist(b.pos,v.pos)<2.4){if(dist(b.pos,v.pos)<4){if(Vs.enter(b.e,v,o.seat||0)===false&&b.bt>12)b.st=9}else go(b,v.pos,{run:true,stop:2.2})}return}if(b.st!==2){b.st=2;halt(b);if(!o.seat&&(o.path||o.target||o.pos))Vs.aiDrive?.(v,{path:o.path,target:o.target||o.pos,speed:o.speed||15,aggressive:!!o.aggressive,avoid:o.avoid!==false})}}};
 B.hostile={enter(b,o){S.combat.begin(b,o)},leave(b){S.combat.end(b)},think(b,dt){S.combat.think(b,dt)}};

 function goTo(b,pos,o={}){return new Promise(res=>{b.goal?.done?.(false);if(b.dead||b.gone){res(false);return}if(b.e.data.vehicle)ctx.sys.vehicles?.exit?.(b.e);loop(b,null);b.goal={x:pos.x,z:pos.z,t:0,limit:o.timeout||Math.max(25,dist(b.pos,pos)/(o.run?3:1)*2.2),run:o.run,heading:o.heading,stop:o.stop??.6,done:v=>{b.goal=null;res(v)}};go(b,b.goal,{run:!!o.run,speed:o.speed,stop:b.goal.stop})})}
 function goalStep(b,dt){const g=b.goal;g.t+=dt;if(!b.path){const near=dist(b.pos,g)<g.stop+1.3;if(near||b.failed){b.failed=false;if(g.heading!=null)b.face=g.heading;g.done(near)}else if(g.t<g.limit)go(b,g,{run:g.run,stop:g.stop});else g.done(false)}else if(g.t>g.limit){if(!S.visible(b.pos)&&!S.visible(g)){const p=S.nav.safePoint({x:g.x,z:g.z});b.pos.copy(p);b.path=null;g.done(true)}else{halt(b);g.done(false)}}}

 function onHurt(b,src,n,info){if(b.goal&&b.beh==='scripted')return;const hostile=src&&S.enemies(b,src);S.alarmSquad(b,src);
  if(b.beh==='hostile'){S.combat.onHurt(b,src,n,info);return}if(b.beh==='held'){return}if(!src||src===b.e){if(b.e.faction==='civilian')set(b,'flee',{from:info.point||b.pos});return}
  const f=b.e.faction;if(f==='gang'){if(src.tags?.has('player')||S.gang.isMember(src.id)){S.gang.friendlyFire(b,n);return}S.combat.engage(b,src);return}
  if(f==='civilian'){if(info.weapon==='fists'&&b.brave>.45||b.weapon&&b.brave>.3){set(b,'hostile',{target:src,grudge:true});say(b,'fight',2)}else set(b,b.brave<.15?'cower':'flee',{from:src,report:'assault'})}
  else if(hostile!==false)S.combat.engage(b,src)}
 function onDeath(b,info){S.senses.stimulus({type:'body',pos:b.pos,radius:22,source:info?.source,victim:b.e});S.pop.onDeath(b);S.gang.onDeath(b,info);S.combat.onDeath(b,info)}
 return{B,set,resume,goTo,onHurt,onDeath,isCalm:b=>CALM.has(b.beh),
  tick(b,dt){b.bt+=dt;if(b.ko){if((b.ko-=dt)<=0){b.ko=0;b.e.data.ko=false;b.e.data.low=false;b.rig.stop?.('die_back');set(b,b.e.faction==='civilian'?'flee':b.weapon?'guard':'flee',{from:b.pos,report:'assault'})}return}
   if(b.dead)return;if(b.goal){goalStep(b,dt);if(b.beh!=='hostile')return}if(b.e.data.vehicle&&b.beh!=='drive'&&b.beh!=='hostile'&&b.beh!=='follow')return;
   b.think-=dt;if(b.think<=0){const q=b.beh==='hostile'?.14:b.lod?.6:.3;const d=q-b.think;b.think=q*(.85+Math.random()*.3);B[b.beh]?.think?.(b,d)}if(b.beh==='hostile')S.combat.tick(b,dt)}}}
