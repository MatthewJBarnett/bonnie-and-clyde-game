# Reading the results of the night
`docs/unreal/shots/night_<date>/`, made by `Scripts/night.sh`. In this order; stop at the first part that failed, because what comes after it says little.

| | File | If it is bad | Who |
|---|---|---|---|
| 1 | `summary.txt` | one line for each part: `get compile game assets import check look measure tour`. The second line of `check`: how many passed | coordinator |
| 2 | `errors_compile.txt`, `errors_game.txt` | only the first error of each file counts, the rest follows from it. Only `game` fails: something is used that exists in the editor alone (`WITH_EDITOR`, a module of the editor) | a286db6b6f020ba5e |
| 3 | `import.txt` | `failed:` names the step. `ai` failed: people stand at benches instead of sitting. `characters` failed: strangers in grey, first tests still count. `slice` failed: no map, nothing below ran | contributor 2; `bc/<step>.py` |
| 4 | `check.txt`, table below | first the line `start`: what the log said behind the bar is the real cause | below |
| 5 | `check_bank_steps.txt` | the first `NO` in square brackets has the prompt that was on the screen. Later ones often follow from it | missions |
| 6 | `pictures/look_street_noon.jpg`, then `check_*_NO.jpg`, `look_*` | nobody in the street: next section. Grey, black, pink: materials | a477e4c9812f96cc5 |
| 7 | `measure.txt`, `tour.txt` | line `busy:` over 14 full people, frame over 33 ms | a04f9c63fa39e51b8 |

## What a failed test means
| Test | Says | Most likely | Look in |
|---|---|---|---|
| start | hung, no log | shaders of the first start: once more before anything else | the log's last line |
| title, newgame | "there is no button ..." | the words of the button have changed, or a page lies over it | `BCPagesFront.cpp`, `BCNextCheck.cpp` |
| opening | "no scene begins", "on day X of 454" | first person of the scene has no body; `FirstDay` | `opening_grapevine.js`, `BCMissionsComponent.cpp` |
| twice, leave, die, job, caught | what does not come back after a second new game, the first page, a death, or loading in the middle of the job | the names behind "time 1:" are lines of the page READY | `BCNextCheckReturn.cpp` |
| ready, again | the names of the lines that say NO, in a new game and after loading | the page `READY` in the log says what was measured. `nobody answers`: that part never started. `SILENT:` lines name what is missing and what a player misses; `settings`: a name in Config that this engine does not have | `BCReady.h` lists who answers |
| walk | under 1 m after four turns | stands inside something, or a page is open: see its picture | `FindTownStart`, `slice.py` |
| shoot | does not aim, no round used | input, not the gun, when `walk` passed too | `BCInputSubsystem.cpp`, `BCCombatComponent.cpp` |
| drive | "no empty car", "E does not open", "engine does not start" | cars not placed; prompt taken by a passer-by (four tries); key | `BCOnlineGameMode.cpp`, `BCVehicleUserComponent.cpp` |
| moves | few pictures | the picture, not the movement. `moves.jpg` is for the eye | `BCMoveStrip.cpp` |
| shop | nobody gets in, three tries | door leaf, kerb or step higher than a person climbs (45 cm) | `BCBuildingSubsystem.cpp`, `slice.py` |
| rob | "nobody behind the counter" | Mr. Hobbs has no body or no way to his place; he serves from two to seven | `BCLifeResidents.cpp`, `BCStaffSubsystem.cpp` |
| | "does not begin a robbery", "no drawer" | aim through the counter; mark of the till | `BCRobberySubsystem.cpp` |
| arrest | "nobody comes", "never in a cell", "fine does not open it" | navigation; the police station of Dallas not loaded; questions not over | `BCLawCustody.cpp`, `BCLawBooking.cpp` |
| keys | the words say which key or which car is dumb | see the table in `keys.md`; "after loading during a scene": the key maps of a scene were left over | `BCInteractorComponent.cpp`, `BCUISubsystem.cpp`, `BCVehicleSeats.cpp` |
| save, load | money differs, opening again | a part of the saved game was not read: its name is in the log | `BCWorldSave.cpp` |
| join | "nobody joined" | the line of the guest: version, port, or closed by the firewall of the Mac, which wants a click | `BCOnlineGameMode.cpp` |
| bank, two | "N NO" | `check_bank_steps.txt` | `BCSliceTest.cpp` |

**The same words in many tests** ("there is no running game to begin from") are one fault: the one before it. **"Not run"** is no failure. A fault in the test itself: the picture shows that it worked. Then mend the test.
**Nobody in Main Street:** in the log, `Lane graph from ... places to stay` must be over 3,900 and `Crowd: N residents` over 60. Places 0: `World/street_spots.json` was not packed. Residents fine, street empty: bodies or banks (`no crowd animation`, `ai.py`). People on awnings or in benches: `SnapToGround`, the height in `street_spots.json`.
**More police than before at the bank:** the line `police` in `check.txt`: first officer near after under 24 s, or stars longer than 150 s, goes to the coordinator, who holds those numbers.
