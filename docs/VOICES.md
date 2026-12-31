# Voices for the main story
Asked for by Matthew on 31 December 2026, 00:10 UTC: record the main story first, with the ElevenLabs credits contributor 2 already has. **No money, no upgrade, no more credits.** Recorded by contributor 2's cloud agent, who made the radio voices.

**The list:** `assets-src/audio/recordings/story_lines.json`, made by `node assets-src/audio/story-lines.mjs`: 40 missions in the order of the story, 1476 different lines, 95246 characters. Each line has its file name, speaker, text and what is going on. The name comes from the exact text, so never change a word; a changed line needs a new recording. Run the script again to see what is `done`.

**File names, and who speaks (31 December).** In Grapevine and the opening any of the ten may say many of the lines, so the voice has to fit whoever plays:
- `vo_<hash>.wav`: the voice of the one the line was written for (`who` in the list). All recordings made so far keep their names.
- `vo_<hash>_<cast id>.wav`: the same words in the voice of somebody else, for example `vo_787635ac_buck.wav`. The ids: `clyde`, `bonnie`, `buck`, `blanche`, `dillinger`, `floyd`, `nelson`, `kelly`, `ma_barker`, `st_clair`. In the list these have `like`, the file they repeat, and the exact `file` to write.
- The game looks for the second first and takes the first only for its own speaker. If one line of a scene is missing in the voice of the player who says it, the whole scene murmurs. So finish one character before the next.
- Names of players (`{other}`, `{full}`) are not recorded; the list holds the wording without the name, and the game then says that.
- To see what is missing: `node assets-src/audio/voices-check.mjs`, with `all` line by line. A name by hand: `node assets-src/audio/line-id.mjs "Text" buck`. After recording: `story-lines.mjs`, then `voices.mjs`; it adds to `Content/Data/voices.json` and keeps what others have rendered.

**Order.** Look at the credits first and write the number down. Then one mission after the other from `st_01_hot_chocolate`, each one whole, so that nobody murmurs in the middle of a scene. If the credits do not reach the end: missions 1 to 6, then `st_33` to `st_37`, then on from 7. One take a line; a second only when the first is wrong. **Stop when 10% of the credits that are there now are left**, unless contributor 2 has set another limit.

**The text was corrected for history on 31 December, see "To record again".** Run `story-lines.mjs` once before you begin. Recording waits only for contributor 2's word on the credits.

**Begin with `st_01_hot_chocolate`**, its first lines are the voice-over that opens the game. The speaker `Bonnie Parker` is `bonnie` telling, close to the microphone, dry, not performing; `Clyde Barrow`, `Henry` and `Cumie` in the same way are the persons of those names. Nobody in this story knows the future, so nobody may sound as if they did.

**Rules.** Original or library voices only; never clone or imitate a real person, and that includes the real Bonnie, Clyde and Hamer: nobody searches for how they sounded. Library voices whose terms allow commercial use. List voice and generation ids in `elevenlabs.json`. No microphone crackle and no music: the game adds room, distance, telephone and radio itself.

**Sound.** 48 kHz, 16 bit, mono, silence cut to about 0.05 s in front and 0.15 s behind, all at one loudness, about -20 LUFS, peaks below -2 dB. Shouting may be louder, whispering softer, by no more than 5 dB.

**How they speak.** Texas and the South around 1930, plain and quick, half a smile, never a stage accent, never a cartoon gangster. They talk to somebody close, not to an audience.
| Speaker | Lines | Voice |
|---|---|---|
| `bonnie` | 476 | 20 to 23, light, warm, dry wit, quick; writes poems and hears how words fall; under it a tiredness that grows with every chapter |
| `clyde` | 474 | 21 to 25, light baritone, soft-spoken, a little hoarse, charming when he wants something; anger makes him quieter, not louder |
| `buck` | 64 | about 30, broad, easy laugh, big brother |
| `blanche` | 62 | 22, high, careful, a preacher's daughter; frightened and brave at once |
| `emma` (Bonnie's mother) | 57 | 45, tired, loving, does not say all she knows |
| `raymond` | 47 | 20, nasal, boastful |
| `wd_jones` | 46 | 16 to 17, eager, voice not quite settled |
| `cumie` (Clyde's mother) | 31 | 58, small, firm, church and washboard |
| `hamer` | 27 | about 50, low, slow, few words, never raises his voice |
| `henry_methvin` | 26 | 21, Louisiana, mumbles, looks away |
| everybody else | under 20 each | one voice for each named person, kept through the whole story; age and trade from `src/content/residents`; twelve to fifteen voices in all are enough if two of the same voice never meet |

**Where they go.** Too heavy for `main` (about 700 MB when complete): push them to a branch of their own, `voices`, as `recordings/vo_*.wav`, after every few missions. The swarm renders them into the game's audio and imports them. Until then those lines are murmured.

## Intro: recorded on 31 December (branch `voices-intro`)
The first scene of the Grapevine game, `gv_opening`. Any two of the ten play it, so each of the ten says all three lines: 30 recordings, 760 characters. Quiet, to somebody beside them, not worried and not funny.
Speakers: `clyde`, `bonnie`, `buck`, `blanche`, `dillinger`, `floyd`, `nelson`, `kelly`, `ma_barker`, `st_clair`.
| File | Characters | Line | How |
|---|---|---|---|
| `vo_c710b2f7` | 25 | How much do we have left? | Half to oneself |
| `vo_43237cff` | 15 | Twelve dollars. | Dry. That is all there is |
| `vo_802acaba` | 36 | Then let's hear what Knuckles wants. | Decided, looking across at him |

## To record: Grapevine
These lines (the marshal, shops, posts in banks) are now groups 1 to 3 of the "Fifth list" below, with the texts of today. The table that stood here had older wordings.

## To record again
**RECORDING LIST FINAL: 50 lines** (31 December 2026). All of them are lines of the main story. The list is made from `story_lines.json` and agrees with `voices-check.mjs`. If anybody changes a spoken line of the story later, the list is no longer final: run both scripts and make it again.
| Mission | Who | File | Text |
|---|---|---|---|
| `st_03_two_toes_short` | clyde | `vo_79f2f879.wav` | There's a new Buick parked outside. It has eight cylinders. |
| `st_03_two_toes_short` | Motorcycle officer | `vo_0e58a3ce.wav` | IS THAT THE NEW BUICK? |
| `st_03_two_toes_short` | clyde | `vo_b1453039.wav` | The police don't have a car this fast. In a car like this, nobody could catch me. |
| `st_05_guitar_strings` | raymond | `vo_cef732b8.wav` | The gun went off by itself! We didn't mean to shoot him! |
| `st_05_guitar_strings` | raymond | `vo_d79a7ec0.wav` | Drive, Clyde! The gun went off by itself! We didn't mean to shoot him! |
| `st_05_guitar_strings` | raymond | `vo_98a2c49f.wav` | Why did you sound the horn? Everybody jumped, and the gun went off! |
| `st_05_guitar_strings` | clyde | `vo_e6616607.wav` | And I sounded the horn, Mama, to warn them. Everybody jumped, and the gun went off. |
| `st_06_stringtown` | clyde | `vo_f976bfa9.wav` | The sheriff has his gun out, Raymond! Keep shooting! |
| `st_06_stringtown` | raymond | `vo_d6bcffe4.wav` | Then why did you shoot too? |
| `st_06_stringtown` | clyde | `vo_ac9c101d.wav` | Because I was afraid of the sheriff. I don't know which of us killed the deputy. He had a wife, and we shot him for nothing. |
| `st_06_stringtown` | clyde | `vo_1b05cc1a.wav` | Did you hear the radio? It's true, Bonnie. Raymond and I both shot, and a man is dead. You should stay with your mother. |
| `st_07_aunt_nettie` | bonnie | `vo_e9e672f1.wav` | I'm sorry, Aunt Dora. I should have told you the truth. |
| `st_07_aunt_nettie` | Radio announcer | `vo_2f27fba6.wav` | Deputy Carl Nance, who was kidnapped this morning by Clyde Barrow, has been found shot dead beside the road. |
| `st_08_birthday` | colonel | `vo_7c8bb862.wav` | You've won all my money, young lady! Where did you learn to play poker like that? |
| `st_08_birthday` | bonnie | `vo_3bc61442.wav` | My husband and I spend a lot of nights in the car, Colonel. There's nothing else to do. |
| `st_08_birthday` | bonnie | `vo_5097ef9d.wav` | Clyde, look at the man at the desk! He's reading a police notice with the number of our car on it! |
| `st_08_birthday` | bonnie | `vo_d457fbf3.wav` | Is this where you and Raymond shot him? |
| `st_09_cotton_rows` | Radio announcer | `vo_62fbcdf5.wav` | The police in Texas want him for murder and for bank robbery, and he will be brought back there for trial. |
| `st_10_red_beans` | emma | `vo_12a6fb8d.wav` | I called that company in Houston. It doesn't exist. Then I saw your name in the newspaper, next to Clyde's. |
| `st_11_christmas_boy` | wd_jones | `vo_dcbab5c2.wav` | Everybody in Dallas talks about you, Bonnie. What's it like to live with him on the road? |
| `st_12_red_lamp` | clyde | `vo_c1a80eda.wav` | Yes. In Stringtown Raymond and I both fired. This time it was only me. |
| `st_17_developed` | bonnie | `vo_57aac1ab.wav` | It was W.D.'s. It was a joke, for my friends. Now my mother thinks I'm like that. |
| `st_19_wellington` | mrs_pritch | `vo_4e932122.wav` | You've shot my daughter in the hand! |
| `st_19_wellington` | clyde | `vo_5329e95b.wav` | One of us shot at the tires of your truck, so that nobody could follow us. It was dark, and we didn't see her. |
| `st_19_wellington` | mrs_pritch | `vo_b42a1c2d.wav` | We took you in and bandaged that girl's leg, and now you've done this to us. |
| `st_19_wellington` | clyde | `vo_434d7010.wav` | You were good to us, ma'am. I'm sorry. |
| `st_23_dexfield_park` | clyde | `vo_9c2de31d.wav` | I promised you that I would, Mr. Kettler. |
| `st_23_dexfield_park` | clyde | `vo_5a62a6db.wav` | I'm sorry, Mr. Kettler. She's been shot. I need your car. |
| `st_23_dexfield_park` | Newspaper | `vo_c75e4bdf.wav` | His widow Blanche, who is blind in one eye, was sentenced to ten years in prison. |
| `st_26_the_door` | raymond | `vo_1721414d.wav` | Palmer shot him. He says that Rudd used to whip him. |
| `st_27_shares` | henry_methvin | `vo_4d35e263.wav` | There are police cars on the lake road, Mr. Barrow! Somebody must have recognised us! |
| `st_27_shares` | raymond | `vo_8dfa7592.wav` | Let me in, Clyde! Please! Don't leave me here! |
| `st_27_shares` | raymond | `vo_a02234d7.wav` | Then I'll tell you something too. The man at the boathouse recognised us and ran to his telephone. Take the road to the east, because the police will come from the west. |
| `st_28_the_quiet_man` | sutter | `vo_9e99c02f.wav` | They kidnapped Sheriff Marlowe last year. He says they treated him well, and now he feels sorry for them. |
| `st_28_the_quiet_man` | sutter | `vo_2a70df4a.wav` | They kidnapped Sheriff Marlowe last year, and tied him to a tree with fence wire. But he says they didn't hurt him. |
| `st_29_easter` | clyde | `vo_cb8bab6d.wav` | I'll wait in the car, Bonnie. This is the Priddys' store. I sat in the car that night too, while her husband was shot. |
| `st_29_easter` | clyde | `vo_70c7f6c3.wav` | I'll wait in the car, Bonnie. This is the Priddys' store, where her husband was shot. |
| `st_29_easter` | clyde | `vo_591d4d14.wav` | I sounded the horn that night, and the gun went off. I think about it every day. |
| `st_29_easter` | bonnie | `vo_8cff0239.wav` | It went so fast that I don't know who fired. |
| `st_29_easter` | henry_methvin | `vo_c30cff76.wav` | I didn't know that. I thought you wanted us to shoot them. |
| `st_30_mud` | abbott | `vo_4b30d19c.wav` | That's Clyde Barrow, Warren! |
| `st_30_mud` | boyle | `vo_0b3a7e21.wav` | You've killed Ned! He was sixty years old, and his son has nobody else! |
| `st_30_mud` | boyle | `vo_96c569fa.wav` | They've come for Ned. He was their policeman for ten years. He knew every one of their children by name. |
| `st_30_mud` | foreman | `vo_f6a67ad8.wav` | I don't want to hear that from you. Let them through, everybody. They stopped for Ned, so let them go. |
| `st_32_black_lake` | rosa | `vo_528e60d2.wav` | Good morning! You two live in Mr. Averill's house, don't you? The coffee is fresh. |
| `st_33_sailes_road` | Newspaper | `vo_4fdd10ae.wav` | Police Chief Warren Ingram was once kidnapped by the pair. He told this newspaper: "Bonnie Parker did not laugh when the two policemen died." |
| `st_33_sailes_road` | Emma Parker | `vo_14a70789.wav` | Police Chief Ingram telephoned me today. |
| `st_33_sailes_road` | Newspaper | `vo_bf62d59c.wav` | Police Chief Warren Ingram, who was once kidnapped by the pair, asks us to write once more that Bonnie Parker did not smoke cigars. |
| `st_33_sailes_road` | Telegram | `vo_c28e74a5.wav` | I AM VERY SORRY. CARL NANCE, DEPUTY. |
| `st_34_the_wheel` | purvis_n | `vo_f4e3388b.wav` | Ruth never wanted to spend it. |

**Not on this list:** side missions, whose texts are still being changed, and the radio programs. Neither has recordings so far, so nothing there has to be recorded *again*; the current texts are in `Content/Data/missions.json` and `radio.json`.

**No longer said, 45 recordings** (they can be deleted): `vo_071012c5.wav`, `vo_07740f51.wav`, `vo_0a378164.wav`, `vo_1b2ad6dd.wav`, `vo_1ecd557d.wav`, `vo_1eec932f.wav`, `vo_2930669e.wav`, `vo_2b6f88a3.wav`, `vo_2d1a0027.wav`, `vo_2dacaa13.wav`, `vo_31e27d96.wav`, `vo_41ef2f68.wav`, `vo_45b94806.wav`, `vo_51e763c2.wav`, `vo_5dace4b2.wav`, `vo_62441786.wav`, `vo_7b31f3ef.wav`, `vo_82a58293.wav`, `vo_834bd0e0.wav`, `vo_8357941c.wav`, `vo_8d1162db.wav`, `vo_93a8e277.wav`, `vo_9668b630.wav`, `vo_9c895579.wav`, `vo_9ee82ca5.wav`, `vo_ac24fa9f.wav`, `vo_b0e3e86c.wav`, `vo_b1f4ff91.wav`, `vo_b6129949.wav`, `vo_b7701d2a.wav`, `vo_ba499d82.wav`, `vo_bf661541.wav`, `vo_c21666a0.wav`, `vo_c2dc455d.wav`, `vo_c58daba7.wav`, `vo_c7b21f49.wav`, `vo_ccac5bc8.wav`, `vo_e881d2f2.wav`, `vo_ea0defaa.wav`, `vo_eb515b8a.wav`, `vo_ec40155c.wav`, `vo_f14f47ac.wav`, `vo_f796d2e1.wav`, `vo_f7a97767.wav`, `vo_fa11774b.wav`.

## Second list: later
Not part of the final list of 50. Fourteen sentences for `st_33_sailes_road`, after the ordinary ending; a game shows one of them at most. Speaker: the same voice that reads "Newspaper, page nine", calm, reading aloud from the page; the mood is only a color in the quotation. The clerks' lines come here too.
| Mission | Who | Mood | Text |
|---|---|---|---|
| `st_33_sailes_road` | Newspaper, page nine | regretful | A man who travels on freight trains told this newspaper: "I could have helped them to get away. But that waitress let a policeman take me for a slice of pie." |
| `st_33_sailes_road` | Newspaper, page nine | hurt, quiet | Mrs. Emma Parker told this newspaper: "She lied to me about Houston. If she had told me the truth, I might have helped her." |
| `st_33_sailes_road` | Newspaper, page nine | bitter | Mrs. Jessup, a widow, told this newspaper: "They took my husband and my baby's rattle. They never even brought back the rattle." |
| `st_33_sailes_road` | Newspaper, page nine | tired, matter-of-fact | Mrs. Blanche Barrow told this newspaper: "Bonnie never told me the truth, so I told the police everything that I knew." |
| `st_33_sailes_road` | Newspaper, page nine | sober, sure | Captain Frank Hamer told this newspaper: "Everybody in the country knew her face from the pictures. With a face like that you can't disappear." |
| `st_33_sailes_road` | Newspaper, page nine | dry | Mr. Dell Purvis, undertaker, told this newspaper: "They left us on a bridge in the rain. I didn't owe them a favor." |
| `st_33_sailes_road` | Newspaper, page nine | offended | Sheriff Dick Marlowe told this newspaper: "They tied us to a tree with barbed wire. After that I told Captain Hamer all I had seen." |
| `st_33_sailes_road` | Newspaper, page nine | ashamed | Mrs. Ava Methvin told this newspaper: "My son had to beg them to take him along. If they had been kinder to him, I would have knocked." |
| `st_33_sailes_road` | Newspaper, page nine | sober, sure | Captain Frank Hamer told this newspaper: "In March they followed me, and I saw them. After that I expected tricks." |
| `st_33_sailes_road` | Newspaper, page nine | sober, sure | Captain Frank Hamer told this newspaper: "They drove that tan Ford past seven police cars. After that I knew which car to look for." |
| `st_33_sailes_road` | Newspaper, page nine | angry, quiet | The foreman of the miners told this newspaper: "They drove straight through us on the day that our friend was killed. So we told the police which way they went." |
| `st_33_sailes_road` | Newspaper, page nine | sad | Sister Odessa told this newspaper: "I warned that girl about the four strangers. I don't think she ever told her husband." |
| `st_33_sailes_road` | Newspaper, page nine | calm | A doctor in Joplin told this newspaper: "Help came too late for her leg. She couldn't have run away from anybody." |
| `st_33_sailes_road` | Newspaper, page nine | proud, mocking | Raymond Hamilton told this newspaper from his cell: "Clyde took the money back from me, so I told the police how he thinks, and where he hides." |

## Third list: the 200 most heard lines of the street
Record these after the story: hellos, weather, people who are frightened, police. **The list is `assets-src/audio/recordings/street_lines.json`**, made by `node assets-src/audio/street-lines.mjs`: 200 lines, 333 recordings (13295 characters), because most lines are said by a man and by a woman. Each entry has `file`, `kind`, `text`, `mood` and `moment`.

**File names:** `vo_<hash>_<kind>.wav`, for example `vo_63dfbcdb_man.wav`. Put them where the story goes (branch `voices`, `recordings/`), then run `voices.mjs`. Every file works alone: a line without one is murmured. When a text changes, run `street-lines.mjs` again: what is on the list stays as long as the game says it.

**Thirteen library voices**, one a kind. Plain speech, a light Texas sound at most. Nobody imitates a real person. Hamer, Ivy Methvin and the parents of the Barrows and Bonnie are in the table only because short lines of theirs would use this kind; the voices they have in the story stay theirs.
| Kind | Who | Sound | Recordings | Residents |
|---|---|---|---|---|
| `man` | men of 30 to 57 | about 40, plain, friendly | 46 | marco_bellini, deacon_shaw, sol_adler, knuckles_doyle, cecil_monroe, tiny_mazur, arlo_finney, clem_yoder, roscoe_finn, hollis_finch, septimus_clore, slim_dawkins, royce_caldwell, jack_rusk, leland_frye, cole_sutter |
| `young_man` | men under 30 | 20 to 25, quick, light | 24 | passers-by only |
| `old_man` | men from 58 | about 68, slow, a little hoarse | 25 | moses_tate, harlan_whitlock, anton_lindqvist, ellis_grover, amory_sloane, ned_ferris, silas_crane, homer_stiles, auguste_lemoine, axel_larsen, abner_hobbs, henry_barrow |
| `farmer` | farmers and moonshiners | about 50, dry, slow | 22 | dell_harker, horace_pell, john_cole, ivy_methvin, remy_thibodeaux, hob_fitch, zeke_malloy, otto_feller, wilbur_teague, isaiah_booker, hank_dillard |
| `worker` | workers | about 35, rough, tired | 24 | lonnie_tate, gus_halloran, otto_brandt, wes_tolliver, sparks_delgado, stan_kowalski, josef_nowak, hiram_stokes, earl_dunaway, calvin_tate, tomas_ortega, tully_banks, wiley_tubbs, mick_dolan |
| `woman` | women of 30 to 57 | about 40, warm, busy | 56 | opal_reeves, bessie_tate, constance_whitlock, alma_reed, irene_voss, mabel_dunning, hattie_yoder, mary_beecham, adele_winslow, lena_ostrander, rosa_canfield, ava_methvin, lucille_broussard, della_bright, effie_maddox, ruby_lamar, josie_kemp, viola_crabtree, nora_lyle, grace_brown, ola_benton, mae_caldwell, cora_pritchard, pearl_washington, emma_parker, nell_ortega, lupe_ortega, ida_moon, mags_holloway |
| `young_woman` | women under 30 | 20 to 25, clear, lively | 31 | lila_fontaine, hazel_quinn, prudence_tuttle, june_hadley, dot_kimball, fern_ottley, cricket_malloy, dixie_rowe, lou_holloway |
| `old_woman` | women from 58 | about 68, soft, firm | 26 | minna_vogel, orpha_teel, maud_ketchum, sister_odessa, ada_pruitt, granny_fitch, oma_feller, augusta_bell, birdie_malone, vesper_tull, cumie_barrow |
| `country_woman` | women from the country | about 45, shy, low | 24 | passers-by only |
| `preacher` | preachers | about 50, carries across a street | 9 | josiah_pike, eli_greer |
| `hobo` | men without a home | about 45, quiet, ashamed | 9 | jeb_moon, cap_purdy |
| `policeman` | police under 42 | about 30, correct, nervous when it gets loud | 19 | lon_beecham, wade_corley |
| `deputy` | police from 42 | about 50, low, calm | 18 | walt_dunning, roy_teller, amos_kern, orrin_maddox, orval_stubbs, frank_hamer |

**In the game.** The server chooses the kind from sex, age and trade (`GetVoiceKind` in `BCNPCCharacter.cpp`, the same rule as `kindOf` in `voice-kinds.mjs`). If a kind lacks a line, a similar one of the same sex lends its voice (`FindKind` in `BCVoiceLines.cpp`). The sound comes from the mouth and fades with distance. At most three people are heard within 25 m of a player, for all players the same; the others can be read. The ages of residents are in `src/content/residents`; other people have the age of their body.

Not in this list: news of the month (heard once), lines with a name in them, the residents' own conversations, the ten playable characters.

### How often a moment comes, and how soon a line returns
"Before" is the lines in the data + the old lines in `BCBarks.cpp`, which are gone. "Now" is lines for always + lines for some people, places or months. "Times" is an estimate from the chances and rest times in the code, for two hours on a busy street; nobody has measured it in the game. Since 31 December the game remembers when each line was said, see "Sixth list"; the last column is from before that. A person who has said hello is quiet for 4 to 7 minutes (before: a new try every 12 to 40 seconds).

| Moment | Lines | Before | Now | Times in 2 hours | The same line again after about |
|---|---|---|---|---|---|
| A passer-by says hello by day | `civilian greet` | 5 + 5 | 13 + 47 | 70 | 43 minutes |
| The same after dark | `civilian greet_night` | 3 + 4 | 24 | 70 | 41 minutes |
| A clerk says hello | `clerk greet` | 4 + 29 | 12 + 66 | 25 | 91 minutes |
| A policeman says hello | `police greet` | 3 + 3 | 12 + 2 | 12 | not in two hours |
| Rain | `civilian rain` | never said | 11 + 4 | 25 | 58 minutes |
| Heat | `civilian heat` | never said | 10 | 25 | 48 minutes |
| Cold and snow | `civilian cold` | never said | 10 + 1 | 25 | 48 minutes |
| Dust storm | `civilian dust` | never said | 10 + 2 | 25 | 53 minutes |
| Somebody begs | `civilian beg` | 4 + 3 | 12 + 1 | 25 | 58 minutes |
| A preacher | `civilian preach` | 3 + 3 | 12 | 30 | 48 minutes |
| A car comes too close | `civilian nearmiss` | 2 + 4 | 12 | 15 | 96 minutes |
| Shots or a fight: people look | `civilian gawk` | 3 + 4 | 12 | 12 | not in two hours |
| People run | `civilian flee` | 3 + 5 | 14 | 15 | 112 minutes |
| People lie down | `civilian cower` | 3 + 4 | 12 | 12 | not in two hours |
| A gun in the hand | `civilian scared_gun` | 3 + 4 | 12 | 12 | not in two hours |
| Somebody knows you | `civilian recognise` | 6 + 4 | 10 + 3 | 10 | not in two hours |
| Police stop you | `police challenge` | 3 + 3 | 12 | 8 | not in two hours |
| Police see you | `police spotted` | 3 + 4 | 12 | 8 | not in two hours |
| Police have lost you | `police lost` | 3 + 3 | 12 | 8 | not in two hours |
| Police search | `police search` | 3 + 3 | 12 | 15 | 96 minutes |

## Fourth list: side jobs and meetings (NOT RELEASED, do not record yet)
The list is `assets-src/audio/recordings/side_lines.json`, made by `node assets-src/audio/side-lines.mjs`, in the form of `story_lines.json`. It says `"released": false` until the coordinator releases it. More fields: `read` is what the voice is given when it is not what the screen shows (years, room numbers, trains); `how` is a stage direction; `person` names the speaker in `people`, where age, manner and voice stand.

**What there is.** All side jobs, banks and meetings together have about 1,500,000 characters, because each line of a player exists ten times: other people 389,000, Clyde 108,000, Bonnie 112,000, the other eight 890,000. One by one: `side-lines.mjs count`.

**What fits.** 134,153 characters of the story and Grapevine took about 104,000 credits, so 0.77 a character, with the second takes. Of 170,000 credits, 30,000 stay as the reserve and 14,000 go to the street. That leaves 126,000 credits, about 160,000 characters.
| | Characters | About credits | Who hears it |
|---|---|---|---|
| 1. The three jobs of the Grapevine game, all ten characters | 30942 | 23800 | everybody |
| 2. 68 meetings: those of the Grapevine game, then those in Texas in the first months | 40733 | 31400 | everybody, because no player speaks in them |
| 3. 17 side jobs in the order of the first ten hours (`docs/unreal/first-hour.md`), with Clyde and Bonnie | 80738 | 62200 | who plays Clyde or Bonnie; with somebody else the scenes murmur |
| Together | 152413 | 117400 | |

The banks belong to contributor 2 and are not on the list: they take 7,000 characters each with Clyde and Bonnie alone. If the credits run out sooner, stop after a whole job.

**Voice sheet.** 205 people. 186 share 39 library voices of the story; two who are in the same job or meeting never have the same one (`side-voices.mjs` checks it). Nobody has the voice of the ten, of Emma Parker, Hamer, W.D. or Henry; Raymond keeps his own. I chose by the names and roles of the voices, not by ear: if one does not fit, change it in `side-voices.mjs`.
| Voice | People (age: manner) |
|---|---|
| Alex Southern Calm | Leland Frye (38: worried, resigned); Mr. Lyle Finch, in overalls (27: cannot keep a secret); Arlo Finney (36: exact, frightened, brave in the end); Man with an umbrella (39: cowardly) |
| Anna Mae - Southern Woman | Miss Eudora Pym (34: shy, thinks fast, thrilled); Hazel Quinn (24: quick and bright, lower when she speaks of Lonnie); Neighbor with a lamp 2 (38: whispers) |
| Brother Wayne Hudson | Pike Mulvey, stagehand (55: grumbling, then bursts out); Pastor Eli Greer (51: quiet); Rev. Tobias Lunt (59: has nearly lost his voice); Brother Josiah Pike (49: loud, angry) |
| Bubba Marshal | Man at a winch (44: worried, shouts upwards); Wiley Tubbs (57: mild, halting); Hugh Dacey (47: steady); Gil Sprague, night foreman (46: defensive, then beaten); Harp Mosley (49: bitter, then determined); Pump man (45: suddenly polite) |
| Clayton of Verified It Happened | Man in the crowd (35: excited); Dwight Ashlock (44: moved, holds it back); A rider from the Double R (48: quiet, sad); Dutch Renner (44: excited, false); Man in the first bed (40: weak, furious); Shareholder 2 (40: stern, fair) |
| Colby - Warm & Friendly Southern Narrator | Rented deputy 3 (32: fed up); Dean Nance (27: in a hurry); Officer Burl Stacey (31: dutiful); Man in a striped prison uniform (30: out of breath, whispers) |
| Cooper - Young American Male | Teddy Wicks (19: trusting, polite); Leo (26: shaken, relieved); Eugene Platt (21: tries to sound tough, cannot); Arlen Moody (18: terrified); The last man (25: scared); Night hand (24: whispers); Fairground tough 2 (24: frightened); Sawdust Ames (28: scared); Boy in the second bed (14: hopeful); Leo Marsh (21: scared, then brave); Nate Broussard (23: tired, honest); Man with a dance ticket (28: lonely, stubborn, a little drunk) |
| Cyndie -warm Appalachian | Woman with an empty bottle (50: furious, shouts); Inez Quarles (36: tired, asks this all day); Lottie Drury (41: proud, busy); Hester Lyle (43: shy, determined); Dr. Irene Voss (38: short, tired, exact); Cora Bell (34: relief and anger); Neighbor with a lamp 1 (50: whispers); Churchgoer 1 (35: frightened, shouts) |
| Dale Brinley | Colonel Thaddeus Dade (58: market crier; whispers when found out); Emil Wendt (64: indignant, near tears); A third listener (62: dry); Clovis Hartnett (63: stubborn, fair); Deacon Slats (58: calm, watchful) |
| David - Texan | Rented deputy 1 (38: bored, hard); Patrolman 1 (42: shouts through a door); A man from the city (40: sure of himself, then not); Virgil Amos (46: bitter, ashamed of it); Mr. Lionel Tweed (41: confidential, oily); Man reading a program 1 (41: whispers); Levee patrolman (44: shouts); Company guard (38: shouts) |
| Dusty - Southern American Male | Finn (45: slow, puzzled); Young man with a toothpick (24: eager); A man with a gold watch (35: boasts, folds quickly); Citizen of Joplin (33: greedy, shouts); Fairground tough 1 (30: whispers); Collector (40: cold); Creditor (38: furious); Loader (33: busy) |
| Earl - Rugged & Weathered Texas Cowboy | Farmer with a bad back (60: pleased); A neighbor with a rope (55: calm threat); A man with a frying pan (60: pleased); A farmer with a paint pot (58: content); A voice in a doorway (60: ashamed); Hank Dillard (58: rumbles, slow); Miner (58: cannot believe it) |
| Elliot Quick - Fast and Clear | Mr. J. Alvah Prine (29: eager, fast); Cyril Stope (36: fairground voice, then ashamed); Sparks Delgado (28: fast, delighted); Jeb Moon (36: salesman's voice, worn out under it) |
| Felix Lammardo - Persuasive & Engaging | Mr. Crisp (43: friendly, false; whines when caught); Professor Alonzo Dent (55: grand, false); Ernest Pickard (45: boasts); Bandleader (44: shouts over a band); Professor Vane (57: showman; honest at the end) |
| Fred's Professional Voice Clone | Ted Mackey, announcer (40: big radio voice; small and frightened off the air); Leopold Fisk (39: cheerful, a little worried); Tully Banks (39: quiet here, he remembers his brother) |
| Gravelly Charm | Knuckles Doyle (50: gravelly, a little Irish); Alvin Stubb (52: nervous about fire); Released man (48: unused to speaking, slow) |
| Jerry B. - Southern Drawl / Country Western | Mr. Bunce, sound effects (50: frightened); Mr. Loomis, auctioneer (50: auctioneer's speed); Homer Boatright (52: low, hungry, shy); Worshipper (50: shocked); Ice man (50: out of breath, generous); Shareholder 1 (50: angry) |
| John, A Southerner | Capt. Roy Teller (49: smooth, smiling, a threat under it); Mr. Walter Ives (54: fussy, reads aloud); Mr. Osgood, in overalls (53: banker who plays a worker, badly); Reverend Lucius Fairweather (50: grand, false); Mr. Buford Raines (56: drunk, loud, then small) |
| Josie - Soft,Southern, and Soothing | Verna Lusk (22: nervous, talks fast, then free); Dolly Platt (20: practical); June Hadley (27: kind, practical); A voice in the pipe (27: crying, far away); Dixie Rowe (25: friendly, dead tired) |
| Kim T. / Calm Guidance | A lady of the church (57: cheerful, bossy); Augusta Bell (61: circus voice gone soft; proud of her old lion); Sister Odessa (58: calm, firm); Birdie Malone (59: rough, kind) |
| Lemania | Cumie Barrow (58: short, plain); His wife (55: sly, content); Duchess (60: a lioness: recorded as an animal sound, or left out); Hattie Yoder (53: brisk, gives orders); Mrs. Ottoline Krebs, first prize (55: very proud) |
| Miranda Cajun Accent | Celeste Fontenot (32: grief, then fury) |
| Modern Alpha Texan | Raymond Hamilton (20: vain, then alarmed) |
| Money Mike | Jack Rusk (40: out of breath, then ashamed) |
| Nana Margaret - Little Old Lady, Clear | Granny Fitch (74: sharp, dry); Miss Vesper Tull (66: very loud and genteel, low when she is caught) |
| Nick - Calm & Friendly | Elbert Nance (33: tired after the night shift); Another listener (30: impressed); Taxi driver (35: pleased); Ennis Fontenot (35: sheepish, warm); Roughneck 1 (34: shouts); Luther Bell (37: wakes from bad dreams; ashamed) |
| Nick-Southern American | Rented deputy 2 (45: nervous); Deputy Ransome (50: dry, kinder than he sounds); Joplin policeman (45: shouts); Sheriff Amos Kern (53: slow, suspicious, fair); Oil field constable (50: dry); Man reading a program 2 (47: whispers) |
| Paul - Southern, Reassuring, Calm | Ambrose Gentry (58: courteous, no feeling at all); Mr. Ambrose Pettibone (62: grave, out of breath from work); Lucian Fenn (55: silky, then shrill); Mr. Alonzo Weems (54: correct, cold); Superintendent Amory Kell (56: used to being obeyed) |
| Peyton | Man with a newspaper (34: tired, friendly); Percy Lark (37: cheerful, careful with words); A listener (38: doubts it); Ellery Quill (39: whining, guilty) |
| Rain - Warm Southern Storyteller | Mabel Dunning (55: on the telephone: bright, firm, hurried); Edna Kessler (47: exact, dignified); A woman with a hat in her hands (56: very quiet); Mrs. Lorna Teasley (48: frightened, decided); A lady from out of town (45: greedy for horror); Churchgoer 2 (50: shouts over the storm) |
| Ricky Johnson | Man in the gallery (40: shouts from far); Neck Hollis (42: bored); Dell Rooker (41: nasty, then lost in the dark); Eben Fitch (47: has not spoken to anybody for years); Doyle bookmaker (40: suspicious); Man at the checkers table (42: cheerful, slow to understand); Earl Tolbert (45: loud, a coward); Man with a radio (44: drunk, then sorry) |
| Rio - Warm Texan Male, Conversational | Patrolman 2 (28: puzzled); Eugene Tarrant (31: freezing, embarrassed); Roughneck 2 (28: furious); Usher with a rope (30: polite); Dell Roy Mapes (29: exhausted, ashamed) |
| Sara - Missouri lady, kind but sarcastic sounding | Lottie Bascombe (38: cool, exact, eleven years of anger); A soprano (35: trained voice, frightened); Nurse Colley (39: worn out, exact); Mags "Magpie" Holloway (33: quick, fearless); Constance Whitlock (44: careful, polite, ashamed) |
| Scott - Texas Mild Southern | Sgt. Walt Dunning (52: slow, level, never louder); Night watchman (60: astonished); Store guard (57: slow); Mr. Tuttle, the foreman (48: hard, bored) |
| Shaun G. | Clem Yoder (56: gentle) |
| Shelton | The Great Orsini (48: grand on the stage, lost without it); A judge's cousin (50: frightened for his name); Man in gray gloves (47: soft, very polite, means it); Kansas City Man (45: polite threat); Mr. Silas Crane (58: cold and correct, then caught out); Virgil Odom (51: frightened) |
| Sorrel - Warm, Gritty, Conversational | Opal Reeves (31: fast, dry, educated); Ina Bell (28: patient); Lou Holloway (24: bright as a saleswoman, plain when she forgets it) |
| Wade - Southern Backwoods Neighbor | Customer (48: annoyed); A voice from the back (45: muffled, panicking); Remy Thibodeaux (43: easy, Louisiana, enjoys a trick); Wes Tolliver (32: cheerful, shouts over an engine); Townsman (48: overjoyed) |
| Wallace Midwest Older Conversational | Cap Purdy (71: announces the trains; quiet when he speaks of his daughter); Ned Ferris (67: almost whispers) |

19 people need a new voice from the library, because none of the story's fits. Black Texans are to be spoken by a Black Southern speaker, in the plain English that is written; no accent is played for fun.
| Person | Look for | Lines |
|---|---|---|
| Tiny Mazur | very deep, very polite, 33 | 5 |
| Lupe Ortega | Mexican Texan, 33, quick, light accent | 3 |
| Doña Chavela | Mexican Texan, 72, light accent | 1 |
| Lonnie Tate | Black Texan, 22, talks fast | 4 |
| Cecil Monroe | Black Texan, very deep, formal, precise | 9 |
| Moses Tate | Black Texan, 58, soft, amused | 15 |
| Sol Adler | Texan who grew up with Yiddish: dry, light accent, no comedy | 13 |
| Calvin Tate | Black Texan, 27, slow and sunny | 7 |
| Anton Lindqvist | Swedish tailor, 63, precise, light accent | 1 |
| Nell Ortega | Mexican Texan, 41, warm, light accent | 2 |
| Big Stan Kowalski | Polish miner, 45, deep, light accent, no comedy | 9 |
| Deacon Shaw | Black Texan, deep, slow, church voice | 6 |
| Isaiah Booker | Black farmer, a schoolteacher's patience | 11 |
| Mae Caldwell | Black Texan, low, says it once | 4 |
| Farmer from the Row 1 | Black farmer, 60 | 1 |
| Farmer from the Row 2 | Black farmer, 35 | 1 |
| Ophelia Grant | Black bandleader, 38, proud, trained voice | 8 |
| Trombone | Black musician, 30, dry | 1 |
| Drums | Black musician, 22, light | 1 |

## Fifth list: written since the last recording (NOT RELEASED, do not record yet)
The list is `assets-src/audio/recordings/fifth_lines.json`, made by `node assets-src/audio/fifth-lines.mjs` (`count` prints every line), in the form of the fourth. It says `"released": false` until the coordinator releases it. Each line has `file`, `who`, `text`, `scene` and `how` (the mood). `kind` is a voice of the street (`voice-kinds.mjs`); where it is missing, `person` names somebody in `people`. A group with `soon` can be heard in the first two hours.

**356 recordings, 18,493 characters, about 14,240 credits.** 11,573 characters of them can be heard in the first two hours. The two hours are worked out from the code, the data and a model (`tools/first-hours.mjs`); nobody has played them.
| Group, in the order of recording | Recordings | Characters | Added up | Voices | First two hours | Who hears it |
|---|---|---|---|---|---|---|
| 1. Marshal Tom Ledbetter | 21 | 1066 | 1066 | `deputy` | yes | who walks up and down Main Street |
| 2. While a bank is robbed | 51 | 1852 | 2918 | `man`, `woman`, `farmer`, `deputy` | yes | who robs the bank in Grapevine; most of it with a friend |
| 3. While a shop is robbed | 54 | 3040 | 5958 | `man`, `woman`, Abner Hobbs as `old_man` | yes | who robs a shop, from the second one on |
| 4. Clerks on an ordinary day | 69 | 3236 | 9194 | `man`; in a cafe `woman` | yes | who goes into a shop on Main Street |
| 5. Guards in banks | 29 | 1150 | 10344 | `man` | yes | who goes into the bank |
| 6. Caught | 8 | 364 | 10708 | `policeman` | yes | who is caught, or drives over the state line |
| 7. After gunfire | 6 | 246 | 10954 | `man`, `woman` | yes | who talks to somebody after shooting |
| 8. Lines for two, the first jobs | 8 | 619 | 11573 | four people of the jobs, Clyde, Bonnie | yes | who plays the first six jobs with a friend |
| 9. Lines for two, later jobs | 14 | 1118 | 12691 | people of the jobs, Clyde, Bonnie | no | the same in later jobs |
| 10. Remembered meetings | 25 | 2412 | 15103 | by the kind of the resident | no | who had the meeting and comes back to that person |
| 11. Two Cents | 29 | 1419 | 16522 | Clyde, Cumie Barrow, Emma Parker | no | at about minute 175 |
| 12. Nobody at the Wheel | 26 | 1201 | 17723 | Clyde, Tully Banks, Emma Parker, a man | no | at about minute 180 |
| 13. The Third Floor | 16 | 770 | 18493 | Clyde, Nell Ortega, two guards, Bonnie behind a window | no | after that |

**What fits.** About 163,000 credits are left. 30,000 stay as the reserve, 117,400 belong to the fourth list and about 1,000 to "To record again, with the next recording". That leaves about 14,600 credits, or 18,961 characters. It is tight: if the fourth list costs one percent more than expected, stop here before the last group. Groups 1 to 7 need nothing else. Groups 8 to 10 are worth recording only together with the fourth list, because they belong to its jobs and meetings.

**Who speaks.** A clerk in a shop is always a man in the game, in a cafe there is a waitress (`UBCStaffSubsystem`), so most lines need one recording. Others lend a voice to each other (`FindKind`). Tom Ledbetter has the voice `deputy`, like other policemen of his age.

**Left out, and why**
- `sm_law_file`: about 8,000 characters, because all ten players speak in it, and it comes at about the eighth hour. Its line for two is left out too, and so is the one of `sm_law_costs`, which is not on the fourth list.
- Remembered meetings whose meeting is not on the fourth list, and those of people with an accent of their own (Deacon Shaw, Cecil Monroe, Lonnie Tate, Calvin Tate, Tiny Mazur and others): the voice of their kind would be the wrong one.
- What the game only shows and nobody says: greetings on the page of a shop (`shops.json`), the desk sergeant, the jailer, the dispatcher, the parts of friends (`_friends.js`).
- Lines of clerks that no code asks for: haggling, no money, closing, a hired guard, stolen goods. Greetings of shops that do not stand in Grapevine. The second telephone call at Ellis Grover's in Dallas.

## Sixth list: short chance remarks (NOT RELEASED, do not record yet)
The list is `assets-src/audio/recordings/sixth_lines.json`, made by `node assets-src/audio/sixth-lines.mjs` (`count` prints every line), in the form of the fifth. Most lines have two to five words. Until they are recorded, they are murmured like the others of their kind.

**298 recordings, 5,083 characters, about 3,914 credits.** The credits left after the fifth list are not enough: decide first what gives way.
| Group, in the order of recording | Recordings | Characters | Added up |
|---|---|---|---|
| 1. Police: "Stop", shooting, searching, asking | 52 | 770 | 770 |
| 2. Clyde and Bonnie | 72 | 1491 | 2261 |
| 3. People in the street and behind counters | 77 | 1029 | 3290 |
| 4. People who are robbed | 29 | 536 | 3826 |
| 5. The other eight | 68 | 1257 | 5083 |

**Why.** `node tools/bark-count.mjs` counts how often a sentence comes back in two hours of ordinary play in Grapevine (`--old`: before). It is a model worked out from the code and the data, with guesses about the player; nobody has measured it in the game. Before, 26 sentences came more than five times, all of them shouted by policemen. The first twenty:
| Times | Moment | Sentences |
|---|---|---|
| 12 each | They want to arrest you | Drop your gun, now! Stop! Stay right there! Don't try to run! Stand still, or I'll shoot! Put your hands up! Turn around, and let me see your hands! You're under arrest! Stop running! |
| 6 to 7 each | They search | Knock on that door, and ask if they've seen anybody. Spread out. They can't be far away. If you see them, don't go near. Call the rest of us. I can see footprints here. Somebody go back and watch the road. Check that parked car. They may have changed their clothes, so look at every face. Where did they go? Keep together. I don't want anybody to be alone. Look under that porch. Look in those sheds. Walk along the ditch, one man on each side. |

After them came the shouts in a gunfight (5 each) and what Clyde and Bonnie say in the car (4 to 5 each).

**The rule now** (`BCBarks.cpp`, for all people together; real minutes):
- Something urgent: not again for 10 minutes.
- A word at work, or small talk of up to 24 letters ("Good evening."): not again for 25 minutes.
- Small talk that is longer, and with it every joke: not again for 3 hours.
- When everything was said lately, the person is silent. Only somebody who is asked always answers, with what was said longest ago.
- The shouts of policemen and of people who are robbed stand in C++ and use the same memory (`IBCAIPerson::SayOneOf`). The Marshal says his remark at each stop once in an evening.
- Clyde, Bonnie and the others make a remark every 4 to 7 minutes instead of every 2 to 5. A policeman calls "Stop" every 10 to 12 seconds instead of every 7 to 9.

In the model no sentence now comes more than five times on average, and none again within ten minutes. Not covered: what is said in missions and meetings, and people with a name who are asked again.

## To record again, with the next recording: American wording
Sixteen recorded lines of the story say "turn round" or "round the block". Record them in the new words below, under the new file names. **The text in the game stays the old one until then**, or their scenes would murmur: when the takes lie in `recordings/`, run `node assets-src/audio/reword.mjs apply`, then `export-data.mjs`, `story-lines.mjs`, `voices.mjs` and `voices-check.mjs`. This list is not part of the final 50.
| File | Who | New text |
|---|---|---|
| `vo_853312cc.wav` | emma | Don't turn around, Bonnie. There are fourteen policemen around our house. They think Clyde will come to see you today. |
| `vo_b5b47c3f.wav` | clyde | No, you won't! Nobody else gets shot tonight! I'll drive around his wagon. |
| `vo_4d7768e8.wav` | bonnie | You've been driving out there at night, Clyde. You go down that road, and you always turn around before you get to the gate. Why? |
| `vo_a8d7397b.wav` | clyde | There's a baby's rattle under the seat, with a ribbon around it. It was a Christmas present. |
| `vo_cf5f4728.wav` | clyde | I want to ask Nell if there's any news of Raymond. Bonnie, drive around the block with W.D., and pick me up here in five minutes. |
| `vo_23938612.wav` | wd_jones | Clyde told us to keep driving around the block! |
| `vo_1724e4c8.wav` | clyde | One of the policemen came around the house toward me. I thought he had a gun in his hand, and I shot him. It was only his hat. |
| `vo_744c4fdf.wav` | slim | Don't turn around, miss. He's a policeman. He asked me about you, and about your car. |
| `vo_dfdc9ee2.wav` | clyde | I know, W.D. Put a bandage around it, so Blanche doesn't have to see it. |
| `vo_445d2ff5.wav` | farm_dog_man | They're in the woods now, all around your camp. If you've got friends in there, get them out. |
| `vo_f35fe41f.wav` | clyde | W.D., wake up, and be very quiet. There are about a hundred policemen all around us, and they're waiting until it gets light. |
| `vo_e92a08ed.wav` | bonnie | Then turn around! |
| `vo_d48e3aa0.wav` | bonnie | Please turn around, Mama. Go home, quickly. |
| `vo_b8b17cde.wav` | clyde | There's a police car. I'll drive around the block, and then we'll pick Henry up. |
| `vo_68b1ece9.wav` | Newspaper, page nine | Mrs. Ava Methvin told the court that she had gone to Bonnie and Clyde's house on Monday night, but had turned around at the gate. |
| `vo_7df310ea.wav` | clyde | Don't turn around, Bonnie. |

Only the spelling is British in 9 more (neighbour, practised, licence, afterwards, towards). The voice is right; it shows in the subtitles.

### Grapevine bank: British wording, only listed
`bk_grapevine` is recorded, so nothing was changed there. Said aloud: "so they can mend it soon", "They need it to mend their roof" (Bonnie twice, Blanche once): fix; "I'll write and ask her about it afterwards": afterward. Only on screen, free to change: "Go round the back" (around back), "Turn round now" (around), "with the lamps off" (headlights), "while the guard walks round the front" (around).

## Night list: not recorded yet
Three of the four nights are on the "Fifth list" (`sm_gang_letter`, `sm_gang_wheel`, `sm_gang_third_floor`). `sm_law_file` is not.

The 114 spoken lines of `side_nights.js`: three nights while Bonnie is in jail, and the police file. Not part of the final list of 50 or of any other list.
| Mission | Who | Text |
|---|---|---|
| `sm_gang_letter` | Cumie Barrow | You've been sitting there with that pencil for an hour, son. |
| `sm_gang_letter` | Clyde | I'm writing to Bonnie, Mama. I don't know how to begin. |
| `sm_gang_letter` | Cumie Barrow | Begin with her name. |
| `sm_gang_letter` | Clyde | I've got that much. |
| `sm_gang_letter` | Cumie Barrow | That's a good beginning. She'll like that better than an excuse. |
| `sm_gang_letter` | Cumie Barrow | Is that true? |
| `sm_gang_letter` | Clyde | Yes, Mama. |
| `sm_gang_letter` | Cumie Barrow | Then leave it in. |
| `sm_gang_letter` | Cumie Barrow | You went back there for her shoes? With all those men looking for you? |
| `sm_gang_letter` | Clyde | She only has the one pair. |
| `sm_gang_letter` | Cumie Barrow | They open all the mail in a jail. If the sheriff reads that, he'll know who was with her at the store. Then he'll read it to the jury. |
| `sm_gang_letter` | Clyde | So I can't mail it. |
| `sm_gang_letter` | Cumie Barrow | No. Emma goes to see her on Sundays. But I don't think she wants to talk to you. |
| `sm_gang_letter` | Clyde | I'll ask her. |
| `sm_gang_letter` | Emma Parker | You have some nerve to come to this door. |
| `sm_gang_letter` | Clyde | Yes, ma'am. Would you give her this on Sunday, Mrs. Parker? |
| `sm_gang_letter` | Emma Parker | They search me when I go in. They look in my hat and in my shoes. If they find a letter from you, she'll stay in there, and I'll never be allowed to visit her again. |
| `sm_gang_letter` | Clyde | Did she say anything about me? |
| `sm_gang_letter` | Emma Parker | She asked if anybody had seen you. I said no. |
| `sm_gang_letter` | Clyde | How is she? |
| `sm_gang_letter` | Emma Parker | She's cold. She has no shoes, and they gave her a pair of slippers that belong to the county. What do you want me to say, Clyde? She's twenty-one, and she's in jail because of you. |
| `sm_gang_letter` | Emma Parker | What did you write? |
| `sm_gang_letter` | Clyde | It doesn't matter now. |
| `sm_gang_letter` | Emma Parker | No. Go home, Clyde. Use the back way. |
| `sm_gang_letter` | Emma Parker | She'll never get it. They'll keep it, if there's no name on it. |
| `sm_gang_letter` | Clyde | Then maybe somebody will read it to her. |
| `sm_gang_letter` | Emma Parker | Go home, Clyde. Use the back way. |
| `sm_gang_letter` | Emma Parker | Are you going to carry that around with you? |
| `sm_gang_letter` | Clyde | Until she can read it herself. |
| `sm_gang_letter` | Emma Parker | Go home, Clyde. Use the back way. |
| `sm_gang_wheel` | Tully Banks | There's a man at the Farmers Market who counts the money every night. He's alone, and he's old. |
| `sm_gang_wheel` | Clyde | How many people do I need? |
| `sm_gang_wheel` | Tully Banks | Two. One goes in, and the other one stays at the wheel with the engine running. Where's your girl? |
| `sm_gang_wheel` | Clyde | She's away. |
| `sm_gang_wheel` | Tully Banks | Then wait until she's back. |
| `sm_gang_wheel` | Clyde | I can drive a car and rob a store, Tully. I'll just do one after the other. |
| `sm_gang_wheel` | Clyde | Left here, or straight ahead? Bonnie always... Straight ahead. |
| `sm_gang_wheel` | Clyde | Keep the engine running, honey. I'll be quick. Oh. There's nobody there. |
| `sm_gang_wheel` | Man with a cash box | Don't shoot! It's only eleven dollars! It rained all week! |
| `sm_gang_wheel` | Clyde | Hold the sack open, Bonnie. |
| `sm_gang_wheel` | Man with a cash box | Who are you talking to, mister? |
| `sm_gang_wheel` | Clyde | Nobody. Put it in my hat. |
| `sm_gang_wheel` | Clyde | Drive, Bonnie! Go! |
| `sm_gang_wheel` | Clyde | Which way now? You had the map. I had the wheel, and you had the map. |
| `sm_gang_wheel` | Clyde | This is the cement works. The road ends here. She would have said, "Left, Clyde. I told you so a mile ago." |
| `sm_gang_wheel` | Emma Parker | You're wet. What do you want? |
| `sm_gang_wheel` | Clyde | How is she, Mrs. Parker? |
| `sm_gang_wheel` | Emma Parker | She writes poems on the backs of old court papers. She's thin. |
| `sm_gang_wheel` | Clyde | This is for her. For a lawyer. |
| `sm_gang_wheel` | Emma Parker | Is it stolen? |
| `sm_gang_wheel` | Clyde | Yes, ma'am. |
| `sm_gang_wheel` | Emma Parker | Then I won't take it to a lawyer. I'll buy her a pair of shoes with it. She can't stand in front of a jury in slippers. |
| `sm_gang_wheel` | Clyde | She likes red ones. |
| `sm_gang_wheel` | Emma Parker | They'll be brown, Clyde. |
| `sm_gang_wheel` | Clyde | Good night, Mrs. Parker. |
| `sm_gang_wheel` | Emma Parker | Good night. Don't come back until she's home. |
| `sm_gang_third_floor` | Nell Ortega | Emma was here. The jury meets on June seventeenth. |
| `sm_gang_third_floor` | Clyde | I know. I'm going to look at that jail again tonight. |
| `sm_gang_third_floor` | Nell Ortega | You have been there twice, Clyde. It has not changed. |
| `sm_gang_third_floor` | Clyde | Maybe I missed something. |
| `sm_gang_third_floor` | Nell Ortega | And if you find a door? She would have to run for the rest of her life. In June they may simply let her go home. |
| `sm_gang_third_floor` | Clyde | Two at the front. One on the stairs, and one on every floor. It was the same the last time, and the time before. |
| `sm_gang_third_floor` | Clyde | That door was wood when I got out of here. Now it's steel. They changed it because of me. |
| `sm_gang_third_floor` | Clyde | That's her. That's the song she sings when she's washing dishes. |
| `sm_gang_third_floor` | A guard inside | Quiet up there! It's midnight! |
| `sm_gang_third_floor` | A voice from the third floor | It's only a song. |
| `sm_gang_third_floor` | Clyde | Bonnie! |
| `sm_gang_third_floor` | Guard in the alley | Who's there? Come out of there with your hands up! |
| `sm_gang_third_floor` | A voice from the third floor | What was that? |
| `sm_gang_third_floor` | A guard inside | Some drunk, Parker. Go to sleep. |
| `sm_gang_third_floor` | Clyde | There isn't any way in. There never was one. |
| `sm_gang_third_floor` | Clyde | Good night, honey. |
| `sm_law_file` | Mabel Dunning | Close the door, dear. I'm going to do something I've never done in thirty years. I'm going to repeat what I heard on the line. |
| `sm_law_file` | Clyde | What did you hear? |
| `sm_law_file` | Mabel Dunning | Every night a man at Police Headquarters calls the other towns and reads to them from a file. It's a file on you. |
| `sm_law_file` | Bonnie | What does it say? |
| `sm_law_file` | Mabel Dunning | I won't tell you that. But I know a mistake when I hear one, and there are mistakes in it. Last week my brother's men stopped a man on Elm Street because he was driving the wrong kind of car. He had two children with him, and they nearly shot him. |
| `sm_law_file` | Clyde | And you want us to correct it? |
| `sm_law_file` | whoever is there | And you want me to correct it? |
| `sm_law_file` | Mabel Dunning | I want you to see it. The night officer types his report between one and two. He types with two fingers, and while he types he hears nothing. The file's in the room behind him. |
| `sm_law_file` | Night officer | "The... sus... pect..." Where is the P? Who has moved the P? |
| `sm_law_file` | Bonnie | You're putting it all back? |
| `sm_law_file` | Clyde | I only wanted to know. |
| `sm_law_file` | Bonnie | Is that all? There's hardly anything about us in here. |
| `sm_law_file` | whoever is there | Is that all? There's hardly anything in here. |
| `sm_law_file` | Clyde | Then he reads them the same half page every night. |
| `sm_law_file` | Bonnie | They'll miss that page. |
| `sm_law_file` | Clyde | Tomorrow or the day after. Then they'll have to ask everybody who had a copy. |
| `sm_law_file` | Clyde | Now they'll look for a car we've never driven. |
| `sm_law_file` | whoever is there | Now they'll look for a car I've never driven. |
| `sm_law_file` | Bonnie | I hope nobody drives one like it. |
| `sm_law_file` | Clyde | By breakfast they'll all be driving to the wrong town. |
| `sm_law_file` | Bonnie | And whoever looks like us there will have a bad day. |
| `sm_law_file` | whoever is there | And whoever looks like me there will have a bad day. |
| `sm_law_file` | Captain Roy Teller | Write this down. "The robbery on Worth Street on Tuesday was the work of the Barrow gang." |
| `sm_law_file` | Night officer | But the storekeeper didn't describe anybody from the Barrow gang, Captain. |
| `sm_law_file` | Captain Roy Teller | Then leave out the storekeeper. |
| `sm_law_file` | Night officer | Were there any other witnesses on Worth Street, sir? |
| `sm_law_file` | Captain Roy Teller | Two of my men. They were there first. Type it, Plumb, and put it in the file. |
| `sm_law_file` | Policeman going home | Good night, Plumb. Who's the new one? |
| `sm_law_file` | Night officer | No idea. Nobody tells me anything. |
| `sm_law_file` | Mabel Dunning | Well? Did you find the mistakes? |
| `sm_law_file` | Bonnie | Yes. Captain Teller was putting in a new one while we stood there. |
| `sm_law_file` | whoever is there | Yes. Captain Teller was putting in a new one while I stood there. |
| `sm_law_file` | Mabel Dunning | And you left it all the way it was? |
| `sm_law_file` | Clyde | Yes, ma'am. If I change it, they stop somebody else. |
| `sm_law_file` | Mabel Dunning | Then you're better than your file, dear. When I hear your names on the line again, I'll have some trouble with the connection. |
| `sm_law_file` | Mabel Dunning | You took a page. They'll call the other towns tomorrow and ask for it. |
| `sm_law_file` | Clyde | Will they get it? |
| `sm_law_file` | Mabel Dunning | Not every town keeps things as well as I do. I'll be slow, but I can't be deaf. |
| `sm_law_file` | Mabel Dunning | You put something in it that isn't true, didn't you? I can hear it in your voice. That's my work. |
| `sm_law_file` | Clyde | They'll leave us alone for a few days. |
| `sm_law_file` | whoever is there | They'll leave me alone for a few days. |
| `sm_law_file` | Mabel Dunning | Yes. And they'll stop somebody else. I connect those calls, too. |

## Lines for two: not recorded yet
18 of these are on the "Fifth list"; `sm_law_costs` and `sm_law_file` are not.

20 lines from `_two.js`, one for each of the side missions that are offered first. They are said only when a friend has done something. They are not part of the fourth list and change none of its lines.
| Mission | Who | Text |
|---|---|---|
| `sm_driving_01` | Neck Hollis | That was a terrible joke. Tell me the end of it again, and I'll get you a free drink. |
| `sm_robbery_paste` | Clyde, or whoever is there | He let me keep the ring to show it to the family. It says "Forever" on the inside. |
| `sm_dustbowl_lion` | Augusta Bell | She doesn't let strangers do that. The last one lost his hat, and he was lucky. |
| `sm_robbery_yoder` | Clem Yoder | One of you robs me, and the other one takes care of me. I never had such good customers. |
| `sm_moonshine_corn` | Bonnie, or whoever is there | The bell rang. He's on the path, and he hasn't seen us. |
| `sm_people_burial` | Sister Odessa | You two have hymn books, so you will sing for us. Choose something Ennis liked. |
| `sm_bounty_dead_only` | Man in the soup line | He offered me five dollars a day, and he asked if I had any family. Why would he ask me that? |
| `sm_robbery_manna` | Clyde, or whoever is there | The wood is ready over there! Stay at the cross and wave your arms! |
| `sm_dustbowl_sins` | Bonnie, or whoever is there | I've got a letter as well. "We know about the governor's dog. Two dollars." |
| `sm_driving_02` | Hattie Yoder | One of you says left, and the other one says right. Clem and I have done that for thirty years. |
| `sm_law_alibi` | Market porter | He always whistled on his round. That night he stopped whistling at the north dock. |
| `sm_driving_04` | Fairgoer | If that's your friend at the wheel, I'll take your bet. Two dollars says the Magpie wins. |
| `sm_gang_ray_suit` | Anton Lindqvist | One of you is shaking your head, and the other one is nodding. What should I sew? |
| `sm_dustbowl_rain` | Professor Vane | Don't open that box, please. It contains last Tuesday's weather, and it is still very angry. |
| `sm_people_general_delivery` | Deacon Slats | Luther won't talk to one stranger. Two strangers who share a cup of coffee, that's different. |
| `sm_moonshine_jake` | Harp Mosley | Your friend reads well. Read them what is on this bottle, and tell them what it does to a man's legs. |
| `sm_robbery_payday` | Superintendent Amory Kell | Those are my own cigars! Forty dollars a box! Put them back! |
| `sm_bounty_bayou_keeps` | Sister Odessa | Two trails! Those dogs will not know which of you to bark at. |
| `sm_law_costs` | Forty-day man | Tell your friend Smith that Tibbs counts his money at ten, and then he sleeps like a stone. |
| `sm_law_file` | Policeman at the door | A tall man, a short man, or a man with a wooden leg? You've told me three different things. |

### Found on 31 December by tools/people-check.mjs, not urgent
| Line | Says | Everywhere else |
|---|---|---|
| `st_13_full_pardon`, Lemuel Tuttle | "from the Cimarron Sentinel" | the paper of Cimarron County is called The Cimarron Plainsman. It does no harm: he may write for another paper. If he is recorded again for any reason, use Plainsman |

## Later, shorter
Not to be recorded now. The bank job may have no line over 15 words, and these 13 could not be cut without losing the sense, so they stay as recorded. When there are new recordings, make each of them shorter (proposal on the right).

| Who | Begins with | Words | Shorter |
|---|---|---|---|
| Knuckles | Then start with that one across the street | 28 | Then start with the one across the street. It only has one clerk and one old guard. |
| Knuckles | There's only one road out of Grapevine | 25 | There's only one road out. That's where the police stopped the last men. |
| Knuckles | (new: nobody says in Grapevine that he wants a share) | | If you do it, bring me ten percent. I'll be behind the store. |
| Mr. Frye | Perfectly safe. I bring the money over | 19 | Perfectly safe. I bring the money myself, and nobody knows how. |
| Mrs. Loomis | Mr. Frye kicks it | 16 | Mr. Frye has to kick it, or it won't open. |
| Bonnie and others | Are you Mr. Leland Frye? | 24 | Mr. Frye? This is Mr. Penhallow, the state bank examiner. |
| Mr. Frye | But you were in here before | 17 | But you opened an account here. Oh, I see. You were testing me. |
| Mr. Frye | The safe sticks, and it's embarrassing | 16 | It's embarrassing how I open it. Would you turn around, please? |
| Mrs. Loomis | Leland, why does the sign on the door | 20 | Leland, why are you closed? Who are these people? |
| Mrs. Loomis | Good. It's time somebody checked | 17 | Good. There should be four hundred and eleven pennies in there. |
| Mrs. Loomis | Closed? In the middle of the day? | 17 | Closed? I'm going across to ask Abner about this. |
| Mr. Frye | There. With the drawer and the pail | 17 | That's everything in the bank, six hundred and ten dollars. |
| Bonnie and others | There's only a hundred and twelve dollars | 18 | There's only a hundred and twelve dollars in here, and a drawing of footprints. |
| Knuckles | I heard about it on the police radio | 18 | The police radio says it was five men with a machine gun. |

## Grapevine: what has a voice
Counted by names with `node tools/voice-check.mjs`; nobody has listened. 31 December 2026, art `918fa78a`.

| Where | Lines and speakers | Heard | File missing in the art | No recording, only written and murmured | Characters of these | No recording, therefore not said |
|---|---|---|---|---|---|---|
| first scene | 21 | 21 | 0 | 0 | 0 | 0 |
| bank job | 93 | 93 | 0 | 0 | 0 | 0 |
| meetings | 23 | 0 | 0 | 23 | 1813 | 0 |
| street and stores | 977 | 224 | 62 | 221 | 8505 | 470 |
| police | 547 | 66 | 79 | 324 | 8970 | 78 |
| remarks of the ten | 466 | 0 | 0 | 196 | 7198 | 270 |
| people with a name | 32 | 4 | 0 | 28 | 1294 | 0 |

- **The bank job and the first scene are recorded for all ten, in both roles.** The new intro of the director is not counted yet.
- **"File missing in the art"**: `voices.json` knows these recordings, their files are only on contributor 2's branch `voices` (`a7b209a3`). `node tools/voice-check.mjs --files` names them. Best take the whole branch: elsewhere in the big game a scene with a missing file is silent.
- On `origin/voices` lie 48 files that `voices.json` does not know, so the game never plays them.
- **Changed, not compiled**: in the Grapevine game whoever has a recorded line for a moment says that one; small talk without a recording is left out, and of the ten only what a friend needs to hear is said without one.
- A line without a recording is murmured and written; the words stand for 1.2 s and 0.055 s for each letter, so "Where are you folks staying?" stays 2.7 s. That is long enough to read.
- **To record, when the owners want it** (`--record` prints every file name and text, most heard first): police: 162 recordings, 4485 characters; street and stores: 221 recordings, 8505 characters; people with a name: 28 recordings, 1294 characters; remarks of the ten: 196 recordings, 7198 characters; meetings: 23 recordings, 1813 characters; together: 630 recordings, 23295 characters. The police first: they shout most, and one voice does for all of them. **Nothing of this is ordered.**

## Forty lines to decide
For moments of the short Grapevine game in which nobody has a recorded voice, or fewer than four lines. **Not ordered.** The lines marked "yes" are not in the game yet and go in only together with their recording.

| When | Voice | Line | New text | File |
|---|---|---|---|---|
| Car taken | man | Don't shoot! Take the car! |  | vo_7cec44f4_man.wav |
| Car taken | woman | Don't shoot! Take the car! |  | vo_7cec44f4_woman.wav |
| Car taken | man | Take it! Just let me go! |  | vo_3bd4cd34_man.wav |
| Car taken | woman | Take it! Just let me go! |  | vo_3bd4cd34_woman.wav |
| Car taken | man | All right! I'm getting out! |  | vo_652ca2a1_man.wav |
| Robbed in the street | man | I've been robbed! Somebody stop them! |  | vo_66d749ba_man.wav |
| Robbed in the street | woman | I've been robbed! Somebody stop them! |  | vo_66d749ba_woman.wav |
| Robbed in the street | man | I worked all week for that money. |  | vo_0ca757af_man.wav |
| Robbed in the street | woman | I worked all week for that money. |  | vo_0ca757af_woman.wav |
| Robbed in the street | man | I'm going straight to the police! |  | vo_8427d43f_man.wav |
| Robbed in the street | woman | I'm going straight to the police! |  | vo_8427d43f_woman.wav |
| Hands up | man | All right! Here's my wallet! | yes | vo_9c4ce3d7_man.wav |
| Hands up | woman | All right! Here's my wallet! | yes | vo_9c4ce3d7_woman.wav |
| Hands up | man | Please don't shoot! That's all I have! | yes | vo_03d24625_man.wav |
| Hands up | woman | Please don't shoot! That's all I have! | yes | vo_03d24625_woman.wav |
| Running away | man | I'm getting out of here! |  | vo_d2aa317c_man.wav |
| Running away | woman | I'm getting out of here! |  | vo_d2aa317c_woman.wav |
| Running away | man | Somebody call the police! | yes | vo_4bd72edd_man.wav |
| Running away | woman | Somebody call the police! | yes | vo_4bd72edd_woman.wav |
| Somebody with a gun warns you | man | Drop the gun! |  | vo_fb1c51bc_man.wav |
| Somebody with a gun warns you | woman | Drop the gun! |  | vo_fb1c51bc_woman.wav |
| Somebody with a gun warns you | man | Stop, or I'll shoot! |  | vo_c9977dde_man.wav |
| Somebody with a gun warns you | woman | Stop, or I'll shoot! |  | vo_c9977dde_woman.wav |
| Clerk, your gun out | man | Please don't shoot! I'll give you what's in the till! |  | vo_6f21ac09_man.wav |
| Clerk, your gun out | woman | Please don't shoot! I'll give you what's in the till! |  | vo_6f21ac09_woman.wav |
| Police | deputy | You're under arrest! |  | vo_f000ab3a_deputy.wav |
| Police | deputy | Don't move! |  | vo_cd59d43d_deputy.wav |
| Police | deputy | Put that gun away! |  | vo_38e51cfc_deputy.wav |
| Police | deputy | Throw your guns down! |  | vo_053cbc5e_deputy.wav |
| Police | deputy | Hands behind your back. You're coming with me. |  | vo_eaad7f9b_deputy.wav |
| Police | deputy | Give up! You're surrounded! |  | vo_e1e1132b_deputy.wav |
| Police | deputy | Excuse me, what happened here? |  | vo_fce9e8aa_deputy.wav |
| Police | deputy | Is anybody hurt? |  | vo_48468d65_deputy.wav |
| Police | deputy | What kind of car did they have? |  | vo_df85a008_deputy.wav |
| Police, one is hit | policeman | I've been shot! |  | vo_8749ead1_policeman.wav |
| Police, one is hit | policeman | There's an officer down! Get a doctor! |  | vo_0a78af62_policeman.wav |
| Marshal | deputy | Hello again. I hope you like Grapevine. |  | vo_00173197_deputy.wav |
| Marshal | deputy | That's the alarm! Everybody get off the street! |  | vo_f7ec92ec_deputy.wav |
| Spoken to a second time | man | The bank's open again, but I keep my money at home. | yes | vo_4841e7c9_man.wav |
| Spoken to a second time | woman | My son wrote from California. He's found work picking oranges. |  | vo_8002f7ea_woman.wav |

40 recordings, 1207 characters
