// node dump.mjs <seed> <days> <style> <file>: writes the content as text for main.cpp and prints the stories of _engine.mjs, one line for each event.
import fs from 'fs';import path from 'path';const root=path.resolve(import.meta.dirname,'../..'),[,,seed,days,style,file]=process.argv;
process.argv.length=2;const S=await import(root+'/src/content/minds/_sim.mjs'),{HAVE}=await import(root+'/src/content/minds/_engine.mjs');
const w=S.make(+seed,style),out=[],t=(...a)=>out.push(a.map(x=>typeof x==='boolean'?+x:x??'').join('\t')),want=q=>q.t==='cash'||q.t==='cool'||q.t==='crew'?`${q.t}:${q.n}`:q.t==='tally'?`${q.t}:${q.k}:${q.n}`:q.k?`${q.t}:${q.k}`:q.t;
for(const p of w.places)t('place',p.id,p.name,p.type,p.x,p.z);
for(const d of S.data){if(d.kind==='method')t('method',d.id,want(d.gives),d.who,d.at,d.hours,d.when,d.yield[0],d.yield[1],d.cost,d.risk,d.bad,d.wrong,d.low,d.skill,d.min,d.needs.map(want).join(' '),d.do,d.crew,d.times===1,d.gap,d.tale);if(d.kind==='ambition')t('ambition',d.id,d.drive,d.then.join(' '),d.steps.map(s=>want(s.want)).join(' '),d.tell,d.win,d.lose,d.sort,d.late);if(d.kind==='chapter')t('chapter',d.id,d.pool.join(' '));if(d.kind==='tale')t('tale',d.id,d.weight,d.text)}
const pair=o=>Object.entries(o||{}).map(x=>x.join(':')).join(',');
for(const p of w.seeds.slice(0,w.seedCount)){const h=w.pl[p.homeAt.loc];t('seed',p.id,p.name,p.age,p.gender,p.homeAt.loc,h.x+p.homeAt.dx,h.z+p.homeAt.dz,p.haunt,p.job,['citizen','crook','fence','law'].indexOf(p.side),...Object.values(p.traits),...Object.values(p.skills),p.cash,p.ambition,(p.crew||[]).join(','),pair(p.feel),pair(p.tally),(p.has||[]).reduce((a,k)=>a|1<<HAVE.indexOf(k),0),p.love,(p.lost||'').replace(/_/g,' '),p.mouths||0,p.day||0,!!p.wing,!!p.bound,!!p.resident,!!p.needed)}
const lines=[];w.onTale=(m,e)=>lines.push(`${e.h.toFixed(3)} ${w.text(m,e)}`);
const log=(n,f)=>{const o=w[f].bind(w);w[f]=(...a)=>{t('play',w.pd,n,...a);return o(...a)}};log('deed','playerDeed');log('gives','playerGives');log('tips','playerTips');log('seen','playerSeen');log('harms','playerHarms');log('sells','playerSells');log('kills','playerKills');log('stranger','meetStranger');log('known','playerKnown');log('standin','standIn');log('needed','setNeeded');
for(let d=0;d<+days;d++){w.run(d*24+15);w.pd=d;S.play(w,style,d);w.run((d+1)*24+4)}
fs.writeFileSync(file,out.join('\n')+'\n');console.log(lines.join('\n'));
