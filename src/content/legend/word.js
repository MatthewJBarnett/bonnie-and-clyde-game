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
Wanted for the crime at {place}, {time}.
Wanted in connection with {place}, {time}.
== car
Was last seen driving a {car}.
Drives a {car}.
== plate
Drives a {car}, license plate {plate}. If you see it, call the sheriff.
{car}, LICENSE PLATE {plate}. Do not try to stop this car.
== coat
Was last seen wearing: {coat}.
Clothing: {coat}. May have changed it since.
== mask
Wore a handkerchief over the face. No description.
Face was covered. {who} saw only the eyes.
== face
No photograph. {who} saw the face and can identify it.
No photograph. {who} gave the police a description.
== noface
No photograph and no description. Any information is welcome.
== hero
(in pencil) Leave them alone! They help poor people.
(in pencil) They paid my debt at the bank. God bless them.
== butcher
(in pencil) They killed a man with a wife and children.
(in pencil) Lock your doors at night.
== famous
(in pencil) I met them and shook hands.
(in pencil) Please stop taking these posters. - The clerk
== ghost
(in pencil) Has anybody ever seen this person?
`),
...whys(`
== seen
{who} saw it.
== call
{who} telephoned {to} at {time}.
== phone
{from} telephoned {to}, {time}.
== telegram
{from} sent a telegram to {to}. It arrived at {time}.
== teletype
{from} sent it to {to} by teletype, {time}.
== car
The telegraph was closed, so a man drove from {from} to {to} with the news. He arrived at {time}.
== mail
{from} sent a letter to {to}. It was opened at {time}.
== paper
{to} read it in the newspaper, {time}.
== radio
{to} heard it on the radio, {time}.
== talk
Somebody from {from} told somebody in {to} about it, {time}.
== tip
{who} went to {to} and reported it for the reward, {time}.
== hamer
Frank Hamer read the report in {from}, {time}.
== poster
{from} had a poster printed, and people in {to} read it, {time}.
`),
...desks(`
== report
Statement by {who}, {time}, {place}.
== bulletin
From {from}, {time}. Wanted: {o}. {car}. Plate {plate}.
== sighting
{time}. {who} reports seeing {o} near {place}.
== tip
{time}. A caller said to look for {o} at {place}. The caller did not give a name.
== wrong
{time}, {place}. This man fits the description of {o}. Arrest him. (Below, in other ink:) Released. He was at a christening that day, and eleven people saw him there.
== question
Lights at {place} at odd hours. Find out who pays the rent.
== empty
Two dog licenses and a complaint about a noisy rooster. There is nothing about you here.
== take
Take the page
== change
Write down a different plate and car
== plant
Add a false sighting at {town}
== back
Put the page back
== photograph
{o}, photographed {time}. Front and side.
== prints
Fingerprints of {o}, taken {time}.
== statement
{o}, {time}. Asked where the others were hiding. Answered: {place}.
== suspect
{time}, {place}. Suspect: {o}, named by {who}. Ask where the suspect was that evening.
{place}, {time}. {who} says that it was {o}. Question the landlady first, and then the suspect.
== exposed
{time}. Searched {place}. Nobody has lived there for years. {o} lied to us.
== missing
{time}. A page is missing from this file. Asked {from} for a copy.
== torn
You tear the poster down. They will print another one.
One poster fewer. There are more of them in town.
== pouch_keep
Keep the mail pouch
== pouch_change
Write a different car into the report and give the pouch back
== pouch_back
Give the mail pouch back
`)];
