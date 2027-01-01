# BCVehicles: cars, trucks, the motorcycle, the tractor and trains
**Written, not compiled.** The C++ was type-checked with clang against a hand-made imitation of the engine headers, which catches typing mistakes and wrong calls inside this project, but not a wrong idea of what the engine declares. The shader code was compiled with Slang. Nothing has been driven.

## Files
| File | What |
|---|---|
| `BCCore/.../BCVehiclesInterface.h` | Everything other modules use |
| `BCVehicleDoors.inl` | Hinge, handle and edge of each door, written by `assets-src/people/doors.py` from the models: run it again for a new or changed car. From it follow the door point (`FBCDoorSpec`) and the way the clips open the door. Without a row: as before |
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
| `BCTeamComponent` `BCTeamAnimInstance` `BCAnimalAsset` | The two horses or mules of the wagon |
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
- **Running boards** (31 December, by the gameplay engineer, not compiled): pose `EBCSeatPose::Stand` instead of a seated one, `TickBoards` throws people off, `TrySwitchSeat` lets them climb in up to 65 km/h.
- **Seats**: cars have the inside seats, a rumble seat on roadsters and coupes, and two running boards; trucks have the bed. Every car with a roof carries six, the bus twelve. `GetFireArc` says where a seat can shoot. `GetTransformAt(time)` gives the car's place up to half a second ago, for rewinding shots.
- **Getting in** (31 December, not compiled): the character walks to the door by themselves (`WalkToCar`, 150 cm/s, round the car where it is in the way; the seat is not theirs yet, `Comers`), then the clip `get_in_l/r`, or `enter_car_l/r` while that is not imported. `BCCarClips.h` has the moments of door and body for all of them; `TickEntering` goes on by one step a frame at most. E, F or a push away from the car breaks it off until the body moves in. A locked car loses its window when the hand is at the door. A computer driver stands on the brake while somebody comes for the wheel, and is pulled out in front of everybody: `drag_out` with `dragged_out`, without them he slides out through the door and falls. No keys means hot-wiring for 6.5 s divided by the character's `hotwireSpeed`; the minigame can end it earlier with `FinishHotWire`. A car on its side is heaved upright first.
- **Input** comes from `UBCInputSubsystem`: Throttle, Brake, Steer, Handbrake, Horn, Headlights, Engine, ExitVehicle, ChangeSeat. The player controller owns the mapping contexts.
- **Lamps, engine, theft** (31 December, not compiled): at night or in dust the lamps come on when somebody takes the wheel, and cars driven by the computer keep them on (`IsDark`; not the police). An empty car switches itself off after a minute. A driver who is pulled out reports a crime to BCAI, so that he and the street react. Nobody gets out to a place that lies behind a wall.
- **"Floor It"**: `Boost(1.35f, 1.25f, 8.f)` on the server.

- **People and cars** (written, not compiled): the body of the car ignores people; `TickPeople` does everything, on the server, in every frame, also for a guest's car. It looks along the way since the last frame and that of the next, and makes passers-by real 0.7 s ahead. Below 2.6 m/s and along the flanks people are pushed out (`MakeWay`). Above that they are thrown with 0.92 of the car's speed (`IBCAIPerson::KnockDown`, for players `IBCCharacterInterface::KnockDown`), hurt by the speed, and get up if they live. The car loses the momentum of 70 kg (not a guest's car, whose own machine drives it) and gets a dent from 5 m/s. People notice the car of a player 0.95 s ahead (`UBCBrainComponent::SeeCar`), need 0.3 to 1.2 s to move, run or jump at 3.0 to 4.4 m/s for 0.7 s, and 15 % stand there; who runs already keeps their way. The numbers are the settings `Car...` in `UBCAISettings`; `python3 tools/car-meeting.py` counts who is hit. Cars of the traffic and at the kerb are real ones within 60 m of a player (`RealCarRadius`; 25 m once `RealCarsMost`, 30, of them are; both in `UBCAISettings`, not measured), the one that is reached first goes first, and up to 120 m when they meet within 2.5 s (`UBCTrafficSubsystem::WantsReal`). Whoever lies is not hit like somebody who stands: as long as the car still touches them it is the same accident, after that the wheels cost them a little more (`RollOver`). A slow car that has somebody against a wall throws them down. People the story needs are knocked out, never killed. Passers-by are made real only in the lane of the car. Log: `Hit a person`, `Rolled over`. Test: `Scripts/check_next.sh runover`.

### Events
`Config/Tags/vehicles.ini`. `BC.Event.Vehicle.*` and `BC.Event.Train.*` are raised on the server only, except `Train.Whistle`. `BC.Event.VehicleFX.*` are raised on every machine, for sound and for heads that turn (`VehicleFX.Horn`; `Vehicle.Horn` is the server's). Engine, horn, siren and skid sounds should read `GetReadout` each frame, which also works for late joiners.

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

**The car you used last** has a marker on the map (`UBCVehicleUserComponent::GetUIMarkers`, kind `car`), only on the machine of whoever sat in it: after a cell, a doctor or a walk nobody searches for it. A wreck has none. A car that has been taken away keeps it until they stand at the place and see that it is gone. After loading the server tells each player where the car stands that they drove last (`LastDriver` in the record); of several the nearest. Not compiled.

## Tuning
- Per model: the table in `BCVehicleSpecs.cpp`. Torque 1 is the 65 hp Ford V8. Top speed fixes the final gear.
- For all: Project Settings, Game, *Bonnie and Clyde Vehicles* (grip, torque, brakes, springs, `RoadShake`, fuel, heat, hot-wire time, network, trains). Start with `SpringScale` if cars sag or hop, and `GripScale` if they slide or stick. `CorneringStiffness` is how sharply they answer the wheel.
- Roads: grip, rolling resistance, roughness, loss when wet, dust and mud per surface in `BCVehicleSpecs.cpp`. The physical material's own friction is divided out, so only this table counts. Found by surface name, then by `UBCWorldMapBase::GetGround`.
- Heat: 0.5 is normal. Full throttle at walking pace boils the radiator in under a minute; a holed radiator does it sooner.
- A tank lasts about 17 minutes of ordinary driving.

## How a car comes into the world
- A new car is put on its wheels at once, at the height and lean at which its springs are at rest (`ABCVehicle::StandOnWheels`), and an empty one sleeps until something is about to touch it. Before 31 December it fell: 12 cm from `SpawnVehicle`, and about 80 cm where a picture of the traffic became real, because the box of the picture passed for the ground.
- `bc.Cars.Watch 1` writes a line `CARS WATCH yes` or `NO` for each new car: how far its body went up and down over the ground in its first two seconds.
- **A car is put only on ground that is there.** Without it a new car is not seen (`bWaitsUnseen`) and is never let go; only a player at the wheel is freed after 6 s, and never onto the net under the town. It is set down from up to 4 m. While it sleeps near a player its wheels are asked once a second: when the road came later than the car, it glides to its new height before anything touches it. A car that came to rest by itself is lifted by more than 4 cm and never let down.

## Check when compiling
Checked against Epic's reference pages (which describe 5.9; names were the same): the members of the Chaos vehicle classes, `BoneName` left empty with `AdditionalOffset`, `GetStaticMesh()` in the vehicle component, custom primitive data, instanced meshes.
1. **The largest risk**: a Chaos wheeled vehicle on a static mesh root whose body setup is our own (`UBCVehicleHullComponent::GetBodySetup`). If no car moves, look first at `UChaosWheeledVehicleMovementComponent::CanCreateVehicle` and `FixupSkeletalMesh`.
2. (Found in round eleven.) Chaos builds its wheels from the class defaults before `CreateWheels`. `CreateWheels` now rebuilds each simulated wheel and spring from this car's own numbers, flat tyres included, and has grip and power sent again.
3. Unit of `SpringRate` (taken as 100 N/m) and meaning of `SpringPreload` (0). A car that lies on its belly or jumps: `SpringScale`.
4. `SetWheelFrictionMultiplier` replaces the wheel's value and does not multiply it.
5. `GetFunctionCallspace` override keeps the engine's `ServerUpdateState` local. With `net.` logging no such RPC may appear.
6. `SkidMagnitude` and `SlipMagnitude` are read as cm/s.
7. `SetNetCullDistanceSquared` at run time under Iris.
8. `World->GetSubsystem<UBCVehicleServiceBase>()` finds the derived subsystem.
9. Python: `CustomInput`, `use_custom_primitive_data` on a vector parameter, `max_world_position_offset_displacement`, `DepthFade`, `PerInstanceCustomData.const_default_value`, `MEL.get_inputs_for_material_expression` order.
10. Dents move the surface with world position offset under Nanite. If cracks open between panels, lower the depth in `DENT_OFFSET`.

## How it feels to drive
31 December 2026. **Not compiled and not driven by anybody.** The numbers come from a small copy of the car on paper: the tyre of Chaos as far as it is known (slip angle up to 8 degrees, friction circle, 120 steps a second), our gears, brakes and input rates. The order of things should be right, a single number can be off by a fifth. Ford V-8 B-400 on dry dirt (Main Street) unless something else is said; the key is always held down fully.

| What | Before | Now | Target | By what |
|---|---|---|---|---|
| **Key held 1 s at 50 km/h, then let go** | the tail went on: 141 degrees more at 60 pictures a second, 31 at 30, 12 at 15 | 7 degrees more, straight after 0.4 s, at 15, 30 and 60 alike | under 10, and the same car on every computer | `TrailingHold` 0.2 |
| The same at 70 km/h; on asphalt; on grass at 50 | 113, 129, 142 degrees: turned round each time | 6, 7, 6 | under 10 | the same |
| Left and right in turns, 1.2 s each, at 70 km/h | spins after 4.4 s | slips 3 degrees | no spin | the same |
| Quarter turn at 20, 30, 40 km/h: metres ahead | 7.2, 14.6, 23.2 | 6.1, 11.7, 19.5 | Main Street is 9.6 m wide: a corner at 25 | grip of dirt 0.66 to 0.78, gravel 0.60 to 0.71, grass 0.54 to 0.64, `SideSlipModifier` 0.85 to 0.93 |
| Turning circle at 10, 30, 50, 70 km/h | 11, 21, 44 sliding, 75 sliding | 10, 21, 55, 93, not sliding | 12 at a walk | |
| Wheel by key, middle to stop, standing, 50, 90 km/h | 0.31, 0.47, 0.76 s; back 0.2 s | unchanged | | a tap of 0.1 s turns the car by 1 degree: no weaving |
| Key W to first movement; first metre | 0.32; 0.97 s | 0.25; 0.88 s | under 0.3 | pedal by key in 0.17 s, was 0.33 |
| 0 to 30, 0 to 50 km/h, top on dirt | 2.8, 5.6 s, 122 km/h | 2.5, 5.2 s, 122 | | grip |
| Full brake from 50, from 30 km/h | 14.6, 5.4 m | 12.2, 4.6 m | under 15, 5 | grip |
| S from 30 km/h until it runs backwards | 2.0 s | 1.6 s | under 2 | |
| Backwards with the full key, 3 s | swings round, 113 degrees at 15 km/h, slip 28 | 91 degrees at 25 km/h, slip 19 | can be steered | the wheels turn less from 11 km/h on; the front wheels hold more while they are the tail |
| Handbrake and full key for 1 s at 40 km/h | turns by 77 degrees in all | 109 degrees, slips 22 | round a street corner | rear grip under the handbrake 0.8 to 0.65 |
| Lean in a bend | about 5 degrees; tips at 1.17 g, tyres let go at 0.8 | the same | no turning over on a road | |
| Glancing along a wall at 20 degrees | friction 0.7: a quarter of the speed gone; bounce 0.3 | 0.25: a tenth; 0.05 | slides along | `UBCVehicleHullComponent::Smooth` |
| Kerb of 15 to 18 cm, rail of 15 cm | hull has 13 cm of air over it, no stop | the same | | |
| Hangs on its belly, rear wheels in the air | for good | pushed with half a g after 0.7 s | free in 2 s | `HelpOut` |
| Wedged: W and S tried for 1.5 s each without 1.5 m of way | for good | nearly lifted and pushed | free | `HelpOut` |
| Lies on its side, driver in it | only by getting out and pressing E | stands after 1.2 s by itself | | `RightItself` |
| Engine off, boiled or switched off by Y | W did nothing, no word | W starts it after 0.4 s, or the screen says that it is dead or the tank is empty | | `WantsEngine` |
| Car brakes because the map ahead is not loaded | no word | one line on the screen | | `MindTheGap` |
| Got in without touching the mouse | the view stays on the door until 7 km/h | behind the car within 0.6 s | | `FollowCar` |
| Backing out of a corner | the view swung round by 180 degrees after a second | it stays, and turns only after 2.5 s backwards | | `FollowCar` |
| Pole between eye and car, door closes, crash | the view jumped to the car and crept back | passes; the arm is smoothed | no jerk | `Vehicle` in `BCPlayerCameraManager.cpp` |
| View from the driver's eyes, no mouse | did not turn with the car at all | turns with it | | `FollowCar` |

Out of reach of paper: how the bumps feel, the sound, whether Chaos really does what the copy does.

**To try without compiling**: `bc.Feel.CarHold` (tail: 0 comes round, 1 as made, 2 never), `bc.Feel.Grip`, `bc.Feel.Steer`. More in [feel.md](feel.md).

**`BC.Drive.Feel`** drives the car you sit in for about 40 s and writes `DRIVE` lines with yes or NO and `DRIVE result`. As the host, engine running, 60 m of free road ahead and 15 m to the left. It puts up a wall of its own and takes it away again; the car keeps a dent.

**For a person to try first**
1. Get into the Ford from the left, from the right and from behind, without touching the mouse. Does the view end behind the car?
2. Hold W to the end of Main Street, hold D for a second at about 30 mph and let go. It must run straight again. If not: `bc.Feel.CarHold 2`; if it feels like a tram: `0.5`.
3. Turn a corner at about 15 mph, then one at 25, which should run wide but not spin.
4. Drive nose first into a wall, hold S and D, drive on. Does the view stay calm?
5. Scrape along a wall and a parked car, and over the kerb and the railway.
6. Space at 25 mph with the key held: the tail must still come round.
7. Lift the car over with a ditch or a slope: it must stand by itself after a second or two.

## The numbers after round eleven
Calculated, not measured: engine curve, gears, air and rolling resistance, traction of the rear wheels, lean on the springs.
- **Grip** is now the surface table times the car, without the old factor 1.28: asphalt 0.86, dirt 0.66 (0.78 since 31 December, see "How it feels to drive"). Before, a hard bend at 1.1 to 1.4 g would have turned over trucks, the bus and the tractor. No tyre holds more than 0.8 of what tips the car (`TipGrip`), whatever style and boost add.
- **Springs** follow the weight on each axle. At rest they give 11 cm (luxury 16, trucks 10), 9 cm are left for bumps, and the hull starts at 30 cm (trucks 42).
- **Gears**: the box of the Model T would have hunted between its two speeds at about 22 km/h. The shift down now lies below the longest step.
- **Engines** keep more breath at the top; Model A, Fordor, Hudson, Packard, hearse, ambulance and Duesenberg are stronger, because they missed their top speed by up to a sixth.
- **Axles, tracks and wheel sizes** come from the models. The origin of bus, hearse and ambulance is not in the middle between the axles.
- `wagon` is the two-horse farm wagon of the model: about 25 km/h, no engine sound, smoke, heat, lamps, horn or tyres. It no longer drives in motor traffic.

| Expected | Top, asphalt km/h | 0 to 50 km/h s | 15 m, dirt s | Stop from 50 km/h, asphalt m |
|---|---|---|---|---|
| ford_v8_b400 | 126 | 5.0 | 3.3 | 14 |
| ford_v8_sedan | 132 | 5.0 | 3.3 | 13 |
| ford_v8_roadster | 139 | 4.5 | 3.2 | 14 |
| ford_model_a | 95 | 8.2 | 3.8 | 17 |
| ford_model_t | 66 | 22.7 | 4.7 | 25 |
| chevrolet_confederate | 107 | 7.8 | 3.9 | 15 |
| plymouth | 111 | 7.3 | 3.8 | 12 |
| buick_roadster | 127 | 7.3 | 3.9 | 14 |
| packard | 134 | 6.5 | 3.7 | 14 |
| hudson_police | 129 | 5.7 | 3.4 | 13 |
| ford_police | 127 | 5.2 | 3.3 | 14 |
| truck_flatbed | 93 | 10.9 | 3.8 | 18 |
| truck_moonshine | 120 | 6.6 | 3.5 | 15 |
| truck_mail | 94 | 9.9 | 3.8 | 17 |
| truck_oil | 85 | 10.1 | 3.8 | 20 |
| bank_car | 93 | 9.3 | 3.7 | 17 |
| bus | 89 | 12.3 | 3.9 | 20 |
| wagon | 25 | - | 5.8 | - |
| hearse | 111 | 8.6 | 4.1 | 15 |
| ambulance | 120 | 7.3 | 3.8 | 15 |
| motorcycle | 139 | 3.4 | 3.0 | 15 |
| tractor | 29 | - | 4.9 | - |
| ford_tt_truck | 52 | 17.1 | 4.5 | 27 |
| dodge_touring | 87 | 11.8 | 4.1 | 22 |
| chevrolet_superior | 84 | 12.1 | 4.1 | 23 |
| essex_coach | 94 | 9.4 | 4.0 | 20 |
| mack_ac | 48 | - | 4.4 | - |
| lincoln_l_police | 128 | 7.4 | 4.0 | 15 |
| studebaker_commander | 113 | 8.3 | 4.1 | 16 |
| cadillac_341 | 129 | 7.7 | 4.0 | 15 |
| packard_roadster | 137 | 7.5 | 4.1 | 15 |
| duesenberg_j | 177 | 4.9 | 3.6 | 13 |

### Proposal for `BC.Sandbox.Cars` (contributor 2)
For all models of the table, on a flat asphalt strip of 1.5 km; the existing steps stay.
1. **At rest**, 2 s after spawning: hub of each wheel within 2 cm of `Spec.Wheels[i]`, all wheels touching, pitch under 1 degree. For each wheel print `SpringForce`; together they carry the weight.
2. **Pull**: full throttle for 60 s. Print the time at 15 m and at 50 km/h, the top speed, and the number of gear changes. NO above four changes, or a top speed more than 10% from the table.
3. **Brake** from 50 km/h with the foot brake: distance within 20% of the table, heading changed by less than 5 degrees.
4. **Bend**: at 50 km/h (or 0.9 of the top speed) full lock for 3 s, both ways, dry asphalt. Print the greatest roll and sideways g. NO above 25 degrees of roll or with two wheels in the air for 0.3 s.
5. **Flat**: `BurstTyreNear` at the front left wheel. The corner sinks 5 to 8 cm, and the car pulls to the left at 40 km/h. Then `SetSimulated(false)`, `SetSimulated(true)`: the corner is still low.
6. **Surface**: the same braking on `grass`: longer than on asphalt, or the grip does not arrive at the wheels.
7. **Client**: 1, 2 and 5 with the car driven by a joined player, and again after respawn.
8. **Bump**: at 40 km/h over a plank 8 cm high: hull does not touch (no crash event).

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

**Doors and clips.** All moments are in the table `BCCarClips.h`, which the car, the players and the townspeople read; a seat stays taken until the door behind somebody shuts. For townspeople, who sit or stand at once, the car swings the door by `SwingDoor`, and does not drive off before it is shut. How people move between door and seat: `character.md`, "Movement of the body".

## The team
Two animals in front of `wagon`, 31 December. **Not compiled, nothing of it seen in Unreal.** The placing and the choice of clips were run against stand-ins for the engine: hitch, yoke and traces come out where `assets-src/animals/README.md` has them.

**What is there**
- `UBCTeamComponent`, made by the visuals of a vehicle with `bHorse` on every machine with a screen. It reads speed, steering and driver of the wagon, so nothing is sent. Bay and grey, or two mules, by the seed of the look: the same for everybody.
- The wagon still drives on its own wheels. The tongue now turns with the front axle, slowly while standing, and rises and falls with the road; the animals stand 1.22 m ahead of `hitch_l` and `hitch_r`, each with its hooves on the ground below it (traces within 70 m, beyond that the plane of the wagon).
- Clips by speed: `idle`, `pull` (starting, uphill, five or more people), `walk`, `trot` from 8.6 km/h. The steps go as fast as the ground (0.6 to 1.9 times the clip; slower than that they get shorter). The second one is 0.4 of a cycle behind. `head_toss` now and then while standing.
- `UBCTeamAnimInstance` plays them without an animation Blueprint and puts the bones `trace_*`, `yoke`, `rein_*` where they belong: reins to `hand_l` and `hand_r` of whoever sits on `seat_0`, else on the front of the bench.
- A shot within about 36 m, an explosion within 55 m or a horn within 7 m frightens them (`IBCAIService::GetBangs`): clip `shy`, or `head_toss` as long as there is none. On the move only neck and head.
- Every frame to 80 m, then less often, gone from 360 m on. They cast shadows like the cars. Gone as well when the wagon has burnt or lies on its side.
- `import_art.py`: `DA_<animal>` (`UBCAnimalAsset`: mesh, clips, their speeds from the catalog); `_far1` and `_far2` become levels 1 and 2 of the near mesh, with slots of their own because their pictures are laid out anew. When the engine refuses them a warning says so and the near mesh stays.
- Without the models the component switches itself off, and tongue and wagon are as before.

**What is missing**
- The short trace chains of older wagon models are part of the mesh `tongue`: there chains and traces both show. A model with a node `chains` of its own (`wagon()` in `assets-src/vehicles/trucks3.py`) loses them while a team is hitched.
- They are scenery: bullets, people and walls go through them, and the hull of the wagon ends where the tongue begins.
- `stop` and `graze` are not used; no hooves, snorts or jingling are heard; a fright does not move the wagon.
- The actor has no tag `Horse`, and `bHorses` of BCAI stays false. `BCBrainComponent` looks for bodies that collide within 1.1 m of a point 60 cm in front of somebody at a hitching rail, and takes the tag of the whole actor: people would stroke the wheels of a wagon, and never find the animals, which do not collide. The rails need horses of their own that stand there.

**Check when compiling:** `BoundsScale` set before `RegisterComponent`; `SkeletalMeshEditorSubsystem.import_lod` with a GLB (as for the cast); one `AnimSequence` for each clip of a GLB that also brings the mesh.

**To test:** import `animals` (`import_art.build(only='animals')`), look for "levels with" and "7 of 7 clips" in the log. `BC.Mission.Start bk_grapevine` has a hay wagon parked in Grapevine, `st_06_stringtown` another: a team is 3 m longer than the wagon was, so look whether it stands in a wall or a car. Then a wagon from the side, 6 m away: hooves on the ground and not sliding at walk and trot; the harness closed at yoke and singletree; reins in both hands. Full lock while standing: they step aside. A hill, a ditch. Fire a gun beside it. Walk away to 15, 45 and 360 m. A second player sees the same pair. Then rename `animals` in the generated art: the wagon drives as before, without errors.

## Damage, dirt and distance
Everything here is worked out on each machine from what is replicated anyway (`Dents`, `Holes`, `Condition`), so whoever joins later sees the same car. A missing file means the old behaviour, part by part.

| File in `/Game/Generated/Art/vehicles` | Used for | Without it |
|---|---|---|
| `DA_<car>_lite` | the car itself, and the body of traffic and parked cars | `DA_<car>` |
| `DA_<car>_far1` `_far2` `_far3` | from 80, 160 and 300 m, a tenth of slack; a car that is open, burning or ruined keeps its parts to 160 m | the next nearer one |
| `DA_<car>_damage` | hurt and ruined parts, flat tyres, broken lamps, cracks, splinters, stains of a boiled radiator | shader dents, hidden panes, wheel 18 % lower |
| `DA_<car>_burnt` | the wreck after the fire | the same car in black |
| `DA_bullet_holes` | up to 128 holes a car: in, out, graze, pellet, wood, tyre, glass | the painted hole on a plane |
| `SourceArt/vehicles/<car>_dirt.png` | red mud, white dust, bayou mud, winter road (custom data 34), by region, wetness and month | the general dirt |

**For a car of your own:** build its GLB with the node names of `docs/BLENDER.md`, then run `tools/blender.sh assets-src/vehicles/damage.py <car>` (it runs `lods.py` first) and `build_all.py`; no code is needed.

**How a car burns** (31 December, not compiled; numbers in `UBCVehicleSettings`, "Fire"). About thirty rounds of a revolver into the engine, forty into the rest, a crash above 14 m/s with a leaking tank, or fire itself. Then 16 s of smoke, white to black, in which it still drives; 14 s of small flames under the hood with "Get out!" on the screen; then it burns inside and hurts whoever stays (14 a second). `Condition.Burn` grows evenly from 0 to 250 in 45 s and is the one value for flames, soot and sound; 255 is the wreck. Three in ten blow up, from second 25 on (six with a leaking tank, a tank truck always); the others burn out without a blast. A grenade still blows it up at once.

**To look at:** shoot a car from the side with a rifle (holes in and out), drive it into a wall twice, shoot a tyre and a lamp, set it on fire, then have a second player join and compare. Walk away past 40, 80, 160 and 300 m.

## Somebody is hit: how far, how high, dead or alive (31 December 2026)
Calculated, not measured: a body of 70 kg, thrown from 95 cm, friction 0.75, with the brake. `BCFall::ThrownByCar`, `Strike` and `Tick` in `BCFall.cpp`; damage in `ABCVehicle::TickPeople`, `(m/s - 2.5)^1.45 * 3.2` for a car of 1,200 kg.
| km/h | Before, by itself | Before, pushed on by the car | Now, whole way | Now, to the side | Lies still after | Damage of 100 | The car loses |
|---|---|---|---|---|---|---|---|
| 15 | 1 m | 2 m | **3 m** | 1.3 m | 0.8 s | 7 | 0.2 m/s |
| 25 | 2 m | 5 m | **5 m** | 1.7 m | 1.1 s | 28 | 0.3 m/s |
| 30 | 3 m | 7 m | **6 m** | 2.0 m | 1.2 s | 41 | 0.4 m/s |
| 40 | 5 m | 12 m | **8 m** | 2.5 m | 1.4 s | 73 | 0.5 m/s |
| 50 | 7 m | 18 m | **10 m** | 2.8 m | 1.6 s | 100 | 0.6 m/s |
| 65 | 11 m | 29 m | **15 m** | 3.3 m | 2.0 s | 100 | 0.8 m/s |
| 90 | 18 m | 53 m | **24 m** | 4.3 m | 2.5 s | 100 | 1.2 m/s |
**Checked against the Mac:** the column "pushed on by the car" gives 53 m at 90 km/h; 48 m were measured there on 31 December. So the car carried them. One throw of 46 m at 40 km/h is not explained by it. With the first brake (`485b056b8`) the running game gave 2 to 19 m at 20 km/h, 11 to 32 at 40 and 40 to 48 at 90, most of them not at rest.

**Rest, since then:** 0.9 s after the hit, once they lie on the ground, at least 9 m/s are gone every second, whatever the road is made of; four seconds after the hit they lie in any case, asleep and without muscles. Calculated for friction from 0.75 down to 0.1: 3 to 6 m at 20 km/h, 6 to 11 at 40, 18 to 26 at 90, at rest after 1.2 to 2.9 s. A car that pushes them on is not in these numbers. Not measured.
- **Not carried along:** the metal stays solid all the time, because nobody may go through a car. Whoever is still before the bumper gets a push to the nearer side and a little up, twenty times a second for up to three seconds (`PushAside`). The column "Now" is without a car that pushes; how far it goes with one has to be measured.
- **Dead or alive:** up to 30 km/h they lose less than half of their health and get up. From about 48 km/h they die; a heavy car kills at 42, a light one at 53.
- **The driver** loses 5 percent of the speed.
- **Getting up:** the clips begin with the hips within 10 cm of where they lay, and the pose is blended for 0.45 s. New: not under a car, and with a step away from a wall.
- **On a slope** the feet are set by the ground under the hips; the clip itself is flat. Not looked at in a picture.
