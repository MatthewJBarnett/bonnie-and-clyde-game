// People behind counters: grocers, tellers, waitresses, desk clerks, garage men, druggists. They fall back on civilian lines for everything else. Format: _kit.js.
import {barks} from './_kit.js';
export default barks(`
@clerk
> greet
Hello. What would you like?
Come in. Have a look around, and ask me if you need anything.
If you can't see what you want, I may have it in the back.
Hello. I'll be with you in a minute.
Hello. How can I help you today?
Come in. You're my first customer this hour.
Take your time. I'm not busy.
Is there anything special you're looking for?
Hello. Are you paying cash, or do you want credit?
Hello. Tell me if you can't reach something.
The prices are on the labels. Ask me if you can't read them.
Come in, please. It's nice to have a customer.
Come in.
Hello, folks.
What'll it be?
Be right there.
Anything else today?
> greet_night
Good evening. What can I get you?
Come in. I'm open a little longer tonight.
You may be my last customer today. What do you need?
Good evening. I'm nearly finished here, but come in.
Good evening. You're out late.
I didn't expect anybody else tonight. Come in.
> greet_warm
You can have it for half price today. Don't tell anybody.
I'm glad you've come in. Take whatever you need, and pay me later.
You're always welcome in here.
If the police come in, there's a door at the back.
> greet_cold
I'll sell you what you need, but then I want you to leave.
We've been robbed before, so I keep my hand next to the alarm bell.
Buy something or leave, please.
I don't want any trouble in here.
I'm watching you, so don't put anything in your pocket.
Keep your hands out of your coat, please.
> browse
That's the last one we have.
That used to cost a dollar. I'll sell it for less.
That's real silk. It's the best thing in the store.
> sale
Here you are, and here's your change.
Thank you. Would you like a bag for that?
Thank you very much.
Here's your change. Please count it.
Is there anything else you need?
That's a good choice. We sell a lot of those.
Take good care of it.
Thank you. I hope we'll see you again.
Be careful. It's heavier than it looks.
Here you go.
Thank you kindly.
Come back soon.
All set.
Much obliged.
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
> plead
Take the money, but please leave the account book! It shows who owes me!
I'm trying to open it! The drawer's stuck!
Please don't hurt me! It's in the drawer!
Take it all! I won't try to stop you!
I'm opening it! Please point that gun somewhere else!
I only work here! It isn't my money!
My hands are shaking! Give me a second!
There isn't any more! That's everything!
> robbed
They took everything in the till! Call the police!
Why did you have to rob us? We're poor too.
I'll have to pay for this out of my own wages.
We'll have to close the store if this happens again.
It's all gone.
Oh, Lord. The till's empty.
Somebody get the marshal.
> robbed_again
You again! I only just replaced the window you broke last time!
You've robbed this store before! I remember your face!
> alarm
I've rung the alarm! The police are on their way!
> mask
Please take that mask off. You're scaring the customers.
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
Do you have an account with us?
Do you want to put money in, or take some out?
Please wait your turn. There's a line.
Please fill out this form first.
You'll have to see the manager about a loan.
> plead place_type:bank
I can't open it! The vault has a time lock!
Please don't touch the bottom drawer! That sets off the alarm!
> greet place_type:store
We have fresh bread today, and canned beans for a nickel.
Flour's cheaper this week, if you buy a big sack.
The milk's fresh. It came in this morning.
> greet place_type:cafe
Sit anywhere you like. I'll bring you a menu.
Would you like some coffee? I've just made it.
We have apple pie today. The peach is all gone.
Sit down. The special today is meat loaf, for a quarter.
Hello. Is it only you, or are you waiting for somebody?
We've run out of ham, but I can make you eggs.
The coffee's a nickel, and I'll fill your cup again for free.
Do you want your pie warm?
> sale place_type:cafe
Thank you. Your food will be ready in a minute.
> greet place_type:barber
Every chair is taken until I close. I can't cut your hair today.
I'm sorry. I only have customers with an appointment today.
> greet place_type:office
We don't sell anything here. This is only the office.
I'm sorry, I can't help you today. We're only doing paperwork.
> greet place_type:hotel
Good evening. What name should I write down?
A room's a dollar fifty. With a bath, it's two dollars.
Would you both sign the book, please?
Hello. Do you want a room?
How many nights will you be staying?
The bathroom's at the end of the hall.
Breakfast's from seven to nine.
> greet place_type:motel
You can lock the garage from the inside, if you want to.
A cabin's a dollar a night.
There's hot water until ten.
The cabin at the end is the quietest.
> greet place_type:garage
What can I do for you? Is something wrong with your car?
Hello. Do you need gas?
I can check your tires and oil while you wait.
I'm working on another car, but I can look at yours after that.
> greet place_type:gunsmith
Are you hunting rabbits, or something bigger?
Hello. Please don't touch the guns until I've checked that they're empty.
Do you need a gun, or only shells?
I clean guns too, if you've brought one with you.
> greet place_type:doctor
Come in. What's the matter?
Sit down, please. Where does it hurt?
Go through the curtain and lie down. I'll be with you in a minute.
How long have you felt sick?
> greet place_type:clothing
Do you need a new outfit? I can make you look like a different person.
What size do you wear? I can alter anything by tomorrow.
Would you like to try something on? There's a mirror at the back.
We have good work shoes for two dollars.
> greet place_type:fence
Shut the door behind you. Now show me what you want to sell.
This watch has a name on the back, so I can't pay you full price.
I don't ask where things come from. What have you got?
I pay in cash, but I don't pay much.
> greet place_type:speakeasy
Come in, and close the door quickly. What are you drinking?
Hello. Who told you about this place?
If somebody asks, you were only drinking tea here.
There's music later tonight, if you want to stay.
> greet place_type:theatre
One ticket's a dime. The movie starts in five minutes.
Would you like to sit upstairs or downstairs?
The main movie hasn't started yet. The newsreel's on now.
Please take your hat off, so the people behind you can see.
> greet place_type:train_station
Where would you like to go? The next train leaves for Fort Worth.
Do you want a one-way ticket, or a round trip?
The next train's twenty minutes late.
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
I have to wipe the counter every ten minutes in this dust.
Shut the door, please! The dust's coming in!
> rain
You're soaking wet. I'll put your things in a dry sack.
Come in out of the rain. You can leave your umbrella by the door.
Hardly anybody comes in when it rains.
> heat
I have one cold Coca-Cola left. Would you like it?
I have the fan on, but it doesn't help much in this heat.
The butter's melting. I have to sell it today.
> cold
Come and stand by the stove. It's freezing outside.
Shut the door, please. I'm trying to keep the store warm.
We're selling a lot of blankets this week.
> gossip
The bank wants its loan back, but my customers can't pay me what they owe.
A man came in asking about a couple in a gray car. I think he was a policeman.
The rent's gone up, and I have fewer customers every month.
People used to buy a pound of coffee. Now they buy a quarter of a pound.
I had a boy working here, but I can't afford to pay him now.
A man tried to pay me with a fake dollar bill this morning.
Half the town owes me money, and I know they can't pay.
> bye
Thank you. Please come again.
Goodbye. Come back soon.
Goodbye, and thank you for coming in.
Is that everything? Goodbye, then.
> greet time:morning
Good morning. I've just opened.
Good morning. What can I get you?
> storm
Stay in here until the lightning stops.
If the lights go out, I have candles.
> fog
I haven't had many customers today, because of the fog.
`);
