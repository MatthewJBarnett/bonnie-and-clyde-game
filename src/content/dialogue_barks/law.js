// Policemen, deputies and hired guards. Not villains: tired, underpaid, scared, now and then crooked. Format: _kit.js.
import {barks} from './_kit.js';
export default barks(`
@police
> greet
Good day. Are you folks just passing through?
Drive slowly through town, please. There's a school here.
Good day. Is everything all right?
Hello. If you see anything strange, tell me about it.
Don't leave your car unlocked. We've had three stolen this month.
Do you live here, or are you visiting?
Please keep moving. Don't block the sidewalk.
Hello. I'm on duty until ten tonight.
We've had some trouble with thieves, so watch your wallet.
You can't park in front of the bank any more. It's a new rule.
Can I help you with something?
Good day. Where are you staying?
> challenge
Stop there. Take your hand out of your coat, slowly.
Stop! I want to talk to you.
Stand still and show me your hands.
What are you doing here?
Stay where you are, please. What's your name?
You there! Come here a minute!
You aren't allowed in here. Turn around and leave.
Don't take another step!
I've got some questions for you. Stand still.
Stop! What have you got in that bag?
Keep your hands where I can see them.
I think I've seen your face before. Wait there.
> spotted
It's them! Call for help!
{o}! You're under arrest!
That's {o}! Call the station and get more men!
Police! Put your hands up!
Police! Drop your gun!
Stop right there, or I'll shoot!
There they are! Don't let them get away!
They have guns! Be careful!
This is the police! Give yourselves up!
You can't get away! Throw your guns down!
I can see them! They're over here!
Get down on the ground! Now!
> lost
They were here a minute ago. Search the street!
Did anybody see which way they went?
We've lost them, Sergeant.
I can't see them any more!
Where did they go?
They can't have gone far. Spread out!
Which way did they go? Did you see?
Stop shooting! They've gone!
Block the road, before they get out of town!
They must be hiding somewhere near here.
Has anybody still got them in sight?
I've lost them. Ask the people in the stores.
> search
Look behind that wall.
Try that door, but stand to one side of it. They have guns.
Look inside the cars too.
Come out with your hands up! We know you're here!
Look down that alley.
I'll take this side of the street. You take the other.
I heard something over there.
Stay close to me. They could be anywhere.
There's nobody here. Let's try the next one.
Go slowly. Don't walk into a trap.
Have you looked upstairs?
Ask that woman if she's seen anybody.
> reload
I'm loading! Cover me!
I'm out of bullets! Wait for me!
I have to reload!
Keep them busy while I load!
My gun's empty!
Give me a few seconds! I'm loading!
> flank
Go around the side and get behind them!
I'll go round to the left!
I'm going around the back!
You keep them here! I'll go behind them!
Two of you, go around the other side!
> cover
Get down! Get behind something!
Get behind the car!
Stay down! They can see us!
Don't stand in the open!
Get your head down!
I'm staying behind this wall!
> suppress
Keep shooting so they can't move!
Shoot at that corner! They're behind it!
Don't let them get up!
I'll keep them down! You move closer!
Keep firing!
> hurt
They shot me in the hand!
I'm hit! Somebody help me!
I've been shot!
My arm! I can't lift it!
I'm bleeding! I need help!
It's my leg! I can't walk on it!
> mandown
{victim}'s been shot! Bring a car over here!
There's an officer down! Get a doctor!
They've shot {victim}!
{victim}'s hurt! Somebody pull him back!
We've lost a man! Get more help!
> retreat
There are too many of them! Get back to the cars!
Get back! We need more men!
We can't stay here! Get back!
I'm not dying here! Fall back!
> surrender
Don't shoot! I'm putting my gun down.
I give up! Don't shoot!
All right! You win! Don't shoot me!
My gun's on the ground! Please don't shoot!
I have children! I'm putting it down!
> hostage
Stop shooting! They've got a hostage!
All right, we'll let you leave. Just let the hostage go.
Let that person go! We can talk about this!
Don't shoot! You'll hit the hostage!
Nobody has to get hurt! Let them go!
> down
They're down. Don't go near them until I say so.
Is that the last one? Take their guns.
Stay on the ground!
Keep your gun on them. I'll get the handcuffs.
> kill
I've never shot anybody before.
Is he dead? I think he's dead.
I had to shoot. You all saw it.
It's over. Call the undertaker.
> plead
Please don't shoot me. I've got a wife. You can have my gun.
I'm only doing my job! Please don't kill me!
Take my gun. Just let me live.
> robbed
They took my pistol. The city will make me pay for it.
You're robbing a policeman? You'll go to prison for that.
> gawk
Those shots came from over there!
Did you hear that? Come with me!
Was that a gun? I'm going to look.
Something's wrong over there.
Stay here, everybody. I'll go and see.
Those were shots! Call the station!
> bribe
How much are you offering? All right. Give it to me and drive on.
Leave the money on the seat, and don't let my sergeant see it.
> roadblock
Turn your lights off and get out of the car, please. We're checking everybody.
You can go through. If you see a tan Ford, call the sheriff.
> chase
Drive faster! They're getting away!
Our motor's overheating! We'll have to stop!
> state_line
They've crossed the state line. We're not allowed to follow them.
> escaped
They got away, but I'm sure I hit their car.
> idle
I've stood on this corner for eleven hours. The next man is late.
The city doesn't pay for our bullets, so I have to buy my own.
> idle town:dallas
The captain bought new boots that cost a month of my pay. Where did he get the money?
> idle town:joplin
Robbers like Joplin because they can be in Kansas or Oklahoma in ten minutes.
> idle town:gibsland
The sheriff told me to watch this road, but he won't tell me why.
> idle town:boise_city
I had to tell the Harkers today that they're losing their farm.
> idle town:west_dallas
Whenever I ask a question in West Dallas, people go indoors.
> idle from:1933-05
They have two V-8s and a machine gun. I came to work on a bicycle.
My little girl wanted to play Bonnie and Clyde in the yard. I told her no.
> idle from:1934-02
Frank Hamer came by the station. He asked me what size tires the Barrow car has.
> rain
I have to stand in this rain for eight hours, and my coat leaks.
Drive slowly in this rain. The brakes don't work well when they're wet.
We've had two car accidents today because of the rain.
Go inside. There's no need for both of us to get wet.
> dust
I can't see across the street in this dust. Stay near the car.
Get indoors, please! It isn't safe out here in this dust!
Don't drive in this. You won't see the road.
> cold
I'm freezing. Is there any coffee left?
Be careful how you drive. There's ice on the road.
I have to stand out here all day in this cold.
> night
Who's there? Come out where I can see you.
Check that lock. Somebody left it open last night.
> fog
I can hear a motor, but I can't see a car in this fog.
Turn your headlights on, please. Nobody can see you in this fog.
> recognise
Don't look around. {o} is sitting at the counter.
> greet time:morning
Good morning. Is everything all right here?
Good morning. I've just come on duty.
> greet_night
Good evening. What are you doing out so late?
Go home, please. It's late.
Good evening. I'm checking that all the doors are locked.
Good evening. Are you on your way home?
Everything's closed now. You should go home.
Good evening. Have you seen anybody near those stores?
> heat
This uniform's made of wool. It's terrible in this heat.
Drink some water, and stay out of the sun.
> storm
Get indoors, please. There's lightning.
There's a tree down on the road out of town. Go the other way.
@guard
> greet
Good day. Can I help you?
Good day. Please don't stand in front of the door.
The manager's at his desk, if you want to see him.
Good day. The line starts over there.
Please put your cigarette out before you go in.
Are you here on business?
Hello. I have to ask everybody what they're here for.
If you're carrying a gun, leave it with me, please.
> challenge
Stop there. Customers aren't allowed past here.
This is private property. You have to leave.
Nobody's allowed in here without permission.
You can't go in there. It's only for people who work here.
What are you looking for? Tell me, or leave.
Stop! I'll call the police!
> spotted
They've got guns! Call the police!
Robbers! Ring the alarm!
Stop! Don't move, or I'll shoot!
Everybody get down! I'm going to shoot!
Drop it! I'm armed too!
> gawk
Who's there? Is that you, Albert?
I heard something. I'm coming to look!
Is somebody there? Answer me!
What was that noise?
> idle
This bank took my farm, and then I had to take a job guarding it.
They pay me eighteen dollars a week to guard ninety thousand.
I have six more hours to stand here. I wish they'd give me a chair.
> surrender
Don't shoot! It isn't my money!
I'm not dying for eighteen dollars a week! Take it!
All right! I've dropped my gun!
> plead
Please don't kill me! They only pay me to stand here!
My gun's on the floor! Please let me go!
> night
That noise is only the water pipes. They knock every night.
`);
