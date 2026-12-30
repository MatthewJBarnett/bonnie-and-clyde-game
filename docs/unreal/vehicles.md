# BCVehicles: cars, trucks, the motorcycle, the tractor and trains
**Written, not compiled.** The C++ was type-checked with clang against a hand-made imitation of the engine headers, which catches typing mistakes and wrong calls inside this project, but not a wrong idea of what the engine declares. The shader code was compiled with Slang. Nothing has been driven.

## Files
| File | What |
|---|---|
| `BCCore/.../BCVehiclesInterface.h` | Everything other modules use |
| `BCVehicleSpecs.cpp` | The 22 models: size, engine, gears, seats, colours. Surfaces of roads |
| `BCVehicleMovementComponent` | Chaos wheeled vehicle, tuned as a car of 1932 |
| `BCVehicle.cpp` `...Net.cpp` `...Seats.cpp` `...Damage.cpp` | The car: `ABCVehicle` |
| `BCVehicleHullComponent` | The rigid body: two boxes |
| `BCVehicleVisualsComponent` | Parts, doors, glass, dents, holes, lamps, smoke, tracks |
| `BCVehicleEffects` | Smoke, fire, sparks and tyre marks of all vehicles, four instanced meshes |
| `BCVehicleUserComponent` | On each player controller: reads the controls, carries requests to the server |
| `BCVehicleSubsystem` | The service: spawn, find, routes, scripted drivers |
| `BCVehicleRoads` | Roads and rails from `Data/World/network.json` |
| `BCVehicleAIController` | Scripted driver: `DriveAlong`, `Chase` |
| `BCTrain` | Steam trains you can walk on |
| `bc/vehicles.py` | Effect materials, `DA_VehicleEffects`, dents in the car materials |

## Models
`ford_v8_b400 ford_v8_sedan ford_v8_roadster ford_model_a ford_model_t chevrolet_confederate plymouth buick_roadster packard hudson_police ford_police truck_flatbed truck_moonshine truck_mail truck_oil bank_car bus wagon hearse ambulance motorcycle tractor`

Art comes from `/Game/Generated/Art/vehicles/DA_<model>` (`UBCModelAsset`), node names as in `docs/BLENDER.md`; also understood: `bumper_f bumper_r spare fender_fl..rr interior cargo roof wheel_f wheel_r`. A model without art is a plain stand-in that drives the same.
Trains use `/Game/Generated/Art/rail/DA_<car>`: `locomotive tender boxcar stockcar gondola flatcar tankcar coach mail_car caboose`. Rods, crossheads and valve gear follow the node names in `assets-src/rail/loco.py`.

## Using it
```cpp
UBCVehicleServiceBase* Vehicles = UBCVehicleServiceBase::Get(this);
APawn* Car = Vehicles->SpawnVehicle(Spawn);                       // server
Cast<IBCVehicleInterface>(Car)->GetReadout(Out);                  // anywhere: speed, engine, fuel, heat, plate, surface
Vehicles->RequestEnter(Car, 255);                                 // local player; 255 lets the server choose the seat
```
A car also implements `IBCDamageableInterface`, `IBCAIVehicle` and `IBCLawVehicleInterface`. Trains implement `IBCTrainInterface`; people simply step onto them.
- **The player never possesses the car.** The character stays possessed, so abilities, camera and shooting keep working from every seat.
- **Seats**: cars have the inside seats, a rumble seat on roadsters and coupes, and two running boards; trucks have the bed. Every car with a roof carries six, the bus twelve. `GetFireArc` says where a seat can shoot. `GetTransformAt(time)` gives the car's place up to half a second ago, for rewinding shots.
- **Getting in**: door opens, the character plays `enter_car_l` or `enter_car_r` (1.5 s), sits down. A locked car loses its window. A computer driver is pulled out. No keys means hot-wiring for 6.5 s divided by the character's `hotwireSpeed`; the minigame can end it earlier with `FinishHotWire`. A car on its side is heaved upright first.
- **Input** comes from `UBCInputSubsystem`: Throttle, Brake, Steer, Handbrake, Horn, Headlights, Engine, ExitVehicle, ChangeSeat. The player controller owns the mapping contexts.
- **"Floor It"**: `Boost(1.35f, 1.25f, 8.f)` on the server.

### Events
`Config/Tags/vehicles.ini`. `BC.Event.Vehicle.*` and `BC.Event.Train.*` are raised on the server only, except `Train.Whistle`. `BC.Event.VehicleFX.*` are raised on every machine, for sound. Engine, horn, siren and skid sounds should read `GetReadout` each frame, which also works for late joiners.

## Network
| What | How |
|---|---|
| Movement | The driver's machine runs the physics and sends `FBCVehicleMove` 30 times a second, unreliable, about 45 bytes. The server checks it and puts it into `NetState`. Everybody else plays it back 100 ms late, on the sender's clock, with speeds, and guesses at most 250 ms ahead |
| Change of hands | `NetState.Epoch` counts up whenever the driver changes or the server corrects. Moves of an older epoch are ignored, and a driver who sees a new epoch starts from the server's state. So a lost correction cannot happen: it is state, not a message |
| Silent driver | After 1 s the server drives on by itself, and hands back when moves return. The same path serves a disconnect and a driver who jumps out |
| Checks | Distance against an allowance filled by the *server's* clock, top speed, gain of speed, no gain with a dead engine, a sweep against walls, NaN, order, 75 moves a second |
| Crashes | The server works them out from jumps in speed and never asks the driver. A cheat could hide them by reporting smooth speeds; accepted among friends |
| Shoving | A car without a human driver gets real physics on *your* machine just before you reach it, then slides back to the server's version. Otherwise parked cars would feel like walls |
| Everything else | Seats, condition (health, fuel, heat, glass, tyres, lost parts, switches), look, up to 48 bullet holes and 6 dents are push-model state. A late joiner gets all of it |
| Parked | Asleep on the network after 5 s, and without physics when nothing moves nearby or no player is within 180 m. Never simulated where the ground has not loaded |
| Relevancy | 450 m; the whole map while a player sits in it |
| Trains | Six numbers when the regulator moves: place, speed, goal, acceleration, time. Every machine computes the rest from the server's clock. Floors, walls and roofs are default subobjects, so character movement predicts people on them relative to the car |

**Per client, estimate**: a car driven by a player 1.4 KB/s, by the computer 0.7 KB/s, parked 0, a train under 0.05 KB/s. Five player cars and 30 others near: about 28 KB/s down. Driving: 1.6 KB/s up.

## Tuning
- Per model: the table in `BCVehicleSpecs.cpp`. Torque 1 is the 65 hp Ford V8. Top speed fixes the final gear.
- For all: Project Settings, Game, *Bonnie and Clyde Vehicles* (grip, torque, brakes, springs, `RoadShake`, fuel, heat, hot-wire time, network, trains). Start with `SpringScale` if cars sag or hop, and `GripScale` if they slide or stick.
- Roads: grip, rolling resistance, roughness, loss when wet, dust and mud per surface in `BCVehicleSpecs.cpp`. The physical material's own friction is divided out, so only this table counts. Found by surface name, then by `UBCWorldMapBase::GetGround`.
- Heat: 0.5 is normal. Full throttle at walking pace boils the radiator in under a minute; a holed radiator does it sooner.
- A tank lasts about 17 minutes of ordinary driving.

## Check when compiling
Checked against Epic's reference pages (which describe 5.9; names were the same): the members of the Chaos vehicle classes, `BoneName` left empty with `AdditionalOffset`, `GetStaticMesh()` in the vehicle component, custom primitive data, instanced meshes.
1. **The largest risk**: a Chaos wheeled vehicle on a static mesh root whose body setup is our own (`UBCVehicleHullComponent::GetBodySetup`). If no car moves, look first at `UChaosWheeledVehicleMovementComponent::CanCreateVehicle` and `FixupSkeletalMesh`.
2. `CreateWheels` sets the wheel properties after `Super`. If the wheels keep 37 cm and default springs, the config was read earlier: set them in `PostInitProperties` of the wheel.
3. Unit of `SpringRate` (taken as 100 N/m) and meaning of `SpringPreload` (0). A car that lies on its belly or jumps: `SpringScale`.
4. `SetWheelFrictionMultiplier` replaces the wheel's value and does not multiply it.
5. `GetFunctionCallspace` override keeps the engine's `ServerUpdateState` local. With `net.` logging no such RPC may appear.
6. `SkidMagnitude` and `SlipMagnitude` are read as cm/s.
7. `SetNetCullDistanceSquared` at run time under Iris.
8. `World->GetSubsystem<UBCVehicleServiceBase>()` finds the derived subsystem.
9. Python: `CustomInput`, `use_custom_primitive_data` on a vector parameter, `max_world_position_offset_displacement`, `DepthFade`, `PerInstanceCustomData.const_default_value`, `MEL.get_inputs_for_material_expression` order.
10. Dents move the surface with world position offset under Nanite. If cracks open between panels, lower the depth in `DENT_OFFSET`.

## Test plan
Two clients, then six, `Net PktLag=100` and `Net PktLoss=2`.
1. A drives, B rides and shoots, C watches: no jump over 20 cm on any screen in five minutes on the dirt road to Dexfield Park.
2. A leaves the seat at 60 km/h, B takes the wheel. The car rolls on without a hop.
3. A pulls the cable at speed: the car coasts for the others, and A finds it where they see it.
4. D joins and compares a car with 30 holes, two flat tyres, a missing door and broken glass with A's screen.
5. A hits a parked car at 40 km/h: it moves at once for A and ends in the same place for everybody within half a second.
6. All six in one sedan: four inside, two on the running boards.
7. Board the train while it moves, walk its length over the roofs, jump off. Three players at once. Stand on it for five minutes: no drift.
8. Park on the crossing: the train destroys the car for everybody.
9. Set `ServerMove` positions 20 m ahead with a debugger: refused, car returned.
10. `stat net` with 35 cars near: under 40 KB/s per client. Parked cars must be dormant (`net.ListActorDormancy` or the Iris equivalent).
11. Every model: reaches its top speed within 5%, stops from 60 km/h in 25 to 40 m on asphalt, does not roll over in a normal bend.

## Needed from others
- **BCCharacter**: clips `enter_car_l/r`, `exit_car_l/r` (standing beside the door to seated and back) and looped `hotwire` for the upper body. Without them the person waits and then sits. The special "Floor It" must call `Boost`.
- **BCAudio**: voices for `GetReadout`, `VehicleFX.*` and `Train.Whistle`. This module makes no sound itself.
- **BCInteraction**: a prompt in the cab that calls `RequestTrain`, and pumps, water and repairs that call `AddFuel`, `AddWater`, `Repair`, `FixTyre`.
- **BCWorldGen**: `Data/World/network.json` with `rail` and `stations`. Without it there are no trains.
- **BCCore**: add `/Game/Generated/Vehicles` and `/Game/Generated/Art` to the folders that are always cooked: cars are loaded by name.
- **Art**: vehicles and rail cars under the names above; tag the body paint slot so that `import_art.py` gives it `M_BC_CarPaint`.

**Doors and clips.** `enter_car` closes the door at 1.15 s, `exit_car` opens it at 0.15 s (`DoorPull`, `DoorPush` in `BCVehicleSeats.cpp`); a seat stays taken for 1.2 s after somebody left. How people move between door and seat: `character.md`, "Movement of the body".
