import {items} from './_kit.js';
// bleed: stops bleeding. wound: may close a gunshot wound (needs hands: a doctor's bag, a table, time). burn: helps a burn. time: seconds to use.
export default items('medical',`
bandage|Gauze and iodine|.60|.20|.15|8|heal=40 bleed=1 time=4|drug|Stops the bleeding and heals some of the wound. Always carry one.
bandage_roll|Roll of cotton bandage|.15|.04|.1|10|heal=16 bleed=1 time=4|drug shape=roll|Clean cotton. Stops the bleeding, but heals less than gauze and iodine.
sticking_plaster|Tin of sticking plaster|.10|.03|.05|6|heal=8 bleed=.5 time=2|drug shape=small_box|For small cuts and scratches.
salve|Burn salve|.90|.25|.1|8|heal=30 burn=1 time=4|drug shape=small_box|Cools a burn and helps it heal.
> 1933-06-11 | Cools a burn and helps it heal. Bonnie needs it for her leg.
petroleum_jelly|Jar of petroleum jelly|.10|.02|.15|6|heal=6 burn=.3 dust=1|drug shape=jar|Put it in your nose before a dust storm, and you will breathe in less dust.
boric_acid|Box of boric acid|.15|.04|.2|4|heal=8 burn=.3|drug|Mixed with water, it cleans sore eyes and small burns.
baking_soda|Box of baking soda|.08|.02|.45|4|heal=8 burn=.5|staple|For baking. Mixed with water, it also cools a burn.
laudanum|Bottle of laudanum|2.20|.80|.15|4|heal=75 focus=-.2 time=3 habit=1|drug quiet|A strong painkiller made with opium. It heals a lot, but it makes you slow, and you can get addicted.
aspirin|Tin of aspirin|.15|.04|.03|6|heal=10 focus=.05 time=2|drug shape=small_box|Twelve tablets against headache and light pain.
morphine_syrette|Morphine ampoule|3.50|1.40|.03|3|heal=60 focus=-.3 pain=1 habit=2 time=3|drug illegal shape=small_box|The strongest painkiller there is. It makes you very slow, and you get addicted quickly. Illegal.
sulphur_ointment|Sulphur ointment|.25|.05|.1|4|heal=8 itch=1|drug shape=small_box|Stops itching from fleas and lice.
quinine|Quinine tablets|.45|.12|.05|4|heal=12 fever=1|drug shape=small_box|Tablets against malaria, which mosquitoes carry in the swamps.
cough_syrup|Bottle of cough syrup|.35|.10|.2|4|heal=10 focus=-.05 dust=.5|drug|Stops a cough, and helps after a dust storm. It makes you a little sleepy.
cough_drops|Box of cough drops|.05|.01|.03|8|dust=.3|drug counter shape=small_box|Good for a throat that is sore from the dust.
liniment|Horse liniment|.35|.10|.35|4|heal=12 stamina=.2 horse=.3|drug feed|Rub it into sore muscles, and you can run longer. It works on horses too.
patent_tonic|Doctor Vance's Vegetable Tonic|1.00|.15|.4|4|heal=5 drunk=.2 focus=.1|drug|The label says that it cures everything. It is mostly alcohol.
smelling_salts|Smelling salts|.20|.05|.04|3|revive=.3|drug shape=small_box|Hold it under somebody's nose to wake them after they have fainted.
dust_mask|Gauze dust mask|.10|.02|.03|4|dust=2|drug shape=cloth|Keeps the dust out of your lungs. The Red Cross gives them away at the camp.
splint_set|Splints and strapping|.80|.20|.6|2|heal=20 limb=1 time=7|drug shape=roll|For a broken arm or leg.
suture_kit|Needles and gut|1.80|.60|.08|3|heal=35 wound=.5 bleed=1 time=10|drug shape=small_box|For sewing up a deep wound. It takes time, but it heals a lot.
hot_water_bottle|Hot-water bottle|.59|.15|.4|1|rest=.1|drug shape=cloth|Fill it with hot water. You recover faster when you rest with it.
thermometer|Fever thermometer|.75|.25|.03|1|diagnose=1|drug shape=small_box|Shows whether somebody has a fever.
serum|Pneumonia serum|18.00|7.00|.8|2|heal=100 fever=3 spoils=2|drug quiet shape=case|The only real medicine against pneumonia. Keep it on ice, or it spoils in two days.
doctor_bag|Doctor's bag|14.00|5.00|3.2|1|heal=100 wound=1 bleed=1 uses=3 time=14|drug shape=case|Everything a doctor needs, even for a gunshot wound. Enough for three treatments.
`);
