// Turns the text in this folder into bark records (JSON-safe). Never throws: mistakes go to `problems`, shown by _lint.mjs.
//
// WHAT THE GAME GETS (bucket "dialogue_barks", one list): {role,event,lines:[]} , and for lines that fit only sometimes {role,event:'<base>.<condition>',base,when:{...},lines:[]}.
//  A reader that only knows plain events skips the second sort, so nobody ever complains of rain in the sunshine. A reader that knows them: when `base` is wanted, add every record whose `when` is all true, and prefer those two times in three.
//  when: town, place_type (type in locations.json), weather (rain duststorm fog snow heat storm), time (morning night), mood (hunted hurt broke flush tired hungry), season, from / before (YYYY-MM), after (missionId), about (a cast id: said to or near that person)
//  WEATHER ALONE is a plain event: rain dust heat cold fog storm. So is night.
//  who: man, woman, old, young, grown (30 to 57), or the look of the speaker (farmer worker banker hobo waitress preacher woman_country ...): only for people in the street.
// ROLES: civilian clerk police guard criminal driver gang; wd_jones raymond henry_methvin; the ten of cast.json. Clerks fall back on civilian, guards on police, named gang members on gang.
// PLAYER EVENTS: idle drive_idle switch follow hold cover drive combat reload kill hurt down revive (helping) revived (helped) robbery vault paid escaped civkilled night arrive recognised special (their own ability) rain dust heat cold
// TOKENS (NPC lines only): {o} the outlaw, {town} {place} {dir} {n} {victim}: filled in by the speaker; the reader has fallbacks.
//
// SOURCE: "@role", then "> event key:value ...", then one line of speech per line.
export const problems=[];
export const ROLES='civilian clerk police guard criminal driver gang wd_jones raymond henry_methvin clyde bonnie blanche buck dillinger floyd nelson kelly ma_barker st_clair'.split(' ');
const KEYS=['town','place_type','weather','time','mood','season','from','before','after','about','who'];
export function barks(text){const out=[];let role=null,cur=null;for(const raw of text.split('\n')){const l=raw.trim();if(!l)continue;
 if(l[0]==='@'){role=l.slice(1);cur=null;if(!ROLES.includes(role))problems.push('barks: role '+role);continue}
 if(l[0]==='>'){const [base,...kv]=l.slice(1).trim().split(/\s+/),when={};for(const s of kv){const i=s.indexOf(':'),k=s.slice(0,i);if(!KEYS.includes(k)){problems.push('barks '+role+' '+base+': condition '+s);continue}when[k]=s.slice(i+1)}
  cur=kv.length?{role,event:base+'.'+Object.values(when).join('.'),base,when,lines:[]}:{role,event:base,lines:[]};out.push(cur);continue}
 if(!cur){problems.push('barks: line without event: '+l);continue}cur.lines.push(l)}
 return out.filter(r=>{if(!r.lines.length)problems.push('barks '+r.role+' '+r.event+': empty');return r.lines.length})}
