// Hands out the names of building_names.js: one name to every ordinary building of buildings.json, none used twice. The same input gives the same result everywhere.
//   node src/content/brands/_assign.mjs            shows what would be used and what is short
//   node src/content/brands/_assign.mjs --write    writes Content/Data/building_names.json: [{id,surface,text,sub?,brand?,gate?}]
// A building with a name of its own (a place of the story, a named shop) keeps it. A building drawn first gets the first name of its street's order, so neighbours answer each other.
import fs from 'fs';import path from 'path';import table from './building_names.js';
const root=path.resolve(import.meta.dirname,'../../..'),data=path.join(root,'unreal/BonnieClyde/Content/Data'),B=JSON.parse(fs.readFileSync(path.join(data,'buildings.json'),'utf8'));
const read=async f=>(await import('./'+f)).default,brands=(await Promise.all(fs.readdirSync(import.meta.dirname).filter(f=>f.endsWith('.js')&&f[0]!=='_').map(read))).flat().filter(r=>r.record==='brand');
// A building that carries one of our names in buildings.json also keeps the name the plan gave it, in `plain`.
for(const b of B)if(b.plain)b.name=b.plain;
const count={};for(const b of B)count[b.name]=(count[b.name]||0)+1;
const GENERIC=/^(house|garage|warehouse|barn|farm|cabin|shed|shanty|privy|cotton shed|sod house|prairie dugout|.*\bbarn|.*\bshed|.*\bprivy.*)$/i;
const pools={};for(const t of table)if(t.record==='building_names')for(const u of t.uses)for(const w of t.towns)(pools[w+':'+u]||=[]).push(t.names)
const taken=new Set(),next=(town,use)=>{for(const list of [pools[town+':'+use],town==='deep_ellum'?pools['dallas:'+use]:null,pools['all:'+use]])for(const l of list||[])for(const n of l){const key=n.text+'|'+(n.sub||'');if(!taken.has(key)){taken.add(key);return n}}return null};
const H=table.find(t=>t.record==='households'),sold=brands.filter(b=>b.appears.includes('barn'));let hash=0;const h=s=>{hash=2166136261;for(const c of s)hash=Math.imul(hash^c.charCodeAt(0),16777619)>>>0;return hash};
const out=[],short={},homes=new Set();let barns=0,gates=0;
// Houses that became shops when all others had their names already (KIND_OF and OPENED in bc/world_buildings_lots.py): they choose last, so nobody else loses a name.
const LATE=new Set('dallas_akard_street_001 dallas_akard_street_005 dallas_akard_street_008 dallas_akard_street_010 dallas_akard_street_012 dallas_commerce_street_003 dallas_commerce_street_013 dallas_commerce_street_027 dallas_commerce_street_045 dallas_elm_street_015 dallas_good_street_031 dallas_harwood_street_003 dallas_houston_street_001 dallas_houston_street_003 dallas_houston_street_005 gibsland_bayou_street_003 gibsland_bayou_street_004 gibsland_bayou_street_006 gibsland_depot_lane_001 gibsland_depot_lane_002 gibsland_main_street_022 gibsland_main_street_024 gibsland_main_street_025 grapevine_dooley_street_003 west_dallas_eagle_ford_road_001 west_dallas_eagle_ford_road_005 west_dallas_eagle_ford_road_008 west_dallas_eagle_ford_road_010 west_dallas_eagle_ford_road_012 west_dallas_eagle_ford_road_013 west_dallas_eagle_ford_road_015 west_dallas_eagle_ford_road_016 west_dallas_eagle_ford_road_020 west_dallas_eagle_ford_road_026 west_dallas_eagle_ford_road_027 west_dallas_eagle_ford_road_029 west_dallas_eagle_ford_road_032 west_dallas_eagle_ford_road_037'.split(' '));
for(const b of [...B].sort((a,c)=>LATE.has(a.id)-LATE.has(c.id)||(a.id<c.id?-1:1))){const own=count[b.name]===1&&!GENERIC.test(b.name)&&b.use!=='privy';if(own)continue;const t=b.district==='deep_ellum'?'deep_ellum':b.town,k=h(b.id);
 if(b.use==='home'){let i=k%H.surnames.length,name;const L='ABCDEFGHJLMNOPRSTVW';for(let j=0;;j++){const s=H.surnames[(i+j*7)%H.surnames.length],a=L[(k>>>8)%L.length+0],c=L[((k>>>13)+j)%L.length];name=`${a}. ${c}. ${s.toUpperCase()}`;if(!homes.has(name)&&[...homes].filter(x=>x.endsWith(' '+s.toUpperCase())).length<4)break;if(j>400)break}homes.add(name);const g=out.length%9===0&&gates<H.gates.length?{gate:H.gates[gates++]}:{};out.push({id:b.id,surface:'mailbox',text:name,...g});continue}
 if(b.use==='barn'){if(barns<sold.length){const s=sold[barns++];out.push({id:b.id,surface:'barn',text:s.name.toUpperCase(),sub:s.slogans[(k>>>4)%s.slogans.length],brand:s.id})}continue}
 if(b.use==='privy'&&k%6)continue; // most privies say nothing
 const n=next(t,b.use);if(!n){if(!['privy','shed','ruin','camp','motel','garage','airfield'].includes(b.use))short[t+':'+b.use]=(short[t+':'+b.use]||0)+1;continue}
 out.push({id:b.id,surface:b.use==='shed'||b.use==='privy'?'door':'sign',...n})}
// Feuds need sight lines: these pairs trade places until they stand opposite each other, or side by side. Nobody loses a name.
const FEUDS=[['ott_east','ott_west','cafe'],['flivver_king','cousin_clem','parts'],['EASY COME LOANS','EASY GO LOANS','pawn'],['WARM ROOMS','WARMER ROOMS','hotel'],['AFTER THE SHOW','BEFORE THE SHOW','cafe'],['BRASS BED HOTEL','FEATHER BED HOTEL','hotel'],['bed_bug','piano_movers','warehouse'],['SATURDAY NIGHT SOLES','SUNDAY MORNING SOLES','shoes'],['CLOSE SHAVE','SHEAR MADNESS','barber']]; // by brand, or by name without THE
{const by=new Map(B.map(b=>[b.id,b])),fixed=new Set(),mark=['text','sub','brand'];
 const swap=(p,q)=>{for(const k of mark){const v=p[k];if(q[k]===undefined)delete p[k];else p[k]=q[k];if(v===undefined)delete q[k];else q[k]=v}};
 for(const[x,y,use]of FEUDS){const row=t=>out.find(o=>o.surface==='sign'&&(o.brand===t||o.text.replace(/^THE /,'')===t)&&by.get(o.id).town==='dallas'),like=u=>u==='lobby'?'hotel':u,p=row(x),q=row(y);if(!p||!q)continue;
  const dist=by.get(p.id).district==='deep_ellum',S=out.filter(o=>{const b=by.get(o.id);return o.surface==='sign'&&b.town==='dallas'&&(b.district==='deep_ellum')===dist&&like(b.use)===use&&!fixed.has(o.id)});let best;
  for(const s of S)for(const t of S){if(s.id>=t.id)continue;const a=by.get(s.id),b=by.get(t.id),d=Math.hypot(a.x-b.x,a.y-b.y)/100,turn=Math.abs((a.yaw-b.yaw+540)%360-180),face=turn>150&&d<48,side=turn<20&&d<26;const cost=d+(face?0:side?12:400);if(!best||cost<best[0])best=[cost,s,t]}
  if(!best||best[0]>300)continue;let[,s,t]=best;if(p.id!==s.id){swap(p,s)}const q2=row(y);if(q2.id!==t.id)swap(q2,t);fixed.add(s.id);fixed.add(t.id)}}
const texts=out.filter(o=>o.surface!=='barn').map(o=>o.text+(o.sub?' / '+o.sub:'')),twice=texts.filter((t,i)=>texts.indexOf(t)!==i);console.log(`${B.length} buildings: ${out.length} named here, ${B.length-out.length} keep their own name or carry none; repeats ${twice.length}`,twice.slice(0,5),'short of names:',short);
if(process.argv.includes('--write'))fs.writeFileSync(path.join(data,'building_names.json'),JSON.stringify(out,null,1)+'\n');
if(twice.length||Object.keys(short).length)process.exitCode=1;
