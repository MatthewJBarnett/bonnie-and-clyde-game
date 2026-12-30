import {rows} from './_kit.js';
// Made by hand, at a place or anywhere. uses/makes: item=count. where: any | camp | stove | bench (a reloading bench or Tully's) | still. seconds of real time.
export default rows('recipe','recipe:',['id','name:text','uses:kv','makes:kv','where','seconds','desc:text'],`
molotov|Bottle and rag|coca_cola=1 kerosene=1|molotov=2|any|6|A bottle, a gallon can and a strip of somebody's shirt. Two, with care.
molotov_gas|Bottle and rag, from the tank|coca_cola=1 jerrycan=1|molotov=4|any|8|It goes further than kerosene, in every sense.
coffee|Pot of coffee|coffee_tin=1|coffee=7|stove|12|Any fire, any can. Seven cups, or four of Granny's.
bandages|Sheet torn up|dress_cloth=1|bandage_roll=8|any|10|Boil it if there is time. There is never time.
bandage_iodine|Dressing made up|bandage_roll=2 whiskey=1|bandage=2|any|8|Rye on the wound. He says it is a waste of rye.
sawed_off|Barrel taken down|shotgun=1 hacksaw=1|sawed_off=1 hacksaw=1|bench|20|Eighteen inches is legal. This is not eighteen inches.
shells|Shells loaded|nails=1 blasting_cap=1|ammo_shell=1|bench|24|Black powder, tenpenny heads and optimism.
charge|Bundled charge|dynamite=3 blasting_cap=1 fuse_coil=1|charge_bundle=1|any|14|Three sticks, taped, one cap. Walk away. Do not run, running makes you look at it.
moonshine_run|A run of corn|corn_bushel=2 sugar_sack=2 mash_yeast=1|moonshine=14|still|60|Four days in the barrel, four hours on the fire. The first cup goes on the ground, for Earl.
hood|Hood|flour_sack=1|hood_flour=4 cornmeal=2|any|8|Two holes. Check them before the job, not on the steps.
hollow_loaf|Hollow loaf|bread_loaf=1 knife=1|bread_box=1 knife=1|any|10|Cut the bottom, not the top. Put the crumb back.
tacks|Board of nails|nails=2|tack_board=1|any|10|Face up, under a little dust, at the bend.
rabbit_stew|Stew|rabbits=1 canned_tomatoes=1|stew_pot=1|camp|30|Feeds the whole car. Buck says it wants onion. Buck always says it wants onion.
fish_fry|Fish fry|catfish=4 cornmeal=1 lard_pail=1|fish_fry=1|camp|30|By the water, in the dark, while somebody plays something. One of the good nights.
picnic|Picnic made up|bread_loaf=1 cheese_wedge=1 summer_sausage=1|sandwich=6|any|12|Bonnie wraps them in her own poems, first drafts.
`);
