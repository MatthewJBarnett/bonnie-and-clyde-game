// WORD GETS ROUND: how information travels (word.js, rules.js), and the legend that grows out of it: what people say happened. Design: docs/LEGEND.md.
// Turns the text in this folder into plain records (bucket "legend"). Never throws: mistakes go to `problems`, shown by _check.mjs.
//
// WHAT THE GAME GETS: one list. Every record has id and kind.
//  rules    all numbers, read by BCLife (BCLegendBook.cpp) and by tools/legend-sim.mjs, so the simulation tests what is played
//  node     {use,town,at,name,keeper,night?,tele?}  where information sits: office paper radio town
//  why      {channel,text}  how word got from one place to the next, told to the player afterwards and heard on a tapped line
//  desk     {what,text}   the papers in a sheriff's office
//  rumour   {group,stage,twist,text}  how a story sounds at stage 0 seen, 1 in the paper, 2 at the barber's, 3 a county further on. twist: plain kind cruel
//  how      {how,told,text}  said after a rumour: how it was done. told true, or false: what people say who have it wrong. how: door con dark wages notes
//  who      {group,text}  said after a rumour about several people: {one} is whoever did it
//  verse    {part:'open'|'deed'|'close',group?,twist?,mood?,lines:[4]}  a ballad is one opening, up to three deeds and one ending
//  headline {group,twist,headline,body}  printed when a story has begun to grow. The first report is in ../news
//  greet    {mood,text}  what a stranger says who knows the name. mood: hero butcher famous ghost
//  rhyme    {mood,lines}  a skipping rhyme, heard over a fence or chalked on a wall. Children are never shown and never a target
//  away     {what,headline,body}  the local paper on a resident who goes to jail, leaves, or comes back. crook: who had lived off it
//  bill     {part,text}  a line on a printed poster, or what somebody wrote under it in pencil (hero butcher famous ghost)
//  poster   {mood,text}   sign {mood,text}: a card in a shop window
//  note     {topic,text}  Hamer's notebook
//  look     {clue,text}   what a witness says: in One Last Look, and in the statement on the sheriff's desk
//  letter   {what,label,headline,body}
//  rival    {group,place,cents}  what the other gang does
//  turn     {flag, place?,how?, photo?,cast?, claim?}  what a flag of a mission means for the story
//  said     {text}  id said_<place>: how a place is called in the middle of a sentence, where "the" and its name on the map would be wrong
//  dead     {name,trade}  whoever is killed and has no name yet gets one of these, for good
// TOKENS {o} who they think it was: one, two, or a gang, so use the past tense only  {one} the one who did it  {place} {town} {amount} as told  {n} how many as told, in words  {victim} {part} mornings..  {car} {from} {to} {time} {who}
//  [one|several] or [he|she|they] for those who did it, <he|she|they> for the victim: tools/pressroom.mjs reads whole pages as the game puts them together
// SOURCE: "== word word ..." begins a group with its keys, then one text per line. In verses and rhymes a blank line ends a stanza.
export const problems=[];
export const GROUPS=['bank','store','killing','mercy','gift','escape','fire','arrest'],TWISTS=['plain','kind','cruel'],MOODS=['hero','butcher','famous','ghost'],HOWS=['door','con','dark','wages','notes'];
export const TOPICS=['town','part','car','bed','letter','clue','fooled','wait','home','hero','butcher','ghost','famous','lost','blank'],CLUES=['name','face','plate','car','coat','mask','voice','kind','dead','nothing'],LETTERS=['verse','deny','claim','widow','farewell'];
export const CHANNELS=['seen','call','phone','telegram','teletype','car','mail','paper','radio','talk','tip','hamer','poster'],AWAYS=['jail','crook','left','visit','released','back'],BILLS=['where','car','plate','coat','mask','face','noface',...MOODS],DESK=['report','bulletin','sighting','tip','wrong','question','empty','take','change','plant','back','missing','suspect','photograph','prints','statement','exposed','torn','pouch_keep','pouch_change','pouch_back'];
const T='o place town amount n victim'.split(' ');
export const TOKENS={rumour:T,headline:T,verse:T,how:['place'],who:['one','place','victim'],greet:['o'],rhyme:[],poster:['o','bounty'],sign:[],note:['o','town','part','car','place'],look:['car','plate','coat'],letter:['o','place','victim','town'],why:['from','to','time','who'],away:['who','place'],bill:['place','time','car','plate','coat','who'],desk:['o','place','car','plate','who','time','from','town']};
// Kinds whose [one|several] and [he|she|they] are chosen in the game (BCLife::Speak). The first is for one, the last for several; a gang takes [is] and [they].
const SPOKEN=['rumour','how','who','headline','verse','poster','note','letter','away','bill','desk'];
const bad=m=>problems.push('legend '+m),slug=(...a)=>a.join('_');
export function check(kind,id,text){for(const m of text.matchAll(/\{(\w+)\}/g))if(!TOKENS[kind].includes(m[1]))bad(`${id}: token ${m[0]}`);if(/[^\x20-\x7e]/.test(text))bad(`${id}: unusual character`);if(/\{o\} (are|is|have|has|were|was|write|deny|want)\b/i.test(text))bad(`${id}: {o} may be one or several: use the past tense, or [is|are]`);
 for(const m of text.matchAll(/([[<])([^\]>]*)[\]>]/g)){const n=m[2].split('|').length;if(n<2||n>3)bad(`${id}: ${m[0]} needs [one|several] or [he|she|they]`);if(m[1]==='['&&!SPOKEN.includes(kind))bad(`${id}: nothing chooses among ${m[0]} in a ${kind}`);if(m[1]==='<'&&!['rumour','headline','verse','how','who','letter'].includes(kind))bad(`${id}: ${m[0]} has no victim`)}
 return text}
const blocks=t=>t.split(/^== /m).slice(1).map(b=>{const i=b.indexOf('\n');return[b.slice(0,i).trim().split(/\s+/),b.slice(i+1)]});
const list=b=>b.split('\n').map(s=>s.trim()).filter(Boolean),want=(set,v,w)=>set.includes(v)||bad(`${w}: unknown ${v}`);
const count={},next=k=>`${k}_${count[k]=(count[k]||0)+1}`;
export const rumours=t=>blocks(t).flatMap(([[group,stage,twist='plain'],b])=>{want(GROUPS,group,'rumour');want(TWISTS,twist,'rumour');return list(b).map(text=>{const id=next(slug('rumour',group,stage,twist));return{id,kind:'rumour',group,stage:+stage,twist,text:check('rumour',id,text)}})});
export const hows=t=>blocks(t).flatMap(([[how,told],b])=>{want(HOWS,how,'how');return list(b).map(text=>{const id=next(slug('how',how,told));return{id,kind:'how',how,told:told==='true',text:check('how',id,text)}})});
export const whos=t=>blocks(t).flatMap(([[group],b])=>{want(GROUPS,group,'who');return list(b).map(text=>{const id=next(slug('who',group));return{id,kind:'who',group,text:check('who',id,text)}})});
const stanzas=b=>b.trim().split(/\n\s*\n/).map(s=>s.split('\n').map(l=>l.trim()));
export const verses=t=>blocks(t).flatMap(([[part,a,twist='plain'],b])=>stanzas(b).map(lines=>{const deed=part==='deed',id=next(deed?slug('verse',a,twist):slug('verse',part,a));want(deed?GROUPS:MOODS,a,'verse');if(lines.length!==4)bad(`${id}: ${lines.length} lines`);lines.forEach(l=>check('verse',id,l));return{id,kind:'verse',part,...(deed?{group:a,twist}:{mood:a}),lines}}));
export const rhymes=t=>blocks(t).flatMap(([[mood],b])=>stanzas(b).map(lines=>{const id=next(slug('rhyme',mood));want([...MOODS,...GROUPS],mood,'rhyme');lines.forEach(l=>check('rhyme',id,l));return{id,kind:'rhyme',mood,lines}}));
export const headlines=t=>blocks(t).map(([[group,twist],b])=>{const[headline,...rest]=list(b),id=next(slug('headline',group,twist)),body=rest.join(' ');want(GROUPS,group,'headline');want(TWISTS,twist,'headline');if(!body)bad(id+': no body');check('headline',id,headline);check('headline',id,body);return{id,kind:'headline',group,twist,headline,body}});
export const letters=t=>blocks(t).map(([[what],b])=>{const[label,headline,...rest]=list(b),id=next(slug('letter',what));want(LETTERS,what,'letter');const body=rest.join(' ');for(const s of [headline,body])check('letter',id,s);return{id,kind:'letter',what,label,headline,body}});
export const aways=t=>blocks(t).map(([[what],b])=>{const[headline,...rest]=list(b),id=next(slug('away',what)),body=rest.join(' ');want(AWAYS,what,'away');if(!body)bad(id+': no body');check('away',id,headline);check('away',id,body);return{id,kind:'away',what,headline,body}});
const keyed=(kind,key,set)=>t=>blocks(t).flatMap(([[k],b])=>{want(set,k,kind);return list(b).map(text=>{const id=next(slug(kind,k));return{id,kind,[key]:k,text:check(kind,id,text)}})});
export const greets=keyed('greet','mood',MOODS),posters=keyed('poster','mood',MOODS),signs=keyed('sign','mood',MOODS),notes=keyed('note','topic',TOPICS),looks=keyed('look','clue',CLUES),whys=keyed('why','channel',CHANNELS),desks=keyed('desk','what',DESK),bills=keyed('bill','part',BILLS);
export const dead=t=>list(t).map(l=>{const[name,trade,family]=l.split(/\s*\|\s*/);if(!trade)bad('dead: '+l);return{id:'dead_'+name.toLowerCase().replace(/[^a-z]+/g,'_'),kind:'dead',name,trade,...(family?{family:true}:{})}});
export const said=t=>list(t).map(l=>{const[place,text]=l.split(/\s*\|\s*/);if(!text)bad('said: '+l);return{id:'said_'+place,kind:'said',text}});
