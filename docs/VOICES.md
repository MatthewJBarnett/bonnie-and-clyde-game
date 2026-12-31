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

## To record: Grapevine
Lines that have never been recorded: the marshal, and what happens in shops. **Not final yet**: record them in one go when the coordinator says that the texts are final, with the exact text of that day, because the file name comes from the text. Tom Ledbetter is an old town marshal: slow, dry, friendly, with a little breath in the voice. The clerks speak with a gun pointed at them. What the players say to them is shown and not spoken.
| Who | Mood | Text | Where the text is |
|---|---|---|---|
| Abner Hobbs | afraid, but a little proud of the hen | There are only a few dollars in the till. The rest is in the box under Judith, my hen. | `twists.js`, hen |
| Abner Hobbs | talks to the hen, then relieved | All right. Move, Judith. Here's the box with the rest of the money. | `twists.js`, hen |
| Abner Hobbs | panicking | She pecks everybody but me, and my hands are shaking too much. Give me a moment. | `twists.js`, hen |
| Ellis Grover | nervous, quick | That's my telephone. If I don't answer, the operator will send somebody to look. | `twists.js`, guns_ring |
| Ellis Grover | into the telephone, forced cheerfulness | Hello? No, everything's all right here. I'm only busy with customers. Goodbye. | `twists.js`, guns_ring |
| Ellis Grover | into the telephone, voice breaking | Hello? I... I can't talk now. Please... | `twists.js`, guns_ring |
| any clerk (one man, one woman) | tired and bitter, almost friendly | The bank is going to take this shop from me next month. Take the money. I would rather give it to you, and I won't call anybody. | `twists.js`, friend |
| any clerk (one man, one woman) | polite, then a sudden shout | Come in, Mrs. Pruitt... No, wait! Don't come in! | `twists.js`, visitor |
| any clerk (one man, one woman) | frightened, resigned | That's all there is in the till. Business is bad. | `twists.js`, box |
| any clerk (one man, one woman) | gives up at once | All right! It's in the cigar box, behind the coffee. Here, take it. | `twists.js`, box |
| any clerk (one man, one woman) | desperate, lying badly | There isn't any more. I swear it. | `twists.js`, box |
| any clerk (one man, one woman) | slow, much too calm | Easy, now. I'm not doing anything. My hands are right here. | `twists.js`, gun |
| any clerk (one man, one woman) | gives up slowly | All right, all right. There's a shotgun under there. Take it. | `twists.js`, gun |
| any clerk (one man, one woman) | stubborn | I'm not moving. You'll have to come and get me. | `twists.js`, gun |
| any clerk (one man, one woman) | nervous, quick | That's the telephone. If I don't answer, the operator will send somebody to look. | `twists.js`, ring |
| any clerk (one man, one woman) | into the telephone, forced cheerfulness | Hello? No, everything's all right here. I'm only busy with a customer. Goodbye. | `twists.js`, ring |
| any clerk (one man, one woman) | into the telephone, voice breaking | Hello? I... I can't talk now. Please... | `twists.js`, ring |
| any clerk (one man, one woman) | nervous, apologising | That's my dog in the back yard. He barks when he hears strangers, and the neighbours know it. | `twists.js`, dog |
| any clerk (one man, one woman) | firm to the dog, then relieved | Quiet, Duke! Quiet! ... There. Good dog. | `twists.js`, dog |
| any clerk (one man, one woman) | shouting, close to tears | He won't listen to me when I'm scared! | `twists.js`, dog |
| any clerk (one man, one woman) | quiet, shocked | I know you. Your picture was in the newspaper. | `twists.js`, known |
| Marshal Tom Ledbetter | content | Good coffee as always. Thank you. | `DefaultGame.ini` |
| Marshal Tom Ledbetter | friendly, teasing | Hello, Abner. How is Judith? Is she laying again? | `DefaultGame.ini` |
| Marshal Tom Ledbetter | to himself | I need a shave, but not today. | `DefaultGame.ini` |
| Marshal Tom Ledbetter | sitting down with a sigh | I'll sit here for a moment. My feet hurt. | `DefaultGame.ini` |
| Marshal Tom Ledbetter | at the door, hopeful, then content | Did anybody call for me? No? Good. | `DefaultGame.ini` |
| Marshal Tom Ledbetter | friendly, but he means it | Good morning. I'm Marshal Tom Ledbetter. Please don't carry a gun in your hand in my town. | `BCMarshalSubsystem.cpp` |
| Marshal Tom Ledbetter | the same | Good afternoon. I'm Marshal Tom Ledbetter. Please don't carry a gun in your hand in my town. | `BCMarshalSubsystem.cpp` |
| Marshal Tom Ledbetter | the same | Good evening. I'm Marshal Tom Ledbetter. Please don't carry a gun in your hand in my town. | `BCMarshalSubsystem.cpp` |
| Marshal Tom Ledbetter | friendly | Hello again. I hope you like Grapevine. | `BCMarshalSubsystem.cpp` |
| Marshal Tom Ledbetter | helpful | If you need help, I'm always here on Main Street. | `BCMarshalSubsystem.cpp` |
| Marshal Tom Ledbetter | quiet, a small warning | It's a quiet town, and I want to keep it that way. | `BCMarshalSubsystem.cpp` |
| Marshal Tom Ledbetter | shouting down the street | That's the alarm! Everybody get off the street! | `BCMarshalSubsystem.cpp` |
| Mrs. Pruitt, a customer | screaming, running out | Help! They are robbing the shop! | `BCRobberySubsystem.cpp` |
| A farmer | annoyed, then shrugs | Closed again? All right. I'll come back tomorrow. | `posts.js`, farmer |
| A farmer | sees the guns, shouts | What's going on here? Help! It's a robbery! | `posts.js`, farmer |
| A customer | whispering | If we both run at the same time, they can't stop us. | `posts.js`, whisper |
| A customer | caught | All right, all right. I'm quiet. | `posts.js`, whisper |
| A customer | shouting | Now! Run! | `posts.js`, whisper |
| A policeman, or Marshal Tom Ledbetter | calm, curious | It's very quiet over there. I'll go and have a look. | `posts.js`, officer |
| A policeman, or Marshal Tom Ledbetter | friendly | Of course. Show me where it is. | `posts.js`, officer |
| A policeman, or Marshal Tom Ledbetter | ordering, loud | Drop your guns! This is a robbery! | `posts.js`, officer |
| A customer, older | short of breath | I can't breathe. Please, I have a weak heart. | `posts.js`, faint |
| A customer, older | relieved | Thank you. That's better. | `posts.js`, faint |
| A customer, older | panicking | I have to get out of here! | `posts.js`, faint |
| A woman from the town | a little disappointed | Oh. Then I'll buy my bread first. | `posts.js`, widow |
| A woman from the town | screaming | Oh, no! They have guns! Help! | `posts.js`, widow |
| A customer | half aloud, angry | There are only a few of them. Somebody should do something. | `posts.js`, hero |
| A customer | gives up | You're right. It isn't my money. | `posts.js`, hero |
| A customer | shouting, running | I'm going for help! | `posts.js`, hero |
| A bank clerk | very pleased | With pay? That's never happened before. Thank you! | `posts.js`, clerk_late |
| A bank clerk | shouting | Oh, no. Robbers! Help! | `posts.js`, clerk_late |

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
Record these after the story. They are what a player hears over and over on a street: hellos, weather, people who are frightened, police. A few library voices are enough: two men and two women for the street, one storekeeper of each sex, one older deputy, one young policeman, a preacher, a homeless man. Nobody imitates a real person. Speak plainly, with a light Texas sound at most.
- Where two speakers stand with a "/", record the line twice, once by a man and once by a woman, and put `_man` or `_woman` after the file name. The game cannot choose between the two yet, because short lines have no sound at all: that needs a small addition in `BCVoiceLines.cpp`.
- Only lines without a placeholder are here. If a text changes, its file name changes: `node assets-src/audio/line-id.mjs "text"`.
- Not in this list: news of the month (heard once), the ten playable characters, the marshal of Grapevine and the shouts in `BCLawMan.cpp`.

### How often a moment comes, and how soon a line returns
"Before" is the lines in the data + the old lines in `BCBarks.cpp`, which are gone. "Now" is lines for always + lines for some people, places or months. "Times" is an estimate from the chances and rest times in the code, for two hours on a busy street; nobody has measured it in the game. The game now remembers the last 160 lines and takes one that was not said lately, so a line comes back only when the others have been used. A person who has said hello is quiet for 4 to 7 minutes (before: a new try every 12 to 40 seconds).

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

| No. | Moment | Speaker | Mood | Text | File |
|---|---|---|---|---|---|
| 1 | greet | older man / middle-aged woman | calm, friendly | Hello. I haven't seen you in town before. | `vo_63dfbcdb` |
| 2 | greet | young man / young woman | calm, friendly | Hello there. Are you staying in town or passing through? | `vo_3bf6994a` |
| 3 | greet | old farmer / country woman | calm, friendly | Hello. Are you looking for somebody? | `vo_b3fb53a9` |
| 4 | greet | worker / older woman | calm, friendly | Excuse me, do you know what time it is? | `vo_52f7d038` |
| 5 | greet | older man / middle-aged woman | calm, friendly | Hello. Nice to see a new face here. | `vo_568175bc` |
| 6 | greet | young man / young woman | calm, friendly | Do you need directions? I've lived here all my life. | `vo_5ca03b14` |
| 7 | greet | old farmer / country woman | calm, friendly | Hello. The cafe has good pie, if you're hungry. | `vo_e1dc8311` |
| 8 | greet | worker / older woman | calm, friendly | Hello. How are you today? | `vo_ba38af1e` |
| 9 | greet | older man / middle-aged woman | calm, friendly | If you're looking for work, there isn't any here. I've asked everywhere. | `vo_dc6de38c` |
| 10 | greet | young man / young woman | calm, friendly | Hello. You can sit down here, if you like. I don't mind company. | `vo_f0507419` |
| 11 | greet | old farmer / country woman | calm, friendly | I'm sorry, I thought you were somebody I know. | `vo_941eb4a1` |
| 12 | greet | worker / older woman | calm, friendly | Have you come far? | `vo_8bc9fdd2` |
| 13 | greet | older man / middle-aged woman | calm, friendly | Hello. Can I help you? | `vo_7a72dff7` |
| 14 | greet | young man / young woman | calm, friendly | Good morning. | `vo_575b1d3a` |
| 15 | greet | man, about forty | calm, friendly | I've walked all over town today, and nobody needs a carpenter. | `vo_3a7370d4` |
| 16 | greet | young woman | calm, friendly | I'm waiting for my sister. Have you seen a lady in a green hat? | `vo_de4d4da6` |
| 17 | greet | old farmer | calm, friendly | Hello. I've driven in to sell my eggs. | `vo_4fe86424` |
| 18 | greet | worker, tired | calm, friendly | I just finished my shift. I'm going home to sleep. | `vo_78352d08` |
| 19 | greet | banker, stiff | calm, friendly | Good day. I'm sorry, I'm late for a meeting. | `vo_b0e1aa40` |
| 20 | greet | waitress, young | calm, friendly | My feet hurt. I have to stand all day in this job. | `vo_2026e34b` |
| 21 | greet | country woman, older | calm, friendly | Hello. Would you like to buy some butter? I made it yesterday. | `vo_82800b3d` |
| 22 | greet | young man / young woman | calm, friendly | Hello. You should wear a warmer coat in this weather. | `vo_17a49a89` |
| 23 | greet | old farmer / country woman | calm, friendly | Hello. Come and stand in the shade. It's cooler here. | `vo_e2f22626` |
| 24 | greet | worker / older woman | calm, friendly | Good morning. Did you sleep well? | `vo_79a70bee` |
| 25 | greet | man, about forty | calm, friendly | Would you have a match? Mine are wet. | `vo_b369d7f1` |
| 26 | greet | young woman | calm, friendly | Hello. I only came out to buy thread, and now I've bought soap too. | `vo_a67ad191` |
| 27 | greet_night | old farmer / country woman | quiet | Good evening. | `vo_9e17682e` |
| 28 | greet_night | worker / older woman | quiet | Good evening. It's late to be out walking. | `vo_3961628c` |
| 29 | greet_night | older man / middle-aged woman | quiet | I always take a walk after supper. | `vo_1d92b539` |
| 30 | greet_night | young man / young woman | quiet | If you want a train, the station's closed until morning. | `vo_09bafb67` |
| 31 | greet_night | old farmer / country woman | quiet | Good evening. I'm just locking up. | `vo_7e93da6d` |
| 32 | greet_night | worker / older woman | quiet | Oh! You frightened me. I didn't see you there. | `vo_e456c0fd` |
| 33 | greet_night | older man / middle-aged woman | quiet | Good evening. Do you know if the cafe's still open? | `vo_5855e23b` |
| 34 | greet_night | young man / young woman | quiet | I'm on my way home from work. I work late on weekdays. | `vo_31711490` |
| 35 | greet_night | old farmer / country woman | quiet | Good evening. Do you live near here? | `vo_e618bfc7` |
| 36 | greet | storekeeper, man / storekeeper, woman | friendly, at work | Good day. What would you like? | `vo_f5871bb0` |
| 37 | greet | storekeeper, man / storekeeper, woman | friendly, at work | Come in. Have a look around, and ask me if you need anything. | `vo_50fafd79` |
| 38 | greet | storekeeper, man / storekeeper, woman | friendly, at work | If you can't see what you want, I may have it in the back. | `vo_9753186e` |
| 39 | greet | storekeeper, man / storekeeper, woman | friendly, at work | Hello. I'll be with you in a minute. | `vo_ed80d149` |
| 40 | greet | storekeeper, man / storekeeper, woman | friendly, at work | Hello. How can I help you today? | `vo_2968e7a2` |
| 41 | greet | storekeeper, man / storekeeper, woman | friendly, at work | Come in. You're my first customer this hour. | `vo_32ad99d5` |
| 42 | greet | storekeeper, man / storekeeper, woman | friendly, at work | Take your time. I'm not busy. | `vo_2aea2df3` |
| 43 | greet | storekeeper, man / storekeeper, woman | friendly, at work | Is there anything special you're looking for? | `vo_1cfb7b14` |
| 44 | greet | storekeeper, man / storekeeper, woman | friendly, at work | Hello. Are you paying cash, or shall I write it down? | `vo_21433780` |
| 45 | greet | bank teller, man | friendly, at work | Good morning. Are you here to make a deposit? | `vo_0586b8d8` |
| 46 | greet | storekeeper, older woman | friendly, at work | We have fresh bread today, and canned beans for a nickel. | `vo_5eb5218f` |
| 47 | greet | waitress | friendly, at work | Sit anywhere you like. I'll bring you a menu. | `vo_224b6cb7` |
| 48 | greet | desk clerk, man | friendly, at work | Good evening. What name should I write down? | `vo_0977edc7` |
| 49 | greet | storekeeper, man / storekeeper, woman | friendly, at work | You can lock the garage from the inside, if you want to. | `vo_793138b9` |
| 50 | greet | garage man | friendly, at work | What can I do for you? Is something wrong with your car? | `vo_60c1d131` |
| 51 | greet | gunsmith, man | friendly, at work | Are you hunting rabbits, or something bigger? | `vo_c7b38d38` |
| 52 | greet | doctor, older man | friendly, at work | Good day. What's wrong with you? | `vo_3b245401` |
| 53 | greet | storekeeper, man / storekeeper, woman | friendly, at work | Do you need a new outfit? I can make you look like a different person. | `vo_925e1e33` |
| 54 | greet_night | storekeeper, man / storekeeper, woman | tired, friendly | Good evening. What can I get you? | `vo_faeeada7` |
| 55 | greet_night | storekeeper, man / storekeeper, woman | tired, friendly | Come in. I'm open a little longer tonight. | `vo_54458c62` |
| 56 | greet_night | storekeeper, man / storekeeper, woman | tired, friendly | You may be my last customer today. What do you need? | `vo_f5ced5cc` |
| 57 | greet | older deputy | official, not unfriendly | Good day. Are you folks just passing through? | `vo_4c822967` |
| 58 | greet | young policeman | official, not unfriendly | Drive slowly through town, please. There's a school here. | `vo_905460c7` |
| 59 | greet | older deputy | official, not unfriendly | Good day. Is everything all right? | `vo_0ee54c19` |
| 60 | greet | young policeman | official, not unfriendly | Hello. If you see anything strange, tell me about it. | `vo_b4a35e0b` |
| 61 | greet | older deputy | official, not unfriendly | Don't leave your car unlocked. We've had three stolen this month. | `vo_692b174e` |
| 62 | greet | young policeman | official, not unfriendly | Do you live here, or are you visiting? | `vo_0a1ed059` |
| 63 | greet | older deputy | official, not unfriendly | Please keep moving. Don't block the sidewalk. | `vo_df2df300` |
| 64 | greet | young policeman | official, not unfriendly | Hello. I'm on duty until ten tonight. | `vo_4b064241` |
| 65 | greet | older deputy | official, not unfriendly | We've had some trouble with thieves, so watch your wallet. | `vo_1a61e180` |
| 66 | greet | young policeman | official, not unfriendly | You can't park in front of the bank any more. It's a new rule. | `vo_643efec4` |
| 67 | greet | older deputy | official, not unfriendly | Good morning. Is everything all right here? | `vo_cfb35339` |
| 68 | greet | young policeman | official, not unfriendly | Good morning. I've just come on duty. | `vo_be3242b8` |
| 69 | greet_night | older deputy | official | Good evening. What are you doing out so late? | `vo_c21457c9` |
| 70 | greet_night | young policeman | official | Go home, please. It's late. | `vo_577b8dd7` |
| 71 | greet_night | older deputy | official | Good evening. I'm checking that all the doors are locked. | `vo_39f811af` |
| 72 | greet_night | young policeman | official | Good evening. Are you on your way home? | `vo_0113dcd0` |
| 73 | beg | homeless man, young | ashamed, low | Can you spare a dime? I haven't eaten since yesterday. | `vo_0d8e40bb` |
| 74 | beg | homeless man, old | ashamed, low | Excuse me, do you have any food you don't need? | `vo_432efd54` |
| 75 | beg | homeless man, young | ashamed, low | I used to have my own business. Now I'm asking strangers for money. | `vo_ddd898c6` |
| 76 | beg | homeless man, old | ashamed, low | Do you have any work for me? I'll do anything. | `vo_081c206f` |
| 77 | beg | homeless man, young | ashamed, low | Could you spare a nickel for a cup of coffee? | `vo_e04638e7` |
| 78 | beg | homeless man, old | ashamed, low | I can sharpen your knives, if you'll give me a dime. | `vo_4fe879ec` |
| 79 | beg | homeless man, young | ashamed, low | I'm trying to get home to my family. Can you help me? | `vo_3afbadf7` |
| 80 | beg | homeless man, old | ashamed, low | I'm sorry to ask you, but I'm hungry. | `vo_798075b9` |
| 81 | beg | homeless man, young | ashamed, low | I lost my job in the spring. Could you help me a little? | `vo_2204212b` |
| 82 | preach | preacher | loud, across the street | God sees what you do, even when the police don't! Repent! | `vo_3c7cb724` |
| 83 | preach | preacher | loud, across the street | Come in and pray with us! Everybody's welcome! | `vo_ab3ae956` |
| 84 | preach | preacher | loud, across the street | Are you hungry? We have soup at the church, and you don't have to pray for it! | `vo_6522df26` |
| 85 | preach | preacher | loud, across the street | Love your neighbor! He's as poor as you are! | `vo_6a5408e6` |
| 86 | preach | preacher | loud, across the street | Leave the whiskey alone, and go home to your children! | `vo_9a351fb8` |
| 87 | preach | preacher | loud, across the street | The Lord hasn't forgotten you! Don't you forget him! | `vo_9ff0c9bb` |
| 88 | preach | preacher | loud, across the street | You can lose your farm and still keep your soul! | `vo_2b91596b` |
| 89 | preach | preacher | loud, across the street | There's a service on Sunday at ten! Come as you are! | `vo_08785ce7` |
| 90 | preach | preacher | loud, across the street | Thou shalt not kill! Thou shalt not steal! | `vo_f446985e` |
| 91 | rain | old farmer / country woman | plain | At last! It hasn't rained here in weeks. | `vo_1199408a` |
| 92 | rain | worker / older woman | plain | The roof's leaking at home. I left buckets everywhere. | `vo_069a434c` |
| 93 | rain | older man / middle-aged woman | plain | This rain's good for the cotton. | `vo_71abba27` |
| 94 | rain | young man / young woman | plain | I forgot my umbrella, of course. | `vo_20daa259` |
| 95 | rain | old farmer | plain | I hope it rains all week. My field needs it. | `vo_66ae67e1` |
| 96 | rain | worker / older woman | plain | Come and stand under the awning until it stops. | `vo_e9821dbf` |
| 97 | heat | older man / middle-aged woman | worn out | The ice man's sold everything. There won't be any more until tomorrow. | `vo_4d59e66e` |
| 98 | heat | young man / young woman | worn out | It's too hot to walk. I'm going to sit down for a while. | `vo_b3483b44` |
| 99 | heat | old farmer / country woman | worn out | It was still ninety degrees at midnight. | `vo_5073c926` |
| 100 | heat | worker / older woman | worn out | Have you got any water? I feel dizzy. | `vo_6974c87b` |
| 101 | heat | older man / middle-aged woman | worn out | Don't touch that car. The metal will burn your hand. | `vo_4c7da4d6` |
| 102 | heat | young man / young woman | worn out | I've never known it as hot as this. | `vo_4fecdced` |
| 103 | cold | old farmer / country woman | shivering | I can see my own breath. | `vo_7acc6ec9` |
| 104 | cold | worker / older woman | shivering | I can't feel my fingers. | `vo_976bce89` |
| 105 | cold | older man / middle-aged woman | shivering | We're all sleeping in the kitchen, because of the stove. | `vo_319404fe` |
| 106 | cold | young man / young woman | shivering | Have you got gloves? You'll need them today. | `vo_865f196e` |
| 107 | cold | old farmer / country woman | shivering | I put newspaper in my shoes. It keeps my feet warm. | `vo_d993178f` |
| 108 | dust | worker / older woman | coughing, hurried | There's a dust storm coming! Get indoors! | `vo_416bd092` |
| 109 | dust | older man / middle-aged woman | coughing, hurried | I can't see the other side of the street! | `vo_b91e7dfe` |
| 110 | dust | young man / young woman | coughing, hurried | Cover your mouth, or you'll be coughing all night! | `vo_dd7bcb1e` |
| 111 | dust | old farmer / country woman | coughing, hurried | Hold on to me, so we don't lose each other! | `vo_42e7e3af` |
| 112 | dust | worker / older woman | coughing, hurried | Close the windows! It gets into everything! | `vo_46d9b0b8` |
| 113 | bye | older man / middle-aged woman | friendly | I have to go home and cook supper. | `vo_63956532` |
| 114 | bye | young man / young woman | friendly | I have to get back to work. Goodbye. | `vo_8bc97371` |
| 115 | bye | old farmer / country woman | friendly | Goodbye. Take care of yourself. | `vo_e6118632` |
| 116 | bye | worker / older woman | friendly | It was nice talking to you, but I have to go. | `vo_2c279f09` |
| 117 | bye | older man / middle-aged woman | friendly | I'm sorry, I really have to go now. | `vo_006db504` |
| 118 | tip_clear | young man / young woman | low | I haven't seen any police today. | `vo_d84f0bd7` |
| 119 | tip_clear | old farmer / country woman | low | There aren't any police here now, but they do come by. | `vo_fd728007` |
| 120 | tip_clear | worker / older woman | low | It's quiet. I haven't seen a police car for hours. | `vo_53bd6ad2` |
| 121 | tip_clear | older man / middle-aged woman | low | I don't think there are any police near here. | `vo_075be3bc` |
| 122 | nearmiss | young man / young woman | shocked, shouted | You nearly ran me over! | `vo_d68d17e7` |
| 123 | nearmiss | old farmer / country woman | shocked, shouted | Watch where you're driving! | `vo_d736a4be` |
| 124 | nearmiss | worker / older woman | shocked, shouted | Look out! | `vo_70e3c2d5` |
| 125 | nearmiss | older man / middle-aged woman | shocked, shouted | Slow down! There are people walking here! | `vo_98edd7e8` |
| 126 | nearmiss | young man / young woman | shocked, shouted | You could have killed me! | `vo_78e6805b` |
| 127 | nearmiss | old farmer / country woman | shocked, shouted | Are you trying to hit me? | `vo_bebfc320` |
| 128 | nearmiss | worker / older woman | shocked, shouted | Get off the sidewalk! | `vo_54fded2c` |
| 129 | nearmiss | older man / middle-aged woman | shocked, shouted | Look at the road when you drive! | `vo_022b4824` |
| 130 | nearmiss | young man / young woman | shocked, shouted | Stop! There's a child here! | `vo_af867094` |
| 131 | gawk | old farmer / country woman | alarmed | That wasn't thunder. Those were gunshots. | `vo_c0014087` |
| 132 | gawk | worker / older woman | alarmed | Somebody should call the police. | `vo_d9aa51a3` |
| 133 | gawk | older man / middle-aged woman | alarmed | What's happening over there? Is somebody hurt? | `vo_2dfa5ec6` |
| 134 | gawk | young man / young woman | alarmed | Did you hear that? It came from over there. | `vo_42129682` |
| 135 | gawk | old farmer / country woman | alarmed | Everybody's running. What's going on? | `vo_71682563` |
| 136 | gawk | worker / older woman | alarmed | Is that a fire, or an accident? | `vo_94069e2b` |
| 137 | gawk | older man / middle-aged woman | alarmed | Come back here! It could be dangerous! | `vo_b658bf0f` |
| 138 | gawk | young man / young woman | alarmed | Can you see anything from there? | `vo_0d36a212` |
| 139 | flee | old farmer / country woman | screamed, running | They've got guns! Run! | `vo_c3c1f51b` |
| 140 | flee | worker / older woman | screamed, running | Leave the shopping, and run! | `vo_1600b256` |
| 141 | flee | older man / middle-aged woman | screamed, running | Run! Get inside! | `vo_425b6482` |
| 142 | flee | young man / young woman | screamed, running | Somebody's shooting! Get away from here! | `vo_4c8194e4` |
| 143 | flee | old farmer / country woman | screamed, running | Where are the children? Get the children inside! | `vo_de8b5fda` |
| 144 | flee | worker / older woman | screamed, running | Don't stop! Keep running! | `vo_1e2ede43` |
| 145 | flee | older man / middle-aged woman | screamed, running | Get away from the windows! | `vo_7564a18a` |
| 146 | flee | young man / young woman | screamed, running | Come with me! In here, quickly! | `vo_80180a2e` |
| 147 | flee | old farmer / country woman | screamed, running | Help! They're shooting at people! | `vo_ad749c23` |
| 148 | scared_gun | worker / older woman | afraid | Please don't point that gun at me! | `vo_2aa916ee` |
| 149 | scared_gun | older man / middle-aged woman | afraid | All right! I'm not moving! Please don't shoot! | `vo_41625448` |
| 150 | scared_gun | young man / young woman | afraid | Put the gun down. Nobody here wants to hurt you. | `vo_753aa7fa` |
| 151 | scared_gun | old farmer / country woman | afraid | Look out! That person has a gun! | `vo_afe852e9` |
| 152 | scared_gun | worker / older woman | afraid | Please put that away. There are children here. | `vo_13670042` |
| 153 | scared_gun | older man / middle-aged woman | afraid | I don't have any money! Please don't shoot! | `vo_8e6cf5b7` |
| 154 | scared_gun | young man / young woman | afraid | What do you want? I'll do what you say! | `vo_7c22386c` |
| 155 | cower | old farmer / country woman | whispered, crying | I haven't seen your face! I won't tell anybody! | `vo_68b9852d` |
| 156 | cower | worker / older woman | whispered, crying | Please don't hurt me. I have children. | `vo_291bb81a` |
| 157 | cower | older man / middle-aged woman | whispered, crying | Are they gone? Is it safe to get up? | `vo_9b538308` |
| 158 | cower | young man / young woman | whispered, crying | Please, God, let me get home tonight. | `vo_f8297a16` |
| 159 | cower | old farmer / country woman | whispered, crying | I don't want to die here! | `vo_5beec34e` |
| 160 | cower | worker / older woman | whispered, crying | Please stop shooting! Please stop! | `vo_bc99a89a` |
| 161 | plead | older man / middle-aged woman | afraid | That's the money for my wife's medicine. Please don't take it. | `vo_541ff983` |
| 162 | plead | young man / young woman | afraid | You can have my watch, but it doesn't work. | `vo_3cf58146` |
| 163 | plead | old farmer / country woman | afraid | I only have a dime. Take it, and please let me go. | `vo_307b037c` |
| 164 | plead | worker / older woman | afraid | Here, take my money! Just don't hurt me! | `vo_d1cc443d` |
| 165 | plead | older man / middle-aged woman | afraid | Please, I have to buy food with that. | `vo_4a818860` |
| 166 | calm | young man / young woman | shaken | Is everybody all right? Is anybody hurt? | `vo_bd4bf668` |
| 167 | calm | old farmer / country woman | shaken | It's over now. My hands are still shaking. | `vo_993326b7` |
| 168 | calm | worker / older woman | shaken | I think they've gone. | `vo_e9e525fd` |
| 169 | calm | older man / middle-aged woman | shaken | I'm all right. I just need to sit down. | `vo_f36e9f03` |
| 170 | challenge | young policeman | firm | Stop there. Take your hand out of your coat, slowly. | `vo_e27023a7` |
| 171 | challenge | older deputy | firm | Stop! I want to talk to you. | `vo_3e4a0e0a` |
| 172 | challenge | young policeman | firm | Stand still and show me your hands. | `vo_8926c27c` |
| 173 | challenge | older deputy | firm | What are you doing here? | `vo_84cb8176` |
| 174 | challenge | young policeman | firm | Stay where you are, please. What's your name? | `vo_aca47381` |
| 175 | challenge | older deputy | firm | You there! Come here a minute! | `vo_9e4c1d0f` |
| 176 | challenge | young policeman | firm | You aren't allowed in here. Turn round and leave. | `vo_b5e614df` |
| 177 | challenge | older deputy | firm | Don't take another step! | `vo_1bc16cfa` |
| 178 | spotted | young policeman | shouted | It's them! Call for help! | `vo_402d62a8` |
| 179 | spotted | older deputy | shouted | Police! Put your hands up! | `vo_ca813aac` |
| 180 | spotted | young policeman | shouted | Police! Drop your gun! | `vo_12e671af` |
| 181 | spotted | older deputy | shouted | Stop right there, or I'll shoot! | `vo_0cf44192` |
| 182 | spotted | young policeman | shouted | There they are! Don't let them get away! | `vo_4c05f834` |
| 183 | spotted | older deputy | shouted | They have guns! Be careful! | `vo_ccb054f5` |
| 184 | spotted | young policeman | shouted | This is the police! Give yourselves up! | `vo_8f95913f` |
| 185 | lost | older deputy | out of breath | They were here a minute ago. Search the street! | `vo_36c39339` |
| 186 | lost | young policeman | out of breath | Did anybody see which way they went? | `vo_0ffac06e` |
| 187 | lost | older deputy | out of breath | We've lost them, Sergeant. | `vo_f7675b8e` |
| 188 | lost | young policeman | out of breath | I can't see them any more! | `vo_23b89262` |
| 189 | lost | older deputy | out of breath | Where did they go? | `vo_39cce7de` |
| 190 | lost | young policeman | out of breath | They can't have gone far. Spread out! | `vo_45fe4e56` |
| 191 | lost | older deputy | out of breath | Which way did they go? Did you see? | `vo_79824229` |
| 192 | lost | young policeman | out of breath | Stop shooting! They've gone! | `vo_edea69b9` |
| 193 | search | older deputy | low, careful | Look behind that wall. | `vo_d274e56d` |
| 194 | search | young policeman | low, careful | Try that door, but stand to one side of it. They have guns. | `vo_deb7e2cb` |
| 195 | search | older deputy | low, careful | Look inside the cars too. | `vo_441831e4` |
| 196 | search | young policeman | low, careful | Come out with your hands up! We know you're here! | `vo_f5d2bb29` |
| 197 | search | older deputy | low, careful | Look down that alley. | `vo_99319fb0` |
| 198 | search | young policeman | low, careful | I'll take this side of the street. You take the other. | `vo_2c8d9043` |
| 199 | search | older deputy | low, careful | I heard something over there. | `vo_76b2b716` |
| 200 | search | young policeman | low, careful | Stay close to me. They could be anywhere. | `vo_bb668e74` |
