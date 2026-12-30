// People who are not in src/content/residents. All invented; nobody under 19. Format: _kit.js
// id|Name|preset|age|m/f|home|haunt|side|nerve greed conscience warmth pride patience talk|hands guns wheels charm|$|ambition|options
// options: job= place of honest work   crew= partners from the start   feel=id:points   love=  lost= a dead brother or sister   mouths= people to feed
//          has= things   tally= what is already done   day= arrives on that day of the game at the earliest   wing= may be the one who shot somebody's brother
import {persons} from './_kit.js';
export default persons(`
finch_tolbert|Finch Tolbert|drifter|24|m|home:dallas:south|dallas_station|crook|4 6 3 5 6 4 6|8 1 3 5|7|wheels|
# Can take a watch off a man who is asking him the time. Walks past the Commerce Street lot every evening, on the far side, so as not to look keen.

dutch_ambler|Dutch Ambler|gangster|38|m|home:dallas:west|dallas_speakeasy|crook|6 8 2 4 7 6 3|2 5 8 6|90|county|has=car feel=vernon_sayles:-20
# Sells what the law says nobody may drink. Keeps a map of the county with a pin for every back door, and dusts it.

lyman_ost|Lyman Ost|man_town|52|m|home:dallas:north|dallas_cafe|crook|5 5 4 4 4 9 1|9 1 3 3|60|safe_man|has=tools
# A clock repairer whose clocks are always ready a day early. Has opened thirty-one boxes and been in the paper for none of them.

ray_gandy|Ray Gandy|farmer|23|m|home:grapevine_store|grapevine_store|crook|7 6 3 4 9 2 8|2 5 6 4|11|headlines|crew=dale_gandy feel=dale_gandy:80
# Cuts the two of them out of the newspaper and keeps them in a cigar box. Practises the hat.

dale_gandy|Dale Gandy|farmer|20|m|home:grapevine_store|grapevine_store|crook|4 3 6 7 3 4 4|3 6 7 3|9|headlines|crew=ray_gandy feel=ray_gandy:75
# Better shot than his brother and would rather nobody knew. Said yes to this in a hayloft and has been meaning to bring it up since.

vernon_sayles|Deputy Vernon Sayles|deputy|41|m|home:joplin:east|joplin_saloon|law|5 9 2 3 7 6 4|2 6 5 6|140|badge|has=gun,car job=joplin_police
# Finds a bottle in every place that does not pay him and none in any place that does.

cass_wetherby|Cass Wetherby|man_town|49|m|shreveport_docks|shreveport_docks|fence|3 8 3 4 5 8 2|4 1 4 8|210|respectable|job=shreveport_fence has=tools
# Never asks where. Always asks how soon. Wants a shop where people come in by the front.

leona_marsh|Leona Marsh|woman_town|44|f|home:dallas:east|dallas_barber|crook|6 6 5 6 7 7 4|3 1 2 8|35|numbers|mouths=2
# Widow. Carries four hundred bets a day in her head, since a head cannot be found in a raid.

hollis_quade|Hollis Quade|gangster|34|m|home:joplin:west|joplin_saloon|crook|9 7 1 2 6 3 3|3 9 5 2|25|big_job|has=gun wing
# Came back from somewhere with money and no story. Sits facing the door and does not notice that he does.

birch_nolan|Birch Nolan|worker|29|m|home:joplin:south|commerce_garage|crook|5 5 4 5 5 5 5|4 2 9 4|18|garage_king|job=commerce_garage feel=hiram_stokes:30
# Fixes them by day for Mr. Stokes and moves them by night for himself. Mr. Stokes says he has never seen such an interest.

mavis_treadway|Mavis Treadway|woman_town|31|f|dallas_hotel|dallas_hotel|crook|6 7 3 4 7 6 5|5 1 4 9|48|west|
# Has been a widow four times, never married. Sells shares in a dry well to men who would be ashamed to tell the police.

otis_kell|Otis Kell|worker|36|m|home:west_dallas:south|west_dallas_store|crook|5 4 5 6 5 4 4|3 5 5 3|4|straight|tally=straight:3 mouths=1
# Four years for a grocery. Out since the winter. Has a room, a shovel, and two old friends who keep asking him to supper.

ned_carrow|Ned Carrow|gangster|42|m|kilgore_saloon|kilgore_saloon|crook|7 8 2 3 5 3 6|3 6 4 6|55|flash|has=gun wing feel=dutch_ambler:-10
# Cards, mostly. When the cards go wrong he goes for a walk, and somebody else is short.

tess_rowan|Tess Rowan|woman_town|27|f|home:joplin:south|joplin_saloon|crook|8 6 4 4 6 5 2|4 6 9 5|22|west|crew=hollis_quade feel=hollis_quade:15
# Drives. Does not go in, does not ask, has never once been late. Is saving for somewhere with a sea.

amos_dray|Amos Dray|hobo|58|m|hoover_camp|dallas_market|crook|3 3 5 6 2 7 7|7 1 2 5|2|quiet_end|tally=mended:1
# The oldest pickpocket in Texas. His hands have started to shake, and he has told the young ones it is a technique.

willa_strand|Willa Strand|woman_town|35|f|boise_hotel|boise_store|crook|6 5 5 5 6 6 3|7 3 5 5|9|west|has=tools feel=silas_crane:-60
# Used to own the farm that the bank's calendar has a picture of. Has been learning about locks, out of a library book.

// ---- they come later, when there is room
pike_lomax|Pike Lomax|gangster|33|m|joplin_station|joplin_saloon|crook|8 8 1 2 7 2 7|2 8 6 4|30|big_job|has=gun day=18 wing
# Got off the evening train with one bag, and it clanked.

jude_farrow|Jude Farrow|drifter|26|m|dallas_station|dallas_station|crook|5 6 4 5 6 3 6|7 2 5 6|3|wheels|day=26
# Was a bank clerk. The bank went first.

corinne_vail|Corinne Vail|woman_town|39|f|dallas_hotel|dallas_hotel|crook|6 8 2 3 8 7 2|3 2 4 9|120|respectable|day=35
# Three trunks and four names. Only the trunks match.

walt_ruddock|Walt Ruddock|worker|45|m|kilgore_field|kilgore_saloon|crook|6 6 4 4 5 5 4|3 6 6 3|14|county|has=car day=44
# Hauled pipe until there was no pipe. A truck does not care what is in it.

silvan_teach|Silvan Teach|man_town|47|m|home:joplin:north|platte_doctor|crook|4 6 4 3 5 8 1|9 1 3 4|40|safe_man|has=tools day=52
# Installed half the safes in Missouri. The company let him go, and kept his drawings. He had kept his too.

roy_sample|Roy Sample|farmer|28|m|boise_hotel|boise_store|crook|6 5 5 5 6 3 5|2 6 7 3|5|big_job|day=60 has=car
# His father shook hands on a loan. Roy was holding the hat.

belle_crane_ott|Belle Ott|woman_town|50|f|juke_joint|juke_joint|crook|5 6 5 6 5 7 5|3 2 3 8|28|numbers|day=70
# Has run a boarding house, a laundry and a raffle, and says it was always the raffle.

cal_weems|Cal Weems|drifter|31|m|gibsland_store|gibsland_cafe|crook|7 6 3 4 6 3 5|4 6 7 4|6|garage_king|day=80
# Asks how a car runs before he asks how you are.

// ---- people who keep the law, so far
arthur_bligh|Arthur Bligh|worker|34|m|home:dallas:south|dallas_market|citizen|4 4 7 6 5 7 4|3 2 5 5|31|shopkeeper|job=dallas_market tally=mended:1
# Has priced every fitting of a shop he does not have. Can tell you what the bell costs.

hetty_lowe|Hetty Lowe|waitress|26|f|home:dallas:west|dallas_cafe|citizen|5 4 6 7 5 6 6|2 1 3 7|22|typist|job=dallas_cafe
# Takes the orders in shorthand. The cook has complained to the owner, in writing, which she typed for him.

tom_garrity|Tom Garrity|worker|28|m|home:dallas:south|dallas_market|citizen|5 3 7 7 4 4 3|3 3 6 4|16|sweetheart|job=dallas_station love=hetty_lowe feel=hetty_lowe:55
# Unloads the night freight. Has a speech, and has given it to several horses.

edwin_pryor|Edwin Pryor|man_town|33|m|home:dallas:north|dallas_cafe|citizen|4 5 6 5 7 5 6|2 1 4 6|58|sweetheart|job=dallas_bank love=hetty_lowe feel=hetty_lowe:45
# Second teller. Brings his own spoon. Leaves a nickel under the saucer and a remark on top of it.

cora_gaines|Cora Gaines|woman_town|37|f|home:west_dallas:north|west_dallas_church|citizen|5 2 8 8 5 7 5|3 1 2 7|12|choir|job=west_dallas_store tally=singers:1
# Alto. Has lost two altos to California this spring, and blames the oranges.

lucas_harmon|Lucas Harmon|farmer|30|m|home:joplin:south|joplin_saloon|citizen|7 2 6 5 5 6 2|3 6 5 3|26|brother|job=commerce_mine lost=Wiley_Harmon
# His brother Wiley was shot on the Commerce road for a pay envelope with eleven dollars in it. There was no trial. There was hardly an inquest.

ruth_ensley|Ruth Ensley|woman_town|42|f|home:dallas:north|dallas_court|citizen|6 3 8 6 7 7 4|2 1 4 8|70|office|job=dallas_court tally=votes:6
# Files the county's papers and has read them. That was their mistake.

chester_boll|Chester Boll|banker|51|m|home:dallas:east|dallas_hotel|citizen|4 8 3 4 8 5 8|1 1 4 8|190|office|job=dallas_court tally=votes:14
# Has been about to do something for the river road since 1926.

ike_dobbs|Ike Dobbs|farmer|39|m|home:gibsland:north|gibsland_store|citizen|6 3 7 5 6 6 5|2 6 4 5|20|watch|job=gibsland_store
# Lost six hens and a night's sleep in the same week. The hens he could have stood.

alice_penrose|Alice Penrose|woman_town|29|f|home:joplin:north|platte_doctor|citizen|6 4 7 5 7 5 7|2 1 4 6|15|column_man|job=platte_doctor
# Has written forty-one letters to the editor. Nine were printed. She can recite the other thirty-two.

ben_talley|Ben Talley|farmer|35|m|relief_camp|relief_camp|citizen|5 3 7 7 5 5 3|3 5 6 4|3|west|mouths=3
# Has the wagon, the road map, the wife and the two girls. Is short one car.

nan_talley|Nan Talley|woman_town|33|f|relief_camp|relief_camp|citizen|6 2 7 8 6 6 4|4 1 3 5|2|keep_house|mouths=1 feel=ben_talley:85
# Married to Ben. Does the sums again every night in case they come out different.

grady_fenn|Grady Fenn|worker|40|m|home:west_dallas:east|west_dallas_store|citizen|5 4 5 5 6 3 5|4 4 5 4|1|keep_house|mouths=3
# Laid off from the cement works in February. Goes out every morning at the same time with the lunch pail, so the street will not know.

lottie_gray|Lottie Gray|woman_town|24|f|home:gibsland:east|gibsland_church|citizen|5 3 6 6 5 5 6|3 1 4 7|8|west|job=gibsland_cafe
# Has a postcard of the Pacific over the sink. It was sent to somebody else.

simon_ackley|Simon Ackley|man_town|56|m|home:boise_city:north|boise_store|citizen|3 3 8 6 4 8 3|5 1 3 4|18|settle_up|job=kansas_grain
# Signed for a neighbour's loan. The neighbour is in Oregon.

frieda_moss|Frieda Moss|woman_town|48|f|home:joplin:west|joplin_station|citizen|6 2 8 8 4 7 5|3 1 2 6|14|feed_street|job=joplin_station
# Sells coffee on the platform. Nobody has ever seen her take money from a man who counted it first.

russ_hadden|Russ Hadden|worker|32|m|kilgore_field|kilgore_saloon|citizen|6 6 5 4 6 2 5|3 5 6 4|27|shopkeeper|job=kilgore_field
# Earns twice what Arthur Bligh earns and has a third of it by Monday. The cards at the Boomtown are very friendly.

mercy_oakes|Mercy Oakes|woman_town|53|f|home:west_dallas:west|west_dallas_church|citizen|7 2 8 7 6 7 6|2 2 2 7|17|watch|job=west_dallas_church tally=watchmen:1
# Says good evening to everybody on Eagle Ford Road after dark, by name. It is remarkable how many turn round and go home.
`);
