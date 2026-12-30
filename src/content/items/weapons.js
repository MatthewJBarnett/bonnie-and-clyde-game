import {items} from './_kit.js';
// Damage, spread and magazines belong to BCCombat. Here: what a gun costs, weighs and is worth, which ammunition it takes, and how hot it is. rounds: what comes with it.
export default [...items('weapon',`
fists|Fists|0|0|0|1|slot=melee|-|Free, and Knuckles Doyle will tell you what you are doing wrong with them.
knife|Bowie knife|1.50|.50|.4|1|slot=melee|hardware shape=blade|Quiet. Everything about it is quiet.
bat|Ash bat|1.20|.30|.9|1|slot=melee|hardware shape=long_tool|Thirty-four inches. Puts a man down and lets him get up again, which is more than can be said for most of this page.
revolver|.38 revolver|18.00|7.00|.9|2|slot=pistol ammo=ammo_38 rounds=24|gun shape=gun|Six shots and no jams. Half the bedside tables in Texas have one, under the Bible.
colt45|Colt .45 automatic|28.00|11.00|1.1|2|slot=pistol ammo=ammo_45 rounds=21|gun army shape=gun|Seven in the grip. Army surplus, or army property, depending on the week.
shotgun|Pump shotgun|32.00|12.00|3.4|1|slot=long ammo=ammo_shell rounds=15|gun shape=long_gun|Twelve gauge, five in the tube. For birds, says everyone.
sawed_off|Sawed-off shotgun|30.00|10.00|2.2|1|slot=pistol ammo=ammo_shell rounds=12|gun illegal shape=gun|Bonnie's, sewn into a leg of a pair of trousers. Not legal, not quiet.
rifle|Springfield rifle|42.00|15.00|3.9|1|slot=long ammo=ammo_3006 rounds=20|gun army shape=long_gun|Bolt action. Reaches out past anything you can see the face of.
lever_rifle|Lever-action carbine|30.00|10.50|3.1|1|slot=long ammo=ammo_3030 rounds=20|gun shape=long_gun|Six in the tube, thumbed in one at a time. Behind the kitchen door of every farm from here to Amarillo.
thompson|Thompson sub-machine gun|225.00|85.00|4.9|1|slot=long ammo=ammo_45 rounds=50|gun illegal hot shape=long_gun|Fifty-round drum. Two hundred dollars from the catalogue, when there was a catalogue.
bar|Browning automatic rifle|360.00|120.00|7.3|1|slot=long ammo=ammo_3006 rounds=40|gun illegal hot army shape=long_gun|Goes through a car lengthways. Armories have them and stores do not.
dynamite|Stick of dynamite|2.20|.80|.25|12|slot=throw tool=blow power=1.3|illegal explosive shape=roll|Opens safes. Opens everything. The mine pays fifteen cents a stick, and signs for it.
molotov|Bottle of gasoline|.50|.05|.9|12|slot=throw fire=3|illegal shape=bottle|A rag, a match, a bad idea.
tear_gas|Tear-gas bomb|7.00|2.50|.5|8|slot=throw|illegal hot army shape=can|Police stock. Clears a room without killing anyone in it.
`),...items('ammo',`
ammo_38|Box of .38 Special|1.75|.60|.75|3|rounds=50 for=Cal38|gun|Fifty. A year's worth for a sheriff and an evening's for a Barrow.
ammo_45|Box of .45 automatic|2.25|.80|1.05|10|rounds=50 for=Cal45|gun|Fifty. Fits the Colt and the Thompson, one of which is grateful.
ammo_shell|Box of twelve-gauge shells|.95|.30|1.25|3|rounds=25 for=Shell12|gun|Double-ought. The box says Ranger, on account of the brand.
ammo_3006|Box of .30-06|1.40|.50|.55|14|rounds=20 for=Cal3006|gun army|Twenty. Four clips for a rifle. For a Browning, two seconds.
ammo_3030|Box of .30-30|1.30|.45|.6|8|rounds=20 for=Cal3030|gun|Twenty. Sold for deer. The deer have heard this before.
ammo_3006_can|Can of .30-06, belted for the army|14.50|5.00|7.8|2|rounds=280 for=Cal3006|gun army illegal hot shape=can|Two hundred and eighty, lead-soldered shut, 1918 on the lid. Took a man, a war and an armory to get here.
ammo_38_wad|Box of target .38|1.05|.30|.7|2|rounds=50 for=Cal38 target=1|gun|Light loads for paper men. The real ones hardly notice.
`),...items('mod',`
bar_cutdown|Cut-down job on a Browning|40.00|0|0|1|weapon=bar mod=bar_cutdown|gun quiet|Barrel and stock shortened, three magazines welded into one. Clyde's own idea and Tully's hacksaw.
thompson_stick|Stick magazine|9.00|3.00|.4|1|weapon=thompson mod=thompson_stick|gun quiet|Twenty rounds, but quick to change, and it does not rattle like a drum of nails.
rifle_scope|Telescopic sight|21.00|8.00|.9|1|weapon=rifle mod=rifle_scope|gun hot|An army glass in a homemade mount. Brings a man's face close enough to change your mind.
shotgun_choke|Full choke|6.50|2.00|.2|1|weapon=shotgun mod=shotgun_choke|gun|Tighter pattern at range. Ellis Grover fits it while you look at calendars.
`)];
