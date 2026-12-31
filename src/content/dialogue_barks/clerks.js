// People behind counters: grocers, tellers, waitresses, desk clerks, garage men, druggists. They fall back on civilian lines for everything else. Format: _kit.js.
import {barks} from './_kit.js';
export default barks(`
@clerk
> greet
Good morning. What would you like?
Come in, and please shut the door. The dust gets in.
Have a look around. Ask me if you need anything.
Good day. If you can't see what you want, I may have it in the back.
> greet_night
We're closed. Well, all right, come in. What do you need?
You're my last customer tonight. What can I get you?
> greet_warm
You can have it for free. You've been good to people here.
I put something aside for you. Don't tell anybody that you got it here.
> greet_cold
I'll sell you what you need, but then I want you to leave.
We've been robbed before, so I keep my hand next to the alarm bell.
> browse
That's the last one we have.
That used to cost a dollar. I'll sell it for less.
That's real silk. It's the best thing in the store.
> sale
Here you are, and here's your change.
Eleven, twelve, and three makes fifteen. Thank you.
I put in an extra egg for you. Please don't tell the other customers.
> no_money
You don't have enough money. I'll write it down, and you can pay me later.
You're a dime short, but take it anyway.
> haggle
I can let you have it for nine dollars, but no less.
I can't sell it for that. I'd lose money.
> closing
We're closing now. Do you want anything before I lock the door?
> rob_start
Please don't shoot! I'll give you what's in the till!
Don't shout at the man in the back, please. He's deaf, so he can't hear you.
> plead
Take the money, but please leave the account book! It shows who owes me!
There's only eleven dollars in the till. That's all we've made today.
I'm trying to open it! The drawer's stuck!
> robbed
They took everything in the till! Call the police!
That's the third time we've been robbed since spring.
> robbed_again
You again! I only just replaced the window you broke last time!
You've robbed this store before! I remember your face!
> alarm
I've rung the alarm! The police are on their way!
> mask
Please take that mask off, sir. You're scaring the customers.
> release
They've gone, everybody. You can get up now.
> hire_guard
That's Mr. Hobbs, our new guard. I hired him because of the robberies.
> stolen_goods
I think this is stolen, but I'll give you eight dollars for it.
> greet place_type:bank
Good morning. Are you here to make a deposit?
The manager will be with you in a moment. Please take a seat.
This window's closed. Please go to the next one.
> plead place_type:bank
I can't open it! The vault has a time lock!
Please don't touch the bottom drawer! That sets off the alarm!
> greet place_type:store
We have fresh bread today, and canned beans for a nickel.
There's a story about you in today's newspaper. It's there on the counter.
> greet place_type:cafe
Sit anywhere you like. I'll bring you a menu.
Would you like some coffee? I've just made it.
We have apple pie today. The peach is all gone.
> sale place_type:cafe
You gave me a dollar, and it was only forty cents. Is the rest for me? Thank you!
> greet place_type:hotel
Good evening. What name should I write down?
A room's a dollar fifty. With a bath, it's two dollars.
Would you both sign the book, please?
> greet place_type:motel
You can lock the garage from the inside, if you don't want people to see your car.
You always pay me in small coins. Where do you get them all?
> greet place_type:garage
What happened to your car? It looks like you drove through a hedge.
I can fix the glass and the fender. Those look like bullet holes.
> greet place_type:gunsmith
What do you need the gun for? Are you hunting rabbits, or something bigger?
> greet place_type:doctor
You say you fell on a nail, but this looks like a bullet wound.
Go through the curtain and lie down. I'll be with you in a minute.
> greet place_type:clothing
Do you need a new outfit? I can make you look like a different person.
What size do you wear? I can alter anything by tomorrow.
> greet place_type:fence
Shut the door behind you. Now show me what you want to sell.
This watch has a name on the back, so I can't pay you full price.
> greet place_type:speakeasy
Would you like tea, or the other kind of tea? The other kind's whiskey.
> greet place_type:theatre
One ticket's a dime. The movie starts in five minutes.
There's a story about you in the newsreel. You might want to come in late.
> greet place_type:train_station
Where would you like to go? The next train leaves for Fort Worth.
> sale place_type:clothing
Hold still, please. I'll cut the jacket wider on that side, so your gun doesn't show.
> greet town:boise_city
Come in out of the dust. There's a brush by the door for your clothes.
> greet town:gibsland
You're not from Gibsland, are you? Sit down and tell me who you're visiting.
> greet town:joplin
Are you paying with money? Most miners only have company scrip.
> dust
Cover the food, quickly! The dust's coming in!
You should wait in here until the storm's over.
> rain
You're soaking wet. I'll put your shopping in a dry sack.
> heat
I have one cold Coca-Cola left. Would you like it?
> cold
Come and stand by the stove. It's freezing outside.
> gossip
The newspaper says that you were seen in Kansas.
The bank wants its loan back, but my customers can't pay me what they owe.
A man came in asking about a couple in a grey car. I think he was a policeman.
> bye
Thank you. Please come again.
`);
