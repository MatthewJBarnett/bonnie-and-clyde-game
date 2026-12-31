// The Cimarron Plainsman (Boise City: one editor, no rain) and The Bienville Messenger (Gibsland: church suppers and manners). Format: _kit.js.
import {stories} from './_kit.js';
export default stories(`
== plai_bank bank_robbery plainsman town:boise_city
BANK LOSES {amount} IN ROBBERY
{robbers} took {amount} from {place} on {day}. The bank asked your editor to write how sad this is. The same bank has taken eleven farms in this county since January, and your editor wrote about that too.

== plai_bank_boise bank_robbery plainsman town:boise_city
OUR SAVINGS ARE GONE
{robbers} took {amount} from {place} on {day}. Do not cheer. The money was ours. Some of it was for seed, and some of it was for a funeral. We ask for it back.

== plai_robbery robbery plainsman known:false weather:duststorm
{place} ROBBED DURING DUST STORM
{place} was robbed on {day}, and {amount} was taken. Everybody in town had a handkerchief over his face because of the dust, so the sheriff has no description.

== plai_robbery_plain robbery plainsman place_type:store
{place} LOSES {amount}
{place} was robbed of {amount} on {day}. Most of the customers buy on credit, and the owner now has to ask them for the money.

== plai_kindness kindness plainsman
{victim} GIVEN {amount}
Somebody gave {victim} {amount} on {day} and did not leave a name. The relief office wants to take the same sum off the family's relief money. Your editor thinks that this would be shameful.

== plai_mortgages mortgages_burned plainsman
MORTGAGES BURNED ON {day}
The bank's mortgages were burned at {place}, and pieces of burned paper fell on the street for twenty minutes. Mr. Horace Pell caught one with his own name on it. He says that he can keep his farm now.

== plai_murder murder plainsman town:boise_city
{victim} KILLED
{victim} was killed in {town} on {day}. There are few people left in this county, and everybody knew {victim}. The funeral will be at the Prairie Tabernacle. The bell will ring at ten.

== plai_officer officer_killed plainsman town:boise_city
OFFICER KILLED IN {town}
An officer was killed on {day} in {town}. Many of you were angry with him, because he brought you the bank's letters when you lost your farms. He did not write those letters. He was a decent man, and he leaves a family.

== plai_escape escape plainsman known:true weather:duststorm town:boise_city
{o} ESCAPED IN DUST STORM
Officers were four hundred feet behind {o} on {day} when the dust came. They lost the road, and then they lost each other. Mrs. Yoder, of the Mercantile, found all of them by beating a pan, and she gave them supper.

== plai_car car_theft plainsman
TRUCK STOLEN
A flatbed truck was stolen in {town} on {day}. It has no brakes and no second gear. The owner's best hen was asleep in the cab, and he would like to have her back.

== plai_threat threat plainsman town:boise_city
BANKER SAYS THAT HE WAS THREATENED
A banker in {town} says that somebody threatened him on {day}. He has asked the sheriff for protection. Several farmers told your editor that the banker had threatened them first, with a letter that gave them thirty days to leave.

== plai_arrest arrest plainsman known:true
{o} CAUGHT; ELEVEN FAMILIES LOSE FARMS
{o} [is|are] in jail. Your editor is glad of that. In the same week eleven families lost their farms and left this county, and no other newspaper wrote about them.

== plai_shut place_shut plainsman town:boise_city
{place} HAS CLOSED
{place} has closed for good, because nobody will insure it after the last robbery. It is the nineteenth place on Main Street to close.

== plai_sighting sighting plainsman known:true
{o} MAY HAVE BEEN SEEN IN {town}
Mr. Harker thinks that he saw {o} drive past on {day}. He was a long way off, and he says that it may also have been the Lutheran minister.

== plai_runover run_over plainsman weather:duststorm
{victim} HIT BY CAR IN DUST STORM
{victim} was hit by a car on {day}, at noon, when the dust made it as dark as night. The driver could not see, but he should have stopped to help. When you drive in the dust, go slowly and sound your horn.

== plai_quiet quiet plainsman
NEWS OF THE WEEK
There was dust from Monday to Saturday. On Sunday the wind stopped. There was no rain.

== mess_bank bank_robbery messenger town:gibsland
{place} ROBBED ON {day}
{robbers} were in {place} for six minutes on {day} and left with {amount}. Nobody took off his hat. Mrs. L. Broussard, who had come in for stamps, has given the sheriff a very full description.

== mess_bank_town bank_robbery messenger town:gibsland
BANK ROBBED; TOWN SHOOTS BACK
When the bank bell rang on {day}, nineteen men of Gibsland ran out with their guns and fired. The bullets hit the depot, the feed store sign and Mr. Lemoine's car. Nobody was hurt. Choir practice was moved to Friday.

== mess_robbery robbery messenger town:gibsland
{place} ROBBED; NEIGHBORS HELP
{place} was robbed of {amount} on {day}. Neighbors have brought the owners two hams, and the church is collecting money for them. The store is open as usual.

== mess_kindness kindness messenger
{victim} RECEIVES A GIFT
{victim} has received {amount} from somebody who did not leave a name. {victim} thanks the giver with all of us. The money will be used for the doctor and for shoes.

== mess_assault assault messenger
DOCTOR TREATS BEATEN <MAN|WOMAN|PEOPLE> IN {town}
<A man was|A woman was|People were> beaten in {town} on {day}. The doctor orders a week of rest. If you know who did it, please speak to the sheriff.

== mess_shut place_shut messenger town:gibsland
{place} CLOSED FOR THE PRESENT
{place} is closed after its recent trouble. Neighbors have been taking meals to the owners, who send their thanks and hope to open again soon.

== mess_lost gang_member_lost messenger
ONE OF THE OUTLAWS IS DEAD
We hear that one of the outlaws has died. We prayed for the family in church on Sunday.

== mess_murder murder messenger town:gibsland
FUNERAL OF {victim} ON SATURDAY
{victim} was killed on {day} in {town}. The funeral is on Saturday, and there will be dinner at the church afterward. The family has asked us not to speak of revenge.

== mess_officer officer_killed messenger town:gibsland
LAMPS LIT FOR DEAD OFFICER
An officer was killed on {day} in {town}. That night every house between the church and the depot put a lamp on the porch for him. The church is collecting money for his family.

== mess_hostage hostage_taken messenger
{victim} TAKEN AT GUNPOINT
{robbers} took {victim} away from {place} on {day}. We are praying for a safe return. Mrs. Pettigrew will pour the tea at the Eastern Star meeting instead.

== mess_freed hostage_freed messenger known:true
{victim} IS HOME
{o} let {victim} go, and {victim} is home and well. {victim} says that the drive was much too fast, and that everybody in the car was polite.

== mess_threat threat messenger
MAN THREATENED WITH PISTOL
Somebody threatened a man with a pistol on {day} in {town}. Nobody was hurt. The sheriff would like to speak to anybody who saw it.

== mess_car car_theft messenger town:gibsland
CAR STOLEN IN {town}
A car was stolen in {town} on {day}. It belonged to Deacon Hale. He has gone back to driving his horse and buggy, and says that he should never have stopped.

== mess_sighting sighting messenger known:true
{o} SEEN NEAR {town}
Several people say that they saw {o} near {town} on {day}. [He was|She was|They were] buying soap and gave no trouble. The sheriff asks to be told if [he comes|she comes|they come] back.

== mess_betrayal betrayal messenger
SOMEBODY TOLD THE OFFICERS
The officers knew where to wait in {town} on {day}, so somebody must have told them. We do not know who it was. We ask our readers not to accuse their neighbors.

== mess_quiet quiet messenger
PERSONALS
Miss Della Bright has a new calf. Mr. R. Thibodeaux was arrested for fishing without a license and is home again. Mrs. Broussard visited her sister on Sunday.
`);
