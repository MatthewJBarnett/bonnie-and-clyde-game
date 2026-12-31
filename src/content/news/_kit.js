// Turns the text in this folder into newspaper records (JSON-safe, exported by tools/export-data.mjs). Never throws: mistakes go to `problems`, shown by ../dialogue_barks/_lint.mjs.
//
// WHAT THE GAME GETS (bucket "news", one list, two kinds of record)
//  kind:'paper'  {id,name,town,region,politics,motto,price,issued}
//  kind:'story'  {id,event,paper,paperName,town,headline,body,needs:[tokens used],when:{...},weight}
//
// CHOOSING A STORY: take those with the event and the paper; drop any whose `needs` or `when` the facts cannot meet; pick by weight, not the last one used.
//  event = the deed (EBCDeed in snake case: robbery bank_robbery mugging assault murder officer_killed arson explosion run_over hostage_taken hostage_freed kindness threat escape arrest betrayal)
//    or: car_theft train_robbery sighting reward vault_blown mortgages_burned place_shut gang_member_lost quiet (a week with nothing to print)
//  when: known (true: the doers were recognised, false: nobody knows who; absent: either), min (least number of doers), town (where it happened), weather (duststorm: it was blowing at the time), place_type (type in locations.json), victim_type, from / before (YYYY-MM or YYYY-MM-DD), after (missionId)
// TOKENS: {o} names of those recognised, "A", "A and B" or "A, B and C" (write [is|are], [he|she|they], and <he|she|they> for the victim, as BCLife::Speak chooses them)  {place} {town} {amount} "$1,240"  {victim} the resident's name  {n} number of doers in words  {robbers} "a robber" or "robbers"  {day} weekday of the deed.
//  In a headline put the words in capitals.
// Papers print abroad too: a story from another town may use any paper's `story` whose sentences do not say "here".
//
// SOURCE: "== slug event paper key:value ..." then the headline line, then the body.
export const problems=[];
export const PAPERS={
 dispatch:{id:'dallas_dispatch',name:'The Dallas Dispatch',town:'dallas',region:'texas',politics:'Evening paper for people who ride the streetcar. Loud, funny, for the underdog until somebody dies.',motto:'Two Cents and the Truth',price:.02,issued:'daily'},
 ledger:{id:'dallas_ledger',name:'The Dallas Morning Ledger',town:'dallas',region:'texas',politics:'Conservative, for property, banks and order. Mr. Harlan Whitlock owns a third of it.',motto:'Sound Money, Sound Men',price:.05,issued:'daily'},
 courier:{id:'crowdus_courier',name:'The Crowdus Street Courier',town:'dallas',region:'texas',politics:'Black-owned weekly of Deep Ellum. Exact, dry, unafraid. Prints what the morning papers leave out.',motto:'We Were There',price:.05,issued:'weekly'},
 argus:{id:'joplin_argus',name:'The Joplin Morning Argus',town:'joplin',region:'missouri',politics:'Boosters. For the mine companies, Chief Maddox and good news.',motto:'Joplin First',price:.03,issued:'daily'},
 lamp:{id:'pick_and_lamp',name:'The Pick and Lamp',town:'joplin',region:'missouri',politics:'Miners\' union weekly. Does the sums the companies would rather not.',motto:'Pass It Along the Shift',price:.01,issued:'weekly'},
 plainsman:{id:'cimarron_plainsman',name:'The Cimarron Plainsman',town:'boise_city',region:'oklahoma',politics:'One editor, one press, more dust than ink. Against banks, against wind, for rain.',motto:'Still Here',price:.03,issued:'weekly'},
 messenger:{id:'bienville_messenger',name:'The Bienville Messenger',town:'gibsland',region:'louisiana',politics:'Church suppers, visitors and manners. Mentions crime if it was rude.',motto:'All the News That Is Kind',price:.03,issued:'weekly'},
};
export const TOKENS=['o','place','town','amount','victim','n','day','robbers'];
export const EVENTS='robbery bank_robbery mugging assault murder officer_killed arson explosion run_over hostage_taken hostage_freed kindness threat escape arrest betrayal car_theft train_robbery sighting reward vault_blown mortgages_burned place_shut gang_member_lost quiet'.split(' ');
const KEYS=['known','min','town','weather','place_type','victim_type','from','before','after','weight'];
export function stories(text){const out=[];for(const b of text.split(/^== /m).slice(1)){const L=b.split('\n').map(s=>s.trim()).filter(Boolean),[slug,event,p,...kv]=L[0].split(/\s+/),P=PAPERS[p],bad=m=>problems.push('news '+slug+': '+m);
 if(!P||!EVENTS.includes(event)||L.length<3){bad('header, paper, event or body');continue}
 const when={};let weight=1;for(const s of kv){const i=s.indexOf(':'),k=s.slice(0,i),v=s.slice(i+1);if(!KEYS.includes(k)){bad('condition '+s);continue}if(k==='weight')weight=+v;else when[k]=v==='true'?true:v==='false'?false:/^\d+$/.test(v)?+v:v}
 const headline=L[1],body=L.slice(2).join(' '),needs=[...new Set([...(headline+body).matchAll(/\{(\w+)\}/g)].map(m=>m[1]))];for(const n of needs)if(!TOKENS.includes(n))bad('token '+n);
 for(const m of (headline+body).matchAll(/([[<])([^\]>]*)[\]>]/g)){const c=m[2].split('|').length;if(c<2||c>3)bad(m[0]+' needs [one|several] or [he|she|they]')}
 if(/the \{place\}/i.test(headline+body))bad('{place} brings its own article');
 if(needs.includes('o')){if(when.known===false)bad('names the unknown');when.known=true}
 out.push({kind:'story',id:'news_'+slug,event,paper:P.id,paperName:P.name,town:P.town,headline,body,needs,when,weight})}return out}
