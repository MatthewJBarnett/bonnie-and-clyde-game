# Borrowed from GTA
Matthew, 31 December 2026: "Borrow a bunch of general mechanics from GTA where the game is currently lacking clarity or ease of play."

## The test for everything, above all other rules
Matthew: "Playing the game should feel extremely simple and intuitive in general, at basically every point."
**Whoever has to stop and think what to press, where to go or what is going on: it is too complicated. Make it simpler or take it out.** For walking, driving, shooting, shops, police, menus, friends, not only for jobs. Ask at every point:
1. Would somebody who has played GTA do the right thing here without reading? If not, make it work the way they would try first.
2. Does one key do it? Two keys at the same time, holding and choosing, timing: only for shooting and driving.
3. Is there more than one choice on the screen? Then the one most people want is the first, and E takes it.
4. If somebody does the wrong thing, does the game help or punish? It helps.
5. Can it be left out and nobody misses it? Then leave it out.

Ways of playing are borrowed, never names, pictures, sounds, words or maps of those games. What we have already and what works like this stays; what works differently gives way. This is the one exception from "no new features" tonight, and only for what makes the game clearer or easier. Each row: look first at what there is. States: **have** (by code, works like this), **changed**, **open**, **seen** (by a person or in a picture).

| | How it works there | What it cures here | Who | State |
|---|---|---|---|---|
| **Finding one's way** | | | | |
| 1 | A line on the small map and big map along the roads to the goal, also to a mark one sets | getting lost | ad8c | changed |
| 2 | Colours: goal yellow, enemies red, friends blue, police red and blue blinking, shops small and white | who is who | ad8c | changed |
| 3 | A soft pillar or ring of light at the goal on the ground; one walks or drives into it | "where exactly?" | ad8c, a021 | changed |
| 4 | Shops, gun store, doctor, garage as small signs on the map from the start | finding things | ad8c, ab57 | changed: signs on the big map; the small one shows only the way, police and friends (HUD.md) |
| **Missions** | | | | |
| 5 | Walk into the mark, a short scene, it begins | how to begin | a021 | changed: E "Talk" starts it, walking 12 m away says no (`RunAction`, `ABCMissionRun::Tick`) |
| 6 | One goal at a time, two to six words | what to do | a2f8 | |
| 7 | Failed: "Try again" from the last checkpoint, at once, with the car, health and ammunition of that moment | repeating everything | a021 | have: page with "Try again" on E, `ABCMissionRun::Restore`: place, car, guns, rounds, full health |
| 8 | After three failures at the same place: "Skip this part" | being stuck | a021 | have: third time at the same step, `ABCMissionRun::Fail` |
| 9 | The car one needs stands there; if it is lost, another one | being stuck | a021 | have, and now also for "get in a car": `EnsureCar`. A car the job names and that is wrecked still fails the job |
| 10 | Leaving somebody behind: "Go back to Knuckles", with a mark, before it fails | failing without knowing why | a021 | changed: "Go back to *X*", mark and clock for 11 to 45 seconds (`WarnBehind`) |
| **Health and death** | | | | |
| 11 | Health comes back by itself to half when nobody has hit one for a few seconds; food or a bandage for the rest | dying at once, looking for a doctor | a021 | changed: after 5 seconds, 8 points a second, up to half (`UBCCombatComponent::ServerStep`) |
| 12 | Dead: the picture goes grey, a word, five seconds, one stands in front of the nearest doctor in Grapevine, a small sum less, weapons kept | waiting, Dallas, a cell nobody understands | a286 | changed. City Drug (`AfterDeath` in DefaultGame.ini). Grey and the word: ad8c |
| 13 | Arrested: a word, five seconds, one stands before the marshal's office, a small sum less. The cell as a place only when a job wants it | the jail trap | a286 | changed. In front of the little jail, its door open (`AfterArrest`) |
| **Police** | | | | |
| 14 | One to five stars, each does something one can see: 1 arrest, 2 they shoot, 3 road blocks, 4 and 5 more and better armed | "why are they shooting?" | a286 | changed: 1 arrest, 2 fire. **have**: 3 road blocks (only against a car), state police; 4 and 5 rangers, armed citizens |
| 15 | Out of sight the stars blink, on the small map one sees the officers and the area in which they look; stay out until the stars are gone | how to get away | a286, ad8c | changed |
| 16 | A new coat, another car or a paint job out of sight ends the search | the same | a286 | changed: coat, car or colour, four seconds unseen, no officer within 38 m: over |
| **Shooting** | | | | |
| 17 | Right click aims and draws; with trackpad or gamepad it catches the nearest target softly; the head is one flick up | hitting anything | a021 | changed: see DESLOP.md, "Shooting"; help on trackpad and gamepad only, `ApplyAimAssist` |
| 18 | The wheel of weapons slows time while it is open | dying while choosing | a021 | changed: a quarter of the speed, alone only (`UBCUISubsystem::SlowTime`) |
| 19 | Enemies fall after a few hits; a red mark shows where one is hit from | "did I hit?", "who is it?" | a021 | have: two shots in the body from a pistol, `BCCombatShooting.cpp`; red mark `PaintHurt` |
| **Cars** | | | | |
| 20 | One key at any car: get in, also when somebody sits in it (they are pulled out); it starts by itself | stealing cars | a7b5, cloud | changed: E at any car below 11 km/h, also locked: the driver goes down on the road, shouts and runs, the street reacts; at a parked car the nearest who sees it calls out. Key to driving at most 2.7 s without a key, 1.9 s with one (by the numbers, not measured). Police only through witnesses. The words of the prompt are with the screen |
| 21 | Cars forgive: grip, hard brakes, handbrake for sharp turns, they turn upright again when one steers, small bumps cost nothing | driving is work | cloud | changed: holds its lane at full key, brakes 2.4 m shorter from 50, handbrake turns 109 degrees, stands up by itself after 1.2 s, gets free when wedged; below 3 m/s a bump costs nothing, 30 km/h into a wall a tenth of the car |
| 22 | The camera follows behind by itself, higher and further back at speed; one key looks back | seeing where one drives | cloud, aa18 | changed: behind by itself 0.9 s after the last look about, 2 m further back and 50 cm higher at 80 km/h, calm at poles; Q looks back |
| **Town** | | | | |
| 23 | Rob a store: point the gun at the clerk, he fills the bag, faster when one shoots into the wall; stars when one leaves | how to rob | a286, a021 | changed: gun at the clerk is enough, twice as fast when badly frightened; no prompts in shops; the police hear of it when the robbers are out of the door or somebody runs out. In the bank job the clerk does the same (`BCRobberySubsystem.cpp`) |
| 30 | Rob somebody in the street: point the gun, hands go up, they throw the wallet down, one walks over it | "will robbing people be intuitive?" | a286 | changed: aim within 9 m, hands up, after a second the wallet lies there, walk over it. "Rob" is the one button. Once per person, never children |
| 24 | Shops: walk to the counter, E, a short list with pictures and prices, E buys | shopping | ad8c | changed: one list with picture, name, price; Return or a click buys, E still turns the page |
| 25 | Talking to anybody: E, one sentence; nothing else has to be known | how to talk | a7b5 | |
| **Everything** | | | | |
| 26 | Saves by itself after each job and step, a small sign turns for two seconds | losing progress | a04f | changed: saved a few seconds after each checkpoint and each job that is done (`ABCOnlineGameMode::SaveSoon`), as before also every minute; the sign (ad8c) is open |
| 27 | Help box top left: ten words, the first time one can do something | keys | ad8c, a2f8 | changed |
| 28 | Short sounds that always mean the same: goal reached, new goal, money, stars, failed | what is happening | a04f | changed: goal reached a stamp, new goal two notes, money coins, failed as before. Open (ad8c): wanted and got away; hints and messages must not use the two notes |
| 29 | Wait or sleep until a time at one's own bed; nothing needs a certain hour without saying so | being too early | a021 | have in part: a job asks "Wait until eleven?" at its mark; a bed only knows "until morning" |

**Not borrowed**: buying property, gyms, stocks, planes, radio wheel, cell phone: they make nothing clearer in Grapevine.

**What gives way, by order of the owner's points**: the cell for 35 seconds (13), waiting for help for 45 seconds when alone (12), "waves" stay as the owner asked: police go on as long as they are after somebody, with pauses (15 is how one ends it).
