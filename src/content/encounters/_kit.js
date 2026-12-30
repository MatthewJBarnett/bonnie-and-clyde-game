// Shorthand for the random encounters in this folder. Everything here returns plain JSON-safe data and never throws.
//
// HOW AN ENCOUNTER WORKS
//  It happens at an anchor the runner picks near some player. The FIRST spawn has no `at`: it stands on the anchor. Everybody else is placed next to
//  somebody already there: {spawn:'key',dx,dz}. Only far destinations name a location. So nothing here has to be measured again when the map changes.
//  One to six players: no stage needs a second person, and lists of things (collect, eliminate, rescue) can be shared out. No line is spoken by a
//  player character, because any of the ten may be the one standing there. People answer what the players DO.
//  Money, opinions and flags are in the choice that earned them, never in `rewards`, so walking away gives nothing.
//
// FIELDS OF `where` beyond ARCHITECTURE.md. All optional. A runner that does not know them still has kind, regions and night, and the scene works:
//  near:[location ids]   REQUIRED for named people to be believable: the anchor lies within 350 m of one of them. Named residents rely on this to be met where they really spend that hour
//  hours:[from,to]       game hours; from > to crosses midnight. `night` is filled in to match when the window is all dark or all light
//  weather:[ids]         clear cloudy rain storm fog heat snow duststorm: starts only in one of these
//  months:[1..12]        season
//  Also used, as in missions: requires {flags,heatMax,afterDay,beforeDay}, news {headline,body}.
// FLAGS all begin enc_. A second meeting asks for the flag of the first in `requires.flags`.
import {LOC,TOWNS} from '../../data/locations.js';
export const day=(y,m,d=1)=>Math.round((Date.UTC(y,m-1,d)-Date.UTC(1932,2,1))/864e5); // days since 1 March 1932
export const n=(spawn,dx=0,dz=0,o={})=>({spawn,dx,dz,...o});
export const L=(loc,dx=0,dz=0,o={})=>({loc,dx,dz,...o});
const line=s=>{const i=s.indexOf(': ');return[s.slice(0,i),s.slice(i+2)]};
const sp=(type,what)=>(key,id,name,at,o={})=>({key,type,[what]:id,...(name?{[type==='pickup'?'label':'name']:name}:{}),...(at?{at}:{}),...o});
const person=sp('ped','preset');
export const ped=(key,preset,name,at,o={})=>person(key,preset,name,at,{behavior:'idle',faction:'civilian',...o});
export const res=(key,preset,name,id,at,o={})=>ped(key,preset,name,at,{resident:id,essential:true,...o}); // the living resident
export const foe=(key,preset,name,at,weapon,o={})=>person(key,preset,name,at,{behavior:'hostile',faction:'criminal',weapon,...o});
export const car=(key,model,at,o={})=>({key,type:'vehicle',model,...(at?{at}:{}),...o});
export const prop=(key,id,at,o={})=>({key,type:'prop',prop:id,...(at?{at}:{}),...o});
export const pick=(key,item,label,at,o={})=>({key,type:'pickup',item,label,...(at?{at}:{}),quest:true,...o});
// ---- stages
const S=(type,o)=>({type,...o});
export const say=(...lines)=>S('dialogue',{lines:lines.map(line)});
export const go=(key,objective,o={})=>S('goto',{at:n(key),radius:7,objective,...o});
export const to=(at,objective,o={})=>S('goto',{at,radius:14,objective,...o});
export const act=(key,prompt,objective,hold=2,o={})=>S('interact',{key,prompt,objective,hold,...o});
export const actAt=(at,prompt,objective,hold=2,o={})=>S('interact',{at,prompt,objective,hold,...o});
export const take=(key,at,objective,o={})=>S('escort',{key,at,objective,failIf:[{dead:key}],...o});
export const get=(keys,objective,o={})=>S('collect',{keys,objective,...o});
export const st=S;
export const talk=(s,...lines)=>({...s,say:lines.map(line)}); // spoken while the stage is played
export const on=(s,onDone)=>({...s,onDone});
let serial=0;
// fork('prompt',['id','What the player does',{effects},[stages]],...) every branch comes back together afterwards
export const fork=(prompt,...branches)=>{const u=++serial,end='end_'+u;return[S('choice',{prompt,options:branches.map(([id,text,effects])=>({id,text,goto:id+'_'+u,effects}))}),
 ...branches.flatMap(([id,,,stages=[]],i)=>[S('label',{name:id+'_'+u}),...stages.flat(9),...(i<branches.length-1?[S('jump',{to:end})]:[])]),S('label',{name:end})]};
export const when=(flag,yes,no=[])=>{const u=++serial;return[S('jump',{to:'yes_'+u,if:{flag}}),...no.flat(9),S('jump',{to:'done_'+u}),S('label',{name:'yes_'+u}),...yes.flat(9),S('label',{name:'done_'+u})]};
const dark=h=>h>=20||h<=5,light=h=>h>=5&&h<=20;
// The runner calls a group 'town' only inside the radius of TOWNS, 'road' when driving or within 25 m of one, else 'camp' or 'wild'. With `near`, kind is corrected
// to what a group standing there would be, and left out where it could be either.
const inTown=id=>{const l=LOC[id];return!!l&&(l.type==='town'||TOWNS.some(t=>Math.hypot(t.x-l.x,t.z-l.z)<t.radius))};
const kindAt=(kind,near)=>{if(!near)return kind;const t=near.map(inTown);return t.every(Boolean)?'town':t.some(Boolean)?undefined:kind==='road'||kind==='town'?'road':undefined};
export const W=(kind,regions,o={})=>{const{hours}=o,k=kindAt(kind,o.near),w={...(k?{kind:k}:{}),regions,...o};if(hours&&w.night===undefined){const[a,b]=hours;if(a<b?(b<=5||a>=20):dark(a)&&dark(b))w.night=true;else if(a<b&&light(a)&&light(b))w.night=false}return w};
export const enc=(id,title,where,spawn,stages,o={})=>{const{weight=3,cooldownHours=72,rewards={},...rest}=o;return{id:'enc_'+id,title,weight,where,cooldownHours,...rest,spawn,stages:stages.flat(9),rewards}};
