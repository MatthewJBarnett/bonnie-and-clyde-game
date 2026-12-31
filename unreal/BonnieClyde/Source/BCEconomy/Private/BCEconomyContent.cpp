#include "BCEconomyContent.h"

#include "BCDataSubsystem.h"
#include "BCEconomySubsystem.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"

namespace
{
	double JNumber(const FJsonObject& Object, const TCHAR* Key, double Default = 0.0)
	{
		double Value = Default;
		return Object.TryGetNumberField(Key, Value) ? Value : Default;
	}

	/** Dollars in the file, cents here. */
	int32 JCents(const FJsonObject& Object, const TCHAR* Key)
	{
		return FMath::RoundToInt32(JNumber(Object, Key) * 100.0);
	}

	FString JText(const FJsonObject& Object, const TCHAR* Key)
	{
		FString Value;
		Object.TryGetStringField(Key, Value);
		return Value;
	}

	FName JName(const FJsonObject& Object, const TCHAR* Key)
	{
		const FString Value = JText(Object, Key);
		return Value.IsEmpty() ? NAME_None : FName(*Value);
	}

	/** Numbers and true both count. */
	bool JFlag(const FJsonObject& Object, const TCHAR* Key)
	{
		bool bValue = false;
		return JNumber(Object, Key) > 0.0 || (Object.TryGetBoolField(Key, bValue) && bValue);
	}

	/** [low, high]; false when it is not there. */
	bool JRange(const FJsonObject& Object, const TCHAR* Key, double& OutLow, double& OutHigh)
	{
		const TArray<TSharedPtr<FJsonValue>>* List = nullptr;
		if (!Object.TryGetArrayField(Key, List) || !List || List->Num() != 2 || !(*List)[0].IsValid() || !(*List)[1].IsValid())
		{
			return false;
		}
		return (*List)[0]->TryGetNumber(OutLow) && (*List)[1]->TryGetNumber(OutHigh);
	}

	template <class TFunction>
	void JEach(const FJsonObject& Object, const TCHAR* Key, const TFunction& Function)
	{
		const TArray<TSharedPtr<FJsonValue>>* List = nullptr;
		if (Object.TryGetArrayField(Key, List) && List)
		{
			for (const TSharedPtr<FJsonValue>& Value : *List)
			{
				const TSharedPtr<FJsonObject>* Entry = nullptr;
				if (Value.IsValid() && Value->TryGetObject(Entry) && Entry && Entry->IsValid())
				{
					Function(**Entry);
				}
			}
		}
	}

	/** One name or a list of names. */
	void JNames(const FJsonObject& Object, const TCHAR* Key, TArray<FName>& Out)
	{
		const TArray<TSharedPtr<FJsonValue>>* List = nullptr;
		if (Object.TryGetArrayField(Key, List) && List)
		{
			for (const TSharedPtr<FJsonValue>& Value : *List)
			{
				FString Text;
				if (Value.IsValid() && Value->TryGetString(Text) && !Text.IsEmpty())
				{
					Out.Add(FName(*Text));
				}
			}
			return;
		}
		const FName One = JName(Object, Key);
		if (!One.IsNone())
		{
			Out.Add(One);
		}
	}

	const FJsonObject* JChild(const FJsonObject& Object, const TCHAR* Key)
	{
		const TSharedPtr<FJsonObject>* Child = nullptr;
		return Object.TryGetObjectField(Key, Child) && Child && Child->IsValid() ? Child->Get() : nullptr;
	}

	EBCItemKind KindOf(FName Kind)
	{
		static const TMap<FName, EBCItemKind> Kinds = {
			{ "food", EBCItemKind::Food }, { "drink", EBCItemKind::Drink }, { "medical", EBCItemKind::Medical }, { "tool", EBCItemKind::Tool }, { "paper", EBCItemKind::Tool }, { "wear", EBCItemKind::Wear }, { "gift", EBCItemKind::Gift },
			{ "valuable", EBCItemKind::Valuable }, { "trade", EBCItemKind::Valuable }, { "part", EBCItemKind::Part }, { "mod", EBCItemKind::Part }, { "weapon", EBCItemKind::Weapon }, { "ammo", EBCItemKind::Weapon }
		};
		const EBCItemKind* Found = Kinds.Find(Kind);
		return Found ? *Found : EBCItemKind::Story;
	}
}

void FBCLootTable::Roll(int32 Count, FRandomStream& Random, TArray<FBCItemStack>& Out, int64* OutCents) const
{
	if (Count <= 0)
	{
		Count = Random.FRand() < Nothing ? 0 : Random.RandRange(RollsLow, FMath::Max(RollsLow, RollsHigh));
	}
	float Total = 0.f;
	for (const FRow& Row : Rows)
	{
		Total += Row.Weight;
	}
	for (int32 Draw = 0; Draw < Count && Total > 0.f; ++Draw)
	{
		float At = Random.FRand() * Total;
		for (const FRow& Row : Rows)
		{
			At -= Row.Weight;
			if (At > 0.f)
			{
				continue;
			}
			if (Row.Item.IsNone())
			{
				if (OutCents)
				{
					*OutCents += Random.RandRange(Row.CentsLow, FMath::Max(Row.CentsLow, Row.CentsHigh));
				}
			}
			else
			{
				BCEconomyTables::AddStack(Out, Row.Item, Random.RandRange(Row.Low, FMath::Max(Row.Low, Row.High)));
			}
			break;
		}
	}
}

const FBCEconomyContent& FBCEconomyContent::Get(const UObject* WorldContext)
{
	static FBCEconomyContent Content;
	static bool bRead = false;
	if (!bRead)
	{
		if (UBCDataSubsystem* Data = UBCDataSubsystem::Get(WorldContext))
		{
			bRead = true;
			Content.Load(*Data);
		}
	}
	return Content;
}

void FBCEconomyContent::Load(UBCDataSubsystem& Data)
{
	for (const TSharedPtr<FJsonValue>& Value : Data.GetBucket(TEXT("items")))
	{
		const TSharedPtr<FJsonObject>* Row = nullptr;
		if (Value.IsValid() && Value->TryGetObject(Row) && Row && Row->IsValid())
		{
			LoadItem(**Row);
		}
	}

	const TArray<TSharedPtr<FJsonValue>>& Shops = Data.GetBucket(TEXT("shops"));
	TMap<FName, FBCServiceOffer> Services;
	TMap<FName, FBCUpgrade> Improvements;
	const auto EachShop = [&Shops](const auto& Function)
	{
		for (const TSharedPtr<FJsonValue>& Value : Shops)
		{
			const TSharedPtr<FJsonObject>* Row = nullptr;
			if (Value.IsValid() && Value->TryGetObject(Row) && Row && Row->IsValid())
			{
				FString Id = JText(**Row, TEXT("id"));
				const FName Record = JName(**Row, TEXT("record"));
				if (Record != TEXT("use"))
				{
					// service:haircut is known as haircut
					FString Prefix;
					FString Rest;
					Id = Id.Split(TEXT(":"), &Prefix, &Rest) ? Rest : Id;
				}
				Function(Record, FName(*Id), **Row);
			}
		}
	};
	EachShop([&](FName Record, FName Id, const FJsonObject& Row)
	{
		FBCServiceOffer Offer;
		if (Record == TEXT("service") && LoadService(Row, Offer))
		{
			Services.Add(Id, Offer);
		}
		else if (Record == TEXT("loot"))
		{
			LoadLoot(Id, Row);
		}
		else if (Record == TEXT("upgrade"))
		{
			FBCUpgrade& Upgrade = Improvements.Add(Id);
			Upgrade.Id = Id;
			Upgrade.Name = JText(Row, TEXT("name"));
			Upgrade.Price = JCents(Row, TEXT("price"));
			Upgrade.Text = JText(Row, TEXT("desc"));
		}
		else if (Record == TEXT("house"))
		{
			FBCHideout House;
			House.Place = JName(Row, TEXT("place"));
			House.Rent = JCents(Row, TEXT("rent"));
			House.Price = JCents(Row, TEXT("deposit")) + House.Rent;
			House.Text = JText(Row, TEXT("desc"));
			House.Mission = JName(Row, TEXT("unlock"));
			House.Raid = static_cast<float>(FMath::Clamp(JNumber(Row, TEXT("raid"), 0.1), 0.0, 1.0));
			// Rooms that are friendship or a mission and not a matter of money come through GiveSafehouse.
			if (!House.Place.IsNone() && (House.Price > 0 || !House.Mission.IsNone()))
			{
				Hideouts.Add(House);
			}
		}
		else if (Record == TEXT("event"))
		{
			const auto Factors = [&Row](const TCHAR* Key, TMap<FName, float>& Out)
			{
				if (const FJsonObject* Prices = JChild(Row, Key))
				{
					for (const auto& Pair : Prices->Values)
					{
						double Factor = 0.0;
						if (Pair.Value.IsValid() && Pair.Value->TryGetNumber(Factor) && Factor > 0.0)
						{
							Out.Add(FName(*FString(*Pair.Key)), static_cast<float>(Factor));
						}
					}
				}
			};
			FBCDatedEvent& Event = Events.AddDefaulted_GetRef();
			Event.Id = Id;
			Event.From = JText(Row, TEXT("from"));
			Event.Until = JText(Row, TEXT("until"));
			Factors(TEXT("price"), Event.Price);
			Factors(TEXT("otherwise"), Event.Otherwise);
			Event.BuyCash = static_cast<float>(JNumber(Row, TEXT("buyCash"), 1.0));
			JNames(Row, TEXT("closes"), Event.Closes);
			JNames(Row, TEXT("regions"), Event.Regions);
			JNames(Row, TEXT("exceptRegions"), Event.ExceptRegions);
			JNames(Row, TEXT("places"), Event.Places);
			JNames(Row, TEXT("only"), Event.Places);
			JNames(Row, TEXT("except"), Event.Except);
			if (const FJsonObject* Refused = JChild(Row, TEXT("refuses")))
			{
				for (const auto& Pair : Refused->Values)
				{
					const FString Key(*Pair.Key);
					JNames(*Refused, *Key, Event.Refuses.Add(FName(*Key)));
				}
			}
		}
		else if (Record == TEXT("cause"))
		{
			FBCCause Cause;
			Cause.Id = Id;
			Cause.Who = JName(Row, TEXT("who"));
			Cause.Name = JText(Row, TEXT("name"));
			Cause.Text = JText(Row, TEXT("desc"));
			Cause.Done = JText(Row, TEXT("done"));
			Cause.Step = JCents(Row, TEXT("step"));
			Cause.Total = JCents(Row, TEXT("total"));
			Cause.Sympathy = static_cast<float>(JNumber(Row, TEXT("sympathy")));
			Cause.Opinion = static_cast<float>(JNumber(Row, TEXT("opinion")));
			if (!Cause.Who.IsNone() && Cause.Step > 0 && Cause.Total >= Cause.Step)
			{
				Causes.Add(Cause);
			}
		}
		else if (Record == TEXT("recipe"))
		{
			const auto Stacks = [&Row](const TCHAR* Key, TArray<FBCItemStack>& Out)
			{
				if (const FJsonObject* Parts = JChild(Row, Key))
				{
					for (const auto& Pair : Parts->Values)
					{
						double Amount = 0.0;
						if (Pair.Value.IsValid() && Pair.Value->TryGetNumber(Amount) && Amount >= 1.0)
						{
							BCEconomyTables::AddStack(Out, FName(*FString(*Pair.Key)), FMath::RoundToInt32(Amount));
						}
					}
				}
			};
			FBCRecipe Recipe;
			Recipe.Id = Id;
			Recipe.Name = JText(Row, TEXT("name"));
			Recipe.Text = JText(Row, TEXT("desc"));
			Recipe.Where = JName(Row, TEXT("where"));
			Stacks(TEXT("uses"), Recipe.Uses);
			Stacks(TEXT("makes"), Recipe.Makes);
			if (Recipe.Uses.Num() > 0 && Recipe.Makes.Num() > 0)
			{
				Recipes.Add(MoveTemp(Recipe));
			}
		}
		else if (Record == TEXT("twist"))
		{
			FBCShopTwist Twist;
			Twist.Id = Id;
			Twist.Kind = JName(Row, TEXT("kind"));
			JNames(Row, TEXT("places"), Twist.Places);
			JNames(Row, TEXT("uses"), Twist.Uses);
			Twist.Say = JText(Row, TEXT("say"));
			Twist.Ask = JText(Row, TEXT("ask"));
			Twist.Good = JText(Row, TEXT("good"));
			Twist.Bad = JText(Row, TEXT("bad"));
			Twist.Tell = JText(Row, TEXT("tell"));
			Twists.Add(MoveTemp(Twist));
		}
		else if (Record == TEXT("task") || Record == TEXT("post"))
		{
			FBCRobTask Task;
			Task.Id = Id;
			Task.Kind = JName(Row, TEXT("kind"));
			Task.Crew = FMath::Max(2, FMath::RoundToInt32(JNumber(Row, TEXT("crew"))));
			JNames(Row, TEXT("places"), Task.Places);
			JNames(Row, TEXT("uses"), Task.Uses);
			Task.Look = JName(Row, TEXT("look"));
			Task.Say = JText(Row, TEXT("say"));
			Task.Ask = JText(Row, TEXT("ask"));
			Task.Good = JText(Row, TEXT("good"));
			Task.Bad = JText(Row, TEXT("bad"));
			Task.Tell = JText(Row, TEXT("tell"));
			Task.Lost = JText(Row, TEXT("lost"));
			(Record == TEXT("task") ? Tasks : Posts).Add(MoveTemp(Task));
		}
		else if (Record == TEXT("balance") && Id == TEXT("buildings"))
		{
			if (const FJsonObject* Names = JChild(Row, TEXT("alias")))
			{
				for (const auto& Pair : Names->Values)
				{
					FString Text;
					if (Pair.Value.IsValid() && Pair.Value->TryGetString(Text))
					{
						Alias.Add(FName(*Pair.Key), FName(*Text));
					}
				}
			}
		}
	});
	EachShop([&](FName Record, FName Id, const FJsonObject& Row)
	{
		if (Record == TEXT("place") || Record == TEXT("use"))
		{
			LoadShop(Id, Row, Services);
		}
	});
	// In the order of BCHideoutBits.
	for (const TCHAR* Name : { TEXT("bed"), TEXT("medicine"), TEXT("floor"), TEXT("bench"), TEXT("garage"), TEXT("lookout"), TEXT("radio"), TEXT("pantry"), TEXT("backdoor"), TEXT("telephone"), TEXT("piano"), TEXT("curtains") })
	{
		if (const FBCUpgrade* Upgrade = Improvements.Find(FName(Name)))
		{
			Upgrades.Add(*Upgrade);
		}
	}
	UE_LOG(LogBCEconomy, Log, TEXT("%d items, %d shops, %d places to rob, %d loot tables"), Items.Num(), Trades.Num(), Profiles.Num(), Loot.Num());
}

void FBCEconomyContent::LoadItem(const FJsonObject& Row)
{
	const FName Id = JName(Row, TEXT("id"));
	if (Id.IsNone())
	{
		return;
	}
	FBCItemDef Def;
	Def.Id = Id;
	Def.Name = JText(Row, TEXT("name"));
	Def.Text = JText(Row, TEXT("desc"));
	Def.KindName = JName(Row, TEXT("kind"));
	Def.Kind = KindOf(Def.KindName);
	Def.Price = JCents(Row, TEXT("price"));
	Def.Sell = JCents(Row, TEXT("sell"));
	Def.Weight = static_cast<float>(JNumber(Row, TEXT("weight"), 0.3));
	Def.As = JName(Row, TEXT("as"));
	Def.bCrime = JName(Row, TEXT("legal")) == TEXT("illegal");
	JNames(Row, TEXT("tags"), Def.Tags);
	if (Def.Name.IsEmpty())
	{
		Def.Name = Id.ToString().Replace(TEXT("_"), TEXT(" "));
	}
	if (const FJsonObject* Effect = JChild(Row, TEXT("effect")))
	{
		FBCItemEffect& E = Def.Effect;
		E.Heal = static_cast<float>(JNumber(*Effect, TEXT("heal")));
		E.Tool = JName(*Effect, TEXT("tool"));
		E.Gift = static_cast<float>(JNumber(*Effect, TEXT("gift")));
		E.Spoils = static_cast<float>(JNumber(*Effect, TEXT("spoils")));
		E.bMask = Def.Kind == EBCItemKind::Wear && JFlag(*Effect, TEXT("mask"));
		E.Outfit = JName(*Effect, TEXT("outfit"));
		E.Style = JName(*Effect, TEXT("style"));
		E.Carry = Def.Kind == EBCItemKind::Wear ? static_cast<float>(JNumber(*Effect, TEXT("carry"))) : 0.f;
		if (Def.Kind == EBCItemKind::Wear && E.Outfit.IsNone())
		{
			// Points in the file (60 for a steel vest) are a share of the damage for combat.
			E.Armor = FMath::Clamp(static_cast<float>(JNumber(*Effect, TEXT("armor"))) / 133.f, 0.f, 0.6f);
		}
		if (Def.Kind == EBCItemKind::Part)
		{
			E.Fuel = static_cast<float>(JNumber(*Effect, TEXT("fuel")));
			E.bTyres = JFlag(*Effect, TEXT("tyres"));
			E.bPlates = JFlag(*Effect, TEXT("plate"));
		}
		if (Def.KindName == TEXT("ammo"))
		{
			const FName Calibre = JName(*Effect, TEXT("for"));
			E.Rounds = FMath::RoundToInt32(JNumber(*Effect, TEXT("rounds")));
			E.Ammo = Calibre == TEXT("Cal38") ? FName(TEXT("revolver")) : Calibre == TEXT("Cal45") ? FName(TEXT("colt45")) : Calibre == TEXT("Shell12") ? FName(TEXT("shotgun"))
				: Calibre == TEXT("Cal3030") ? FName(TEXT("lever_rifle")) : FName(TEXT("rifle"));
		}
		if (!E.Outfit.IsNone() && !Outfits.ContainsByPredicate([&E](const FBCOutfitOffer& Known_) { return Known_.Id == E.Outfit; }))
		{
			Outfits.Add({ E.Outfit, Def.Name, Def.Price, Def.Text, E.Style, false });
		}
	}
	Items.Add(Id, Def);
}

bool FBCEconomyContent::LoadService(const FJsonObject& Row, FBCServiceOffer& Out) const
{
	FString Prefix;
	FString Id;
	const FJsonObject* Effect = JChild(Row, TEXT("effect"));
	if (!Effect || !JText(Row, TEXT("id")).Split(TEXT(":"), &Prefix, &Id))
	{
		return false;
	}
	Out.Id = FName(*Id);
	Out.Name = JText(Row, TEXT("name"));
	Out.Text = JText(Row, TEXT("desc"));
	Out.Price = JCents(Row, TEXT("price"));
	const float Heals = static_cast<float>(JNumber(*Effect, TEXT("heal")));
	const float Calms = static_cast<float>(FMath::Max(FMath::Max(-JNumber(*Effect, TEXT("recognised")) * 3.0, JNumber(*Effect, TEXT("lie_low")) * 0.35), JNumber(*Effect, TEXT("false_trail"))));
	// What a service does here follows from its effect; those that belong to other systems (calls, tickets, dances) are left to them.
	if (JFlag(*Effect, TEXT("sleep")))
	{
		Out.Verb = TEXT("room");
		Out.Amount = Heals;
	}
	else if (JFlag(*Effect, TEXT("fuel")))
	{
		Out.Verb = TEXT("fuel");
		Out.Amount = static_cast<float>(JNumber(*Effect, TEXT("fuel")));
	}
	else if (JFlag(*Effect, TEXT("repair")))
	{
		Out.Verb = TEXT("fix");
		Out.Amount = static_cast<float>(JNumber(*Effect, TEXT("repair")));
	}
	else if (JFlag(*Effect, TEXT("paint")))
	{
		Out.Verb = TEXT("paint");
	}
	else if (JFlag(*Effect, TEXT("plate")))
	{
		Out.Verb = TEXT("plates");
	}
	else if (JName(*Effect, TEXT("sells")) == TEXT("car"))
	{
		Out.Verb = TEXT("sell_car");
		Out.Amount = 0.22f;
	}
	else if (Out.Id == TEXT("wash_car"))
	{
		Out.Verb = TEXT("wash_car");
	}
	else if (Heals > 0.f)
	{
		Out.Verb = TEXT("heal");
		Out.Amount = Heals;
	}
	else if (Calms > 0.f)
	{
		Out.Verb = TEXT("calm");
		Out.Amount = FMath::Clamp(Calms, 0.1f, 1.f);
	}
	else if (JFlag(*Effect, TEXT("rumour")) || Out.Id == TEXT("rumour"))
	{
		Out.Verb = TEXT("rumour");
	}
	else if (JFlag(*Effect, TEXT("sympathy")) || Out.Id.ToString().Contains(TEXT("plate_")) || Out.Id.ToString().Contains(TEXT("donat")))
	{
		Out.Verb = TEXT("donate");
	}
	else
	{
		return false;
	}
	return true;
}

void FBCEconomyContent::LoadLoot(FName Id, const FJsonObject& Row)
{
	FBCLootTable Table;
	double Low = 1.0;
	double High = 1.0;
	if (JRange(Row, TEXT("rolls"), Low, High))
	{
		Table.RollsLow = FMath::RoundToInt32(Low);
		Table.RollsHigh = FMath::RoundToInt32(High);
	}
	Table.Nothing = static_cast<float>(JNumber(Row, TEXT("nothing")));
	JEach(Row, TEXT("rows"), [&Table](const FJsonObject& Entry)
	{
		FBCLootTable::FRow New;
		New.Item = JName(Entry, TEXT("item"));
		New.Weight = static_cast<float>(JNumber(Entry, TEXT("weight"), 1.0));
		double From = 1.0;
		double To = 1.0;
		if (JRange(Entry, TEXT("count"), From, To))
		{
			New.Low = FMath::RoundToInt32(From);
			New.High = FMath::RoundToInt32(To);
		}
		if (JRange(Entry, TEXT("money"), From, To))
		{
			New.CentsLow = FMath::RoundToInt32(From * 100.0);
			New.CentsHigh = FMath::RoundToInt32(To * 100.0);
		}
		if (!New.Item.IsNone() || New.CentsHigh > 0)
		{
			Table.Rows.Add(New);
		}
	});
	Loot.Add(Id, Table);
}

void FBCEconomyContent::LoadShop(FName Id, const FJsonObject& Row, const TMap<FName, FBCServiceOffer>& Services)
{
	Known.Add(Id);
	const FName Use = JName(Row, TEXT("use"));

	FBCTrade Trade;
	Trade.Id = Id;
	Trade.Price = static_cast<float>(JNumber(Row, TEXT("factor"), 1.0));
	Trade.bFence = Use == TEXT("fence");
	const TArray<TSharedPtr<FJsonValue>>* Lines = nullptr;
	if (Row.TryGetArrayField(TEXT("greet"), Lines) && Lines && !Lines->IsEmpty() && (*Lines)[0].IsValid())
	{
		(*Lines)[0]->TryGetString(Trade.Greeting);
	}
	if (Row.TryGetArrayField(TEXT("closed"), Lines) && Lines)
	{
		for (const TSharedPtr<FJsonValue>& Value : *Lines)
		{
			double Day = 0.0;
			if (Value.IsValid() && Value->TryGetNumber(Day))
			{
				Trade.ClosedDays |= static_cast<uint8>(1 << (FMath::RoundToInt32(Day) % 7));
			}
		}
	}
	JEach(Row, TEXT("stock"), [&Trade](const FJsonObject& Entry)
	{
		FBCShelfRow Shelf;
		Shelf.Item = JName(Entry, TEXT("item"));
		Shelf.Count = FMath::RoundToInt32(JNumber(Entry, TEXT("count"), 1.0));
		Shelf.Price = JNumber(Entry, TEXT("price"), -1.0) >= 0.0 ? JCents(Entry, TEXT("price")) : -1;
		if (!Shelf.Item.IsNone())
		{
			Trade.Stock.Add(Shelf);
		}
	});
	JEach(Row, TEXT("buys"), [&Trade](const FJsonObject& Entry)
	{
		FBCBuyLine Line;
		JNames(Entry, TEXT("what"), Line.What);
		Line.Rate = static_cast<float>(JNumber(Entry, TEXT("rate"), 1.0));
		Line.Cash = JCents(Entry, TEXT("cash"));
		Line.bHot = JFlag(Entry, TEXT("hot"));
		Trade.Buys.Add(Line);
	});
	Trade.Credit = JCents(Row, TEXT("credit"));
	JEach(Row, TEXT("services"), [&Trade, &Services](const FJsonObject& Entry)
	{
		if (const FBCServiceOffer* Offer = Services.Find(JName(Entry, TEXT("id"))))
		{
			FBCServiceOffer Mine = *Offer;
			Mine.Price = JNumber(Entry, TEXT("price"), -1.0) >= 0.0 ? JCents(Entry, TEXT("price")) : Mine.Price;
			Trade.Services.Add(Mine);
		}
	});
	if (Use == TEXT("police"))
	{
		FBCServiceOffer Word;
		Word.Verb = TEXT("bribe");
		Word.Id = TEXT("bribe");
		Word.Name = TEXT("A word with the captain");
		Word.Text = TEXT("On the day, his cars will be somewhere else for a while.");
		Trade.Services.Add(Word);
	}
	if (Use == TEXT("tailor") || Use == TEXT("dry") || Use == TEXT("shoes"))
	{
		FBCServiceOffer Mirror;
		Mirror.Verb = TEXT("outfits");
		Mirror.Id = TEXT("outfits");
		Trade.Services.Add(Mirror);
	}
	if (!Trade.Stock.IsEmpty() || !Trade.Buys.IsEmpty() || !Trade.Services.IsEmpty())
	{
		Trades.Add(Id, Trade);
	}

	const FJsonObject* Rob = JChild(Row, TEXT("robbery"));
	if (!Rob)
	{
		return;
	}
	FBCTakeProfile Take_;
	Take_.Id = Id;
	double Low = 0.0;
	double High = 0.0;
	if (JRange(*Rob, TEXT("till"), Low, High))
	{
		Take_.TillLow = FMath::RoundToInt32(Low * 100.0);
		Take_.TillHigh = FMath::RoundToInt32(High * 100.0);
		Take_.Drawers = 1;
	}
	for (const TCHAR* Key : { TEXT("office"), TEXT("casino"), TEXT("vault") })
	{
		if (JRange(*Rob, Key, Low, High))
		{
			Take_.SafeLow += FMath::RoundToInt32(Low * 100.0);
			Take_.SafeHigh += FMath::RoundToInt32(High * 100.0);
		}
	}
	JNames(*Rob, TEXT("arms"), Take_.Guns);
	Take_.bBank = Use == TEXT("bank");
	Take_.bOwners = JFlag(*Rob, TEXT("mob"));
	Take_.Loads = FMath::RoundToInt32(JNumber(*Rob, TEXT("loads"), Take_.SafeHigh > 0 ? 1.0 : 0.0));
	Take_.LoadSeconds = static_cast<float>(JNumber(*Rob, TEXT("load_s"), 3.0));
	Take_.bSacks = Take_.bBank || Take_.Loads > 1;
	Take_.Hardness = FMath::Clamp(FMath::RoundToInt32(JNumber(*Rob, TEXT("hard"), 1.0)), 1, 5);
	Take_.Response = static_cast<float>(JNumber(*Rob, TEXT("alarm"), 100.0));
	Take_.Guards = FMath::RoundToInt32(JNumber(*Rob, TEXT("guards")));
	Take_.Customers = FMath::RoundToInt32(JNumber(*Rob, TEXT("customers")));
	Take_.bArmedClerk = JNumber(*Rob, TEXT("armed")) >= 0.5 && !Take_.bBank;
	Take_.CooldownDays = static_cast<float>(JNumber(*Rob, TEXT("cooldown"), 5.0));
	Take_.Fame = static_cast<float>(JNumber(*Rob, TEXT("fame"), 1.0));
	Take_.Sympathy = static_cast<float>(JNumber(*Rob, TEXT("sympathy")));
	Take_.BookSympathy = static_cast<float>(JNumber(*Rob, TEXT("notes_sympathy"), 6.0));
	Take_.Loot = JName(*Rob, TEXT("table"));
	if (JRange(*Rob, TEXT("items"), Low, High))
	{
		Take_.LootPerLoad = static_cast<float>((Low + High) * 0.5 / FMath::Max(1, Take_.Loads));
	}
	Take_.Payday = FMath::RoundToInt32(JNumber(*Rob, TEXT("payday"), -1.0));
	for (const TCHAR* Key : { TEXT("payday_office"), TEXT("payday_casino"), TEXT("payday_vault") })
	{
		if (JRange(*Rob, Key, Low, High))
		{
			Take_.PaydayLow += FMath::RoundToInt32(Low * 100.0);
			Take_.PaydayHigh += FMath::RoundToInt32(High * 100.0);
		}
	}
	Take_.PaydayLoads = FMath::RoundToInt32(JNumber(*Rob, TEXT("payday_loads")));
	Take_.PaydayGuards = FMath::RoundToInt32(JNumber(*Rob, TEXT("payday_guards")));
	Take_.TimeLock = static_cast<float>(JNumber(*Rob, TEXT("timelock"), -1.0));
	Take_.Posse = JFlag(*Rob, TEXT("posse")) ? 0.8f : 0.f;
	Take_.Bribe = FMath::Clamp(FMath::RoundToInt32(Take_.SafeHigh * 0.02f), 2000, 20000);
	Profiles.Add(Id, Take_);
}
