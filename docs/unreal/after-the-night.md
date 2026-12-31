# After the night: the first ten chapters, read again
31 December 2026, `st_01` to `st_10` with everything added in the last hours: `_friends.js`, being late, the reasons for failing, the card of the two years, `side_nights.js`. Read in text and code, not played. Nothing was changed. "Recorded" means that the line exists as audio and stays.

**In short:** it still tells one story in one voice. Nobody was found who knows something too early. The new texts are plain and do not sound different from the recorded ones. What is wrong is mostly in the seams: a place used twice, a task that stays open too long, a person who is not there.

## Wrong: the story contradicts itself
| | Place | Fault | Proposal |
|---|---|---|---|
| 1 | `st_05b_no_bill`, "Lead Clyde to the back door" | It has `arriveLate` and `onFail`. After 50 seconds the screen says "You're late, but you can keep going.", Clyde reaches the door, and then the policeman sees his hat in the bean field and Bonnie has to fetch him from there | Take `arriveLate:true` away. Then being late ends the task, as `onFail` was meant |
| 2 | `st_10_red_beans`, friend's task "Keep the fire going" | Its second step is "Bring Cumie a cup of coffee". Cumie is not at Sharecropper Row in this chapter. She was made at the gas station, and the marker points there | `['emma','Bring Emma a cup of coffee',1]` and `like('emma_parker')`. Or bring Cumie to the supper: then she needs a place in the scene |
| 3 | `st_04_mule_escape`, the choice at the ditch | "Go with the woman, and hope Clyde sees it from the field". If Bonnie was seen in the ditch, the deacon's wife never came, and there is no woman | "Stand up with your hands raised, and hope Clyde sees it from the field" |
| 4 | `st_04` and `st_05`, both at `grapevine_store` | On 19 April it is a hardware store whose owner is away, and the town hunts Clyde from its door. Eleven days later the same house is the store of Mr. and Mrs. Priddy, who live upstairs and know nothing of it | Give the hardware store of `st_04` another house in Grapevine. All spoken lines can stay |
| 5 | `st_01` and `st_02`, both at `dallas_mansion` | The house from which Bonnie steals the pistol is the house to which she brought the car back. Nobody notices, and the man on the porch is now "the owner who works at night" | Another house on Swiss Avenue for `st_02`. Until then the objective can say: "Follow Clyde's map to the house on Swiss Avenue. You have seen this street before" |
| 6 | `st_01`, a friend who plays Clyde | Clyde is a stranger until the evening. But his player wipes tables at Marco's and brings wood to Nell's stove, and then Bonnie asks, "Are you Nell's cousin?" | Tasks with `who:'clyde'` elsewhere: "You do not know Bonnie yet. Help your father at the gas station". The tasks at Marco's and Nell's for everybody but Clyde; that needs a small rule in the code |

## Tasks that break the mood
| | Place | Fault | Proposal |
|---|---|---|---|
| 7 | `st_01`, "Bring wood from behind the store" | No entry closes it. It can stay on the screen while Bonnie meets Clyde, during the drive, the police car and the talk on the cement works | Add `['Go for a drive']` to `_friends.js` |
| 8 | `st_05`, "Scrub the inside of the car", "Scrub the back seat" | Nobody bled in the car, so it hints at something that did not happen. It also stays open while Cumie says "That poor woman" | "Wipe the steering wheel and the doors", and close the task before the last scene |
| 9 | `st_10`, "Go and stand between the families and the trees" | Stays open during the good-bye | Add `['It is time to leave']` |
| 10 | `st_02`, task for Clyde: "Get ready for tonight, or go along with Bonnie: only the scenes show you behind bars" | Explains the machinery in the middle of a sad chapter | "You are in jail. Get ready for tonight". What else is possible belongs in the help |
| 11 | `sm_gang_wheel`, from 1 May 1932 | Mr. Priddy was shot on 30 April. The next evening Tully, who has just crushed the pistols, offers a robbery, and Clyde talks comically to an empty seat | `afterDay:75`, the middle of May. The mission itself is good, and it is sad enough by then |

## Said or done twice
| | Place | Fault | Proposal |
|---|---|---|---|
| 12 | The card before `st_03` (`TellNewDate` in `BCUISubsystem.cpp`) | "Two years later. Clyde came home from prison four weeks ago." Then the description says "Two years later Clyde has been let out of prison early", and Cumie's first line is "You've been home for four weeks" (recorded) | The card: "Two years later". The description: "Clyde has been let out of prison early. He wants to earn an honest living, but Captain Teller will not leave him alone." |
| 13 | `st_05b`, friend's task "Bring a glass to the policeman at the road as well" | This is `post_b`, the same man to whom Bonnie brings a glass right afterwards. He then says, "I shouldn't take anything from you" (recorded) | "Bring a glass to Mr. Lusby, the neighbor", with a place at his fence |
| 14 | `st_01`, "Give the old man there a roll" | A second hungry man behind the cafe, while Bonnie serves the hungry man inside. The first one loses weight, and he is the one who comes back in `st_05` | "Carry out the garbage, and sweep the step behind the cafe" |

## Small
| | Place | Fault | Proposal |
|---|---|---|---|
| 15 | `st_05`, starts at 18:30 | Mr. Priddy says "Good afternoon", and later his wife says "this afternoon" (both recorded) | `hour:16.5` |
| 16 | `st_02`, "Drive back to the jail before visiting time ends" | Bonnie then says, "I walked here in the rain" (recorded) | "Go back to the jail before visiting time ends" |
| 17 | `st_02`, newspaper | They "drove past the same policeman three times and waved". Whoever walks away met him less often | "On the night of the escape they drove in a circle and waved to a policeman" |
| 18 | `st_07`, "Bring the guns out of the kitchen" | The step says "Hide the guns under the flour sacks", so they stay in the kitchen | "Hide the guns in the kitchen, so the deputy does not see them" |
| 19 | `st_07`, "Stop the dust that comes in under the door" | The dust storm only comes later, and the deputy announces it | "Keep the flies away from the cream", prompt "Put a cloth over the cream" |
| 20 | `st_08`, "Draw the policeman away from the door" | Mr. Teasdale is the hotel's detective. The police have not come yet | "Draw the hotel detective away from the door" |
| 21 | `st_09`, description: "Tonight he does." | The chapter begins at five in the morning | "Now he does." |
| 22 | `st_08`, hotel photographer: "in the newspaper on Saturday" (recorded) | Today is Saturday | Leave it. If he is ever recorded again: "next Saturday" |

## Looked at and good
- The reasons for failing are short, name what happened, and blame nobody. "Nobody was supposed to die." fits Mr. Aldous and the deputy.
- Mrs. Priddy's ribbon and her grandchildren (`st_05`) are no joke: they make the evening worse. Keep them. The same is true of "Hold Emma's hand".
- Nothing to do for friends beside the shot at the Priddys', and nothing while Clyde and Raymond talk after Stringtown. Leave that empty.
- The letter, the shoes and the window on the third floor agree with "I haven't heard one word from Clyde" and "I went to the jail three times".
- The Colonel's cards and the dropped tray (`st_08`) are funny in a funny part. The minute for Deputy Cobb has no task beside it.
