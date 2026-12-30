# physics [8]

Hand-written, allocation-light physics: static world, character mover, rigid vehicles, raycasts, debris. No dependencies.
Files: `statics.js` (shapes, two-level spatial hash, rays) `bvh.js` (triangles) `mover.js` (capsule) `body.js` (rigid body, tyres, drivetrain)
`contacts.js` (box/cylinder/triangle manifolds) `dynamics.js` (moving entities, body parts) `debris.js` `launch.js` `debug.js`. Tests: `node src/systems/physics/test.mjs`.

## Conventions you must know
- **steer +1 = RIGHT**, the same sign as `ctx.input.axis().x`. `throttle` -1..1 (negative = brake, then reverse), `brake` 0..1, `handbrake` 0..1 or bool.
- `wheels[i].steer` is already a `rotation.y` angle for the wheel mesh, `wheels[i].spin` a `rotation.x` angle, `wheels[i].hubY` the hub height in model space (hub at rest = radius).
- `entity.pos` of a vehicle is the model origin: on the ground, under the middle of the car. Wheel z > 0 is the front. The wheel x sign is model space (+x is the car's LEFT, because models face +z).
- **The vehicles system calls `body.step(dt)` once per frame** (physics never steps vehicle bodies unless created with `autoStep:true`).
- `step` writes `entity.pos, entity.vel, entity.heading` and `object3D.position/quaternion`.
- `ignore` everywhere is an entity, an array, a Set, or `fn(entity)->bool`. Ignoring a seated ped also ignores their vehicle.

## createVehicleBody options
`mass` kg, `halfExtents` {x,y,z} of the body box, `wheels:[{x,z,radius,drive?,steer?}]` (default: rear drive, front steer; both wheels at x=0 = motorcycle, which balances and leans),
`engine:{torque,topSpeed}` torque in engine N·m (Ford V8 = 176; over 900 is read as wheel torque), topSpeed in m/s, `grip` multiplier about 1, `brake` deceleration in m/s² (over 30 is read as newtons).
Optional: `clearance` (0.28) floor height, `comHeight`, `comZ`, `frequency` suspension Hz (1.45), `maxSteer` rad, `gears:[...]`, `drag`, `hull:[{pos:{x,y,z},half:{x,y,z},part}]` collision/bullet boxes in model space (default: bonnet-height hull + cabin), `autoStep`.
Extra members: `gear, rpm01, load01` (feed `audio.engine`), `engineOn` (set false to kill drive), `powerScale` (damage, tuning), `wheels[i].grip` (0.3 for a burst tyre), `wheels[i].flat` (true drops the rim, drags and pulls), `wheels[i].surface, .slip 0..1, .pos (world contact Vector3)`,
`flipped`, `airTime`, `submerged` 0..1, `scrape` 0..1, `asleep`, `vel`, `angVel`, `toppled` (motorcycle), `setUpright()`, `localPoint(world,out)`, `worldPoint(local,out)`, `dispose()` (automatic on entity removal).

## Other additions
- `addStatic` also takes `breakSpeed` (m/s at which a vehicle smashes through) with `onBreak({vehicle,speed,point,dir})`; handle has `setPose(pos,heading)` for lifts, doors and train cars (movers ride them, cars are hit with their velocity), `enabled`, `shape`. Mesh accepts Mesh, InstancedMesh or Group; matrices are baked at add time.
- `moveCapsule` result also has `ceiling, normal, platform, slope, stepped`. The result object is reused per `pos` vector: read it, do not store it.
- `raycast` hit extras. Peds: `part` head|torso|arm|leg. Vehicles: `part` body|cabin|glass|engine|tyre, `wheel` index, `occupant` (ped behind the glass that was hit). `noBullets` statics are skipped unless `{noBullets:true}`.
- `groundAt(x,z,fromY=Infinity)` highest floor or terrain at or under fromY (+0.35 tolerance). `groundInfo(x,z,fromY)->{y,normal,surface,entity}` (reused).
- `sphereOverlap(pos,r,filter?)->[entity]`, `boxOverlap(...)->[{entity,tag,static}]`.
- `createBody({entity,mass,halfExtents})` a wheel-less rigid box (crates, barrels), stepped by physics, sleeps by itself.
- `launch(entity,velocity,{spin,onLand})` ragdoll-style throw of a ped/animal/prop; `blast(pos,radius,strength)` pushes bodies, launches peds and debris (no damage).
- `spawnDebris` materials: wood glass metal brick stone dirt hay paper cloth; also `spread, dir`.
- `surfaces` grip/rolling table, `bodies` Set, `stats`, `debug(bool)` wireframes.

## Events
`vehicle:impact {vehicle,speed,other,point,normal,tag,damage}` speed = closing speed along the normal in m/s; `other` entity or null. Both cars in a crash get one.
Physics applies damage to peds, animals and props that a vehicle hits (`damage` in the event says how much): **do not add it again**. Damage to vehicles is left to the vehicles system.
`vehicle:land {vehicle,speed,airTime}`, `ped:launched {entity,vel}`, `ped:landed {entity,speed}`.
