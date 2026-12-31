#include "BCEconomyTables.h"

#include "BCEconomyContent.h"
#include "Interfaces/BCInteractionInterface.h"

namespace
{
	FBCItemEffect Heal(float Value) { FBCItemEffect E; E.Heal = Value; return E; }
	FBCItemEffect Tool(const TCHAR* Value) { FBCItemEffect E; E.Tool = Value; return E; }
	FBCItemEffect Gift(float Value) { FBCItemEffect E; E.Gift = Value; return E; }
	FBCItemEffect Carry(float Value) { FBCItemEffect E; E.Carry = Value; return E; }
	FBCItemEffect Armor(float Value) { FBCItemEffect E; E.Armor = Value; return E; }
	FBCItemEffect Mask() { FBCItemEffect E; E.bMask = true; return E; }
	FBCItemEffect Fuel(float Value) { FBCItemEffect E; E.Fuel = Value; return E; }
	FBCItemEffect Tyres() { FBCItemEffect E; E.bTyres = true; return E; }
	FBCItemEffect Plates() { FBCItemEffect E; E.bPlates = true; return E; }

	/** Prices in cents of 1932. */
	TMap<FName, FBCItemDef> MakeItems()
	{
		TMap<FName, FBCItemDef> Items;
		const auto Item = [&Items](const TCHAR* Id, const TCHAR* Name, EBCItemKind Kind, int32 Price, int32 Sell, float Weight, const TCHAR* Text, const FBCItemEffect& Effect = FBCItemEffect())
		{
			FBCItemDef& Def = Items.Add(FName(Id));
			Def.Id = Id;
			Def.Name = Name;
			Def.Text = Text;
			Def.Kind = Kind;
			Def.Price = Price;
			Def.Sell = Sell;
			Def.Weight = Weight;
			Def.Effect = Effect;
			Def.KindName = Kind == EBCItemKind::Valuable ? FName(TEXT("valuable")) : Kind == EBCItemKind::Gift ? FName(TEXT("gift")) : NAME_None;
		};
		Item(TEXT("sandwich"), TEXT("Baloney sandwich"), EBCItemKind::Food, 10, 2, 0.32f, TEXT("Two slabs of bread and a slice of something. Clyde ate these in the car."), Heal(14.f));
		Item(TEXT("canned_beans"), TEXT("Can of beans"), EBCItemKind::Food, 8, 2, 0.32f, TEXT("Eaten cold, off a knife."), Heal(18.f));
		Item(TEXT("apple"), TEXT("Apple"), EBCItemKind::Food, 3, 1, 0.32f, TEXT("Five cents on the corner, three at the grocer."), Heal(7.f));
		Item(TEXT("jerky"), TEXT("Beef jerky"), EBCItemKind::Food, 15, 5, 0.32f, TEXT("Keeps for a month in a glovebox."), Heal(16.f));
		Item(TEXT("pie"), TEXT("Slice of pecan pie"), EBCItemKind::Food, 15, 3, 0.32f, TEXT("Worth stopping for."), Heal(22.f));
		Item(TEXT("blue_plate"), TEXT("Blue plate special"), EBCItemKind::Food, 35, 0, 0.32f, TEXT("Meat loaf, mash, greens, and nobody asking questions."), Heal(60.f));
		Item(TEXT("red_beans"), TEXT("Cumie's red beans"), EBCItemKind::Food, 0, 0, 0.32f, TEXT("Mrs. Barrow's own, in a mason jar. Puts you right."), Heal(80.f));
		Item(TEXT("coffee"), TEXT("Cup of coffee"), EBCItemKind::Drink, 5, 0, 0.32f, TEXT("Hot, black, refilled."), Heal(5.f));
		Item(TEXT("coca_cola"), TEXT("Bottle of cola"), EBCItemKind::Drink, 5, 1, 0.32f, TEXT("Ice cold. The empty bottle carries notes to family."), Heal(6.f));
		Item(TEXT("buttermilk"), TEXT("Glass of buttermilk"), EBCItemKind::Drink, 5, 0, 0.32f, TEXT("Bonnie drinks this when she's had a hard night."), Heal(12.f));
		Item(TEXT("whiskey"), TEXT("Pint of rye"), EBCItemKind::Drink, 250, 120, 0.32f, TEXT("Prescription stock, or so the label claims."), Heal(15.f));
		Item(TEXT("moonshine"), TEXT("Jar of moonshine"), EBCItemKind::Drink, 80, 140, 0.32f, TEXT("Ozark corn. Buy it at the still, sell it in town."), Heal(10.f));
		Item(TEXT("cigarettes"), TEXT("Pack of cigarettes"), EBCItemKind::Gift, 15, 5, 0.32f, TEXT("Bonnie smokes these. She never smoked the cigar."));
		Item(TEXT("cigar"), TEXT("Cigar"), EBCItemKind::Gift, 10, 3, 0.32f, TEXT("For the photograph only."));
		Item(TEXT("bandage"), TEXT("Gauze and iodine"), EBCItemKind::Medical, 60, 20, 0.32f, TEXT("Stops the bleeding, stings like fury."), Heal(40.f));
		Item(TEXT("laudanum"), TEXT("Bottle of laudanum"), EBCItemKind::Medical, 220, 80, 0.32f, TEXT("Takes the edge off a bullet."), Heal(75.f));
		Item(TEXT("doctor_bag"), TEXT("Doctor's bag"), EBCItemKind::Medical, 1400, 500, 0.32f, TEXT("Forceps, sutures, morphine. Enough for one bad day."), Heal(100.f));
		Item(TEXT("salve"), TEXT("Burn salve"), EBCItemKind::Medical, 90, 25, 0.32f, TEXT("For the leg. It helps a little."), Heal(30.f));
		Item(TEXT("lockpick"), TEXT("Set of lock picks"), EBCItemKind::Tool, 300, 100, 0.91f, TEXT("Bent spring steel. Opens doors, tills and cheap safes."), Tool(TEXT("pick")));
		Item(TEXT("crowbar"), TEXT("Crowbar"), EBCItemKind::Tool, 140, 40, 0.91f, TEXT("The loud key. Forces doors and strongboxes."), Tool(TEXT("pry")));
		Item(TEXT("stethoscope"), TEXT("Stethoscope"), EBCItemKind::Tool, 600, 200, 0.91f, TEXT("Lets you hear the tumblers fall. Safes open faster."), Tool(TEXT("listen")));
		Item(TEXT("wire_cutters"), TEXT("Wire cutters"), EBCItemKind::Tool, 110, 40, 0.91f, TEXT("For telephone lines and fences."), Tool(TEXT("cut")));
		Item(TEXT("flashlight"), TEXT("Flashlight"), EBCItemKind::Tool, 120, 40, 0.91f, TEXT("Two D cells. Finds more in a dark house."), Tool(TEXT("light")));
		Item(TEXT("rope"), TEXT("Coil of rope"), EBCItemKind::Tool, 70, 20, 0.91f, TEXT("Ties up a clerk so he stays put."), Tool(TEXT("tie")));
		Item(TEXT("camera_film"), TEXT("Roll of film"), EBCItemKind::Tool, 40, 10, 0.91f, TEXT("Eight exposures."));
		Item(TEXT("road_map"), TEXT("Filling-station road map"), EBCItemKind::Tool, 10, 2, 0.91f, TEXT("Every back road from Texas to Iowa."), Tool(TEXT("map")));
		Item(TEXT("jerrycan"), TEXT("Can of gasoline"), EBCItemKind::Part, 90, 30, 0.32f, TEXT("Two gallons. Refuels a dry tank at the roadside."), Fuel(0.35f));
		Item(TEXT("tyre_kit"), TEXT("Tire patch kit"), EBCItemKind::Part, 65, 20, 0.32f, TEXT("Rubber, glue and patience."), Tyres());
		Item(TEXT("spare_plates"), TEXT("Stolen license plates"), EBCItemKind::Part, 250, 100, 0.32f, TEXT("Change your license plates, and the police will look for the wrong car."), Plates());
		Item(TEXT("bandana"), TEXT("Bandanna"), EBCItemKind::Wear, 10, 3, 0.32f, TEXT("Pull it up before you walk in."), Mask());
		Item(TEXT("satchel"), TEXT("Canvas satchel"), EBCItemKind::Wear, 220, 80, 0.32f, TEXT("Carries 30 pounds more loot."), Carry(14.f));
		Item(TEXT("bank_sack"), TEXT("Pair of bank sacks"), EBCItemKind::Wear, 600, 200, 0.32f, TEXT("Stencilled and strong. Carries 70 pounds more loot."), Carry(32.f));
		Item(TEXT("vest"), TEXT("Bullet-proof vest"), EBCItemKind::Wear, 4500, 1500, 0.32f, TEXT("Silk and steel plate. Heavy, hot, worth it."), Armor(0.45f));
		Item(TEXT("flowers"), TEXT("Bunch of wildflowers"), EBCItemKind::Gift, 20, 0, 0.32f, TEXT("For a mother."), Gift(6.f));
		Item(TEXT("chocolates"), TEXT("Box of chocolates"), EBCItemKind::Gift, 80, 30, 0.32f, TEXT("A little luxury in a lean year."), Gift(9.f));
		Item(TEXT("dress_cloth"), TEXT("Bolt of dress cloth"), EBCItemKind::Gift, 200, 80, 0.32f, TEXT("Emma Parker sews her own."), Gift(14.f));
		Item(TEXT("groceries"), TEXT("Basket of groceries"), EBCItemKind::Gift, 240, 50, 0.32f, TEXT("Flour, coffee, lard, sugar. A week for a family."), Gift(18.f));
		Item(TEXT("radio_set"), TEXT("Table radio"), EBCItemKind::Gift, 1900, 800, 6.35f, TEXT("Six tubes, walnut case."), Gift(40.f));
		Item(TEXT("pocket_watch"), TEXT("Pocket watch"), EBCItemKind::Valuable, 1400, 600, 0.23f, TEXT("Somebody's railroad watch."));
		Item(TEXT("wedding_ring"), TEXT("Gold ring"), EBCItemKind::Valuable, 1800, 800, 0.23f, TEXT("Engraved. Best not to read it."));
		Item(TEXT("necklace"), TEXT("Pearl necklace"), EBCItemKind::Valuable, 6000, 2800, 0.23f, TEXT("Cultured, but the fence does not mind."));
		Item(TEXT("diamond_ring"), TEXT("Diamond ring"), EBCItemKind::Valuable, 14000, 7000, 0.23f, TEXT("Three quarters of a carat."));
		Item(TEXT("diamonds"), TEXT("Loose diamonds"), EBCItemKind::Valuable, 32000, 17000, 0.23f, TEXT("Paper fold of small stones."));
		Item(TEXT("gold_watch"), TEXT("Gold watch"), EBCItemKind::Valuable, 7500, 3600, 0.23f, TEXT("Eighteen carat case, seventeen jewels."));
		Item(TEXT("brooch"), TEXT("Cameo brooch"), EBCItemKind::Valuable, 2200, 1000, 0.23f, TEXT("Carved shell in a gold mount."));
		Item(TEXT("silverware"), TEXT("Table silver"), EBCItemKind::Valuable, 2400, 1000, 2.72f, TEXT("Wrapped in a tablecloth."));
		Item(TEXT("candlesticks"), TEXT("Silver candlesticks"), EBCItemKind::Valuable, 3000, 1300, 3.18f, TEXT("Heavier than they look."));
		Item(TEXT("gold_coins"), TEXT("Roll of double eagles"), EBCItemKind::Valuable, 20000, 19000, 1.36f, TEXT("Twenty dollars each. Illegal to hold after April 1933."));
		Item(TEXT("silver_coins"), TEXT("Sack of silver dollars"), EBCItemKind::Valuable, 10000, 9500, 3.63f, TEXT("Eight pounds of spending money."));
		Item(TEXT("bonds"), TEXT("Bearer bonds"), EBCItemKind::Valuable, 50000, 20000, 0.23f, TEXT("Good as cash to a man with the right friends."));
		Item(TEXT("registered_mail"), TEXT("Registered mail"), EBCItemKind::Valuable, 6000, 2800, 0.91f, TEXT("Money orders and somebody's inheritance. A federal matter."));
		Item(TEXT("fur_coat"), TEXT("Fur coat"), EBCItemKind::Valuable, 11000, 4500, 2.72f, TEXT("Muskrat dyed to look like mink."));
		Item(TEXT("typewriter"), TEXT("Typewriter"), EBCItemKind::Valuable, 3500, 1400, 8.16f, TEXT("The bank will not miss it as much as the cash."));
		Item(TEXT("heirloom"), TEXT("Family Bible"), EBCItemKind::Valuable, 500, 50, 0.23f, TEXT("Births and deaths back to 1851. You could take it back."));
		Item(TEXT("painting"), TEXT("Small oil painting"), EBCItemKind::Valuable, 9000, 3400, 2.72f, TEXT("Bluebonnets at dusk."));
		return Items;
	}

	const TMap<FName, FBCItemDef>& AllItems()
	{
		static const TMap<FName, FBCItemDef> Items = MakeItems();
		return Items;
	}

	TArray<FBCGunOffer> MakeGuns()
	{
		// id, name, price, rounds with it, box price, rounds in a box, one at a time, unlawful
		return {
			{ TEXT("knife"), TEXT("Bowie knife"), 150, 0, 0, 0, false, false },
			{ TEXT("bat"), TEXT("Ash bat"), 120, 0, 0, 0, false, false },
			{ TEXT("revolver"), TEXT(".38 revolver"), 1800, 24, 90, 24, false, false },
			{ TEXT("colt45"), TEXT("Colt .45 automatic"), 2800, 21, 130, 21, false, false },
			{ TEXT("shotgun"), TEXT("Pump shotgun"), 3200, 15, 100, 15, false, false },
			{ TEXT("rifle"), TEXT("Springfield rifle"), 3400, 20, 140, 20, false, false },
			{ TEXT("sawed_off"), TEXT("Sawed-off shotgun"), 3000, 12, 100, 15, false, true },
			{ TEXT("thompson"), TEXT("Thompson sub-machine gun"), 22500, 100, 450, 50, false, true },
			{ TEXT("bar"), TEXT("Browning automatic rifle"), 36000, 60, 500, 40, false, true },
			{ TEXT("dynamite"), TEXT("Stick of dynamite"), 220, 1, 0, 0, true, true },
			{ TEXT("molotov"), TEXT("Bottle of gasoline"), 50, 1, 0, 0, true, true },
			{ TEXT("tear_gas"), TEXT("Tear-gas bomb"), 700, 1, 0, 0, true, true },
			{ TEXT("lever_rifle"), TEXT("Lever-action carbine"), 3000, 20, 130, 20, false, false }
		};
	}

	using FShelf = TArray<FBCShelfRow>;

	FBCServiceOffer MakeService(FName Verb)
	{
		struct FKnown
		{
			FName Verb;
			const TCHAR* Name;
			const TCHAR* Text;
			int32 Price;
			float Amount;
		};
		static const FKnown Known[] = {
			{ "heal", TEXT("Get treated"), TEXT("The doctor takes care of all your wounds."), -1, 1000.f },
			{ "room", TEXT("A room for the night"), TEXT("You can use any name. Then go find a bed."), 150, 60.f },
			{ "rumour", TEXT("What are people saying?"), TEXT("For a dollar they'll tell you what they've heard."), 100, 0.f },
			{ "bath", TEXT("Hot spring bath"), TEXT("An hour in the hot water makes you feel a lot better."), 50, 45.f },
			{ "calm", TEXT("Shave and a haircut"), TEXT("You look less like your picture, so the police look for you a little less."), 75, 0.5f },
			{ "donate", TEXT("Give five dollars to the church"), TEXT("It buys soup for poor people."), 500, 0.f },
			{ "bribe", TEXT("Bribe the captain"), TEXT("On the day of the robbery, his police cars will come later."), -1, 0.f },
			{ "fuel", TEXT("Fill the tank"), TEXT("They check the oil and clean the windows too."), -1, 1.f },
			{ "fix", TEXT("Repair the car"), TEXT("Engine, windows, tires, dents and bullet holes."), -1, 1.f },
			{ "wash_car", TEXT("Wash the car"), TEXT("People notice a clean car less."), 25, 0.f },
			{ "paint", TEXT("Paint"), TEXT("A new color, and nobody writes anything down."), 1200, 0.f },
			{ "plates", TEXT("Other plates"), TEXT("They come from a wrecked car in Arkansas."), 400, 0.f },
			{ "sell_car", TEXT("Sell the car"), TEXT("No questions."), 0, 0.22f }
		};
		FBCServiceOffer Offer;
		Offer.Verb = Verb;
		Offer.Id = Verb;
		for (const FKnown& Entry : Known)
		{
			if (Entry.Verb == Verb)
			{
				Offer.Name = Entry.Name;
				Offer.Text = Entry.Text;
				Offer.Price = Entry.Price;
				Offer.Amount = Entry.Amount;
			}
		}
		return Offer;
	}

	FBCTrade MakeTrade(const TCHAR* Id, const TCHAR* Keeper, const TCHAR* Greeting, const FShelf& Stock, const TArray<FName>& Guns = {}, const TArray<FName>& Services = {}, bool bFence = false, float Price = 1.f)
	{
		FBCTrade Trade;
		Trade.Id = Id;
		Trade.Keeper = Keeper;
		Trade.Greeting = Greeting;
		Trade.Stock = Stock;
		for (const FName Gun : Guns)
		{
			Trade.Stock.Add({ Gun, 3 });
		}
		for (const FName Verb : Services)
		{
			if (Verb == TEXT("sell_goods") || Verb == TEXT("sell_moonshine"))
			{
				FBCBuyLine Line;
				Line.What.Add(TEXT("moonshine"));
				if (Verb == TEXT("sell_goods"))
				{
					Line.What.Add(TEXT("valuable"));
					Line.What.Add(TEXT("weapon"));
				}
				Line.bHot = true;
				Trade.Buys.Add(Line);
			}
			else
			{
				Trade.Services.Add(MakeService(Verb));
			}
		}
		Trade.bFence = bFence;
		Trade.Price = Price;
		return Trade;
	}

	TMap<FName, FBCTrade> MakeTrades()
	{
		const FShelf General = { { "sandwich", 6 }, { "canned_beans", 8 }, { "apple", 12 }, { "jerky", 6 }, { "coca_cola", 12 }, { "cigarettes", 10 }, { "cigar", 6 }, { "bandage", 5 }, { "flashlight", 2 }, { "rope", 3 }, { "crowbar", 1 },
			{ "satchel", 1 }, { "bandana", 5 }, { "road_map", 3 }, { "jerrycan", 2 }, { "tyre_kit", 2 }, { "chocolates", 2 }, { "groceries", 4 }, { "flowers", 4 }, { "dress_cloth", 2 }, { "camera_film", 4 } };
		const FShelf Garage = { { "jerrycan", 6 }, { "tyre_kit", 6 }, { "crowbar", 2 }, { "road_map", 5 } };
		const FShelf Drugs = { { "bandage", 10 }, { "laudanum", 4 }, { "salve", 6 }, { "doctor_bag", 1 }, { "stethoscope", 1 }, { "coca_cola", 12 }, { "chocolates", 4 }, { "cigarettes", 10 }, { "camera_film", 6 } };
		TMap<FName, FBCTrade> T;
		const auto Add = [&T](const FBCTrade& Trade) { T.Add(Trade.Id, Trade); };
		Add(MakeTrade(TEXT("store"), TEXT("Storekeeper"), TEXT("Cash only this year. No more credit."), General, { "revolver" }));
		Add(MakeTrade(TEXT("grocery"), TEXT("Grocer"), TEXT("What can I get you folks?"), { { "apple", 24 }, { "sandwich", 8 }, { "canned_beans", 16 }, { "jerky", 8 }, { "groceries", 6 }, { "coca_cola", 12 }, { "cigarettes", 10 }, { "flowers", 4 } }));
		Add(MakeTrade(TEXT("bakery"), TEXT("Baker"), TEXT("Yesterday's loaves are half price."), { { "pie", 14 }, { "sandwich", 10 }, { "coffee", 40 } }));
		Add(MakeTrade(TEXT("dry"), TEXT("Dry goods man"), TEXT("This is good cloth. The color won't run."), { { "dress_cloth", 6 }, { "bandana", 10 }, { "satchel", 2 }, { "rope", 3 } }, {}, { "outfits" }));
		Add(MakeTrade(TEXT("hardware"), TEXT("Hardware man"), TEXT("If it's made of iron, I have it."), { { "crowbar", 3 }, { "rope", 6 }, { "wire_cutters", 3 }, { "flashlight", 4 }, { "jerrycan", 3 } }, { "knife", "bat", "lever_rifle" }));
		Add(MakeTrade(TEXT("drugs"), TEXT("Druggist"), TEXT("What do you need today?"), Drugs));
		Add(MakeTrade(TEXT("radio"), TEXT("Radio man"), TEXT("This radio has six tubes. You can hear Chicago on it at night."), { { "radio_set", 2 }, { "camera_film", 6 } }));
		Add(MakeTrade(TEXT("cafe"), TEXT("Counterman"), TEXT("Sit anywhere. The coffee's fresh."), { { "blue_plate", 60 }, { "pie", 12 }, { "coffee", 90 }, { "sandwich", 10 }, { "coca_cola", 12 }, { "buttermilk", 12 } }, {}, { "rumour" }));
		Add(MakeTrade(TEXT("bar"), TEXT("Barkeep"), TEXT("It's a quiet night. Please don't start any trouble."), { { "whiskey", 10 }, { "moonshine", 8 }, { "cigar", 8 }, { "cigarettes", 10 }, { "lockpick", 2 }, { "blue_plate", 10 } }, {}, { "rumour", "sell_moonshine" }, false, 1.4f));
		Add(MakeTrade(TEXT("dancehall"), TEXT("Barkeep"), TEXT("We sell lemonade out here. If you want whiskey, ask me in the back."), { { "coca_cola", 20 }, { "pie", 10 }, { "whiskey", 4 }, { "cigarettes", 10 } }, {}, { "rumour" }));
		Add(MakeTrade(TEXT("guns"), TEXT("Gunsmith"), TEXT("What do you need the gun for?"), { { "wire_cutters", 3 }, { "flashlight", 3 }, { "crowbar", 2 }, { "rope", 4 }, { "vest", 1 } }, { "knife", "bat", "revolver", "colt45", "shotgun", "rifle", "lever_rifle" }));
		Add(MakeTrade(TEXT("garage"), TEXT("Mechanic"), TEXT("What's wrong with your car?"), Garage, {}, { "fuel", "fix", "wash_car", "paint" }));
		Add(MakeTrade(TEXT("filling"), TEXT("Attendant"), TEXT("Fill it up?"), Garage, {}, { "fuel", "fix", "wash_car" }));
		Add(MakeTrade(TEXT("fence"), TEXT("The fence"), TEXT("I won't ask where you got it. What are you selling?"), { { "lockpick", 4 }, { "stethoscope", 1 }, { "wire_cutters", 2 }, { "spare_plates", 4 }, { "bank_sack", 1 }, { "vest", 1 }, { "bandana", 4 } },
			{ "sawed_off", "thompson", "dynamite", "molotov", "tear_gas", "bar" }, { "sell_goods", "sell_car", "plates", "outfits" }, true, 1.15f));
		Add(MakeTrade(TEXT("pawn"), TEXT("Pawnbroker"), TEXT("I'll pay you half of what it's worth."), { { "pocket_watch", 2 }, { "wedding_ring", 2 }, { "radio_set", 1 }, { "satchel", 1 } }, { "revolver", "lever_rifle" }, { "sell_goods" }, true));
		Add(MakeTrade(TEXT("doctor"), TEXT("Doctor"), TEXT("Sit down. Where are you hurt?"), { { "bandage", 12 }, { "laudanum", 6 }, { "salve", 8 }, { "doctor_bag", 2 } }, {}, { "heal" }));
		Add(MakeTrade(TEXT("hospital"), TEXT("Doctor"), TEXT("Come in. What name should I write down?"), { { "bandage", 12 }, { "laudanum", 4 } }, {}, { "heal" }));
		Add(MakeTrade(TEXT("jeweler"), TEXT("Jeweler"), TEXT("Something for the lady?"), { { "pocket_watch", 2 }, { "wedding_ring", 2 }, { "brooch", 2 }, { "necklace", 1 }, { "gold_watch", 1 }, { "diamond_ring", 1 } }));
		Add(MakeTrade(TEXT("tailor"), TEXT("Tailor"), TEXT("Do you need a new suit?"), { { "bandana", 4 }, { "dress_cloth", 3 } }, {}, { "outfits" }));
		Add(MakeTrade(TEXT("hotel"), TEXT("Desk clerk"), TEXT("One room? Please sign here."), { { "coffee", 20 }, { "cigarettes", 6 } }, {}, { "room", "rumour" }));
		Add(MakeTrade(TEXT("motel"), TEXT("Manager"), TEXT("A cabin's a dollar. Please pay first."), { { "sandwich", 6 }, { "coca_cola", 10 } }, {}, { "room", "fuel" }));
		Add(MakeTrade(TEXT("station"), TEXT("Ticket agent"), TEXT("Where to?"), { { "sandwich", 6 }, { "cigarettes", 10 }, { "road_map", 6 }, { "coca_cola", 10 } }));
		Add(MakeTrade(TEXT("theatre"), TEXT("Box office"), TEXT("The movie starts on the hour."), { { "coca_cola", 10 }, { "chocolates", 4 } }));
		Add(MakeTrade(TEXT("barber"), TEXT("Barber"), TEXT("Do you want a shave or a haircut?"), { { "cigar", 6 } }, {}, { "calm", "rumour" }));
		Add(MakeTrade(TEXT("bath"), TEXT("Attendant"), TEXT("Towels are extra."), { { "cigar", 6 } }, {}, { "bath", "rumour" }));
		Add(MakeTrade(TEXT("still"), TEXT("Moonshiner"), TEXT("How many jars do you want?"), { { "moonshine", 60 } }));
		Add(MakeTrade(TEXT("church"), TEXT("Preacher"), TEXT("Come in. The collection plate's by the door, if you want to give something."), {}, {}, { "donate" }));
		Add(MakeTrade(TEXT("police"), TEXT("Desk sergeant"), TEXT("What can I do for you?"), {}, {}, { "bribe" }));
		Add(MakeTrade(TEXT("docks"), TEXT("Dock boss"), TEXT("Are you buying or selling?"), { { "rope", 6 }, { "moonshine", 12 } }, {}, { "sell_goods" }, true));
		return T;
	}

	/** What the buildings are called in the plan, and what that means here. */
	FName TradeOf(FName Use)
	{
		static const TMap<FName, FName> Map = {
			{ "store", "store" }, { "general", "store" }, { "market", "grocery" }, { "grocery", "grocery" }, { "butcher", "grocery" }, { "feed", "hardware" }, { "bakery", "bakery" }, { "dry", "dry" }, { "shoes", "tailor" }, { "tailor", "tailor" },
			{ "hardware", "hardware" }, { "drugs", "drugs" }, { "radio", "radio" }, { "cafe", "cafe" }, { "bar", "bar" }, { "speakeasy", "bar" }, { "dancehall", "dancehall" }, { "guns", "guns" }, { "garage", "garage" }, { "parts", "garage" },
			{ "fence", "fence" }, { "pawn", "pawn" }, { "hospital", "hospital" }, { "doctor", "doctor" }, { "jeweler", "jeweler" }, { "hotel", "hotel" }, { "motel", "motel" }, { "train_station", "station" }, { "theatre", "theatre" }, { "barber", "barber" },
			{ "bathhouse", "bath" }, { "still", "still" }, { "church", "church" }, { "police", "police" }, { "docks", "docks" }
		};
		return Map.FindRef(Use);
	}

	FBCTakeProfile Take(const TCHAR* Id, int32 TillLow, int32 TillHigh, int32 SafeLow, int32 SafeHigh, int32 Loads, int32 Hardness, float Response, int32 Guards, int32 Customers, float Days)
	{
		FBCTakeProfile P;
		P.Id = Id;
		P.TillLow = TillLow * 100;
		P.TillHigh = TillHigh * 100;
		P.Drawers = TillHigh > 0 ? 1 : 0;
		P.SafeLow = SafeLow * 100;
		P.SafeHigh = SafeHigh * 100;
		P.Loads = Loads;
		P.Hardness = Hardness;
		P.Response = Response;
		P.Guards = Guards;
		P.Customers = Customers;
		P.CooldownDays = Days;
		return P;
	}

	TMap<FName, FBCTakeProfile> MakeProfiles()
	{
		TMap<FName, FBCTakeProfile> T;
		const auto Add = [&T](const FBCTakeProfile& P) { T.Add(P.Id, P); };
		//                 dollars in the till, dollars in the safe, trips, hardness, seconds, guards, customers, days shut
		FBCTakeProfile Bank = Take(TEXT("bank"), 70, 190, 900, 2300, 5, 3, 75.f, 1, 3, 7.f);
		Bank.Drawers = 3;
		Bank.Loot = TEXT("bank");
		Bank.LootPerLoad = 0.4f;
		Bank.bBank = true;
		Bank.bSacks = true;
		Bank.Sympathy = 2.f;
		Bank.Fame = 6.f;
		Add(Bank);
		// The six on the map: size, day of the big money, how soon help comes.
		const auto AddBank = [&Add, &Bank](const TCHAR* Id, float Tier, int32 Payday, float Response, int32 Guards, float Posse)
		{
			FBCTakeProfile One = Bank;
			One.Id = Id;
			One.TillLow = FMath::RoundToInt32(One.TillLow * Tier);
			One.TillHigh = FMath::RoundToInt32(One.TillHigh * Tier);
			One.SafeLow = FMath::RoundToInt32(One.SafeLow * Tier);
			One.SafeHigh = FMath::RoundToInt32(One.SafeHigh * Tier);
			One.Loads = FMath::Clamp(FMath::RoundToInt32(5.f * FMath::Sqrt(Tier)), 3, 8);
			One.Payday = Payday;
			One.PaydayLow = One.SafeLow * 17 / 10;
			One.PaydayHigh = One.SafeHigh * 17 / 10;
			One.Response *= Response;
			One.Guards = Guards;
			One.Posse = Posse;
			One.Fame *= Tier;
			One.Bribe = FMath::RoundToInt32(6000.f * Tier);
			One.Loot = Tier > 1.35f ? FName(TEXT("bank_big")) : FName(TEXT("bank"));
			if (One.Id == TEXT("boise_bank"))
			{
				One.Sympathy = -6.f; // farmers' savings
				One.BookSympathy = 14.f;
			}
			One.TimeLock = One.Id == TEXT("dallas_bank") ? 10.f : -1.f;
			Add(One);
		};
		AddBank(TEXT("grapevine_bank"), 0.6f, 6, 1.3f, 1, 0.f);
		AddBank(TEXT("gibsland_bank"), 0.75f, 6, 1.9f, 0, 0.8f);
		AddBank(TEXT("boise_bank"), 0.95f, 4, 1.5f, 1, 0.3f);
		AddBank(TEXT("kilgore_bank"), 1.3f, 4, 1.1f, 2, 0.f);
		AddBank(TEXT("joplin_bank"), 1.4f, 5, 0.55f, 2, 0.f);
		AddBank(TEXT("dallas_bank"), 2.2f, 1, 0.7f, 4, 0.f);
		Add(Take(TEXT("shop"), 14, 42, 25, 90, 1, 1, 110.f, 0, 1, 2.f));
		Add(Take(TEXT("cafe"), 9, 28, 20, 45, 1, 1, 105.f, 0, 3, 2.f));
		Add(Take(TEXT("filling"), 6, 24, 0, 0, 0, 1, 130.f, 0, 0, 2.f));
		Add(Take(TEXT("garage"), 12, 34, 20, 70, 1, 1, 120.f, 0, 0, 2.f));
		Add(Take(TEXT("tailor"), 16, 48, 30, 80, 1, 1, 100.f, 0, 1, 3.f));
		FBCTakeProfile Guns = Take(TEXT("guns"), 18, 46, 30, 90, 1, 2, 85.f, 0, 1, 4.f);
		Guns.bArmedClerk = true;
		Guns.Guns = { "shotgun", "rifle", "revolver" };
		Add(Guns);
		FBCTakeProfile Jeweler = Take(TEXT("jeweler"), 30, 80, 120, 320, 3, 3, 70.f, 1, 2, 7.f);
		Jeweler.Loot = TEXT("jewelry");
		Jeweler.LootPerLoad = 1.4f;
		Jeweler.bSacks = true;
		Add(Jeweler);
		FBCTakeProfile Armory = Take(TEXT("armory"), 0, 0, 0, 0, 4, 3, 80.f, 3, 0, 10.f);
		Armory.Guns = { "bar", "colt45", "thompson", "tear_gas" };
		Add(Armory);
		FBCTakeProfile Bar = Take(TEXT("bar"), 45, 120, 150, 420, 2, 2, 0.f, 2, 4, 6.f);
		Bar.bOwners = true;
		Bar.bSacks = true;
		Add(Bar);
		FBCTakeProfile Hotel = Take(TEXT("hotel"), 20, 60, 80, 260, 2, 2, 85.f, 0, 2, 4.f);
		Add(Hotel);
		Add(Take(TEXT("motel"), 8, 26, 0, 0, 0, 1, 120.f, 0, 0, 3.f));
		FBCTakeProfile Station = Take(TEXT("station"), 25, 70, 140, 480, 3, 2, 85.f, 1, 3, 5.f);
		Station.Loot = TEXT("train");
		Station.LootPerLoad = 0.4f;
		Station.bSacks = true;
		Add(Station);
		Add(Take(TEXT("office"), 5, 18, 40, 160, 1, 2, 100.f, 0, 1, 4.f));
		Add(Take(TEXT("theatre"), 18, 60, 0, 0, 0, 1, 90.f, 0, 2, 3.f));
		return T;
	}

	FName ProfileOf(FName Use)
	{
		static const TMap<FName, FName> Map = {
			{ "bank", "bank" }, { "store", "shop" }, { "general", "shop" }, { "market", "shop" }, { "grocery", "shop" }, { "butcher", "shop" }, { "bakery", "cafe" }, { "dry", "shop" }, { "shoes", "tailor" }, { "tailor", "tailor" }, { "hardware", "shop" },
			{ "feed", "shop" }, { "drugs", "shop" }, { "radio", "shop" }, { "cafe", "cafe" }, { "bar", "bar" }, { "speakeasy", "bar" }, { "dancehall", "cafe" }, { "guns", "guns" }, { "garage", "garage" }, { "parts", "garage" }, { "jeweler", "jeweler" },
			{ "pawn", "tailor" }, { "fence", "bar" }, { "armory", "armory" }, { "hotel", "hotel" }, { "motel", "motel" }, { "train_station", "station" }, { "theatre", "theatre" }, { "office", "office" }, { "barber", "cafe" }, { "pool", "cafe" }, { "gym", "cafe" },
			{ "bathhouse", "cafe" }, { "undertaker", "office" }, { "racetrack", "bar" }, { "newspaper", "office" }, { "courthouse", "office" }, { "mine", "office" }, { "docks", "office" }, { "grain", "office" }, { "lumber", "office" }, { "mill", "office" }
		};
		return Map.FindRef(Use);
	}

	struct FLootRow
	{
		FName Item;
		float Weight;
		int32 Low;
		int32 High;
	};

	const TMap<FName, TArray<FLootRow>>& LootTables()
	{
		static const TMap<FName, TArray<FLootRow>> Tables = {
			{ "bank", { { "silver_coins", 5.f, 1, 2 }, { "bonds", 2.f, 1, 1 }, { "gold_coins", 2.f, 1, 1 }, { "typewriter", 1.f, 1, 1 } } },
			{ "bank_big", { { "silver_coins", 4.f, 1, 3 }, { "bonds", 4.f, 1, 2 }, { "gold_coins", 3.f, 1, 2 }, { "diamonds", 1.f, 1, 1 } } },
			{ "jewelry", { { "diamond_ring", 4.f, 1, 3 }, { "necklace", 4.f, 1, 2 }, { "gold_watch", 4.f, 1, 3 }, { "brooch", 4.f, 1, 3 }, { "wedding_ring", 3.f, 1, 3 }, { "diamonds", 2.f, 1, 1 } } },
			{ "train", { { "registered_mail", 5.f, 2, 4 }, { "silver_coins", 4.f, 1, 3 }, { "bonds", 2.f, 1, 1 }, { "gold_coins", 2.f, 1, 1 }, { "painting", 1.f, 1, 1 } } },
			// Drawers, shelves and hiding places, by what the building plan calls them.
			{ "clothes", { { "wedding_ring", 3.f, 1, 1 }, { "pocket_watch", 3.f, 1, 1 }, { "brooch", 3.f, 1, 1 }, { "necklace", 0.6f, 1, 1 }, { "fur_coat", 0.6f, 1, 1 }, { "cigarettes", 5.f, 1, 1 }, { "bandana", 5.f, 1, 1 } } },
			{ "flour_tin", { { "canned_beans", 5.f, 1, 2 }, { "silverware", 1.5f, 1, 1 }, { "apple", 4.f, 1, 3 }, { "jerky", 3.f, 1, 1 }, { "groceries", 1.f, 1, 1 } } },
			{ "shelf", { { "candlesticks", 1.f, 1, 1 }, { "heirloom", 2.f, 1, 1 }, { "whiskey", 3.f, 1, 1 }, { "cigar", 4.f, 1, 2 }, { "painting", 0.4f, 1, 1 }, { "road_map", 3.f, 1, 1 } } },
			{ "stock", { { "rope", 3.f, 1, 1 }, { "canned_beans", 5.f, 1, 3 }, { "bandage", 3.f, 1, 1 }, { "jerrycan", 1.5f, 1, 1 }, { "crowbar", 1.f, 1, 1 }, { "cigarettes", 4.f, 1, 2 } } },
			{ "cellar", { { "moonshine", 5.f, 1, 3 }, { "canned_beans", 5.f, 1, 2 }, { "rope", 2.f, 1, 1 }, { "silver_coins", 0.2f, 1, 1 } } },
			{ "barn", { { "rope", 5.f, 1, 1 }, { "jerrycan", 4.f, 1, 1 }, { "crowbar", 3.f, 1, 1 }, { "tyre_kit", 3.f, 1, 1 } } },
			{ "mail", { { "registered_mail", 0.6f, 1, 1 }, { "chocolates", 1.f, 1, 1 }, { "road_map", 2.f, 1, 1 } } },
			{ "freight", { { "whiskey", 2.f, 1, 3 }, { "tyre_kit", 3.f, 1, 1 }, { "dress_cloth", 3.f, 1, 1 }, { "radio_set", 0.7f, 1, 1 }, { "groceries", 3.f, 1, 1 } } },
			{ "boxes", { { "bonds", 2.f, 1, 1 }, { "diamond_ring", 2.f, 1, 1 }, { "gold_coins", 2.f, 1, 1 }, { "heirloom", 4.f, 1, 1 }, { "necklace", 2.f, 1, 1 }, { "gold_watch", 3.f, 1, 1 } } },
			{ "medicine", { { "bandage", 6.f, 1, 3 }, { "laudanum", 3.f, 1, 1 }, { "salve", 3.f, 1, 2 } } },
			{ "whisky", { { "moonshine", 5.f, 3, 8 }, { "whiskey", 2.f, 1, 3 } } }
		};
		return Tables;
	}
}

namespace BCEconomyTables
{
	const FBCItemDef* FindItem(const UObject* WorldContext, FName Id)
	{
		const FBCItemDef* Written = FBCEconomyContent::Get(WorldContext).Items.Find(Id);
		if (!Written && Id.GetNumber() != NAME_NO_NUMBER_INTERNAL)
		{
			// Things that are told apart by a number, such as photo_print_123 (BCFilmInterface.h), share one row.
			const FBCItemDef* Kind = FBCEconomyContent::Get(WorldContext).Items.Find(FName(Id, NAME_NO_NUMBER_INTERNAL));
			Written = Kind && Kind->Tags.Contains(FName(TEXT("numbered"))) ? Kind : nullptr;
		}
		return Written ? Written : AllItems().Find(Id);
	}

	FString GetName(const UObject* WorldContext, FName Id)
	{
		if (const FBCItemDef* Item = FindItem(WorldContext, Id))
		{
			return Item->Name;
		}
		if (const FBCGunOffer* Gun = FindGun(Id))
		{
			return Gun->Name;
		}
		FString Text = Id.ToString().Replace(TEXT("_"), TEXT(" "));
		if (!Text.IsEmpty())
		{
			Text[0] = FChar::ToUpper(Text[0]);
		}
		return Text;
	}

	float GetWeight(const UObject* WorldContext, FName Id)
	{
		const FBCItemDef* Item = FindItem(WorldContext, Id);
		return Item ? Item->Weight : FindGun(Id) ? 4.f : 0.5f;
	}

	const FBCGunOffer* FindGun(FName Id)
	{
		static const TArray<FBCGunOffer> Guns = MakeGuns();
		return Guns.FindByPredicate([Id](const FBCGunOffer& Gun) { return Gun.Id == Id; });
	}

	const FBCTrade* FindTrade(const UObject* WorldContext, const FBCPlace& Place)
	{
		if (Place.bBoarded)
		{
			return nullptr;
		}
		const FBCEconomyContent& Content = FBCEconomyContent::Get(WorldContext);
		if (!Content.Trades.IsEmpty())
		{
			return Content.FindFor(Content.Trades, Place);
		}
		static const TMap<FName, FBCTrade> Trades = MakeTrades();
		// The Barrow filling station and the doctor's house are homes in the plan.
		static const TMap<FName, FName> Special = { { "barrow_station", "filling" }, { "state_line_store", "filling" }, { "platte_doctor", "doctor" }, { "shreveport_docks", "docks" }, { "west_dallas_scrap", "fence" } };
		const FName* Named = Special.Find(Place.Id);
		const FName Id = Named ? *Named : TradeOf(Place.Use);
		return Id.IsNone() ? nullptr : Trades.Find(Id);
	}

	const FBCTakeProfile* FindProfile(const UObject* WorldContext, const FBCPlace& Place)
	{
		if (Place.bBoarded || !Place.bEnter)
		{
			return nullptr;
		}
		const FBCEconomyContent& Content = FBCEconomyContent::Get(WorldContext);
		if (!Content.Profiles.IsEmpty())
		{
			return Content.FindFor(Content.Profiles, Place);
		}
		static const TMap<FName, FBCTakeProfile> Profiles = MakeProfiles();
		const FBCTakeProfile* Named = Profiles.Find(Place.Id);
		const FName Id = ProfileOf(Place.Use);
		return Named ? Named : Id.IsNone() ? nullptr : Profiles.Find(Id);
	}

	void RollLoot(const UObject* WorldContext, FName Table, int32 Count, FRandomStream& Random, TArray<FBCItemStack>& Out, int64* OutCents)
	{
		const FBCEconomyContent& Content = FBCEconomyContent::Get(WorldContext);
		if (const FBCLootTable* Written = Content.Loot.Find(Table))
		{
			Written->Roll(Count, Random, Out, OutCents);
			return;
		}
		const TArray<FLootRow>* Rows = LootTables().Find(Table);
		if (!Rows)
		{
			return;
		}
		Count = Count > 0 ? Count : Random.FRand() < 0.62f ? 1 : 0;
		float Total = 0.f;
		for (const FLootRow& Row : *Rows)
		{
			Total += Row.Weight;
		}
		for (int32 Draw = 0; Draw < Count; ++Draw)
		{
			float At = Random.FRand() * Total;
			for (const FLootRow& Row : *Rows)
			{
				At -= Row.Weight;
				if (At <= 0.f)
				{
					AddStack(Out, Row.Item, Random.RandRange(Row.Low, Row.High));
					break;
				}
			}
		}
	}

	const TArray<FBCDatedEvent>& GetEvents(const UObject* WorldContext)
	{
		return FBCEconomyContent::Get(WorldContext).Events;
	}

	const TArray<FBCCause>& GetCauses(const UObject* WorldContext)
	{
		return FBCEconomyContent::Get(WorldContext).Causes;
	}

	const TArray<FBCRecipe>& GetRecipes(const UObject* WorldContext)
	{
		return FBCEconomyContent::Get(WorldContext).Recipes;
	}

	const TArray<FBCHideout>& GetHideouts(const UObject* WorldContext)
	{
		const FBCEconomyContent& Content = FBCEconomyContent::Get(WorldContext);
		static const TArray<FBCHideout> Places = {
			{ TEXT("barrow_station"), 0, 0, TEXT("Henry Barrow's filling station. It's home, but it's the first place the police look."), NAME_None },
			{ TEXT("cole_house"), 14000, 0, TEXT("An empty farmhouse off the Sailes road. Pines on three sides."), NAME_None },
			{ TEXT("ozark_cabin"), 22000, 0, TEXT("One road in, and you can hear a car coming for two miles."), NAME_None },
			{ TEXT("joplin_hideout"), 18000, 0, TEXT("Two rooms over a double garage. The neighbors notice things."), NAME_None }
		};
		return Content.Hideouts.IsEmpty() ? Places : Content.Hideouts;
	}

	const TArray<FBCUpgrade>& GetUpgrades(const UObject* WorldContext)
	{
		const FBCEconomyContent& Content = FBCEconomyContent::Get(WorldContext);
		// The order is the order of BCHideoutBits, in the content too.
		static const TArray<FBCUpgrade> Upgrades = {
			{ TEXT("bed"), TEXT("Feather beds"), 2200, TEXT("A night here heals everything.") },
			{ TEXT("medicine"), TEXT("Medicine shelf"), 3000, TEXT("Bandage wounds here for free.") },
			{ TEXT("floor"), TEXT("False floor"), 4500, TEXT("You can hide four times as much here.") },
			{ TEXT("bench"), TEXT("Reloading bench"), 6000, TEXT("Load your own ammunition at half price.") },
			{ TEXT("garage"), TEXT("Covered garage"), 8500, TEXT("Room for four cars. You can repair them here.") },
			{ TEXT("lookout"), TEXT("A good dog"), 5500, TEXT("The police lose interest in you faster while you sleep.") },
			{ TEXT("radio"), TEXT("Police-band radio"), 7000, TEXT("During a robbery you'll hear when the police cars leave the station.") },
			{ TEXT("pantry"), TEXT("Stocked pantry"), 1800, TEXT("Something to eat every morning.") }
		};
		return Content.Upgrades.Num() == 12 ? Content.Upgrades : Upgrades;
	}

	const FBCOutfitOffer* FindOutfit(const UObject* WorldContext, FName Id)
	{
		const FBCEconomyContent& Content = FBCEconomyContent::Get(WorldContext);
		static const TArray<FBCOutfitOffer> Outfits = {
			{ TEXT("default"), TEXT("Traveling clothes"), 0, TEXT("The clothes on the wanted posters."), TEXT("plain"), false },
			{ TEXT("work"), TEXT("Work clothes"), 400, TEXT("Work clothes. Nobody will notice you."), TEXT("work"), false },
			{ TEXT("farm"), TEXT("Farm clothes"), 300, TEXT("A straw hat and patched pants. People in the country will trust you more."), TEXT("poor"), false },
			{ TEXT("coat"), TEXT("Long overcoat"), 1600, TEXT("A long coat that hides a shotgun."), TEXT("plain"), false },
			{ TEXT("suit"), TEXT("Three-piece suit"), 2400, TEXT("A gray suit. Bank managers will take you seriously."), TEXT("rich"), false },
			{ TEXT("fancy"), TEXT("Evening clothes"), 3800, TEXT("For a night at the Jazz Hall."), TEXT("rich"), false },
			{ TEXT("uniform"), TEXT("Stolen uniform"), 5500, TEXT("Good at a distance."), TEXT("law"), true }
		};
		const auto Same = [Id](const FBCOutfitOffer& Outfit) { return Outfit.Id == Id; };
		const FBCOutfitOffer* Written = Content.Outfits.FindByPredicate(Same);
		return Written ? Written : Outfits.FindByPredicate(Same);
	}

	const TArray<FBCPaintOffer>& GetPaints()
	{
		static const TArray<FBCPaintOffer> Paints = {
			{ TEXT("Cordoba gray"), FColor(0x77, 0x74, 0x6a) }, { TEXT("Washington blue"), FColor(0x1c, 0x2b, 0x45) }, { TEXT("Brewster green"), FColor(0x1f, 0x33, 0x27) }, { TEXT("Winterleaf brown"), FColor(0x4b, 0x3a, 0x2a) },
			{ TEXT("Black"), FColor(0x0c, 0x0c, 0x0d) }, { TEXT("Desert sand"), FColor(0xa8, 0x94, 0x6c) }, { TEXT("Maroon"), FColor(0x4a, 0x1a, 0x1c) }, { TEXT("Dove gray"), FColor(0x9a, 0x9c, 0x99) }, { TEXT("Cream"), FColor(0xcf, 0xc3, 0xa0) }
		};
		return Paints;
	}

	const TCHAR* PickRumour(int32 Seed)
	{
		static const TCHAR* const Rumours[] = {
			TEXT("The Drillers Bank in Kilgore takes the oil payroll on Thursdays."),
			TEXT("The Miners Bank in Joplin has the most money on Fridays. But the police station is close by."),
			TEXT("They keep Browning rifles in the armory, and only one old sergeant guards them."),
			TEXT("Poor people will hide you if you treat them right."),
			TEXT("If you cut the telephone line at the box, the bank can't call the police."),
			TEXT("In Gibsland, everybody on the street owns a shotgun. Be careful there."),
			TEXT("The still in the Ozarks sells whiskey for eighty cents a jar. You can sell it for more in Dallas."),
			TEXT("Never stay in one place for more than two nights."),
			TEXT("The vault in the Dallas bank has a clock in it. It only opens at ten and at three."),
			TEXT("People in Boise City want somebody to burn the bank's books, so it can't take their farms."),
			TEXT("If you wear a good suit, a bank manager will show you his vault.")
		};
		return Rumours[static_cast<uint32>(Seed) % UE_ARRAY_COUNT(Rumours)];
	}

	FString Money(int64 Cents)
	{
		const int64 Size = FMath::Abs(Cents);
		const TCHAR* Sign = Cents < 0 ? TEXT("-") : TEXT("");
		const int64 Whole = Size / 100;
		const FString Dollars = Whole >= 1000000 ? FString::Printf(TEXT("%lld,%03d,%03d"), static_cast<long long>(Whole / 1000000), static_cast<int32>(Whole / 1000 % 1000), static_cast<int32>(Whole % 1000))
			: Whole >= 1000 ? FString::Printf(TEXT("%lld,%03d"), static_cast<long long>(Whole / 1000), static_cast<int32>(Whole % 1000)) : FString::Printf(TEXT("%lld"), static_cast<long long>(Whole));
		return Size % 100 == 0 || Size >= 100000 ? FString::Printf(TEXT("%s$%s"), Sign, *Dollars) : FString::Printf(TEXT("%s$%s.%02d"), Sign, *Dollars, static_cast<int32>(Size % 100));
	}

	void AddStack(TArray<FBCItemStack>& Stacks, FName Item, int32 Count)
	{
		if (Item.IsNone() || Count <= 0)
		{
			return;
		}
		FBCItemStack* Have = Stacks.FindByPredicate([Item](const FBCItemStack& Stack) { return Stack.Item == Item; });
		if (!Have)
		{
			Have = &Stacks.AddDefaulted_GetRef();
			Have->Item = Item;
		}
		Have->Count = FMath::Min(Have->Count + Count, 9999);
	}

	int32 CountOf(const TArray<FBCItemStack>& Stacks, FName Item)
	{
		const FBCItemStack* Have = Stacks.FindByPredicate([Item](const FBCItemStack& Stack) { return Stack.Item == Item; });
		return Have ? Have->Count : 0;
	}

	bool RemoveStack(TArray<FBCItemStack>& Stacks, FName Item, int32 Count)
	{
		const int32 Index = Stacks.IndexOfByPredicate([Item](const FBCItemStack& Stack) { return Stack.Item == Item; });
		if (Index == INDEX_NONE || Count <= 0 || Stacks[Index].Count < Count)
		{
			return false;
		}
		Stacks[Index].Count -= Count;
		if (Stacks[Index].Count == 0)
		{
			Stacks.RemoveAt(Index);
		}
		return true;
	}
}
