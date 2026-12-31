// Where information sits, and how it gets from one place to the next. Offices without a building of their own use somebody's table, as they did.
import {whys,desks,bills,said} from './_kit.js';
const N=(id,use,town,at,name,keeper,more={})=>({id:'node_'+id,kind:'node',use,town,at,name,keeper,...more});
export default [
 // night: somebody is awake at the telephone at three in the morning. tele: has a teletype
 N('dallas','office','dallas','dallas_police','the Dallas police','the desk sergeant',{night:true,tele:true}),
 N('joplin','office','joplin','joplin_police','the Joplin police','the night captain',{night:true,tele:true}),
 N('stringtown','office','dallas','stringtown_jail','the Atoka County Jail','the jailer'),
 N('gibsland','office','gibsland','gibsland_store','the sheriff in Gibsland','Sheriff Kern'),
 N('boise','office','boise_city','boise_hotel','the marshal in Boise City','the marshal'),
 N('paper_dallas','paper','dallas','dallas_paper','the Dallas Dispatch','the city desk',{night:true}),
 N('paper_joplin','paper','joplin','joplin_station','the Joplin Morning Argus','the night editor',{night:true}),
 N('paper_gibsland','paper','gibsland','gibsland_cafe','the Bienville Messenger','the editor'),
 N('paper_boise','paper','boise_city','boise_store','the Cimarron Plainsman','the editor'),
 N('radio','radio','dallas','dallas_hotel','the radio station','the announcer',{night:true}),
 ...['dallas','west_dallas','joplin','gibsland','boise_city'].map(t=>N('town_'+t,'town',t,t,'','')),
...said(`
dallas_station | Dallas Union Terminal
dallas_cafe | Marco's Cafe
dallas_paper | the office of the Dallas Dispatch
dallas_guns | Elm Street Hardware & Guns
dallas_tailor | Worsted & Sons Tailors
dallas_speakeasy | the Blue Lantern
dallas_pawn | Deep Ellum Pawn
dallas_hospital | Parkland Hospital
dallas_barber | the barber shop on Crowdus Street
parker_house | Emma Parker's house
grapevine_road | Dove Road
sharecropper_row | Sharecropper Row
gibsland_cafe | Rosa's Cafe
gibsland_church | Mount Zion Church
cole_house | John Averill's house
ambush_site | Sailes Road
shreveport_fence | Bayou Salvage
fayetteville_store | Brown's Grocery
commerce_garage | the Commerce Motor Company
platte_doctor | Main Street Drugs
platte_store | Slim's Castle
joplin_jeweler | Neosho Milling Jewelers
dexfield_park | Dexfield Park
love_field | Love Field
juke_joint | Pearl's Juke Joint
ghost_town | the ghost town of Old Calico
plantation_house | Belle Rive
bayou_camp | the trappers' camp
relief_camp | the migrant relief camp
hoover_camp | the camp by the river
`),
...bills(`
== where
Wanted for the crime at {place}, {time}.
Wanted in connection with {place}, {time}.
== car
Last seen in a {car}.
Car: a {car}.
== plate
Last seen in a {car}, license plate {plate}. If you see it, call the sheriff.
{car}, LICENSE PLATE {plate}. Do not try to stop this car.
== coat
Last seen wearing: {coat}.
Clothing: {coat}. May have changed since.
== mask
Face covered with a handkerchief. No description.
Face was covered. {who} saw only the eyes.
== face
No photograph. {who} saw the face and would know it again.
No photograph. {who} gave the police a description.
== noface
No photograph and no description. Any information is welcome.
== hero
(in pencil) Leave [him|her|them] alone! [He helps|She helps|They help] poor people.
(in pencil) [He|She|They] paid my debt at the bank. God bless [him|her|them].
== butcher
(in pencil) [He|She|They] killed somebody with a family.
(in pencil) Lock your doors at night.
== famous
(in pencil) I met [him|her|them] and shook hands.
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
Somebody from {from} told {to} about it, {time}.
== tip
{who} went to {to} and reported it for the reward, {time}.
== hamer
Frank Hamer got the report from {from}, {time}.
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
{time}, {place}. {o} fits the description. Arrest and question. (Below, in other ink:) Released. [He|She|They] had been at a christening, and eleven people said so.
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
{o}, {time}. Asked where the hideout was. Answered: {place}.
== suspect
{time}, {place}. Suspect: {o}, named by {who}. Ask where the suspect was that evening.
{place}, {time}. {who} says that it was {o}. Question the neighbors first, and then the suspect.
== exposed
{time}. Searched {place}. Nobody has lived there for years. We were told a lie.
== missing
{time}. A page is missing from this file. Asked {from} for a copy.
== torn
You tear the poster down. They will print another one.
One poster fewer. There are more in town.
== pouch_keep
Keep the mail pouch
== pouch_change
Write a different car into the report and give the pouch back
== pouch_back
Give the mail pouch back
`)];
