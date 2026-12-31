// Reads every text of the game with the days on which it can be said, and lists what cannot be known, or cannot be true, on the first or the last of them.
//   node tools/timeline-check.mjs [rule or folder] [--all]      exit 1 when something is found that is not on the list of what was looked at and is right (OK below)
// The calendar of the story is docs/TIMELINE.md. A text without dates can be said from 1 March 1932 on, for ever.
import fs from 'fs';import path from 'path';import {pathToFileURL} from 'url';
const ROOT=path.resolve(import.meta.dirname,'../src/content'),args=process.argv.slice(2),filter=args.find(a=>a[0]!=='-')||'';
const day=(s,end)=>{const m=/^(\d{4})-(\d\d)(?:-(\d\d))?/.exec(s);return m?Math.round((Date.UTC(+m[1],m[2]-1,+(m[3]||1))-Date.UTC(1932,2,1))/864e5):null},iso=n=>n>=9999?'open':new Date(Date.UTC(1932,2,1)+n*864e5).toISOString().slice(0,10);
// [name, words, first day it can be said, last day it can be said, why]
const RULES=[
 ['joplin',/shoot(ing|out) (at|in) Joplin|Joplin (raid|shooting|apartment killings)|two (policemen|officers).{0,30}Joplin/i,'1933-04-13',null,'the shooting at Joplin was on 13 April 1933'],
 ['cigar',/smok\w* cigars?|cigar.{0,20}(girl|picture|photograph)/i,'1933-04-15',null,'the picture with the cigar was printed in April 1933'],
 ['hamer',/\bHamer\b/,'1934-02-01',null,'Hamer was hired in February 1934'],
 ['methvin',/Henry Methvin/,'1934-01-16',null,'Henry Methvin came with the raid of January 1934'],
 ['easter',/Dove Road.{0,60}(killed|shot|policem|patrolm)|(killed|shot).{0,60}Dove Road|Easter Sunday|Ellen Tolland|Howard Lusk/i,'1934-04-01',null,'the shooting on Dove Road was at Easter 1934'],
 ['raid',/(raid|break|broke).{0,30}Eastham|Eastham.{0,30}(raid|break|freed)/i,'1934-01-16',null,'the prisoners were freed on 16 January 1934'],
 ['fifth_amendment',/repeal(ed)?\b/i,'1933-02-20',null,'repeal was voted by Congress in February 1933'],
 ['legal_whiskey',/(whiskey|liquor|alcohol|drink(ing)?) is legal/i,'1933-12-05',null,'repeal came into force on 5 December 1933'],
 ['legal_beer',/beer (is|was) legal|legal beer/i,'1933-04-07',null,'beer was legal from 7 April 1933'],
 ['hoover',/President Hoover/,null,'1933-03-04','Hoover was president until 4 March 1933'],
 ['roosevelt',/President Roosevelt/,'1933-03-04',null,'Roosevelt was president from 4 March 1933'],
 ['bank_holiday',/bank holiday/i,'1933-03-04',null,'the bank holiday was in March 1933'],
 ['nra',/\bNRA\b|N\.R\.A|blue eagle|\bCWA\b|C\.W\.A|\bCCC\b|C\.C\.C/i,'1933-04-05',null,'New Deal offices, 1933'],
 ['gold',/(against the law|illegal|law).{0,30}\bgold\b/i,'1933-05-01',null,'gold had to be handed in by 1 May 1933'],
 ['wd_prison',/W\.D\..{0,30}(arrested|in jail)/,'1933-11-15',null,'W.D. was arrested in November 1933'],
 ['buck_dead',/Buck.{0,40}(died|is dead|was killed|grave)/,'1933-07-29',null,'Buck died on 29 July 1933'],
 ['buck_alive',/^(buck|blanche): /,null,'1933-07-24','Buck was shot, and Blanche arrested, in July 1933'],
 ['raymond',/Raymond Hamilton/,'1932-03-01',null,'Raymond came to the gang in 1932'],
 ['dillinger',/(bigger|famous|wanted|papers).{0,40}\bDillinger\b/,'1933-06-01',null,'nobody had heard of Dillinger before the summer of 1933'],
 ['gmen',/\bG-?m[ea]n\b/i,'1933-09-26',null,'the word came up in September 1933'],
 ['public_enemy',/public enem/i,'1930-04-01',null,''],
 ['year',/\b(in|of|since) 193[34]\b/,'1933-01-01',null,'a year that has not come'],
];
const walk=d=>fs.readdirSync(d,{withFileTypes:true}).flatMap(e=>e.isDirectory()?walk(d+'/'+e.name):e.name.endsWith('.js')&&e.name[0]!=='_'?[d+'/'+e.name]:[]);
const mods=[];for(const f of walk(ROOT))mods.push([path.relative(ROOT,f),(await import(pathToFileURL(f))).default]);
const missionDay=new Map(mods.filter(([f])=>f.startsWith('missions')).flatMap(([,m])=>[].concat(m)).map(m=>[m.id,m.requires?.afterDay??(m.kind==='story'?-700:0)]));
// Looked at, and right as it is.
const OK=[[/^brands\//,/./,'what a brand is about: the player reads the picture, not this'],[/^items\/quest/,/./,'things of a mission: they only exist after it has begun'],
 [/side_bounty/,/Hamer|assay office/,'Hamer did expose the reward killings, years before he hunted anybody; he was a private man then'],[/side_bounty|side_gang|side_moonshine/,/Eastham/,''],
 [/residents\/ozarks/,/Whiskey is legal now/,'said after sm_moonshine_lastcall'],[/residents\/louisiana/,/Henry Methvin's (father|mother)|son Henry|boy Henry/,'who they are; what they know of the pardon is dated 1934-03'],
 [/side_robbery/,/Beer is legal!/,'said at midnight'],[/story_4/,/break into the Eastham/,'a plan'],[/story_4|story_5|story_6|story_7/,/^(buck|blanche): /,'the chapter they are lost in'],[/story_3/,/^(buck|blanche): /,'a chapter never closes, and theirs come before st_23'],
 [/players_guests|players_together|side_bounty|opening_/,/Machine Gun Kelly|Dillinger/,'anyone can be played at any time (owner, 31 December 2026)'],[/encounters\/roads/,/Hamer/,'only after enc_cold_camp, February 1934'],[/dialogue_barks\/townspeople/,/Henry Methvin's in some kind of trouble/,'he was in prison before'],[/legend\/word/,/Hamer/,'only written when the hunt for the players has begun'],[/story_4/,/died in hospital|came to the hospital/,'his death in the paper of the chapter']];
const right=x=>OK.some(([f,t])=>f.test(x[1])&&t.test(x[4]));
const found=[];let texts=0;
const own=(o,w)=>{let[a,b]=w;const S=v=>{if(v!=null&&v>a)a=v},E=v=>{if(v!=null&&v<b)b=v};for(const q of[o,o.when,o.requires].filter(q=>q&&typeof q==='object')){if(typeof q.from==='string')S(day(q.from));if(typeof q.since==='string')S(day(q.since));for(const k of['before','until'])if(typeof q[k]==='string')E(day(q[k]));if(typeof q.after==='string'&&missionDay.has(q.after))S(missionDay.get(q.after));S(q.afterDay);S(q.minDay);E(q.beforeDay);for(const m of q.missions||[])S(missionDay.get(m))}return[a,b]};
const go=(o,w,f,id,key)=>{if(typeof o==='string'){if(o.length<12||key==='id')return;texts++;for(const[name,re,first,last,why]of RULES){if(!re.test(o))continue;const a=first?day(first):null,b=last?day(last):null;if((a!=null&&w[0]<a)||(b!=null&&w[1]>b))found.push([name,f,id,iso(w[0])+'..'+iso(w[1]),o,why])}return}
 if(!o||typeof o!=='object')return;if(Array.isArray(o)){if(o.length>=2&&typeof o[0]==='string'&&/^\w+$/.test(o[0])&&typeof o[1]==='string'){go(o[0]+': '+o[1],w,f,id);o.slice(2).forEach(x=>go(x,w,f,id));return}o.forEach(x=>go(x,w,f,id));return}
 const v=own(o,w);for(const[k,x]of Object.entries(o))if(!['when','requires','key','at','history'].includes(k)) /* history: told after the chapter, src/content/missions/_story_history.js */ go(x,v,f,o.id&&!id?o.id:id,k)};
for(const[f,m]of mods)for(const x of[].concat(m))if(!(x?.kind==='story'&&x.stages&&x.requires?.afterDay==null))go(x,[0,9999],f,null);
const show=found.filter(x=>!right(x)).filter(x=>!filter||x[0]===filter||x[1].startsWith(filter));
const by={};for(const x of show)(by[x[0]]||=[]).push(x);
for(const k in by){console.log(`\n${k}: ${by[k].length}, ${by[k][0][5]}`);for(const x of by[k].slice(0,args.includes('--all')?999:12))console.log(`  ${x[1]} ${x[2]||''} ${x[3]}  ${x[4].replace(/\s+/g,' ').slice(0,190)}`)}
console.log(`\n${texts} texts, ${show.length} to look at`);
process.exit(show.length?1:0);
