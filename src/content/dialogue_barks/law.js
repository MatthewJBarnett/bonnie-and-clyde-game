// Policemen, deputies and hired guards. Not villains: tired, underpaid, scared, now and then crooked. Format: _kit.js.
import {barks} from './_kit.js';
export default barks(`
@police
> greet
Good morning. Is that your car?
Drive slowly through town, please. There's a school on this street.
Are you folks just passing through?
> challenge
Stop there. Take your hand out of your coat, slowly.
Turn your engine off, please, and stay in the car.
You look like a man we're searching for. Stand still while I check.
> spotted
That's the Ford we're looking for! It's them!
{o}! You're under arrest!
That's {o}! Call the station and get more men!
> lost
They were here a minute ago. Search the street!
Did anybody see which way they went?
We've lost them, Sergeant. Their car's faster than ours.
> search
You look in the loft. I'll hold the ladder.
This stove's still warm, so they haven't been gone long.
Try that door, but stand to one side of it. They have guns.
> reload
I'm loading! Cover me!
I'm out of bullets! Wait for me!
> flank
Go round the side and get behind them!
> cover
Get down! Get behind something!
Get behind that trough, Eddie!
> suppress
Keep shooting so they can't move!
> hurt
They shot me in the hand!
I'm hit! Somebody help me!
> mandown
{victim}'s been shot! Bring a car over here!
There's an officer down! Get a doctor!
> retreat
There are too many of them! Get back to the cars!
> surrender
Don't shoot! I'm putting my gun down.
> hostage
Stop shooting! They've got a hostage!
All right, we'll let you leave. Just let the hostage go.
> down
They're down. Don't go near them until I say so.
> kill
I've never shot anybody before.
> plead
Please don't shoot me. I've got a wife. You can have my gun.
> robbed
They took my pistol. The city will make me pay for it.
> gawk
Those shots came from the bank!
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
Frank Hamer came by the station. He asked me what size tyres the Barrow car has.
> rain
I have to stand in this rain for eight hours, and my coat leaks.
> dust
I can't see across the street in this dust. Stay near the car.
> cold
I'm freezing. Is there any coffee left?
> night
Who's there? Come out where I can see you.
Check that lock. Somebody left it open last night.
> fog
I can hear a motor, but I can't see a car in this fog.
> recognise
Don't look round. {o} is sitting at the counter.
@guard
> greet
Can I help you? The manager's at his desk.
Be careful on the floor. It's just been waxed.
> challenge
Stop there. Customers aren't allowed past that line.
Stand still and show me your hands.
> spotted
They've got a machine gun! Call the police!
> gawk
Who's down there? Is that you, Albert?
I heard something. I'm coming down to look!
> idle
This bank took my farm, and then I had to take a job guarding it.
They pay me eighteen dollars a week to guard ninety thousand.
I have six more hours to stand here. I wish they'd give me a chair.
> surrender
Don't shoot! It isn't my money. You can go in!
> plead
My gun isn't loaded! The bank never gave me any bullets!
> night
That noise is only the water pipes. They knock every night.
`);
