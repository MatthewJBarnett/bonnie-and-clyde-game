// Walks every path through every story mission. node src/content/missions/_story_lint.mjs
import fs from 'fs';const D=import.meta.dirname+'/';
const all=[];for(const f of fs.readdirSync(D).filter(f=>/^story_/.test(f)).sort())all.push(...(await import(D+f)).default);
const setBy={},read=new Set(),hits=[];const say=(...a)=>hits.push(a.join(' '));
const GANG=['clyde','bonnie','wd_jones','buck','blanche','raymond','henry_methvin','hamer'];
const collectFlags=m=>{for(const s of m.stages){for(const o of s.options||[])for(const k in o.effects?.flags||{})(setBy[k]||=new Set()).add(m.id);if(s.if)read.add(s.if.flag)}for(const k in m.rewards.unlock?.flags||{})(setBy[k]||=new Set()).add(m.id)};all.forEach(collectFlags);
for(const k of read)if(!setBy[k])say('flag never set',k);
let words=0;const typesAll={};
for(const m of all){const S=m.stages,lab=Object.fromEntries(S.map((s,i)=>[s.type==='label'?s.name:'',i]));const reach=new Set(),errs=new Set();let paths=0,maxLen=0;
 const local=new Set(S.flatMap(s=>(s.options||[]).flatMap(o=>Object.keys(o.effects?.flags||{}))));
 const walk=(i,keys,flags,seq,seen)=>{while(i<S.length){if(seen.has(i))return errs.add('loop at '+i);seen=new Set(seen).add(i);reach.add(i);const s=S[i],W=`${m.id}[${i}:${s.type}]`;
   if(s.spawn||s.waves){keys=new Set(keys);const add=q=>{if(keys.has(q.key)&&!['clyde'].includes(q.key))errs.add(W+' respawn of '+q.key);keys.add(q.key);if(q.count)for(let j=0;j<q.count;j++)keys.add(q.key+'_'+j)};for(const q of s.spawn||[])add(q);for(const w of s.waves||[])w.spawn.forEach(add);for(const q of s.spawn||[])if(q.driver&&!keys.has(q.driver))errs.add(W+' driver '+q.driver)}
   const need=k=>{if(!keys.has(k))errs.add(W+' key not spawned on path: '+k)};
   [].concat(s.key||[],s.keys||[],s.detectors||[],s.with||[]).forEach(need);if(s.at?.spawn)need(s.at.spawn);if(s.ped)need(s.ped);if(s.type==='enter'||s.type==='steal'||s.type==='deliver'&&s.vehicle)if(s.vehicle!=='any')need(s.vehicle);
   for(const f of s.failIf||[]){if(f.dead)need(f.dead);if(f.vehicleDestroyed)need(f.vehicleDestroyed);if(f.distance)need(f.distance.key)}
   for(const c of s.shots||[]){if(c.cam.at?.spawn)need(c.cam.at.spawn);if(c.cam.look?.spawn)need(c.cam.look.spawn)}for(const p of s.place||[]){need(p.key);if(p.face?.spawn)need(p.face.spawn)}
   for(const [who,t] of [...(s.lines||[]),...(s.say||[]),...(s.shots||[]).flatMap(c=>c.lines||[])]){if(!t.trim())errs.add(W+' empty line');if(!keys.has(who)&&!GANG.includes(who)&&!/^[A-Z]/.test(who))errs.add(W+' speaker '+who)}
   if(s.type==='jump'){const f=s.if?.flag;if(!f){i=lab[s.to];continue}const known=local.has(f);if(known){if(flags.has(f)){i=lab[s.to];continue}}else{walk(lab[s.to],keys,flags,seq,seen)}i++;continue}
   if(s.type!=='label')seq=[...seq,s.type];
   if(s.type==='choice'){for(const o of s.options){const fl=new Set(flags);for(const k in o.effects?.flags||{})fl.add(k);walk(o.goto?lab[o.goto]:i+1,keys,fl,seq,seen)}return}
   i++}
  paths++;maxLen=Math.max(maxLen,seq.length);const q=seq.filter(t=>!['dialogue','cutscene','switch','choice'].includes(t));for(let k=2;k<q.length;k++)if(q[k]===q[k-1]&&q[k]===q[k-2])errs.add(`${m.id} three ${q[k]} in a row`);if(new Set(q).size<4)errs.add(m.id+' little variety '+new Set(q).size)};
 walk(0,new Set(['clyde','bonnie','player','partner',...(m.setup?.companions||[])]),new Set(),[],new Set());
 S.forEach((s,i)=>{if(!reach.has(i)&&s.type!=='jump')errs.add(m.id+' unreachable '+i+' '+s.type+' '+(s.name||''));typesAll[s.type]=(typesAll[s.type]||0)+1});
 words+=JSON.stringify(m).split(/\s+/).length;
 for(const s of S)if(!['label','jump','switch','cutscene','dialogue','choice','ending'].includes(s.type)&&s.objective===undefined)errs.add(m.id+' no objective '+s.type);
 console.log(m.id,'stages',S.length,'paths',paths,'types',new Set(S.map(s=>s.type)).size,'choices',S.filter(s=>s.type==='choice').length,'cp',S.filter(s=>s.checkpoint).length);errs.forEach(e=>say(e))}
console.log(typesAll,'missions',all.length,'words',words);console.log(hits.join('\n')||'CLEAN');
console.log('flags set but unread:',Object.keys(setBy).filter(k=>!read.has(k)&&setBy[k].size&&!k.startsWith('gang')).join(' '));
