// People behind counters: grocers, tellers, waitresses, desk clerks, garage men, druggists. They fall back on civilian lines for everything else. Format: _kit.js.
import {barks} from './_kit.js';
export default barks(`
@clerk
> greet
What'll it be? And is it cash?
Come in, come in. Shut the door, you're letting the dirt out.
You can look for nothing. Touching's extra. I'm joking. Don't touch that, though.
Good day. If it's not on the shelf, then we haven't got it, and if it's on the shelf, you'd better ask.
> greet_night
We're shut. ...Oh, go on, then. What is it?
I was only counting up. There's not much to count, so you haven't kept me.
> greet_warm
Put that away. Your money's no good. It might be somebody else's, too, but that's not what I meant.
I've put something by for you. It's under the flour. You never bought it here.
> greet_cold
I'll serve you, because I serve everybody. Then you'll go.
We've been held up before. I've got nothing left but the bell, and I'm standing next to the bell.
> browse
That's the last one, and it's been the last one for two years.
It was a dollar. It's been marked down so many times there's more pencil than ticket.
That's real silk. I just like to have it here.
> sale
There you are, and mind the string. We want the string back.
Eleven, twelve, and three makes fifteen. Would you look at that? That's a bill with all its corners.
I've put in an egg. Don't say anything. I'd have to do it for everybody.
> no_money
I'll put it in the book. The book's getting to be a novel.
You're short a dime. Everybody's short a dime. Go on, before I see you.
> haggle
I could go to nine. I'd have to go and lie down afterward.
My wife'd kill me. You can have it if you'll come round and tell her yourself.
> closing
I'm turning the sign. I'm turning it slowly, if there's something you were going to say.
> rob_start
Oh. It's one of those. Let me put the cat out.
There's a customer in the back who's deaf. Please don't shout at him.
> plead
Not the book! Take the till, leave the book, it's all the credit in the county!
It's eleven dollars. You're welcome to count it. It takes no time at all.
I'm doing it! It sticks! You've got to hit it! Can I hit it?
> robbed
Would you sign for it? ...No. No, I don't suppose so.
That's the third time since spring. I'm going to put in a turnstile.
> robbed_again
You! I'd only just got the glass back in!
There's a list of who's robbed us, by the door. You're on it twice.
> alarm
I've done it! I've rung it! You'd better run, I've rung it!
> mask
We ask gentlemen to take off their hats, and I'd say that goes for the pillowcase.
> release
You can get up, everybody. Mind the pickles.
> hire_guard
That's Mr. Hobbs. He sits there now. He doesn't buy anything, either.
> stolen_goods
I won't ask. I'll say eight dollars, and I won't ask.
> greet place_type:bank
Good morning. Deposit? ...Really? A deposit?
The manager will be with you in a moment. He's looking at you through the plant.
Next window, please. That one's for people with money.
> plead place_type:bank
It's a time lock! It's really a time lock! I didn't believe it, either!
Please, not the bottom drawer, that's the alarm. Oh. I shouldn't have said that.
> greet place_type:store
Beans are fresh. I mean the tins are.
There's news of you on the counter there, under the cheese.
> greet place_type:cafe
Sit anywhere. Not there. He's coming back. He's said so since 1929.
Coffee? It's hot and it's brown, and I'll not hear a word past that.
Pie's apple. It says peach on the board. It was a hopeful sort of morning.
> sale place_type:cafe
You've left a dollar, hon. It was forty cents. You've left it? Oh. Oh, well, then.
> greet place_type:hotel
Name? ...Take your time. Most people are Smith.
Two dollars with a bath, one-fifty with a view of the bath.
Will the lady be signing as well? No? Very wise.
> greet place_type:motel
Garage locks from the inside. I only mention it. Some folks like to know that.
You're paying in dimes again. I don't mind. I just notice it's dimes.
> greet place_type:garage
What've you been doing to her? No, don't tell me. I can see where the hedge was.
I'll fix the glass and the fender. And I'll not count the holes. Is it woodpeckers?
> greet place_type:gunsmith
What's it for? Rabbits? That's a great deal of gun for a rabbit. He must've said something.
> greet place_type:doctor
You fell on a nail. I see. You fell on it twice.
Through the curtain. If you faint, faint left, the right's all bottles.
> greet place_type:clothing
We can let it out, take it in, or make it so nobody'd know it was you.
Is there a reason the gentleman wants such deep pockets?
> greet place_type:fence
Shut the door. Now show me. Now shut the door again.
It's a lovely watch. "To Albert, from his Rose." You're not an Albert.
> greet place_type:speakeasy
Tea? We've two sorts of tea. One of them'll take the varnish off.
> greet place_type:theatre
One? It's a sad one. You get more for your dime.
There's a bit in the newsreel you might want to go and buy popcorn during.
> greet place_type:train_station
Ticket to where? "Away" isn't on my list, but I sell a lot of it.
> sale place_type:clothing
Hold still. You've something heavy on that side. I'll cut it so it hangs right. I don't need to know.
> greet town:boise_city
Come in before you fill up. Here's a brush, do your shoulders.
> greet town:gibsland
Now, you're not kin to anybody. I'd know. Sit down and tell me who you're not kin to.
> greet town:joplin
Company scrip or money? Money? Let me wash my hands.
> dust
Lids on! Lids on everything! Get that side of bacon in the drawer!
Buy anything you like, but don't open the door to go home with it.
> rain
You've brought it in with you. Stand there and drip, I'll fetch a sack.
> heat
There's one Coca-Cola left in the ice, and I've been looking at it since noon.
> cold
Stand by the stove. Everybody else is. I'm thinking of charging the stove rent.
> gossip
Paper says you were in Kansas. I said, they don't look like Kansas people.
The bank's called in my note, so I'm calling in everybody's, and nobody's in.
Fellow asked after a couple with a grey car. He bought gum. He didn't chew it.
> bye
Come back. I say it to everybody, but I'd like it if somebody did.
`);
