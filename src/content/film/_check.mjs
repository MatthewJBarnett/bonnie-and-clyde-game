// node src/content/film/_check.mjs : places, uses and keepers exist, every line the code asks for is there, no text is too long for its place.
import fs from 'fs';import film from './film.js';import {LOC} from '../../data/locations.js';import {IDS} from '../residents/_ids.js';
let bad=0;const err=(...m)=>{bad++;console.log('ERR',...m)},ids=new Set();
for(const r of film){if(ids.has(r.id))err('twice',r.id);ids.add(r.id);
 if(r.kind==='developer'){if(!r.place===!r.use)err('place or use',r.id);if(r.place&&!LOC[r.place])err('no such place',r.place);if(r.keeper&&!IDS[r.keeper])err('no such resident',r.keeper);if(r.keeper&&IDS[r.keeper]&&IDS[r.keeper][2]!==r.place)err('works elsewhere',r.keeper);if(!(r.price>=0&&r.hours>=0))err('numbers',r.id)}
 if(r.kind==='line')for(const t of r.texts)if(!t||t.length>170)err('line',r.event,t);
 if(r.kind==='news'){if(r.headline.length>60)err('headline',r.headline);for(const m of (r.headline+r.body).matchAll(/\{(\w+)\}/g))if(!['who','WHO','Who','place','found','day','car'].includes(m[1]))err('unknown word',m[0])}
 if(/[\u2013\u2014]/.test(JSON.stringify(r)))err('dash',r.id)}
const code=new URL('../../../unreal/BonnieClyde/Source/BCMinigames/Private/',import.meta.url),text=fs.readdirSync(code).filter(f=>f.startsWith('BCFilm')).map(f=>fs.readFileSync(new URL(f,code),'utf8')).join('\n');
for(const l of text.split('\n'))for(const c of l.split(/(?:PickLine|SayLine)\(/).slice(1))for(const m of c.matchAll(/TEXT\("(\w+)"\)/g))if(!ids.has('line_'+m[1]))err('the code asks for a line nobody wrote',m[1]);
console.log(film.length,'records',bad?bad+' errors':'OK');process.exit(bad?1:0);
