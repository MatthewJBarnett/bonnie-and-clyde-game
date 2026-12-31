// The day in the world, 2: one script a month on the stations, January 1930 to May 1934, read by the announcers they already have. The street: ../dialogue_barks/by_month.js, the papers: ../news/by_month.js.
// Which of it is true, with sources: docs/HISTORY.md, "The day in the world". Format: _kit.js.
import {station} from './_kit.js';
const more=(id,names,text)=>station({id,voices:Object.fromEntries(names.map(n=>[n,{}]))},text).slice(1);
export default [
...more('wdt',['Prentiss Vane','Dorothea Hume-Pryor','Ted Mackey','Harlan Whitlock'],`
== m3001 bulletin weather from:1930-01-18 before:1930-01-26
Dallas Is Frozen
Prentiss Vane: It is below zero in Dallas this morning. Nobody at this station can remember a colder day. Please bring your animals inside, and leave your taps running a little.

== m3003 bulletin news from:1930-03-14 before:1930-04
A New Planet
Prentiss Vane: Astronomers in Arizona have found a new planet, far behind Neptune. It has no name yet. You cannot see it from your porch, so please do not telephone us about it.

== m3005 bulletin news from:1930-05-07 before:1930-05-15
Tornado at Frost
Prentiss Vane: A tornado destroyed the center of Frost, a town south of Dallas, on Tuesday afternoon. More than twenty people are dead, and many families have lost their homes.
Prentiss Vane: The Red Cross is asking for blankets, clothes and food. You can leave them at the Union Terminal.

== m3010 bulletin news from:1930-10-06 before:1930-11
Oil in East Texas
Prentiss Vane: Oil has been found near Henderson, in East Texas. The driller, Mr. C. M. Joiner, is about seventy years old. He had already drilled two wells there and found nothing.
Prentiss Vane: Thousands of people are driving to Henderson to buy land. If you are one of them, please look at the land before you pay for it.

== m3102 show talk from:1931-02 before:1931-03
A Film for Strong Nerves
Dorothea Hume-Pryor: The film "Dracula" is about a count who sleeps in a coffin and drinks blood. It is not for nervous people. I am very nervous, and I saw it twice.

== m3105 bulletin news from:1931-05-01 before:1931-05-12
The Tallest Building in the World
Prentiss Vane: The Empire State Building in New York is open. It has one hundred and two floors. President Hoover pressed a button in Washington, and all its lights went on.

== m3107 bulletin news from:1931-07-18 before:1931-07-26
Two Bridges Closed
Prentiss Vane: There are two bridges over the Red River near Denison. One is old, and you pay to cross it. The other is new and free, and Texas Rangers have closed it, because a court told them to.
Prentiss Vane: Governor Murray of Oklahoma is angry, so he has closed the road to the old bridge. If you want to go to Oklahoma today, we suggest a boat.

== m3108 bulletin news from:1931-08-17 before:1931-09
Soldiers in the Oil Fields
Prentiss Vane: Governor Sterling has sent the National Guard to the East Texas oil fields. All the wells there must stop. There has been so much oil that the price fell to a few cents a barrel.

== m3111 show talk from:1931-11 before:1931-11-27
Thanksgiving Dinner
Dorothea Hume-Pryor: The church kitchen on Elm Street will give a Thanksgiving dinner to anybody who comes. Last year there were two hundred guests. This year they have borrowed nine hundred plates.

== m3203 bulletin news from:1932-03-02 before:1932-03-12
The Lindbergh Child
Prentiss Vane: The little son of Colonel Charles Lindbergh, the flyer, was taken from his bed on Tuesday night in New Jersey. He is twenty months old. Police in every state are looking for him.

== m3204 show talk from:1932-04 before:1932-05
The New Ford
Ted Mackey: The new Ford has eight cylinders, and it's faster than any cheap car has ever been! Thousands of people went to look at it this month. Most of them went on foot.

== m3206 bulletin news from:1932-06-21 before:1932-07
New Taxes
Prentiss Vane: New taxes began today. You now pay one cent more for a gallon of gasoline, and two cents for every check that you write. There are also taxes on candy and on radios.

== m3208 show talk from:1932-08-08 before:1932-09
Babe Didrikson of Dallas
Ted Mackey: Miss Babe Didrikson, who works for an insurance company here in Dallas, has won two gold medals at the Olympic Games in Los Angeles!
Ted Mackey: She threw the javelin farther than any other woman, and she won the hurdles. In the high jump she came second. The company has given her the week off.

== m3209 bulletin news from:1932-09-01 before:1932-09-20
Mrs. Ferguson Beats the Governor
Prentiss Vane: Mrs. Miriam Ferguson has beaten Governor Sterling in the Democratic primary, by fewer than four thousand votes. She has been governor once before. Her husband was governor before that, and lost the post for misusing money.

== m3302 bulletin weather from:1933-02-08 before:1933-02-14
Twenty-Three Below Zero
Prentiss Vane: It was twenty-three degrees below zero this morning at Seminole, in West Texas. That is as cold as it has ever been in this state. If you have a neighbor who lives alone, please knock on the door.

== m3303 bulletin news from:1933-03-13 before:1933-03-20
The President on the Radio
Prentiss Vane: President Roosevelt spoke to the whole country on the radio last night. He explained why the banks were closed, and said that your money is safer in a bank than under the mattress.

== m3306 bulletin news from:1933-06-17 before:1933-07
A Law for Savers
Prentiss Vane: The president has signed a new banking law. From next year the government will insure the money in your bank account. If the bank fails, you will get back up to twenty-five hundred dollars.

== m3309 bulletin news from:1933-09-06 before:1933-09-14
Hurricane at Brownsville
Prentiss Vane: A hurricane has struck Brownsville and the valley of the Rio Grande. The wind took the roofs off whole streets, and there are many dead. The Red Cross needs blankets and clean water.

== m3401 show talk from:1934-01 before:1934-02
Mr. Whitlock and the Insurance
Harlan Whitlock: Good evening. Your savings in my bank are now insured by the government. I spoke against this law for a year. But if it makes you bring me your money, I am in favor of it.

== m3402 bulletin news from:1934-02-24 before:1934-03-10
The Army and the Mail
Prentiss Vane: Army pilots have carried the air mail since Monday. Their planes are not made for flying at night in winter, and several pilots have been killed. Letters by train are slower, but they arrive.`),
...more('lead',['Hap Purdom','Stan Kowalski','Mr. Kell'],`
== m3002 bulletin news from:1930-02 before:1930-03
Four Days a Week
Hap Purdom: The price of lead has gone down again. From Monday the mine will work four days a week instead of six. The company says that this is only for a short time.

== m3006 bulletin news from:1930-06-13 before:1930-07
He Won on the Floor
Hap Purdom: Max Schmeling of Germany is the new heavyweight champion of the world. Jack Sharkey hit him below the belt, and that is against the rules. So Schmeling won, and he was lying on the floor at the time.

== m3007 show talk from:1930-07-15 before:1930-08
The Boy in the Tree
Hap Purdom: A boy in Kansas City has been sitting in a tree for more than two hundred hours. He wants to be the champion of the world. His mother wants him to come down.

== m3012 bulletin notice from:1930-12 before:1930-12-25
Bring Your Broken Toys
Stan Kowalski: If you have a broken toy, bring it to the union hall. We mend it and paint it. Then every child on the hill gets one for Christmas.

== m3103 show talk from:1931-03-04 before:1931-04
The National Song
Hap Purdom: Congress has chosen a national song. It is "The Star-Spangled Banner". We tried to sing it here this morning, and it is much higher than you think.

== m3110 bulletin notice from:1931-10-19 before:1931-10-22
One Minute for Mr. Edison
Hap Purdom: Thomas Edison, who gave us the electric lamp, died on Sunday. On Wednesday evening people all over the country will turn off their lights for one minute. This station will be silent for that minute.

== m3112 show talk from:1931-12 before:1931-12-25
The Company's Present
Mr. Kell: The company has always given each miner a turkey for Christmas. This year each miner gets a calendar. It has a picture of a turkey on it.

== m3202 show talk from:1932-02 before:1932-03
Paper That Is Not Money
Stan Kowalski: The company pays you with its own paper, and only its own store takes it. There a can of beans costs nineteen cents. In town it costs nine. Come to the union hall, and we count together what you lose.

== m3207 bulletin news from:1932-07-03 before:1932-07-20
Mr. Roosevelt Flies to Chicago
Hap Purdom: The Democrats have chosen Governor Franklin Roosevelt. He flew to Chicago to thank them himself, and he promised the American people a new deal.
Stan Kowalski: That is what you say in a card game, Hap. I like it, if the cards are clean.

== m3304 bulletin notice from:1933-04-10 before:1933-05
Work in the Woods
Hap Purdom: The government is looking for young men to plant trees and build roads. They must be single and out of work. The pay is thirty dollars a month, and twenty-five of it goes home to the family.

== m3307 show talk from:1933-07-07 before:1933-08
The Best Against the Best
Hap Purdom: The best players of the two big leagues met in Chicago on Thursday, for the first time. The American League won, four to two, and Babe Ruth hit a home run. He is thirty-eight.

== m3308 bulletin news from:1933-08 before:1933-09
The Blue Eagle
Hap Purdom: You will see a blue eagle in many shop windows now. It means that the owner has promised the government to pay fair wages and to work his people fewer hours.
Stan Kowalski: And if you work there, and he does not do it, come and tell me.

== m3312 bulletin news from:1933-12-06 before:1933-12-20
Prohibition Is Over
Hap Purdom: Prohibition ended yesterday, after nearly fourteen years. Missouri still has to write its own law about whiskey. Ruby Lamar says that she can wait, and that her customers can't.

== m3403 bulletin news from:1934-03 before:1934-04
The Last Pay Day
Stan Kowalski: The C.W.A. stops on the last day of March. Four hundred men in this town built a school roof and two miles of road with it. Now they sit at home again, and there are still roads to build.

== m3405 bulletin news from:1934-05-10 before:1934-06
Strike on the West Coast
Stan Kowalski: The dock workers on the west coast are on strike, from San Diego to Seattle. They want to choose who gives out the work. We send them ten dollars. It is not much, but they know now that we heard.`),
...more('plains',['Hattie Yoder','Clem Yoder','Horace Pell','June Hadley'],`
== m3004 bulletin notice from:1930-04 before:1930-05
The Census Man
Hattie Yoder: The census man is in the county this week, and he will come to every house. Please tie up your dog, and tell him the truth, even about your age.

== m3008 bulletin farm from:1930-08 before:1930-09
Hay for Dry Counties
Clem Yoder: The railroads will carry hay and feed for less money to the counties that have had no rain. Ask at the depot. Hm. I think that we are one of them.

== m3106 show farm from:1931-06 before:1931-08
The Biggest Harvest
Horace Pell: This is the biggest wheat harvest that I have ever seen. I've got wheat in the barn, wheat in the yard and wheat in the church. If I sell all of it, I can pay for the harvest.

== m3301 bulletin farm from:1933-01 before:1933-02
The Ten-Cent Sale
Clem Yoder: In Iowa and Nebraska, when a bank sells a farm, the neighbors come and bid ten cents for each cow. Nobody else dares to bid. Then they give everything back to the farmer. Hm.

== m3305 bulletin farm from:1933-05-15 before:1933-06
Paid to Grow Less
Horace Pell: The government has a new farm law. It will pay us if we plant less wheat. I've planted for forty years, and nobody ever paid me properly for that.

== m3310 bulletin farm from:1933-10-15 before:1933-11
Money for Corn
Clem Yoder: The government will lend you forty-five cents on each bushel of corn. If the price goes up, you sell the corn and pay the money back. If it doesn't, they keep the corn. Hm. I read that twice.

== m3311 bulletin weather from:1933-11-13 before:1933-11-20
Dust From the North
June Hadley: The storm on Sunday began in the Dakotas, and its dust has fallen as far away as New York State. If you cough at night, hang a wet sheet over the window, and come and see me.`),
...more('bayou',['Harmon Hale','Lucille Broussard'],`
== m3009 bulletin farm from:1930-09 before:1930-10
The Price of Cotton
Harmon Hale: Cotton is ten cents a pound this week. Last September it was eighteen. Pick it anyway, because the bank wants its money next month.

== m3011 bulletin news from:1930-11-18 before:1930-12
Banks Closed in Arkansas
Harmon Hale: Dozens of banks in Arkansas closed their doors this week. If you have money in one of them, the examiner says that you must wait. He does not say how long.

== m3101 bulletin news from:1931-01-05 before:1931-02
Hungry Farmers in Arkansas
Harmon Hale: In the town of England, Arkansas, several hundred farmers came in on Saturday and asked for food. The Red Cross had run out of the forms that they had to sign.
Harmon Hale: The storekeepers gave them food without a form, and everybody went home quietly.

== m3109 bulletin farm from:1931-09 before:1931-11
What a Picker Earns
Harmon Hale: This fall a picker gets about thirty-five cents for a hundred pounds of cotton. A strong man can pick two hundred pounds, if he starts at sunrise and stops at sunset. That is seventy cents for the day.

== m3201 bulletin news from:1932-01-13 before:1932-02
A Lady in the Senate
Lucille Broussard: Arkansas has elected a lady to the Senate! Her name's Mrs. Hattie Caraway. I told Harmon that they should ask me next, and he's gone out to look at his mule.

== m3404 bulletin farm from:1934-04-22 before:1934-05-20
The Cotton Law
Harmon Hale: There is a new cotton law. Each county may sell only so many bales, and each farmer gets a part of that number. If you sell more, you pay a tax of half the price. I have the forms, and there are nine of them.`),
...more('elm',['Lucius Bright','Pastor Greer'],`
== m3104 bulletin news hours:22-3 from:1931-04-10 before:1931-05
Scottsboro
Lucius Bright: At Scottsboro, Alabama, eight Black boys and young men have been sentenced to death. They were taken off a freight train on the twenty-fifth of March. Their trials took four days.
Lucius Bright: They say that they did nothing, and a great many people believe them. My mother asked me if I'm safe on the trains. I work on the trains, and I didn't know what to tell her.

== m3205 bulletin news hours:22-3 from:1932-05-03 before:1932-06
Dr. Nixon of El Paso
Lucius Bright: Dr. L. A. Nixon of El Paso went to vote in the Democratic primary, and they sent him away because he's Black. On Monday the Supreme Court said that he was right and Texas was wrong.
Lucius Bright: The party is already looking for another way to keep us out. Dr. Nixon says that he'll go and vote anyway.

== m3210 show talk hours:22-3 from:1932-10-15 before:1932-12
A Song About a Dime
Lucius Bright: There's a new song from New York, about a man who built a railroad and now asks strangers for a dime. I see that man every night, at every station from here to St. Louis.

== m3211 bulletin news hours:22-3 from:1932-11-13 before:1932-12
A New Trial
Lucius Bright: The Supreme Court says that the Scottsboro boys must have a new trial, because nobody gave them a proper lawyer. They've been in prison for nineteen months. They're still in prison tonight.

== m3212 show talk hours:22-3 from:1932-12 before:1932-12-26
Come In and Get Warm
Pastor Greer: The chapel at Eagle Ford stays open all night until New Year. We have a stove, forty blankets and hot coffee. Nobody will ask you what you did to need them.`),
];
