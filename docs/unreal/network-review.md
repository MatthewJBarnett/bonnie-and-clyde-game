# Network review: six players
Independent review of the C++ on disk on 30 December 2026, 07:47 to 07:57 UTC: `BCCore`, `BCCharacter`, `BCCombat`, `BCVehicles`, `BCAI`, `BCLaw`. **By reading only: nothing was compiled or run.**
Line numbers are from that time and move as people edit; search for the function name. Paths are under `unreal/BonnieClyde/Source`.
Every module was still being written, so **no code was changed**: each fix below is for the module's owner to apply.
**The second round (08:47 to 09:00 UTC) is at the end.** It read this list against the code again: "(fixed)" means that the fix is on disk, not that it was tested.

**Verdict.** The design is right: server truth, late joiners get state and not multicasts, saved moves with a full correction, rewound shots, cars simulated by their driver with epochs and checks. There is one cosmetic multicast.
Four faults would have spoiled a session (1 to 4). All four are fixed on disk; what matters now is the top of the second round.

## Not on disk in the first round (reviewed in the second)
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

### 2. Jail, phone boxes and other server work far from every player finds no ground (ground fixed)
**Fixed**: `FindGround` uses the height data. Still open: `SpawnBoxes` (`BCLawWitnesses.cpp` 125) places all boxes in one go, so those far away never look for their wall.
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

### 3. People fall through the world after a long teleport (fixed)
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

### 4. A friend who drives away freezes on your map and screen (fixed; check under Iris)
Characters of players are always relevant, cars only within 450 m (`BCVehicles/Private/BCVehicle.cpp` 105). While attached, the engine sends the attachment and not the position. On a machine that does not have the car, the person stays where it was last known.
Fix at the end of `ABCVehicle::SetPhase` (`BCVehicleSeats.cpp` 221; every seat change passes here):
```cpp
// A car with a player in it is relevant wherever it is: the diagonal of the map is 6.3 km.
const bool bPlayer = Seats.ContainsByPredicate([](const FBCSeatState& S) { return IsHuman(S.Occupant); });
SetNetCullDistanceSquared(FMath::Square(bPlayer ? 700000.f : UBCVehicleSettings::Get().CullDistance));
```
`ClearSeat` empties the seat before it calls `SetPhase`, so the distance shrinks again. Cost: at most five extra cars, about 6 KB/s. Check with Iris on that a change at run time is obeyed (see "Check when compiling").

## Felt often

### 5. Getting out of a car throws you about for one round trip (fixed)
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

### 6. Taking cover sometimes fails under delay (fixed)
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

### 7. Stutter while climbing into a car or doing any warped action (fixed)
`BCCharacter.cpp` `PlayWarpedClip` 1036, used by `BCVehicleSeats.cpp` 335. The server starts the root motion half a round trip before the owner, so every move in between is "wrong" and corrected.
Fix: while a warped clip runs, the server lets the owner's own playback stand, because the end is authoritative anyway (`EnterSeat` attaches the person). Set `BCMovement->bIgnoreClientMovementErrorChecksAndCorrection = true` in `PlayWarpedClip`, remember `WarpUntil = GetServerTime() + 4.f`, and clear it in `ServerTick` when `!Seat.Vehicle` and the clip was stopped, replaced or `WarpUntil` has passed. The next ordinary move then corrects what is left.

### 8. The driver slides about inside the cabin after a correction (fixed)
The car hides a correction by moving `VisualRoot`, but people are attached to the hull. In `ABCVehicle::SitDown` (`BCVehicleSeats.cpp` 352) add `Chair.Attach = VisualRoot;`. It is a default subobject, so it can be replicated. Plain pawns: `AttachToComponent(VisualRoot, ...)` at 368.

### 9. Passengers of a client point their gun the wrong way on the host (fixed)
`BCCharacter.cpp` `GetViewDirection` 1567. In this vehicle design the player's controller keeps the character. Seated people send no moves, so the server's control rotation is old, yet the server uses it for every remote player: the host sees the wrong pose, and threats and the crowd's line of fire use the wrong direction. `ServerSeatView` already brings the right one. Replace the condition with `if (ActiveSeat.Vehicle)`; the local player has returned above.

### 10. People vanish in the distance when a friend walks among them (fixed)
`BCAI/Private/BCCrowdSubsystem.cpp` `RefreshHidden` 714. When someone near player A becomes a full character, player B stops drawing the crowd figure after 1.5 s. The character reaches B only within 160 m, but the crowd is drawn to 280 m, so a ring of the street empties for B.
Fix: keep the figure while this machine has no character and the place is beyond its reach.
```cpp
const APlayerController* Viewer = GetWorld()->GetFirstPlayerController();
const bool bReachesUs = IsServer() || !Viewer || !Viewer->PlayerCameraManager
	|| FVector::DistSquared(Viewer->PlayerCameraManager->GetCameraLocation(), Current[Exception.Person].Position) < FMath::Square(15500.0);
Hidden[Exception.Person] = People->FindByPerson(Exception.Person) != nullptr || (bReachesUs && GetTime() > Limit);
```
`Current[].Position` stays at the last planned place while hidden, which is near enough here.

### 11. One player's cutscene calls off the police for everybody (fixed)
**Fixed** in the law and used by the missions. `SetPublicMood` still takes one heat for the world.
`BCLaw` `SetSuppressed(FName, bool)` (`BCLawSubsystem.cpp` 1542) is global: sight, search, crimes and dispatch stop for all six. Give it a player, `SetSuppressed(FName Reason, bool, const APlayerState* Who = nullptr)`, keep `TMap<FName, TSet<FName>>` by outlaw id, and test `IsSuppressed(Outlaw)` in `TickSight`, `TickSearch`, `TargetFor` and `ReportCrime`. Null stays "everybody", for scenes the whole party is in.
The same assumption in smaller form: `IBCAIService::SetPublicMood` takes one heat for the world.

### 12. Reconnecting is refused or gives the wrong body (fixed)
**Fixed** by `BCOnline`: secret key per player, dead lines closed, places kept. What is left is in the second round, 1, 6, 14 and 15.
`BCCore/Private/BCGameFramework.cpp` `PreLogin` 282 and `BCCharacter/Private/BCPartyComponent.cpp`. The idea is good: the character waits 30 s with a computer's mind and `Reclaim` gives it back. Three gaps:
- After a dropped line the old connection lives until `ConnectionTimeout=20`. Until then the character is not held, so a player who is back in 5 s gets a second character, or "server full" in a full game. In `PreLogin`, before `Super`, look for a connected player whose `PlayerState->GetUniqueId()` equals `UniqueId` (both valid), close that connection and refuse with "Reconnecting, one moment". The client tries again after a second and finds its character held.
- `IsReturningPlayer` returns false and nobody overrides it, so in a game of six the kept place is refused to its own player. `BCOnline` must override it and ask the party whether the key is held.
- `MakeKey` falls back to the player's *name*. Anybody called the same takes the character, weapons included. Without a verified online id, use a random token that the server gave the client when it first joined.

## Felt sometimes
| # | Where | What happens | Fix |
|---|---|---|---|
| 13 (fixed) | `BCVehicleDamage.cpp` `WatchForCrash` 735 | After 400 ms of lost packets a braking car "crashes": the change in speed is divided over 0.1 s | In Follow mode use the time between the two moves: `Natural = 1500 * max(CrashTimer, (NetState.Time - CrashStamp) / 1000) + 160`. Keep `CrashStamp` and reset it with `bCrashValid` |
| 14 (fixed) | `BCVehicleDamage.cpp` `StruckByTrain` 704 | A car driven by a client takes damage but does not move | In Follow mode: set `NetState.Velocity` to the new speed, call the epoch part of `Correct()` without halving the speed, then crash. Do the same for explosions |
| 15 (fixed) | `BCVehicleNet.cpp` `TickFollow` 423 | The host follows remote cars 40 ms behind with moves every 33 ms: any jitter means guessing | 0.07 on a listen server, 0.04 on a dedicated one |
| 16 (fixed) | `BCDestructible.cpp` `Smash` 446 | The server cuts glass from an exact point, clients from one rounded to a millimetre: now and then a shard or its collision differs | Round first: `FMath::RoundToDouble(x * 10.0) / 10.0` for each coordinate of `Blow.Point` |
| 17 (fixed) | `BCDestructible.cpp` 451 and 471 | Dormancy is flushed after the change. The old replication system may then not see the change | `FlushNetDormancy()` first, then change, then mark dirty. `BCLawPhoneBox::SetCut` does it right. The same order matters in `BCVehicle` `PushCondition`: call `WakeNet()` before `Condition` is written |
| 18 (fixed) | `BCThrownItem.cpp` `MakeGhost` 73 | The thrower's stick jumps back about 1.5 m at 100 ms when the real one takes over | Do not swap: hide the real one from the thrower (`SetOwnerNoSee`) until it rests, and let the ghost fly until then |
| 19 (fixed) | `BCCharacter.cpp` `SetRevivedBy` 478, `TickDown` 419 | If the helper disconnects, the time they spent is not given back and the friend may die at once | In `TickDown`: if `Down.ReviveEnd > 0` and `!IsValid(Down.Reviver)`, add `Now - Down.ReviveStart` to `Down.End`, zero the revive fields, mark dirty |
| 20 (fixed) | `BCLawSubsystem.cpp` `TakeMoney` 1392 | Changes `Money` directly, so the host's own money display hears nothing | `return Player->AddMoney(-Cents)` and keep the event |
| 21 (fixed) | `BCCombatComponent.cpp`, `InputBits` | Not sent to the owner. On reclaiming a character the owner believes the gun is away while others see it drawn | On possession the server calls `SetHolstered(true)`, which tells the owner. Done differently: the server tells the new owner the true state, so a drawn gun stays drawn |
| 22 (fixed) | `BCNPCCharacter.cpp` `StartRagdoll` 494 | A body rolls to different places on each machine; the "loot" prompt is where the server has the capsule | Copy the pull towards the capsule from `ABCCharacter::TickRagdoll` |

## Faults that are not network faults but were found on the way
- `BCLaw/Private/BCLawProps.cpp` 211 to 215: roadblock barriers and nails wait for overlaps, but `BCVehicleHullComponent` and both shells have overlap events off. **Roadblocks never break and never burst a tyre.** (Fixed: the hull has overlap events, and the roadblock looks for cars itself.) Turn on overlap events for the hull and let it overlap those boxes, or let the roadblock look for cars five times a second.
- `BCLaw/Private/BCLawOfficer.cpp` `Shoot` 157 traces `ECC_Visibility`, which people ignore. **Police bullets pass through players.** (Fixed in BCLaw: this class is gone; officers are BCAI people who fight with `AttackTarget`.) Officers have a `UBCCombatComponent` like everyone else: use `AttackTarget`, which also gives them the same shots, wounds and sounds.
- **Officers shot by players do not die for the law.** (Fixed in BCLaw: `OnDeathEvent` and `OnDamageEvent` now look for officers first, and `IsUp` reads the condition.) `DealDamage` gives the wound to their `UBCCombatComponent` and never calls `ABCLawOfficer::TakeDamage`; `OnDeathEvent` (`BCLawSubsystem.cpp` 1719) skips officers. The body falls while the dispatcher still commands it. Listen to `OnConditionChanged` in the officer: on `Dead` call `OnOfficerHurt(..., true)` and `Die`; on damage `OnOfficerHurt(..., false)`. Drop the officer's own `Health` and give `Spec.Health` to `SetMaxHealth`.
- `BCLaw/Private/BCLawOfficer.cpp` 121 turns each spoken line into an `FName`. Names are never freed. Send the text in a state struct like `ABCNPCCharacter::Speech`, which late arrivals also see.
- Two ways to hold a hostage exist: `UBCCombatComponent::PressGrapple` and `ABCNPCCharacter::SetHeldBy`. Both attach the same person. One must call the other. (Combat part fixed: it no longer grabs a person who hangs on somebody, does not take the captor for a car, and the captor's bullets pass the hostage. BCAI part fixed as well: `TakeHostage` refuses when somebody else holds them.)

## Events that only the host hears
The bus is local. Server-only events are right for law, crowds and missions, but a HUD, voice or music listener will work for the host and be silent for five friends. These are raised on the server alone:
`BC.Event.Combat.*`, `BC.Event.Vehicle.*`, `BC.Event.Law.*` except Bark and Shot, revived, bled out, mask, `BCCharacterTags::CastChanged`, joined, left, looted, robbed.
Rule for `BCUI`, `BCAudio` and `BCLife`: show things from replicated state (`Condition`, `Seats`, `Condition.Flags`, `UBCLawPlayerComponent`, notices, player state). Tags said to be raised on "every machine" may be used directly.
Combat part fixed: `BC.Event.CombatFX.Action` now also comes for falling, dying, giving up and getting up, and `BC.Event.CombatFX.Hazard` for fires and gas, on every machine.

## Authority and cheating
Requests are checked well: seats, bribes, robbery, picking up, throwing, rate of fire, spread, muzzle position. What is left:
- **Ground and transit confirmations** are believed. Harmless, but they end protection early. (The ground one carries its place now.)
- **Shots from a car** (fixed, throws too) (`ServerAcceptShot`) skip the wall test and allow 13 m of error at speed. Trace from the server's seat to the claimed origin when it is more than 3 m away.
- **Character clock** (fixed): add `bMovementTimeDiscrepancyDetection=True` to `[/Script/Engine.GameNetworkManager]`. Leave the resolution off: among friends a hitch is commoner than a speed hack.
- **A driver's machine never tells of its crashes**; the server infers them from speed. A cheat can hide them. Accept that.

## Single-player assumptions
`GetFirstPlayerController` occurs in: `BCCrowdSubsystem` (2), `BCCombatFXSubsystem` (2), `BCCombatWorldComponent`, `BCCharacter::ReactToHit`, `BCAnimInstance`, `BCVehicleEffects`, `BCDevCommands`. The ones read ask "who looks at this screen", which is right on a client and on a listen host, where the local controller is always first.
On a dedicated server it returns a remote player: put `if (GetNetMode() == NM_DedicatedServer) return;` at the top of `UBCCombatWorldComponent::Draw` (fixed). No `GetPlayerController(0)`, `GetPlayerPawn` or `GetPlayerCharacter(0)` in game code. AI, promotion, spawning and streaming count every player.

## Iris
`net.Iris.UseIrisReplication=1` is set, so:
- `SetupIrisSupport(Target);` is in every module with replicated structs now (fixed). `BCCombat` and `BCAI` have fast arrays (fires, blasts, crowd exceptions).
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

A player at home who hosts sends this five times: 350 to 450 KB/s, about 3.5 Mbit/s up. **Halve it** (fixed): in `ABCVehicle::Publish` (316) use `Settings.MovesPerSecond` only when `IsHuman(GetOccupant(0))`, otherwise 15. Positions are interpolated with speeds, so 15 Hz looks the same with `InterpolationDelay` at 0.1. The total then falls to about 50 to 60.
Upload of a client: moves 4, driving 2, shooting 1 to 2 KB/s. Requests are reliable but rare; automatic fire sends 12 reliable calls a second, which is acceptable. Law requests are limited to eight a second. `ServerSwitchCharacter`, `ServerRequestCast` and `ServerOrderPartner` are limited in the same way now.

## Six players in six places
- Streaming: each controller is a streaming source on the server, so ground, police and crowds load around all six. The host pays for six regions of collision. Keep server cells free of meshes that only matter to the eye.
- People: 66 promoted and 110 in all, 14 for each player: enough when apart, and shared when together. Cars: 30 each, 130 in all, so six separate players get about 21 each. Good.
- `Tidy`, dispatch and sight use the nearest of all players. Good.
- Broken windows are kept in the persistent level (400 at most) and find their pane again after streaming. Good.

## Rules for the missing parts (kept by the code that has landed since)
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
- Epic's documentation could not be reached in the first round. It can now, with `curl` and `?application_version=5.8`. Confirmed there: dormancy works under Iris as before, and an actor must be woken **before** a property changes; Iris falls back to polling without push model; components made at run time replicate; `AGameSession::ApproveLogin` is called from `PreLogin` and again from `Login`.

# Second round
30 December 2026, 08:47 to 09:00 UTC. `BCOnline`, `BCEconomy`, `BCInteraction` and `BCMinigames` nearly whole; `BCMissions` (server, component, encounters, scenes); `BCUI`'s crew component; the user component, subsystem, trains and effects of `BCVehicles`; traffic and gang of `BCAI`; of `BCLife` talking, hiding and the player component; of `BCEnvironment` the component.
**By reading only.** Not read, or only searched: `BCSessionService` (Epic sessions), `BCLanBeacon`, `BCSoak`; `BCLife` residents, memory, press, scenes and saving; `BCHeistPlan`, the first part of `BCCounters`; `BCMissionWorld`, `BCMissionCinema`, `BCMissionsView`, `BCMissionRunActors`, half of the mission tasks; `BCEnvironmentRig`, `BCClimate`; the fishing, photograph, saxophone and poem games; the lane graph; drawing code.
Line numbers move; search for the function. Fixes are for the integrator unless marked fixed. Code below is written, not compiled. **Integrator, 09:30 UTC: everything marked fixed is written and checked by reading and with stand-in headers, not compiled.** Open: 21 (BCEnvironment).

**Verdict.** Transactions, late joining and request checks are good: two people never get the same drawer, sack or last item, and forged ids, amounts and distances are refused. The weak side is **what happens to things when a line or the host is lost**: money can double or vanish, guns can be lost, and a chase stops dead when its driver drops.

## Breaks the game for somebody

### 1. A guest whose own line fails for 15 seconds becomes host of a second game (fixed; also: an internet session cannot be asked yet, only a direct line or the local network. The mirrored case (the host's own line fails) is open)
`BCOnlineSubsystem.cpp` `TickRecovery` 1279. The first heir cannot tell "the host is gone" from "my router restarted": 8 s of silence, 5 s of trying, 1.5 s of waiting, then `TakeOver`. With two players that is every longer drop of the guest. When the line is back after 45 s the guest sits alone in a copy with the **same code and a higher generation number**. Nobody brings the two together, new friends who type the code land in the copy (`FindGame` prefers the higher number), and in the real game the character disappears after a minute.
Fix, two parts. First, be slower when there was no goodbye:
```cpp
// bHostLost: no farewell came. It may be our own line; give it time.
const double Patience = bHostLost ? 12.0 : 1.5;
if (!bHostStays && ... && Waited >= Patience + Rank * Settings.HeirPatience && Clock - LastSign > 45.0)
```
Second, go back when the old host turns out to be alive. In `TakeOver` keep `OldTicket = Ticket; bBlindTakeover = bHostLost;`. In `Tick`, before `TickAnnouncement()`:
```cpp
if (bBlindTakeover && State == EBCOnlineState::Hosting && GetMode())
{
	if (GetMode()->CountGuests() > 0)
	{
		bBlindTakeover = false;	// others followed: this is the game now
	}
	else if (Clock >= NextLookBack)
	{
		NextLookBack = Clock + 3.0;
		TArray<FString> Old = { GetIp(CurrentAddress) };
		Beacon->Ask(OldTicket.Code, Old, OldTicket.Secret);
	}
	const FBCTicket& Was = OldTicket;
	const FBCFoundGame* Host = FindGame([&Was](const FBCFoundGame& Game) { return Game.GameId == Was.GameId && Game.Generation == Was.Generation && Game.bProven && Game.bReady; });
	if (Host && bBlindTakeover)
	{
		bBlindTakeover = false;
		Ticket = OldTicket;
		const FBCFoundGame Game = *Host;
		SetState(EBCOnlineState::Connecting, TEXT("Your line is back. Returning to the game"));
		ConnectTo(Game, Was.Key);
		return true;
	}
}
```
`FindGame` returns the highest generation, so the filter must name the old one exactly, as above. For internet games search the session in the same place. The mirrored case, a **host** whose line fails while the guests go on, needs the same look for `Generation + 1`, but as a question to the player and not by itself.

### 2. The driver drops, and the passengers are stuck in the chase for a minute (fixed; the prompt "Take the wheel" is open)
`BCVehicleSeats.cpp` 299 and `TrySwitchSeat` 597. The computer keeps the body of the lost player in the driver's seat but cannot drive (`ABCPartnerController::HandleCar` only gets in and out). The car rolls to a stop, and nobody may take the wheel, because "partners and gang keep their seat". With two passengers and police behind, that is the end.
Fix, at the top of `TrySwitchSeat`, after `From` is known:
```cpp
APawn* Asleep = Seat == 0 ? GetOccupant(0) : nullptr;
const IBCCharacterInterface* Mate = Cast<IBCCharacterInterface>(Asleep);
if (From > 0 && Mate && Mate->IsPlayerSide() && !IsHuman(Asleep) && Seats[From].Phase == EBCSeatPhase::Seated && CanUse(Pawn))
{
	// Nobody is at home behind the wheel: change places.
	ClearSeat(0, false);
	ClearSeat(From, false);
	SitDown(From, Asleep);
	SitDown(0, Pawn);
	return true;
}
```
In `TryEnter`, replace the `return false;` for a victim on the players' side:
```cpp
const int32 Free = FindFreeSeat(false);
if (Free == INDEX_NONE)
{
	return false;
}
ClearSeat(Seat, false);
SitDown(Free, Victim);
```
and put the rest (`TryExit`, carjack report) into the `else`. Show "Take the wheel" to passengers while the driver is away: `FBCCrewMember::bAway` says so.

### 3. Host takeover pays again for the last ten seconds (fixed)
`BCWorldSave.cpp` `FreshenFromClientWorld` 844 writes each player's **newest** money into a world copy that is up to ten seconds old. Whatever was sold, shared out, bought or rewarded in between exists twice or not at all: the sack is there again and its money is in the pocket; the mission is open again and its reward is paid; the bought gun is gone and so is the price.
Fix: delete that line. Place, clothes and cars may be fresh, because nothing is counted there. To make the loss small, take a new copy soon after money has moved: in `ABCOnlineGameMode::StartPlay` listen to `BC.Event.Player.MoneyChanged` and `BC.Event.Mission.Passed` and set `NextSnapshot = FMath::Min(NextSnapshot, Now() + 1.0)`.

### 4. A robbery in progress gives the whole vault again after a change of host or a loaded save (fixed)
`BCEconomyStateComponent.cpp` `WriteSave` 214. The sacks, the emptied drawers and the open door are saved, the robbery is not. `ClosedUntil` is only set in `Finish`. The new host sees a bank that was never robbed, with a locked safe and all loads in it. So quitting in the vault and loading doubles the take.
Fix, until a running robbery is saved: write the note as if the job had ended. In `WriteSave`, before the loop over `Notes`:
```cpp
TArray<FBCPlaceNote> Written = Notes;
const ABCGameState* Game = GetWorld()->GetGameState<ABCGameState>();
const UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(this);
for (const FBCRobberyView& View : Robberies)
{
	const FBCPlace* Place = Things ? Things->FindPlace(View.Place) : nullptr;
	const FBCTakeProfile* Profile = Place ? BCEconomyTables::FindProfile(this, *Place) : nullptr;
	if (View.Taken <= 0 || !Profile || !Game)
	{
		continue;
	}
	FBCPlaceNote* Note = Written.FindByPredicate([&View](const FBCPlaceNote& N) { return N.Place == View.Place; });
	if (!Note)
	{
		Note = &Written.AddDefaulted_GetRef();
		Note->Place = View.Place;
	}
	Note->LastRobbed = static_cast<float>(Game->GetTotalHours());
	Note->ClosedUntil = Note->LastRobbed + Profile->CooldownDays * 24.f;
	Note->Level = static_cast<uint8>(FMath::Min(3, Note->Level + 1));
}
```
and loop over `Written`. A mission's bank still opens, because `PrepareRobbery` forces it.

### 5. A lost line, a goodbye or a change of host in a "no guns" stage takes the guns for good (fixed; the guns wait on the missions component, also in the save)
`BCMissionRunServer.cpp` `SetDisarmed` 1494 and `RemoveMember`. The guns wait in `TakenWeapons`. They are given back only to people who are members at that moment. Whoever left, or was away when the stage ended, never gets them; and the saved record meanwhile says "no weapons", so a new host does not have them either.
Fix: a function `ReturnWeapons(FName CastId, APawn* Person)` with the body of the `else if` branch, called (a) as now, (b) in `RemoveMember` with `Cast<APawn>(FindBodyOf(CastId))`, which looks through all `IBCCharacterInterface` pawns on the players' side and not only members, (c) in `Finish` for every entry that is left. For the change of host: add `TArray<FBCMissionTaken> Taken` (cast id, loadout, equipped) to the checkpoint, write it into the `run` object of `ExportSave` with `FJsonObjectConverter`, and fill `TakenWeapons` and `bDisarmed` from it in `Begin` when `Saved` is set.

### 6. After a dropped line you are out of the side mission (fixed)
`RemoveMember` 1276 remembers who left by `CastId`. But `ABCOnlineGameMode::Detach` (702), the usual way a line is lost, has already set the cast id to none when `Player.Left` is raised. `WantsBack` then never matches. The story takes everybody new anyway; a side mission only takes you back within 80 m of a friend.
Fix in `ABCMissionRun`: `TMap<TWeakObjectPtr<APlayerState>, FName> CastOf;`. In `ServerTick`, for each member with a cast id, `CastOf.Add(Player, CastId)`. In `RemoveMember` and where dead members are pruned: `const FName Who = CastOf.FindRef(Player); if (!Who.IsNone()) { LostMembers.Add(Who); }`.

### 7. A table ate your money, and a chair kept you (fixed)
`BCMinigames`. Four faults, all fixed on disk:
- The stake was lost with every dropped line, because the record is written before the seat is settled. `UBCMinigameServiceComponent` is now `IBCSaveable`: the record holds what the player could take away (`GetKeep`) and a ticket that is paid once, also after a change of host.
- The body stayed locked and tied to the chair, and a player who came back could not move. The session now remembers the body (`GetHeldPawn`).
- Getting up during the last picture paid the stack a second time. A leave request that crossed with the end of the game was enough.
- The gun of the shooting gallery stayed with whoever dropped. Input, HUD and field of view stayed taken when a connection ended in the middle of a game.
Smaller: chips of somebody who left mid-hand no longer vanish when another sits down there; a poker game that runs out of time gives the open pot back; a mission that teleports a card player no longer pulls them back to the saloon.

## Felt often

### 8. Nothing moves for a whole round trip when you use something (fixed; lights and talking still wait for the server)
Holds show their bar at once and doors are predicted, which is right. But the hand reaches for the till, the door handle of the car or the sack only when the server's clip arrives.

| Action | First thing you see or hear at 100 ms | Now |
|---|---|---|
| Move, cover, shoot, drive, open a door | 0 | good |
| Hold on a safe, drawer, friend | bar 0, body 100 ms or more | clip late |
| Take a sack, get in, get out, change seat | 100 to 130 ms | nothing at all before |
| Horn, lights | 100 ms | late |
| Ping, waypoint, sentence | 100 ms | late |
| Buy, sell, talk | 100 ms | late, and see 9 |

Fix once in `ABCCharacter::PlayClip` (1122), and let the user start it too:
```cpp
if (!HasAuthority())
{
	if (IsLocallyControlled() && !Clip.IsNone())
	{
		PredictedClip = Clip;
		PredictedAt = GetWorld()->GetTimeSeconds();
		PlayLocal(Clip, bUpperBody, bLoop, Rate, 0.f);
		PlayingClip = Clip;
	}
	return;
}
```
At the top of `PlayClipLocal`, so that it does not start over when the server's own arrives:
```cpp
if (!bFresh && !ClipRep.Clip.IsNone() && !ClipRep.bWarp && ClipRep.Clip == PredictedClip && GetWorld()->GetTimeSeconds() - PredictedAt < 0.6)
{
	PredictedClip = NAME_None;
	return;
}
```
Then in `UBCInteractorComponent::Begin`, before `ServerUse`, call `StartClip(Option.Clip, Option.Hold > 0.f)` when the owner has no authority. In `ClientDone` with `bWorked` false, and in `OnRelease`, stop it: `StopClip` needs the same local branch (`Montage_Stop(0.2f)`). For cars play the reach of the arm (`pickup`) in `UBCVehicleSubsystem::RequestEnter`; the warped clip replaces it.
Horn: sound it from `bHornHeld` for the local driver. Ping and waypoint: in `RequestPing` and `RequestWaypoint` also write the local value when `!GetOwner()->HasAuthority()`; the server's replaces it.

### 9. Two quick clicks buy two (fixed)
`BCWalletComponent.cpp` `RequestDeal` 154. The page changes one round trip after the click, so people click again, and each click is a valid deal with a number of its own.
Fix: `FName WaitingRow; double WaitingSince = -10.0;`. In `RequestDeal`: `if (WaitingRow == Row && GetWorld()->GetTimeSeconds() - WaitingSince < 1.5) { return; }`, then set both. In `ClientReceipt_Implementation`: `if (WaitingRow == Row) { WaitingRow = NAME_None; }`. The page can grey the row out meanwhile.

### 10. One impatient player starts the chapter for six (fixed)
`BCMissionsComponent.cpp` `AnswerChapter` 1132: the first "Now" sets the start to this moment if nobody has said "Later" yet. Everybody is teleported out of whatever they are doing. `StartMission` then takes in the whole crew, wherever they are.
Fix: collect them. `TArray<TObjectPtr<APlayerState>> Ready;` in `FBCNextChapter`; start at once only when every present player is in it. Otherwise the 45 s run on, as now.

### 11. One wanted player stops the story for everybody (fixed)
`UpdateChapter` 1058: `bCalm` asks that **all** players are able, without heat and in no mission. With six people in six places somebody always is in trouble; the next chapter never comes, and while one is waiting (`Next.Id`) no encounter starts for anybody.
Fix: count. Start when at least half of the players are calm and the others are not in a story mission; those in trouble get the invitation that exists already (`JoinRun`) instead of being pulled in. In `StartMission` add to the crew only who is calm: heat below 1, able, custody free. Drop `Next.Id.IsNone()` from the test in `ServerSecond`, and skip only groups who are within 60 m of the giver.

### 12. A mission of two moves the sun for six (fixed; missions no longer touch the clock at all)
`BCMissionRunServer.cpp` 50. The first mission owns clock and weather, also when only two of six play it: noon becomes midnight in front of the others, shops close, and `freezeTime` stops the day for all.
Fix: `bOwnsWorld = !Def->bEncounter && Members.Num() == CountPresentPlayers() && Owning->ClaimWorld(this);`. For the rest the mission plays at the hour it is, like the second mission today. Where a scene needs the night, give its viewers a local hour through the camera's grade, not through the game state.

### 13. Newcomers know nothing of the robbery they join, and carry its money for nothing (fixed)
What A sees on joining B in the middle of a robbery: the sacks with their markers, the hostage in B's arm, open drawers, safe, police, cars and heat are all state and all there. **A can help at once.** Three things are missing:
- The objective, countdown and "They know!" show only to people in `Crew`, and A is taken in only when inside the building (`BCRobberySubsystem.cpp` `Join`). In `BCWalletComponent.cpp` 489 also accept a robbery whose door is within 150 m of the player.
- Whoever takes a sack in the street is not in the crew and gets no share. Listen to `BC.Event.Interaction.BagTaken` (server) beside `OnThreat` and call `Join(*Find(Event.Name), By)` when that robbery runs.
- During a car chase A appears 22 to 40 m behind a car that is gone two seconds later. In `ABCOnlineGameMode::PostLogin` set `RideUntil = Now() + 8.0` for places without `bRestore`; in `Watch`, once the character has its cast id, look for a friend in a car faster than 5 m/s with a free seat and call `SeatLawPawn(Person, Seat)`, as `BringVehicles` does. Without a free seat it stays as it is.

## Felt sometimes
| # | Where | What happens | Fix |
|---|---|---|---|
| 14 (fixed) | `BCOnlineGameMode.cpp` 391 and `BCWorldSave.cpp` `ApplyBody` | Somebody returns after 90 s and a friend plays their character now: the state says "Raymond", the body becomes a second Clyde | After `RequestCast(State, Before);` add `Place.Save.CastId = State->CastId;` |
| 15 (fixed) | `BCOnlineGameMode.cpp` `PreLogin` 200 ff. | The line is back after 45 s, but loading the map takes 30: the grace of 60 s ends on the way, the body is gone and the sacks lie there | For a known place in `PreLogin`: `AwayUntil = FMath::Max(AwayUntil, Now() + 60.0)`, and an `ExtendHold(Key, Seconds)` in `IBCPartyInterface`, because `Held.Until` runs separately |
| 16 (fixed) | `Config/DefaultGame.ini` `MaxPlayers=6` | In a full game the engine's own count includes the dead line of the player who returns: "Server full" until the host has noticed (8 s) | `MaxPlayers=7` for `AGameSession`; `ABCGameMode` and `InitNewPlayer` keep the limit of six |
| 17 (fixed) | `BCOnlineGameMode.cpp` `Logout` 778 | Money is written fresh, pockets are up to a second old: give a thing away, close the game, and both have it | Before `Place.Save.Money = ...`: `BCSave::CapturePlayer(State, nullptr, Place.Save);` |
| 18 (fixed) | `BCMissionRunServer.cpp` `Restore` 1020 | Sell or garage your own car during a mission, fail, try again: the car is back and the money stays. The same with a gun put into the stash | `if (!Old) { continue; }` before the record is used; for guns take `stash` and `putgun` out of hideouts while `IsMissionActor` or a running mission holds the player |
| 19 (fixed) | `BCMissionsComponent.cpp` 1312 | Two missions run, the host goes: only the first is in the save (`break`) | Write an array `runs` and resume each; read the old `run` too |
| 20 (fixed) | `TeleportMembers` 1387 | A story stage takes people out of a cell (then the law calls it a jailbreak) | Skip members whose `GetCustody` is not `Free`; they are invited again when they are out |
| 21 | `BCEnvironmentComponent.cpp` 495 | `WriteRecord` and `ReadRecord` exist and nobody calls them: a new host has another seed, so the storm is gone in one frame, with wet roads and snow | Implement `IBCSaveable` ("environment", version 1): `WriteSave` returns the record through `FJsonObjectConverter::UStructToJsonObjectString`, `ReadSave` reads it. Round `ForcedSecondsLeft` to 30 s, or the text changes every time |
| 22 (fixed) | `BCTrain.cpp` | Trains start again at the first station when the host changes: whoever rode one stands on the track, or falls | `IBCSaveable` for `UBCVehicleSubsystem`: per train place, speed goal, heading, next station, duty. Riders: save car number and offset, place them after the train |
| 23 (fixed) | `BCGangSubsystem.cpp` 251 | After a minute's absence your companion follows a friend and no longer obeys you | Keep `FName LeaderCast` in `FMember`, set in `Join`; each second, when a player with that cast is present and is not the leader, give the companion back |
| 24 (fixed) | `BCPartyComponent.cpp` 362, 398, `BCMissionRunServer.cpp` `LockViewers` | One number for "cannot be hurt", set by three owners: a scene that ends makes the body of an absent friend vulnerable; a return in the middle of a scene makes you vulnerable in it | `SetDamageTakenScale(FName Source, float)` with a small map, the smallest counts |
| 25 (fixed) | `BCWalletComponent` | A room paid for is forgotten after a reconnect | Write `RoomPlace` and `RoomUntil` in `WritePlayer` |
| 26 (fixed) | `BCOnlineGameMode.cpp` 931 | Every ten seconds, in one frame: everything to text, compared and compressed once per guest. Guessed at 10 to 30 ms on the host, a hitch for all six | One guest per tick of `Watch`; run `Pack` for `SendSave` and `WriteFile` in `Async(EAsyncExecution::ThreadPool, ...)` on a copy. Measure first |
| 27 (fixed) | `BCCounters.cpp` `sell_car`, `paint`, `store` | `FindCar` takes the nearest empty car within 26 m of the door: also your friend's | Name the last driver in the vehicle (`LastDriver` cast id) and refuse with "That is Raymond's" when that player is here |
| 28 (fixed) | Alarm bell | `BC.Event.Robbery.Alarm` is raised on the server only, and no sound listens to it yet. When one does, only the host will hear it | Play the bell from `GetRobberies()`: `Alarm` is `Bell` and `bAlarmKnown` |

## The six scenarios
1. **Joining in the middle of a bank robbery**: works. See 13 for what is missing.
2. **Connection lost.**

| Doing what | Back after 10 s | After 45 s | After 90 s |
|---|---|---|---|
| Carrying a sack | Same body, sack on the back | The same, if loading is quick (15) | Sack lies where the body was; pockets, guns, money kept |
| Driving two friends | Car has stopped, wheel free again for you | The same. Passengers were stuck (2) | On foot beside where the body was |
| Poker with money on the table | Hand folded; the stack is paid back (fixed, 7) | The same | The same |
| Mission vote | Vote gone, may vote again; out of a side mission (6) | The same | The same |
| Jail | Time stood still, same cell | The same | The same, new body in the cell |

As the first in line, all three columns after 15 s are finding 1 instead.

3. **The host's computer dies.** Kept, as of the last copy, at most ten seconds old: pockets, guns, stash, shares, clock, crew's cars, sacks, heat, residents' memory, finished missions, the first running mission at its checkpoint, gang. **Lost**: running robberies and their countdown, plan and bribe, second mission, encounters, weather, trains, crowds, traffic, police on the road, games at tables (stakes are paid back). **Doubled**: 3 and 4. Everybody loads the map once.
4. **Six places, two missions, one scene.** The scene locks only its viewers, and the law forgets only them. Sleeping, shops, minigames and robberies block nobody. What blocks: 10, 11, 12. `SetEncountersBlocked("robbery")` stops encounters for all six while two rob a till: make it a place and test the distance.
5. **Doubling and cheating.** Sacks (`bSpent`), pickups (`bTaken`), drawers, safe loads, prompts, deals, garage, rewards and gifts are taken in one call on the server and checked anew there. Forged rows, prices, counts, seats and targets are refused, numbers rise, rates are limited. Found: 3, 4, 7 (fixed), 9, 17, 18. `ServerDrop` and `ServerStandUp` have no limit; harmless. A guest can read the whole world copy, as documented.
6. **100 ms and 2% loss.** Late: table in 8. Sticks: nothing for good; an interaction whose answer is lost frees the key after 4 s, a predicted door returns after 1 s. Snaps: a car whose driver was silent for more than a second returns to where the server rolled it. Reliable requests are not lost, only later.

## Good, keep it
- `BuildOptions` runs on both sides, and the server asks again every 0.1 s of a hold.
- Shares belong to characters and wait for whoever is away; `Pay` finds nobody when the cast id is empty, and owes.
- Traffic sends only what the client's own guess gets wrong; parked cars and crowds cost nothing.
- Trains are a formula of the clock with a smoothed client clock, so floors do not jump.
- A hidden player who drops stays hidden; a jailed one does not lose time.

## Tests to add
1. Two players. Pull the guest's cable for 20 s, 45 s, 90 s: one game in the end, never two with one code.
2. Pull the cable of a driver with two passengers at 80 km/h: a passenger drives on within five seconds.
3. Kill the host's process one second after a sack was shared out, after a sale, after a mission: count all money, sacks and cars before and after.
4. Save and load inside the vault with two loads taken: the rest cannot be taken again.
5. Drop out in a stage without guns, return after it has ended: the guns are there.
6. Poker: drop while all in, between hands and during the last picture; hold "leave" while the game ends. The money of the table and all pockets must add up.
7. Six players, `BC.Net 50 2 10`: click every shop row twice as fast as you can.
8. Two in a story mission, two in a side mission, one robbing, one asleep: nobody's sun jumps, and kill the host then.

## Check when compiling
- `UBCMinigameServiceComponent` implements four interfaces now; `ForEachSaveable` in `BCWorldSave.cpp` finds it on the game state.
- Finding 2: `EnterSeat` directly after `ClearSeat` for somebody who already has a seat in the same car. It returns early only when the seat is identical.
- Finding 8: `PlayLocal` on the owner while a server clip still runs.

# Third round: everything new since the reviews, read for six players
Read, not run. Modules: BCMissions, BCEconomy, BCInteraction, BCUI, BCOnline, BCMinigames, and custody in BCLaw.

| # | Found | Now |
|---|---|---|
| 1 | A mission robbery started again after a change of host: drawers full and the old sacks still there, money twice | the job number of a mission's robbery is saved |
| 2 | A running robbery was lost with the host | saved and resumed; the crew has a minute to be there |
| 3 | Sacks that dropped at the arrest were taken by whoever stood there | the search moves them to the station in the same call |
| 4 | Guns taken at an arrest inside a mission would exist twice after a retry | not taken there |
| 5 | Somebody who dropped out while hidden by the back door would never be hunted again | taken back when they return |
| 6 | Hits on friends improved the accuracy on the result page, and shooting a friend outside of the mission counted as a kill | neither counts |
| 7 | Late: a robbery's first drawer had no name for a guest who joined | `Till` is in the replicated view |

**Joining late** needs nothing new: radio (`OnAir`), jail, doors, robbery, question and markers are properties. **Drops**: the clock of a sentence and of the booking stands still; a vote nobody else gave runs out; a car set across the road is an ordinary car.

**Bandwidth, estimates**: radio 6 entries of about 20 bytes, each once a minute or so. Jail, to the prisoner only: a line of text at each step, then under 40 bytes a second while the lock is worked. Friendly fire one bit. Robbery view as before. Nothing sends every frame.

**Left open**: with six in one town and three robberies at once the view array is compared five times a second on the host, unmeasured. A cell's camera shows what is loaded around the prisoner, which is the same station.

# Fourth round, 30 December 2026, 12:20 UTC: information, legend, ripples, minds, film, hearing, booking, signs
Read, not run. Sizes: minds measured with the real C++ (`tools/minds-check`), the others built with the formats of the code and the ids of the content, for a late game of six (813 days).

**World copy, bytes, plain / packed.** Minds 17,700 / 8,900. Life 75,000 / 16,300. Film, 24 full rolls 53,700 / 6,800. Record 15,200 / 3,600. Legend and word 17,400 / 3,600. Ripples 9,800 / 3,600. Law 5,100 / 1,500. Buildings 12,600 / 2,400. Vehicles 6,800 / 1,800. Six players 7,300 / 2,500. Missions, economy, signs 20,300 / 3,300.

| | Before | Now |
|---|---|---|
| Whole copy, packed | 60 KB, 7.5 s for a newcomer | 54 KB, 6.8 s |
| Average for one guest | 2.9 KB/s, budget 2.0 | first two heirs 1.4, the others 0.65 |
| Average for the host, five guests | 15 KB/s | 5 KB/s |
| Reading the world, every 10 s | all modules in one frame | about 1 ms at a time, a second or two in all; players and things in one go |
| Autosave, once a minute | packed and written in the frame | on another thread |

**Fixed**
| # | Found | Now |
|---|---|---|
| 1 | `ripples` had the seconds played in its text: the whole section went to every guest every 10 s | steps of five minutes |
| 2 | `life` changes with every bit of gossip, every 10 s, 16 KB each time | every third copy |
| 3 | Everything the law forgets was saved with 17 digits: new text each time | three digits in the courts and in Hamer's files; `federal` and `memory` in `UBCLawSubsystem::ExportSave` are a request, the file was being edited |
| 4 | Film: places of pictures with 17 digits, and sent as three doubles | whole centimetres |
| 5 | A stranger's photographs, developed at the newspaper, went to every guest with the faces on them at the next change of the list | they stay on the server |
| 6 | The page of a police file kept, beside what is written on it, who it really was and what is false | emptied before it leaves `FBCWord` |

**Secrets, checked.** Clients never get the notes of offices, the record of deeds, minds, sums of the ripples, what a clerk made of the pictures, or Hamer's files. `HunterExpects` is sent only for three days after somebody has read his notebook. Papers, letters, conversations and "How they knew" go to their owner only. **The world copy still holds all of it**, readable for a guest who takes the trouble: whoever must be able to take over must have it.

**The hour and six in the morning.** Six systems have a step at the hour, on timers of their own, so rarely in one frame. Largest: the text of the minds, once an hour, now alone in its frame; the ripples, 69 places. Papers: 114 people times 24 stories, about 2,700 small tests, and 2 KB of new stories to each guest. No spike to expect above 2 to 3 ms (estimate). Catching up after sleep: minds 0.15 ms a frame.

**Joining.** Replicated state on the game state, on top of the world copy: stories 10 KB, film up to 6 (was 9), file last read 2, legend 2, ripples 2, signs 1: about 23 KB, once.

**Hearing.** One number per player and bang. A shot looks at people within 13 to 32 m, one trace each: with six machine guns in a full street about 1,400 traces a second, 0.1 to 0.2 ms a frame. **Camera.** 192 by 128 points, once per picture; it waits for the graphics card with the finder black. **Signs.** Each machine works for itself; 12 looks in a tenth of a second.

**To check when it runs**
- `UPROPERTY(NotReplicated)` inside structs in arrays with Iris: only `FBCFilmOrder` and `FBCFilmSnapper` still depend on it. On a guest, `Clerk` must be `NotSeen` for every order.
- The host leaves while a copy without the talk is on its way: the last copy must have all sections.
- `LogBC` on the host when a guest joins late: the state of the game state is one large object, sent in parts.

# Fifth round, 30 December 2026, 22:00 UTC: what changed since noon
Read, not run: passing traffic, the measured fit of vehicles, wagons, legend's look, minds, film, hearing, custody, the saved name of the map. **No new replication mistake found, nothing had to be changed.** No replicated property, no remote call and no authority check was added since the fourth round.

| | Checked |
|---|---|
| Cars that go round something | decided on the host only. Guests get it through `Lateral`, which holds 5.08 m; the code goes out 4.80 m at most. A new message for every 24 cm sideways: up to 5 a second for a passing car, about 90 bytes a second to each guest near it (estimate) |
| Fit, wheels, high seats | tables in the code, the same everywhere. Flat tyres and wheels made anew follow the replicated condition |
| Wagons | no lights, horn or flat tyres: refused on the host |
| Name of the map in a save | is written with every copy, so whoever takes over opens the right map |
| Hands over the ears, talking to minds, film, jail | requests are checked and limited on the host as before |

**New with the frame keeper**: on the host, `bc.AI.Share` also means fewer cars and passers-by for the guests; on a guest only how far people are drawn. **Not proved**: six real players; the soak test plays alone.

# Sixth round, 31 December 2026: branch `next` against `main`, as a guest with 80 ms and 1 % loss
Read, not compiled, not run. One new replicated property (`ABCGameState::DateMarks`, 12 bytes for each stop of the calendar), one new bit (`FBCMissionSpeech.bVoiced`), no new remote call.

| | Found | Mended |
|---|---|---|
| 1 | The steady first shot was judged by the host's own clock. With jitter it arrived "too early" or "still walking", and the bullet left a cone up to three and a half times as wide as the one on the guest's screen | 0.15 s and a slow step of tolerance on the host (`ComputeSpread`) |
| 2 | Townspeople started at a player's horn only on the host's screen | `BC.Event.VehicleFX.Horn`, raised on every machine from the replicated flag |
| 3 | The page "Join a friend" said that it keeps looking, but looked for six seconds. While macOS asked for permission that time ran out | asks as long as it is open |
| 4 | A line that was silent for ten seconds was given up after eight: the map was loaded again | 14 s; the wait after it is shorter by the same amount |
| 5 | A slow map could run into the time limit for connecting although the host had let the guest in | the limit does not count while the line is alive |
| 6 | "The host is busy. Try again in a moment." had to be answered by hand | tried again by itself |
| 7 | A newcomer appeared beside a friend in a cell, in the picture of a scene, or during a chase on a roof | outside, at the edge of a street, out of sight |
| 8 | Different versions from the list ran into the engine's refusal | said before connecting, which copy is older; `Protocol` is 2 |
| 9 | A guest saw the empty world before having a body | black with a line of text |

**Right as it is:** recoil, hit sound and jolt when hurt (private messages to the one concerned), brakes, handbrake and steering (worked out on the driver's own machine), light of the instruments, shown date, waiting calendar, openings (only whoever stands near watches; a newcomer is offered the mission), recorded voices (start 0.15 s ahead, late joiners come in at the right place).

**Added the same day.** The opening of Grapevine waits up to 30 s for friends who still choose a character ("Waiting for your friend to choose a character" on the host's screen). A guest says once that the page is closed (`ServerHasChosen`), or after eight seconds that there was none; `FBCCrewMember.bChoosing` tells everybody. **Joining while the host is in jail**, read through: the newcomer stands at the edge of the street, 15 to 40 m from the cell, is free and not wanted, sees "In jail" beside the friend's name, and can keep watch at the window or bring money. Nobody is put into the cell, and the sentence goes on. `net_soak.py --only jail` tries it, and pays the fine afterwards.

**Open:** a friend whose computer is still loading when the opening begins is not waited for; they get the offer to join it.
