# BCInteraction: prompts, use points, carrying
Written, not compiled. Checked only for syntax against hand-made stand-in headers.

## Design
- **Fixtures are not actors.** Tills, beds, safes, wardrobes and doors come from `Content/Data/buildings.json`, the same file on every machine. A fixture is a number (building, index). Only what differs from the file is replicated: eight bits per mark in one fast array on the game state (`UBCInteractionStateComponent`). A late joiner gets the whole list.
- **One rule for prompt and check.** `UBCInteractionSubsystem::BuildOptions` runs on the client to show prompts and again on the server before anything happens. Answers must therefore come from replicated state. If the server knows more, it sends its refusal text back.
- **Doors** are `ABCBuildingDoor` actors of BCWorldGen, reached through `IBCDoorInterface`. This module offers open, close and kick, predicts the movement, and keeps orders for doors that are not loaded yet.

| Class | Job |
|---|---|
| `UBCInteractionSubsystem` | the service (`UBCInteractionServiceBase`): places, marks, doors, options, bags |
| `UBCInteractorComponent` | on each player controller, added by the server: finds the target, runs holds, RPCs, prompts for the interface |
| `ABCBag` | a sack: on the back, in the arms, in a car, on the ground. Contents replicated; paid out once with `TakeBag` |
| `ABCPickup`, `ABCPromptPoint` | small things; a prompt without a thing for missions |
| `ABCBodyCarry`, `ABCSeatAnchor` | a person over the shoulder; an occupied chair |

## For other modules (`BCCore/Public/Interfaces/BCInteractionInterface.h`)
- Your own replicated actor: implement `IBCInteractableInterface` and give it a collision that blocks `BCCollision::Interaction`.
- More to do with somebody else's thing: implement `IBCInteractionProviderInterface` and `RegisterProvider(this)` on every machine. Prefix your action names.
- A mission prompt: `SpawnPrompt(Id, Label, Location, Hold, Range, AttachTo)`, then listen for `BC.Event.Interaction.Used` with that name.
- Places: `FindPlace("dallas_bank")`, `FindPlaceAt(Location, Margin)`, `Marks` with `Kind`, `Role`, `Item`, `RoomKind`.

## Keys
Tap or hold Interact. One tap and one hold share the key. With more, the key does the first option in its own way (tap or hold) and the other way opens the list (`EBCUIPage::Choice`); if the first one is a crime or refused, both open the list. Holding with nothing in front puts down the last sack or the body; looking up throws it. The setting `input.interact_tap` turns holds into taps. In the cab of a train: regulator, brake, whistle.

## Network
- Requests carry a rising number; old or repeated ones are ignored; ten a second at most. The server checks condition, custody, seat, option, distance (130 cm slack for lag) and line of sight, and again every 0.1 s of a hold. It keeps its own time, so a hold cannot be shortened.
- Sacks move by a drawn arc and not by physics: nothing falls through ground that is not loaded. When the bearer goes down, leaves or is wrecked, the sack stays at the last place. Sacks of a job are always relevant.
- Estimate per player: 0.1 KB/s in normal play, about 0.3 KB/s during a robbery with six sacks. Joining: 9 bytes per changed fixture.

## Tuning
`Config/DefaultBCInteraction.ini`: `CarryKilograms` 40 (times cast `carry`). Two sacks, three from `carry` 1.4. Speed falls to 55% at most. A second sack or a body fills the arms: the gun is put away, and drawing it drops the load.
Optional sockets on the body: `carry_back`, `carry_arms`. Clips asked for: `pickup use search kick_door pick_lock pry grab_money crack_safe plant revive repair shout sleep eat drink bandage`. Missing ones are skipped by the character module.

## Check when compiling
- `World->GetSubsystem<UBCInteractionServiceBase>()` must find the derived class.
- `UInputComponent::ClearBindingsForObject`; `ETriggerEvent::Canceled`.
- `UWorld::OverlapMultiByChannel` with a trace channel whose default is Ignore.
- `RepNotify` of a fast array property under Iris (`OnRep_Fixtures`). If it is not called, move the rebuild into `PostReplicatedReceive`.
- A component added at run time to a player controller and marked replicated (`Interactor`) arrives at its owner.
- `ABCBodyCarry::Lift` for people of BCAI: re-attaching the mesh after a ragdoll.
- `NetDormancy = DORM_DormantAll` in the constructor of `ABCPickup`: a new one must still be sent once.

## Known overlap
BCMinigames also reads the Interact key for its tables (`bOwnInteractKey`). Poker, pool and piano marks get no prompt here for that reason.

## Test plan
Two, then six clients with `Net PktLag=100 PktLoss=2`.
1. Two people press on the same drawer, sack and pickup in the same moment, 30 times: exactly one gets it.
2. Hold on a safe, let go at 95%, 100% and 105%: no result, result, result.
3. Pull the cable while carrying two sacks: both lie there for the others; the one who returns has none, or has them, never both.
4. Carry a downed friend 100 m; a third player joins meanwhile and sees it.
5. Load four sacks, blow up the car: sacks on the ground with 30% burnt.
6. Late join after 40 drawers were emptied: none offers itself again.
