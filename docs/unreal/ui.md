# BCUI: screens, HUD, map, settings
Written, not compiled as a whole (an early state of the headers went through contributor 2's compiler). Everything is C++ and Slate inside CommonUI activatable widgets; there are no widget Blueprints. It starts by itself for every person at a keyboard: no HUD class, no game mode setting. A dedicated server has none of it.

## For other modules
`BCCore/Public/Interfaces/BCUIInterface.h` is the whole contract.
- **Tell**: `UBCUIServiceBase::Get(PlayerController)` then `ShowToast`, `ShowSubtitle`, `ShowTitleCard`, `ShowHint`, `SetHudHidden`, `SetFade`, `OpenPage`, `SetWaypoint`, `GetSetting`.
- **Be asked**: implement `IBCUIProvider` on a component of the game state, player controller, player state or character, or on a world or game instance subsystem. It is found within a second. Prompts, tasks, markers, shop, mission and question are asked ten times a second; journal, papers and found games while their page is open.
- **Buttons** call `RunUIAction` on the same machine until somebody returns true. The owner asks the server and checks there. Actions are listed at that function. `choice.leave` means "walked away": never count it as an answer.
- Read directly as well: combat, law, character, vehicles, prompts (`IBCPromptInterface`), life (news, ending a talk), economy (pockets, plan), missions (fame), online.

Marker kinds are the picture names in `Content/Data/UI` without `i_`: `objective mission_story mission_side shop bank safehouse garage car police danger loot person station church doctor gun food drink tool wear valuable gift part bed money news poem horse phone fuel star medal waypoint`. An unknown kind shows as a star. Shop pictures: a weapon id, one of these, or a guess from the id.

F9 writes a report of the last minute without asking anything: [performance.md](performance.md), section 24.

### "Tell us what's wrong here" (`BCNotes`, `BCPageNote.cpp`; not compiled)
I, on foot and at the wheel; F8 also works on a page (on most Macs fn and F8); or the pause page. The game takes the picture first, then opens one line to type in: Enter keeps, Esc throws away. Alone the game pauses, with friends it goes on, and everybody writes their own on their own computer.
- **Where**: `Grapevine notes` on the desktop: `notes.html` to read, `note_001.json` and `note_001.png` for each. If the desktop refuses (macOS asks once), the same folder in `Saved`, for the app inside of its box ([packaging.md](packaging.md)). Nothing is sent.
- **In it**: words, picture, place, date and time in the game, character, mission and task, health, stars, car, frames a second and the slowest frame, version, what happened to or near the player in the last 30 s, the last 40 lines of the log.
- **Left out**: names of players, the user and the computer, home folders, network addresses, mail addresses, long ids. In the picture friends carry the names of their parts; on pages with names or the game code only the world behind is taken. What somebody types is kept as typed.
- **After a crash**: every 5 s the game writes `Saved/Notes/run_<number>.json` and deletes it when it ends properly. A left one makes the next start ask once, without a picture. Not in runs with `-unattended`, `-BCGuest` or in the editor. A game stopped by force counts as a crash.

### Always on the screen
Health, money, weapon and rounds, small map, what to do now (`BCUINow.cpp`: the task with its direction, else one sentence) and `[H] keys`. The list of keys shows those that count at the moment, on foot, with a gun or in a car, until each was used three times; H shows and hides it. "Hide what you don't need" (`hud.quiet`, before `hud.calm`) is off.
**Until 31 December 2026 the HUD was never painted in Unreal:** `UCommonActivatableWidgetStack` builds its widgets before the function that names their owner runs, and `UBCHudWidget` made its content only while it was built. Pages fill themselves when they open, so they were there. The log now says `UI: instruments: ...` at every change, a HUD that is not painted for three seconds is put there again, and whoever hides it (`SetHudHidden`) has to ask every frame. `check_next.sh hud` reads what was really painted.

### Seeing the pages without Unreal
`python3 tools/ui-shots/shots.py [title how first cast pause keys map journal shop wheel wanted hint arrest note join host pockets newspaper settings settings_keys settings_reading crew result failed offer epilogue truth about]` draws them to `shots/art/pages_*.jpg`, as on a MacBook (1512x982) and on a large screen (2560x1440). It needs Python with Pillow and numpy. A small interpreter runs the C++ of the pages, so sizes, colours and words are those of the code; it also prints what does not fit. Only the example of a game is made up, and letters may sit a pixel off. A page that uses something new of Slate may need a line in `slate.py`.
`python3 tools/ui-shots/keys_card.py` writes `keys-card.md` from the key card (`BCPageKeys.cpp`) and the key table; run it after changing either.

### Dates
Every date on the screen comes from `BCCore/Public/BCDates.h`: "Monday, May 29, 1933", "May 29, 1933", "9:05 a.m.". The data keep "29 May 1933"; `BCDates::American` turns such a date round when missions and collectibles are read.

### Keys on a MacBook, and without a mouse (not tried yet)
The first key of every action is one that a MacBook has without fn: no F key, Caps Lock, Insert, Home, Page up, number pad or middle button. The table is in `BCInputSubsystem.cpp`; every key can be changed in the settings.

Asked once on the first page: "How do you play?" (`input.play`: mouse, trackpad or keys only, gamepad; later under Settings, Controls). The table is in [keys.md](keys.md). While driving nobody has to look: after 0.9 s without a look the camera swings behind the car.

### Settings other modules must read
`GetSetting(Key, Default)`; listen to `OnSettingsChanged`. Shares are in per cent (100 = normal).

| Key | For |
|---|---|
| `camera.fov` (degrees) `camera.sensitivity` `camera.sensitivity_pad` `camera.sensitivity_aim` `camera.invert` `camera.shake` `camera.distance` `input.sprint_toggle` `input.aim_toggle` `input.crouch_toggle` `input.vibration` | BCCharacter |
| `input.aim_assist` `access.flash` | BCCombat; flashes also BCEnvironment |
| `input.interact_tap` | BCInteraction |
| `audio.master music effects voices ambience radio friends ring mono` | BCAudio (does) |

BCUI applies letter and screen size, colour sight, motion blur, grain, brightness and all graphics itself. Graphics live in `UBCGameUserSettings`, so there is one truth.

## First steps
`BCUIFirstSteps.cpp`: short notes when something is possible, once each, one at a time, only for somebody who has not done it by themselves: walking, using, the map, driving, a gun, a friend down; and what information is: somebody walks to a telephone, they search where they last saw you, the story travels on. Setting `hud.hints`. A new story alone skips the page of characters.
`ShowHint` from other modules waits until nobody speaks and nobody is after the player. Notes: three at a time, danger first, the others wait up to 15 s. Between the title and the first scene the screen is dark (`DrawCurtain`, 45 s at the most).
A friend who bleeds and calls (heard within 70 m, or in sight) or points (12 m, or in sight) gets a red mark at the edge of the screen; the enemy they point at is marked for as long as they point.
`Epilogue`: after `st_37_two_cups`, the lines of `IBCRippleInterface::GetEpilogue`, one after another.

## Files
| File | What |
|---|---|
| `BCUISubsystem` | one per local player: finds providers, gathers `FBCHudData` once a frame, opens pages, keys, pause, weapon wheel |
| `BCUIWidgets` | CommonUI layer: HUD widget (game input) and a stack of page widgets (menu input) |
| `SBCHud` | instruments, drawn in one go; `SBCMap`: the road map, small and full |
| `SBCPage` | base of all pages: focus, back, tabs, rebuild without losing the focus |
| `BCPagesFront` `BCPagesGame` `BCPagesSettings` `BCPagePhoto` | the pages |
| `roadmap.png` | the printed ground of the map: land, woods, water, houses. `tools/worldgen/roadmap.py` draws it, north up, 5040 m wide; without it the map has only lines on paper |
| `BCMapData` | reads `World/network.json` and `structures.json` on a worker thread; straight roads if they are missing |
| `BCCrewComponent` | the only replicated part |
| `BCUISettings` | the table of settings: a new line there is a new line on the page |
| `BCUIStyle` | type, ink, pictures, painter |

Pages: title, host, join, cast, pause, map, journal, newspaper, shop, pockets, crew, settings (picture, sound, controls, keys, screen, reading and seeing), photo mode, job offer, job result, question.

## Look
Letterpress on worn paper. Three typefaces and all pictures are drawn by our own scripts: `assets-src/ui/fonts.py`, `assets-src/ui/pictures.py` (Python, numpy, Pillow). Output: `Content/Data/UI`. The game reads that folder directly; `Content/Python/bc/ui.py` also imports the pictures to `/Game/Generated/UI` with smaller copies, which look calmer on the small map. New accents or signs: add the glyph in `fonts.py`. The ten portraits are stand-ins in the style of a police sketch; put photographs of the finished models under the same names (`p_<cast id>.png`, 384 x 480).

## Network model
- `UBCCrewComponent` sits on every player state: ink and number 0 to 5, place and heading (twice a second, written by the server), character, waypoint, last ping, last ready-made sentence. State with server times, no multicasts: a late joiner sees it all. Player states always reach everybody, so all friends are on the map across the whole world, also in a car that does not exist on this machine.
- Three server requests (waypoint, ping, sentence): position inside the world, known kind, at most four in three seconds. Removing a waypoint is never refused.
- About 100 bytes a second to each player with six in the game.
- **Never pauses a shared world.** Pages stop time only when nobody else is in the game or on the way in, the setting allows it and this machine is the host. The first knock at the door starts time again.
- Job offers open by themselves only when the player stands safely on foot. Otherwise a note appears and the offer waits on the pause page.
- Taking a character: the server decides; the page waits for the player state to change and says "somebody was quicker" after 3 seconds.
- Photo mode is a camera on this machine only: 9 m leash, stopped by walls, ends when the player is hurt or caught.

## Numbers to tune
`BCUISubsystem.cpp`: ping 8 s, overheard speech 26 m, hidden instruments after 5 s, waypoint reached at 12 m on foot and 25 m in a car. `SBCMap.cpp`: `SmallScale`, line widths. `BCPagePhoto.cpp`: `Leash`. Subtitle time: 1.2 s and 0.055 s a letter.

## Check when compiling
- `FStandaloneCompositeFont` made from a file path; `FImageUtils::ImportFileAsTexture2D` with palette PNGs.
- `UCommonActivatableWidgetContainerBase`: `AddWidget` with an init function, `SetTransitionDuration`, `GetNumWidgets`; `FUIInputConfig(ECommonInputMode, EMouseCaptureMode)`.
- `ULocalPlayer::GetSubsystem` with the abstract base class; `TMap::FindOrAdd(Key, Value)`.
- `FGeometry::ToPaintGeometry` with a render transform; `FSlateDrawElement::MakeLines` with `FVector2f`.
- `SWidget::OnPreviewMouseButtonDown`, `FSlateApplication::GetPressedMouseButtons`, `SBox::SetWidthOverride` with an attribute.
- Console variables `r.MotionBlur.Scale`, `r.FilmGrain`. Missing ones are skipped in silence.
- `FScreenshotRequest::RequestScreenshot` with the interface shown.

Look at when it runs:
- CommonUI may warn about missing input data (click and back actions). We handle both ourselves, so that is harmless.
- Gamepad: the accept button reaches buttons as a click in their middle. Check the map (sets the flag in the middle) and choosing a new key.
- `ABCPlayerController::BeginPlay` sets the input mode itself; CommonUI wants to own it. If the mouse is missing on a page, remove that line.

## Tests
`-bcplay` skips the title page; sessions in the editor skip it too.
1. Alone: title, new game, character, map, waypoint, red line on the roads, every page by keyboard only, by mouse only, by gamepad only. Time stops on pages and goes on in the world.
2. Two and six players, `Net PktLag=100 PktLoss=2`: all friends on the map at opposite ends of the world; ping, sentence and waypoint arrive; opening pages never stops the others; while the host is alone on a page, a guest joins and time starts.
3. Join in progress: names, colours, waypoints and the current task are right at once. Two players press the same character together: one gets it, the other reads why not.
4. Pull a guest's cable: "lost the line" with the countdown, the place on the map stays, coming back does not ask for a character again.
5. Kicked, or the host ends the game: title page with the reason.
6. Reading and seeing: letters at 160, subtitles Large, strong contrast, colour sight, signs for sounds, one hand on the keyboard with everything on "press".

## Words and room (part of every new page)
- Every label, hint and message follows "Clear before everything" in docs/DIALOGUE.md: a whole sentence that says what to do and with which key.
- `Sheet` makes a page smaller when the screen has no room for it. The interface always has 1080 units of height: 1663 wide on a MacBook (1512x982), 1920 wide at 2560x1440. Words on a page are never smaller than 13 points.
- `KeyHint` of Back, Page before and Next page can be clicked. Back is shown as Esc on a keyboard.
- Colour never says something alone: a crime has the word "(crime)", a deadly hit has a ring, a low bar has words beside it.
- Default keys that differ from older notes: weapon wheel Tab, other character O, photograph P. Caps Lock cannot be held on a Mac.
- Subtitles: `subtitles.letters` 0 small, 1 medium, 2 large. They move up while a question is on the screen.
- Not seen on a screen yet: all of this section. Look first at the title, the pause page and the settings at 1512x982, and at a subtitle while driving.

## Pictures while a map opens
`UBCUISubsystem::PickStill` (`BCUIStill.cpp`) chooses one of `Content/Data/UI/stills.json`, never the same twice in a row. Without the file there are words on black.
```json
{"stills": [{"picture": "still_main_street", "caption": "Main Street in Grapevine, Texas, 1933.", "help": "Press {Map} to see where you are.", "right": false, "top": false}]}
```
- `picture`: three to two, at least 1536x1024, as `Content/Data/UI/<picture>.png` (lower case) or imported as `/Game/Generated/UI/T_UI_<picture>`. It is cut off at the edges of the screen, so keep the outer tenth free of anything important.
- `right`, `top`: the corner in which the words stand, 610 units wide and about 200 high. The default is at the bottom left.
- `help`: one plain sentence; keys in braces.

## Letters in millimeters
PLAYTEST 28. Calculated, not measured on a screen. Height of a capital letter (0.7 of the type size) with "Size of everything" at 125, on the whole screen without the strip beside the camera: 3456 x 2160 on 16 inches (scale 2.50), about 3024 x 1890 on 14 inches (scale 2.19), 254 pixels an inch each.
| What | Type size | 16 inches: pixels, mm | 14 inches: pixels, mm |
|---|---|---|---|
| smallest anywhere: map, dials, names of friends | 13 | 30, 3.0 | 27, 2.7 |
| street, list of keys, police line | 14 | 33, 3.3 | 29, 2.9 |
| notes at the side | 15 | 35, 3.5 | 31, 3.1 |
| distance and help under the task, detail of a prompt, "press R to reload" | 16 | 37, 3.7 | 33, 3.3 |
| task, hint | 18 | 42, 4.2 | 37, 3.7 |
| rounds in the bag | 19 | 44, 4.4 | 39, 3.9 |
| prompt | 20 | 47, 4.7 | 41, 4.1 |
| spoken words (20 x 1.1) | 22 | 51, 5.1 | 45, 4.5 |
| rounds in the gun | 34 | 79, 7.9 | 69, 6.9 |

**Sharpness.** `bAllowHighDPIInGameMode` (DefaultEngine.ini) gives the window every pixel of a Retina screen; sizes such as `-ResX` are then pixels and not points. `Play Grapevine.command` fills the screen, `WINDOW=1` opens a window. The world stops at `bc.World.MostPixels` (2.3 million, about 1920 x 1200) through `r.SecondaryScreenPercentage.GameViewport` and is enlarged; `r.ScreenPercentage` stays with the quality level and BCFrameKeeper. The log line "Screen:" has all three numbers. To check on a Mac: that this line says about 3456 wide, and what the interface costs at that size.

**Contrast.** `SBCInstruments::Plate` is always there, darker with "Strong contrast". The dark edge of 2 grows with the scale.

## Messages
`UBCUISubsystem::ShowToast` lets only these ten through in the Grapevine game (`ShortenForTown`), five words at most. Everything else goes to the log and the tests; one that says no makes the sound `ui_error`. The big game still shows them all. 31 December 2026, not compiled.

| | Words | Why nothing else says it | How often in an hour (from the code, not measured) |
|---|---|---|---|
| 1 | Wanted: you stole a car | the stars don't say what for | once a chase, 2 to 10 |
| 2 | Silent alarm! | nobody hears it | once a robbery at most |
| 3 | Not enough money | the reason for a no | when one tries |
| 4 | The police have your things | they are gone | once an arrest at most |
| 5 | A friend can free you | only with friends | once an arrest |
| 6 | Sam joined, Sam left | only with friends | once each |
| 7 | Sam: Come to me. | a friend calls | when they call |
| 8 | Waiting for your friend | nothing moves | at the start |
| 9 | A question is waiting: [Esc] | one has put it away | rarely |
| 10 | Saved on your desktop, Not saved | a note or a report | when one writes one |

Out, and what says it instead: got away (stars go), fine, doctor, share, gifts, sold (the money number), a full or an empty gun (its number), the job goes on, new job (goal and mark), police coming (stars, siren), under arrest (one sees it), dispatcher and operator, rent, sleep, trunk, plan (nothing: nobody missed them), all of filming, Hamer, state lines, the paper.

## Words of the pages
For whoever builds them. No introduction, no explaining sentence; labels of one to three words; the first line is marked and E takes it. What is not here goes.

| Page | Title | Lines, in this order |
|---|---|---|
| How do you play | How do you play? | Mouse, Trackpad, Gamepad |
| First page | (name of the game) | Continue (only with a saved game), New game, Load game, Join a friend, Settings, Quit |
| Who can join | Who can join? | Nobody, Friends with the code, Home network |
| Character | Choose your character | Play; per person: name, one skill in three words |
| Esc | Paused | Continue, Map, Jobs, Friends, Settings, Quit; in a job also Stop job. "More" holds: Pockets, Newspaper, Keys, More keys, Tell us |
| Jobs | Jobs | per job the same card as on the map; button: Go there. Closed: grey, "Bank first" |
| Map | (none) | no column beside it, no list of jobs or friends, no "You're pointing at". Card and signs: below |
| Shop | (Drugstore, Groceries, Guns ...) | picture, name, price; Buy, Leave. Grey price: not enough money |
| Pockets | Pockets | per thing: Use, Give |
| Failed | (the reason, six words) | Try again, Skip this part (after three), Stop |
| Job done | (name of the job) | the money; goes by itself after two seconds |
| Dead | (no page) | "You died", then Grapevine |
| Arrested | (no page) | "Arrested", then Grapevine |
| Friends | Friends | the code, large; Copy; per friend: name, Go there, Remove; Who can join |
| Join a friend | Join a friend | Code: ____, Join; below, games at home by name |
| Settings, first tab | Settings | How you play, Volume, Looking speed, Size of letters, Subtitles, Brightness; then More |
| Settings, More | More | Picture, Sound, Controls, Keys, Screen, Seeing and hearing, Reset |
| Anything that cannot be undone | (the same line) | Sure? |

**The card of a job**, three lines, on the map and under Jobs. Seen in the running game it had seven (`hands_1/big_map.jpg` on `main`):

| Title | Goal | Pay |
|---|---|---|
| The Grapevine bank | Rob the *bank* | $100 to $560 |
| Five Thousand Dead | Find the *killers* | $60 |
| The Outlaw Hour | Find the *writer* | $90 |
| The Woman in the Box | Find *Lottie* | $90 |

Out: STORY and SIDE JOB (the picture says it), who and where, the yards, the description, the minutes, "Walk up to ... and press [E]".

**The signs of the map**, one word each, in one row along the lower edge, without a heading, only what is on this map: Job (star), Side job ($), Goal (ring), You (arrow), Friend (only with friends), Bed, Bank, Shop, Doctor, Police, Station, Sell. Garage goes: there is none here. The keys stand there only the first time the map is open: "Click to set a flag, turn the wheel to zoom."

A line in Settings has no help text beside it, except these five, where the name is not enough: Quality ("Slow? Choose lower."), Sharpness ("Lower is faster."), Bright flashes ("Turn down if flashes hurt."), Aiming help ("Not for the mouse."), Same sound in both ears ("For one good ear.").

## Buttons at things
One verb for one kind of thing: **Talk** people, **Open** doors, drawers, trunks, safes, **Close**, **Get in** all cars, wagons and motorcycles (also somebody else's: no "steal"), **Hop on** the running board, **Take** what lies there, also money and sacks, **Buy** and **Sell** at counters, **Search** drawers and shelves, **Cut wire**, **Kick in**, **Pick the lock**, **Sleep**, **Sit down**, **Carry**, **Help up**, **Give**, **Pay**, **Bribe**. Grey, without a key: Locked, Closed, Boarded up.
