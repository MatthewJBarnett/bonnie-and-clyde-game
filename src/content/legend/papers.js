// What is printed and pasted up once a story has begun to grow, and the letters you can send. The first report of a deed is in ../news; the town's own paper prints these some days later.
import {aways,headlines,posters,signs,letters} from './_kit.js';
export default [...headlines(`
== bank plain
{place} NOW SAID TO HAVE LOST {amount}
The sum taken from {place} has grown again. It was a good deal less on the day. The president asks readers to stop adding to it, as depositors are starting to ask him where he got so much.
== bank kind
DID BANDITS PAY FARMERS' DEBTS? BANK SAYS NO, LOUDLY
Three persons who were not there have told this paper that {o} gave money back to the poor at {place}. The one who was there does not remember that. He does remember that they said please.
== bank cruel
WITNESS TO {place} RAID NOW RECALLS MORE CRUELTY
A customer who said last week that {o} behaved well now remembers shouting. A second remembers screaming. A third was in Tulsa. The police have asked all three to write it down, and to stop meeting for coffee.
== store plain
{n} BANDITS NOW COUNTED IN HOLD-UP
The keeper of {place} knows how many robbed him, having been there. He has been corrected about it by his own customers, and has begun to doubt himself.
== store kind
"THEY PAID FOR THE BREAD": KEEPER TIRED OF QUESTION
Strangers stop at {place} to ask whether {o} truly paid for a loaf. The keeper says he was looking at the gun. He has put up a card that says YES, to save time.
== store cruel
FOUR CENTS AND A MEDICINE JAR
Much is said in favor of {o} in places where nobody has been robbed. At {place} the drawer is being kept open, and empty, so that people may look at it.
== killing plain
{victim} REMEMBERED
Friends of {victim} met on Sunday. They told stories in which nobody was shot. This paper was asked to print one. It was about a borrowed ladder, and too long, and we wish now that we had made the room.
== killing cruel
THE NAME WAS {victim}
Songs are being made about {o}. We have heard two. Neither mentions {victim}, who had a name that would have rhymed with a number of things.
== mercy plain
FREED MAN TELLS IT AGAIN
The hostage let go by {o} near {town} addressed the Elks on Thursday. It was a longer captivity than when he told it on Monday. The applause was sincere on both occasions.
== mercy kind
MOTHER OF FREED MAN HAS NO COMPLAINT
"They wiped their feet," said the mother of the man whom {o} set free. She was asked whether they were not dangerous criminals. She said that so was her late husband's brother, and he never wiped his.
== mercy cruel
MERCY, OR SPORT?
Those who praise {o} for letting a hostage go might ask him how he sleeps. We did. He said, on the side facing the door.
== gift plain
MONEY LEFT BY UNKNOWN HAND; EVERYONE KNOWS WHOSE
Another family near {town} has found money and not found out where it came from. They were seen to look down the road as they said it.
== gift kind
CHURCH ASKED TO RETURN BANDIT'S DOLLAR; ROOF FIXED ALREADY
The sheriff has asked for a sum believed to have come from {o}. The pastor replied that he would be glad to give it back, and that the sheriff would find it nailed down, forty feet up, and keeping the rain out.
== gift cruel
WHOSE MONEY WAS IT?
Thanks have been offered to {o} for a gift near {town}. A storekeeper down the road from there was robbed of nearly the same sum. He has written to ask whether he might be thanked as well.
== escape plain
CAR CREDITED WITH {n} IMPOSSIBLE FEATS
It is now said that {o} outran an airplane. The chief asks citizens to remember that it is a Ford. A Ford dealer asks them to remember it too.
== escape kind
DEPUTY THANKS PARTY UNKNOWN FOR ROPE
A deputy whose car lay in a ditch near {town} will not say who threw him a line. He says it was a good knot.
== escape cruel
"WHAT ABOUT MY WAGON?"
There is talk of the fine driving of {o}. A melon grower who was on the same road at {town} has been going from office to office with a wheel under his arm. It is the only one he found.
== fire plain
FIRE AT {place} STILL GROWING, IN THE TELLING
The fire at {place} has now destroyed most of {town}, according to visitors from elsewhere. {town} is standing. It wishes to thank those who sent blankets.
== fire kind
DOG SAVED FROM FLAMES; WHOSE DOG?
It is said that {o} went back into {place} for a dog. Seven persons have come to claim it. No dog has come forward.
== fire cruel
THIRTY YEARS TO BUILD
The owner of {place} was seen in the ashes with a rake. He has found the cash drawer and one spoon. He said that it was a very good spoon.
== arrest plain
CELL OF {o} VISITED BY HUNDREDS
The jail has asked the public to stop bringing cameras. The cell is an ordinary cell. A piece of the bench has already gone.
== arrest kind
FLOWERS FOR PRISONER; SHERIFF HAS HAY FEVER
Eleven bunches came for {o} on Tuesday. The sheriff has moved his desk into the street.
== arrest cruel
TURNKEY GIVES NOTICE
A man who sat outside the cell of {o} for one night has taken up his father's trade, which is wells. He says that it is quieter down there.
`),...posters(`
== hero
WANTED. {o}. Reward {bounty}. (In pencil below:) Not by us.
WANTED. {o}. Known to be polite. This is not a recommendation.
== butcher
WANTED. {o}. Reward {bounty}. Do not approach. Do not speak. Go home and telephone.
WANTED FOR MURDER. {o}. If you have seen them, your county will pay for the call.
== famous
WANTED. {o}. Reward {bounty}. This notice is county property. Taking it as a souvenir is also a crime.
WANTED. {o}. (Fourth printing. Please stop taking these.)
== ghost
WANTED. Name not known. Face not known. Anybody who knows anything is asked to say so.
`),...aways(`
== jail
{who} HELD AT THE COUNTY JAIL
{who}, well known at {place}, is a guest of the county. The sheriff would not say for how long. Somebody has been in to feed the cat.
== jail
{who} WILL BE AWAY SOME TIME
There was a chair empty at {place} this morning. {who} is in jail. Those who are surprised and those who are not were about even at the barber's.
== crook
{who} LED TWO LIVES, SAYS SHERIFF
Until this week {who} was a face everybody knew at {place}. The sheriff now has a list of evenings to ask about. Several neighbors have gone home to count their spoons.
== left
{who} GOES WEST
{who} has sold what could be sold, given away the stove, and gone. The place at {place} is empty. A forwarding address was promised.
== left
ONE FEWER AT CHURCH ON SUNDAY
{who} left on the morning train with two bags and did not look back, says the station agent, who always checks. {place} will have to manage.
== visit
{who} IS VISITING RELATIVES
{who} is away for some days on family business. Whoever is owed money at {place} is asked to be patient, and whoever owes it is asked not to be.
== released
{who} IS HOME
{who} has served the time and is back in town. Nobody at {place} said anything, and then somebody poured a coffee.
== back
{who} IS BACK, AND THINNER
{who} has returned. It was hot, there was no work, and the oranges belonged to somebody. The old place at {place} had been kept, more or less.
`),...signs(`
== hero
NO CREDIT, EXCEPT YOU KNOW WHO
WE HAVE NOT SEEN ANYBODY
== butcher
CASH KEPT ELSEWHERE. SO IS THE GUN. GUESS WHICH IS NEARER
CLOSED AT DARK UNTIL THEY ARE CAUGHT
== famous
THEY SAT AT THIS TABLE. PIE 10 CENTS. AT THIS TABLE, 15
AS ROBBED BY THE FAMOUS BANDITS
== ghost
WE LOCK THE BACK NOW TOO
`),...letters(`
== verse
Send the verses you wrote
VERSES FROM SOMEBODY ON THE ROAD
These came in the mail with no address and two stamps, one more than it needed. We do not say that they came from {o}. We say that whoever wrote them has been listening to people talk.
== verse
Send the verses you wrote
A POEM, POSTMARKED {town}
Our city desk read these lines from {o}, and wept, and then checked its watch and wallet. The spelling is perfect. The police have been given the envelope. We kept the poem.
== deny
"That is not how it was"
"NOT US," SAYS LETTER ON {place} AFFAIR
A letter from {o} corrects what has been printed and said about {place}. It is short, and offended. It ends by saying that they have done enough, and see no reason to be given other people's work as well.
== claim
"That was us, and here is how you can tell"
LETTER GIVES NAMES IN {place} AFFAIR
A letter signed {o} describes the inside of {place}, including a calendar that was two months behind. Somebody has gone to look. It was.
== widow
Twenty dollars, for the family. No name on it
TWENTY DOLLARS, NO NAME
An envelope came for the family of {victim}. There was no letter in it, only a sheet of paper with nothing written on it, folded as if something had been going to be. The family have not decided what to do with the money.
== farewell
"You will not hear from us again"
"GONE, AND NOT COMING BACK"
Word came from {o} of having left this part of the country, and wishing it well. Police think it a trick. Our circulation manager hopes that it is.
`)];
