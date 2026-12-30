// Turns the text in this folder into radio records (JSON-safe). Never throws: mistakes go to `problems`, shown by ../dialogue_barks/_lint.mjs.
//
// WHAT THE GAME GETS (bucket "radio", one list)
//  kind:'station' {id,call,name,at (location of the studio),region,power,dial,onAir:[from,to],character,voices:{speaker:{gender,note}}}
//  kind:'song'|'show'|'ad'|'bulletin' {id,station,kind,genre,title,lines:[[speaker,text],...],when,music?}
//   genre: intro (words before a song; then play `music`, a mood of the music system), news, farm, sermon, drama, talk, health, comedy, weather, advert, notice
//   speaker 'sound' is a sound effect described in words: play one like it, or skip the line.
// CHOOSING: any station can be heard anywhere, weaker with distance from its region; 'border' is clear everywhere. Go round the station's scripts, longest unheard first; bulletins whose time has come go before the rest.
//  when: from / before (YYYY-MM or YYYY-MM-DD, story calendar), after (missionId finished), hours [from,to] (may cross midnight), weekday ('sun'), weather, months [first,last] (may cross new year)
//  A bulletin with `after` and no `before` is stale news three days after the mission: retire it then.
// Live news about what players did comes from BCLife (GetRadioLines), read by the station's own announcer.
//
// SOURCE: "== slug kind genre key:value ..." then a title line, then "Speaker: words" lines.
export const problems=[];
export const KINDS=['song','show','ad','bulletin'];
const KEYS=['from','before','after','hours','weekday','weather','months','music'];
export function station(info,text){const out=[{kind:'station',...info}];for(const b of text.split(/^== /m).slice(1)){const L=b.split('\n').map(s=>s.trim()).filter(Boolean),[slug,kind,genre,...kv]=L[0].split(/\s+/),bad=m=>problems.push('radio '+info.id+' '+slug+': '+m);
 if(!KINDS.includes(kind)||!genre||L.length<3){bad('header or lines');continue}
 const r={id:'radio_'+info.id+'_'+slug,station:info.id,kind,genre,title:L[1],lines:[],when:{}};
 for(const s of kv){const i=s.indexOf(':'),k=s.slice(0,i),v=s.slice(i+1);if(!KEYS.includes(k)){bad('condition '+s);continue}if(k==='music')r.music=v;else r.when[k]=k==='hours'||k==='months'?v.split('-').map(Number):v}
 for(const l of L.slice(2)){const i=l.indexOf(': '),who=l.slice(0,i);if(i<1||who!=='sound'&&!info.voices[who]){bad('speaker in "'+l.slice(0,50)+'"');continue}r.lines.push([who,l.slice(i+2)])}
 if(kind==='song'&&!r.music)bad('song without music');out.push(r)}return out}
