import {items} from './_kit.js';
// For fences and pawnbrokers. sell is what a fair fence gives in ordinary times; price is the ticket in a window. hot things lose value where they were stolen: see balance:fence.
// return: the person who would be glad to have it back.
export default items('valuable',`
pocket_watch|Pocket watch|14.00|6.00|.12|6|gift=10 tool=time|counter|Somebody's railroad watch. It is right, and he will be late.
watch_silver|Silver hunter watch|21.00|9.00|.14|4|tool=time|-|A lid that clicks. Inside the lid, a girl in a hat, about 1905.
gold_watch|Gold watch|75.00|36.00|.13|3|tool=time gift=20|hot|Eighteen-carat case, seventeen jewels, forty years' service to a railroad that did not last them.
wristwatch|Lady's wristwatch|24.00|10.00|.04|4|tool=time gift=18|hot|White gold, no bigger than a dime. You have to ask it twice.
wedding_ring|Gold ring|18.00|8.00|.01|8|-|-|Engraved. Best not to read it.
signet_ring|Signet ring|16.00|7.00|.02|4|-|-|Three initials. Two of them match the letterhead.
diamond_ring|Diamond ring|140.00|70.00|.01|4|gift=30|hot|Three-quarters of a carat, and a little window behind it to make it look like more.
diamonds|Loose diamonds|320.00|170.00|.02|3|-|hot shape=envelope|A paper fold of small stones. Nothing in the world looks so much like nothing.
sapphire_pin|Sapphire bar pin|95.00|44.00|.02|2|gift=26|hot|Cornflower blue, platinum front, gold back, somebody's twentieth anniversary.
necklace|Pearl necklace|60.00|28.00|.06|4|gift=26|hot|Cultured, but the fence does not mind.
paste_necklace|Paste necklace|11.00|1.50|.08|4|gift=12|-|Glass and fish scale. Mr. Clore could not tell you which it is, because he can.
brooch|Cameo brooch|22.00|10.00|.03|5|gift=14|-|Carved shell in a gold mount. A lady looking left, away from whatever happened.
locket|Gold locket|13.00|5.50|.02|6|gift=12|-|Two photographs, one cut to fit in a hurry.
earrings_garnet|Garnet earrings|12.50|5.00|.01|5|gift=13|-|Old stones, new hooks. Bohemian, says Sol, who says it of everything red.
cufflinks|Pair of cufflinks|9.00|3.80|.02|6|gift=8|-|Onyx. A gift from the firm. The firm is now a shoe store.
stickpin|Horseshoe stickpin|15.00|6.50|.01|4|gift=8|-|Seven chip diamonds, one missing, which is where the luck got out.
cigarette_case|Silver cigarette case|17.00|7.50|.15|3|gift=12|-|Has a dent the size of a .22 and a story the size of a house.
hip_flask|Silver flask|8.50|3.50|.2|3|gift=9|-|Curved to fit a judge.
silverware|Table silver|24.00|10.00|2.7|3|-|-|Service for six, wrapped in a tablecloth.
silver_teapot|Silver tea service|48.00|21.00|4.5|1|-|hot|Pot, jug, basin, and a crest that is mostly a goose.
candlesticks|Silver candlesticks|30.00|13.00|3.1|2|gift=20|-|Heavier than they look, and emptier than an altar looks without them.
communion_cup|Communion cup|26.00|6.00|.6|1|-|hot|Silver, worn thin on one side by three generations of the same mouths. Most fences would sooner not.
gold_tooth|Gold tooth|3.50|1.60|.01|4|-|-|Do not ask. Sol did not ask either, he just moved the tray.
gold_coins|Roll of double eagles|205.00|190.00|.34|6|cash=200|-|Ten, at twenty dollars each. Money, in the old sense.
> 1933-05-01 price=215 sell=165 | Ten double eagles. Since the first of May it has been a crime to keep them, so everyone who has them has buried them.
> 1934-02-01 price=338 sell=255 | Ten double eagles, still a crime to keep. The President has said gold is thirty-five dollars an ounce, and every fence in Texas can multiply.
gold_dust|Poke of gold dust|52.00|34.00|.09|2|-|-|Three ounces, out of a mattress in Hot Springs. There is no gold in Arkansas.
silver_coins|Sack of silver dollars|100.00|95.00|2.7|6|cash=100|shape=sack|A hundred cartwheels. Six pounds of spending money, and it sings when you run.
coin_collection|Coin collection|45.00|19.00|1.2|1|-|-|In a cigar box, each one in an envelope, each envelope in a schoolmaster's hand.
bonds|Bearer bonds|500.00|200.00|.1|5|-|hot shape=paper|Good as cash to a man with the right friends.
liberty_bonds|Liberty bonds|100.00|62.00|.05|6|-|hot shape=paper|From the last war, bought by a farmer to help. Twenty dollars a year ago was twenty dollars, says Sol, and today I am generous.
stock_certificates|Stock certificates|.10|.05|.3|2|-|shape=paper|Forty shares of something with an eagle on it. Bessie lines her peach boxes with them.
registered_mail|Registered mail|60.00|28.00|.9|4|-|hot shape=envelope|Money orders and somebody's inheritance. A federal matter.
fur_coat|Fur coat|110.00|45.00|2.7|1|outfit=bonnie_coat gift=30|hot shape=cloth|Muskrat, dyed to look like mink and doing its best.
mink_stole|Mink stole|165.00|68.00|1.1|1|gift=34|hot shape=cloth|Three of them, biting one another's tails, much like the board of the Merchants Bank.
typewriter|Typewriter|35.00|14.00|8.2|1|gift=22 write=2|hot shape=machine|A portable, in a case. It goes ding. Four people in three states have asked you for that ding.
adding_machine|Adding machine|46.00|16.00|11|1|gift=14|hot shape=machine|Pull the handle and it tells you the truth. Banks keep it in the back.
cash_register|Brass cash register|55.00|18.00|38|1|-|hot shape=machine|You took the whole thing. That is one way of doing it.
sewing_machine|Sewing machine|32.00|12.00|17|1|gift=40|hot shape=machine|Treadle head, gold scrolls. In half the houses on the river it is the only thing that earns.
microscope|Brass microscope|40.00|15.00|4.2|1|gift=20|hot shape=machine|Parkland's. Dr. Voss knows its number by heart.
saxophone_alto|Alto saxophone|34.00|14.00|2.6|1|gift=24 music=3|hot shape=instrument|Eleven or fourteen dollars gets one out of Sol Adler's window, depending on who died.
violin|Violin|28.00|11.00|.5|1|gift=20 music=3|hot shape=instrument|A label inside says Cremona. The label is from Chicago.
painting|Small oil painting|90.00|34.00|2.7|1|gift=18|hot shape=frame|Bluebonnets at dusk. There is one like it in every bank president's front hall, and he painted none of them.
painting_dutch|Dutch cows, in oils|640.00|210.00|9|1|-|hot shape=frame|Six cows, one cloud, a very old varnish. It hung over a wall safe, which did it no harm at all.
porcelain_dog|Pair of china dogs|7.00|2.40|1.6|2|gift=9|-|Staffordshire. One has been glued. They have both been told about it.
mantel_clock|Mantel clock|19.00|7.00|4.8|1|gift=12|-|Westminster chimes. It will go off in the sack.
opera_glasses|Opera glasses|10.50|4.00|.25|1|tool=glasses power=3 gift=10|-|Mother-of-pearl. Bring a hold-up in the balcony quite close.
ivory_chess|Ivory chess set|38.00|15.00|1.4|1|gift=20|-|One bishop is a thimble. Two people in this story would weep to own it.
medal_war|Service medal|2.00|.60|.04|4|-|-|Silver, on a ribbon. Worth sixty cents, so do not look at anyone like that.
stamp_album|Stamp album|24.00|9.00|1.3|1|gift=12|shape=book|One upside-down aeroplane would make a man rich. This has eleven, all the right way up.
rare_book|First edition|31.00|11.00|.7|1|gift=16|shape=book|Uncut. He never opened it, but he knew what it cost.
heirloom|Family Bible|5.00|.50|2.4|1|return=1|shape=book|Births and deaths back to 1851. You could take it back.
wooden_leg|Artificial leg|9.00|1.00|3|1|return=1|shape=long_tool|Willow and brass. In a pawnshop window there is no sadder thing, and there is always one.
dentures|Set of false teeth|4.00|.20|.1|1|return=1|-|They are looking at you.
safe_deposit_letters|Bundle of letters|0|1.00|.3|2|return=1 blackmail=1|shape=envelope|Tied with blue ribbon. Kept in a bank, which tells you what sort of letters.
championship_belt|Boxing belt|26.00|9.00|2.2|1|return=1|-|Brass and red velvet. SECOND PLACE is on the back, where it does not show.
strongbox_small|Locked cash box|0|3.00|3.5|1|open=1|shape=box|Rattles. Force it, pick it, or sell it to an optimist.
`);
