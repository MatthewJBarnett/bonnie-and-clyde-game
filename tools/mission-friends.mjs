// How long does a friend stand about? A model of the main story for the second and the sixth player: node tools/mission-friends.mjs [--limit=30] [--ids]
// It walks each chapter along the road of the first answers. Counted as standing about: choices, games and tasks that one person does alone. Talk is counted by itself (--talk adds it): everybody hears it, and whoever does not speak can walk, sit down and search the room meanwhile. Games: a friend sits in (poker, dice, saxophone) or helps once in a while (safe, lock, poem: a third of the time counts). Not counted: scenes (whoever has nothing to say in one can step out), ways, drives, fights,
// sneaking, collecting several things, and second tasks (_friends.js), each step of which fills its hold and ten seconds of walking. Exit code 1 when a second player stands about for longer than twice the limit.
import path from 'node:path';import {pathToFileURL,fileURLToPath} from 'node:url';
const root=path.join(path.dirname(fileURLToPath(import.meta.url)),'..'),D=path.join(root,'src/content/missions');
const F=['1_west_dallas','2_running','3_joplin','4_the_bridge','5_the_raid','6_the_net','7_the_other_road'].map(f=>`story_${f}.js`);
const limit=+(process.argv.find(a=>a.startsWith('--limit='))?.slice(8)||30),TALK=process.argv.includes('--talk'),SEAT=new Set(['poker','dice','sax']),HELP=new Set(['safecrack','lockpick','poem']),said=ls=>(ls||[]).reduce((a,l)=>a+l[1].length/14+.6,0);
const GAME={sax:45,poker:80,dice:50,poem:45,fishing:50,safecrack:40,lockpick:25,hotwire:15,shooting_gallery:45,arm_wrestle:25,photo:12,race:0};
const alone=(s,n)=>{const t=said(s.lines)+said(s.say);switch(s.type){case'dialogue':return TALK?t:0;case'choice':return Math.min(s.timeLimit||12,12);case'minigame':return SEAT.has(s.game)?0:(GAME[s.game]??30)*(HELP.has(s.game)?1/3:1);case'wait':return s.seconds||0;case'interact':case'buy':case'plant':case'photograph':return(s.hold??1.5)+10+t;case'hold_up':return 12+t;
 case'collect':return(s.keys?.length||s.count||1)<2?10:0;default:return-1}};
let failed=0;const rows=[];
for(const f of F)for(const m of (await import(pathToFileURL(path.join(D,f)))).default){const lab=new Map(m.stages.map((s,i)=>[s.name,i]).filter(([k],i)=>m.stages[i].type==='label')),out=[];let jobs=0;
 for(const n of[2,6]){let i=0,g=0,run=0,start='',worst=0,where='',work=0;const flags={};
  while(i<m.stages.length&&g++<600){const s=m.stages[i];if(s.type==='jump'){i=!s.if||flags[s.if.flag]?lab.get(s.to):i+1;continue}
   if(s.teleport&&!s.friends)work=0;if(s.friends)work=s.friends.filter(j=>(j.party||2)<=n&&!j.who).slice(0,2).reduce((a,j)=>a+(j.watch||j.distract?0:j.steps.reduce((b,t)=>b+t.hold+10,0)),0);
   if(!['label','cutscene','switch','ending'].includes(s.type)){let t=alone(s,n);if(t<0){run=0;work=Math.max(0,work-20)}else{if(!run)start=s.objective||s.prompt||s.type;const w=Math.min(work,t);work-=w;if(w>5)run=0;run+=t-w;if(run>worst){worst=run;where=start}}}else if(s.type==='cutscene')run=0;
   if(s.type==='choice'){const o=s.options[0];Object.assign(flags,o.effects?.flags);i=o.goto?lab.get(o.goto):i+1;continue}Object.assign(flags,s.onDone?.flags);i++}
  out.push([Math.round(worst),where])}
 for(const s of m.stages)jobs+=(s.friends||[]).length;if(out[0][0]>limit*2)failed++;rows.push([m.id,m.title,jobs,...out[0],out[1][0]])}
for(const [id,title,jobs,a,where,b] of rows)console.log(process.argv.includes('--md')?`${id}|${jobs}|${a}|${b}`:`${id.padEnd(28)} second tasks ${String(jobs).padStart(2)} | second player ${String(a).padStart(3)} s, sixth ${String(b).padStart(3)} s ${a>limit?'  <- '+where:''}`);
console.log(`${rows.filter(r=>r[3]>limit).length} of ${rows.length} chapters keep a second player waiting for more than ${limit} s at least once.`);process.exitCode=failed?1:0;
