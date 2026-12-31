// Small finds for people who go where nobody goes (storm drain, roofs, cellars, mine), and signs that answer what the players do. Placed by tools/worldgen/brands.py.
// The id says where a mark goes: find_<drain|roof|cellar|mine|wc|room|vault|barn>_...; two that share a name and end in _a and _b hang together, b under or after a. In a running joke "react_..." `at` is the kind of place: every bank, shop or stop gets its own count.
import {marks,running} from './_kit.js';
export default [...marks(`
find_drain_bank|chalk|a sewer man|dallas_bank|-|YOU ARE UNDER THE BANK. DIG UP|below the Merchants Bank
find_drain_low_a|paint|City Engineer|dallas|-|LOW ROOF AHEAD|-
find_drain_low_b|chalk|a taller man|dallas|-|OUCH|twenty feet on, at the height of a forehead
find_drain_river|paint|City Engineer|dallas|-|TO THE RIVER|with an arrow
find_drain_river_two|chalk|a sewer man|dallas|-|WHEN IT RAINS, FROM THE RIVER|with the same arrow turned around
find_drain_sing_a|chalk|a sewer man|dallas|-|WHOEVER SINGS DOWN HERE, PLEASE LEARN ANOTHER SONG|-
find_drain_sing_b|charcoal|whoever sings|dallas|-|I TAKE REQUESTS|-
find_drain_echo|chalk|unknown|dallas|-|SAY SOMETHING NICE. IT COMES BACK|in the junction chamber
find_drain_engineer|paint|City Engineer|dallas|-|INSPECTED 1911|-
find_drain_engineer_two|chalk|a rat catcher|dallas|-|BY A MAN WHO NEVER CAME DOWN HERE|under the inspection mark
find_drain_rat|chalk|a rat catcher|dallas|-|RATS 41. ME 6|-
find_drain_kild|chalk|Kildare|dallas|from=1933-09|KILDARE. THIS IS NOT THE SUBWAY|the hobo who goes the wrong way has gone under
find_drain_house|charcoal|unknown|dallas|-|SOMEBODY LIVES HERE. PLEASE WIPE YOUR FEET|beside a rolled blanket
find_roof_pigeon_a|paint|the management|dallas|-|NO PIGEONS ALLOWED|on a water tank, facing up
find_roof_pigeon_b|chalk|the janitor|dallas|-|THEY CAN'T READ, BOSS|-
find_roof_smoke_a|pencil|E.|dallas|-|E. HAS QUIT SMOKING|beside a great many ends
find_roof_smoke_b|pencil|E.'s wife|dallas|-|E.'S WIFE FOUND THE CIGARETTES|-
find_roof_tank|paint|the management|dallas|-|DRINKING WATER. DO NOT SWIM IN IT|-
find_roof_tank_two|chalk|the janitor|dallas|-|TOO LATE|-
find_roof_view|chalk|the janitor|dallas|-|NICE VIEW. FREE, UNTIL THE BOSS SEES THIS|-
find_roof_jump|paint|the management|joplin|-|DON'T JUMP TO THE NEXT ROOF. IT IS TOO FAR|-
find_roof_jump_two|chalk|somebody in a hurry|joplin|-|NO IT ISN'T|on the far side
find_roof_star|chalk|unknown|joplin|-|GOOD PLACE FOR A DATE. SHE LOOKED AT THE STARS. NOT AT ME|-
find_cellar_door|paint|the landlord|all_towns|-|THIS IS NOT A DOOR. IT IS A WALL|on a wall that is, in fact, a wall
find_cellar_empty|paint|the landlord|all_towns|before=1933-12-05|THIS CELLAR IS EMPTY. KEEP OUT. IT IS VERY EMPTY|-
find_cellar_peach|pencil|a housewife|all_towns|-|PEACHES 1929. DON'T EAT THEM NOW|-
find_cellar_fuse|pencil|the janitor|all_towns|-|IF THE FUSE SPARKS, IT IS WORKING|-
find_cellar_boiler|chalk|the janitor|all_towns|-|THE BOILER IS NAMED GERTRUDE. BE NICE TO HER|by the furnace
find_cellar_meter|pencil|the landlord|all_towns|-|DEAR METER MAN: SORRY ABOUT THE WIRES|-
find_cellar_flood|paint|the janitor|all_towns|-|IF YOUR FEET ARE WET, GO BACK UP|low down
find_cellar_coal|chalk|the coal man|all_towns|-|HE SAYS 2 TONS OF COAL. I SAY 1|-
find_mine_lamp|chalk|day shift|commerce_mine|-|LAST LAMP. AFTER THIS IT GETS DARK|-
find_mine_bird|chalk|night shift|commerce_mine|-|THE CANARY WANTS THE DAY OFF|-
find_mine_boss|chalk|night shift|commerce_mine|-|THE BOSS STANDS HERE AND WATCHES. THAT IS HIS JOB|-
find_mine_low|chalk|day shift|joplin_quarry|-|DUCK|-
find_wc_think_a|pencil|unknown|all_towns|-|THINK|-
find_wc_think_b|pencil|another hand|all_towns|-|I CAME IN HERE TO STOP|-
find_wc_hands|pencil|the management|all_towns|-|ONE TOWEL A WEEK. TODAY IS SATURDAY. SORRY|-
find_wc_poem|pencil|a traveling man|all_towns|-|I WROTE A POEM HERE. THEN I USED THE PAPER|-
find_wc_bank|scratched|a depositor|all_towns|-|THE ONLY SAFE PLACE TO MAKE A DEPOSIT|-
find_room_paper_a|pencil|a salesman|all_towns|-|CAN'T SLEEP. THE WALLPAPER HAS 412 ROSES|by the bed
find_room_paper_b|pencil|another salesman|all_towns|-|413. YOU MISSED ONE|-
find_room_bed|pencil|a guest|all_towns|-|THE BED HAS A LUMP. I NAMED HIM CARL|-
find_room_wait_a|pencil|a patient|all_towns|-|I HAVE WAITED FOR THE DOCTOR SINCE MARCH|-
find_room_wait_b|pencil|another patient|all_towns|-|MARCH OF WHAT YEAR?|-
find_vault_audit|pencil|the examiner|all_towns|-|I COUNTED THE MONEY. IT DID NOT TAKE LONG|-
find_vault_dust|chalk|a teller|all_towns|-|DUST: LOTS. MONEY: NONE|-
find_barn_horse|carved|a farm hand|all_towns|-|THE HORSE DID IT|-
find_barn_count|chalk|a farmer|all_towns|-|HENS 12. EGGS 0. FAT FOXES 1|-
`),...running(`
== react_bank | The Bank Learns | Every bank that is robbed changes the card at its own window.
[] window_card @ all_towns : YES, WE ARE OPEN. COME IN SLOWLY.
[deed=bank_robbery] window_card @ all_towns : WE WERE ROBBED. WE ARE STILL OPEN.
[deed=bank_robbery count=2] window_card @ all_towns : ROBBED TWICE. PLEASE TRY THE BANK ACROSS TOWN.
[deed=bank_robbery count=3] window_card @ all_towns : WE HAVE A NEW GUARD. HE IS NERVOUS. SO ARE WE.
[deed=bank_robbery count=5] window_card @ all_towns : TO SAVE TIME, THE MONEY IS ALREADY IN A BAG.

== react_shop | The Shop Learns | A card beside the till of every shop that can be robbed.
[] card @ all_towns : NO CREDIT. MR. PRUITT PAYS CASH, SO CAN YOU.
[deed=robbery] card @ all_towns : WE WERE ROBBED. THEY DID NOT TAKE THE CABBAGE. BUY CABBAGE.
[deed=robbery count=2] card @ all_towns : NO CASH IN THE DRAWER. JUST A VERY ANGRY CAT.
[deed=robbery count=4] card @ all_towns : ROBBERS, PLEASE TAKE A NUMBER.

== react_fire | After the Fire | What a burned shop paints on its own boards.
[] marks @ all_towns : (nothing)
[deed=arson] marks @ all_towns : FIRE SALE! EVERYTHING IS SLIGHTLY TOASTED.
[deed=arson count=2] marks @ all_towns : BURNED DOWN TWICE. PLEASE STOP.

== react_fame | They Slept Here | Cabins, cafes and filling stations discover the trade in famous guests, and then lose the taste for it.
[] board @ red_crown : CLEAN BEDS. QUIET PEOPLE.
[from=1933-04-20 deed=escape count=1] board @ red_crown : BONNIE AND CLYDE MAY HAVE SLEPT HERE.
[from=1933-04-20 deed=escape count=3] board @ red_crown : BONNIE AND CLYDE SLEPT HERE! SEE THE BED, 10c.
[from=1933-04-20 deed=escape count=6] board @ red_crown : BONNIE AND CLYDE SLEPT IN ALL OUR BEDS! BUY A PIECE OF PILLOW.
[from=1934-04-02] board @ red_crown : BEDS.

== react_lunch | They Ate Here | A lunch counter does the same, with pie.
[] window_card @ drive_diner : PIE.
[from=1933-04-20 deed=escape count=2] window_card @ drive_diner : BONNIE AND CLYDE ATE HERE. THEY DID NOT PAY.
[from=1933-04-20 deed=escape count=5] window_card @ drive_diner : TRY THE OUTLAWS' FAVORITE PIE. PLEASE PAY FOR YOURS.
[from=1934-04-02] window_card @ drive_diner : PIE.

== react_garage | Holes Filled | A body shop counts its blessings.
[] board @ commerce_garage : DENTS FIXED.
[deed=escape count=1] board @ commerce_garage : DENTS FIXED. BULLET HOLES TOO.
[deed=escape count=4] board @ commerce_garage : BULLET HOLES FIXED. NO QUESTIONS, 50c. QUESTIONS, FREE.
[from=1934-04-02] board @ commerce_garage : DENTS FIXED.

== react_ballot | The Precinct Reports | A chalk board outside the court house keeps the score of an election nobody can stand.
[before=1932-11-08] board @ dallas_court : VOTE TODAY. ONCE EACH, PLEASE.
[from=1932-11-08 before=1932-11-12] board @ dallas_court : WE ARE COUNTING THE VOTES. DO NOT HELP.
[from=1932-11-12 before=1933-03-04] board @ dallas_court : HE LOST. HE WANTS TO TALK ABOUT IT.
[from=1933-03-04 before=1934-03] board @ dallas_court : THE WINNERS HAVE FORGOTTEN WHAT THEY PROMISED.
[from=1934-03] board @ dallas_court : SAME MEN. NEW HATS. PLEASE VOTE.

== blue_eagle | The Blue Eagle | No joke: the sign of the National Recovery Administration, which hung in nearly every shop window from August 1933. Our own drawing, not the original (docs/HISTORY.md, "Things").
[] window_card @ all_towns : (nothing)
[from=1933-08] window_card @ all_towns : N.R.A. WE DO OUR PART.
[from=1934-05] window_card @ all_towns : N.R.A. WE DO OUR PART. (Faded by the sun. Only every second shop still has one.)
`)];
