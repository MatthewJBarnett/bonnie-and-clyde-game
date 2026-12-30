// Co-op for up to six players in one shared world, each playing one of the ten characters. See docs/systems/multiplayer.md.
import {createLink,relayUrl} from './link.js';
import {createPanel} from './ui.js';
import {createLabels} from './labels.js';
import {createStandin} from './standin.js';
import {createAvatars} from './avatars.js';
import {createMirror} from './mirror.js';
import {EDGE,num,round} from './util.js';
import {BY_ID,ROSTER,MAX_PLAYERS} from '../cast/roster.js';

const PROTOCOL=2, SEND_EVERY=1000/15, WORLD_EVERY=1000, PING_EVERY=3000, REVIVE_SECONDS=3, REVIVE_RANGE=1.9;

export default{id:'multiplayer',order:63,loading:'Looking for the gang',runWhenPaused:true,
 init(ctx){
  const {bus,state}=ctx,listeners=new Map(),mod=(id,k)=>BY_ID[id]?.mods[k]??1;
  // status: off | connecting | choosing (in the room, picking a character) | playing | reconnecting
  let link=null,status='off',me=null,hostId=null,code=null,character=null,roster=[],entered=false,latency=null,standin=null,applying=false,authority=true;
  let lastSend=0,lastWorld=0,lastPing=0,welcomed=new Set(),reviving=null;
  // Shared purse. The host's total is the truth; a guest shows it plus its own changes the host has not confirmed yet.
  let spendSeq=0,unconfirmed=[];const confirmed=new Map();

  const player=()=>ctx.sys.player?.entity?ctx.sys.player:standin, amHost=()=>me!==null&&me===hostId;
  const entityOf=id=>id===me?player()?.entity:avatars.all.get(id)?.entity;
  const isHuman=s=>{if(!s)return false;const e=typeof s==='string'?ctx.entities.get(s):s;return!!e&&(e===player()?.entity||e.tags.has('remote'))};
  const mirror=createMirror(ctx,{link:()=>link,isPlayer:e=>e.tags.has('player')||e.tags.has('partner')||e===player()?.partner,entityOf});
  const avatars=createAvatars(ctx,{sendTo:(id,m)=>link?.to(id,m),isHuman});
  const say=text=>ctx.sys.hud?.toast?.(text);
  const nameOf=p=>p.name||BY_ID[p.character]?.name.split(' ')[0]||`Player ${p.id+1}`;
  const setStatus=s=>{if(s!==status){const was=status;status=s;if(s==='playing'&&was!=='playing')bus.emit('mp:connected',{role:amHost()?'host':'guest',character});else if(s==='reconnecting'&&was==='playing')bus.emit('mp:interrupted',{})}panel.refresh()};

  // Who decides what happens in the world. Everyone does in solo play; in co-op only the host.
  const settleAuthority=()=>{const now=!entered||amHost();mirror.hostId=hostId;if(now===authority)return;authority=now;bus.emit('mp:authority',{authority});now?mirror.clear():mirror.begin()};

  const become=id=>{character=id;applying=true;try{const p=ctx.sys.player;if(p?.entity){if(p.active!==id)p.switchTo(id,{instant:true,force:true})}else if(standin)standin.switchTo(id);else standin=createStandin(ctx,id)}finally{applying=false}};
  const enter=at=>{entered=true;ctx.sys.player?.exitVehicle?.();avatars.sync([]);become(character);
   if(at){const a=me*Math.PI/3;player().teleport?.(at.x+Math.sin(a)*1.8,at.z+Math.cos(a)*1.8,at.h)}
   settleAuthority();avatars.sync(others());lastSend=lastWorld=0;setStatus('playing');panel.close()};
  const others=()=>roster.filter(p=>p.id!==me&&p.character);

  const finish=reason=>{if(status==='off')return;link=null;entered=false;me=hostId=null;settleAuthority();mirror.clear();avatars.clear();standin?.dispose();standin=null;
   code=character=latency=reviving=null;roster=[];welcomed.clear();confirmed.clear();spendSeq=0;unconfirmed=[];status='off';labels.clear();panel.refresh(reason);
   if(reason)say(reason);bus.emit('mp:disconnected',{reason:reason||null})};

  const snapshotWorld=()=>{const env=ctx.sys.environment,heat=ctx.sys.law?.heat;return{hour:round(env?.hour??state.time.hour),day:env?.day??state.time.day,weather:env?.weather??state.weather,money:state.money,seen:[...confirmed],...(Number.isFinite(heat)?{heat:round(heat)}:{})}};
  const setMoney=total=>{const delta=total-state.money;if(!delta)return;applying=true;try{state.money=total;bus.emit('money',{delta,total,reason:'partner'})}finally{applying=false}};
  const applyWorld=w=>{const env=ctx.sys.environment,law=ctx.sys.law,hour=num(w.hour,0,24,state.time.hour),day=Math.floor(num(w.day,0,1e5,state.time.day));
   if(state.time.day!==day)state.time.day=day;
   const now=env?.hour??state.time.hour,gap=Math.abs(now-hour);if(Math.min(gap,24-gap)>.05){if(env?.setTime)env.setTime(hour);else state.time.hour=hour}
   if(typeof w.weather==='string'&&w.weather.length<24&&w.weather!==(env?.weather??state.weather)){if(env?.setWeather)env.setWeather(w.weather);else state.weather=w.weather}
   if(Number.isFinite(w.heat)&&law?.setHeat&&Math.abs(law.heat-w.heat)>.02)law.setHeat(num(w.heat,0,5));
   const seen=num(Array.isArray(w.seen)?w.seen.find(s=>s?.[0]===me)?.[1]:0,0,Infinity);unconfirmed=unconfirmed.filter(u=>u.seq>seen);
   setMoney(num(w.money,-1e9,1e9,state.money)+unconfirmed.reduce((s,u)=>s+u.delta,0))};
  const resendMoney=()=>{if(!amHost())for(const u of unconfirmed)link?.to(hostId,{k:'money',...u})};

  // from = the sending player's id, written by the server. Everything else in a message is untrusted.
  const receive={
   welcome(m,from){if(from!==hostId||entered||!character)return;if(m.world)applyWorld(m.world);enter({x:num(m.x,-EDGE,EDGE),z:num(m.z,-EDGE,EDGE),h:num(m.h,-10,10)})},
   world(m,from){if(from===hostId&&entered&&!amHost())applyWorld(m)},
   money(m,from){if(!amHost())return;const seq=num(m.seq,0,Infinity);if(seq<=(confirmed.get(from)||0))return;confirmed.set(from,seq);setMoney(state.money+num(m.delta,-1e6,1e6));lastWorld=0},
   hurt(m,from){const e=player()?.entity;if(e&&entered)ctx.entities.damage(e,num(m.amount,0,1e4),{weapon:m.weapon,part:m.part,nonLethal:!!m.nonLethal,source:null})},
   harm(m,from){if(amHost())mirror.harm(from,m)},
   'who?'(m,from){if(amHost())mirror.answer(from,m.l)},
   who(m,from){if(from===hostId&&!authority)mirror.meet(m,performance.now())},
   shot(m,from){const e=entityOf(from);if(e&&typeof m.weapon==='string')bus.emit('weapon:fired',{ped:e,weapon:m.weapon.slice(0,24),pos:e.pos,loud:m.loud!==false,remote:true})},
   revive(m,from){const p=player();if(!p||!entered)return;ctx.sys.player?.revive?ctx.sys.player.revive(character):standin?.revive();const by=roster.find(r=>r.id===from);if(by)say(`${nameOf(by)} got you back on your feet.`)},
   ping(m,from){link.to(from,{k:'pong',at:m.at})},
   pong(m){latency=Math.round(num(performance.now()-m.at,0,99999));panel.refreshChip()},
   custom(m,from){if(typeof m.type==='string')for(const f of [...(listeners.get(m.type)||[])])try{f(m.data,roster.find(p=>p.id===from)?.character??null)}catch(e){ctx.reportError('multiplayer:'+m.type,e)}}};

  const onRoster=r=>{const before=roster,wasHost=hostId;roster=r.players;hostId=r.host;const mine=roster.find(p=>p.id===me);
   for(const p of before)if(!roster.some(q=>q.id===p.id)){welcomed.delete(p.id);confirmed.delete(p.id);if(entered&&p.character)say(`${nameOf(p)} left.`)}
   if(entered)for(const p of roster)if(p.character&&p.id!==me&&!before.find(q=>q.id===p.id)?.character)say(`${nameOf(p)} joined as ${BY_ID[p.character].name}.`);
   if(mine?.character&&mine.character!==character){character=mine.character;if(entered)become(character)}
   if(!entered&&character&&amHost())enter(null);
   if(entered){settleAuthority();avatars.sync(others());if(wasHost!==null&&hostId!==wasHost){resendMoney();if(amHost())say('You are hosting now.')}
    if(amHost())for(const p of others())if(!welcomed.has(p.id)){welcomed.add(p.id);const e=player().entity;link.to(p.id,{k:'welcome',x:round(e.pos.x),z:round(e.pos.z),h:round(e.heading),world:snapshotWorld()})}}
   panel.refresh()};

  const start=async first=>{if(status!=='off')throw new Error('You are already in a game.');status='connecting';panel.refresh();
   const l=link=createLink(relayUrl(),{
    onRoom(r){me=r.id;code=r.code;if(r.resumed){setStatus(entered?'playing':'choosing');resendMoney()}else{setStatus('choosing');panel.open()}},
    onRoster,onDenied:reason=>panel.refresh(reason),
    onMessage(kind,from,m){if(kind==='S'){if(!entered)return;const now=performance.now();if(m.k==='e'){if(from===hostId&&!authority)mirror.receive(m,now)}else avatars.receive(from,m,now)}else if(Object.hasOwn(receive,m.k))receive[m.k](m,from)},
    onDrop(){setStatus('reconnecting')},onEnd:finish});
   try{return await l.open({...first,v:PROTOCOL,name:panel.name()})}catch(e){if(link===l){link=null;status='off';panel.refresh(e.message)}throw e}};

  // Helping a teammate who is down: stand close and hold the interact key.
  const helping=dt=>{const e=player()?.entity;let best=null,bd=REVIVE_RANGE;if(e?.alive&&!e.data.down&&ctx.input.context==='game')for(const a of avatars.all.values())if(a.net.down&&a.seen){const d=Math.hypot(a.entity.pos.x-e.pos.x,a.entity.pos.z-e.pos.z);if(d<bd){bd=d;best=a}}
   if(reviving&&reviving.a!==best){labels.prompt(null);reviving=null}if(!best)return;reviving=reviving||{a:best,t:0};const need=REVIVE_SECONDS/mod(character,'reviveSpeed');
   reviving.t=ctx.input.isDown('interact')?reviving.t+dt:0;labels.prompt(`Hold E to help ${BY_ID[best.character].name}`,reviving.t/need);if(reviving.t>=need){reviving.t=0;link.to(best.id,{k:'revive'})}};

  const api={maxPlayers:MAX_PLAYERS,roster:ROSTER,
   host:()=>start({t:'host'}),
   join:c=>start({t:'join',code:String(c).trim().toUpperCase()}),
   pick:id=>{link?.control({t:'pick',character:id})},
   leave(){const l=link;l?.leave();finish()},
   get status(){return status},get connected(){return status==='playing'},get role(){return me===null?null:amHost()?'host':'guest'},get code(){return code},get character(){return character},get latency(){return latency},
   // True when this game decides world outcomes: always in solo play, and for the host in co-op.
   get isAuthority(){return authority},
   // Every living player's ped, on any computer. In solo play: the player and the partner.
   players(){const p=player(),l=entered?[p?.entity,...[...avatars.all.values()].map(a=>a.entity)]:[ctx.sys.player?.entity,ctx.sys.player?.partner];return l.filter(e=>e&&e.alive&&!e.removed)},
   // Everyone in the game, for name plates, health bars and maps.
   party:()=>roster.map(p=>({id:p.id,name:nameOf(p),character:p.character,connected:p.on,host:p.id===hostId,local:p.id===me,entity:entered?entityOf(p.id)??null:null})),
   // Messages between copies of the same system. Handlers get (data, character of the sender). Treat data as untrusted.
   send:(type,data,to)=>{if(status!=='playing')return false;const m={k:'custom',type,data};if(!to)return link.all(m);const p=roster.find(p=>p.character===to);return!!p&&p.id!==me&&link.to(p.id,m)},
   on(type,f){(listeners.get(type)||listeners.set(type,new Set()).get(type)).add(f);return()=>listeners.get(type)?.delete(f)},
   mirror:(kind,maker)=>mirror.register(kind,maker),
   get inviteLink(){if(!code)return'';const u=new URL(location.href),relay=u.searchParams.get('relay');u.search='';u.hash='';u.searchParams.set('join',code);if(relay)u.searchParams.set('relay',relay);return u.href},
   get usingStandins(){return!!standin},
   _update(dt){if(!entered)return;const now=performance.now();
    if(standin&&ctx.sys.player?.entity){standin.dispose();standin=null;become(character)}
    standin?.update(dt);avatars.update(dt,now);if(!authority)mirror.update(dt,now);helping(ctx.realDt||dt);labels.update(api.party(),!!ctx.sys.hud);if(status!=='playing')return;
    const p=player(),e=p.entity;
    if(now-lastSend>=SEND_EVERY){lastSend=now;const m=p.motion;
     link.snapshot({t:Math.round(now),p:[round(e.pos.x),round(e.pos.y),round(e.pos.z)],h:round(e.heading),hp:round(e.health),mhp:e.maxHealth,down:!!e.data.down,
      m:{crouch:!!m?.crouch,aim:!!(m?.aim??p.aim?.active),aimPitch:round(m?.aimPitch??0),air:!!m?.air,swim:!!m?.swim,limp:round(m?.limp||0)}})}
    if(amHost()){if(now-lastWorld>=WORLD_EVERY){lastWorld=now;link.all({k:'world',...snapshotWorld()})}mirror.publish(now,[...avatars.all.values()].filter(a=>a.seen).map(a=>a.entity))}
    else if(now-lastPing>=PING_EVERY){lastPing=now;link.to(hostId,{k:'ping',at:now})}}};

  // Characters are chosen on the co-op screen, so an ordinary switch is undone.
  bus.on('player:switched',({active})=>{if(applying||!entered||active===character)return;become(character)});
  bus.on('money',({delta})=>{if(applying||!entered||amHost()||!delta)return;const u={seq:++spendSeq,delta};unconfirmed.push(u);link?.to(hostId,{k:'money',...u})});
  bus.on('weapon:fired',({ped,weapon,loud,remote})=>{if(!remote&&status==='playing'&&ped===player()?.entity)link.all({k:'shot',weapon,loud})});

  const panel=createPanel(ctx,api),labels=createLabels(ctx);
  return api},
 ready(ctx){const c=new URLSearchParams(location.search).get('join');if(c)ctx.sys.multiplayer.join(c).catch(()=>{})},
 update(dt,ctx){ctx.sys.multiplayer._update(dt)}};
