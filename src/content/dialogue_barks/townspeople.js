// People in the street, by event, town, weather, hour, season and year. Format: _kit.js.
import {barks} from './_kit.js';
export default barks(`
@civilian
> greet
Morning, if it still is.
You're not selling anything, are you? Good. Then good morning.
Hello there. Do I know your people?
Hidy. Watch that step, it's more of a suggestion.
Afternoon. I'd offer you a chair, but it's got a cat in it.
> greet_night
Evening. Your lamp's out, or is that on purpose?
I couldn't sleep, either. It's the quiet does it.
If you're looking for the depot, it's shut. If you're looking for trouble, it's round back.
> greet_warm
There's a plate on the back step, most nights. Nobody counts what's on it.
My husband won't have your name said in the house. He says it himself, though. Quite fondly.
You paid that lady's rent, and she thinks it was the church. I never told her different.
I kept your picture. It's in the Bible. I couldn't think where else to put it.
> greet_cold
I knew one of those officers. He carried my groceries.
You've got a nerve, buying a soda like a person.
There's nothing here for you to take. I looked, this morning.
I'll say good day, and I'll only say it the once.
> gossip
My brother's been riding the freights since June. He sends a card. It's always the same card.
They shut the school at Easter. The teacher's still coming. She doesn't know what else to do with Mondays.
The doctor takes chickens now. He's got forty chickens. He'd like to be paid in feed.
She says he's away working. He's away, I'll give her that.
You can tell who's had a letter. They walk different.
They're saying it'll turn around by fall. It was last fall they were saying it.
My wife cut her good coat down for the girl, and cut mine down for the boy. I'm wearing the tablecloth.
Man came through selling lightning rods. I said, mister, let it.
> gossip from:1933-04
Beer's back in Missouri, and my cousin's found religion again. In Missouri.
They closed every bank there was, and nobody robbed one for a week. Makes you think.
> gossip from:1933-06
My oldest is off with the C.C.C., planting trees. He's sent home twenty-five dollars and a pine cone.
> gossip before:1933-03
Hoover says it's round the corner. I've been round the corner. It's a pawn shop.
> gossip from:1934-02
They've got the old Ranger after them now. The quiet one. I wouldn't like that. I'd rather have the loud ones.
> gossip from:1934-04
I used to like reading about them. Then Easter. I don't care to, now.
> gossip town:dallas
They've a waiter at the Annex who used to be a bank vice president. He's a very good waiter.
A lady on Swiss Avenue threw out a ham. A whole ham. There were nine people standing at that bin by noon.
I walk over the viaduct to save the nickel, and then I need a nickel's worth of shoe.
You can hear Deep Ellum from my roof. I've stopped complaining of it. I've moved my bed.
> gossip town:west_dallas
City says we're outside the line, so there's no water. Come election day they move the line.
That cement dust gets in the wash. My sheets could stand up and vote.
There's two policemen in a bakery truck by the Barrows' again. Nell sold them bread.
You want to know who's a good neighbor, wait till the river's up.
> gossip town:joplin
You can tell a Joplin man, one leg's shorter. Depends which way he walks to work.
My father went down Number Four, and my brother. I sell hats. Nobody ever died of a hat.
Chief lost his keys again. He's locked out of the jail. Fellow inside let him in.
Hear that? No whistle. When there's no whistle, you go and stand on the porch.
> gossip town:gibsland
If you sneeze in this town, somebody says bless you from the next road.
Mrs. Broussard says that you take sugar. I don't know how she knows. I don't ask now.
The Methvin boy's home, I hear. Well. I hear he isn't.
They were frying at the church by six. There's to be a cake sale. We're all to buy back our own cakes.
> gossip town:boise_city
I shoveled out the bedroom. There was a fence in it. I didn't know we had that fence.
You set the table with the plates upside down. That's not manners, that's sand.
Found a bird's nest made of barbed wire. She'd done her best with it.
We don't say "if" about leaving. We say "after". After what, nobody says.
> gossip place_type:oilfield
Three dollars a day and you sleep in the bed another fellow just got out of. It's warm, anyhow.
It never gets dark here. The flares burn all night. My hens have gone peculiar.
> gossip place_type:camp
We had a house. I don't mean to go on about it. It had a stair.
You keep your spoon on a string round your neck. That's all the law there is here, and it works.
A lady came to take our picture. She asked my name. It was nice to be asked.
> gossip place_type:church
Pew's free. Sermon's an hour. The coffee's after, so nobody can get out of it.
I only come for the singing. I think He knows. I think it's all right.
> gossip place_type:train_station
I meet the five-forty every day. He didn't say which day.
You'd be surprised what people leave behind. I found a trombone. How do you forget a trombone?
> gossip place_type:dancehall
My feet hurt, my dress is borrowed, and I'm not going home till they carry the piano out.
He dances like he's stamping out a fire, but he asked. The others never asked.
> gossip place_type:bank
I come in to look at it. I've got nineteen dollars in here. I like them to know my face.
They've new bars on the window. I said to the man, which side are they for?
> gossip season:summer
It was so hot I saw a dog chasing a cat, and they were both walking.
We sleep on the porch roof. Nobody's rolled off since Thursday.
> gossip season:winter
We burned the chairs in the right order. Company chairs first.
I've got every stitch on that I own. If you hug me, it'll take you a while.
> tip_law
There's {n} of them by {dir}, drinking coffee like men who've been told to wait.
Law's {dir}. {n}, and one of them's awake.
I'd not go {dir}, if I had a face like yours. No offense. It's just a well-known sort of face.
> tip_clear
Not a badge in sight. It's a pleasure, isn't it? You can hear the birds.
They all went off after a blue Ford an hour ago. Is yours blue? No? Well, then.
> tip_place
{place}? {dir}. If you get to a yellow dog, you've gone past. If he gets to you, run.
It's {dir}. You'd have smelled it by now if the wind was right.
> recognise
I know that walk. I know that walk off the newsreel.
You look just like... No, you'd be taller.
Go in the house, Edith. Now. Don't run. Go in the house.
> cheer
You burned my note! That was my note! God bless you!
Ha! Go on! Go on, before they've tied their shoes!
They're smaller than the picture! Hey! You're smaller than the picture!
> warn
There's two in the alley and one in the hay. The one in the hay's sneezing.
They've been asking for you at the store. She told them you were dead. She told them beautifully.
Don't take the bridge. That's all I know. I don't know anything.
> hide_offer
In the cellar, quick. Mind the peaches.
Take that apron. Take that broom. You work here.
> hidden
They looked under the bed and they said, "Pardon us." I had you in the piano.
That's them gone. You've got cobwebs. Hold still.
> scared_gun
Mister, mister, that thing's pointing at people!
All right! I'm not moving! That's only my knees!
Put it down, son. You don't want to know what comes after.
> flee
Leave the shopping! Leave it!
Get behind the church! They'll not shoot a church!
I'm going! I'm gone!
> cower
I haven't seen your face! I've never seen anybody's face!
Not today. Not today, please, it's her birthday.
Is it finished? Don't tell me if it isn't.
> gawk
That wasn't thunder. Thunder doesn't swear.
Somebody ought to do something. Not me. I'm only saying, somebody.
If that's another backfire, then I'm the Queen of Sheba.
> phone
Mabel! MABEL! Get me the police! No, I'll not hold!
Where's a nickel? Who's got a nickel?
> phone_talk
Yes, guns! No, more than one! Well, I didn't ask them to line up!
It's them. I'm telling you, it's them. She has got the hat on.
> phone_dead
That's queer. It hasn't even got the hum.
> fight
You put that lady's bag down! I've had about enough of this year!
I've been pushed by the bank, and I've been pushed by the wind, and I'm not being pushed by you!
> plead
That's her medicine money. Look, it's got the paper round it. It says what it's for.
Take the watch, it doesn't go. My father said it'd go when I did.
There's a button in there, and a dime. You can have the dime.
> robbed
You might have asked. You'd be surprised. I might have given it.
I'd just got to where I wasn't frightened of the end of the month.
Well, now I can't be robbed. That's one thing off my mind.
> hostage
I've a pie in the oven! Somebody's got to see to that pie!
Would you mind not holding that arm? It's the one I broke.
I'm nobody! I sell brushes! They won't stop for brushes!
> released
I can go? I can... which way's town? It doesn't matter. I'll walk.
You were very... I'm not going to say thank you. I nearly said thank you.
> horn
I'm walking as fast as I was raised to!
Blow it again, it might turn into a tune!
> nearmiss
I felt that on my trousers!
There's a sidewalk, you know! No, there isn't, but there ought to be!
> bump
Careful. There's eggs in here. There were eggs in here.
Oh, I'm sorry. I was miles off. I was in California.
> body
I know those boots. I sold him those boots.
Cover him up. Somebody give a coat. Here. Have mine.
Has anybody gone to tell her? Has anybody gone?
> mask
It isn't Halloween, and it isn't dusty.
That's a good scarf. I knitted that scarf. That's Walter's scarf!
> rain
That's the first noise that roof's made in months.
Get the buckets! Get the bath! Get the hats, get anything!
Let the baby feel it. She's two, and she's never been rained on.
> rain town:west_dallas
Up on the bricks with the bed, that's twice this month.
> rain town:gibsland
It's not raining, it's only the bayou, visiting.
> dust
Here she comes. Like a mountain that's changed its mind.
Hold hands! Everyone hold hands! I don't care who with!
Hang a lamp out! There's folk still on the road!
> dust town:boise_city
North wind, it's black. South, it's red. That one's black. It's Kansas.
Don't spit it out in here. That's my garden.
> heat
I went out to fry an egg on the hood, and somebody'd got there before me.
The ice man's sitting in his own truck. He won't come out. He's right.
> cold
The pump's froze, the pipe's froze, and the cat won't speak to me.
There's a barrel lit by the depot. Bring something to burn. Not that. That's a good chair.
> cold town:joplin
Mind the hill, there's ice. Two went down it this morning, and one of them was a priest.
> fog
Say something, so that I know you're a person.
I've been following you for a mile. I thought that you were my husband.
> fog town:gibsland
It comes up off the water of an evening. Sister Odessa says that it's useful, and won't say what for.
> storm
Count it. One, two... It's under two miles. Get off that tractor.
That one was the oak. Oh, not the oak.
> beg
I can sharpen a knife, I can mend a clock, and I can stand here. Any of them for a dime.
Have you a sandwich you're not certain about?
I had a business card once. I've still got it. Look. That was me.
> beg town:dallas
I helped put up that bank, mister. Eleventh floor. I can point to the bricks.
> thanks
You didn't look away. They mostly look away.
I'll pay it back. I say that to everybody. I've got you all written down.
That's shoes. That's a whole pair of shoes, right there in my hand.
> vendor
Paper! Get it while it's true!
Read it and weep! Read it and laugh! Two cents either way!
Gang strikes again! Weather, page two! It's dry!
Extra! Extra! It's mostly the same as the last extra!
> vendor time:morning
Morning paper! Yesterday's news, still warm!
> preach
You have locked your door! Who was it that knocked?
The Lord owns the cattle on a thousand hills, and He hasn't foreclosed on you yet!
Come in out of the street, sinner! It's shady, and there's a fan!
> drunk
I'm not lost. I'm where I am. It's everything else.
I had a mule and a wife named Pearl. One of them comes back sometimes.
Shh. Listen. The lamp post's got something to say.
> calm
Is that everyone? Is everyone here? Where's the little fellow from the barber's?
My hands won't stop. Look at that. They're not even mine.
Well, I'm going to sweep. I'm going to sweep up this glass, and then I'll have a cry.
> bye
I've supper on. It's only beans, but they worry.
Go careful. I mean that. There's been enough of the other.
I'll let you go. You've the look of someone who's going anyway.
> morning
Rooster's early. Or somebody's stealing the rooster.
Coffee's on at the back if you've got your own cup.
> night
There's a lamp in every window but that one. I don't like that one.
Hear the train? I always wonder who's on it. I always think that it's me.
> shut_shop
Closed? It was open Tuesday. He'd sold me a hat.
They've boarded it. My mother bought my christening dress in there.
> funeral
Take your hat off. It doesn't matter whose. Take it off.
> burnt_place
You can still smell it when it's damp. I walk the other side.
> newsreel
That's not what she looks like. That's an actress. That's a bad actress.
They clapped for the Governor, and then they clapped for the outlaws, and it was the same people clapping.
`);
