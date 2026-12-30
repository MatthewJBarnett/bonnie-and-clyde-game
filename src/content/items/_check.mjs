// Items and shops against everything that uses them: node src/content/items/_check.mjs [-v]. Exit code 1 when something is wrong.
import fs from 'fs';import path from 'path';import {pathToFileURL} from 'url';import {LOC} from '../../data/locations.js';import {problems,SHAPES} from './_kit.js';
const C=path.resolve(import.meta.dirname,'..'),V=process.argv.includes('-v');let bad=0;const err=(...m)=>{bad++;console.log('ERR',...m)},info=(...m)=>console.log(...m);
const load=async b=>{const d=path.join(C,b),o=[];if(fs.existsSync(d))for(const f of fs.readdirSync(d).sort())if(f.endsWith('.js')&&f[0]!=='_')o.push(...[].concat((await import(pathToFileURL(path.join(d,f)))).default));return o};
const items=await load('items'),shops=await load('shops'),missions=await load('missions'),encounters=await load('encounters'),residents=await load('residents');
for(const p of problems)err('row',p);
const I=new Map();for(const i of items){if(I.has(i.id))err('item twice',i.id);I.set(i.id,i);if(!(i.price>=0&&i.sell>=0&&i.weight>=0))err('numbers',i.id);if(!SHAPES.includes(i.shape))err('shape',i.id,i.shape);if(i.as&&!items.some(x=>x.id===i.as))err('as',i.id,i.as);if(/[\u2014\u2013]/.test(i.desc+i.name))err('dash',i.id);if(!['weapon','prop','trade','quest'].includes(i.kind)&&!i.tags.includes('trade')&&i.sell>i.price&&i.price>0)err('sells for more than it costs',i.id)}
const names=new Map();for(const i of items)if(i.kind!=='quest'){const k=i.name.toLowerCase();if(names.has(k))err('same name',i.id,names.get(k));names.set(k,i.id)}
// everything missions, encounters and residents name
const quest=new Map();for(const q of items)for(const p of q.pickups||[]){const k=p.mission+'/'+p.key;if(quest.has(k))err('pickup claimed twice',k);quest.set(k,q.id)}
const used=new Set(),pick=new Set(),wants=[];const need=(id,w)=>{used.add(id);if(!I.has(id))err('unknown item',id,'in',w)};
for(const m of [...missions,...encounters]){const local=new Map();const walk=o=>{if(!o||typeof o!=='object')return;if(Array.isArray(o))return o.forEach(walk);
  if(o.type==='pickup'){local.set(o.key,o);const k=m.id+'/'+o.key;pick.add(k);if(!o.quest)need(o.item,k);else used.add(o.item);const q=quest.get(k);if(!q&&!I.has(o.item))err('pickup',k);if(!q&&o.label&&V)info('  plain item under a label:',k,o.item,'|',o.label)}
  if(o.type==='prop'&&!I.has('prop_'+o.prop))err('unknown prop',o.prop,'in',m.id);if(o.items&&!Array.isArray(o.items)&&typeof o.items==='object')for(const k in o.items)need(k,m.id);
  if(o.type==='buy'){need(o.item,m.id);wants.push([o.item,o.at,o.count||1,m])}if(o.type==='plant')need(o.item,m.id);Object.values(o).forEach(walk)};walk(m);
 const walk2=o=>{if(!o||typeof o!=='object')return;if(Array.isArray(o))return o.forEach(walk2);if((o.type==='deliver'||o.type==='collect')&&o.item&&!local.has(o.item))need(o.item,m.id+' '+o.type);Object.values(o).forEach(walk2)};walk2(m.stages)}
for(const k of quest.keys())if(!pick.has(k)&&!/sin_money/.test(k))err('no such pickup in the missions',k);
for(const r of residents)if(r.favour?.kind==='item'){need(r.favour.item,r.id);wants.push([r.favour.item,null,r.favour.count||1,{id:r.id}])}
// shops
const S=new Map(shops.map(s=>[s.id,s]));if(S.size!==shops.length){const c=new Set();for(const s of shops){if(c.has(s.id))err('shop record twice',s.id);c.add(s.id)}}
const {check}=await import('../shops/_kit.js').catch(e=>{info('no shops yet:',e.message);return{}});
if(check)check({I,S,LOC,shops,items,missions,residents,wants,err,info,V});
const kinds={};for(const i of items)kinds[i.kind]=(kinds[i.kind]||0)+1;info('items',items.length,JSON.stringify(kinds));info('used by content',used.size,'| pickups',pick.size,'of which special',quest.size);info(bad?bad+' errors':'OK');process.exit(bad?1:0);
