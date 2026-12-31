// What a player's hands do in a mission: every stage with seconds of talk, and what is wrong with the rhythm.
//   node tools/mission-hands.mjs st_01 [--quiet]     quiet: only the findings
// Talk without play longer than 40 s, the same kind of task twice in a row, tasks without an objective, time limits. Jumps are not followed: branches are listed one after the other and talk is counted per branch.
import fs from 'fs';import path from 'path';
const D=JSON.parse(fs.readFileSync(path.resolve(import.meta.dirname,'../unreal/BonnieClyde/Content/Data/missions.json'))),want=process.argv.slice(2).find(a=>a[0]!=='-')||'st_0',quiet=process.argv.includes('--quiet');
const sec=t=>Math.min(9,Math.max(1.6,.8+.058*t.length)),WATCH=new Set(['cutscene','dialogue','ending','photo_card']),NONE=new Set(['jump','label','swap','switch']);
const lines=s=>{const out=[];const add=l=>{if(Array.isArray(l)&&typeof l[1]==='string')out.push(l)};for(const q of s.shots||[])for(const l of q.lines||q.say||[])add(l);for(const l of s.lines||s.say||[])add(l);return out};
const drop=new Set(['type','objective','lines','say','shots','spawn','despawn','onDone','music','id','label','if','goto','options','prompt','onFail','failText','weather','hour','light','cam']);
for(const m of Object.values(D.missions||D)){if(!m.id.startsWith(want))continue;const found=[],by=new Map(m.stages.map((s,i)=>[s.type==='label'?s.id||s.name||s.label:null,i]));console.log(`\n## ${m.id}  ${m.title}  (${m.date})`);let run=0,start=0,last=null,total=0;
 m.stages.forEach((s,i)=>{const L=lines(s),t=L.reduce((a,l)=>a+sec(l[1]),0)||(s.type==='cutscene'?(s.shots||[]).reduce((a,q)=>a+(q.seconds||q.time||4),0):0);
  if(s.type==='label'||s.type==='jump'){run=0;last=s.type==='label'?null:last;if(!quiet)console.log(`${String(i).padStart(3)}  ${s.type} ${s.id||s.name||s.label||''} ${s.to||s.goto||''} ${s.if?JSON.stringify(s.if):''}`);return}
  if(WATCH.has(s.type)&&!s.objective){if(!run)start=i;run+=t;if(run>40)found.push(`${start}-${i}: ${Math.round(run)} s of talk without play`)}else if(s.type!=='switch'){run=0;if(last===s.type&&s.type!=='dialogue'&&s.type!=='goto')found.push(`${i}: ${s.type} twice in a row`);last=s.type;if(!s.objective&&s.type!=='choice')found.push(`${i}: ${s.type} without an objective`)}
  total+=t;if(quiet)return;const x={};for(const k in s)if(!drop.has(k))x[k]=s[k];const f=s.onFail?` ONFAIL ${JSON.stringify(s.onFail).slice(0,130)}`:'';
  console.log(`${String(i).padStart(3)}  ${s.type.padEnd(10)} ${t?Math.round(t)+'s ':''}${s.objective||s.prompt||''}  ${JSON.stringify(x).slice(0,330)}${s.failText?' FAILTEXT '+s.failText:''}${f}${s.options?' OPT '+s.options.map(o=>o.goto||o.id).join('|'):''}${s.if?' IF '+JSON.stringify(s.if):''}`)});
 for(const f of new Set(found))console.log('  !! '+f)}
