// People in the street, by event, town, weather, hour, season and year. Format: _kit.js.
import {barks} from './_kit.js';
export default barks(`
@civilian
> greet
Good morning. Are you looking for somebody?
Good morning. If you're selling something, I don't need it.
Hello. I haven't seen you in town before.
Watch out for that step. It's broken.
Hello there. Are you staying in town or passing through?
> greet_night
Good evening. Did you know that one of your headlamps is out?
I couldn't sleep, so I came out for a walk.
If you want a train, the station's closed until morning.
> greet_warm
If you're ever hungry, I leave a plate of food on my back step at night.
My husband doesn't approve of you, but I do.
I know it was you who paid that lady's rent. That was kind.
> greet_warm from:1933-05
I cut your picture out of the newspaper and kept it.
> greet_cold
I knew one of the officers you shot. He was a good man.
I know who you are. You should be ashamed to walk down this street.
Please go away. I don't have anything for you to steal.
I don't want to talk to people like you.
> gossip
My brother's been riding freight trains since June, looking for work.
They closed the school at Easter, because the county can't pay the teacher.
People here pay the doctor with chickens, because they have no money.
She says her husband's away working, but I think he's left her.
My son wrote from California. He's found work picking oranges.
They told us last year that there'd be more jobs by now. There aren't.
My wife cut up her good coat to make one for our daughter.
A salesman came to my door with lightning rods. I can't even afford bread.
> gossip from:1933-04
You can buy beer in Missouri again. My cousin drives there every Saturday.
When they closed all the banks, I couldn't get my money out for a week.
> gossip from:1933-06
My oldest boy's planting trees for the C.C.C. He sends us twenty-five dollars a month.
> gossip before:1933-03
President Hoover says that times will get better soon. I don't believe him.
> gossip from:1934-02
They've hired Frank Hamer to catch Bonnie and Clyde. He used to be a Texas Ranger.
> gossip from:1934-04
I used to like Bonnie and Clyde. Then those two policemen were killed at Easter.
> gossip town:dallas
One of the waiters at the Annex used to be vice president of a bank.
I saw nine people looking for food in one garbage bin on Swiss Avenue.
I walk across the viaduct to save a nickel on the streetcar.
I can hear the music in Deep Ellum from my bedroom.
> gossip town:west_dallas
The city won't give us running water, because we live outside the city limits.
The dust from the cement plant gets all over my washing.
When the river floods, everybody here helps to carry the furniture out.
> gossip town:west_dallas from:1932-09
There are two policemen in that bakery truck. They're watching the Barrows' house.
> gossip town:joplin
The hills here are so steep that my legs ache every night.
My father and my brother both died in the mine, so I sell hats instead.
The police chief lost his keys again and couldn't get into his own jail.
When the mine whistle doesn't blow, it means that something's gone wrong.
> gossip town:gibsland
Everybody knows everybody in this town, so people will notice you.
Mrs. Broussard already knows how you like your coffee. She hears everything.
Henry Methvin's in some kind of trouble. His father won't talk about it.
The church is having a cake sale on Sunday. You should come.
> gossip town:boise_city
I shoveled so much sand out of my bedroom that I found a fence under it.
We put the plates on the table upside down, so that no dust gets on them.
I found a bird's nest made out of barbed wire. There aren't any twigs left.
Half of our neighbors have already left for California.
> gossip place_type:oilfield
They pay three dollars a day here, but I have to share a bed with the night shift.
The gas flares burn all night here, so it never gets dark.
> gossip place_type:camp
We lost our house in the spring, so we're living in this tent.
Tie your spoon round your neck here, or somebody will take it.
A lady came to photograph the camp. She was the first person to ask my name.
> gossip place_type:church
Come in and sit anywhere. The service takes about an hour.
I don't listen to the sermon much, but I love the singing.
> gossip place_type:train_station
I meet the 5:40 train every day. My husband said he'd come back on it.
Somebody left a trombone on the train last week. Nobody's asked for it.
> gossip place_type:dancehall
My feet hurt, but I'm going to dance until the band goes home.
That man's a terrible dancer, but he was the only one who asked me.
> gossip place_type:bank
I have nineteen dollars in this bank. I come in every week to make sure of it.
They've put new bars on the windows since the last robbery.
> gossip season:summer
It's too hot to work. Even the dogs won't get up.
We sleep out on the porch in this heat.
> gossip season:winter
We had no money for coal, so we burned the kitchen chairs.
I'm wearing all the clothes I own, and I'm still cold.
> tip_law
There are {n} policemen {dir} of here. Be careful.
Don't go {dir}. I saw {n} policemen there.
If you're trying to avoid the police, stay away from the {dir} side of town.
> tip_clear
I haven't seen any police today.
The police all left an hour ago. They were chasing a blue Ford.
> tip_place
{place}? It's {dir} of here.
You're looking for {place}? Go {dir}, and you'll see it.
> recognise
I know who you are. I heard about you on the radio.
The police were here and asked about a car like yours.
Go into the house, Edith. I think those are the robbers.
> recognise from:1933-05
I've seen your face before. Were you in the newsreel?
You look just like that couple in the newspaper.
Go into the house, Edith. Those are the people from the newspaper.
> cheer
You burned the bank's mortgage on my farm! God bless you!
Run! The police are right behind you!
Look, it's Bonnie and Clyde! Hello!
> warn
Be careful! There are two policemen in the alley and one behind the hay!
The police were asking about you at the store. They'll be back soon.
Don't take the bridge. The police are waiting for you there.
> hide_offer
Quick, come and hide in my cellar!
Put on this apron and take a broom. They'll think you work here.
> hidden
The police searched the house, but they didn't find you.
They've gone now. You can come out.
> scared_gun
Please, mister, don't point that gun at me!
All right! I'm not moving! Please don't shoot!
Put the gun down, son. Nobody here wants to hurt you.
> flee
They've got guns! Run!
Get behind the church!
Leave the shopping, and run!
> cower
I haven't seen your face! I won't tell anybody!
Please don't hurt me. I have children.
Are they gone? Is it safe to get up?
> gawk
That wasn't thunder. Those were gunshots.
Somebody should call the police.
What's happening over there? Is somebody hurt?
> phone
Operator, get me the police! It's an emergency!
Has anybody got a nickel? I need to call the police!
> phone_talk
Yes, they have guns! Please send somebody quickly!
It's Bonnie and Clyde! I'm sure it's them! I can see her hat!
> phone_dead
The telephone isn't working. Somebody's cut the line.
> fight
You give that lady her bag back, or I'll hit you!
The bank took my house, and you won't get my wallet too!
> plead
That's the money for my wife's medicine. Please don't take it.
You can have my watch, but it doesn't work.
I only have a dime. Take it, and please let me go.
> robbed
That was all the money I had for this month's rent.
You didn't have to use a gun. I would have given you something.
I've been robbed! Somebody stop them!
> hostage
Please let me go! My children are waiting for me!
You're hurting my arm! I'll do whatever you say!
I'm only a salesman! The police won't stop shooting because of me!
> released
You're letting me go? Which way is it to town?
Thank you. I thought you were going to kill me.
> horn
I'm walking as fast as I can!
Stop blowing that horn at me!
> nearmiss
You nearly ran me over!
Watch where you're driving!
> bump
Please be careful! I'm carrying eggs!
I'm sorry. I wasn't looking where I was going.
> body
I know that man. He bought his boots at my store.
Somebody bring a blanket and cover him.
Has anybody told his wife yet?
> mask
Why's that man wearing a mask? I think he's going to rob somebody.
Hey, that's Walter's scarf! Where did you get it?
> rain
At last! It hasn't rained here in months.
The roof's leaking! Bring all the buckets!
My daughter's two years old, and she's never seen rain before.
> rain town:west_dallas
The river's rising again. Put the bed up on bricks.
> rain town:gibsland
If this rain doesn't stop, the bayou will flood the road.
> dust
There's a dust storm coming! Get indoors!
Hold hands, everybody, so that nobody gets lost!
Hang a lamp outside, so people on the road can find the house!
> dust town:boise_city
That dust's black, so it's come all the way from Kansas.
My whole garden's blown away. There's only hard ground left.
> heat
It's hot enough today to fry an egg on that car.
The ice man's sold everything. There won't be any more until tomorrow.
> cold
The water pump's frozen. We'll have to melt some snow.
There's a fire burning in a barrel by the station. You can warm your hands there.
> cold town:joplin
Be careful on the hill. It's covered with ice, and two people fell this morning.
> fog
Who's there? I can't see you in this fog.
I'm sorry. I thought you were my husband. I can't see a thing.
> fog town:gibsland
The fog comes up from the bayou every evening. Drive slowly.
> storm
That lightning's close. Come in from the field!
The lightning hit our oak tree!
> beg
Can you spare a dime? I'll sharpen your knives for it.
Excuse me, do you have any food you don't need?
I used to have my own business. Now I'm asking strangers for money.
> beg town:dallas
I helped to build that bank, mister. Now I can't find any work. Can you spare a dime?
> thanks
Thank you. Most people won't even look at me.
Thank you! I'll pay you back when I find work.
That's enough to buy my boy a pair of shoes. Thank you.
> vendor
Newspaper! Two cents! Get your newspaper here!
Read all the news for two cents!
Another robbery by the Barrow gang! Read about it here!
Extra! Extra! Police search three counties for bank robbers!
> vendor time:morning
Morning paper! Just printed! Two cents!
> preach
God sees what you do, even when the police don't! Repent!
The bank may take your farm, but it can't take your soul! Trust in the Lord!
Come in and pray with us, sinner! Everybody's welcome!
> drunk
I'm not drunk! I only had four. Or five.
Have you seen my mule? She was here this morning.
Which way's my house? It used to be on this street.
> calm
Is everybody all right? Is anybody hurt?
It's over now. My hands are still shaking.
I'll sweep up this broken glass. Will somebody help me?
> bye
I have to go home and cook supper.
Be careful out there. There's been a lot of shooting lately.
I'll let you go. You look like you're in a hurry.
> morning
You're up early. The stores don't open until eight.
There's hot coffee at the back, if you'd like some.
> night
It's late. You should go home.
That's the night train to Fort Worth. I wish I were on it.
> shut_shop
This store was open on Tuesday. Now it's closed for good.
They've closed the dress shop. My mother always went there.
> funeral
Please take your hat off. There's a funeral going past.
> burnt_place
That building burned down. You can still smell the smoke when it rains.
> newsreel from:1933-05
That woman in the newsreel isn't Bonnie Parker. It's an actress.
Half the people in the movie house clapped for Bonnie and Clyde.
`);
