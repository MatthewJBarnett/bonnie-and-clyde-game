// Minds: people who want something. Turns the short text in this folder into plain records (JSON-safe), one bucket "minds" for Unreal and for _sim.mjs.
// The rules that use them: docs/MINDS.md. _engine.mjs and BCMindCore.cpp read exactly the same records.
//
// RECORDS, told apart by `kind`
//  Ids are unique in the whole bucket: do:<key>, want:<key>, tale:<key>, life:<resident>. The rules speak of the plain word, `key`.
//  method    {id,gives:want,who,at,hours,when,yield:[lo,hi],cost,risk,bad,wrong,low,skill,min,needs:[want],do,look,crew}   one thing somebody can do
//  (an ambition's `sort` says whom it suits: own money give stage crook, by traits; see leaning() in _engine.mjs)
//  ambition  {id,steps:[{want,done}],then,drive,say,tell,win,lose}                                                      what somebody wants, in milestones
//  person    {id,name,preset,age,gender,homeAt,haunt,job,side,traits{},skills{},cash,ambition,crew[],feel{},from,bio}    somebody new, not in residents
//  life      {id:'life:<resident>',resident,ambition,crew,feel,cash,bound}                                               a goal for somebody of src/content/residents
//  tale      {id,text,weight}   how a life story, a paper or a gossip tells of one event. {n} name {a} other {p} place {m} money {he} {his} {him}
//  chapter   {id,key,pool[]}   what may change somebody (wed fright grief jail age rich poor), and what they may want after it
//  talk      {id,lines[]}       what they say. id = say:<method> (true) | cover:<method> (to strangers) | hear:<method> (two people, "A / B / A") | say:<other moments>
// WANT, a condition:  cash:<cents>  have:<thing>  tally:<what>:<n>  case:<type>  crew:<n>  cool:<heat>  even  took  sold  warned  paid  gone
import {LOC} from '../../data/locations.js';
export const want=s=>{const[t,k='',n]=s.split(':');return /^\d+$/.test(k)?{t,k:'',n:+k}:{t,k,n:n?+n:1}};
export const TRAITS=['nerve','greed','conscience','warmth','pride','patience','talk'],SKILLS=['hands','guns','wheels','charm'];
const rows=t=>t.split('\n').map(l=>l.trim()).filter(l=>l&&!l.startsWith('//'));
const opts=s=>Object.fromEntries((s||'').split(' ').filter(Boolean).map(x=>{const i=x.indexOf('=');return i<0?[x,true]:[x.slice(0,i),x.slice(i+1)]}));
// id | gives | who | at | hours when | yield | needs | options
export const methods=text=>rows(text).map(l=>{const[id,gives,who,at,time,y,needs,o]=l.split('|').map(x=>x.trim()),[h,when='any']=time.split(' '),[lo,hi]=(y||'1').split('-').map(Number),k=opts(o);
 return{kind:'method',id:'do:'+id,key:id,gives:want(gives),who,at,hours:+h,when,yield:[lo,hi??lo],needs:(needs||'').split(' ').filter(Boolean).map(want),cost:+(k.cost||0),risk:+(k.risk||0),bad:+(k.bad||0),wrong:+(k.wrong||0),low:+(k.low||0),skill:k.skill||'',min:+(k.min||0),do:k.do||'gain',look:k.look||'work',crew:!!k.crew,times:+(k.times||0),gap:+(k.gap||0),tale:k.tale||''}});
// id | drive | then || want done ; want done   next lines: say, tell, win, lose
export const ambitions=text=>text.split(/\n\s*\n/).filter(b=>b.trim()).map(b=>{const[h,...r]=rows(b),[id,drive,then,steps]=h.split('|').map(x=>x.trim()),out={kind:'ambition',id:'want:'+id,key:id,drive:+drive.split(' ')[0],sort:drive.split(' ')[1]||'own',late:!!drive.split(' ')[2],then:then.split(' ').filter(Boolean),steps:steps.split(';').map(s=>{const[w,...d]=s.trim().split(' ');return{want:want(w),done:d.join(' ')}})};
 for(const l of r){const i=l.indexOf(' ');out[l.slice(0,i)]=l.slice(i+1)}for(const k of ['say','tell','win','lose'])if(!out[k])throw Error('ambition '+id+': '+k);return out});
const SIDE={north:[0,-1],south:[0,1],east:[1,0],west:[-1,0]};
const spot=(h,id)=>{if(LOC[h])return{loc:h,dx:0,dz:0};const[,t,s]=h.split(':'),L=LOC[t];if(!L||!SIDE[s])throw Error(id+': home '+h);let n=0;for(const c of id)n=(n*31+c.charCodeAt(0))%997;const r=L.radius*(.45+n/997*.3),k=(n%13-6)*4;return{loc:t,dx:Math.round(SIDE[s][0]*r+(SIDE[s][0]?0:k)),dz:Math.round(SIDE[s][1]*r+(SIDE[s][1]?0:k))}};
const pairs=s=>Object.fromEntries((s||'').split(',').filter(Boolean).map(x=>{const[a,b]=x.split(':');return[a,+b]}));
const vec=(names,s,id)=>{const v=s.split(' ').map(Number);if(v.length!==names.length||v.some(x=>!(x>=0&&x<=10)))throw Error(id+': numbers '+s);return Object.fromEntries(names.map((n,i)=>[n,v[i]/10]))};
// id|Name|preset|age|m/f|home|haunt|side|traits 0..10|skills 0..10|$cash|ambition|options      then "# bio"
export const persons=text=>text.split(/\n\s*\n/).filter(b=>b.trim()).map(b=>{const[h,...r]=rows(b),[id,name,preset,age,gender,home,haunt,side,t,s,cash,ambition,o]=h.split('|').map(x=>x.trim()),k=opts(o);
 if(!LOC[haunt])throw Error(id+': haunt '+haunt);if(k.job&&!LOC[k.job])throw Error(id+': job '+k.job);
 return{kind:'person',id,name,preset,age:+age,gender,homeAt:spot(home,id),haunt,side,traits:vec(TRAITS,t,id),skills:vec(SKILLS,s,id),cash:Math.round(+cash*100),ambition,job:k.job||'',crew:(k.crew||'').split(',').filter(Boolean),feel:pairs(k.feel),love:k.love||'',lost:k.lost||'',mouths:+(k.mouths||0),day:+(k.day||0),wing:!!k.wing,has:(k.has||'').split(',').filter(Boolean),tally:pairs(k.tally),bio:r.map(x=>x.replace(/^# /,'')).join(' ')}});
export const chapters=text=>rows(text).map(l=>{const[id,pool]=l.split('|').map(x=>x.trim());return{kind:'chapter',id:'chapter:'+id,key:id,pool:pool.split(' ')}});
export const lives=text=>rows(text).map(l=>{const[resident,ambition,cash,o]=l.split('|').map(x=>x.trim()),k=opts(o);return{kind:'life',id:'life:'+resident,resident,ambition,cash:Math.round(+(cash||10)*100),bound:!!k.bound,love:k.love||'',mouths:+(k.mouths||0),tally:pairs(k.tally),has:(k.has||'').split(',').filter(Boolean)}});
export const tales=text=>rows(text).map(l=>{const[id,w,t]=l.split('|').map(x=>x.trim());return{kind:'tale',id:'tale:'+id,key:id,weight:+w,text:t}});
export const talks=text=>{const out=[];let cur;for(const l of rows(text)){if(l[0]==='>'){cur={kind:'talk',id:l.slice(1).trim(),lines:[]};out.push(cur)}else cur.lines.push(l)}return out};
