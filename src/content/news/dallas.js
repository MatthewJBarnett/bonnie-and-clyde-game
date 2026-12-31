// The Dispatch (evening, for the streetcar), the Morning Ledger (for the bank) and the Crowdus Street Courier (for Deep Ellum). Format: _kit.js.
import {stories} from './_kit.js';
export default stories(`
== disp_bank_clock bank_robbery dispatch
{place} ROBBED OF {amount}
Armed robbers took {amount} from the {place} on {day}. The manager says that the bank will pay every customer back in full. Some customers lost their savings in another bank last year, and they told this paper that they will believe it when they see the money.

== disp_bank_names bank_robbery dispatch known:true min:2
TELLER RECOGNISED {place} ROBBERS
Police have named the robbers of the {place}: {o}. They took {amount} on {day}. The police showed photographs from their files to a teller, who knew the faces at once.

== disp_bank_crowd bank_robbery dispatch min:4
{n} ROBBERS HOLD UP {place}
A gang of {n} robbed the {place} on {day} and took {amount}. Mrs. Lottie Crewe had come in to pay a gas bill. "There were so many of them that I thought they were waiting in line," she said. Nobody asked her for her money.

== disp_store_sign robbery dispatch
{place} HELD UP; {amount} STOLEN
{place} was robbed on {day}, and {amount} was taken. The owner sells food on credit to nine families who are out of work. He says that he can no longer afford to. This paper has printed kind words about outlaws, and it has none for these.

== disp_store_known robbery dispatch known:true
OUTLAWS ROB {place}
{o} robbed {place} on {day} and took {amount}. The banks now have more guards, and police think that the gang will rob small stores instead. The owner's mother, who is eighty-one, was behind the counter. She was not hurt.

== disp_mugging mugging dispatch
MAN ROBBED IN THE STREET NEAR {town}
A man was robbed on foot near {town} on {day} and lost {amount}. He told police that it was all he had, and that he has been out of work since the spring. Police ask any witness to come forward.

== disp_murder_victim murder dispatch
{victim} SHOT DEAD
{victim} was killed on {day} at {town}. The family learned of it from our reporter, who had come to ask for a photograph. Police ask anybody who saw the shooting to come forward.

== disp_murder_known murder dispatch known:true
{victim} KILLED; WITNESSES NAME OUTLAWS
{victim} was shot dead on {day} at {town}. Witnesses say that the killers were {o}. Last month this paper printed a song in praise of the outlaws. We should not have done it, and we apologize to the family of {victim}.

== disp_officer officer_killed dispatch
POLICE OFFICER KILLED AT {town}
A police officer was shot dead on {day} at {town}. It was his day off. He had changed places with another officer, who wanted to go to a christening. He leaves a wife. The police fund is collecting money for her.

== disp_arson arson dispatch
{place} DESTROYED BY FIRE
{place} burned down on {day}. Forty neighbors passed buckets of water from the nearest pump, but they could not save it. The fire chief found a can of gasoline and says that somebody set the fire on purpose.

== disp_explosion explosion dispatch
EXPLOSION BREAKS WINDOWS IN {town}
An explosion shook {town} on {day} and broke windows for three blocks around. Police say that it was dynamite, and that they do not know who set it off. Anybody who has sold dynamite this month is asked to telephone them.

== disp_runover run_over dispatch
DRIVER HIT {victim} AND DROVE ON
{victim} was hit by a car on {day} at {town}. The driver was going fast and did not stop. Police are looking for a car with a damaged front fender.

== disp_hostage hostage_taken dispatch
{victim} KIDNAPED AT GUNPOINT
{victim} was taken from {place} on {day} by armed robbers, who are using their prisoner as a shield. The family ask the robbers to let {victim} go. The police have been told not to shoot at the car.

== disp_freed hostage_freed dispatch known:true
{victim} FREED AND UNHURT
{victim}, who was kidnaped on {day}, is home and unhurt. {o} stopped near a diner, let the prisoner out, and gave {victim} a dollar for the bus fare.

== disp_kindness kindness dispatch
{victim} FINDS {amount} AT DOOR
{victim}, of {town}, found an envelope with {amount} under the door on {day}. There was no name on it. Police think that it may be stolen money. {victim} was about to lose the house, and has already paid the rent with it.

== disp_assault assault dispatch
MAN BEATEN AT {town}
A man was knocked down in the street at {town} on {day}. He has a black eye and a broken tooth. He told police that he did not know who did it, and that he did not want them to look.

== disp_lost gang_member_lost dispatch
MEMBER OF OUTLAW GANG DEAD
A member of the outlaw gang has died. The mother came by bus to collect the body and brought a clean shirt for the burial. She asked our photographer not to take her picture, and he did not.

== disp_escape escape dispatch known:true
OUTLAWS ESCAPE FROM NINE POLICE CARS
{o} got away from the police at {town} on {day}. Nine police cars chased one Ford. Two of them crashed into each other, and a third hit a hay wagon. The Ford was too fast for the rest.

== disp_arrest arrest dispatch known:true
{o} CAUGHT
Police arrested {o} on {day} at {town}, after a chase of four miles. Three hundred people came to the jail to look. Some of them cheered the police, and some of them shouted for the prisoner to be let go.

== disp_car car_theft dispatch
ANOTHER FORD V-8 STOLEN
A Ford V-8 was stolen from a street in {town} on {day}. The owner had left the key in it. Police advise drivers to take the key with them, because the outlaws prefer this car to any other.

== disp_train train_robbery dispatch
TRAIN ROBBED OF {amount}
Robbers broke into the express car of the No. 9 train on {day} and took {amount}. The train arrived two hours late. The railroad says that the robbery took eleven minutes, and that a cow on the track caused the rest of the delay.

== disp_sighting sighting dispatch known:true
OUTLAWS SEEN IN SIX TOWNS IN ONE DAY
Readers have told us that they saw {o} in {town} on {day}. Other readers saw the outlaws in five other towns on the same day. They cannot all be right. Police ask callers to note the time and the license plate.

== disp_reward reward dispatch known:true
REWARD FOR {o} NOW {amount}
The reward for the capture of {o} has been raised to {amount}. A farmer at the market told us that he would have to work six years for as much money. He said that he would still not telephone the police.

== disp_quiet quiet dispatch
NO ROBBERIES THIS WEEK
No bank in the state was robbed this week, and no car was stolen in Dallas. Captain Teller says that this is due to his men. It also rained for five days.

== ledg_bank bank_robbery ledger
{place} ROBBED; BANK REMAINS SOUND
Armed robbers stole {amount} from the {place} on {day}. The directors met the same evening and declared that the bank can pay all its customers. Some people in the street cheered the robbers. This newspaper finds that disgraceful.

== ledg_bank_dallas bank_robbery ledger town:dallas
ROBBERS TAKE {amount} FROM DALLAS BANK
Gunmen robbed the {place} in broad daylight on {day} and took {amount}. The banker Mr. Harlan Whitlock called for more police in the business district. The bank had told its customers that its vault could not be robbed.

== ledg_robbery robbery ledger
{place} ROBBED BY ARMED GANG
Robbers held up {place} on {day}. We are told that such people steal because times are hard. Most men in this city have had hard times and have never stolen anything. The robbers deserve prison, and no sympathy.

== ledg_vault vault_blown ledger
VAULT OF {place} BLOWN OPEN
Robbers used dynamite to open the vault of the {place} on {day}. Some of the money was stolen, and some was burned in the explosion. Boys have been picking up bank notes in the street. The bank asks their parents to return them.

== ledg_officer officer_killed ledger known:true
OFFICER KILLED; {o} STILL FREE
A police officer was killed at {town}, and {o} escaped. Some people in this city sing songs in praise of these outlaws. We ask them to come to the officer's funeral and to look at his children.

== ledg_murder murder ledger known:false
{victim} MURDERED; POLICE HAVE NO SUSPECT
{victim} was killed on {day} at {town}. Nobody has been able to describe the killer. Witnesses who are afraid to go to the police may write to this newspaper. We will not print their names.

== ledg_threat threat ledger known:true
OUTLAWS THREATEN BUSINESS MEN
Several business men at {town} say that {o} threatened them. They have asked the police for protection. One of them has hired a night watchman and bought a dog.

== ledg_escape escape ledger
ROBBERS ESCAPE ACROSS COUNTY LINE
Robbers escaped into the next county on {day}, and the police had to stop at the line, because the law does not allow them to go farther. The Ledger again asks for a national police force that can follow criminals anywhere.

== ledg_arrest arrest ledger known:true
{o} ARRESTED
Police have arrested {o} at {town}. Captain R. Teller is shown in our photograph with his men. This newspaper congratulates them and asks the court for a severe sentence.

== ledg_mortgage mortgages_burned ledger
ROBBERS BURN MORTGAGES AT {place}
During the robbery on {day}, the robbers burned the bank's mortgages in the stove. The bank's lawyers say that the farmers still owe the money. They admit that this will be hard to prove without the papers.

== ledg_hostage hostage_taken ledger
{victim} TAKEN HOSTAGE
Robbers carried off {victim} from {place} on {day}. If you see a car driving very fast, note the license plate and telephone the police. Do not try to stop the car yourself.

== ledg_reward reward ledger known:true
REWARD RAISED TO {amount}
The Bankers Association has raised the reward for {o} to {amount}. It will be paid whether the outlaws are brought in alive or dead. Some readers have written to us that this is wrong.

== cour_bank bank_robbery courier
THREE INNOCENT MEN ARRESTED AFTER BANK ROBBERY
The {place} was robbed on {day}. All the witnesses said that the robbers were white. Even so, the police arrested three men from Crowdus Street. They were let go at midnight, and one of them had been beaten.

== cour_bank_two bank_robbery courier place_type:bank
ROBBED BANK DOES NOT LEND TO US
Robbers took {amount} from the {place} on {day}. That bank takes the savings of people on our street, but it refuses to lend them money. We are sorry for the tellers, who were frightened, and glad that nobody was hurt.

== cour_murder murder courier town:dallas
FRIENDS MOURN {victim}
{victim} was killed this week. The daily papers gave it only two lines. {victim} sang in the choir and was well liked on our street. The family is at home to visitors, and gifts of food are welcome.

== cour_officer officer_killed courier
PRAYERS FOR DEAD OFFICER ON CROWDUS STREET
A police officer was killed at {town} on {day}. Our churches prayed for his children on Sunday. We also prayed that the police will not come and arrest innocent people from this street for it, as they have done before.

== cour_kindness kindness courier
UNKNOWN GIVER SENDS {amount}
{victim} received {amount} on {day}. The money was left at the barber's on Crowdus Street, wrapped in a towel. The barber says that he knows who left it, and that he promised not to tell. It will pay for coal for the school stove.

== cour_explosion explosion courier
CITY REPAIRS WINDOWS NORTH OF THE TRACKS ONLY
After the explosion on {day} at {town}, the city sent men to replace the broken windows north of the railroad tracks. South of the tracks nobody came. The Ladies' Burial Society has hung quilts over our windows and will write to the mayor.

== cour_escape escape courier known:true
{o} ESCAPED BY UNGUARDED ROAD
Forty officers tried to stop {o} at {town} on {day}, but they left one road open. An old man from our street had told them about that road. They told him to go home, and the outlaws escaped by it.

== cour_freed hostage_freed courier
{victim} FREED BY ROBBERS
{victim} is home again and is not hurt. "They were young, and they were very tired," {victim} told us. "They were polite to me. But they pointed a gun at me for two days, and I won't forget that."

== cour_betrayal betrayal courier
SOMEBODY SOLD INFORMATION TO THE POLICE
Somebody told the police where to look at {town} on {day}, for the reward. We know that people here need money. But the police have arrested innocent people on such information before, so be sure of what you say.

== cour_arrest arrest courier known:true
{o} IN JAIL AT {town}
{o} is being held in the jail at {town}. The jail's cook is a reader of this paper. She told us that the prisoner ate breakfast, thanked her for it, and asked for paper to write a letter home.

== cour_quiet quiet courier
A GOOD WEEK ON OUR STREET
Nobody on our street was robbed or arrested this week. Mrs. Bessie Tate sold all her peaches by ten o'clock on Saturday. Deacon Shaw played the saxophone at a wedding, and the guests danced until morning.
`);
