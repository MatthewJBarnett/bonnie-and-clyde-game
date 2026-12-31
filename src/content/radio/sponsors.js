// Sponsors from the brand bible (src/content/brands, docs/BRANDS.md), read by the announcers the stations already have. Format: _kit.js.
import {station} from './_kit.js';
const more=(id,names,text)=>station({id,voices:Object.fromEntries(names.map(n=>[n,{}]))},text).slice(1);
export default [
...more('wdt',['Prentiss Vane','Dorothea Hume-Pryor','Ted Mackey'],`
== throats_nine ad advert before:1933-06
Throatsman Cigarettes
Prentiss Vane: Nine out of ten throats say yes to Throatsman cigarettes. We telephoned the tenth man to ask why, but he was coughing too hard to answer.

== throats_eight ad advert from:1933-06 before:1934-02
Throatsman Cigarettes, a Correction
Prentiss Vane: Eight out of ten throats say yes to Throatsman cigarettes. Last month we said nine, but one of them has died.

== last_national ad advert before:1933-03-04
The Last National Bank
Prentiss Vane: The Last National Bank of Dallas is open today, and your money is safe with us.
Prentiss Vane: There's a second page. "Please do not all come to take it out at once."

== lem_and_clem ad advert before:1934-03
Honest Lem and Honester Clem
Prentiss Vane: Honest Lem sells the cheapest used cars in Dallas. Every car has most of its wheels.
Prentiss Vane: His cousin Clem, across the street, has paid for the next advertisement. "My cars have all four wheels, and brakes. Ask Lem about his."

== golden_shirt ad advert
Golden Acre Flour
Dorothea Hume-Pryor: Golden Acre Flour makes the best biscuits in Texas. And when the sack is empty, you can sew a shirt from it.
Ted Mackey: I'm wearing one now! It says FORTY-EIGHT POUNDS on the back!`),
...more('elm',['Lucius Bright','Lila Fontaine','Mr. Dudley'],`
== whizz_or_glee ad advert
Whizzbang Cola, and Glee
Lucius Bright: This half hour is paid for by Whizzbang Cola. One sip and your hat is gone!
Lucius Bright: It's also paid for by Glee, the cola with nine spoons of sugar in every bottle. Each of them thought that he was our only sponsor.

== slumbereze ad advert hours:22-3
Slumbereze Mattresses
Mr. Dudley: Buy a Slumbereze mattress. It's so soft you'll fall asleep right away. I'm lying on one now, and I can tell you that
Lucius Bright: Mr. Dudley has fallen asleep. Slumbereze mattresses are nine dollars.`),
...more('lead',['Hap Purdom','Josie Kemp','Ruby Lamar'],`
== klopp ad advert
Ferdie Klopp, the Yodeling Banker
Hap Purdom: On Saturday night, come and hear Ferdie Klopp, the Yodeling Banker, at the Opera House! His bank failed, so now he sings for a living.
Hap Purdom: Tickets are ten cents. If you had an account at his bank, you get in free.

== second_ball ad advert before:1934-03
The World's Second Largest Ball of String
Josie Kemp: Mr. Frame wants everybody to come and see his ball of string, Hap. He says it's the second largest in the world.
Hap Purdom: Who has the largest?
Josie Kemp: Slim does, at Slim's Castle. Mr. Frame doesn't like us to mention it.

== almost_beer ad advert before:1933-04-07
Almost Beer
Hap Purdom: Real beer is against the law, so try Almost Beer! It looks like beer and it tastes like beer, but there's no alcohol in it. Five cents a bottle.

== at_last ad advert from:1933-04-07 before:1933-08
Beer at Last
Ruby Lamar: This is Ruby Lamar, for the brewery on Main Street. Beer is legal again, and we're open until midnight. The first glass is free for anybody who can still remember our old prices.`),
...more('border',['Hobart Crail','Colonel Tarrant','Sparks Delgado','Dr. Purcell'],`
== ray_o_health ad advert before:1933-06
Ray-O-Health Radium Water
Hobart Crail: Friends, are you tired? Drink Ray-O-Health radium water every morning, and you'll glow with health!
Sparks Delgado: Mr. Crail, the man who delivered the bottles was wearing lead gloves.

== ray_managed ad advert from:1933-06
Ray-O-Health, Under New Management
Hobart Crail: Ray-O-Health radium water has a new owner. The old owner drank three bottles a day, and he was very healthy until he died.

== kidney_club ad advert
Kidney-of-the-Month Pills
Hobart Crail: Join our pill club for a dollar, and we'll mail you a different pill every month. The June pill is for your spleen.
Dr. Purcell: What's the July pill for?
Hobart Crail: We don't know yet, Doctor. People will write and tell us.

== muirhead ad advert
Captain Muirhead's Canned Fish
Colonel Tarrant: Try Captain Muirhead's canned fish, ten cents a can! The captain comes from Kansas, and he has never seen the sea, but he assures me that it's fish!`),
...more('plains',['Hattie Yoder','Clem Yoder','Horace Pell'],`
== noah_umbrellas ad advert
Noah and Company, Umbrellas
Hattie Yoder: Mr. Noah on Main Street is selling umbrellas at half price, because it hasn't rained for a year.
Clem Yoder: I bought one. It keeps the dust off my soup.

== boltaway ad advert
Boltaway Lightning Rods
Horace Pell: Buy a Boltaway lightning rod, and lightning will never strike your house. I've had one since April, and it works. We haven't had a storm since April, either.`),
...more('bayou',['Lucille Broussard','Harmon Hale','Widow Pettigrew'],`
== hubble_sisters ad advert
The Singing Hubble Sisters
Lucille Broussard: The Singing Hubble Sisters are at the schoolhouse on Friday at eight. Tickets are fifteen cents. The three sisters have quarreled, so they'll sing one after the other.
Widow Pettigrew: The tall one started it!

== box_in_time ad advert
The Box-in-Time Funeral Plan
Harmon Hale: With the Box-in-Time plan, you pay for your funeral now, ten cents a week. If you miss a payment, they take back the lid.
Harmon Hale: I only read these on the air. I don't write them.`),
];
