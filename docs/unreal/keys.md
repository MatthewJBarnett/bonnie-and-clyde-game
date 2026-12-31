# Where a key goes, and who can swallow it
Read from the code on 31 December 2026, not played. Keys and buttons stand in `BCCore/Private/BCInputSubsystem.cpp`; players can change most of them.

## The order in which somebody is asked
1. **An open page** (Slate): it has the focus and every key. While it is open `SetInputBlocked("UI")` is set.
2. **The keys of a scene** (`ContextMenu`, priority 100): E, Q, Enter, Backspace, arrows; on a gamepad A, B, LB, RB and the left stick. Only while a scene runs (`UBCMissionCinema`).
3. **On foot, weapon, car, beside a scene** (priority 10), then **always** (priority 0). On foot and in a car never at the same time.
4. Inside the interaction, for E: `UBCInteractorComponent` picks the target; `UBCInteractionSubsystem::Run` asks the providers in turn, and then the thing itself. **`RunAction` may return true only when the action is its own and somebody has answered**; otherwise the thing itself is never asked.

## The paths
| Key (gamepad) | Where | Path | Who answers | Fault found | Now |
|---|---|---|---|---|---|
| E, tapped or held (X) | place, pickup or friend's task of a mission | Interactor, `Run`, providers, `ABCMissionProp` | `ABCMissionRun::HandleUse` | `UBCMissionsComponent::RunAction` said "handled" for every mission action, so the thing was never asked | mended before (`bank-e-key-fix.patch`) |
| E held (X) | till, safe, telephone pole: several offers, the first a crime | Interactor, `FindOption` | `UBCRobberySubsystem`, `ABCLawPhoneBox` | opened the list instead of doing the first | mended before; a tap opens the list |
| E tapped (X) | anything that has to be held | `OnRelease` | nobody | nothing happened and nothing was said | "Hold the key down: ..." |
| E (X) | whatever the server refuses without a reason | `ServerUse`, `Finish`, `ClientDone` | nobody | nothing happened and nothing was said | "That didn't work. Try again." |
| E (X) | telephone, radio, hiding place, dance floor, stove, wash stand | `RunMark`, event `Interaction.Used` | nobody listens for these names | six prompts returned true and did nothing. Grapevine has 67 such places | telephone keeps the prompt of `BCLife` (ring the sheriff); radio, hiding place and dance floor offer nothing; stove and wash stand say what you do |
| E (X) | clerk, "Open the safe!" | `rob_open_safe` | the clerk speaks | a spoken no counted as "nothing done" | counts as an answer |
| E (X) | after a game was loaded, or left, in the middle of a scene | `ContextMenu` | nobody | feared: the keys of the scene stay on top, and E, Q, Enter, A and B are dead. **Probably never happened:** Unreal keeps the key maps with the controller (`UEnhancedPlayerInput`), and every new world has a new one | `UpdateContexts` clears them all the same; the step `keys` proves it |
| X only | in a scene, at the card table, with the weapon wheel open | Interactor, `UBCMinigamePlayerComponent` | the thing beside the player | X is not a key of the scene, so it opened doors and joined games behind it | whoever reads a key asks `IsInputBlocked` first |
| E (X) | car, every seat | `RequestEnter`, `ServerEnter`, `TryEnter` | `ABCVehicle` | refused in silence: model still loading, on fire, too fast, on its side, full, too far | `WhyShut` says which |
| E (Y), W, S, A, D, triggers | in a car during a scene | `UBCVehicleUserComponent` reads the actions itself | the car | the block of the scene did not reach it: one could drive on or get out without seeing it | the car rolls out, nobody gets out |
| Space (A) | "Go on" in a conversation | `BCInput::Jump` | `UBCMissionPlayerComponent::OnSkip` | in a car Space is the handbrake: the prompt promised something that could not work | not shown in a car |
| 1 to 8 (stick and A) | a question | `SBCChoicePage`, `choice.pick`, providers | mission, officer, cell, conversation, film, list of E | when somebody else closed the page (a list, a conversation), the question stayed away for 20 seconds | only the player's own Esc puts it away for 20 seconds |
| 1 to 8 (stick and A) | an officer asks while map, notebook, newspaper, pockets or shop is open | `PollPages` | nobody sees the question | the time to answer ran out under the page | those pages close |
| Esc (B) | list of E | `PageClosed`, `choice.leave` | nobody | the next press of E within half a second was lost | the list answers |
| Esc (Menu) | no page open, also in a scene | `OnMenuKey` | pause page | none | |
| Mouse | beside the buttons of a page | `SBCPage` | the page | the click could give the keys to the world behind the page | the page keeps them |
| E at the counter (X) | shop whose page was closed by something else | `ClientCounter` | shop page | the counter counted as open, so the page never came | opens for every new request |
| Q, E, Enter, mouse, Backspace held (LB, RB, A, B held) | minigames | `ReadInput` reads the keys directly | the game | none in the game itself | |
| Tab, wheel, 5, N, M, J, P, I (LB, View) | wheel, calls, map, notebook, photo, note | `UBCUISubsystem` | the same | none; they wait while a page or a scene is there | |

## What stays blocked afterwards
| After | What was checked | Result |
|---|---|---|
| death, being down | `CanUse`, hold on the server, wheel | a hold ends by itself, E gives up after a while; nothing stays |
| arrest, cell | question page, prompts, pages on top | see "an officer asks" above |
| scene | `Open` and `Close` of `UBCMissionCinema` | in the same world everything is given back; across worlds a new controller begins without them |
| page | `PagesChanged`, change of the world | the block is now also taken away when the pages go with the world |
| loading | black curtain, title | only `bTitleDone` waits; nothing stays |
| change of character | interactor, providers, prompts | the hold ends with "not in reach"; the new person is found within a second |
| card table left without a word | `EndPlay` of the player component | everything is given back |

`docs/unreal/keys-first-hour.patch` has these corrections for `next-compile-2`, without the counter, the card table and the texts.

## Two keys at once
- **A list of E and a question at the same moment:** one page for both. A new question takes the page and the list is over; for 0.6 seconds no number counts, so that a key meant for the list does not answer the question. A question that the player has put away waits behind the list (`UBCUISubsystem::AskChoice`).
- **A chair beside a card table:** on a chair E means "Stand up" and nothing else; the game is offered afterwards.

## The test
`Scripts/check_next.sh keys`, two minutes at most, last of the steps for one player: a tap where E must be held; a full, a moving and a burning car; a saved game loaded in the middle of the first scene, then E, Q and Enter; an officer's question over the open map, closed by somebody else. Not in it, for the hand: a gamepad, the list of E against a question, the chair at the card table.
