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
| `BCCombatFXSubsystem`, `BCCombatVisuals` | Everything seen. Local, absent on a dedicated server |
| `Content/Python/bc/combat.py` | 12 particle materials, 15 decals, 3 broken-surface materials, `DA_CombatVisuals` |

**Bodies.** Bullets never use physics assets. A person is eleven capsules between joints, from the bones (`hips chest neck head upper_arm_l` ... or the usual Unreal names), or from proportions when there is no mesh. The same shapes are used by the shooter and by the server.

**Particles.** Niagara emitters cannot be authored from Python or C++, so smoke, sparks, tracers, casings, flames and gas are simulated in C++ and drawn as instanced meshes with procedural materials. Niagara systems made by hand in `/Game/Combat/FX` and called `NS_muzzle`, `NS_impact_<surface>` or `NS_explosion` are played as well (user parameters `Direction`, `Scale`).

**Destruction.** A pane, door, crate or wall panel is cut into convex pieces around the first hit. Pieces that lose contact with the frame fall. Flying pieces are Chaos rigid bodies on the `BCDebris` profile and do not touch people or cars. Geometry Collections are not used: they need the editor's fracture tool, and pieces computed from the impact cost a few bytes to replicate.

**Cover.** From `IBCCombatPawnInterface::GetCoverInfo`, or found by tracing. The shot starts above or beside the cover. Blind fire widens the cone (x2.4 + 2 degrees). An explosion through a wall does 22%.

**Not included**: moving slides, bolts and magazines on the held gun; the model is one piece.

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
- **Art**: weapon meshes imported as one static mesh each, named as the weapon id, in a folder containing `weapon`; optional sockets `muzzle` (weapon), `weapon` and `back` (skeleton).
- **Environment**: `SetWeather(wetness, wind)`; without it a light breeze blows and everything is dry.
- **Vehicles**: a driver's character must stay owned by the player's controller, as it is now.
- **Audio**: sounds for the `CombatFX` tags.

## Network model
| What | How | Who |
|---|---|---|
| Shot | `ServerFire`: id, origin, direction, cone, time seen. No claimed hits | shooter to server, reliable |
| Hit | Server traces the same pellets (seed from the shot id) against bodies and cars as they were then, at most 250 ms back | server |
| Rounds in the gun | Server's count minus shots not yet acknowledged; a refused shot is acknowledged too, so the count corrects itself | owner |
| Shots of others | A counter and the last end point; every machine draws its own impacts | all but owner |
| Reload, swing, throw | `ActionState` with start time, so a newcomer joins halfway; old ones are not replayed | all but owner |
| Condition, wounds, equipped, grab | Push-model properties | all |
| Health | Attribute | all |
| Thrown item | Replicated actor; the thrower sees a ghost until it arrives | in range |
| Fires, gas, blasts | Fast array on the game state (48, 12, 24). A blast older than 1.5 s shows only its scorch | all |
| Broken things | Dormant actor with up to 15 blows; pieces are recomputed | within 400 m |

Bullet holes, casings and flying pieces are local decoration and are not sent.

**Server checks**: condition, weapon owned and in hand, rounds, reload, rate of fire (a budget that forgives about 3 late shots), origin near the shoulder and on the right side of the wall, fire arc of the seat, cone no tighter than 70% of the server's estimate, fuse and strength of throws, finite numbers. **Known limit**: the scatter follows from the shot id, so a modified client could compensate for it.

**Bandwidth, estimated, not measured**: automatic fire about 0.6 KB/s up for the shooter and 0.3 KB/s down per visible shooter. Six players firing at once: under 2 KB/s down each. Otherwise close to nothing.

Damage between partners is off except explosions (35%). Bullets pass through partners.

## Tuning
Weapon table: `BCWeaponTypes.cpp`. **Its order is part of the network protocol; add at the end.** Materials: `GMatter` in `BCBallistics.cpp`. Health of breakable things: `BCStartHealth`.
Players take 36% of bullet, 42% of pellet and 55% of blast damage. Head x3 (x1.7 on players), limbs x0.55. A leg wound slows to 68% for 14 s, an arm wound widens the cone x1.7. Fists, bat, gun butt and choking knock out for 16 to 45 s. Parry window 0.22 s. Fires spread to wood, hay, grass, cloth and paper, six steps at most, faster downwind, not when wetter than 0.65.
Cast multipliers used: `weaponSpread driveByAccuracy magazine suppression meleeDamage damageTaken`, and the shooting skill for cone, recoil and reload.

## Check when compiling
- `UDynamicMeshComponent`: `SetMesh`, `SetSimpleCollisionShapes(const FKAggregateGeom&, bool)`, public `CollisionType`, and that it simulates with convex shapes only.
- `UE::Geometry::FMeshNormals::InitializeOverlayToPerTriangleNormals`; include paths under `DynamicMesh/`.
- `BatchUpdateInstancesTransforms`, `AddInstances`, `SetCustomDataValue` on instanced meshes (overloads change between versions).
- `EGameplayModOp` value 0 is "add"; tags in the constructors of abilities (`ActivationOwnedTags`, `ActivationBlockedTags`).
- An ability system and attribute set created at runtime on the server and replicated under Iris. If clients see no health, look here first.
- `FastArraySerializer` with a `NotReplicated` back pointer under Iris.
- `FOverlapResult::ItemIndex` for instanced meshes, used to find the piece a broken actor replaces.
- `APlayerState::GetPingInMilliseconds`, `AActor::SetNetUpdateFrequency`, `EAllowShrinking`.
- `combat.py`: pin names `Opacity` (DepthFade) and the first input of VertexInterpolator; HLSL structs inside Custom nodes on Metal; that Substrate converts the classic pins; that U runs along +X on `/Engine/BasicShapes/Plane` (flames upside down if not).
- Attaching a held person to the holder with movement disabled.

## Test plan
Two and six clients, `Net PktLag=100`, `Net PktLoss=2`.
1. Shoot a running man at 40 m, and the driver of a passing car: hits land where they were seen. Repeat with lag 300: hits need a lead (250 ms limit).
2. Empty the Thompson: the count never jumps, and reloading ends without a pause.
3. Join while a building burns, a window is half broken, someone lies knocked out and someone reloads: all of it is there, no old blast is replayed.
4. Break one window from two clients at once: the same hole on all screens, also after walking 500 m away and back.
5. Throw dynamite: one stick is seen, not two. Shoot it in the air. Throw it into other dynamite.
6. Disconnect while holding somebody, and while holding the trigger: the captive is free, the firing stops.
7. Swap partner and character, then shoot: the first shot counts.
8. Grab, choke, shove; parry; take down from behind; surrender and stand up.
9. Six players fire for a minute: `stat net` under 10 KB/s each, frame time on the MacBook within the budget.
