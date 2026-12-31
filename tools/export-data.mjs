// Writes the game's plain data to unreal/BonnieClyde/Content/Data/*.json. Run after changing src/data, src/content or the cast.
// Coordinates: data uses metres, +x east, +z south. Unreal uses centimetres, X north, Y east, Z up: X = -z*100, Y = x*100.
import fs from 'fs';import path from 'path';import {pathToFileURL} from 'url';import {LOC,REGIONS,ROAD_LINKS,RAIL_LINE,RAIL_SPURS,WORLD_SIZE,regionAt} from '../src/data/locations.js';
const root=path.resolve(import.meta.dirname,'..'),out=path.join(root,'unreal/BonnieClyde/Content/Data');fs.mkdirSync(out,{recursive:true});
const write=(n,d)=>{fs.writeFileSync(path.join(out,n+'.json'),JSON.stringify(d,null,1)+'\n');console.log(n,Array.isArray(d)?d.length:'')};
write('locations',Object.values(LOC).map(l=>({...l,region:regionAt(l.x,l.z).id,ux:-l.z*100,uy:l.x*100,...(l.radius?{uradius:l.radius*100}:{})})));
write('world',[{sizeMetres:WORLD_SIZE,regions:REGIONS.map(({id,name})=>({id,name})),roads:ROAD_LINKS,rail:[RAIL_LINE,...RAIL_SPURS]}]);
const {ROSTER}=await import('../src/systems/cast/roster.js');write('cast',ROSTER);
const C=path.join(root,'src/content'),walk=d=>fs.existsSync(d)?fs.readdirSync(d,{withFileTypes:true}).flatMap(e=>e.isDirectory()?walk(path.join(d,e.name)):e.name.endsWith('.js')&&e.name[0]!=='_'?[path.join(d,e.name)]:[]):[];
const buckets={};for(const f of walk(C)){const b=path.relative(C,f).split(path.sep)[0].replace(/\.js$/,'');(buckets[b]||=[]).push(...[].concat((await import(pathToFileURL(f))).default))}
{const {stepped,LOST}=await import('../src/content/missions/_story_kit.js');for(const b of ['missions','encounters'])buckets[b]?.forEach(stepped);if(LOST.length)throw Error(LOST.join('\n'))}
const {settle,lost,TOLD}=await import('../src/content/missions/_mood.js');for(const id in TOLD)if(!['missions','encounters'].some(b=>buckets[b]?.some(m=>m.id===id)))throw Error('_mood.js: no mission '+id);for(const b of ['missions','encounters'])if(buckets[b])buckets[b]=buckets[b].map(m=>{for(const x of lost(m))throw Error(`_mood.js: nobody says "${x}" in ${m.id} any more`);return settle(m)});
{const {inTown,LOST}=await import('../src/content/missions/_story_kit.js');buckets.missions?.forEach(inTown);if(LOST.length)throw Error(LOST.join('\n'))}
for(const [b,d] of Object.entries(buckets))write(b,d);
