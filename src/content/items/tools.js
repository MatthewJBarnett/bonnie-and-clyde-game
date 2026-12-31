import {items} from './_kit.js';
// tool: what it does for the interaction, robbery and vehicle code. power: how well, 1 is ordinary. breaks: chance to break per use.
export default items('tool',`
lockpick|Set of lock picks|3.00|1.00|.05|3|tool=pick power=1 breaks=.12|quiet shape=small_box|For opening doors, tills and simple safes. They can break.
lockpick_fine|Locksmith's roll|11.00|4.00|.25|1|tool=pick power=1.6|quiet shape=roll|Twenty-two very good tools. You can open difficult locks, and they do not break.
skeleton_keys|Ring of skeleton keys|1.75|.60|.2|1|tool=pick power=.6 doors=1|quiet shape=trinket|They open some hotel rooms and simple doors.
crowbar|Crowbar|1.40|.40|2.2|1|tool=pry power=1 melee=bat|hardware shape=long_tool|Breaks open doors and boxes. It is loud.
bolt_cutters|Bolt cutters|2.90|1.00|2.6|1|tool=cut power=1.6 chain=1|hardware shape=long_tool|For cutting chains, padlocks and strong fences.
wire_cutters|Wire cutters|1.10|.40|.35|1|tool=cut power=1|hardware|For cutting fences and telephone lines.
stethoscope|Stethoscope|6.00|2.00|.2|1|tool=listen power=1|drug shape=coil|With this you can hear the lock of a safe click, and find the right numbers.
safe_drill|Breast drill and bits|7.50|2.80|3.4|1|tool=drill power=1 noise=.4|hardware shape=machine|Drills through a cheap safe in about four minutes. It makes some noise.
cutting_torch|Cutting outfit|38.00|15.00|31|1|tool=torch power=1.5 noise=.3 light=1|hot shape=machine|Burns through the door of a vault. It is slow, heavy and bright.
nitro_vial|Vial of soup|9.00|3.00|.12|2|tool=blow power=2 shock=1|illegal explosive shape=bottle|Nitroglycerine, a very strong explosive. Move slowly, or it will explode in your pocket.
blasting_cap|Box of blasting caps|1.20|.40|.3|2|tool=cap|illegal explosive shape=small_box|You need one to set off dynamite.
fuse_coil|Coil of fuse|.60|.15|.6|2|tool=fuse seconds=30|illegal explosive shape=coil|It burns for thirty seconds, so that you can get away from the dynamite.
charge_bundle|Bundled charge|9.00|2.00|1|3|tool=blow power=2 fuse_s=30|illegal explosive shape=roll|Three sticks of dynamite tied together. Strong enough for a vault or a bridge.
detonator|Plunger box|8.00|3.00|4.5|1|tool=remote range=60|illegal explosive shape=machine|Sets off dynamite from sixty yards away.
flashlight|Flashlight|1.20|.40|.5|1|tool=light power=1|hardware|Light for dark places. Other people can see it too.
lantern|Kerosene lantern|.95|.25|1.6|1|tool=light power=.7 fire=1|hardware|A lamp for a barn or a camp. It can start a fire if it falls.
carbide_lamp|Miner's carbide lamp|1.60|.50|.3|1|tool=light power=.9 hands=0|hardware|You wear it on your cap, so that both your hands are free.
candle|Box of candles|.15|.03|.5|2|tool=light power=.3 fire=1|staple shape=box|Twelve candles. They give only a little light.
rope|Coil of rope|.70|.20|2.5|2|tool=tie|hardware feed shape=coil|Fifty feet. For tying somebody up, or for towing a boat.
handcuffs|Pair of handcuffs|3.50|1.20|.3|2|tool=cuff|quiet shape=trinket|Quicker than rope, and they come with a key.
twine|Ball of twine|.10|.02|.25|3|tool=tie power=.5|hardware staple shape=roll|For tying up parcels, or for making a simple alarm.
sewing_kit|Sewing kit|.35|.08|.1|1|tool=mend|dry shape=small_box|Mends torn clothes, so that nobody sees the bullet holes.
camera|Box camera|2.50|.90|.6|1|tool=camera power=1 gift=16|hot shape=box|Takes eight pictures on a roll of film. If the police find the film, they will know your face.
camera_folding|Folding camera|14.00|5.50|.7|1|tool=camera power=1.5 gift=26|hot shape=box|Takes sharper pictures than the cheap box camera.
camera_film|Roll of film|.40|.10|.04|8|film=8|drug shape=roll|Eight pictures.
film_exposed|Roll of film, exposed|0|0|.04|12|film=1|quiet numbered shape=roll|Pictures that nobody has developed yet. Take the film to a darkroom before somebody else does.
photo_negatives|Strip of negatives|0|0|.02|12|film=2|quiet numbered shape=envelope|With these you can make as many copies of a photograph as you want.
photo_print|Photograph|0|0|.01|60|film=3|quiet numbered shape=paper|A small photograph on paper.
darkroom_outfit|Home developing outfit|1.65|.55|1.6|1|darkroom=1|drug shape=box|Three trays and a red lamp, for developing film yourself in any dark room.
darkroom_chemicals|Tubes of developer and hypo|.25|.05|.3|4|darkroom=1|drug shape=small_box|Enough to develop one roll of film. You need the home outfit too.
ear_cotton|Cotton for the ears|.05|.01|.01|2|tool=ears power=.5|drug counter shape=small_box|Protects your ears from loud guns, but you also hear less.
field_glasses|Field glasses|9.50|3.80|.9|1|tool=glasses power=6|hot shape=case|You can see a roadblock from far away, before the police see you.
telescope_brass|Ship's telescope|7.00|3.00|1.1|1|tool=glasses power=10|shape=long_tool|You can see even farther than with field glasses.
compass|Pocket compass|1.25|.45|.08|1|tool=compass|hardware shape=trinket|Shows you which way north is. Very useful in a dust storm.
watch_dollar|Dollar watch|1.00|.25|.1|1|tool=time gift=4|counter shape=trinket|A cheap watch. It loses ten minutes a day.
hammer|Claw hammer|.75|.20|.7|1|tool=mend melee=bat|hardware|For nails and small repairs.
handsaw|Handsaw|1.45|.45|.8|1|tool=saw|hardware shape=long_tool|For wood.
hacksaw|Hacksaw|1.10|.35|.5|1|tool=saw metal=1|hardware shape=long_tool|Cuts metal. You can shorten a gun with it, or cut through a prison bar.
nails|Pound of nails|.05|.01|.45|8|board=6 tacks=1|hardware shape=sack|For nailing boards over a window or a door.
roofing_tacks|Box of roofing tacks|.15|.04|.9|4|tacks=3|hardware shape=box|Throw them out of the car, and the police cars behind you will get flat tyres.
tack_board|Board of nails|.30|.02|2.4|3|tacks=6|hardware shape=long_tool|Lay it across the road to give a car flat tyres.
shovel|Shovel|1.10|.30|2.3|1|tool=dig melee=bat|hardware feed shape=long_tool|For digging a hole, or for digging a car out of the sand.
axe|Felling axe|1.95|.60|2.4|1|tool=chop melee=knife|hardware feed shape=long_tool|Breaks down a door or cuts down a tree.
pickaxe|Pick|1.35|.40|3.4|1|tool=dig power=1.3|hardware shape=long_tool|For digging in hard ground.
machete|Cane knife|1.25|.35|.8|1|tool=chop melee=knife|hardware feed shape=blade|A long knife for cutting a way through the swamp.
oil_can|Oiler|.35|.08|.5|1|tool=oil quiet=1|hardware shape=can|Put oil on a door's hinges, and it will open without a sound.
grease_paint|Theatrical make-up|2.60|.80|.5|1|disguise=face|shape=box|Changes your face, so that people do not recognize you.
false_moustache|False moustache|.75|.10|.01|2|disguise=face power=.5|shape=trinket|Makes you harder to recognize. It can fall off.
surveyor_kit|Surveyor's level and rod|16.00|6.00|8|1|disguise=surveyor|hot shape=case|Stand by the road with it, and people think that you work for the county.
salesman_case|Salesman's sample case|5.00|1.60|4|1|disguise=salesman hide=1|shape=case|A case with brushes on top. You can hide something underneath.
violin_case|Violin case|4.75|1.80|2.2|1|hide=1|shape=case|A Thompson gun fits inside.
bread_box|Hollow loaf|1.50|0|.5|1|smuggle=1|family shape=parcel|You can smuggle something small into a prison in it.
playing_whistle|Bird whistle|.10|.02|.02|1|signal=1|toy counter shape=trinket|For giving signals to your friends.
police_whistle|Police whistle|.65|.20|.03|1|distract=2|quiet shape=trinket|Blow it, and the police will run to the wrong place.
megaphone|Megaphone|2.20|.60|.9|1|crowd=.2|shape=can|Makes your voice much louder, so that a crowd can hear you.
headphones_wire|Lineman's test set|13.00|5.00|2.8|1|tool=tap|hot quiet shape=machine|Clip it to a telephone wire, and you can listen to other people's calls.
lineman_spurs|Lineman's climbers|4.20|1.50|2.4|1|tool=climb|hardware shape=shoes|With these you can climb a telephone pole quickly.
kerosene|Can of kerosene|.35|.10|4|1|fire=2 lamp=1|hardware staple shape=can|Fuel for lamps and stoves. You can also burn something down with it.
glass_cutter|Glass cutter|.45|.15|.05|1|tool=glass|hardware|Cuts a hole in a window without any noise.
branding_iron|Branding iron|1.80|.50|2|1|-|feed shape=long_tool|For marking cattle with the sign of the Double R ranch.
trap_steel|Steel trap|.85|.30|1.2|4|trap=1|hardware feed shape=machine|For catching animals. Be careful where you step.
gas_mask|War-surplus gas mask|2.75|.90|1.4|1|gas=1 dust=3|army hot shape=cloth|Protects you from tear gas and dust. It was made for the World War.
sandbag|Sandbag|.05|.01|18|1|cover=.3|hardware shape=sack|Heavy. It stops bullets.
tin_cup|Tin cup|.05|.01|.08|2|water=1|hardware staple shape=cup|For drinking water.
canteen|Army canteen|.90|.25|.4|1|water=2|army shape=can|Holds a quart of water.
crutch|Crutch|1.10|.20|1|1|limb=.5 disguise=lame|drug shape=long_tool|You can walk with an injured leg. People also believe that you are harmless.
prayer_book|Hymnal|.50|.10|.4|1|disguise=church gift=4|print shape=book|Carry it, and people take you for a churchgoer.
`);
