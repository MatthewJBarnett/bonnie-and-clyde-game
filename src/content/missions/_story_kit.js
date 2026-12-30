// Shared shorthand for the story files. Pure data at import time: nothing here runs during play.
// Every position comes from locations.js or from _story_geo.js, which _story_geo.gen.mjs measures from the live world (roads, door fronts).
import {LOC} from '../../data/locations.js';import * as G from './_story_geo.js';
const r1=v=>Math.round(v*10)/10,HALF=2190,clampW=v=>Math.max(-HALF,Math.min(HALF,v));
export const WANT=new Set(); // 'a>b' road routes the story asks for; the generator reads it
// An unknown place stops the tools, but must never stop the game from loading.
const bad=m=>{if(typeof window==='undefined'&&!globalThis.__storyLoose)throw Error('story: '+m);console.error('story: '+m);return{x:0,z:0}};
const own=id=>{const g=G.GEO?.[id],l=LOC[id]||bad('unknown location '+id);if(g&&Math.hypot((g.l?.[0]??g.x)-l.x,(g.l?.[1]??g.z)-l.z)<(l.radius||140))return g;
 return{x:l.x,z:l.z+14,w:8,h:0,l:[l.x,l.z,14,18],r:Array.from({length:19},(_,i)=>[l.x+(i-9)*10,l.z+22]),i:9}};
const frame=h=>({f:[Math.sin(h),Math.cos(h)],r:[-Math.cos(h),Math.sin(h)]});
const pt=(x,z,o)=>({x:r1(clampW(x)),z:r1(clampW(z)),...o});
export const facing=id=>own(id).h;
// F: near the front door. right/out are as seen by somebody standing in the doorway looking at the street.
export const F=(id,right=0,out=2)=>{const g=own(id),a=frame(g.h);return pt(g.x+a.r[0]*right+a.f[0]*out,g.z+a.r[1]*right+a.f[1]*out)};
// I: inside, measured from the middle of the building.
export const I=(id,right=0,out=0)=>{const g=own(id),a=frame(g.h);return pt(g.l[0]+a.r[0]*right+a.f[0]*out,g.l[1]+a.r[1]*right+a.f[1]*out,{indoor:true})};
// B: behind the building.
export const B=(id,right=0,back=6)=>{const g=own(id),a=frame(g.h),d=g.l[3]/2+back;return pt(g.l[0]+a.r[0]*right-a.f[0]*d,g.l[1]+a.r[1]*right-a.f[1]*d)};
const along=(id,d)=>{const g=own(id),n=g.r.length-1,t=Math.max(0,Math.min(n-.001,g.i+d/10)),i=Math.floor(t),a=g.r[i],b=g.r[i+1]||a,k=t-i,l=Math.hypot(b[0]-a[0],b[1]-a[1])||1;return{x:a[0]+(b[0]-a[0])*k,z:a[1]+(b[1]-a[1])*k,dx:(b[0]-a[0])/l,dz:(b[1]-a[1])/l,w:g.w}};
// R: on the road outside a place, d metres along it; side = metres off the centre line. RH: heading along the road there.
export const R=(id,d=0,side=0)=>{const a=along(id,d);return pt(a.x-a.dz*side,a.z+a.dx*side,{snap:'road'})};
export const RH=(id,d=0,flip)=>{const a=along(id,d);return Math.round((Math.atan2(a.dx,a.dz)+(flip?Math.PI:0))*1000)/1000};
export const RW=id=>own(id).w;
// way: points along the roads between two places, at the given fractions of the trip.
export const way=(a,b,at=[.15,.3,.45,.6,.75,.9])=>{WANT.add(a+'>'+b);const A=LOC[a]||bad('unknown location '+a),Z=LOC[b]||bad('unknown location '+b);const p=G.WAYS?.[a+'>'+b],ok=p?.length>1&&Math.hypot(p[0][0]-A.x,p[0][1]-A.z)<320&&Math.hypot(p.at(-1)[0]-Z.x,p.at(-1)[1]-Z.z)<320;const P=ok?p:[[A.x,A.z],[Z.x,Z.z]];
 let T=0;const L=[0];for(let i=1;i<P.length;i++)L.push(T+=Math.hypot(P[i][0]-P[i-1][0],P[i][1]-P[i-1][1]));
 return at.map(f=>{const s=f*T;let i=1;while(i<P.length-1&&L[i]<s)i++;const k=(s-L[i-1])/((L[i]-L[i-1])||1);return pt(P[i-1][0]+(P[i][0]-P[i-1][0])*k,P[i-1][1]+(P[i][1]-P[i-1][1])*k,{snap:'road'})})};
export const on=(a,b,f)=>way(a,b,[f])[0];

// Dialogue: one "speaker: text" per line.
export const L=s=>s.trim().split('\n').map(l=>l.trim()).filter(Boolean).map(l=>{const i=l.indexOf(': ');if(i<1){bad('line without speaker: '+l);return['',l]}return[l.slice(0,i),l.slice(i+2)]});
const lines=v=>v==null?undefined:typeof v==='string'?L(v):v;
const clean=o=>{for(const k in o)if(o[k]===undefined)delete o[k];return o};
// One camera shot. on = location id (offset turned to face its street) or '@key' (an actor; near = the location whose street frame to use).
// off = [right, up, out] metres from the subject; look = location id, position or '@key'; to = camera travel over the shot, same frame.
export const shot=(subj,off,look,dur,text,{fov=42,to,near,lookUp}={})=>{const act=typeof subj==='string'&&subj[0]==='@',id=act?near:typeof subj==='string'?subj:near,a=frame(id?own(id).h:0);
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
export const mission=(chapter,id,title,date,after,m)=>({id,title,kind:'story',chapter,theme:'story',date,giver:null,...(m.giver?{}:{auto:true}),requires:{missions:after?[after]:[]},...m});
export const giver=(name,preset,location,resident)=>clean({name,preset,location,resident});
// A car standing on the road between two places, pointing the way of travel (or back).
export const carOn=(key,model,a,b,f,x={})=>{const [p,q]=way(a,b,[Math.max(0,f-.02),Math.min(1,f+.02)]);const {flip,...o}=x;return car(key,model,on(a,b,f),Math.round((Math.atan2(q.x-p.x,q.z-p.z)+(flip?Math.PI:0))*1000)/1000,o)};
// branch: play the stages of the first flag that is set, else the last list. Spread into stages.
let bn=0;export const branch=(cases,other=[])=>{const n='_b'+(++bn),end=n+'_end';return[...cases.map(([f],i)=>jump(n+'_'+i,f)),...other,jump(end),...cases.flatMap(([,s],i)=>[label(n+'_'+i),...[].concat(s),jump(end)]),label(end)]};
