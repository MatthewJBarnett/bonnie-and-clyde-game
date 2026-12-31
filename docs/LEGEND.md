# Word gets round
The core mechanic. **Information is a real thing**: every fact sits somewhere (a head, a drawer, a printing press), travels by something real, and can be late, wrong, cut, stolen or forged. **The Legend** is what grows out of it: who people believe you are. **Hamer** reads both.
Written, not compiled. Checked with the project lint and against stand-in engine headers (typing and types, not engine behaviour); nobody has played it. `docs/RIPPLES.md` is the other half: what really followed.

> *You rob the bank at Gibsland. The wire out of town is down, because you saw to it, so a deputy drives to Dallas with a slip of paper. You drive faster. In Dallas you buy a hat from a man who looks you in the eye and hopes that you will come again. At six next morning the paper is out, and he remembers the hat.*

## Three layers, kept apart
| Layer | Holds | Interface (`BCCore/Public/Interfaces`) | Saved as |
|---|---|---|---|
| **The record** | what happened | `BCRecordInterface.h` | `record` |
| **The word** | who has learned what, from whom, when | `BCWordInterface.h` | `legend` |
| **The legend** | what people make of it | `BCLegendInterface.h` | `legend` |

**The rule for every module:** nobody acts on the record or on a player's stars as if they knew. Ask the word: does *this office*, *this town* know? Missions may still start a pursuit (`SetHeat`): the local office then gets a warrant on paper.

## The record of deeds
`IBCRecordInterface::Get(this)`, server only.
| Field | |
|---|---|
| `Id` | counts up from 1, never used twice, the same after loading; also the id of the fact in BCLife |
| `Deed`, `Detail`, `How` | `EBCDeed`; a more exact word; `door con dark wages notes` |
| `Doers` | cast ids, the first one did it |
| `Victim`, `Dead` | resident id; the names of everybody who died of it. Nobody dies without a name: strangers get one, and a line about them, from `names.js` |
| `Cents`, `Things` | taken or given; objects `{Id, Mark, Count, Cents, From, To}`, a stolen car with its plate |
| `Place`, `Town`, `Position`, `Hours`, `Mission` | where and when (total game hours) |

`OnDeed(Id, bNew)` and the event `BC.Event.Life.Deed` tell of new and grown deeds. `WriteDeed`, `WriteThing`, `WriteHow` add what no event tells. Beyond 45, small deeds are dropped, beyond 80 old robberies too; those with somebody dead, an object or a mission, never.

## How word travels
A **note** is one piece of paper or one thing people repeat: what, where, when, whom it names, the look, who says so. It has a list of holders. The holders are nodes (`word.js`): five sheriff's or police offices, four papers, the radio, the talk of five towns, and Hamer.
| By | Speed | Can be stopped |
|---|---|---|
| Witness to telephone | on foot, as before (`BCLaw`) | silence them, cut the box, get there first |
| Local call | 3 minutes | cut the box |
| Long distance, by operator | 15 minutes; small exchanges sleep from 22 to 7 | cut the pole; the pole can be **listened to** |
| Teletype | Dallas and Joplin only, at any hour | cut the pole |
| Telegram | about an hour, 7 to 21 | cut the pole |
| A man in a county car | 12 m/s on the real road, and he is really there | stop him, and the office hears nothing until tomorrow |
| Mail | leaves at 8, arrives at 12. **Photographs and fingerprints only travel this way** | take the page from the desk before 8 |
| Newspaper | 6:00, if the editor had it by 2:00 | |
| Radio | 7, 12, 18, 22, once the station has it | |
| Talk | a day from one town to the next | |
| Wanted posters | printed 2 h after the paper reaches an office, hung from 7:00 to 20:00 at the office, bank, station and shops | the town has read one after 8 h |

- **Wanted posters** say what *that office* believes: its mistakes, its wrong man, a photograph only where the photograph has arrived, a reward by how grave it thinks the matter is, and a pencil line from the public. From 2 stars, two people an office. Torn down, a wall stays bare for two days; the town learns the name only when a sheet has hung for 8 hours, so tearing all of them keeps a town ignorant. Whoever sees it may shout.
- **A courier** drives where no wire works: one county car, one pouch. Block the road, get out and raise a gun at him for two seconds, and he gives up. Keep the pouch (it comes by mail a day later), write another car into it, or wish him a good road.
- **Behind a fence**, from 15:00 to 18:30, somebody skips rope to what the town thinks of you, or to your last bank. Only the voice; no child is ever there.
- An office wires everybody from 2.5 stars, tells its neighbour from 1.5, and keeps the rest. When a line is mended, what was waiting goes at once.
- Each step may get a detail wrong (2 to 30%): one digit of a plate, another car, no colour. **A copy with a mistake is a paper of its own**, so Joplin may look for a Plymouth while Dallas has it right.
- A mask or a strange face means a description, not a name; the name comes from the drawer, a photograph, or how well the face is known. An office may settle on **the wrong man**.
- Nobody saw it? It is found all the same: a till emptied at night when the shop opens, a body within hours.
- **An arrest** (`Book`) puts photograph, prints, what was found and what was said into that office. Prints undo a false name wherever the card already lies. What a prisoner says is believed until two men have gone to look; then a lie is marked as one.

**What no longer happens by magic:** the alarm bell named the robbers; every officer of a state knew at once; reinforcements, roadblocks and Hamer knew where you were; papers and radio printed what nobody had told them; strangers recognised you in towns that had not heard; "Hamer is waiting for you" on the screen; markers on callers streets away; the dispatcher in your ear without a car or a policeman near.

## What players can do about it
| | How |
|---|---|
| Outrun it | with the line cut a Ford at 22 m/s beats every message to every town; by day with the lines whole it beats none |
| Cut or listen | terminal box, pole ("Clip on and listen": stay there, and you hear what goes over it) |
| Send them elsewhere | any telephone, "Ring the sheriff with a story". Believed 75% the first time, half as much after each lie found out, office by office |
| Read what they know | **the desk** in the five offices, 2.5 s; whoever sees it may shout |
| Take, change, plant | on the same desk. A page is missed after about a day, and copies are asked for |
| Change what they look for | mask, clothes, car, plates |
| Learn why | journal, "How they knew": the way of the note from the eyes that saw to the desk, step by step |

**The investigator's desk** holds only what that office has learned: statements in the witnesses' words, bulletins, booking photographs, the wrong man with his alibi, a question mark at a house somebody wondered about. After reading, the pages are in everybody's journal and the pins on everybody's map for three days, as they were at that hour. Hamer's notebook lies in the room he has taken; a friend in that town will mention a quiet man who asks what people drive.

## The legend
Three numbers, never shown. Players learn them from people.
| | Grows by | Fades | Does |
|---|---|---|---|
| **Name** 0 to 100 | talk | half in 60 days; a song keeps 20 | everybody has an opinion, the reward is worth a call |
| **Heart** -100 to 100 | how the stories feel | half in 90 days | doors and hiding places, prices ±10%, frightened clerks |
| **Face** 0 to 100 | being named, print, jail, a photograph | half in 45 days; a photograph keeps 40 | recognised on sight |

**A story** is born when a town hears of a deed. It is seen, printed after 18 hours, retold after 3 days, told a county further on after 8, and sung after 20 if it was big. Sums and gangs grow. From the third step it **bends towards what people believe already**: a hero paid for the bread, a butcher took the medicine money. Elsewhere three in ten have it the wrong way round: broad daylight for a burglary, wages stolen that were paid. At home they know better.
- It names what you did: front door, con, at night, wages paid, notes burned (`bk_*`, `kb_paid`). The Boise City banker's forty thousand dollars are the first thing people hear about that job, until you write to the paper.
- **Others do things too** (`docs/MINDS.md`). The true count and the dead are the crew's alone. A story about somebody else's robbery carries his name, right or wrong; only when people blame *you* for it does it touch your legend. A resident who goes to jail, moves away or comes home leaves an empty chair, a stranger at the till, and a few lines in the paper.
- **The dead.** A killing is never told kindly and always has the name in it. Each one lowers the best heart you can ever have by 15, for good. The songs about it are not songs one would want. The journal page "What they say, and what happened" puts the rumours beside the true count and the names.

| They think you are | You get | It costs |
|---|---|---|
| nobody | peace | no help |
| a ghost: deeds without a name | no face, calm clerks | no help; Hamer still sees one careful hand |
| famous | recognition, a table with your name on it | everybody knows your face |
| a hero | strangers hide you, warnings, low prices | everybody knows your face, and one death spoils it |
| a butcher | fear | guards shoot first, towns telephone, nobody opens |

**Shaping it.** During a robbery: "Tell them that we were civil" to somebody at gunpoint; leave your name; leave a hat of the Satterlees' (the other gang, invented; works 90, 60, 30%). At a newspaper, station or hotel: write. Your verses, a denial (80% when true, 35% when not, and then it hurts), a claim, twenty dollars for the family of somebody dead, a farewell (fades three times as fast). One letter in three days, and the envelope goes to the police. Loud names are also blamed for what the Satterlees do, never for a death.

**One Last Look.** After a robbery, when nobody is after you: the place as it stands, the crew where they stood, through the eyes of up to four people who saw them, each with what they will say. The worst comes last. It is local, moves nothing, and stops at once if there is trouble.

**Read it from:** papers, radio, what strangers say, the ballad (`GetBallad`), skipping rhymes over a fence (no child is ever shown), posters, cards in shop windows, prices.

## Hamer
Hired in February 1934, or once somebody has forced the matter. He reads what lies in Dallas and wherever he sleeps, and counts towns, time of day, cars and beds. Each new entry makes the old ones older. When he is sure enough, or after two weeks without a better idea, he takes a room and **sits three days in one town at one time of day**. Men and cars exist only if you come near; the decision does not wait for you. There is always a warning in time to turn round.
- **Counterplay:** do something else, at another hour, in another car. Show yourself in Joplin and strike in Dallas: he has sat for nothing, and trusts his arithmetic less. False papers mislead him like anybody.
- **He is never harmless:** quiet work without a name counts a third. About heroes he is lied to; about butchers he need not ask.

## Six players
- The gang has one legend; each member has a line in it ("It was Nelson who had the sack"). Strangers go by half of each.
- Names and dead go to whoever did it. The others in the same job carry 40% of the bad feeling, the gang 40% when one member acted alone. Whoever was not there gets nothing.
- Nobody can write, sign or lie in another player's name. A prisoner can: that is the point of a prisoner.
- A desk read by one is read by all. One robbery, one mark left behind.

## The first hour
A store hold-up. Somebody runs for the telephone, and the box on the back wall can be cut. Afterwards one last look: she read the plate. Next morning the paper has the plate too. In the next town the barber has heard that there were three of you. That is the whole system once, without a word of explanation.

## Missions and flags
Missions pay fame and sympathy into the legend. It sets, for any mission, line or ending to read: `legend_hero legend_butcher legend_famous legend_ghost`, `legend_fading` (once famous, now below 25), `legend_no_face` (neither Clyde nor Bonnie has a picture going round), `legend_letter_verse _deny _claim _widow _farewell`. Nothing changes the calendar. No story mission depends on any of these; `docs/STORY_SECRET.md` keeps its own conditions, and burning the negatives (`st_burned_negatives`) already lets their faces fade.

## Abuse and failure
| | |
|---|---|
| Rob, give a little back, be loved | gifts are small, the dead are permanent, a hero is known on sight |
| Lie on every telephone | trust halves for each lie found out |
| Cut every line | sabotage is a crime, the lineman comes in a day and a half, a car drives anyway |
| Steal every page | they notice and ask for copies |
| Wait it out | works for weeks; Hamer keeps his files, and songs keep a name |
| One player ruins it for all | see "Six players" |
| No `legend.json` | nothing of this runs; the old simple courts of BCLaw take over |

## Files
`BCLife`: `BCRecordComponent`, `BCWord`, `BCLegend`, `BCLegendBook`, `BCLegendStateComponent`, `BCLegendPlayerComponent`, `BCLegendLook`, `BCLegendPoster`, `BCLegendDev`. `BCLaw`: `BCLawHunter` rewritten, reports, sight, dispatch and courts changed. Texts and all numbers: `src/content/legend` (`node src/content/legend/_check.mjs`), exported as `legend.json`.
**Console:** `BC.Legend show | word | table | why | song | rhyme | posters | courier | days <n> | play <showman|butcher|ghost>`.
**Cost** (estimates): once a second over at most 40 notes and 18 stories; one car when a messenger is near, at most a few posters within 90 m, 640 x 896 each. Joining 3 to 6 KB, then under 20 B/s. Save late in the game: word and legend 8 to 13 KB, record 4 to 10 KB, for an aim of 8 KB each. Small things are forgotten first: a lamp at odd hours after a week, a till after a fortnight, a killing after a season; photographs and prints stay.

## What the simulation shows
`node tools/legend-sim.mjs`. It uses the same `rules.js`, and fails when `BCLawHunter.cpp` has other numbers. It is a model of the rules, not of the game: how often players meet witnesses or heed a warning is assumed.

`node tools/pressroom.mjs [--read=40] [--kind=rumor]` puts newspapers, radio news, rumors, songs, posters, police files and letters together as the game does, for 120 made-up courses, and gossip, small talk, life stories, ripples, prices and pins for 330 samples, and looks for broken sentences. In a text, `[is|are]` or `[he|she|they]` is chosen for those who did it, `<he|she|they>` for the victim; `{place}` brings its own article, with exceptions in `said` (word.js).
- By day the wire beats a car on all 20 roads between offices; at night the car wins on 18; with the line cut on all 20.
- Recognised in the next town: careless crew 94%, average crew 49%, careful crew 3%. Of the times the average crew is recognised, 97% have a cause it can name: its face (59%) or its car (39%). The rest is a wrong or thin paper that fitted by chance.
- After 813 days: showman hero, butcher butcher, ghost ghost, random mostly famous, quiet thief a small hero or nobody. Jailed by Hamer: ghost 0.4 times, creature of habit 6.7, the same player who changes habits after meeting him 2.5.

## Check when compiling
- `BCLegendPoster.cpp`: `FCanvasTextItem` with an `FSlateFontInfo` into a render target, direction of the picture on `/Engine/BasicShapes/Plane`, no smaller copies of the texture (shimmer from afar). New modules in `BCLife.Build.cs`: `Slate`, `SlateCore`.
- `UPROPERTY(NotReplicated)` inside replicated structs with Iris; `TArray<FVector_NetQuantize>` inside a replicated struct.
- `ACharacter` spawned on one machine only, `SetReplicates(false)` before `FinishSpawning` (`BCLegendLook.cpp`).
- `FJsonObject::Values` key type; `FString::Join`, `TSet::Array`, `FCString::Atod`; `FTransform::SetRotation`.
- `UActorComponent` without replication as a service on the game state (`BCRecordComponent`): guests must simply not have it.

## First encounter: ten steps for the build computer
Host alone, new game, any member of the cast, no mask, a Ford V-8 with its plate, a revolver. Run `bc.life.build()` first for the paper of the posters. Say after each step whether it was *seen*; the console only confirms.
1. `BC.Time 10`, `BC.Goto gibsland_store`. **Seen:** no poster beside the door, people greet you as anybody. `BC.Legend word`: nothing about you.
2. At a telephone pole of Gibsland choose "Clip on and listen", then cut the line. **Seen:** the loose wire. `BC.Legend table`: from Gibsland it now says car.
3. Hold up `gibsland_bank`, face bare, let one clerk live and talk, leave in the Ford past somebody on the pavement. **Seen:** somebody runs for the sheriff, not for the telephone.
4. Wait 200 m out on the road to Dallas. **Seen:** within a minute a county car with one deputy (else `BC.Legend courier`). No marker shows him.
5. Put the Ford across the road, get out, raise the gun within 12 m of him. **Seen:** he stops, hands up, prompt "Take the pouch"; the line of text names the bank, your car, your plate. Choose "Write another car into it". **Seen:** he drives on.
6. After 12:30 return on foot to `gibsland_store`. **Seen:** a poster beside the door: WANTED, the bank, your true plate, a reward, no photograph.
7. Hold "Tear it down". **Seen:** a ragged strip stays under the nails, for a guest too. Leave for a minute and return: still bare. The bank still has its own.
8. Drive to `dallas_police` once he has arrived, about three hours after he left, and wait two more, by daylight. **Seen:** the poster there has a **Plymouth and a plate that is not yours**. Officers let the Ford pass; on foot with a bare face you may still be known.
9. Get recognised in Gibsland, escape, open the journal. **Seen:** "How they knew", step by step, ending with the face or the plate. "One last look" is there too.
10. `BC.Legend days 4`, `BC.Time 16`, walk among the houses of Gibsland for some minutes. **Seen:** a rhyme about a banker, from behind a house, nobody there. `BC.Legend play butcher`, `BC.Legend days 30`: another rhyme, another song from the singers, another pencil line on a new poster.

If step 5 fails, look at how `BCAI` drivers treat a car across the road (`UpdateDrivers`: they swing out after 2.5 s) and whether a seated driver can surrender. If step 6 shows a blank or mirrored sheet, look at `ABCLegendPoster::Print` and the picture direction of the engine's plane.

## Test plan
1. `BC.Legend table`, cut the pole at Gibsland, again: car instead of phone. Rob the bank, `BC.Legend word`; drive to Dallas before the messenger, walk past the police station; then wait for him.
2. Stop the messenger's car. Listen at the pole. Ring the sheriff with a story, twice.
3. Read, take, change, plant in Joplin. Save, load: the same file. A guest joins: same journal, same pins.
4. Get arrested with a photograph taken; free the prisoner and take the picture before eight in the morning.
5. One last look, alone and with six; somebody fires during it.
6. `BC.Legend play butcher`, `BC.Legend days 30`: greetings, prices, papers, song.
7. Two and six clients, `Net PktLag=100 PktLoss=2`: two players at one desk; the host leaves while a message is on its way.
