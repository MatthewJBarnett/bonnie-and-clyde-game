import {ALIKE,TURN} from './_alike.js';
import HISTORY from './_story_history.js';
import friendsOf from './_friends.js';
import twoOf from './_two.js';
import {HOUSES,TUNNELS,ROADS} from './_ground.js';
import {CAMERAS} from './_cameras.js';
import {STAGING} from './_staging.js';
import {STEPS} from './_steps.js';import {WORDS} from './_buttons.js';
// Shared shorthand for the story files. Pure data at import time: nothing here runs during play.
// Every position comes from locations.js or from _story_geo.js, which _story_geo.gen.mjs measures from the live world (roads, door fronts).
import {LOC} from '../../data/locations.js';import * as G from './_story_geo.js';import {HEADINGS} from './_unreal_headings.js';
const r1=v=>Math.round(v*10)/10,HALF=2190,clampW=v=>Math.max(-HALF,Math.min(HALF,v));
export const WANT=new Set(); // 'a>b' road routes the story asks for; the generator reads it
// An unknown place stops the tools, but must never stop the game from loading.
const bad=m=>{if(typeof window==='undefined'&&!globalThis.__storyLoose)throw Error('story: '+m);console.error('story: '+m);return{x:0,z:0}};
// A house that is no place on the map goes by its id in buildings.json (HOMES in tools/mission-places.py puts it into _ground.js).
const home=id=>{const q=!LOC[id]&&HOUSES[id];if(!q)return;const h=(180-q[4])*Math.PI/180,f=[Math.sin(h),Math.cos(h)],r=[-Math.cos(h),Math.sin(h)],R=ROADS[id];
 return{x:q[0]+f[0]*q[6]+r[0]*q[7],z:q[1]+f[1]*q[6]+r[1]*q[7],w:q[2]*2,h,l:[q[0],q[1],q[2]*2,q[3]*2],r:R?.slice(2)??[[q[0],q[1]]],i:R?.[1]??0}};
const own=id=>{const near=home(id);if(near)return near;const g=G.GEO?.[id],l=LOC[id]||bad('unknown location '+id);if(g&&Math.hypot((g.l?.[0]??g.x)-l.x,(g.l?.[1]??g.z)-l.z)<(l.radius||140))return g;
 return{x:l.x,z:l.z+14,w:8,h:0,l:[l.x,l.z,14,18],r:Array.from({length:19},(_,i)=>[l.x+(i-9)*10,l.z+22]),i:9}};
const frame=h=>({f:[Math.sin(h),Math.cos(h)],r:[-Math.cos(h),Math.sin(h)]});
const pt=(x,z,o)=>({x:r1(clampW(x)),z:r1(clampW(z)),...o});
export const facing=id=>own(id).h;
// ref says what a point means (front door, inside, behind, part of a trip). The Unreal town has other lots, doors and roads than the one these points were measured in,
// so the game looks ref up there first and falls back on x and z. docs/unreal/missions.md
// F: near the front door. right/out are as seen by somebody standing in the doorway looking at the street.
export const F=(id,right=0,out=2)=>{const g=own(id),a=frame(g.h);return pt(g.x+a.r[0]*right+a.f[0]*out,g.z+a.r[1]*right+a.f[1]*out,{ref:['front',id,right,out]})};
// I: inside, measured from the middle of the building.
export const I=(id,right=0,out=0)=>{const g=own(id),a=frame(g.h);return pt(g.l[0]+a.r[0]*right+a.f[0]*out,g.l[1]+a.r[1]*right+a.f[1]*out,{indoor:true,ref:['in',id,right,out]})};
// B: behind the building.
export const B=(id,right=0,back=6)=>{const g=own(id),a=frame(g.h),d=g.l[3]/2+back;return pt(g.l[0]+a.r[0]*right-a.f[0]*d,g.l[1]+a.r[1]*right-a.f[1]*d,{ref:['back',id,right,back]})};
// The road past the door as the map has it now (_ground.js); the older one only says which way is "ahead".
const past={};const roadOf=id=>past[id]??=(()=>{const g=own(id),q=ROADS[id];if(!q||q.length<4)return g;const r=q.slice(2),i=q[1],dir=(a,n)=>{const p=a[Math.max(0,n-1)],e=a[Math.min(a.length-1,n+1)];return[e[0]-p[0],e[1]-p[1]]};
 const a=dir(g.r,Math.min(g.r.length-1,Math.round(g.i))),b=dir(r,i),back=a[0]*b[0]+a[1]*b[1]<0;return{r:back?r.reverse():r,i:back?r.length-1-i:i,w:q[0]*2}})();
const along=(id,d)=>{const g=roadOf(id),n=g.r.length-1,t=Math.max(0,Math.min(n-.001,g.i+d/10)),i=Math.floor(t),a=g.r[i],b=g.r[i+1]||a,k=t-i,l=Math.hypot(b[0]-a[0],b[1]-a[1])||1;return{x:a[0]+(b[0]-a[0])*k,z:a[1]+(b[1]-a[1])*k,dx:(b[0]-a[0])/l,dz:(b[1]-a[1])/l,w:g.w}};
// R: on the road outside a place, d metres along it; side = metres off the centre line. RH: heading along the road there.
export const R=(id,d=0,side=0)=>{const a=along(id,d);return pt(a.x-a.dz*side,a.z+a.dx*side,{snap:'road'})};
export const RH=(id,d=0,flip)=>{const a=along(id,d);return Math.round((Math.atan2(a.dx,a.dz)+(flip?Math.PI:0))*1000)/1000};
export const RW=id=>roadOf(id).w;
// way: points along the roads between two places, at the given fractions of the trip.
export const way=(a,b,at=[.15,.3,.45,.6,.75,.9])=>{WANT.add(a+'>'+b);const A=LOC[a]||bad('unknown location '+a),Z=LOC[b]||bad('unknown location '+b);const p=G.WAYS?.[a+'>'+b],ok=p?.length>1&&Math.hypot(p[0][0]-A.x,p[0][1]-A.z)<320&&Math.hypot(p.at(-1)[0]-Z.x,p.at(-1)[1]-Z.z)<320;const P=ok?p:[[A.x,A.z],[Z.x,Z.z]];
 let T=0;const L=[0];for(let i=1;i<P.length;i++)L.push(T+=Math.hypot(P[i][0]-P[i-1][0],P[i][1]-P[i-1][1]));
 return at.map(f=>{const s=f*T;let i=1;while(i<P.length-1&&L[i]<s)i++;const k=(s-L[i-1])/((L[i]-L[i-1])||1);return pt(P[i-1][0]+(P[i][0]-P[i-1][0])*k,P[i-1][1]+(P[i][1]-P[i-1][1])*k,{snap:'road',ref:['way',a,b,f]})})};
export const on=(a,b,f)=>way(a,b,[f])[0];

// Dialogue: one "speaker: text" per line. A line starting with > adds to the line above it for other crews: "> nelson: text", "> any" or "> any: text", "> if party 2", "> if cast clyde", "> unless cast buck".
export const L=s=>{const out=[];for(const l of s.trim().split('\n').map(l=>l.trim()).filter(Boolean)){const i=l.indexOf(': ');
 if(l[0]==='>'){const last=out.at(-1),q=l.slice(1).trim(),c=/^(?:if|(unless)) (party|cast) (\w+)$/.exec(q),k=/^(\w+)(?:: (.+))?$/.exec(q);if(!last||!(c||k)){bad('crew line: '+l);continue}const w=last[2]||={};if(c)w.if={...w.if,[c[1]?'not':c[2]]:c[2]==='party'?+c[3]:c[3]};else w[k[1]]=k[2]??true;continue}
 if(i<1){bad('line without speaker: '+l);out.push(['',l])}else out.push([l.slice(0,i),l.slice(i+2)])}return out};
const lines=v=>v==null?undefined:typeof v==='string'?L(v):v;
const clean=o=>{for(const k in o)if(o[k]===undefined)delete o[k];return o};
// One camera shot. on = location id (offset turned to face its street) or '@key' (an actor; near = the location whose street frame to use).
// The frame is the one of the house in the Unreal town (_unreal_headings.js).
// off = [right, up, out] metres from the subject; look = location id, position or '@key'; to = camera travel over the shot, same frame.
export const shot=(subj,off,look,dur,text,{fov=42,to,near,lookUp}={})=>{const act=typeof subj==='string'&&subj[0]==='@',id=act?near:typeof subj==='string'?subj:near,a=frame(id?HEADINGS[id]??own(id).h:0);
 const turn=o=>[r1(a.r[0]*o[0]+a.f[0]*o[2]),o[1],r1(a.r[1]*o[0]+a.f[1]*o[2])],tgt=(q,up)=>typeof q==='string'?(q[0]==='@'?{spawn:q.slice(1)}:F(q,0,-1)):q;
 return clean({cam:clean({at:tgt(subj),from:turn(off),look:lookUp==null?tgt(look??subj):{...tgt(look??subj),dy:lookUp},fov,move:to&&turn(to)}),dur,lines:lines(text)})};
export const cut=(title,shots,x={})=>({type:'cutscene',...(title?{title}:{}),shots,...x});
// Where the actors stand for a scene: act('clyde',position,faceKeyOrPosition,clip)
export const act=(key,at,face,clip)=>clean({key,at,face:typeof face==='string'?{spawn:face}:face,clip});

const X=(o,x)=>{const s=clean({...o,...x});if(typeof s.say==='string')s.say=L(s.say);return s};
export const go=(at,objective,x)=>X({type:'goto',at,objective,radius:x?.inVehicle?14:5},x);
export const talk=(text,x)=>X({type:'dialogue',lines:lines(text)},x);
export const pick=(prompt,options,x)=>X({type:'choice',prompt,options:options.map(([id,text,to,flags,rest])=>clean({id,text,goto:to||undefined,effects:clean({flags:flags||undefined,...rest})}))},x);
export const use=(at,prompt,objective,x)=>X({type:'interact',...(typeof at==='string'&&at[0]==='@'?{key:at.slice(1)}:{at}),prompt,objective,hold:1.5},x);
export const st=(type,x)=>X({type},x);
export const label=name=>({type:'label',name});
export const jump=(to,flag)=>clean({type:'jump',to,if:flag?{flag}:undefined});
export const swap=(to,x)=>X({type:'switch',to},x);
// spawns
export const ped=(key,preset,at,x={})=>({key,type:'ped',preset,at,behavior:'idle',...x});
export const who=(key,name,preset,at,resident,x={})=>ped(key,preset,at,{name,...(resident?{resident}:{}),essential:true,...x});
export const car=(key,model,at,heading,x={})=>({key,type:'vehicle',model,at,heading,...x});
export const parked=(key,model,id,d=0,x={})=>{const w=RW(id);return car(key,model,R(id,d,(w/2-1.4)*(x.left?-1:1)),RH(id,d,x.flip),(({left,flip,...q})=>q)(x))};
export const thing=(key,item,at,label)=>({key,type:'pickup',item,at,label});
export const prop=(key,p,at)=>({key,type:'prop',prop:p,at});
export const law=(key,at,x={})=>ped(key,'deputy',at,{faction:'police',behavior:'hostile',weapon:'revolver',...x});
// The calendar: day 0 is 1 March 1932. A chapter opens on its own date, so the day is worked out from the card and the two can never disagree. A chapter dated before day 0 (1930) is a remembered prologue, outside the calendar: no afterDay.
export const dayOf=date=>{const d=/\b\d{1,2} \w+ \d{4}$/.exec(date||''),n=d?Math.round((Date.parse(d[0]+' UTC')-Date.UTC(1932,2,1))/864e5):-1;return n>=0?n:undefined};
// The chapters of 1930 lie before the calendar, which begins on 1 March 1932: a negative day.
const rememberedDay=t=>{const d=/^\d+ \w+ 1930$/.test(t)?(Date.parse(t+' UTC')-Date.UTC(1932,2,1))/864e5:0;return d<0?d:undefined};
let FRIENDS;
// Second tasks for friends: _friends.js. Each goes to the first stage from here on whose objective begins with those words.
// An entry finds its stage by "#key" (step:'key' on the stage) or by its first words. One that finds nothing costs only its own task, never the chapter: it is reported, and tools/lint-missions.mjs fails on it.
export const LOST=[];const lost=m=>{LOST.push(m);console.error('story: '+m)};const keyed=(s,start)=>start[0]==='#'&&s.step===start.slice(1);
const withFriends=(id,stages)=>{FRIENDS??=friendsOf({F,I,B,R});let i=-1;for(const [start,...friends] of FRIENDS[id]||[]){const n=start==='^'?0:stages.findIndex((s,k)=>k>i&&(start[0]==='#'?keyed(s,start):start[0]==='"'?(s.lines||(s.shots||[]).flatMap(c=>c.lines||[]))[0]?.[1].startsWith(start.slice(1)):s.objective?.startsWith(start)));if(n<0){lost(`second task: "${start}" is no objective of ${id}`);continue}stages[n].friends=friends;i=n}};
export const mission=(chapter,id,title,date,after,m)=>{withFriends(id,m.stages);return({id,title,kind:'story',chapter,theme:'story',date,giver:null,...(m.giver?{}:{auto:true}),requires:clean({missions:after?[after]:[],afterDay:dayOf(date),rememberedDay:rememberedDay(date)}),...(HISTORY[id]?{history:HISTORY[id]}:{}),...onGround(Object.assign(m,{id}))})};
export const giver=(name,preset,location,resident)=>clean({name,preset,location,resident});
// A car standing on the road between two places, pointing the way of travel (or back).
export const carOn=(key,model,a,b,f,x={})=>{const [p,q]=way(a,b,[Math.max(0,f-.02),Math.min(1,f+.02)]);const {flip,...o}=x;return car(key,model,on(a,b,f),Math.round((Math.atan2(q.x-p.x,q.z-p.z)+(flip?Math.PI:0))*1000)/1000,o)};
// branch: play the stages of the first flag that is set, else the last list. Spread into stages.
let bn=0;export const branch=(cases,other=[])=>{const n='_b'+(++bn),end=n+'_end';return[...cases.map(([f],i)=>jump(n+'_'+i,f)),...other,jump(end),...cases.flatMap(([,s],i)=>[label(n+'_'+i),...[].concat(s),jump(end)]),label(end)]};

// ---- Any crew (docs/ARCHITECTURE.md, "Any crew"). A line may carry a third item for parties other than exactly Clyde and Bonnie:
// ['clyde','text',{any:true|'text',nelson:'text',as:'driver',if:{party:2,cast:'clyde'}}]
// id: [full name, how strangers address them, how the crew does, sex]
export const NAMES={clyde:['Clyde Barrow','Mr. Barrow','Clyde','m'],bonnie:['Bonnie Parker','Miss Parker','Bonnie','f'],buck:['Buck Barrow','Mr. Barrow','Buck','m'],blanche:['Blanche Barrow','Mrs. Barrow','Blanche','f'],
 dillinger:['John Dillinger','Mr. Dillinger','John','m'],floyd:['Charley Floyd','Mr. Floyd','Charley','m'],nelson:['George Nelson','Mr. Nelson','George','m'],kelly:['Machine Gun Kelly','Mr. Kelly','Kelly','m'],
 ma_barker:['Kate Barker','Mrs. Barker','Mrs. Barker','f'],st_clair:['Stephanie St. Clair','Madame St. Clair','Stephanie','f']};
// The reference for every runner. party: cast ids in the order they joined, the AI partner included. mem: {} kept for the whole mission. here: cast ids present as ordinary actors.
// Returns [speaker,text,cast id spoken to or null], or null when the line is not said.
export function crewLine([who,text,crew],party,mem={},here=[]){const n=mem.n||={},has=id=>party.includes(id),pair=party.length===2&&has('clyde')&&has('bonnie'),c=crew||{};
 const talks=(id,t,to)=>{n[id]=(n[id]||0)+1;if(mem.last!==id)mem.before=mem.last;mem.last=id;return[id,t,to]};
 if(pair)return NAMES[who]&&has(who)?talks(who,text,null):[who,text,null];
 if(c.if&&(c.if.party>party.length||(c.if.cast&&!has(c.if.cast))||(c.if.not&&has(c.if.not))))return null;
 const word=v=>v===true?text:v,rank=a=>[...a].sort((x,y)=>(x===mem.last)-(y===mem.last)||(n[x]||0)-(n[y]||0)||(y===who)-(x===who)||party.indexOf(x)-party.indexOf(y))[0];
 const fill=(t,me,to)=>{const p=NAMES[to]||NAMES[me];if(!to)t=t.replace(/^\{other\}[,.:!?]+ *(.)/,(_,a)=>a.toUpperCase()).replace(/([.!?] )\{other\}[,.!?]+ */g,'$1').replace(/,? \{other\}(?=[.,!?])/g,'').replace(/^\{other\} */,'').trim();
  const sex=NAMES[me]||p;return t.replaceAll('{other}',p[2]).replaceAll('{name}',p[1]).replaceAll('{full}',p[0]).replaceAll('{me}',sex[0]).replaceAll('{crew}',party.map(i=>NAMES[i][0]).join(', ').replace(/, ([^,]*)$/,' and $1')).replace(/\{([^{}|]*)\|([^{}|]*)\}/g,(_,m,f)=>sex[3]==='m'?m:f)};
 if(NAMES[who]&&!(here.includes(who)&&!has(who))){const roles=mem.as||={},own=party.filter(id=>id===who||c[id]);let id;
  if(c.as){const free=a=>{const f=a.filter(x=>!Object.values(roles).includes(x));return f.length?f:a};id=roles[c.as]||=has(who)?who:rank(free(own.length?own:party));if(id!==who&&!c[id]&&!c.any)return null}
  else{id=own.length?rank(own):c.any?rank(party):null;if(id&&id===mem.last&&id!==who&&mem.for!==who&&c.any&&party.length>1)id=rank(party)}
  if(!id)return null;mem.for=who;
  const to=[mem.last,mem.before,...party].find(x=>x&&x!==id&&has(x))||null;return talks(id,fill(word(c[id]??(id===who?true:c.any)),id,to),to)}
 const role=c.as&&mem.as?.[c.as];let to=role||(has(mem.last)?mem.last:party[0]);const k=role||c[to]?to:party.find(id=>c[id]);if(k)to=k;return[who,fill(word(c[to]??c.any??true),null,to),to]}
// Every other text a mission shows (objective, prompt, option, card, news, epilogue) for such a party.
export const crewText=(m,text,party)=>party.length===2&&party.includes('clyde')&&party.includes('bonnie')?text:m.crew?.text?.[text]??text;
// Bottom of a file: withCrew(missions,{sm_id:{cast:['clyde'],limp:true,text:{'the start of a text':'what other crews read'}}}). cast: the mission needs one of these in the party.
// Points against the real ground (_ground.js, tools/mission-places.py). The files measure from the middle of a place; this turns what cannot be meant into what is meant, and moves nothing else:
// a point a few steps from the middle of a house one can enter is inside it, and not outside its nearest wall; mine and storm drain lie where the map has them; a cellar lies under its house.
const BELOW=new Set(['mine','tunnel','drain','cellar']),inHouse=(h,x,z)=>{const a=h[4]*Math.PI/180,n=-(z-h[1]),e=x-h[0];return Math.abs(n*Math.cos(a)+e*Math.sin(a))<h[3]&&Math.abs(-n*Math.sin(a)+e*Math.cos(a))<h[2]};
const nearest=(ids,x,z)=>{let b;for(const id of ids)for(const p of TUNNELS[id]||[]){const d=Math.hypot(p[0]-x,p[1]-z);if(!b||d<b.d)b={d,p,id}}return b};
const grounded=p=>{const deep=[p.layer,p.level].find(w=>BELOW.has(w)),loc=p.loc||p.ref?.[1],l=LOC[loc];if(p.spawn||(!l&&p.x==null))return p;
 const o=p.loc&&HOUSES[p.loc],x=p.x??(o?o[0]:l.x)+(p.dx||0),z=p.z??(o?o[1]:l.z)+(p.dz||0); // as the game does: from the middle of the house, where there is one
 if(!deep&&p.ref&&HOUSES[loc]?.[10]&&!p.side&&!p.snap&&!p.indoor&&!p.layer&&!p.level&&(p.ref[0]==='back'&&p.ref[3]<-1||p.ref[0]==='front'&&p.ref[3]<-1.5))return{...p,side:'in'}; // "six metres in from the back wall"
 if(!deep){const h=p.loc&&HOUSES[p.loc];return h&&h[10]&&!p.ref&&!p.side&&!p.snap&&!p.indoor&&!p.layer&&!p.level&&(p.dx||p.dz)&&(Math.hypot(p.dx||0,p.dz||0)<=7.2&&inHouse(h,x,z)||inHouse([h[0],h[1],h[2]-3,h[3]-3,h[4]],x,z))?{...p,side:'in'}:p}
 const mine=LOC.commerce_mine,off=Math.hypot(x-mine.x,z-mine.z);
 if(deep!=='drain'&&off<130){const T=TUNNELS.lead_mine,q=T[Math.min(T.length-1,1+Math.round(off/6))];return{x:q[0],z:q[1],level:'tunnel'}}
 if(deep==='drain'){const b=nearest(['storm_drain','elm_branch'],x,z);return b&&b.d>20?{x:b.p[0],z:b.p[1],level:'drain'}:p}
 const h=deep==='cellar'&&loc&&HOUSES[loc];if(!h||nearest(Object.keys(TUNNELS),x,z).d<60&&!inHouse(h,x,z))return p;
 const r=p.ref?p.ref[2]:p.dx||0,f=p.ref?p.ref[3]:p.dz||0,cap=(v,n)=>Math.max(-n,Math.min(n,v));return{x:h[0],z:h[1],indoor:true,level:'cellar',ref:['in',loc,r1(cap(r,Math.max(0,h[2]-1.5))),r1(cap(f,Math.max(0,h[3]-1.5)))]}};
// "Thirty metres in front of the store": further off than 15 m the game takes x and z as they are, and those come from an older town plan. So they are worked out again from the real house.
const farOff=p=>{const [k,id,r,o]=p.ref,h=HOUSES[id];if(!h||k==='way'||(Math.abs(r)<=15&&Math.abs(o)<=15))return;const a=h[4]*Math.PI/180;let u,v;
 if(k==='front'){const[,,,,,,eu,ev,ou,ov]=h,d=o-1.1;u=eu+ou*d-ov*r;v=ev+ov*d+ou*r}else if(k==='back'){u=-h[3]-o;v=r}else{u=o;v=r}
 p.x=r1(h[0]+u*Math.sin(a)+v*Math.cos(a));p.z=r1(h[1]-u*Math.cos(a)+v*Math.sin(a))};
const allFar=o=>{if(Array.isArray(o))o.forEach(allFar);else if(o&&typeof o==='object'){if(Array.isArray(o.ref)&&o.x!=null)farOff(o);for(const k in o)allFar(o[k])}};
// Cameras that would look at a wall hang elsewhere (_cameras.js). The author's place has to be the one that was replaced: whoever moves a camera by hand is not overruled.
const hang=m=>{const T=CAMERAS[m.id];if(T)m.stages.forEach((s,i)=>s.shots?.forEach((c,n)=>{const f=c.cam?.from,q=f&&T.find(([a,,at])=>at[1]===n&&a.every((v,k)=>Math.abs(v-f[k])<.06)&&Math.abs(at[0]-i)<=6);if(q)c.cam.from=q[1]}))};
// Where people stand in a scene when the author did not say, and cameras that would miss whoever speaks (_staging.js, tools/mission-scenes.py). A mark or a camera set by hand afterwards wins.
const direct=m=>{const T=STAGING[m.id];if(T)for(const i in T){const s=m.stages[i];if(!s?.shots)continue;for(const [n,was,now] of T[i].cams){const c=s.shots[n]?.cam;if(c?.from&&was.every((v,k)=>Math.abs(v-c.from[k])<.06))c.from=now}
 for(const q of T[i].place)if(!s.place?.some(o=>o.key===q.key))(s.place??=[]).push(structuredClone(q))}};
// A camera and what it films a step from the middle of the same house: both inside.
const inThere=c=>{for(const k of['at','look'])if(c.cam?.[k]&&BELOW.has(c.cam[k].level||c.cam[k].layer))c.cam[k]=grounded(c.cam[k]);const a=c.cam?.at,b=c.cam?.look;if(!a?.loc||a.loc!==b?.loc)return;const x=grounded(a),y=grounded(b);if((x!==a||y!==b)&&[a,b].every(p=>Math.hypot(p.dx||0,p.dz||0)<=7.2)){c.cam.at={...a,side:'in'};c.cam.look={...b,side:'in'}}};
export const onGround=m=>{for(const s of m.stages)delete s.step;hang(m);direct(m);for(const s of m.stages)s.shots?.forEach(inThere);allFar(m.spawn);allFar(m.stages);allFar(m.setup);const fix=o=>{if(o?.at&&typeof o.at==='object'&&o.type!=='vehicle'&&!o.inVehicle)o.at=grounded(o.at)};
 for(const q of m.spawn||[])fix(q);for(const s of m.stages){fix(s);for(const k of['spawn','place','steps'])for(const q of s[k]||[])fix(q);for(const j of s.friends||[])for(const q of j.steps)fix(q);
  for(const k of['path','checkpoints'])if(s[k])s[k]=s[k].map(p=>p&&typeof p==='object'&&[p.layer,p.level].some(w=>BELOW.has(w))?grounded(p):p)}return m};
// Side missions with friends: _two.js.
let TWO;const begins=(s,start)=>start[0]==='"'?(s.lines||(s.shots||[]).flatMap(c=>c.lines||[]))[0]?.[1].startsWith(start.slice(1)):s.objective?.startsWith(start);
const withTwo=m=>{const t=(TWO??=twoOf({F,I,B}))[m.id];if(!t)return;const put=(start,x)=>{const n=m.stages.findIndex(s=>keyed(s,start)||begins(s,start));if(n<0)lost(`for two: "${start}" is no objective of ${m.id}`);else x(n)};
 for(const [start,...jobs] of t.tasks||[])put(start,n=>{m.stages[n].friends=jobs});
 for(const [start,flag,line,prompt,options] of t.then||[])put(start,n=>m.stages.splice(n,0,jump(flag+'_yes',flag),jump(flag+'_end'),label(flag+'_yes'),talk(line),pick(prompt,options.map(([text,effects],i)=>[flag+'_'+i,text,'',undefined,effects])),label(flag+'_end')))};
// Short goals, buttons and answers (_steps.js). Last of all: everything else finds its stage by the author's own words.
// side_showbiz.js does not come through withCrew: tools/export-data.mjs and lint-missions.mjs call this for every mission, and it works only once.
const STEPPED=new Set();
export const stepped=m=>{const t=STEPS[m.id];if(!t||STEPPED.has(m))return m;STEPPED.add(m);if(t.title)m.title=t.title;if(t.info)m.info=t.info;if(t.news)m.news=t.news;if(t.blurb){if(m.crew?.text)delete m.crew.text[m.blurb];m.blurb=t.blurb}
 const found=Object.entries(t.steps||{}).map(([was,now])=>{const hit=m.stages.filter(s=>s.objective===was);if(!hit.length)lost(`steps: "${was}" is no objective of ${m.id}`);return[hit,now]});for(const [hit,now] of found)for(const s of hit)s.objective=now;
 for(const [was,now] of Object.entries({...t.words,...WORDS[m.id]})){let n=0;for(const s of m.stages){for(const k of['prompt','failMessage'])if(s[k]===was){s[k]=now;n++}for(const o of s.options||[])if(o.text===was){o.text=now;n++}}if(!n)lost(`steps: "${was}" is no button, question or answer of ${m.id}`);if(m.crew?.text)delete m.crew.text[was]}
 // Spoken lines that ask for something nobody can do. The recording stays, nobody says it.
 for(const text of t.unsaid||[]){let n=0;const hit=l=>text.endsWith('...')?l[1].startsWith(text.slice(0,-3)):l[1]===text;for(const s of m.stages.flatMap(s=>s.town?[s,s.town]:[s]))for(const k of['say','lines'])if(s[k])s[k]=s[k].filter(l=>!hit(l)||!++n);if(!n)lost(`steps: nobody says "${text}" in ${m.id}`)}return m};
// The job as the small game has it, out of the finished stages of the long one: called by export-data.mjs and lint-missions.mjs after everything else. S finds a stage by its goal, by its question after a "?", or by the beginning of its first line after a ", or an ending after a "#".
export const inTown=m=>{const t=STEPS[m.id]?.town;if(!t||m.town)return m;const find=(name,n=0)=>{const hit=m.stages.map((s,i)=>i).filter(i=>name[0]==='#'?m.stages[i].type==='ending'&&m.stages[i].id===name.slice(1):name[0]==='"'?begins(m.stages[i],name):name[0]==='?'?m.stages[i].prompt===name.slice(1)&&m.stages[i].type==='choice':m.stages[i].objective===name);if(hit.length<=n){lost(`town: no step "${name}" in ${m.id}`);return 0}return hit[n]};
 const S=(name,n)=>structuredClone(m.stages[find(name,n)]);S.after=name=>structuredClone(m.stages.slice(find(name)+1));
 const without=(s,...starts)=>{for(const k of['say','lines'])if(s[k])s[k]=s[k].filter(l=>!starts.some(x=>l[1].startsWith(x)));return s};
 m.town={title:t.title??m.title,...(t.giver?{giver:t.giver}:{}),...(t.info?{info:t.info}:{}),...(t.rewards?{rewards:t.rewards}:{}),...(t.epilogue!=null?{epilogue:t.epilogue}:{}),stages:t.stages({S,F,B,jump,label,without}).map(clean)};
 const names=m.town.stages.filter(s=>s.type==='label').map(s=>s.name);for(const s of m.town.stages)for(const g of[s.to,s.failGoto,...(s.options||[]).map(o=>o.goto)])if(g&&!names.includes(g))lost(`town: "${g}" leads nowhere in ${m.id}`);return m};
export const withCrew=(list,table)=>{for(const m of list){withTwo(m);onGround(m);if(ALIKE[m.id])m.alike=ALIKE[m.id];if(TURN[m.id])m.turn=TURN[m.id];const t=table[m.id];if(!t)continue;if(t.cast)m.requires={...m.requires,cast:t.cast};if(t.limp)m.setup={...m.setup,limp:['bonnie']};
 if(t.text){const all=[m.blurb,m.epilogue,m.news?.headline,m.news?.body,...m.stages.flatMap(s=>[s.objective,s.prompt,s.failMessage,s.title,s.text,...(s.options||[]).map(o=>o.text)])].filter(Boolean),out={};
  for(const [k,v] of Object.entries(t.text)){const f=[...new Set(all.filter(x=>x.startsWith(k)))];if(f.length!==1)bad(`crew text "${k}" matches ${f.length} texts in ${m.id}`);else out[f[0]]=v}m.crew={text:out}}}
 for(const m of list)stepped(m);
 for(const k in table)if(!list.some(m=>m.id===k))bad('crew table: no mission '+k);return list};
