// KLZM Joplin, the Tri-State Station: whistles, polkas, a barn dance, and the company hour against the union hour. Format: _kit.js.
import {station} from './_kit.js';
export default station({id:'lead',call:'KLZM',name:'The Tri-State Station',at:'joplin',region:'missouri',power:1000,dial:1420,onAir:[4,24],character:'Up with the first whistle. The company buys the noon half hour, the union passes a hat for the quarter hour after it, and the same announcer has to introduce both. Saturday belongs to the Barn Dance.',
 voices:{'Hap Purdom':{gender:'m',note:'announcer to everybody, worried in the pauses'},'Stan Kowalski':{gender:'m',note:'union, Polish-Ozark, vast'},'Mr. Kell':{gender:'m',note:'company, indoor voice'},'Josie Kemp':{gender:'f',note:'exchange operator, bright then level'},'Uncle Zeb':{gender:'m',note:'Barn Dance master, tall tales'},'Cricket Malloy':{gender:'f',note:'fiddle, drives trucks, fast'},'Chief Maddox':{gender:'m',note:'police, says "anyways"'},'Doc Finch':{gender:'m',note:'druggist, slow and kind and a little blurred'},'Ruby Lamar':{gender:'f',note:'tobacco honey'}}},`
== whistle show talk hours:4-6
Before the Whistle
Hap Purdom: It's four-thirty in the morning, and this is K-L-Z-M, the Tri-State Station in Joplin. Good morning to the miners on the early shift. It's fifty-two degrees outside, and down in the mine it's fifty-two all year.
Hap Purdom: Number Four shaft is working today. Number Six is closed, because the rope has to be repaired. Take care of yourselves down there, boys.

== whistle_end show talk hours:14-16
After the Whistle
Hap Purdom: That's the two o'clock whistle, so the early shift is finished. I can see the men coming up from my window, and I always count them.
Hap Purdom: They're all up. Here's a polka for you, boys.

== company show talk hours:12-13 weekday:mon
The Company Half Hour
Hap Purdom: The Lead and Zinc Company has paid for this half hour.
Mr. Kell: Good day. Some people say that the dust in our mine makes men ill. That is not true. The company made a study of the dust, and the company found that it is harmless.
Mr. Kell: A man who coughs should smoke less. A man who complains can look for work somewhere else.

== union show talk hours:12-14 weekday:mon
The Union Quarter Hour
Hap Purdom: The next quarter hour is paid for by the union. The men collected the money in a hat.
Stan Kowalski: Hello. I am Stan Kowalski. Company says dust is harmless. I say, then Mr. Kell should come down and breathe it with us.
Stan Kowalski: Now I read names of men who are sick from dust this month. There are nineteen. I read all of them.

== union_two show talk hours:12-14 from:1933-07
Mr. Kowalski Reads the New Law
Stan Kowalski: In Washington they made new law. It says that worker can join union, and boss cannot fire him for it. I read it three times to be sure.
Stan Kowalski: Company says it did not hear about this law. So we printed four hundred copies, and tomorrow we bring them to the office. Come with us, eight o'clock at the gate.

== phone show talk hours:18-22
Number, Please
Josie Kemp: This is Josie, from the telephone exchange. Here's how to make a call. Lift the receiver, wait for me, and tell me the number. Please don't just say "Get me Harold". There are thirty-one Harolds in Joplin.
Josie Kemp: Don't listen to your neighbors' calls on the party line, because we can hear you breathe. And if you're in trouble, just lift the receiver and tell me where you are. I'll send somebody.

== doc show health hours:9-12
Five Minutes With Doc Finch
Doc Finch: If you have a cough, take honey. If you've had it for a month, come and see me. If you work in the mine and you've had it for a year, it's the dust, and I'll put that in writing for you.
Hap Purdom: The company won't like that, Doc.
Doc Finch: It's true, Hap. Now, if you burn yourself, use cold water. Don't put butter on it.

== chief show talk hours:17-20
The Chief of Police Speaks
Chief Maddox: Evening. This is your chief of police. Please lock your cars. If somebody's stole yours already, come down to the station and tell us. Bring a pencil, because we're out of them.
Chief Maddox: Some of you asked about our raid on the House of Lords. We didn't find no whiskey. Everybody in there was drinking milk. Somebody must've told them we was coming, anyways.

== chief_after show talk hours:17-20 after:st_16_thirteenth_of_april before:1933-07
The Chief of Police Speaks, April
Chief Maddox: This is Chief Maddox. Two of my men, Wiley Dunmore and Arthur Lyle, were shot dead yesterday. I sent them to that house. We thought it was only bootleggers.
Chief Maddox: The people who did it are driving a Ford V-8. If you see them, don't go near them. Telephone the station and ask for me. You can call at any hour, anyways. I ain't sleeping.

== zeb_one show comedy hours:19-23 weekday:sat
Ozark Barn Dance, Uncle Zeb on Hills
Uncle Zeb: Folks ask me how steep it is where I live. Well, on Tuesday I fell out of my cornfield. I landed in the preacher's yard. He said, "Zeb, that's the second time this week!"
Uncle Zeb: It's so steep that we look down the chimney to see if the cows have come home. Now choose your partners, folks! We're going to dance!

== zeb_two show comedy hours:19-23 weekday:sat
Ozark Barn Dance, Uncle Zeb's Dog
Uncle Zeb: I had a hunting dog so smart that I'd show him a board, and he'd bring me a possum just the size to stretch on it. One day my wife left the ironing board out on the porch. I haven't seen that dog since.
Uncle Zeb: He mailed me a postcard, though. He's in Montana, and he says he's found one that's nearly big enough.

== dance_one song intro hours:19-24 weekday:sat music:chase
Barn Dance: Cricket Malloy
Uncle Zeb: Here's a girl who's nineteen years old, drives a truck, and plays the fiddle better than any man in Missouri. Miss Cricket Malloy!
Cricket Malloy: This one's a breakdown, and my granddad taught it to me. If the sheriff's listening, there's only molasses in the truck! One, two, and!

== dance_waltz song intro hours:21-24 weekday:sat music:romance
Barn Dance: Last Waltz
Uncle Zeb: This is the last waltz tonight, folks. There's a young man by the stove who's wanted to ask somebody to dance since nine o'clock. Go and ask her, son. She's been looking at you, too.
Uncle Zeb: Play it slow, boys.

== polka song intro hours:14-18 music:town
For the Two O'Clock Shift
Hap Purdom: This polka's for the men from Number Four who've just finished work. Mrs. Nowak asked for it. She says to tell Josef that she's made dumplings, and that he should come straight home and not stop at the saloon.

== lament song intro hours:18-24 music:sorrow
A Slow One
Hap Purdom: A man was killed in Number Six shaft today. I can't tell you his name yet, because his wife hasn't been told. The company's car is on its way to her now.
Hap Purdom: This is for him. It's called "Red Clay Lament".

== powder ad advert
Tri-State Powder and Fuse
Hap Purdom: Do you have a tree stump on your farm? Blow it up with Tri-State dynamite! It's quick, it's cheap, and any hardware store has it.
Hap Purdom: Please don't use it for fishing. A man in Galena tried that, and he's still looking for his boat.

== lords_ad ad advert from:1933-12-05
The House of Lords
Ruby Lamar: This is Ruby Lamar, of the House of Lords on Main Street in Joplin. Whiskey's legal again, so I can finally tell you that we sell it. We've sold it for thirteen years.
Ruby Lamar: We have the same bar, the same bartender and the same prices. If you used to order the special tea, honey, just ask for whiskey now.

== castle_ad ad advert
Slim's Castle
Hap Purdom: Are you driving north? Stop at Slim's Castle for gasoline, and see the world's largest ball of string! Slim's been winding it for eleven years.
Hap Purdom: It costs a dime to look at it, and a nickel more to touch it. Please don't pull the end.

== jewel_ad ad advert
Neosho Milling Jewelers
Hap Purdom: Are you getting married? Neosho Milling Jewelers will sell you a ring for one dollar down and one dollar a week. Mr. Clore says that you'll have paid for it before your silver wedding.
Hap Purdom: He's put iron bars on the windows since the last robbery. He'd also like burglars to know that the pearls in the window are glass.

== repeal_beer bulletin news from:1933-04-06 before:1933-04-08
Beer at Midnight
Hap Purdom: At one minute past midnight tonight, beer will be legal again in Missouri! It will be weak beer, three and two-tenths percent. The mayor asks you to stand in line and not to push.
Hap Purdom: The first brewery trucks have already left Saint Louis, and they'll be in Joplin by morning.

== platte bulletin news after:st_22_red_crown before:1933-08
Shooting at the Red Crown
Hap Purdom: There was a gun battle last night at the Red Crown Tourist Court. Three officers were wounded, but they'll live. The Barrow gang got away, and all the glass in their car was shot out.
Hap Purdom: Police think that Buck Barrow and his wife are both badly hurt. If anybody comes to your door asking for bandages, telephone the sheriff.

== commerce bulletin news after:st_30_mud before:1934-04-20
Constable Ned Abbott
Hap Purdom: Constable Ned Abbott was shot dead this morning on the mine lane. He'd gone to see why a car was stuck in the mud there. Police say it was Clyde Barrow's car.
Hap Purdom: Ned was sixty years old. He was a miner until the dust ruined his lungs, and then he became a constable. The men at Number Four stopped work for ten minutes to remember him.

== strike bulletin news from:1933-08 before:1934-03
Pickets at the Gate
Hap Purdom: The miners are on strike. About two hundred of them are standing at the gate this morning. They want the company to do something about the dust, and to let them have a union.
Hap Purdom: The company told me to call them troublemakers. I can see them from here, and my brother-in-law's one of them. They\'re standing around a stove, and nobody's making any trouble.

== snow bulletin weather weather:snow
Hills Closed
Hap Purdom: It's snowing in Joplin, and Main Street's covered with ice. The city has put ashes on it down to Fourth Street. Below Fourth Street, you'd better not walk at all.
Hap Purdom: There's no school today. The brewery's sled has gotten loose on the hill, so if you see it coming, get out of the way.

== off show talk hours:23-24
Lamps Out
Hap Purdom: It's eleven o'clock, and that's all from K-L-Z-M for today. The night shift has gone down.
Hap Purdom: I'll be back at four, before the morning whistle. Good night, everybody.
`);
