// How varied and how deep are the missions? node tools/mission-stats.mjs [--all]
import fs from 'fs';import path from 'path';const D=path.resolve(import.meta.dirname,'../src/content/missions'),M=[];
for(const f of fs.readdirSync(D))if(f.endsWith('.js')&&f[0]!=='_')for(const m of [].concat((await import(path.join(D,f))).default))M.push({...m,file:f});
const PLAY=new Set('steal deliver collect eliminate defend escape lose chase follow escort destroy rob race minigame survive interact photograph sneak hold_up rescue buy plant'.split(' ')),FLOW=new Set('label jump switch wait ending'.split(' '));
const words=m=>JSON.stringify(m.stages).match(/"[^"]{12,}"/g)?.join(' ').split(/\s+/).length||0;
const R=M.map(m=>{const s=m.stages.filter(x=>!FLOW.has(x.type)),t=s.map(x=>x.type),play=t.filter(x=>PLAY.has(x)),kinds=new Set(play);let run=0,r=0;for(const x of t){r=x==='goto'?r+1:0;run=Math.max(run,r)}
 const ch=s.filter(x=>x.type==='choice').length,flags=(JSON.stringify(m).match(/"flags":/g)||[]).length,fight=play.filter(x=>x==='eliminate'||x==='defend').length;
 return{id:m.id,file:m.file,stages:s.length,kinds:kinds.size,goto:t.filter(x=>x==='goto').length/s.length,run,choices:ch,flags,words:words(m),fight:fight/Math.max(1,play.length),sig:[...kinds].sort().join('+')}});
const med=k=>{const a=R.map(r=>r[k]).sort((x,y)=>x-y);return a[a.length>>1]};console.log('missions',R.length,'| median stages',med('stages'),'different kinds of play',med('kinds'),'choices',med('choices'),'words',med('words'),'share of driving or walking to a place',med('goto').toFixed(2));
const first=new Map();for(const r of R)first.set(r.sig,[...(first.get(r.sig)||[]),r.id]);console.log('missions sharing the same mix of play with another:',[...first.values()].filter(v=>v.length>1).flat().length);
const weak=R.map(r=>({...r,why:[r.kinds<4&&'few kinds of play '+r.kinds,r.choices===0&&'no choice',r.goto>.4&&'mostly travel '+r.goto.toFixed(2),r.run>2&&'travel in a row '+r.run,r.words<900&&'thin '+r.words+' words',r.fight>.4&&'mostly fighting'].filter(Boolean)})).filter(r=>r.why.length).sort((a,b)=>b.why.length-a.why.length);
console.log('with a warning sign:',weak.length);for(const w of process.argv.includes('--all')?weak:weak.slice(0,28))console.log(' ',w.id.padEnd(30),w.why.join('; '));
const all={};for(const m of M)for(const s of m.stages)all[s.type]=(all[s.type]||0)+1;console.log(Object.entries(all).sort((a,b)=>b[1]-a[1]).map(([k,v])=>k+' '+v).join(', '));

// ---- Sameness: how do missions end, and which set pieces do they share?   --endings [filter] lists the missions behind each number.  --dir=<folder> reads another copy (to compare with before).
// The ending is the last thing the players DO on a road through the mission; the climax is the last thing that can go wrong. A mission counts once per kind, however many roads lead there.
const CALM=new Set([...FLOW,'dialogue','cutscene','choice']),waves=s=>(s.waves||[]).length;
const kind=s=>s.type==='escape'?'lose the police':s.type==='lose'?'shake off a car':s.type==='defend'?(waves(s)>1?'defence, two waves or more':'defence, one wave'):s.type==='survive'?'hold N seconds':s.type==='eliminate'?'kill or drop them all':
 s.type==='goto'?(s.stealth?'slip away unseen':s.inVehicle?'drive there':'walk there'):s.type==='interact'?(s.timeLimit||s.failIf?'act against the clock or an eye':'press at a place'):s.type==='collect'&&s.timeLimit?'gather against the clock':s.type;
const RISK=s=>['escape','lose','defend','survive','eliminate','chase','race','sneak','follow','escort','rescue','minigame','hold_up','destroy','rob','steal'].includes(s.type)||s.timeLimit||s.failIf||s.onFail||s.failGoto;
const lasts=(m,on)=>{const S=m.stages,lab=new Map(S.map((s,i)=>[s.name,i]).filter(([n,],i)=>n&&S[i].type==='label')),out=new Set();
 S.forEach((s,i)=>{if(!on(s))return;const seen=new Set(),todo=[i+1];if(s.failGoto)todo.push(lab.get(s.failGoto));while(todo.length){const j=todo.pop();if(j>=S.length){out.add(i);break}if(seen.has(j))continue;seen.add(j);const q=S[j];if(on(q))continue;
  if(q.type==='jump'){todo.push(lab.get(q.to));if(q.if)todo.push(j+1)}else if(q.type==='choice')for(const o of q.options)todo.push(o.goto?lab.get(o.goto):j+1);else todo.push(j+1)}});return[...out].map(i=>S[i])};
const dirArg=process.argv.find(a=>a.startsWith('--dir='))?.slice(6),SET=[];if(dirArg)for(const f of fs.readdirSync(dirArg))if(f.endsWith('.js')&&f[0]!=='_')for(const m of [].concat((await import(path.resolve(dirArg,f))).default))SET.push({...m,file:f});
const Q=(dirArg?SET:M).filter(m=>!process.argv.includes('--mine')||!/side_(banks|mystery|showbiz)/.test(m.file)),list=process.argv.includes('--endings'),pct=n=>`${n} (${Math.round(100*n/Q.length)}%)`;
const tally=(name,f)=>{const t={};for(const m of Q)for(const k of new Set(f(m)))(t[k]||=[]).push(m.id);console.log(`\n${name}, of ${Q.length} missions`);for(const[k,v]of Object.entries(t).sort((a,b)=>b[1].length-a[1].length))console.log('  '+k.padEnd(34)+pct(v.length)+(list?'  '+v.join(' '):''))};
tally('Climax on some road (last thing that can go wrong)',m=>lasts(m,RISK).map(kind));
tally('Climax on every road',m=>{const k=new Set(lasts(m,RISK).map(kind));return k.size===1?[...k]:['differs by road']});
tally('Last thing the players do, on some road',m=>lasts(m,s=>!CALM.has(s.type)).map(kind));
tally('Set pieces anywhere',m=>m.stages.filter(RISK).map(kind));
{let held=0,play=0;const jumps=[];for(const m of Q)for(const s of m.stages){if(CALM.has(s.type))continue;play++;if(s.type==='interact'&&!RISK(s)&&(s.hold===true?1.5:s.hold??1.5)>.5)held++;}for(const m of Q){const n=m.stages.filter(s=>s.hour!=null).length;if(n)jumps.push(m.id+' '+n)}
 console.log(`\nheld buttons with nothing at stake: ${held} of ${play} things to do (${Math.round(100*held/play)}%) | missions with stage.hour: ${jumps.length}${list?'  '+jumps.join(', '):''}`)}
