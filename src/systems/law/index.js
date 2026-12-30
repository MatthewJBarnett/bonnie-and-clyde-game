import {createHeat} from './heat.js';
import {createPhones} from './phones.js';
import {createCrimes} from './crimes.js';
import {createCars} from './cars.js';
import {createDriver} from './driver.js';
import {createOfficers} from './officer.js';
import {createDirector} from './director.js';
import {createArrest} from './arrest.js';
import {createHunter} from './hunter.js';
import {createNet} from './net.js';
import {setPropCtx} from './props.js';
import {KINDS,CRIMES} from './kinds.js';
import {clamp,V} from './util.js';
const fresh=()=>({heat:0,regions:{},fed:0,cut:{},cutAt:{},desc:null,record:{arrests:0,escapes:0,bribes:0,officers:0,civilians:0,crimes:{}},hamer:null});
let S;
export default{id:'law',order:40,loading:'Waking the sheriff',
 init(ctx){setPropCtx(ctx);S={ctx,heat:0,peak:0,lethal:false,disabled:false,now:0,startT:0,dispatchAt:0,lastShot:-99,shotAtLaw:-99,holdFire:0,shots:[],tally:{},surrendered:new Set(),search:null,jurisdiction:null,officers:[],units:[],_party:[],stats:{pursuits:0,escapes:0,crossings:0,cuts:0,silenced:0,clean:0,roadblocks:0,breakouts:0}};
  Object.defineProperty(S,'f',{get(){const f=ctx.state.flags.law||=fresh();f.cut||={};f.regions||={};f.record||=fresh().record;return f}});
  Object.defineProperty(S,'authority',{get:()=>ctx.sys.multiplayer?.isAuthority!==false});
  S.difficulty=()=>{const d=ctx.sys.profile?.difficulty,k=typeof d==='object'?d?.lawAim??d?.damageTaken:{easy:.65,normal:1,hard:1.25,outlaw:1.25,legend:1.45}[d];return 1/clamp(Number.isFinite(k)?k:1,.5,2)};
  let sayT=-9,lastSay='';S.say=(who,text)=>{if(text===lastSay&&ctx.elapsed-sayT<3)return;lastSay=text;sayT=ctx.elapsed;const H=ctx.sys.hud;if(who&&H?.subtitle)H.subtitle(who,text,Math.max(2.4,text.length*.055));else H?.toast?.(text,{icon:'law'});ctx.bus.emit('law:message',{speaker:who||null,text})};
  let barkT=-9;S.bark=(ped,text)=>{if(!ped||ped.removed||!ped.alive||ctx.elapsed-barkT<.9)return;barkT=ctx.elapsed;if(ctx.sys.npc?.say)ctx.sys.npc.say(ped,text);else ctx.sys.hud?.subtitle?.(ped.data?.name||'Officer',text,2.4);ctx.sys.audio?.play?.('shout_m',{pos:ped.pos,volume:.8,pitch:.92+Math.random()*.16});ctx.bus.emit('law:bark',{id:ped.id,text})};
  S.provoked=(by,officer,ram)=>{S.shotAtLaw=S.now;if(ram)S.crime('assault_cop',{pos:officer.pos.clone(),by,victim:officer,severity:.5,witnesses:[officer]})};
  S.cars=createCars(S);S.heatM=createHeat(S);S.phones=createPhones(S);S.crimes=createCrimes(S);S.driver=createDriver(S);S.officers_=createOfficers(S);S.director=createDirector(S);S.arrest=createArrest(S);S.hunter=createHunter(S);S.net=createNet(S);
  ctx.bus.on('state:loaded',()=>{S.director.reset();S.cases.clear();S.suspects.clear();S.search=null;S.jurisdiction=null;S.lethal=false;S.surrendered.clear();S.phones.reset();S.hunter.reset();const h=S.f.heat||0;S.heat=0;if(h>=1)S.setHeat(h,{quiet:true,delay:8});else ctx.bus.emit('heat:changed',{heat:0,prev:0})});
  ctx.bus.on('player:respawn',({reason})=>{S.director.reset();S.surrendered.clear();if(S.heat>0)S.clearHeat();if(reason==='jail'){S.f.desc=null;delete S.f.regions[S.jurisdiction]}});
  const zone=()=>S.heat>=1?S.zoneInfo():null;
  return{
   get heat(){return S.heat},get evading(){return S.heat>=1&&!!S.search},get searchZone(){return zone()},get searchZones(){return S.search?S.search.zones.map(z=>({pos:z.pos,radius:z.r})):[]},get evadeProgress(){return zone()?.progress||0},get jurisdiction(){return S.jurisdiction||'texas'},get lethal(){return S.lethal},
   get disabled(){return S.disabled},set disabled(v){v=!!v;if(v===S.disabled)return;S.disabled=v;if(v){S.cases.clear();if(S.heat>0)S.setHeat(0);S.director.standDown()}},
   get hunter(){return S.hunter},get federal(){return S.f.fed},get recognition(){const e=ctx.sys.player?.entity;return e?clamp(S.suspects.get(e.id)?.recog||0,0,1):0},get officers(){return S.officers.filter(q=>q.e.alive).map(q=>q.e)},get description(){return S.f.desc},get record(){return S.f.record},get stats(){return S.stats},
   crime:(t,o)=>{S.crime(t,o)},setHeat:(n,o)=>S.setHeat(n,o),clearHeat:o=>S.clearHeat(o||{}),cutPhone:p=>S.cutPhone(p),phoneWorks:id=>{const p=S.phoneAt(id);return p?S.phoneWorks(p):false},bribe:a=>S.bribe(a),bribePrice:()=>S.bribePrice(),arrest:()=>S.arrest.arrest(null),surrender:e=>S.surrender(e),matchDescription:e=>S.match(e||ctx.sys.player?.entity),regionHeat:r=>S.f.regions[r||S.jurisdiction]?.heat||0,
   // kind: marshal deputy state ranger posse guard. n men, in as many cars as they need unless vehicle:false.
   spawnPolice(pos,n=2,o={}){S.party();const kind=KINDS[o.kind]?o.kind:'deputy',K=KINDS[kind],out=[],p0=V(pos.x,pos.y??ctx.sys.world.heightAt(pos.x,pos.z),pos.z);const h=o.heading??(S.primary()?Math.atan2(S.primary().pos.x-p0.x,S.primary().pos.z-p0.z):0);let left=n,i=0;while(left>0&&i<6){const m=o.vehicle===false?left:Math.min(left,Math.max(1,K.men));const u=S.makeUnit(kind,V(p0.x-Math.sin(h)*i*8,p0.y,p0.z-Math.cos(h)*i*8),h,{car:o.vehicle!==false,model:typeof o.vehicle==='string'?o.vehicle:undefined,men:m,onFoot:o.vehicle===false||!!o.onFoot,st:o.state||"chase",...(o.post?{st:'hold',post:o.post}:{})});for(const q of u.men)out.push(q.e);if(u.car)out.vehicle||=u.car;left-=m;i++}return out},
   roadblock:(pos,h,o)=>S.roadblock(V(pos.x,pos.y??ctx.sys.world.heightAt(pos.x,pos.z),pos.z),h||0,o),stakeout:(pos,o)=>S.directorStakeout(pos,o),dismiss(){S.director.standDown()},snapshot:()=>S.snapshot(),crimes:CRIMES,kinds:KINDS,_S:S}},
 ready(ctx){S.party();S.phonesReady();S.arrest.ready();const h=S.f.heat;S.heat=0;if(h>=1)S.setHeat(h,{quiet:true,delay:10})},
 update(dt,ctx){S.now=ctx.elapsed;S.net.update(ctx.realDt||dt);S.phones.update(dt);if(!S.authority){S.arrest.update(dt);return}if(dt<=0)return;
  S.party();S.lethal=S.heat>=3||S.heat>=1&&S.now-S.shotAtLaw<25;S.heatM.update(dt);S.crimes.update(dt);S.hunter.update(dt);S.director.update(dt);S.officers_.update(dt);S.arrest.update(dt)}};
