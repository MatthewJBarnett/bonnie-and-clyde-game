// The Joplin Morning Argus (for the companies and Chief Maddox) and The Pick and Lamp (the miners' union). Format: _kit.js.
import {stories} from './_kit.js';
export default stories(`
== argu_bank bank_robbery argus
{place} ROBBED; NO ONE HURT
Robbers took {amount} from the {place} on {day}. The Commercial Club asks visitors not to be frightened. It says that Joplin is a safe city with nineteen churches, and that the bank is open again.

== argu_bank_joplin bank_robbery argus town:joplin known:true
BANK ROBBED ACROSS FROM POLICE STATION
{o} robbed the {place} on {day}. The police station is across the street. Chief Maddox says that he expected a robbery there sooner or later, but that he was at lunch when it happened.

== argu_robbery robbery argus
ROBBERY AT {place}: {amount} TAKEN
Robbers took {amount} from {place} on {day}. The owner says that he is insured and will open as usual tomorrow. The customers had to lie down on the floor, but none of them was hurt.

== argu_mugging mugging argus
VISITOR ROBBED OF {amount}
A traveler was robbed of {amount} on {day}. The Argus bought him a dinner and a ticket home. He says that everybody in the city was very kind to him, except for the robber.

== argu_assault assault argus
MAN HURT IN FIGHT AT {town}
A man was beaten on {day} at {town} and was taken to the doctor. It is the third fight this month. Chief Maddox says that he will send another officer to walk that street at night.

== argu_murder murder argus
{victim} KILLED AT {town}
{victim} was killed on {day} at {town}. The stores on the street closed for an hour out of respect. The police have no arrest to report yet.

== argu_officer officer_killed argus town:joplin
JOPLIN POLICEMAN KILLED
Another of our policemen has been killed. Chief Maddox walked eleven blocks to tell the widow himself. The funeral will be paid for by the city, and the stores will close that morning.

== argu_explosion explosion argus
EXPLOSION AT {town}
People in {town} were frightened by an explosion on {day}. The mine company says that it was not one of theirs. The police are looking for the person who set it off.

== argu_arson arson argus
{place} BURNS DOWN
The building could not be saved, although the firemen arrived in nine minutes. The people who lost their homes are staying at the Methodist hall. They need blankets.

== argu_freed hostage_freed argus
{victim} HOME SAFE
{victim}, who was carried off by gunmen on {day}, is back at {town} and unhurt. {victim} says that the outlaws drove for ten hours without stopping and shared their sandwiches.

== argu_escape escape argus known:true
{o} ESCAPED ACROSS STATE LINE
Police chased {o} to the state line on {day}, but they had to stop there, because they have no right to make arrests in Kansas. They have telephoned the Kansas police.

== argu_arrest arrest argus known:true
CHIEF MADDOX LOCKS UP {o}
Police locked up {o} at {town} on {day}. Chief Maddox showed reporters the new lock on the cell. He then had to ask them to help him look for the key, which was in his hat.

== argu_car car_theft argus
MORE CARS STOLEN IN {town}
Another car was stolen in {town} this week. The Argus advises its readers to lock the doors, to take the key with them, and not to leave anything on the seat.

== argu_shut place_shut argus
{place} CLOSED AFTER ATTACK
{place} is closed after its recent trouble, and the windows are boarded up. A card on the door says that it will open again. The owner did not say when.

== argu_sighting sighting argus known:true
{o} REPORTED AT {town}
A reader says that he saw {o} at {town} on {day}. Chief Maddox asks the public to stay calm, and to telephone him at any hour if they see the outlaws.

== argu_quiet quiet argus
NO CRIME TO REPORT THIS WEEK
There was no robbery in Joplin this week. The Lead and Zinc Company held its yearly picnic for the workers and their families. The managers won the sack race.

== lamp_bank bank_robbery lamp
{amount} STOLEN FROM BANK; MINERS EARN $2.50 A DAY
Robbers took {amount} from the {place} on {day}. A miner earns two dollars and fifty cents a day, and would have to work all his life for such a sum. We do not say that robbery is right. We say that our wages are wrong.

== lamp_bank_two bank_robbery lamp known:true
ROBBERS TOOK {amount}. THE COMPANY TAKES MORE
{o} took {amount} from the {place}. The mine company took as much from us this month, by weighing our ore wrong and by charging high prices at the company store. The police are hunting for {o}. Nobody is hunting for the company.

== lamp_robbery robbery lamp
DO NOT ROB OUR STORES
{place} was robbed of {amount} on {day}. During the strike this store gave food to forty of our families and waited until spring for the money. If you know who robbed it, tell them to give it back.

== lamp_kindness kindness lamp
UNKNOWN GIVER PUTS {amount} IN SICK FUND
Somebody left {amount} in our collection hat on {day}. Our treasurer, S. Kowalski, says: "I count it two times. I do not know who gave it, but thank you." It will pay a doctor for nine families this month.

== lamp_murder murder lamp
{victim} KILLED BY GUNMEN
{victim} was killed by gunmen on {day}. When a miner dies underground, we collect money for his family. We will do the same for the family of {victim}. The hat is at the union hall.

== lamp_officer officer_killed lamp town:joplin
UNION TO HELP CARRY DEAD POLICEMAN'S COFFIN
A policeman was killed at {town} on {day}. He once broke up our picket line, but during the strike he also let us bring in bread. The union will send six men to carry his coffin. Please wear a clean shirt.

== lamp_mugging mugging lamp
MINER ROBBED OF HIS WAGES
A miner was robbed of {amount} on {day}, on his way home from work. It was Friday, and he had just been paid. We advise all men to walk home in groups on Fridays.

== lamp_runover run_over lamp
{victim} HIT BY CAR ON WAY HOME
{victim} was hit by a car on {day}. The driver was going too fast. There is no sidewalk on that road, although we asked the county for one in 1929. We are asking again.

== lamp_train train_robbery lamp
MINE PAYROLL STOLEN FROM TRAIN
Robbers took {amount} from the express train on {day}. The company says that it must therefore pay us in store coupons this month. It also paid us in store coupons last month, and there was no robbery then.

== lamp_arrest arrest lamp known:true
{o} TO BE TRIED THIS WEEK
{o} will go before a judge this week. Mrs. Marsh's husband was killed in the mine three years ago, and the court has still not heard her case against the company. We ask why some trials are so fast and others so slow.

== lamp_reward reward lamp known:true
{amount} OFFERED FOR {o}
The reward for {o} is now {amount}. When a miner is killed in Number Four shaft, the company pays his widow one hundred and sixty dollars, and it takes off the price of his lamp.

== lamp_mortgages mortgages_burned lamp
FARMERS' DEBTS BURNED AT {place}
During the robbery on {day}, the robbers burned the mortgages in a stove. Farmers stood outside and watched the smoke. Many of them can keep their farms now. Nobody was hurt.
`);
