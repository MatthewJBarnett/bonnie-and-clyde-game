// People in the street, by event, town, weather, hour, season and year. Format: _kit.js.
import {barks} from './_kit.js';
export default barks(`
@civilian
> greet
Hello. I haven't seen you in town before.
Hello there. Are you staying in town or passing through?
Hello. Are you looking for somebody?
Excuse me, do you know what time it is?
Hello. Nice to see a new face here.
Do you need directions? I've lived here all my life.
Hello. The cafe has good pie, if you're hungry.
Hello. How are you today?
If you're looking for work, there isn't any here. I've asked everywhere.
Hello. You can sit down here, if you like. I don't mind company.
I'm sorry, I thought you were somebody I know.
Have you come far?
Hello. Can I help you?
Hello there.
Good day.
Hello, stranger.
Hello, neighbor.
How do you do?
Nice day today.
Pardon me, please.
Good to see you.
Hello. Going far?
You're new here.
Busy day today.
> greet_night
Good evening.
Good evening. It's late to be out walking.
I always take a walk after supper.
If you want a train, the station's closed until morning.
Good evening. I'm just locking up.
Oh! You frightened me. I didn't see you there.
Good evening. Do you know if the cafe's still open?
I'm on my way home from work. I work late on weekdays.
Good evening. Do you live near here?
I'm looking for my cat. She's black, so it isn't easy.
Good night. I'm going home to bed.
Listen. You can hear the train from here at night.
Good evening. Can you smell bread? The baker starts work at night.
I only came out to mail a letter.
Good evening. Did you enjoy your day?
I'm waiting for the last bus.
Good evening. Can I walk with you? I don't like going alone.
My brother works at night. I just took him his supper.
It's so quiet at this hour.
Good evening. Be careful. There aren't many lamps on this street.
I had supper with my sister, and we talked too long.
Good evening. I hope you have somewhere to sleep.
I can't stay out. I have to get up at five.
Good evening. Is there still music at the dance hall?
Evening.
Nice evening.
Good night, now.
Get home safe.
It's late.
Still up?
> greet_warm
If you're ever hungry, I leave a plate of food on my back step at night.
I know who you are, and I won't tell anybody.
I'm glad to see that you're all right.
Do you need anything? A blanket, or something to eat?
I've read about you. You look younger than I thought.
If anybody asks me, I haven't seen you.
You can sleep in our barn tonight, if you need to.
My brother thinks you should be in jail. I don't.
Be careful with yourself. People here worry about you.
I hope you'll stop doing this before somebody kills you.
Your mother must be so worried about you.
> greet_warm from:1933-05
I cut your picture out of the newspaper and kept it.
> greet_cold
Please go away. I don't have anything for you to steal.
I don't want to talk to people like you.
I have nothing to say to you.
Please leave me alone.
I'd like you to go. You're frightening my children.
You're not welcome here.
Don't come any closer, or I'll shout for the police.
I don't trust you, and I don't want you near my house.
I've heard bad things about you.
My cousin's a deputy, and he's just across the street.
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
Tie your spoon around your neck here, or somebody will take it.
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
I just saw {n} policemen {dir} of here.
There are police {dir} of here. They're stopping cars.
I saw {n} officers go {dir} a few minutes ago. They were in a hurry.
> tip_clear
I haven't seen any police today.
There aren't any police here now, but they do come by.
It's quiet. I haven't seen a police car for hours.
I don't think there are any police near here.
No, there's nobody from the police here.
There was a deputy here earlier, but he's gone.
I saw a policeman yesterday, but not today.
> tip_place
{place}? It's {dir} of here.
You're looking for {place}? Go {dir}, and you'll see it.
> recognise
I think I know that face, but I can't say where from.
Don't look now, but I think that's {o}.
Isn't that {o}? Over there, look!
Go into the house, Edith. Quickly, please.
Come away from here. I don't want to be near those people.
That's {o}! I'm sure of it!
Lock the car doors, dear.
Oh, my goodness. I think I know who that is.
Don't stare at them. They might be armed.
We should tell somebody about this.
> recognise from:1933-05
I've seen your face before. Were you in the newsreel?
You look just like that couple in the newspaper.
Go into the house, Edith. Those are the people from the newspaper.
> cheer
Good luck to you, {o}!
I won't tell anybody that I saw you!
Look! It's {o}! Hello!
The bank took my house. I hope you rob every one of them!
God keep you safe!
Is it really you? Nobody at home will believe me!
Can I shake your hand?
Keep going! We're all on your side here!
Be careful out there! Don't let them catch you!
> warn
There are {n} policemen {dir} of here! Please hurry!
The police are {dir} of here. Go the other way!
Stop! Don't go {dir}! The police are there!
You have to leave! I can see police {dir} of here!
Be careful! I saw {n} policemen {dir} of here!
Turn around! There's a police car {dir} of here!
> hide_offer
Quick, come and hide in my cellar!
Put on this apron and take a broom. They'll think you work here.
> hidden
The police searched the house, but they didn't find you.
They've gone now. You can come out.
> scared_gun
Please don't point that gun at me!
All right! I'm not moving! Please don't shoot!
Put the gun down. Nobody here wants to hurt you.
Look out! That person has a gun!
Please put that away. There are children here.
I don't have any money! Please don't shoot!
What do you want? I'll do what you say!
Oh, Lord! Is that thing loaded?
Don't shoot! I'll keep my hands where you can see them!
Please, I haven't done anything to you!
Be careful with that! Somebody could get killed!
Is this a robbery? Take what you want!
> flee
They've got guns! Run!
Leave the groceries, and run!
Run! Get inside!
Somebody's shooting! Get away from here!
Where are the children? Get the children inside!
Don't stop! Keep running!
Get away from the windows!
Come with me! In here, quickly!
Help! They're shooting at people!
Get behind that wall! Stay down!
I'm getting out of here!
Everybody off the street! They're shooting!
Mother! Where are you? Mother!
Call the police, somebody!
Run!
Get inside! Now!
They're shooting!
This way! Hurry!
> cower
I haven't seen your face! I won't tell anybody!
Please don't hurt me. I have children.
Are they gone? Is it safe to get up?
Please, God, let me get home tonight.
I don't want to die here!
Please stop shooting! Please stop!
I'm lying down! I'm not looking at you!
Somebody help us! Please!
Stay down! Don't lift your head!
Hold my hand, and keep your eyes shut.
I can't move! I'm too scared!
When will the police get here?
> gawk
That wasn't thunder. Those were gunshots.
Somebody should call the police.
What's happening over there? Is somebody hurt?
Did you hear that? It came from over there.
Everybody's running. What's going on?
Is that a fire, or an accident?
Come back here! It could be dangerous!
Can you see anything from there?
I thought it was a car backfiring.
Look at all those people! Something's happened.
Did somebody get shot?
Stay with me. Don't go near it.
> phone
Operator, get me the police! It's an emergency!
Has anybody got a nickel? I need to call the police!
Where's the nearest telephone? Quickly!
I'm going to call the police!
Stay here! I'll find a telephone!
Can I use your telephone? There's been a shooting!
Somebody get the police! I'll try the telephone in the drugstore!
I need a telephone! People are getting hurt!
> phone_talk
Yes, they have guns! Please send somebody quickly!
Is that the police? They're still here! Hurry!
I don't know who they are! They have guns, and they're in the street!
There's been shooting on our street! Send a doctor too!
Please hurry! I can still see them from the window!
No, I can't wait! People are being hurt!
Police? I'm calling from the main street. There are people with guns here!
How long will it take you? We need help now!
> phone_dead
The telephone isn't working. Somebody's cut the line.
Hello? Operator? There's no answer!
I can't get through! We have to send somebody on foot!
The line's dead. We can't call for help!
> fight
Leave them alone, or I'll hit you!
You won't get my wallet!
Get out of my town!
I was a soldier! I'm not afraid of you!
Drop that gun!
Somebody has to stop you!
> plead
That's the money for my wife's medicine. Please don't take it.
You can have my watch, but it doesn't work.
I only have a dime. Take it, and please let me go.
Here, take my money! Just don't hurt me!
Please, I have to buy food with that.
My hands are up! What do you want me to do?
I'll give you everything I have!
Please don't take my ring. It was my mother's.
That's all I have. You can look in my pockets.
I've only just been paid. Please leave me half of it.
Let me go home. Please.
Don't shoot! I'm getting my wallet out!
> robbed
That was all the money I had for this month's rent.
I've been robbed! Somebody stop them!
I worked all week for that money.
How am I going to pay for our food now?
You've taken everything I had.
That money was for my children's shoes.
Please, at least leave me the photograph in my wallet.
I'm going straight to the police!
I needed that more than you do.
> hostage
Please let me go! My children are waiting for me!
You're hurting my arm! I'll do whatever you say!
Don't shoot! They're holding me!
Please, I can't breathe!
Officer, please don't shoot! You'll hit me!
Why me? I haven't done anything!
I'll walk! You don't have to push me!
Please don't kill me!
> released
You're letting me go? Thank you!
Thank you. I thought you were going to kill me.
I can go? You won't shoot me?
I want to go home. I just want to go home.
> horn
I'm walking as fast as I can!
Stop blowing that horn at me!
All right! I'm moving!
Drive around me!
You frightened me! Don't do that!
I heard you the first time!
There's no need to make so much noise!
Can't you wait for one minute?
I'm getting out of your way!
What do you want? There's room to go past!
My baby was asleep! Now she's crying!
> nearmiss
You nearly ran me over!
Watch where you're driving!
Look out!
Slow down! There are people walking here!
You could have killed me!
Are you trying to hit me?
Get off the sidewalk!
Look at the road when you drive!
Stop! There's a child here!
You nearly broke my leg!
Who taught you to drive?
Use your brakes!
Hey! Slow down!
Are you crazy?
Look out, there!
Stop! Stop!
> bump
I'm sorry. I wasn't looking where I was going.
Excuse me.
Please don't push me.
Please be careful! I'm carrying eggs!
Watch your step, please.
Ouch! That was my foot!
You could say you're sorry.
I dropped my change! Help me pick it up, please.
Why are you in such a hurry?
Stop pushing, please.
Hey!
Careful!
Watch it!
Sorry.
> body
Somebody bring a blanket. We can't leave a body like that.
Does anybody know the family? Somebody has to tell them.
There's somebody lying there! Are they dead?
We need a doctor! Quickly!
Oh, no. There's so much blood.
Don't let the children see this.
Who did this? Did anybody see it?
Did you know the person who's lying there?
> mask
Why's that person wearing a mask?
I think they're going to rob somebody.
Look at that mask! Go and tell the police!
Take that mask off! You're scaring people!
> rain
At last! It hasn't rained here in weeks.
The roof's leaking at home. I left buckets everywhere.
This rain's good for the cotton.
I forgot my umbrella, of course.
Come and stand under the awning until it stops.
My shoes have holes in them, and now my socks are wet.
I left my washing on the line, and it's pouring!
Be careful. The street's slippery when it's wet.
Do you think it will rain all day?
My hat's ruined.
The gutter's blocked again. Look at all that water.
> rain town:west_dallas
The river's rising again. Put the bed up on bricks.
> rain town:gibsland
If this rain doesn't stop, the bayou will flood the road.
> dust
There's a dust storm coming! Get indoors!
I can't see the other side of the street!
Cover your mouth, or you'll be coughing all night!
Hold on to me, so we don't lose each other!
Close the windows! It gets into everything!
I've got dust in my eyes. Can you lead me home?
Turn your headlights on, or somebody will hit you!
I swept the floor an hour ago, and now look at it.
My little boy coughs all night when it's like this.
We ought to be indoors.
> dust town:boise_city
That dust's black, so it's come all the way from Kansas.
My whole garden's blown away. There's only hard ground left.
> heat
The ice man's sold everything. There won't be any more until tomorrow.
It's too hot to walk. I'm going to sit down for a while.
It was still ninety degrees at midnight.
Do you have any water? I feel dizzy.
Don't touch that car. The metal will burn your hand.
I've never known it as hot as this.
The dogs are all asleep under the porch.
We're sleeping on the roof tonight. The house is too hot.
I hope they have ice at the cafe.
My shirt's soaked, and I've only been standing here.
> cold
I can see my own breath.
I can't feel my fingers.
We're all sleeping in the kitchen, because of the stove.
Have you got gloves? You'll need them today.
I put newspaper in my shoes. It keeps my feet warm.
The water pump's frozen again.
Be careful. There's ice on the steps.
I'm wearing two coats, and I'm still cold.
We've run out of coal at home.
Let's go inside. It's freezing out here.
> cold town:joplin
Be careful on the hill. It's covered with ice, and two people fell this morning.
> fog
Who's there? I can't see you in this fog.
I can't see my own feet in this fog.
Drive slowly, please. Nobody can see anything.
I walked past my own house in this fog.
Keep to the sidewalk. The cars can't see you.
Is that the bank over there? I can't tell.
> fog town:gibsland
The fog comes up from the bayou every evening. Drive slowly.
> storm
That lightning's close. We should go indoors!
Don't stand under that tree in a storm!
The lights went out in our house.
Listen to that thunder!
I'm going home before the road floods.
My children are afraid of thunder. I have to go to them.
> beg
Can you spare a dime? I haven't eaten since yesterday.
Excuse me, do you have any food you don't need?
I used to have my own business. Now I'm asking strangers for money.
Do you have any work for me? I'll do anything.
Could you spare a nickel for a cup of coffee?
I can sharpen your knives, if you'll give me a dime.
I'm trying to get home to my family. Can you help me?
I'm sorry to ask you, but I'm hungry.
I lost my job in the spring. Could you help me a little?
Can I wash your car for a dime?
I don't drink. I only want something to eat.
Do you have an old coat you don't need?
> beg town:dallas
I helped to build that bank, mister. Now I can't find any work. Can you spare a dime?
> thanks
Thank you. Most people won't even look at me.
Thank you! I'll pay you back when I find work.
Thank you. Now I can eat tonight.
God bless you. Thank you.
Thank you. That's very kind.
Are you sure? Thank you!
> vendor place_type:market
Fresh eggs! They were laid this morning!
Potatoes! Two pounds for a nickel!
Come and look! I have the best tomatoes here!
Onions, beans, potatoes! It's all cheap today!
Would you like to try a piece of apple?
I have fresh cornbread, and it's still warm!
Sweet melons! You can taste one first!
Buy your vegetables here! I grew them myself!
> vendor place_type:racetrack
Peanuts! Hot peanuts for a nickel!
Cold lemonade! Get it here!
Does anybody want a hot dog? They're a nickel each!
Buy your peanuts now! The next race starts soon!
Popcorn! Peanuts! Lemonade!
> preach
God sees what you do, even when the police don't! Repent!
Come in and pray with us! Everybody's welcome!
Are you hungry? We have soup at the church, and you don't have to pray for it!
Love your neighbor! He's as poor as you are!
Leave the whiskey alone, and go home to your children!
The Lord hasn't forgotten you! Don't you forget him!
You can lose your farm and still keep your soul!
There's a service on Sunday at ten! Come as you are!
Thou shalt not kill! Thou shalt not steal!
If you have two coats, give one away!
Pray for the people who have no home tonight!
It's never too late to change your life!
> drunk
I'm not drunk! I only had four. Or five.
Have you seen my mule? She was here this morning.
Which way's my house? It used to be on this street.
> calm
Is everybody all right? Is anybody hurt?
It's over now. My hands are still shaking.
I think they've gone.
I'm all right. I just need to sit down.
Has anybody seen my hat? I dropped it when I ran.
I want to go home now.
That was the worst day of my life.
Are the police here yet?
Can you help me up, please?
I thought we were all going to die.
> bye
I have to go home and cook supper.
I have to get back to work. Goodbye.
Goodbye. Take care of yourself.
It was nice talking to you, but I have to go.
I'm sorry, I really have to go now.
I can't stand here talking all day.
Goodbye. I hope I'll see you again.
My family's waiting for me. Goodbye.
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
> greet time:morning
Good morning.
Good morning. Did you sleep well?
Good morning. You're up early.
Good morning. If you're selling something, I don't need it.
Good morning. It's been quiet here so far.
Good morning. I'm on my way to work.
Morning!
Good morning to you.
You're up early.
> greet who:man
I've walked all over town today, and nobody needs a carpenter.
Do you have a match? Mine are wet.
I'm waiting for my wife. She said she'd be ten minutes.
I used to have a job in an office. Now I dig ditches, when I can.
My hat blew off just now. I had to chase it down the street.
> greet who:woman
I'm waiting for my sister. Have you seen a lady in a green hat?
Hello. I only came out to buy thread, and now I've bought soap too.
These shoes are new, and they hurt already.
I do sewing at home, if you ever need something mended.
I have to be home before the children are out of school.
> greet who:farmer
Hello. I've driven in to sell my eggs.
I came to town for nails, and they've gone up again.
Do you know anybody who wants to buy a mule? He's a good one.
I've been up since four. The cows don't wait.
> greet who:worker
I just finished my shift. I'm going home to sleep.
They've cut our hours again, so I'm only working three days a week.
Don't shake my hand. It's covered in grease.
I'm on my lunch break. I have ten minutes left.
> greet who:banker
I'm sorry, I'm late for a meeting.
People here won't say hello to me anymore. I work at a bank.
Do you own property in this town?
> greet who:waitress
My feet hurt. I have to stand all day in this job.
I get off work at nine, and then I have to walk home.
Come into the cafe sometime. The soup's a nickel.
> greet who:woman_country
Hello. Would you like to buy some butter? I made it yesterday.
I only come to town once a month. It's noisy, isn't it?
We walked in this morning. It's five miles.
> greet season:winter
Hello. You should wear a warmer coat in this weather.
Hello. It gets dark so early now.
> greet season:summer
Hello. Come and stand in the shade. It's cooler here.
Hello. Have you had anything to drink today? You should, in summer.
> greet town:dallas
Hello. Be careful when you cross. The streetcar won't stop for you.
Are you lost? Everybody gets lost downtown the first time.
> greet town:joplin
Hello. Watch out for the hill. It's steeper than it looks.
Hello. Are you here about work at the mine?
> greet town:gibsland
Hello. Whose family do you belong to? I know everybody here.
Hello. Are you visiting somebody in Gibsland?
> greet town:boise_city
Hello. Shake the dust off your coat before you go in anywhere.
Hello. If the sky turns black, get indoors quickly.
> greet town:west_dallas
Hello. Are you from the city? We don't see many visitors here.
Hello. We're used to seeing the same people here every day.
> greet_warm who:woman
My husband doesn't approve of you, but I do.
> greet_cold from:1933-05
I know who you are. You should be ashamed to walk down this street.
Those policemen had wives and children. Did you ever think of that?
I read what you people did. I hope they catch you.
> rain who:farmer
I hope it rains all week. My field needs it.
> rain town:boise_city
My daughter's two years old, and she's never seen rain before.
> vendor from:1933-05
Another robbery by the Barrow gang! Read about it here!
> greet who:old
Hello. My knees hurt today, so I walk slowly.
I've lived in this county for sixty years.
I don't see very well now. Do I know you?
Hello. I'm too old to stand in line, but here I am.
My grandchildren are coming on Sunday.
I remember when there were no cars here at all.
Would you help me across the street, please?
> greet who:young
Hello. Is there anything to do in this town at night?
I finished school in May, and I still haven't found a job.
I'm saving for a bus ticket to the coast.
Do you know how to dance? There's a dance on Saturday.
My father says I should join the army.
Is it true that they're hiring in Fort Worth?
> bye who:old
Goodbye. I need to sit down for a while.
> bye who:young
See you later! I have to run.
> rain who:old
My hands always hurt when it rains.
> heat who:old
I'm too old for this heat. I'm going inside.
> cold who:young
I'd like to go skating, if the pond's frozen.
> flee who:old
I can't run! Somebody help me!
> gawk who:young
Let's go and look! Come on!
> nearmiss who:old
I can't jump out of the way at my age!
`);
