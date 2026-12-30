# Network review: six players
Independent review of the C++ on disk on 30 December 2026, 07:47 to 07:57 UTC: `BCCore`, `BCCharacter`, `BCCombat`, `BCVehicles`, `BCAI`, `BCLaw`. **By reading only: nothing was compiled or run.**
Line numbers are from that time and move as people edit; search for the function name. Paths are under `unreal/BonnieClyde/Source`.
Every module was still being written, so **no code was changed**: each fix below is for the module's owner to apply.

**Verdict.** The design is right: server truth, late joiners get state and not multicasts, saved moves with a full correction, rewound shots, cars simulated by their driver with epochs and checks. There is one cosmetic multicast.
Four faults would spoil a session as written (1 to 4). Fix these before the first six-player test.

## Not on disk yet, so not reviewed
`BCVehicleUserComponent`, `BCVehicleSubsystem`, trains, the body of `BCTrafficSubsystem`, and all of `BCOnline`. `BCGangSubsystem.cpp`, `BCVehicleEffects.cpp` and a few other files landed at the very end and were not read. `BCPopulationBubble` requests were: checked and rate-limited, good. `BCPlayerController.cpp` was read in part, `BCPartyComponent.cpp` once.
What the missing parts must do is in "Rules for the missing parts".

## Breaks the game for somebody

### 1. After reconnecting or changing character, a client's gun fires blanks (fixed)
**Fixed**: the check and the dirty mark were in the code already; now `ClientTakeOver` also tells a new owner the last number at once, so that not even the first shot is lost.
`BCCombat/Private/BCCombatShooting.cpp`: `FireNow` 349, `ServerFire_Implementation` 445, `EndThrow` 1017.
`AckedShot` stays on the character; `NextShotId` starts at 0 on a new client. The server drops each shot whose id is not above `AckedShot`, so somebody who had fired 200 rounds fires 200 more into nothing, with sound and tracers. The same happens to a guest who joins as the character the computer was playing (`BCPartyComponent.cpp` 141) and after swapping with a partner, because the computer's shots raise the counter too.
Fix, in `FireNow` before `++NextShotId`, and in `EndThrow` before `Request.ThrowId = ++NextShotId`:
```cpp
if (!IsServer() && static_cast<int16>(AckedShot - NextShotId) > 0)
{
	NextShotId = AckedShot;
}
```
The server branch of `FireNow` also sets `AckedShot` without marking it, so a new owner may never receive it. After line 353 add `MARK_PROPERTY_DIRTY_FROM_NAME(UBCCombatComponent, AckedShot, this);`.

### 2. Jail, phone boxes and other server work far from every player finds no ground
`Config/DefaultEngine.ini` turns World Partition server streaming on: the host has collision only around players. These trace for ground elsewhere and get nothing:
- `BCLaw/Private/BCLawCustody.cpp` `CellPlace` 263 and `WalkOut` 377: the cell and the prisoner land at the map's Z of 0, under a hill or in the air. An interior cell tagged `JailCell_*` is not found either, because its actor is not loaded.
- `BCLaw/Private/BCLawWitnesses.cpp` 164 to 192: all phone boxes and poles are placed once at start; those outside the host's surroundings are at the wrong height and never on their wall.

Fix `UBCLawSubsystem::FindGround` (`BCLawSubsystem.cpp` 1344): when the trace fails, use the height data, which needs no streaming.
```cpp
#include "Interfaces/BCWorldGenInterface.h"
// replaces the final "return false;"
if (const UBCWorldMapBase* Map = UBCWorldMapBase::Get(this))
{
	if (Map->IsReady())
	{
		InOutPoint.Z = Map->GetGroundHeight(InOutPoint.X, InOutPoint.Y);
		return true;
	}
}
return false;
```
Then place each phone box when its cell has loaded near a player, not in one go. For the cell: move the prisoner first, and look for the tagged interior after `EndTransit`.
Rule for all modules: **the server may trace, overlap or iterate placed actors only near a player.** Elsewhere use `UBCWorldMapBase` or exported data.

### 3. People fall through the world after a long teleport
- `BCCharacter/Private/BCCharacter.cpp` `TickGroundHold` 1461: after 25 s the hold ends even when no ground was found. Use `if (bReady || (bHere && GroundHoldTime > 25.f))`. When nothing is found after 40 s, set the height from `UBCWorldMapBase::GetGroundHeight` and go on holding.
- `BCLawCustody.cpp` 332 and 378 use `Pawn->TeleportTo`, which skips that hold. `WalkOut` has no hold at all. Use this instead, and keep `TeleportTo` only for other pawns:
```cpp
if (IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(Pawn))
{
	Person->TeleportCharacter(Street + FVector(0.0, 0.0, 100.0), FRotator::ZeroRotator);
}
```
- `BCLaw/Private/BCLawPlayerComponent.cpp` `ApplyFreeze` 97 sets the movement mode itself. When it ends it can set Falling while the character's own hold, seat or ragdoll is still on. For an `IBCCharacterInterface` pawn, let the server call `SetMovementLocked(TEXT("law"), bFreeze)` and change no movement mode; the lock is replicated and predicted.
- `TeleportCharacter` 1391 turns only the server's view. After it add `if (APlayerController* Player = Cast<APlayerController>(Controller)) { Player->ClientSetRotation(FRotator(0.f, Rotation.Yaw, 0.f)); }`.
- `ServerGroundReady()` carries no place. With over 300 ms of delay the owner can confirm the ground they just left. Send `FVector_NetQuantize At` and accept it only within 10 m of the character.

### 4. A friend who drives away freezes on your map and screen
Characters of players are always relevant, cars only within 450 m (`BCVehicles/Private/BCVehicle.cpp` 105). While attached, the engine sends the attachment and not the position. On a machine that does not have the car, the person stays where it was last known.
Fix at the end of `ABCVehicle::SetPhase` (`BCVehicleSeats.cpp` 221; every seat change passes here):
```cpp
// A car with a player in it is relevant wherever it is: the diagonal of the map is 6.3 km.
const bool bPlayer = Seats.ContainsByPredicate([](const FBCSeatState& S) { return IsHuman(S.Occupant); });
SetNetCullDistanceSquared(FMath::Square(bPlayer ? 700000.f : UBCVehicleSettings::Get().CullDistance));
```
`ClearSeat` empties the seat before it calls `SetPhase`, so the distance shrinks again. Cost: at most five extra cars, about 6 KB/s. Check with Iris on that a change at run time is obeyed (see "Check when compiling").

## Felt often

### 5. Getting out of a car throws you about for one round trip
`BCCharacter.cpp` `ApplySeat` 1159. Owners do not receive `ReplicatedMovement`. On the owner's machine the person is detached at the seat, collision goes on inside the car body, and falling starts. The physics pushes them out somewhere until the first correction.
Fix: replicate where they got out, together with the seat.
```cpp
// BCCharacter.h
USTRUCT()
struct FBCSeatExit
{
	GENERATED_BODY()
	UPROPERTY() FVector_NetQuantize10 Location = FVector_NetQuantize10(ForceInitToZero);
	UPROPERTY() FVector_NetQuantize Velocity = FVector_NetQuantize(ForceInitToZero);
	UPROPERTY() float Yaw = 0.f;
};
UPROPERTY(Replicated) FBCSeatExit SeatExit;   // push model, no condition, like Seat
```
In `LeaveSeat`, set it after `Spot` is known and mark it dirty; no `ForceNetUpdate` may come between `Seat` and `SeatExit`. In the `else if (bSeatApplied)` branch of `ApplySeat`, before `SetPersonCollision(true)`:
```cpp
if (GetLocalRole() == ROLE_AutonomousProxy)
{
	SetActorLocationAndRotation(FVector(SeatExit.Location), FRotator(0.f, SeatExit.Yaw, 0.f), false, nullptr, ETeleportType::TeleportPhysics);
}
```
Set `BCMovement->Velocity = FVector(SeatExit.Velocity)` after `SetMovementMode`. RepNotifies run after all properties of an update are written, so the order of the two does not matter.

### 6. Taking cover sometimes fails under delay
`BCCharacter/Private/BCCharacterMovement.cpp` `ClientHandleMoveResponse` 177. Any correction for a move made *before* the key was pressed finds the person walking and clears `bWantsCover`; replaying enters cover and the next move leaves it. A correction for a move already forgotten also overwrites `State`, although the engine ignores it. Replace the function:
```cpp
void UBCCharacterMovement::ClientHandleMoveResponse(const FCharacterMoveResponseDataContainer& InResponse)
{
	bool bAskedForCover = false;
	if (!InResponse.IsGoodMove())
	{
		if (const FNetworkPredictionData_Client_Character* Data = GetPredictionData_Client_Character())
		{
			// A move that is no longer kept has been dealt with: the engine ignores the answer, and so must we.
			const int32 Index = Data->GetSavedMoveIndex(InResponse.ClientAdjustment.TimeStamp);
			if (Index != INDEX_NONE)
			{
				State = static_cast<const FBCMoveResponseDataContainer&>(InResponse).State;
				bAskedForCover = static_cast<const FSavedMove_BC*>(Data->SavedMoves[Index].Get())->bWantsCover;
			}
		}
	}
	Super::ClientHandleMoveResponse(InResponse);
	if (bAskedForCover && !IsBCMode(EBCMoveMode::Cover))
	{
		// The server found no cover there: do not keep asking.
		bWantsCover = false;
	}
}
```

### 7. Stutter while climbing into a car or doing any warped action
`BCCharacter.cpp` `PlayWarpedClip` 1036, used by `BCVehicleSeats.cpp` 335. The server starts the root motion half a round trip before the owner, so every move in between is "wrong" and corrected.
Fix: while a warped clip runs, the server lets the owner's own playback stand, because the end is authoritative anyway (`EnterSeat` attaches the person). Set `BCMovement->bIgnoreClientMovementErrorChecksAndCorrection = true` in `PlayWarpedClip`, remember `WarpUntil = GetServerTime() + 4.f`, and clear it in `ServerTick` when `!Seat.Vehicle` and the clip was stopped, replaced or `WarpUntil` has passed. The next ordinary move then corrects what is left.

### 8. The driver slides about inside the cabin after a correction
The car hides a correction by moving `VisualRoot`, but people are attached to the hull. In `ABCVehicle::SitDown` (`BCVehicleSeats.cpp` 352) add `Chair.Attach = VisualRoot;`. It is a default subobject, so it can be replicated. Plain pawns: `AttachToComponent(VisualRoot, ...)` at 368.

### 9. Passengers of a client point their gun the wrong way on the host
`BCCharacter.cpp` `GetViewDirection` 1567. In this vehicle design the player's controller keeps the character. Seated people send no moves, so the server's control rotation is old, yet the server uses it for every remote player: the host sees the wrong pose, and threats and the crowd's line of fire use the wrong direction. `ServerSeatView` already brings the right one. Replace the condition with `if (ActiveSeat.Vehicle)`; the local player has returned above.

### 10. People vanish in the distance when a friend walks among them
`BCAI/Private/BCCrowdSubsystem.cpp` `RefreshHidden` 714. When someone near player A becomes a full character, player B stops drawing the crowd figure after 1.5 s. The character reaches B only within 160 m, but the crowd is drawn to 280 m, so a ring of the street empties for B.
Fix: keep the figure while this machine has no character and the place is beyond its reach.
```cpp
const APlayerController* Viewer = GetWorld()->GetFirstPlayerController();
const bool bReachesUs = IsServer() || !Viewer || !Viewer->PlayerCameraManager
	|| FVector::DistSquared(Viewer->PlayerCameraManager->GetCameraLocation(), Current[Exception.Person].Position) < FMath::Square(15500.0);
Hidden[Exception.Person] = People->FindByPerson(Exception.Person) != nullptr || (bReachesUs && GetTime() > Limit);
```
`Current[].Position` stays at the last planned place while hidden, which is near enough here.

### 11. One player's cutscene calls off the police for everybody
`BCLaw` `SetSuppressed(FName, bool)` (`BCLawSubsystem.cpp` 1542) is global: sight, search, crimes and dispatch stop for all six. Give it a player, `SetSuppressed(FName Reason, bool, const APlayerState* Who = nullptr)`, keep `TMap<FName, TSet<FName>>` by outlaw id, and test `IsSuppressed(Outlaw)` in `TickSight`, `TickSearch`, `TargetFor` and `ReportCrime`. Null stays "everybody", for scenes the whole party is in.
The same assumption in smaller form: `IBCAIService::SetPublicMood` takes one heat for the world.

### 12. Reconnecting is refused or gives the wrong body
`BCCore/Private/BCGameFramework.cpp` `PreLogin` 282 and `BCCharacter/Private/BCPartyComponent.cpp`. The idea is good: the character waits 30 s with a computer's mind and `Reclaim` gives it back. Three gaps:
- After a dropped line the old connection lives until `ConnectionTimeout=20`. Until then the character is not held, so a player who is back in 5 s gets a second character, or "server full" in a full game. In `PreLogin`, before `Super`, look for a connected player whose `PlayerState->GetUniqueId()` equals `UniqueId` (both valid), close that connection and refuse with "Reconnecting, one moment". The client tries again after a second and finds its character held.
- `IsReturningPlayer` returns false and nobody overrides it, so in a game of six the kept place is refused to its own player. `BCOnline` must override it and ask the party whether the key is held.
- `MakeKey` falls back to the player's *name*. Anybody called the same takes the character, weapons included. Without a verified online id, use a random token that the server gave the client when it first joined.

## Felt sometimes
| # | Where | What happens | Fix |
|---|---|---|---|
| 13 | `BCVehicleDamage.cpp` `WatchForCrash` 735 | After 400 ms of lost packets a braking car "crashes": the change in speed is divided over 0.1 s | In Follow mode use the time between the two moves: `Natural = 1500 * max(CrashTimer, (NetState.Time - CrashStamp) / 1000) + 160`. Keep `CrashStamp` and reset it with `bCrashValid` |
| 14 | `BCVehicleDamage.cpp` `StruckByTrain` 704 | A car driven by a client takes damage but does not move | In Follow mode: set `NetState.Velocity` to the new speed, call the epoch part of `Correct()` without halving the speed, then crash. Do the same for explosions |
| 15 | `BCVehicleNet.cpp` `TickFollow` 423 | The host follows remote cars 40 ms behind with moves every 33 ms: any jitter means guessing | 0.07 on a listen server, 0.04 on a dedicated one |
| 16 (fixed) | `BCDestructible.cpp` `Smash` 446 | The server cuts glass from an exact point, clients from one rounded to a millimetre: now and then a shard or its collision differs | Round first: `FMath::RoundToDouble(x * 10.0) / 10.0` for each coordinate of `Blow.Point` |
| 17 (combat part fixed; `BCVehicle` open) | `BCDestructible.cpp` 451 and 471 | Dormancy is flushed after the change. The old replication system may then not see the change | `FlushNetDormancy()` first, then change, then mark dirty. `BCLawPhoneBox::SetCut` does it right. The same order matters in `BCVehicle` `PushCondition`: call `WakeNet()` before `Condition` is written |
| 18 (fixed) | `BCThrownItem.cpp` `MakeGhost` 73 | The thrower's stick jumps back about 1.5 m at 100 ms when the real one takes over | Do not swap: hide the real one from the thrower (`SetOwnerNoSee`) until it rests, and let the ghost fly until then |
| 19 | `BCCharacter.cpp` `SetRevivedBy` 478, `TickDown` 419 | If the helper disconnects, the time they spent is not given back and the friend may die at once | In `TickDown`: if `Down.ReviveEnd > 0` and `!IsValid(Down.Reviver)`, add `Now - Down.ReviveStart` to `Down.End`, zero the revive fields, mark dirty |
| 20 | `BCLawSubsystem.cpp` `TakeMoney` 1392 | Changes `Money` directly, so the host's own money display hears nothing | `return Player->AddMoney(-Cents)` and keep the event |
| 21 (fixed) | `BCCombatComponent.cpp`, `InputBits` | Not sent to the owner. On reclaiming a character the owner believes the gun is away while others see it drawn | On possession the server calls `SetHolstered(true)`, which tells the owner. Done differently: the server tells the new owner the true state, so a drawn gun stays drawn |
| 22 | `BCNPCCharacter.cpp` `StartRagdoll` 494 | A body rolls to different places on each machine; the "loot" prompt is where the server has the capsule | Copy the pull towards the capsule from `ABCCharacter::TickRagdoll` |

## Faults that are not network faults but were found on the way
- `BCLaw/Private/BCLawProps.cpp` 211 to 215: roadblock barriers and nails wait for overlaps, but `BCVehicleHullComponent` and both shells have overlap events off. **Roadblocks never break and never burst a tyre.** Turn on overlap events for the hull and let it overlap those boxes, or let the roadblock look for cars five times a second.
- `BCLaw/Private/BCLawOfficer.cpp` `Shoot` 157 traces `ECC_Visibility`, which people ignore. **Police bullets pass through players.** (Fixed in BCLaw: this class is gone; officers are BCAI people who fight with `AttackTarget`.) Officers have a `UBCCombatComponent` like everyone else: use `AttackTarget`, which also gives them the same shots, wounds and sounds.
- **Officers shot by players do not die for the law.** (Fixed in BCLaw: `OnDeathEvent` and `OnDamageEvent` now look for officers first, and `IsUp` reads the condition.) `DealDamage` gives the wound to their `UBCCombatComponent` and never calls `ABCLawOfficer::TakeDamage`; `OnDeathEvent` (`BCLawSubsystem.cpp` 1719) skips officers. The body falls while the dispatcher still commands it. Listen to `OnConditionChanged` in the officer: on `Dead` call `OnOfficerHurt(..., true)` and `Die`; on damage `OnOfficerHurt(..., false)`. Drop the officer's own `Health` and give `Spec.Health` to `SetMaxHealth`.
- `BCLaw/Private/BCLawOfficer.cpp` 121 turns each spoken line into an `FName`. Names are never freed. Send the text in a state struct like `ABCNPCCharacter::Speech`, which late arrivals also see.
- Two ways to hold a hostage exist: `UBCCombatComponent::PressGrapple` and `ABCNPCCharacter::SetHeldBy`. Both attach the same person. One must call the other. (Combat part fixed: it no longer grabs a person who hangs on somebody, does not take the captor for a car, and the captor's bullets pass the hostage. Open in BCAI: `TakeHostage` must refuse when `GetCombatant()->IsBeingHeld()`.)

## Events that only the host hears
The bus is local. Server-only events are right for law, crowds and missions, but a HUD, voice or music listener will work for the host and be silent for five friends. These are raised on the server alone:
`BC.Event.Combat.*`, `BC.Event.Vehicle.*`, `BC.Event.Law.*` except Bark and Shot, revived, bled out, mask, `BCCharacterTags::CastChanged`, joined, left, looted, robbed.
Rule for `BCUI`, `BCAudio` and `BCLife`: show things from replicated state (`Condition`, `Seats`, `Condition.Flags`, `UBCLawPlayerComponent`, notices, player state). Tags said to be raised on "every machine" may be used directly.
Combat part fixed: `BC.Event.CombatFX.Action` now also comes for falling, dying, giving up and getting up, and `BC.Event.CombatFX.Hazard` for fires and gas, on every machine.

## Authority and cheating
Requests are checked well: seats, bribes, robbery, picking up, throwing, rate of fire, spread, muzzle position. What is left:
- **Ground and transit confirmations** are believed. Harmless, but they end protection early.
- **Shots from a car** (fixed, throws too) (`ServerAcceptShot`) skip the wall test and allow 13 m of error at speed. Trace from the server's seat to the claimed origin when it is more than 3 m away.
- **Character clock**: add `bMovementTimeDiscrepancyDetection=True` to `[/Script/Engine.GameNetworkManager]`. Leave the resolution off: among friends a hitch is commoner than a speed hack.
- **A driver's machine never tells of its crashes**; the server infers them from speed. A cheat can hide them. Accept that.

## Single-player assumptions
`GetFirstPlayerController` occurs in: `BCCrowdSubsystem` (2), `BCCombatFXSubsystem` (2), `BCCombatWorldComponent`, `BCCharacter::ReactToHit`, `BCAnimInstance`, `BCVehicleEffects`, `BCDevCommands`. The ones read ask "who looks at this screen", which is right on a client and on a listen host, where the local controller is always first.
On a dedicated server it returns a remote player: put `if (GetNetMode() == NM_DedicatedServer) return;` at the top of `UBCCombatWorldComponent::Draw` (fixed). No `GetPlayerController(0)`, `GetPlayerPawn` or `GetPlayerCharacter(0)` in game code. AI, promotion, spawning and streaming count every player.

## Iris
`net.Iris.UseIrisReplication=1` is set, so:
- `SetupIrisSupport(Target);` is only in `BCCore.Build.cs`. Add it to **BCCharacter, BCCombat (fixed), BCVehicles, BCAI and BCLaw** and to every module with replicated structs. `BCCombat` and `BCAI` have fast arrays (fires, blasts, crowd exceptions).
- Do not write `IsNetRelevantFor` or `ReplicateSubobjects`: Iris does not call them. Nobody does today.
- Until the first build is stable, test each network fault with `net.Iris.UseIrisReplication=0` too. It tells our faults from the engine's.

## Bandwidth, by estimate
Per client in a busy town, download. Assumes about 45 bytes for each update with overhead.

| Source | Updates | KB/s |
|---|---|---|
| Five other players | 30 Hz | 7 |
| Their weapons, conditions, law state | on change | 3 |
| 20 people near | 20 Hz | 18 |
| 30 to 45 computer-driven cars within 450 m | **30 Hz** | **40 to 60** |
| Parked cars, doors, windows, pickups | dormant | under 1 |
| Crowd and streets (worked out from the clock) | once a minute | under 1 |
| **Total** | | **70 to 90** of 200 allowed |

A player at home who hosts sends this five times: 350 to 450 KB/s, about 3.5 Mbit/s up. **Halve it**: in `ABCVehicle::Publish` (316) use `Settings.MovesPerSecond` only when `IsHuman(GetOccupant(0))`, otherwise 15. Positions are interpolated with speeds, so 15 Hz looks the same with `InterpolationDelay` at 0.1. The total then falls to about 50 to 60.
Upload of a client: moves 4, driving 2, shooting 1 to 2 KB/s. Requests are reliable but rare; automatic fire sends 12 reliable calls a second, which is acceptable. Law requests are limited to eight a second. Limit `ServerSwitchCharacter`, `ServerRequestCast` and `ServerOrderPartner` in the same way.

## Six players in six places
- Streaming: each controller is a streaming source on the server, so ground, police and crowds load around all six. The host pays for six regions of collision. Keep server cells free of meshes that only matter to the eye.
- People: 66 promoted and 110 in all, 14 for each player: enough when apart, and shared when together. Cars: 30 each, 130 in all, so six separate players get about 21 each. Good.
- `Tidy`, dispatch and sight use the nearest of all players. Good.
- Broken windows are kept in the persistent level (400 at most) and find their pane again after streaming. Good.

## Rules for the missing parts
- **`UBCVehicleUserComponent`**: `ServerMove` unreliable; enter, exit and seat reliable, eight a second at most. Refuse when the vehicle is null or is not the sender's.
- **`ABCPlayerController`** (`UpdateSeatView` 385, exists): sends only on change, and unreliably. If the last one is lost the pose stays wrong: send it again once a second.
- **Trains**: moving ground must be a default subobject or net addressable, tick in `TG_PrePhysics`, and be placed from server time by a formula, never by replicated movement. Then a walking client and the server agree on the base. On clients use the same estimated server time everywhere; the engine compares positions relative to the base.
- **Traffic**: closed roads and breakdowns are state. A late joiner needs them.
- **`BCOnline`**: item 12. Host takeover needs `ExportSave` of law, loadouts and vehicles sent to a second machine every 30 s.

## Test plan
Set `BC.Net 50 1 10` on both ends (100 ms, 2% loss). Two clients first, then six. Repeat items 1 and 4 with 250 ms.
1. Fire 50 rounds, pull the cable, reconnect at 5 s and at 25 s: same character, the first shot must hurt.
2. Client A is arrested in Boise City while everyone else is in Dallas: stands in a cell on the ground, and leaves by the door.
3. A drives 2 km away: B's map follows smoothly. B teleports to A: the car and the driver are there at once.
4. Get in and out 20 times as a client, also while rolling: no jump over 20 cm on any screen.
5. Take cover 50 times while sprinting on a slope: 50 successes.
6. Three in one car, two shoot, one drives into parked cars: no sliding in the seats; the host sees the guns point where they shoot.
7. A sixth player joins during a gunfight with fires, broken windows, bodies, cut phone lines and a downed friend: compare screenshots of both machines.
8. Six players at the corners of the map for ten minutes: host frame time, memory and `stat net`; nobody falls through the ground.
9. One player starts a cutscene during another's chase: the chase goes on.
10. `net.Iris.UseIrisReplication` 0 and 1 for all of the above.

## Check when compiling
- `AActor::SetNetCullDistanceSquared` and `GetNetCullDistanceSquared` at run time under Iris (item 4). If the change is ignored, replicate each player's place twice a second on the player state for the map, and make player cars always relevant from spawn.
- `FNetworkPredictionData_Client_Character::GetSavedMoveIndex` and `SavedMoves`; the field `ClientAdjustment` in `FCharacterMoveResponseDataContainer` (item 6).
- `SetupIrisSupport` in each `Build.cs`; fast array callbacks (`PostReplicatedAdd` in `FBCHazardArray`) under Iris: throw dynamite and see that a client gets the blast.
- `APlayerController::GetNetConnection()` and closing that connection inside `PreLogin` (item 12). If that is not safe, do it on the next tick.
- `GetServerWorldTimeSeconds` on clients is behind by one trip of the network, not two. `ViewTime()` relies on that. If 5.8 compensates for it, subtract half the ping there.
- Epic's documentation site could not be reached from this machine, so statements about the engine are from knowledge, not from the 5.8 pages.
