// People who are not in src/content/residents. All invented; nobody under 19. Format: _kit.js
// id|Name|preset|age|m/f|home|haunt|side|nerve greed conscience warmth pride patience talk|hands guns wheels charm|$|ambition|options
// options: job= place of honest work   crew= partners from the start   feel=id:points   love=  lost= a dead brother or sister   mouths= people to feed
//          has= things   tally= what is already done   day= arrives on that day of the game at the earliest   wing= may be the one who shot somebody's brother
import {persons} from './_kit.js';
export default persons(`
finch_tolbert|Finch Tolbert|drifter|24|m|home:dallas:south|dallas_station|crook|4 6 3 5 6 4 6|8 1 3 5|7|wheels|
# A pickpocket. He stops at the car lot on Commerce Street every evening to look at a blue car that he wants to buy.

dutch_ambler|Dutch Ambler|gangster|38|m|home:dallas:west|dallas_speakeasy|crook|6 8 2 4 7 6 3|2 5 8 6|90|county|has=car feel=vernon_sayles:-20
# A bootlegger. He keeps a map of the county that shows every bar he sells whiskey to.

lyman_ost|Lyman Ost|man_town|52|m|home:dallas:north|dallas_cafe|crook|5 5 4 4 4 9 1|9 1 3 3|60|safe_man|has=tools
# A clock repairer who also opens safes at night. He has opened thirty-one and has never been caught.

ray_gandy|Ray Gandy|farmer|23|m|grapevine_store|grapevine_store|crook|7 6 3 4 9 2 8|2 5 6 4|11|headlines|crew=dale_gandy feel=dale_gandy:80
# He collects newspaper stories about Bonnie and Clyde in a cigar box and wants to be as famous as they are.

dale_gandy|Dale Gandy|farmer|20|m|grapevine_store|grapevine_store|crook|4 3 6 7 3 4 4|3 6 7 3|9|headlines|crew=ray_gandy feel=ray_gandy:75
# Ray's younger brother and the better shot. He promised to rob stores with Ray and now regrets it.

vernon_sayles|Deputy Vernon Sayles|deputy|41|m|home:joplin:east|joplin_saloon|law|5 9 2 3 7 6 4|2 6 5 6|140|badge|has=gun,car job=joplin_police
# A corrupt deputy. The bars that sell whiskey pay him, and he raids the ones that do not.

cass_wetherby|Cass Wetherby|man_town|49|m|shreveport_docks|shreveport_docks|fence|3 8 3 4 5 8 2|4 1 4 8|210|respectable|job=shreveport_fence has=tools
# He buys and sells stolen goods. He wants to own an honest shop on a good street.

leona_marsh|Leona Marsh|woman_town|44|f|home:dallas:east|dallas_barber|crook|6 6 5 6 7 7 4|3 1 2 8|35|numbers|mouths=2
# A widow who runs an illegal numbers lottery. She remembers four hundred bets a day, so that the police never find anything in writing.

hollis_quade|Hollis Quade|gangster|34|m|home:joplin:west|joplin_saloon|crook|9 7 1 2 6 3 3|3 9 5 2|25|big_job|has=gun wing
# A gunman. He came back to Joplin with a lot of money and does not say where he got it.

birch_nolan|Birch Nolan|worker|29|m|home:joplin:south|commerce_garage|crook|5 5 4 5 5 5 5|4 2 9 4|18|garage_king|job=commerce_garage feel=hiram_stokes:30
# He repairs cars for Mr. Stokes by day and steals them by night. Mr. Stokes does not know.

mavis_treadway|Mavis Treadway|woman_town|31|f|dallas_hotel|dallas_hotel|crook|6 7 3 4 7 6 5|5 1 4 9|48|west|
# She pretends to be a rich widow and sells shares in an oil well that does not exist.

otis_kell|Otis Kell|worker|36|m|home:west_dallas:south|west_dallas_store|crook|5 4 5 6 5 4 4|3 5 5 3|4|straight|tally=straight:3 mouths=1
# He spent four years in prison for robbing a grocery and came out this winter. Two old friends want him to steal with them again.

ned_carrow|Ned Carrow|gangster|42|m|kilgore_saloon|kilgore_saloon|crook|7 8 2 3 5 3 6|3 6 4 6|55|flash|has=gun wing feel=dutch_ambler:-10
# A card player. When he loses at cards, he robs somebody on the way home.

tess_rowan|Tess Rowan|woman_town|27|f|home:joplin:south|joplin_saloon|crook|8 6 4 4 6 5 2|4 6 9 5|22|west|crew=hollis_quade feel=hollis_quade:15
# She drives the getaway car for robbers and is always on time. She is saving to move to California.

amos_dray|Amos Dray|hobo|58|m|hoover_camp|dallas_market|crook|3 3 5 6 2 7 7|7 1 2 5|2|quiet_end|tally=mended:1
# The oldest pickpocket in Texas. His hands have begun to shake, so he wants to stop.

willa_strand|Willa Strand|woman_town|35|f|boise_hotel|boise_store|crook|6 5 4 5 6 6 3|7 3 5 5|9|homestead|has=tools feel=silas_crane:-60
# The bank took her farm and put a picture of it on its calendar. She is learning to open safes from a library book, so that she can buy the farm back.

// ---- they come later, when there is room
pike_lomax|Pike Lomax|gangster|33|m|joplin_station|joplin_saloon|crook|8 8 1 2 7 2 7|2 8 6 4|30|big_job|has=gun day=18 wing
# A bank robber. He came to Joplin by train with one bag, and there are guns in it.

jude_farrow|Jude Farrow|drifter|26|m|dallas_station|dallas_station|crook|5 6 4 5 6 3 6|7 2 5 6|3|wheels|day=26
# He was a bank clerk until his bank failed. Now he steals.

corinne_vail|Corinne Vail|woman_town|39|f|dallas_hotel|dallas_hotel|crook|6 8 2 3 8 7 2|3 2 4 9|120|respectable|day=35
# She sells stolen jewelry and travels under four different names.

walt_ruddock|Walt Ruddock|worker|45|m|kilgore_field|kilgore_saloon|crook|6 6 4 4 5 5 4|3 6 6 3|14|county|has=car day=44
# He hauled pipe for the oil company until he lost the job. Now he hauls whiskey.

silvan_teach|Silvan Teach|man_town|47|m|home:joplin:north|platte_doctor|crook|4 6 4 3 5 8 1|9 1 3 4|40|safe_man|has=tools day=52
# He used to install safes for a company in Missouri. When they dismissed him, he kept copies of the drawings.

roy_sample|Roy Sample|farmer|28|m|boise_hotel|boise_store|crook|6 5 5 5 6 3 5|2 6 7 3|5|big_job|day=60 has=car
# The bank took his father's farm. He wants to rob the bank for it.

belle_ott|Belle Ott|woman_town|50|f|juke_joint|juke_joint|crook|5 6 5 6 5 7 5|3 2 3 8|28|numbers|day=70
# She has run a boarding house and a laundry. Now she runs an illegal lottery.

cal_weems|Cal Weems|drifter|31|m|gibsland_store|gibsland_cafe|crook|7 6 3 4 6 3 5|4 6 7 4|6|garage_king|day=80
# He steals cars and wants to own a garage.

// ---- people who keep the law, so far
arthur_bligh|Arthur Bligh|worker|34|m|home:dallas:south|dallas_market|citizen|4 4 7 6 5 7 4|3 2 5 5|31|shopkeeper|job=dallas_market tally=mended:1
# He works at the market and is saving for a store of his own. He knows the price of every shelf he will need.

hetty_lowe|Hetty Lowe|waitress|26|f|home:dallas:west|dallas_cafe|citizen|5 4 6 7 5 6 6|2 1 3 7|22|typist|job=dallas_cafe
# A waitress who is learning shorthand. She writes the orders in it for practice, and the cook cannot read them.

tom_garrity|Tom Garrity|worker|28|m|home:dallas:south|dallas_market|citizen|5 3 7 7 4 4 3|3 3 6 4|16|sweetheart|job=dallas_station love=hetty_lowe feel=hetty_lowe:55
# He unloads freight at the station at night. He is in love with Hetty Lowe, but he has not told her.

edwin_pryor|Edwin Pryor|man_town|33|m|home:dallas:north|dallas_cafe|citizen|4 5 6 5 7 5 6|2 1 4 6|58|sweetheart|job=dallas_bank love=hetty_lowe feel=hetty_lowe:45
# A bank teller who has lunch at the cafe every day. He is in love with Hetty Lowe and always leaves her a nickel.

cora_gaines|Cora Gaines|woman_town|37|f|home:west_dallas:north|west_dallas_church|citizen|5 2 8 8 5 7 5|3 1 2 7|12|choir|job=west_dallas_store tally=singers:1
# She sings in the church choir. Two of the singers have moved to California this spring, so she is looking for new ones.

lucas_harmon|Lucas Harmon|farmer|30|m|home:joplin:south|joplin_saloon|citizen|7 2 6 5 5 6 2|3 6 5 3|26|brother|job=commerce_mine lost=Wiley_Harmon
# His brother Wiley was shot on the Commerce road for eleven dollars in wages. Nobody was arrested, and Lucas is looking for the man who did it.

ruth_ensley|Ruth Ensley|woman_town|42|f|home:dallas:north|dallas_court|citizen|6 3 8 6 7 7 4|2 1 4 8|70|office|job=dallas_court tally=votes:6
# A clerk who files the county's papers. She has read in them how the county wastes its money, and she wants a seat on the board.

chester_boll|Chester Boll|banker|51|m|home:dallas:east|dallas_hotel|citizen|4 8 3 4 8 5 8|1 1 4 8|190|office|job=dallas_court tally=votes:14
# A politician. He has promised to repair the river road since 1926 and has not done it.

ike_dobbs|Ike Dobbs|farmer|39|m|home:gibsland:north|gibsland_store|citizen|6 3 7 5 6 6 5|2 6 4 5|20|watch|job=gibsland_store
# Somebody stole six of his hens last week, so he wants to start a night watch.

alice_penrose|Alice Penrose|woman_town|29|f|home:joplin:north|platte_doctor|citizen|6 4 7 5 7 5 7|2 1 4 6|15|column_man|job=platte_doctor
# She has written forty-one letters to the newspaper, and nine were printed. She wants to be a reporter.

ben_talley|Ben Talley|farmer|35|m|relief_camp|relief_camp|citizen|5 3 7 7 5 5 3|3 5 6 4|3|west|mouths=3
# He lost his farm. He wants to take his wife and two girls to California, but he has no car.

nan_talley|Nan Talley|woman_town|33|f|relief_camp|relief_camp|citizen|6 2 7 8 6 6 4|4 1 3 5|2|keep_house|mouths=1 feel=ben_talley:85
# Ben's wife. Every night she counts how much money they have left.

grady_fenn|Grady Fenn|worker|40|m|home:west_dallas:east|west_dallas_store|citizen|5 4 5 5 6 3 5|4 4 5 4|1|keep_house|mouths=3
# He lost his job at the cement works in February. He still goes out every morning with his lunch pail, so that the neighbours will not find out.

lottie_gray|Lottie Gray|woman_town|24|f|home:gibsland:east|gibsland_church|citizen|5 3 6 6 5 5 6|3 1 4 7|8|marathon|job=gibsland_cafe
# A waitress who wants to win the dance marathon and see the Pacific.

simon_ackley|Simon Ackley|man_town|56|m|home:boise_city:north|boise_store|citizen|3 3 8 6 4 8 3|5 1 3 4|18|settle_up|job=kansas_grain
# He signed for a neighbour's loan. The neighbour left for Oregon, and now Simon has to pay it.

frieda_moss|Frieda Moss|woman_town|48|f|home:joplin:west|joplin_station|citizen|6 2 8 8 4 7 5|3 1 2 6|14|feed_street|job=joplin_station
# She sells coffee at the station. If a man has no money, she gives it to him for nothing.

russ_hadden|Russ Hadden|worker|32|m|kilgore_field|kilgore_saloon|citizen|6 6 5 4 6 2 5|3 5 6 4|27|shopkeeper|job=kilgore_field
# An oil field worker. He earns good wages, but he loses most of them at cards in the Boomtown.

mercy_oakes|Mercy Oakes|woman_town|53|f|home:west_dallas:west|west_dallas_church|citizen|7 2 8 7 6 7 6|2 2 2 7|17|watch|job=west_dallas_church tally=watchmen:1
# She walks up and down Eagle Ford Road after dark and greets everybody by name, so that thieves stay away.
`);
