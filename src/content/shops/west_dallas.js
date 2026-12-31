import {shops} from './_kit.js';
export default shops(`
barrow_station|safehouse|henry_barrow|6-22|-|1
$ Do you want the tank filled? You don't have to tell me where you're going.
+ coca_cola*12 candy_bar*8 cigarettes*6 jerrycan*4 motor_oil*8 tyre_kit*2 fan_belt*2 road_map*4
* fuel_gallon=.11 sleep_free wash_car=.40
! till=2-6 alarm=0 guards=0 customers=1 armed=0 hard=1 cooldown=60 severity=.5 fame=0 bounty=0 sympathy=-15 family=1
~ Eleven cents the gallon, the lowest on the map. Taking money out of this till is possible, and Cumie will put a plate in front of you anyway and say nothing at all.

parker_house|house|emma_parker|always|-|1
$ Have you seen my daughter Bonnie? Is she eating properly?
* mend_clothes=0 sleep_free wash_clothes=0

wd_camp|camp|lupe_ortega|always|-|1
$ Please walk around the clotheslines. That laundry is clean, and it belongs to a hotel.
+ tamales*6=.12 tin_cup*4
* wash_clothes=.20 sleep_free

west_dallas_store|grocery|nell_ortega|6-21|-|.95|15
$ If you can't pay today, I'll write it down and you can pay me later. Most people do.
+ canned_beans*20 dried_beans*14 cornmeal*10 flour_sack*8 lard_pail*6 sugar_sack*3 coffee_tin*6 bread_loaf*12 eggs_dozen*8 salt_pork*6 canned_tomatoes*10 apple*20 buttermilk*8 milk_quart*8 tamales*8 candy_bar*10 coca_cola*18 cigarettes*8 tobacco_sack*12 matches*14 soap_bar*10 candle*6 kerosene*5 bandage*4 petroleum_jelly*4 cough_syrup*2 flowers*4 groceries*5 sandwich*6 bandana*6 rope*2 baby_things*2 newspaper*8
< eggs_dozen,hen,peach_crate,crate_canned,corn_bushel 1 25
* cot_night=0 rumour
! till=4-13 alarm=0 guards=0 customers=3 armed=0 hard=1 cooldown=30 severity=1.2 fame=1 bounty=5 sympathy=-18
~ Credit: a player with opinion 20 or more may owe up to $15 here, no interest, no reminder. She writes it down in front of them. Paying it late costs nothing but the look.
~ The room behind the flour (cot_night) sleeps six and opens at opinion 40.

west_dallas_church|church|eli_greer|always|-|1
$ The chapel door has no lock. Anybody who needs a place to sleep may come in.
+ prayer_book*2=.25
* confession plate burial sleep_free
! office=2-6 alarm=0 guards=0 customers=1 armed=0 hard=1 cooldown=60 severity=1.2 fame=1 bounty=5 sympathy=-20
~ Four dollars, and he knows the name of every penny.

west_dallas_scrap|fence|tully_banks|7-22|-|.8
$ Do you have a car to sell? Bring it after dark, and I won't ask where you got it.
+ spare_plates*8 door_ford*3 windscreen*2 headlamp*4 tyre_retread*6 inner_tube*4 battery*2 carburettor*1 heads_aluminium*1 distributor*2 overload_springs*1 fuel_tank_extra*1 steel_plate_door*2 steel_plate_seat*2 gun_scabbard*2 siren*1 ignition_jumper*4 tow_chain*2 bolt_cutters*2 crowbar*2 cutting_torch*1 bank_sack*1 tuxedo_waiter*1 lineman_kit*1 hood_flour*4 blasting_cap*1 fuse_coil*2 dynamite*4 thompson_stick*1 vest*1 road_map_marked*2 still_small*1 scrap_iron*2
< part,scrap 1.1 140 hot
< explosive,still .9 60 hot
< tool,crate_tools,crate_tyres,crate_radios,crate_canned,crate_cloth,barrel_gasoline,cash_register,adding_machine .95 160 hot
* strip_car plates_fitted fit_part hide_compartment gun_shorten gun_browning lend_wreck bullet_holes=2.50 rumour
! till=10-30 office=40-90 alarm=0 mob=0 guards=1 customers=0 armed=1 hard=2 cooldown=21 severity=.4 fame=1 bounty=0 sympathy=-5 table=scrap items=1-3
~ The only fence who takes cars. Prices for each model: records car:<model>, field strip.
`);
