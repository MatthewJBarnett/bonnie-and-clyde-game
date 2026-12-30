// What the sky does, as a pure function of (seed, absolute game hour, place). Nothing here is random at run time, so every player and
// every reload computes the same fronts, and skipping time simply lands further along the same plan.
import {rng,noise2,hash} from '../../core/rng.js';
import {regionAt} from '../../data/locations.js';
import {calendar} from './clock.js';
export const clamp=(v,a=0,b=1)=>v<a?a:v>b?b:v,lerp=(a,b,t)=>a+(b-a)*t,smooth=(a,b,v)=>{v=clamp((v-a)/(b-a));return v*v*(3-2*v)};
export const NAMES=['clear','cloudy','rain','storm','fog','duststorm','heat','snow'];
// cover, turbidity, haze density, rain, storm, dust, snowfall, mist, heat, wind m/s, haze colour, temperature change F
const P=(cover,turb,fog,rain,storm,dust,snow,mist,heat,wind,hex,temp)=>({cover,turb,fog,rain,storm,dust,snow,mist,heat,wind,r:(hex>>16)/255,g:(hex>>8&255)/255,b:(hex&255)/255,temp});
export const PRESET={clear:P(.26,2.5,.00019,0,0,0,0,0,0,2.6,0xa9b8c0,0),cloudy:P(.8,3.4,.00034,0,.08,0,0,0,0,4,0xa3adb2,-6),rain:P(.96,4,.0011,.6,.4,0,0,.05,0,5.5,0x98a2a8,-12),
 storm:P(1,5,.0017,1,1,0,0,.05,0,11,0x7f8a90,-16),fog:P(.62,4,.011,0,0,0,0,.55,0,.8,0xb9c0c0,-8),duststorm:P(.55,9,.004,0,.25,1,0,0,0,17,0xb07a48,-14),heat:P(.07,5.5,.0004,0,0,0,0,0,1,1.8,0xc4bfae,7),snow:P(.95,3,.0024,0,.12,0,.75,.05,0,4,0xb8c0c8,-14)};
export const KEYS=Object.keys(PRESET.clear);
export const mix=(o,p,k)=>{if(k>0)for(const n of KEYS)o[n]+=(p[n]-o[n])*k;return o};
// ---- climate tables, January first
const HIGH={texas:[56,60,68,76,83,92,96,97,89,79,67,57],louisiana:[57,61,69,77,84,90,93,93,88,79,67,59],arkansas:[50,55,64,74,81,89,94,94,86,75,62,52],oklahoma:[48,53,62,72,80,90,95,95,86,75,60,49],missouri:[42,47,57,68,76,86,91,90,82,70,55,44],kansas:[41,46,57,68,77,88,94,92,83,71,54,42],iowa:[29,34,47,62,73,83,88,86,77,64,46,32]};
const RAIN=[.24,.25,.3,.3,.32,.24,.16,.17,.22,.25,.25,.26],STORM=[.05,.09,.28,.45,.5,.42,.28,.25,.24,.17,.12,.05],SNOW=[.3,.24,.09,0,0,0,0,0,0,0,.08,.24],FOG=[.4,.36,.3,.22,.18,.1,.08,.12,.22,.34,.42,.42],HEAT=[0,0,0,0,.08,.4,.68,.7,.3,.03,0,0],CLOUD=[.13,.12,.1,.06,.05,-.02,-.07,-.07,-.03,0,.08,.13];
// Fourteen black blizzards were counted in 1932 and thirty-eight in 1933. The calendar here is a little stormier than the record.
const DUST={1932:[.03,.07,.2,.24,.18,.09,.05,.05,.05,.04,.03,.02],1933:[.07,.14,.36,.4,.34,.15,.1,.1,.09,.07,.07,.05],1934:[.09,.18,.42,.48,.44,.2,.14,.12,.1,.08,.08,.07]};
const FOGGY={louisiana:1.7,arkansas:1.3,texas:1,missouri:1.1,oklahoma:.7,kansas:.6,iowa:.9},HOT={texas:1,louisiana:.8,arkansas:.7,oklahoma:1.15,kansas:1.05,missouri:.75,iowa:.5};
const RID=Object.keys(HIGH);
export const dustBowl=(x,z)=>smooth(-600,-1700,x)*smooth(1000,350,z)*smooth(-2500,-2000,z); // 0..1, panhandles and western Kansas
export function plan(seed,day){const c=calendar(day),m=c.month,r=rng(hash(seed+':'+day)),out=[],T=day*24;
 const add=(kind,start,x,z,dx,dz,v,W,D,extra={})=>{const l=Math.hypot(dx,dz);out.push({id:kind+day+'_'+out.length,kind,t0:T+start,x,z,dx:dx/l,dz:dz/l,v,W,D,t1:T+start+(7400+D)/v,...extra})};
 // the first day is kept fair until dusk, when rain comes over West Dallas
 if(day===0){add('rain',15.2,-3100,1500,1,-.05,640,1900,1900);return out}
 const dust=(DUST[c.year]||DUST[1934])[m];
 if(r.chance(dust))add('duststorm',r.range(9.5,14.5),r.range(-2500,-1300),-3200,r.range(-.1,.35),1,r.range(780,960),r.range(1300,2000),r.range(1700,2800));
 if(r.chance(STORM[m])){const n=r.int(1,3);for(let i=0;i<n;i++){const tw=m>=2&&m<=6&&r.chance(.38);add('storm',r.range(9,17)+i*2.6,-3200,r.range(-2500,2300),1,r.range(-.35,.35),r.range(680,840),r.range(900,1700),r.range(1200,2100),tw?{tornado:{from:r.range(1.2,4.5),last:r.range(1.1,2),side:r.chance(.8)?1:-1}}:{})}}
 else if(r.chance(RAIN[m]*1.5))add('rain',r.range(0,20),-3300,r.range(-2400,2400),1,r.range(-.3,.3),r.range(520,680),r.range(2000,3400),r.range(2800,4800));
 if(r.chance(SNOW[m]))add('snow',r.range(0,18),r.range(-1200,1200),-3300,r.range(-.25,.25),1,r.range(480,620),3300,r.range(2600,4200),{south:m===0||m===1||m===11?r.range(-900,1700):-1000});
 return out}
// d>0 inside the front, measured back from its leading edge. lat = signed offset along the front.
export function locate(f,x,z,T,o){const ax=x-f.x,az=z-f.z;o.d=(T-f.t0)*f.v-(ax*f.dx+az*f.dz);o.lat=ax*f.dz-az*f.dx;return o}
export function power(f,T){if(T<f.t0||T>f.t1)return 0;const s=(T-f.t0)*f.v,z=f.z+f.dz*s;let k=f.fixed?1:smooth(0,.35,T-f.t0);if(f.kind==='duststorm'&&!f.fixed)k*=smooth(1900,900,z);if(f.south!==undefined)k*=smooth(f.south+500,f.south-200,z);return k}
const RAMP={duststorm:[-75,15,500],storm:[-160,220,500],rain:[-260,420,700],snow:[-300,500,800]},_o={};
export function intensity(f,x,z,T){const p=power(f,T);if(p<=0)return 0;locate(f,x,z,T,_o);const r=RAMP[f.kind];return p*smooth(r[0],r[1],_o.d)*(1-smooth(f.D-r[2],f.D,_o.d))*(1-smooth(f.W-320,f.W,Math.abs(_o.lat)))}
// The sky between fronts: cloud, morning fog, afternoon heat, blowing dust.
export function base(seed,x,z,T,out){const reg=regionAt(x,z).id,ri=RID.indexOf(reg),day=Math.floor(T/24),h=T-day*24,m=calendar(day).month,s=hash(String(seed))&0xffff;
 let c=noise2(T/11+ri*.6,ri*3.7,s)*.62+noise2(T/3.7,ri*5.1+9,s+1)*.38+CLOUD[m];if(day===0)c=Math.min(c,.46);const cloudy=smooth(.55,.74,c);
 const roll=(k,n)=>rng(hash(seed+k+reg+n))();
 const fogP=FOG[m]*FOGGY[reg],fr=day===0?1:roll('f',day);let fog=fr<fogP?smooth(3,5.2,h)*smooth(9.6,7.4,h)*(.75+.25*(1-fr/fogP)):0;
 const hr=roll('h',day);const heat=hr<HEAT[m]*HOT[reg]?smooth(10.8,13,h)*smooth(19,17,h)*(1-cloudy):0;
 mix(Object.assign(out,PRESET.clear),PRESET.cloudy,cloudy);out.cover=lerp(.1+.42*smooth(.2,.55,c),out.cover,cloudy);mix(out,PRESET.heat,heat);mix(out,PRESET.fog,fog);
 // thin ground mist around sunrise nearly every day
 out.mist=Math.max(out.mist,.09*smooth(4.4,5.8,h)*smooth(8.6,6.8,h)*(1-heat)*(m>=11||m<9?1:1.4)*(reg==='louisiana'?1.6:1));
 const db=dustBowl(x,z);if(db>0){const blow=smooth(.5,.85,noise2(T/5,40,s+2))*smooth(7,12,h)*smooth(21,17,h)*db;out.dust=Math.max(out.dust,.24*blow+.02*db);out.wind+=blow*5;out.r=lerp(out.r,.80,db*.6);out.g=lerp(out.g,.68,db*.6);out.b=lerp(out.b,.52,db*.6);out.turb+=db*1.6}
 if(reg==='louisiana'){out.fog+=.00016;out.turb+=.5}
 const hi=HIGH[reg][m]-(db>.5?2:0);out.temp+=hi-11+11*Math.cos((h-15.5)*.2618);return{cloudy,fog,heat,region:reg}}
// Everything at one place and hour. fronts: active list. Returns {name,strength}; fills out with the blended parameters.
export function sample(seed,fronts,x,z,T,out,skipBase){const b=skipBase||base(seed,x,z,T,out);let best=null,bi=0;
 for(const f of fronts){const i=intensity(f,x,z,T);if(i<=0){const p=power(f,T);if(p<=0)continue}
  const p=power(f,T);locate(f,x,z,T,_o);const side=1-smooth(f.W-100,f.W+900,Math.abs(_o.lat)),d=_o.d;
  if(d<f.D+500){if(f.kind==='duststorm'){const calm=smooth(-900,-250,d)*side*p*(1-i);out.wind=lerp(out.wind,.6,calm);const far=smooth(-2600,-300,d)*side*p*(1-i);out.r=lerp(out.r,.72,far*.35);out.g=lerp(out.g,.55,far*.35);out.b=lerp(out.b,.36,far*.35);out.turb+=far*1.2}
   else{const lead=smooth(-3200,-900,d)*(1-smooth(f.D,f.D+500,d))*side*p;out.cover=Math.max(out.cover,lerp(out.cover,.97,lead));out.storm=Math.max(out.storm,(f.kind==='storm'?.5:.15)*lead);out.heat*=1-lead;out.wind+=(f.kind==='storm'?5:1.5)*lead*(1-i)}}
  if(i>0){const t=out.temp;mix(out,PRESET[f.kind],i);out.temp=t+PRESET[f.kind].temp*i;if(i>bi){bi=i;best=f}}}
 let name=bi>.4?best.kind:b.fog>.5?'fog':b.heat>.5?'heat':out.cover>.66?'cloudy':'clear';return{name,front:best,strength:bi,region:b.region}}
