// Sponsors from the brand bible (src/content/brands, docs/BRANDS.md), read by the announcers the stations already have. Format: _kit.js.
import {station} from './_kit.js';
const more=(id,names,text)=>station({id,voices:Object.fromEntries(names.map(n=>[n,{}]))},text).slice(1);
export default [
...more('wdt',['Prentiss Vane','Dorothea Hume-Pryor','Ted Mackey'],`
== throats_nine ad advert before:1933-06
Throatsman Cigarettes
Prentiss Vane: Nine throats in ten recommend Throatsman. The tenth was called, and could not be reached.
Prentiss Vane: Not a cough in the first carton. I am told that people do not ask about the second.

== throats_eight ad advert from:1933-06 before:1934-02
Throatsman, With a Correction
Prentiss Vane: Eight throats in ten recommend Throatsman. Listeners may recall a larger figure. So does the ninth throat. He is no longer with the company.

== last_national ad advert before:1933-03-04
The Last National Bank
Prentiss Vane: The Last National Bank of Dallas. There have been others.
Prentiss Vane: The directors have asked me to say that there is no cause for alarm. They have asked me to say it twice. There is no cause for alarm.

== lem_and_clem ad advert before:1934-03
A Word From Honest Lem
Prentiss Vane: Honest Lem's Used Motors, on Lamar Avenue. Every car sold as it stands. Those that do not stand are cheaper.
Prentiss Vane: This announcement was paid for by Lem. The next one was paid for by his cousin. It reads, in full, "Ask Lem about the fire."

== golden_shirt ad advert
Golden Acre Flour
Dorothea Hume-Pryor: Ladies, after the biscuits, the sack. Golden Acre comes in six prints, and washes into a very decent shirt. My own dressmaker could not tell. My own dressmaker has stopped coming.
Ted Mackey: I'm wearing one now! It says FORTY-EIGHT POUNDS on the back!`),
...more('elm',['Lucius Bright','Lila Fontaine','Mr. Dudley'],`
== whizz_or_glee ad advert
Whizzbang Cola, and Glee
Lucius Bright: This half hour is brought to you by Whizzbang Cola. The bang comes later.
Lucius Bright: It is also brought to you by Glee. Both gentlemen paid. Both gentlemen are standing in the hall, not looking at each other. I'd call that a duet.

== slumbereze ad advert hours:22-3
Slumbereze Mattress and Tonic
Mr. Dudley: The Slumbereze mattress. Take the tonic, lie down, and by the time you have read the label
Lucius Bright: Mr. Dudley has had the tonic. We'll have a slow one while somebody moves his feet.`),
...more('lead',['Hap Purdom','Josie Kemp','Ruby Lamar'],`
== klopp ad advert
Ferdie Klopp, the Yodeling Banker
Hap Purdom: Saturday at the Opera House, Ferdie Klopp, the Yodeling Banker, formerly vice-president. He lost it all, folks, and he says that's the high note.
Hap Purdom: Requests taken. Deposits no longer.

== second_ball ad advert before:1934-03
The World's Second Largest Ball
Josie Kemp: I've a call here from a Mr. Frame, on the highway, who would like it said that his is the second largest ball of something in the world.
Hap Purdom: Of what, Josie?
Josie Kemp: He says he can't say till Slim says.

== almost_beer ad advert before:1933-04-07
Almost, the Near Beer
Hap Purdom: Are you thirsty? Almost! That's its name, folks. Almost. The brewery has been sorry since 1919, and it's printed that on the cap.

== at_last ad advert from:1933-04-07 before:1933-08
A Name Is Changed
Ruby Lamar: The brewery on Main has asked me to read their new advertisement. It's two words. "At last." I've read it to the room three times, and I'm being asked for it again.`),
...more('border',['Hobart Crail','Colonel Tarrant','Sparks Delgado','Dr. Purcell'],`
== ray_o_health ad advert before:1933-06
Ray-O-Health Radium Water
Hobart Crail: Friends, do you find it hard to read in bed? Keep a Ray-O-Health jar by you. It glows from within. After six weeks, so may the reader.
Sparks Delgado: Mr. Crail, the gentleman who brought this in left his gloves. They are lead.

== ray_managed ad advert from:1933-06
Ray-O-Health, Under New Management
Hobart Crail: Ray-O-Health is under new management. The old management felt wonderful. We have a letter here to say how wonderful, up to the Tuesday.

== kidney_club ad advert
The Kidney-of-the-Month Club
Hobart Crail: Never run out of something to take! A different complaint, by post, every four weeks. June is the spleen.
Dr. Purcell: It is a very nice spleen.
Hobart Crail: You may cancel at any time by registered letter, in person.

== muirhead ad advert
Captain Muirhead's Sea-Type Fish
Colonel Tarrant: Captain Muirhead's fish! From the waters of Kansas! I have met the Captain, men, and I looked him in the eye, and I looked the fish in the eye, and I will vouch for the Captain!`),
...more('plains',['Hattie Yoder','Clem Yoder','Horace Pell'],`
== noah_umbrellas ad advert
Noah and Company, Umbrellas
Hattie Yoder: Mr. Noah on Main Street has umbrellas. He has had them since 1930. He says any day now.
Clem Yoder: I bought one.
Hattie Yoder: He did. He keeps it in the good cupboard, in case.

== boltaway ad advert
Boltaway Lightning Rods
Horace Pell: A fellow came to sell me a Boltaway lightning rod. "One for every gable," he says, "and one for the wife's mother." I told him that we have not had a cloud since April. He says that's how you know it works.`),
...more('bayou',['Lucille Broussard','Harmon Hale','Widow Pettigrew'],`
== hubble_sisters ad advert
The Harmonizing Hubble Sisters
Lucille Broussard: The Hubble Sisters are at the schoolhouse Friday, three voices and two dressing rooms. Two of them get along. I am not to say which two, and it has cost me something not to.
Widow Pettigrew: It's the short one!

== box_in_time ad advert
The Box-in-Time Plan
Harmon Hale: A dollar down, and you down later. That is the wording of the company. I have asked them if they would reconsider the wording. They have sent me a calendar.`),
];
