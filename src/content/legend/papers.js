// What is printed and pasted up once a story has begun to grow, and the letters you can send. The first report of a deed is in ../news; the town's own paper prints these some days later.
import {aways,headlines,posters,signs,letters} from './_kit.js';
export default [...headlines(`
== bank plain
{amount} STOLEN FROM {place}, PEOPLE NOW SAY
People in {town} now say that the robbers took {amount} from {place}. The bank says that it was much less. Its president asks customers not to repeat false figures.
== bank kind
DID ROBBERS GIVE MONEY TO THE POOR? BANK SAYS NO
Three people have told this paper that {o} gave money back to poor customers at {place}. None of the three was there. A teller who was there says that it did not happen, but that the robbers were polite.
== bank cruel
CUSTOMERS SAY {place} ROBBERS WERE CRUEL
Two customers now say that {o} shouted at people and pushed them to the floor at {place}. Last week the same two said that the robbers were quiet. Police will question both of them again.
== store plain
HOW MANY ROBBERS WERE THERE? CUSTOMERS SAY {n}
Customers say that {n} robbers held up {place}. The owner, who was there, says that there were not so many.
== store kind
STORE OWNER ASKED ABOUT POLITE ROBBERS
Strangers keep stopping at {place} to ask whether {o} really paid for a loaf of bread. The owner says that he does not know, because he was looking at the guns.
== store cruel
ROBBED STORE MAY HAVE TO CLOSE
The owner of {place} says that {o} took all his money, and also what he had saved for medicine. He does not know whether he can keep the store open.
== killing plain
FRIENDS REMEMBER {victim}
Friends and family of {victim} met on Sunday to remember him. Neighbors have collected money for the funeral. Police are still looking for the killers.
== killing cruel
FAMILY OF {victim} ANGRY ABOUT SONGS
People have begun to sing songs about {o} in the bars. The family of {victim} ask people to stop. "They sing about the killers," said his sister, "and nobody mentions him."
== mercy plain
FREED HOSTAGE SPEAKS TO ELKS CLUB
The hostage whom {o} set free near {town} told his story to the Elks on Thursday. He said that he was well treated and was let go beside the road.
== mercy kind
MOTHER OF HOSTAGE THANKS ROBBERS
"They brought my boy home, and they wiped their feet at the door," said the mother of the man whom {o} set free. The sheriff reminded her that they had also taken him.
== mercy cruel
FREED HOSTAGE STILL AFRAID
The man whom {o} took hostage near {town} cannot sleep and has not gone back to work. "People say that they were kind to me," he said. "They pointed a gun at my head."
== gift plain
POOR FAMILY FINDS MONEY AT DOOR
A family near {town} found money on their doorstep on Monday. They say that they do not know who left it. Their neighbors believe that it was {o}.
== gift kind
CHURCH KEEPS ROBBERS' MONEY
The sheriff has asked the church to return money that it was given by {o}. The pastor says that he cannot, because he has already spent it on a new roof.
== gift cruel
STOREKEEPER: "THEY GAVE AWAY MY MONEY"
People near {town} are grateful to {o} for a gift of money. A storekeeper nearby was robbed of nearly the same sum the day before. He would like it back.
== escape plain
POLICE CHIEF: ROBBERS' CAR IS ONLY A FORD
Some people now say that {o} escaped from {n} police cars at once. The chief says that this is not true. He says that the robbers have an ordinary Ford, and that his men need faster cars.
== escape kind
ROBBERS HELPED DEPUTY OUT OF DITCH
A deputy's car went into a ditch near {town} during a chase. He says that somebody threw him a rope and drove on. Many people believe that it was {o}.
== escape cruel
MELON GROWER HURT IN POLICE CHASE
A melon grower was thrown from his wagon near {town} when {o} drove past at high speed. His arm is broken, and the wagon is destroyed. He asks who will pay for it.
== fire plain
FIRE DESTROYED ONLY ONE BUILDING
Some newspapers have reported that {o} burned down most of {town}. This is wrong. Only {place} was destroyed, and nobody else in town lost a home.
== fire kind
DOG SAVED FROM FIRE AT {place}
A witness says that {o} carried a dog out of {place} before the fire. The dog is at the police station, where the owner can collect it.
== fire cruel
OWNER LOSES EVERYTHING IN FIRE
The owner of {place} spent thirty years building up his business. Yesterday he searched the ashes and found only the cash drawer. Police believe that {o} set the fire.
== arrest plain
CROWDS COME TO SEE {o} IN JAIL
Hundreds of people have come to the jail to see {o}. The sheriff asks the public to stay away and not to bring cameras.
== arrest kind
FLOWERS SENT TO PRISONER
Eleven bunches of flowers arrived at the jail for {o} on Tuesday. The sheriff has given them to the hospital.
== arrest cruel
JAILER QUITS AFTER ONE NIGHT
A jailer who guarded {o} for one night has given up his job. He says that he and his family were threatened.
`),...posters(`
== hero
WANTED. {o}. Reward {bounty}. (In pencil below:) We will not tell you anything.
WANTED. {o}. May be polite, but is armed. Call the sheriff.
== butcher
WANTED. {o}. Reward {bounty}. Armed and dangerous. Do not go near them. Call the sheriff.
WANTED FOR MURDER. {o}. If you see them, telephone at once. The county pays for the call.
== famous
WANTED. {o}. Reward {bounty}. Do not remove this poster. It belongs to the county.
WANTED. {o}. (Fourth printing. Please stop taking these.)
== ghost
WANTED. Name unknown. No description. If you know anything about these robberies, call the sheriff.
`),...aways(`
== jail
{who} IN COUNTY JAIL
{who}, who is well known at {place}, was arrested and is in the county jail. The sheriff would not say for how long.
== jail
{who} ARRESTED
{who} has been arrested and will be in jail for some time. Friends at {place} say that they are surprised.
== crook
{who} WAS A CRIMINAL, SAYS SHERIFF
Everybody at {place} knew {who} as an honest neighbor. The sheriff now says that {who} has been stealing for some time. He asks anybody who has lost property to come forward.
== left
{who} MOVES TO CALIFORNIA
{who} has sold the furniture and left for California to look for work. {place} has lost a regular visitor.
== left
{who} LEAVES TOWN
{who} left on the morning train with two bags. People at {place} do not know where {who} has gone.
== visit
{who} VISITING RELATIVES
{who} is away for some days on family business. Anybody with a message may leave it at {place}.
== released
{who} OUT OF JAIL
{who} has been released from jail and is back in town. Friends at {place} welcomed {who} back.
== back
{who} HOME FROM CALIFORNIA
{who} has come home. There was no work in California and too many people looking for it. {who} can be found at {place} again.
`),...signs(`
== hero
NO CREDIT. BUT IF YOU HELPED US, YOU EAT FOR FREE
WE DO NOT ANSWER QUESTIONS ABOUT OUR CUSTOMERS
== butcher
NO CASH KEPT IN THIS STORE. THE OWNER HAS A GUN
WE CLOSE AT DARK UNTIL THE KILLERS ARE CAUGHT
== famous
THE FAMOUS OUTLAWS ATE AT THIS TABLE. PIE 10 CENTS, AT THIS TABLE 15
THIS STORE WAS ROBBED BY THE FAMOUS BANDITS. COME IN AND SEE
== ghost
BACK DOOR LOCKED BECAUSE OF BURGLARS. PLEASE USE THE FRONT
`),...letters(`
== verse
Send the verses you wrote
POEM ARRIVES IN THE MAIL
A poem about the outlaws has come to this office without an address. We believe that {o} sent it, and we print it below. The police have the envelope.
== verse
Send the verses you wrote
A POEM, POSTMARKED {town}
This paper has received a poem from {o}, mailed in {town}. We have given the envelope to the police and kept the poem. Readers will find it on this page.
== deny
"That is not how it was"
"IT WAS NOT US," SAYS LETTER ABOUT {place}
A letter from {o} says that the reports about {place} are wrong. The letter says that somebody else did it, and asks us to print the truth.
== claim
"That was us, and here is how you can tell"
LETTER CLAIMS {place} CRIME
In a letter signed {o}, the writer admits the crime at {place}. As proof, the letter says that the calendar on the wall there showed the wrong month. We went to look, and it did.
== widow
Twenty dollars, for the family. No name on it
MONEY SENT TO FAMILY OF {victim}
The family of {victim} received an envelope with twenty dollars in it and no name. They believe that it came from the killers, and they have not decided whether to keep it.
== farewell
"You will not hear from us again"
OUTLAWS SAY THEY ARE LEAVING
A letter from {o} says that they have left this part of the country and will not come back. Police think that it may be a trick.
`)];
