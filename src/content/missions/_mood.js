// The last word on the mood of a mission, for tools/export-data.mjs and tools/lint-missions.mjs. Authors write music where it begins; nobody remembers where it should end.
// 1. A calm conversation, a scene without a shout, a decision without a clock: the music of a chase or a gunfight ends there (music:null). The game itself plays a chase again as soon as the police are after them (BCAudioMusic.cpp).
//    Not in the middle of the action: when the next thing to do is dangerous or has a clock, and has no music of its own, it plays on.
// 2. hush: somebody dies in this scene. For a minute nobody near them chats, and no advice appears (ABCMissionRun::HushUntil). Music "sorrow" does the same as long as it plays.
export const LOUD=new Set(['chase','shootout']);
const TALK=new Set(['dialogue','choice','cutscene','ending']),PASS=new Set(['label','jump',...TALK,'switch']);
const DANGER=new Set(['lose','escape','survive','defend','eliminate','chase','rob','race','destroy']);
const words=s=>[...(s.lines||[]),...(s.shots||[]).flatMap(c=>c.lines||[])].map(l=>l[1]).join(' ')+(s.prompt||'');
export const isDeath=s=>s.flash==='gunshot'||(s.place||[]).some(p=>/^die/.test(p.clip||''));
/** Where a stage can lead. */
export const next=(S,i,at)=>{const s=S[i],to=[];for(const o of s.options||[])to.push(o.goto?at.get(o.goto):i+1);if(s.failGoto)to.push(at.get(s.failGoto));
 if(s.type==='jump'){to.push(at.get(s.to));if(s.if)to.push(i+1)}else if(s.type!=='choice')to.push(i+1);return to.filter(n=>n!==undefined&&n<S.length)};
/** The stages at which the music should end: indices. */
export const endings=m=>{const S=m.stages||[],at=new Map(S.map((s,i)=>[s.type==='label'?s.name:'',i])),out=new Set();
 const dangerAhead=i=>{const seen=new Set([i]),todo=[...next(S,i,at)];while(todo.length){const n=todo.pop();if(seen.has(n))continue;seen.add(n);const s=S[n];if(PASS.has(s.type)){todo.push(...next(S,n,at));continue}if(!('music'in s)&&(DANGER.has(s.type)||s.timeLimit||s.heat>0))return true}return false};
 const heard=S.map(()=>new Set()),todo=S.length?[[0,'']]:[];
 while(todo.length){const[i,was]=todo.pop();if(heard[i].has(was))continue;heard[i].add(was);const s=S[i];let now='music'in s?s.music||'':was;
  if(!('music'in s)&&LOUD.has(was)&&TALK.has(s.type)&&!s.timeLimit&&!/!/.test(words(s))&&!dangerAhead(i)){out.add(i);now=''}
  for(const n of next(S,i,at))todo.push([n,now])}
 return out};
/** Copies, so that the authors' own objects stay as they are. */
export const settle=m=>{const quiet=endings(m);if(!quiet.size&&!(m.stages||[]).some(isDeath))return m;return{...m,stages:m.stages.map((s,i)=>quiet.has(i)||isDeath(s)?{...s,...(quiet.has(i)?{music:null}:{}),...(isDeath(s)?{hush:true}:{})}:s)}};
