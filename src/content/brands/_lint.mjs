// node src/content/brands/_lint.mjs    counts, broken references, names already in use, jokes in the wrong place.
import fs from 'fs';import path from 'path';import {LOC,ROAD_LINKS} from '../../data/locations.js';import {problems,APPEARS} from './_kit.js';
const here=import.meta.dirname,C=path.join(here,'..'),R=[];for(const f of fs.readdirSync(here).filter(f=>f.endsWith('.js')&&f[0]!=='_'))R.push(...(await import('./'+f)).default);
const walk=d=>fs.readdirSync(d,{withFileTypes:true}).flatMap(e=>e.isDirectory()?walk(path.join(d,e.name)):/^[^_].*\.js$/.test(e.name)?[path.join(d,e.name)]:[]);
const load=async b=>(await Promise.all(walk(path.join(C,b)).map(f=>import(f)))).flatMap(m=>[].concat(m.default));
const bad=[...problems],err=m=>bad.push(m),by={};for(const r of R)(by[r.record]||=[]).push(r);
const ids=new Set(),missions=new Set((await load('missions')).map(m=>m.id)),brand=new Set(by.brand.map(b=>b.id)),roads=new Set(ROAD_LINKS.flatMap(([a,b])=>[a+'>'+b,b+'>'+a]));
const places=new Set([...Object.keys(LOC),'kilgore','grapevine','stringtown','all_towns','dallas']);
const SOLEMN=['ambush_site','grapevine_road'],NOJOKE=/no joke|chalk:|nobody should/i;
for(const r of R){if(ids.has(r.id))err('twice: '+r.id);ids.add(r.id);if(r.brand&&!brand.has(r.brand)&&r.brand!=='-')err(r.id+': brand '+r.brand);if(r.studio&&!brand.has(r.studio))err(r.id+': studio '+r.studio);if(r.church&&!brand.has(r.church)&&!places.has(r.church))err(r.id+': church '+r.church);
 for(const x of r.rivals||[])if(!brand.has(x))err(r.id+': rival '+x);if(r.road&&!roads.has(r.road.join('>')))err(r.id+': no road '+r.road.join('>'));
 for(const a of r.at||[]){if(!places.has(a))err(r.id+': place '+a);if(SOLEMN.includes(a)&&!NOJOKE.test(r.note||''))err(r.id+': no jokes at '+a)}
 for(const w of [r.when,...(r.later||[]).map(l=>l.when),...(r.steps||[]).map(s=>s.when)]){if(!w)continue;for(const k of ['after','not'])if(w[k]&&!missions.has(w[k]))err(r.id+': mission '+w[k]);for(const k of ['from','before'])if(w[k]&&!/^193[234]-\d\d(-\d\d)?$/.test(w[k]))err(r.id+': date '+w[k]);if(w.at&&!places.has(w.at))err(r.id+': deed at '+w.at)}
 for(const s of r.steps||[])for(const a of s.at)if(!places.has(a))err(r.id+': place '+a);
 for(const n of r.names||[])if(n.brand&&!brand.has(n.brand))err(r.id+': '+n.text+' brand '+n.brand);
 if(r.steps){let d='';for(const s of r.steps)if(s.when.from){const f=s.when.from;if(f<d)err(r.id+': steps out of order '+f);d=f}}}
// Names other content already owns; the list says which we mean.
const MEANT=new Set(["Crail's Liver Tonic","Dr. Purcell's Vitality Crystals",'Golden Acre Flour','Tri-State Powder & Fuse','Ranger Bob of the Rio Grande','Golden Acre Flour, WDT']);
const used=new Map();for(const b of ['residents','shops','items','missions','encounters'])for(const x of await load(b))for(const n of [x.name,x.title])if(n)used.set(n.toLowerCase(),b);
const news=fs.readFileSync(path.join(C,'news/_kit.js'),'utf8').toLowerCase();
for(const b of by.brand){for(const n of [b.name,b.owner])if(n&&!MEANT.has(n)&&(used.has(n.toLowerCase())||news.includes("name:'"+n.toLowerCase())))err(b.id+': name used in '+(used.get(n.toLowerCase())||'news')+': '+n);if(b.motto&&b.joke.length<15)err(b.id+': joke')}
for(const x of [...(by.film||[])])if(used.has(x.title.toLowerCase()))err(x.id+': title used');
// Real names that must not slip in.
const REAL=/\b(coca.?cola|pepsi|dr\.? pepper|burma.?shave|lucky strike|camels|chesterfield|listerine|gillette|goodyear|firestone|texaco|sinclair|mobil|gulf oil|heinz|kellogg|quaker|sears|montgomery ward|woolworth|hershey|wrigley|ivory soap|pinkerton|paramount|metro-goldwyn|warner|radithor|geritol|lydia pinkham|frigidaire|hoover vacuum|roosevelt|huey long|ferguson|hitler|capone|garbo|clark gable|chaplin|tarzan|king kong|buick|chrysler|packard)\b/i;
for(const r of R){const m=JSON.stringify(r).match(REAL);if(m)err(r.id+': real name '+m[0])}
const T=new Map();for(const r of R)for(const s of [r.motto,...(r.slogans||[]),r.headline,r.text])if(s&&s.length>12){{const o=T.get(s);if(o&&o.id!==r.id&&(!r.brand||(o.brand||o.id)!==r.brand))err('same line: '+s+' ('+o.id+', '+r.id+')');T.set(s,r)}}
const NEED={brand:260,billboard:60,rhyme_boards:24,film:40,election:30,handbill:40,window_card:60,mark:80,church_board:30,epitaph:30,place_name:60,running:25};for(const[k,n]of Object.entries(NEED))if((by[k]||[]).length<n)err(`${k}: ${(by[k]||[]).length} of ${n}`);
const g={};for(const b of by.brand)g[b.group]=(g[b.group]||0)+1;const a={};for(const b of by.brand)for(const x of b.appears)a[x]=(a[x]||0)+1;for(const k of Object.keys(APPEARS))if(!a[k])err('appears never used: '+k);
if(process.argv.includes('-v'))console.log(g,a);
console.log(Object.fromEntries(Object.entries(by).map(([k,v])=>[k,v.length])),'business names',by.building_names.reduce((n,t)=>n+t.names.length,0));for(const b of bad)console.log('ERR',b);console.log(bad.length?bad.length+' problems':'OK');process.exitCode=bad.length?1:0;
