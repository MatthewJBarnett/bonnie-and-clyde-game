// Two-player co-op: one player is Clyde, the other Bonnie. See docs/systems/multiplayer.md.
import {createLink,relayUrl} from './link.js';
import {createInterpolator} from './interp.js';
import {createPanel} from './ui.js';
import {createStandin} from './standin.js';
import {WORLD_SIZE} from '../../data/locations.js';

const PROTOCOL=1, SEND_EVERY=1000/15, WORLD_EVERY=1000, PING_EVERY=2000, EDGE=WORLD_SIZE/2+200;
const other=id=>id==='clyde'?'bonnie':'clyde';
const num=(v,lo,hi,d=0)=>Number.isFinite(v)?Math.min(hi,Math.max(lo,v)):d;
const round=v=>Math.round(v*1000)/1000;

export default{id:'multiplayer',order:63,loading:'Listening for a partner',runWhenPaused:true,
 init(ctx){
  const {bus,state}=ctx,interp=createInterpolator(),pose={x:0,y:0,z:0,h:0,speed:0},listeners=new Map();
  // status: off | connecting | waiting (host, alone) | playing | reconnecting (either side dropped)
  let link=null,status='off',role=null,code=null,mine=null,met=false,latency=null,standin=null,hooked=null,applying=false;
  let lastSend=0,lastWorld=0,lastPing=0,remote=null;
  // Shared purse. The host's total is the truth; a guest shows it plus its own changes the host has not confirmed yet.
  let spendSeq=0,confirmed=0,unconfirmed=[];

  const players=()=>ctx.sys.player?.entity?ctx.sys.player:standin;
  const setStatus=s=>{if(s===status)return;const was=status;status=s;panel.refresh();
   if(s==='playing')bus.emit('mp:connected',{role,character:mine});else if(was==='playing')bus.emit('mp:interrupted',{})};
  const say=text=>ctx.sys.hud?.toast?.(text);
  const send=(k,data={})=>link?.send('P',{...data,k})??false;

  // The partner entity is owned by the other player. Harm done to it here is sent to them, and they decide the result.
  const hook=()=>{const e=players()?.partner;if(!e||hooked?.entity===e)return;unhook();
   const before=e.onDamage;hooked={entity:e,before};
   e.onDamage=(amount,info={})=>{const me=players()?.entity,s=info.source;
    if(me&&(s===me||s===me.id))return false; // no friendly fire
    send('hurt',{amount:num(amount,0,1e4),weapon:typeof info.weapon==='string'?info.weapon:null,part:typeof info.part==='string'?info.part:null,nonLethal:!!info.nonLethal});return false};
   e.data.net=remote=remote||{speed:0,crouch:false,aim:false,aimPitch:0,air:false,swim:false,limp:0}};
  const unhook=()=>{if(!hooked)return;const {entity,before}=hooked;if(before)entity.onDamage=before;else delete entity.onDamage;delete entity.data.net;hooked=null};

  const begin=(character,near)=>{mine=character;
   if(!ctx.sys.player?.entity&&!standin)standin=createStandin(ctx,mine);
   const p=players();applying=true;try{if(p.active!==mine)p.switchTo(mine);if(near&&!met)p.teleport?.(near.x+1.5,near.z,near.h)}finally{applying=false}
   p.setPartnerControl?.('remote');hook();interp.reset();met=true;lastSend=lastWorld=0;setStatus('playing')};

  const finish=reason=>{const was=status;link=null;unhook();if(was==='off')return;
   players()?.setPartnerControl?.('ai');standin?.dispose();standin=null;interp.reset();
   role=code=mine=latency=remote=null;met=false;spendSeq=confirmed=0;unconfirmed=[];status='off';panel.refresh(reason);
   if(reason)say(reason);bus.emit('mp:disconnected',{reason:reason||null})};

  const snapshotWorld=()=>{const env=ctx.sys.environment;return{hour:round(env?.hour??state.time.hour),day:env?.day??state.time.day,weather:env?.weather??state.weather,money:state.money,seq:confirmed}};
  const applyWorld=w=>{const env=ctx.sys.environment,hour=num(w.hour,0,24,state.time.hour),day=Math.floor(num(w.day,0,1e5,state.time.day));
   if(state.time.day!==day)state.time.day=day;
   const now=env?.hour??state.time.hour,gap=Math.abs(now-hour);if(Math.min(gap,24-gap)>.05){if(env?.setTime)env.setTime(hour);else state.time.hour=hour}
   if(typeof w.weather==='string'&&w.weather.length<24&&w.weather!==(env?.weather??state.weather)){if(env?.setWeather)env.setWeather(w.weather);else state.weather=w.weather}
   const seq=num(w.seq,0,Infinity);unconfirmed=unconfirmed.filter(u=>u.seq>seq);
   setMoney(num(w.money,-1e9,1e9,state.money)+unconfirmed.reduce((s,u)=>s+u.delta,0),'partner')};
  const setMoney=(total,reason)=>{const delta=total-state.money;if(!delta)return;applying=true;try{state.money=total;bus.emit('money',{delta,total,reason})}finally{applying=false}};

  const receive={
   hello(m){if(role!=='guest')return;if(m.v!==PROTOCOL){const l=link;l?.leave();return finish('You and your partner have different versions of the game.')}
    if(m.world)applyWorld(m.world);begin(m.character==='bonnie'?'clyde':'bonnie',{x:num(m.x,-EDGE,EDGE),z:num(m.z,-EDGE,EDGE),h:num(m.h,-10,10)});send('ready')},
   ready(){if(role==='host')begin(mine)},
   world(m){if(role==='guest'&&status==='playing')applyWorld(m)},
   money(m){if(role!=='host')return;const seq=num(m.seq,0,Infinity);if(seq<=confirmed)return;confirmed=seq;setMoney(state.money+num(m.delta,-1e6,1e6),'partner');lastWorld=0},
   hurt(m){const e=players()?.entity;if(e&&status==='playing')ctx.entities.damage(e,num(m.amount,0,1e4),{weapon:m.weapon,part:m.part,nonLethal:!!m.nonLethal,source:null})},
   ping(m){send('pong',{at:m.at})},
   pong(m){latency=Math.round(num(performance.now()-m.at,0,99999));panel.refreshChip()},
   custom(m){if(typeof m.type==='string')for(const f of [...(listeners.get(m.type)||[])])try{f(m.data)}catch(e){ctx.reportError('multiplayer:'+m.type,e)}}};

  const onSnapshot=m=>{if(status!=='playing'||!Array.isArray(m.p))return;const [x,y,z]=m.p;if(![x,y,z,m.h,m.t].every(Number.isFinite))return;
   interp.push(m.t,num(x,-EDGE,EDGE),num(y,-500,2000),num(z,-EDGE,EDGE),m.h,performance.now());
   const e=players()?.partner;if(!e)return;
   e.maxHealth=num(m.mhp,1,1e4,e.maxHealth);const was=e.alive;e.health=num(m.hp,0,e.maxHealth,e.health);e.alive=e.health>0;
   if(was&&!e.alive)bus.emit('death',{entity:e,source:null});
   if(remote&&m.m){remote.crouch=!!m.m.crouch;remote.aim=!!m.m.aim;remote.aimPitch=num(m.m.aimPitch,-1.6,1.6);remote.air=!!m.m.air;remote.swim=!!m.m.swim;remote.limp=num(m.m.limp,0,1)}};

  const greet=()=>{const p=players(),e=p?.entity;mine=mine||p?.active||state.player.active;const at=e?.pos||state.player.pos;
   send('hello',{v:PROTOCOL,character:mine,x:round(at.x),z:round(at.z),h:round(e?.heading??state.player.heading??0),world:snapshotWorld()})};
  const start=async first=>{if(status!=='off')throw new Error('You are already in a game.');setStatus('connecting');
   link=createLink(relayUrl(),{
    onRoom(r){role=r.role;code=r.code;if(!r.resumed)setStatus(role==='host'?'waiting':'connecting');panel.refresh()},
    onPeer(on,left){if(on){if(role==='host')greet();return}
     if(role==='host'&&left){players()?.setPartnerControl?.('ai');unhook();met=false;confirmed=0;latency=null;setStatus('waiting');say('Your partner left.')}else setStatus('reconnecting')},
    onMessage(kind,m){if(kind==='S')onSnapshot(m);else if(Object.hasOwn(receive,m.k))receive[m.k](m)},
    onDrop(){if(status==='playing'||status==='waiting')setStatus('reconnecting')},
    onEnd(reason){finish(reason)}});
   try{return await link.open(first)}catch(e){link=null;status='off';panel.refresh(e.message);throw e}};

  const api={
   host:()=>start({t:'host'}),
   join:c=>start({t:'join',code:String(c).trim().toUpperCase()}),
   leave(){const l=link;l?.leave();finish()},
   get status(){return status},get connected(){return status==='playing'},get role(){return role},get code(){return code},get character(){return mine},get latency(){return latency},
   // True when this game decides world outcomes: always in solo play, and for the host in co-op.
   get isAuthority(){return role!=='guest'},
   send:(type,data)=>status==='playing'&&send('custom',{type,data}),
   on(type,f){(listeners.get(type)||listeners.set(type,new Set()).get(type)).add(f);return()=>listeners.get(type)?.delete(f)},
   get inviteLink(){if(!code)return'';const u=new URL(location.href);const relay=u.searchParams.get('relay');u.search='';u.hash='';u.searchParams.set('join',code);if(relay)u.searchParams.set('relay',relay);return u.href},
   get usingStandins(){return!!standin},
   _update(dt){
    if(status!=='playing')return standin?.update(dt);
    const now=performance.now(),p=players();if(!p)return;
    if(standin&&ctx.sys.player?.entity){standin.dispose();standin=null}
    standin?.update(dt);hook();
    const e=p.entity,q=p.partner;
    if(q&&interp.sample(now,pose)){q.pos.set(pose.x,pose.y,pose.z);q.heading=pose.h;if(remote)remote.speed=pose.speed;
     if(q.object3D){q.object3D.position.copy(q.pos);q.object3D.rotation.y=pose.h}}
    if(e&&now-lastSend>=SEND_EVERY){lastSend=now;const m=p.motion;
     link.send('S',{t:Math.round(now),p:[round(e.pos.x),round(e.pos.y),round(e.pos.z)],h:round(e.heading),hp:round(e.health),mhp:e.maxHealth,
      m:{crouch:!!m?.crouch,aim:!!(m?.aim??p.aim?.active),aimPitch:round(m?.aimPitch??Math.asin(num(p.aim?.dir?.y,-1,1))),air:!!m?.air,swim:!!m?.swim,limp:round(m?.limp||0)}})}
    if(role==='host'&&now-lastWorld>=WORLD_EVERY){lastWorld=now;send('world',snapshotWorld())}
    if(now-lastPing>=PING_EVERY){lastPing=now;send('ping',{at:now})}}};

  // Each player keeps one character for the session, so a switch in co-op is undone.
  bus.on('player:switched',({active})=>{if(applying||status!=='playing'||active===mine)return;applying=true;try{players().switchTo(mine)}finally{applying=false}say(`Your partner is playing ${other(mine)==='bonnie'?'Bonnie':'Clyde'}.`)});
  bus.on('money',({delta})=>{if(applying||role!=='guest'||status==='off'||!delta)return;const u={seq:++spendSeq,delta};unconfirmed.push(u);send('money',u)});

  const panel=createPanel(ctx,api);
  return api},
 ready(ctx){const c=new URLSearchParams(location.search).get('join');if(c)ctx.sys.multiplayer.join(c).catch(()=>{})},
 update(dt,ctx){ctx.sys.multiplayer._update(dt)}};
