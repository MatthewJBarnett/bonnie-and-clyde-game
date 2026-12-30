// The hook other builders use: every small_<name>.js in this folder is found and merged here. See docs/systems/towns.md.
import {TOWNS} from '../../data/locations.js';
import {reportError} from '../../core/bus.js';
// File names that are looked for: small_<town id>.js plus these.
export const SMALL=[...TOWNS.map(t=>t.id).filter(i=>i!=='dallas'&&i!=='west_dallas'),'country','roads','common'];
export const reg={towns:{},locations:{},sites:[]};
export function merge(m,from=''){const d=m?.default||m;if(!d)return;
 for(const[id,t]of Object.entries(d.towns||{}))reg.towns[id]={...(reg.towns[id]||{}),...t,from};
 Object.assign(reg.locations,d.locations||{});if(d.sites)reg.sites.push(d.sites)}
export async function loadSmall(){for(const n of SMALL){let m=null;try{m=await import(`./small_${n}.js`)}catch(e){if(!/not found|glob/i.test(e?.message||''))reportError('towns:small_'+n,e);continue}merge(m,n)}}
