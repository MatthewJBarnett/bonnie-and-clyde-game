# BCCombat
Written, not compiled. Only the fracture code (`BCFracture.cpp`) has been run, in a small test outside Unreal: the pieces fill the box exactly, in five shapes with three seeds each.

## Design
| File | What it does |
|---|---|
| `BCCombatSubsystem` | Adds the ability system and combat component to every `ACharacter` on the server, keeps the rewind history, traces bodies and cars |
| `BCCombatComponent` (+ `Shooting`, `Melee`) | One person: weapons, shots, reloads, blows, grabs, throws, wounds, condition, computer shooting, aim assist |
| `BCAbilitySystemComponent`, `BCAttributeSet`, `BCCombatEffects`, `BCCombatAbilities` | Gameplay Ability System: Health, MaxHealth, Armor; Fire, Aim, Block, Reload, Melee, HeavyMelee, Grapple, Throw |
| `BCBallistics` | Surfaces, falloff, scatter, penetration, ricochet |
| `BCCombatWorldComponent` | On the game state: fires, gas, blasts, damage to anything |
| `BCDestructible`, `BCFracture` | Windows, doors, crates, walls |
| `BCThrownItem`, `BCWeaponPickup` | Things in the air and on the ground |
| `BCWeaponParts` | Slides, bolts, pumps, cylinders, magazines and barrels that move |
| `BCCombatFXSubsystem`, `BCCombatVisuals` | Everything seen. Local, absent on a dedicated server |
| `Content/Python/bc/combat.py` | 12 particle materials, 15 decals, 3 broken-surface materials, `DA_CombatVisuals` |

**Bodies.** Bullets never use physics assets. A person is eleven capsules between joints, from the bones (`hips chest neck head upper_arm_l` ... or the usual Unreal names), or from proportions when there is no mesh. The same shapes are used by the shooter and by the server.

**Particles.** Niagara emitters cannot be authored from Python or C++, so smoke, sparks, tracers, casings, flames and gas are simulated in C++ and drawn as instanced meshes with procedural materials. Niagara systems made by hand in `/Game/Combat/FX` and called `NS_muzzle`, `NS_impact_<surface>` or `NS_explosion` are played as well (user parameters `Direction`, `Scale`).

**Destruction.** A pane, door, crate or wall panel is cut into convex pieces around the first hit. Pieces that lose contact with the frame fall. Flying pieces are Chaos rigid bodies on the `BCDebris` profile and do not touch people or cars. Geometry Collections are not used: they need the editor's fracture tool, and pieces computed from the impact cost a few bytes to replicate.

**Cover.** From `IBCCombatPawnInterface::GetCoverInfo`, or found by tracing. The shot starts above or beside the cover. Blind fire widens the cone (x2.4 + 2 degrees). An explosion through a wall does 22%.

**Moving pieces.** The importer splits a weapon into `SM_<id>` (the body) and one mesh for each node; `DA_<id>` holds their places. `combat.py` puts both into `DA_CombatVisuals`. `BCWeaponParts` moves the nodes `slide barrel bolt charging_handle pump lever cylinder hammer hammer_l hammer_r trigger magazine barrels` from the time of the last shot and of the reload; other nodes stay where they are. The sockets `muzzle`, `eject` and `hand_l` are used when present, and the left hand follows the pump. Only the owner and the server see a pistol locked open on an empty magazine. Not included: the revolver's cylinder swinging out, a visible stick magazine or cut-down BAR.

## Interface (`Interfaces/BCCombatInterface.h`)
- `IBCCombatantInterface::Get(Actor)`: input on the controlling machine, state everywhere, changes on the server. Null for the first moments of a life.
- `IBCCombatWorldInterface::Get(World)`: `Explode StartFire ReleaseGas PutOutFires PlantDynamite DealDamage SetWeather SetFriendlyFire IsBurning IsGassed`.
- `IBCDamageableInterface`: cars, props and animals receive the full description; everything else gets `TakeDamage`. Engine damage to a person (`TakeDamage`) is passed on to combat.
- `IBCCombatPawnInterface`: cover, seat, gas mask, cast id.
- Computer-controlled people: `GiveWeapon`, then `AttackTarget(Target, Skill, bBlind)` on every think, `StopAttack` at the end.
- Other modules add abilities to the same system: `UAbilitySystemGlobals::GetAbilitySystemComponentFromActor`. The tag `BC.State.Disabled` is present on every machine while a person is helpless.
- Events are listed in `Config/Tags/combat.ini`. `BC.Event.Combat.*` is server only; `BC.Event.CombatFX.*` is raised on every machine, for sound. Gunshots are also reported to `IBCAIService::ReportStimulus`, at most every 0.3 s.
- Weapon parts (`FBCLoadoutEntry::Mods`): 1 cut-down BAR, 2 stick magazine, 4 telescope, 8 full choke.

### What others must provide
- **World builders**: component tag `BCBreak.Window`, `BCBreak.Door`, `BCBreak.Crate` or `BCBreak.Wall` on static or instanced mesh components that may break. The pivot can be anywhere; the mesh should be box-shaped.
- **Doors** drawn from `buildings.json` belong to BCInteraction. Only tagged meshes and placed `ABCDestructible` actors break here.
- **Art**: weapons imported with `BCGlbImporter`, named as the weapon id, in a folder containing `weapon`; optional sockets `muzzle` (weapon), `weapon` and `back` (skeleton).
- **Environment**: `SetWeather(wetness, wind)`; without it a light breeze blows and everything is dry.
- **Vehicles**: a driver's character must stay owned by the player's controller, as it is now.
- **Audio**: sounds for the `CombatFX` tags.

## Network model
| What | How | Who |
|---|---|---|
| Shot | `ServerFire`: id, origin, direction, cone, time seen. No claimed hits | shooter to server, reliable |
| Hit | Server scatters the pellets inside the same cone with a secret random number and traces them against bodies and cars as they were then, at most 350 ms back, cars and who sits in them 50 ms further | server |
| Rounds in the gun | Server's count minus shots not yet acknowledged; a refused shot is acknowledged too, so the count corrects itself | owner |
| Shots of others | A counter and the last end point; every machine draws its own impacts | all but owner |
| Reload, swing, throw | `ActionState` with start time, so a newcomer joins halfway; old ones are not replayed | all but owner |
| Condition, wounds, equipped, grab | Push-model properties | all |
| Health | Attribute | all |
| Hit seen by the shooter | `ClientHit` with the place of the wound. Holes in walls are guessed at once, blood is not | shooter |
| Changing hands | `ClientTakeOver`: holstered or not, number of the last shot | new owner, reliable |
| Thrown item | Replicated actor; the thrower sees a ghost until the real one has come to rest or bursts | in range |
| Fires, gas, blasts | Fast array on the game state (48, 12, 24). A blast older than 1.5 s shows only its scorch | all |
| Broken things | Dormant actor with up to 15 blows; pieces are recomputed | within 400 m |

Bullet holes, casings and flying pieces are local decoration and are not sent.

**Server checks**: condition, weapon owned and in hand, rounds, reload, rate of fire (a budget that forgives about 3 late shots), origin near the shoulder and on the right side of the wall (from a car: when more than 3 m away), the same for throws, fire arc of the seat, cone no tighter than 70% of the server's estimate, fuse and strength of throws, finite numbers. The scatter cannot be predicted by a client. **The price**: a bullet hole on the shooter's own screen can be elsewhere in the cone than on the others' screens.

**Bandwidth, estimated, not measured**: automatic fire about 0.6 KB/s up for the shooter and 0.3 KB/s down per visible shooter. Six players firing at once: under 2 KB/s down each. Otherwise close to nothing.

Damage between partners is off except explosions (35%). Bullets pass through partners.

## Tuning
Weapon table: `BCWeaponTypes.cpp`. **Its order is part of the network protocol; add at the end.** Materials: `GMatter` in `BCBallistics.cpp`. Health of breakable things: `BCStartHealth`.
Players take 36% of bullet, 42% of pellet and 55% of blast damage. Head x3 (x1.7 on players), limbs x0.55. A leg wound slows to 68% for 14 s, an arm wound widens the cone x1.7. Fists, bat, gun butt and choking knock out for 16 to 45 s. Parry window 0.22 s. Fires spread to wood, hay, grass, cloth and paper, six steps at most, faster downwind, not when wetter than 0.65.
Cast multipliers used: `weaponSpread driveByAccuracy magazine suppression meleeDamage damageTaken`, and the shooting skill for cone, recoil and reload.

## What makes shooting feel good
Compared with GTA by reading the code, 31 December. "Added" is written and not compiled.

| What | Here | State |
|---|---|---|
| A hit | red marks around the cross for 0.3 s, longer for the head; a car: white | red added |
| A kill | the same, thicker, with a ring, and a deeper sound | was there |
| Sound and flash | in the frame of the click: the controller reads it before physics, the gun fires after it. The first click with the gun away only draws, 0.35 s | was there |
| Recoil | 35 % is a jolt of the picture that springs back. The rest turns the gun, and 60 % of that comes back from 0.14 s after the last shot (half of it in 0.1 s) | was there |
| Empty | loads by itself after 0.35 s, or the time between two shots if that is longer | was there |
| Camera while aiming | 165 cm behind instead of 335, lens 62 degrees instead of 82 | was there |
| Shooting out of a run | the run ends in the same frame, no pause | was there |
| Gun away by itself | after 20 s without aiming, shooting, loading, a person under the cross, bullets near by, a wound or the police. Not in a car | added |
| Blood of somebody else's shot, for a guest | `WoundEcho` on whoever was hit | added |
| Running people who are hit | 35 % of their speed for 0.7 s, at once (`WantedSpeed`) | added |

## Check when compiling
Compared with Epic's 5.8 API pages on 30 December 2026 and found right: `UDynamicMeshComponent` (`SetMesh`, `SetSimpleCollisionShapes`, `CollisionType`), `FMeshNormals::InitializeOverlayToPerTriangleNormals`, the overloads used on instanced meshes, `EGameplayModOp` value 0 (`AddBase`), `FOverlapResult::ItemIndex`, `GetPingInMilliseconds`, `SetNetUpdateFrequency`, `EAllowShrinking`, `LineTraceComponent`, the ability system calls, decals, Niagara, lights. The pages tell signatures, not behaviour.

Still open:
- `ActivationOwnedTags` and `ActivationBlockedTags`: protected, and the pages do not list protected properties.
- A `UDynamicMeshComponent` that simulates with convex shapes only.
- An ability system and attribute set created at runtime on the server and replicated under Iris. If clients see no health, look here first.
- `FastArraySerializer` with a `NotReplicated` back pointer under Iris: throw dynamite and see that a client gets the blast.
- `ItemIndex` really being the instance number for instanced meshes.
- `combat.py`: HLSL structs inside Custom nodes on Metal; that Substrate converts the classic pins; that U runs along +X on `/Engine/BasicShapes/Plane` (flames upside down if not).
- Attaching a held person to the holder with movement disabled.
- Directions of the moving pieces (`BCWeaponParts.cpp`): bolt handle up, barrels down, lever loop down and forward, magazine out. They follow from the notes of the artist and were not seen.

## Everybody shows a hit
- **Figures of the crowd** have no collision. `GetAimDirection` asks `FindCrowdOnRay`, and `Shoot` makes real up to three who stand in the line (`PromoteCrowdOnRay`) and a passing car with its driver (`PromoteTrafficOnRay`). `Equip` then calls `IBCAIPerson::CombatReady`, so that health and reactions exist before the bullet and not a frame later.
- Every bullet and blow sends `HitReact`, also to people who take no damage (`SetDamageTakenScale` 0); the shooter gets the mark and the sound. An ordinary person falls at every bullet that does not kill, wherever it hits (at most once in half a second), and gets up again to run bent; buckshot from under 7 m throws anybody over.
- The dead are struck too (`TracePeople(..., bFallen)`) and are pushed. Orders and eyes still pass over them.
- Without `DA_CombatVisuals` blood, dust, tracer, flash and sparks are plain coloured scraps instead of nothing. The own tracer is brighter and lasts at least 0.03 s.
- **At arm's length**: somebody under the mark less than 90 cm from the chest of the shooter was missed, because the bullet then flew parallel to the view, half a step beside them. Now it goes to them. Within 6 m whoever has the capsule in the line is hit in the body (`TraceNear`), whatever the bones say.
- Two bullets in the body are enough up to about 22 m (52 of 100 each). After any bullet of a player nobody can shoot or run for 0.7 s.
- `IsPersonInSight` tells the HUD whether a shot now would hit somebody.
- Drawing and putting away send `Equip` (arm and sound). Everybody within 11 m who sees it reacts at once, clerks raise their hands, the marshal says "Put that gun away!" within a tenth of a second, and nobody sells to somebody with a gun in the hand. The mouse wheel does not draw a gun; keys that can do nothing say why.
- Tests: `BC.Sandbox.ShootEveryone` (ten kinds of people, from the hip at 1, 2 and 5 m, aimed at 1, 2, 5, 20 and 50 m, a tenth of a second) and `BC.Sandbox.ShootCrowd` (six passers-by of Grapevine, from the hip). Neither has run yet.

## Test plan
Two and six clients, `Net PktLag=100`, `Net PktLoss=2`.
1. Shoot a running man at 40 m, and the driver of a passing car: hits land where they were seen. Repeat with lag 300: hits need a lead (350 ms limit).
2. Empty the Thompson: the count never jumps, and reloading ends without a pause.
3. Join while a building burns, a window is half broken, someone lies knocked out and someone reloads: all of it is there, no old blast is replayed.
4. Break one window from two clients at once: the same hole on all screens, also after walking 500 m away and back.
5. Throw dynamite as a client: one stick is seen, not two, and it never jumps back. Shoot it in the air. Throw it into other dynamite.
6. Disconnect while holding somebody, and while holding the trigger: the captive is free, the firing stops.
7. Swap partner and character, or reconnect after 50 shots, then shoot: the first shot counts.
8. Grab, choke, shove; parry; take down from behind; surrender and stand up.
9. Six players fire for a minute: `stat net` under 10 KB/s each, frame time on the MacBook within the budget.
10. Fire and reload every gun, seen by its owner and by a friend: slide, bolt, pump and magazine move, and the left hand stays on the pump. Join during a reload.
