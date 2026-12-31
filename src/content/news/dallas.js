// The Dispatch (evening, for the streetcar), the Morning Ledger (for the bank) and the Crowdus Street Courier (for Deep Ellum). Format: _kit.js.
import {stories} from './_kit.js';
export default stories(`
== disp_bank_clock bank_robbery dispatch
{place} ROBBED OF {amount}
{robbers} took {amount} from {place} on {day}. The manager says that the bank will pay every customer back in full. Some customers lost their savings in another bank last year, and they told this paper that they will believe it when they see the money.

== disp_bank_names bank_robbery dispatch known:true min:2
TELLER RECOGNIZED FACES FROM POLICE PHOTOGRAPHS
Police have named {o} as the robbers of {place}. They took {amount} on {day}. The police showed photographs from their files to a teller, who knew the faces at once.

== disp_bank_crowd bank_robbery dispatch min:4
{n} ROBBERS HOLD UP {place}
A gang of {n} robbed {place} on {day} and took {amount}. Mrs. Lottie Crewe had come in to pay a gas bill. "There were so many of them that I thought they were waiting in line," she said. Nobody asked her for her money.

== disp_store_sign robbery dispatch place_type:store
{place} HELD UP; {amount} STOLEN
{place} was robbed on {day}, and {amount} was taken. The owner sells food on credit to nine families who are out of work. He says that he can no longer afford to. This paper has printed kind words about outlaws, and it has none for this.

== disp_store_known robbery dispatch known:true
{place} ROBBED BY {o}
{o} robbed {place} on {day} and took {amount}. The banks now have more guards, and police think that small stores will be robbed instead. The owner's mother, who is eighty-one, was behind the counter. She was not hurt.

== disp_mugging mugging dispatch
<MAN|WOMAN|PEOPLE> ROBBED IN THE STREET NEAR {town}
<A man|A woman|A family> was robbed on foot near {town} on {day} and lost {amount}, which was all the money <he|she|they> had. Police ask any witness to telephone them.

== disp_murder_victim murder dispatch
{victim} SHOT DEAD
{victim} was killed on {day} in {town}. The family learned of it from our reporter, who had come to ask for a photograph. Police ask anybody who saw the shooting to come forward.

== disp_murder_known murder dispatch known:true
{victim} KILLED; WITNESSES NAME {o}
{victim} was shot dead on {day} in {town}. Witnesses say that it was {o}. This paper once printed a song in praise of outlaws. We should not have done it, and we apologize to the family of {victim}.

== disp_officer officer_killed dispatch
POLICE OFFICER KILLED IN {town}
A police officer was shot dead on {day} in {town}. It was his day off. He had changed places with another officer, who wanted to go to a christening. He leaves a wife. The police fund is collecting money for her.

== disp_arson arson dispatch
{place} DESTROYED BY FIRE
{place} burned down on {day}. Forty neighbors passed buckets of water from the nearest pump, but they could not save it. The fire chief found a can of gasoline and says that somebody set the fire on purpose.

== disp_explosion explosion dispatch
EXPLOSION BREAKS WINDOWS IN {town}
An explosion shook {town} on {day} and broke windows for three blocks around. Police say that it was dynamite, and that they do not know who set it off. Anybody who has sold dynamite this month is asked to telephone them.

== disp_runover run_over dispatch
DRIVER HIT {victim} AND DROVE ON
{victim} was hit by a car on {day} in {town}. The driver was going fast and did not stop. Police are looking for a car with a damaged front fender.

== disp_hostage hostage_taken dispatch
{victim} KIDNAPED AT GUNPOINT
{victim} was taken from {place} on {day} at gunpoint. The family asks for {victim} to be let go. The police have been told not to shoot at the car.

== disp_freed hostage_freed dispatch known:true
{victim} FREE AND UNHURT
{victim}, who was kidnaped on {day}, is home and unhurt. {o} stopped near a diner, let the prisoner out, and gave {victim} a dollar for the bus fare.

== disp_kindness kindness dispatch
{victim} FINDS {amount} AT DOOR
{victim}, of {town}, found an envelope with {amount} under the door on {day}. There was no name on it. Police think that it may be stolen money. {victim} was behind with the rent, and has already taken it to the landlord.

== disp_assault assault dispatch
<MAN|WOMAN|PEOPLE> BEATEN IN {town}
<A man was|A woman was|People were> knocked down in the street in {town} on {day}. The police would like to hear from anybody who saw it.

== disp_lost gang_member_lost dispatch
MEMBER OF OUTLAW GANG DEAD
A member of the outlaw gang has died. The mother came by bus to collect the body and brought a clean shirt for the burial. She asked our photographer not to take her picture, and he did not.

== disp_escape escape dispatch known:true
{o} ESCAPED FROM NINE POLICE CARS
{o} got away from the police in {town} on {day}. Nine police cars joined the chase. Two of them crashed into each other, and a third hit a hay wagon. The rest were too slow.

== disp_arrest arrest dispatch known:true
{o} CAUGHT
Police arrested {o} on {day} in {town}, after a chase of four miles. Three hundred people came to the jail to look. Some of them cheered the police, and some of them cheered [him|her|them].

== disp_car car_theft dispatch
ANOTHER FORD V-8 STOLEN
A Ford V-8 was stolen from a street in {town} on {day}. The owner had left the key in it. Police advise drivers to take the key with them.

== disp_train train_robbery dispatch
TRAIN ROBBED OF {amount}
{robbers} broke into the express car of the No. 9 train on {day} and took {amount}. The train arrived two hours late. The railroad says that the robbery took eleven minutes, and that a cow on the track caused the rest of the delay.

== disp_sighting sighting dispatch known:true
{o} SEEN IN SIX TOWNS IN ONE DAY
Readers have told us that they saw {o} in {town} on {day}. Other readers saw [him|her|them] in five other towns on the same day. Not all of the readers can be right. Police ask callers to note the time and the license plate.

== disp_reward reward dispatch known:true
REWARD FOR {o} NOW {amount}
The reward for the capture of {o} has been raised to {amount}. A farmer at the market told us that he would have to work six years for as much money. He said that he would still not telephone the police.

== disp_quiet quiet dispatch
NO ROBBERIES THIS WEEK
No bank in the state was robbed this week, and no car was stolen in Dallas. Captain Teller says that this is due to his men. It also rained for five days.

== ledg_bank bank_robbery ledger
{place} ROBBED; BANK REMAINS SOUND
{robbers} stole {amount} from {place} on {day}. The directors met the same evening and declared that the bank can pay all its customers. Some people in the street cheered the robbery. This newspaper finds that a disgrace.

== ledg_bank_dallas bank_robbery ledger town:dallas
{amount} STOLEN FROM DALLAS BANK
{robbers} held up {place} on {day} and took {amount}. The banker Mr. Harlan Whitlock called for more police in the business district. The bank had told its customers that its vault could not be robbed.

== ledg_robbery robbery ledger
{place} ROBBED AT GUNPOINT
{robbers} held up {place} on {day}. We are told that such people steal because times are hard. Most men in this city have had hard times and have never stolen anything. A robber deserves prison, and no sympathy.

== ledg_vault vault_blown ledger
VAULT OF {place} BLOWN OPEN
{robbers} used dynamite to open the vault of {place} on {day}. Some of the money was stolen, and some was burned in the explosion. Boys have been picking up bills in the street. The bank asks their parents to return them.

== ledg_officer officer_killed ledger known:true
OFFICER KILLED; {o} STILL FREE
A police officer was killed in {town} on {day}, and {o} escaped. Some people in this city sing songs in praise of outlaws. We ask them to come to the officer's funeral and to look at his family.

== ledg_murder murder ledger known:false
{victim} MURDERED; POLICE HAVE NO SUSPECT
{victim} was killed on {day} in {town}. Nobody has been able to describe the killer. Witnesses who are afraid to go to the police may write to this newspaper. We will not print their names.

== ledg_threat threat ledger known:true
{o} THREATENED BUSINESS MEN
Several business men in {town} say that {o} threatened them. They have asked the police for protection. One of them has hired a night watchman and bought a dog.

== ledg_escape escape ledger
ESCAPE ACROSS COUNTY LINE
{robbers} escaped into the next county on {day}, and the police had to stop at the line, because the law does not allow them to go farther. The Ledger again asks for a national police force that can follow criminals anywhere.

== ledg_arrest arrest ledger known:true
{o} ARRESTED
Police have arrested {o} in {town}. Captain R. Teller is shown in our photograph with his men. This newspaper congratulates them and asks the court for a severe sentence.

== ledg_mortgage mortgages_burned ledger
MORTGAGES BURNED AT {place}
During the robbery on {day}, the bank's mortgages were burned in the stove. The bank's lawyers say that the farmers still owe the money. They admit that this will be hard to prove without the papers.

== ledg_hostage hostage_taken ledger
{victim} TAKEN HOSTAGE
{robbers} carried off {victim} from {place} on {day}. If you see a car driving very fast, note the license plate and telephone the police. Do not try to stop the car yourself.

== ledg_reward reward ledger known:true
REWARD RAISED TO {amount}
The Bankers Association has raised the reward for {o} to {amount}. It will be paid for [him|her|them], dead or alive. Some readers have written to us that this is no better than murder.

== cour_bank bank_robbery courier town:dallas known:false
THREE INNOCENT MEN ARRESTED AFTER BANK ROBBERY
{place} was robbed on {day}. The police have no description of anybody. Even so, they arrested three men from Crowdus Street. They were let go at midnight, and one of them had been beaten.

== cour_bank_two bank_robbery courier place_type:bank town:dallas
ROBBED BANK DOES NOT LEND TO US
{robbers} took {amount} from {place} on {day}. That bank takes the savings of people on our street, but it refuses to lend them money. We are sorry for the tellers, who were frightened, and we hope that they are well.

== cour_murder murder courier town:dallas
FRIENDS MOURN {victim}
{victim} was killed on {day}. The daily papers gave it only two lines. {victim} was well liked on our street. The family is at home to visitors, and gifts of food are welcome.

== cour_officer officer_killed courier
PRAYERS FOR DEAD OFFICER ON CROWDUS STREET
A police officer was killed in {town} on {day}. Our churches prayed for his family on Sunday. We also prayed that the police will not come and arrest innocent people from this street for it, as they have done before.

== cour_kindness kindness courier town:dallas
UNKNOWN GIVER SENDS {amount}
{victim} received {amount} on {day}. The money was left at the barber shop on Crowdus Street, wrapped in a towel. The barber says that he knows who left it, and that he promised not to tell. It will pay for coal for the school stove.

== cour_explosion explosion courier town:dallas
CITY REPAIRS WINDOWS NORTH OF THE TRACKS ONLY
After the explosion on {day} in {town}, the city sent men to replace the broken windows north of the railroad tracks. South of the tracks nobody came. The Ladies' Burial Society has hung quilts over our windows and will write to the mayor.

== cour_escape escape courier known:true
{o} ESCAPED BY UNGUARDED ROAD
Forty officers tried to stop {o} in {town} on {day}, but they left one road open. An old man from our street had told them about that road. They told him to go home, and [he|she|they] escaped by it.

== cour_freed hostage_freed courier
{victim} HOME AGAIN
{victim} is home again and is not hurt. "Nobody was rude to me," {victim} told us. "But I had a gun pointed at me the whole time, and I won't forget that."

== cour_betrayal betrayal courier
SOMEBODY SOLD INFORMATION TO THE POLICE
Somebody told the police where to look in {town} on {day}, for the reward. We know that people here need money. But the police have arrested innocent people on such information before, so be sure of what you say.

== cour_arrest arrest courier known:true
{o} IN JAIL IN {town}
{o} [is|are] being held in the jail in {town}. The jail's cook is a reader of this paper. She told us that [he|she|they] ate breakfast, thanked her for it, and asked for paper to write a letter home.

== cour_quiet quiet courier
A GOOD WEEK ON OUR STREET
Nobody on our street was robbed or arrested this week. Mrs. Bessie Tate sold all her peaches by ten o'clock on Saturday. Deacon Shaw played the saxophone at a wedding, and the guests danced until morning.
`);
