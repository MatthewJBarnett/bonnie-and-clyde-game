// The last word on the mood of a mission, for tools/export-data.mjs and tools/lint-missions.mjs. Authors write music where it begins; nobody remembers where it should end.
// 1. A calm conversation, a scene without a shout, a decision without a clock: the music of a chase or a gunfight ends there (music:null). The game itself plays a chase again as soon as the police are after them (BCAudioMusic.cpp).
//    Not in the middle of the action: when the next thing to do is dangerous or has a clock, and has no music of its own, it plays on.
// 2. hush: somebody dies in this scene. For a minute nobody near them chats, and no advice appears (ABCMissionRun::HushUntil). Music "sorrow" does the same as long as it plays.
export const LOUD=new Set(['chase','shootout']);
const TALK=new Set(['dialogue','choice','cutscene','ending']),PASS=new Set(['label','jump',...TALK,'switch']);
const DANGER=new Set(['lose','escape','survive','defend','eliminate','chase','rob','race','destroy']);
const words=s=>[...(s.lines||[]),...(s.shots||[]).flatMap(c=>c.lines||[])].map(l=>l[1]).join(' ')+(s.prompt||'');
export const isDeath=s=>s.flash==='gunshot'||(s.place||[]).some(p=>/^die/.test(p.clip||''));
// 3. A death that is only told: by a letter, a newspaper, the telephone, or somebody who has to say it. The scene is found by words of the line that says it. Old deaths told in passing, and jokes, are not here.
export const TOLD={
st_06_stringtown:['A deputy sheriff was shot dead last night'],st_11_christmas_boy:["You can't go home now. The man is dead"],st_16_thirteenth_of_april:['Two of those policemen are dead, Buck'],st_23_dexfield_park:['Marvin Ivan Barrow, called Buck'],
st_24_cumies_birthday:["I couldn't be with Buck when he died"],st_26_the_door:['Clyde Barrow has freed five prisoners'],st_30_mud:['You killed a good man, Barrow'],st_33_sailes_road:['Bonnie Parker and Clyde Barrow are dead','Bonnie wanted to be buried somewhere near me','Bonnie asked me to bury her','Bonnie said I could bury her',"We're burying Clyde next to Buck"],
bk_kilgore:['He was killed on Tuesday'],sm_bounty_the_count:['Our mother died on Tuesday'],sm_bounty_blue_cypress:["This was your husband's."],sm_bounty_nobody_down_there:["I'm sorry, Stan."],sm_dustbowl_forty:["It's Everett. He's dead.",'He died because of me.',"Everett didn't leave you, Nora"],
sm_gang_henry_dove:['That man is dead because of me'],sm_law_dime:['He was one of the two policemen'],sm_law_stories:['I bought it for a funeral'],sm_mystery_limited:['nine people died'],sm_mystery_calico:['Harlow killed her'],sm_people_dust_card:["I've buried nine of my regulars"],
sm_people_visiting:["Mrs. Grady's son Carl is dead",'He died, ma\'am, nineteen days ago','Mrs. Grady, Carl is dead'],sm_people_widow:["It's about Deputy Martin Oakes"],
enc_petition:['The dust got into his lungs and killed him'],enc_baby_blue:['It killed him.'],enc_ten_oh_five:['she died that winter'],enc_spare_chair:['She died two years ago'],enc_haskell_back:["Ames's mother died on the way"],enc_released_man:['He died last winter'],
enc_rip_merriwether_bearers:['You know something about how he died'],enc_rip_ames_cap:['He was shot dead on a street corner'],enc_rip_nance_pails:['they never found out who did it'],enc_rip_quarles_photo:['He was shot here in West Dallas'],enc_rip_boggs_cans:['Somebody shot my brother Thurman'],enc_rip_name_list:['the people who were killed here','Somebody else is dead?'],enc_rip_last_train:['Somebody killed people in both houses']};
const told=(m,s)=>{const t=TOLD[m.id];if(!t)return false;const w=[...(s.lines||[]),...(s.say||[]),...(s.shots||[]).flatMap(c=>c.lines||[])].map(l=>l[1]);return t.some(x=>w.some(y=>y.includes(x)))};
/** Entries of TOLD that no line says any more. */
export const lost=m=>(TOLD[m.id]||[]).filter(x=>!m.stages.some(s=>[...(s.lines||[]),...(s.say||[]),...(s.shots||[]).flatMap(c=>c.lines||[])].some(l=>l[1].includes(x))));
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
export const settle=m=>{const S=m.stages||[],quiet=endings(m),sad=S.map(s=>isDeath(s)||told(m,s));if(!quiet.size&&!sad.includes(true))return m;return{...m,stages:S.map((s,i)=>quiet.has(i)||sad[i]?{...s,...(quiet.has(i)?{music:null}:{}),...(sad[i]?{hush:true}:{})}:s)}};
