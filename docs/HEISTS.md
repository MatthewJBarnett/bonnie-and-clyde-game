# Bank robberies: gameplan
Draft for both leads. One to six players, any of the ten characters. A job should take 10 to 25 minutes, and no two should go the same way.

Robberies happen in the one shared world: no separate level, no loading screen. The bank, its town, the police and the roads out are the same ones everybody is
living in, so a player who is not on the job can drive past it, help, or cause trouble.

## The shape of a job
1. **Case it.** Walk in as a customer. Learn the guards, the safe, the busy hours, the back door and where the phone line runs. Everything learned is
   marked on a plan all players share. Skipping this is allowed, and dangerous.
2. **Set it up.** Pick from: steal a fast car and swap its plates, hide a second car outside town, cut the phone line, buy dynamite, bribe a policeman, find disguises.
   Each one done makes one later problem smaller. No team can do them all in time, so they have to choose.
3. **Go in**, one of three ways:
   - **The front door.** Fast and frightening. The alarm goes quickly.
   - **The con.** Pose as an examiner or a rich customer and get the manager alone. Slow, tense, best pay.
   - **After dark.** Pick the lock and crack the safe. No hostages, but a night watchman and no manager to open anything.
4. **Take the money.** Teller drawers are quick and small. The safe is slow and large: get the manager to open it, crack it, or blow it. Blowing it burns some
   of the cash and wakes the town. The clock is the real enemy: staying for one more bag is the choice that makes the story.
5. **Get away.** Police arrive in waves, then block roads. Lose them, switch to the hidden car, or cross the state line, where local police must stop.
   Bags are carried by people: whoever goes down drops theirs.
6. **Split it.** Shares, heat, sympathy and the next day's newspaper, all decided by how it was done. Hurting ordinary people costs sympathy, brings a harder
   hunt, and is never rewarded.

## Six jobs, fewer players
| Job | What it is | Best at it |
|---|---|---|
| Driver | Keeps the car ready, places it, drives the escape | Clyde, Nelson |
| Vault | Drawers and safe | Dillinger, St. Clair |
| Crowd | Keeps customers calm and on the floor | Kelly, Floyd |
| Door | Holds off the first police | Buck, Nelson, Kelly |
| Lookout | Rooftop or street: calls out police, tends the wounded | Blanche, Bonnie |
| Fixer | Phone line, disguises, the manager, bribes | Bonnie, Ma Barker, St. Clair |

Anyone can do any job; the characters above do it better. With fewer players, one person covers several jobs and the crowd, police and take get smaller.
Solo is Bonnie and Clyde as today, with the partner given an order.

## The six banks, easiest first
Updated for the dense map (`docs/WORLD.md`): the ideas of the original eight are kept, folded into the six banks on the map.

| Bank | Id | What makes it different |
|---|---|---|
| Home Bank of Grapevine | `grapevine_bank` | The first job. One guard, an old safe, one road out |
| Bienville Parish Bank, Gibsland | `gibsland_bank` | Tiny and far from help, but armed townspeople respond before the police |
| Cimarron State Bank, Boise City | `boise_bank` | Farmers' savings: robbing it costs sympathy unless the mortgage papers burn too |
| Kilgore Drillers Bank | `kilgore_bank` | Oil-town payday: huge cash one day a week, and the streets are full |
| Miners State Bank, Joplin | `joplin_bank` | The police station is close, and the state line is a short run if the road is still open. Quiet or very quick |
| First Republic Bank of Dallas | `dallas_bank` | Six jobs, two floors, a time-locked vault, armed guards and the whole city force. The one everyone talks about |

## What it needs
- **Ours**: safe-cracking, lock-picking and hot-wiring (minigames); the shared plan, roles and bags across players (co-op); each character's bonuses (cast).
- **Matthew's**: bank interiors (`interiors.get`), `economy.rob`, police and phone lines (`law`), hostages (`npc.robberyReact`), cars, and the mission runner.
  Agreed: contributor 2 writes the bank jobs (`src/content/missions/side_banks.js`). `side_robbery` covers everything that is not a bank.

## Order of work
1. Grapevine: **written** (`side_banks.js`), all three ways in. Not played yet: it needs the robbery, police and mission systems in Unreal.
2. Play it with two people and settle how long each part should take.
3. Six players and roles.
4. The other five banks.

## Grapevine in co-op
The mission is the same for one to six people. Goals can be met by anyone, so a group splits up by itself:

| Moment | One or two players | Three to six |
|---|---|---|
| Casing | One look after another | Safe, guard and telephone wire at the same time |
| Preparing | Time for one thing | Still one, chosen together: it is the first real decision the group makes |
| Front door | Guard, then clerk, then pail | One on the guard, one on the pail, one kicking the safe, one on the street, the driver outside |
| The con | One examiner, one secretary | Everyone else stays out of sight. Two examiners would be one too many for Mr. Frye |
| After dark | Sneak, lock, safe | One watches Askew's lantern and calls it out; the others work |
| One road out | Everyone in one car | Two cars; whoever is behind closes the road |
