# What people said who played
The most important page of this project. A point is closed only when a person has played it again and says so; "the test passes" does not close it.

**The states on 31 December, 19:15 UTC**, against the third app (`9f36cb9162` with two patches) and the reports of the other Mac up to 19:10 UTC. Every point has exactly one of four words:

| Word | Meaning | Points 1 to 82 | E1 to E30 |
|---|---|---|---|
| **seen** | Proven in the running game. The check or the picture is named | 29 | 3 |
| **compiled** | In the third app, but nobody has looked | 42 | 21 |
| **written** | Only in the state after it (`next-app-4`), not compiled yet | 2 | 0 |
| **open** | Not solved, or only a person can say | 9 | 0 |

**"Seen" is not "closed".** A test has played the third app by pressing the real keys. **No person has played it yet.** "Third app, 19:10" means tried in the app itself; points without that were seen in an older state or in the editor. Pictures: `docs/unreal/shots/hands_1`, `hands_2` and `hands_3` on `main`.

### Look at these ten first in the third app
| | Points | What to do | It is right when |
|---|---|---|---|
| 1 | 54, 55 | Start a new game and watch the intro (step `intro`) | Both faces are lit and whole, nobody walks through the picture, it isn't dark for long, and one looks at Knuckles at the end |
| 2 | 1, 2, 56 | Look at the first minute and touch nothing | One short goal, one mark, a small map, and one knows where to go |
| 3 | 27, 33, 72 | Press E at Knuckles, a passer-by and a clerk (`talk`) | Each one answers and looks at you, one hears and reads it, nobody else talks into it, and a clerk offers "Shop" |
| 4 | 29, 50 | Play the bank to its end, then the job for Opal Reeves (`bank`, `job2`) | Every step has a mark, and both jobs end with "Job done" |
| 5 | 5, 16, 42 | Shoot at somebody close and at somebody far away (`shoot`) | They fall at once where the cross points, and the others are afraid |
| 6 | 4, 45, 71 | Drive at people of the crowd and at people who run away (`runover`) | Some are hit, nobody slides aside, and they lie within about 15 m |
| 7 | 59, 64 | Aim at somebody in the street (`mug`) | Hands up, the wallet falls, walking over it takes the money, and no coat is torn |
| 8 | 7, 77 | Put the hands up when the police come (`arrest`) | An officer comes, takes hold, and soon one can walk again |
| 9 | 3, 9, 10, 31 | Drive up and down Main Street (`BC.Sight.Watch 180`, `choose.sh`) | Nothing appears in view, and it shows close to 60 pictures a second |
| 10 | 19, 30, 57 | Listen: a talk, an engine, the street (`sound`) | Voices and engines are clear, and music comes only from a place |

## 1. Matthew, 30 December 2026, late evening, alone
Grapevine from `main`, Unreal 5.9 with `-game`, MacBook with M5 Max. Perhaps the import was not finished.

| | In their words | Who | State |
|---|---|---|---|
| 1 | "I didn't see a HUD. I had no idea how much ammo I had, what the controls were." | interface | **seen**: `hud`, third app, 19:10 (`hands_3/hud.jpg`): map, compass, health, money, gun with its bullets, one goal |
| 2 | "It felt like I didn't know what was happening." | interface | **open**: only a person can say |
| 3 | "It felt laggy, but maybe that was because I was loading multiple games at once." | speed | **open**: measured in the second app: 40 to 44 pictures a second at noon in Main Street. 60 are wanted |
| 4 | "When I tried running my car into someone, they suddenly moved out of the way and then one person clipped through my car." | movement | **seen**: `runover`, third app, 19:10: 20 of 24 hit, then 24 of 24. One of the crowd stayed a picture without a body, and one who ran got away. The mending comes later |
| 5 | "When I shot someone, nothing happened." | shooting | **seen**: `shoot`, third app, 19:10, twice: one shot, and they fall |
| 6 | "When I died, I think I went to a jail but I couldn't move" | law | **seen**: `shot`, third app, 19:10, twice: in front of the doctor's, and one can walk. For being arrested see 77 |
| 7 | "and then I had a dialogue tree that was impossible to get past and I couldn't do anything." | law | **seen**: `arrest`, third app, 19:10: handcuffs, and one is free again by oneself |
| 8 | "Lots more than this was broken. The whole game definitely felt janky in practically every place." | all | **open**: only a person can say |
| 9 | "Some cars rendered partly as single-color low polygon objects" | look | **compiled**: a car is hidden until it is whole |
| 10 | "a guy randomly popped into existence in my view at one point" | world | **compiled**: one rule for appearing, `BCSight.h`. To check: `BC.Sight.Watch 180` |
| 11 | "When I click things in the settings, the settings box blinks. Fix that" | interface | **compiled**: values change in place, and a page gets its size first |
| 12 | "The train is annoying. I feel like I constantly heard it" | sound | **compiled**: it whistles only for a player on the track and when it leaves, never beyond 900 m |
| 13 | "There are so many janky things in this that I am getting worried that we should abandon this game" | all | **open**: the measure for everything here |
| 14 | "I have no idea how the hotwiring is supposed to work"; "I think you should remove the hotwiring mechanic and make it much easier to hotwire cars" | driving | **compiled**: no wires any more: the engine starts by itself in 3 seconds. The test only took a car with a driver in it (`jack`) |
| 15 | "I shot someone up close and it still did nothing. The functionality for shooting is pretty bad" | shooting | **seen**: `ShootEveryone`, 11:20: every shot hits from 1 to 50 m, also from the hip |
| 16 | "there's no aiming dot" | shooting, interface | **seen**: a small cross while aiming (`hands_3/shoot.jpg`) |
| 17 | "There's no minimap or compass?" | interface | **seen**: `hud`, third app, 19:10 (`hands_3/hud.jpg`) |
| 18 | "There's a black screen when you scroll inside certain menus" | interface | **seen**: `hud`, third app, 19:10: the wheel turns in ten pages, and the paper of each stays |
| 19 | "I didn't hear the dialogue" | sound | **compiled**: 3,239 voices are in the first app. Nobody has listened yet |
| 20 | "It was super dark in one place when I entered the building?" | world, look | **compiled**: by the data no room is without light at noon |
| 21 | "Delete is not a button on Macs yet the controls say that you should use delete for certain things. In general, the controls should be more straightforward" | controls | **compiled**: E for everything around you, Esc is always back, about fifteen keys, no Delete |
| 22 | "some things appear and then don't go away, like the hotwire screen, sometimes" | interface | **compiled**: `hud` showed that a black screen, words and titles without an owner go away. The hotwire screen itself was not tried |
| 23 | "Music should not just be playing all the time" | sound | **compiled**: see 57 |
| 24 | "some benches are sitting the wrong way" | world | **compiled**: 161 benches turned |
| 25 | "It changed from full daylight to half daylight almost instantly" | light | **compiled**: the cause is not certain: a day takes 35 minutes now, and dusk comes slowly |
| 26 | "It's not clear what's enterable and what isn't enterable" | world, interface | **seen**: `street_door.jpg`: a door says its name and has its button. Whether that is so at every door was not tried |
| 27 | "Doors should have interact buttons so you know what's interactable and what isn't. Look up the controls for GTA-6 for inspiration [...] the controls on everything in this entire game are nonobvious, such as how to talk to people. I have no idea how to do that, and there's no HUD. [...] It's very difficult to do anything right now" | controls | **seen**: `hands_3/intro_4_play.jpg` and `job2_marks.jpg`: "E Talk" at a person and "E Get in" at a car. A passer-by answers, also the second time (`talk`, 18:36). The step `talk` still says no because of 82 |
| 28 | "The text should be more clearly drawn on the screen, and in some cases bigger" | interface | **compiled**: larger letters on a dark plate, to be judged on a Retina screen |
| 29 | "It's not clear what you're supposed to do. There's like a hundred missions but I have no idea how to find them or how to do them. These things should be much clearer." | jobs | **seen**: `bank`, third app, 19:10, 3 of 3, and `job2`: every step has its mark, to the end. Whether somebody new understands it only you can say |
| 30 | "There doesn't seem to be car noises?" | sound | **compiled**: engines are plain loops now, and louder. Nobody has listened yet |
| 31 | "I don't like how the rendering often makes it so that some things like lighting or people or objects just pop up or pop into view suddenly or change suddenly" | look, world, speed | **compiled**: part of it: distances for grass, small things and lamps. To check: `BC.Look.Jumps` |
| 32 | "You can't jump over the barbed wire?" (seen by contributor 2) | movement | **compiled**: over the fence in about a second |
| 33 | "I think all the dialogue is broken, not just when I died and went to jail" | talking | **seen**: the talks of both jobs (`bank`, `job2`) and with a passer-by (`talk`, 18:36) go to their end. The marshal answers with his back to you, see 82. Nobody has listened yet |
| 34 | "There's a kick-it-in button but my brother said it didn't do anything when he tried it" | doors | **compiled**: one or two kicks, each one heard, and no button where it can't work |
| 35 | "Mission markers for the main story and side missions need to be clearly delineated and how to do them or where they're located and what they are" | jobs | **compiled**: the marks on the map were seen (`hud_new_map.jpg`), the card that says how to do a job was not |
| 36 | "My brother said waypoints can be displayed kind of like Skyrim style" | jobs, interface | **seen**: `hud` and `bank`, third app, 19:10: compass, both maps and the mark in the street name the same place. For the route see 70 |
| 37 | "The menu screen has a bunch of button that go off the bottom of the screen that aren't visible initially but you can click them?" | interface | **compiled**: seven lines, the rest under More; the fit was only calculated |
| 38 | "The saxaphone and dice minigames make no sense as a thing that just appears on the main menu. I'm not saying they shouldn't be in the game at all but wth are they doing in the main menu when you press escape? Why do you even have a saxaphone on you"; "\"Write a poem\" and \"go fishing\" should also not be in the direct main menu" | interface | **compiled**: all four are gone from the menu |
| 39 | "The lights were on in the bar and then [contributor 2] entered and he said the lights turned off" | light, world | **compiled**: the cause is not proven: no lamp goes out while somebody is inside |
| 40 | "Don't just remove the saxaphone and dice. Extrapolate what I meant" | all | **compiled**: 18 things switched off or changed, see `makes-sense.md` |
| 41 | "The cars don't seem to have headlights when driving? Maybe I just didn't turn it on. But it should be on by default at night" | driving | **compiled**: they come on by themselves in the dark |
| 42 | "The controls for shooting should be intuitive and look good." | shooting | **compiled**: that shots hit is proven (5, 15). Whether it feels and looks good is not |
| 43 | "HUD is super important, including tracking missions with compass and minimap"; "mission waypoint is also very important" (contributor 2) | interface, jobs | **seen**: see 17 and 36 |
| 44 | "The townspeople and everyone in the game technically should act like a ragdoll when hit with a car or something, with ragdoll physics, like real people and like what happens in the latest GTA games" | bodies | **seen**: `runover` (`run_over_90.jpg`, `hands_2/app2_run_over.jpg`): people are thrown over the hood and fall loosely. For how far see 71 |
| 45 | "People magically run away when you drive near them, it should be more like GTA where it's possible to hit even if they are running away" (contributor 2) | movement | **seen**: `runover`, third app, 19:10: 2 of 3 who ran away were hit, then 3 of 3 |
| 46 | "people didn't get hit with bullets either" (contributor 2) | shooting | **seen**: see 5 |
| 47 | "The fire animation was really bad and can be improved greatly." | look | **compiled**: new flames, smoke and burnt paint. Only calculated pictures so far |
| 48 | "My car caught on fire when someone was shooting at me. It caught on fire pretty quickly too which seemed weird." | driving | **compiled**: a car takes longer to burn |
| 49 | "I don't know why that person was randomly shooting at me either." | police | **compiled**: only against somebody who shoots at people, after a call and three seconds |
| 50 | "In general, everything just needs to be clearer: how to do the missions, how to initiate them, what to do on the missions, what's happening, etc. Don't make instructions wordy [...] it should have GTA-level clarity in what to do for missions. Nothing needs to be long sentences or elaborations." | jobs, words, interface | **seen**: `bank` and `job2`, third app, 19:10 (`hands_3/job2_marks.jpg`): two jobs with one short goal and marks. The other jobs were not seen, and whether it is clear only you can say |
| 51 | "Borrow a bunch of general mechanics from GTA where the game is currently lacking clarity or ease of play" | all | **open**: 29 of them are listed in `GTA.md` |
| 52 | "Playing the game should feel extremely simple and intuitive in general, at basically every point" | all | **open**: only a person can say |
| 53 | "make sure nothing clips through anything" | bodies, houses, cars | **open**: 42 known places in the town are left, 900 before, by calculation. For people and cars see 63, 64 and 66 |
| 54 | "cutscenes clearly show the characters or scene as they are meant to be seen. The current intro cut scene is super wack in this respect, and in other respects. Make it simple and better and less like slop." | scenes | **seen**: `intro`, third app, 19:10 (`hands_3/intro_1.jpg`, `app3_bonnie.jpg`, `intro_3.jpg`): three pictures, both faces in the light. What is still wrong: 81 |
| 55 | "The intro cutscene made no sense at all" (contributor 2) | scenes | **seen**: see 54. Whether it makes sense now only you can say |
| 56 | "I just saw a HUD preview and it looked pretty wordy and not as intuitive as I'd like. I want everything to be as simple and intuitive as possible. Take that very seriously." | interface | **seen**: `hud_new_street.jpg`: one short goal, one button, no list. Whether it is simple enough only you can say |
| 57 | "Music is something that needs to be played from realistic places, like stores or cars, not just all the time" (contributor 2) | sound | **compiled**: no music without a place it comes from, except on the first page and in scenes |
| 58 | "we need better music as well. It doesn't need to all be ragtime either" (contributor 2) | sound | **compiled**: fourteen new records, eight of them blues. Nobody has listened yet |
| 59 | "Will robbing people be intuitive or have you not planned that yet?" | robbing | **seen**: `mug` and `rob`, third app, 19:10: hands up, the wallet drops; the store gives its money |
| 60 | "I'm so worried about game mechanics that aren't intuitive. EVERYTHING should be intuitive and just work naturally and seamlessly. I am also worried about parts of the game that are way too wordy" | all | **open**: only a person can say. Lists: `INTUITIVE.md`, `WORDS.md` |
| 61 | "Make sure the sentences are not being made shorter by simply making them choppier and less natural writing. They should be clear sentences. Just not very wordy" | words | **compiled**: whole lines are back where the talks jumped. The last ones come with the third state |
| 62 | "Keep working at least until noon today (in ~11 hours). I want to wake up to something pretty good" | all | **open**: the night isn't over |

### Seen in the pictures and tests of `next-app-1`, reported by no person
| | What one sees | Who | State |
|---|---|---|---|
| 63 | The skirt of a walking woman is drawn out into stripes between her legs (`app1_mug.jpg`) | clothes | **compiled**: new skirts. In the new models 28 torn edges are left of 168 |
| 64 | A coat tears dark under the arms when the hands go up (`app1_mug.jpg`) | clothes | **compiled**: new coats in the second state. The third has better ones again |
| 65 | Faces in the shade are nearly black (`app1_mug.jpg`, `app1_rob.jpg`) | light | **compiled**: more light on faces |
| 66 | After loading, a red car stands on the porch of the General Store, across the railing (`app1_car_on_porch.jpg`) | cars | **compiled**: the car on the porch was put there by the test itself. A car comes back only where there is room |
| 67 | The sky has a wall: gray clouds on the left, dark blue on the right, a sharp edge from top to bottom (`sky_wall.jpg`) | sky | **compiled**: no fronts in Grapevine. The pictures of the third app show no wall, but none looks from the east end of Main Street |
| 68 | Shot down, the whole picture is red, "That morning" lies over it, and one cries "Somebody help me up!" though one is alone (`app1_that_morning.jpg`) | interface, police | **compiled**: no title, and nobody calls for help when alone |
| 69 | Two clerks stand behind one counter (`app1_rob.jpg`) | people | **seen**: `hands_2/app2_store.jpg`: one clerk behind the counter |
| 70 | The yellow route went a long way out of town, though the goal was 45 yards away (`hud_new_route_wrong.jpg`) | interface | **compiled**: the route is at most twice as long as the straight way |
| 71 | Somebody hit by a car at 90 km/h flies 34 to 48 m, and most do not come to rest | bodies | **seen**: `runover`, 15:46: nobody lies further than 20 m |
| 72 | While Knuckles tells the job, E at somebody else makes them talk too | talking | **compiled**: nobody talks into the talk of a job. No test has tried it by itself |
| 73 | The picture in the store is badly blurred (`app1_rob.jpg`) | picture | **compiled**: a third of the blur |
| 74 | Bent metal of a wrecked car is torn into black and white stripes | cars | **compiled**: bent metal goes one way |
| 75 | A written cry has holes: "Where...the children? Get...children inside!" It is meant as deafness after a shot and reads like a fault (`app1_shoot.jpg`) | words | **compiled**: subtitles are always whole |
| 76 | Main Street was nearly empty at 9:15 in the morning | people | **seen**: `hands_3/intro_4_play.jpg`: people and cars in the street as one begins to play |
| 77 | Whoever puts the hands up is mostly not arrested by anybody: after 15 s one is only moved, and the police often need longer to come | police | **seen**: `arrest`, third app, 19:10: handcuffs after 13 and 18 s. No picture shows yet whether the officer takes your arm |
| 78 | Stars went out 0.4 s after they came when no officer had seen one yet, so nobody chased a robber | police | **seen**: `bank`, third app, 19:10: the police come and can be shaken off, three times |
| 79 | A button pressed while a page is still closing does nothing until it is pressed again (seen when aiming at the guard) | controls | **compiled**: the mending is in the third app. A test cannot prove it: somebody has to hold a real button while a page closes |
| 80 | Bonnie, Kelly and Hamer have no body in the second app and in the third state: only a hat stands in the street (18:16) | people | **seen**: `hands_3/app3_bonnie.jpg`: Bonnie is whole in the third app. Kelly and Hamer are whole by the count of their files. All ten in one picture are still missing |
| 81 | In the first scene a stranger stands behind Bonnie, somebody in the street calls into it, and the title is missing (`hands_3/app3_bonnie.jpg`, `intro_1.jpg`) | scenes | **written**: nobody of the street in the picture, and the title over the first one (`next-app-4`) |
| 82 | The marshal answers with his back to you (`talk`, 19:10) | talking | **written**: he turns round (`next-app-4`) |

**What people liked, and what must stay as it is:** "The trees look pretty good. Good job." (Matthew, the older trees of the demo, from `main`.) Their colour, light, density and models are kept; the eight new ones come between them and replace none.

**Until these are closed: no new features, no new missions, no new places.**

**The goal is smaller now: Grapevine only, and only four things: walking, shooting, driving and the bank must feel right to a person.** The rest of the map, the story, the side jobs, horses, trees and more voices wait until Matthew has played that and wants to go on.

## 2. Expected, not yet confirmed by a person
Read from the code of `next` on 31 December: places where somebody who doesn't know the game probably gets no answer, a wrong one or a late one. Worst first. The middle columns describe the game before it was mended. The times come from the code and were not measured.

**State** uses the same four words as above. Whoever changes something changes this column too.

| | What they do | What they see and hear | What is wrong | Cause | Who | State |
|---|---|---|---|---|---|---|
| E1 | Is put in jail | 1 s: a page, mouse pointer, no walking. 5 s: "Ten black fingers on a card". 20 s: still that page | For the first 6.5 seconds the page has one answer only: pay the fine. It is at least about $50, and a new player has $12. Every press gives "That isn't enough money" | `BCLawView.cpp:92`, `BCLawCustody.cpp:397` | law | **seen**: `arrest`, 17:20: no page, handcuffs, and free again |
| E2 | Stays in the cell | The page lies over the cell the whole time (about 50 to 100 seconds) | An open question blocks walking and looking. Nothing says that they get out by themselves when "Time left" ends | `BCUISubsystem.cpp:1373`, `BCLawView.cpp:211` | law, interface | **compiled**: the list of the cell opens only from the menu, and the screen counts the seconds |
| E3 | Presses Esc to get rid of the question | 1 s: gone. 20 s: the same question is back | Every question that isn't answered opens again after 20 seconds and takes the keys away again | `BCUISubsystem.cpp:1339` | interface | **compiled**: a question that was put away stays away; the line of the task says how to get it back |
| E4 | Offers the jailer a bribe with $12 | Nothing, no word and no sound | The answer for "not enough money" is missing, and the 15 seconds until the next try are not mentioned either | `BCLawCustody.cpp:581` | law | **compiled** |
| E5 | Is shot down, alone | 1 s: lies there, a ring runs. 5 s and 20 s: the same | 45 seconds with nobody who could help. The way out (hold [E]) is one line of text below the ring | `BCCharacterSettings.h:31`, `SBCHud.cpp:367` | law | **compiled**: 10 seconds when nobody can help |
| E6 | Dies | 1 s: it gets dark. 4 s: wakes up in front of the Dallas hospital | 1.6 km from Main Street, on foot, without a word about how to get back | `BCPartyComponent.cpp:499` | law | **seen**: `shot`, in front of the doctor's in Grapevine |
| E7 | Presses keys at once | 1 s: "Knuckles Doyle has a plan". 20 s: "The Ford at the curb is yours" | The two hints about the job come first and hold back the rest. The keys for walking come only after 4 seconds of standing still, and the keys for the gun come last of all | `BCUIFirstSteps.cpp:319`, `BCUIFirstSteps.cpp:183`, `BCUIFirstSteps.cpp:239` | texts | **compiled**: the keys stand in a list at the side, one line says what to do now, and the hint for the gun comes first |
| E8 | Draws the gun in the noise of the street | 5 s: maybe the hint with the keys, mostly not | Hints wait for any message, any line of a scene and any other hint. In trouble, when they are needed, they don't come | `BCUIFirstSteps.cpp:100` | texts | **compiled**: the hint for the gun no longer waits for anything |
| E9 | Starts the game a second time | Only the hints about the job, none about the keys | Hints are remembered on the computer, not in the game. Whoever missed them the first time never sees them again | `BCUISubsystem.cpp:1577` | interface | **compiled**: the list of keys stays until each has been used |
| E10 | Looks for the ammunition | The gun and the number are gone 3 seconds after the start | With the gun put away, the display hides both, and nothing says so | `BCUISubsystem.cpp:1968` | interface | **compiled**: gun and number always stay; hiding them is a setting, off at the start |
| E11 | Shoots a passer-by once | 1 s: a short jerk. 5 s: they run away as if nothing had hit them | One shot of the revolver takes 40 of 100. Close by, the clip for being hit is skipped and only the small jerk of the body is left | `BCWeaponTypes.cpp:69`, `BCNPCCharacter.cpp:918` | shooting | **seen**: `shoot`, one shot, and they fall |
| E12 | Presses G, 2, 3 or 4 at the start | Nothing, no word and no sound | There is only one gun and nothing to throw yet, but the game doesn't say so. The keys seem dead | `BCPlayerController.cpp:910`, `BCPlayerController.cpp:998` | interface | **compiled**: these keys say why nothing happens |
| E13 | Follows somebody who runs away | 5 to 20 s: they reach a door and are gone | Whoever flees disappears at the door as soon as the danger is 12 metres away, also while the player is looking. Belongs to point 10 | `BCBrainComponent.cpp:1139` | world | **compiled**: nobody disappears while the player can see them |
| E14 | Runs somebody over in front of others | 5 s: the others walk on | Only the person who is hit hears of it. Bystanders get no fright unless somebody dies or the car crashes | `BCPerceptionSubsystem.cpp:404` | movement | **compiled** |
| E15 | Walks down the street with a gun in the hand | 1 s: some run. 5 s: often no word from anybody | A person says something in 4 of 10 cases, and only one voice within 14 metres and 1.6 seconds may speak | `BCPerceptionSubsystem.cpp:591`, `BCPerceptionSubsystem.cpp:1039` | shooting | **compiled**: everybody who sees a gun being drawn reacts at once |
| E16 | Draws the gun beside the marshal | 1 s: nothing. Some seconds later: "Put that gun away!" | His greeting leaves out everybody with a gun, and the police first have to "recognise" the armed person. He should react at once | `BCMarshalSubsystem.cpp:180`, `BCLawSubsystem.cpp:1073` | law | **compiled**: he speaks within a tenth of a second, with three different lines |
| E17 | Presses U | 1 s: hands up, no walking, no shooting. 20 s: the same | Nothing on the screen says that they have surrendered or that U ends it. Looks like a frozen game | `BCPlayerController.cpp:1013`, no text for it in `SBCHud.cpp` | texts | **compiled**: U is off until somebody turns the extra keys on; hands up is in the menu while the police look for you, and Space takes them down |
| E18 | Presses 1, or scrolls with a second gun | 1 s: the gun is out, people run | Choosing a gun also draws it. Two fingers on a trackpad scroll by accident, if "with a mouse" was chosen | `BCCombatComponent.cpp:840`, `BCPlayerController.cpp:972` | shooting | **compiled**: the wheel no longer draws a gun; 1 to 4 still do, on purpose |
| E21 | A job fails, presses Esc | The page stays | Esc does nothing on this page. Only its own buttons help | `BCUISubsystem.cpp:1347` | interface | **compiled**: Esc marks "Stop this job", a second Esc stops it. Alone, "Try again" also hung here, because the paused game never counted the answer |
| E25 | Runs away after a crime | 20 s: "No police are near you now, but more are on the way" | The next group comes after about 30 seconds and it goes on until they are out of sight. How to end it is said once and never again | `BCLawDirector.cpp:628`, `BCUIFirstSteps.cpp:94` | law, interface | **compiled**: one line on the screen says how to get away, as long as it lasts |
| E27 | Leaves a question open and thinks | The street goes on, a car or the police can come | The game stops for every page except a question. Somebody who reads can be shot | `BCUISubsystem.cpp:1428` | interface | **compiled**: alone, the game stands still behind a question of a job. An arrest and a talk go on |
| E28 | Is moved to jail, hospital or another place | 1 s: a black screen. 5 s: maybe still black | While the ground loads there is no picture, no word and no sound | `BCPlayerController.cpp:631` | speed, interface | **compiled**: after half a second a line says that the place is still loading. No sound yet |
| E29 | Is given a job while driving or with the gun out | A message for about 8 seconds, then nothing | The offer is told once and then can be found only with Esc. After that somebody seems to have no job | `BCUISubsystem.cpp:1049` | interface | **compiled**: while no task is going on, one line keeps saying where Knuckles is |
| E30 | Does nothing for a minute | 20 s: one hint. 60 s: maybe one more | Ideas come at least 45 seconds apart, and only if no job, no message and no police are there | `BCUIFirstSteps.cpp:341` | texts | **compiled**: the same line, and no hint sends anybody to Dallas before the bank is done |

Struck on 31 December, because they lie outside of the smaller goal: E19 (keys for the view and the ears), E20 (buttons that nobody handles), E22 (buying with a gun in the hand), E23 (the wires of a stolen car; `BCMinigames` belongs to contributor 2), E24 (deep water), E26 (walking away from a talk). They come back when the goal grows.

## Matthew, 31 December 2026, 13:20 in Hawaii, alone, the first person to play `play` = `5ba1846d92`
MacBook with M5 Max, Unreal 5.9, installed with "Get the game". Word for word. All **open**. The game had passed every check on the other Mac (5.8.2).

**How to read these points (Matthew, 31 December, about our first mend for M13): "only addresses the narrow thing I said. I said something broader. Extrapolate."** Every sentence is an example of a kind of fault. Before anybody mends one: name the principle behind it, look for every other place in the game where the same principle is broken, mend the principle, and leave a check that finds the next case. A mend that only makes the example go away is not a mend.

| Point | The principle behind it |
|---|---|
| M2, M3, M4 | Nothing one sees or stands on may ever be missing, and the game says so to us, never to the player |
| M5, M14 | Nobody and nothing changes place, pose or speed from one picture to the next: everything has a beginning, a way and an end |
| M6, M7 | Every camera shows what it is there to show, on every shape of screen |
| M8, M9, M12, M15 | What happens is heard, as loud as it is important, from where it happens, and every change of the sound ends again |
| M11 | Whatever comes into sight has been there already, at rest and finished |
| M13 | The player decides, the game offers: everything in reach can be done from where one stands |
| M10 | Whoever waits knows for what and how long, and nobody has to wait for hours |

| | In their words | Who |
|---|---|---|
| M1 | "The game was very laggy even with an M5 Max." | performance |
| M2 | "A man was sitting on a bench that didn't render." | world |
| M3 | "The sky was displaying text about a skydome rather than rendering." | environment, 5.9 |
| M4 | "At one point all the buildings disappeared and I fell through the floor." | world, 5.9 |
| M5 | "The people didn't move naturally." | animation |
| M6 | "The intro scene was kind of messed up, with the camera pointed subtly in the wrong direction" | director |
| M7 | "the start screen looked like there was something obstructing the camera" | director, interface |
| M8 | "I didn't hear some people after I tried talking to them." | voices |
| M9 | "The voices were at different volumes I think?" | voices |
| M10 | The installation took hours; a window of Unreal looked like last night's game, so it was closed; the second start said "1 to 1 1/2 hours" again | installation |
| M11 | "The cars would constantly bounce as they pop into the screen and become rendered." | cars |
| M12 | "I hopped in a police car and then all noises became quiet, and this persisted even after I left the car." | sound |
| M13 | "Sometimes when there were multiple actions available, such as searching someone or picking up their weapon, it was difficult to select one rather than the other and I had to walk around and find a precise location" | interface |
| M14 | "I felt the animation for taking a car was very bad, it's like I just teleport into the car." | cars, animation |
| M15 | "It seemed like there were very few people saying things out loud that I could hear even as I was going around the town shooting people." | people, voices |
| M16 | "This was all after I turned graphics down, which helped with the lag problem, but a lot of other basic problems remained." | performance: M1 |
| M17 | "During the second cutscene, the game just totally crashed." (released version) | **open, cause not known**; check `scenes`; the log of the owner would decide |
| M18 | "I was stuck at some sort of loading screen showing a checkered ground and a sky with text rather than sky." | engine: a waiting picture instead, the older game never starts by itself (written) |
| M19 | "The cutscene had one guy who spoke very quietly, so you couldn't hear him." | voices: scenes and job talks equally loud (written) |
| M20 | "The murmurs sound bad." | voices: no murmurs any more (written) |
| M21 | "Crashes should make a crash noise" | cars, sound: the noise follows the blow, not the damage (contributor 2's cloud agent) |
| M22 | "Jail was completely broken." Stood on a box in the cell and could not move; still had the gun; was shot inside the cell; released into a closed yard with officers at the gate; died there, back in jail without buildings, fell through the floor, then Dallas with 3 stars for an escape | law: in the small game no way leads into a cell any more. **Which version they played is not certain** |
| M23 | "I don't want the town to ever be partially loaded with the buildings not there even while i can still walk around and then fall through the floor. I don't want the loading to be jank. I still saw bouncing cars last time I played" | **rule for every map: nobody moves in a world that is not whole, and loading is never seen**; one place in the code decides; check `whole` |

M13: the owner has seen the three pictures of the new choice between actions and said "Yes, like this" (written, not compiled).

## Before anybody gets into a cell again (M22)
The small game has no cell: an arrest ends after a few seconds in the street before the little jail, a death before City Drug (`FBCLawCustody::SendHome`, `UBCPartyComponent::Respawn`; check: `check_next.sh nojail`). The large map still has cells and the prison farm. It is not opened to a player before each of these is true, and a check says so for every station on it:
1. They stand on the floor of the cell, or sit on a bed of their own; never on a thing, and never in a wall.
2. They can walk at least two metres from there. Nothing but the handcuffs takes the keys away.
3. No gun and nothing to throw. The screen says once, in one sentence, that the police have them, and where they get them back.
4. Nobody shoots into a cell or out of one, and nobody who is in a cell is arrested.
5. It always ends by itself, and how long it takes stands on the screen.
6. Let go means: in the street before the front door, with no fence and no closed gate between them and the town, without stars, and no officer does anything to them for 20 seconds. Never in the yard.
7. Whoever dies in the cell, in the yard or in handcuffs is not in jail any more, does not count as escaped, and wakes up at the doctor's in the same town.
8. Ground and walls are there before the screen gets light: in the cell, at the doctor's and in the street.
9. The partner waits at the front door. Nobody is taken to a town where they have never been.
10. All of this also after saving and loading at every one of these moments, and with a saved game of an older version.
