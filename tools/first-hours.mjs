// The first hours of the big game as somebody plays it who takes a chapter when it calls, then a job or two, then looks round: node tools/first-hours.mjs [--hours=5] [--md]
// A model, not a play: speech is timed as in the game (0.058 s a letter), ways by their length, everything else by a guess in COST. He or she leaves some jobs lying: after three in a row the next chapter comes first. Uses the rules of the code: one hour of the game is a minute,
// a job begins within three hours of its hour, at most six side jobs at once (_alike.js, FIRST), no two alike within a day, a chapter not before its day, lying low jumps to the next chapter.
// Fails when more than six jobs are offered, when nothing comes for more than 20 minutes, nothing for the first time (NEW) for more than 30, or when one of the five best comes after the time given in BEST.
import fs from 'fs';import path from 'path';import {LOC} from '../src/data/locations.js';
const D=path.resolve(import.meta.dirname,'../unreal/BonnieClyde/Content/Data'),read=f=>JSON.parse(fs.readFileSync(path.join(D,f+'.json'))),M=read('missions'),E=read('encounters');
const opt=(k,d)=>+(process.argv.find(a=>a.startsWith('--'+k+'='))?.split('=')[1]??d),HOURS=opt('hours',5),MAX=6;
const COST={minigame:38,eliminate:45,defend:55,survive:0,wait:0,lose:55,escape:70,chase:70,follow:55,race:0,sneak:40,hold_up:12,collect:25,photograph:15,interact:7,steal:20,enter:8,rescue:25,escort:10,deliver:8,plant:14,destroy:20,rob:60,buy:25,choice:9,goto:4};
const BEST={sm_driving_01:60,sm_people_burial:150,sm_robbery_yoder:120,sm_dustbowl_scarecrow:600};
// What a player does or meets here for the first time. By hand; a mission that brings only what was there before is not in it.
const NEW={st_01_hot_chocolate:'wait at tables, a chase on foot',st_01b_good_cup:'the police at the door',st_02_borrowed_pistol:'a jail break',st_03_two_toes_short:'the filling station, the saxophone',sm_driving_01:'the captain\'s round in his own car, somebody hidden in it',sm_robbery_paste:'a false customer, a necklace swapped',sm_dustbowl_lion:'a lion, tracks, a fragile load',sm_bounty_dead_only:'stop a clock, follow a car',sm_moonshine_corn:'moonshine, a watch at night',sm_people_burial:'a disguise, a funeral',sm_robbery_manna:'an airplane, fist fights, cards for money',sm_dustbowl_sins:'eavesdropping, a poem in public',sm_robbery_yoder:'a dust storm, a bluff in the dark, a safe',st_04_mule_escape:'mules, prison for Bonnie',st_05_guitar_strings:'a killing that cannot be undone',st_05b_no_bill:'hide somebody under the eyes of the police',sm_driving_02:'a race against a clock, the radio station',bk_grapevine:'a bank',sm_law_alibi:'a detective\'s work, poker',sm_driving_04:'the race track',sm_gang_ray_suit:'a cinema, clothes exchanged',sm_dustbowl_rain:'dynamite, balloons to shoot, rain',st_06_stringtown:'a dance, the first dead policeman',sm_people_general_delivery:'calm a frightened man',bk_gibsland:'a bank in a thunderstorm',st_07_aunt_nettie:'a policeman as a hostage',sm_moonshine_jake:'a hospital ward, a chemist',sm_law_costs:'let yourself be arrested, work in the cotton',sm_bounty_bayou_keeps:'dogs on your trail, church bells',st_08_birthday:'fishing, a birthday',sm_dustbowl_scarecrow:'an army of straw',sm_robbery_payday:'a mine, a tunnel',sm_showbiz_five_dollars:'a recording studio',sm_driving_03:'light an airfield at night',sm_mystery_pond:'dig for treasure',sm_bounty_blue_cypress:'a song as a trap',sm_moonshine_hearse:'a hearse, a cannon',bk_boise:'a bank in a dust storm',sm_dustbowl_witch:'a water witch, a well',sm_showbiz_picture:'a film set',sm_mystery_limited:'an old train wreck',sm_bounty_receipts:'a flooded drain',sm_driving_05:'nitroglycerin',sm_moonshine_sugar:'a still under a church',st_09_cotton_rows:'pick cotton, a look back in brown',st_10_red_beans:'the family meeting',st_11_christmas_boy:'W.D., Christmas',st_12_red_lamp:'fog',sm_mystery_vim:'letters from the dead',sm_people_breadline:'serve a bread line',sm_driving_06:'a live broadcast',sm_showbiz_box:'a magician',sm_law_prints:'fingerprints',sm_gang_wd_nickel:'hide in a cellar and listen'};
const spot=(a,from)=>{if(!a)return null;if(typeof a==='string')return LOC[a]||null;if(a.spawn)return from;if(a.x!=null)return a;const l=LOC[a.loc];return l?{x:l.x+(a.dx||0),z:l.z+(a.dz||0)}:null};
const gap=(a,b)=>a&&b?Math.hypot(a.x-b.x,a.z-b.z):0,drive=m=>m<90?m/4:12+m*1.25/19;
const talk=ls=>(ls||[]).reduce((n,l)=>n+Math.max(1.7,Math.min(9,String(l[1]).length*.058))+.35,0);
// One road through a mission: the first answer, and jumps that need no flag.
function run(m,at){let t=0,i=0,n=0;const lab=new Map(m.stages.map((s,k)=>[s.type==='label'?s.name:null,k])),kinds=new Set();
 while(i<m.stages.length&&n++<400){const s=m.stages[i];if(s.type==='jump'){i=s.if?i+1:lab.get(s.to);continue}if(s.type==='label'){i++;continue}
  const to=spot(s.at||s.checkpoints?.at(-1)||(s.vehicle&&s.deliver),at);if(to&&s.type!=='cutscene'){t+=drive(gap(at,to));at=to}
  t+=(COST[s.type]||0)+(s.seconds||0);const speech=talk(s.lines)+(s.shots||[]).reduce((a,c)=>a+Math.max(c.dur||0,talk(c.lines)),0);t+=speech+Math.max(0,talk(s.say)-(to?drive(gap(at,to)):0))*.5;
  kinds.add(s.type==='minigame'?'minigame: '+s.game:s.type);if(s.type==='choice'){const g=s.options[0].goto;i=g?lab.get(g):i+1}else i++}
 return{t:t/60,at,kinds}}
const story=M.filter(m=>m.kind==='story'&&!/^st_3[4-7]/.test(m.id)),side=M.filter(m=>m.kind!=='story'&&!m.quiet);
const COMMON=new Set(['dialogue','cutscene','goto','choice','switch','ending','wait']),done=new Set(),seen=new Set(),log=[],faults=[];
const S={min:0,day:-781,hour:16.5,at:LOC.dallas_cafe,money:12,last:null,lastAt:-99,news:0,first:0};
const pass=min=>{S.min+=min;S.hour+=min;while(S.hour>=24){S.hour-=24;S.lived=(S.lived||0)+1;if(S.day>=0)S.day=Math.min(S.day+1,limit())}};
const chapter=()=>story.find(m=>!done.has(m.id)),limit=()=>chapter()?.requires.afterDay??9999,off=(a,b)=>{const d=Math.abs(a-b)%24;return Math.min(d,24-d)};
const open=()=>S.day<0?[]:side.filter(m=>!done.has(m.id)&&(m.requires.afterDay??0)<=S.day&&!(m.requires.beforeDay<S.day)&&(m.requires.missions||[]).every(x=>done.has(x))&&Object.keys(m.requires.flags||{}).every(f=>f==='st_eastham_plan'?done.has('st_05_guitar_strings'):f==='gang_wd_jones'?done.has('st_11_christmas_boy'):true))
 .sort((a,b)=>(b.requires.beforeDay!=null)-(a.requires.beforeDay!=null)||(a.turn||1e3+(a.requires.afterDay||0))-(b.turn||1e3+(b.requires.afterDay||0)));
const offers=()=>{const who=new Set(),o=[];for(const m of open()){const g=m.giver?.resident||m.giver?.name;if(who.has(g))continue;who.add(g);o.push(m);if(o.length===MAX)break}return o};
const note=(what,id,min,extra={})=>log.push({at:S.min,what,id,min,day:S.day,hour:S.hour,money:Math.round(S.money),...extra});
function play(m){const from=S.min,r=run(m,S.at),fresh=[...r.kinds].filter(k=>!COMMON.has(k)&&!seen.has(k));fresh.forEach(k=>seen.add(k));if(NEW[m.id]){if(from-S.first>30)faults.push(`nothing for the first time from minute ${Math.round(S.first)} to ${Math.round(from)}`);S.first=from}
 const pay=m.rewards?.money||0,all=open().length,o=offers();if(o.length>MAX)faults.push('more than six offers');
 if(BEST[m.id]&&from>BEST[m.id])faults.push(`${m.id} comes at minute ${Math.round(from)}, after ${BEST[m.id]}`);
 if(from+0-S.news>20)faults.push(`nothing new from minute ${Math.round(S.news)} to ${Math.round(from)}`);
 note(m.kind==='story'?'chapter':'job',m.id,r.t,{title:m.title,fresh,pay,offers:o.filter(x=>x!==m).map(x=>x.id),all,where:m.giver?.location||'by itself'});
 S.at=r.at||S.at;done.add(m.id);pass(r.t);S.news=S.min;S.money+=pay+(m.kind==='story'?0:0);S.last=m;S.lastAt=(S.lived||0)*24+S.hour}
const alike=m=>S.last&&(S.lived||0)*24+S.hour-S.lastAt<24&&(m.alike||[]).some(a=>(S.last.alike||[]).includes(a));
let since=0,guard=0;
while(S.min<HOURS*60&&guard++<400){const c=chapter();
 if(S.day<0||c?.requires.rememberedDay<0){if(c.requires.rememberedDay<0){S.day=c.requires.rememberedDay;S.hour=c.setup.hour;play(c);S.min+=1.2;continue}S.day=0;S.hour=chapter().setup.hour-1;S.min+=1.2;play(chapter());since=0;look();continue}
 const ready=c&&c.requires.afterDay<=S.day,list=offers();
 if(ready&&since!==0||ready&&!list.length||ready&&log.at(-1)?.what!=='chapter'){const w=(c.setup?.hour-S.hour+24)%24;if(off(c.setup?.hour??S.hour,S.hour)>3&&w<=8)pass(w-2.5);else if(off(c.setup?.hour??S.hour,S.hour)>3){S.hour=c.setup.hour;S.min+=.4;S.lived=(S.lived||0)+1}
  S.min+=drive(gap(S.at,LOC[c.giver?.location]||S.at))/60;play(c);since=0;look();continue}
 // a job: near ones first among those that can be had now or within six hours
 const wait=m=>m.setup?.hour==null||off(m.setup.hour,S.hour)<=3?0:((m.setup.hour-3-S.hour)+24)%24,can=list.filter(m=>!alike(m)).sort((a,b)=>offers().indexOf(a)*1.4+wait(a)*.5-(offers().indexOf(b)*1.4+wait(b)*.5));
 const quota=c&&S.day>=limit()?1:3;if(can.length&&since<quota){const m=can[0],w=wait(m);if(w>9){S.min+=.5;const h=S.hour>18?31:S.hour<4?7:S.hour+8;S.hour=h;if(h>=24){S.hour-=24;S.lived=(S.lived||0)+1;S.day=Math.min(S.day+1,limit())}continue}pass(Math.max(0,w-drive(gap(S.at,LOC[m.giver?.location]))/60));pass(drive(gap(S.at,LOC[m.giver?.location]||S.at))/60);S.at=LOC[m.giver?.location]||S.at;play(m);since++;look();continue}
 if(c&&S.day<c.requires.afterDay){pass(drive(gap(S.at,LOC.barrow_station))/60);S.at=LOC.barrow_station;S.min+=.5;const next=offers().length||since>=4?c.requires.afterDay:Math.min(c.requires.afterDay,...side.filter(m=>!done.has(m.id)&&m.requires.afterDay>S.day&&(m.requires.missions||[]).every(x=>done.has(x))&&!Object.keys(m.requires.flags||{}).length).map(m=>m.requires.afterDay));note('lie low','',0,{to:next});S.day=next;S.lived=(S.lived||0)+40;S.hour=7;since=0;S.last=null;continue}
 pass(4);since=0}
// Between two things: a shop, a meeting, a till. Four to six minutes, and what is bought there.
function look(){const near=S.day>=0&&log.at(-1)?.what==='chapter'&&offers().find(m=>{const g=gap(S.at,LOC[m.giver?.location]);return g<2500&&off(m.setup?.hour??S.hour,(S.hour+drive(g)/60)%24)<=3&&!alike(m)});if(near)return;const region='texas',n=E.filter(e=>!e.rip&&!/^rip_/.test(e.id)&&(e.where?.regions||[region]).includes(region)&&(e.requires?.afterDay??-9999)<=S.day&&(e.requires?.beforeDay??9999)>=S.day&&!(e.requires?.missions||[]).some(x=>!done.has(x))).length;
 if(S.day>=0){note('free','',4.5,{meetings:n});pass(4.5)}else pass(1)}
const date=d=>new Date(Date.UTC(1932,2,1)+d*864e5).toUTCString().slice(5,16),hh=h=>`${String(Math.floor(h)).padStart(2,'0')}:${String(Math.floor(h%1*60)).padStart(2,'0')}`;
export {log,faults};
const T=id=>M.find(m=>m.id===id)?.title;
if(process.argv.includes('--ids'))console.log(log.filter(l=>l.id).map(l=>l.id).join('\n'));
else if(process.argv.includes('--md')){console.log('| Minute | Date | Chapter or job, where, minutes | On the map besides | New | Money |\n|---|---|---|---|---|---|');
 for(let q=0;q<HOURS*4;q++){const L=log.filter(l=>l.at>=q*15&&l.at<q*15+15),I=L.filter(l=>l.id);if(!L.length){console.log(`| ${q*15} to ${q*15+15} | | goes on | | | |`);continue}
  const last=I.at(-1);console.log(`| ${q*15} to ${q*15+15} | ${date(L[0].day)} | ${I.map(l=>`${l.what==='chapter'?'**'+l.title+'**':l.title} (\`${l.id}\`, ${l.where}, ${Math.round(l.min)}${l.pay?', $'+l.pay:''})`).join('; ')||'on the road, shops'}${L.some(l=>l.what==='lie low')?'; lie low':''} | ${last?last.offers.length+(last.all>MAX?` of ${last.all} open`:''):''} | ${I.map(l=>NEW[l.id]).filter(Boolean).join('; ')} | $${L.at(-1).money} |`)}}
else for(const l of log)console.log(String(Math.round(l.at)).padStart(4),l.day<0?date(l.day):date(l.day),hh(l.hour),l.what.padEnd(8),l.id||'',l.id?Math.round(l.min)+' min':'',l.pay?'$'+l.pay:'','| $'+l.money,l.offers?`| offers ${l.offers.length}/${l.all}`:'',NEW[l.id]?'| new: '+NEW[l.id]:'',l.meetings!=null?`meetings possible ${l.meetings}`:'');
for(const f of faults)console.log('!! '+f);process.exitCode=faults.length?1:0;
