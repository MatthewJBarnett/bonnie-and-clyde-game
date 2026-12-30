// The ten playable characters. See docs/systems/cast.md. `has` and `create` answer only for characters whose model is finished,
// so `characters` keeps its stand-in for the others.
import {ROSTER,BY_ID,MAX_PLAYERS} from './roster.js';
const MODELS=new Set(); // ids whose model is finished
export default{id:'cast',order:11,loading:'Rounding up the gang',
 init(){return{maxPlayers:MAX_PLAYERS,list:()=>ROSTER,get:id=>BY_ID[id]||null,
  has:id=>MODELS.has(id),create:()=>null,
  skills:id=>BY_ID[id]?{...BY_ID[id].skills,special:BY_ID[id].special}:null,
  // Play-style multiplier, 1 when the character has none: hotwireTime = 6 / cast.mod(id,'hotwireSpeed')
  mod:(id,key)=>BY_ID[id]?.mods[key]??1}}};
