import {items} from './_kit.js';
// Damage, spread and magazines belong to BCCombat. Here: what a gun costs, weighs and is worth, which ammunition it takes, and how hot it is. rounds: what comes with it.
export default [...items('weapon',`
fists|Fists|0|0|0|1|slot=melee|-|Free, but weak. The boxing trainer Knuckles Doyle can teach you to hit harder.
knife|Bowie knife|1.50|.50|.4|1|slot=melee|hardware shape=blade|A big hunting knife. It kills without a sound.
bat|Ash bat|1.20|.30|.9|1|slot=melee|hardware shape=long_tool|A wooden baseball bat. It knocks a man down without killing him.
revolver|.38 revolver|18.00|7.00|.9|2|slot=pistol ammo=ammo_38 rounds=24|gun shape=gun|A six-shot pistol that never jams. Easy to find ammunition for.
colt45|Colt .45 automatic|28.00|11.00|1.1|2|slot=pistol ammo=ammo_45 rounds=21|gun army shape=gun|An army pistol with seven shots. Stronger than the revolver and quicker to reload.
shotgun|Pump shotgun|32.00|12.00|3.4|1|slot=long ammo=ammo_shell rounds=15|gun shape=long_gun|Twelve gauge, five shells. Very strong at close range and useless far away.
sawed_off|Sawed-off shotgun|30.00|10.00|2.2|1|slot=pistol ammo=ammo_shell rounds=12|gun illegal shape=gun|A shotgun with a short barrel. It fits under a coat. Very loud, and no honest person carries one.
rifle|Springfield rifle|42.00|15.00|3.9|1|slot=long ammo=ammo_3006 rounds=20|gun army shape=long_gun|An army rifle. Slow to fire, but it hits hard at a long distance.
lever_rifle|Lever-action carbine|30.00|10.50|3.1|1|slot=long ammo=ammo_3030 rounds=20|gun shape=long_gun|A farmer's hunting rifle with six shots. Quicker than the Springfield, but not as strong.
thompson|Thompson sub-machine gun|225.00|85.00|4.9|1|slot=long ammo=ammo_45 rounds=50|gun illegal hot shape=long_gun|Fires fifty shots without reloading. Hard to aim when you hold the trigger down. Mostly police and gangsters have one.
> 1934-02-01 | Fires fifty shots without reloading. Hard to aim when you hold the trigger down. A new law in Texas sends people to prison for owning one.
bar|Browning automatic rifle|360.00|120.00|7.3|1|slot=long ammo=ammo_3006 rounds=40|gun illegal hot army shape=long_gun|An army machine gun that shoots through cars. Very heavy. You can only steal it from an armory.
dynamite|Stick of dynamite|2.20|.80|.25|12|slot=throw tool=blow power=1.3|illegal explosive shape=roll|Blows open a safe, or anything else. Light it, throw it, and get away.
molotov|Bottle of gasoline|.50|.05|.9|12|slot=throw fire=3|illegal shape=bottle|Throw it to start a fire. It burns whatever it hits, so stand back.
tear_gas|Tear-gas bomb|7.00|2.50|.5|8|slot=throw|illegal hot army shape=can|Drives people out of a room without killing them. Only the police have it.
`),...items('ammo',`
ammo_38|Box of .38 Special|1.75|.60|.75|3|rounds=50 for=Cal38|gun|Fifty bullets for the .38 revolver.
ammo_45|Box of .45 automatic|2.25|.80|1.05|10|rounds=50 for=Cal45|gun|Fifty bullets. They fit the Colt pistol and the Thompson gun.
ammo_shell|Box of twelve-gauge shells|.95|.30|1.25|3|rounds=25 for=Shell12|gun|Twenty-five shells for a shotgun.
ammo_3006|Box of .30-06|1.40|.50|.55|14|rounds=20 for=Cal3006|gun army|Twenty bullets for the Springfield rifle and the Browning. The Browning fires them all in two seconds.
ammo_3030|Box of .30-30|1.30|.45|.6|8|rounds=20 for=Cal3030|gun|Twenty bullets for the lever-action carbine.
ammo_3006_can|Can of .30-06, belted for the army|14.50|5.00|7.8|2|rounds=280 for=Cal3006|gun army illegal hot shape=can|A sealed army can with 280 bullets, for the Springfield rifle and the Browning. Stolen from an armory.
ammo_38_wad|Box of target .38|1.05|.30|.7|2|rounds=50 for=Cal38 target=1|gun|Fifty weak bullets for target practice. They do little harm to a person.
`),...items('mod',`
bar_cutdown|Cut-down job on a Browning|40.00|0|0|1|weapon=bar mod=bar_cutdown|gun quiet|Tully shortens your Browning, so that it is easier to carry, and gives it a bigger magazine.
thompson_stick|Stick magazine|9.00|3.00|.4|1|weapon=thompson mod=thompson_stick|gun quiet|A magazine with twenty bullets for the Thompson gun. Smaller than the drum, but quicker to change.
rifle_scope|Telescopic sight|21.00|8.00|.9|1|weapon=rifle mod=rifle_scope|gun hot|A telescope for the Springfield rifle. You can aim much farther with it.
shotgun_choke|Full choke|6.50|2.00|.2|1|weapon=shotgun mod=shotgun_choke|gun|Makes a shotgun more accurate at a distance. Ellis Grover fits it for you.
`)];
