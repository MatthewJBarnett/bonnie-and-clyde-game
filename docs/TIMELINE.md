# When everything happens
One calendar for the whole game. Day 0 is Tuesday, 1 March 1932. `node tools/timeline-check.mjs` reads every text against it and names what cannot be known or true on its day.

## Decisions
- **The date waits for the story** (coordinator for the owner, 31 December 2026). Days pass up to the day of the chapter that comes next and not beyond it. Then hours, weather, sleep and routines go on, but the date stands still until that chapter is played, and everything dated later stays closed. The first time it happens a note says which chapter it is and how to start it; the journal says it as well. With friends the host's chapter counts. In the Grapevine game nothing waits.
  - In the code `Day` counts the days lived and never stands still: rent, heat, prices of the day, repairs, ripples, memories. The date is `GetDateDay()` or `GetDate()`: chapters, jobs, news, signs, fashions, who is where. Ask for the date when it is about history, for `Day` when something lasts a number of days. `FBCDateMark` in `BCGameFramework.h` keeps both together, replicated and saved.
  - Weekdays go on while the date waits, or a shop would be shut for ever, and agree with the date again when it moves.
- **1930 is on the calendar too.** The three first chapters have negative days (`requires.rememberedDay`, worked out from the date): -781, -748, -721. The game goes from one to the next by itself, and from 11 March 1930 to 1 March 1932 with the card "Two years later. Clyde came home from prison four weeks ago." In 1930 there is only the story: no side jobs, encounters, secrets, rumours or favours. Radio scripts are only heard with their own `from` and `before` (five in `radio/wdt.js`); cars built later are not on the road; sun, season and weather follow the date. Residents who speak of Bonnie and Clyde as outlaws carry `from=1932-03`.
- **Time only goes forward.** No mission changes the date. The three chapters of 1930 are played first and lie before the calendar. The one look back inside a chapter is in `st_09`: sepia, with the card "Clyde remembers: Eastham prison farm, 1931".
- **"Anyone, any time"** (owner, 31 December 2026): all ten characters can be chosen on every date. Nothing is greyed out, and nobody is asked to change. The character page says: "You can play anyone at any time. The main story follows Bonnie and Clyde."
- **Nobody is mourned to their face.** While somebody plays Buck or Blanche, lines that speak of them as dead or in prison are left out: `> unless cast buck` on a line, `jump(label,'cast_blanche')` for a whole part (`docs/ARCHITECTURE.md`, "Any crew"). Papers and radio are strict and print what happened.
- **For everybody whom nobody plays the calendar is strict:** residents, side characters, news, radio, police.
- **The Grapevine game begins on Monday, 29 May 1933** (`[TownGame] FirstDay`), between `st_18` and `st_19`: all ten were alive and free on that day.

## The story
A chapter opens on its day and never closes.
| Chapter | Date | Title |
|---|---|---|
| `st_01_hot_chocolate` | 10 January 1930 | Hot Chocolate |
| `st_01b_good_cup` | 12 February 1930 | The Cup on the Drainer |
| `st_02_borrowed_pistol` | 11 March 1930 | The Borrowed Pistol |
| `st_03_two_toes_short` | 1 March 1932 | Two Toes Short |
| `st_04_mule_escape` | 19 April 1932 | A Pair of Mules |
| `st_05_guitar_strings` | 30 April 1932 | A Set of Guitar Strings |
| `st_05b_no_bill` | 17 June 1932 | Fourteen Glasses |
| `st_06_stringtown` | 5 August 1932 | The Last Dance at Stringtown |
| `st_07_aunt_nettie` | 14 August 1932 | Peach Ice Cream |
| `st_08_birthday` | 1 October 1932 | Twenty-Two |
| `st_09_cotton_rows` | 9 December 1932 | The Cotton Rows |
| `st_10_red_beans` | 10 December 1932 | Red Beans |
| `st_11_christmas_boy` | 25 December 1932 | The Boy Who Came for Christmas |
| `st_12_red_lamp` | 6 January 1933 | The Lamp in the Window |
| `st_13_full_pardon` | 22 March 1933 | A Full Pardon |
| `st_14_house_rules` | 7 April 1933 | House Rules |
| `st_15_the_cigar` | 11 April 1933 | The Cigar |
| `st_16_thirteenth_of_april` | 13 April 1933 | The Thirteenth of April |
| `st_17_developed` | 17 April 1933 | Developed |
| `st_18_undertaker` | 27 April 1933 | Mr. Purvis, Undertaker |
| `st_19_wellington` | 10 June 1933 | The Bridge That Wasn't There |
| `st_20_burn_salve` | 15 June 1933 | Burn Salve |
| `st_21_enid_armory` | 7 July 1933 | Too Many Guns |
| `st_22_red_crown` | 19 July 1933 | The Red Crown |
| `st_23_dexfield_park` | 24 July 1933 | Dexfield Park |
| `st_24_cumies_birthday` | 21 November 1933 | Cumie's Birthday |
| `st_24b_no_dogs` | 22 November 1933 | No Dogs |
| `st_25_inner_tube` | 14 January 1934 | The Inner Tube |
| `st_26_the_door` | 16 January 1934 | That Door |
| `st_27_shares` | 27 February 1934 | Shares |
| `st_28_the_quiet_man` | 10 March 1934 | The Quiet Man |
| `st_29_easter` | 1 April 1934 | Easter Sunday |
| `st_30_mud` | 6 April 1934 | Tell the Public |
| `st_31_trails_end` | 6 May 1934 | The Last Page |
| `st_32_black_lake` | 21 May 1934 | A House with a Porch |
| `st_33_sailes_road` | 23 May 1934 | Sailes Road |
| `st_34_the_wheel` | 22 May 1934 | What They Drive |
| `st_35_sixteen_seconds` | 23 May 1934 | Sixteen Seconds |
| `st_36_red_beans_again` | 26 May 1934 | Wherever You Can Walk To |
| `st_37_two_cups` | Another spring | Two Cups |

`st_34` to `st_37` are the other road from `st_32` (`docs/STORY_SECRET.md`).

## People
| Who | Free and there | Then |
|---|---|---|
| Clyde | from `st_01`; in prison April 1930 to February 1932 | killed 23 May 1934 |
| Bonnie | from `st_01`; in jail 20 April to 17 June 1932; limps from 10 June 1933 | killed 23 May 1934 |
| Buck | 22 March to 24 July 1933 | dies 29 July 1933 |
| Blanche | 22 March to 24 July 1933 | in prison for the rest of the story |
| W.D. Jones | 25 December 1932 to early September 1933 | arrested November 1933 |
| Raymond Hamilton | spring to early December 1932, and 16 January to 27 February 1934 | in prison in between; caught again 25 April 1934 |
| Henry Methvin | 16 January to 21 May 1934 | with his parents |
| Frank Hamer | hunts from February 1934; before that a private man | |
| Dillinger | paroled 22 May 1933 | |
| Nelson | escaped February 1932 | |
| Floyd, Kelly, Kate Barker, Stephanie St. Clair | free on 29 May 1933 | |

## The laws of the time
Hoover until 4 March 1933, then Roosevelt. All banks closed 6 to 13 March 1933. Beer legal from 7 April 1933. Gold handed in by 1 May 1933. Prohibition ends 5 December 1933.

## When a friend plays Buck or Blanche in 1933
Read from the code, not played.
| Where | What happens |
|---|---|
| Chapters with Buck or Blanche | The friend takes the part: no second Buck is made, also when the friend joins in the middle |
| Jobs that Buck or Blanche gives | There was a second one, the giver. Mended: W.D. gives the job while a friend is that person |
| `st_22`, shot in the head; `st_23`, dying | Only the scene lies down. Afterwards the friend stands up, can fight and is not taken out of the game. "Carry Buck" is done when the friend walks to the place |
| After `st_23` | The friend plays on as Buck or Blanche. The mourning lines of `st_24` and `st_32` are left out; with Blanche there, her letter is not read |
| Alone as Buck or Blanche | A chapter turns the player into the person it is written for, Clyde or Bonnie |

## Side missions
"Open" means that it can be taken at any later time; its card then shows the day on which it is played. A job tied to a day closes after it. "Lie low until there is news" stops on such a day, too, so that nobody sleeps past it.
| Mission | Opens | Closes | After | Tied to |
|---|---|---|---|---|
| `sm_driving_01` | 1 Mar 1932 | open |  | Tuesday, the evening on which Captain Teller collects |
| `sm_robbery_paste` | 2 Mar 1932 | open |  |  |
| `sm_bounty_dead_only` | 4 Mar 1932 | open |  |  |
| `sm_dustbowl_lion` | 2 Mar 1932 | open |  |  |
| `sm_moonshine_corn` | 2 Mar 1932 | open |  |  |
| `sm_people_burial` | 8 Mar 1932 | open |  |  |
| `sm_robbery_yoder` | 4 Mar 1932 | open |  | the season of dust storms |
| `sm_robbery_manna` | 18 Mar 1932 | open |  | a Friday: the payroll |
| `sm_dustbowl_sins` | 8 Mar 1932 | open |  |  |
| `sm_gang_letter` | 22 Apr 1932 | 16 Jun 1932 | `st_04_mule_escape` | Bonnie is in jail |
| `sm_gang_wheel` | 15 May 1932 | 16 Jun 1932 | `st_05_guitar_strings` | Bonnie is in jail |
| `sm_gang_third_floor` | 1 May 1932 | 16 Jun 1932 | `st_05_guitar_strings` | Bonnie is in jail; Clyde's third time at the jail, as `st_05b` says |
| `sm_driving_02` | 19 Jun 1932 | open |  |  |
| `bk_grapevine` (contributor 2) | 1 Jul 1932 | open |  |  |
| `sm_law_alibi` | 1 Jul 1932 | open |  |  |
| `sm_driving_04` | 1 Jul 1932 | open |  |  |
| `bk_gibsland` (contributor 2) | 1 Aug 1932 | open | `bk_grapevine` |  |
| `sm_dustbowl_rain` | 1 Aug 1932 | open |  |  |
| `sm_gang_ray_suit` | 1 Aug 1932 | 1 Nov 1932 |  | Raymond is there; ends with `st_10` |
| `sm_moonshine_jake` | 1 Aug 1932 | open |  |  |
| `sm_people_general_delivery` | 6 Aug 1932 | open |  |  |
| `sm_robbery_payday` | 1 Sep 1932 | open |  |  |
| `sm_bounty_bayou_keeps` | 2 Sep 1932 | open |  |  |
| `sm_driving_03` | 2 Sep 1932 | open |  |  |
| `sm_law_costs` | 9 Sep 1932 | open |  |  |
| `sm_showbiz_five_dollars` (contributor 2) | 12 Sep 1932 | open |  |  |
| `sm_mystery_pond` (contributor 2) | 17 Sep 1932 | open |  |  |
| `sm_dustbowl_scarecrow` | 22 Sep 1932 | open |  | the cotton harvest |
| `sm_bounty_blue_cypress` | 22 Sep 1932 | open |  |  |
| `bk_boise` (contributor 2) | 1 Oct 1932 | open | `bk_grapevine` |  |
| `sm_dustbowl_witch` | 1 Oct 1932 | open |  |  |
| `sm_moonshine_hearse` | 1 Oct 1932 | open |  |  |
| `sm_law_file` | 2 Oct 1932 | open | `st_08_birthday` |  |
| `sm_mystery_limited` (contributor 2) | 14 Oct 1932 | open |  |  |
| `sm_showbiz_picture` (contributor 2) | 20 Oct 1932 | open |  |  |
| `sm_bounty_receipts` | 27 Oct 1932 | open | `sm_bounty_dead_only` |  |
| `bk_kilgore` (contributor 2) | 1 Nov 1932 | open | `bk_grapevine` |  |
| `sm_driving_05` | 1 Nov 1932 | open |  |  |
| `sm_moonshine_sugar` | 1 Nov 1932 | open |  |  |
| `sm_mystery_vim` (contributor 2) | 3 Nov 1932 | open |  |  |
| `sm_people_breadline` | 14 Nov 1932 | open |  |  |
| `sm_driving_06` | 1 Dec 1932 | open |  |  |
| `sm_dustbowl_pike` | 1 Dec 1932 | open | `sm_dustbowl_witch` |  |
| `sm_showbiz_box` (contributor 2) | 3 Dec 1932 | open |  |  |
| `sm_mystery_ninth` (contributor 2) | 9 Dec 1932 | open | `sm_mystery_limited` |  |
| `sm_law_prints` | 11 Dec 1932 | open |  |  |
| `sm_showbiz_labels` (contributor 2) | 19 Dec 1932 | open | `sm_showbiz_five_dollars` |  |
| `sm_robbery_coat` | 30 Dec 1932 | 31 Dec 1932 | `sm_robbery_paste` | New Year's Eve |
| `sm_gang_wd_nickel` | 31 Dec 1932 | 23 Aug 1933 |  | W.D. is there; ends with `st_24` |
| `sm_dustbowl_serum` | 5 Jan 1933 | open |  |  |
| `sm_mystery_ghost` (contributor 2) | 14 Jan 1933 | open |  |  |
| `sm_people_house` | 20 Jan 1933 | open |  |  |
| `sm_bounty_dollar_posse` | 25 Jan 1933 | open |  |  |
| `bk_joplin` (contributor 2) | 1 Feb 1933 | open | `bk_grapevine` |  |
| `sm_moonshine_recipe` | 1 Feb 1933 | open |  |  |
| `sm_driving_07` | 4 Feb 1933 | open |  |  |
| `sm_bounty_the_count` | 9 Feb 1933 | open | `st_09_cotton_rows` |  |
| `sm_people_cellar` | 12 Feb 1933 | open |  |  |
| `sm_law_penny` | 14 Feb 1933 | open |  |  |
| `sm_mystery_cave` (contributor 2) | 24 Feb 1933 | open |  |  |
| `sm_bounty_nobody_down_there` | 1 Mar 1933 | open |  |  |
| `sm_robbery_express` | 4 Mar 1933 | 5 Mar 1933 | `sm_robbery_coat` | the night before the banks close |
| `sm_driving_09` | 6 Mar 1933 | open |  |  |
| `bk_dallas` (contributor 2) | 8 Mar 1933 | open | `bk_gibsland`, `bk_boise`, `bk_kilgore`, `bk_joplin` |  |
| `sm_dustbowl_crane` | 8 Mar 1933 | 13 Mar 1933 | `sm_dustbowl_pike` | the bank holiday |
| `sm_showbiz_other_side` (contributor 2) | 18 Mar 1933 | open | `sm_showbiz_labels` |  |
| `sm_gang_wd_thursday` | 22 Mar 1933 | 13 Apr 1933 | `st_13_full_pardon` | Buck and Blanche are there; ends with `st_23` |
| `sm_gang_buck_honest` | 22 Mar 1933 | 13 Apr 1933 | `st_13_full_pardon` | Buck and Blanche are there; ends with `st_23` |
| `sm_mystery_aboard` (contributor 2) | 25 Mar 1933 | open | `sm_mystery_ninth` |  |
| `sm_people_dust_card` | 2 Apr 1933 | open |  |  |
| `sm_robbery_beer` | 6 Apr 1933 | 6 Apr 1933 |  | the last night before beer is legal |
| `sm_people_strike` | 11 Apr 1933 | open | `sm_people_dust_card` |  |
| `sm_gang_blanche_snowball` | 17 Apr 1933 | 17 Jul 1933 | `st_16_thirteenth_of_april` | Buck and Blanche are there; ends with `st_23` |
| `sm_showbiz_hour` (contributor 2) | 27 Apr 1933 | open |  |  |
| `sm_mystery_calico` (contributor 2) | 29 Apr 1933 | open |  |  |
| `sm_bounty_wrong_man_out` | 30 Apr 1933 | open |  |  |
| `sm_driving_08` | 30 Apr 1933 | open |  |  |
| `sm_gang_buck_supper` | 30 Apr 1933 | 17 Jul 1933 | `st_16_thirteenth_of_april` | Buck and Blanche are there; ends with `st_23` |
| `sm_moonshine_drain` | 1 May 1933 | open |  |  |
| `sm_bounty_paid_in_full` | 5 May 1933 | open | `sm_bounty_receipts` |  |
| `sm_law_dime` | 7 May 1933 | open |  |  |
| `sm_gang_blanche_testimony` | 10 May 1933 | 17 Jul 1933 | `st_16_thirteenth_of_april` | Buck and Blanche are there; ends with `st_23` |
| `sm_people_widow` | 14 May 1933 | 14 May 1933 | `st_12_red_lamp` | Mother's Day |
| `sm_dustbowl_green` | 15 May 1933 | open |  |  |
| `sm_robbery_house` | 22 May 1933 | open |  |  |
| `gv_opening` | 29 May 1933 | open |  |  |
| `sm_showbiz_hat` (contributor 2) | 2 Jun 1933 | open |  |  |
| `sm_law_everybody` | 23 Jun 1933 | 17 Jul 1933 | `st_20_burn_salve` | before Buck is shot |
| `sm_gang_third_july` | 24 Jun 1933 | 17 Jul 1933 | `sm_gang_blanche_snowball`, `st_19_wellington` | Buck and Blanche are there; ends with `st_23` |
| `sm_moonshine_dry` | 1 Jul 1933 | 11 Jul 1933 |  | the vote on beer is on 11 July |
| `sm_showbiz_carnival` (contributor 2) | 19 Aug 1933 | open |  |  |
| `sm_moonshine_strike` | 1 Sep 1933 | open |  |  |
| `sm_people_visiting` | 3 Sep 1933 | open |  |  |
| `sm_law_picture` | 8 Sep 1933 | 1 Dec 1933 |  | the film is shot then |
| `sm_robbery_circus` | 12 Sep 1933 | open |  |  |
| `sm_mystery_glove` (contributor 2) | 9 Oct 1933 | open |  |  |
| `sm_people_masks` | 31 Oct 1933 | 31 Oct 1933 |  | Halloween |
| `sm_bounty_last_supper` | 1 Nov 1933 | open |  |  |
| `sm_driving_10` | 1 Nov 1933 | open | `sm_driving_04` |  |
| `sm_dustbowl_forty` | 1 Nov 1933 | open |  |  |
| `sm_showbiz_understudies` (contributor 2) | 4 Nov 1933 | open |  |  |
| `sm_mystery_short` (contributor 2) | 17 Nov 1933 | open |  |  |
| `sm_law_stories` | 25 Nov 1933 | open | `st_24b_no_dogs` |  |
| `sm_moonshine_lastcall` | 5 Dec 1933 | 6 Dec 1933 | `sm_moonshine_corn`, `sm_moonshine_hearse` | the end of Prohibition |
| `sm_robbery_inventory` | 26 Dec 1933 | open |  |  |
| `sm_moonshine_table` | 2 Jan 1934 | open |  |  |
| `sm_law_badge` | 13 Jan 1934 | open |  |  |
| `sm_gang_ray_marker` | 5 Feb 1934 | open | `st_26_the_door` | only while Raymond is in the gang (`st_26` to `st_27`) |
| `sm_people_hooverville` | 8 Feb 1934 | open |  |  |
| `sm_showbiz_river` (contributor 2) | 10 Feb 1934 | open |  |  |
| `sm_mystery_tree` (contributor 2) | 12 Feb 1934 | open |  |  |
| `sm_bounty_black_blizzard` | 1 Mar 1934 | open |  |  |
| `sm_moonshine_line` | 1 Mar 1934 | open |  |  |
| `sm_robbery_ledger` | 6 Mar 1934 | open |  |  |
| `sm_showbiz_autograph` (contributor 2) | 9 Mar 1934 | open |  |  |
| `sm_gang_henry_fish` | 16 Mar 1934 | open | `st_28_the_quiet_man` | ends with `st_32`: Henry is gone |
| `sm_law_line` | 5 Apr 1934 | open | `sm_law_prints` |  |
| `sm_driving_11` | 10 Apr 1934 | open | `sm_driving_04`, `sm_driving_10` |  |
| `sm_gang_henry_dove` | 11 Apr 1934 | open | `sm_gang_henry_fish`, `st_29_easter` | ends with `st_32`: Henry is gone |
| `sm_law_pins` | 23 Apr 1934 | 5 May 1934 | `sm_law_line`, `st_22_red_crown`, `st_28_the_quiet_man` | three weeks before Mother's Day |
| `sm_dustbowl_sky` | 8 May 1934 | 11 May 1934 |  | the great storm |

## Other texts
| What | How it is dated |
|---|---|
| Encounters | `requires.afterDay`, `beforeDay` and months; follow-ups wait for the flag of the first one |
| Residents | `[1934-03] text` or `[sm_x] text`: not said before |
| Barks, news, radio, signs | `from`, `before`, `after` |
| Ripples | follow what the player did, so they have no date |

## How the player knows when it is
| Where | What it shows |
|---|---|
| Under the small map, on the pause page, on arriving in a town | day, month, year and hour. The chapters of 1930 have their own days, for example 10 January 1930 |
| The page and card of a chapter | its date, and one or two sentences on what has happened since |
| Card of a side job | today's date (new; it showed the month the job was written for) |
| After sleeping or lying low for two days or more | the new date in the middle of the screen, and "10 weeks later" (new) |
| Newspaper | the day of the issue |
| Journal | the date of the chapter, or the day on which something opens |

## Open
