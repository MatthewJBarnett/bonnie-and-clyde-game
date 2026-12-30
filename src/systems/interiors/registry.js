// The hook every interior goes through. Files named small_<name>.js in this folder are found and registered here. See docs/systems/interiors.md.
import {TOWNS} from '../../data/locations.js';
import {reportError} from '../../core/bus.js';
export const SMALL=[...TOWNS.map(t=>t.id).filter(i=>i!=='dallas'&&i!=='west_dallas'),'country','countryside','roads','farms','common','ozarks','louisiana','oklahoma','texas'];
export const defs=new Map(),listeners=new Set();
// A definition, an array of them, or {places:[...]}. A later definition with the same id replaces the earlier one.
export function register(d,from='core'){if(!d)return;if(typeof d==='function')return register(d(register),from);if(Array.isArray(d)){for(const q of d)register(q,from);return}if(d.places)return register(d.places,from);
 const id=d.id||d.loc;if(!id||(!d.build&&!d.levels)){reportError('interiors:register',new Error('bad definition from '+from+': '+(id||'no id')));return}
 const q={size:[9,10,3.2],look:{},people:[],levels:{},...d,id,from};defs.set(id,q);for(const f of listeners)f(q);return q}
export async function loadSmall(){for(const n of SMALL){let m=null;try{m=await import(`./small_${n}.js`)}catch(e){if(!/not found|glob/i.test(e?.message||''))reportError('interiors:small_'+n,e);continue}register(m?.default||m,n)}}
