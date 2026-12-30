import {V,clamp,wrap,dist,headingTo,rnd,chance,pick} from './util.js';
import {GUNS,isGun,MELEE} from './presets.js';
const o=V(),t=V(),d=V(),p1=V(),p2=V();
// Fighting: squads share what they see; each member holds, flanks, covers, retreats or gives up.
export function createCombat(S){const {ctx,bus}=S,P=()=>ctx.sys.physics,squads=new Map(),jobs=[];let squadT=0;
 const law=e=>e.faction==='police'||e.faction==='ranger',crew=S.isCrew;
 // true = fight on sight, false = never, null = only with a reason
 S.enemies=(b,e)=>{if(!e||e===b.e||!e.alive||e.removed||e.kind!=='ped')return false;const f=b.e.faction,q=S.byId.get(e.id);if(q?.held||e.data?.surrendered||e.data?.ko)return false;if(b.grudges?.has(e.id))return true;if(f===e.faction||crew(b.e)&&crew(e))return false;
  const heat=ctx.sys.law?.heat||0;if(law(b.e)&&law(e))return false;
  if(crew(e)){if(law(b.e))return heat>=1&&!ctx.sys.law?.disabled||S.threats.some(t=>t.e===e&&t.gunOut)?true:null;if(f==='guard')return S.threats.some(t=>t.e===e&&t.gunOut)?true:b.beh==='hostile'?true:null;return b.beh==='hostile'?true:null}
  if(crew(b.e)){if(q?.beh==='hostile'){const g=q.c?.target;return !g||crew(g)||e.faction==='criminal'?true:null}if(!q&&e.data?.behavior==='hostile')return true;return law(e)&&heat>=1&&e.data?.drawn?true:null}
  if(law(b.e)&&q?.beh==='hostile'||q&&law(e)&&f==='criminal'&&b.beh==='hostile')return true;if(q?.beh==='hostile'&&q.c?.target===b.e)return true;return null};
 function engage(b,e,opts={}){if(!e||b.dead||b.ko||b.held)return;(b.grudges||=new Set()).add(e.id);if(b.beh==='hostile'){hear(b,e);return}if(!b.weapon&&b.e.faction==='civilian'&&b.brave<.5){S.brain.set(b,'flee',{from:e,report:'assault'});return}
  const keep=b.beh==='follow'||b.beh==='guard'?{beh:b.beh,opts:b.opts}:null;S.brain.set(b,'hostile',{...opts,target:e,engaged:true});if(keep)b.resume=keep}
 function begin(b,op){const e=typeof op.target==='string'?ctx.entities.get(op.target):op.target;if(e)(b.grudges||=new Set()).add(e.id);b.path=null;
  b.c={target:e||null,sees:false,seenFor:0,last:null,lastT:-99,state:'think',until:0,cover:null,peek:false,react:rnd(.35,.9)*(1.4-b.skill),shot:0,burst:0,reload:0,role:'hold',losT:0,fear:0,strafe:0,sT:0,nade:rnd(6,16),idle:0};if(b.weapon==null&&b.e.faction!=='civilian')S.peds.arm(b,'fists');S.peds.draw(b,true);if(e)hear(b,e);if(!op.quiet)S.later(rnd(0,.7),()=>b.beh==='hostile'&&S.say(b,'spotted',1,{o:S.outlawName(b.c?.target)}));bus.emit('npc:hostile',{id:b.id,target:e?.id||null})}
 function end(b){b.aim=false;b.crouch=false;b.face=null;b.pitch=0;if(b.c?.cover)b.c.cover=null;b.c=null}
 const hear=(b,e)=>{const c=b.c;if(!c)return;if(!c.target||!c.target.alive||!c.sees)c.target=e;if(c.target===e){c.last={x:e.pos.x,y:e.pos.y,z:e.pos.z};c.lastT=S.now}};
 S.alarmSquad=(b,src)=>{if(!src||src.kind!=='ped'||b.e.faction==='civilian')return;for(const e of ctx.entities.near(b.pos.x,b.pos.z,32,'ped')){const q=S.byId.get(e.id);if(!q||q===b||q.dead||q.puppet||e.faction!==b.e.faction||q.beh==='scripted'||q.beh==='surrender'||q.opts.deaf||q.held)continue;if(q.beh==='hostile')hear(q,src);else if(S.enemies(q,src)!==false)engage(q,src)}};
 function pickTarget(b){const c=b.c,list=[];let best=null,bs=1e9;const cand=ctx.entities.near(b.pos.x,b.pos.z,b.opts.range||70,'ped');const crewFoe=b.opts.enemies!=='gang';for(const e of cand){if(e.data?.down&&!b.opts.merciless)continue;let en=S.enemies(b,e);if(en!==true&&!(b.opts.target===undefined&&b.beh==='hostile'&&S.isCrew(e)&&!S.isCrew(b.e)))continue;const D=dist(e.pos,b.pos),s=D-(e===c.target?7:0)-(e===b.lastHurt&&S.now-(b.hurtT||-99)<6?12:0)+(D>4&&D<60?S.senses.los(b,e)?0:22:0);if(s<bs){bs=s;best=e}}
  if(!best&&b.opts.target&&!b.opts.engaged){const e=typeof b.opts.target==='string'?ctx.entities.get(b.opts.target):b.opts.target;if(e?.alive)best=e}
  if(!best&&!b.opts.engaged&&b.opts.target===undefined&&!S.isCrew(b.e)){const p=S.nearestPlayer(b.pos);if(p&&dist(p.pos,b.pos)<(b.opts.range||140))best=p}return best}
 // ---- squads: who shoots, who moves
 function organise(){squads.clear();for(const b of S.peds.list){const c=b.c;if(!c||b.dead||!c.target)continue;const k=b.e.faction+c.target.id;(squads.get(k)||squads.set(k,[]).get(k)).push(b)}
  for(const[,m]of squads){m.sort((x,y)=>dist(x.pos,x.c.target.pos)-dist(y.pos,y.c.target.pos));const seen=m.filter(b=>b.c.sees),n=m.length;if(seen.length){const l=seen[0].c.last;for(const b of m)if(!b.c.sees&&dist(b.pos,seen[0].pos)<45){b.c.last={...l};b.c.lastT=S.now}}
   let fl=0;const max=n>=3?Math.floor(n/3):0;for(const b of m)if(b.c.role==='flank')fl++;m.forEach((b,i)=>{const c=b.c;c.squad=n;c.tokens=i<(S.isCrew(b.e)?99:4+Math.floor(n/4));if(c.role!=='flank'&&fl<max&&i>0&&b.brave>.45&&isGun(b.weapon)&&b.weapon!=='rifle'&&chance(.3)){c.role='flank';c.flankSide=chance(.5)?1:-1;c.state='think';fl++;S.say(b,'flank',1)}})}}
 // ---- cover: spots that hide a crouched body but let it stand or lean to shoot. One person searches per frame.
 function search(b){const c=b.c;if(!c||b.dead)return;c.want=false;const e=c.last;if(!e)return;const hide=c.state==='retreat',G=GUNS[b.weapon]||GUNS.revolver,pref=clamp(G.want,8,28),base=headingTo(b.pos,e),n=hide?9:12;let best=null,bs=-1e9;t.set(e.x,(e.y||0)+1.35,e.z);
  for(let i=0;i<n;i++){const an=base+(hide?Math.PI:0)+(i%2?1:-1)*Math.ceil(i/2)*(hide?.35:.5)+rnd(-.12,.12),r=i===0?.1:rnd(2,hide?16:9),x=b.pos.x+Math.sin(an)*r,z=b.pos.z+Math.cos(an)*r,y=P().groundAt(x,z,b.pos.y+.6);if(Math.abs(y-b.pos.y)>1.2)continue;const D=Math.hypot(x-e.x,z-e.z);if(D<5)continue;
   p1.set(x,y+.6,z);if(P().lineOfSight(p1,t,[b.e,c.target]))continue;let s=0,side=0,kind='full';p1.y=y+1.5;if(P().lineOfSight(p1,t,[b.e,c.target])){kind='low';s=3}else{const px=(e.z-z)/D,pz=-(e.x-x)/D;for(const g of[1,-1]){p1.set(x+px*g*.95,y+1.4,z+pz*g*.95);if(P().lineOfSight(p1,t,[b.e,c.target])){kind='corner';side=g;s=2.6;break}}}
   if(kind==='full')s=hide?3:-2;s-=r*.13+Math.abs(D-pref)*.05;if(b.leash)s-=Math.max(0,Math.hypot(x-b.leash.pos.x,z-b.leash.pos.z)-14)*.4;for(const[,m]of squads)for(const q of m)if(q!==b&&q.c?.cover&&Math.hypot(q.c.cover.x-x,q.c.cover.z-z)<1.4)s-=4;
   if(r>1&&!S.nav.clear(b.pos,{x,z,y:b.pos.y}))s-=1.6;if(s>bs){bs=s;best={x,y,z,kind,side,D}}}
  if(best&&bs>.2){c.cover=best;c.state=hide?'retreat':'tocover';c.arr=false;S.peds.go(b,best,{speed:rnd(4,4.9),stop:.45,direct:S.nav.clear(b.pos,{x:best.x,z:best.z,y:b.pos.y})});c.until=S.now+5;if(chance(.3))S.say(b,'cover',1)}else{c.noCover=S.now;c.state='open'}}
 const askCover=b=>{const c=b.c;if(!c.want){c.want=true;jobs.push(b)}};
 const nerve=b=>{const c=b.c,hp=b.e.health/b.e.maxHealth;return b.brave+hp*.6+Math.min(.3,(c.squad||1)*.06)-c.fear-(b.armHurt*.2)};
 function retreat(b){const c=b.c;c.state='retreat';c.retreatUntil=S.now+rnd(7,12);S.say(b,'retreat',1);bus.emit('npc:retreat',{id:b.id});askCover(b)}
 function giveUp(b,to){S.brain.set(b,'surrender',{to})}

 function think(b,dt){const c=b.c;if(!c)return;const e0=c.target;if(!e0||!e0.alive||e0.removed||e0.data?.surrendered||e0.data?.ko||e0.data?.down&&!b.opts.merciless||(c.retarget=(c.retarget||0)-dt)<=0){c.retarget=rnd(1.2,2.2);const n=pickTarget(b);if(n!==e0){if(e0&&!e0.alive&&chance(.35))S.say(b,'kill',1);c.target=n;c.sees=false;c.seenFor=0;if(n)hear(b,n);else if(e0?.data?.down&&!c.saidDown){c.saidDown=true;S.say(b,'down',2)}}}
  const e=c.target;if(!e){c.idle+=dt;b.aim=false;b.want=b.path?b.want:0;if(c.idle>(b.e.faction==='gang'?1.2:4))stand(b);return}c.idle=0;
  const D=dist(b.pos,e.pos),v=e.data?.vehicle,G=GUNS[b.weapon],melee=!G;
  if((c.losT-=dt)<=0){c.losT=.2;const was=c.sees;c.sees=D<(b.opts.sight||95)*(ctx.sys.environment?.visibility??1)&&S.senses.los(b,e);if(c.sees){c.last={x:e.pos.x,y:e.pos.y,z:e.pos.z};c.lastT=S.now;c.lost=false;if(!was)c.seenFor*=.5}else if(was)c.lost0=S.now;if(b.opts.relentless&&!c.sees){c.last={x:e.pos.x,y:e.pos.y,z:e.pos.z};c.lastT=S.now}}
  c.seenFor=c.sees?c.seenFor+dt:Math.max(0,c.seenFor-dt*.6);c.fear=Math.max(0,c.fear-dt*.02);
  if(b.e.data.vehicle)return;
  // lose heart
  const aimed=S.threatNear(b,9);if(!b.opts.fearless&&!b.e.data.essential&&b.e.faction!=='gang'){const N=nerve(b);if(N<.42&&(D<11&&c.sees||aimed?.aimingAt===b)&&chance(dt*(aimed?.aimingAt===b?.9:.3))){giveUp(b,e);return}if(N<.6&&c.state!=='retreat'&&S.now>(c.retreatUntil||0)+14&&chance(dt*.5)){retreat(b);return}}
  if(b.e.faction==='gang'&&b.e.health/b.e.maxHealth<.28&&c.state!=='retreat'&&S.now>(c.retreatUntil||0)+18){retreat(b);return}
  if(b.e.faction==='civilian'&&b.e.health/b.e.maxHealth<.5){S.brain.set(b,'flee',{from:e,report:'assault'});return}
  if(b.leash&&dist(b.pos,b.leash.pos)>(b.opts.leash||34)){S.peds.go(b,b.leash.pos,{speed:4.8,stop:6});c.state='regroup';c.until=S.now+4;return}
  if(c.state==='regroup'&&b.path&&S.now<c.until)return;
  if(melee){if(D>1.5){if(!b.path||(c.pathT=(c.pathT||0)-dt)<=0){c.pathT=.5;S.peds.go(b,c.sees?e.pos:c.last||e.pos,{speed:4.6,stop:1.1,direct:c.sees&&D<12})}}else{b.path=null;b.want=0}return}
  if(c.reload>0){/* keep still or keep moving to cover while the hands are busy */}
  const stale=S.now-c.lastT;
  switch(c.state){
   case'think':case'open':{if(!c.sees&&stale>2.5){c.state='hunt';break}if(c.role==='flank'&&startFlank(b,e))break;if(S.now-(c.noCover||-99)>4&&!v){askCover(b);if(c.state==='think')c.state='open';break}
     if((c.sT-=dt)<=0){c.sT=rnd(1,2.4);const want=G.want,h=headingTo(e.pos,b.pos),far=D>want+7,close=D<want*.45,r=far?D-rnd(4,8):close?D+rnd(3,6):D,a=h+rnd(.12,.4)*(chance(.5)?1:-1),p={x:e.pos.x+Math.sin(a)*r,z:e.pos.z+Math.cos(a)*r,y:b.pos.y};if(S.nav.clear(b.pos,p)){S.peds.go(b,p,{speed:far?3.6:1.7,direct:true,stop:.5})}else if(far)S.peds.go(b,e.pos,{speed:3.6,stop:G.want})}b.crouch=!b.path&&D>12;break}
   case'tocover':if(!b.path||S.now>c.until){const at=dist(b.pos,c.cover)<1;b.path=null;b.want=0;if(at){c.state='cover';c.phase=S.now+rnd(.3,1);c.peek=false;c.moves=S.now+rnd(9,18)}else{c.noCover=S.now;c.state='open'}}break;
   case'cover':{const q=c.cover;b.crouch=q.kind!=='corner'&&!c.peek;if(!c.sees&&!c.peek&&stale>7){c.state='hunt';c.cover=null;break}
     if(c.reload<=0&&S.now>c.phase){c.peek=!c.peek;const wary=S.now-(b.hurtT||-99)<2.5||S.now-(c.sup||-99)<1.2;c.phase=S.now+(c.peek?rnd(1.2,2.8):rnd(.6,1.7)*(wary?1.8:1));if(q.kind==='corner'){const dx=(c.last.z-q.z)/q.D,dz=-(c.last.x-q.x)/q.D;S.peds.go(b,c.peek?{x:q.x+dx*q.side*1,z:q.z+dz*q.side*1}:q,{speed:2.4,direct:true,stop:.22})}}
     // the angle has changed: this is no longer cover
     if((c.chk=(c.chk||0)-dt)<=0){c.chk=.8;p1.set(q.x,q.y+.6,q.z);t.set(e.pos.x,e.pos.y+1.35,e.pos.z);if(c.sees&&P().lineOfSight(p1,t,[b.e,e])||D<4.5){c.cover=null;askCover(b);c.state='open';break}}
     if(S.now>c.moves&&c.role!=='flank'&&b.brave>.5){c.moves=S.now+rnd(10,20);if(D>G.want+4){c.state='advance';const h=headingTo(e.pos,b.pos),r=Math.max(G.want*.8,D*.65);S.peds.go(b,{x:e.pos.x+Math.sin(h+rnd(-.4,.4))*r,z:e.pos.z+Math.cos(h+rnd(-.4,.4))*r},{speed:4.4,stop:1});c.until=S.now+4;S.say(b,'suppress',1)}}break}
   case'advance':b.crouch=false;if(!b.path||S.now>c.until){b.path=null;c.state='open';askCover(b)}break;
   case'flank':b.crouch=false;if(!b.path||S.now>c.until||D<6){b.path=null;c.role='hold';c.state='open';askCover(b)}break;
   case'retreat':b.crouch=!b.path;if(!c.cover&&!c.want&&!b.path){const h=headingTo(e.pos,b.pos);S.peds.go(b,{x:b.pos.x+Math.sin(h)*14,z:b.pos.z+Math.cos(h)*14},{speed:4.8,stop:1})}if(S.now>c.retreatUntil){c.cover=null;c.state='think';if(!b.opts.fearless&&b.e.faction!=='gang'&&nerve(b)<.35&&!c.sees){S.brain.set(b,'flee',{from:e,quiet:true});return}}break;
   case'regroup':c.state='think';break;
   case'hunt':b.crouch=false;if(c.sees){b.path=null;c.state='think';break}if(!c.lost&&stale>5){c.lost=true;S.say(b,'lost',1);bus.emit('npc:lost',{id:b.id,target:e.id})}
     if(!b.path){if(c.hunts==null||c.huntK!==c.lastT){c.hunts=0;c.huntK=c.lastT;S.peds.go(b,c.last||e.pos,{speed:2.8,stop:1.2})}else if(c.hunts++<(b.opts.persist?99:5)){const l=c.last||b.pos,r=4+c.hunts*3;S.peds.go(b,{x:l.x+rnd(-r,r),z:l.z+rnd(-r,r)},{speed:2,stop:1});if(chance(.35))S.say(b,'search',1,{o:S.outlawName(e)})}else{S.brain.set(b,b.resume?.beh||'guard',b.resume?.opts||{});return}}break}}
 function startFlank(b,e){const c=b.c,h=headingTo(e.pos,b.pos),D=dist(e.pos,b.pos);for(const k of[1.35,1.9,1]){const a=h+c.flankSide*k,r=clamp(D*.8,8,18),p={x:e.pos.x+Math.sin(a)*r,z:e.pos.z+Math.cos(a)*r,y:b.pos.y},y=P().groundAt(p.x,p.z,b.pos.y+1);if(Math.abs(y-b.pos.y)>1.6||ctx.sys.world.waterAt?.(p.x,p.z)!=null)continue;S.peds.go(b,p,{speed:4.7,stop:1.2,avoid:e.pos});c.state='flank';c.until=S.now+11;return true}c.role='hold';return false}
 function stand(b){const r=b.resume;b.resume=null;if(b.e.faction==='civilian'){S.brain.set(b,b.ambient?'errand':'wander',{});return}if(r)S.brain.set(b,r.beh,r.opts);else S.brain.set(b,b.opts.after||'guard',b.opts.afterOpts||{})}

 // ---- every frame: aim, trigger, reload, grenades
 function tick(b,dt){const c=b.c;if(!c)return;const e=c.target;if(!e){b.aim=false;return}const G=GUNS[b.weapon],D=dist(b.pos,e.pos),v=e.data?.vehicle;c.shot-=dt;
  if(!G){b.aim=false;b.face=D<4?headingTo(b.pos,e.pos):null;if(D<1.75&&c.shot<=0&&Math.abs(e.pos.y-b.pos.y)<1.4&&!v){c.shot=rnd(.8,1.5)*(1.3-b.skill*.5);strike(b,e)}return}
  if(c.reload>0){c.reload-=dt;b.aim=false;if(c.reload<=0)b.mag=G.mag;return}
  const running=b.want>3.4&&b.path,show=(c.sees||S.now-c.lastT<2)&&!running&&!(c.state==='cover'&&!c.peek),l=c.sees?e.pos:c.last;
  if(!show||!l){b.aim=false;b.face=null;if(c.state==='cover'&&l)b.face=headingTo(b.pos,l);if(b.mag<=G.mag*.3&&c.state==='cover')startReload(b,G);return}
  b.aim=true;b.face=headingTo(b.pos,l);b.pitch=Math.atan2((l.y||0)+1.2-b.pos.y-1.42,Math.max(D,1));
  if(!c.sees&&!(b.weapon==='bar'||b.weapon==='thompson'))return;if(c.seenFor<c.react&&c.sees)return;if(!c.tokens&&D>8)return;
  if(D>G.range*1.35||c.shot>0||Math.abs(wrap(b.face-b.heading))>.25)return;
  if(b.mag<=0){startReload(b,G);return}
  // mind the hostage, and friends in the way
  if(c.burst<=0){if(blocked(b,e,D)){c.shot=.35;if(chance(.3))S.say(b,'hostage',2,{o:S.outlawName(e)});c.sT=0;return}c.burst=1+Math.floor(Math.random()*G.burst)}
  fire(b,e,G,D,l);c.burst--;b.mag--;c.shot=c.burst>0?G.rate*rnd(.95,1.2):rnd(.55,1.3)*(1.25-b.skill*.5)+G.rate*.4}
 function startReload(b,G){const c=b.c;if(c.reload>0)return;c.reload=G.reload*(1.15-b.skill*.3);b.aim=false;S.peds.act(b,'reload',{upper:true});if(chance(.4))S.say(b,'reload',1);try{ctx.sys.combat?.reload?.(b.e)}catch(x){ctx.reportError('npc:reload',x)}if(c.state!=='cover'&&c.state!=='retreat'&&S.now-(c.noCover||-99)>2)askCover(b)}
 function blocked(b,e,D){const h=headingTo(b.pos,e.pos),hs=S.robbery.hostageOf(e);if(hs&&!b.opts.merciless&&!(S.isCrew(b.e))){const k=Math.abs(wrap(headingTo(b.pos,hs.pos)-h))*D;if(k<.55&&(b.skill<.85||D>9))return true}
  for(const q of ctx.entities.near((b.pos.x+e.pos.x)/2,(b.pos.z+e.pos.z)/2,D/2,'ped')){if(q===b.e||q===e||!q.alive||S.enemies(b,q)===true||q.data?.vehicle)continue;const L=dist(q.pos,b.pos);if(L<D-.5&&Math.abs(wrap(headingTo(b.pos,q.pos)-h))*L<.42&&(!q.ai||!q.ai.crouch||L<3))return true}return false}
 const difficulty=()=>{const p=ctx.sys.profile?.difficulty;const k=typeof p==='object'?p?.enemyAccuracy:{easy:.7,normal:1,hard:1.25,outlaw:1.25,legend:1.45}[p];return Number.isFinite(k)?k:1};
 function fire(b,e,G,D,l){const c=b.c,v=e.data?.vehicle,mv=Math.hypot((v||e).vel.x,(v||e).vel.z),crewT=S.isCrew(e)&&!S.isCrew(b.e);let er=G.spread+.052*(1.12-b.skill);er*=1+1.8*Math.exp(-c.seenFor/1.5)+mv*.13+b.speed*.14+b.armHurt*.8+(S.now-(b.hurtT||-99)<1?.6:0);if(e.ai?.crouch||ctx.sys.player?.entity===e&&ctx.sys.player.crouching)er*=1.2;if(crewT)er/=difficulty();else if(!S.isCrew(e)&&!S.isCrew(b.e))er*=1.3;
  o.set(b.pos.x,b.pos.y+(b.crouch?1.02:1.44),b.pos.z);t.set(l.x-(v||e).vel.x*.12,(l.y||0)+(v?1:e.data?.low?.5:1.15),l.z-(v||e).vel.z*.12);d.copy(t).sub(o).normalize();const g=()=>(Math.random()+Math.random()-1);d.x+=g()*er;d.y+=g()*er*.75;d.z+=g()*er;d.normalize();
  const C=ctx.sys.combat;if(C?.fire){C.fire(b.e,{origin:o.clone(),dir:d.clone(),weapon:b.weapon});return}
  S.peds.act(b,'fire',{upper:true});ctx.sys.audio?.play?.('gun_'+b.weapon,{pos:b.pos});bus.emit('weapon:fired',{ped:b.e,weapon:b.weapon,pos:b.pos.clone(),loud:1});const h=P().raycast(o,d,G.range*1.4,{ignore:b.e});if(h?.entity)ctx.entities.damage(h.entity,G.dmg*.45*(h.part==='head'?1.8:1),{source:b.e,weapon:b.weapon,point:h.point,dir:d.clone(),part:h.part})}
 function strike(b,e){const C=ctx.sys.combat;if(C?.melee){C.melee(b.e,{target:e});return}S.peds.act(b,'melee',{upper:true});S.later(.22,()=>{if(b.dead||b.gone||!e.alive||dist(b.pos,e.pos)>2)return;ctx.entities.damage(e,b.weapon==='knife'?16:b.weapon==='bat'?13:7,{source:b.e,weapon:b.weapon||'fists',nonLethal:b.weapon!=='knife',dir:d.set(e.pos.x-b.pos.x,0,e.pos.z-b.pos.z).normalize().clone()})})}
 function onHurt(b,src,n,info){const c=b.c;if(!c)return;c.fear+=n/b.e.maxHealth*.55;if(src&&src!==c.target&&S.enemies(b,src)!==false){(b.grudges||=new Set()).add(src.id);if(!c.sees||chance(.4)){c.target=src;hear(b,src)}}if(src)hear(b,src);if(chance(.4))S.say(b,'hurt',1);if(c.state==='cover'&&c.peek)c.phase=Math.min(c.phase,S.now+.15);else if(c.state==='open'&&S.now-(c.noCover||-99)>1)askCover(b);if(b.armHurt>.7&&b.weapon&&b.weapon!=='revolver'&&isGun(b.weapon)&&chance(.3)){S.dropWeapon(b);S.peds.arm(b,'revolver');S.peds.draw(b,true)}}
 function onDeath(b,info){for(const e of ctx.entities.near(b.pos.x,b.pos.z,26,'ped')){const q=S.byId.get(e.id);if(!q||q===b||q.dead||q.e.faction!==b.e.faction||b.e.faction==='civilian')continue;if(q.c)q.c.fear+=.14*(1.2-q.brave);if(q.beh==='hostile'&&!b._called){b._called=true;S.say(q,'mandown',2,{victim:(b.e.data.name||'him').split(' ').pop()})}else if(info?.source?.kind==='ped'&&q.beh!=='scripted'&&q.beh!=='surrender'&&S.enemies(q,info.source)!==false&&S.senses.los(q,b.e))engage(q,info.source)}}
 // A near miss is felt too
 bus.on('weapon:fired',({ped,pos})=>{if(!ped||!S.isCrew(ped))return;const pl=ctx.sys.player?.entity===ped?ctx.sys.player.aim:null;if(!pl?.dir)return;for(const b of S.peds.list){const c=b.c;if(!c||b.dead||S.isCrew(b.e))continue;const x=b.pos.x-ped.pos.x,z=b.pos.z-ped.pos.z,L=Math.hypot(x,z);if(L>50)continue;const k=Math.hypot(pl.dir.x,pl.dir.z)||1;if(x*pl.dir.x+z*pl.dir.z>0&&Math.abs(x*pl.dir.z-z*pl.dir.x)/k<1.3){c.sup=S.now;c.fear+=.006;if(c.peek)c.phase=Math.min(c.phase,S.now+.25)}}});
 return{begin,end,think,tick,engage,hear,onHurt,onDeath,squads,pickTarget,update(dt){if((squadT-=dt)<=0){squadT=.5;organise()}let n=2;while(n--&&jobs.length){const b=jobs.shift();if(b.c&&!b.dead&&!b.gone)search(b)}}}}
