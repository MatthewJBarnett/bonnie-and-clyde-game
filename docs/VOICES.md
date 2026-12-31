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
