// THE ORDER PAD. Bonnie Parker waited tables at Marco's from 1929 and wrote on the backs of order slips. One night a man swept the floor for his supper and there
// was no money to pay him, so she gave him twenty poems. Joseph Riddle rode the freights and left one wherever he had slept well, with a line in pencil
// saying why. (He is the man in the pine box in the encounter "It Takes Six".) All verses are original to this game.
import {make,inn,out,roof,below,deep,spot} from './_kit.js';
const p=(order,verse,note)=>`${verse}\n\nOn the front of the slip: ${order}\nIn pencil, another hand: ${note}`;
export default make('poems',[
['Counter Girl',inn('dallas_cafe',1.2,-1),p('1 coffee, 1 coffee, 1 coffee, 1 pie.',
`I know you by your coffee, sir,
And you by what you leave,
And you by how you slip your ring
Inside your turned-up sleeve.
I know who's broke, I know who's through,
I know who's only shy,
And not a one of you knows me.
You only know the pie.`,'She had no money for the sweeping so she paid me in these. Twenty. I said it was too much. J.R.'),{money:2,opinion:{marco_bellini:3}}],
['Cement City',roof('cement_works'),p('2 eggs. "Look as if you mean it" (that is what he said).',
`Our street is white at midsummer
And nobody has sung.
It settles on the washing,
And it settles on the tongue.
The men come home like snowmen
With their eyes rubbed in with coal.
I'd like to see one footprint
Going out, and not a hole.`,'Slept warm on top of the kiln house. You can see her street from here. J.R.')],
['To a Husband, Care of the State',out('eastham_culvert',12,12),p('1 blue plate, no gravy, "he will know if there is gravy".',
`You left your razor and your name.
I've put them both away.
The one will do for pencils, dear.
The other's had its day.
I don't say I was never kissed,
I only say it's true
A lady ought to be more missed
Than I am missing you.`,'Dry in the pipe, and quiet, once the dogs went in. J.R.')],
['Picture House',roof('dallas_theatre'),p('2 cherry colas, 1 with 2 straws.',
`The lady on the screen has cried
And not undone her curl.
I cried on Swiss Avenue, outside,
Like any other girl.
Nobody dimmed the lights for it
And no one held my hand,
And when I'd done I blew my nose.
There wasn't any band.`,'On this roof you hear the pictures talking under you but not what they say. Slept fine. J.R.'),{money:3,opinion:{hazel_quinn:3}}],
['Spelling Prize',spot(-877,708),p('1 oatmeal. Left the raisins in a row.',
`They gave me a certificate.
I stood up on a chair.
I'd spelled them "ostentatious"
And I'd ribbons in my hair.
I've never had to spell it since.
I've had to spell "The check".
I keep it like a string of pearls
With nowhere for a neck.`,'Back of the river road. A lady had left a light on, for somebody else, but I had the use of it. J.R.')],
['Things I Would Like',inn('white_rock',-2.1,-1.2),p('Party of 6. Lemonade. They all wanted different ice.',
`A hat I can't afford. A dog
Of no especial kind.
A road that goes on being a road.
A man who'll change his mind.
A bed with four good legs to it.
A town where I'm not known.
To be looked at by everyone
And also left alone.`,'Slept in a rowing boat. The old fellow saw me and went and got a blanket and pretended it was for the boat. J.R.')],
['Four in the Morning',out('dallas_market',-19,14),p('1 tomato soup. It was for a man with a toothache.',
`There's no one up but me and God,
And God is on the late shift too.
He wipes the counter of the dark
And hums a little, as you do.
I wonder does He think at four
What I think, when the street is black:
That somebody will try the door,
And look in once, and not come back.`,'Under the egg stall. The lady gave me two that were cracked. She cracked them. J.R.'),{money:2,opinion:{bessie_tate:3}}],
['Boxcar',out('kansas_grain',20,13),p('1 heel of bread. No charge. Do not tell Marco.',
`The rich man takes the Pullman car
And watches Texas through a pane.
The poor man has a better view:
He has the door. He has the rain.
And if they get to Kansas both,
The rich man, stepping down, will find
He's in the place he meant to be.
Poor soul. I hope he doesn't mind.`,'This one she made up for me, while I had my hat off. I read it out loud to eleven men on a grain door. J.R.')],
['Mama Sewing',inn('parker_house',2.7,12.6),p('1 cup tea, weak, for a lady who only wanted to sit down.',
`She sews as if the light were cash
And she had just enough to spend.
She'll sew me into something yet.
She bites the thread off at the end.
I said, "You'll ruin both your eyes."
She said, "I've had the use of two."
She's never asked me where I go.
She only lets the hem down, too.`,'This was meant to go home. I think it did not get there on account of pride. I have put it as near as I dared. J.R.'),{money:2,opinion:{emma_parker:6}}],
['Fast',out('red_crown',20,15),p('1 burger, wrapped. Engine running.',
`Slow is for Sunday, slow is for sin,
Slow is for soup and for letting out seams.
Give me the kind that takes corners in,
Give me the wind with its hands full of screams.
I've been stood still since I was fifteen
With a pot in my hand and a pad on my knee.
Somebody start up that lovely machine.
I don't care who's driving. As long as it's me.`,'Left it where there are motors. They have a turret next door but I did not like to ask. J.R.')],
['The Dress in Titche\'s Window',inn('dallas_tailor',-2.9,0),p('1 lettuce sandwich, hold everything.',
`It's blue. I've been to see it twice.
It stands there with no head at all
And looks a good deal more like me
Than I look, leaning on the wall.
I asked the girl what it was for.
She said, "For evening." "What, each one?"
I've evenings by the dozen, miss.
I've not one thing to put them on.`,'The old Swede let me sleep by the steam press. He read this and turned the dress round to face the wall. J.R.'),{money:2,opinion:{anton_lindqvist:3}}],
['Tip',inn('huntsville_diner',-4.8,3.5),p('Steak. The large. Pie. A second pie. Cigar.',
`He had the steak, he had the pie,
He had a word about my knees.
He had the paper, and a light,
And had his hat brought, if I please.
He left a dime beneath the plate
To show me I was understood.
I've put it here inside the verse.
It's bent. The poem's worth more. Good.`,'There was no dime in it when I got it. She said she had thrown it after him, and hit him. J.R.'),{money:.1}],
['Grace, Before Beans',out('hoover_camp',14,-16),p('Beans. Beans. Beans. Beans and a roll.',
`For beans, which we have had before,
We thank Thee, and for having had
A roof, a chair, a cellar door,
A sister who is only bad
On Saturdays; for salt; for steam;
For being let to say this fast.
And if there's meat, Lord, in Thy scheme,
We'd not say no. Amen. At last.`,'They say it here now, before the pot. Three hundred people. None of them knows who wrote it, and I do. J.R.'),{money:2,opinion:{ida_moon:3}}],
['Bus Station',inn('dallas_station',-2.8,-26.3),p('Coffee, to go. Where? He did not say.',
`Amarillo, Abilene,
Every name's a tambourine.
Galveston and Santa Fe,
Every name's a holiday.
Read them slower. Read them twice.
Corpus Christi sounds like ice.
All aboard for anywhere.
I've a nickel. What's the fare?`,'I have been to all of those. I would not have told her for the world. J.R.')],
['Dust',out('dust_farm',22,-20),p('Water. Just water. He had driven from Oklahoma.',
`He asked for water. When it came
He held it up against the day.
He said it was the clearest thing.
He said they'd had to come away.
He drank it slow as other men
Drink whisky that another's bought,
And rinsed the glass, and set it down,
And thanked me for it. Like I ought.`,'He came from about here, by how she told it. So I have brought it back for him. Nobody is in. J.R.')],
['On Being Told to Smile',below('dallas_speakeasy',-27.2,-2.5),p('2 near beers for 2 near gentlemen.',
`I have a smile. I keep it pressed
And folded in a drawer.
It's lent to babies, dogs, and guests
Who've never asked before.
You say I'd look so pretty, sir.
I've looked so all the while.
It's you who'd look much better off
If I began to smile.`,'The big fellow on the door learned this one by heart. He says it to people. J.R.'),{money:3,opinion:{tiny_mazur:4}}],
['Not Sent',deep(26,551,'drain'),p('Nothing. The slip is only this.',
`Dear You, I've started this again.
Dear You, the weather's fair.
Dear You, I burned my hand today
And thought of you, and swear
It's better now. Dear You, I'm well.
Dear You, I had a cough.
Dear You. Dear You. Dear You. Dear You.
The rest of it came off.`,'I was three days in the drain with my chest. I read them all through, by matches, and this one I read the most. J.R.'),{money:5}],
['If I Am Ever in the Paper',roof('dallas_paper'),p('Fish, Friday. Newspaper it came in had her thumb print on it.',
`If I am ever in the news
I hope they get my colour right.
It's strawberry. It isn't "red".
I hope they use the nicer light.
I hope they ask somebody kind
And spell it P-A-R-K-E-R,
And say that I was good at rhyme.
They won't. You know what papers are.`,'I put it on their own roof. It seemed the place to complain. J.R.'),{money:4,opinion:{opal_reeves:4}}],
['Closing Time',deep(1950,-1320,'mine'),p('Chairs up. Lamp out. 1 poet, over easy.',
`The chairs are standing on their heads.
The pie's gone home. The street's gone blue.
I've wiped the day from off the zinc
And there's my face, and it looks new.
I think there's something down the road.
It isn't much. It's just a light.
It may be only someone's lamp.
I'll put my hat on. Well. Good night.`,'Somebody painted deer in here before there was a Texas. They did not sign it either. That is eighteen left and one to go, no, I cannot count. My chest is bad. I am going back to give her the last one. J.R.'),{money:6}],
['For the Man Who Swept Up',out('west_dallas_church',18,-14),p('Joseph Riddle. Supper. PAID IN FULL.',
`You swept the crumbs, you swept the corn,
You swept a button and a pin.
You swept as if the floor were born
For someone grand to walk in.
I had no dollar for you, Joe.
I had these twenty. Take them, do.
And if they're no good, let them go.
A road's a place to sweep them to.`,'She was not at the cafe. They said she had gone off in a car. I have left this with the preacher, against a stone, for when she comes to ask who I was. J.R.'),{money:20,sympathy:3,items:{pie:1},opinion:{eli_greer:8,marco_bellini:5,emma_parker:5}}],
]);
