import {items} from './_kit.js';
// tool: what it does for the interaction, robbery and vehicle code. power: how well, 1 is ordinary. breaks: chance to break per use.
export default items('tool',`
lockpick|Set of lock picks|3.00|1.00|.05|3|tool=pick power=1 breaks=.12|quiet shape=small_box|Bent spring steel in a leather fold. Opens doors, tills and cheap safes, and is hard to explain.
lockpick_fine|Locksmith's roll|11.00|4.00|.25|1|tool=pick power=1.6|quiet shape=roll|Twenty-two pieces, German, one missing. Whoever is missing it is probably missing it badly.
skeleton_keys|Ring of skeleton keys|1.75|.60|.2|1|tool=pick power=.6 doors=1|quiet shape=trinket|Fits one hotel room in three. The other two are somebody shouting.
crowbar|Crowbar|1.40|.40|2.2|1|tool=pry power=1 melee=bat|hardware shape=long_tool|The loud key. Forces doors, crates and strongboxes.
bolt_cutters|Bolt cutters|2.90|1.00|2.6|1|tool=cut power=1.6 chain=1|hardware shape=long_tool|For chain, for padlocks, and for the fence round something.
wire_cutters|Wire cutters|1.10|.40|.35|1|tool=cut power=1|hardware|For telephone lines and fences. Hank Dillard will forgive you the money before he forgives you the fence.
stethoscope|Stethoscope|6.00|2.00|.2|1|tool=listen power=1|drug shape=coil|Lets you hear the tumblers fall. The doctor will assume you are a doctor.
safe_drill|Breast drill and bits|7.50|2.80|3.4|1|tool=drill power=1 noise=.4|hardware shape=machine|Six bits, one of them good. A cheap safe takes four minutes and a strong stomach.
cutting_torch|Cutting outfit|38.00|15.00|31|1|tool=torch power=1.5 noise=.3 light=1|hot shape=machine|Oxygen, acetylene and a pair of black goggles. Goes through a vault door, given the evening.
nitro_vial|Vial of soup|9.00|3.00|.12|2|tool=blow power=2 shock=1|illegal explosive shape=bottle|Josef Nowak's, or somebody's worse. Carry it slowly. Everything, slowly.
blasting_cap|Box of blasting caps|1.20|.40|.3|2|tool=cap|illegal explosive shape=small_box|Ten. No sneezing.
fuse_coil|Coil of fuse|.60|.15|.6|2|tool=fuse seconds=30|illegal explosive shape=coil|A foot a minute, more or less. More, if it is damp. Less, if you are.
charge_bundle|Bundled charge|9.00|2.00|1|3|tool=blow power=2 fuse_s=30|illegal explosive shape=roll|Three sticks, tape and a cap. For a vault door, a bridge, or a bad decision.
detonator|Plunger box|8.00|3.00|4.5|1|tool=remote range=60|illegal explosive shape=machine|Sixty metres of wire and a handle that wants both hands and a clear conscience.
flashlight|Flashlight|1.20|.40|.5|1|tool=light power=1|hardware|Two cells. Finds more in a dark house, including you.
lantern|Kerosene lantern|.95|.25|1.6|1|tool=light power=.7 fire=1|hardware|Lights a barn, a camp or a line of track. Green glass is ten cents extra, and up at Slim's it means something.
carbide_lamp|Miner's carbide lamp|1.60|.50|.3|1|tool=light power=.9 hands=0|hardware|Clips to a cap. Leaves both hands free and writes your name in soot on the roof.
candle|Box of candles|.15|.03|.5|2|tool=light power=.3 fire=1|staple shape=box|Twelve. For the dark, and for the table when there is somebody at it.
rope|Coil of rope|.70|.20|2.5|2|tool=tie|hardware feed shape=coil|Fifty feet of sisal. Ties up a clerk, a boat or a Chevrolet.
handcuffs|Pair of handcuffs|3.50|1.20|.3|2|tool=cuff|quiet shape=trinket|With a key, for once. Better manners than rope and quicker.
twine|Ball of twine|.10|.02|.25|3|tool=tie power=.5|hardware staple shape=roll|Holds a parcel, a tailgate or a trip bell.
sewing_kit|Sewing kit|.35|.08|.1|1|tool=mend|dry shape=small_box|Mends a coat with a hole in it. The hole should be on the outside of the story.
camera|Box camera|2.50|.90|.6|1|tool=camera power=1 gift=16|hot shape=box|Eight pictures a roll. The whole trouble with it is that it works.
camera_folding|Folding camera|14.00|5.50|.7|1|tool=camera power=1.5 gift=26|hot shape=box|A real lens, in a leather case. Opal Reeves had one like it until she met the Bankers' Association.
camera_film|Roll of film|.40|.10|.04|8|film=8|drug shape=roll|Eight exposures. In this country everyone gets their picture taken once too often.
film_exposed|Roll of film, exposed|0|0|.04|12|film=1|quiet numbered shape=roll|Wound off, licked shut, and nobody knows yet what is on it. Neither will you, until somebody has stood in the dark with it.
photo_negatives|Strip of negatives|0|0|.02|12|film=2|quiet numbered shape=envelope|Black faces, white shadows. Whoever has these can make as many of the others as they like.
photo_print|Photograph|0|0|.01|60|film=3|quiet numbered shape=paper|Two and a half inches by four and a quarter, with a white edge. Written on the back in pencil: nothing, yet.
darkroom_outfit|Home developing outfit|1.65|.55|1.6|1|darkroom=1|drug shape=box|Three trays, a ruby lamp, a clip for the drying. The booklet shows a father and son doing it in the bath, delighted.
darkroom_chemicals|Tubes of developer and hypo|.25|.05|.3|4|darkroom=1|drug shape=small_box|Enough for one roll. Smells of vinegar and pennies, and turns the fingernails brown, which a sheriff who reads may notice.
ear_cotton|Cotton for the ears|.05|.01|.01|2|tool=ears power=.5|drug counter shape=small_box|Two plugs. Makes a gun a slammed door, and a warning a mumble.
field_glasses|Field glasses|9.50|3.80|.9|1|tool=glasses power=6|hot shape=case|Six-power, army strap. Shows you a roadblock while it is still an opinion.
telescope_brass|Ship's telescope|7.00|3.00|1.1|1|tool=glasses power=10|shape=long_tool|A river pilot's. One eye at a time, like most people in Sol's shop.
compass|Pocket compass|1.25|.45|.08|1|tool=compass|hardware shape=trinket|Points at Kansas. In a black blizzard that is worth more than the car.
watch_dollar|Dollar watch|1.00|.25|.1|1|tool=time gift=4|counter shape=trinket|Loses ten minutes a day, but it is a dollar's worth of time all the same.
hammer|Claw hammer|.75|.20|.7|1|tool=mend melee=bat|hardware|Drives nails, draws nails, and settles a shutter in a wind.
handsaw|Handsaw|1.45|.45|.8|1|tool=saw|hardware shape=long_tool|For wood. Used on a shotgun it makes a poor noise and a bad gun.
hacksaw|Hacksaw|1.10|.35|.5|1|tool=saw metal=1|hardware shape=long_tool|Shortens a barrel, or a sentence. Bread was never big enough to hide one.
nails|Pound of nails|.05|.01|.45|8|board=6 tacks=1|hardware shape=sack|Tenpenny. Man's building something or burying something.
roofing_tacks|Box of roofing tacks|.15|.04|.9|4|tacks=3|hardware shape=box|Out of a back window at sixty, they are the cheapest policeman-stopper sold.
tack_board|Board of nails|.30|.02|2.4|3|tacks=6|hardware shape=long_tool|A yard of pine with two dozen reasons to slow down.
shovel|Shovel|1.10|.30|2.3|1|tool=dig melee=bat|hardware feed shape=long_tool|For ditches, stashes, sand drifts and the other thing.
axe|Felling axe|1.95|.60|2.4|1|tool=chop melee=knife|hardware feed shape=long_tool|Opens a tree, a barricade, or a locked door in one sentence.
pickaxe|Pick|1.35|.40|3.4|1|tool=dig power=1.3|hardware shape=long_tool|Two ends, both work.
machete|Cane knife|1.25|.35|.8|1|tool=chop melee=knife|hardware feed shape=blade|For cane, for bayou, for Remy's opinion of a bayou.
oil_can|Oiler|.35|.08|.5|1|tool=oil quiet=1|hardware shape=can|Two drops on a hinge and a door minds its own business.
grease_paint|Theatrical make-up|2.60|.80|.5|1|disguise=face|shape=box|A tin of faces. Hazel at the Palace knows who left it, and why he left.
false_moustache|False moustache|.75|.10|.01|2|disguise=face power=.5|shape=trinket|Real hair, spirit gum, and an air of being somebody's uncle. Do not sneeze.
surveyor_kit|Surveyor's level and rod|16.00|6.00|8|1|disguise=surveyor|hot shape=case|Stand in any road in America with this and people will bring you water and tell you things.
salesman_case|Salesman's sample case|5.00|1.60|4|1|disguise=salesman hide=1|shape=case|Brushes on top. There is a tray, and there is what is under the tray.
violin_case|Violin case|4.75|1.80|2.2|1|hide=1|shape=case|A Thompson fits, if you take off the stock and any reputation as a musician.
bread_box|Hollow loaf|1.50|0|.5|1|smuggle=1|family shape=parcel|Emma would never. Cumie would like to know who has been talking.
playing_whistle|Bird whistle|.10|.02|.02|1|signal=1|toy counter shape=trinket|Two notes means a car. One long note means it is that car.
police_whistle|Police whistle|.65|.20|.03|1|distract=2|quiet shape=trinket|Nothing empties an alley like it, or sends a real one running the wrong way.
megaphone|Megaphone|2.20|.60|.9|1|crowd=.2|shape=can|From a high school that has let the team go.
headphones_wire|Lineman's test set|13.00|5.00|2.8|1|tool=tap|hot quiet shape=machine|Clip it to a wire and you can hear Captain Teller breathing.
lineman_spurs|Lineman's climbers|4.20|1.50|2.4|1|tool=climb|hardware shape=shoes|Up a pole in twenty seconds. Down in twenty, or two.
kerosene|Can of kerosene|.35|.10|4|1|fire=2 lamp=1|hardware staple shape=can|A gallon. Lamps, stoves, and evidence.
glass_cutter|Glass cutter|.45|.15|.05|1|tool=glass|hardware|A quiet circle, a rubber cup, and a draught where there was a window.
branding_iron|Branding iron|1.80|.50|2|1|-|feed shape=long_tool|Double R. There was another one, for a wedding.
trap_steel|Steel trap|.85|.30|1.2|4|trap=1|hardware feed shape=machine|Remy's are older than Remy. Mind the leaves.
gas_mask|War-surplus gas mask|2.75|.90|1.4|1|gas=1 dust=3|army hot shape=cloth|From the last one. The next one will need better.
sandbag|Sandbag|.05|.01|18|1|cover=.3|hardware shape=sack|Eighteen kilos of river, to keep out the rest of it.
tin_cup|Tin cup|.05|.01|.08|2|water=1|hardware staple shape=cup|A name scratched on the bottom, then another name.
canteen|Army canteen|.90|.25|.4|1|water=2|army shape=can|Holds a quart and a dent.
crutch|Crutch|1.10|.20|1|1|limb=.5 disguise=lame|drug shape=long_tool|Nobody searches a crutch. Nobody ever seems to be proud of that.
prayer_book|Hymnal|.50|.10|.4|1|disguise=church gift=4|print shape=book|Open it, look sorry, and walk past the deputy.
`);
