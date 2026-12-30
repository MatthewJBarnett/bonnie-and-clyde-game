// The six sets of collectibles, 110 in all. Each file tells one small story in numbered pieces that can be found in any order; the title carries the number.
// Record: {id,set,title,text,at,reward}. `text` may contain line breaks. Nothing in it is later than spring 1932, so a piece can be found at any time in the game.
// `at` is {loc,dx,dz} or {x,z} in metres with one of: side:'in' (on the floor inside), layer:'cellar' | 'roof' | 'drain' | 'tunnel' | 'mine' | 'back'; none = open ground.
// The x,z ones sit in the drains, mines, caves and under the bridges of Content/Data/World/structures.json.
// The last piece of each set is the best hidden, pays best and sets coll_<set>_last.
export const inn=(loc,dx=0,dz=0)=>({loc,dx,dz,side:'in'});
export const out=(loc,dx,dz)=>({loc,dx,dz});
export const roof=loc=>({loc,dx:0,dz:0,layer:'roof'});
export const below=(loc,dx=0,dz=0)=>({loc,dx,dz,layer:'cellar'});
export const deep=(x,z,layer)=>({x,z,layer});
export const spot=(x,z)=>({x,z});
export const make=(set,rows)=>rows.map(([title,at,text,reward={money:2}],i)=>({id:`col_${set}_${String(i+1).padStart(2,'0')}`,set,title:`${i+1}. ${title}`,text,at,reward:i===rows.length-1?{...reward,flags:{...reward.flags,[`coll_${set}_last`]:true}}:reward}));
