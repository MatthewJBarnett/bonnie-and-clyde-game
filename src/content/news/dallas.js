// The Dispatch (evening, for the streetcar), the Morning Ledger (for the bank) and the Crowdus Street Courier (for Deep Ellum). Format: _kit.js.
import {stories} from './_kit.js';
export default stories(`
== disp_bank_clock bank_robbery dispatch
{amount} GONE BEFORE THE COFFEE WAS POURED
The {place} was relieved of {amount} on {day}. The manager says no depositor will lose a penny. Depositors who lost all of theirs in the last failure, with no robbers present, have asked him to define "lose".

== disp_bank_names bank_robbery dispatch known:true min:2
IT WAS THEM AGAIN, SAYS TELLER WHO KEPT HIS HEAD
Police have put a name to the {day} call at the {place}: {o}. The take was {amount}. The teller was told to breathe through his nose, tried it, and recommends it.

== disp_bank_crowd bank_robbery dispatch min:4
PARTY OF {n} FILLS BANK; QUEUE NOT RESPECTED
So many persons came to rob the {place} on {day} that a Mrs. Lottie Crewe, there to pay a gas bill, took them for a tour. She was given a chair. {amount} left by the front door.

== disp_store_sign robbery dispatch
"PAY WHEN YOU CAN" SIGN TAKEN LITERALLY
Somebody held up {place} on {day} and left with {amount}. That is a week's flour for nine families who were buying it on credit. This paper likes a good outlaw as well as anyone and did not enjoy setting this one in type.

== disp_store_known robbery dispatch known:true
FROM BANKS TO BISCUITS
{o} took {amount} from {place} on {day}. When the big banks are guarded, it seems, the small tills will do. The owner's mother offered to fight for it. She is eighty-one. She was turned down politely.

== disp_mugging mugging dispatch
MAN STOPPED, SEARCHED, FOUND TO BE BROKE
A citizen was robbed on foot near {town} on {day} and gave up {amount}. "I told them they were a day early," he said. "Payday was the next day." Police ask for witnesses. He asks for work.

== disp_murder_victim murder dispatch
{victim} IS DEAD
There is no funny way to print this and we have not looked for one. {victim} was killed on {day} at {town}. There was a light on at home, and somebody waiting under it, and our reporter was the one who had to knock.

== disp_murder_known murder dispatch known:true
READERS, WE WERE WRONG ABOUT THEM
Last month this paper printed a song about the outlaws. On {day}, at {town}, {victim} was shot dead, and witnesses name {o}. The song had four verses. We would like all four of them back.

== disp_officer officer_killed dispatch
HE HAD TWO MORE HOURS ON SHIFT
An officer was killed on {day} at {town}. He had traded his Sunday off so that another man could go to a christening. The other man brought his lunch pail to the station and could not say why.

== disp_arson arson dispatch
{place} BURNS; NEIGHBORS FORM A LINE
Fire took {place} on {day}. Forty people passed buckets from the nearest pump, among them two who had not spoken since 1928. They have gone back to not speaking. The cause was a match, and the match was not an accident.

== disp_explosion explosion dispatch
WINDOWS OUT FOR THREE BLOCKS
A blast shook {town} on {day}. Police say dynamite. A glazier on the next street says it is the first good news he has had since Mr. Hoover was elected, and wishes to state that he was at his sister's.

== disp_runover run_over dispatch
CAR DID NOT STOP
{victim} was struck by a motor car on {day} at {town}. It did not slow before and it did not stop after. There are two kinds of driver in this county, and one kind goes back.

== disp_hostage hostage_taken dispatch
GUNMEN TAKE A PASSENGER THEY DID NOT PAY FOR
{victim} was taken from {place} on {day} at the point of a gun. The family have left the porch light burning and ask the other side to notice it.

== disp_freed hostage_freed dispatch known:true
HOME BY SUPPER, WITH CAB FARE
{victim}, missing since {day}, walked in unhurt. {o} had let the captive out near a diner, with a dollar and an apology about the driving. The dollar has been framed. The apology is being considered.

== disp_kindness kindness dispatch
ENVELOPE UNDER DOOR; NO CARD
{victim} of {town} found {amount} in a plain envelope on {day}. Police have asked if it could be stolen money. {victim} has asked if the police could be shown the last three rent notices first.

== disp_assault assault dispatch
BLACK EYE GIVEN, NOT RETURNED
A man was knocked down at {town} on {day}. He does not know who did it. He does know why, he says, and asks that it be left at that, and that his wife be told it was a door.

== disp_lost gang_member_lost dispatch
ONE FEWER IN THE BACK SEAT
One of the outlaw band is dead. The body was claimed by a mother who had come on the bus with a clean shirt in a paper sack. She asked our photographer to put the camera down, and he has asked us to say that he did.

== disp_escape escape dispatch known:true
NINE POLICE CARS CHASE ONE FORD; FORD WINS
{o} got clear of officers at {town} on {day}. Of nine cars that gave chase, two met each other, one met a hay wagon, and one was found at a diner, resting.

== disp_arrest arrest dispatch known:true
CAUGHT
{o} came quietly on {day} at {town}, if you do not count the last four miles. A crowd of three hundred gathered at the jail. Some came to cheer the police. This paper counted, and they went home early.

== disp_car car_theft dispatch
FORD AGENT PRAISES THIEVES' TASTE
Another V-8 was gone from its kerb in {town} on {day}. The owner had left the key in it, as he had every night for a year, to show that he trusted people. He now trusts most people.

== disp_train train_robbery dispatch
EXPRESS HELD UP; NO. 9 LATE FOR ANOTHER REASON
Robbers opened the express car on {day} and took {amount}. The railroad wishes it known that the robbery cost eleven minutes, and that the other two hours were a cow.

== disp_sighting sighting dispatch known:true
SEEN IN SIX TOWNS BY SUPPERTIME
Readers have reported {o} in {town}, in five other towns, and in one lady's pantry. To be in all of them on {day} would need an airplane and a great liking for preserves.

== disp_reward reward dispatch known:true
PRICE GOES UP; PRICE OF COTTON DOES NOT
The sum offered for {o} is now {amount}. A farmer at the market did the figures on a sack. It would take him six years, he said, or one telephone call, and he put the pencil away.

== disp_quiet quiet dispatch
NOTHING HAPPENED
No bank was robbed in the state this week. No car was taken that was not returned. Captain Teller gives the credit to his men. His men give it to the rain.

== ledg_bank bank_robbery ledger
CONFIDENCE UNSHAKEN AS {place} IS ROBBED
{amount} was stolen from the {place} on {day}. The directors met, and found the bank sound. This newspaper deplores the habit of cheering from the sidewalk, which it had thought confined to baseball and France.

== ledg_bank_dallas bank_robbery ledger town:dallas
OUTRAGE ON OUR OWN DOORSTEP
Gunmen took {amount} from the {place} in broad daylight on {day}. Mr. Harlan Whitlock, a gentleman known for his composure, said that he was composed. He said so four times. The vault has been called impregnable since 1924, chiefly by us.

== ledg_robbery robbery ledger
THE TRUE COST OF SENTIMENT
Hoodlums robbed {place} on {day}. We are told these people are the product of hard times. So are we all. The Ledger's elevator boy has a wife, a cough and nine dollars a week, and has yet to hold up a grocer.

== ledg_vault vault_blown ledger
DYNAMITE USED ON DEPOSITORS' MONEY
The vault of the {place} was opened with explosive on {day}. Of the notes inside, a part was stolen, a part was burned, and a part is being picked out of a chestnut tree by boys who have been asked, and asked again, to come down.

== ledg_officer officer_killed ledger known:true
HOW MANY MORE?
One more officer lies dead at {town}, and {o} still at large. We ask those who hum the ballads to attend the burial. It is on a working day. The pews at the back will be empty, as they always are.

== ledg_murder murder ledger known:false
CITIZEN SLAIN; POLICE HAVE NO NAME
{victim}, a person of regular habits, was killed on {day} at {town}. No description has been given. Those who saw it and are afraid may write to this newspaper, which has a slot in the door and does not look up.

== ledg_threat threat ledger known:true
BUSINESS MEN MENACED
Several respectable parties at {town} report threats made to their faces by {o}. Asked what was said, one replied that it was mostly the tone. He has engaged a night watchman, who has engaged a dog.

== ledg_escape escape ledger
PURSUIT ENDS AT COUNTY LINE, AS USUAL
Bandits crossed into another jurisdiction on {day} while officers stood at the painted line and watched the dust settle. The Ledger has long urged a national police. It would also accept a longer line.

== ledg_arrest arrest ledger known:true
LAW TRIUMPHS
{o} in custody at {town}. Let it be noted that no regiment was needed, no new tax and no committee, only firm men. Captain R. Teller appears in our photograph, centre, with his better side to the lens.

== ledg_mortgage mortgages_burned ledger
PAPERS BURNED AT {place}; DEBTS REMAIN, SAY LAWYERS
Notes and deeds were set alight in the stove during the robbery of {day}. Counsel advises that a debt is not smoke. Counsel was then asked how he meant to prove any of them, and has gone away to look something up.

== ledg_hostage hostage_taken ledger
CAPTIVE SEIZED IN DAYLIGHT
{victim} was carried off from {place} on {day}. The public is asked to report any motor car travelling at high speed. The public is asked not to report every motor car travelling at high speed. The switchboard has made this request in tears.

== ledg_reward reward ledger known:true
REWARD RAISED TO {amount}
Subscribers have increased the sum offered for {o}. The Bankers Association reminds claimants that conviction is not required. This paper printed that sentence once, read it over, and will not be printing it again.

== cour_bank bank_robbery courier
ROBBERS WHITE, SAY ALL WITNESSES; THREE OF OUR YOUNG MEN HELD
The {place} was robbed on {day}. Every witness described the robbers. By evening police had stopped three men from Crowdus Street who match nothing in the description but the word "man". All three were home by midnight. One will need a new coat.

== cour_bank_two bank_robbery courier place_type:bank
WHOSE BANK?
{amount} was taken from the {place} on {day}. It is a bank that will hold our savings and will not lend on them. Our sympathy is with the tellers, who were frightened. We looked for some for the directors, and will look again next week.

== cour_murder murder courier town:dallas
{victim} REMEMBERED
The daily papers gave {victim} two lines. {victim} owed nobody, sang in tune, and was known on our street by first name. Those who wish to sit with the family may come to the side door. Bring a dish if you have one, and come if you have not.

== cour_officer officer_killed courier
PRAYERS SAID ON CROWDUS STREET FOR DEAD OFFICER
An officer was killed at {town} on {day}. Prayers were said for his children here as elsewhere. It was also prayed that nobody on this street be made to answer for it. Both prayers were sincere, and the second was longer.

== cour_kindness kindness courier
SCHOOL STOVE LIT; NO QUESTIONS ENTERTAINED
{amount} came to {victim} on {day} by way of a barber's chair, wrapped in a hot towel. Our reporter asked where it was from. The barber said that a man talks when his face is covered in soap, and that his own face was dry.

== cour_explosion explosion courier
CITY WILL MEND ONE SIDE OF STREET
Following the blast of {day} at {town}, men with glass and putty have been sent to those premises north of the tracks. South of the tracks the Ladies' Burial Society has hung quilts. The quilts are better looking.

== cour_escape escape courier known:true
FOUR CARS, FORTY OFFICERS, NO BANDIT
{o} left {town} on {day} by the one road where nobody had been posted. An elderly gentleman of our acquaintance had told the police about that road. He was told to move along, and he did, and so did the bandits.

== cour_freed hostage_freed courier
"THEY SAID MA'AM," SAYS FREED CAPTIVE
{victim} is home. Asked what the bandits were like, {victim} said that they were tired, that they were young, and that one of them had said please to a waitress. Asked if that excused it, {victim} said no, and that it was noticed all the same.

== cour_betrayal betrayal courier
A WORD ABOUT REWARDS
Somebody told the law where to look at {town} on {day}. We know that a reward is money and that money is supper. We also remember how many were fetched to the wrong door on somebody's word. Think of whose door it is.

== cour_arrest arrest courier known:true
{o} HELD; BREAKFAST SERVED
It was eggs. We know because the woman who cooks for the jail at {town} reads this paper. She reports that word was sent back to ask who had made them, and to say thank you, which in eleven years at that stove is a first.

== cour_quiet quiet courier
A GOOD WEEK
Nobody known to us was robbed, struck, or invited downtown. Mrs. Bessie Tate's peach stand sold out by ten. Deacon Shaw played a wedding and two encores. We had set aside a column for trouble and are pleased to fill it with this.
`);
