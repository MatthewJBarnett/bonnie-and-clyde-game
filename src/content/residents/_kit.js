// Turns the short text records in this folder into plain resident objects (JSON-safe, exported to Unreal by tools/export-data.mjs).
//
// WHAT A RESIDENT LOOKS LIKE AFTER PARSING
//  id name preset age gender home work traits[] appearance bio
//  homeAt/workAt {loc,dx,dz}  a position for the home and the job. home is a location id, or 'home:<town>:<north|east|south|west>' for an ordinary house there.
//  voice {pitch,rate,note}    1 = normal
//  routine [{from,to,at,do,clip,days?}]  hours 0..24, no row crosses midnight. at = location id | town id | 'home' | 'work'. LATER ROWS WIN, so day rows (days: 0 = Sunday) come last. clip = animation of the characters contract.
//  relations {id:{kind,feel}}  feel -100..100
//  barks {event:[lines]}      events:
//    greet, warm (likes you), cold (dislikes or fears you), morning (5-11), night (20-5), work (while working)
//    rain (also storm), duststorm, heat, snow, fog
//    robbed (you robbed the place they work in or live near), helped (you did them or their family a kindness), killed (after you killed somebody nearby), wanted (law is looking for you now)
//    hint (says it once opinion is over 25: points at their secret), clyde / bonnie (only to that character), 'done:<missionId>' (for days after that mission; choose it before greet)
//  later [{event,text,from:'1933-04'|after:'<missionId>'}]  extra barks for the same events, unlocked by the calendar or by a mission. Prefer them once unlocked.
//    Rumours, secrets and favours can carry the same from/after. Until then, treat them as not existing (they mention history that has not happened).
//  from '1934-02'             on the resident itself: arrives in that month
//  rumours [{about,text}]     what they say about another resident: gossip, eavesdropping, and how a secret travels
//  secrets [{id,kind,text,loc?,dx?,dz?,money?,about?,find:{by:'trust',min}|{by:'overhear',at}|{by:'search',at}}]  kind: robbery | stash | blackmail | lore
//  favour {kind:'item',item,count | 'letter',to | 'money',amount, text, thanks}
//  after {missionId:{home,work,routine,offstage?}}  their life once that mission is done
//  aliases [ids]             other ids that mean this person
//  essential (cannot be killed), offstage (not walking about; may be brought in by missions), family, heals, wealth, price (bribe), base (starting opinion 0..100)
//
// SOURCE FORMAT, one record per blank-line block:
//  id|Name|preset|age|m/f|home|work|trait trait|key=value key=value
//  @ appearance   ~ pitch rate note   # bio   * routine rows ; ...   & id kind words feel ; ...
//  ! kind [loc[+dx,dz]] [$n] [about:id] find | text      find = trust:40 | overhear:place | search:place
//  ? item name n | text | thanks       ? letter id | text | thanks       ? money n | text | thanks
//  > about_id text      ^ missionId | home | work | routine      ^ missionId | gone
//  Where a missionId stands, a flag of a chance meeting does too (enc_...): the game tells BCLife of both. "+ enc_ola_swam text" is what somebody says, once, when you meet again.
//  any text may start with [1933-04] or [missionId], see 'later'
//  g greet  w warm  c cold  m morning  n night  o work  r rain  d duststorm  h heat  s snow  f fog  x robbed  t helped  k killed  p wanted  q hint  y clyde  b bonnie  + missionId text
import {LOC} from '../../data/locations.js';
const BARK={g:'greet',w:'warm',c:'cold',m:'morning',n:'night',o:'work',r:'rain',d:'duststorm',h:'heat',s:'snow',f:'fog',x:'robbed',t:'helped',k:'killed',p:'wanted',q:'hint',y:'clyde',b:'bonnie'};
export const CLIP={sleep:'sleep',work:'work',cook:'work',shop:'idle',watch:'idle',sit:'sit',drink:'drink',write:'write',eat:'sit',listen:'sit',sing:'talk',rest:'sit',talk:'talk',walk:'walk',porch:'sit',barber:'work',pray:'sit',play:'sit',read:'sit',train:'melee',load:'carry',sell:'talk',sew:'sit',pump:'crank',weld:'work',wash:'work',beg:'beg_',dig:'work',sweep:'work',stir:'work',smoke:'smoke',plow:'work',haul:'carry',skin:'work',heal:'work',preach:'talk',serve:'work',drill:'work',rope:'work',wrench:'work',guard:'idle',dance:'dance',fish:'sit',sax:'sax',drive:'walk'};
CLIP.work='idle';for(const k in CLIP)if(CLIP[k]==='work')CLIP[k]='crank'; // the characters contract has no 'work' clip: crank is the busy-hands one
const DAY=['sun','mon','tue','wed','thu','fri','sat'],SIDE={north:[0,-1],south:[0,1],east:[1,0],west:[-1,0]};
const days=s=>{const out=[];for(const p of s.split(',')){const[a,b]=p.split('-').map(d=>{const i=DAY.indexOf(d);if(i<0)throw Error('day '+d);return i});if(b===undefined)out.push(a);else for(let i=a;;i=(i+1)%7){out.push(i);if(i===b)break}}return out};
const routine=(s,id)=>s.split(';').map(t=>t.trim()).filter(Boolean).map(t=>{const m=/^([\d.]+)-([\d.]+) (\S+) (\S+)(?: (\S+))?$/.exec(t);if(!m||!CLIP[m[4]])throw Error(id+': routine "'+t+'"');return{from:+m[1],to:+m[2],at:m[3],do:m[4],clip:CLIP[m[4]],...(m[5]?{days:days(m[5])}:{})}}).sort((p,q)=>!!p.days-!!q.days);
const spot=(h,id)=>{if(LOC[h])return{loc:h,dx:0,dz:0};const[,t,s]=h.split(':');const L=LOC[t];if(!L||!SIDE[s])throw Error(id+': home '+h);let n=0;for(const c of id)n=(n*31+c.charCodeAt(0))%997;const r=L.radius*(.45+n/997*.3),k=(n%13-6)*4;return{loc:t,dx:Math.round(SIDE[s][0]*r+(SIDE[s][0]?0:k)),dz:Math.round(SIDE[s][1]*r+(SIDE[s][1]?0:k))}};
// '[1933-04] text' -> only from that month on; '[sm_x] text' -> only after that mission
const gate=t=>{const m=/^\[([^\]]+)\] /.exec(t);return m?{text:t.slice(m[0].length),when:/^\d{4}-\d\d$/.test(m[1])?{from:m[1]}:{after:m[1]}}:{text:t,when:{}}};
const find=s=>{const[a,b]=s.split(':');return a==='trust'?{by:a,min:+b}:{by:a,at:b}};
function one(block){const lines=block.split('\n').map(l=>l.trim()).filter(Boolean),[id,name,preset,age,gender,home,work,traits,extra='']=lines[0].split('|');
 if(!traits)throw Error('resident header: '+lines[0]);
 const r={id,name,preset,age:+age,gender,home,work,homeAt:spot(home,id),workAt:spot(work,id),traits:traits.split(' '),appearance:'',voice:null,bio:'',routine:[],relations:{},barks:{},rumours:[],secrets:[],later:[]};
 for(const kv of extra.split(' ').filter(Boolean)){const[k,v='true']=kv.split('=');r[k]=k==='family'?v.split(','):v==='true'?true:k==='from'?v:k==='aliases'?v.split(','):+v}
 for(const l of lines.slice(1)){const c=l[0],t=l.slice(2);if(l[1]!==' ')throw Error(id+': bad line '+l);
  if(c==='@')r.appearance=t;else if(c==='#')r.bio=t;else if(c==='~'){const[p,q,...n]=t.split(' ');r.voice={pitch:+p,rate:+q,note:n.join(' ')}}else if(c==='*')r.routine=routine(t,id);
  else if(c==='&')for(const x of t.split(';')){const m=/^\s*(\S+) (.+) (-?\d+)\s*$/.exec(x);if(!m)throw Error(id+': relation '+x);r.relations[m[1]]={kind:m[2],feel:+m[3]}}
  else if(c==='>'){const i=t.indexOf(' ');const g=gate(t.slice(i+1));r.rumours.push({about:t.slice(0,i),text:g.text,...g.when})}
  else if(c==='+'){const i=t.indexOf(' ');(r.barks['done:'+t.slice(0,i)]||=[]).push(t.slice(i+1))}
  else if(c==='^'){const[m,h,w,rt]=t.split('|').map(x=>x.trim());if(h==='gone'){(r.after||={})[m]={home,work,homeAt:spot(home,id),workAt:spot(work,id),offstage:true,routine:[]};continue}(r.after||={})[m]={home:h,work:w,homeAt:spot(h,id),workAt:spot(w,id),offstage:false,routine:routine(rt,id)}}
  else if(c==='?'){const[a,text,thanks]=t.split('|').map(x=>x.trim()),[k,v,n]=a.split(' ');const g=gate(text);r.favour={kind:k,...(k==='item'?{item:v,count:+(n||1)}:k==='letter'?{to:v}:{amount:+v}),text:g.text,thanks,...g.when}}
  else if(c==='!'){const i=t.indexOf('|'),a=t.slice(0,i).trim().split(' '),g=gate(t.slice(i+1).trim()),s={id:id+(r.secrets.length?'_secret_'+(r.secrets.length+1):'_secret'),kind:a[0],text:g.text,...g.when,find:find(a.at(-1))};
   for(const x of a.slice(1,-1))if(x[0]==='$')s.money=+x.slice(1);else if(x.startsWith('about:'))s.about=x.slice(6);else{const[p,q]=x.split('+');s.loc=p;if(q)[s.dx,s.dz]=q.split(',').map(Number)}r.secrets.push(s)}
  else if(BARK[c]){const g=gate(t);if(g.when.from||g.when.after)r.later.push({event:BARK[c],text:g.text,...g.when});else(r.barks[BARK[c]]||=[]).push(t)}else throw Error(id+': bad line '+l)}
 return r}
export const residents=text=>text.split(/\n\s*\n/).filter(b=>b.trim()).map(one);
