export const clamp=(v,a,b)=>v<a?a:v>b?b:v;
export const dist=(a,b)=>Math.hypot(a.x-b.x,a.z-b.z);
export const headingTo=(a,b)=>Math.atan2(b.x-a.x,b.z-a.z);
export const strHash=s=>{let h=2166136261;for(let i=0;i<s.length;i++)h=Math.imul(h^s.charCodeAt(i),16777619);return h>>>0};
export const fill=(t,v)=>String(t).replace(/\{(\w+)\}/g,(m,k)=>v?.[k]??m);
export const cap=s=>s?s[0].toUpperCase()+s.slice(1):s;
export const money=n=>'$'+(Number.isInteger(n)?n:n.toFixed(2));
const DAYS=['sun','mon','tue','wed','thu','fri','sat'];
// 'sun' | 'mon-fri' | 'sat,sun' | [0,6] -> array of weekday numbers, or null for every day
export function parseDays(d){if(d==null||d==='')return null;if(Array.isArray(d))return d.map(x=>typeof x==='string'?DAYS.indexOf(x.slice(0,3).toLowerCase()):+x).filter(x=>x>=0);const out=[];
 for(const p of String(d).toLowerCase().split(',')){const[a,b]=p.trim().split('-').map(x=>DAYS.indexOf(x.slice(0,3)));if(a<0)continue;if(b===undefined||b<0)out.push(a);else for(let i=a;;i=(i+1)%7){out.push(i);if(i===b)break}}return out.length?out:null}
const hourOf=v=>{if(typeof v==='number')return v;const m=/^(\d+)(?::(\d+))?\s*(am|pm)?$/i.exec(String(v).trim());if(!m)return 0;let h=+m[1]+(+(m[2]||0))/60;if(m[3]){h%=12;if(/pm/i.test(m[3]))h+=12}return h};
export function parseRow(r){if(typeof r==='string'){const m=/^(\S+?)-(\S+)\s+(\S+)\s+(\S+)(?:\s+(\S+))?$/.exec(r.trim());return m?{from:hourOf(m[1]),to:hourOf(m[2]),at:m[3],do:m[4],days:parseDays(m[5])}:null}
 return r&&r.at!=null?{...r,from:hourOf(r.from??0),to:hourOf(r.to??24),at:r.at,do:r.do||r.activity||'idle',days:parseDays(r.days??r.day)}:null}
