// Checks the texts of the word and the legend: node src/content/legend/_check.mjs
import fs from 'fs';import path from 'path';import {pathToFileURL} from 'url';import {LOC,TOWNS} from '../../data/locations.js';import {problems as bad,GROUPS,TWISTS,MOODS,TOPICS,CLUES,LETTERS,HOWS,CHANNELS,DESK,BILLS,AWAYS} from './_kit.js';
const dir=import.meta.dirname,all=[];for(const f of fs.readdirSync(dir).sort())if(f.endsWith('.js')&&f[0]!=='_')all.push(...[].concat((await import(pathToFileURL(path.join(dir,f)))).default));
const K=k=>all.filter(r=>r.kind===k),need=(ok,m)=>ok||bad.push('legend '+m),ids=new Set(),R=K('rules')[0];
for(const r of all){need(!ids.has(r.id),'duplicate id '+r.id);ids.add(r.id)}
// nothing may be missing, or the game would fall silent
for(const g of GROUPS){for(const s of [0,1])need(K('rumour').some(r=>r.group===g&&r.stage===s),`rumour ${g} ${s} missing`);need(K('who').some(r=>r.group===g),`who ${g} missing`);
 for(const t of TWISTS){if(g==='killing'&&t==='kind')continue;for(const s of [2,3])need(K('rumour').some(r=>r.group===g&&r.stage===s&&r.twist===t),`rumour ${g} ${s} ${t} missing`);need(K('verse').some(r=>r.group===g&&r.twist===t),`verse ${g} ${t} missing`);need(K('headline').some(r=>r.group===g&&r.twist===t),`headline ${g} ${t} missing`)}}
for(const h of HOWS)for(const told of [true,false])need(K('how').some(r=>r.how===h&&r.told===told),`how ${h} ${told} missing`);
for(const m of MOODS){for(const k of ['greet','rhyme','poster','sign'])need(K(k).some(r=>r.mood===m),`${k} ${m} missing`);for(const p of ['open','close'])need(K('verse').some(r=>r.part===p&&r.mood===m),`verse ${p} ${m} missing`)}
for(const [set,k,f] of [[TOPICS,'note','topic'],[CLUES,'look','clue'],[LETTERS,'letter','what'],[CHANNELS,'why','channel'],[DESK,'desk','what'],[BILLS,'bill','part'],[AWAYS,'away','what'],[['bank','gift','escape','fire','arrest'],'rhyme','mood']])for(const v of set)need(K(k).some(r=>r[f]===v),`${k} ${v} missing`);
// a killing never bends kindly, and always says who it was
for(const r of all)if(r.group==='killing'){need(r.twist!=='kind',r.id+': a killing is never told kindly');const t=[r.text,r.headline,r.body,...(r.lines||[])].join(' ');need(/\{victim\}/.test(t),r.id+': a killing without a name')}
// same words twice, long texts, words we do not print
const seen=new Map();for(const r of all)for(const t of [r.text,r.headline,r.body,r.lines?.join(' ')].filter(Boolean)){const k=t.toLowerCase().replace(/[^a-z ]/g,'');need(!seen.has(k),`${r.id}: same words as ${seen.get(k)}`);seen.set(k,r.id);need(t.length<=(r.body===t?420:260),`${r.id}: too long, ${t.length}`);need(!/\b(nigg\w*|negro\w*|colou?red|wetback\w*|squaw\w*|chink\w*|gyps\w*|gypp\w*|coon\w*|darky|darkies|injun\w*|okies?|cripple\w*)\b/i.test(t),r.id+': a word we do not print')}
const people=Object.values((await import('../residents/_ids.js')).IDS).map(p=>p[0].toLowerCase()),lasts=new Set(people.map(p=>p.split(' ').at(-1)));
const REAL='bucher moore davis johnson humphrey mcginnis harryman persell wheeler murphy campbell crowson hall ellis boyd darby stone hardy kaufman'.split(' ');
for(const d of K('dead')){const last=d.name.split(' ').at(-1).toLowerCase();need(!lasts.has(last),'dead: a resident is called '+d.name);need(!REAL.includes(last),'dead: a real victim was called '+last)}need(K('dead').length>=40,'dead: too few names');
for(const c of [...K('rival'),...K('turn')])need(!c.place||LOC[c.place],c.id+': place '+c.place);need(!lasts.has('satterlee'),'the other gang has the name of a resident');for(const c of K('rival'))need(GROUPS.includes(c.group)&&c.group!=='killing',c.id+': group');
for(const s of K('said'))need(LOC[s.id.slice(5)],s.id+': no such place');
for(const n of K('node')){need(LOC[n.at],n.id+': place '+n.at);need(TOWNS.some(t=>t.id===n.town),n.id+': town '+n.town);need(['office','paper','radio','town'].includes(n.use),n.id+': use '+n.use)}for(const t of TOWNS)need(K('node').some(n=>n.use==='town'&&n.town===t.id),'no talk in '+t.id);
// flags must be set by some mission
const src=fs.readdirSync(path.join(dir,'../missions')).filter(f=>f.endsWith('.js')).map(f=>fs.readFileSync(path.join(dir,'../missions',f),'utf8')).join('\n');for(const t of K('turn'))need(src.includes(t.flag)||(/^bk_/.test(t.flag)&&src.includes(t.flag.split('_').slice(0,2).join('_'))),t.id+': no mission sets it');
if(R){need(['stages','talk','feel','amount','more'].every(k=>R[k].length===5),'rules: five stages');for(const d of Object.values(R.deeds))need(GROUPS.includes(d.group),'rules: group '+d.group);for(const h of HOWS)need(typeof R.hows[h]==='number','rules: how '+h)}else bad.push('legend: no rules');
const n={};for(const r of all)n[r.kind]=(n[r.kind]||0)+1;console.log('legend',JSON.stringify(n));for(const b of bad)console.log('ERR',b);console.log(bad.length?bad.length+' problems':'OK');process.exit(bad.length?1:0);
