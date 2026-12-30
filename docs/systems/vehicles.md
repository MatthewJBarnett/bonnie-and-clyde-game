# vehicles [20]

Procedural 1924-34 cars, trucks, a bus, a motorcycle and a tractor. No downloaded assets.
Files: `builder.js` (mesh collector) `carbody.js` (parametric car) `specs.js` (all models, colours, performance) `special.js` (motorcycle, tractor)
`wheels.js` `atlas.js` (lettering and plates) `material.js` (one shader for all) `template.js` (shared geometry, LODs) `fleet.js` (drawing, lights, bullet holes, dents)
`fx.js` (smoke, fire, dust, skid marks) `damage.js` `occupants.js` `driver.js` (AI) `simplebody.js` (used only without physics) `index.js`.

## Who does what
- **player** walks to the door, then calls `enter`; it writes `v.data.body.controls` for the active driver. **vehicles** reads only `horn` and `headlights`.
- **vehicles** steps every body, keeps seated people in place (`ped.pos`, `heading`, `object3D`) and plays `drive`/`sit`. While `ped.data.vehicle` is set nobody else should move the ped or its object3D.
- **combat**: damage a car with `entities.damage(v, amount, {...raycastHit, point, dir, weapon, source})`. Holes, dents, broken glass, tyres, engine and rounds passing through to
  people inside are all done here. Pass `occupantHandled:true` if you damage `hit.occupant` yourself. Do not draw your own decal on vehicles.
- Collision damage to vehicles comes from `vehicle:impact`; do not add more. Damage to people hit by a car is done by physics.
- A car whose health runs out burns for about 6 seconds, then explodes. Explosive damage kills it at once. Explosions go through `combat.explode` when it exists.

## spawn(model, pos, heading, opts)
opts: `color fenderColor plate state plateYear fuel locked keys owner ('civilian'|'police'|'player'|null) stolen driver (ped|id) damage 0..1 dirt seed faction tags persistent health id snap`.
`pos.y` may be missing. Parked cars have keys 70% of the time. Entering a car owned by 'civilian' or 'police' as the hero calls `law.crime('car_theft')` once; use `owner:null` for mission cars that are free to take.
`models` is an array of ids that also has a property per id: `models.packard -> {name, year, value, topSpeed, class, police, colors}`. Extra model: `ford_v8_roadster`.
`entity.data` also has: `name tyres[1|0] dirt burn fire engineOn keys owner hotwired lights siren horn lampL lampR ai damage:{engine 0..1, glass 0..1, leak}`. Health is 0..100.

## Additions to the contract
`enter(ped,v,seat,{instant})` returns false when refused. Locked car: breaks the window, gets in, hot-wires (minigame `hotwire` if present). `exit(ped)` is immediate: the ped stands beside the door when it returns.
`aiDrive(v, opts)` returns `{done:Promise<bool>, stop(), setSpeed(n), setTarget(t)}`. opts: `path | target (Vector3, {x,z} or an entity to chase), speed, aggressive, avoid, loop, lane (metres right of centre), direct (skip roads), stop:false (do not brake at the end), arrive (radius), onArrive, needDriver`.
It keeps right, slows for corners, follows, honks, goes round obstacles, backs out when stuck. Further than 170 m from the camera cars follow the path without physics.
`refuel(v,amount) fixTyre(v,i) retrieve(entryOrIndex,pos,heading) swapPlates(a,b) newPlate(state) wash(v) honk(v,sec) setLights(v,on) setSiren(v,on) setEngine(v,on) openDoor(v,i,on) seatPoint(v,seat,out) freeSeat(v,from) wear(v,0..1) breakGlass(v,pane) describe(v) isDriving(v) list`.
`store(v)` moves a car into `ctx.state.garage`. The last car the player drove is saved in `ctx.state.flags.vehicles.last` and comes back on `state:loaded`.
A rig may set `sitHeight` (hip height above its root in the sit clip, default 0.5).

## Events
`vehicle:enter{ped,vehicle,seat}` (at the start of getting in) `vehicle:exit{ped,vehicle,seat}` `vehicle:destroyed{vehicle,source}` `vehicle:stolen{ped,vehicle}` `vehicle:carjack{ped,victim,vehicle}` `vehicle:hotwire{ped,vehicle}`
`vehicle:tyre{vehicle,wheel}` `vehicle:fire{vehicle}` `vehicle:arrived{vehicle}` `vehicle:plate{vehicle,plate,old}` `vehicle:paint` `vehicle:repaired` `garage:store{entry}`; also emits `noise`.

## Drawing cost
Near car: 1 opaque draw + 1 glass, doors, steering wheel and bonnet move in the vertex shader. Wheels, holes, lamp glow and light pools: one instanced draw per kind. Beyond 38-90 m (by quality) one instanced
draw per model and LOD (about 4k then 1.3k triangles). Two unshadowed spotlights serve the player's car and the nearest other lit car.
Tuning: performance per model in `specs.js` (`torque` 1 = Ford V8), damage factors in `damage.js`, corner grip and look-ahead in `driver.js`.
