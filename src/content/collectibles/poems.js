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
You only know the pie.`,'I swept the floor at the cafe one night. She had no money to pay me, so she gave me these twenty poems. I leave one wherever I have slept well. J.R.'),{money:2,opinion:{marco_bellini:3}}],
['Cement City',roof('cement_works'),p('2 eggs, for the foreman of the cement works.',
`The cement dust covers all our street
The way that snow would do.
It settles on the washing,
And it settles on us too.
The men come home like snowmen
With their eyes rubbed in with coal.
I'd like to walk right out of here.
I'd like it, on the whole.`,'I slept on top of the kiln house, where it is warm. You can see her street from here. J.R.')],
['To a Husband, Care of the State',out('eastham_culvert',12,12),p('1 blue plate, no gravy.',
`You left your razor and your name.
I've put them both away.
The one will do for pencils, dear.
The other's had its day.
I don't say I was never kissed,
I only say it's true
A lady ought to be more missed
Than I am missing you.`,'I slept in this pipe. It was dry, and quiet after the prison dogs went in. J.R.')],
['Picture House',roof('dallas_theatre'),p('2 cherry colas, 1 with 2 straws.',
`The lady on the screen has cried
And not undone her curl.
I cried on Swiss Avenue, outside,
Like any other girl.
Nobody dimmed the lights for it
And no one held my hand,
And when I'd done I blew my nose.
There wasn't any band.`,'From this roof you can hear the actors talking in the movie below. I slept well. J.R.'),{money:3,opinion:{hazel_quinn:3}}],
['Spelling Prize',spot(-877,708),p('1 oatmeal. Left the raisins in a row.',
`They gave me a certificate.
I stood up on a chair.
I'd spelled them "ostentatious"
And I'd ribbons in my hair.
I've never had to spell it since.
I've had to spell "The check".
I keep it like a string of pearls
With nowhere for a neck.`,'I slept by the river road. A lady left a lamp in her window for somebody who had not come home, and I was glad of the light. J.R.')],
['Things I Would Like',inn('white_rock',-2.1,-1.2),p('Party of 6. Lemonade. They all wanted different ice.',
`A hat I can't afford. A dog
Of no especial kind.
A road that goes on being a road.
A man who'll change his mind.
A bed with four good legs to it.
A town where I'm not known.
To be looked at by everyone
And also left alone.`,'I slept in a rowing boat. The old man who owns it saw me and brought me a blanket. J.R.')],
['Four in the Morning',out('dallas_market',-19,14),p('1 tomato soup. It was for a man with a toothache.',
`There's no one up but me and God,
And God is on the late shift too.
He wipes the counter of the dark
And hums a little, as you do.
I wonder does He think at four
What I think, when the street is black:
That somebody will try the door,
And look in once, and not come back.`,'I slept under the egg stall. The lady gave me two eggs and said that they were cracked, but she had cracked them herself. J.R.'),{money:2,opinion:{bessie_tate:3}}],
['Boxcar',out('kansas_grain',20,13),p('1 piece of bread. No charge. Do not tell Marco.',
`The rich man takes the Pullman car
And watches Texas through a pane.
The poor man has a better view:
He has the door. He has the rain.
And if they get to Kansas both,
The rich man, stepping down, will find
He's in the place he meant to be.
Poor soul. I hope he doesn't mind.`,'She wrote this one for me, because I told her about riding the freight trains. I read it out loud to eleven men in a boxcar. J.R.')],
['Mama Sewing',inn('parker_house',2.7,12.6),p('1 cup tea, weak, for a lady who only wanted to sit down.',
`She sews as if the light were cash
And she had just enough to spend.
She'll sew me into something yet.
She bites the thread off at the end.
I said, "You'll ruin both your eyes."
She said, "I've had the use of two."
She's never asked me where I go.
She only lets the hem down, too.`,'I think that she wrote this for her mother and was too proud to show it to her. So I have left it as near her mother\'s house as I dared. J.R.'),{money:2,opinion:{emma_parker:6}}],
['Fast',out('red_crown',20,15),p('1 burger, wrapped. Engine running.',
`Slow is for Sunday, slow is for sin,
Slow is for soup and for letting out seams.
Give me the kind that takes corners in,
Give me the wind with its hands full of screams.
I've been stood still since I was fifteen
With a pot in my hand and a pad on my knee.
Somebody start up that lovely machine.
I don't care who's driving. As long as it's me.`,'I left this one here because of all the fast cars. J.R.')],
['The Dress in Titche\'s Window',inn('dallas_tailor',-2.9,0),p('1 lettuce sandwich.',
`It's blue. I've been to see it twice.
It stands there with no head at all
And looks a good deal more like me
Than I look, leaning on the wall.
I asked the girl what it was for.
She said, "For evening." "What, each one?"
I've evenings by the dozen, miss.
I've not one thing to put them on.`,'The old Swedish tailor let me sleep by the steam press. When he had read this, he put the dress away for her. J.R.'),{money:2,opinion:{anton_lindqvist:3}}],
['Tip',inn('huntsville_diner',-4.8,3.5),p('Steak. The large. Pie. A second pie. Cigar.',
`He had the steak, he had the pie,
He had a word about my knees.
He had the paper, and a light,
And had his hat brought, if I please.
He left a dime beneath the plate
To show me I was understood.
I've put it here inside the verse.
It's bent. The poem's worth more. Good.`,'I asked her what happened to the dime. She said that she threw it after the man and hit him. J.R.'),{money:.1}],
['Grace, Before Beans',out('hoover_camp',14,-16),p('Beans. Beans. Beans. Beans and a roll.',
`For beans, which we have had before,
We thank Thee, and for having had
A roof, a chair, a cellar door,
A sister who is only bad
On Saturdays; for salt; for steam;
For being let to say this fast.
And if there's meat, Lord, in Thy scheme,
We'd not say no. Amen. At last.`,'The people in this camp say this one before they eat now. Three hundred of them. I have not told them who wrote it. J.R.'),{money:2,opinion:{ida_moon:3}}],
['Bus Station',inn('dallas_station',-2.8,-26.3),p('1 coffee, to take on the bus.',
`Amarillo, Abilene,
Every name's a tambourine.
Galveston and Santa Fe,
Every name's a holiday.
Read them slower. Read them twice.
Corpus Christi sounds like ice.
All aboard for anywhere.
I've a nickel. What's the fare?`,'I have been to all of those towns, and they are not like that. I did not tell her. J.R.')],
['Dust',out('dust_farm',22,-20),p('1 glass of water, for a farmer from Oklahoma.',
`He asked for water. When it came
He held it up against the day.
He said it was the clearest thing.
He said they'd had to come away.
He drank it slow as other men
Drink whisky that another's bought,
And rinsed the glass, and set it down,
And thanked me for it. Like I ought.`,'The man in this poem came from around here, so I have brought it to his farm. The house is empty. J.R.')],
['On Being Told to Smile',below('dallas_speakeasy',-27.2,-2.5),p('2 near beers for 2 near gentlemen.',
`I have a smile. I keep it pressed
And folded in a drawer.
It's lent to babies, dogs, and guests
Who've never asked before.
You say I'd look so pretty, sir.
I've looked so all the while.
It's you who'd look much better off
If I began to smile.`,'The big doorman here liked this one so much that he has learned it by heart. J.R.'),{money:3,opinion:{tiny_mazur:4}}],
['Not Sent',deep(26,551,'drain'),p('Nothing. There is no order on it.',
`Dear You, I've started this again.
Dear You, the weather's fair.
Dear You, I burned my hand today
And thought of you, and swear
It's better now. Dear You, I'm well.
Dear You, I had a cough.
Dear You. Dear You. Dear You. Dear You.
The rest of it came off.`,'I was ill and stayed in this drain for three days. I read all the poems by matchlight, and this one the most. J.R.'),{money:5}],
['If I Am Ever in the Paper',roof('dallas_paper'),p('1 fried fish, wrapped in newspaper.',
`If I am ever in the news
I hope they get my colour right.
It's strawberry. It isn't "red".
I hope they use the nicer light.
I hope they ask somebody kind
And spell it P-A-R-K-E-R,
And say that I was good at rhyme.
They won't. You know what papers are.`,'I put this on the roof of the newspaper, because it is a complaint about newspapers. J.R.'),{money:4,opinion:{opal_reeves:4}}],
['Closing Time',deep(1950,-1320,'mine'),p('Nothing. It was closing time.',
`The chairs are standing on their heads.
The pie's gone home. The street's gone blue.
I've wiped the day from off the zinc
And there's my face, and it looks new.
I think there's something down the road.
It isn't much. It's just a light.
It may be only someone's lamp.
I'll put my hat on. Well. Good night.`,'Somebody painted deer in this cave a very long time ago. I am ill, and I have one poem left. I am going back to Dallas to give it to her. J.R.'),{money:6}],
['For the Man Who Swept Up',out('west_dallas_church',18,-14),p('Joseph Riddle. Supper. PAID IN FULL.',
`You swept the crumbs, you swept the corn,
You swept a button and a pin.
You swept as if the floor were born
For someone grand to walk in.
I had no dollar for you, Joe.
I had these twenty. Take them, do.
And if they're no good, let them go.
A road's a place to sweep them to.`,'She was not at the cafe any more. They told me that she had gone away in a car. So I have left this at the church, where she can find it if she asks about me. J.R.'),{money:20,sympathy:3,items:{pie:1},opinion:{eli_greer:8,marco_bellini:5,emma_parker:5}}],
]);
