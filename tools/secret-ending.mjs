// The fourth ending: can it be reached, and is it rare?   node tools/secret-ending.mjs [--runs=100000] [--quiet]
// The conditions are read from the missions themselves (the jumps before the label no_knock in st_32_black_lake), so this list cannot go stale. SPOILERS. Reasons: docs/STORY_SECRET.md.
// check() is also called by tools/lint-missions.mjs, which fails if no road leads to the ending, or if a player who answers at random gets there in 2% of games or more.
import fs from 'fs';import path from 'path';import {pathToFileURL} from 'url';
const DIR=path.resolve(import.meta.dirname,'../src/content/missions'),LIMIT=.02,GOAL='st_nobody',CHECK='st_32_black_lake',DOOR='no_knock';
export async function story(){const all=[];for(const f of fs.readdirSync(DIR).sort())if(f.startsWith('story_'))all.push(...(await import(pathToFileURL(path.join(DIR,f)))).default);return all}
// [[a,b],[c]] means (a or b) and c. never: flags that shut the door.
export function conditions(M){const S=M.find(m=>m.id===CHECK).stages,end=S.findIndex(s=>s.type==='label'&&s.name===DOOR);let i=S.findIndex(s=>s.type==='jump'&&s.to==='gate_1');const need=[],never=[];let or=[];
 for(;i<end;i++){const s=S[i];if(s.type==='label'){need.push(or);or=[]}else if(s.type!=='jump')break;else if(s.to===DOOR){if(s.if)never.push(s.if.flag)}else or.push(s.if.flag)}return{need,never}}
export const holds=(c,F)=>c.need.every(o=>o.some(k=>F[k]))&&!c.never.some(k=>F[k]);
// What the player has been told, in passing, before the last chance to act on it. Two each at least. The words are looked up, so a hint that is edited away is noticed.
export const HINTS={
 st_kind_waitress:[['st_01_hot_chocolate','You never know which of them is going to be somebody'],['st_01_hot_chocolate',"I don't forget a cup of coffee"]],
 st_told_emma:[['st_10_red_beans',"I'd sooner have it than wonder"],['st_10_red_beans',"It isn't a tap"],['st_31_trails_end','She has never said another word about Houston']],
 st_returned_rattle:[['st_11_christmas_boy',"She'll look in the same drawer every day"],['st_11_christmas_boy','If a thing can go one way it can go the other']],
 st_blanche_told:[['st_13_full_pardon',"I'd owe it to her as long as I lived"],['st_23_dexfield_park','I just want you to know that I remember it'],['st_24_cumies_birthday',"There's a line in it for you, Bonnie"]],
 st_burned_negatives:[['st_15_the_cigar',"Somebody ought to be able to say she wasn't there"],['st_17_developed',"know you across a shop counter in ten years' time"],['st_17_developed',"Known, or let alone? You'll only get the one"]],
 st_undertaker_paid:[['st_18_undertaker','if a family asks me to keep the lid down, I keep it down'],['st_18_undertaker','He gets the last word on everybody']],
 st_cory_gentle:[['st_19_wellington',"I'll say how we were treated"],['st_19_wellington','That goes for me']],
 st_henry_welcomed:[['st_26_the_door',"My mama'll want to know"],['st_26_the_door','I never even said who I was']],
 st_hat_off:[['st_30_mud','He knew every one of their children by name'],['st_30_mud','Slower than that']],
 st_warned_clyde:[['st_09_cotton_rows','You never told me.'],['st_32_black_lake','A thing like that wants two']],
 st_hamer_knew:[['st_28_the_quiet_man','stay a long way back'],['st_28_the_quiet_man','What do they drive?']],
 st_took_decoy:[['st_28_the_quiet_man','What do they drive?'],['st_31_trails_end',"Here's one he hasn't got written down"],['st_31_trails_end',"they'll be out by the laundry van"]]};
const rng=seed=>()=>{seed=seed+0x6d2b79f5|0;let t=Math.imul(seed^seed>>>15,1|seed);t=t+Math.imul(t^t>>>7,61|t)^t;return((t^t>>>14)>>>0)/4294967296};
// One game. pick(stage,flags) gives the option; lose(stage) says whether a task that may be lost is lost. Tasks without onFail or failGoto are tried again until they work.
export function play(M,pick,lose){const F={},done=new Set();let moved=true,trail=[];while(moved){moved=false;for(const m of M){if(done.has(m.id)||!(m.requires.missions||[]).every(q=>done.has(q))||!Object.entries(m.requires.flags||{}).every(([k,v])=>!!F[k]===!!v))continue;
  const S=m.stages,lab=m._lab||=new Map(S.map((s,i)=>[s,i]).filter(([s])=>s.type==='label').map(([s,i])=>[s.name,i]));let i=0,n=0;while(i<S.length&&n++<900){const s=S[i];
   if(s.type==='jump'){i=!s.if||F[s.if.flag]?lab.get(s.to):i+1;continue}
   if(s.type==='choice'){const o=pick(s,F,m);Object.assign(F,o.effects?.flags);trail.push([m.id,s,o]);i=o.goto?lab.get(o.goto):i+1;continue}
   if((s.onFail||s.failGoto)&&lose(s,m)){Object.assign(F,s.onFail?.flags);i=s.failGoto?lab.get(s.failGoto):i+1;continue}
   Object.assign(F,s.onDone?.flags);i++}
  Object.assign(F,m.rewards?.unlock?.flags);done.add(m.id);moved=true}}return{F,done,trail}}
export async function check({runs=20000}={}){const M=await story(),c=conditions(M),bad=[],R=rng(1934),any=s=>s.options[Math.floor(R()*s.options.length)];
 // somebody who knows: takes every option that sets a wanted flag, never one that sets an unwanted one, and finds the way through the last chapters by trying
 const want=new Set([...c.need.flat(),'st_way_out','st_walked_past',GOAL]),shut=new Set(c.never);
 const good=(s)=>{const f=o=>Object.entries(o.effects?.flags||{}).reduce((n,[k,v])=>n+(want.has(k)?(v?2:-3):0)-(shut.has(k)&&v?3:0),0);return [...s.options].sort((a,b)=>f(b)-f(a))[0]};
 let road=null;for(let t=0;t<4000&&!road;t++){const g=play(M,s=>{const f=o=>Object.keys(o.effects?.flags||{}).some(k=>want.has(k)||shut.has(k));return s.options.some(f)?good(s):any(s)},()=>false);if(g.F[GOAL])road=g}
 if(!c.need.length)bad.push('secret ending: no conditions found in '+CHECK);
 if(!road)bad.push('secret ending: no road leads to it');
 const order=new Map(M.map((m,i)=>[m.id,i]));for(const o of [...c.need,...c.never.map(k=>[k])]){const H=HINTS[o[0]]||[];if(H.length<2)bad.push('secret ending: fewer than two hints for '+o[0]);
  let last=-1;M.forEach((m,i)=>m.stages.forEach((s,j)=>{if([...(s.options||[]).map(x=>x.effects),s.onFail].some(e=>o.some(k=>e?.flags?.[k])))last=i*1000+j}));for(const[id,words]of H){const m=M[order.get(id)],j=m?m.stages.findIndex(s=>JSON.stringify(s).includes(JSON.stringify(words).slice(1,-1))):-1;if(j<0)bad.push(`secret ending: hint for ${o[0]} is gone from ${id}: ${words}`);else if(order.get(id)*1000+j>last)bad.push(`secret ending: hint for ${o[0]} comes too late: ${words}`)}}
 const normal=play(M,any,()=>false);if(!normal.F.st_story_complete)bad.push('secret ending: an ordinary game does not end');
 const tally=(pick,lose,n)=>{let open=0,won=0,stuck=0;const each=[...c.need,...c.never.map(k=>'!'+k)].map(()=>0);for(let i=0;i<n;i++){const{F}=play(M,pick,lose);if(!F.st_story_complete)stuck++;if(holds(c,F))open++;if(F[GOAL])won++;[...c.need.map(o=>o.some(k=>F[k])),...c.never.map(k=>!F[k])].forEach((v,j)=>each[j]+=v)}return{open:open/n,won:won/n,stuck,each:each.map(v=>v/n)}};
 const random=tally(any,()=>R()<.35,runs);if(random.stuck)bad.push(`secret ending: ${random.stuck} of ${runs} random games never reach an ending`);if(random.open>=LIMIT||random.won>=LIMIT)bad.push(`secret ending: too easy, ${(100*random.won).toFixed(2)}% of random games`);
 return{M,c,bad,road,random,tally,any,R,want,shut}}
if(process.argv[1]&&pathToFileURL(process.argv[1]).href===import.meta.url){const runs=+(process.argv.find(a=>a.startsWith('--runs='))?.slice(7)||100000),{M,c,bad,road,random,tally,any,R,want,shut}=await check({runs}),pc=v=>(100*v).toFixed(3)+'%';
 const by=k=>M.flatMap(m=>m.stages.flatMap(s=>[...(s.options||[]).filter(o=>o.effects?.flags?.[k]).map(o=>`${m.id}: ${o.text}`),...(s.onFail?.flags?.[k]?[`${m.id}: when this is lost: ${s.objective}`]:[])]));
 if(!process.argv.includes('--quiet')){console.log('All of these, and chance of each in a random game:');[...c.need.map(o=>['',o]),...c.never.map(k=>['NOT ',[k]])].forEach(([w,o],i)=>{console.log(`${String(i+1).padStart(2)}. ${w}${o.join(' or ')}  ${pc(random.each[i])}`);for(const k of o)for(const l of by(k))console.log('      '+l)})}
 // people who play well but do not know: always the most sympathetic answer, and few mistakes
 const nice=(s)=>{const v=o=>(o.effects?.sympathy||0),top=Math.max(...s.options.map(v)),L=s.options.filter(o=>v(o)===top);return L[Math.floor(R()*L.length)]},kind=tally(nice,()=>R()<.2,Math.min(runs,40000));
 // people who listen: when a hinted choice comes up they follow the hint h of the time, otherwise they answer by sympathy
 const f=o=>Object.entries(o.effects?.flags||{}).reduce((n,[k,v])=>n+(want.has(k)?(v?2:-3):0)-(shut.has(k)&&v?3:0),0),ear=h=>s=>{const v=s.options.map(f);if(v.some(x=>x!==v[0])&&R()<h){const top=Math.max(...v),L=s.options.filter((o,i)=>v[i]===top);return L[Math.floor(R()*L.length)]}return nice(s)};
 for(const[h,l]of[[.8,.15],[.9,.15],[.95,.1]]){const a=tally(ear(h),()=>R()<l,20000);console.log(`listens to ${100*h}% of the hints, loses ${100*l}% of losable tasks: door opens ${pc(a.open)}, ending ${pc(a.won)}, at least once in two games ${pc(1-(1-a.won)**2)}`)}
 console.log(`\nrandom answers, 35% of losable tasks lost: door opens ${pc(random.open)}, ending ${pc(random.won)} of ${runs} games\nthe most sympathetic answer every time, 20% lost: door opens ${pc(kind.open)}, ending ${pc(kind.won)}`);
 console.log('a road exists: '+(road?`yes, ${road.done.size} chapters, ${road.trail.length} choices`:'NO'));for(const b of bad)console.log('ERR ',b);process.exit(bad.length?1:0)}
