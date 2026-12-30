// Shorthand for the records of this folder. docs/RIPPLES.md explains the idea, _web.js the arithmetic. Everything returned is plain JSON-safe data.
//
// RECORDS, all in ripples.json, told apart by `record`
//  tuning     the numbers of the arithmetic
//  area       {places:[ids], needs:{food,fuel,doctor,guns:[place ids, own ones first]}, minRob: dollars that must always be there to steal}
//  place      {area, value: dollars an ordinary robbery brings, cooldown: days until the economy fills the safe, bank, insured, payroll: the wages of the houses that work here are in it}
//  house      a family with a purse. {name, area, home, earner, job, work, credit, bank, thin: lives from Friday to Friday}
//  trace      an object, or one true thing, that travels. {on:[deed words], area?, steps:[hours after the deed at which each step begins]}
//  return     what comes back face to face. {scene: encounter id, kind, tone, link 1 to 3, when, after: hours since the deed, line: what the last page of the game says}
//             when = house:<id>:<stage>[|<stage>] , trace:<id>:<step> , owner:<area> (a place there has a new owner) , fear:, need:, blood:, care:<area or any>
//  standin    who takes over from a resident who is dead. {resident, name, gender, kin, line}
//  newcomer   names and first words for the third and the thirtieth
//  voice      lines people say in passing: blood care need glad
//  situation  what grows out of damage: {when, headline, body, hours: quiet time before it may be printed again}
import {LOC,regionAt} from '../../data/locations.js';
import {enc,W} from '../encounters/_kit.js';
export * from '../encounters/_kit.js';
const rows=s=>s.trim().split('\n').map(l=>l.split('|').map(x=>x.trim())).filter(r=>r[0]);
const list=s=>(s||'').split(/\s+/).filter(Boolean);
export const rec=(record,id,o)=>({id:record+':'+id,record,key:id,...o});
export const areas=s=>rows(s).map(([id,name,minRob,places,food,fuel,doctor,guns])=>rec('area',id,{name,minRob:+minRob,places:list(places),needs:{food:list(food),fuel:list(fuel),doctor:list(doctor),guns:list(guns)}}));
export const houses=s=>rows(s).map(([id,name,area,home,earner,job,work,credit,bank,thin])=>rec('house',id,{name,area,home,earner,job,work:work||'',credit:credit||'',bank:bank||'',thin:thin==='thin'}));
export const traces=s=>rows(s).map(([id,on,steps,what])=>rec('trace',id,{on:list(on),steps:list(steps).map(Number),what}));
export const standins=s=>rows(s).map(([resident,name,gender,kin,line])=>rec('standin',resident,{resident,name,gender,kin,line}));
export const situations=s=>rows(s).map(([id,when,hours,headline,body])=>rec('situation',id,{when,hours:+hours,headline,body}));
// A return and its scene. `near`: the scene happens within 350 m of one of these.
export const SCENES=[],RETURNS=[];
export const back=(id,kind,tone,link,when,after,title,near,where,spawn,stages,line)=>{
 const regions=[...new Set(near.map(l=>regionAt(LOC[l].x,LOC[l].z).id))],scene='enc_rip_'+id;
 // The flag is raised by the code when this return has been chosen, and only then. Heavy, so that it is what happens next.
 SCENES.push(enc('rip_'+id,title,W('road',regions,{near,...where}),spawn,stages,{weight:60,cooldownHours:1,once:true,requires:{flags:{['rip_'+id]:true}}}));
 RETURNS.push(rec('return',id,{scene,flag:'rip_'+id,kind,tone,link,when,after,near,line}))};
