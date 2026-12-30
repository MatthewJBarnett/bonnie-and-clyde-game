import {V,clamp,dist,headingTo,rnd,chance,pick} from './util.js';
import {LOCATIONS,LOC} from '../../data/locations.js';
import {GUNS} from './presets.js';
// Hold-ups, hostages, handing over wallets, and the things you can say to a person on the street.
export function createRobbery(S){const {ctx,bus}=S,held=new Map();let hot=0;const CASH={banker:[9,34],doctor:[8,26],man_town:[1,9],woman_town:[1,9],preacher:[0,3],hobo:[0,.4],drifter:[0,1],farmer:[0,4],worker:[1,5],waitress:[1,4],deputy:[3,10],gangster:[8,40],moonshiner:[4,20],guard:[2,9]};
 const wallet=b=>b.cash??=Math.round(rnd(...(CASH[b.preset]||[1,6]))*100)/100;
 const money=(n,why)=>{if(ctx.sys.economy?.addMoney)ctx.sys.economy.addMoney(n,why);else{ctx.state.money=Math.round((ctx.state.money+n)*100)/100;bus.emit('money',{delta:n,total:ctx.state.money,reason:why})}};
 const sym=n=>{ctx.state.sympathy=clamp((ctx.state.sympathy??50)+n,0,100)};
 const crime=(type,b,severity,src)=>{const w=S.senses.witnesses(b.pos,30);if(!w.includes(b.e))w.push(b.e);ctx.sys.law?.crime?.(type,{pos:b.pos.clone(),severity,witnesses:w,victim:b.e,source:src})};
 // Somebody points a gun and means it. Returns 'surrender' | 'flee' | 'fight' | 'cower'.
 function react(ped,src){const b=ped?.e?ped:S.byId.get(ped?.id||ped);if(!b||b.dead||b.ko)return null;if(b.held||b.beh==='surrender')return'surrender';src=src||S.nearestPlayer(b.pos);const f=b.e.faction,armed=!!GUNS[b.weapon];let fight=0,flee=.12;
  if(f==='civilian'){fight=armed?b.brave*.45:b.brave>.75?.12:0;flee=.14+.12*(1-b.brave)}else if(f==='guard')fight=.25+b.brave*.4;else if(f==='police'||f==='ranger')fight=.55+b.brave*.4;else fight=.5+b.brave*.35;
  const n=S.players().filter(p=>p&&dist(p.pos,b.pos)<14).length;fight*=n>1?.65:1;if(S.sympathy(b)>.6)flee*=.4;const r=Math.random();
  if(r<fight){S.combat.engage(b,src);return'fight'}if(r<fight+flee&&dist(src?.pos||b.pos,b.pos)>3.5){S.brain.set(b,'flee',{from:src,report:'armed_robbery'});return'flee'}if(chance(.12)&&f==='civilian'){S.brain.set(b,'cower',{from:src});return'cower'}
  S.brain.set(b,'surrender',{to:src});return'surrender'}
 // Aim steadily at someone close and they answer it.
 function holdUps(dt){for(const t of S.threats){const b=t.aimingAt;if(!b||t.e.data.vehicle){t.hold=0;continue}if(t.on!==b){t.on=b;t.hold=0}const D=dist(b.pos,t.e.pos);if(D>9||b.dead||b.ko||b.held||b.beh==='hostile'||b.beh==='surrender'||b.beh==='scripted'||b.e.faction==='gang'||b.opts.deaf)continue;t.hold+=dt;if(t.hold>.45){t.hold=-3;react(b,t.e)}}}
 function take(b,who){if(b.robbed||b.gone)return 0;b.robbed=true;const n=wallet(b);b.cash=0;S.peds.act(b,'pickup',{upper:true});S.later(.5,()=>{money(n,'Hold-up');S.say(b,'robbed',2)});b.grudge=true;if(b.persona)S.pop.remember(b,'robbed');if(b.e.faction==='civilian')sym(['hobo','farmer','worker'].includes(b.preset)?-1.2:-.6);crime('mugging',b,.6,who);ctx.sys.profile?.stat?.('holdups',1);bus.emit('npc:robbed',{id:b.id,amount:n,by:who.id});return n}
 // ---- hostages
 function takeHostage(b,who){if(held.has(who.id)||b.dead||!who)return false;S.brain.set(b,'held');b.held=who.id;held.set(who.id,b);b.e.data.hostageOf=who.id;S.say(b,'hostage',2);crime('hostage',b,1,who);bus.emit('npc:hostage',{id:b.id,by:who.id});for(const m of S.gang.list())S.say(m,'hostage',0);return true}
 function release(b,dead){if(!b?.held)return;const who=b.held;held.delete(who);b.held=false;b.e.data.hostageOf=null;if(b.e.data.vehicle)ctx.sys.vehicles?.exit?.(b.e);if(!dead){S.say(b,'released',2);b.thanks=true;S.brain.set(b,'flee',{from:ctx.entities.get(who)||b.pos,quiet:true,report:'hostage'})}bus.emit('npc:hostage_released',{id:b.id,by:who,dead:!!dead})}
 function carry(dt){for(const[id,b]of held){const p=ctx.entities.get(id);if(!p||p.removed||!p.alive||p.data.down||b.dead||b.gone){release(b,b.dead);held.delete(id);continue}
   const v=p.data.vehicle;if(v){if(b.e.data.vehicle!==v&&!b._ride){b._ride=true;let seat=-1;const s=v.data.seats||[];for(let i=1;i<s.length;i++)if(!s[i]){seat=i;break}if(seat<0||ctx.sys.vehicles?.enter?.(b.e,v,seat,{instant:true})===false)release(b)}continue}
   if(b.e.data.vehicle){ctx.sys.vehicles?.exit?.(b.e);b._ride=false}b._ride=false;
   // walked along just ahead of the gun
   const h=p.heading,x=p.pos.x+Math.sin(h)*.62+Math.cos(h)*.12,z=p.pos.z+Math.cos(h)*.62-Math.sin(h)*.12,k=1-Math.exp(-dt*12),ox=b.pos.x,oz=b.pos.z;b.pos.x+=(x-b.pos.x)*k;b.pos.z+=(z-b.pos.z)*k;b.pos.y=ctx.sys.physics.groundAt(b.pos.x,b.pos.z,p.pos.y+.6);b.heading=h;b.e.heading=h;if(dt>0){b.vx=(b.pos.x-ox)/dt;b.vz=(b.pos.z-oz)/dt;const l=Math.hypot(b.vx,b.vz);if(l>4){b.vx*=4/l;b.vz*=4/l}b.speed=Math.min(l,4)}}}

 // ---- talk
 const reply=(b,p)=>{const warm=S.sympathy(b),known=b.seen.has(p.id),vars={o:S.outlawName(p),town:ctx.sys.world.townAt?.(b.pos.x,b.pos.z)?.name||'these parts'},f=b.e.faction;if(f!=='civilian'){S.say(b,'greet',2,vars);return}
  if(b.grudge){S.say(b,'greet_cold',2,vars);return}b.talks=(b.talks||0)+1;const law=S.lawNear(b.pos,160);if(b.talks===1){S.say(b,known&&warm>.55?'greet_warm':warm<.3?'greet_cold':S.isNight()?'greet_night':'greet',2,vars);return}
  if(warm<.3){S.say(b,'greet_cold',2);return}if(b.talks===2&&(ctx.sys.law?.heat>0||chance(.5))){if(law){S.say(b,'tip_law',2,{n:law.n>1?law.n:'one or two',dir:S.nav.compass(b.pos,law.pos)})}else S.say(b,'tip_clear',2);return}
  if(b.talks===3||chance(.3)){const L=LOCATIONS.filter(l=>dist(l,b.pos)<420&&dist(l,b.pos)>30&&l.type!=='police'&&l.type!=='safehouse');if(L.length){const l=pick(L);S.say(b,'tip_place',2,{place:l.name,dir:S.nav.compass(b.pos,l),n:Math.max(20,Math.round(dist(l,b.pos)*1.09/10)*10)});return}}
  if(b.talks>6){S.say(b,'bye',2);if(b.ambient&&S.brain.isCalm(b))S.pop.next(b);return}const nw=ctx.state.news?.[ctx.state.news.length-1]?.headline;if(nw&&chance(.3)){S.speech.say(b.e,`You see the paper? "${nw}"`,2);return}S.say(b,'gossip',2,vars)};
 // Every act goes through here so a guest can ask the host to do it.
 const ACT={
  talk(b,p){if(S.brain.isCalm(b)&&b.beh!=='sit'){S.brain.set(b,'watch',{target:p,time:7})}else S.peds.lookAt(b,p,5);S.peds.act(b,'talk',{upper:true});reply(b,p)},
  rob(b,p){take(b,p)},hostage(b,p){takeHostage(b,p)},letgo(b){release(b)},
  give(b,p){if(ctx.sys.economy?.spend?ctx.sys.economy.spend(1,'Charity'):ctx.state.money>=1&&(money(-1,'Charity'),true)){b.thanks=true;b.given=true;sym(.5);S.say(b,'thanks',2);S.peds.act(b,'wave',{upper:true});bus.emit('npc:gift',{id:b.id})}},
  loot(b,p){if(b.looted)return;b.looted=true;const n=wallet(b);if(n>0)money(n,'Taken from the dead');const G=GUNS[b.e.data.dropped||b.weapon];if(G){const w=b.e.data.dropped||b.weapon,am=G.mag+Math.floor(rnd(0,G.mag));ctx.sys.combat?.give?.(p.id,w,am);ctx.sys.hud?.toast?.(`${am} rounds`,{icon:w})}if(b.e.faction==='civilian')sym(-.5)},
  hide(b,p){hide(b,p)},send(b){S.brain.set(b,'flee',{from:S.nearestPlayer(b.pos),quiet:true})},revive(b,p){S.gang.revive(b,p)}};
 function act(name,b,p){if(S.authority())ACT[name](b,p);else ctx.sys.multiplayer?.send?.('npc.act',{a:name,id:b.id})}
 // A friendly door: off the street until the search moves on.
 async function hide(b,p){if(hide.on)return;hide.on=true;try{S.say(b,'hide_offer',2);const local=p===ctx.sys.player?.entity,H=ctx.sys.hud;if(local){ctx.sys.player.setControl?.(false);await H?.fade?.(1,.8)}ctx.sys.law?.clearHeat?.();b.thanks=true;const E=ctx.sys.environment;E?.skipTo?.(((E.hour??12)+1)%24);if(local){await H?.fade?.(0,1);ctx.sys.player.setControl?.(true)}S.say(b,'hidden',2);S.hideUsed=S.now;bus.emit('npc:hid',{id:b.id,player:p.id})}catch(e){ctx.reportError('npc:hide',e);ctx.sys.player?.setControl?.(true)}finally{hide.on=false}}

 function wire(){const P=ctx.sys.player;if(!P?.addInteraction)return;let who=null,kind=null,at=-9;
  const scan=()=>{if(S.now-at<.2)return;at=S.now;who=null;const p=P.entity;if(!p)return;let bd=1e9;const mine=held.get(p.id);if(mine){who=mine;kind='letgo';return}
   for(const e of ctx.entities.near(p.pos.x,p.pos.z,2.4,'ped')){const b=S.byId.get(e.id);if(!b||e.data.vehicle||b.opts.mute)continue;const D=dist(e.pos,p.pos);let k=null,s=D;if(b.gangDown){k='revive';s-=4}else if(b.dead){if(!b.looted&&D<1.7){k='loot';s+=1}}else if(b.ko)k=null;else if(b.beh==='surrender'){k=!b.robbed?'rob':b.e.faction==='civilian'||b.e.faction==='guard'?'hostage':'send';s-=2}
     else if((ctx.sys.law?.heat||0)>0&&(b.friendly||S.sympathy(b)>.72)&&e.faction==='civilian'&&S.brain.isCalm(b)&&S.now-(S.hideUsed??-999)>240&&ctx.sys.world.townAt?.(e.pos.x,e.pos.z)&&!S.senses.witnesses(e.pos,1).length!==null&&!lawSees(p)){k='hide';s-=1}
     else if((b.preset==='hobo'||b.beggar)&&!b.given&&b.talks>0&&ctx.state.money>=1){k='give'}else if((S.brain.isCalm(b)||b.beh==='guard')&&b.beh!=='chat'&&e.faction!=='gang'&&S.threats.every(t=>t.e!==p||!t.gunOut))k='talk';
     if(k&&s<bd){bd=s;who=b;kind=k}}};
  const lawSees=p=>ctx.entities.near(p.pos.x,p.pos.z,40,'ped').some(e=>e.alive&&(e.faction==='police'||e.faction==='ranger')&&e.ai&&S.senses.sees(e.ai,p,40,1.6));
  const him=b=>b.e.data.gender==='f'?'her':'him',his=b=>b.e.data.gender==='f'?'her':'his',first=b=>(b.e.data.name||'them').split(' ')[0];
  const TEXT={talk:b=>b.e.faction==='civilian'?(b.talks?`Talk to ${first(b)}`:b.vendor==='vendor'?'Talk to the news vendor':'Talk'):'Speak to the '+({police:'deputy',ranger:'Ranger',guard:'guard'}[b.e.faction]||'man'),rob:b=>b.e.faction==='civilian'?`Take ${his(b)} money`:`Disarm ${him(b)}`,hostage:b=>`Take ${him(b)} hostage`,send:b=>`Send ${him(b)} running`,letgo:b=>`Let ${him(b)} go`,give:()=>'Give a dollar',loot:()=>'Search the body',hide:b=>`Hide with ${first(b)}`,revive:b=>`Patch up ${first(b)}`};
  for(const k of Object.keys(TEXT))P.addInteraction({id:'npc:'+k,pos:()=>{scan();return who&&kind===k?who.pos:null},radius:2.4,hold:{rob:.7,hostage:.6,loot:.8,revive:2.6,hide:.8}[k]||0,priority:k==='talk'?-1.1:k==='loot'?-.4:.6,prompt:()=>who?TEXT[k](who):null,enabled:()=>!!who&&kind===k,action:()=>{const b=who;who=null;at=S.now-.1;if(b&&!b.gone)act(k,b,P.entity)}})}
 return{react,take,takeHostage,release,wire,ACT,hostageOf:e=>held.get(e?.id)||null,held,update(dt){holdUps(dt);if(held.size)carry(dt)}}}
