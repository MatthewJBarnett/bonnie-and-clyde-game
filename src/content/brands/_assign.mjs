// Hands out the names of building_names.js: one name to every ordinary building of buildings.json, none used twice. The same input gives the same result everywhere.
//   node src/content/brands/_assign.mjs            shows what would be used and what is short
//   node src/content/brands/_assign.mjs --write    writes Content/Data/building_names.json: [{id,surface,text,sub?,brand?,gate?}]
// A building with a name of its own (a place of the story, a named shop) keeps it. A building drawn first gets the first name of its street's order, so neighbours answer each other.
import fs from 'fs';import path from 'path';import table from './building_names.js';
const root=path.resolve(import.meta.dirname,'../../..'),data=path.join(root,'unreal/BonnieClyde/Content/Data'),B=JSON.parse(fs.readFileSync(path.join(data,'buildings.json'),'utf8'));
const read=async f=>(await import('./'+f)).default,brands=(await Promise.all(fs.readdirSync(import.meta.dirname).filter(f=>f.endsWith('.js')&&f[0]!=='_').map(read))).flat().filter(r=>r.record==='brand');
const count={};for(const b of B)count[b.name]=(count[b.name]||0)+1;
const GENERIC=/^(house|garage|warehouse|barn|farm|cabin|shed|shanty|privy|cotton shed|sod house|prairie dugout|.*\bbarn|.*\bshed|.*\bprivy.*)$/i;
const pools={};for(const t of table)if(t.record==='building_names')for(const u of t.uses)for(const w of t.towns)(pools[w+':'+u]||=[]).push(t.names)
const taken=new Set(),next=(town,use)=>{for(const list of [pools[town+':'+use],town==='deep_ellum'?pools['dallas:'+use]:null,pools['all:'+use]])for(const l of list||[])for(const n of l){const key=n.text+'|'+(n.sub||'');if(!taken.has(key)){taken.add(key);return n}}return null};
const H=table.find(t=>t.record==='households'),sold=brands.filter(b=>b.appears.includes('barn'));let hash=0;const h=s=>{hash=2166136261;for(const c of s)hash=Math.imul(hash^c.charCodeAt(0),16777619)>>>0;return hash};
const out=[],short={},homes=new Set();let barns=0,gates=0;
for(const b of [...B].sort((a,c)=>a.id<c.id?-1:1)){const own=count[b.name]===1&&!GENERIC.test(b.name)&&b.use!=='privy';if(own)continue;const t=b.district==='deep_ellum'?'deep_ellum':b.town,k=h(b.id);
 if(b.use==='home'){let i=k%H.surnames.length,name;const L='ABCDEFGHJLMNOPRSTVW';for(let j=0;;j++){const s=H.surnames[(i+j*7)%H.surnames.length],a=L[(k>>>8)%L.length+0],c=L[((k>>>13)+j)%L.length];name=`${a}. ${c}. ${s.toUpperCase()}`;if(!homes.has(name)&&[...homes].filter(x=>x.endsWith(' '+s.toUpperCase())).length<4)break;if(j>400)break}homes.add(name);const g=out.length%9===0&&gates<H.gates.length?{gate:H.gates[gates++]}:{};out.push({id:b.id,surface:'mailbox',text:name,...g});continue}
 if(b.use==='barn'){if(barns<sold.length){const s=sold[barns++];out.push({id:b.id,surface:'barn',text:s.name.toUpperCase(),sub:s.slogans[(k>>>4)%s.slogans.length],brand:s.id})}continue}
 if(b.use==='privy'&&k%6)continue; // most privies say nothing
 const n=next(t,b.use);if(!n){if(!['privy','shed','ruin','camp','motel','garage','airfield'].includes(b.use))short[t+':'+b.use]=(short[t+':'+b.use]||0)+1;continue}
 out.push({id:b.id,surface:b.use==='shed'||b.use==='privy'?'door':'sign',...n})}
const texts=out.filter(o=>o.surface!=='barn').map(o=>o.text+(o.sub?' / '+o.sub:'')),twice=texts.filter((t,i)=>texts.indexOf(t)!==i);console.log(`${B.length} buildings: ${out.length} named here, ${B.length-out.length} keep their own name or carry none; repeats ${twice.length}`,twice.slice(0,5),'short of names:',short);
if(process.argv.includes('--write'))fs.writeFileSync(path.join(data,'building_names.json'),JSON.stringify(out,null,1)+'\n');
if(twice.length||Object.keys(short).length)process.exitCode=1;
