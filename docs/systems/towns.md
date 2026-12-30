# towns

Everything standing on a lot: period buildings, one bespoke exterior per LOCATION, street furniture, signs, roofs, alleys, night windows.
Owner of the shared engine, Dallas and West Dallas: the towns builder. Other towns and the countryside: `small_*.js` files, see the next section.

## Hook for small towns and countryside
Put a file `src/systems/towns/small_<name>.js` beside the others. Names that are picked up: `small_joplin.js small_gibsland.js small_boise_city.js small_country.js small_roads.js small_common.js`. Do not edit any other file. It default-exports data:
```js
import * as S from './styles.js'; import * as L from './landmarks.js'; import {f3,P} from './kit.js';
export default {
 locations:{ joplin_bank(k,W,D,loc){ /* build it */ } },        // replaces the stock exterior for that LOCATION id
 towns:{ joplin:{
   lot(lot,i,town){ return {id?,name,use,build(k,W,D,lot){ S.commercial(k,W,D,{enter:true,floors:2}) }} },  // called once per free lot; null = leave empty
   extra(town,add){ add({x,z,heading,w,d,name,build(k,W,D){...}}) },   // anything not on a lot: water tower, trolley wire, street furniture
   lamps:true, furniture:true } },                                // false turns off the stock street lamps / kerb furniture
 sites(api){ return [{x,z,heading,w,d,name,build}] } }           // countryside sites outside towns (farms, camps)
```
- `town` = `{id,name,plan,rng,height(x,z),districtOf?}`; `plan` = `world.townPlan(id)` (`streets`, `lots`). `lot` = `{x,z,w,d,heading,zone,i}`.
- `build` runs in **lot space**: origin at the lot centre on the ground, front faces +z, x to the left when you face the front from the street, metres. `W`,`D` = lot size. It runs once at load (far model + colliders) and again each time the player comes near (full detail), so it must be deterministic:
  use `k.r` (`range int pick chance`) for anything that changes shape, never `Math.random`. Use `k.rv` for purely visual detail inside `if(k.detail)`.
- Writers: `k.a` = detail and far model, `k.d` = detail only, `k.s` = far only, `k.l` = light pools on the ground, `k.g` = see-through glass. Shapes: `box(x0,y0,z0,x1,y1,z1,layer,tint,faces)`, `cyl`, `beam`, `poly`, `ball`, `sign`. Layers (textures) are listed in `textures.js`.
- Colliders: `k.col(x0,y0,z0,x1,y1,z1,surface,tag)`, `k.colcyl`. Styles and landmarks add their own.
- Helpers: `k.push(x,y,z,h)`/`k.pop()` sub-spaces, `k.shopfront k.awning k.sboard k.blade k.ghost k.fireEscape k.lamp k.barrel k.crate k.fence k.laundry k.pump k.brk(speed,debris,kind,fn)` (breakable group).
- `use` marks what a building is for: `shop cafe barber pool office home flop workshop warehouse church saloon laundry store garage`. A walk-in building (`enter:true` styles, or `S.shell`) with a `use` and no LOCATION is furnished by `furnish.js`, so it is never an empty box.
- Test alone: `node tools/run.mjs --name=you --only=towns --script=...`; without `world` a flat stand-in plan is used. `__game.ctx.sys.towns.loadAround(x,z,120)` builds detail at once.
