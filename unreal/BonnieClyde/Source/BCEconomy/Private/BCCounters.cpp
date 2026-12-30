// The rows of every counter, and what they do. Part of UBCEconomySubsystem.
#include "BCEconomySettings.h"
#include "BCEconomyStateComponent.h"
#include "BCEconomySubsystem.h"
#include "BCEconomyTables.h"
#include "BCEconomyTags.h"
#include "BCGameFramework.h"
#include "BCRobberySubsystem.h"
#include "BCWalletComponent.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCLawInterface.h"
#include "Interfaces/BCLifeInterface.h"
#include "Interfaces/BCMissionsInterface.h"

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

	const FBCLoadoutEntry* FindEntry(const TArray<FBCLoadoutEntry>& Loadout, FName Weapon)
	{
		return Loadout.FindByPredicate([Weapon](const FBCLoadoutEntry& Entry) { return Entry.Weapon == Weapon; });
	}

	constexpr int32 PoliceBribe = 6000;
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
	const ABCGameState* Game = GetWorld()->GetGameState<ABCGameState>();
	const FShelfState* Shelf = Shelves.Find(Place);
	return Shelf && Game && Shelf->Day == Game->Day ? FMath::Max(0, Full - Shelf->Sold.FindRef(Item)) : Full;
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
		if (const FBCTrade* Trade = BCEconomyTables::FindTrade(*Place))
		{
			const IBCLifeInterface* Life = IBCLifeInterface::Get(this);
			const FName Keeper = Life && !Place->LocationId.IsNone() ? Life->GetKeeper(Place->LocationId) : NAME_None;
			Out.Speaker = Keeper.IsNone() ? FString(Trade->Keeper) : Life->GetResidentName(Keeper);
			Out.Line = Session.Line.IsEmpty() ? FString(Trade->Greeting) : Session.Line;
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

void UBCEconomySubsystem::GoodsRows(const UBCWalletComponent& Wallet, float Rate, bool bEverything, TArray<FBCCounterRow>& Out) const
{
	int64 Total = 0;
	TArray<FBCCounterRow> Rows;
	for (const FBCItemStack& Stack : Wallet.GetItems())
	{
		const FBCItemDef* Def = BCEconomyTables::FindItem(this, Stack.Item);
		if (!Def || Def->Sell <= 0 || (Def->Kind != EBCItemKind::Valuable && !bEverything && Def->Id != TEXT("moonshine")))
		{
			continue;
		}
		const int32 Price = FMath::Max(1, FMath::RoundToInt32(Def->Sell * Rate));
		FBCCounterRow& Row = NewRow(Rows, TEXT("sell"), Stack.Item, TEXT("Sell"), Def->Name, Def->Text, -Price);
		Row.Picture = Stack.Item;
		Row.Stock = Stack.Count;
		Row.Owned = Stack.Count;
		Total += Def->Kind == EBCItemKind::Valuable ? static_cast<int64>(Price) * Stack.Count : 0;
	}
	if (Rows.Num() > 1 && Total > 0)
	{
		NewRow(Out, TEXT("sellall"), TEXT("all"), TEXT("Sell"), TEXT("All the valuables"), TEXT("Everything that glitters, in one go."), -static_cast<int32>(FMath::Min<int64>(Total, MAX_int32)));
	}
	Out.Append(Rows);
}

void UBCEconomySubsystem::ShopRows(const FBCPlace& Place, const UBCWalletComponent& Wallet, const APawn* By, TArray<FBCCounterRow>& Out) const
{
	const FBCTrade* Trade = BCEconomyTables::FindTrade(Place);
	const ABCPlayerState* Player = Wallet.GetPlayer();
	const IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(By);
	if (!Trade)
	{
		return;
	}
	const float Factor = GetPriceFactor(Place, By) * Trade->Price;
	const auto Priced = [Factor](int32 Cents) { return Cents <= 0 ? 0 : FMath::Max(1, FMath::RoundToInt32(Cents * Factor)); };
	const auto Offers = [Trade](const TCHAR* Service) { return Trade->Services.Contains(FName(Service)); };

	for (const FBCShelfRow& Shelf : Trade->Stock)
	{
		const FBCItemDef* Def = BCEconomyTables::FindItem(this, Shelf.Item);
		if (!Def)
		{
			continue;
		}
		FBCCounterRow& Row = NewRow(Out, TEXT("buy"), Shelf.Item, TEXT("Buy"), Def->Name, Def->Text, Priced(Def->Price));
		Row.Picture = Shelf.Item;
		Row.Stock = GetStock(Place.Id, Shelf.Item, Shelf.Count);
		Row.Owned = Wallet.CountItem(Shelf.Item);
		if (Row.Stock <= 0)
		{
			Row.Refusal = TEXT("Sold out until tomorrow");
		}
		CheckMoney(Row, Player);
	}

	TArray<FBCLoadoutEntry> Loadout;
	if (Combatant)
	{
		Combatant->GetLoadout(Loadout);
	}
	for (const FName Id : Trade->Guns)
	{
		const FBCGunOffer* Gun = BCEconomyTables::FindGun(Id);
		if (!Gun)
		{
			continue;
		}
		const FBCLoadoutEntry* Mine = FindEntry(Loadout, Id);
		if (!Mine || Gun->bEach)
		{
			FBCCounterRow& Row = NewRow(Out, TEXT("gun"), Id, TEXT("Guns"), Gun->Name, FString(), Priced(Gun->Price));
			Row.Picture = Id;
			Row.Owned = Mine ? Mine->Clip : 0;
			Row.Stock = Gun->bEach ? 12 : 1;
			Row.bCrime = Gun->bCrime;
			CheckMoney(Row, Player);
		}
		if (Mine && Gun->BoxPrice > 0)
		{
			FBCCounterRow& Row = NewRow(Out, TEXT("ammo"), Id, TEXT("Guns"), FString::Printf(TEXT("Cartridges, %s"), Gun->Name), FString::Printf(TEXT("A box of %d."), Gun->BoxRounds), Priced(Gun->BoxPrice));
			Row.Picture = Id;
			Row.Owned = Mine->Reserve;
			CheckMoney(Row, Player);
		}
	}

	if (Offers(TEXT("heal")) && Combatant)
	{
		const float Missing = Combatant->GetMaxHealth() - Combatant->GetHealth();
		FBCCounterRow& Row = NewRow(Out, TEXT("svc"), TEXT("heal"), TEXT("Treatment"), TEXT("Have it seen to"), TEXT("Everything that bleeds or aches."), Priced(200 + FMath::RoundToInt32(Missing * 8.f)));
		if (Missing < 1.f)
		{
			Row.Refusal = TEXT("There is nothing wrong with you");
		}
		CheckMoney(Row, Player);
	}
	if (Offers(TEXT("room")))
	{
		FBCCounterRow& Row = NewRow(Out, TEXT("svc"), TEXT("room"), TEXT("Rooms"), TEXT("A room for the night"), TEXT("Any name will do. Then find a bed."), Priced(150));
		if (Wallet.RoomPlace == Place.Id && Wallet.RoomUntil > GetGameHours())
		{
			Row.Refusal = TEXT("Your room is ready");
		}
		CheckMoney(Row, Player);
	}
	if (Offers(TEXT("rumour")))
	{
		FBCCounterRow& Row = NewRow(Out, TEXT("svc"), TEXT("rumour"), TEXT("Talk"), TEXT("What are people saying?"), TEXT("A dollar loosens the tongue."), Priced(100));
		CheckMoney(Row, Player);
	}
	if (Offers(TEXT("bath")))
	{
		FBCCounterRow& Row = NewRow(Out, TEXT("svc"), TEXT("bath"), TEXT("Bath"), TEXT("Hot spring bath"), TEXT("An hour in the water does as much as a day in bed."), Priced(50));
		CheckMoney(Row, Player);
	}
	if (Offers(TEXT("haircut")))
	{
		FBCCounterRow& Row = NewRow(Out, TEXT("svc"), TEXT("haircut"), TEXT("Chair"), TEXT("Shave and a haircut"), TEXT("You look less like your picture. The heat dies down a little."), Priced(75));
		CheckMoney(Row, Player);
	}
	if (Offers(TEXT("donate")))
	{
		FBCCounterRow& Row = NewRow(Out, TEXT("svc"), TEXT("donate"), TEXT("The plate"), TEXT("Put five dollars on the plate"), TEXT("It buys soup for the whole street."), 500);
		CheckMoney(Row, Player);
	}
	if (Offers(TEXT("bribe")))
	{
		const UBCEconomyStateComponent* State = GetState();
		const bool bPlanned = !State->Plan.Place.IsNone() && (State->Plan.Chosen & BCHeistSetup::Bribe);
		FBCCounterRow& Row = NewRow(Out, TEXT("svc"), TEXT("bribe"), TEXT("Quietly"), TEXT("A word with the captain"), TEXT("On the day, his cars will be somewhere else for a while."), FMath::RoundToInt32(PoliceBribe * BCEconomyTables::GetTraits(State->Plan.Place).Tier * Style(By, TEXT("bribeCost"))));
		Row.bCrime = true;
		const IBCLawInterface* Law = IBCLawInterface::Get(this);
		if (!bPlanned)
		{
			Row.Refusal = TEXT("He would ask what for. Make it part of a plan first");
		}
		else if (State->Plan.Done & BCHeistSetup::Bribe)
		{
			Row.Refusal = TEXT("He has been paid");
		}
		else if (Law && Law->GetHeat(Player) >= 1.f)
		{
			Row.Refusal = TEXT("Not while they are looking for you");
		}
		CheckMoney(Row, Player);
	}
	if (Offers(TEXT("outfits")))
	{
		for (const FBCOutfitOffer& Outfit : BCEconomyTables::GetOutfits())
		{
			if (Outfit.bFenceOnly == Trade->bFence && Outfit.Price > 0 && !Wallet.GetOutfits().Contains(Outfit.Id))
			{
				FBCCounterRow& Row = NewRow(Out, TEXT("outfit"), Outfit.Id, TEXT("Clothes"), Outfit.Name, Outfit.Text, Priced(Outfit.Price));
				Row.Picture = Outfit.Id;
				Row.Stock = 1;
				CheckMoney(Row, Player);
			}
		}
		for (const FName Mine : Wallet.GetOutfits())
		{
			const FBCOutfitOffer* Outfit = BCEconomyTables::FindOutfit(Mine);
			NewRow(Out, TEXT("wear"), Mine, TEXT("Wear"), Outfit ? FString(Outfit->Name) : BCEconomyTables::GetName(this, Mine), Outfit ? FString(Outfit->Text) : FString(), 0).Picture = Mine;
		}
	}

	APawn* CarPawn = FindCar(Place.GetDoorLocation(), 2600.f, By);
	const IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(CarPawn);
	if (Car)
	{
		FBCVehicleReadout Readout;
		Car->GetReadout(Readout);
		const UBCVehicleServiceBase* Vehicles = UBCVehicleServiceBase::Get(this);
		const int32 Worth = Vehicles ? Vehicles->GetValue(Readout.Model) * 100 : 40000;
		const auto CarRow = [&](const TCHAR* What, const TCHAR* Name, const FString& Text, int32 Price) -> FBCCounterRow&
		{
			FBCCounterRow& Row = NewRow(Out, TEXT("car"), What, TEXT("Car"), Name, Text, Price);
			Row.Picture = Readout.Model;
			CheckMoney(Row, Player);
			return Row;
		};
		if (Offers(TEXT("fuel")) && Readout.Fuel < 0.97f)
		{
			CarRow(TEXT("fuel"), TEXT("Fill the tank"), Readout.Name, Priced(FMath::RoundToInt32((1.f - Readout.Fuel) * 252.f)));
		}
		if (Offers(TEXT("fix")))
		{
			const float Hurt = 1.f - FMath::Min(Readout.Health, Readout.EngineHealth);
			FBCCounterRow& Row = CarRow(TEXT("fix"), TEXT("Put it right"), TEXT("Engine, glass, tyres, dents and bullet holes."), Priced(300 + FMath::RoundToInt32(Hurt * Worth * 0.12f)));
			if (Readout.bBurning)
			{
				Row.Refusal = TEXT("It is on fire!");
			}
		}
		if (Offers(TEXT("wash_car")) && Readout.Dirt > 0.15f)
		{
			CarRow(TEXT("wash"), TEXT("Wash it"), TEXT("A clean car is a respectable car."), Priced(25));
		}
		if (Offers(TEXT("paint")))
		{
			const TArray<FBCPaintOffer>& Paints = BCEconomyTables::GetPaints();
			for (int32 Index = 0; Index < Paints.Num(); ++Index)
			{
				NewRow(Out, TEXT("paint"), FName(*FString::FromInt(Index)), TEXT("Paint"), Paints[Index].Name, TEXT("Two coats, and nobody writes anything down."), Priced(1200)).Picture = Readout.Model;
				CheckMoney(Out.Last(), Player);
			}
		}
		if (Offers(TEXT("plates")))
		{
			CarRow(TEXT("plates"), TEXT("Other plates"), TEXT("From a wreck in Arkansas."), Priced(400)).bCrime = true;
		}
		if (Offers(TEXT("sell_car")))
		{
			const IBCMissionsInterface* Story = IBCMissionsInterface::Get(this);
			const float Condition = FMath::Clamp(FMath::Min(Readout.Health, Readout.EngineHealth), 0.1f, 1.f);
			FBCCounterRow& Row = CarRow(TEXT("sell"), TEXT("Sell the car"), FString::Printf(TEXT("%s, no questions."), *Readout.Name), -FMath::Max(100, FMath::RoundToInt32(Worth * 0.22f * Condition * Style(By, TEXT("fencePrice")))));
			Row.bCrime = true;
			TArray<AActor*> Sacks;
			GetThings()->GetCarried(CarPawn, Sacks);
			if (Story && Story->IsMissionActor(CarPawn))
			{
				Row.Refusal = TEXT("You need it");
			}
			else if (!Sacks.IsEmpty())
			{
				Row.Refusal = TEXT("There is a sack in it");
			}
		}
	}

	if (Offers(TEXT("sell_goods")) || Offers(TEXT("sell_moonshine")))
	{
		const IBCLawInterface* Law = IBCLawInterface::Get(this);
		// Hot goods are cheap goods.
		const float Heat = Law ? Law->GetHeat(Player) : 0.f;
		const float Rate = Style(By, TEXT("fencePrice")) * FMath::Clamp(1.f - 0.07f * Heat, 0.6f, 1.f) * (Place.Use == TEXT("pawn") ? 0.7f : 1.f);
		if (Offers(TEXT("sell_goods")))
		{
			GoodsRows(Wallet, Rate, false, Out);
		}
		else if (Wallet.CountItem(TEXT("moonshine")) > 0)
		{
			const FBCItemDef* Jar = BCEconomyTables::FindItem(this, TEXT("moonshine"));
			FBCCounterRow& Row = NewRow(Out, TEXT("sell"), TEXT("moonshine"), TEXT("Sell"), Jar->Name, Jar->Text, -FMath::RoundToInt32(Jar->Sell * 1.35f));
			Row.Picture = Jar->Id;
			Row.Stock = Wallet.CountItem(Jar->Id);
		}
	}
	if (Trade->bFence)
	{
		for (const FBCLoadoutEntry& Entry : Loadout)
		{
			const FBCGunOffer* Gun = BCEconomyTables::FindGun(Entry.Weapon);
			if (Gun && !Gun->bEach)
			{
				FBCCounterRow& Row = NewRow(Out, TEXT("sellgun"), Entry.Weapon, TEXT("Sell"), Gun->Name, TEXT("With whatever is in it."), -FMath::RoundToInt32(Gun->Price * 0.4f * Style(By, TEXT("fencePrice"))));
				Row.Picture = Entry.Weapon;
				Row.Stock = 1;
			}
		}
	}
}

bool UBCEconomySubsystem::RunShopRow(UBCWalletComponent& Wallet, const FBCPlace& Place, APawn* By, const FBCCounterRow& Row, const FString& Verb, FName What, int32 Count, FString& OutText, int64& OutCents)
{
	ABCPlayerState* Player = Wallet.GetPlayer();
	IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(By);
	ABCGameState* Game = GetWorld()->GetGameState<ABCGameState>();
	if (!Player || !Combatant || !Game)
	{
		return false;
	}
	const auto Sold = [&](FName Item, int32 Pieces)
	{
		FShelfState& Shelf = Shelves.FindOrAdd(Place.Id);
		if (Shelf.Day != Game->Day)
		{
			Shelf.Day = Game->Day;
			Shelf.Sold.Reset();
		}
		Shelf.Sold.FindOrAdd(Item) += Pieces;
	};
	const auto Done = [&](const FGameplayTag& Tag, int64 Cents)
	{
		OutCents = Cents;
		Raise(Tag, By, nullptr, By->GetActorLocation(), What, static_cast<float>(FMath::Abs(Cents)));
		Wallet.SendCue(TEXT("till"));
		return true;
	};
	const int64 Price = static_cast<int64>(Row.Price) * Count;

	if (Verb == TEXT("buy"))
	{
		// Money first; if the pockets are full it comes straight back. Nothing else can happen in between.
		if (!Player->AddMoney(-Price))
		{
			OutText = TEXT("Not enough money");
			return false;
		}
		const FBCItemDef* Def = BCEconomyTables::FindItem(this, What);
		if (Def && (Def->Id == TEXT("blue_plate") || Def->Id == TEXT("coffee")))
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
		Sold(What, Count);
		OutText = Row.Name;
		return Done(BCEconomyTags::Bought, -Price);
	}
	if (Verb == TEXT("gun"))
	{
		const FBCGunOffer* Gun = BCEconomyTables::FindGun(What);
		if (!Gun || !Player->AddMoney(-Price))
		{
			return false;
		}
		Combatant->GiveWeapon(What, Gun->bEach ? Count : Gun->Rounds, false);
		OutText = Gun->Name;
		return Done(BCEconomyTags::Bought, -Price);
	}
	if (Verb == TEXT("ammo"))
	{
		const FBCGunOffer* Gun = BCEconomyTables::FindGun(What);
		if (!Gun || !Player->AddMoney(-Price))
		{
			return false;
		}
		Combatant->GiveAmmo(What, Gun->BoxRounds * Count);
		OutText = Row.Name;
		return Done(BCEconomyTags::Bought, -Price);
	}
	if (Verb == TEXT("outfit"))
	{
		if (Wallet.GetOutfits().Contains(What) || !Player->AddMoney(-Row.Price))
		{
			return false;
		}
		Wallet.AddOutfit(What);
		OutText = Row.Name;
		return Done(BCEconomyTags::Bought, -Row.Price);
	}
	if (Verb == TEXT("wear"))
	{
		return RunHideoutRow(Wallet, Place, By, Row, Verb, What, 1, OutText, OutCents);
	}
	if (Verb == TEXT("sell"))
	{
		if (!Wallet.RemoveItem(What, Count))
		{
			return false;
		}
		Player->AddMoney(-Price);
		OutText = Row.Name;
		return Done(BCEconomyTags::Sold, -Price);
	}
	if (Verb == TEXT("sellall"))
	{
		TArray<FBCCounterRow> Rows;
		ShopRows(Place, Wallet, By, Rows);
		int64 Total = 0;
		for (const FBCCounterRow& Each : Rows)
		{
			const FBCItemDef* Def = Each.Id.ToString().StartsWith(TEXT("sell:")) ? BCEconomyTables::FindItem(this, Each.Picture) : nullptr;
			const int32 Have = Def && Def->Kind == EBCItemKind::Valuable ? Wallet.CountItem(Def->Id) : 0;
			if (Have > 0 && Wallet.RemoveItem(Def->Id, Have))
			{
				Total += static_cast<int64>(-Each.Price) * Have;
			}
		}
		if (Total <= 0)
		{
			return false;
		}
		Player->AddMoney(Total);
		OutText = TEXT("Pleasure doing business");
		return Done(BCEconomyTags::Sold, Total);
	}
	if (Verb == TEXT("sellgun"))
	{
		if (!Combatant->TakeWeapon(What))
		{
			return false;
		}
		Player->AddMoney(-Row.Price);
		OutText = Row.Name;
		return Done(BCEconomyTags::Sold, -Row.Price);
	}
	if (Verb == TEXT("car") || Verb == TEXT("paint"))
	{
		APawn* CarPawn = FindCar(Place.GetDoorLocation(), 2600.f, By);
		IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(CarPawn);
		if (!Car)
		{
			OutText = TEXT("The car is gone");
			return false;
		}
		if (What == TEXT("sell"))
		{
			FBCVehicleReadout Readout;
			Car->GetReadout(Readout);
			if (Car->FindSeatOf(By) != INDEX_NONE)
			{
				Car->TryExit(By, true);
			}
			CarPawn->Destroy();
			Player->AddMoney(-Row.Price);
			OutText = FString::Printf(TEXT("Sold: %s"), *Readout.Name);
			Raise(BCEconomyTags::CarSold, By, nullptr, By->GetActorLocation(), Readout.Model, static_cast<float>(-Row.Price));
			OutCents = -Row.Price;
			return true;
		}
		if (!Player->AddMoney(-Row.Price))
		{
			return false;
		}
		if (Verb == TEXT("paint"))
		{
			const TArray<FBCPaintOffer>& Paints = BCEconomyTables::GetPaints();
			const int32 Index = FCString::Atoi(*What.ToString());
			if (!Paints.IsValidIndex(Index))
			{
				Player->AddMoney(Row.Price);
				return false;
			}
			Car->SetPaint(Paints[Index].Colour, FColor(0x0c, 0x0c, 0x0d));
			Car->Wash();
		}
		else if (What == TEXT("fuel"))
		{
			Car->AddFuel(1.f);
		}
		else if (What == TEXT("fix"))
		{
			Car->Repair(1.f, true);
			Car->AddWater();
		}
		else if (What == TEXT("wash"))
		{
			Car->Wash();
		}
		else if (What == TEXT("plates"))
		{
			Car->SetPlate(FString::Printf(TEXT("AR %d-%d"), Random.RandRange(100, 999), Random.RandRange(100, 999)));
		}
		OutText = Row.Name;
		return Done(BCEconomyTags::Bought, -Row.Price);
	}
	if (Verb != TEXT("svc") || !Player->AddMoney(-Row.Price))
	{
		return false;
	}

	// ---- services, already paid
	IBCMissionsInterface* Story = IBCMissionsInterface::Get(this);
	IBCLawInterface* Law = IBCLawInterface::Get(this);
	if (What == TEXT("heal") || What == TEXT("bath"))
	{
		Combatant->Heal(What == TEXT("heal") ? 1000.f : 45.f);
		OutText = What == TEXT("heal") ? TEXT("Good as new, nearly") : TEXT("Clean, for once");
	}
	else if (What == TEXT("room"))
	{
		Wallet.RoomPlace = Place.Id;
		Wallet.RoomUntil = GetGameHours() + 24.0;
		OutText = TEXT("The room is yours until this time tomorrow");
	}
	else if (What == TEXT("rumour"))
	{
		// The same place tells the same story all day.
		Wallet.EditSession().Line = BCEconomyTables::PickRumour(Game->Day * 7 + Place.Index);
		OutText = TEXT("He leans over the counter");
	}
	else if (What == TEXT("haircut"))
	{
		if (Law && Law->GetHeat(Player) > 0.f)
		{
			Law->SetHeat(Player, FMath::Max(0.f, Law->GetHeat(Player) - 0.5f));
		}
		OutText = TEXT("Another man looks out of the mirror");
	}
	else if (What == TEXT("donate"))
	{
		if (Story)
		{
			Story->AddSympathy(2.f * Style(By, TEXT("sympathyGain")));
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
		OutText = TEXT("God bless you, friend");
	}
	else if (What == TEXT("bribe"))
	{
		if (UBCRobberySubsystem* Robbery = GetRobbery())
		{
			Robbery->SetBribed();
		}
		OutText = TEXT("He puts the envelope in the drawer without looking at it");
	}
	else
	{
		Player->AddMoney(Row.Price);
		return false;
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
		FBCCounterRow& Row = NewRow(Out, TEXT("split"), TEXT("bag"), TEXT("The job"), TEXT("Share out the take"), Bag ? FString::Printf(TEXT("%s in the sack."), *BCEconomyTables::Money(Bag->GetBagContents().Cents)) : FString(), 0);
		const IBCLawInterface* Law = IBCLawInterface::Get(this);
		if (Bag && GetState()->FindRobbery(Bag->GetBagContents().Source))
		{
			Row.Refusal = TEXT("Get away first");
		}
		else if (Law && Law->GetHeat(Player) >= 3.f)
		{
			Row.Refusal = TEXT("They are right behind you");
		}
	}

	const auto Cash = [&](const TCHAR* Verb, int64 Have, int32 Dollars, const TCHAR* Word)
	{
		if (Have >= Dollars * 100)
		{
			NewRow(Out, Verb, FName(*FString::FromInt(Dollars * 100)), TEXT("Money"), FString::Printf(TEXT("%s $%d"), Word, Dollars), TEXT("What lies here belongs to the crew."), 0);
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
		FBCCounterRow& Row = NewRow(Out, TEXT("takegun"), Gun.Weapon, TEXT("Stash"), BCEconomyTables::GetName(this, Gun.Weapon), FString::Printf(TEXT("%d rounds with it."), Gun.Clip + Gun.Reserve), 0);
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
			Row.Refusal = TEXT("There is no room under the boards");
		}
	}
	TArray<FBCLoadoutEntry> Loadout;
	Combatant->GetLoadout(Loadout);
	for (const FBCLoadoutEntry& Gun : Loadout)
	{
		const FBCGunOffer* Offer = BCEconomyTables::FindGun(Gun.Weapon);
		if (Offer && !Offer->bEach && !FindEntry(Stash.Guns, Gun.Weapon))
		{
			FBCCounterRow& Row = NewRow(Out, TEXT("putgun"), Gun.Weapon, TEXT("Put away"), Offer->Name, TEXT("With all its cartridges."), 0);
			Row.Picture = Gun.Weapon;
			Row.Stock = 1;
		}
		if (Offer && Offer->BoxPrice > 0 && (House->Upgrades & BCHideoutBits::Bench))
		{
			FBCCounterRow& Row = NewRow(Out, TEXT("load"), Gun.Weapon, TEXT("Bench"), FString::Printf(TEXT("Load cartridges, %s"), Offer->Name), FString::Printf(TEXT("%d rounds at half the price."), Offer->BoxRounds), Offer->BoxPrice / 2);
			Row.Picture = Gun.Weapon;
			Row.Owned = Gun.Reserve;
			CheckMoney(Row, Player);
		}
	}

	for (const FName Mine : Wallet.GetOutfits())
	{
		const FBCOutfitOffer* Outfit = BCEconomyTables::FindOutfit(Mine);
		NewRow(Out, TEXT("wear"), Mine, TEXT("Clothes"), Outfit ? FString(Outfit->Name) : BCEconomyTables::GetName(this, Mine), Outfit ? FString(Outfit->Text) : FString(), 0).Picture = Mine;
	}

	const APawn* CarPawn = FindCar(Place.GetDoorLocation(), 2600.f, By);
	if (const IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(CarPawn))
	{
		FBCVehicleReadout Readout;
		Car->GetReadout(Readout);
		FBCCounterRow& Row = NewRow(Out, TEXT("garage"), TEXT("store"), TEXT("Garage"), FString::Printf(TEXT("Hide the %s"), *Readout.Name), TEXT("Out of sight, with its tank and its holes."), 0);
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
			Row.Refusal = TEXT("There is a sack in it");
		}
		else if (Story && Story->IsMissionActor(CarPawn))
		{
			Row.Refusal = TEXT("You need it now");
		}
		if ((House->Upgrades & BCHideoutBits::Garage) && (Readout.Health < 0.99f || Readout.EngineHealth < 0.99f))
		{
			FBCCounterRow& Fix = NewRow(Out, TEXT("garage"), TEXT("fix"), TEXT("Garage"), TEXT("Mend it here"), TEXT("Parts only. The work is yours."), 250);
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

	if ((House->Upgrades & BCHideoutBits::Medicine) && Combatant->GetHealth() < Combatant->GetMaxHealth() - 0.5f)
	{
		NewRow(Out, TEXT("dress"), TEXT("wounds"), TEXT("House"), TEXT("Dress the wounds"), TEXT("From the medicine shelf."), 0);
	}
	const TArray<FBCUpgrade>& Upgrades = BCEconomyTables::GetUpgrades();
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
		const IBCLawInterface* Law = IBCLawInterface::Get(this);
		if (!Person || !Wallet.GetOutfits().Contains(What) || (Law && Law->GetHeat(Player) >= 2.f && !IsHideout(Place.Id)))
		{
			OutText = TEXT("Not with the law at the door");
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
				OutText = TEXT("You do not have that much");
				return false;
			}
			Stash.Cents += Cents;
			OutCents = -Cents;
			return true;
		}
		if (Stash.Cents < Cents)
		{
			OutText = TEXT("There is not that much here");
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
	if (Verb == TEXT("up"))
	{
		const TArray<FBCUpgrade>& Upgrades = BCEconomyTables::GetUpgrades();
		const int32 Index = Upgrades.IndexOfByPredicate([What](const FBCUpgrade& Upgrade) { return Upgrade.Id == What; });
		FBCSafehouse* House = GetState()->EditSafehouse(Place.Id);
		if (Index == INDEX_NONE || !House || (House->Upgrades & (1 << Index)) || !Player->AddMoney(-Row.Price))
		{
			return false;
		}
		House->Upgrades |= static_cast<uint8>(1 << Index);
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
		OutText = TEXT("Something is standing in the way");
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
		OutText = TEXT("It will not start");
		return;
	}
	if (FBCSafehouse* House = GetState()->EditSafehouse(Place))
	{
		House->Cars = static_cast<uint8>(FMath::Min(255, Stash.Cars.Num()));
		GetState()->MarkSafehouses();
	}
	OutText = TEXT("It stands outside");
	bOutWorked = true;
}

// ---------------------------------------------------------------- gifts

void UBCEconomySubsystem::GiftRows(const UBCWalletComponent& Wallet, const APawn* By, const AActor* Person, TArray<FBCCounterRow>& Out) const
{
	const ABCPlayerState* Player = Wallet.GetPlayer();
	const bool bFriend = PlayerOf(Person) != nullptr;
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
	Wallet.EditSession().Line = Points > 10.f ? TEXT("You did not have to do that. Thank you.") : TEXT("That is kind of you.");
	OutText = FString::Printf(TEXT("%s thanks you"), *Other->GetPersonName());
	return true;
}
