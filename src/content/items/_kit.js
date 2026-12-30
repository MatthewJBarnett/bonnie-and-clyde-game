// Turns the short text rows in this folder into plain item records. Every field is explained in docs/unreal/content-items.md.
// A bad row never throws: it is left out and named in `problems`, which `node src/content/items/_check.mjs` prints.
//
// ROW      id | Name | price | sell | kilograms | most one person carries | effect | tags | description
//  effect  key=value or a bare key (true), separated by spaces. '-' for none
//  tags    words. Special: illegal, quiet (sold, but not over the counter), hot (can be traced), from=1933-04-07, until=..., as=<item it counts as), shape=<stand-in model>
//  a line starting '>' belongs to the row above:  > 1934-02-01 price=.. sell=.. | new description (optional)
export const problems=[];
export const KINDS={food:['i_food','tin'],drink:['i_drink','bottle'],medical:['i_doctor','box'],gift:['i_gift','box'],tool:['i_tool','tool'],part:['i_part','box'],wear:['i_wear','cloth'],
 weapon:['i_gun','gun'],ammo:['i_gun','ammo_box'],mod:['i_gun','tool'],valuable:['i_valuable','trinket'],trade:['i_loot','sack'],paper:['i_news','paper'],quest:['i_mission_side','box'],prop:['i_loot','crate']};
// The few plain models that stand in for everything until an item has its own. A model named after the item id always wins.
export const SHAPES='tin jar bottle cup plate box small_box sack crate parcel paper envelope book roll coil tool long_tool cloth hat shoes case trinket coin bills gun long_gun ammo_box can drum basket bunch animal instrument radio frame machine blade'.split(' ');
const num=(s,d=0)=>{const n=Number(s);return Number.isFinite(n)?n:d};
const val=s=>s===''||s==null?true:Number.isFinite(Number(s))?Number(s):s;
export const pairs=s=>{const o={};for(const p of String(s||'').trim().split(/\s+/).filter(x=>x&&x!=='-')){const i=p.indexOf('=');i<0?o[p]=true:o[p.slice(0,i)]=val(p.slice(i+1))}return o};
export function items(kind,text,base={}){const out=[];
 for(const raw of text.split('\n')){const l=raw.trim();if(!l||l.startsWith('//'))continue;
  try{
   if(l[0]==='>'){const[a,d]=l.slice(1).split('|').map(x=>x.trim()),[from,...r]=a.split(/\s+/);const o=pairs(r.join(' '));if(!/^\d{4}-\d\d-\d\d$/.test(from)||!out.length)throw Error('bad date line');(out.at(-1).later||=[]).push({from,...o,...(d?{desc:d}:{})});continue}
   const c=l.split('|').map(x=>x.trim());if(c.length!==9)throw Error(c.length+' columns, not 9');
   const[id,name,price,sell,kg,stack,effect,tags,desc]=c,t=pairs(tags),e=pairs(effect);if(!/^[a-z][a-z0-9_]*$/.test(id)||!desc)throw Error('id or description');
   const{from,until,as,shape,...rest}=t,legal=rest.illegal?'illegal':rest.quiet?'quiet':'open';delete rest.illegal;delete rest.quiet;
   const worn=(kind==='food'||kind==='drink'||kind==='paper')&&!['staple','trade','feed','liquor','hot','keep_value'].some(k=>rest[k]); // nobody buys half a sandwich back
   out.push({id,name,kind,price:num(price),sell:worn?0:num(sell),weight:num(kg),stack:num(stack,1),effect:Object.keys(e).length?e:null,tags:Object.keys(rest),legal,
    ...(from?{from}:{}),...(until?{until}:{}),...(as?{as}:{}),icon:KINDS[kind][0],shape:shape||KINDS[kind][1],desc,...base})
  }catch(x){problems.push(`${kind}: ${x.message}: ${l.slice(0,70)}`)}}
 return out}
// QUEST ROW  id | Name | shape | kilograms | mission/pickup key, mission/pickup key | description
export function quests(text){const out=[];for(const raw of text.split('\n')){const l=raw.trim();if(!l||l.startsWith('//'))continue;const c=l.split('|').map(x=>x.trim());if(c.length!==6||!c[5]){problems.push('quest: '+l.slice(0,70));continue}
  const[id,name,shape,kg,at,desc]=c;out.push({id,name,kind:'quest',price:0,sell:0,weight:num(kg),stack:1,effect:null,tags:['keep'],legal:'open',icon:KINDS.quest[0],shape,desc,pickups:at.split(',').map(x=>x.trim()).filter(x=>x&&x!=='-').map(x=>{const i=x.indexOf('/');return{mission:x.slice(0,i),key:x.slice(i+1)}})})}
 return out}
