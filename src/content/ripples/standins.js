// Who takes over. A resident who is dead stays dead; the work, the counter and whatever they had promised pass to somebody of their own.
// kin: who that is, as other people say it. line: the first thing they say to the crew: who they are, who is dead, what they do now. Missions go on with them. Protected people (essential in residents) need nobody.
import {rec,standins} from './_kit.js';
export default [...standins(`
marco_bellini|Tina Bellini|f|his cousin from Galveston|I'm Tina, Marco's cousin. He's dead, so I run the cafe now. The soup is still his recipe.
opal_reeves|Fay Winters|f|the girl from the wedding page|I'm Fay Winters. I took over Opal's desk when she was killed. If you have a story, bring it to me.
walt_dunning|Sgt. Ed Sayles|m|his partner for nine years|I'm Sergeant Sayles. Walt Dunning was my partner for nine years. He trusted people too easily, and I don't.
roy_teller|Lt. Vern Oakes|m|his lieutenant|I'm Lieutenant Oakes. Captain Teller's dead. If you paid him to look away, you pay me now, and I charge less.
lila_fontaine|Cora Mayfield|f|who sang the early show|I'm Cora Mayfield. Lila's dead, so I sing the late show now. I sing her songs, because people ask for them.
deacon_shaw|Isham Shaw|m|his son|I'm Isham, Deacon Shaw's son. My father died, and I play here in his place. He taught me every tune.
moses_tate|Percy Tate|m|his brother|I'm Percy Tate, Moses's brother. He's dead, and I cut hair here now. It's still thirty-five cents.
bessie_tate|Ruth Ann Tate|f|her niece|I'm Ruth Ann, Bessie's niece. She died, and I run her stall now. Don't buy those peaches, they aren't ripe yet.
lonnie_tate|Otis Tate|m|his cousin|I'm Otis Tate, Lonnie's cousin. He's dead. His notebook says you did business with him. Who owes who?
sol_adler|Miriam Adler|f|his sister|I'm Miriam Adler, Sol's sister. He was killed, so the pawnshop is mine now. What have you brought me?
harlan_whitlock|Preston Whitlock|m|his nephew|I'm Preston Whitlock. My uncle Harlan is dead, and I run the bank now. You'll find that nothing has changed.
constance_whitlock|Marian Tubbs|f|her cousin from Waco|I'm Marian Tubbs, Constance's cousin. She's dead, and she left me this house and a great many debts.
alma_reed|Josephine Reed|f|her daughter|I'm Josephine, Alma Reed's daughter. My mother died, and I cook here now. Come in, I've just made her biscuits.
irene_voss|Dr. Paul Rennick|m|whom she trained|I'm Dr. Rennick. Dr. Voss trained me before she died. She left me a list of the patients she treated in secret, and you're on it.
knuckles_doyle|Sailor Doyle|m|his brother|I'm Sailor Doyle. Knuckles was my brother, and he's dead. I run the fights now, and the bets work the same way.
gus_halloran|Dennis Halloran|m|his brother|I'm Dennis Halloran, Gus's brother. He was killed, and I guard this yard now. If you ride the freights, don't let me see it.
anton_lindqvist|Sven Holm|m|his cutter|I'm Sven Holm. I cut cloth for Mr. Lindqvist until he died, and now I run the shop. Your measurements are still in his book.
mabel_dunning|Irma Coates|f|who had the day board|I'm Irma Coates. Mabel's dead, so I work the telephones day and night now. What number do you want?
cecil_monroe|Raymond Monroe|m|his son|I'm Raymond, Cecil Monroe's son. My father opened this door for nineteen years, until he died. I have his job now.
ellis_grover|Nate Grover|m|his son|I'm Nate Grover. My father Ellis is dead, and the gun shop is mine. I'll serve you in your turn, like everybody else.
hazel_quinn|Betty Quinn|f|her sister|I'm Betty, Hazel Quinn's sister. She died, and I took her job here. I can't play the piano as she did.
otto_brandt|Karl Brandt|m|his brother|I'm Karl Brandt. My brother Otto is dead, and the garage is mine now. Leave the motor running so I can listen to it.
amory_sloane|Judge Leonard Pruitt|m|who was the clerk of the court|I'm Judge Pruitt. I was Judge Sloane's clerk until he died. He ruled as Mr. Whitlock's bank told him to. I won't.
tiny_mazur|Little Stash Mazur|m|his cousin|I'm Stash Mazur, Tiny's cousin. He's dead, and I guard this door now. What's the password?
ned_ferris|Willa Ferris|f|his daughter|I'm Willa, Ned Ferris's daughter. My father's dead, and I rent out the boats now. It's fifteen cents an hour.
arlo_finney|Morton Finney|m|his brother|I'm Morton Finney. My brother Arlo is dead. He wrote down every bribe that the Blue Lantern paid, and I have his papers now.
clem_yoder|Amos Yoder|m|his brother|I'm Amos Yoder. My brother Clem is dead, and I run the store now. I'll keep his prices.
hattie_yoder|Leah Stauffer|f|her sister|I'm Leah, Hattie's sister. She died, and I do her cooking here now. Sit down, she told me you'd be hungry.
silas_crane|Mr. Lowell Crane|m|his cousin|I'm Lowell Crane. My cousin Silas is dead, and the bank is mine now. He gave people too much time to pay. I won't.
prudence_tuttle|Grace Tuttle|f|her sister|I'm Grace, Prudence Tuttle's sister. She's dead. She left me her notes about the bank's books, and I'm working through them.
josiah_pike|Brother Amiel Stroud|m|who led the singing|I'm Brother Stroud. I led the singing here until Brother Pike died. I preach now, and I don't shout as he did.
june_hadley|Nurse Olive Cass|f|sent by the county|I'm Nurse Cass. June Hadley's dead, and the county sent me. There are sixty tents of sick people here. Hold this bandage for me.
wes_tolliver|Buzz Tolliver|m|his brother|I'm Buzz Tolliver. Wes was my brother, and he's dead. I always repaired his plane, and now I fly it too.
dell_harker|Joe Harker|m|his brother|I'm Joe Harker. My brother Dell is dead, and I'm trying to keep his farm. I dig the fence out every morning, as he did.
lon_beecham|Deputy Clyde Rasmus|m|who had the next county|I'm Deputy Rasmus. Lon Beecham's dead, so I have to look after two counties now. What do you want?
mary_beecham|Edith Vance|f|a teacher from Enid|I'm Edith Vance. I've taught the children here since Mrs. Beecham died. They'd gotten as far as the nine times table.
minna_vogel|Greta Vogel|f|her husband's sister|I'm Greta Vogel. My brother's wife Minna is dead, and I will keep the farm for her. I am looking for water now.
orpha_teel|Dovie Teel|f|her granddaughter|I'm Dovie. Orpha Teel was my grandmother, and she's dead. I can find water with a stick too, as she could.
adele_winslow|Ruth Winslow|f|her sister|I'm Ruth Winslow. My sister Adele is dead. She made a copy of the bank's true accounts, and I have it.
horace_pell|Virgil Pell|m|his brother|I'm Virgil Pell, Horace's brother. He's dead. The bank used him to buy up farms. I won't do that for them.
lena_ostrander|Hedda Ostrander|f|her daughter|I'm Hedda Ostrander. My mother Lena is dead, and I run the hotel now. A room is still a dollar.
sparks_delgado|Nina Delgado|f|his sister|I'm Nina Delgado. My brother Sparks is dead, and I run the transmitter now. Please don't touch any of the wires.
maud_ketchum|Opaline Ketchum|f|her niece|I'm Opaline, Maud's niece. She died, so I read the recipes on the radio now. The listeners think I'm her.
roscoe_finn|Lorna Finn|f|his wife|I'm Lorna Finn, Roscoe's wife. He's dead, so I run the fairground now. The rides are still a dime.
homer_stiles|Cpl. Abe Trent|m|who had the night count|I'm Corporal Trent. Sergeant Stiles is dead, and I guard the armory now. Some of the rifles are missing. Do you know anything about that?
rosa_canfield|Lula Pomeroy|f|her sister|I'm Lula Pomeroy. My sister Rosa's dead, and I run the diner now. Everybody still asks me for her pie.
john_cole|Everett Averill|m|his brother|I'm Everett Averill. My brother John is dead, and I rent out his house now. I want the rent in advance.
amos_kern|Sheriff Dan Prewitt|m|his deputy|I'm Sheriff Prewitt. I was Sheriff Kern's deputy until he was killed. I'm looking for the people who did it.
remy_thibodeaux|Achille Thibodeaux|m|his brother|I'm Achille Thibodeaux, Remy's brother. He's dead, but I know the river as well as he did. Where do you want to go?
sister_odessa|Sister Lavinia|f|who kept the school|I'm Sister Lavinia. I taught the school here until Sister Odessa died. I look after the church as well now.
lucille_broussard|Celeste Broussard|f|her cousin|I'm Celeste, Lucille's cousin. She's dead, and I run the store and the post office now. I don't open people's letters as she did.
della_bright|Hattie Mae Bright|f|her aunt|I'm Hattie Mae Bright, Della's aunt. She's dead. She wrote to the newspapers about what happens here, and I'm going on with it.
auguste_lemoine|Emile Lemoine|m|his nephew|I'm Emile Lemoine. My uncle Auguste is dead, and I run the bank now. Have you come about a loan?
axel_larsen|Nils Berg|m|his second man|I'm Nils Berg. I worked under Axel Larsen until he died, and now I run the saw. Keep your sleeves away from the blade.
ada_pruitt|Flora Pruitt|f|her daughter-in-law|I'm Flora, Ada Pruitt's daughter-in-law. She's dead. The rent is due on Mondays, and you pay it to me now.
stan_kowalski|Eddie Kowalski|m|his brother|I'm Eddie Kowalski. My brother Stan is dead, and the union voted for me to take his place. I'm new at this.
josef_nowak|Marek Nowak|m|his cousin|I'm Marek Nowak. My cousin Josef is dead, and I handle the explosives now. Don't smoke in here.
orrin_maddox|Chief Harvey Lusk|m|the captain under him|I'm Chief Lusk. I was a captain here until Chief Maddox died. He took money from the mine company. I don't.
effie_maddox|Norma Beal|f|who had the second window|I'm Norma Beal. I took over this window when Miss Maddox died. Please be patient, I count slowly.
ruby_lamar|Pearl Lamar|f|her sister from Sedalia|I'm Pearl Lamar. My sister Ruby is dead, and I run the saloon now. Her rules are on the mirror, and they still count.
hollis_finch|Doc Emmett Rule|m|who was at school with him|I'm Doc Rule. Hollis Finch and I went to medical school together. He's dead, so I treat his patients now. I don't have a license either.
josie_kemp|Lois Kemp|f|her sister|I'm Lois, Josie Kemp's sister. She's dead, and I work her switchboard now. What number do you want?
septimus_clore|Everard Clore|m|his brother|I'm Everard Clore. My brother Septimus is dead, and I have the shop now. He sold glass as real jewels. I don't.
hiram_stokes|Dale Stokes|m|his son|I'm Dale Stokes. My father Hiram is dead, and I sell the cars now. We only sell honest ones here.
viola_crabtree|Myrtle Crabtree|f|her sister|I'm Myrtle, Viola's sister. She's dead, and I rent out the rooms now. Don't cover the windows with newspaper. That was her rule.
slim_dawkins|Junior Dawkins|m|his brother|I'm Junior Dawkins. My brother Slim is dead, and I run the station and the cabins now. Gas is eighteen cents.
granny_fitch|Aunt Tempe Fitch|f|her husband's sister|I'm Tempe, Granny Fitch's sister-in-law. She's dead, and I make the medicines now. Sit down and tell me where it hurts.
hob_fitch|Lum Fitch|m|his cousin|I'm Lum Fitch. My cousin Hob is dead, and I run his still now. Do you want to buy a jar?
nora_lyle|Ellen Lyle|f|her husband's sister|I'm Ellen Lyle. My brother's wife Nora is dead, and I live here now. She waited at that window every day for him to come home.
dot_kimball|Peg Kimball|f|her sister|I'm Peg Kimball. My sister Dot is dead. She wrote down everything she saw in nine notebooks, and you're in the fourth one.
fern_ottley|Ivy Ottley|f|her sister|I'm Ivy, Fern Ottley's sister. She's dead, and I wait tables here now. She told me what everybody owes.
cricket_malloy|Skeeter Malloy|m|her brother|I'm Skeeter Malloy. My sister Cricket is dead, and I drive her deliveries now. I'm not as fast as she was.
zeke_malloy|Tab Malloy|m|his nephew|I'm Tab Malloy. My uncle Zeke is dead, so I play the fiddle and call the dances now.
orval_stubbs|Wendell Stubbs|m|his brother|I'm Wendell Stubbs. My brother Orval is dead, and I run this jail now. There are two cells, and both are empty. Don't make me use them.
otto_feller|Hans Kettler|m|his brother|I'm Hans Kettler. My brother Otto is dead, and I look after his buildings now. He built all of this himself.
oma_feller|Tante Grete|f|her sister|I'm Tante Grete, Oma Kettler's sister. She is dead, and I cook here now. Sit down and eat something.
wilbur_teague|Orville Teague|m|his brother|I'm Orville Teague. My brother Wilbur is dead, and I farm his land now. The birds eat most of the seed.
grace_brown|Alice Brown|f|her husband's sister|I'm Alice Brown. My brother's wife Grace is dead, so I run this store now. Two people have been killed at this counter. Keep your hands where I can see them.
ola_benton|Viney Benton|f|her sister|I'm Viney, Ola Benton's sister. She's dead, and I run the bathhouse now. The water's hot. Go on in.
earl_dunaway|Merle Dunaway|m|his brother|I'm Merle Dunaway. My brother Earl is dead, and the store is mine now. Gas is a cent cheaper on the other side of the state line.
wade_corley|Trooper Neil Banning|m|who came for his desk|I'm Trooper Banning. Trooper Corley was killed, and I have his car now. There's a doll on the seat. I'm trying to find out who he bought it for.
isaiah_booker|Samuel Booker|m|his brother|I'm Samuel Booker. My brother Isaiah is dead, and I lead the union now. We still call it a Bible class.
mae_caldwell|Tessie Caldwell|f|her niece|I'm Tessie, Mae's niece. She's dead, and I sweep the gin office now. The men still talk in front of me, and I write it down.
royce_caldwell|Beau Caldwell|m|his son|I'm Beau Caldwell. My father Royce is dead, and the gin is mine now. The farmers want me to check the scale.
jack_rusk|Mattie Rusk|f|his sister|I'm Mattie Rusk. My brother Jack is dead. He left me an oil well, a mule and two hundred and twelve angry shareholders.
calvin_tate|Joshua Tate|m|his cousin|I'm Joshua Tate. My cousin Calvin is dead, and I have his job on the derrick now. Stay clear of that chain.
dixie_rowe|Trixie Rowe|f|her roommate|I'm Trixie. Dixie Rowe and I shared a room. She's dead, and I dance here in her place now. It's ten cents a dance.
leland_frye|Harold Frye|m|his brother|I'm Harold Frye. My brother Leland is dead, and I run this bank now. I've never worked in a bank before.
abner_hobbs|Silas Hobbs|m|his son|I'm Silas Hobbs. My father Abner is dead, and the store is mine now. Which road did you come in on?
cora_pritchard|Nell Hollister|f|her daughter-in-law|I'm Nell, Cora Hollister's daughter-in-law. She's dead, and I farm here now. The bridge is still out, so don't drive across.
hank_dillard|Buster Dillard|m|his son|I'm Buster Dillard. My father Hank is dead, and the ranch is mine now. Shut the gate behind you.
augusta_bell|Phineas Bell|m|her brother, who had the lions|I'm Phineas Bell. My sister Augusta is dead, and I look after her lion now. Please don't go near the cage without me.
cole_sutter|Warden Mace Trumbull|m|who had the east camp|I'm Warden Trumbull. Warden Sutter is dead, and I run this prison farm now. The rules are the same.
birdie_malone|Agnes Malone|f|her sister|I'm Agnes, Birdie Malone's sister. She's dead, and I run the diner now. Men who are released from Eastham still eat free.
pearl_washington|Minnie Washington|f|her cousin|I'm Minnie, Pearl's cousin. She's dead, and I run this place now. We still stay open all night.
vesper_tull|Miss Delphine Tull|f|her sister|I'm Delphine Tull. My sister Vesper is dead. She only pretended to be deaf, and she told me everything she heard.
eli_greer|Pastor Noah Greer|m|his brother|I'm Pastor Noah Greer. My brother Eli is dead, and I preach here now. The church door still has no lock.
nell_ortega|Rosario Ortega|f|her cousin|I'm Rosario, Nell's cousin. She's dead, and the store is mine now. I'll give you credit, as she did.
lupe_ortega|Carmen Ortega|f|her sister|I'm Carmen, Lupe's sister. She's dead, and I do her wash now. Watch out for the clotheslines, please.
tomas_ortega|Felix Ortega|m|his cousin|I'm Felix Ortega. My cousin Tomás is dead, and I have his job at the mine. I ride home on the freight on Sundays, as he did.
tully_banks|Dub Banks|m|his brother|I'm Dub Banks. My brother Tully is dead, and the scrapyard is mine now. I'll change a stolen car for you, but I'm slower than he was.
wiley_tubbs|Cletus Tubbs|m|his cousin|I'm Cletus Tubbs. My cousin Wiley is dead, and I load the sacks now. He was the most honest man I ever knew.
mick_dolan|Con Dolan|m|his brother|I'm Con Dolan. My brother Mick is dead, and I'm the foreman now. I found out that he paid the men's fines out of his own pocket.
jeb_moon|Everett Moon|m|his brother|I'm Everett Moon. My brother Jeb is dead. He sold information to the police, and I can sell some to you.
ida_moon|Sarah Moon|f|her sister-in-law|I'm Sarah Moon, Ida's sister-in-law. She's dead, and I cook for the camp now. The children still eat first.
cap_purdy|Red Mulcahy|m|his fireman|I'm Red Mulcahy. I shoveled coal on Captain Purdy's train. He's dead, and I run this camp now, by his rules.
mags_holloway|Dutch Emmons|f|whom she beat twice|I'm Dutch Emmons. Mags Holloway beat me in two races, and I never beat her. She's dead, and I drive for the people she drove for.
lou_holloway|Jo Emmons|f|who drove with her|I'm Jo Emmons. I drove with Lou Holloway until she was killed. I make her Tuesday runs from the river now.
`),
// The third, and the thirtieth. {n} is a name made of these; the words are the same for all of a trade.
rec('newcomer','names',{men:'Abel Burl Carl Dewey Elmer Floyd Grady Homer Ira Jess Kermit Leroy Milo Neal Orson Perry Quill Rufus Silas Troy Upton Vester Wade Zeb'.split(' '),women:'Addie Blanch Cleo Daisy Eula Flossie Goldie Hester Iva Jewel Katie Lorene Mavis Nettie Olga Pansy Queenie Rhoda Stella Thelma Una Velma Willa Zelda'.split(' '),
 family:'Abbott Bascom Crain Dobbs Eads Fowler Grimes Hale Ives Jarrett Kyle Lamb Mercer Nash Oakley Poole Ragsdale Sample Tibbets Usher Varner Wicks Yancey Ziegler'.split(' '),
 kin:'who answered the advertisement',lines:["I'm new here. The person before me was killed, and the shop advertised for somebody.","I started this week. I don't know anybody here yet.","I'm sorry about the person who worked here before me. Were you friends?","I came here from another county, because there was a job open.","The last one left a hat on that hook. I don't know who I should give it to.","I sleep in the back room until I find a place of my own. Do you know of one?"]})];
