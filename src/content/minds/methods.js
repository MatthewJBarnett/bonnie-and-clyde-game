// Everything somebody can decide to do. Format and meaning: _kit.js; how they are weighed: docs/MINDS.md.
// who: all, honest (nobody with a badge or a record would), crook (has crossed the line, or is about to), law, fence, or a tag of the person's ambition
// at: work home haunt town, types of locations.json, or target:<types> = the place this person has looked over
// gap = hours before they do it again; they work or rest in between.   risk = chance that one go ends badly, bad = how badly (40 a beating or a night in the cells, 160 years, 320 a coffin), wrong 0..3 = what a conscience thinks of it, low = hurts the proud
import {methods} from './_kit.js';
export default methods(`
// ---- money
work|cash:1|job|work|9 day|170-270||look=work
odd_jobs|cash:1|all|market,train_station,mill,camp|8 day|60-190||low=.5 look=carry
soup_line|cash:1|all|church,camp|3 day|60-90||low=2 look=stand
borrow|cash:1|all|haunt|2 evening|500-1600||low=1.2 do=borrow look=talk times=1 gap=480
dice|cash:1|gambler|speakeasy,dancehall|4 evening|100-1500||do=dice wrong=.4 look=drink gap=30
pick_pockets|cash:1|crook|train_station,market,theatre,racetrack,dancehall|5 day|120-900||risk=.045 bad=40 wrong=.9 skill=hands do=lift look=loiter gap=20
con_game|cash:1|crook|hotel,train_station,bathhouse|7 day|400-3800||risk=.06 bad=90 wrong=1.1 skill=charm min=.55 do=con look=talk gap=60
strip_car|cash:1|crook|fence|5 night|1100-2900||risk=.1 bad=110 wrong=1.2 skill=wheels min=.35 do=strip look=wrench gap=90
burgle|cash:1|crook|target:store,cafe,gunsmith,clothing|4 night|25-45|have:tools case:store|risk=.075 bad=75 wrong=1.2 skill=hands do=rob look=sneak gap=84
stick_up|cash:1|crook|target:store,cafe,garage|2 evening|45-70|have:gun case:store|risk=.12 bad=115 wrong=1.7 skill=guns do=rob look=rob gap=110
crack_safe|cash:1|crook|target:jewelry,hotel,mill,speakeasy|6 night|30-50|have:tools case:safe|risk=.06 bad=150 wrong=1.3 skill=hands min=.6 do=rob look=sneak gap=260
rob_bank|cash:1|crook|target:bank|3 day|14-30|have:gun have:car crew:2 case:bank|risk=.2 bad=300 wrong=2.2 skill=guns do=rob look=rob crew gap=300
hijack|cash:1|crook|roadside,bridge|5 night|7000-19000|have:gun have:car crew:2|risk=.16 bad=240 wrong=1.4 skill=guns do=hijack look=rob crew gap=260
run_corn|cash:1|crook|speakeasy,docks|6 night|800-2100|have:car|risk=.05 bad=90 wrong=.6 skill=wheels do=lift look=drive gap=44
sell_corn|cash:1|corn|speakeasy,cafe|7 evening|250-330|have:truck tally:route:1|risk=.035 bad=100 wrong=.6 skill=wheels do=route look=carry
collect_slips|cash:1|numbers|barber,market,cafe|6 day|90-130|tally:runners:1|risk=.03 bad=60 wrong=.5 skill=charm do=book look=count
envelope|cash:1|law|speakeasy|2 evening|400-1100||risk=.03 bad=90 wrong=1.1 do=envelope look=talk gap=60
trade_goods|cash:1|fence|work|8 day|180-420||risk=.015 bad=60 wrong=.6 skill=charm do=trade look=count
// ---- things
buy_gun|have:gun|crook|gunsmith,fence|1 day|1|cash:1800|cost=1800 do=buy look=buy
buy_tools|have:tools|crook|store,garage|1 day|1|cash:900|cost=900 do=buy look=buy
buy_old_car|have:car|all|fence,garage|2 day|1|cash:3800|cost=3800 do=buy look=buy
buy_car|have:motor|all|garage|3 day|1|cash:16500|cost=16500 do=buy look=buy
steal_car|have:car|crook|theatre,hotel,dancehall|2 night|1||risk=.09 bad=110 wrong=1.2 skill=wheels do=steal look=sneak
buy_truck|have:truck|all|garage|3 day|1|cash:21000|cost=21000 do=buy look=buy
buy_still|have:still|crook|fence,mill|3 day|1|cash:4000|cost=4000 do=buy look=buy
buy_ring|have:ring|all|jewelry,fence|1 day|1|cash:2200|cost=2200 do=buy look=buy
rent_stall|have:stall|all|market,store|3 day|1|cash:9000|cost=9000 do=buy look=buy
sign_lease|have:store|all|courthouse,bank|3 day|1|cash:26000|cost=26000 do=buy look=buy
// ---- knowing
look_over|case:store|crook|scout:store,cafe,garage,gunsmith,clothing|3 day|1||risk=.01 bad=10 do=scout look=watch gap=20
look_over_safe|case:safe|crook|scout:jewelry,hotel,mill,speakeasy|4 day|1||risk=.01 bad=10 do=scout look=watch
look_over_bank|case:bank|crook|scout:bank|4 day|1||risk=.02 bad=10 do=scout look=watch
// ---- people
find_partner|crew:2|crook|haunt|3 evening|1||risk=.01 bad=20 do=recruit look=talk gap=44
lie_low|cool:1|all|home|20 any|1||do=hide look=hide
out_of_town|cool:1|crook|away|30 any|1|cash:600|cost=600 do=hide look=travel
// ---- ambitions, step by step
call_on|tally:court|all|love|3 evening|1||do=court look=court cost=40 gap=62
hire_runner|tally:runners|numbers|haunt|3 day|1|cash:300|cost=300 do=person look=talk gap=60
take_bets|tally:book|numbers|barber,market,cafe|6 day|1|tally:runners:1|risk=.02 bad=60 wrong=.4 do=book look=count gap=20
find_customer|tally:route|corn|speakeasy,cafe,store,hotel|4 day|1||risk=.02 bad=40 wrong=.4 skill=charm do=person look=talk gap=50
take_envelope|tally:envelopes|law|speakeasy|2 evening|1||risk=.03 bad=90 wrong=1 do=envelope look=talk gap=60
open_a_safe|tally:safes|crook|target:jewelry,hotel,mill,speakeasy|6 night|1|have:tools case:safe|risk=.06 bad=150 wrong=1.2 skill=hands min=.6 do=rob look=sneak gap=260
hold_up|tally:stickups|crook|target:store,cafe,garage|2 evening|1|have:gun case:store|risk=.12 bad=115 wrong=1.5 skill=guns do=rob look=rob gap=110
take_a_bank|tally:banks|crook|target:bank|3 day|1|have:gun have:car crew:2 case:bank|risk=.2 bad=300 wrong=2 skill=guns do=rob look=rob crew gap=300
write_to_paper|tally:ink|crook|newspaper,train_station|2 day|1|tally:stickups:1|risk=.03 bad=60 do=ink look=write gap=120
take_car|tally:cars|crook|theatre,hotel,dancehall,train_station|3 night|1||risk=.075 bad=110 wrong=1.1 skill=wheels do=strip look=sneak gap=96
ask_singer|tally:singers|all|church,market,cafe|3 day|1||do=person look=talk skill=charm gap=50
practise|tally:practice|all|church|3 evening|1||do=gain look=sing gap=60
shake_hands|tally:votes|all|market,church,train_station,cafe|4 day|2-6||do=votes look=talk skill=charm gap=44
free_supper|tally:votes|all|church,dancehall|4 evening|8-18|cash:900|cost=900 do=votes look=talk skill=charm gap=96
ask_about|tally:clue|all|speakeasy,cafe,barber,market|3 evening|1||risk=.02 bad=40 do=clue look=talk gap=62
ask_neighbour|tally:watchmen|all|store,church,barber|3 day|1||do=person look=talk skill=charm gap=50
walk_beat|tally:patrol|all|town|5 night|1||risk=.02 bad=60 do=patrol look=patrol gap=44
write_piece|tally:column|all|newspaper|5 day|1||do=column look=write gap=62
lesson|tally:lesson|all|haunt|3 evening|1|cash:50|cost=50 do=gain look=write tale=lesson gap=44
honest_day|tally:straight|all|mill,market,train_station,garage|9 day|1||low=.4 do=straight look=carry
give_plate|tally:fed|all|camp,church|3 day|1|cash:120|cost=120 do=feed look=carry gap=62
mend|tally:mended|all|home|5 day|1|cash:200|cost=200 do=gain look=wrench gap=62
leave_for_good|gone|all|home|4 day|1|cash:12000|do=leave look=travel
send_money|tally:sent|all|train_station,store|1 day|1|cash:1500|cost=1500 do=gain look=write tale=sent gap=120
train_horse|tally:trained|all|racetrack,ranch|5 day|1|cash:250|cost=250 do=gain look=carry tale=trained gap=62
run_race|tally:races|all|racetrack|5 day|900-3800|tally:trained:3|do=contest skill=wheels look=watch tale=race gap=160
rehearse|tally:rehearsed|all|dancehall,speakeasy|3 evening|1||do=gain look=dance tale=rehearsed gap=62
marathon|tally:marathon|all|dancehall|30 evening|4000-9000|tally:rehearsed:4|do=contest skill=charm look=dance tale=marathon gap=300
buy_land|have:land|all|courthouse,bank|3 day|1|cash:42000|cost=42000 do=buy look=buy
// ---- later chapters
nail_boards|tally:boards|all|home|6 day|1|cash:500|cost=500 look=wrench tale=boards gap=90
stitch|tally:stitched|all|home|3 evening|1|cash:150|cost=150 look=write tale=stitched gap=140
dig_garden|tally:dug|all|home|4 day|1|cash:60|cost=60 look=carry tale=dug gap=110
keep_bees|tally:hives|all|home|3 day|1|cash:200|cost=200 look=wrench tale=hives gap=160
cut_letters|tally:letters_cut|all|church|3 day|1|cash:900|cost=900 look=talk tale=letters_cut gap=140
see_clerk|tally:papers|all|courthouse,bank|3 day|1|cash:300|cost=300 look=write tale=papers gap=150
ask_room|tally:asked_for|all|away|8 day|1|cash:200|cost=200 look=talk tale=asked_for gap=120
go_see|tally:postcards|all|train_station|6 day|1|cash:500|cost=500 look=travel tale=postcards gap=160
write_pages|tally:pages|all|home|4 evening|1||look=write tale=pages gap=120
teach|tally:taught|all|haunt|4 day|1||look=talk tale=taught gap=130
study|tally:coupons|all|home|3 evening|1|cash:180|cost=180 look=write tale=coupons gap=120
visit_jail|tally:visits|all|police,prison|3 day|1|cash:200|cost=200 look=talk tale=visits gap=170
hold_class|tally:pupils|all|church|3 evening|1||do=person look=write skill=charm tale=pupils gap=120
find_player|tally:players|all|dancehall,speakeasy,barber|3 evening|1||do=person look=talk skill=charm tale=players gap=110
rehearse_tune|tally:numbers|all|dancehall,speakeasy|4 evening|1||look=sing tale=numbers gap=110
sing_on_air|tally:broadcasts|all|radio|6 night|100-900|tally:numbers:3|do=contest skill=charm look=sing tale=broadcast gap=300
take_picture|tally:plates|all|market,train_station,church|4 day|1|cash:350|cost=350 look=watch tale=plates gap=120
collect_dimes|tally:subscribers|all|market,church,store|4 day|1||do=person look=talk skill=charm tale=subscribers gap=110
bake|tally:pies|all|home|3 day|1|cash:90|cost=90 look=work tale=pies gap=130
enter_pie|tally:ribbon|all|racetrack|5 day|300-900|tally:pies:3|do=contest skill=charm look=watch tale=ribbon gap=700
sign_member|tally:members|all|store,market,church|4 day|1||do=person look=talk skill=charm tale=members gap=110
night_shift|tally:shifts|all|mill,quarry|9 night|1||do=shift look=carry tale=shifts gap=100
do_favour|tally:favours|crook|haunt|3 evening|1|cash:700|cost=700 do=person wrong=.6 look=talk skill=charm tale=favours gap=130
draw_plan|tally:drawings|crook|hotel,jewelry|4 day|1||risk=.01 bad=10 look=watch tale=drawings gap=150
cross_river|tally:crossings|crook|docks|7 night|1|have:car|risk=.05 bad=110 wrong=.8 do=lift skill=wheels look=carry tale=crossings gap=170
print_notes|tally:proofs|crook|newspaper|6 night|1|cash:600|cost=600 risk=.04 bad=140 wrong=1.2 skill=hands look=write tale=proofs gap=150
pass_notes|cash:1|forger|market,store,dancehall|4 day|800-2600|tally:proofs:3|risk=.06 bad=140 wrong=1.2 skill=charm do=con look=buy gap=70
tell_story|tally:stories|all|haunt|3 evening|1|cash:100|cost=100 look=talk tale=stories gap=120
// ---- things that come up: somebody to pay back, warn, sell, rob
talk_it_out|even|all|who|2 evening|1||low=1.5 do=peace look=talk
beat_him|even|all|who|1 evening|1||risk=.22 bad=60 wrong=1.2 skill=guns do=beat look=fight
tell_the_law|even|all|police|2 day|1||low=.8 do=inform look=phone
shoot_him|even|killer|who|1 evening|1|have:gun|risk=.3 bad=300 wrong=2.6 skill=guns do=shoot look=fight
sell_him|sold|all|police|1 day|1||wrong=.8 do=inform look=phone
hold_him_up|took|crook|who|1 night|1|have:gun|risk=.2 bad=170 wrong=1.4 skill=guns do=ambush look=rob
warn_him|warned|all|who|1 any|1||do=warn look=talk
pay_back|paid|all|who|1 evening|1||do=repay look=count
`);
