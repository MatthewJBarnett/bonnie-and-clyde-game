// How a story sounds as it travels. Stage 0 saw it, 1 read it, 2 had it from somebody, 3 was there himself, or says so.
import {rumours,hows,whos} from './_kit.js';
export default [...rumours(`
== bank 0
I was standing in line at {place} when {o} came in with guns. I was so frightened!
I saw it all. {o} robbed {place} and took {amount}.
== bank 1
The newspaper says that {o} stole {amount} from {place}.
Did you read about {place}? {o} robbed it. My brother-in-law read it out to us at breakfast.
== bank 2 plain
I heard that {n} of them robbed {place}, and that they got {amount}.
== bank 2 kind
People say that {o} asked which customers at {place} were poor, and gave them their money back.
== bank 2 cruel
I heard that {o} made all the customers at {place} kneel on the floor, even an old lady who couldn't get up again.
== bank 3 plain
My cousin lives in {town}. He says that there were {n} robbers at {place}, and they took {amount}.
== bank 3 kind
{o} robbed {place} and then put five dollars in the mailbox of every poor family in {town}. That's what I was told.
== bank 3 cruel
I heard that {o} shot out all the windows of {place}, just for fun, and laughed about it.
== store 0
I was there when {o} robbed {place}. They pointed guns at the owner and took {amount} from the till.
{o} just robbed {place}. The owner's still shaking.
== store 1
The newspaper says that {o} robbed {place} and took {amount}. The owner can't afford to lose that.
== store 2 plain
I heard that {n} of them robbed {place} for only {amount}. That isn't much to share between them.
== store 2 kind
They say that {o} robbed {place}, but tore up the list of what the poor customers owed.
== store 2 cruel
They say that {o} even took the money the owner of {place} was saving for medicine.
== store 3 plain
Somebody told me that {o} got {amount} from {place}. I didn't know that a store could make so much money.
== store 3 kind
I heard that {o} robbed {place}, but paid for a loaf of bread before leaving.
== store 3 cruel
I heard that {o} pulled the wedding ring off the owner's wife at {place}.
== killing 0
{o} killed {victim} near {place}. I saw it happen, and I can't stop thinking about it.
== killing 1
It's in the newspaper. {o} killed {victim} near {place}.
== killing 2 plain
Have you heard that {victim} was killed? My wife took some food to the family, but nobody could eat.
== killing 2 cruel
They say that {o} shot {victim} and then drove away without even looking back.
== killing 3 plain
A man was killed over in {town}. I think his name was {victim}. They say that {o} did it.
== killing 3 cruel
I heard that {victim} had his hands up, and that {o} shot him anyway.
== mercy 0
{o} took a hostage, but let him go. He walked home, and he isn't hurt.
== mercy 1
The newspaper says that {o} let a hostage go near {town}, and that he wasn't hurt.
== mercy 2 plain
I heard that {o} let the hostage out by the road and told him how to get home.
== mercy 2 kind
The hostage says that {o} gave him a coat, because it was a cold night.
== mercy 2 cruel
I heard that {o} made the hostage dance before letting him go. He's sixty years old!
== mercy 3 plain
That hostage tells everybody how {o} took him away and let him go. The Elks club even invited him to speak.
== mercy 3 kind
I heard that {o} drove the hostage all the way home and apologized to his mother.
== mercy 3 cruel
I heard that {o} tried to shoot the hostage, and only let him go because the gun was empty.
== gift 0
{o} gave that family some money. I saw it lying on their kitchen table.
== gift 1
It wasn't in the newspaper, but {o} paid that family's bills. They told me so themselves.
== gift 2 plain
I heard that {o} gave a poor family {amount} and didn't want any thanks.
== gift 2 kind
Those people had a sick child and no money, so {o} paid the doctor for them.
== gift 2 cruel
{o} gave them money, but it was stolen money. I wouldn't have taken it.
== gift 3 plain
People say that if you put a lamp in your back window, {o} might stop and leave you some money. We've tried it all week.
== gift 3 kind
A widow near {town} couldn't pay the bank. {o} gave her the money, and then robbed the banker on his way home!
== gift 3 cruel
I heard that {o} gave a man stolen money, and that the police arrested him when he spent it.
== escape 0
I saw {o} drive past, very fast. The police came a minute later, but they were much too slow.
== escape 1
The newspaper says that {o} got away from the police again. The county wants to buy a faster car.
== escape 2 plain
I heard that {o} drove straight through a river to get away from the police.
== escape 2 kind
I heard that a deputy's car went into a ditch, and that {o} stopped to throw him a rope.
== escape 2 cruel
{o} pushed three cars off the road while getting away. People were hurt.
== escape 3 plain
I heard that {n} police cars chased {o}, and that not one of them could keep up.
== escape 3 kind
They say that {o} stopped in the middle of a police chase to let a farmer's hens cross the road.
== escape 3 cruel
They found the car that {o} got away in. People say that there was blood all over the seats.
== fire 0
{place} burned down last night. I saw the flames from my window. I think {o} did it.
== fire 1
The newspaper says that {o} set fire to {place} on purpose.
== fire 2 plain
I heard that {o} blew up {place} with {n} sticks of dynamite.
== fire 2 kind
They say that {o} went into {place} and got the dog out before the fire started.
== fire 2 cruel
I heard that {o} parked across the road from {place} and watched it burn.
== fire 3 plain
Somebody told me that {o} burned down half of {town}, but it was only {place}.
== fire 3 kind
{place} was insured, so the owner got his money back. Some people think he asked {o} to burn it.
== fire 3 cruel
They say that {o} burned down {place} because the owner had been rude.
== arrest 0
The police have caught {o}! I saw them put the handcuffs on.
== arrest 1
{o} got arrested! There's a photograph in the newspaper.
== arrest 2 plain
I heard that {o} asked the jailer for paper and a pencil, to write a letter home.
== arrest 2 kind
The jailer's wife felt sorry for {o} and baked a pie.
== arrest 2 cruel
I heard that {o} threatened the jailer's children, and now he wants a different job.
== arrest 3 plain
I heard that {n} men guarded the jail, and that {o} still got out over the roof.
== arrest 3 kind
They say that the sheriff left the key where {o} could reach it, because he felt sorry for them.
== arrest 3 cruel
They say that {o} bit the jailer and tried to take his gun.
`),...hows(`
== door true
They walked in through the front door at {place} with their guns out.
== door false
They dug a tunnel into {place} from the barber's shop next door.
== con true
They didn't even use guns. They had false papers, and the manager of {place} let them in himself.
== con false
They went into {place} shooting, without any warning.
== dark true
They did it at night, when {place} was empty, so nobody was hurt.
== dark false
They robbed {place} in the middle of the day, with the whole street watching.
== wages true
Then they gave the workers their wages out of the stolen money.
== wages false
That money was for the workers' wages, so now two hundred men won't be paid.
== notes true
They burned all the mortgages at {place} too, so a lot of farmers don't owe anything now.
== notes false
They could have burned the mortgages at {place}, but they left them there.
`),...whos(`
== bank
{one} did the talking, and the others pointed their guns at everybody.
It was {one} who carried the bag with the money.
== store
It was {one} who emptied the till.
== killing
It was {one} who shot {victim}. The others were shouting to stop.
== mercy
It was {one} who said that the hostage could go.
== gift
It was {one} who brought the money. The others waited in the car.
== escape
{one} was driving.
== fire
It was {one} who lit the match.
== arrest
{one} was the one they caught. The others got away.
`)];
