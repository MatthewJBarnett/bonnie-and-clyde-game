import {rows} from './_kit.js';
// Made by hand, at a place or anywhere. uses/makes: item=count. where: any | camp | stove | bench (a reloading bench or Tully's) | still. seconds of real time.
export default rows('recipe','recipe:',['id','name:text','uses:kv','makes:kv','where','seconds','desc:text'],`
molotov|Bottle and rag|coca_cola=1 kerosene=1|molotov=2|any|6|Two bottles of kerosene with a rag in each. Light the rag and throw it.
molotov_gas|Bottle and rag, from the tank|coca_cola=1 jerrycan=1|molotov=4|any|8|Four bottles of gasoline with a rag in each. Light the rag and throw it.
coffee|Pot of coffee|coffee_tin=1|coffee=7|stove|12|Seven cups from one tin, on any stove or fire.
bandages|Sheet torn up|dress_cloth=1|bandage_roll=8|any|10|Tear up some cotton cloth to make eight bandages.
bandage_iodine|Dressing made up|bandage_roll=2 whiskey=1|bandage=2|any|8|Clean a bandage with whiskey, and it works better.
sawed_off|Barrel taken down|shotgun=1 hacksaw=1|sawed_off=1 hacksaw=1|bench|20|Cut a shotgun short, so that it fits under a coat. This is illegal.
shells|Shells loaded|nails=1 blasting_cap=1|ammo_shell=1|bench|24|Shotgun shells filled with powder and nails.
charge|Bundled charge|dynamite=3 blasting_cap=1 fuse_coil=1|charge_bundle=1|any|14|Three sticks of dynamite tied together, strong enough for a vault.
moonshine_run|A run of corn|corn_bushel=2 sugar_sack=2 mash_yeast=1|moonshine=14|still|60|Make fourteen jars of whiskey from corn and sugar. You need a still.
hood|Hood|flour_sack=1|hood_flour=4 cornmeal=2|any|8|Cut two holes in a flour sack to hide your face.
hollow_loaf|Hollow loaf|bread_loaf=1 knife=1|bread_box=1 knife=1|any|10|Cut out the inside of a loaf, so that you can smuggle something small in it.
tacks|Board of nails|nails=2|tack_board=1|any|10|Put nails through a board and lay it on the road, to stop the police cars.
rabbit_stew|Stew|rabbits=1 canned_tomatoes=1|stew_pot=1|camp|30|A hot meal for the whole gang, cooked at the camp.
fish_fry|Fish fry|catfish=4 cornmeal=1 lard_pail=1|fish_fry=1|camp|30|Fried catfish for the whole gang, cooked at the camp.
picnic|Picnic made up|bread_loaf=1 cheese_wedge=1 summer_sausage=1|sandwich=6|any|12|Six sandwiches for the road.
`);
