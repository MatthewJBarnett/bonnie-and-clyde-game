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
