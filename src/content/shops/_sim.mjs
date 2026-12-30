// A paper player walks through the six chapters: node src/content/shops/_sim.mjs. Fails when a typical player's wallet leaves the bands of balance:curve.
import fs from 'fs';import path from 'path';import {pathToFileURL} from 'url';
const C=path.resolve(import.meta.dirname,'..'),load=async b=>{const d=path.join(C,b),o=[];for(const f of fs.readdirSync(d))if(f.endsWith('.js')&&f[0]!=='_')o.push(...[].concat((await import(pathToFileURL(path.join(d,f)))).default));return o};
const items=new Map((await load('items')).map(i=>[i.id,i])),shops=new Map((await load('shops')).map(s=>[s.id,s])),missions=await load('missions'),R=shops.get('balance:robbery');
const avg=r=>r==null?0:Array.isArray(r)?(r[0]+r[1])/2:r;
const lootValue=t=>{const L=shops.get('loot:'+t);if(!L)return 0;const w=L.rows.reduce((s,r)=>s+r.weight,0);return avg(L.rolls)*(1-L.nothing)*L.rows.reduce((s,r)=>s+r.weight/w*(r.money?avg(r.money):(items.get(r.item)?.sell||0)*avg(r.count)*.85),0)};
export function take(id,crew=1,payday=false){const r=shops.get(id).robbery,k=R.crewTake[crew],P=n=>avg(payday&&r['payday_'+n]||r[n])*k;const L=payday&&r.payday_loads||r.loads||1,each=r.loads?Math.max(1,Math.floor(((r.alarm||90)-20)/(r.load_s*2))):9;const carried=Math.min(1,each*crew/L);
 return Math.round(P('till')+(P('office')+P('casino')+P('vault'))*carried+(r.table?lootValue(r.table)*avg(r.items||0)*carried:0))}
// ---- what each chapter brings
const day=[0,157,386,466,684,766,1e9],inner=m=>{let s=0;const w=o=>{if(!o||typeof o!=='object')return;if(typeof o.money==='number'&&o!==m.rewards)s+=o.money>0?o.money*.4:o.money*.5;for(const k in o)w(o[k])};w(m.stages);return s};
const ch=m=>m.kind==='story'?m.chapter??+(/^st_(\d+)/.exec(m.id)?.[1]||1):0,storyCh=n=>n<=6?0:n<=12?1:n<=18?2:n<=24?3:n<=29?4:5;
const styles={
 careful:{side:.75,crew:1,jobs:[['cafe',0]],per:[1,1,1,1,1,1],banks:[[],[],[],[],[],[]],spend:.55,give:.02},
 typical:{side:.6,crew:1,per:[3,4,3,4,3,2],banks:[['grapevine_bank'],['gibsland_bank'],['joplin_jeweler'],['boise_bank','platte_store'],['dallas_station'],[]],spend:.62,give:.05},
 greedy:{side:.4,crew:1,per:[9,10,8,10,8,6],banks:[['grapevine_bank','dallas_speakeasy'],['gibsland_bank','joplin_bank'],['joplin_jeweler','joplin_bank!'],['kilgore_bank!','grapevine_bank'],['dallas_bank','dallas_mansion'],['kilgore_bank']],spend:.5,give:0},
 six:{side:.6,crew:6,per:[3,3,3,3,2,2],banks:[['grapevine_bank','gibsland_bank'],['joplin_bank','dallas_mansion'],['joplin_bank!','joplin_jeweler'],['kilgore_bank!','boise_bank'],['dallas_bank!'],['kilgore_bank']],spend:.62,give:.1}};
const small=['use:cafe','use:grocery','use:general','use:garage','use:drugs','use:hotel'],B=shops.get('balance:curve').chapters;let bad=0;
const living=[70,120,60,240,160,110]; // food, gas, rooms, rounds, doctors and the car for one person over the chapter
console.log('per person       '+B.map(b=>('ch'+b.id).padStart(14)).join(''));
for(const[n,s]of Object.entries(styles)){let w=12;const row=[];for(let c=0;c<6;c++){let inc=0;for(const m of missions){if(/^bk_/.test(m.id))continue; // bank jobs are counted below, as robberies
   const k=m.kind==='story'?storyCh(+(/^st_(\d+)/.exec(m.id)?.[1]||1)):day.findIndex((d,i)=>(m.requires?.afterDay||0)>=d&&(m.requires?.afterDay||0)<day[i+1]);if(k===c)inc+=((m.rewards?.money||0)+inner(m)+Object.entries(m.rewards?.items||{}).reduce((a,[i,q])=>a+(items.get(i)?.sell||0)*q,0))*(m.kind==='story'?1:s.side)/(s.crew>1?Math.sqrt(s.crew):1)}
  let rob=0;for(let i=0;i<s.per[c];i++)rob+=take(small[i%small.length],Math.min(s.crew,2))/Math.min(s.crew,2);for(const b of s.banks[c])rob+=take(b.replace('!',''),s.crew,b.endsWith('!'))/s.crew;
  w+=inc+rob-living[c];const extra=Math.max(0,w)*s.spend;w-=extra;w-=w*s.give;row.push(`${Math.round(inc)}+${Math.round(rob)}=${Math.round(w)}`.padStart(14));if(n==='typical'&&(w<B[c].wallet[0]||w>B[c].wallet[1])){bad++;console.log('ERR chapter',c+1,'typical wallet',Math.round(w),'outside',B[c].wallet)}}
 console.log(n.padEnd(17)+row.join(''))}
console.log('(missions + robberies = left after living, buying and giving)\n\nwhole take of a job by crew: 1, 2, 4, 6 people (and payday)');
for(const s of shops.values())if(s.record==='place'&&s.robbery&&(s.use==='bank'||(s.robbery.loads||0)>=2))console.log(s.id.padEnd(20),[1,2,4,6].map(c=>String(take(s.id,c)).padStart(7)).join(''),s.robbery.payday?'   payday'+[1,2,4,6].map(c=>String(take(s.id,c,true)).padStart(7)).join(''):'');
console.log('\nloot tables, average worth of one roll:',[...shops.values()].filter(s=>s.record==='loot').map(s=>s.id.slice(5)+' '+lootValue(s.id.slice(5)).toFixed(lootValue(s.id.slice(5))<10?1:0)).join(', '));
const sinks=[...shops.values()].filter(s=>s.record==='cause').reduce((a,s)=>a+s.total,0);console.log('\ncauses in all $'+sinks,'| upgrades one house $'+[...shops.values()].filter(s=>s.record==='upgrade').reduce((a,s)=>a+s.price,0));
process.exit(bad?1:0);
