import {items} from './_kit.js';
// For fences and pawnbrokers. sell is what a fair fence gives in ordinary times; price is the ticket in a window. hot things lose value where they were stolen: see balance:fence.
// return: the person who would be glad to have it back.
export default items('valuable',`
pocket_watch|Pocket watch|14.00|6.00|.12|6|gift=10 tool=time|counter|A good watch that belonged to a railroad man.
watch_silver|Silver hunter watch|21.00|9.00|.14|4|tool=time|-|A silver watch with a lid. There is a photograph of a girl inside.
gold_watch|Gold watch|75.00|36.00|.13|3|tool=time gift=20|hot|Solid gold. A railroad gave it to somebody for forty years of work.
wristwatch|Lady's wristwatch|24.00|10.00|.04|4|tool=time gift=18|hot|A very small watch made of white gold.
wedding_ring|Gold ring|18.00|8.00|.01|8|-|-|There are two names and a date inside.
signet_ring|Signet ring|16.00|7.00|.02|4|-|-|A ring with the owner's initials on it, so people can find out whose it was.
diamond_ring|Diamond ring|140.00|70.00|.01|4|gift=30|hot|A real diamond. It is worth a lot of money.
diamonds|Loose diamonds|320.00|170.00|.02|3|-|hot shape=envelope|A few small diamonds in a folded paper. Easy to hide and worth a fortune.
sapphire_pin|Sapphire bar pin|95.00|44.00|.02|2|gift=26|hot|A blue stone in platinum. A present for a twentieth wedding anniversary.
necklace|Pearl necklace|60.00|28.00|.06|4|gift=26|hot|Real pearls.
paste_necklace|Paste necklace|11.00|1.50|.08|4|gift=12|-|False pearls. They look real, but a jeweler sees the difference.
brooch|Cameo brooch|22.00|10.00|.03|5|gift=14|-|A piece of jewelry with a lady's face carved in shell.
locket|Gold locket|13.00|5.50|.02|6|gift=12|-|A small gold case with two photographs in it.
earrings_garnet|Garnet earrings|12.50|5.00|.01|5|gift=13|-|Old dark red stones.
cufflinks|Pair of cufflinks|9.00|3.80|.02|6|gift=8|-|Black stones in gold, for a man's shirt.
stickpin|Horseshoe stickpin|15.00|6.50|.01|4|gift=8|-|A pin for a necktie, with six small diamonds. A seventh is missing.
cigarette_case|Silver cigarette case|17.00|7.50|.15|3|gift=12|-|There is a dent in it from a small bullet.
hip_flask|Silver flask|8.50|3.50|.2|3|gift=9|-|For whiskey. It fits in a trouser pocket.
silverware|Table silver|24.00|10.00|2.7|3|-|-|Knives, forks and spoons for six people.
silver_teapot|Silver tea service|48.00|21.00|4.5|1|-|hot|A teapot, a milk jug and a sugar bowl.
candlesticks|Silver candlesticks|30.00|13.00|3.1|2|gift=20|-|Two heavy candlesticks from a church.
communion_cup|Communion cup|26.00|6.00|.6|1|-|hot|Stolen from a church. Most dealers do not want to buy it.
gold_tooth|Gold tooth|3.50|1.60|.01|4|-|-|Somebody's tooth. It is real gold.
gold_coins|Roll of double eagles|205.00|190.00|.34|6|cash=200|-|Ten gold coins of twenty dollars each.
> 1933-05-01 price=215 sell=165 | Ten gold coins. Since May 1933 it has been against the law to keep them, so sell them quietly.
> 1934-02-01 price=338 sell=255 | Ten gold coins. They are still illegal, but the price of gold has gone up, so they are worth more.
gold_dust|Poke of gold dust|52.00|34.00|.09|2|-|-|A small bag with three ounces of gold. Somebody hid it in a mattress.
silver_coins|Sack of silver dollars|100.00|95.00|2.7|6|cash=100|shape=sack|A hundred silver dollars. Heavy and noisy.
coin_collection|Coin collection|45.00|19.00|1.2|1|-|-|Old coins that a schoolteacher collected.
bonds|Bearer bonds|500.00|200.00|.1|5|-|hot shape=paper|Papers worth five hundred dollars to whoever holds them. Only some dealers will buy them.
liberty_bonds|Liberty bonds|100.00|62.00|.05|6|-|hot shape=paper|Somebody bought them from the government to help pay for the World War.
stock_certificates|Stock certificates|.10|.05|.3|2|-|shape=paper|Shares in a company that went bankrupt. Worthless now.
registered_mail|Registered mail|60.00|28.00|.9|4|-|hot shape=envelope|Letters with money in them. Stealing mail is a serious crime.
fur_coat|Fur coat|110.00|45.00|2.7|1|outfit=bonnie_coat gift=30|hot shape=cloth|Dyed muskrat fur. It looks like mink.
mink_stole|Mink stole|165.00|68.00|1.1|1|gift=34|hot shape=cloth|A real mink scarf. Very expensive.
typewriter|Typewriter|35.00|14.00|8.2|1|gift=22 write=2|hot shape=machine|You can carry it in its case. Many people would like one.
adding_machine|Adding machine|46.00|16.00|11|1|gift=14|hot shape=machine|Banks use it to count. Heavy.
cash_register|Brass cash register|55.00|18.00|38|1|-|hot shape=machine|A whole cash register. Heavy, and hard to hide.
sewing_machine|Sewing machine|32.00|12.00|17|1|gift=40|hot shape=machine|Many families live from sewing. For them it is a wonderful present.
microscope|Brass microscope|40.00|15.00|4.2|1|gift=20|hot shape=machine|It was stolen from Parkland hospital. Dr. Voss would like to have it back.
saxophone_alto|Alto saxophone|34.00|14.00|2.6|1|gift=24 music=3|hot shape=instrument|A good saxophone.
violin|Violin|28.00|11.00|.5|1|gift=20 music=3|hot shape=instrument|A cheap violin with a false Italian label.
painting|Small oil painting|90.00|34.00|2.7|1|gift=18|hot shape=frame|A picture of flowers in the evening.
painting_dutch|Dutch cows, in oils|640.00|210.00|9|1|-|hot shape=frame|A very old picture of six cows. It is worth a lot.
porcelain_dog|Pair of china dogs|7.00|2.40|1.6|2|gift=9|-|Two dogs made of china. One has been broken and glued.
mantel_clock|Mantel clock|19.00|7.00|4.8|1|gift=12|-|It strikes every quarter of an hour, so it can give you away.
opera_glasses|Opera glasses|10.50|4.00|.25|1|tool=glasses power=3 gift=10|-|Small glasses for the theater. You can see a little farther with them.
ivory_chess|Ivory chess set|38.00|15.00|1.4|1|gift=20|-|A valuable chess set. One piece is missing, and somebody has used a thimble instead.
medal_war|Service medal|2.00|.60|.04|4|-|-|Somebody won it in the World War and had to sell it.
stamp_album|Stamp album|24.00|9.00|1.3|1|gift=12|shape=book|A collection of stamps. None of them is very rare.
rare_book|First edition|31.00|11.00|.7|1|gift=16|shape=book|A valuable old book that nobody has ever read.
heirloom|Family Bible|5.00|.50|2.4|1|return=1|shape=book|A family has written its births and deaths in it since 1851. They would be glad to have it back.
wooden_leg|Artificial leg|9.00|1.00|3|1|return=1|shape=long_tool|Somebody needs this. Perhaps you can give it back.
dentures|Set of false teeth|4.00|.20|.1|1|return=1|-|Somebody cannot eat without these.
safe_deposit_letters|Bundle of letters|0|1.00|.3|2|return=1 blackmail=1|shape=envelope|Secret love letters from a bank safe. The owner would pay to get them back.
championship_belt|Boxing belt|26.00|9.00|2.2|1|return=1|-|A boxer's prize for second place. He would like to have it back.
strongbox_small|Locked cash box|0|3.00|3.5|1|open=1|shape=box|There is something in it. Break it open, or pick the lock.
`);
