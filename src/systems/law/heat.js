import {regionAt,REGIONS} from '../../data/locations.js';
import {clamp,V,d2,isLaw,pick,xz} from './util.js';
import {STAR_NAMES} from './kinds.js';
const A=V(),B=V();
// Heat, who has been seen by whom, what they are looking for, the search, and state lines.
export function createHeat(S){
 const {ctx}=S,f=()=>S.f;let scanI=0,scanT=0,regT=0,lineT=0,civT=0,announced=0,zoneId=0;const zoneOut={pos:V(),radius:0,progress:0,id:0};
 S.suspects=new Map();S.regionName=id=>REGIONS.find(r=>r.id===id)?.name||id;
 const night=()=>ctx.sys.environment?.isNight??(ctx.state.time.hour<6||ctx.state.time.hour>19.5);
 S.night=night;
 // Everybody the law could chase: every human player anywhere, and an AI partner who is close to one.
 S.party=()=>{const P=ctx.sys.player,raw=ctx.sys.multiplayer?.players?.()||null,out=S._party||=[];out.length=0;const add=q=>{const e=q?.entity||q;if(e?.pos&&!e.removed&&e.kind==='ped'&&!out.includes(e))out.push(e)};
  if(Array.isArray(raw)&&raw.length)raw.forEach(add);else if(P?.entity)add(P.entity);for(const e of ctx.entities.all.values())if(e.kind==='ped'&&e.tags.has('player'))add(e);
  const n=out.length;const mates=P?.partners||[P?.partner];for(const m of mates){const e=m?.entity||m;if(e?.pos&&!e.removed&&!out.includes(e))for(let i=0;i<n;i++)if(d2(out[i].pos,e.pos)<80){add(e);break}}return out};
 S.isOurs=e=>!!e&&(e.kind==='ped'||e.kind==='player')&&(e.faction==='player'||e.faction==='gang'||e.tags?.has('player')||e.tags?.has('partner'));
 S.isHuman=e=>!!e&&(e.tags?.has('player')||e===ctx.sys.player?.entity);
 S.carOf=e=>e?.data?.vehicle&&!e.data.vehicle.removed?e.data.vehicle:e===ctx.sys.player?.entity?ctx.sys.player.inVehicle||null:null;
 const suspect=e=>{let s=S.suspects.get(e.id);if(!s)S.suspects.set(e.id,s={e,id:e.id,seen:false,seenT:-1e9,recog:0,last:e.pos.clone(),vel:V(),car:null,by:null,firstT:0,known:0});s.e=e;return s};
 S.suspect=suspect;
 // ---- description: what the bulletin says
 const desc=()=>f().desc||={cars:[],outfits:{},masked:false};
 const outfitOf=e=>ctx.state.player.outfit?.[e.data?.preset||e.id]||e.data?.outfit||'default';
 const carKey=v=>({id:v.id,model:v.data.model,color:v.data.color,plate:v.data.plate});
 S.describe=(e,strong)=>{const D=desc(),v=S.carOf(e);if(v){const k=D.cars.find(c=>c.id===v.id||c.plate===v.data.plate);if(!k){D.cars.unshift(carKey(v));if(D.cars.length>4)D.cars.length=4;if(D.cars.length>1)S.say(null,`Now seen in a ${v.data.name||'motor car'}, plate ${v.data.plate}.`)}else Object.assign(k,carKey(v))}
  if(!v||strong)D.outfits[e.data?.preset||e.id]=outfitOf(e)};
 // 0..1: how well this person fits the bulletin right now
 S.match=e=>{const D=desc(),v=S.carOf(e);let k=.12;if(v){for(const c of D.cars){let m=0;if(c.model===v.data.model)m+=.4;if(c.color===v.data.color)m+=.3;if(c.plate===v.data.plate)m+=.45;if(m>k)k=m}k=Math.min(1,k);if(k<.5&&v.data.model==='bus')k*=.7}
  else{const o=D.outfits[e.data?.preset||e.id];k=o==null?.4:o===outfitOf(e)?1:.28;if(e===ctx.sys.player?.entity&&ctx.sys.player.isMasked)k=Math.max(k,.85)}return k};
 S.visOf=e=>{const P=ctx.sys.player;if(e===P?.entity&&Number.isFinite(P.visibility))return P.visibility;let v=night()?.5:1;const E=ctx.sys.environment?.visibility;if(Number.isFinite(E))v*=clamp(E,.3,1);if(S.carOf(e))return v*.9;if(e.data?.net?.crouch||e.data?.crouch)v*=.6;return v*.9};
 const see=(o,s,now)=>{const e=s.e,d=d2(o.pos,e.pos),v=S.visOf(e),hot=now-s.seenT<4,car=S.carOf(e);let R=(car?150:92)*(.28+.72*v)*(hot?1.35:1);if(d>R)return false;
  if(d>5&&!hot){const f=(Math.sin(o.heading)*(e.pos.x-o.pos.x)+Math.cos(o.heading)*(e.pos.z-o.pos.z))/d;if(f<(S.heat>=1?-.15:.25))return false}
  if(d<1.5)return true;A.set(o.pos.x,o.pos.y+1.62,o.pos.z);if(o.data?.vehicle)A.y=o.pos.y+1.25;const low=e.data?.crouch||e.data?.net?.crouch||(e===ctx.sys.player?.entity&&ctx.sys.player.crouching);B.set(e.pos.x,e.pos.y+(car?1.25:low?.85:1.45),e.pos.z);
  const ov=o.data?.vehicle;return ctx.sys.physics.lineOfSight(A,B,q=>q.kind!=='vehicle'?q.kind==='ped'||q.kind==='animal'||q.kind==='pickup':q===ov||q===car)!==false};
 S.canSee=(o,e)=>see(o,suspect(e),ctx.elapsed);
 // ---- observers
 const obs=[];function gather(party){obs.length=0;for(const u of S.officers)if(u.e.alive&&!u.e.removed)obs.push(u.e);for(const p of party)for(const e of ctx.entities.near(p.pos.x,p.pos.z,110,'ped'))if(isLaw(e)&&e.alive&&!e.data.lawKind&&!obs.includes(e)&&!S.isOurs(e))obs.push(e)}
 function scan(dt){const now=ctx.elapsed;if((scanT-=dt)<=0){scanT=.5;gather(S.party());for(const [id,s]of S.suspects)if(s.e.removed||!S._party.includes(s.e))S.suspects.delete(id);for(const e of S._party)suspect(e)}
  if(!obs.length||!S.suspects.size)return;const list=[...S.suspects.values()],n=Math.min(obs.length,6),step=dt*Math.max(1,obs.length/n);
  for(let i=0;i<n;i++){const o=obs[scanI++%obs.length];if(!o.alive||o.removed)continue;for(const s of list){const e=s.e;if(!e.alive)continue;const mem=o.data.lawSees||=({});if(!see(o,s,now)){mem[s.id]=0;continue}
    const d=d2(o.pos,e.pos),k=S.match(e),hot=now-s.seenT<5&&S.heat>=1;let known=hot;
    if(!known&&!S.disabled){const mild=S.heat>=1||o.data.hunter?1:Math.min(1,(f().regions[S.jurisdiction]?.heat||0)*.22+clamp((ctx.state.fame-35)/160,0,.35));const armed=S.now-S.lastShot<4;
     s.recog=Math.min(1.2,s.recog+step*k*mild*(armed?3:1)*clamp(1.9-d/42,.12,1.9)*(.45+.16*S.heat)*(S.heat>=1&&d<14?1.7:1));if(s.recog>=1)known=true}
    if(known){mem[s.id]=now;if(S.heat<1&&!S.disabled&&o.data.hunter)S.hunter.tripped(o,e);if(S.heat<1&&!S.disabled){S.crime('suspicion',{pos:e.pos.clone(),severity:1.6,witnesses:[o],by:e,recognised:true});S.bark(o,pick(['That\'s them from the papers!','I know that face. Hold it!']))}
     spot(s,o,now)}else mem[s.id]=0}}
  for(const s of list)if(now-s.seenT>1&&s.recog>0)s.recog=Math.max(0,s.recog-dt*.06)}
 function spot(s,o,now){if(S.heat<1)return;const e=s.e;if(now-s.seenT>6)s.firstT=now;if(!s.seen&&S.search){S.search=null;ctx.bus.emit('law:spotted',{id:e.id,pos:e.pos.clone(),by:o?.id});if(now-announced>5){announced=now;if(o)S.bark(o,pick(['There they go!','I see \'em!','Over yonder!']))}}
  s.seenT=now;s.seen=true;s.recog=1;s.by=o;s.last.copy(e.pos);const v=S.carOf(e);s.vel.copy(v?v.vel:e.vel);s.car=v;S.describe(e,!v);S.hunter?.sighting?.(e)}
 S.spot=(e,o)=>spot(suspect(e),o||null,ctx.elapsed);
 // ---- heat value
 S.emitHeat=prev=>{if(Math.abs(prev-S.heat)<.001)return;ctx.bus.emit('heat:changed',{heat:S.heat,prev})};
 S.setHeat=(n,o={})=>{const prev=S.heat;n=clamp(+n||0,0,5);if(n>0&&n<1&&n<prev)n=0;if(n===prev)return n;S.heat=n;f().heat=+n.toFixed(2);
  if(prev<1&&n>=1){S.startT=S.now;S.stats.pursuits++;S.dispatchAt=S.now+(o.delay??4);if(!S.search)for(const e of S.party()){const s=suspect(e);if(!s.seen){s.last.copy(o.pos||e.pos)}}if(!S.suspects.size||![...S.suspects.values()].some(s=>s.seen))beginSearch(o.pos)}
  if(Math.floor(n)>Math.floor(prev)&&n>=1&&!o.quiet)S.say('Dispatcher',o.say||pick([`All cars. ${STAR_NAMES[Math.floor(n)][0].toUpperCase()+STAR_NAMES[Math.floor(n)].slice(1)} called out.`,`Calling ${STAR_NAMES[Math.floor(n)]}. Armed and dangerous.`]));
  if(n>0)remember(n);S.emitHeat(prev);if(n<=0&&prev>0){finishChase(o);ctx.bus.emit('heat:cleared',{evaded:!!o.evaded,peak:S.peak});S.peak=0}S.peak=Math.max(S.peak,n);S.netDirty=true;return n};
 const remember=n=>{const r=f().regions[S.jurisdiction]||={heat:0,day:0};r.heat=Math.max(r.heat,n);r.day=S.day()};
 S.day=()=>{const e=ctx.sys.environment;return(e?.day??ctx.state.time.day)+((e?.hour??ctx.state.time.hour)||0)/24};
 function finishChase(o){S.search=null;S.lethal=false;S.surrendered.clear();S.tally={};for(const s of S.suspects.values()){s.seen=false;s.recog=0;s.seenT=-1e9}if(o.evaded){S.stats.escapes++;f().record.escapes++;S.say(null,'You lost them.');ctx.sys.profile?.stat?.('escapes',1);ctx.state.fame=Math.min(100,(ctx.state.fame||0)+Math.floor(S.peak*.5))}S.director.standDown()}
 S.clearHeat=(o={})=>{S.cases?.clear();if(S.heat>0)S.setHeat(0,o);else S.director?.standDown();if(!o.evaded){f().desc=null;for(const k in f().regions)f().regions[k].heat*=.5}};
 S.setHeatAtLeast=(n,o)=>{if(S.heat<n)S.setHeat(n,o)};
 // ---- search
 function beginSearch(pos){const L=[...S.suspects.values()];S.search={t:0,need:0,zones:L.length?L.map(s=>({id:s.id,pos:(pos||s.last).clone(),r:55+S.heat*16,max:s.car?210+S.heat*62:105+S.heat*34,vx:s.car?clamp(s.vel.x,-18,18):0,vz:s.car?clamp(s.vel.z,-18,18):0,d:0})):pos?[{id:'?',pos:pos.clone(),r:70,max:180,vx:0,vz:0,d:0}]:[]};zoneId++;merge()}
 S.beginSearch=beginSearch;S.moveSearch=(pos,r=60)=>{if(!S.search)return beginSearch(pos);const z=S.search.zones[0];if(z){z.pos.copy(pos);z.r=r;z.d=0;z.vx=z.vz=0;S.search.t*=.55;S.search.id=++zoneId}};
 const merge=()=>{const Z=S.search.zones;for(let i=0;i<Z.length;i++)for(let j=Z.length-1;j>i;j--)if(d2(Z[i].pos,Z[j].pos)<60)Z.splice(j,1)};
 function searching(dt){const now=ctx.elapsed;let any=false;for(const s of S.suspects.values()){if(now-s.seenT>1.6)s.seen=false;if(s.seen)any=true}
  if(any){S.search=null;return}if(!S.search)beginSearch();const Q=S.search;Q.need=13+S.heat*11;let inside=false,rate=1;for(const z of Q.zones){if(z.d<7){z.pos.x+=z.vx*dt*.5;z.pos.z+=z.vz*dt*.5;z.d+=dt}z.r=Math.min(z.max,z.r+(z.max>200?9:4)*dt)}
  for(const s of S.suspects.values()){for(const z of Q.zones)if(d2(z.pos,s.e.pos)<z.r)inside=true;if(s.e.alive&&S.match(s.e)<.45)rate=Math.max(rate,1.7)}Q.inside=inside;if(S.officersNear(38))rate*=.2;
  Q.t+=dt*rate*(inside?.32:1)*(night()?1.2:1);if(Q.t>=Q.need){const h=S.heat;S.setHeat(0,{evaded:true});(f().regions[S.jurisdiction]||={heat:0,day:0}).heat=h;f().regions[S.jurisdiction].day=S.day()}
  else if((civT-=dt)<0){civT=7;S.cases?.sighting()}}
 S.zoneInfo=()=>{const Q=S.search;if(!Q||!Q.zones.length)return null;const e=ctx.sys.player?.entity;let z=Q.zones[0];if(e)for(const q of Q.zones)if(d2(q.pos,e.pos)-q.r<d2(z.pos,e.pos)-z.r)z=q;zoneOut.pos.copy(z.pos);zoneOut.radius=z.r;zoneOut.progress=clamp(Q.t/(Q.need||1),0,1);zoneOut.inside=!!Q.inside;zoneOut.id=zoneId;return zoneOut};
 // ---- state lines
 S.federalHeat=()=>{const n=f().fed;return n>=85?3:n>=55?2:n>=30?1:0};
 function lines(dt){if((regT-=dt)>0)return;regT=.4;const e=S.primary();if(!e)return;const r=regionAt(e.pos.x,e.pos.z).id;if(!S.jurisdiction){S.jurisdiction=r;return}if(r===S.jurisdiction){lineT=0;return}if((lineT+=.4)<1.1)return;lineT=0;
  const from=S.jurisdiction,F=f(),h=S.heat;const back=F.regions[r];if(h>=1){(F.regions[from]||={heat:0,day:0}).heat=h;F.regions[from].day=S.day()}S.jurisdiction=r;const v=S.carOf(e);if(v?.data?.stolen&&h>=1&&!v.data.dyer){v.data.dyer=true;S.addFed(4,'Stolen car driven over a state line (Dyer Act)')}
  ctx.bus.emit('law:jurisdiction',{region:r,from,heat:h});if(h>=1&&!S.disabled){const fed=Math.min(h,S.federalHeat());S.director.stateLine(from,r);S.stats.crossings++;S.hunter?.note('crossing',{from,to:r});S.say(null,fed?`Across the ${S.regionName(r)} line. ${S.regionName(from)} law turns back, the federal men do not.`:`Across the ${S.regionName(r)} line. ${S.regionName(from)} law has to turn back.`);
    if(fed>=1)S.setHeat(fed,{quiet:true});else{const keep=F.regions[from].heat;S.setHeat(0,{line:true});F.regions[from].heat=keep;F.desc=null}}
  else if(back&&back.heat>=1.5&&S.day()-back.day<6&&!S.disabled)S.say(null,`${S.regionName(r)} remembers you. Keep your head down.`)}
 S.addFed=(n,why)=>{const F=f(),a=S.federalHeat();F.fed=clamp(F.fed+n,0,100);if(S.federalHeat()>a)S.say(null,'Washington has opened a file on you. State lines will help less now.');ctx.bus.emit('law:federal',{level:F.fed,reason:why})};
 S.primary=()=>{const P=ctx.sys.player?.entity;return P&&!P.removed?P:S.party()[0]||null};
 let decT=0;function memory(dt){if((decT-=dt)>0)return;decT=6;const F=f(),now=S.day(),dd=clamp(now-(F.lastDay??now),0,30);F.lastDay=now;if(!dd)return;for(const k in F.regions){const r=F.regions[k];r.heat=Math.max(0,r.heat-dd*.55);if(!r.heat)delete F.regions[k]}F.fed=Math.max(0,F.fed-dd*.35);if(F.desc&&S.heat<1&&(F.desc.age=(F.desc.age||0)+dd)>4)F.desc=null}
 // long, bloody chases bring more men
 function escalate(dt){if(S.heat<1||S.search||S.disabled)return;const n=S.lethal?.0085:.003;if(S.heat<4.99&&(S.heat%1<.97||S.now-S.startT>40)){const h=Math.min(5,S.heat+n*dt);if(Math.floor(h)>Math.floor(S.heat)&&S.now-S.startT<50)return;if(Math.floor(h)>Math.floor(S.heat))S.setHeat(h);else S.heat=h}}
 return{scan,searching,lines,memory,escalate,update(dt){scan(dt);if(S.heat>=1&&!S.disabled){searching(dt);escalate(dt)}lines(dt);memory(dt)}}}
