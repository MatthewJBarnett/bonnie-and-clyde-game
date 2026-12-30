import DEFAULTS from './defaults.js';
import {parseRow,strHash,clamp} from './util.js';
// Turns loose resident data (content files, defaults) into one strict shape.
const key=n=>String(n||'').toLowerCase().replace(/\b(mr|mrs|miss|dr|doc|sgt|capt|captain|chief|sheriff|warden|pastor|brother|sister|granny|big)\b\.?/g,'').replace(/[^a-z]/g,'');
// How strongly each trait word pulls on the numbers that decisions use.
const TRAITS={loyal:{loyal:.8},gossip:{gossip:.8},talkative:{gossip:.6},nosy:{gossip:.4,nosy:.8},greedy:{greedy:.8},lawful:{lawful:.8},honest:{lawful:.45},brave:{brave:.75},timid:{brave:-.4},coward:{brave:-.5},poor:{need:.75},desperate:{need:.95,greedy:.2},rich:{need:-.5},kind:{kind:.7},proud:{proud:.6},pious:{lawful:.2,kind:.2,pious:.8},bitter:{lawful:-.3,bitter:.7},stubborn:{proud:.4,brave:.2},secretive:{gossip:-.4,loyal:.3},crooked:{lawful:-.5,greedy:.4},drunk:{gossip:.4,need:.2},superstitious:{pious:.4},generous:{kind:.6,greedy:-.3},cautious:{brave:-.2,gossip:-.2}};
const KEYS=['loyal','gossip','greedy','lawful','brave','need','kind','proud','nosy','pious','bitter'],BASE={loyal:.3,gossip:.35,greedy:.25,lawful:.4,brave:.4,need:.35,kind:.4,proud:.3,nosy:.3,pious:.2,bitter:.1};
function traits(t){const o={...BASE};const words=Array.isArray(t)?t:t&&typeof t==='object'?null:t?String(t).split(/[ ,]+/):[];
 if(words)for(const w of words){const d=TRAITS[String(w).toLowerCase()];if(d)for(const k in d)o[k]=d[k]<0?Math.max(0,o[k]+d[k]):Math.max(o[k],d[k])}else for(const k in t){const v=+t[k];if(!Number.isFinite(v))continue;const d=TRAITS[k];if(KEYS.includes(k))o[k]=clamp(v>1?v/100:v,0,1);else if(d)for(const q in d)o[q]=clamp(o[q]+d[q]*(v>1?v/100:v),0,1)}
 o.words=words||Object.keys(t);return o}
function relations(r){const o={};const put=(id,v)=>{if(!id)return;if(typeof v==='number')o[id]={kind:'knows',feel:v};else if(typeof v==='string')o[id]={kind:v,feel:/enem|hate|rival|fear|owes|feud/.test(v)?-40:/wife|husband|mother|father|son|daughter|sister|brother|partner/.test(v)?80:35};else o[id]={kind:v.kind||v.type||'knows',feel:Number.isFinite(v.feel)?v.feel:Number.isFinite(v.value)?v.value:Number.isFinite(v.opinion)?v.opinion:/enem|hate|rival/.test(v.kind||v.type||'')?-40:35}};
 if(Array.isArray(r))for(const v of r)typeof v==='string'?put(v,30):put(v.id||v.to||v.with||v.who,v);else for(const id in r||{})put(id,r[id]);return o}
const barks=b=>Array.isArray(b)?{greet:b.map(x=>typeof x==='string'?x:x.text).filter(Boolean)}:Object.fromEntries(Object.entries(b||{}).map(([k,v])=>[k,(Array.isArray(v)?v:[v]).map(x=>typeof x==='string'?x:x?.text).filter(Boolean)]));
function secrets(s,id){return(Array.isArray(s)?s:s?[s]:[]).map((x,i)=>typeof x==='string'?{id:id+'_s'+i,kind:'lore',text:x}:{...x,id:x.id||id+'_s'+i,kind:x.kind||x.type||(x.money?'stash':x.about?'blackmail':(x.loc||x.at||x.location||x.locationId)?'robbery':'lore'),loc:x.loc||x.location||x.locationId||(typeof x.at==='string'?x.at:null),text:x.text||x.line||''}).filter(x=>x.text)}
const favours=f=>(Array.isArray(f)?f:f?[f]:[]).filter(x=>x&&typeof x==='object'&&(x.item||x.to||x.amount)).map((x,i)=>({count:1,...x,i,kind:x.kind||(x.item?'item':x.to?'letter':'money')}));
const PRESETS=new Set('clyde bonnie wd_jones buck blanche raymond henry_methvin hamer deputy ranger banker farmer worker woman_town man_town drifter guard doctor preacher waitress hobo moonshiner gangster'.split(' '));
const WOMEN=/^(ada|ava|bessie|bonnie|cumie|dot|emma|granny|hattie|ida|irene|ivy|june|lila|lucille|lupe|mae|nell|odessa|opal|pearl|rosa|ruby|clara|edna|mabel|viola|sister|mrs|miss|ma)\b/i;

export function buildRoster(ctx){
 const list=[],byId=new Map(),alias=new Map(),problems=[];const content=(ctx.content.residents||[]).filter(r=>r&&(r.id||r.name));
 const byName=new Map(content.map(r=>[key(r.name),r])),merged=content.map(r=>({...r}));
 for(const d of DEFAULTS){const c=merged.find(r=>r.id===d.id)||(byName.get(key(d.name))&&merged.find(r=>r.id===byName.get(key(d.name)).id));if(!c){merged.push(d);continue}if(c.id!==d.id)alias.set(d.id,c.id);for(const k in d)if(c[k]==null)c[k]=d[k]}
 for(const r of merged){const id=r.id||key(r.name);if(byId.has(id)){problems.push('duplicate resident '+id);continue}
  const look=r.preset||(typeof r.look==='string'?r.look:r.look?.preset)||'man_town',first=String(r.name||id);const rows=(r.routine||[]).map(parseRow).filter(Boolean);
  const o={id,name:r.name||id,preset:PRESETS.has(look)||ctx.sys.cast?.has?.(look)?look:'man_town',look:typeof r.look==='object'?r.look:null,role:r.role||look,gender:r.gender||r.look?.gender||(/woman|waitress/.test(look)||WOMEN.test(first.replace(/^(Dr|Doc|Mr)\.? /,''))?'f':'m'),age:r.age||40,
   home:r.home??r.work??null,work:r.work??r.home??null,routine:rows,rel:relations(r.relations),t:traits(r.traits),barks:barks(r.barks),secrets:secrets(r.secrets,id),favours:favours(r.favour||r.favours||r.favor||r.favors),
   essential:!!r.essential,offstage:!!r.offstage,base:r.base??r.opinion??null,family:r.family||[],heals:!!r.heals||/doctor|nurse/.test((r.role||'')+look),wealth:r.wealth||0,price:r.price||0,bio:r.bio||r.about||'',outfit:r.outfit||r.look?.outfit||null,weapon:r.weapon,seed:strHash(id),src:r};
  if(o.wealth)o.t.need=0;if(!o.home&&!rows.length){problems.push(`resident ${id} has no home and no routine`);continue}list.push(o);byId.set(id,o)}
 for(const o of list){const m={};for(const k in o.rel)m[alias.get(k)||k]=o.rel[k];o.rel=m;for(const f of o.favours)if(f.to)f.to=alias.get(f.to)||f.to}
 return{list,byId,alias,problems,find:id=>byId.get(id)||byId.get(alias.get(id))||null}}
