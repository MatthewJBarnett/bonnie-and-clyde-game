// The day in the world, 1: what people in the street talk about, three things a month, January 1930 to May 1934. The radio and the papers of the same months: ../radio/by_month.js, ../news/by_month.js.
// Which of it is true, with sources: docs/HISTORY.md, "The day in the world". Format: _kit.js.
import {barks} from './_kit.js';
const next=m=>{const[y,n]=m.split('-').map(Number);return n===12?`${y+1}-01`:`${y}-${String(n+1).padStart(2,'0')}`};
const months=text=>barks('@civilian\n'+text.trim().replace(/^(\d{4}-\d\d)$/gm,(_,m)=>`> gossip from:${m} before:${next(m)}`));
export default months(`
1930-01
The water pipes froze in our whole street. I've never known a winter so cold.
The movie house has talking pictures now, so the piano player has lost his job.
My brother lost his savings in the stock market last October. He hasn't told his wife.
1930-02
Have you heard Greta Garbo talk? Her voice is very deep. I liked it.
They play "Happy Days Are Here Again" on the radio all day. I don't feel very happy.
The factory has sent half the men home. They say that it's only until spring.
1930-03
Scientists have found a new planet. It's so far away that you need a big telescope to see it.
There was a march in the city, of people without work. They only wanted jobs.
Next month a man from the government will come to count us all. He'll even ask if you own a radio.
1930-04
The census man came today. He asked how old I am, what I do, and if I have a radio.
Cotton brings less every month. My father doesn't know if he should plant it this year.
Eight men asked me for work this week, and I've only got a small farm.
1930-05
Did you hear about the tornado at Frost? It destroyed the whole middle of the town.
The new planet has a name now. An English girl of eleven thought of it. It's called Pluto.
An airline has hired nurses to look after the passengers. I still wouldn't go up in an airplane.
1930-06
We have a German heavyweight champion. The other man hit him too low, so he won lying on the floor!
Congress is putting a tax on everything from abroad. Who will buy our cotton then?
It's only June, and the creek's already dry.
1930-07
My boy has been sitting in a tree for four days. He says that boys all over the country are doing it.
It was over a hundred degrees again. The hens have stopped laying.
There's no work at the plant or at the mill. I walked eleven miles to find that out.
1930-08
Everybody plays midget golf now. My wife beat me by nine.
Our corn's dead. We cut it down and fed it to the cows.
They say that this drought goes all the way from here to Virginia.
1930-09
Bobby Jones has won all the big golf prizes this year, and he doesn't take any money for it.
I saw "All Quiet on the Western Front". It's about the war. Nobody spoke on the way home.
Cotton's down to ten cents a pound. That hardly pays the pickers.
1930-10
An old man called Joiner has found oil in East Texas. Everybody had told him that there wasn't any.
My cousin sold the oil under his farm for a used Ford. Now he's sorry.
Philadelphia won the World Series. I had a dollar on St. Louis.
1930-11
In New York, men in good coats are selling apples on the street for five cents.
Ross Sterling will be the new governor of Texas. He made his money in oil.
A lot of banks have closed in Arkansas. My aunt can't get her money out.
1930-12
We made all our presents ourselves this year. The children didn't mind.
A very big bank has failed in New York. If that one can fail, any bank can.
There's free soup every day at five. I never thought that I'd stand in that line.
1931-01
There's oil at Kilgore now, right under the farms. People sleep in their cars to be near it.
Farmers in Arkansas went into town and asked for food for their children. The stores gave it to them.
We've eaten nothing but cornmeal and beans since Christmas.
1931-02
I saw "Dracula" at the movies, and I slept with the lamp on.
Kilgore had a few hundred people before the oil. Now there are thousands, and most live in tents.
The Red Cross gave us flour and seed. I didn't want to take it, but I've got four children.
1931-03
"The Star-Spangled Banner" is our national song now, by law. I thought it always was.
In Nevada you can get a divorce after six weeks. My husband has asked what the train costs.
The bank wants its loan back before planting time. How can I plant without it?
1931-04
Eight Black boys have been sentenced to death in Alabama. The trials only took a few days.
Have you seen Charlie Chaplin in "City Lights"? Nobody talks in it, and I cried.
Gas has never been so cheap. It's because of all that oil in East Texas.
1931-05
They've finished the tallest building in the world in New York, but there's nobody to rent it.
In Kilgore they pay less for a barrel of oil than for a barrel of water.
My sister's teaching for nothing. The county says it'll pay her when it has money.
1931-06
The police couldn't catch Al Capone, so now they say that he didn't pay his taxes.
This is the best wheat I ever grew, and nobody will pay me enough for it.
A man offered to paint my whole house for a dinner.
1931-07
Wiley Post and Harold Gatty flew round the world in less than nine days. My mail takes longer.
Texas and Oklahoma are fighting about a bridge! Both governors have sent men with guns.
I got twenty-five cents for a bushel of wheat. That's one breakfast.
1931-08
There are soldiers in the East Texas oil fields. The governor sent them to shut down the wells.
Huey Long says that nobody should plant any cotton next year. He may be right.
It's too hot to sleep indoors. The whole street sleeps on the porch.
1931-09
I picked two hundred pounds of cotton yesterday, and got seventy cents for it.
From Monday I get ten percent less pay. The boss says that I'm lucky to have a job.
England has stopped paying in gold. I don't understand it, but my banker looks ill.
1931-10
Al Capone is going to prison for eleven years, because he didn't pay his taxes!
Pepper Martin won the World Series for St. Louis. He's from Oklahoma, and he runs like a rabbit.
Thomas Edison died. We put out our electric lamps for a minute, to remember him.
1931-11
We went to see "Frankenstein". My wife held my hand the whole time, and I was glad of it.
There's more cotton than anybody can sell. The yard of the gin is full of it.
Our bank closed on Tuesday. Everybody stood outside, and nobody said a word.
1931-12
They say that there'll be a new Ford in the spring. Nobody's buying a car until they've seen it.
We have a tree, but no presents to put under it. We'll sing instead.
My son's got a job for Christmas week, unloading the mail. It's only four days.
1932-01
Arkansas has elected a woman to the Senate! It's Mrs. Caraway. Her husband had the seat before he died.
My neighbor's farm was sold at the courthouse this morning, to pay the bank.
There were thirty men on the roof of that freight train. Some of them were only boys.
1932-02
They're holding winter Olympic Games in New York. I've never seen so much snow in a newsreel.
Men are building houses out of crates by the river. There are more of them every week.
My boss pays us in paper that only his own store will take.
1932-03
Somebody has stolen the Lindbergh baby! The whole country is looking for him.
Mr. Ford has a new car with eight cylinders. They'll show it at the end of the month.
Everything's cheap now. I wish I had some money to buy it with.
1932-04
Have you seen the new Tarzan film? He hardly says a word, but he swims beautifully.
I stood in line for an hour to look at the new Ford. I can't buy one, but looking's free.
The state can't pay its teachers. They get a piece of paper that says they'll be paid later.
1932-05
Amelia Earhart flew across the ocean all by herself! It took her fifteen hours.
Old soldiers are riding to Washington on freight trains, to ask for the money they were promised.
They kept a Black doctor in El Paso from voting. Now the Supreme Court says that he was right.
1932-06
There's a new tax of two cents on every check. I pay cash now.
Sharkey beat Schmeling, but everybody I know thinks that the German won.
There are thousands of old soldiers camping in Washington, with their wives and children.
1932-07
Mr. Roosevelt flew to Chicago in an airplane to make his speech! Nobody's ever done that before.
A letter costs three cents now instead of two. I'll have to write to my sister less often.
I went for ice at noon, and there wasn't any left. It's a hundred degrees.
1932-08
The army has driven the old soldiers out of Washington and burned their huts. They fought for this country!
Babe Didrikson's from Texas, and she's won two gold medals in Los Angeles!
Farmers in Iowa won't take their milk to market until they get a fair price for it.
1932-09
Ma Ferguson beat Governor Sterling, so Texas will have a woman governor again.
My boy has started school without shoes. So has half his class.
Cotton went up two cents, and everybody's as happy as if it was Christmas.
1932-10
Did Babe Ruth really point at the stands before he hit that home run? My brother swears he did.
Have you heard "Brother, Can You Spare a Dime?" My father has to leave the room when they play it.
They all promise us jobs. I'll believe it when I have one.
1932-11
Mr. Roosevelt has won nearly every state. Perhaps things will get better now.
I saw a film about a chain gang. They treat those men like animals.
The Supreme Court says that the Scottsboro boys must have a new trial.
1932-12
We've elected a new president, but he can't start until March. What do we do until then?
We had one orange each for Christmas, and the children were delighted.
You can get work in the stores the week before Christmas, if your shoes are good enough.
1933-01
At farm sales the neighbors bid ten cents for a cow, and then they give it back to the farmer.
Mr. Coolidge has died. He was the president before Hoover, and he never said much.
They've begun to build a bridge at San Francisco, right across the mouth of the bay.
1933-02
It was twenty-three below zero at Seminole! Even my grandfather has never seen that.
Somebody shot at Mr. Roosevelt in Miami. He wasn't hit, but the mayor of Chicago was.
All the banks in Michigan are closed. I took my money out of ours this morning.
1933-03
The president talked to us on the radio. It was as if he was sitting in our kitchen.
The grocer lets us write down what we owe him, because nobody can get any money.
The banks are open again. I've put my money back in, and I hope that I'm right.
1933-04
There's a giant ape in the new film. He climbs the tallest building in New York!
You have to give your gold to the bank now. They let you keep your wedding ring.
Young men can work for the government, planting trees. They get a dollar a day.
1933-05
There's a World's Fair in Chicago this summer. I'd love to see all those lights.
The government wants to pay farmers to grow less. I've never heard of such a thing.
The mill has called forty men back to work. It's the first good news in three years.
1933-06
From next year the government will pay you back if your bank fails. That's a good law.
It hasn't rained for so long that our cows are eating thistles.
My daughter wrote a hundred and four letters to ask for work. She got two answers.
1933-07
Primo Carnera's the new heavyweight champion. He's six and a half feet tall!
The government pays us to plow up our own cotton. It hurts me to do it.
The best players of both leagues played one game in Chicago, and Babe Ruth hit a home run.
1933-08
Every shop has a blue eagle in its window now. It means that they pay fair wages.
My husband works fewer hours now for the same money. It's the new law.
Cooks and maids don't get the new wages. I cook for a family, so I still get four dollars a week.
1933-09
You can buy beer in Texas again. It's weak, but it's beer.
A hurricane has destroyed half of Brownsville. The Red Cross is asking for blankets.
The best Black ball players had their own big game in Chicago. Nearly twenty thousand people came.
1933-10
The children sing "Who's Afraid of the Big Bad Wolf?" from morning until night.
The government will lend farmers forty-five cents on a bushel of corn. That's more than it sells for.
The New York Giants won the World Series. Nobody thought that they could.
1933-11
My brother has a job with the C.W.A., digging ditches. It's his first pay in two years.
The dust was so thick on Sunday that we lit the lamps at noon.
"Duck Soup" is the silliest film I've ever seen. I went twice.
1933-12
Prohibition is over! But Texas and Oklahoma are still dry, except for weak beer.
I bought real presents this year, with money that I'd earned.
My wife has bought a hat. It's her first new one since 1929.
1934-01
If your bank fails now, the government gives you your money back. I've opened an account.
Fred Astaire and Ginger Rogers dance in a new film. I could watch their feet all day.
We've had no snow and no rain. The wheat hasn't come up.
1934-02
The army flies the mail now, and the pilots keep crashing. Those poor boys.
An ounce of gold costs thirty-five dollars now. I've never had an ounce of gold.
"It Happened One Night" is the best film this year. We laughed so much!
1934-03
The C.W.A. stops at the end of the month. My brother doesn't know what he'll do then.
Bread has gone up again. It's eight cents a loaf.
Babe Didrikson has pitched against the big baseball teams this spring, and she got some of them out.
1934-04
There's a law now about how much cotton each farmer may sell.
Dizzy Dean says that he and his brother will win forty-five games this year. He always talks like that.
I dusted the table, and there was dust on it again before I'd put the cloth away.
1934-05
The dust from our fields blew all the way to New York, and out over the ocean.
We've had no real rain since last year. There's nothing left for the cattle to eat.
The dock workers in California are on strike. My cousin's one of them.
`);
