# Where a key goes, and who can swallow it
Read from the code on 31 December 2026, not played. Keys and buttons stand in `BCCore/Private/BCInputSubsystem.cpp`; players can change most of them.

## The rule since 31 December 2026 (not compiled)
All keys: [keys-card.md](keys-card.md), made from the table. The tables further down describe the game before; where they differ, this section counts.
- **E (Y on a gamepad) is for everything around you**: talk, doors, take, use, get in and out. F does cars as well, except without a mouse, where F aims.
- **Esc is always back.** No Backspace (a Mac calls it Delete), no F key, Insert, Home or number pad. A scene is skipped by holding Space, or with Esc.
- 1 to 4 choose a weapon; the same number again puts it away. At the wheel, with the gun away, a click is the horn; aim first to shoot.
- **Extra keys** (`IsExtra`) do nothing until somebody turns them on: menu, "More keys" (`UBCInputSubsystem::SetMoreKeys`). `GetKey` then answers "none", and a text asks `HasKey` before it speaks of one.
- Hands up: in the menu while the police look for you. Space takes them down.
- Keys that players had changed before are forgotten once (`KeyTable`).
- `tools/keys-check.py` (in `all-checks.sh`): no bad key, no key twice, pages up to date, no text that names a key by hand.

## The order in which somebody is asked
1. **An open page** (Slate): it has the focus and every key. While it is open `SetInputBlocked("UI")` is set.
2. **The keys of a scene** (`ContextMenu`, priority 100): E, Q, Enter, Space, Esc, arrows; on a gamepad A, B, X, LB, RB and the left stick. Only while a scene runs (`UBCMissionCinema`).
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

## A MacBook without a mouse
From the code, not tried by hand. On a Mac this is how the game begins, and a mouse works beside it without a choice: the key for aiming tapped (F, two fingers) stays on, held longer than 0.35 s (the right button) it aims until it is let go. What only a mouse can do, both buttons at once or a third one, brings its speed, its wheel and its words until the game ends. "Trackpad or keys only" (`input.play` = 1, `UBCInputSubsystem::SetOneHand`) follows one rule: **the right hand looks and clicks, on the trackpad or with the arrow keys and Return; the left hand does the rest, and nothing needs two fingers held at once.** Keys that somebody has changed stay changed.

| | Mouse | Trackpad or keys only |
|---|---|---|
| Look, also in a car | move | one finger, twice as far as a mouse for the same way, a quick swipe up to 1.6 times further still; or arrow keys: 33 degrees a second at first, 139 after half a second, stops at once, diagonal too |
| Aim | right button, held | F: once to start, once to stop. Running, putting the gun away, falling, getting in or out stop it too. Two fingers do the same; held, they aim until let go |
| Shoot | left button | A click (or Return): the gun comes up by itself, with help for the aim, and goes down 1.5 s after the last shot. After F, Space shoots too (at the wheel it stays the brake) |
| Help for the aim | none | the same as with a gamepad, no more |
| Strike | V | V |
| View through the eyes (extra) | comma | comma |
| Next gun | wheel, 1 to 4, Tab | 1 to 4, Tab. Two fingers that slide change nothing |
| Horn, with the gun away | click | click or Return |
| List of keys on the screen | H | H |
| Put the gun away (hold: mask) | B | B |
| Single shot or automatic (extra) | 6 | 6 |

**What macOS keeps for itself.** The horn was Ctrl: with an arrow key macOS changes the desktop; now Z, for everybody. Option (walk slowly) with Return (shoot) changed the window; switched off. No first key needs Fn, an F key or a number block. Cmd-Q closes the game at once; it saves on the way out.

**A gamepad in the middle of the game:** hints and prompts show its buttons at once, also the hint that is already there, and its trigger is held as always.

**The first ten minutes, fingers counted**
| Moment | Left hand | Right hand | A third hand? |
|---|---|---|---|
| Walk, run, look | W A S D, Shift | looks | no |
| Talk to Knuckles, choose | E, 1 to 4 | | no |
| Shoot while walking | W A S D | looks and clicks | before: yes, two fingers held and one clicking, or Shift, Return and arrows with one hand |
| Threaten the clerk and empty the till | F tapped, then E held | keeps looking | before: yes, aim and E held together |
| Weapon wheel | Tab held | points | no |
| Drive, corner with the handbrake | W A D, Space | looks, or rests | no |
| Shoot as a passenger | | looks and clicks | before: yes |
| Shoot at the wheel | W A D, F tapped | looks and clicks | tight: slow down first |
| Bandage a friend in the car | Space held, gun down | | no |

Not known until somebody has tried: whether a trackpad moves twice as far as it should (Settings, Controls, Mouse and trackpad speed), and whether a keyboard reports W, D, Space and an arrow key together.
