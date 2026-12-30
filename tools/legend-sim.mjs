// Word gets round, without the game: node tools/legend-sim.mjs [--runs=40] [--table] [--quiet]
//  1 how long news takes between all towns, by day, at night and with the line cut   2 can a careful crew stay ahead of it, and is a careless one caught up with
//  3 five ways of playing over the whole calendar: do they lead to different worlds, and is Hamer escapable but never harmless
// The formulas are those of BCWord.cpp, BCLegend.cpp and BCLawHunter.cpp; every number comes from src/content/legend/rules.js, the same record the game reads. Change a formula there and here.
import fs from 'fs';import path from 'path';import {pathToFileURL} from 'url';import {LOC,TOWNS} from '../src/data/locations.js';import RULES from '../src/content/legend/rules.js';import WORD from '../src/content/legend/word.js';
const arg=(k,d)=>+(process.argv.find(a=>a.startsWith(`--${k}=`))?.split('=')[1]??d),flag=k=>process.argv.includes('--'+k),bad=[],need=(ok,m)=>{if(!ok)bad.push(m)},say=(...a)=>{if(!flag('quiet'))console.log(...a)};
const clamp=(v,a,b)=>Math.min(b,Math.max(a,v)),rng=seed=>()=>{seed=seed+0x6d2b79f5|0;let t=Math.imul(seed^seed>>>15,1|seed);t=t+Math.imul(t^t>>>7,61|t)^t;return((t^t>>>14)>>>0)/4294967296};
const W=RULES.word,NODES=Object.fromEntries(WORD.filter(r=>r.kind==='node').map(n=>[n.id.slice(5),{...n,id:n.id.slice(5),x:LOC[n.at].x,z:LOC[n.at].z}])),OFFICES=Object.values(NODES).filter(n=>n.use==='office');
// ---- how one message travels. A minute is an hour: metres / (m/s) / 60 are hours of the game
const metres=(a,b)=>Math.hypot(a.x-b.x,a.z-b.z),opens=(t,a,b)=>{const h=t%24;return h<a?t-h+a:h>=b?t-h+24+a:t};
export function ways(from,to,t,up,{urgent=true}={}){const out=[],same=from.town===to.town&&metres(from,to)<900,wire=up(from.town)&&up(to.town);
 if(same&&up(from.town))out.push(['call',t+W.call]);
 if(!same&&wire){if(from.tele&&to.tele)out.push(['teletype',t+W.teletype]);if(urgent)out.push(['phone',(from.night&&to.night?t:opens(t,W.phoneFrom,W.phoneTo))+W.phone]);out.push(['telegram',opens(t,W.telegramFrom,W.telegramTo)+W.telegram])}
 if(urgent)out.push(['car',t+W.carDelay+metres(from,to)*W.road/W.car/60]);
 const day=Math.floor(t/24),leaves=t%24<=W.mailLeaves?day*24+W.mailLeaves:(day+1)*24+W.mailLeaves;out.push(['mail',leaves+W.mailTakes]);return out.sort((a,b)=>a[1]-b[1])}
const drive=(a,b,v=22)=>metres(a,b)*W.road/v/60;
const pairs=OFFICES.flatMap(a=>OFFICES.filter(b=>b!==a).map(b=>[a,b])),yes=()=>true;
const show=(name,t,cut)=>{say(`\n${name}`);say('from \\ to'.padEnd(12)+OFFICES.map(o=>o.id.padStart(17)).join(''));for(const a of OFFICES)say(a.id.padEnd(12)+OFFICES.map(b=>{if(a===b)return'-'.padStart(17);const [c,at]=ways(a,b,t,x=>cut?x!==a.town:true)[0];return`${c} ${(at-t).toFixed(1)}h`.padStart(17)}).join(''))};
say(`A Ford at 22 m/s: `+pairs.filter(([a,b])=>a.id<b.id).map(([a,b])=>`${a.id}-${b.id} ${drive(a,b).toFixed(1)}h`).join(', '));
if(!flag('quiet')||flag('table')){show('News by day (10:00), lines whole',34,false);show('News at night (02:00), lines whole',26,false);show('News by day, the line out of town cut',34,true)}
let beaten=0,ahead=0,slept=0;for(const [a,b] of pairs){if(ways(a,b,34,yes)[0][1]-34<drive(a,b))beaten++;if(ways(a,b,34,x=>x!==a.town)[0][1]-34>drive(a,b)*1.15)ahead++;if(ways(a,b,26,yes)[0][1]-26>drive(a,b))slept++}
need(beaten/pairs.length>.85,`by day the wire should beat a car: only ${beaten} of ${pairs.length}`);need(ahead===pairs.length||ahead/pairs.length>=.95,`with the line cut a fast car should win: only ${ahead} of ${pairs.length}`);need(slept>0&&slept<pairs.length,'at night some small exchanges should be asleep, not all: '+slept);
say(`\nby day the wire beats the car on ${beaten} of ${pairs.length} roads, at night the car wins on ${slept}, with the line cut on ${ahead}`);
// ---- a crew on the run: rob, drive to the next town, stay until the next morning. known: somebody there has a paper that fits them
const CREWS={careless:{mask:0,cut:0,swap:0,told:.97},careful:{mask:1,cut:.9,swap:.85,told:.6},average:{mask:.5,cut:.25,swap:.35,told:.8}};
function run(R,crew){const C=CREWS[crew],careful=crew==='careful',average=crew==='average',[a,b]=pairs[Math.floor(R()*pairs.length)],t=24+(careful?18+R()*7:8+R()*12),cut=C.cut>0&&R()<C.cut,masked=C.mask>=1||C.mask>0&&R()<C.mask,swap=C.swap>0&&R()<C.swap;
 // somebody tells: careless crews nearly always, by telephone; careful ones let nobody reach a telephone that works
 const told=R()<C.told;if(!told)return{known:false,met:false};const at=t+(cut?1+R()*.6:.1+R()*.2),mend=cut?t+36:0,up=(when)=>x=>x!==a.town||when>=mend;
 let best=ways(a,b,at,up(at))[0][1];if(cut)best=Math.min(best,ways(a,b,mend,yes)[0][1]);
 const arrive=t+drive(a,b,careful?25:20)+(careful?.1:.6),leave=arrive+(careful?3+R()*3:average?2+R()*10:14);const heard=best<leave,wrong=R()<W.error.phone;
 // what the paper says that still fits: a face only without a mask, a car only if they still have it
 const fit=Math.max(masked?0:.7,swap?.12:wrong?.45:.9);const eyes=Math.max(0,Math.min(leave,24*9)-Math.max(arrive,best));
 // can they tell why? The journal names what the paper had that was true of them: the face, or the car. A wrong or thin paper that fitted by chance explains nothing.
 const why=!masked?'face':!swap&&!wrong?'car':'chance';
 return{why,known:heard&&fit>.4,met:best<arrive&&fit>.4,seen:heard&&R()<1-Math.exp(-fit*fit*eyes*.35)}}
{const R=rng(1933),n=4000,T=c=>{const r=Array.from({length:n},()=>run(R,c));return{why:w=>r.filter(x=>x.seen&&w.includes(x.why)).length/Math.max(1,r.filter(x=>x.seen).length),met:r.filter(x=>x.met).length/n,known:r.filter(x=>x.known).length/n,seen:r.filter(x=>x.seen).length/n}},no=T('careless'),ye=T('careful'),av=T('average'),p=v=>(100*v).toFixed(0)+'%';
 say(`\nafter a job, in the next town:       word was there first   word came while they were there   recognised\ncareless (no mask, same car, stays)   ${p(no.met).padStart(10)}   ${p(no.known).padStart(22)}   ${p(no.seen).padStart(22)}\ncareful (mask, wire, other car)       ${p(ye.met).padStart(10)}   ${p(ye.known).padStart(22)}   ${p(ye.seen).padStart(22)}\naverage (half of all that)             ${p(av.met).padStart(10)}   ${p(av.known).padStart(22)}   ${p(av.seen).padStart(22)}\nwhy the average crew was recognised: their face ${p(av.why(['face']))}, their car ${p(av.why(['car']))}, nothing they could name ${p(av.why(['chance']))}`);need(av.seen>.25&&av.seen<.65,'an average crew should be recognised sometimes: '+p(av.seen));need(av.why(['face','car'])>.9,'an average crew should nearly always know why: '+p(av.why(['face','car'])));
 need(ye.seen<.1,'a careful crew should stay ahead: recognised '+p(ye.seen));need(ye.seen>.002,'nobody is ever quite safe');need(no.seen>.7,'a careless crew should be caught up with: recognised '+p(no.seen))}
// ---- the legend: one person's file
const L=RULES,PARTS=['mornings','afternoons','evenings','nights'],TOWN=TOWNS.map(t=>t.id),CARS=['ford_v8_b400','ford_v8_sedan','chevrolet_confederate','plymouth','buick_roadster','ford_model_a'];
const hist=()=>({}),add=(h,k,w)=>{for(const i in h)h[i]*=L.hamer.forget**Math.min(1,w);h[k]=(h[k]||0)+w},sure=(h,chance)=>{const v=Object.values(h),sum=v.reduce((a,b)=>a+b,0);return sum?(1-Math.exp(-sum/L.hamer.evidence))*clamp((Math.max(...v)/sum-chance)/(1-chance),0,1):0},top=h=>Object.entries(h).sort((a,b)=>b[1]-a[1])[0]?.[0];
class Legend{constructor(R){this.R=R;this.name=0;this.heart=0;this.face=0;this.quiet=0;this.photo=false;this.dead=0;this.tales=[];this.songs=0;this.file={town:hist(),part:hist(),car:hist()};this.on=false;this.next=0;this.wait=null;this.waits=0;this.met=0;this.fooled=0;this.jailed=0;this.officers=0;this.truth={}}
 ceil(){return 100-L.deadCeiling*Math.min(L.deadMost,this.dead)}
 feel(w){this.heart+=w>0?w*clamp((this.ceil()-this.heart)/100,0,1):w*clamp((100+this.heart)/100,.1,1)}
 kind(){const k=L.kinds;return this.name>=k.name&&this.heart<=k.butcher?'butcher':this.name>=k.name&&this.heart>=k.hero?'hero':this.name>=k.famous?'famous':this.quiet>=k.quiet&&this.name<k.name?'ghost':'nobody'}
 // known: somebody saw a face and word reached people. where, when and in what only matter to Hamer
 deed(t,deed,{known=true,town='dallas',car='ford_v8_b400',hows=[],dead=0}={}){const d=L.deeds[deed];this.truth[deed]=(this.truth[deed]||0)+1;if(dead){this.dead+=known?dead:0;if(deed==='officer_killed')this.officers++}
  this.tales.push({t,deed,size:d.size*(1+.25*Math.max(0,dead-1)),warm:clamp(d.warm+hows.reduce((s,h)=>s+L.hows[h],0),-1,1),group:d.group,known,stage:-1,twist:0});if(!known)this.quiet+=d.size;else this.face+=L.face.named*(1-this.face/110);this.watch(t,known?L.hamer.known:L.hamer.unknown,town,car)}
 watch(t,w,town,car){w*=L.hamer.talkers+.8*this.name/100;w*=1-L.hamer.liars*Math.max(0,this.heart)/100;if(town){add(this.file.town,town,w);add(this.file.part,PARTS[Math.floor(((t%24)+19)%24/6)],w)}if(car)add(this.file.car,car,w)}
 day(day){const f=L.fade,R=this.R,hour=day*24+6;
  for(const T of this.tales)while(T.stage<4&&hour>=T.t+L.stages[T.stage+1]){T.stage++;if(!T.known)continue;if(T.stage===4&&T.size<L.songSize)break;
   if(T.stage===2||T.stage===3){const k=T.group==='killing'?0:clamp(L.bend+this.heart/L.lean+(this.verse>day?L.letters.verseBend:0),0,L.most),c=clamp(L.bend-this.heart/L.lean,0,L.most),r=R();T.twist=r<k?1:r<k+c?-1:0}
   let w=clamp(T.warm+T.twist*L.turn,-1,1);if(T.group==='killing')w=Math.min(w,-.5);this.name+=T.size*L.talk[T.stage]*(1-this.name/110);this.feel(w*T.size*L.feel[T.stage]);if(T.stage===1&&this.name>=30)this.face+=(this.photo?L.face.photoPrint:L.face.print)*(1-this.face/110);if(T.stage===4)this.songs++}
  this.tales=this.tales.filter(T=>T.stage<4);const half=d=>.5**(1/d),floor=this.songs?Math.min(L.songFloor,this.name):0;this.name=Math.max(floor,this.name*half(this.farewell>day?f.name/L.letters.farewell:f.name));this.heart*=half(f.heart);const ff=this.photo?L.photoFloor:0;this.face=Math.max(Math.min(ff,this.face),this.face*half(f.face));this.quiet*=half(f.quiet);
  for(const h of Object.values(this.file))for(const k in h)h[k]*=L.hamer.day;for(const k of ['name','face'])this[k]=clamp(this[k],0,100);this.heart=clamp(this.heart,-100,this.ceil());
  if(!this.on&&(day>=700||this.officers>=2&&day>30))this.on=true;if(!this.on)return;const H=L.hamer;
  if(this.wait&&day>this.wait.to){if(this.elsewhere){this.fooled++;this.scale(H.fooled)}else this.scale(H.idle);this.wait=null;this.next=day+H.rest}
  if(!this.wait&&day>=this.next){const s=100*Math.sqrt(sure(this.file.town,1/5)*sure(this.file.part,1/4)),home=day-(this.last??-99)>=H.home;if((s>=H.sure||home)&&top(this.file.town)){this.wait={town:top(this.file.town),part:top(this.file.part),to:day+H.wait,sure:s};this.last=day;this.waits++;this.elsewhere=false}}}
 scale(k){for(const h of Object.values(this.file))for(const i in h)h[i]*=k}
 // the player turns up somewhere: is he sitting there? Always a warning first: those who heed it (quick) drive on
 visit(t,town,quick){const w=this.wait;if(!w)return false;if(town!==w.town){this.elsewhere=true;return false}if(PARTS[Math.floor(((t%24)+19)%24/6)]!==w.part)return false;this.met++;this.wait=null;this.scale(L.hamer.sprung);this.next=Math.floor(t/24)+L.hamer.rest;if(this.R()>quick){this.jailed++;this.face+=L.face.jailed*(1-this.face/110)}return true}}
// ---- five ways to play
const pick=(R,a)=>a[Math.floor(R()*a.length)];
const STYLES={
 'quiet thief':{quick:.8,job:R=>({deed:R()<.35?'bank_robbery':'robbery',known:R()<.12,hows:['dark']}),town:(R,s)=>pick(R,TOWN),hour:R=>21+R()*7,car:(R)=>pick(R,CARS),extra:R=>R()<.15?['kindness',true]:null},
 showman:{quick:.75,verse:12,job:R=>({deed:R()<.6?'bank_robbery':'robbery',known:true,hows:R()<.4?['notes']:['door']}),town:R=>R()<.45?'dallas':pick(R,TOWN),hour:R=>10+R()*5,car:R=>R()<.8?CARS[0]:pick(R,CARS),extra:R=>R()<.55?[pick(R,['kindness','hostage_freed','escape','kindness']),true]:null},
 butcher:{quick:.6,job:R=>({deed:R()<.35?pick(R,['murder','officer_killed']):R()<.5?'robbery':'bank_robbery',known:R()<.95,dead:1}),town:R=>R()<.5?'joplin':pick(R,TOWN),hour:R=>12+R()*8,car:R=>R()<.7?CARS[1]:pick(R,CARS),extra:R=>R()<.3?['escape',true]:null},
 ghost:{quick:.85,job:R=>({deed:R()<.5?'bank_robbery':'robbery',known:false,hows:['dark']}),town:R=>pick(R,TOWN),hour:R=>22+R()*5,car:R=>pick(R,CARS),extra:()=>null},
 random:{quick:.6,job:R=>({deed:pick(R,['bank_robbery','robbery','mugging','explosion','murder','hostage_taken','arson','robbery','robbery','kindness']),known:R()<.6,dead:1}),town:R=>pick(R,TOWN),hour:R=>R()*24,car:R=>pick(R,CARS),extra:R=>R()<.3?[pick(R,['kindness','escape','hostage_freed']),true]:null},
 'creature of habit':{quick:.5,job:R=>({deed:R()<.6?'bank_robbery':'robbery',known:true,hows:['door']}),town:R=>R()<.9?'dallas':pick(R,TOWN),hour:R=>12+R()*4,car:()=>CARS[0],extra:R=>R()<.3?['escape',true]:null}};
// The same person, who reads the notebook: once he has met Hamer he breaks his habits for two weeks.
STYLES['habit, but learns']={...STYLES['creature of habit'],learns:14};
// Days somebody plays: a handful after each chapter opens, as the calendar of the story has it, and all of the last weeks.
const chapters=(await Promise.all(fs.readdirSync(path.resolve(import.meta.dirname,'../src/content/missions')).filter(f=>f.startsWith('story_')).map(async f=>(await import(pathToFileURL(path.resolve(import.meta.dirname,'../src/content/missions',f)))).default))).flat().filter(m=>m.requires?.afterDay!=null&&m.requires.afterDay<=812);
const active=new Set([...chapters.flatMap(m=>[1,2,4,6].map(d=>m.requires.afterDay+d)),...Array.from({length:112},(_,i)=>700+i).filter(d=>d%3)]);
function life(name,seed,story){const S=STYLES[name],R=rng(seed),P=new Legend(R),mid=[];for(let day=0;day<813;day++){
  if(story)for(const m of chapters)if(m.requires.afterDay===day){P.name+=(m.rewards.fame||0)*L.mission.name*(1-P.name/110);P.feel((m.rewards.sympathy||0)*L.mission.heart);if(m.id==='st_16_thirteenth_of_april'){P.photo=true;P.face=Math.max(P.face,L.photoFace)}}
  if(active.has(day)){const wary=S.learns&&day<(P.wary||0),A=wary?STYLES.ghost:S,hour=A.hour(R),t=day*24+hour,town=A.town(R),car=A.car(R),j=S.job(R),killed=L.deeds[j.deed].group==='killing';if(P.visit(t,town,wary?.85:S.quick)&&S.learns)P.wary=day+S.learns;if(R()<.55){const {dead=0,...o}=j;P.deed(t,j.deed,{...o,town,car,dead:killed?dead:0})}const e=S.extra(R);if(e)P.deed(t+2,e[0],{known:e[1],town,car});if(S.verse&&day%S.verse===0){P.name+=L.letters.verse*.8;P.feel(L.letters.verse*.8);P.verse=day+L.letters.verseDays;P.watch(t,L.hamer.letter,town,null)}}
  P.day(day);if(day===400)mid.push(P.kind())}return P}
const runs=arg('runs',40),avg=(a,f)=>a.reduce((s,x)=>s+f(x),0)/a.length,mode=a=>Object.entries(a.reduce((o,k)=>(o[k]=(o[k]||0)+1,o),{})).sort((x,y)=>y[1]-x[1])[0],out={};
for(const story of [false,true]){say(`\n${story?'As Clyde or Bonnie, with the story':'As one of the others, free play'}: after 813 days, ${runs} games each\nstyle               name heart  face  who people say you are   doors open  clerk's fear  waits  met  fooled  jailed`);
 for(const name of Object.keys(STYLES)){const G=Array.from({length:runs},(_,i)=>life(name,i*7919+13,story)),[kind,n]=mode(G.map(g=>g.kind())),e=L.effect,doors=avg(G,g=>e.prejudice*g.heart/100*Math.min(1,g.name/50)+(g.kind()==='hero'?e.hide:0)),fear=avg(G,g=>g.heart<0?-g.heart/100*Math.min(1,g.name/50)*e.fear:-g.heart/100*Math.min(1,g.name/50)*e.calm);
  const r=out[name+(story?'+':'')]={name:avg(G,g=>g.name),heart:avg(G,g=>g.heart),face:avg(G,g=>g.face),kind,share:n/runs,doors,fear,waits:avg(G,g=>g.waits),met:avg(G,g=>g.met),fooled:avg(G,g=>g.fooled),jailed:avg(G,g=>g.jailed)},f=(v,w=5)=>v.toFixed(0).padStart(w);
  say(`${name.padEnd(18)}${f(r.name)} ${f(r.heart)} ${f(r.face)}  ${(kind+' '+Math.round(100*n/runs)+'%').padEnd(22)}${(doors>0?'+':'')+doors.toFixed(0)}`.padEnd(66)+`${f(fear,8)} ${r.waits.toFixed(1).padStart(12)} ${r.met.toFixed(1).padStart(4)} ${r.fooled.toFixed(1).padStart(6)} ${r.jailed.toFixed(1).padStart(7)}`)}}
const o=out,h='creature of habit';need(o.showman.kind==='hero','the showman should be a hero, is '+o.showman.kind);need(o.butcher.kind==='butcher','the butcher should be one, is '+o.butcher.kind);need(o.ghost.kind==='ghost','the ghost should have no name, is '+o.ghost.kind);need(o.ghost.face<10,'nobody should know the ghost');
need(o['quiet thief'].name<o.showman.name-15&&o['quiet thief'].heart>o.butcher.heart+30,'the quiet thief should be neither famous nor hated');need(o.showman.doors>12&&o.butcher.doors<-12,'doors should open for one and close for the other');need(o.butcher.fear>10&&o.showman.fear<2,'only the butcher should frighten clerks');need(o.showman.face>o['quiet thief'].face+15,'fame should cost a face');
for(const [k,v] of Object.entries(o)){need(v.waits>=2,k+': Hamer never sits down');need(v.jailed<(k.startsWith(h)?9:6),k+': Hamer cannot be escaped, jailed '+v.jailed.toFixed(1))}need(o[h].jailed>3,'a creature of habit should be caught');need(o[h].met>2.2*o.ghost.met&&o[h].met>1.8*o['quiet thief'].met,`habits should cost: met ${o[h].met.toFixed(1)}, quiet thief ${o['quiet thief'].met.toFixed(1)}, ghost ${o.ghost.met.toFixed(1)}`);need(o['habit, but learns'].met<.6*o[h].met&&o['habit, but learns'].jailed<.6*o[h].jailed,'breaking habits should help');need(o.ghost.met>.15,'Hamer should not be harmless even to a ghost');
// The hunter in C++ carries his numbers himself: they must be the ones simulated here.
{const f=path.resolve(import.meta.dirname,'../unreal/BonnieClyde/Source/BCLaw/Private/BCLawHunter.cpp'),src=fs.existsSync(f)?fs.readFileSync(f,'utf8'):'',H=L.hamer,want={Forget:H.forget,PerDay:H.day,Unknown:H.unknown,Spotted:H.spotted,Letter:H.letter,Liars:H.liars,Talkers:H.talkers,Evidence:H.evidence,Enough:H.sure/100,Rest:H.rest,Home:H.home,Days:H.wait,Fooled:H.fooled,Sprung:H.sprung,Idle:H.idle};
 for(const [k,v] of Object.entries(want)){const m=new RegExp(`constexpr \\w+ ${k} = ([\\d.]+)f?;`).exec(src);need(m&&Math.abs(+m[1]-v)<1e-6,`BCLawHunter.cpp: ${k} is ${m?.[1]}, the rules say ${v}`)}}
for(const b of bad)console.log('ERR',b);console.log(bad.length?bad.length+' problems':'OK');process.exit(bad.length?1:0);
