// environment: clock, calendar, sun, seasons, moving weather fronts and what they do to play. Contract in docs/ARCHITECTURE.md, notes in docs/systems/environment.md.
import * as THREE from 'three';
import {regionAt,TOWNS} from '../../data/locations.js';
import {noise2,hash} from '../../core/rng.js';
import {calendar,dayOf,seasonOf,moonPhase,sunDirection,declination,sunTimes,clockText,MONTHS,WEEKDAYS} from './clock.js';
import {NAMES,PRESET,KEYS,plan,sample,base,mix,locate,power,clamp,smooth,lerp} from './climate.js';
import {visibility,sightMeters,grip,hearing} from './effects.js';
import {createFrontMesh} from './frontmesh.js';
import {createTwister} from './twister.js';
import {createWild} from './wild.js';
import {createLightning} from './lightning.js';
const DIRS=['north','north-east','east','south-east','south','south-west','west','north-west'];
const S={};
export default{id:'environment',order:42,loading:'Reading the almanac',init(ctx){
 const st=()=>ctx.state,V3=THREE.Vector3;
 const mem=()=>{const f=st().flags,e=f.environment||={};e.seed??=ctx.rng.int?.(1,1e9)??Math.floor(Math.random()*1e9);return e};
 const abs=()=>st().time.day*24+st().time.hour;
 const authority=()=>ctx.sys.multiplayer?.isAuthority!==false;
 const cur={...PRESET.clear},goal={...PRESET.clear},tmpP={...PRESET.clear},wind={x:2,z:1,speed:2.6,gust:1},sun=new V3(0,1,0),light={amb:new THREE.Color(.5,.55,.6),sun:new THREE.Color(),dir:new V3(0,1,0)};
 let fronts=[],frontDay=-1,frontSeed=null,name=NAMES.includes(st().weather)?st().weather:'clear',wet=0,snow=0,snap=true,tick=0,cal=calendar(st().time.day),decl=declination(cal.yday),sunT=sunTimes(decl),lastDay=st().time.day,lastHour=Math.floor(st().time.hour),info={region:'texas'},frozen=false,heardFrom=-1e9,sendT=0;
 const camLast=new V3(1e9,0,0);let region=null,town=null,pend={r:null,t:null,n:0},twist=null;const roped=new Set(),warned=new Set();
 const walls=createFrontMesh(ctx,'dust'),shafts=createFrontMesh(ctx,'rain'),tornado=createTwister(ctx,false),devil=createTwister(ctx,true),wild=createWild(ctx),bolts=createLightning(ctx,wild);
 devil.U.uSize.value.set(62,.9,5.5,1);
 // ---- fronts
 function loadFronts(){const d=st().time.day,s=mem().seed;if(d===frontDay&&s===frontSeed)return;frontDay=d;frontSeed=s;fronts=[];for(let i=Math.max(0,d-1);i<=d;i++)fronts.push(...plan(s,i))}
 const ov=()=>{const o=mem().ov;return o&&typeof o==='object'?o:null};
 const ovK=(o,T)=>{if(!o)return 0;const r=Math.max(1e-4,o.ramp);return Math.min(o.instant?1:smooth(0,r,T-o.t0),o.until==null?1:1-smooth(o.until,o.until+r,T))};
 let active=[];const one=[];
 function activeFronts(){const o=ov();if(o?.front){one[0]=o.front;return one}return o?(one.length=0,one):fronts}
 function evaluate(x,z,T,out){const o=ov(),k=ovK(o,T);
  if(!o)return sample(mem().seed,fronts,x,z,T,out);
  if(o.front){const r=sample(mem().seed,one[0]===o.front?one:(one[0]=o.front,one),x,z,T,out);if(o.instant&&r.name!==o.front.kind){mix(out,PRESET[o.name],k);if(k>.4)r.name=o.name}return r}
  const r=sample(mem().seed,fronts,x,z,T,out);const t=out.temp;mix(out,PRESET[o.name],k);out.temp=lerp(t,base(mem().seed,x,z,T,tmpP)&&tmpP.temp+PRESET[o.name].temp,k);if(o.until==null||T<o.until)r.name=o.name;r.strength=Math.max(r.strength,k);return r}
 // ---- contract
 const refreshDate=()=>{cal=calendar(st().time.day);decl=declination(cal.yday);sunT=sunTimes(decl)};
 function setClock(hour,day,quiet){const t=st().time,d0=t.day;t.hour=((hour%24)+24)%24;if(day!==undefined)t.day=Math.max(0,Math.floor(day));if(t.day!==d0){refreshDate();loadFronts();if(!quiet){const a=Math.min(400,t.day-d0);for(let i=a-1;i>=0;i--)ctx.bus.emit('day',{day:t.day-i})}lastDay=t.day}}
 function settle(hours){ // let ground dry, soak or whiten as if the hours had passed
  const c=ctx.camera.position,T=abs(),n=Math.min(24,Math.max(2,Math.ceil(hours*2)));for(let i=n;i>=0;i--){evaluate(c.x,c.z,T-i*hours/n,goal);ground(hours/n*60,goal)}snap=true}
 function ground(dt,p){const warm=clamp((p.temp-30)/60);wet=clamp(wet+(p.rain>.05?p.rain*dt/28:-dt*(.35+warm+p.heat+(sun.y>0?.4:0))/200)+(p.snow>.05&&p.temp>30?p.snow*dt/200:0),0,p.rain>.05?Math.max(wet,.55+.45*p.rain):1);
  const m=snow;snow=clamp(snow+(p.snow>.05?p.snow*dt/70:-dt*smooth(28,55,p.temp)*(sun.y>0?1:.5)/110),0,1);if(snow<m)wet=Math.min(.6,wet+(m-snow)*.8)}
 const guestOf=()=>!authority()&&ctx.elapsed-heardFrom<15; // the host's plan arrives on its own channel, so names alone are not needed
 const api={
  get hour(){return st().time.hour},get day(){return st().time.day},get isNight(){return sun.y<-.055},get weather(){return name},
  get gripMultiplier(){return S.grip},get visibility(){return S.vis},
  dateString(d=st().time.day){const c=calendar(d);return`${WEEKDAYS[c.weekday]}, ${MONTHS[c.month]} ${c.date}, ${c.year}`},
  setWeather(n,o={}){if(n===null||n==='auto'){delete mem().ov;share(true);return}if(!NAMES.includes(n))return;const old=ov();if(guestOf()||(old?.name===n&&!o.instant&&o.duration===undefined))return;if(!old&&name===n&&!o.instant&&o.duration===undefined){hold(n,true,o);return}hold(n,!!o.instant,o);if(o.instant)snap=true},
  setTime(h){if(Number.isFinite(+h)){setClock(+h);lastHour=Math.floor(st().time.hour);if(Math.abs(sun.y-sunDirection(st().time.hour,decl,{}).y)>.05)snap=true}},
  skipTo(h){if(!Number.isFinite(+h))return;h=((+h%24)+24)%24;const t=st().time,gap=(h-t.hour+24)%24||24,o=ov();setClock(h,t.day+(h<=t.hour?1:0));if(o&&o.until!=null&&abs()>o.until)delete mem().ov;settle(gap);lastHour=Math.floor(h);ctx.bus.emit('hour',{hour:lastHour,day:t.day,skipped:gap});share(true)},
  // additions
  setDate(date,h){const d=typeof date==='number'?date:dayOf(date);if(d===null)return false;const t=st().time,was=abs();delete mem().ov;setClock(h??t.hour,d,true);loadFronts();settle(Math.min(24,Math.abs(abs()-was)));lastHour=Math.floor(t.hour);ctx.bus.emit('day',{day:t.day});share(true);return true},
  freeze(on=true){frozen=!!on},clock:()=>clockText(st().time.hour),get calendar(){return cal},get season(){return seasonOf(cal.month)},get moonPhase(){return moonPhase(st().time.day,st().time.hour)},get sunrise(){return sunT.rise},get sunset(){return sunT.set},sunDirection:sun,
  wind,get wetness(){return wet},get snowCover(){return snow},get temperature(){return Math.round(cur.temp)},get rain(){return cur.rain},get dust(){return cur.dust},get region(){return region},get town(){return town},params:cur,
  get sightMeters(){return S.sight},get hearing(){return S.hear},get daylight(){return smooth(-.12,.18,sun.y)},
  weatherAt(x,z){const r=evaluate(x,z,abs(),tmpP);return{name:r.name,strength:r.strength,visibility:visibility(tmpP),sightMeters:sightMeters(tmpP),grip:grip(tmpP,Math.max(tmpP.rain*.9,wet*.6),snow),hearing:hearing(tmpP),temperature:tmpP.temp,rain:tmpP.rain,dust:tmpP.dust}},
  forecast(x=ctx.camera.position.x,z=ctx.camera.position.z,hours=12){const T=abs(),out=[],o={...PRESET.clear};const fs=fronts.concat(plan(mem().seed,st().time.day+1));let last=null;for(let h=0;h<=hours;h+=.5){const n=sample(mem().seed,fs,x,z,T+h,o).name;if(n!==last)out.push({in:h,hour:(T+h)%24,name:last=n,temperature:Math.round(o.temp)})}return out},
  fronts:()=>activeFronts().filter(f=>power(f,abs())>.05).map(f=>{const s=(abs()-f.t0)*f.v-f.D/2;return{id:f.id,kind:f.kind,x:f.x+f.dx*s,z:f.z+f.dz*s,dir:{x:f.dx,z:f.dz},speed:f.v*(st().time.scale||60)/3600,halfWidth:f.W,depth:f.D}}),
  get tornado(){return twist?{x:twist.x,z:twist.z,strength:twist.k}:null},lightningAt:(x,z,p)=>bolts.strikeAt(x,z,p),
  names:NAMES,snapshot:()=>({v:1,seed:mem().seed,ov:ov()}),applySnapshot,_locate:locate};
 function hold(n,instant,{duration,transition}={}){const T=abs(),k=(st().time.scale||60)/3600,secs=duration??420,o={name:n,t0:T,ramp:Math.max(.001,(transition??18)*k),until:secs===Infinity||secs===0?null:T+secs*k,instant};
  if(n==='duststorm'||n==='storm'||n==='rain'){const c=ctx.camera.position,a=n==='duststorm'?.12:1.5,dx=Math.sin(a),dz=Math.cos(a),D=n==='duststorm'?2200:2600,W=n==='duststorm'?1700:2000,v=15/k,lead=instant?-900:n==='duststorm'?430:330; // metres still to travel
   // a held front stops over the players and leaves when its time is up
   o.front={id:n+'_set'+Math.round(T*1000),kind:n,fixed:true,t0:T-1,t1:T+1e4,x:c.x-dx*(lead+v),z:c.z-dz*(lead+v),dx,dz,v,W,D,stay:instant?0:(lead+800)/v};if(instant){o.front.v=1e-6;o.front.x=c.x+dx*900;o.front.z=c.z+dz*900}
   if(!instant){o.until=o.until===null?null:o.until+lead/v}
   // far bigger than the map when instant, so nobody drives out of a mission's weather
   if(instant){o.front.W=9000;o.front.D=9000;o.front.x=c.x+dx*4500;o.front.z=c.z+dz*4500}delete o.front.stay}
  mem().ov=o;st().weather=n;share(true)}
 function endOverride(T){const o=ov();if(!o)return;if(o.until!=null&&T>o.until+(o.front?0:o.ramp)){delete mem().ov;snapSoft=6;share(true)}}
 let snapSoft=0;
 // ---- network: only the plan's seed and any forced weather are sent; every machine works out its own sky from that
 function share(){sendT=0}
 const num=v=>typeof v==='number'&&Number.isFinite(v);
 function applySnapshot(m){if(!m||m.v!==1||!num(m.seed))return false;const e=mem();e.seed=m.seed;const o=m.ov;let ok=null;
  if(o&&NAMES.includes(o.name)&&num(o.t0)&&num(o.ramp)&&(o.until===null||num(o.until))){ok={name:o.name,t0:o.t0,ramp:o.ramp,until:o.until,instant:!!o.instant};const f=o.front;if(f){if(!['duststorm','storm','rain'].includes(f.kind)||!['t0','t1','x','z','dx','dz','v','W','D'].every(k=>num(f[k])))return false;ok.front={id:String(f.id).slice(0,40),kind:f.kind,fixed:true,t0:f.t0,t1:f.t1,x:f.x,z:f.z,dx:f.dx,dz:f.dz,v:f.v,W:f.W,D:f.D}}}
  if(ok)e.ov=ok;else delete e.ov;loadFronts();heardFrom=ctx.elapsed;return true}
 function net(dt){const mp=ctx.sys.multiplayer;if(!mp?.connected)return;if(!S.netOn&&mp.on){S.netOn=true;mp.on('environment',m=>{if(!authority())applySnapshot(m)})}if(authority()&&(sendT-=dt)<=0){sendT=5;mp.send?.('environment',api.snapshot())}}
 // ---- places
 function places(){const p=ctx.sys.player?.entity?.pos||ctx.camera.position,r=regionAt(p.x,p.z),t=ctx.sys.world?.townAt?.(p.x,p.z)||null,ti=t?.id||null;
  if(region===null){region=r.id;ctx.bus.emit('region:enter',{region:r.id,name:r.name,first:true});if(ti){town=ti;ctx.bus.emit('town:enter',{town:ti,name:t.name,size:t.size,region:r.id,first:true})}return}
  if(r.id===region&&ti===town){pend.n=0;return}if(pend.r!==r.id||pend.t!==ti){pend.r=r.id;pend.t=ti;pend.n=1;return}if(++pend.n<4)return;pend.n=0; // four quarter seconds: no flicker along a line
  if(r.id!==region){const prev=region;region=r.id;ctx.bus.emit('region:enter',{region:r.id,name:r.name,prev})}
  if(ti!==town){const prev=town;town=ti;if(prev)ctx.bus.emit('town:exit',{town:prev});if(ti)ctx.bus.emit('town:enter',{town:ti,name:t.name,size:t.size,region:r.id})}}
 const bearing=(dx,dz)=>DIRS[Math.round(((Math.atan2(dx,-dz)/6.28318+1)%1)*8)%8];
 const players=()=>{const p=ctx.sys.multiplayer?.players?.();return p?.length?p:ctx.sys.player?.entity?[ctx.sys.player.entity]:[]};
 const scene={wind,light,p:cur,T:0,sunY:0,hour:0,set:19,month:2,date:1,dust:null,storm:null};const nearD={f:null,out:0,lat:0,d:0},nearS={f:null,out:0,lat:0,d:0},lo={};
 function show(T,c){nearD.f=nearS.f=null;let bd=1e9,bs=1e9;active=activeFronts();
  for(const f of active){const p=power(f,T);if(p<.03)continue;locate(f,c.x,c.z,T,lo);const out=Math.max(-lo.d,lo.d-f.D,Math.abs(lo.lat)-f.W),n=f.kind==='duststorm'?nearD:nearS;if(out<(n===nearD?bd:bs)){if(n===nearD)bd=out;else bs=out;n.f=f;n.out=out;n.lat=lo.lat;n.d=lo.d}}
  walls.update(nearD.f&&nearD.out<4300?nearD.f:null,nearD.d,nearD.lat,T,nearD.f?power(nearD.f,T):0,ctx.elapsed,light);shafts.update(nearS.f&&nearS.out<4300?nearS.f:null,nearS.d,nearS.lat,T,nearS.f?power(nearS.f,T):0,ctx.elapsed,light);
  scene.dust=nearD.f&&nearD.d<0&&Math.abs(nearD.lat)<nearD.f.W?nearD:null;scene.storm=nearS.f?.kind==='storm'?nearS:null;
  // tornado under the rear flank of a severe storm. It ropes out before anybody can reach it.
  twist=null;for(const f of active){const t=f.tornado;if(!t||roped.has(f.id))continue;const a=(T-f.t0-t.from)/t.last;if(a<0||a>1)continue;const s=(T-f.t0)*f.v-f.D*.12,l=t.side*(f.W*.92),x=f.x+f.dx*s+f.dz*l,z=f.z+f.dz*s-f.dx*l;let dm=Math.hypot(x-c.x,z-c.z);for(const p of players())dm=Math.min(dm,Math.hypot(x-p.pos.x,z-p.pos.z));
   const k=smooth(0,.12,a)*smooth(1,.86,a)*smooth(420,760,dm);if(dm<420){roped.add(f.id);continue}if(k<.02)continue;const d=Math.hypot(x-c.x,z-c.z);if(!twist||d<twist.d){(twist||(twist={})).x=x;twist.z=z;twist.k=k;twist.d=d;twist.f=f}}
  if(twist){const y=ctx.sys.world?.heightAt?.(twist.x,twist.z)??0;tornado.U.uLean.value.set(twist.f.dx*.22,twist.f.dz*.22);tornado.set(twist.x,y-4,twist.z,twist.k,ctx.elapsed,light)}else tornado.set(0,0,0,0,0,light)}
 // dust devils wander the plains on hot or dry afternoons
 const dd={t:20,life:0,x:0,z:0,max:1};
 function dustDevil(dt,c){if(dd.life>0){dd.life-=dt;dd.x+=(wind.x*.45+Math.sin(ctx.elapsed*.4)*1.5)*dt;dd.z+=(wind.z*.45+Math.cos(ctx.elapsed*.33)*1.5)*dt;const k=smooth(0,4,dd.life)*smooth(0,4,dd.max-dd.life);devil.set(dd.x,(ctx.sys.world?.heightAt?.(dd.x,dd.z)??0)-.3,dd.z,Math.max(.011,k),ctx.elapsed+dd.max*7,light);if(dd.life<=0)devil.set(0,0,0,0,0,light);return}
  if((dd.t-=dt)>0)return;dd.t=14+Math.random()*30;const plains=smooth(-300,-1300,c.x);if(sun.y>.45&&cur.rain<.02&&cur.dust<.3&&wet<.15&&cur.temp>58&&Math.random()<plains*(.35+cur.heat*.6)){const a=Math.random()*6.283,d=90+Math.random()*190;dd.x=c.x+Math.sin(a)*d;dd.z=c.z+Math.cos(a)*d;const s=ctx.sys.world?.surfaceAt?.(dd.x,dd.z);if(s==='water'||ctx.sys.world?.townAt?.(dd.x,dd.z))return;dd.max=dd.life=22+Math.random()*24}}
 // warnings, spoken once per front
 function warn(){const f=nearD.f;if(f&&scene.dust&&nearD.out<1500&&nearD.out>60&&!warned.has(f.id)){warned.add(f.id);const eta=nearD.out/(f.v*(st().time.scale||60)/3600),from=bearing(-f.dx,-f.dz);ctx.bus.emit('weather:warning',{kind:'duststorm',from,eta,id:f.id});ctx.sys.hud?.toast?.(`A black blizzard is rolling in from the ${from}. Find cover or outrun it.`,{icon:'warning',time:7});
   if(town){const w=TOWNS.find(t=>t.id===town);if(w)for(let i=0;i<5;i++)bells.push({at:ctx.elapsed+1+i*2.1,pos:{x:w.x,y:18+(ctx.sys.world?.heightAt?.(w.x,w.z)??0),z:w.z}})}}
  if(twist&&twist.d<2600&&twist.k>.5&&!warned.has('t'+twist.f.id)){warned.add('t'+twist.f.id);const from=bearing(twist.x-ctx.camera.position.x,twist.z-ctx.camera.position.z);ctx.bus.emit('weather:tornado',{id:twist.f.id,pos:{x:twist.x,z:twist.z}});ctx.sys.hud?.toast?.(`Twister on the ground to the ${from}.`,{icon:'warning',time:6})}}
 const bells=[];let loop=null;
 function sounds(dt){const A=ctx.sys.audio;if(!A)return;for(let i=bells.length-1;i>=0;i--)if(ctx.elapsed>=bells[i].at)A.play?.('church_bell',{pos:bells.splice(i,1)[0].pos});
  // the wall is heard before it arrives
  const roar=scene.dust?smooth(900,40,nearD.out)*.8:0;if(roar>.03&&name!=='duststorm'){A.ambience?.('amb_dust',roar);S.roar=true}else if(S.roar){A.ambience?.('amb_dust',null);S.roar=false}
  if(twist){const y=ctx.sys.world?.heightAt?.(twist.x,twist.z)??0,v=twist.k*clamp(1.5-twist.d/2200);if(!loop&&v>.02)loop=A.play?.('tornado',{pos:{x:twist.x,y:y+40,z:twist.z},volume:v,loop:true})||null;loop?.setPos?.({x:twist.x,y:y+40,z:twist.z});loop?.setVolume?.(v)}else if(loop){loop.stop?.();loop=null}}
 // ---- frame
 S.grip=1;S.vis=1;S.sight=3000;S.hear=1;S.roar=S.netOn=false;const rgb=new THREE.Color(),atm={fogColor:rgb,wind},sunArg={dir:sun,intensity:3.2};
 function push(){const R=ctx.sys.render;sunDirection(st().time.hour,decl,sun);light.dir.copy(sun);if(!R)return;
  R.setSun?.(sunArg);rgb.setRGB(cur.r,cur.g,cur.b,THREE.SRGBColorSpace);
  atm.turbidity=cur.turb;atm.fogDensity=cur.fog;atm.cloudCover=cur.cover;atm.rain=cur.rain;atm.dust=cur.dust;atm.wetness=wet;atm.snow=snow;atm.snowfall=cur.snow;atm.mist=cur.mist;atm.storm=cur.storm;atm.heat=cur.heat*smooth(.2,.5,sun.y);{const deep=nearD.f&&nearD.out<0?smooth(60,700,-nearD.out):0,tw=smooth(.06,-.05,sun.y)*smooth(-.24,-.12,sun.y);atm.exposure=(1+1.5*tw)*(1-(.45+.25*deep)*cur.dust*cur.dust)*(1-.42*cur.storm*cur.rain)*(1+.12*(1-Math.abs(moonPhase(st().time.day,st().time.hour)*2-1))*smooth(-.1,-.2,sun.y))};R.setAtmosphere?.(atm);
  if(R.ambient)light.amb.copy(R.ambient);const s=R.sun;if(s){light.sun.copy(s.color).multiplyScalar(s.intensity);light.dir.copy(s.position).normalize()}}
 S.update=dt=>{const t=st().time,c=ctx.camera.position;t.scale||=60;if(!frozen&&dt>0)t.hour+=dt*t.scale/3600;while(t.hour>=24){t.hour-=24;t.day++}
  if(t.day!==lastDay){refreshDate();const from=lastDay;lastDay=t.day;loadFronts();ctx.bus.emit('day',{day:t.day,from})}
  const H=Math.floor(t.hour);if(H!==lastHour){const back=((lastHour-H+24)%24)<=1;lastHour=back?lastHour:H;if(!back)ctx.bus.emit('hour',{hour:H,day:t.day})}
  const T=abs();if(authority())endOverride(T);else{const o=ov();if(o&&o.until!=null&&T>o.until+.2)delete mem().ov}loadFronts();
  const jump=camLast.distanceToSquared(c)>250*250;camLast.copy(c);if(jump)snap=true;
  if(snap||(tick-=dt)<=0){tick=.1;const r=evaluate(c.x,c.z,T,goal);info=r;let n=r.name;
   if(n!==name&&!snap&&r.front&&r.strength<.5&&PRESET[name].rain+PRESET[name].dust+PRESET[name].snow>0&&r.strength>.3)n=name; // hysteresis
   if(n!==name){const prev=name;name=n;st().weather=n;ctx.bus.emit('weather',{name:n,prev,region:r.region})}}
  if(snap){Object.assign(cur,goal);if(jump&&!S.first){S.first=true;wet=Math.max(wet,cur.rain*.8);snow=Math.max(snow,cur.snow*.7)}snap=false}
  else{if(snapSoft>0)snapSoft-=dt;const k=1-Math.exp(-dt*(snapSoft>0?.35:1.1));for(const q of KEYS)cur[q]+=(goal[q]-cur[q])*k}
  if(dt>0)ground(dt*t.scale/60,cur);
  // wind: slow veer plus gusts; a front brings its own direction
  const a=noise2(T/9,3,hash('w')&0xff)*6.283*1.6,g=1+.35*Math.sin(ctx.elapsed*.9)*Math.sin(ctx.elapsed*.37+1)+.18*Math.sin(ctx.elapsed*2.7);const f=info.front||scene.dust?.f,s=f?clamp((info.strength||0)*1.6,0,1):0,dx=lerp(Math.sin(a),f?.dx||0,s),dz=lerp(Math.cos(a),f?.dz||0,s),l=Math.hypot(dx,dz)||1;
  const w=cur.wind*g;wind.speed=w;wind.gust=g;const kw=1-Math.exp(-(dt||.001)*1.5);wind.x+=(dx/l*w-wind.x)*kw;wind.z+=(dz/l*w-wind.z)*kw;
  S.grip=grip(cur,wet,snow);S.vis=visibility(cur);S.sight=sightMeters(cur);S.hear=hearing(cur);
  push();show(T,c);scene.T=T;scene.sunY=sun.y;scene.hour=t.hour;scene.set=sunT.set;scene.month=cal.month;scene.date=cal.date;
  wild.update(dt,scene);if(dt>0){bolts.update(dt,scene);dustDevil(dt,c);sounds(dt);S.pl=(S.pl||0)-dt;if(S.pl<=0){S.pl=.25;places();warn()}net(dt)}};
 S.reload=()=>{const e=mem();wet=clamp(+e.wet||0);snow=clamp(+e.snow||0);name=NAMES.includes(st().weather)?st().weather:'clear';refreshDate();lastDay=st().time.day;lastHour=Math.floor(st().time.hour);frontDay=-1;loadFronts();region=null;town=null;snap=true;warned.clear();roped.clear()};
 S.store=()=>{const e=mem();e.wet=+wet.toFixed(3);e.snow=+snow.toFixed(3)};
 ctx.bus.on('state:loaded',S.reload);ctx.bus.on('hour',S.store);ctx.bus.on('weather',S.store);loadFronts();S.first=false;sunDirection(st().time.hour,decl,sun);push();return api},
 ready(){S.update(0)},update(dt){S.update(dt)}};
