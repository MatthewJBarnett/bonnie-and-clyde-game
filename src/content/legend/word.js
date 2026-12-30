// Where information sits, and how it gets from one place to the next. Offices without a building of their own use somebody's table, as they did.
import {whys,desks,bills} from './_kit.js';
const N=(id,use,town,at,name,keeper,more={})=>({id:'node_'+id,kind:'node',use,town,at,name,keeper,...more});
export default [
 // night: somebody is awake at the telephone at three in the morning. tele: has a teletype
 N('dallas','office','dallas','dallas_police','Dallas Police Headquarters','the desk sergeant',{night:true,tele:true}),
 N('joplin','office','joplin','joplin_police','Joplin Police Station','the night captain',{night:true,tele:true}),
 N('stringtown','office','dallas','stringtown_jail','Atoka County Jail','the jailer'),
 N('gibsland','office','gibsland','gibsland_store','The sheriff\'s table at the Mercantile','Sheriff Kern'),
 N('boise','office','boise_city','boise_hotel','The marshal\'s table at the Crystal Hotel','the marshal'),
 N('paper_dallas','paper','dallas','dallas_paper','The Dallas Dispatch','the city desk',{night:true}),
 N('paper_joplin','paper','joplin','joplin_station','The Joplin Argus','the night editor',{night:true}),
 N('paper_gibsland','paper','gibsland','gibsland_cafe','The Bienville Messenger','the editor'),
 N('paper_boise','paper','boise_city','boise_store','The Cimarron Plainsman','the editor'),
 N('radio','radio','dallas','dallas_hotel','The radio','the announcer',{night:true}),
 ...['dallas','west_dallas','joplin','gibsland','boise_city'].map(t=>N('town_'+t,'town',t,t,'','')),
...bills(`
== where
For what was done at {place}, {time}.
Sought over the business at {place}, {time}.
== car
Was driving a {car}, and not slowly.
Goes about in a {car}.
== plate
Drives a {car}. PLATE {plate}. Write it on your cuff.
{car}, PLATE {plate}. Look at the plate first and the driver second.
== coat
When last seen, had on: {coat}.
Clothing: {coat}. May have changed it. Most people do.
== mask
Kept a handkerchief over the face, so we cannot help you there.
Face was covered. {who} remembers the hat.
== face
No photograph. {who} would know the face again, and says so daily.
No picture to be had. Described by {who} as "ordinary, until you looked."
== noface
No photograph and no description. We are doing what we can.
== hero
(in pencil) Not by us.
(in pencil) Paid my note at the bank. Leave them be.
== butcher
(in pencil) He had a wife. Somebody print that.
(in pencil) Bar your door.
== famous
(in pencil) I shook the hand. Ask me at the barber's.
(in pencil) Please stop taking these. - The clerk
== ghost
(in pencil) If nobody knows, who is this a picture of?
`),
...whys(`
== seen
{who} saw it.
== call
{who} rang {to} at {time}.
== phone
{from} rang {to}, long distance, {time}. It took the operator two tries.
== telegram
{from} sent a wire to {to}. The boy brought it round at {time}.
== teletype
It came off the machine in {to} at {time}. {from} had typed it.
== car
No wire out of {from}, so a man drove it to {to}. He got in at {time}.
== mail
{from} put it in the mail. {to} opened it at {time}.
== paper
{to} read it in the paper, {time}.
== radio
{to} had it from the radio, {time}.
== talk
Somebody from {from} told somebody in {to}, {time}. That's all it was. People talk.
== tip
{who} went to {to} with it, {time}, and asked about the reward.
== hamer
Hamer read it off the desk in {from}, {time}, and bought his own coffee.
== poster
{from} had a bill printed, and {to} read it on the wall. That was {time}.
`),
...desks(`
== report
Statement of {who}, {time}, {place}.
== bulletin
From {from}, {time}. Hold for: {o}. {car}. Plate {plate}.
== sighting
{time}. {o} seen near {place}, says {who}.
== tip
{time}. Caller gave no name. Says {o} at {place}. Caller sounded cheerful.
== wrong
{time}, {place}. Description fits {o}. Bring him in. (Below, another pen:) Was at his sister's christening. Eleven witnesses and a cake.
== question
{place}. Lamps at odd hours. Who pays the rent?
== empty
Two dog licenses and a complaint about a rooster. Nothing in here about you.
== take
Take the page
== change
Change the plate and the car, in the same ink
== plant
Slip in a sighting that never was, at {town}
== back
Put it back the way it lay
== photograph
{o}, taken {time}. Front and side. Looks straight at the camera, as though it owed them money.
== prints
Ten fingers, {o}, {time}. The left thumb twice. The ink ran.
== statement
{o}, {time}, asked where the rest of them stayed. Said {place}. Said it easily.
== suspect
{time}, {place}. Name given: {o}, by {who}. Known in town. Ask where the evening was spent.
{place}, {time}. {who} says {o}. Talk to the landlady first, and to {o} second.
== exposed
{time}. Went out to {place}. Nobody has lived there since the roof came in. {o} lied to us, and very politely.
== missing
{time}. A page is gone from this file. Whoever has it, please bring it back. Asked {from} for theirs.
== torn
It comes away in one piece, except for the nails. They will print another.
One wall less. The rest of the town can still read.
== pouch_keep
Keep the pouch
== pouch_change
Write another car into it, and hand it back
== pouch_back
Hand it back and wish him a good road
`)];
