// The day in the world, 3: what the papers print in a week without news of the outlaws, one piece a month, January 1930 to May 1934. The street: ../dialogue_barks/by_month.js, the radio: ../radio/by_month.js.
// Which of it is true, with sources: docs/HISTORY.md, "The day in the world". Format: _kit.js.
import {stories} from './_kit.js';
const next=m=>{const[y,n]=m.split('-').map(Number);return n===12?`${y+1}-01`:`${y}-${String(n+1).padStart(2,'0')}`};
// "2026-01[-dd] paper", headline, body. Printed from that day to the end of the month, before the pieces that fit any week.
const months=text=>stories(text.trim().split(/\n(?=\d{4}-\d\d)/).map(b=>{const[h,...r]=b.split('\n'),[d,p]=h.split(' ');return`== month_${d.slice(2,7).replace('-','')} quiet ${p} from:${d} before:${next(d.slice(0,7))} weight:6\n${r.join('\n')}`}).join('\n'));
export default months(`
1930-01 dispatch
TALKING PICTURES COST MUSICIANS THEIR JOBS
Movies have sound now, and the theaters no longer need music. Eleven musicians in Dallas lost their jobs this month. One of them now sells tickets at the theater where he used to play the piano.
1930-02 courier
NEW SOUND, OLD STAIRS
The Palace has new machines for talking pictures. Black customers must still use the side door, climb three flights of stairs and sit in the balcony. "I can hear the picture now," said one of them, "but I would like to see it too."
1930-03 ledger
BANKERS EXPECT BETTER TIMES IN SIXTY DAYS
Bankers from five states met in Dallas on Monday. They agree that business will be better in sixty days. They said the same sixty days ago.
1930-04 messenger
COTTON OR CORN?
Farmers at the Mercantile argued all Saturday about what to plant. Cotton sells badly, but the bank only lends money for cotton. Nobody won the argument, and everybody stayed for pie.
1930-05-16 argus
AIRLINE HIRES NURSES
An airline has hired eight nurses to take care of its passengers between San Francisco and Chicago. They serve cold chicken and coffee. They also carry a railroad timetable, in case the airplane has to land.
1930-06-18 plainsman
NEW TAX ON FOREIGN GOODS
President Hoover has signed a law that puts high taxes on goods from other countries. He says that it will help farmers. Other countries now say that they will tax our wheat.
1930-07 dispatch
MIDGET GOLF ON EVERY CORNER
There are so many midget golf courses in Dallas now that people play on roofs and in empty stores. It is cheap, and there is time for it. Two pastors ask that nobody play on Sundays.
1930-08 messenger
CHURCHES PRAY FOR RAIN
Five churches will pray for rain together on Wednesday at seven o'clock. Sister Odessa asks everybody to bring an umbrella, to show that they mean it.
1930-09-28 dispatch
BOBBY JONES WINS FOURTH TITLE IN ONE YEAR
Bobby Jones of Atlanta has won all four of the great golf championships this year. No man has done that before. He is a lawyer, and he plays without pay.
1930-10-06 ledger
NOBODY BELIEVED JOINER
The big oil companies said that there was no oil in East Texas. A man of about seventy, with old tools and borrowed money, has now found it there. The big companies are buying land around his well.
1930-11 courier
WHO MAY VOTE IN TEXAS?
Texas chose a governor this month. But the real choice is made in the Democratic primary in summer, and Black citizens are turned away from it. Dr. L. A. Nixon of El Paso is still fighting this in court.
1930-12 argus
MAYOR SAYS NOBODY IN JOPLIN IS HUNGRY
Mayor Clodfelter told visitors on Friday that nobody in Joplin is hungry. He said it in front of the soup kitchen, and the people in the line asked him to step aside.
1931-01 dispatch
OIL FOUND AT KILGORE TOO
There is oil at Kilgore as well. Farmers who could not pay for shoes at Christmas have sold the oil under their land. A bed for one night there now costs as much as a week's rent did last month.
1931-02 plainsman
TOO MUCH WHEAT, TOO LITTLE BREAD
The grain elevators are full of last year's wheat, and the government asks farmers to plant less. This paper would like to know why people in the cities are standing in line for bread.
1931-03-20 argus
SIX WEEKS FOR A DIVORCE
Nevada has a new law. Anybody who has lived there for six weeks can get a divorce. The state has also made gambling legal, so that people have something to do for six weeks.
1931-04-13 courier
FORTY-ONE DOLLARS FOR SCOTTSBORO
Three churches in Dallas have collected forty-one dollars to pay lawyers for the eight young men who were sentenced to death at Scottsboro, Alabama. Most of it came in nickels.
1931-05 ledger
TOO MUCH OIL, SAY OIL COMPANIES
The big companies want the governor to limit the oil that is taken out of the ground in East Texas. Small owners say no. "I waited sixty years for this," said one farmer, "and I won't turn it off."
1931-06-06 dispatch
CAPONE FORGOT HIS TAXES
The government says that Al Capone of Chicago earned more than a million dollars and paid no tax on it. He faces prison for that. Nobody has been able to prove anything else against him.
1931-07-02 plainsman
OKLAHOMA MAN FLIES AROUND THE WORLD
Wiley Post of Oklahoma and his navigator Harold Gatty have flown around the world in less than nine days. Mr. Post has only one eye. He lost the other in the oil fields, and bought his first airplane with the money he got for it.
1931-08-20 messenger
GOVERNOR LONG WANTS NO COTTON NEXT YEAR
Governor Huey Long has asked all the southern states to plant no cotton at all next year, so the price will go up. Texas has not agreed. Our farmers ask what they would live on until then.
1931-09-23 lamp
TEN PERCENT LESS FOR EVERYBODY BUT THE BOSS
The great steel company has cut wages by ten percent, and our mine says that it must do the same. A man who earned three dollars a day will get two dollars and seventy cents. The directors will get what they got last year.
1931-10-11 argus
ST. LOUIS WINS WORLD SERIES
The St. Louis Cardinals have beaten Philadelphia, four games to three. Pepper Martin of Oklahoma made twelve hits and stole five bases. He says that he learned to run by chasing rabbits.
1931-11 courier
TEN YEARS' WORK, TEN MINUTES' NOTICE
Two hotels in Dallas have sent away their Black waiters and porters and given the jobs to white men who need work. Some had been there for ten years. "They told me that they were sorry," said one, "and then they asked for my jacket."
1931-12 dispatch
FORTY MEN WANT TO BE SANTA CLAUS
Farquhar's needed one Santa Claus this year, and forty men came. Nine of them had brought their own beards. The job lasts three weeks, and it pays a dollar a day and lunch.
1932-01-23 ledger
TWO BILLION DOLLARS FOR BANKS AND RAILROADS
A new government office will lend up to two billion dollars to banks and railroads. Mr. Harlan Whitlock calls it a wise law. Asked about loans for people without work, he said that those would make them lazy.
1932-02-16 argus
AMERICANS WIN MOST MEDALS IN THE SNOW
The winter Olympic Games at Lake Placid, New York, are over. The Americans won more medals than any other country. There was too little snow, and some had to be brought from the woods by truck.
1932-03 dispatch
PAWNSHOPS FULL OF WEDDING RINGS
The pawnshops of Dallas can hardly take any more. One owner has two hundred and twelve wedding rings. He no longer takes radios, he says, but he cannot send away a woman who has pulled off her ring at the door.
1932-04 plainsman
SCHOOL CLOSES SIX WEEKS EARLY
The county has no money left for teachers, so the school will close on Friday, six weeks early. Mrs. Beecham will keep teaching in her kitchen. Children should bring a chair.
1932-05-20 ledger
VETERANS RIDE TO WASHINGTON
Hundreds of men who fought in the World War are on their way to Washington. They were promised a payment for the year 1945, and they want it now. They have no money for tickets, so they ride on freight trains.
1932-06 messenger
LETTERS WILL COST THREE CENTS
From the sixth of July you will need a three-cent stamp for a letter. It has been two cents for thirteen years. Mrs. Broussard at the post office asks us to say that it was not her idea.
1932-07 plainsman
WHEAT COSTS SIXTY CENTS TO GROW, SELLS FOR TWENTY-FIVE
A farmer in this county spends about sixty cents to grow a bushel of wheat, and gets twenty-five for it. The more he grows, the more he loses. Several men have worked this out with a pencil and gone fishing.
1932-08 dispatch
ARMY BURNS VETERANS' CAMP
Soldiers with tear gas have driven thousands of veterans and their families out of Washington and burned their huts. "I wore that uniform," said a Dallas man who was there. "I never thought I would run away from it."
1932-09 courier
SIXTY JOBS, FOUR FOR US
The county is building a road with relief money, and sixty men work on it. More than a thousand Black men asked for that work, and four of them got it. Everybody pays the tax for the road.
1932-10-03 dispatch
YANKEES WIN, AND RUTH POINTS
The Yankees have beaten Chicago in all four games of the World Series. In the third game Babe Ruth held up a finger and then hit a home run. Half the people there say that he pointed to the place. The other half say that he was only counting.
1932-11 lamp
CORN IN THE STOVE, NO BREAD ON THE TABLE
Corn is so cheap that some farmers in Iowa burn it in their stoves instead of coal. In our street people have no coal and no corn. It is four hundred miles from their stove to our table, and nobody will pay for the train.
1932-12 messenger
OLD TOYS WANTED
There is no money for new toys this year. Bring your children's old ones to the church hall on Saturday and take somebody else's home. Sister Odessa has washed eleven dolls already.
1933-01 ledger
BIDDERS PAY TEN CENTS FOR A COW
At farm sales in the north the neighbors now stand close together and bid only a few cents, so the bank gets nothing. Mr. Harlan Whitlock calls this robbery. The farmers use the same word for something else.
1933-02-16 dispatch
SHOTS FIRED AT ROOSEVELT
A man fired a pistol at Mr. Roosevelt in Miami on Wednesday night. He missed him, but Mayor Cermak of Chicago and four others were hit. A woman in the crowd pushed against the gunman's arm.
1933-03-16 ledger
MONEY COMES BACK TO THE BANKS
The banks that have been found sound are open again. Bankers feared that everybody would take money out. Instead people stood in line to bring it back. One lady had kept four hundred dollars in a flour can.
1933-04 dispatch
GIANT APE CLIMBS HIGHEST BUILDING
In the movie "King Kong" a giant ape carries a lady to the top of the Empire State Building. The studio will not say how it was done. A lady in the third row on Saturday screamed louder than the one in the movie.
1933-05-28 argus
WORLD'S FAIR OPENS IN CHICAGO
A World's Fair has opened in Chicago. Its lights were switched on with the light of a star, which was caught in a telescope. The train from Joplin and one night in a hotel cost as much as a miner earns in a week.
1933-06 plainsman
COWS EAT THISTLES
The grass is gone, so farmers cut young thistles and feed them to their cows with a little salt. The cows do not like it, but they eat it. We hear that some families have tried them too.
1933-07-24 ledger
OIL MAN KIDNAPPED IN OKLAHOMA CITY
Two men with guns took Mr. Charles Urschel, a rich oil man, from the porch of his house on Saturday night. He was playing cards with his wife and friends. The police have found no trace of him.
1933-08 courier
NO EAGLE AT THE KITCHEN DOOR
The new wage rules do not cover cooks, maids or farm hands. In Dallas that is the work which most Black women can get. So the blue eagle hangs in the front window, and at the back door the pay is what it was.
1933-09-11 courier
OUR BEST PLAYERS MEET IN CHICAGO
The best Black baseball players of the country played in Chicago on Sunday, West against East. The West won, eleven to seven, and nearly twenty thousand people watched. The big leagues still do not let any of these men play.
1933-10 dispatch
EVERYBODY SINGS ABOUT THE WOLF
A cartoon about three little pigs is only eight minutes long, but people ask for it again and again. Its song, "Who's Afraid of the Big Bad Wolf?", is sung in schools, stores and streetcars. Teachers ask parents to teach children another one.
1933-11-15 argus
FOUR HUNDRED JOBS FOR JOPLIN
The new C.W.A. will give work to four hundred men in Joplin this winter. They will repair roads and schools. Eleven hundred men stood in line for the jobs on the first morning.
1933-12-06 dispatch
PROHIBITION ENDS, BUT NOT IN TEXAS
Prohibition ended at half past four on Tuesday afternoon, after nearly fourteen years. Texas still has its own law against whiskey, so nothing changes here. Several citizens have asked this paper how far it is to Louisiana.
1934-01 plainsman
NO SNOW, NO RAIN, NO WHEAT
Hardly any snow has fallen on the county this winter. The wheat has not come up, so nothing holds the soil. When the wind blows in spring, the editor says, please look for your farm in Kansas.
1934-02 ledger
GOLD COSTS THIRTY-FIVE DOLLARS
The government now pays thirty-five dollars for an ounce of gold. Last year it was less than twenty-one. People who obeyed the law and handed in their gold last spring have written to this paper about it.
1934-03-21 argus
WOMAN PITCHES FOR BIG LEAGUE TEAM
Babe Didrikson of Texas pitched one inning for the Philadelphia Athletics against Brooklyn in Florida on Tuesday. It was a practice game, and Brooklyn did not get a hit. She has now won medals in running and throwing, and she says that she will try golf next.
1934-04 dispatch
DEAN PROMISES FORTY-FIVE WINS
Dizzy Dean of the St. Louis Cardinals says that he and his brother Paul will win forty-five games this year. Paul has never played in the big leagues before. "It's not boasting if you can do it," says Dizzy.
1934-05-12 plainsman
OUR SOIL FALLS ON NEW YORK
A great wind has carried dust from the Plains to Chicago, New York and Washington. In New York the lights were on at noon. For three years we have told Washington about the dust. Now they can see it for themselves.
`);
