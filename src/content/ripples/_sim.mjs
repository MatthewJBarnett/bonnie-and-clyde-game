// node src/content/ripples/_sim.mjs [--days=60] [--style=butcher] [--verbose]   Five ways to play against the real shops, residents and rules, and what is left of the world.
// Around the web of _web.js it imitates what BCLife and BCEconomy do today: shut 5 hours, boards 14, a guard, 9% dearer, out of business after three robberies in ten days, burnt for three weeks,
// a dead keeper's counter shut for 60 hours, safes filled again after `cooldown` days. Exit code 1 when a floor breaks.
import web from './web.js';import returns from './returns.js';import standins from './standins.js';import {Web,STAGES,unit,hash} from './_web.js';import {LOC} from '../../data/locations.js';
import fs from 'fs';
const load=async d=>{const out=[];for(const f of fs.readdirSync(new URL(d,import.meta.url)).sort())if(f.endsWith('.js')&&f[0]!=='_')out.push(...[].concat((await import(new URL(d+f,import.meta.url))).default));return out};
const RES=await load('../residents/'),MIS=await load('../missions/');export const RECORDS=[...web,...returns,...standins];
const arg=(k,d)=>{const a=process.argv.find(x=>x.startsWith('--'+k+'='));return a?a.split('=')[1]:d},DAYS=+arg('days',60),ONLY=arg('style',''),LOUD=process.argv.includes('--verbose');
// what one crew does in a day. rob: places, kill: named people met, crowd: passers-by, mug, gift, fire; mend: helps when it meets the harm; hands: players
export const STYLES={
 gentle:{hands:1,rob:.35,bank:.03,kill:0,crowd:0,mug:.1,car:.3,gift:1.1,food:.4,coat:.08,free:.08,books:.02,fire:0,mend:.9},
 normal:{hands:2,rob:1.2,bank:.12,kill:.05,crowd:.35,mug:.5,car:.8,gift:.35,food:.15,coat:.04,free:.12,books:.03,fire:.01,mend:.55},
 robber:{hands:2,rob:6,bank:.5,kill:.05,crowd:.3,mug:3,car:1.5,gift:0,food:0,coat:0,free:.1,books:0,fire:.03,mend:.1},
 butcher:{hands:1,rob:.8,bank:.05,kill:9,crowd:22,mug:1,car:1.5,gift:0,food:0,coat:0,free:0,books:0,fire:.3,mend:0},
 six_worst:{hands:6,rob:22,bank:2,kill:26,crowd:60,mug:12,car:6,gift:0,food:0,coat:0,free:0,books:0,fire:3,mend:0}};
export function run(style,{days=DAYS,after=60,ripples=true,seed=7,log}={}){
 const S=STYLES[style],w=new Web(RECORDS,seed),T=w.T,NP=w.P.length;let rng=seed*1009;const rnd=()=>unit(rng++,77),times=x=>Math.floor(x)+(rnd()<x%1?1:0);
 const life=w.P.map(()=>({shut:0,board:0,burnt:0,guard:0,robbed:[],full:0,last:-1e4,level:0}));
 const areaOf=l=>{let i=w.P.findIndex(p=>p.key===l);if(i>=0)return w.p[i].area;const q=LOC[l];let best=0,d=1e9;w.P.forEach((p,j)=>{const z=LOC[p.key],e=Math.hypot(z.x-q.x,z.z-q.z);if(e<d){d=e;best=w.p[j].area}});return best};
 const people=RES.filter(r=>!r.offstage).map(r=>({id:r.id,area:areaOf(r.workAt?.loc||r.homeAt.loc),work:w.place(r.work),safe:!!r.essential,alive:true}));
 const near=w.R.map(r=>[...new Set(r.near.map(areaOf))]);
 const stat=w.A.map(()=>({open:[],price:[],talk:[],value:[],unmet:0,longest:0,run:0,noRob:0,robRun:0,robLongest:0,left:99,none:0,noneRun:0}));
 const out={style,income:0,robs:0,killed:0,met:[],news:0,owners:0,restored:0,refilled:0,stages:{},stat,days,recover:null,first:{},play:0}, sign=k=>{if(out.first[k]===undefined)out.first[k]=out.play};
 let where=hash(seed,1)%7;const shut=(i,now)=>life[i].shut>now||life[i].board>now||life[i].burnt>now,price=(i,now)=>Math.min(145,100+9*life[i].robbed.filter(h=>now-h<240).length);
 const alive=(a,now)=>people.filter(p=>p.area===a&&(p.alive||(ripples&&w.stands.some(s=>s.who===p.id&&s.due<=now)))).length;
 const drain=now=>{for(const n of w.news){if(n.what==='restore'){Object.assign(life[n.place],{shut:0,board:0,burnt:0,robbed:[]});out.restored++}else if(n.what==='refill'){Object.assign(life[n.place],{full:now,last:-1e4,level:0});life[n.place].shut=life[n.place].board=0;out.refilled++;out.refilledValue=(out.refilledValue||0)+w.P[n.place].value}
   else if(n.what==='owner'){out.owners++;const l=life[n.place];l.shut=l.board=l.burnt=0;l.robbed=[]}else if(n.what==='news'){out.news++;const s=w.N[n.situation].key.split('_')[0];if(['blood','care','kitchen'].includes(s))sign('paper:'+s)}else if(n.what==='guards'&&n.on)sign('guards');else if(n.what==='house')out.stages[STAGES[n.stage]]=(out.stages[STAGES[n.stage]]||0)+1;
   if(log)log(now,n,w)}w.news=[]};
 const view=now=>w.P.map((p,i)=>({shut:shut(i,now),price:price(i,now),full:life[i].full}));
 const rob=(i,now,fire)=>{const l=life[i],R=w.P[i],v=R.value*Math.max(.4,now-l.last<1080?.85**l.level:1)*(1+.1*(S.hands-1))*(.7+.6*rnd())*(ripples?w.take(i):1);l.level=Math.min(3,(now-l.last<720?l.level:0)+1);l.last=now;l.full=now+R.cooldown*24;l.robbed=l.robbed.filter(h=>now-h<240);l.robbed.push(now);
   l.shut=Math.max(l.shut,now+(S.kill>1?10:5));if(S.kill>1||l.robbed.length>1)l.board=Math.max(l.board,now+14);if(l.robbed.length>=3&&!R.bank)l.shut=l.board=now+336;l.guard=now+120;out.income+=v;out.robs++;w.deed({kind:R.bank?'bank':'rob',area:w.p[i].area,place:i,house:-1,cents:Math.round(v*100),hour:now})};
 for(let day=0;day<days+after;day++){const calm=day>=days;
  for(let hour=0;hour<24;hour++){const now=(day+200)*24+hour,awake=hour>=7;
   if(ripples&&hour===4){w.day(now);drain(now)}
   // the criminals of src/content/minds: a small robbery about every other day somewhere, a killing now and then
   if(ripples&&hour===15&&hash(seed,now)%2){const i=hash(seed,now+1)%NP;w.deed({kind:hash(seed,now+2)%9?'rob':'kill',others:true,area:w.p[i].area,place:i,house:-1,cents:4000,hour:now})}
   if(awake){out.play++;w.play++;if(hour%4===3||S.hands>2)where=hash(seed,now)%7;
    if(!calm){const part=x=>times(x/16*(S.hands>2?1:1));const spots=S.hands>2?[where,(where+2)%7,(where+5)%7]:[where];
     for(const a of spots){const share=1/spots.length,mine=w.P.map((p,i)=>i).filter(i=>w.p[i].area===a),can=mine.filter(i=>w.P[i].value>0&&!shut(i,now)&&life[i].full<=now);
      for(let k=part(S.rob*share);k>0;k--){const c=can.filter(i=>!w.P[i].bank&&life[i].full<=now).sort((x,y)=>w.P[y].value-w.P[x].value);if(c.length)rob(c[S.rob>3?0:Math.floor(rnd()*c.length)],now)}
      for(let k=part(S.bank*share);k>0;k--){const c=can.filter(i=>w.P[i].bank&&life[i].full<=now);if(c.length)rob(c[0],now)}
      for(let k=part(S.kill*share);k>0;k--){const c=people.filter(p=>p.area===a&&!p.safe&&(p.alive||w.stands.some(s=>s.who===p.id&&s.due<=now)));if(c.length){const v=c[Math.floor(rnd()*c.length)];const was=w.stands.find(s=>s.who===v.id);v.alive=false;if(was)was.due=1e9;out.killed++;const left=alive(a,now);
        if(ripples)w.died(v.id,now,a,left);if(v.work>=0){life[v.work].shut=Math.max(life[v.work].shut,now+60);}w.deed({kind:'kill',named:true,keeper:v.work>=0,area:a,place:v.work,house:-1,cents:0,hour:now})}}
      for(let k=part(S.crowd*share);k>0;k--){out.killed++;w.deed({kind:'kill',area:a,place:-1,house:-1,cents:0,hour:now})}
      for(let k=part(S.fire*share);k>0;k--){const i=mine[Math.floor(rnd()*mine.length)];life[i].burnt=now+504;w.deed({kind:'fire',area:a,place:i,house:-1,cents:0,hour:now})}
      for(const [k,cents,item] of [['mug',600],['car',0],['gift',500],['food',250,'food'],['coat',700,'wear'],['free',0],['books',0]])for(let q=part(S[k]*share);q>0;q--){const bank=mine.find(i=>w.P[i].bank);if(k==='books'&&bank===undefined)continue;w.deed({kind:item?'gift':k,area:a,place:k==='books'?bank:-1,house:-1,cents:Math.round(cents*(1+rnd()*2)),hour:now,item})}}}
    if(ripples){if(w.pending>=0&&near[w.pending].includes(where)&&rnd()<.12){const i=w.pending,r=w.R[i],c=w.causes[w.pendingCause];sign('scene:'+r.kind);out.met.push({day:day+1,play:Math.round(w.play),id:r.key,kind:r.kind,tone:r.tone,age:Math.round((now-c.hour)/24*10)/10,link:r.link});w.returned(i,now,true,rnd()<S.mend,false)}
     // somebody speaks within earshot about every eight minutes
     const mood=w.mood(where,now);if(mood&&out.play%8===0)sign('heard:'+mood);if(w.P.some((_,i)=>w.p[i].area===where&&w.take(i)<.55))sign('little in the till');
     w.choose(now,i=>near[i].includes(where)?300:2000)}
   }
   if(ripples){w.floors(now,view(now));drain(now)}
   const v=view(now);w.A.forEach((A,a)=>{const s=stat[a];for(const n in A.needs)if(A.needs[n].every(k=>v[w.place(k)].shut)){s.unmet++;s['run_'+n]=(s['run_'+n]||0)+1;s.longest=Math.max(s.longest,s['run_'+n])}else s['run_'+n]=0;
    const own=A.places.map(k=>w.place(k)),val=own.reduce((t,i)=>t+(!v[i].shut&&v[i].full<=now?w.P[i].value:0),0);if(val<A.minRob){s.noRob++;s.robRun++;s.robLongest=Math.max(s.robLongest,s.robRun)}else s.robRun=0;
    const here=alive(a,now);if(!calm)s.left=Math.min(s.left,here);s.noneRun=here?0:s.noneRun+1;s.none=Math.max(s.none,s.noneRun);
    if(hour===12){s.open.push(own.filter(i=>!v[i].shut).length/own.length);s.price.push(Math.min(...A.needs.food.filter(k=>!v[w.place(k)].shut).map(k=>v[w.place(k)].price),999));s.talk.push(alive(a,now));s.value.push(val)}});
   if(calm&&out.recover===null&&hour===12){const ok=w.A.every((A,a)=>stat[a].open.at(-1)>=.95&&stat[a].price.at(-1)<=110)&&w.h.every(h=>[0,1,4,6,7].includes(h.stage));if(ok)out.recover=day-days}
  }}
 const need=m=>m.giver?.resident;out.blocked=MIS.filter(m=>need(m)&&people.some(p=>p.id===need(m)&&!p.alive&&!(ripples&&w.stands.some(s=>s.who===p.id&&s.due<1e8)))).length;out.gone=people.filter(p=>!p.alive).length;out.w=w;return out}
const avg=a=>a.reduce((x,y)=>x+y,0)/Math.max(1,a.length),pad=(s,n)=>String(s).padEnd(n);
// --parity=<file> writes every step of three runs, with what came of it, for a C++ program that feeds BCRippleWeb.cpp the same and compares (docs/RIPPLES.md, "Proof")
export const KIND=['','rob','bank','fire','kill','mug','car','sold','gift','books','free','guard'],WHEN=['never','house','trace','owner','fear','need','blood','care'];
export const parity=(style,seed)=>{const L=[],p=(...a)=>L.push(a.join(' ')),w0=new Web(RECORDS,seed),ix=k=>w0.place(k),b=x=>x?1:0;
 const when=s=>{const[k,a,c]=s.split(':'),i=k==='house'?w0.house(a):k==='trace'?w0.X.findIndex(x=>x.key===a):w0.A.findIndex(x=>x.key===a);return[WHEN.indexOf(k),i,k==='house'?c.split('|').reduce((m,x)=>m|1<<STAGES.indexOf(x),0):0,k==='trace'?c-1:0].join(' ')};
 for(const k in w0.T)if(typeof w0.T[k]==='number')p('T',k,w0.T[k]);
 for(const a of w0.A)p('A',a.key,a.minRob,a.places.length,...a.places.map(ix),...['food','fuel','doctor','guns'].flatMap(n=>[a.needs[n].length,...a.needs[n].map(ix)]));
 w0.P.forEach((r,i)=>p('P',r.key,w0.p[i].area,r.value,b(r.bank),b(r.insured),b(r.payroll)));w0.H.forEach((r,i)=>{const h=w0.h[i];p('H',r.key,h.area,h.work,h.credit,h.bank,b(r.thin))});
 for(const x of w0.X)p('X',x.key,x.on.length,...x.on.map(o=>{const[k,q]=o.split(':');return KIND.indexOf(k)+' '+(q||'-')}),x.steps.length,...x.steps);
 for(const r of w0.R)p('R',r.key,r.kind,r.tone,r.link,r.after,when(r.when));for(const n of w0.N)p('N',n.key,n.hours,when(n.when));p('start',seed);
 const P=Web.prototype,keep={},wrap=(n,f)=>{keep[n]=P[n];let deep=false;P[n]=function(...a){if(this.inside)return keep[n].apply(this,a);f(this,...a);this.inside=true;const had=this.news.length,r=keep[n].apply(this,a);this.inside=false;
   p('orders'+this.news.slice(had).map(o=>' '+o.what+':'+(o.house??o.place??o.area??o.situation??o.ret)+':'+(o.what==='house'?o.stage:o.what==='owner'?o.owner:'on' in o?b(o.on):0)).join(''));return r}};
 wrap('deed',(w,d)=>p('act',KIND.indexOf(d.kind),d.area,d.place,d.house,d.cents,d.hour,d.item||'-',b(d.named),b(d.keeper),b(d.others)));wrap('day',(w,n)=>p('day',n));
 wrap('choose',(w,n,f)=>{p('play',w.play);p('choose',n,...w.R.map((_,i)=>f(i)))});wrap('returned',(w,i,n,m,g,x)=>{p('play',w.play);p('returned',i,n,b(m),b(g),b(x))});wrap('died',(w,q,n,a,l)=>p('died',q,n,a,l));
 wrap('floors',(w,n,v)=>p('floors',n,...v.flatMap(x=>[b(x.shut),x.price,x.full])));
 const o=run(style,{seed,days:60,after:30});Object.assign(P,keep);p('end',...o.w.h.map(h=>h.purse),...o.w.p.map(q=>q.cash),...o.w.p.map((_,i)=>o.w.take(i)),...o.w.a.map((_,i)=>['fear','need','blood','care','glad',''].indexOf(o.w.mood(i,777))));return L.join('\n')+'\n'};
if(arg('parity','')){for(const [i,s] of ['normal','robber','six_worst'].entries())fs.writeFileSync(arg('parity','')+i,parity(s,11+i));process.exit(0)}
// --first: what an attentive player has seen or heard after an hour of play, in how many of twenty worlds, and after how many minutes
if(process.argv.includes('--first')){for(const s in STYLES){const n={},at={};for(let k=1;k<=20;k++){const f=run(s,{seed:k,days:8,after:0}).first;for(const x in f)if(f[x]<=60){n[x]=(n[x]||0)+1;(at[x]||=[]).push(f[x])}}console.log(s.padEnd(10),Object.keys(n).sort((a,b)=>n[b]-n[a]).map(x=>x+' '+n[x]+' ('+at[x].sort((a,b)=>a-b)[at[x].length>>1]+' min)').join(', '))}process.exit(0)}
if(process.argv[1]===new URL(import.meta.url).pathname&&!process.argv.includes('--quiet')){let bad=0;
 for(const style in STYLES){if(ONLY&&ONLY!==style)continue;const o=run(style),b=run(style,{ripples:false,after:0}),k={};for(const m of o.met.filter(m=>m.day<=DAYS))k[m.kind]=(k[m.kind]||0)+1;const met=o.met.filter(m=>m.day<=DAYS);
  console.log(`\n== ${style}: ${o.robs} robberies, $${Math.round(o.income)} (without Ripples $${Math.round(b.income)}), ${o.killed} killed, ${o.gone} of 107 residents dead, ${o.owners} new owners, ${o.restored} floors held, ${o.refilled} safes refilled, ${o.news} notices`);
  console.log(`   returns ${met.length} in ${Math.round(DAYS*17/60)} h of play, kinds ${JSON.stringify(k)}, tones ${JSON.stringify(met.reduce((t,m)=>(t[m.tone]=(t[m.tone]||0)+1,t),{}))}, after ${Math.round(avg(met.map(m=>m.age)))} days on average`);
  console.log(`   families ${JSON.stringify(o.stages)}, back to ordinary ${o.recover} days after they stop, missions without a giver ${o.blocked} (without Ripples ${b.blocked})`);
  console.log('   '+pad('district',13)+pad('open d10/30/60',18)+pad('least',7)+pad('food price d60',16)+pad('people least/d60',18)+pad('$ to rob avg (0 for h)',23)+pad('need unmet h (longest)',24)+'before: unmet, $0 h');
  o.stat.forEach((s,a)=>{const q=b.stat[a],cut=x=>x.slice(0,DAYS),pc=x=>Math.round(100*x)+'%';
   console.log('   '+pad(o.w.A[a].key,13)+pad([9,29,59].map(d=>pc(s.open[Math.min(d,DAYS-1)])).join(' '),18)+pad(pc(Math.min(...cut(s.open))),7)+pad(s.price[DAYS-1]+' (max '+Math.max(...cut(s.price).filter(p=>p<999))+')',16)+pad(s.left+' / '+s.talk[DAYS-1]+' ('+s.none+' h)',18)+pad(Math.round(avg(cut(s.value)))+' ('+s.robLongest+')',23)+pad(s.unmet+' ('+s.longest+')',24)+q.unmet+', '+q.noRob);
   const T=o.w.T;for(const [what,ok] of [['a need unmet for '+s.longest+' h',s.longest<=T.floorHours*2],['nothing to rob for '+s.robLongest+' h',s.robLongest<=T.robEvery*2],['nobody named for '+s.none+' h',s.none<=T.standFast+1],['prices',Math.max(...s.price.filter(p=>p<999))<=T.priceCap]])if(!ok){bad++;console.log('   FLOOR BROKEN',o.w.A[a].key,what)}});
  if(o.recover===null){bad++;console.log('   FLOOR BROKEN never recovers')}if(o.blocked){bad++;console.log('   FLOOR BROKEN missions')}
  if(new Set(met.map(m=>m.id)).size!==met.length||met.some((m,i)=>i&&m.kind===met[i-1].kind)){bad++;console.log('   two alike')}
  if(LOUD)for(const m of met)console.log('   day '+pad(m.day,4)+pad(m.id,18)+pad(m.kind,9)+pad(m.tone,7)+m.age+' days after');}
 console.log(bad?'\n'+bad+' floors broken':'\nAll floors hold');process.exit(bad?1:0)}
