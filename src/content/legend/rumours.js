// How a story sounds as it travels. Stage 0 saw it, 1 read it, 2 had it from somebody, 3 was there himself, or says so.
import {rumours,hows,whos} from './_kit.js';
export default [...rumours(`
== bank 0
I was in line. {o}, plain as you are. I had my book in my hand, and I still have the book.
They took {amount} out of {place}. I looked at the clock the whole time. It was somewhere to look.
== bank 1
The paper has it at {amount}, out of {place}. The bank says different. A bank always says different.
It was {o} at {place}. My brother-in-law reads the paper out loud, so I had it twice.
== bank 2 plain
I heard {amount}, and {n} of them, and one stood on the counter. Now, why would anyone stand on the counter?
== bank 2 kind
They say {o} asked who had savings in {place}, and gave those people theirs back first. I don't say I believe it. I say I liked hearing it.
== bank 2 cruel
I heard {o} made them all kneel, at {place}, and an old lady could not get up again. Nobody helped her for the longest time.
== bank 3 plain
{amount}. And {n} in the gang, and a motor that ran without any noise at all. My cousin was in {town} and he'd have seen it, but he had his back to it.
== bank 3 kind
{o} took {amount} from {place}, and next morning there was a five dollar bill in every mailbox on the poor side of {town}. We don't have a mailbox. That's the only reason.
== bank 3 cruel
{o} shot the glass out of {place} for the pleasure of the noise. {amount}, and laughing. They say you could hear the laughing in the next county, and that's where I was.
== store 0
{o} came in and took what was in the drawer. {amount}. You'd think it was a bank, the way the guns came out.
It was at {place}. He'd just swept. He kept saying that he'd just swept.
== store 1
{o} at {place}, the paper says. {amount}. That's somebody's flour.
== store 2 plain
{n} of them, I heard, for {amount}. They can't have got much each. They'd do better picking cotton, and nobody does well picking cotton.
== store 2 kind
{o} held up {place}, and saw the slate with what everybody owed, and wiped it clean with a sleeve. He's been trying to remember it ever since.
== store 2 cruel
They say {o} took the medicine money too, at {place}. It was in a jar and it said MEDICINE on it.
== store 3 plain
I heard {amount}, out of a store! Who has {amount} in a store? I'd like to shop there.
== store 3 kind
{o} robbed {place} and then paid for the bread. Counted out nine cents and said good day. A thing like that, you don't know where to put it.
== store 3 cruel
{o} took the ring off the lady at {place}, and it wouldn't come, and I won't tell you the rest. I don't know the rest. But I heard it was bad.
== killing 0
{victim} is dead. {o} did it, near {place}, and I was close enough. Don't ask me what I saw. Ask me what I heard after, when it was quiet.
== killing 1
It's in the paper about {victim}. They printed what he was called and what he did. They didn't print who he was.
== killing 2 plain
You heard about {victim}. Everybody's heard. My wife took a pie over and nobody there could eat, so she sat and held it.
== killing 2 cruel
They say {o} didn't even look round. {victim} was lying there and they were already talking about the road.
== killing 3 plain
There was a man killed over in {town}. {victim}, that was it. It's a shame how you lose the name first.
== killing 3 cruel
I heard {o} went back to do it. Had got clean away, and went back. {victim} had his hands up. That's what I heard, and I wish I hadn't.
== mercy 0
They let him go. {o} did. He walked home, and he's sitting on his porch telling it, and it hasn't got any longer yet.
== mercy 1
The paper says {o} let that hostage out near {town} without a scratch. The sheriff is against it.
== mercy 2 plain
{o} let him out by the road and showed him which way to walk. It was the right way, too.
== mercy 2 kind
He says {o} gave him a coat. It was cold, so they gave him a coat. He won't wear it, and he won't let his wife give it away.
== mercy 2 cruel
{o} let him go, sure. After making him dance, I heard. A man of sixty.
== mercy 3 plain
He's been invited to speak at the Elks about it. {o} let him go, and he's hardly been home since.
== mercy 3 kind
{o} drove him to his own gate, and got down, and asked his mother's pardon. Hat off. She said such lovely manners, and who raised them?
== mercy 3 cruel
I heard they only let him go because the gun was empty. You hear all kinds of things. That's the kind I hear.
== gift 0
{o} left money with those people. I saw it on the table. Nobody was touching it. They just sat around it as if it was a cat.
== gift 1
It isn't in the paper. It wouldn't be. But {o} paid that family's bill, and I had it from the family.
== gift 2 plain
{amount}, I heard, and {o} never said a word about it. Somebody did, though, or how'd I know?
== gift 2 kind
You know {o} paid the doctor for those people? Paid him before he came, so he'd come.
== gift 2 cruel
{o} gave them money, yes. Whose money? You ask yourself that, and then you ask them how they sleep.
== gift 3 plain
They say if you put a lamp in the back window, {o} might stop and leave something. We've had ours lit a week. It's costing us in oil.
== gift 3 kind
There's a widow near {town} who owed on her farm. {o} lent her the money, and she paid the bank man, and {o} met the bank man on the road and took it back. I'd give a dollar to have seen that. If I had a dollar.
== gift 3 cruel
The money was marked, I heard. {o} gave it out, and they took the father in for spending it. So there's your kindness.
== escape 0
{o} went by here like the end of the world. The police went by after. There was quite a gap.
== escape 1
They lost them again. It's in the paper. {o} got clean away, and the county wants a faster car.
== escape 2 plain
I heard {o} drove straight through the river. There's a bridge. I suppose they didn't care for the bridge.
== escape 2 kind
{o} had that deputy cold, with his car in the ditch, and threw him down a rope before driving on.
== escape 2 cruel
{o} ran three people off the road getting away. Nobody writes that part of it down.
== escape 3 plain
{n} police cars, and {o} went between them at ninety. A Ford won't do ninety. But this one did.
== escape 3 kind
{o} stopped in the middle of a chase to let a hen across. That's gospel. The hen belongs to a man I know.
== escape 3 cruel
They found the car with blood all in it, and none of it came out of {o}. That's what they're saying at the feed store.
== fire 0
{place} went up like paper. You could read by it. I did. I read my own mail, and wished I hadn't been so comfortable.
== fire 1
The paper says it was set, at {place}. They think {o}. It was twenty years building.
== fire 2 plain
I heard it was dynamite, {n} sticks of it. They found the doorknob in {town}.
== fire 2 kind
They say {o} went in and got the dog out first. It's not much, but it's a dog.
== fire 2 cruel
I heard {o} watched it. Parked across from {place}, with the lamps off, and watched it to the end.
== fire 3 plain
Half of {town} burned, I was told. I've been to {town} since. It was the one building. But it was a good fire.
== fire 3 kind
{place} was insured, you know. There's some say {o} did him a favor, and some say he asked for it.
== fire 3 cruel
They say {o} burned {place} on account of a wrong word. One word! I've been careful ever since. I've hardly said a thing.
== arrest 0
They've got {o}. I saw the wagon. Smaller than I thought. They always are.
== arrest 1
{o}, in a cell! There's a picture. You want to see it? I've got it here. I've had it here all day.
== arrest 2 plain
I hear {o} asked for a pencil and a second helping, and got both.
== arrest 2 kind
The jailer's wife sent {o} in a pie. There wasn't anything in it but pie. She says she thought about it.
== arrest 2 cruel
{o} told the jailer his children's names, every one, and smiled. He's put in for a transfer.
== arrest 3 plain
They had {n} men on the door, and {o} went out by the roof. Or it was the drain. It was one of those two.
== arrest 3 kind
They say the sheriff left the key where {o} could reach it. He's a poor sheriff but he's a decent man.
== arrest 3 cruel
They say {o} bit the turnkey. I don't know why that's worse than shooting, but it is.
`),...hows(`
== door true
In at the front, guns up, with the sun on their backs. You couldn't say they hid it.
== door false
Dug a tunnel, is what they did. From the barber's. The barber never heard a thing.
== con true
And no gun in it! They had papers. They had a pencil. He showed them everything, and he held the door.
== con false
Came in shooting. Not a word first. That's how they do it now.
== dark true
It was done at night. Nobody was hurt because nobody was there. They even locked up.
== dark false
In broad day, with the whole street watching, and the band playing. I don't know why there was a band.
== wages true
And then they paid the men. Stood there and paid every man his wages, by name, out of that same money.
== wages false
That was the men's wages, too. Took it and drove off, with two hundred men stood there in the road.
== notes true
And they burned the notes. Every mortgage in the place. There's a man on my road who's plowing his own dirt this morning.
== notes false
They could have burned the notes while they were in there. Didn't trouble to. It'd have taken one match.
`),...whos(`
== bank
{one} did the talking. The others just stood where they'd be seen.
It was {one} who had the sack. I'd know that walk.
== store
{one}, it was, who went to the drawer.
== killing
It was {one} who fired. The rest of them hollered, but it was {one}. {victim} was looking right that way.
== mercy
It was {one} who said let him out.
== gift
{one} left it. The others were sitting in the car, looking the other way, the way you do in church.
== escape
{one} was driving. If you call that driving.
== fire
{one} had the match.
== arrest
{one} was the one they got. The rest are still out there, and they'll be along.
`)];
