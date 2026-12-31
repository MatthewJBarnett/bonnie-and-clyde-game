// The goals of the big game that are longer than six words (docs/unreal/DESLOP.md, "Clear like GTA, not with more words"). The four jobs of Grapevine are held short by lint-missions.mjs.
//   node tools/long-goals.mjs          how many in each job, worst first
//   node tools/long-goals.mjs --all    every goal, longest first
import fs from 'fs';import path from 'path';
const D=path.resolve(import.meta.dirname,'../unreal/BonnieClyde/Content/Data'),read=b=>JSON.parse(fs.readFileSync(path.join(D,b+'.json'))),words=t=>t.replaceAll('*','').trim().split(/\s+/).length;
const goals=[];let all=0;for(const b of['missions','encounters'])for(const m of read(b))(m.stages||[]).forEach((s,i)=>{if(!s.objective)return;all++;if(words(s.objective)>6)goals.push([words(s.objective),m.id,i,s.type,s.objective])});
if(process.argv.includes('--all'))for(const g of goals.sort((a,b)=>b[0]-a[0]))console.log(`${g[0]}  ${g[1]} [${g[2]}:${g[3]}]  ${g[4]}`);
else{const by=new Map();for(const g of goals){const q=by.get(g[1])||[0,0];q[0]++;q[1]=Math.max(q[1],g[0]);by.set(g[1],q)}for(const[id,[n,most]]of[...by].sort((a,b)=>b[1][0]-a[1][0]))console.log(`${String(n).padStart(3)}  ${id}  (longest ${most})`)}
const share=k=>goals.filter(g=>g[1].startsWith(k)).length;console.log(`${goals.length} of ${all} goals have more than six words: story ${share('st_')}, meetings ${share('enc_')}, other jobs ${goals.length-share('st_')-share('enc_')}`);
