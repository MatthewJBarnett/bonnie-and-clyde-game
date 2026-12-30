# interiors [27]
Walk-in rooms for every enterable place, their back rooms, upper floors, cellars, roofs and vaults, and the storm drain under Dallas.
Files: `registry.js` the hook · `index.js` contract · `engine.js` streaming, doors, moving between floors · `kit.js` geometry · `furnish.js` furniture · `plan.js` rooms, walls, windows · `bake.js` lamp light · `story.js` stashes, letters, keys, secrets ·
`dallas*.js west_dallas.js drain.js` places.

## Adding interiors: `small_<name>.js`
Files `src/systems/interiors/small_<town id>.js`, `small_country.js`, `small_roads.js`, `small_farms.js`, `small_common.js` (full list: `SMALL` in `registry.js`) are found by themselves. Default-export one definition or an array:

    export default [{
      loc:'gibsland_cafe',                  // a LOCATION id. For any other building: id:'gib_smith', near:'gibsland_cafe', zone:'residential'|'commercial', plaque:'A. SMITH'
      name:"Rosa's Cafe", owner:'Rosa Canfield', hours:[6,21],   // locked outside hours; omit hours = never locked; hours:[0,0] = always locked
      size:[9,11,3.2],                      // width, depth, height; only used when the towns system gives no real room
      look:{floor:['wp',C.pine],wall:['pl',C.cream],wains:['ww',C.green,1],trim:C.white,curtain:C.red},
      build(k,R){                           // R = the whole floor
        const [back,front]=R.split('z',R.B+3.5,{doors:[{at:1}]});         // low side, high side
        front.on('l',0,k=>k.counter(4,{register:true}));
        front.at(1,1,0,k=>{k.table(1.2,.8);k.chairs(4,1)});
        back.on('b',0,k=>k.stove()); k.link('up','Go upstairs',back.L+1,back.B+.8);
        k.stash('gib_rosa_tin',back.R-.4,.9,back.B+.4,{money:14,prompt:'Look behind the flour'});
        k.letter('gib_rosa_letter',front.L+.5,1,0,'A letter','Dear Rosa, ...',{fact:'rosa_knows'});
      },
      levels:{up:{name:'Upstairs',size:[8,9,2.7],look:{},build(k,R){k.link('ground','Go downstairs',0,R.F-.6)}}, cellar:{dark:true,...}, roof:{roof:true,build(k,R){}}},
      people:[{name:'Rosa Canfield',preset:'waitress',spot:'cook',level:'ground',resident:'rosa_canfield'}],
    }]
`import {C} from './kit.js'` for colours. The same `build` runs dry (no geometry) to answer layout queries, so it must be deterministic: use `k.r()`, never `Math.random`.

### Frame
Origin = centre of the floor, x right, **z towards the street door**, y up, metres. `R` and every room have `L R B F` (left, right, back, front edges), `W D H`, `cx cz`, and `R.door.x`, `R.pocket`.
Never assume a size: hang things on the edges. Keep the way from the door clear.
- `room.split('x'|'z',pos,{doors:[{at,w,h,leaf,locked:'key id',open:true}],wall:false})` -> `[low,high]` rooms. `room.look(look)` gives one room its own finish.
- `room.on('b'|'f'|'l'|'r',t,fn)` runs `fn(k)` with z=0 on that wall and +z into the room; t is the position along the wall, measured in level coordinates.
- `room.at(x,z,heading,fn)` free placement. Wall furniture has its back at z=0; tables and chairs are centred.

### Furniture (`k.` + name): see the list at the end of this page.
### Things to find
`k.stash(id,x,y,z,{money,items:{id:n},weapon,ammo,key,tool,prompt,locked,hidden})` · `k.letter(id,x,y,z,title,body,{fact,key})` · `k.overhear(id,x,z,[[speaker,line],...],{fact,r})` ·
`k.safe(id,{combo:'fact id',money,items})` · `k.link(level,prompt,x,z,h)` · `k.use(id,prompt,x,y,z,act,o)` where act is a function `(ctx,use,level)` or `['sit'|'sleep'|'wash'|'radio'|'piano'|'phone'|'wardrobe'|'read'|...]`.
Ids are global and saved: prefix them with your place. A `fact` learned anywhere opens any safe whose `combo` is that fact.
### Contract points
`k.spot(role,x,z,h)` (roles: teller clerk cook bar patron guard sleep sit work talk), `k.anchor('counter'|'safe'|'exit',x,z)`, `k.anchor('registers',x,z)`. `k.counter({register:true})` and `k.safe` set them for you.
