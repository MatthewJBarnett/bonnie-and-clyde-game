// Small finds for people who go where nobody goes (storm drain, roofs, cellars, mine), and signs that answer what the players do. Placed by tools/worldgen/brands.py.
// The id says where a mark goes: find_<drain|roof|cellar|mine|wc|room|vault|barn>_...; two that share a name and end in _a and _b hang together, b under or after a. In a running joke "react_..." `at` is the kind of place: every bank, shop or stop gets its own count.
import {marks,running} from './_kit.js';
export default [...marks(`
find_drain_bank|chalk|a sewer man|dallas_bank|-|YOU ARE UNDER THE BANK. SO IS THE BANK|below the First Republic
find_drain_low_a|paint|City Engineer|dallas|-|LOW ROOF 20 FEET|-
find_drain_low_b|chalk|a taller man|dallas|-|YES|twenty feet on, at the height of a forehead
find_drain_river|paint|City Engineer|dallas|-|TO THE RIVER|with an arrow
find_drain_river_two|chalk|a sewer man|dallas|-|FROM THE RIVER, IN APRIL|with the same arrow turned round
find_drain_sing_a|chalk|a sewer man|dallas|-|WHOEVER SINGS DOWN HERE, LEARN THE SECOND VERSE|-
find_drain_sing_b|charcoal|whoever sings|dallas|-|THERE IS A SECOND VERSE?|-
find_drain_echo|chalk|unknown|dallas|-|SAY SOMETHING KIND. IT COMES BACK|in the junction chamber
find_drain_engineer|paint|City Engineer|dallas|-|INSPECTED 1911|-
find_drain_engineer_two|chalk|a rat catcher|dallas|-|FROM THE STREET|under the inspection mark
find_drain_rat|chalk|a rat catcher|dallas|-|RATS 41. ME 6|-
find_drain_kild|chalk|Kildare|dallas|from=1933-09|KILDARE. THIS IS NOT THE SUBWAY EITHER|the hobo who goes the wrong way has gone under
find_drain_house|charcoal|unknown|dallas|-|DRY SIDE. PLEASE SWEEP. SOMEBODY LIVES HERE|beside a rolled blanket
find_roof_pigeon_a|paint|the management|dallas|-|NO PIGEONS|on a water tank, facing up
find_roof_pigeon_b|chalk|the janitor|dallas|-|WHO TAUGHT THEM TO READ|-
find_roof_smoke_a|pencil|E.|dallas|-|E. HAS GIVEN UP SMOKING|beside a great many ends
find_roof_smoke_b|pencil|E.'s wife|dallas|-|E.'S WIFE HAS SEEN THE ROOF|-
find_roof_tank|paint|the management|dallas|-|DRINKING WATER. DO NOT BATHE|-
find_roof_tank_two|chalk|the janitor|dallas|-|HE MEANS THE THIRD FLOOR|-
find_roof_view|chalk|the janitor|dallas|-|THE VIEW IS 25c EXTRA. LEAVE IT IN THE PIPE|-
find_roof_jump|paint|the management|joplin|-|THE NEXT ROOF IS FURTHER THAN IT LOOKS|-
find_roof_jump_two|chalk|somebody in a hurry|joplin|-|CORRECT|on the far side
find_roof_star|chalk|unknown|joplin|-|GOOD FOR STARS. BAD FOR DATES. SHE LIKES STARS MORE|-
find_cellar_door|paint|the landlord|all_towns|-|THIS IS NOT A DOOR|on a wall that is, in fact, a wall
find_cellar_empty|paint|the landlord|all_towns|before=1933-12-05|THIS CELLAR IS EMPTY AND MUST BE KEPT LOCKED|-
find_cellar_peach|pencil|a housewife|all_towns|-|PEACHES 1929. A GOOD YEAR FOR PEACHES|-
find_cellar_fuse|pencil|the janitor|all_towns|-|THE FUSE THAT SPARKS IS THE GOOD ONE|-
find_cellar_boiler|chalk|the janitor|all_towns|-|HER NAME IS GERTRUDE. ASK HER NICELY|by the furnace
find_cellar_meter|pencil|the landlord|all_towns|-|METER MAN: WE KNOW|-
find_cellar_flood|paint|the janitor|all_towns|-|IF YOUR FEET ARE WET, TURN ROUND|low down
find_cellar_coal|chalk|the coal man|all_towns|-|2 TONS. I COUNTED. HE COUNTED. WE ARE NOT SPEAKING|-
find_mine_lamp|chalk|day shift|commerce_mine|-|LAST LAMP. AFTER THIS YOU ARE GUESSING|-
find_mine_bird|chalk|night shift|commerce_mine|-|THE CANARY HAS PUT IN FOR DAYS|-
find_mine_boss|chalk|night shift|commerce_mine|-|FOREMAN STANDS HERE. NOBODY KNOWS WHY|-
find_mine_low|chalk|day shift|joplin_quarry|-|BEND|-
find_wc_think_a|pencil|unknown|all_towns|-|THINK|-
find_wc_think_b|pencil|another hand|all_towns|-|I CAME IN HERE TO STOP|-
find_wc_hands|pencil|the management|all_towns|-|THE TOWEL IS WHERE IT WAS LAST WEEK. IT IS THE TOWEL|-
find_wc_poem|pencil|a traveling man|all_towns|-|HERE I SIT AND WRITE NO POEM. THE WIFE SAYS I NEVER GO DEEP ENOUGH|-
find_wc_bank|scratched|a depositor|all_towns|-|THE ONLY DEPOSIT I WAS SURE OF|-
find_room_paper_a|pencil|a salesman|all_towns|-|THIS WALL HAS 412 ROSES|by the bed
find_room_paper_b|pencil|another salesman|all_towns|-|413. YOU LAY ON THE OTHER SIDE|-
find_room_bed|pencil|a guest|all_towns|-|THE LUMP IS ON THE LEFT. WE HAVE AN UNDERSTANDING|-
find_room_wait_a|pencil|a patient|all_towns|-|CAME IN WITH A COUGH IN MARCH|-
find_room_wait_b|pencil|another patient|all_towns|-|WHICH MARCH|-
find_vault_audit|pencil|the examiner|all_towns|-|EXAMINED. FOUND WANTING. WANTING WHAT, IT DOES NOT SAY|-
find_vault_dust|chalk|a teller|all_towns|-|DUST: 1 INCH. MONEY: SEE DUST|-
find_barn_horse|carved|a farm hand|all_towns|-|THE HORSE WAS RIGHT|-
find_barn_count|chalk|a farmer|all_towns|-|HENS 12. EGGS 0. WEASELS ?|-
`),...running(`
== react_bank | The Bank Learns | Every bank that is robbed changes the card at its own window.
[] window_card @ all_towns : YES, WE ARE OPEN. WE CHECK EACH MORNING.
[deed=bank_robbery] window_card @ all_towns : OPEN. A LITTLE LIGHTER.
[deed=bank_robbery count=2] window_card @ all_towns : CLOSED DAILY FOR LUNCH, PRAYER AND YOU.
[deed=bank_robbery count=3] window_card @ all_towns : NEW GUARD. HIS NAME IS EARL. PLEASE ASK ABOUT HIS KNEE.
[deed=bank_robbery count=5] window_card @ all_towns : TO SAVE TIME, WE HAVE PUT IT IN A BAG.

== react_shop | The Shop Learns | A card beside the till of every shop that can be robbed.
[] card @ all_towns : IN GOD WE TRUST. MR. PRUITT PAYS CASH.
[deed=robbery] card @ all_towns : WE HAVE BEEN ROBBED. SPECIALS UNCHANGED.
[deed=robbery count=2] card @ all_towns : THE CASH IS KEPT ELSEWHERE. SO IS THE OWNER.
[deed=robbery count=4] card @ all_towns : ROBBERS WILL PLEASE TAKE A NUMBER.

== react_fire | After the Fire | What a burnt shop paints on its own boards.
[] marks @ all_towns : (nothing)
[deed=arson] marks @ all_towns : FIRE SALE. EVERYTHING MUST GO. MOST OF IT DID.
[deed=arson count=2] marks @ all_towns : WE ARE NOW CALLED THE PHOENIX. PLEASE STOP.

== react_fame | They Slept Here | Cabins, cafes and filling stations discover the trade in famous guests, and then lose the taste for it.
[] board @ red_crown : CLEAN BEDS. QUIET PEOPLE.
[deed=escape count=1] board @ red_crown : THEY MAY HAVE SLEPT HERE.
[deed=escape count=3] board @ red_crown : THEY SLEPT HERE. SEE THE BED, 10c.
[deed=escape count=6] board @ red_crown : THEY SLEPT IN ALL OUR BEDS. PIECES FOR SALE.
[from=1934-04-02] board @ red_crown : BEDS.

== react_lunch | They Ate Here | A lunch counter does the same, with pie.
[] window_card @ drive_diner : PIE.
[deed=escape count=2] window_card @ drive_diner : THEY ATE HERE. THEY LEFT A TIP. IT WAS OURS.
[deed=escape count=5] window_card @ drive_diner : PIE AS EATEN BY OUTLAWS. FORK NOT FOR SALE ANY MORE.
[from=1934-04-02] window_card @ drive_diner : PIE.

== react_garage | Holes Filled | A body shop counts its blessings.
[] board @ commerce_garage : DENTS.
[deed=escape count=1] board @ commerce_garage : DENTS. ALSO HOLES.
[deed=escape count=4] board @ commerce_garage : HOLES. ALSO DENTS. NO QUESTIONS, 50c. QUESTIONS, FREE.
[from=1934-04-02] board @ commerce_garage : DENTS.

== react_ballot | The Precinct Reports | A chalk board outside the court house keeps the score of an election nobody can stand.
[before=1932-11-08] board @ dallas_court : VOTE EARLY. THE LINE FOR OFTEN IS ROUND THE BACK.
[from=1932-11-08 before=1932-11-12] board @ dallas_court : COUNTING. PLEASE DO NOT HELP.
[from=1932-11-12 before=1933-03-04] board @ dallas_court : EVERYBODY WHO LOST WISHES TO SPEAK.
[from=1933-03-04 before=1934-03] board @ dallas_court : THE WINNERS ARE LOOKING INTO IT.
[from=1934-03] board @ dallas_court : SAME MEN. NEW HATS. VOTE.
`)];
