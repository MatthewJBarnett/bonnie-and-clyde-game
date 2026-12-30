// Sponsors from the brand bible (src/content/brands, docs/BRANDS.md), read by the announcers the stations already have. Format: _kit.js.
import {station} from './_kit.js';
const more=(id,names,text)=>station({id,voices:Object.fromEntries(names.map(n=>[n,{}]))},text).slice(1);
export default [
...more('wdt',['Prentiss Vane','Dorothea Hume-Pryor','Ted Mackey'],`
== throats_nine ad advert before:1933-06
Throatsman Cigarettes
Prentiss Vane: Nine out of ten throats say yes to Throatsman. We telephoned the tenth. It could not talk.

== throats_eight ad advert from:1933-06 before:1934-02
Throatsman, With a Correction
Prentiss Vane: Eight out of ten throats say yes to Throatsman. Yes, it was nine last month. Please do not write in.

== last_national ad advert before:1933-03-04
The Last National Bank
Prentiss Vane: The Last National Bank of Dallas is open today. That is the whole advertisement. They are very proud of it.
Prentiss Vane: Oh. There is a second page. "Please don't all come at once."

== lem_and_clem ad advert before:1934-03
Honest Lem and Honester Clem
Prentiss Vane: Honest Lem's Used Cars. Every car has most of its wheels.
Prentiss Vane: The next minute was bought by his cousin Clem, across the street. "Our cars have brakes. Ask about his."

== golden_shirt ad advert
Golden Acre Flour
Dorothea Hume-Pryor: Golden Acre Flour! First you eat the flour. Then you wear the sack.
Ted Mackey: I'm wearing one now! It says FORTY-EIGHT POUNDS on the back!`),
...more('elm',['Lucius Bright','Lila Fontaine','Mr. Dudley'],`
== whizz_or_glee ad advert
Whizzbang Cola, and Glee
Lucius Bright: This half hour is brought to you by Whizzbang Cola. One sip and your hat is gone.
Lucius Bright: It is also brought to you by Glee, with nine spoons of sugar in every bottle. Both gentlemen are standing in the hall. They are not speaking.

== slumbereze ad advert hours:22-3
Slumbereze Mattresses
Mr. Dudley: Slumbereze. The mattress so soft that you'll miss work. I am lying on one now, and I can tell you that it
Lucius Bright: Mr. Dudley has gone to sleep. That's the best advertisement we've had all week.`),
...more('lead',['Hap Purdom','Josie Kemp','Ruby Lamar'],`
== klopp ad advert
Ferdie Klopp, the Yodeling Banker
Hap Purdom: Saturday night at the Opera House: Ferdie Klopp, the Yodeling Banker! He lost your money. Now he sings.
Hap Purdom: Requests taken. Deposits no longer.

== second_ball ad advert before:1934-03
The World's Second Largest Ball of String
Josie Kemp: Mr. Frame is on the line, Hap. He says to come and see the world's second largest ball of string.
Hap Purdom: Who has the largest?
Josie Kemp: He says we don't talk about him.

== almost_beer ad advert before:1933-04-07
Almost Beer
Hap Purdom: Are you thirsty? Have an Almost Beer! It looks like beer, it pours like beer, and you'll be sober and sorry by nine o'clock.

== at_last ad advert from:1933-04-07 before:1933-08
Beer at Last
Ruby Lamar: This is Ruby Lamar, reading for the brewery on Main Street. The whole advertisement says "Beer at last!" They've asked me to read it again, and I'd be glad to. Beer at last!`),
...more('border',['Hobart Crail','Colonel Tarrant','Sparks Delgado','Dr. Purcell'],`
== ray_o_health ad advert before:1933-06
Ray-O-Health Radium Water
Hobart Crail: Friends, get that healthy glow! Drink Ray-O-Health radium water and you'll never need a lamp again!
Sparks Delgado: Mr. Crail, the man who brought the bottles in left his gloves here. They're made of lead.

== ray_managed ad advert from:1933-06
Ray-O-Health, Under New Management
Hobart Crail: Ray-O-Health is under new management! The old manager felt wonderful, right up to Tuesday.

== kidney_club ad advert
Kidney-of-the-Month Pills
Hobart Crail: Never run out of something to take! We mail you a new pill every month. June is for your spleen.
Dr. Purcell: What is in July?
Hobart Crail: That's a surprise, Doctor.

== muirhead ad advert
Captain Muirhead's Canned Fish
Colonel Tarrant: Captain Muirhead's canned fish! Fresh from the seas of Kansas! I asked the Captain if he had ever seen the sea. He saluted, and he left the room!`),
...more('plains',['Hattie Yoder','Clem Yoder','Horace Pell'],`
== noah_umbrellas ad advert
Noah and Company, Umbrellas
Hattie Yoder: Mr. Noah on Main Street is selling umbrellas at half price. It has not rained for a year.
Clem Yoder: I bought one.
Hattie Yoder: He did. He uses it to keep the dust off his soup.

== boltaway ad advert
Boltaway Lightning Rods
Horace Pell: A man sold me a Boltaway lightning rod. I told him we haven't had a cloud since April. "You see?" he says. "It's working already."`),
...more('bayou',['Lucille Broussard','Harmon Hale','Widow Pettigrew'],`
== hubble_sisters ad advert
The Singing Hubble Sisters
Lucille Broussard: The Hubble Sisters sing at the schoolhouse on Friday. Three sisters, one song. They came in three cars. Two of them still speak, and I promised not to say which two.
Widow Pettigrew: The tall one's not speaking to the other two!

== box_in_time ad advert
The Box-in-Time Funeral Plan
Harmon Hale: The Box-in-Time plan. Pay now, die later. If you miss a payment, they keep the lid.
Harmon Hale: I am only the man who reads it out.`),
];
