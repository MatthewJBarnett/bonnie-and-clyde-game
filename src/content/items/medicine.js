import {items} from './_kit.js';
// bleed: stops bleeding. wound: may close a gunshot wound (needs hands: a doctor's bag, a table, time). burn: helps a burn. time: seconds to use.
export default items('medical',`
bandage|Gauze and iodine|.60|.20|.15|8|heal=40 bleed=1 time=4|drug|Stops the bleeding and stings like fury. The iodine leaves a stain a lawman knows how to read.
bandage_roll|Roll of cotton bandage|.15|.04|.1|10|heal=16 bleed=1 time=4|drug shape=roll|Boiled, rolled and sold by the yard. Better than a shirt-tail, though not by as much as they say.
sticking_plaster|Tin of sticking plaster|.10|.03|.05|6|heal=8 bleed=.5 time=2|drug shape=small_box|For blisters, razors, and doing up a cracked headlamp until Tulsa.
salve|Burn salve|.90|.25|.1|8|heal=30 burn=1 time=4|drug shape=small_box|For the leg. It helps a little. She says it helps a good deal, and does not look at it.
petroleum_jelly|Jar of petroleum jelly|.10|.02|.15|6|heal=6 burn=.3 dust=1|drug shape=jar|Up the nose against the dust. June Hadley will not hear another word about it.
boric_acid|Box of boric acid|.15|.04|.2|4|heal=8 burn=.3|drug|In water for the eyes, in the corners for the roaches. Mark the box.
baking_soda|Box of baking soda|.08|.02|.45|4|heal=8 burn=.5|staple|Makes biscuits. On a burn it makes a paste, and a person who knows no better feel she did something.
laudanum|Bottle of laudanum|2.20|.80|.15|4|heal=75 focus=-.2 time=3 habit=1|drug quiet|Takes the edge off a bullet. One spoonful at night, says Finch, and if you wake up, another.
aspirin|Tin of aspirin|.15|.04|.03|6|heal=10 focus=.05 time=2|drug shape=small_box|Twelve tablets. Works on heads, hangovers and hold-up men.
morphine_syrette|Morphine ampoule|3.50|1.40|.03|3|heal=60 focus=-.3 pain=1 habit=2 time=3|drug illegal shape=small_box|From an armory medical chest or a doctor who owes somebody. Buck had one. It bought him an hour of sense.
sulphur_ointment|Sulphur ointment|.25|.05|.1|4|heal=8 itch=1|drug shape=small_box|For whatever you brought away from the tourist camp.
quinine|Quinine tablets|.45|.12|.05|4|heal=12 fever=1|drug shape=small_box|For the bottoms, where the mosquitoes hold office.
cough_syrup|Bottle of cough syrup|.35|.10|.2|4|heal=10 focus=-.05 dust=.5|drug|Cherry, tar and enough codeine to stop a choir.
cough_drops|Box of cough drops|.05|.01|.03|8|dust=.3|drug counter shape=small_box|Two bearded brothers on the box, and the smell of a deputy who sits up nights.
liniment|Horse liniment|.35|.10|.35|4|heal=12 stamina=.2 horse=.3|drug feed|For man or beast. The beast reads the label and leaves.
patent_tonic|Doctor Vance's Vegetable Tonic|1.00|.15|.4|4|heal=5 drunk=.2 focus=.1|drug|Cures catarrh, melancholy and sums under a dollar. Forty per cent of it is why.
smelling_salts|Smelling salts|.20|.05|.04|3|revive=.3|drug shape=small_box|Brings round a lady, a bank clerk, or a wheelman.
dust_mask|Gauze dust mask|.10|.02|.03|4|dust=2|drug shape=cloth|The Red Cross gives them out at the camp until they run out, which is by nine.
splint_set|Splints and strapping|.80|.20|.6|2|heal=20 limb=1 time=7|drug shape=roll|Two slats and a yard of webbing. Sets an arm so it can still hold a wheel.
suture_kit|Needles and gut|1.80|.60|.08|3|heal=35 wound=.5 bleed=1 time=10|drug shape=small_box|Curved needles, catgut and a bottle of something to bite on. The something is extra.
hot_water_bottle|Hot-water bottle|.59|.15|.4|1|rest=.1|drug shape=cloth|Red rubber. A sickbed in a car needs one and nobody ever thinks of it.
thermometer|Fever thermometer|.75|.25|.03|1|diagnose=1|drug shape=small_box|Finch reads it, shakes it down and says bronchitis.
serum|Pneumonia serum|18.00|7.00|.8|2|heal=100 fever=3 spoils=2|drug quiet shape=case|Horse serum, on ice, in a zinc box. Sixty tents and enough for eleven.
doctor_bag|Doctor's bag|14.00|5.00|3.2|1|heal=100 wound=1 bleed=1 uses=3 time=14|drug shape=case|Forceps, sutures, morphine, and somebody's initials. Enough for one bad day.
`);
