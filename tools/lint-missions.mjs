// Walks every branch of every mission the way a player could, then checks that the missions agree with each other.
//   node tools/lint-missions.mjs [filter] [--warn] [--stats]
// filter: part of a file name or mission id. Errors exit 1. --warn also prints matters of taste (repeats, dull runs, the same surname, one player who answers himself). --stats prints one line per mission.
// Side missions are also read by ten crews (solo pair, lone players, mixed fours and sixes): docs/ARCHITECTURE.md, "Any crew". --crew=nelson,kelly prints what that crew hears.
// Replaces the scratch walkers of the story, law, people and dust bowl authors. tools/check-content.mjs still checks the basic format.
import fs from 'fs';import path from 'path';import {pathToFileURL} from 'url';import {LOC} from '../src/data/locations.js';import {IDS} from '../src/content/residents/_ids.js';import {LOST,NAMES,crewLine,crewText,stepped,inTown} from '../src/content/missions/_story_kit.js';
const args=process.argv.slice(2),filter=args.find(a=>!a.startsWith('--'))||'',WARN=args.includes('--warn'),STATS=args.includes('--stats');
const DIR=path.resolve(import.meta.dirname,'../src/content/missions');
const all=[];for(const f of fs.readdirSync(DIR).filter(f=>f.endsWith('.js')&&f[0]!=='_').sort())for(const m of [].concat((await import(pathToFileURL(path.join(DIR,f)))).default))all.push([f,inTown(stepped(m))]);
const byId=new Map(all.map(([,m])=>[m.id,m])),errors=[...LOST],warnings=[];
const want=(f,m)=>!filter||f.includes(filter)||m.id.includes(filter);

const GANG=new Set(['clyde','bonnie','player','partner','wd_jones','buck','blanche','raymond','henry_methvin','hamer']);
const TALK=new Set(['dialogue','cutscene','switch','choice','ending']),QUIET=new Set([...TALK,'label','jump','wait']);
const REMOVED=/\b(Waxahachie|Lufkin|Ruston|Platteville|Fort Smith|Hillsboro|Kaufman|Denton|Lancaster|Sowers|Temple,|Dexter, Iowa|Perry, Iowa|Okabena|Stuart, Iowa|Poteau|Weatherford)\b/;
const lines=s=>[...s.say||[],...s.lines||[],...(s.shots||[]).flatMap(c=>c.lines||[])];
const spawns=m=>[...m.spawn||[],...m.stages.flatMap(s=>[...s.spawn||[],...(s.waves||[]).flatMap(w=>w.spawn)])];
const effects=m=>[m.rewards,m.rewards?.unlock,...m.stages.flatMap(s=>[s.onDone,s.onFail,...(s.options||[]).map(o=>o.effects)])].filter(Boolean);
// ---- calendar: day 0 is 1 March 1932
const MON='january february march april may june july august september october november december'.split(' ');
const toDay=(y,mo,d)=>Math.round((Date.UTC(y,mo,d)-Date.UTC(1932,2,1))/864e5);
const range=t=>{const s=(t||'').toLowerCase().replace("new year's eve",'31 december'),y=/19\d\d/.exec(s),k=MON.findIndex(n=>new RegExp('\\b'+n+'\\b').test(s));if(!y||k<0)return null;const d=/\b([12]?\d|3[01])\b(?!\d)/.exec(s.replace(/19\d\d/,''));return d?[toDay(+y[0],k,+d[1]),toDay(+y[0],k,+d[1])]:[toDay(+y[0],k,1),toDay(+y[0],k+1,0)]};
// When each person of the gang is free to be on screen. Anything outside needs a story reason.
const FREE={bonnie:[[-800,48],[108,999]],buck:[[386,508]],blanche:[[386,508]],wd_jones:[[298,560]],raymond:[[-800,275],[686,728]],henry_methvin:[[686,999]]};

// Missions in which Bonnie cannot be played may lie in the weeks when she is in jail.
const ALONE=m=>{const c=m.cast||m.requires?.cast;return Array.isArray(c)&&c.length>0&&!c.includes('bonnie')};
const setBy=new Map(),readBy=new Map(),put=(M,k,id)=>M.set(k,(M.get(k)||new Set()).add(id));
for(const[,m]of all){for(const e of effects(m))for(const k in e.flags||{})put(setBy,k,m.id);for(const k in m.requires?.flags||{})put(readBy,k,m.id);for(const s of m.stages)if(s.type==='minigame')put(setBy,`${m.id}_lost_${s.game}`,m.id);for(const s of m.stages)for(const j of s.friends||[])for(const k in j.onDone?.flags||{})put(setBy,k,'a friend');for(const s of m.stages)if(s.desk)for(const k of['file_left','file_took','file_changed','file_planted','file_empty'])put(setBy,k,m.id);for(const s of m.stages)if(s.if?.flag)put(readBy,s.if.flag,m.id)}

for(const[file,m]of all){if(!want(file,m))continue;const S=m.stages,errs=new Set(),warns=new Set(),lab=new Map();
 S.forEach((s,i)=>{if(s.type==='label'){if(lab.has(s.name))errs.add('duplicate label '+s.name);lab.set(s.name,i)}});
 const base=new Set([...GANG].filter(k=>!['wd_jones','buck','blanche','raymond','henry_methvin','hamer'].includes(k)).concat(m.setup?.companions||[]));
 const reach=new Set(),memo=new Set();let ends=0,min=1e9,max=0;
 const ownFlags=new Set(S.flatMap(s=>[...(s.options||[]).map(o=>o.effects),s.onDone,s.onFail]).flatMap(e=>Object.keys(e?.flags||{})).concat(S.filter(s=>s.if).map(s=>s.if.flag)));
 const add=(keys,where)=>q=>{if(q.at?.spawn&&!keys.has(q.at.spawn))errs.add(`${where} ${q.key} placed at ${q.at.spawn}, who is not there yet`);keys.add(q.key);for(let j=0;j<(q.count||0);j++)keys.add(q.key+'_'+j)};
 // A flag only this mission can set is false until it does. Flags no later jump reads are forgotten, so branches meet again.
 const lastRead={};S.forEach((s,i)=>{if(s.if?.flag)lastRead[s.if.flag]=i});const mine=k=>{const by=setBy.get(k);return by&&by.size===1&&by.has(m.id)};
 const keep=(fl,i)=>Object.fromEntries(Object.entries(fl).filter(([k])=>lastRead[k]>=i));
 const start=new Set(base);(m.spawn||[]).forEach(add(start,'root'));
 // One state per stage, known flags and people present, so every branch combination is visited once.
 const spot={},where=p=>typeof p==='string'?LOC[p]:p?.spawn?spot[p.spawn]:p?.loc?{x:LOC[p.loc]?.x+(p.dx||0),z:LOC[p.loc]?.z+(p.dz||0)}:p;for(const q of spawns(m))spot[q.key]||=where(q.at);
 const todo=[{i:0,keys:start,fl:{},last:[],n:0,cur:where(m.setup?.teleport||m.giver?.location)}];let steps=0;
 while(todo.length){let{i,keys,fl,last,n,cur}=todo.pop();
  while(true){
   if(i>=S.length){ends++;min=Math.min(min,n);max=Math.max(max,n);break}
   fl=keep(fl,i);const sig=i+'|'+JSON.stringify(Object.entries(fl).sort())+'|'+[...keys].sort().join()+'|'+last.join();if(memo.has(sig)){break}memo.add(sig);if(++steps>60000){errs.add('too many branches to walk');todo.length=0;break}
   if(n>250){errs.add(`endless loop near stage ${i}`);break}
   const s=S[i],W=`[${i}:${s.type}]`;reach.add(i);
   if(s.spawn||s.waves||s.remove){keys=new Set(keys);(s.remove||[]).forEach(k=>keys.delete(k));(s.spawn||[]).forEach(add(keys,W));(s.waves||[]).forEach(w=>w.spawn.forEach(add(keys,W)));for(const q of s.spawn||[])if(q.driver&&!keys.has(q.driver))errs.add(`${W} driver ${q.driver} is missing`)}
   const need=(k,w)=>{if(/^giver_/.test(k||'')?!all.some(([,q])=>'giver_'+q.id===k&&q.giver):k&&!keys.has(k))errs.add(`${W} ${w} "${k}" is not there on some path`)};
   for(const k of [].concat(s.key||[],s.keys||[]))need(k,'key');(s.detectors||[]).forEach(k=>need(k,'detector'));need(s.with,'with');need(s.ped,'ped');need(s.at?.spawn,'at');
   if(['enter','steal','deliver'].includes(s.type)&&s.vehicle&&s.vehicle!=='any')need(s.vehicle,'vehicle');
   for(const f of s.failIf||[]){need(f.dead,'failIf');need(f.vehicleDestroyed,'failIf');need(f.distance?.key,'failIf')}
   for(const c of s.shots||[]){need(c.cam?.at?.spawn,'camera');need(c.cam?.look?.spawn,'camera')}for(const p of s.place||[]){need(p.key,'place');need(p.face?.spawn,'place')}
   for(const[w]of lines(s))if(!keys.has(w)&&!/^[A-Z]/.test(w))errs.add(`${W} "${w}" speaks but is not there`);
   // is there time to get there? straight line, a third more for the road; 24 m/s is a hard drive, 5 m/s a run
   if(s.teleport)cur=where(s.teleport)||cur;for(const q of s.spawn||[])spot[q.key]=where(q.at)||spot[q.key];
   const goal=[...(s.type==='race'?s.checkpoints:[]),where(s.at)||where(s.deliver)||(s.key&&spot[s.key])||(s.type==='steal'&&spot[s.vehicle])].map(where).filter(p=>p&&Number.isFinite(p.x));let far=0;for(const p of goal){if(cur)far+=Math.hypot(p.x-cur.x,p.z-cur.z);cur=p}
   if(s.timeLimit&&far*1.33/s.timeLimit>(s.onFoot?5:24))errs.add(`${W} ${Math.round(far)} m in ${s.timeLimit} s cannot be done`);else if(s.timeLimit&&far*1.33/s.timeLimit>17)warns.add(`${W} ${Math.round(far)} m in ${s.timeLimit} s is very tight`);
   if(!QUIET.has(s.type)){last=[...last.slice(-2),s.type];if(last.length===3&&last.every(t=>t===last[0]))warns.add(`three ${s.type} stages in a row at ${i}`)}
   // failGoto: failing here is a turn in the story, so that road is walked too
   if(s.failGoto){if(!lab.has(s.failGoto))errs.add(`${W} failGoto has no label ${s.failGoto}`);else todo.push({i:lab.get(s.failGoto),keys,fl,last,n:n+1,cur})}
   if(s.type==='jump'){const to=lab.get(s.to);if(to==null){errs.add(`${W} no label ${s.to}`);break}const k=s.if?.flag;if(!s.if){i=to;continue}if(!k){errs.add(`${W} jump.if must be {flag:'name'}`);break}
    if(k in fl||mine(k)&&!k.startsWith('file_')){i=fl[k]?to:i+1;continue}todo.push({i:to,keys,fl:{...fl,[k]:true},last,n:n+1,cur});fl={...fl,[k]:false};i++;continue}
   // onFail: losing this task sets flags and the story goes on with the next stage (docs/unreal/INTEGRATION.md)
   if(s.onFail)todo.push({i:i+1,keys,fl:{...fl,...s.onFail.flags},last,n:n+1,cur});
   if(s.type==='minigame'&&lastRead[`${m.id}_lost_${s.game}`]>i)todo.push({i:i+1,keys,fl:{...fl,[`${m.id}_lost_${s.game}`]:true},last,n:n+1,cur});
   if(s.onDone?.flags)fl={...fl,...Object.fromEntries(Object.entries(s.onDone.flags).filter(([k])=>ownFlags.has(k)))};
   if(s.type==='choice'){const not=Object.fromEntries(s.options.flatMap(o=>Object.keys(o.effects?.flags||{})).filter(k=>!(k in fl)).map(k=>[k,false]));for(const o of s.options){if(o.goto&&!lab.has(o.goto)){errs.add(`${W} option ${o.id} has no label ${o.goto}`);continue}todo.push({i:o.goto?lab.get(o.goto):i+1,keys,fl:{...fl,...not,...(o.effects?.flags||{})},last,n:n+1,cur})}break}
   if(s.type!=='label')n++;i++}}
 if(!ends)errs.add('no path reaches the end');
 S.forEach((s,i)=>{if(!reach.has(i)&&s.type!=='jump')errs.add(`stage ${i} ${s.type} ${s.name||''} can never be reached`);
  if(!QUIET.has(s.type)&&!s.objective&&s.type!=='minigame'&&!(s.type==='interact'&&s.prompt))(m.kind==='story'?warns:errs).add(`[${i}:${s.type}] has no objective`);
  if(s.type==='choice'&&s.options.length<2)errs.add(`[${i}] a choice needs two options`)});
 // people and places
 // Second tasks of friends, read in the order of the stages: faults that were found by reading on 31 December (docs/unreal/after-the-night.md).
 {const at={},follow=new Set(m.setup?.companions||[]),TEN={bonnie:'Bonnie',clyde:'Clyde',buck:'Buck',blanche:'Blanche'},far=(a,b)=>Math.hypot(a.x-b.x,a.z-b.z);let near=where(m.setup?.teleport||m.giver?.location),open=[],tune,opened;
  const put=q=>{const p=q.at?.spawn?at[q.at.spawn]:where(q.at);if(p&&Number.isFinite(p.x))at[q.key]=p;if(q.type!=='ped'||['follow','drive'].includes(q.behavior))follow.add(q.key);if(q.count)for(let n=0;n<q.count;n++)at[q.key+'_'+n]=p};(m.spawn||[]).forEach(put);
  for(const s of S){
   if('music'in s)tune=s.music;if(s.teleport)near=where(s.teleport)||near;(s.spawn||[]).forEach(put);for(const p of s.place||[]){const w=p.at&&where(p.at);if(w&&Number.isFinite(w.x))at[p.key]=w}
   if(s.friends||s.teleport)open=(s.friends||[]).filter(j=>!j.watch);if(s.friends)opened=tune;
   // Who dies in front of them must not share the screen with "If you have time: Spread the blanket".
   if(/^gun/.test(s.flash||'')&&open.some(j=>!j.distract))errs.add(`second task "${open[0].task}" is still open when somebody is shot: close it with an entry in _friends.js`);
   // The scene turns: a farewell, a silence, a chase. What a friend was asked to do before it no longer fits. A distraction may outlast a silence.
   if('music'in s&&!s.friends&&s.music!==opened&&(!['chase','shootout'].includes(opened)||s.music==='sorrow')){const loud=['chase','shootout'].includes(s.music),still=open.filter(j=>loud||(!j.distract&&(s.music===null||s.music==='sorrow')));
    if(still.length&&(loud||s.music===null||s.music==='sorrow'))errs.add(`second task "${still[0].task}" is still open when the music turns from ${opened} to ${s.music}: close it before`)}
   const here=[near,where(s.at),...[s.key,s.with,s.vehicle,...(s.keys||[])].map(k=>k&&at[k])].filter(p=>p&&Number.isFinite(p.x));
   for(const j of s.friends||[]){const words=[j.task,...j.steps.map(t=>t.prompt||'')].join(' ');
    if(/only the scenes|\b(two|three|four|five|six) people at\b/i.test(words))errs.add(`second task "${j.task}" speaks about the machinery, or counts the players`);
    if(j.who&&TEN[j.who]&&new RegExp('\\b'+TEN[j.who]+'\\b').test(words.replace(/\bYou are \w+/,'')))errs.add(`second task "${j.task}" is for ${j.who} and speaks of ${TEN[j.who]} as somebody else`);
    for(const t of j.steps){const k=t.at?.spawn;if(!k)continue;
     if(TEN[k]&&j.who!==k&&j.not!==k&&!(m.setup?.character===k&&!j.who))errs.add(`second task "${j.task}" goes to ${k}, whom a friend may be playing: not:'${k}'`);
     if(at[k]&&!follow.has(k)&&here.length&&Math.min(...here.map(h=>far(h,at[k])))>300)errs.add(`second task "${j.task}": ${k} was last seen ${Math.round(Math.min(...here.map(h=>far(h,at[k]))))} m away`)}}
   for(const p of[where(s.at),...(s.checkpoints||[]).slice(-1).map(where)])if(p&&Number.isFinite(p.x))near=p;if(s.key&&at[s.key]&&['escort','rescue','deliver'].includes(s.type)){const p=where(s.at);if(p&&Number.isFinite(p.x))at[s.key]=p}}}
 {const here=new Set((m.spawn||[]).map(q=>q.key));for(const s of S){for(const q of s.spawn||[])if(q.count)for(let n=0;n<q.count;n++)here.add(q.key+'_'+n);else here.add(q.key);for(const j of s.friends||[]){if(!j.task||!j.steps?.length)errs.add('a second task without words or place');for(const t of j.steps||[]){if(t.at?.spawn&&!here.has(t.at.spawn))errs.add(`second task "${j.task}": nobody called ${t.at.spawn} is there yet`);if(!j.watch&&!t.prompt)errs.add(`second task "${j.task}": a step without a prompt`)}}}}
 for(const q of spawns(m)){if(q.resident&&!IDS[q.resident])errs.add(`${q.key}: unknown resident ${q.resident}`);if(q.type!=='ped')continue;
  const named=Object.entries(IDS).find(([,v])=>v[0].replace(/^(Sgt|Capt|Dr|Mr|Chief|Sheriff|Deputy|Warden|Pastor|Brother|Doc|Judge|Miss|Big|Little)\.? /,'')===(q.name||'').replace(/^(Sgt|Capt|Captain|Dr|Mr|Chief|Sheriff|Deputy|Jailer|Warden|Pastor|Brother|Doc|Judge|Miss|Big|Little)\.? /,''));
  if(named&&!q.resident&&q.name.includes(' ')&&q.preset!=='hamer')warns.add(`${q.key} "${q.name}" is resident ${named[0]} but does not say so`)}
 if(m.giver?.resident&&!IDS[m.giver.resident])errs.add('unknown giver resident '+m.giver.resident);
 for(const e of effects(m)){if('opinion'in e)errs.add('uses "opinion": write "opinions"');for(const k in e.opinions||{})if(!IDS[k])errs.add('opinions: unknown resident '+k);for(const k in e.places||{})if(!LOC[k])errs.add('places: unknown place '+k)}
 for(const q of m.requires?.missions||[])if(!byId.has(q))errs.add('requires unknown mission '+q);
 for(const s of S)if(s.if?.flag&&!setBy.has(s.if.flag)&&!/^cast_/.test(s.if.flag))errs.add('reads a flag nobody sets: '+s.if.flag);for(const k in m.requires?.flags||{})if(!setBy.has(k))errs.add('requires a flag nobody sets: '+k);
 // calendar
 const R=range(m.date),a=m.requires?.afterDay,b=m.requires?.beforeDay;
 if(m.kind==='side'){if(!R){if(m.date||!m.id.startsWith('bk_'))warns.add('no date it can read: '+m.date)}else{if(a==null)errs.add('a dated side mission needs requires.afterDay');else if(a<R[0]-20||a>R[1])errs.add(`date "${m.date}" is day ${R[0]}..${R[1]}, but afterDay is ${a}`);
   if(b!=null&&b<R[0])errs.add(`beforeDay ${b} is before its own date`);
   if(R[1]<=48||R[0]>=108||a>=108||ALONE(m));else errs.add('Bonnie is in Kaufman county jail from 19 April to 17 June 1932');
   for(const c of new Set([...(m.setup?.companions||[]),...spawns(m).filter(q=>FREE[q.preset]).map(q=>q.preset)]))if(FREE[c]&&!FREE[c].some(([x,y])=>R[1]>=x&&R[0]<=y))errs.add(`${c} cannot be here in ${m.date}`);
   for(const q of m.requires.missions||[]){const p=byId.get(q),r=range(p?.date);if(r&&r[0]>R[1])errs.add(`needs ${q}, which happens later (${p.date})`)}}}
 const seen=new Set();(function up(id){if(seen.has(id))return;seen.add(id);for(const q of byId.get(id)?.requires?.missions||[]){if(q===m.id)errs.add('requires itself through '+id);up(q)}})(m.id);
 // words
 const text=JSON.stringify(m);const gone=REMOVED.exec(text);if(gone&&m.kind==='side')warns.add('mentions a place that is not on the map: '+gone[1]);
 for(const s of S)for(const[,t]of lines(s)){if(t.length>330)errs.add(`line of ${t.length} characters: ${t.slice(0,50)}...`);if(/[\u2013\u2014\u2018\u2019\u201c\u201d]/.test(t))errs.add('odd punctuation: '+t.slice(0,50))}
 if(!m.medals?.length&&!m.quiet)warns.add('no medals');if(m.kind==='side'&&!m.quiet&&!m.news&&!m.epilogue)errs.add('leaves nothing behind: needs news or an epilogue');
 const lastSaid=[...S].reverse().find(s=>!['label','jump'].includes(s.type));if(lastSaid&&!lines(lastSaid).length&&!lastSaid.text&&!m.epilogue)warns.add('ends in silence: '+lastSaid.type);
 if(STATS)console.log(m.id.padEnd(32),`stages ${S.length} steps ${min}-${max} kinds ${new Set(S.map(s=>s.type)).size} choices ${S.filter(s=>s.type==='choice').length} checkpoints ${S.filter(s=>s.checkpoint).length} states ${steps}`);
 for(const e of errs)errors.push(`${m.id}  ${e}`);for(const w of warns)warnings.push(`${m.id}  ${w}`)}

// ---- any crew: who says what when the party is not Clyde and Bonnie
const CREWS=['clyde,bonnie','nelson','ma_barker','clyde','bonnie','dillinger,floyd','clyde,kelly','st_clair,bonnie','dillinger,kelly,st_clair,blanche,nelson,buck','floyd,clyde,bonnie,nelson,ma_barker,st_clair'].map(c=>c.split(','));
const CAST=Object.keys(NAMES),show=args.find(a=>a.startsWith('--crew='))?.slice(7).split(',');let read=0,tuned=0,variants=0;
const calls=(t,id)=>{const n=NAMES[id][2],q=n.replace('.','\\.');return new RegExp(`^${q}[,.!?]|, ${q}[.,!?]|[.!?] ${q}[.,!?]`).test(t)||(id==='bonnie'&&/(^|, |[.!?] )Miss (Parker|Bonnie)[,.!?]/.test(t))};
for(const[file,m]of all){if(m.kind!=='side'||!want(file,m))continue;const need=m.requires?.cast,no=new Set(),dull=new Set();if(!m.stages.some(s=>lines(s).some(l=>l[2]))){warnings.push(m.id+'  written for Clyde and Bonnie only: no lines for any other crew');continue}
 if(need&&need.some(id=>!NAMES[id]))no.add('requires.cast has an unknown character');
 if(m.requires?.afterDay>=466&&!m.setup?.limp?.includes('bonnie'))no.add('after 10 June 1933 Bonnie limps: setup.limp');
 for(const s of m.stages)for(const l of lines(s)){const c=l[2];if(!c)continue;tuned++;for(const[k,v]of Object.entries(c)){if(k==='as'){if(!/^[a-z]+$/.test(v))no.add('bad role '+v);continue}if(k==='if'){for(const q in v)if(!(q==='party'&&v[q]>0||q==='cast'&&NAMES[v[q]]))no.add('bad line condition '+JSON.stringify(v));continue}
   if(k!=='any'&&!NAMES[k])no.add(`"${k}" is nobody in the cast: ${l[1].slice(0,40)}`);if(k!=='any')variants++;if(typeof v!=='string'&&v!==true)no.add('a variant must be words or true: '+l[1].slice(0,40));if(typeof v==='string'&&v.length>330)no.add('long variant: '+v.slice(0,40));if(/[\u2013\u2014\u2018\u2019\u201c\u201d]/.test(v))no.add('odd punctuation: '+v.slice(0,40))}}
 for(const crew of show?[show]:CREWS){const pair=crew.length===2&&crew.includes('clyde')&&crew.includes('bonnie');if(need&&!need.some(id=>crew.includes(id)))continue;read++;
  const mem={},here=new Set((m.setup?.companions||[]).filter(k=>NAMES[k])),W=crew.length>3?crew.length+' players':crew.join('+');if(show)console.log(`\n## ${m.title}`);const meet=l=>{for(const q of l||[])if(NAMES[q.preset])here.add(q.preset)};meet(m.spawn);
  const seen=t=>{if(!t||pair)return;const u=crewText(m,t,crew);for(const[id,n]of[['clyde','Clyde'],['bonnie','Bonnie']])if(!crew.includes(id)&&!here.has(id)&&new RegExp(`\\b${n}('s)? (takes|goes|asks|finds|has|knows|doesn)|with ${n}\\b|^Collect ${n}|is ${n}'s|"[^"]*\\b${n}\\b[^"]*"$|\\. ${n} \\w+\\.`).test(u))no.add(`${W}: "${u.slice(0,60)}" needs ${n}`)};
  for(const[i,s]of m.stages.entries()){meet(s.spawn);for(const t of[s.objective,s.prompt,...(s.options||[]).map(o=>o.text)])seen(t);const L=lines(s),out=[];let prev=null;if(show&&s.objective)console.log('- '+crewText(m,s.objective,crew));
   for(const l of L){const r=crewLine(l,crew,mem,[...here]);if(!r)continue;out.push(r);const[w,t,to]=r;if(show)console.log(`${w}: ${t}`);
    if(pair&&(w!==l[0]||t!==l[1]))no.add(`the solo pair no longer reads: ${l[1].slice(0,50)}`);
    if(NAMES[w]&&!crew.includes(w)&&!here.has(w))no.add(`${W}: ${w} speaks but is not in the party: ${t.slice(0,50)}`);if(!t||/[{}]/.test(t))no.add(`${W}: unfinished words: ${t}`);
    if(!pair)for(const id of['clyde','bonnie'])if(!crew.includes(id)&&!here.has(id)&&calls(t,id))no.add(`${W}: ${w} talks to ${id}, who is not there: ${t.slice(0,60)}`);
    if(crew.length===1&&prev&&prev[0]===w&&prev[1]!==l[0]&&crew.includes(w))dull.add(`alone, ${w} answers himself at ${i}: ${t.slice(0,50)}`);prev=[w,l[0]]}
   if(L.length&&!out.length&&s.type==='dialogue')no.add(`${W}: nobody has anything to say at stage ${i}`)}}
 for(const e of no)errors.push(`${m.id}  ${e}`);for(const w of dull)warnings.push(`${m.id}  ${w}`)}

// ---- the fourth ending: it can be reached, every game reaches some ending, and hardly anybody gets there by accident (tools/secret-ending.mjs lists and explains)
if(!filter||'st_'.startsWith(filter)||filter.startsWith('st')){const{check}=await import('./secret-ending.mjs');const e=await check({runs:20000});errors.push(...e.bad);console.log(`secret ending: ${e.road?'can be reached':'CANNOT be reached'}, door open in ${(100*e.random.open).toFixed(2)}% and won in ${(100*e.random.won).toFixed(2)}% of 20000 random games`)}

// ---- the same thing said twice, in different missions
const grams=new Map(),people=new Map(),numbers={};
for(const[f,m]of all){const T=[...m.stages.flatMap(s=>lines(s).map(l=>l[1])),m.news?.body,m.epilogue,m.blurb].filter(Boolean);
 for(const t of T){for(const w of t.toLowerCase().match(/\b(eleven|forty|nineteen|fourteen)\b/g)||[])numbers[w]=(numbers[w]||0)+1;const w=t.toLowerCase().replace(/[^a-z' ]/g,' ').split(/\s+/).filter(Boolean);for(let i=0;i+7<=w.length;i++){const g=w.slice(i,i+7).join(' ');put(grams,g,m.id)}}
 for(const q of spawns(m))if(q.type==='ped'&&!q.resident&&/^[A-Z]\w+ [A-Z]\w+$/.test((q.name||'').replace(/^(Mr|Mrs|Miss|Deputy|Constable|Detective|Sheriff|Marshal|Patrolman|Captain|Colonel|Guard|Corporal)\.? /,'')))put(people,q.name.split(' ').at(-1),q.name.replace(/^(Mr|Mrs|Miss|Deputy|Constable|Detective|Sheriff|Marshal|Patrolman|Captain|Colonel|Guard|Corporal)\.? /,''))}
const done=new Set();for(const[g,ids]of grams)if(ids.size>1){const k=[...ids].sort().join(' + ');if(done.has(k))continue;done.add(k);if([...ids].some(i=>want('',byId.get(i))))warnings.push(`same words in ${k}: "${g}"`)}
if(!filter){for(const[s,n]of people){const r=Object.values(IDS).filter(v=>v[0].endsWith(' '+s)).map(v=>v[0]);if(n.size>1||r.length)warnings.push(`surname ${s}: ${[...n,...r].join(', ')}`)}warnings.push('numbers: '+Object.entries(numbers).map(([k,v])=>k+' '+v).join(', '))}
// ---- the small game of Grapevine: clear like GTA, not with more words (docs/unreal/DESLOP.md)
{const words=t=>t.replaceAll('*','').trim().split(/\s+/).length;for(const id of['bk_grapevine','sm_bounty_dead_only','sm_showbiz_hour','sm_showbiz_box']){const m=byId.get(id);if(!m||!want('',m))continue;for(const[i,s]of m.stages.entries()){
 for(const t of[s.objective,s.town?.objective])if(t&&(words(t)<2||words(t)>6||(t.match(/\*/g)||[]).length!==2||/[{}.]/.test(t.replace(/\bMrs?\./g,''))))errors.push(`${id}  [${i}:${s.type}] goal: two to six words, one thing between two *, no key, no full stop: "${t}"`);
 if(s.help||s.town?.help)errors.push(`${id}  [${i}:${s.type}] a goal has no second sentence`);if(s.failMessage&&words(s.failMessage)>6)errors.push(`${id}  [${i}:${s.type}] a reason for failing has six words at most: "${s.failMessage}"`);
 for(const o of s.options||[])if(words(o.text)>4)errors.push(`${id}  [${i}:${s.type}] an answer has one to four words: "${o.text}"`);
 if(s.type==='interact'&&s.prompt&&words(s.prompt)>3)errors.push(`${id}  [${i}:${s.type}] a button has one to three words: "${s.prompt}"`)}}}
// Matters of taste would hide the few that somebody ought to look at.
const TASTE=/^(same words in|surname) |  (three \w+ stages in a row|.*answers himself at)/,taste=warnings.filter(w=>TASTE.test(w)),real=warnings.filter(w=>!TASTE.test(w));
for(const e of errors)console.log('ERR  ',e);for(const w of real)console.log('warn ',w);if(WARN)for(const w of taste)console.log('taste',w);
console.log(`${read} readings by ${CREWS.length} crews, ${tuned} lines for any crew, ${variants} character variants`);
console.log(`${all.filter(([f,m])=>want(f,m)).length} missions walked: ${errors.length} errors, ${real.length} warnings, ${taste.length} matters of taste${WARN?'':' (--warn shows them)'}`);process.exit(errors.length?1:0);
