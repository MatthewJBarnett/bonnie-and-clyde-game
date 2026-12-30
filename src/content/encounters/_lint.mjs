// node src/content/encounters/_lint.mjs   Walks every encounter the way the Unreal reader does and checks people against their routines. Prints problems only.
import fs from 'fs';import {LOC,regionAt} from '../../data/locations.js';import {IDS} from '../residents/_ids.js';
const dir=new URL('.',import.meta.url),load=async d=>{const out=[];for(const f of fs.readdirSync(d).sort())if(f.endsWith('.js')&&f[0]!=='_')out.push(...[].concat((await import(new URL(f,d))).default));return out};
const E=await load(dir),M=await load(new URL('../missions/',dir)),C=await load(new URL('../collectibles/',dir)),RES=Object.fromEntries((await load(new URL('../residents/',dir))).map(r=>[r.id,r]));
const ODD=['enc_in_the_water']; // she stays late on purpose
let bad=0;const err=(...a)=>{bad++;console.log(...a)};
const flags=new Set();const eff=e=>{for(const k in e?.flags||{})flags.add(k)};for(const m of [...E,...M]){eff(m.rewards);eff(m.rewards?.unlock);for(const s of m.stages){eff(s.onDone);for(const o of s.options||[])eff(o.effects)}}
const OK={where:'kind surface regions night near hours weather months'.split(' '),effects:'flags money sympathy fame heat opinion opinions places items unlock'.split(' '),place:'x z loc spawn dx dz dy snap side level layer indoor'.split(' '),
 item:'camera_film gold_watch vest red_beans pie coffee whiskey cigarettes jerky moonshine silverware necklace doctor_bag bandage spare_plates canned_beans road_map salve groceries brooch tyre_kit lockpick jerrycan cigar wire_cutters flowers chocolates wedding_ring apple flashlight sandwich blue_plate stethoscope fur_coat crowbar heirloom coca_cola'.split(' '),
 prop:'telephone_booth crate sandbags haystack fence_post sack water_trough lantern campfire barrel fence scarecrow sand_drift cattle_pen pump_organ cotton_scale lunch_pail'.split(' '),patch:'guarded boarded open priceFactor'.split(' '),weather:'clear cloudy rain storm fog heat snow duststorm'.split(' '),kind:'road town wild camp'.split(' ')};
const sub=(w,o,ok,what)=>{for(const k in o||{})if(!ok.includes(k))err(w,what,k)};
const effects=(w,e)=>{sub(w,e,OK.effects,'effect');for(const k in {...e?.opinion,...e?.opinions})if(!IDS[k])err(w,'resident',k);for(const k in e?.items||{})if(!OK.item.includes(k))err(w,'item',k);for(const k in e?.places||{}){if(!LOC[k])err(w,'place',k);sub(w,e.places[k],OK.patch,'patch')}};
const inHour=(r,h)=>r.from<=h&&h<r.to,dist=(a,b)=>Math.hypot(LOC[a].x-LOC[b].x,LOC[a].z-LOC[b].z);
for(const m of E){const w=m.id,W=m.where;sub(w,W,OK.where,'where');if(!OK.kind.includes(W.kind))err(w,'kind');for(const x of W.weather||[])if(!OK.weather.includes(x))err(w,'weather',x);
 for(const l of W.near||[]){if(!LOC[l]){err(w,'near',l);continue}if(W.regions&&!W.regions.includes(regionAt(LOC[l].x,LOC[l].z).id))err(w,l,'is in',regionAt(LOC[l].x,LOC[l].z).id)}
 for(const f in m.requires?.flags||{})if(!flags.has(f))err(w,'nobody sets',f);effects(w,m.rewards);if(m.spawn[0]?.at)err(w,'first spawn has a place');
 const all=[...m.spawn,...m.stages.flatMap(s=>[...(s.spawn||[]),...(s.waves||[]).flatMap(v=>v.spawn)])],seen=new Set(['player','partner']);
 const place=(p,i)=>{if(p&&typeof p==='object'){sub(w,p,OK.place,'position');if(p.spawn&&!seen.has(p.spawn))err(w,i,'not there yet:',p.spawn)}};
 const add=(l,i)=>{for(const s of l||[]){place(s.at,i);seen.add(s.key);for(let j=0;j<(s.count||0);j++)seen.add(s.key+'_'+j);if(s.type==='prop'&&!OK.prop.includes(s.prop))err(w,'prop',s.prop);
  if(s.resident){const r=RES[s.resident];if(!IDS[s.resident])err(w,'resident',s.resident);else if(i<0&&r&&W.near&&W.hours){const[a,b]=W.hours,H=[];for(let h=a;h!==b&&H.length<24;h=(h+1)%24)H.push(h);const town=x=>x==='home'?r.homeAt.loc:x==='work'?r.workAt.loc:x;
   const hit=H.filter(h=>r.routine.some(q=>inHour(q,h+.5)&&W.near.some(l=>dist(town(q.at),l)<500+(LOC[town(q.at)].radius||0)))).length;if(hit<H.length/2&&!ODD.includes(w))err(w,s.resident,'is usually elsewhere:',hit+'/'+H.length,'hours')}}}};
 add(m.spawn,-1);const known=k=>seen.has(k);const N=m.stages.length,lab={};m.stages.forEach((s,i)=>{if(s.type==='label'){if(lab[s.name]!==undefined)err(w,'label twice',s.name);lab[s.name]=i}});const next=m.stages.map((s,i)=>s.type==='jump'?[lab[s.to],...(s.if?[i+1]:[])]:s.type==='choice'?s.options.map(o=>o.goto?lab[o.goto]:i+1):[i+1]);
 // every branch on its own: actors must exist by the time they are used
 const visited=new Map(),walk=(i,have)=>{for(;;){if(i===undefined)return err(w,'jump to nowhere');if(i>=N)return;const key=[...have].sort().join();if((visited.get(i)||new Set()).has(key))return;visited.set(i,(visited.get(i)||new Set()).add(key));const s=m.stages[i];
  seen.clear();for(const k of have)seen.add(k);add(s.spawn,i);for(const v of s.waves||[])add(v.spawn,i);place(s.at,i);for(const p of [...(s.path||[]),...(s.checkpoints||[])])place(p,i);
  for(const k of [].concat(s.keys||[],s.key||[],s.detectors||[],s.ped||[],(s.failIf||[]).flatMap(f=>f.dead||f.vehicleDestroyed||f.distance?.key||[])))if(!known(k))err(w,i,s.type,'no actor',k);
  for(const [who] of [...(s.lines||[]),...(s.say||[])])if(!known(who)&&!/^[A-Z]/.test(who)&&!all.some(a=>a.name===who))err(w,i,'speaker',who);
  if(s.vehicle&&s.vehicle!=='any'&&!known(s.vehicle))err(w,i,'vehicle',s.vehicle);effects(w,s.onDone);for(const o of s.options||[])effects(w,o.effects);have=new Set(seen);const nx=next[i];if(nx.length===1){i=nx[0];continue}for(const j of nx)walk(j,have);return}};
 seen.clear();seen.add('player');seen.add('partner');add(m.spawn,-1);walk(0,new Set(seen));m.stages.forEach((s,i)=>{if(!visited.has(i)&&!['label','jump'].includes(s.type))err(w,i,'never reached')})}
const sets={},ids=new Set();for(const c of C){sets[c.set]=(sets[c.set]||0)+1;if(ids.has(c.id))err('collectible twice',c.id);ids.add(c.id);if(!c.title||!c.text)err(c.id,'text');sub(c.id,c,['id','set','title','text','at','reward'],'field');sub(c.id,c.at,OK.place,'position');effects(c.id,c.reward)}
const text=JSON.stringify([E,C]);for(const re of [/[\u2013\u2014]/g,/undefined/g,/\bOK\b/g])for(const m of text.matchAll(re))err('text',text.slice(m.index-30,m.index+30));
const count=(k,f)=>{const o={};for(const e of E)for(const v of [].concat(f(e)||'any'))o[v]=(o[v]||0)+1;console.log(k,JSON.stringify(o))};
if(process.argv.includes('-v')){count('regions',e=>e.where.regions);count('kind',e=>e.where.kind);count('night',e=>String(e.where.night));count('weather',e=>e.where.weather);count('months',e=>e.where.months);console.log('with a resident',E.filter(e=>JSON.stringify(e).includes('"resident"')).length,'with a choice',E.filter(e=>e.stages.some(s=>s.type==='choice')).length,'follow-ups',E.filter(e=>e.requires?.flags).length)}
console.log(E.length,'encounters',C.length,'collectibles',JSON.stringify(sets),bad?bad+' problems':'OK');process.exit(bad?1:0);
