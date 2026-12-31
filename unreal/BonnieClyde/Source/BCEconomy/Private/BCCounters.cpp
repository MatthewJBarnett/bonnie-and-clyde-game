// The rows of every counter, and what they do. Part of UBCEconomySubsystem.
#include "BCEconomySettings.h"
#include "BCEconomyStateComponent.h"
#include "BCEconomySubsystem.h"
#include "BCEconomyTables.h"
#include "BCEconomyTags.h"
#include "BCGameFramework.h"
#include "BCRobberySubsystem.h"
#include "BCTestMap.h"
#include "BCWalletComponent.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCLawInterface.h"
#include "Interfaces/BCLifeInterface.h"
#include "Interfaces/BCMissionsInterface.h"
#include "Interfaces/BCRippleInterface.h"

namespace
{
	FBCCounterRow& NewRow(TArray<FBCCounterRow>& Out, const FString& Verb, FName What, const TCHAR* Tab, const FString& Name, const FString& Text, int32 Price)
	{
		FBCCounterRow& Row = Out.AddDefaulted_GetRef();
		Row.Id = FName(*(Verb + TEXT(":") + What.ToString()));
		Row.Tab = Tab;
		Row.Name = Name;
		Row.Text = Text;
		Row.Price = Price;
		return Row;
	}

	/** Not enough money for one. */
	void CheckMoney(FBCCounterRow& Row, const ABCPlayerState* Player)
	{
		if (Row.Refusal.IsEmpty() && Row.Price > 0 && (!Player || Player->Money < Row.Price))
		{
			Row.Refusal = TEXT("Not enough money");
		}
	}

	/** Food, drink and bandages: in the small game they are used up as soon as they are paid, and heal. */
	bool IsUsedAtOnce(const FBCItemDef& Def)
	{
		return Def.Effect.Heal > 0.f && (Def.Kind == EBCItemKind::Food || Def.Kind == EBCItemKind::Drink || Def.Kind == EBCItemKind::Medical);
	}

	/** Whether anything comes of it for somebody who has bought it: health, clothes, a tool that some door, safe or car asks for. See UBCEconomySubsystem::UseItem. */
	bool DoesSomething(const FBCItemDef& Def)
	{
		// Picking, prying and searching shelves are out of the small game (LeftOut), and lamps and crowbars with them.
		static const TSet<FName> Tools = { TEXT("listen"), TEXT("ears") };
		static const TSet<FName> Asked = { TEXT("newspaper"), TEXT("tow_chain"), TEXT("hacksaw"), TEXT("whole_pie") };
		const FBCItemEffect& Effect = Def.Effect;
		return Effect.Heal > 0.f || Effect.Armor > 0.f || Effect.Carry > 0.f || Effect.bMask || Effect.bTyres || Effect.bPlates || !Effect.Outfit.IsNone() || !Effect.Ammo.IsNone() || Tools.Contains(Effect.Tool) || Asked.Contains(Def.Id);
	}

	const FBCLoadoutEntry* FindEntry(const TArray<FBCLoadoutEntry>& Loadout, FName Weapon)
	{
		return Loadout.FindByPredicate([Weapon](const FBCLoadoutEntry& Entry) { return Entry.Weapon == Weapon; });
	}
}

void UBCEconomySubsystem::OpenCounter(APawn* By, FName Kind, FName Place, const FVector& Location, AActor* Person)
{
	if (UBCWalletComponent* Wallet = WalletOf(By))
	{
		FBCCounterSession Session;
		Session.Kind = Kind;
		Session.Place = Place;
		Session.Location = Location;
		Session.Person = Person;
		Wallet->OpenCounter(MoveTemp(Session));
	}
}

void UBCEconomySubsystem::RefreshPlace(FName Place)
{
	for (const APlayerState* Player : GetWorld()->GetGameState()->PlayerArray)
	{
		UBCWalletComponent* Wallet = WalletOf(Player);
		if (Wallet && Wallet->GetSession().Id != 0 && Wallet->GetSession().Place == Place)
		{
			Wallet->RefreshCounter();
		}
	}
}

int32 UBCEconomySubsystem::GetStock(FName Place, FName Item, int32 Full) const
{
	const FShelfState* Shelf = Shelves.Find(Place);
	return Shelf && Shelf->Day == GetToday() ? FMath::Max(0, Full - Shelf->Sold.FindRef(Item)) : Full;
}

int32 UBCEconomySubsystem::GetGarageSize(FName Place) const
{
	const FBCSafehouse* House = GetState()->FindSafehouse(Place);
	return !House ? 0 : (House->Upgrades & BCHideoutBits::Garage) ? 4 : 1;
}

void UBCEconomySubsystem::BuildCounter(const UBCWalletComponent& Wallet, const FBCCounterSession& Session, FBCCounterView& Out) const
{
	Out = FBCCounterView();
	Out.Session = Session.Id;
	Out.Kind = Session.Kind;
	Out.Place = Session.Place;
	const APawn* By = Wallet.GetPerson();
	if (Session.Kind == TEXT("plan"))
	{
		if (const UBCRobberySubsystem* Robbery = GetRobbery())
		{
			Robbery->PlanRows(Wallet, Out);
		}
		return;
	}
	if (!By)
	{
		return;
	}
	if (Session.Kind == TEXT("gift"))
	{
		const AActor* Person = Session.Person.Get();
		const IBCAIPerson* Other = Cast<IBCAIPerson>(Person);
		const ABCPlayerState* Friend = PlayerOf(Person);
		Out.Title = Other ? Other->GetPersonName() : Friend ? Friend->GetPlayerName() : FString(TEXT("Nobody here"));
		Out.Line = Session.Line;
		if (Person)
		{
			GiftRows(Wallet, By, Person, Out.Rows);
		}
		return;
	}
	const UBCInteractionServiceBase* Things = GetThings();
	const FBCPlace* Place = Things ? Things->FindPlace(Session.Place) : nullptr;
	if (!Place)
	{
		return;
	}
	Out.Title = Place->Name;
	if (Session.Kind == TEXT("shop"))
	{
		if (const FBCTrade* Trade = BCEconomyTables::FindTrade(this, *Place))
		{
			const IBCLifeInterface* Life = IBCLifeInterface::Get(this);
			const FName Keeper = Life && !Place->LocationId.IsNone() ? Life->GetKeeper(Place->LocationId) : NAME_None;
			Out.Speaker = Keeper.IsNone() ? Trade->Keeper : Life->GetResidentName(Keeper);
			const IBCRippleInterface* Ripples = Place->LocationId.IsNone() ? nullptr : IBCRippleInterface::Get(this);
			FString NewOwner;
			if (Ripples && Ripples->GetNewOwner(Place->LocationId, NewOwner) > 0 && !NewOwner.IsEmpty())
			{
				Out.Speaker = NewOwner;
			}
			Out.Line = Session.Line.IsEmpty() ? Trade->Greeting : Session.Line;
			const ABCPlayerState* Me = Wallet.GetPlayer();
			if (const int32 Owed = Me ? GetOwedAt(Place->Id, Me->CastId) : 0; Owed > 0 && Session.Line.IsEmpty())
			{
				Out.Line = FString::Printf(TEXT("You still owe me %s, by the way."), *BCEconomyTables::Money(Owed));
			}
			ShopRows(*Place, Wallet, By, Out.Rows);
		}
	}
	else if (Session.Kind == TEXT("safehouse") && IsHideout(Place->Id))
	{
		const FBCStash* Stash = Stashes.Find(Place->Id);
		Out.Line = FString::Printf(TEXT("Under the boards: %s"), *BCEconomyTables::Money(Stash ? Stash->Cents : 0));
		HideoutRows(*Place, Wallet, By, Out.Rows);
	}
}

bool UBCEconomySubsystem::RunRow(UBCWalletComponent& Wallet, const FBCCounterRow& Row, int32 Count, FString& OutText, int64& OutCents)
{
	FString Verb;
	FString What;
	APawn* By = Wallet.GetPerson();
	const IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(By);
	if (!Row.Id.ToString().Split(TEXT(":"), &Verb, &What) || !By || (Combatant && Combatant->GetCondition() != EBCCondition::Able))
	{
		return false;
	}
	const FBCCounterSession Session = Wallet.GetSession();
	if (Session.Kind == TEXT("plan"))
	{
		UBCRobberySubsystem* Robbery = GetRobbery();
		return Robbery && Robbery->RunPlanRow(Wallet, Verb, FName(*What), OutText);
	}
	if (Session.Kind == TEXT("gift"))
	{
		return RunGiftRow(Wallet, By, Row, Verb, FName(*What), Count, OutText, OutCents);
	}
	const UBCInteractionServiceBase* Things = GetThings();
	const FBCPlace* Place = Things ? Things->FindPlace(Session.Place) : nullptr;
	if (!Place)
	{
		return false;
	}
	if (Session.Kind == TEXT("shop"))
	{
		return RunShopRow(Wallet, *Place, By, Row, Verb, FName(*What), Count, OutText, OutCents);
	}
	return Session.Kind == TEXT("safehouse") && IsHideout(Place->Id) && RunHideoutRow(Wallet, *Place, By, Row, Verb, FName(*What), Count, OutText, OutCents);
}

// ---------------------------------------------------------------- shops

int32 UBCEconomySubsystem::FindBuyer(const FBCTrade& Trade, FName Item) const
{
	const FBCItemDef* Def = BCEconomyTables::FindItem(this, Item);
	const bool bGun = BCEconomyTables::FindGun(Item) != nullptr;
	if ((!Def || Def->Sell <= 0) && !bGun)
	{
		return INDEX_NONE;
	}
	static const FName HotTag(TEXT("hot"));
	static const FName KeepTag(TEXT("keep"));
	const bool bHot = Def && Def->Tags.Contains(HotTag) && Def->Kind != EBCItemKind::Food && Def->Kind != EBCItemKind::Drink;
	int32 Best = INDEX_NONE;
	for (int32 Index = 0; Index < Trade.Buys.Num(); ++Index)
	{
		const FBCBuyLine& Line = Trade.Buys[Index];
		if ((bHot && !Line.bHot) || (Def && Def->Tags.Contains(KeepTag)))
		{
			continue;
		}
		const bool bMatch = Line.What.ContainsByPredicate([&](const FName& What) { return What == Item || (bGun && What == TEXT("weapon")) || (Def && (What == Def->KindName || Def->Tags.Contains(What))); });
		if (bMatch && (Best == INDEX_NONE || Line.Rate > Trade.Buys[Best].Rate))
		{
			Best = Index;
		}
	}
	return Best;
}

int64 UBCEconomySubsystem::GetCashLeft(FName Place, const FBCTrade& Trade, int32 Line) const
{
	if (!Trade.Buys.IsValidIndex(Line))
	{
		return -1;
	}
	int64 Cash = Trade.Buys[Line].Cash;
	// Where people have learned to keep little money about, the keeper has ten dollars and no more.
	const IBCRippleInterface* Ripples = IBCRippleInterface::Get(this);
	if (Ripples && Ripples->GetTakeFactor(Place) < 0.55f)
	{
		Cash = Cash > 0 ? FMath::Min<int64>(Cash, 1000) : 1000;
	}
	if (Cash <= 0)
	{
		return -1;
	}
	const FShelfState* Shelf = Shelves.Find(Place);
	return FMath::Max<int64>(0, Cash - (Shelf && Shelf->Day == GetToday() ? Shelf->Spent.FindRef(Line) : 0));
}

void UBCEconomySubsystem::GoodsRows(const FBCPlace& Place, const FBCTrade& Trade, const UBCWalletComponent& Wallet, const APawn* By, TArray<FBCCounterRow>& Out) const
{
	const IBCLawInterface* Law = IBCLawInterface::Get(this);
	// Hot people sell cheap, where the buyer has heard of it.
	const float Rate = Style(By, TEXT("fencePrice")) * FMath::Clamp(1.f - 0.07f * (Law && IsKnownHere(By) ? Law->GetHeat(Wallet.GetPlayer()) : 0.f), 0.6f, 1.f);
	const auto Offer = [&](FName Item, int32 Have, const TCHAR* Verb, const FString& Text)
	{
		const int32 Line = FindBuyer(Trade, Item);
		if (Line == INDEX_NONE || Have <= 0)
		{
			return;
		}
		const FBCItemDef* Def = BCEconomyTables::FindItem(this, Item);
		const FBCGunOffer* Gun = BCEconomyTables::FindGun(Item);
		const int32 Full = Def && Def->Price > 0 ? Def->Price : Gun ? Gun->Price : 0;
		const int32 Worth = Def && Def->Sell > 0 ? Def->Sell : Gun ? Gun->Price * 2 / 5 : 0;
		const float Now = GetBuyFactor(Place, Item);
		if (Now <= 0.f)
		{
			return;
		}
		int32 Price = FMath::RoundToInt32(Worth * Trade.Buys[Line].Rate * Rate * Now);
		// Nobody pays more than three quarters of the new price, except for what is carried about to be sold.
		if (Full > 0 && Def && Def->KindName != TEXT("trade") && !Def->Tags.Contains(FName(TEXT("trade"))))
		{
			Price = FMath::Min(Price, FMath::Max(Worth, Full * 3 / 4));
		}
		Price = FMath::Max(1, Price);
		const int64 Cash = GetCashLeft(Place.Id, Trade, Line);
		FBCCounterRow& Row = NewRow(Out, Verb, Item, TEXT("Sell"), BCEconomyTables::GetName(this, Item), Text, -Price);
		Row.Picture = Item;
		Row.Owned = Have;
		Row.Stock = Cash < 0 ? Have : static_cast<int32>(FMath::Min<int64>(Have, Cash / Price));
		if (Row.Stock <= 0)
		{
			Row.Refusal = TEXT("That's all the money I have today");
		}
	};
	for (const FBCItemStack& Stack : Wallet.GetItems())
	{
		const FBCItemDef* Def = BCEconomyTables::FindItem(this, Stack.Item);
		Offer(Stack.Item, Stack.Count, TEXT("sell"), Def ? Def->Text : FString());
	}
	TArray<FBCLoadoutEntry> Loadout;
	if (const IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(By))
	{
		Combatant->GetLoadout(Loadout);
	}
	for (const FBCLoadoutEntry& Entry : Loadout)
	{
		const FBCGunOffer* Gun = BCEconomyTables::FindGun(Entry.Weapon);
		if (Gun && !Gun->bEach)
		{
			Offer(Entry.Weapon, 1, TEXT("sellgun"), TEXT("With all its ammunition."));
		}
	}
}

void UBCEconomySubsystem::ShopRows(const FBCPlace& Place, const UBCWalletComponent& Wallet, const APawn* By, TArray<FBCCounterRow>& Out) const
{
	const FBCTrade* Trade = BCEconomyTables::FindTrade(this, Place);
	const ABCPlayerState* Player = Wallet.GetPlayer();
	const IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(By);
	if (!Trade)
	{
		return;
	}
	const bool bTown = BCTestMap::IsLeftOut(GetWorld(), TEXT("useless_goods"));
	// One price for everybody, and always there.
	const float Mood = bTown ? 1.f : FMath::Clamp(GetPriceFactor(Place, By), 0.72f, 1.9f);
	constexpr int32 Plenty = 20;
	const auto Priced = [Mood](float Cents) { return Cents <= 0.f ? 0 : FMath::Max(1, FMath::RoundToInt32(Cents * Mood)); };

	TArray<FBCLoadoutEntry> Loadout;
	if (Combatant)
	{
		Combatant->GetLoadout(Loadout);
	}
	for (const FBCShelfRow& Shelf : Trade->Stock)
	{
		const FBCItemDef* Def = BCEconomyTables::FindItem(this, Shelf.Item);
		const FBCGunOffer* Gun = BCEconomyTables::FindGun(Shelf.Item);
		if (!Def && !Gun)
		{
			continue;
		}
		if (!Gun && bTown && (!DoesSomething(*Def) || (Def->Effect.bMask && BCTestMap::IsLeftOut(GetWorld(), TEXT("mask")))))
		{
			// The small game sells nothing that is good for nothing.
			continue;
		}
		const int32 Usual = Def && Def->Price > 0 ? Def->Price : Gun ? Gun->Price : 0;
		const int32 Price = Priced((Shelf.Price >= 0 ? static_cast<float>(Shelf.Price) : Usual * Trade->Price) * GetEventFactor(Place, Def));
		const FBCLoadoutEntry* Mine = Gun ? FindEntry(Loadout, Shelf.Item) : nullptr;
		if (Gun)
		{
			if (!Mine || Gun->bEach)
			{
				FBCCounterRow& Row = NewRow(Out, TEXT("gun"), Shelf.Item, TEXT("Guns"), Def ? Def->Name : FString(Gun->Name), Def ? Def->Text : FString(), Price);
				Row.Picture = Shelf.Item;
				Row.Owned = Mine ? Mine->Clip : 0;
				Row.Stock = bTown ? Plenty : GetStock(Place.Id, Shelf.Item, Shelf.Count);
				Row.Stock = Gun->bEach ? Row.Stock : FMath::Min(1, Row.Stock);
				Row.bCrime = Gun->bCrime;
				Row.Refusal = Row.Stock <= 0 ? TEXT("Sold out until tomorrow") : TEXT("");
				CheckMoney(Row, Player);
			}
			if (Mine && Gun->BoxPrice > 0)
			{
				FBCCounterRow& Row = NewRow(Out, TEXT("ammo"), Shelf.Item, TEXT("Guns"), FString::Printf(TEXT("Ammunition, %s"), Gun->Name), FString::Printf(TEXT("A box of %d."), Gun->BoxRounds), Priced(static_cast<float>(Gun->BoxPrice)));
				Row.Picture = Shelf.Item;
				Row.Owned = Mine->Reserve;
				CheckMoney(Row, Player);
			}
			continue;
		}
		FBCCounterRow& Row = NewRow(Out, TEXT("buy"), Shelf.Item, Def->Effect.Outfit.IsNone() ? TEXT("Buy") : TEXT("Clothes"), Def->Name, Def->Text, Price);
		Row.Picture = Shelf.Item;
		Row.Stock = bTown ? Plenty : GetStock(Place.Id, Shelf.Item, Shelf.Count);
		Row.Owned = Count(Player, Shelf.Item);
		Row.bCrime = Def->bCrime;
		if (Row.Stock <= 0)
		{
			Row.Refusal = TEXT("Sold out until tomorrow");
		}
		else if (!Def->Effect.Outfit.IsNone())
		{
			Row.Stock = 1;
			Row.Refusal = Row.Owned > 0 ? TEXT("You have one") : TEXT("");
		}
		else if (bTown && IsUsedAtOnce(*Def) && Combatant && Combatant->GetHealth() >= Combatant->GetMaxHealth() - 0.5f)
		{
			// Nobody pays for something that would do nothing.
			Row.Refusal = TEXT("You aren't hurt");
		}
		const bool bNeed = Def->Kind == EBCItemKind::Food || Def->Kind == EBCItemKind::Drink || Def->Kind == EBCItemKind::Gift;
		if (bNeed && !bTown && Player && Row.Refusal.IsEmpty() && Player->Money < Price && Price <= GetBookLeft(Place, *Trade, Player))
		{
			// Short of money, and a face she likes: it goes in the book.
			Row.Id = FName(*(FString(TEXT("book:")) + Shelf.Item.ToString()));
			Row.Text = FString::Printf(TEXT("%s on credit. You can pay later."), *BCEconomyTables::Money(Price));
			Row.Price = 0;
			Row.Stock = FMath::Min(Row.Stock, GetBookLeft(Place, *Trade, Player) / FMath::Max(1, Price));
		}
		CheckMoney(Row, Player);
	}

	// ---- what is done for you
	const IBCLawInterface* Law = IBCLawInterface::Get(this);
	APawn* CarPawn = FindCar(Place.GetDoorLocation(), 2600.f, By);
	const IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(CarPawn);
	FBCVehicleReadout Readout;
	if (Car)
	{
		Car->GetReadout(Readout);
	}
	const UBCVehicleServiceBase* Vehicles = UBCVehicleServiceBase::Get(this);
	const int32 Worth = Vehicles && Car ? Vehicles->GetValue(Readout.Model) * 100 : 40000;
	const float Condition = FMath::Clamp(FMath::Min(Readout.Health, Readout.EngineHealth), 0.f, 1.f);
	const FString Theirs = GetOtherDriver(CarPawn, By);
	for (const FBCServiceOffer& Offer : Trade->Services)
	{
		const FName Verb = Offer.Verb;
		if (bTown && (Verb == TEXT("rumour") || Verb == TEXT("donate") || Verb == TEXT("plates") || Verb == TEXT("calm") || Verb == TEXT("bribe") || Verb == TEXT("wash_car")))
		{
			continue;
		}
		const bool bForCar = Verb == TEXT("fuel") || Verb == TEXT("fix") || Verb == TEXT("wash_car") || Verb == TEXT("paint") || Verb == TEXT("plates") || Verb == TEXT("sell_car");
		if ((bForCar && !Car) || (Verb == TEXT("fuel") && BCTestMap::IsLeftOut(GetWorld(), TEXT("fuel"))))
		{
			continue;
		}
		if (Verb == TEXT("outfits"))
		{
			for (const FName Mine : Wallet.GetOutfits())
			{
				const FBCOutfitOffer* Outfit = BCEconomyTables::FindOutfit(this, Mine);
				NewRow(Out, TEXT("wear"), Mine, TEXT("Wear"), Outfit ? Outfit->Name : BCEconomyTables::GetName(this, Mine), Outfit ? Outfit->Text : FString(), 0).Picture = Mine;
			}
			continue;
		}
		if (Verb == TEXT("paint"))
		{
			const TArray<FBCPaintOffer>& Paints = BCEconomyTables::GetPaints();
			for (int32 Index = 0; Index < Paints.Num(); ++Index)
			{
				FBCCounterRow& Row = NewRow(Out, TEXT("paint"), FName(*FString::Printf(TEXT("%s|%d"), *Offer.Id.ToString(), Index)), TEXT("Paint"), FString::Printf(TEXT("%s, %s"), *Offer.Name, Paints[Index].Name), Offer.Text, Priced(static_cast<float>(Offer.Price)));
				Row.Picture = Readout.Model;
				Row.Refusal = Theirs;
				CheckMoney(Row, Player);
			}
			continue;
		}

		int32 Price = Priced(static_cast<float>(Offer.Price));
		FString Refusal;
		if (Verb == TEXT("heal") && Combatant)
		{
			const float Missing = Combatant->GetMaxHealth() - Combatant->GetHealth();
			Price = Offer.Price >= 0 ? Price : Priced(200.f + Missing * 8.f);
			Refusal = Missing < 1.f ? TEXT("You aren't hurt") : TEXT("");
		}
		else if (Verb == TEXT("room"))
		{
			Refusal = Wallet.RoomPlace == Place.Id && Wallet.RoomUntil > GetGameHours() ? TEXT("You already have a room") : TEXT("");
		}
		else if (Verb == TEXT("calm"))
		{
			Refusal = Law && Law->GetHeat(Player) <= 0.f ? TEXT("Nobody is looking for you") : TEXT("");
		}
		else if (Verb == TEXT("bribe"))
		{
			const FBCHeistPlan& Plan = GetState()->Plan;
			const FBCPlace* Bank = GetThings()->FindPlace(Plan.Place);
			const FBCTakeProfile* Profile = Bank ? BCEconomyTables::FindProfile(this, *Bank) : nullptr;
			Price = FMath::RoundToInt32((Profile ? Profile->Bribe : 6000) * Style(By, TEXT("bribeCost")));
			Refusal = !Profile || !(Plan.Chosen & BCHeistSetup::Bribe) ? TEXT("First make this part of a robbery plan") : (Plan.Done & BCHeistSetup::Bribe) ? TEXT("You already paid him") : Law && Law->GetHeat(Player) >= 1.f ? TEXT("Not while they are looking for you") : TEXT("");
		}
		else if (Verb == TEXT("fuel"))
		{
			// By the gallon in the books, by the tank at the pump.
			const float Tank = Offer.Price >= 0 && Offer.Amount > 0.f ? Offer.Price / Offer.Amount : 252.f;
			Price = Priced(FMath::Max(1.f, (1.f - Readout.Fuel) * Tank));
			Refusal = Readout.Fuel > 0.97f ? TEXT("The tank is full") : TEXT("");
		}
		else if (Verb == TEXT("fix"))
		{
			Price = Offer.Price >= 0 ? Price : Priced(300.f + (1.f - Condition) * Worth * 0.12f);
			Refusal = Readout.bBurning ? TEXT("It's on fire!") : TEXT("");
		}
		else if (Verb == TEXT("wash_car"))
		{
			Refusal = Readout.Dirt < 0.1f ? TEXT("The car is clean") : TEXT("");
		}
		else if (Verb == TEXT("sell_car"))
		{
			const IBCMissionsInterface* Story = IBCMissionsInterface::Get(this);
			TArray<AActor*> Sacks;
			GetThings()->GetCarried(CarPawn, Sacks);
			Price = -FMath::Max(100, FMath::RoundToInt32(Worth * Offer.Amount * FMath::Max(0.1f, Condition) * Style(By, TEXT("fencePrice"))));
			Refusal = !Theirs.IsEmpty() ? *Theirs : Story && Story->IsMissionActor(CarPawn) ? TEXT("You need it for the job") : !Sacks.IsEmpty() ? TEXT("There's a sack in it") : TEXT("");
		}
		FBCCounterRow& Row = NewRow(Out, TEXT("svc"), Offer.Id, bForCar ? TEXT("Car") : TEXT("Services"), bForCar ? FString::Printf(TEXT("%s: %s"), *Readout.Name, *Offer.Name) : Offer.Name, Offer.Text, Price);
		Row.Picture = bForCar ? Readout.Model : NAME_None;
		Row.Stock = 1;
		Row.Refusal = Refusal;
		Row.bCrime = Verb == TEXT("bribe") || Verb == TEXT("plates") || Verb == TEXT("sell_car");
		CheckMoney(Row, Player);
	}

	const int32 Owed = Player ? GetOwedAt(Place.Id, Player->CastId) : 0;
	if (Owed > 0 && Player->Money > 0)
	{
		NewRow(Out, TEXT("settle"), TEXT("book"), TEXT("Buy"), TEXT("Pay what you owe"), TEXT("Pay back what you bought on credit."), static_cast<int32>(FMath::Min<int64>(Owed, Player->Money)));
	}
	if (OwnersDue > 0 && Player && Place.LocationId == TEXT("dallas_boxing"))
	{
		FBCCounterRow& Row = NewRow(Out, TEXT("settle"), TEXT("owners"), TEXT("Buy"), TEXT("Pay back the Blue Lantern"), TEXT("Pay back sixty cents of every dollar you took, and the owners will stop sending men after you."), static_cast<int32>(FMath::Min<int64>(OwnersDue, 2000000000)));
		CheckMoney(Row, Player);
	}
	if (!bTown || Trade->bFence)
	{
		// In the small game one sells to a fence and to nobody else.
		GoodsRows(Place, *Trade, Wallet, By, Out);
	}
	if (bTown)
	{
		// What one can have now comes first. Else somebody who isn't hurt opens a store and sees a page of grey food.
		Out.StableSort([](const FBCCounterRow& A, const FBCCounterRow& B) { return A.Refusal.IsEmpty() && !B.Refusal.IsEmpty(); });
	}
}

bool UBCEconomySubsystem::RunShopRow(UBCWalletComponent& Wallet, const FBCPlace& Place, APawn* By, const FBCCounterRow& Row, const FString& Verb, FName What, int32 Count, FString& OutText, int64& OutCents)
{
	ABCPlayerState* Player = Wallet.GetPlayer();
	IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(By);
	const FBCTrade* Trade = BCEconomyTables::FindTrade(this, Place);
	if (!Player || !Combatant || !Trade)
	{
		return false;
	}
	const auto Shelf = [&]() -> FShelfState&
	{
		FShelfState& Today = Shelves.FindOrAdd(Place.Id);
		if (Today.Day != GetToday())
		{
			Today = FShelfState();
			Today.Day = GetToday();
		}
		return Today;
	};
	const auto Done = [&](const FGameplayTag& Tag, int64 Cents)
	{
		OutCents = Cents;
		Raise(Tag, By, nullptr, By->GetActorLocation(), What, static_cast<float>(FMath::Abs(Cents)));
		Wallet.SendCue(TEXT("till"));
		return true;
	};
	const int64 Price = static_cast<int64>(Row.Price) * Count;
	OutText = Row.Name;

	if (Verb == TEXT("book"))
	{
		const int64 Sum = static_cast<int64>(GetShelfPrice(Place, *Trade, What, By)) * Count;
		if (Sum <= 0 || Sum > GetBookLeft(Place, *Trade, Player))
		{
			OutText = TEXT("That's too much to put on credit");
			return false;
		}
		if (!Give(Player, What, Count))
		{
			OutText = TEXT("Your pockets are full");
			return false;
		}
		Books.FindOrAdd(Place.Id).FindOrAdd(Player->CastId) += static_cast<int32>(Sum);
		Shelf().Sold.FindOrAdd(What) += Count;
		OutText = FString::Printf(TEXT("%s: %s on credit"), *BCEconomyTables::GetName(this, What), *BCEconomyTables::Money(Sum));
		return true;
	}
	if (Verb == TEXT("settle"))
	{
		if (What == TEXT("owners"))
		{
			OutCents = -FMath::Min<int64>(OwnersDue, Player->Money);
			OutText = TEXT("He counts the money. You don't owe them anything now.");
			SettleOwners();
			return true;
		}
		TMap<FName, int32>* Book = Books.Find(Place.Id);
		int32* Owed = Book ? Book->Find(Player->CastId) : nullptr;
		const int32 Paid = Owed ? static_cast<int32>(FMath::Min<int64>(*Owed, Player->Money)) : 0;
		if (Paid <= 0 || !Player->AddMoney(-Paid))
		{
			return false;
		}
		*Owed -= Paid;
		OutText = *Owed <= 0 ? TEXT("You don't owe her anything now") : TEXT("She takes the money. You still owe her the rest.");
		if (*Owed <= 0)
		{
			Book->Remove(Player->CastId);
			IBCLifeInterface* Life = IBCLifeInterface::Get(this);
			const FName Keeper = Life ? Life->GetKeeper(Place.LocationId) : NAME_None;
			if (!Keeper.IsNone())
			{
				Life->AddOpinion(Keeper, Player->CastId, 3.f);
			}
		}
		return Done(BCEconomyTags::Bought, -Paid);
	}

	if (Verb == TEXT("buy"))
	{
		// Money first; if the pockets are full it comes straight back. Nothing else can happen in between.
		if (!Player->AddMoney(-Price))
		{
			OutText = TEXT("Not enough money");
			return false;
		}
		const FBCItemDef* Def = BCEconomyTables::FindItem(this, What);
		const bool bFood = Def && (Def->Kind == EBCItemKind::Food || Def->Kind == EBCItemKind::Drink);
		if (Def && BCTestMap::IsLeftOut(GetWorld(), TEXT("useless_goods")) && IsUsedAtOnce(*Def))
		{
			Combatant->Heal(Def->Effect.Heal * Count);
		}
		else if (bFood && (Def->Tags.Contains(FName(TEXT("hot"))) || Def->Tags.Contains(FName(TEXT("counter"))) || What == TEXT("blue_plate") || What == TEXT("coffee")))
		{
			// Eaten at the counter.
			Combatant->Heal(Def->Effect.Heal * Count);
		}
		else if (!Give(Player, What, Count))
		{
			Player->AddMoney(Price);
			OutText = TEXT("Your pockets are full");
			return false;
		}
		if (Def && !Def->Effect.Outfit.IsNone() && BCTestMap::IsTownGame(GetWorld()))
		{
			// The wardrobe is in Dallas. Here they go out of the store in what they have bought.
			int64 Nothing = 0;
			RunHideoutRow(Wallet, Place, By, Row, TEXT("wear"), Def->Effect.Outfit, 1, OutText, Nothing);
			OutText = Row.Name + TEXT(". You're wearing it now");
		}
		Shelf().Sold.FindOrAdd(What) += Count;
		return Done(BCEconomyTags::Bought, -Price);
	}
	if (Verb == TEXT("gun") || Verb == TEXT("ammo"))
	{
		const FBCGunOffer* Gun = BCEconomyTables::FindGun(What);
		if (!Gun || !Player->AddMoney(-Price))
		{
			return false;
		}
		if (Verb == TEXT("ammo"))
		{
			Combatant->GiveAmmo(What, Gun->BoxRounds * Count);
		}
		else
		{
			Combatant->GiveWeapon(What, Gun->bEach ? Count : Gun->Rounds, false);
			Shelf().Sold.FindOrAdd(What) += Count;
		}
		return Done(BCEconomyTags::Bought, -Price);
	}
	if (Verb == TEXT("wear"))
	{
		return RunHideoutRow(Wallet, Place, By, Row, Verb, What, 1, OutText, OutCents);
	}
	if (Verb == TEXT("sell") || Verb == TEXT("sellgun"))
	{
		const int32 Line = FindBuyer(*Trade, What);
		if (Line == INDEX_NONE || !(Verb == TEXT("sell") ? Wallet.RemoveItem(What, Count) : Combatant->TakeWeapon(What)))
		{
			return false;
		}
		Shelf().Spent.FindOrAdd(Line) += -Price;
		Player->AddMoney(-Price);
		return Done(BCEconomyTags::Sold, -Price);
	}

	// ---- services
	const FString RowName = What.ToString();
	FString OfferId;
	FString Extra;
	const FName Wanted = RowName.Split(TEXT("|"), &OfferId, &Extra) ? FName(*OfferId) : What;
	const FBCServiceOffer* Offer = Trade->Services.FindByPredicate([Wanted](const FBCServiceOffer& O) { return O.Id == Wanted; });
	if (!Offer || (Verb != TEXT("svc") && Verb != TEXT("paint")))
	{
		return false;
	}
	const FName Service = Offer->Verb;
	APawn* CarPawn = FindCar(Place.GetDoorLocation(), 2600.f, By);
	IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(CarPawn);
	const bool bForCar = Service == TEXT("fuel") || Service == TEXT("fix") || Service == TEXT("wash_car") || Service == TEXT("paint") || Service == TEXT("plates") || Service == TEXT("sell_car");
	if (bForCar && !Car)
	{
		OutText = TEXT("The car is gone");
		return false;
	}
	if (Service == TEXT("sell_car"))
	{
		FBCVehicleReadout Readout;
		Car->GetReadout(Readout);
		if (Car->FindSeatOf(By) != INDEX_NONE)
		{
			Car->TryExit(By, true);
		}
		if (!CarPawn->Destroy())
		{
			return false;
		}
		Player->AddMoney(-Row.Price);
		OutText = FString::Printf(TEXT("Sold: %s"), *Readout.Name);
		Raise(BCEconomyTags::CarSold, By, nullptr, By->GetActorLocation(), Readout.Model, static_cast<float>(-Row.Price));
		OutCents = -Row.Price;
		return true;
	}
	const TArray<FBCPaintOffer>& Paints = BCEconomyTables::GetPaints();
	const int32 Paint = FCString::Atoi(*Extra);
	if ((Service == TEXT("paint") && !Paints.IsValidIndex(Paint)) || (Row.Price > 0 && !Player->AddMoney(-Row.Price)))
	{
		return false;
	}

	// Paid; from here on nothing can fail.
	IBCMissionsInterface* Story = IBCMissionsInterface::Get(this);
	IBCLawInterface* Law = IBCLawInterface::Get(this);
	if (Service == TEXT("paint"))
	{
		Car->SetPaint(Paints[Paint].Colour, FColor(0x0c, 0x0c, 0x0d));
		Car->Wash();
	}
	else if (Service == TEXT("fuel"))
	{
		Car->AddFuel(1.f);
	}
	else if (Service == TEXT("fix"))
	{
		Car->Repair(FMath::Clamp(Offer->Amount, 0.05f, 1.f), Offer->Amount >= 0.99f);
		Car->AddWater();
	}
	else if (Service == TEXT("wash_car"))
	{
		Car->Wash();
	}
	else if (Service == TEXT("plates"))
	{
		Car->SetPlate(FString::Printf(TEXT("AR %d-%d"), Random.RandRange(100, 999), Random.RandRange(100, 999)));
	}
	else if (Service == TEXT("heal") || Service == TEXT("bath"))
	{
		Combatant->Heal(Offer->Amount);
	}
	else if (Service == TEXT("room"))
	{
		Wallet.RoomPlace = Place.Id;
		Wallet.RoomUntil = GetGameHours() + 24.0;
		OutText = TEXT("The room is yours until this time tomorrow");
	}
	else if (Service == TEXT("rumour"))
	{
		// The same place tells the same story all day.
		Wallet.EditSession().Line = BCEconomyTables::PickRumour(GetToday() * 7 + Place.Index);
	}
	else if (Service == TEXT("calm"))
	{
		if (Law && Law->GetHeat(Player) > 0.f)
		{
			Law->SetHeat(Player, FMath::Max(0.f, Law->GetHeat(Player) - Offer->Amount));
		}
	}
	else if (Service == TEXT("donate"))
	{
		if (Story)
		{
			Story->AddSympathy(FMath::Clamp(Row.Price / 200.f, 0.3f, 2.5f) * Style(By, TEXT("sympathyGain")));
		}
		if (IBCLifeInterface* Life = IBCLifeInterface::Get(this))
		{
			FBCDeedReport Deed;
			Deed.Deed = EBCDeed::Kindness;
			Deed.Doer = By;
			Deed.Place = Place.LocationId;
			Deed.Position = By->GetActorLocation();
			Deed.Cents = Row.Price;
			Life->ReportDeed(Deed);
		}
		OutText = TEXT("God bless you. Thank you.");
	}
	else if (Service == TEXT("bribe"))
	{
		if (UBCRobberySubsystem* Robbery = GetRobbery())
		{
			Robbery->SetBribed();
		}
		OutText = TEXT("He takes the money and puts it in his drawer");
	}
	return Done(BCEconomyTags::Bought, -Row.Price);
}

// ---------------------------------------------------------------- hideout

void UBCEconomySubsystem::HideoutRows(const FBCPlace& Place, const UBCWalletComponent& Wallet, const APawn* By, TArray<FBCCounterRow>& Out) const
{
	const FBCSafehouse* House = GetState()->FindSafehouse(Place.Id);
	const ABCPlayerState* Player = Wallet.GetPlayer();
	const IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(By);
	const FBCStash Empty;
	const FBCStash* Found = Stashes.Find(Place.Id);
	const FBCStash& Stash = Found ? *Found : Empty;
	if (!House || !Player || !Combatant)
	{
		return;
	}

	TArray<AActor*> Sacks;
	GetThings()->GetCarried(By, Sacks);
	if (!Sacks.IsEmpty())
	{
		const IBCBagInterface* Bag = Cast<IBCBagInterface>(Sacks.Last());
		FBCCounterRow& Row = NewRow(Out, TEXT("split"), TEXT("bag"), TEXT("The job"), TEXT("Split the money"), Bag ? FString::Printf(TEXT("%s in the sack."), *BCEconomyTables::Money(Bag->GetBagContents().Cents)) : FString(), 0);
		const IBCLawInterface* Law = IBCLawInterface::Get(this);
		if (Bag && GetState()->FindRobbery(Bag->GetBagContents().Source))
		{
			Row.Refusal = TEXT("Get away first");
		}
		else if (Law && Law->GetHeat(Player) >= 3.f && IsKnownHere(By))
		{
			Row.Refusal = TEXT("The police are right behind you");
		}
	}

	const auto Cash = [&](const TCHAR* Verb, int64 Have, int32 Dollars, const TCHAR* Word)
	{
		if (Have >= Dollars * 100)
		{
			NewRow(Out, Verb, FName(*FString::FromInt(Dollars * 100)), TEXT("Money"), FString::Printf(TEXT("%s $%d"), Word, Dollars), TEXT("This money belongs to the whole gang."), 0);
		}
	};
	for (const int32 Dollars : { 10, 100, 1000 })
	{
		Cash(TEXT("putcash"), Player->Money, Dollars, TEXT("Put away"));
	}
	for (const int32 Dollars : { 10, 100, 1000 })
	{
		Cash(TEXT("takecash"), Stash.Cents, Dollars, TEXT("Take out"));
	}

	int32 Stored = 0;
	for (const FBCItemStack& Stack : Stash.Items)
	{
		Stored += Stack.Count;
		FBCCounterRow& Row = NewRow(Out, TEXT("take"), Stack.Item, TEXT("Stash"), BCEconomyTables::GetName(this, Stack.Item), FString(), 0);
		Row.Picture = Stack.Item;
		Row.Stock = Stack.Count;
		Row.Owned = Wallet.CountItem(Stack.Item);
	}
	for (const FBCLoadoutEntry& Gun : Stash.Guns)
	{
		FBCCounterRow& Row = NewRow(Out, TEXT("takegun"), Gun.Weapon, TEXT("Stash"), BCEconomyTables::GetName(this, Gun.Weapon), FString::Printf(TEXT("Ammunition: %d."), Gun.Clip + Gun.Reserve), 0);
		Row.Picture = Gun.Weapon;
		Row.Stock = 1;
	}
	const int32 Room = (House->Upgrades & BCHideoutBits::Floor) ? 240 : 60;
	for (const FBCItemStack& Stack : Wallet.GetItems())
	{
		FBCCounterRow& Row = NewRow(Out, TEXT("put"), Stack.Item, TEXT("Put away"), BCEconomyTables::GetName(this, Stack.Item), FString(), 0);
		Row.Picture = Stack.Item;
		Row.Owned = Stack.Count;
		Row.Stock = FMath::Min(Stack.Count, FMath::Max(0, Room - Stored));
		if (Row.Stock <= 0)
		{
			Row.Refusal = TEXT("There's no more room under the floor");
		}
	}
	const IBCMissionsInterface* Work = IBCMissionsInterface::Get(this);
	FBCMissionView Job;
	const bool bBusy = Work && Work->GetMissionView(Player, Job);
	TArray<FBCLoadoutEntry> Loadout;
	Combatant->GetLoadout(Loadout);
	for (const FBCLoadoutEntry& Gun : Loadout)
	{
		const FBCGunOffer* Offer = BCEconomyTables::FindGun(Gun.Weapon);
		if (Offer && !Offer->bEach && !FindEntry(Stash.Guns, Gun.Weapon))
		{
			FBCCounterRow& Row = NewRow(Out, TEXT("putgun"), Gun.Weapon, TEXT("Put away"), Offer->Name, TEXT("With all its ammunition."), 0);
			Row.Picture = Gun.Weapon;
			Row.Stock = 1;
			// A mission that is tried again gives everybody their guns of the checkpoint: the hidden one would exist twice.
			Row.Refusal = bBusy ? TEXT("Not in the middle of a job") : TEXT("");
		}
		if (Offer && Offer->BoxPrice > 0 && (House->Upgrades & BCHideoutBits::Bench))
		{
			FBCCounterRow& Row = NewRow(Out, TEXT("load"), Gun.Weapon, TEXT("Bench"), FString::Printf(TEXT("Load ammunition, %s"), Offer->Name), FString::Printf(TEXT("A box of %d at half price."), Offer->BoxRounds), Offer->BoxPrice / 2);
			Row.Picture = Gun.Weapon;
			Row.Owned = Gun.Reserve;
			CheckMoney(Row, Player);
		}
	}

	for (const FName Mine : Wallet.GetOutfits())
	{
		const FBCOutfitOffer* Outfit = BCEconomyTables::FindOutfit(this, Mine);
		NewRow(Out, TEXT("wear"), Mine, TEXT("Clothes"), Outfit ? Outfit->Name : BCEconomyTables::GetName(this, Mine), Outfit ? Outfit->Text : FString(), 0).Picture = Mine;
	}

	const APawn* CarPawn = FindCar(Place.GetDoorLocation(), 2600.f, By);
	if (const IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(CarPawn))
	{
		FBCVehicleReadout Readout;
		Car->GetReadout(Readout);
		FBCCounterRow& Row = NewRow(Out, TEXT("garage"), TEXT("store"), TEXT("Garage"), FString::Printf(TEXT("Hide the %s"), *Readout.Name), TEXT("Nobody will see it here. Its gas and its damage stay the same."), 0);
		Row.Picture = Readout.Model;
		TArray<AActor*> Inside;
		GetThings()->GetCarried(CarPawn, Inside);
		const IBCMissionsInterface* Story = IBCMissionsInterface::Get(this);
		if (Stash.Cars.Num() >= GetGarageSize(Place.Id))
		{
			Row.Refusal = TEXT("The garage is full");
		}
		else if (!Inside.IsEmpty())
		{
			Row.Refusal = TEXT("There's a sack in it");
		}
		else if (Story && Story->IsMissionActor(CarPawn))
		{
			Row.Refusal = TEXT("You need it for the job");
		}
		else
		{
			Row.Refusal = GetOtherDriver(CarPawn, By);
		}
		if ((House->Upgrades & BCHideoutBits::Garage) && (Readout.Health < 0.99f || Readout.EngineHealth < 0.99f))
		{
			FBCCounterRow& Fix = NewRow(Out, TEXT("garage"), TEXT("fix"), TEXT("Garage"), TEXT("Fix it here"), TEXT("You only pay for the parts."), 250);
			Fix.Picture = Readout.Model;
			CheckMoney(Fix, Player);
		}
	}
	const UBCVehicleServiceBase* Vehicles = UBCVehicleServiceBase::Get(this);
	for (int32 Index = 0; Index < Stash.Cars.Num() && Vehicles; ++Index)
	{
		const FBCVehicleRecord& Record = Stash.Cars[Index];
		// The plate is in the id: if somebody else took a car a moment ago, the numbers have moved and this row no longer exists.
		FBCCounterRow& Row = NewRow(Out, TEXT("drive"), FName(*FString::Printf(TEXT("%d|%s"), Index, *Record.Plate)), TEXT("Garage"), BCEconomyTables::GetName(this, Record.Model), FString::Printf(TEXT("Plate %s, tank %d%%."), Record.Plate.IsEmpty() ? TEXT("none") : *Record.Plate, FMath::RoundToInt32(Record.Fuel * 100.f)), 0);
		Row.Picture = Record.Model;
	}

	if (House->Upgrades & BCHideoutBits::Piano)
	{
		NewRow(Out, TEXT("house"), TEXT("piano"), TEXT("House"), TEXT("Play something"), TEXT("Everybody in the room will feel better."), 0);
	}
	if (House->Upgrades & BCHideoutBits::Telephone)
	{
		CheckMoney(NewRow(Out, TEXT("house"), TEXT("telephone"), TEXT("House"), TEXT("Call home"), TEXT("Find out if the police are looking for you. \"Red beans\" means it's safe to come home."), 5), Player);
	}
	if ((House->Upgrades & BCHideoutBits::Medicine) && Combatant->GetHealth() < Combatant->GetMaxHealth() - 0.5f)
	{
		NewRow(Out, TEXT("dress"), TEXT("wounds"), TEXT("House"), TEXT("Dress the wounds"), TEXT("From the medicine shelf."), 0);
	}
	for (const FBCRecipe& Recipe : BCEconomyTables::GetRecipes(this))
	{
		// Only what they have at least one part for, or the list would be a cookery book.
		if (Recipe.Where == TEXT("still") || (Recipe.Where == TEXT("bench") && !(House->Upgrades & BCHideoutBits::Bench)))
		{
			continue;
		}
		bool bAny = false;
		FString Missing;
		FString Needs;
		for (const FBCItemStack& Part : Recipe.Uses)
		{
			const int32 Have = Count(Player, Part.Item);
			const FString Name = BCEconomyTables::GetName(this, Part.Item);
			bAny |= Have > 0;
			Needs += (Needs.IsEmpty() ? TEXT("") : TEXT(", ")) + (Part.Count == 1 ? Name : FString::Printf(TEXT("%s (%d)"), *Name, Part.Count));
			if (Have < Part.Count && Missing.IsEmpty())
			{
				Missing = TEXT("You need more: ") + (Part.Count == 1 ? Name : FString::Printf(TEXT("%s (%d)"), *Name, Part.Count));
			}
		}
		if (bAny)
		{
			FBCCounterRow& Row = NewRow(Out, TEXT("make"), Recipe.Id, TEXT("Make"), Recipe.Name, FString::Printf(TEXT("%s You need: %s."), *Recipe.Text, *Needs), 0);
			Row.Picture = Recipe.Makes[0].Item;
			Row.Owned = Count(Player, Recipe.Makes[0].Item);
			Row.Stock = 1;
			Row.Refusal = Missing;
		}
	}
	const TArray<FBCUpgrade>& Upgrades = BCEconomyTables::GetUpgrades(this);
	for (int32 Index = 0; Index < Upgrades.Num(); ++Index)
	{
		if (!(House->Upgrades & (1 << Index)))
		{
			FBCCounterRow& Row = NewRow(Out, TEXT("up"), Upgrades[Index].Id, TEXT("House"), Upgrades[Index].Name, Upgrades[Index].Text, FMath::RoundToInt32(Upgrades[Index].Price * Style(By, TEXT("prices"))));
			Row.Picture = Upgrades[Index].Id;
			Row.Stock = 1;
			CheckMoney(Row, Player);
		}
	}
}

bool UBCEconomySubsystem::RunHideoutRow(UBCWalletComponent& Wallet, const FBCPlace& Place, APawn* By, const FBCCounterRow& Row, const FString& Verb, FName What, int32 Count, FString& OutText, int64& OutCents)
{
	ABCPlayerState* Player = Wallet.GetPlayer();
	IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(By);
	if (!Player || !Combatant)
	{
		return false;
	}
	if (Verb == TEXT("wear"))
	{
		IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(By);
		// Nobody asks why. Whoever watches the change can still tell it.
		if (!Person || !Wallet.GetOutfits().Contains(What))
		{
			return false;
		}
		Person->SetOutfit(What == TEXT("default") ? NAME_None : What);
		Raise(BCEconomyTags::Outfit, By, nullptr, By->GetActorLocation(), What, 0.f);
		OutText = Row.Name;
		return true;
	}
	if (!IsHideout(Place.Id))
	{
		return false;
	}
	FBCStash& Stash = Stashes.FindOrAdd(Place.Id);
	if (Verb == TEXT("split"))
	{
		TArray<AActor*> Sacks;
		GetThings()->GetCarried(By, Sacks);
		return !Sacks.IsEmpty() && SplitBag(Sacks.Last(), By, OutText);
	}
	if (Verb == TEXT("putcash") || Verb == TEXT("takecash"))
	{
		const int64 Cents = static_cast<int64>(FCString::Atoi(*What.ToString())) * Count;
		if (Cents <= 0)
		{
			return false;
		}
		if (Verb == TEXT("putcash"))
		{
			if (!Player->AddMoney(-Cents))
			{
				OutText = TEXT("You don't have that much");
				return false;
			}
			Stash.Cents += Cents;
			OutCents = -Cents;
			return true;
		}
		if (Stash.Cents < Cents)
		{
			OutText = TEXT("There isn't that much here");
			return false;
		}
		Stash.Cents -= Cents;
		Player->AddMoney(Cents);
		OutCents = Cents;
		return true;
	}
	if (Verb == TEXT("put"))
	{
		if (!Wallet.RemoveItem(What, Count))
		{
			return false;
		}
		BCEconomyTables::AddStack(Stash.Items, What, Count);
		return true;
	}
	if (Verb == TEXT("take"))
	{
		if (BCEconomyTables::CountOf(Stash.Items, What) < Count || !Give(Player, What, Count))
		{
			OutText = TEXT("Your pockets are full");
			return false;
		}
		BCEconomyTables::RemoveStack(Stash.Items, What, Count);
		return true;
	}
	if (Verb == TEXT("putgun"))
	{
		TArray<FBCLoadoutEntry> Loadout;
		Combatant->GetLoadout(Loadout);
		const FBCLoadoutEntry* Mine = FindEntry(Loadout, What);
		if (!Mine || FindEntry(Stash.Guns, What))
		{
			return false;
		}
		const FBCLoadoutEntry Kept = *Mine;
		if (!Combatant->TakeWeapon(What))
		{
			return false;
		}
		Stash.Guns.Add(Kept);
		return true;
	}
	if (Verb == TEXT("takegun"))
	{
		const int32 Index = Stash.Guns.IndexOfByPredicate([What](const FBCLoadoutEntry& Entry) { return Entry.Weapon == What; });
		if (Index == INDEX_NONE)
		{
			return false;
		}
		const FBCLoadoutEntry Gun = Stash.Guns[Index];
		Stash.Guns.RemoveAt(Index);
		Combatant->GiveWeapon(Gun.Weapon, Gun.Clip + Gun.Reserve, false);
		return true;
	}
	if (Verb == TEXT("load"))
	{
		const FBCGunOffer* Gun = BCEconomyTables::FindGun(What);
		const int64 Price = static_cast<int64>(Row.Price) * Count;
		if (!Gun || !Player->AddMoney(-Price))
		{
			return false;
		}
		Combatant->GiveAmmo(What, Gun->BoxRounds * Count);
		OutCents = -Price;
		return true;
	}
	if (Verb == TEXT("dress"))
	{
		Combatant->Heal(1000.f);
		return true;
	}
	if (Verb == TEXT("garage"))
	{
		bool bWorked = false;
		if (What == TEXT("store"))
		{
			StoreCar(Wallet, Place.Id, By, bWorked, OutText);
		}
		else if (IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(FindCar(Place.GetDoorLocation(), 2600.f, By)); Car && Player->AddMoney(-Row.Price))
		{
			Car->Repair(1.f, true);
			OutCents = -Row.Price;
			bWorked = true;
		}
		return bWorked;
	}
	if (Verb == TEXT("drive"))
	{
		bool bWorked = false;
		TakeCar(Wallet, Place.Id, By, FCString::Atoi(*What.ToString()), bWorked, OutText);
		return bWorked;
	}
	if (Verb == TEXT("house"))
	{
		OutCents = What == TEXT("telephone") ? -5 : 0;
		return UseHouse(Wallet, Place, By, What, OutText);
	}
	if (Verb == TEXT("make"))
	{
		const FBCRecipe* Recipe = BCEconomyTables::GetRecipes(this).FindByPredicate([What](const FBCRecipe& Other) { return Other.Id == What; });
		if (!Recipe || !Row.Refusal.IsEmpty())
		{
			return false;
		}
		TArray<FBCItemStack> Taken;
		const auto GiveBack = [this, Player](const TArray<FBCItemStack>& Stacks)
		{
			for (const FBCItemStack& Stack : Stacks)
			{
				Give(Player, Stack.Item, Stack.Count);
			}
		};
		for (const FBCItemStack& Part : Recipe->Uses)
		{
			if (!TakeFrom(Player, Part.Item, Part.Count))
			{
				GiveBack(Taken);
				return false;
			}
			Taken.Add(Part);
		}
		TArray<FBCItemStack> Made;
		for (const FBCItemStack& Thing : Recipe->Makes)
		{
			if (!Give(Player, Thing.Item, Thing.Count))
			{
				// All or nothing.
				for (const FBCItemStack& Back : Made)
				{
					TakeFrom(Player, Back.Item, Back.Count);
				}
				GiveBack(Taken);
				OutText = TEXT("Your pockets are full");
				return false;
			}
			Made.Add(Thing);
		}
		OutText = Recipe->Name;
		return true;
	}
	if (Verb == TEXT("up"))
	{
		const TArray<FBCUpgrade>& Upgrades = BCEconomyTables::GetUpgrades(this);
		const int32 Index = Upgrades.IndexOfByPredicate([What](const FBCUpgrade& Upgrade) { return Upgrade.Id == What; });
		FBCSafehouse* House = GetState()->EditSafehouse(Place.Id);
		if (Index == INDEX_NONE || !House || (House->Upgrades & (1 << Index)) || !Player->AddMoney(-Row.Price))
		{
			return false;
		}
		House->Upgrades |= 1 << Index;
		GetState()->MarkSafehouses();
		OutText = Row.Name;
		OutCents = -Row.Price;
		return true;
	}
	return false;
}

void UBCEconomySubsystem::StoreCar(UBCWalletComponent& Wallet, FName Place, APawn* By, bool& bOutWorked, FString& OutText)
{
	bOutWorked = false;
	const FBCPlace* Building = GetThings()->FindPlace(Place);
	APawn* CarPawn = Building ? FindCar(Building->GetDoorLocation(), 2600.f, By) : nullptr;
	IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(CarPawn);
	FBCStash& Stash = Stashes.FindOrAdd(Place);
	if (!Car || CarPawn->IsActorBeingDestroyed() || Stash.Cars.Num() >= GetGarageSize(Place))
	{
		return;
	}
	if (Car->FindSeatOf(By) != INDEX_NONE)
	{
		Car->TryExit(By, true);
	}
	FBCVehicleRecord Record;
	Car->WriteRecord(Record);
	// Out of the world in the same moment as into the book: the car is never in both.
	if (!CarPawn->Destroy())
	{
		return;
	}
	Record.Owner = TEXT("player");
	Stash.Cars.Add(Record);
	if (FBCSafehouse* House = GetState()->EditSafehouse(Place))
	{
		House->Cars = static_cast<uint8>(FMath::Min(255, Stash.Cars.Num()));
		GetState()->MarkSafehouses();
	}
	OutText = TEXT("Nobody will find it here");
	bOutWorked = true;
}

void UBCEconomySubsystem::TakeCar(UBCWalletComponent& Wallet, FName Place, APawn* By, int32 Index, bool& bOutWorked, FString& OutText)
{
	bOutWorked = false;
	UBCVehicleServiceBase* Vehicles = UBCVehicleServiceBase::Get(this);
	const UBCInteractionServiceBase* Things = GetThings();
	const FBCPlace* Building = Things->FindPlace(Place);
	FBCStash& Stash = Stashes.FindOrAdd(Place);
	if (!Vehicles || !Building || !Stash.Cars.IsValidIndex(Index))
	{
		return;
	}
	// On its parking place, or in the street before the door.
	FTransform Spot(FRotator(0.f, Building->Transform.Rotator().Yaw + 90.f, 0.f), Building->GetDoorLocation() + Building->Transform.GetUnitAxis(EAxis::X) * 550.f);
	for (const FBCMark& Mark : Building->Marks)
	{
		if (Mark.Kind == TEXT("car") && !Vehicles->FindVehicle(Mark.Location, 250.f))
		{
			Spot = FTransform(FRotator(0.f, Mark.Yaw, 0.f), Mark.Location);
			break;
		}
	}
	if (Vehicles->FindVehicle(Spot.GetLocation(), 250.f))
	{
		OutText = TEXT("Something is in the way");
		return;
	}
	FBCVehicleRecord Record = Stash.Cars[Index];
	Stash.Cars.RemoveAt(Index);
	Record.Transform = FTransform(Spot.GetRotation(), Spot.GetLocation() + FVector(0.f, 0.f, 40.f));
	Record.bKeys = true;
	Record.bLocked = false;
	if (!Vehicles->RestoreVehicle(Record))
	{
		Stash.Cars.Insert(Record, Index);
		OutText = TEXT("It won't start");
		return;
	}
	if (FBCSafehouse* House = GetState()->EditSafehouse(Place))
	{
		House->Cars = static_cast<uint8>(FMath::Min(255, Stash.Cars.Num()));
		GetState()->MarkSafehouses();
	}
	OutText = TEXT("The car is outside");
	bOutWorked = true;
}

// ---------------------------------------------------------------- gifts

void UBCEconomySubsystem::GiftRows(const UBCWalletComponent& Wallet, const APawn* By, const AActor* Person, TArray<FBCCounterRow>& Out) const
{
	const ABCPlayerState* Player = Wallet.GetPlayer();
	const bool bFriend = PlayerOf(Person) != nullptr;
	const IBCAIPerson* Somebody = Cast<IBCAIPerson>(Person);
	for (const FBCCause& Cause : BCEconomyTables::GetCauses(this))
	{
		const int32 Left = Cause.Total - Given.FindRef(Cause.Id);
		if (Somebody && Player && Somebody->GetPersonId() == Cause.Who && Left > 0)
		{
			FBCCounterRow& Row = NewRow(Out, TEXT("cause"), Cause.Id, TEXT("A good cause"), Cause.Name, FString::Printf(TEXT("%s %s of %s so far."), *Cause.Text, *BCEconomyTables::Money(Cause.Total - Left), *BCEconomyTables::Money(Cause.Total)), FMath::Min(Cause.Step, Left));
			Row.Stock = 1;
			CheckMoney(Row, Player);
		}
	}
	for (const int32 Dollars : { 1, 5, 20, 100 })
	{
		if (Player && Player->Money >= Dollars * 100)
		{
			NewRow(Out, TEXT("cash"), FName(*FString::FromInt(Dollars)), TEXT("Give"), FString::Printf(TEXT("$%d"), Dollars), FString(), Dollars * 100);
		}
	}
	for (const FBCItemStack& Stack : Wallet.GetItems())
	{
		const FBCItemDef* Def = BCEconomyTables::FindItem(this, Stack.Item);
		if (bFriend || (Def && (Def->Effect.Gift > 0.f || Def->Kind == EBCItemKind::Food || Def->Kind == EBCItemKind::Valuable || Def->Kind == EBCItemKind::Gift)))
		{
			FBCCounterRow& Row = NewRow(Out, TEXT("give"), Stack.Item, TEXT("Give"), BCEconomyTables::GetName(this, Stack.Item), Def ? Def->Text : FString(), 0);
			Row.Picture = Stack.Item;
			Row.Stock = Stack.Count;
			Row.Owned = Stack.Count;
		}
	}
}

bool UBCEconomySubsystem::RunGiftRow(UBCWalletComponent& Wallet, APawn* By, const FBCCounterRow& Row, const FString& Verb, FName What, int32 Count, FString& OutText, int64& OutCents)
{
	AActor* Person = Wallet.GetSession().Person.Get();
	if (!Person)
	{
		return false;
	}
	const int64 Cents = Verb == TEXT("cash") ? static_cast<int64>(FCString::Atoi(*What.ToString())) * 100 * Count : 0;
	if (ABCPlayerState* Friend = PlayerOf(Person))
	{
		const bool bWorked = Cents > 0 ? HandMoney(Wallet, Friend, Cents, OutText) : HandOver(Wallet, Friend, What, Count, OutText);
		OutCents = bWorked ? -Cents : 0;
		return bWorked;
	}
	IBCAIPerson* Other = Cast<IBCAIPerson>(Person);
	if (!Other || !Other->IsAliveAndUp())
	{
		return false;
	}
	if (Verb == TEXT("cause"))
	{
		const FBCCause* Cause = BCEconomyTables::GetCauses(this).FindByPredicate([What](const FBCCause& Item) { return Item.Id == What; });
		int32* Before = Cause ? &Given.FindOrAdd(What) : nullptr;
		if (!Cause || Other->GetPersonId() != Cause->Who || *Before >= Cause->Total || !Wallet.GetPlayer()->AddMoney(-Row.Price))
		{
			return false;
		}
		*Before = FMath::Min(Cause->Total, *Before + Row.Price);
		const bool bDone = *Before >= Cause->Total;
		OutCents = -Row.Price;
		OutText = bDone ? Cause->Done : Cause->Name;
		Wallet.EditSession().Line = bDone ? TEXT("That's everything I owed. I don't know how to thank you.") : TEXT("I'll write down that it's paid. I won't write down who paid it.");
		IBCLifeInterface* Town = IBCLifeInterface::Get(this);
		if (Town)
		{
			Town->AddOpinion(Cause->Who, CastOf(By), Cause->Opinion);
		}
		if (IBCMissionsInterface* Story = IBCMissionsInterface::Get(this))
		{
			Story->AddSympathy(Cause->Sympathy * Style(By, TEXT("sympathyGain")));
			if (bDone)
			{
				Story->SetFlag(FName(*(TEXT("cause_") + Cause->Id.ToString())), TEXT("done"));
			}
		}
		if (bDone && Town)
		{
			// The deed is known. Who paid is not.
			Town->PublishStory(Cause->Name, Cause->Done, NAME_None, 45);
		}
		if (IBCRippleInterface* Ripples = IBCRippleInterface::Get(this))
		{
			FBCRippleReport Report;
			Report.Kind = TEXT("gift");
			Report.Position = Person->GetActorLocation();
			Report.Cents = static_cast<int32>(Row.Price);
			Ripples->ReportRipple(Report);
		}
		Raise(BCEconomyTags::Gift, By, Person, Person->GetActorLocation(), NAME_None, static_cast<float>(Row.Price));
		return true;
	}
	float Points = 0.f;
	int64 Worth = Cents;
	if (Cents > 0)
	{
		if (!Wallet.GetPlayer()->AddMoney(-Cents))
		{
			return false;
		}
		Points = FMath::Min(20.f, FMath::Sqrt(static_cast<float>(Cents) / 100.f) * 2.2f);
		OutCents = -Cents;
	}
	else
	{
		const FBCItemDef* Def = BCEconomyTables::FindItem(this, What);
		if (Verb != TEXT("give") || !Def || !Wallet.RemoveItem(What, Count))
		{
			return false;
		}
		Points = Def->Effect.Gift > 0.f ? Def->Effect.Gift : FMath::Clamp(Def->Sell / 250.f, 1.f, 15.f);
		Worth = static_cast<int64>(Def->Price) * Count;
	}
	const FName Resident = Other->GetPersonId();
	if (IBCLifeInterface* Life = IBCLifeInterface::Get(this))
	{
		Life->AddOpinion(Resident, CastOf(By), Points);
		FBCDeedReport Deed;
		Deed.Deed = EBCDeed::Kindness;
		Deed.Doer = By;
		Deed.Person = Person;
		Deed.Resident = Resident;
		Deed.Position = Person->GetActorLocation();
		Deed.Cents = static_cast<int32>(FMath::Min<int64>(Worth, MAX_int32));
		Deed.Weight = FMath::Clamp(Points / 10.f, 0.3f, 2.f);
		Life->ReportDeed(Deed);
	}
	if (IBCMissionsInterface* Story = IBCMissionsInterface::Get(this))
	{
		Story->AddSympathy(Points * 0.12f * Style(By, TEXT("sympathyGain")));
	}
	Raise(BCEconomyTags::Gift, By, Person, Person->GetActorLocation(), Cents > 0 ? NAME_None : What, static_cast<float>(Worth));
	Wallet.EditSession().Line = Points > 10.f ? TEXT("You didn't have to do that. Thank you.") : TEXT("That's kind of you.");
	OutText = FString::Printf(TEXT("%s thanks you"), *Other->GetPersonName());
	return true;
}
