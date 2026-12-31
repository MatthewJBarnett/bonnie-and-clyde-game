#include "BCEconomySubsystem.h"

#include "BCCsv.h"
#include "BCEconomySettings.h"
#include "BCEconomyStateComponent.h"
#include "BCEconomyTables.h"
#include "BCEconomyTags.h"
#include "BCEventSubsystem.h"
#include "BCGameFramework.h"
#include "BCRobberySubsystem.h"
#include "BCTestMap.h"
#include "BCSight.h"
#include "BCWalletComponent.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCBuildingInterface.h"
#include "Interfaces/BCAudioInterface.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCEnvironmentInterface.h"
#include "Interfaces/BCFilmInterface.h"
#include "Interfaces/BCHearingInterface.h"
#include "Interfaces/BCLawInterface.h"
#include "Interfaces/BCLifeInterface.h"
#include "Interfaces/BCWordInterface.h"
#include "Interfaces/BCMinigamesInterface.h"
#include "Interfaces/BCMissionsInterface.h"
#include "JsonObjectConverter.h"

DEFINE_LOG_CATEGORY(LogBCEconomy);

namespace
{
	constexpr uint8 Emptied = BCRobBits::Emptied;

	FBCInteractOption& Add(TArray<FBCInteractOption>& Out, const TCHAR* Action, const FString& Label, float Hold = 0.f, int32 Order = 0)
	{
		FBCInteractOption& Option = Out.AddDefaulted_GetRef();
		Option.Action = Action;
		Option.Label = FText::FromString(Label);
		Option.Hold = Hold;
		Option.Order = Order;
		return Option;
	}

	bool Has(const TArray<FBCInteractOption>& Options, const TCHAR* Action)
	{
		const FName Id(Action);
		return Options.ContainsByPredicate([Id](const FBCInteractOption& Option) { return Option.Action == Id; });
	}

	const TCHAR* const MyActions[] = { TEXT("eco_shop"), TEXT("eco_house"), TEXT("eco_search"), TEXT("eco_sleep"), TEXT("eco_week"), TEXT("eco_news"), TEXT("eco_fuel"), TEXT("eco_pick"), TEXT("eco_picking"), TEXT("eco_pry"), TEXT("eco_buy_house"), TEXT("eco_split"), TEXT("eco_can"), TEXT("eco_plates"),
		TEXT("eco_tyre"), TEXT("eco_give"), TEXT("eco_trunk") };
}

// ---------------------------------------------------------------- life

void UBCEconomySubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	Random.Initialize(static_cast<int32>(FPlatformTime::Cycles()));
	if (UBCInteractionServiceBase* Things = GetThings())
	{
		Things->RegisterProvider(this);
	}
	if (IsServer())
	{
		Listen(TEXT("BC.Event.Character.Respawned"), &UBCEconomySubsystem::OnRespawned);
		Listen(TEXT("BC.Event.Combat.Damage"), &UBCEconomySubsystem::OnDamage);
		Listen(TEXT("BC.Event.Time.Day"), &UBCEconomySubsystem::OnDay);
		Listen(TEXT("BC.Event.Mission.Unlocked"), &UBCEconomySubsystem::OnUnlocked);
		Listen(TEXT("BC.Event.Mission.Ended"), &UBCEconomySubsystem::OnMissionEnded);
		Listen(TEXT("BC.Event.Vehicle.Stolen"), &UBCEconomySubsystem::OnCarStolen);
	}
}

void UBCEconomySubsystem::Deinitialize()
{
	if (UBCEventSubsystem* Events = UBCEventSubsystem::Get(this))
	{
		for (const FListener& Listener : Listeners)
		{
			Events->StopListening(Listener.Tag, Listener.Handle);
		}
	}
	Listeners.Reset();
	if (UBCInteractionServiceBase* Things = GetThings())
	{
		Things->UnregisterProvider(this);
	}
	Super::Deinitialize();
}

TStatId UBCEconomySubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UBCEconomySubsystem, STATGROUP_Tickables);
}

void UBCEconomySubsystem::Listen(const TCHAR* Tag, void (UBCEconomySubsystem::*Function)(const FBCEvent&))
{
	UBCEventSubsystem* Events = UBCEventSubsystem::Get(this);
	FListener Listener;
	Listener.Tag = FGameplayTag::RequestGameplayTag(FName(Tag), false);
	if (!Events || !Listener.Tag.IsValid())
	{
		UE_LOG(LogBCEconomy, Warning, TEXT("No tag %s"), Tag);
		return;
	}
	Listener.Handle = Events->Listen(Listener.Tag, FBCEventDelegate::FDelegate::CreateUObject(this, Function));
	Listeners.Add(Listener);
}

void UBCEconomySubsystem::Raise(const FGameplayTag& Tag, AActor* Instigator, AActor* Target, const FVector& Where, FName Name, float Amount) const
{
	if (UBCEventSubsystem* Events = UBCEventSubsystem::Get(this))
	{
		Events->Broadcast(Tag, Instigator, Target, Where, Name, Amount);
	}
}

bool UBCEconomySubsystem::IsServer() const
{
	return GetWorld() && GetWorld()->GetNetMode() != NM_Client;
}

UBCEconomyStateComponent* UBCEconomySubsystem::GetState() const
{
	return UBCEconomyStateComponent::Get(this);
}

UBCRobberySubsystem* UBCEconomySubsystem::GetRobbery() const
{
	return GetWorld() ? GetWorld()->GetSubsystem<UBCRobberySubsystem>() : nullptr;
}

UBCInteractionServiceBase* UBCEconomySubsystem::GetThings() const
{
	return UBCInteractionServiceBase::Get(this);
}

double UBCEconomySubsystem::GetGameHours() const
{
	const ABCGameState* Game = GetWorld()->GetGameState<ABCGameState>();
	return Game ? Game->GetTotalHours() : 0.0;
}

APawn* UBCEconomySubsystem::PersonOf(const APlayerState* Player)
{
	if (!Player)
	{
		return nullptr;
	}
	const IBCPlayerInterface* Controller = Cast<IBCPlayerInterface>(Player->GetOwner());
	APawn* Person = Controller ? Controller->GetPlayerCharacter() : nullptr;
	return Person ? Person : ToRawPtr(Player->GetPawn());
}

ABCPlayerState* UBCEconomySubsystem::PlayerOf(const AActor* PawnOrPlayer)
{
	if (const ABCPlayerState* Player = Cast<ABCPlayerState>(PawnOrPlayer))
	{
		return const_cast<ABCPlayerState*>(Player);
	}
	const APawn* Pawn = Cast<APawn>(PawnOrPlayer);
	if (!Pawn)
	{
		return nullptr;
	}
	if (ABCPlayerState* Player = Pawn->GetPlayerState<ABCPlayerState>())
	{
		return Player;
	}
	// At the wheel the controller holds the car, and the body has no player of its own.
	const AGameStateBase* Game = Pawn->GetWorld() ? Pawn->GetWorld()->GetGameState() : nullptr;
	if (Game)
	{
		for (APlayerState* Player : Game->PlayerArray)
		{
			if (Player && PersonOf(Player) == Pawn)
			{
				return Cast<ABCPlayerState>(Player);
			}
		}
	}
	return nullptr;
}

UBCWalletComponent* UBCEconomySubsystem::WalletOf(const AActor* PawnOrPlayer)
{
	const ABCPlayerState* Player = PlayerOf(PawnOrPlayer);
	return Player ? Player->FindComponentByClass<UBCWalletComponent>() : nullptr;
}

FName UBCEconomySubsystem::CastOf(const AActor* PawnOrPlayer)
{
	if (const ABCPlayerState* Player = PlayerOf(PawnOrPlayer))
	{
		return Player->CastId;
	}
	const IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(PawnOrPlayer);
	return Person ? Person->GetCastId() : NAME_None;
}

float UBCEconomySubsystem::Style(const APawn* Pawn, const TCHAR* Key)
{
	const IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(Pawn);
	return Person ? FMath::Clamp(Person->GetStyleMod(Key), 0.1f, 10.f) : 1.f;
}

const FBCPlace* UBCEconomySubsystem::PlaceOfMark(int32 Building) const
{
	const UBCInteractionServiceBase* Things = GetThings();
	return Things && Things->GetPlaces().IsValidIndex(Building) ? &Things->GetPlaces()[Building] : nullptr;
}

bool UBCEconomySubsystem::IsPlaceOpen(const FBCPlace& Place) const
{
	const ABCGameState* Game = GetWorld()->GetGameState<ABCGameState>();
	const IBCMissionsInterface* Missions = IBCMissionsInterface::Get(this);
	if (Missions && !Place.bBoarded && Missions->KeepsOpen(Place.Id))
	{
		return true;
	}
	if (Place.bBoarded || !Game || !Place.IsOpenAt(Game->Hour))
	{
		return false;
	}
	if (const FBCPlaceNote* Note = BCTestMap::IsTownGame(GetWorld()) && GetState() ? GetState()->FindNote(Place.Id) : nullptr; Note && Note->ClosedUntil > GetGameHours())
	{
		// Robbed today. The doors know it as well (UBCBuildingSubsystem::IsOpen).
		return false;
	}
	for (const FBCDatedEvent& Event : BCEconomyTables::GetEvents(this))
	{
		bool bOther = false;
		if (Event.Closes.Contains(Place.Use) && IsEventOn(Event, Place, bOther))
		{
			return false;
		}
	}
	const FBCTrade* Trade = BCEconomyTables::FindTrade(this, Place);
	if (Trade && (Trade->ClosedDays & (1 << GetWeekday())))
	{
		return false;
	}
	if (Place.Use == TEXT("bank") && Game->GetDateDay() >= 370 && Game->GetDateDay() <= 377)
	{
		return false; // 6 to 13 March 1933: every bank in the country was shut
	}
	const IBCLifeInterface* Life = IBCLifeInterface::Get(this);
	FBCPlaceState Now;
	return !(Life && !Place.LocationId.IsNone() && Life->GetPlaceState(Place.LocationId, Now) && (Now.bShut || Now.bBurnt));
}

int32 UBCEconomySubsystem::GetToday() const
{
	const ABCGameState* Game = GetWorld()->GetGameState<ABCGameState>();
	return Game ? Game->Day : 0;
}

bool UBCEconomySubsystem::IsHideoutFree(const FBCHideout& House) const
{
	const IBCMissionsInterface* Missions = House.Mission.IsNone() ? nullptr : IBCMissionsInterface::Get(this);
	return Missions && Missions->IsMissionDone(House.Mission);
}

int64 UBCEconomySubsystem::GetHiddenMoney() const
{
	int64 All = 0;
	for (const TPair<FName, FBCStash>& Pair : Stashes)
	{
		All += FMath::Max<int64>(0, Pair.Value.Cents);
	}
	return All;
}

bool UBCEconomySubsystem::TakeHiddenMoney(int64 Cents)
{
	if (Cents < 0 || GetHiddenMoney() < Cents)
	{
		return false;
	}
	for (TPair<FName, FBCStash>& Pair : Stashes)
	{
		const int64 Part = FMath::Clamp<int64>(Pair.Value.Cents, 0, Cents);
		Pair.Value.Cents -= Part;
		Cents -= Part;
	}
	return true;
}

void UBCEconomySubsystem::CollectRent()
{
	UBCEconomyStateComponent* State = GetState();
	const TArray<FBCSafehouse> Houses = State->GetSafehouses();
	for (const FBCSafehouse& House : Houses)
	{
		FBCStash* Stash = Stashes.Find(House.Place);
		const FBCHideout* Offer = BCEconomyTables::GetHideouts(this).FindByPredicate([&House](const FBCHideout& H) { return H.Place == House.Place; });
		if (!Stash || Stash->PaidUntil <= 0 || !Offer || Stash->PaidUntil > GetToday())
		{
			continue;
		}
		// Every week that has passed. From under the boards first, then from whoever has the most.
		const int32 Weeks = 1 + (GetToday() - Stash->PaidUntil) / 7;
		const int64 Rent = static_cast<int64>(Offer->Rent) * Weeks;
		TArray<ABCPlayerState*> Payers;
		int64 There = Stash->Cents;
		for (APlayerState* Entry : GetWorld()->GetGameState()->PlayerArray)
		{
			ABCPlayerState* Player = Cast<ABCPlayerState>(Entry);
			if (Player && !Player->IsInactive() && Player->Money > 0)
			{
				Payers.Add(Player);
				There += Player->Money;
			}
		}
		// A rest never costs the room: nobody was awake to find the money.
		if (There >= Rent || bResting)
		{
			int64 Left = Rent + Stash->RentOwed;
			const int64 Boards = FMath::Clamp<int64>(Stash->Cents, 0, Left);
			Stash->Cents -= Boards;
			Left -= Boards;
			Payers.Sort([](const ABCPlayerState& A, const ABCPlayerState& B) { return A.Money > B.Money; });
			for (ABCPlayerState* Payer : Payers)
			{
				const int64 Part = FMath::Min<int64>(Payer->Money, Left);
				if (Part <= 0 || !Payer->AddMoney(-Part))
				{
					continue;
				}
				Left -= Part;
				if (UBCWalletComponent* Wallet = WalletOf(Payer))
				{
					Wallet->SendReceipt(TEXT("rent"), true, FString::Printf(TEXT("Rent for the hideout: %s"), *BCEconomyTables::Money(Part)), -Part);
				}
			}
			Stash->RentOwed = Left;
			Stash->PaidUntil += 7 * Weeks;
			if (Left > 0)
			{
				TellEverybody(FString::Printf(TEXT("We still owe %s in rent. It's due next week."), *BCEconomyTables::Money(Left)), true);
			}
			continue;
		}
		// The landlord changes the lock. What lies under the boards stays there and is found again by whoever rents the place next: the crew.
		Stash->PaidUntil = 0;
		Stash->RentOwed = 0;
		State->RemoveSafehouse(House.Place);
		for (const APlayerState* Player : GetWorld()->GetGameState()->PlayerArray)
		{
			if (UBCWalletComponent* Wallet = WalletOf(Player))
			{
				Wallet->SendReceipt(TEXT("rent"), false, TEXT("Rent not paid. We lost a hideout"), 0);
			}
		}
	}
}

int32 UBCEconomySubsystem::GetWeekday() const
{
	const ABCGameState* Game = GetWorld()->GetGameState<ABCGameState>();
	return Game ? Game->GetWeekday() : 0;
}

bool UBCEconomySubsystem::IsPayday(const FBCTakeProfile& Profile) const
{
	return Profile.Payday >= 0 && Profile.Payday == GetWeekday();
}

float UBCEconomySubsystem::GetPriceFactor(const FBCPlace& Place, const APawn* By) const
{
	const IBCLifeInterface* Life = IBCLifeInterface::Get(this);
	const float Town = Life && !Place.LocationId.IsNone() ? Life->GetPriceFactor(Place.LocationId) : 1.f;
	return FMath::Clamp(Town * UBCEconomySettings::Get().PriceScale * Style(By, TEXT("prices")), 0.2f, 5.f);
}

bool UBCEconomySubsystem::IsEventOn(const FBCDatedEvent& Event, const FBCPlace& Place, bool& bOther) const
{
	bOther = false;
	const ABCGameState* Game = GetWorld()->GetGameState<ABCGameState>();
	if (!Game || (Event.Places.Num() > 0 && !Event.Places.Contains(Place.Id)) || Event.Except.Contains(Place.Id))
	{
		return false;
	}
	if (Event.Regions.Num() > 0 || Event.ExceptRegions.Num() > 0)
	{
		const IBCLawInterface* Law = IBCLawInterface::Get(this);
		const FName Region = Law ? Law->GetRegion(Place.Transform.GetLocation()) : FName();
		if ((Event.Regions.Num() > 0 && !Event.Regions.Contains(Region)) || Event.ExceptRegions.Contains(Region))
		{
			return false;
		}
	}
	FString Word = Event.From;
	if (Word.RemoveFromStart(TEXT("weather:")))
	{
		const IBCEnvironmentInterface* Sky = IBCEnvironmentInterface::Get(this);
		const EBCWeather Kind = Sky ? Sky->SampleWeather(Place.Transform.GetLocation()).Kind : EBCWeather::Clear;
		const bool bThere = Word == TEXT("rain") ? Kind == EBCWeather::Rain || Kind == EBCWeather::Storm : Word == TEXT("duststorm") && Kind == EBCWeather::DustStorm;
		bOther = !bThere;
		return bThere;
	}
	if (Word.RemoveFromStart(TEXT("weekday:")))
	{
		return FCString::Atoi(*Word) == GetWeekday();
	}
	const FDateTime Date = Game->GetDate();
	const FString Day = FString::Printf(TEXT("%02d-%02d"), Date.GetMonth(), Date.GetDay());
	if (Word.Len() == 5)
	{
		// Every year, perhaps over New Year.
		const bool bAfter = Day.Compare(Word) >= 0;
		const bool bBefore = Event.Until.IsEmpty() || Day.Compare(Event.Until) <= 0;
		return Event.Until.IsEmpty() || Word.Compare(Event.Until) <= 0 ? bAfter && bBefore : bAfter || bBefore;
	}
	const FString Today = FString::Printf(TEXT("%04d-"), Date.GetYear()) + Day;
	return !Word.IsEmpty() && Today.Compare(Word) >= 0 && (Event.Until.IsEmpty() || Today.Compare(Event.Until) <= 0);
}

float UBCEconomySubsystem::GetEventFactor(const FBCPlace& Place, const FBCItemDef* Item) const
{
	float Factor = 1.f;
	for (const FBCDatedEvent& Event : BCEconomyTables::GetEvents(this))
	{
		bool bOther = false;
		const bool bOn = (Event.Price.Num() > 0 || Event.Otherwise.Num() > 0) && IsEventOn(Event, Place, bOther);
		if (!bOn && !bOther)
		{
			continue;
		}
		for (const TPair<FName, float>& Pair : bOn ? Event.Price : Event.Otherwise)
		{
			if (Pair.Key == TEXT("all") || (Item && (Pair.Key == Item->Id || Pair.Key == Item->KindName || Item->Tags.Contains(Pair.Key))))
			{
				Factor *= Pair.Value;
			}
		}
	}
	return FMath::Clamp(Factor, 0.4f, 2.5f);
}

float UBCEconomySubsystem::GetBuyFactor(const FBCPlace& Place, FName Item) const
{
	float Factor = 1.f;
	for (const FBCDatedEvent& Event : BCEconomyTables::GetEvents(this))
	{
		bool bOther = false;
		const TArray<FName>* Refused = Event.Refuses.Find(Item);
		if ((Event.BuyCash == 1.f && !Refused) || !IsEventOn(Event, Place, bOther))
		{
			continue;
		}
		if (Refused && Refused->Contains(Place.Use))
		{
			return 0.f;
		}
		Factor *= Event.BuyCash;
	}
	return Factor;
}

bool UBCEconomySubsystem::UseHouse(UBCWalletComponent& Wallet, const FBCPlace& Place, APawn* By, FName What, FString& OutText)
{
	const FBCSafehouse* House = GetState()->FindSafehouse(Place.Id);
	if (!House)
	{
		return false;
	}
	if (What == TEXT("piano") && (House->Upgrades & BCHideoutBits::Piano))
	{
		// Everybody in the room is better for it, once a day.
		if (IBCAudioWorldInterface* Sounds = IBCAudioWorldInterface::Get(this))
		{
			Sounds->StartWorldSound(FName(*(TEXT("piano_") + Place.Id.ToString())), TEXT("mus_romance"), By->GetActorLocation(), nullptr, 75.f, 0.8f);
		}
		OutText = TEXT("You play a song on the piano. Two of the keys stick.");
		int32& Last = Played.FindOrAdd(Place.Id, -1);
		if (Last != GetToday())
		{
			Last = GetToday();
			for (const APlayerState* Player : GetWorld()->GetGameState()->PlayerArray)
			{
				APawn* Person = PersonOf(Player);
				IBCCombatantInterface* Combatant = Person && Place.Contains(Person->GetActorLocation(), 100.f) ? IBCCombatantInterface::Get(Person) : nullptr;
				if (Combatant)
				{
					Combatant->Heal(25.f);
				}
			}
		}
		return true;
	}
	if (What == TEXT("telephone") && (House->Upgrades & BCHideoutBits::Telephone))
	{
		// "Red beans" is all right to eat. The family reads you what came over the wireless about you, and nothing it cannot know.
		if (!Wallet.GetPlayer()->AddMoney(-5))
		{
			OutText = TEXT("You don't have a nickel for the call");
			return false;
		}
		const IBCLawPlayerInterface* File = IBCLawPlayerInterface::Get(Wallet.GetPlayer());
		const FBCLawBulletin* Told = File ? &File->GetBulletin() : nullptr;
		if (Told && Told->Cars.Num() > 0 && !Told->Cars[0].Plate.IsNone())
		{
			OutText = FString::Printf(TEXT("\"No beans today.\" That means don't come home. The radio told everybody your license plate: %s"), *Told->Cars[0].Plate.ToString());
		}
		else if (Told && Told->bFace)
		{
			OutText = TEXT("\"No beans today.\" That means don't come home. The police have a description of you");
		}
		else
		{
			OutText = TEXT("\"I'm cooking red beans.\" That means it's safe. Nobody has asked about you");
		}
		return true;
	}
	return false;
}

bool UBCEconomySubsystem::IsHideout(FName Place) const
{
	const UBCEconomyStateComponent* State = GetState();
	return State && State->FindSafehouse(Place) != nullptr;
}

// ---------------------------------------------------------------- running

void UBCEconomySubsystem::Tick(float DeltaTime)
{
	CSV_SCOPED_TIMING_STAT(BC, Economy);
	Super::Tick(DeltaTime);
	if (!IsServer() || !GetState())
	{
		return;
	}
	if ((PlayersIn -= DeltaTime) <= 0.f)
	{
		PlayersIn = 0.25f;
		ServerPlayers();
		ServerSleep();
		LendPockets();
		TickRaid();
	}
	if ((StaffIn -= DeltaTime) <= 0.f)
	{
		StaffIn = 1.5f;
		ServerStaff();
	}
}

void UBCEconomySubsystem::ServerPlayers()
{
	UBCEconomyStateComponent* State = GetState();
	if (State->GetSafehouses().IsEmpty() && (!IBCMissionsInterface::Get(this) || BCTestMap::IsTownGame(GetWorld())))
	{
		State->GiveSafehouse(TEXT("barrow_station")); // home is free; with the story in the game, the story gives it, and the town game has none
	}
	const auto Players = GetWorld()->GetGameState()->PlayerArray; // a copy: components are added on the way
	for (APlayerState* Entry : Players)
	{
		ABCPlayerState* Player = Cast<ABCPlayerState>(Entry);
		if (!Player || Player->IsInactive())
		{
			continue;
		}
		UBCWalletComponent* Wallet = Player->FindComponentByClass<UBCWalletComponent>();
		if (!Wallet)
		{
			Wallet = NewObject<UBCWalletComponent>(Player, TEXT("Wallet"));
			Wallet->SetIsReplicated(true);
			Player->AddInstanceComponent(Wallet);
			Wallet->RegisterComponent();
		}
		APawn* Person = PersonOf(Player);
		if (Person && Wallet->KnownPerson.Get() != Person)
		{
			// A new body, or somebody who came back to an old one that was asleep.
			Wallet->KnownPerson = Person;
			Wallet->SetSleep(0.f);
			if (IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(Person))
			{
				Character->SetMovementLocked(TEXT("sleep"), false);
			}
			if (IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(Person))
			{
				Combatant->SetArmor(Wallet->Vest > 0.f ? 0.45f : 0.f);
			}
			else
			{
				Wallet->KnownPerson = nullptr; // combat needs a moment; try again
			}
		}
		int64 Waiting = 0;
		if (Person && OwedTo.RemoveAndCopyValue(Player->CastId, Waiting) && Waiting > 0)
		{
			Player->AddMoney(Waiting);
			Wallet->SendReceipt(TEXT("share"), true, FString::Printf(TEXT("Your share was saved for you: %s"), *BCEconomyTables::Money(Waiting)), Waiting);
		}

		// Walking away closes the counter.
		const FBCCounterSession& Session = Wallet->GetSession();
		if (Session.Id != 0 && Session.Kind != TEXT("plan"))
		{
			const IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(Person);
			const FVector Where = Session.Person.IsValid() ? Session.Person->GetActorLocation() : Session.Location;
			if (!Person || FVector::DistSquared(Person->GetActorLocation(), Where) > FMath::Square(450.0) || (Combatant && Combatant->GetCondition() != EBCCondition::Able) || (State->FindRobbery(Session.Place) && Session.Kind == TEXT("shop")))
			{
				Wallet->CloseCounter();
			}
		}
	}
}

void UBCEconomySubsystem::LendPockets()
{
	IBCLifeInterface* Life = bLent ? nullptr : IBCLifeInterface::Get(this);
	if (!Life)
	{
		return;
	}
	bLent = true;
	TWeakObjectPtr<UBCEconomySubsystem> Weak(this);
	Life->SetItemAccess(
		[Weak](const APlayerState* Player, FName Item) { return Weak.IsValid() ? Weak->Count(Cast<ABCPlayerState>(Player), Item) : 0; },
		[Weak](APlayerState* Player, FName Item, int32 Change)
		{
			ABCPlayerState* Mine = Cast<ABCPlayerState>(Player);
			return Weak.IsValid() && (Change > 0 ? Weak->Give(Mine, Item, Change) : Change < 0 && Weak->TakeFrom(Mine, Item, -Change));
		});
}

void UBCEconomySubsystem::ServerStaff()
{
	UBCInteractionServiceBase* Things = GetThings();
	IBCAIService* People = IBCAIService::Get(this);
	const UBCEconomyStateComponent* State = GetState();
	if (!Things || !People || !UBCEconomySettings::Get().bStaffPlaces)
	{
		return;
	}
	const IBCLifeInterface* Life = IBCLifeInterface::Get(this);
	const IBCMissionsInterface* Missions = IBCMissionsInterface::Get(this);
	const double Now = GetWorld()->GetTimeSeconds();
	int32 Budget = 4;
	for (const APlayerState* Player : GetWorld()->GetGameState()->PlayerArray)
	{
		const APawn* Person = PersonOf(Player);
		if (!Person)
		{
			continue;
		}
		TArray<const FBCPlace*> Near;
		// In the small game earlier: from further off fewer windows show the counter.
		const bool bTown = BCTestMap::IsTownGame(GetWorld());
		Things->GetPlacesNear(Person->GetActorLocation(), bTown ? 5000.f : 3500.f, Near);
		for (const FBCPlace* Place : Near)
		{
			const FBCTakeProfile* Profile = BCEconomyTables::FindProfile(this, *Place);
			if (Budget <= 0 || !Place->bEnter || (!Profile && !BCEconomyTables::FindTrade(this, *Place)) || ClaimedStaff.Contains(Place->Id) || (Missions && Missions->HoldsPlace(Place->Id)) || StaffedUntil.FindRef(Place->Id) > Now || State->FindRobbery(Place->Id) || !IsPlaceOpen(*Place))
			{
				continue;
			}
			if (bTown && FVector::Dist2D(Person->GetActorLocation(), Place->GetDoorLocation()) > 1500.0 && Place->Marks.ContainsByPredicate([this](const FBCMark& Mark)
			{
				return (Mark.Kind == TEXT("work") || Mark.Kind == TEXT("guard") || Mark.Kind == TEXT("stand") || Mark.Kind == TEXT("seat")) && BCSight::IsSeen(GetWorld(), Mark.Location);
			}))
			{
				// Somebody looks in: later. At the door it has to be, better late than an empty counter.
				continue;
			}
			StaffedUntil.Add(Place->Id, Now + 480.0);

			int32 Clerks = 0;
			int32 Guards = 0;
			int32 Others = 0;
			TArray<FOverlapResult> Overlaps;
			const FVector Half(Place->HalfSize.X, Place->HalfSize.Y, Place->Height * 0.5f + 100.f);
			GetWorld()->OverlapMultiByObjectType(Overlaps, Place->Transform.GetLocation() + FVector(0.f, 0.f, Place->Height * 0.5f), Place->Transform.GetRotation(), FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeBox(Half));
			TSet<const AActor*> Seen;
			for (const FOverlapResult& Overlap : Overlaps)
			{
				const IBCAIPerson* Other = Cast<IBCAIPerson>(Overlap.GetActor());
				if (Other && !Seen.Contains(Overlap.GetActor()))
				{
					Seen.Add(Overlap.GetActor());
					Clerks += Other->GetAIRole() == EBCAIRole::Clerk ? 1 : 0;
					Guards += Other->GetAIRole() == EBCAIRole::Guard ? 1 : 0;
					Others += Other->GetAIRole() == EBCAIRole::Civilian ? 1 : 0;
				}
			}
			if (Life && !Place->LocationId.IsNone() && !Life->GetKeeper(Place->LocationId).IsNone())
			{
				++Clerks; // the owner is on the way
			}

			const FBCPlaceNote* Note = State->FindNote(Place->Id);
			const bool bBank = Profile && Profile->bBank;
			const int32 WantClerks = bBank ? 3 : 1;
			const int32 WantGuards = Profile ? (IsPayday(*Profile) && Profile->PaydayGuards > 0 ? Profile->PaydayGuards : Profile->Guards) + (Note && Note->Level > 1 ? 1 : 0) + (Note && (Note->Facts & BCHeistFact::Wary) ? 1 : 0) : 0;
			const int32 WantOthers = Profile ? Profile->Customers : 0;
			const auto Spawn = [&](const FBCMark& Mark, EBCAIRole Role, FName Look, FName Weapon, const FString& Name)
			{
				FBCAISpawn New;
				New.Transform = FTransform(FRotator(0.f, Mark.Yaw, 0.f), Mark.Location + FVector(0.f, 0.f, 92.f));
				New.Role = Role;
				New.Faction = Role == EBCAIRole::Guard ? (Profile && Profile->bOwners ? EBCAIFaction::Criminal : EBCAIFaction::Guard) : EBCAIFaction::Civilian;
				New.Look = Look;
				New.Name = Name;
				New.Weapon = Weapon;
				New.bPersistent = false;
				New.Seed = Random.RandHelper(1 << 20);
				People->SpawnNPC(New);
				--Budget;
			};
			static const TSet<FName> Working = { TEXT("clerk"), TEXT("teller"), TEXT("bartender"), TEXT("barber"), TEXT("doctor"), TEXT("mechanic"), TEXT("cook"), TEXT("waitress"), TEXT("preacher"), TEXT("vendor") };
			const FBCTrade* Trade = BCEconomyTables::FindTrade(this, *Place);
			for (const FBCMark& Mark : Place->Marks)
			{
				if (Budget <= 0)
				{
					break;
				}
				if (Mark.Kind == TEXT("work") && Working.Contains(Mark.Role) && Clerks < WantClerks)
				{
					const bool bManager = bBank && Clerks == WantClerks - 1;
					Spawn(Mark, EBCAIRole::Clerk, bBank ? FName(TEXT("banker")) : FName(TEXT("man_town")), Profile && Profile->bArmedClerk && !BCTestMap::IsLeftOut(GetWorld(), TEXT("rob_surprises")) ? FName(TEXT("shotgun")) : NAME_None, bManager ? FString(TEXT("Bank manager")) : bBank ? FString(TEXT("Teller")) : Trade ? Trade->Keeper : FString(TEXT("Clerk")));
					++Clerks;
				}
				else if (Mark.Kind == TEXT("guard") && Guards < WantGuards)
				{
					const bool bArmory = Place->Use == TEXT("armory");
					Spawn(Mark, EBCAIRole::Guard, Profile && Profile->bOwners ? FName(TEXT("gangster")) : FName(TEXT("guard")), bArmory ? FName(TEXT("rifle")) : FName(TEXT("revolver")), bArmory ? TEXT("Sentry") : TEXT("Guard"));
					++Guards;
				}
				else if ((Mark.Kind == TEXT("stand") || Mark.Kind == TEXT("seat")) && (Mark.Role == TEXT("customer") || Mark.Role == TEXT("patron")) && Others < WantOthers)
				{
					Spawn(Mark, EBCAIRole::Civilian, Random.FRand() < 0.45f ? FName(TEXT("woman_town")) : FName(TEXT("man_town")), NAME_None, TEXT("Customer"));
					++Others;
				}
			}
		}
	}
}

// ---------------------------------------------------------------- sleep

void UBCEconomySubsystem::Sleep(UBCWalletComponent& Wallet, FName Place)
{
	APawn* Person = Wallet.GetPerson();
	IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(Person);
	const AGameStateBase* Game = GetWorld()->GetGameState();
	if (!Character || !Game || Wallet.SleepUntil > 0.f)
	{
		return;
	}
	Wallet.CloseCounter();
	Wallet.RoomPlace = Place;
	Wallet.SetSleep(static_cast<float>(Game->GetServerWorldTimeSeconds()) + UBCEconomySettings::Get().SleepSeconds);
	Character->SetMovementLocked(TEXT("sleep"), true);
	Character->PlayClip(TEXT("sleep"), false, true, 1.f);
}

void UBCEconomySubsystem::SleepHere(const APawn* Person)
{
	UBCWalletComponent* Wallet = Person ? WalletOf(Person) : nullptr;
	if (Wallet && IsServer())
	{
		// One night, whatever they chose the last time in a bed.
		Wallet->RestFor = 0;
		Sleep(*Wallet, FName());
	}
}

void UBCEconomySubsystem::Wake(UBCWalletComponent& Wallet, bool bRested, bool bGood)
{
	APawn* Person = Wallet.GetPerson();
	Wallet.SetSleep(0.f);
	if (IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(Person))
	{
		Character->SetMovementLocked(TEXT("sleep"), false);
		Character->StopClip(TEXT("sleep"));
	}
	if (!bRested || !Person)
	{
		return;
	}
	const FBCSafehouse* House = GetState()->FindSafehouse(Wallet.RoomPlace);
	if (bGood)
	{
		Wallet.RestedAt = GetGameHours();
	}
	else
	{
		Wallet.SendReceipt(TEXT("sleep"), false, TEXT("You are not tired yet"), 0);
	}
	IBCCombatantInterface* Combatant = bGood ? IBCCombatantInterface::Get(Person) : nullptr;
	if (Combatant)
	{
		Combatant->Heal(House && !(House->Upgrades & BCHideoutBits::Beds) ? 60.f : 200.f);
	}
	if (bGood && House && (House->Upgrades & BCHideoutBits::Pantry))
	{
		Wallet.AddItem(TEXT("red_beans"), 1);
	}
	const UBCInteractionServiceBase* Things = GetThings();
	const FBCPlace* Place = Things ? Things->FindPlace(Wallet.RoomPlace) : nullptr;
	if (Place && !Place->LocationId.IsNone())
	{
		if (IBCLawInterface* Law = IBCLawInterface::Get(this))
		{
			Law->NotifySleep(Wallet.GetPlayer(), Place->LocationId);
			if (bGood && House && (House->Upgrades & BCHideoutBits::Lookout) && Law->GetHeat(Wallet.GetPlayer()) > 0.f)
			{
				Law->SetHeat(Wallet.GetPlayer(), FMath::Max(0.f, Law->GetHeat(Wallet.GetPlayer()) - 1.5f));
			}
		}
		if (IBCLifeInterface* Life = IBCLifeInterface::Get(this))
		{
			Life->NotifyLodging(Wallet.GetPlayer(), Place->LocationId);
		}
	}
	Raise(BCEconomyTags::Slept, Person, nullptr, Person->GetActorLocation(), Wallet.RoomPlace, 8.f);
}

void UBCEconomySubsystem::ServerSleep()
{
	ABCGameState* Game = GetWorld()->GetGameState<ABCGameState>();
	if (!Game)
	{
		return;
	}
	const float Time = static_cast<float>(Game->GetServerWorldTimeSeconds());
	TArray<UBCWalletComponent*> Sleepers;
	bool bEverybody = true;
	bool bDone = false;
	for (const APlayerState* Player : Game->PlayerArray)
	{
		UBCWalletComponent* Wallet = PersonOf(Player) ? WalletOf(Player) : nullptr;
		if (!Wallet)
		{
			continue;
		}
		if (Wallet->SleepUntil > 0.f)
		{
			Sleepers.Add(Wallet);
			bDone |= Wallet->SleepUntil <= Time;
		}
		else
		{
			bEverybody = false;
		}
	}
	if (!bDone)
	{
		return;
	}
	if (bEverybody && Game->TimeScale > 0.f)
	{
		// The night passes for all, until seven in the morning or for eight hours. A week, or the days until there is news, only when all of them want it:
		// the shortest rest that anybody chose is the one that everybody agrees to.
		const float Night = Game->Hour > 18.f ? 31.f : Game->Hour < 4.f ? 7.f : Game->Hour + 8.f;
		const IBCMissionsInterface* Story = IBCMissionsInterface::Get(this);
		const int32 News = Story ? Story->GetNextStoryDay() : INDEX_NONE;
		int32 Days = MAX_int32;
		for (const UBCWalletComponent* Wallet : Sleepers)
		{
			Days = FMath::Min(Days, Wallet->RestFor == 1 ? 7 : Wallet->RestFor == 2 && News != INDEX_NONE ? FMath::Max(0, News - Game->GetDateDay()) : 0);
		}
		if (Days > 0)
		{
			TGuardValue<bool> Resting(bResting, true);
			Game->SetClock(Game->Day + Days, 7.f);
			// Nobody searches for a week for people who are nowhere to be seen.
			if (IBCLawInterface* Law = IBCLawInterface::Get(this))
			{
				for (const UBCWalletComponent* Wallet : Sleepers)
				{
					Law->SetHeat(Wallet->GetPlayer(), 0.f);
				}
			}
		}
		else
		{
			TGuardValue<bool> Resting(bResting, true);
			Game->SetClock(Game->Day, Night);
		}
	}
	for (UBCWalletComponent* Wallet : Sleepers)
	{
		if (bEverybody || Wallet->SleepUntil <= Time)
		{
			// Alone in bed no time passes, so it helps once in eight hours. A night that passed for all is always one.
			Wake(*Wallet, true, bEverybody || GetGameHours() - Wallet->RestedAt >= 8.0);
		}
	}
}

// ---------------------------------------------------------------- what others report

void UBCEconomySubsystem::OnRespawned(const FBCEvent& Event)
{
	ABCPlayerState* Player = PlayerOf(Event.Target);
	UBCWalletComponent* Wallet = WalletOf(Player);
	if (!Wallet || Event.Amount > 0.f)
	{
		return; // the law takes its own fines
	}
	const UBCEconomySettings& Settings = UBCEconomySettings::Get();
	const int64 Bill = FMath::Min<int64>(static_cast<int64>(Player->Money * Settings.DoctorShare), Settings.DoctorMost);
	if (Bill > 0 && Player->AddMoney(-Bill))
	{
		Wallet->SendReceipt(TEXT("doctor"), true, FString::Printf(TEXT("The doctor cost you %s"), *BCEconomyTables::Money(Bill)), -Bill);
	}
}

void UBCEconomySubsystem::OnDamage(const FBCEvent& Event)
{
	UBCWalletComponent* Wallet = WalletOf(Event.Target);
	if (!Wallet || Event.Amount <= 0.f)
	{
		return;
	}
	if (Wallet->SleepUntil > 0.f)
	{
		Wake(*Wallet, false, false);
	}
	if (Wallet->Vest > 0.f)
	{
		Wallet->SetVest(Wallet->Vest - Event.Amount);
		IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(Event.Target);
		if (Wallet->Vest <= 0.f && Combatant)
		{
			Combatant->SetArmor(0.f);
			Wallet->SendReceipt(TEXT("vest"), false, TEXT("Your bulletproof vest is ruined"), 0);
		}
	}
}

void UBCEconomySubsystem::UseMark(uint32 Fixture, uint8 Bits, float Days)
{
	const ABCGameState* Game = GetWorld()->GetGameState<ABCGameState>();
	if (UBCInteractionServiceBase* Things = GetThings())
	{
		Things->SetMarkBits(Fixture, Things->GetMarkBits(Fixture) | Bits);
		// In the small game a store has money again on the next morning.
		Used.Add(Fixture, (Game ? Game->Day : 0) + (BCTestMap::IsTownGame(GetWorld()) ? 1 : FMath::Max(1, FMath::CeilToInt32(Days))));
	}
}

void UBCEconomySubsystem::OnDay(const FBCEvent& Event)
{
	UBCInteractionServiceBase* Things = GetThings();
	const int32 Today = FMath::RoundToInt32(Event.Amount);
	for (auto It = Used.CreateIterator(); It; ++It)
	{
		if (It->Value <= Today)
		{
			const FBCMark* Mark = Things ? Things->FindMark(It->Key) : nullptr;
			const FBCPlace* Place = Mark ? PlaceOfMark(Mark->Building) : nullptr;
			if (Place && GetState()->FindRobbery(Place->Id))
			{
				continue;
			}
			if (Things)
			{
				Things->SetMarkBits(It->Key, 0);
			}
			It.RemoveCurrent();
		}
	}
	for (auto It = Shelves.CreateIterator(); It; ++It)
	{
		if (It->Value.Day != Today)
		{
			It.RemoveCurrent();
		}
	}
	if (OwnersUntil > 0 && Today > OwnersUntil)
	{
		// Three weeks are enough. They write it off, and remember it.
		OwnersDue = 0;
		SettleOwners();
	}
	CollectRent();
	SpoilFood();
	PlanRaid();
}

void UBCEconomySubsystem::SpoilFood()
{
	if (BCTestMap::IsLeftOut(GetWorld(), TEXT("spoiling")))
	{
		return;
	}
	// Nobody writes down when a sandwich was made. A share of them goes off every day, so that none outlives its time by much.
	const int32 Passed = SpoiledOn == INDEX_NONE ? 1 : FMath::Max(1, GetToday() - SpoiledOn);
	SpoiledOn = GetToday();
	for (const APlayerState* Player : GetWorld()->GetGameState()->PlayerArray)
	{
		UBCWalletComponent* Wallet = WalletOf(Player);
		if (!Wallet)
		{
			continue;
		}
		FString Gone;
		const TArray<FBCItemStack> Pockets = Wallet->GetItems();
		for (const FBCItemStack& Stack : Pockets)
		{
			const FBCItemDef* Def = BCEconomyTables::FindItem(this, Stack.Item);
			const float Days = Def ? Def->Effect.Spoils : 0.f;
			const int32 Lost = Days > 0.f ? FMath::FloorToInt32(Stack.Count * FMath::Min(1.f, Passed / FMath::Max(1.f, Days)) + Random.FRand()) : 0;
			if (Lost > 0 && Wallet->RemoveItem(Stack.Item, FMath::Min(Lost, Stack.Count)))
			{
				Gone += (Gone.IsEmpty() ? TEXT("") : TEXT(", ")) + Def->Name;
			}
		}
		if (!Gone.IsEmpty())
		{
			Wallet->SendReceipt(TEXT("spoiled"), true, FString::Printf(TEXT("Spoiled and thrown away: %s"), *Gone), 0);
		}
	}
}

void UBCEconomySubsystem::TellEverybody(const FString& Text, bool bUrgent) const
{
	UBCInteractionServiceBase* Things = GetThings();
	for (const APlayerState* Player : GetWorld()->GetGameState()->PlayerArray)
	{
		if (APawn* Person = Things ? PersonOf(Player) : nullptr)
		{
			Things->Notify(Person, FText::FromString(Text), bUrgent);
		}
	}
}

bool UBCEconomySubsystem::IsKnownHere(const AActor* Person) const
{
	const IBCWordInterface* Word = IBCWordInterface::Get(this);
	const IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(Person);
	return !Word || !Character || Word->TownKnows(Word->TownAt(Person->GetActorLocation()), Character->GetCastId());
}

void UBCEconomySubsystem::PlanRaid()
{
	const IBCLawInterface* Law = IBCLawInterface::Get(this);
	if (!Law || !RaidPlace.IsNone() || BCTestMap::IsSlice(GetWorld()))
	{
		return;
	}
	// Never into the middle of a mission, and rarely when nobody is looking for the crew.
	float Heat = 0.f;
	const IBCMissionsInterface* Missions = IBCMissionsInterface::Get(this);
	for (const APlayerState* Player : GetWorld()->GetGameState()->PlayerArray)
	{
		FBCMissionView View;
		if (Missions && Missions->GetMissionView(Player, View))
		{
			return;
		}
		Heat = FMath::Max(Heat, Law->GetHeat(Player));
	}
	const IBCWordInterface* Word = IBCWordInterface::Get(this);
	for (const FBCSafehouse& House : GetState()->GetSafehouses())
	{
		const FBCHideout* Offer = BCEconomyTables::GetHideouts(this).FindByPredicate([&House](const FBCHideout& Other) { return Other.Place == House.Place; });
		float OnPaper = 1.f;
		if (Word)
		{
			// They come where somebody has told them to look: a neighbour, a prisoner, a matchbook in a pocket.
			const FBCPlace* Building = GetThings() ? GetThings()->FindPlace(House.Place) : nullptr;
			TArray<FBCWordNote> File;
			if (Building)
			{
				Word->GetFile(Word->OfficeAt(Building->GetDoorLocation()), File);
			}
			if (!File.ContainsByPredicate([&House, Building](const FBCWordNote& Note) { return !Note.bExposed && (Note.Place == House.Place || (!Building->LocationId.IsNone() && Note.Place == Building->LocationId)); }))
			{
				continue;
			}
			OnPaper = 3.f;
		}
		const float Chance = OnPaper * FMath::Max(0.01f, (Offer ? Offer->Raid : 0.1f) - ((House.Upgrades & BCHideoutBits::Curtains) ? 0.05f : 0.f)) / 7.f * (0.4f + 0.4f * FMath::Min(Heat, 5.f));
		if (Random.FRand() >= Chance)
		{
			continue;
		}
		RaidPlace = House.Place;
		// Never in the second in which somebody wakes up.
		RaidAt = GetWorld()->GetTimeSeconds() + Random.FRandRange(30.f, 70.f);
		if (House.Upgrades & BCHideoutBits::Lookout)
		{
			RaidAt += 45.0;
			TellEverybody(TEXT("The dog at the hideout is barking. Two cars are coming"), true);
		}
		else if (House.Upgrades & BCHideoutBits::Radio)
		{
			RaidAt += 20.0;
			TellEverybody(TEXT("On the police radio: they're going to search the hideout"), true);
		}
		return;
	}
}

void UBCEconomySubsystem::FollowRaid()
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (SearchPlace.IsNone() || Now < SearchAt)
	{
		return;
	}
	SearchAt = Now + 5.0;
	const UBCInteractionServiceBase* Things = GetThings();
	const IBCLawInterface* Law = IBCLawInterface::Get(this);
	const FBCPlace* Place = Things ? Things->FindPlace(SearchPlace) : nullptr;
	if (!Place || Now > SearchUntil)
	{
		// They still stand in their own door. The men have gone home.
		SearchPlace = NAME_None;
		return;
	}
	for (const APlayerState* Player : GetWorld()->GetGameState()->PlayerArray)
	{
		const APawn* Person = PersonOf(Player);
		const bool bTaken = Law && Law->GetCustody(Player) != EBCCustody::Free;
		if (Person && !bTaken && FVector::DistSquared(Person->GetActorLocation(), Place->GetDoorLocation()) < FMath::Square(9000.0))
		{
			return;
		}
	}
	const FName Name = SearchPlace;
	SearchPlace = NAME_None;
	SearchHideout(Name);
}

void UBCEconomySubsystem::TickRaid()
{
	FollowRaid();
	if (OutBack.Num() > 0 && GetWorld()->GetTimeSeconds() > OutBackUntil)
	{
		if (IBCLawInterface* Law = IBCLawInterface::Get(this))
		{
			for (const TWeakObjectPtr<const APlayerState>& Player : OutBack)
			{
				if (Player.IsValid())
				{
					Law->SetSuppressed(TEXT("backdoor"), false, Player.Get());
				}
			}
		}
		OutBack.Reset();
	}
	if (RaidPlace.IsNone() || GetWorld()->GetTimeSeconds() < RaidAt)
	{
		return;
	}
	// A chapter has begun since. They come when it is over.
	if (const IBCMissionsInterface* Missions = IBCMissionsInterface::Get(this))
	{
		for (const APlayerState* Player : GetWorld()->GetGameState()->PlayerArray)
		{
			FBCMissionView View;
			if (Missions->GetMissionView(Player, View) && !View.bEncounter)
			{
				RaidAt = GetWorld()->GetTimeSeconds() + 60.0;
				return;
			}
		}
	}
	const FName Name = RaidPlace;
	RaidPlace = NAME_None;
	const UBCInteractionServiceBase* Things = GetThings();
	const FBCPlace* Place = Things ? Things->FindPlace(Name) : nullptr;
	if (!Place || !GetState()->FindSafehouse(Name))
	{
		return;
	}
	const FVector Door = Place->GetDoorLocation();
	for (const APlayerState* Player : GetWorld()->GetGameState()->PlayerArray)
	{
		const APawn* Person = PersonOf(Player);
		if (Person && FVector::DistSquared(Person->GetActorLocation(), Door) < FMath::Square(12000.0))
		{
			// Somebody is at home: then it is a fight or a flight, and what they find is decided by that.
			if (IBCLawInterface* Law = IBCLawInterface::Get(this))
			{
				Law->SpawnPolice(TEXT("deputy"), Door, 2);
				SearchPlace = Name;
				SearchAt = GetWorld()->GetTimeSeconds() + 45.0;
				SearchUntil = SearchAt + 240.0;
				const FBCSafehouse* House = GetState()->FindSafehouse(Name);
				if (House && (House->Upgrades & BCHideoutBits::BackDoor) && OutBack.IsEmpty())
				{
					// A window, a plank and a path through the trees: twelve seconds in which nobody has seen who was inside.
					OutBackUntil = GetWorld()->GetTimeSeconds() + 12.0;
					for (const APlayerState* Inside : GetWorld()->GetGameState()->PlayerArray)
					{
						const APawn* Guest = PersonOf(Inside);
						if (Guest && Place->Contains(Guest->GetActorLocation(), 200.f))
						{
							Law->SetSuppressed(TEXT("backdoor"), true, Inside);
							OutBack.Add(Inside);
						}
					}
					TellEverybody(TEXT("Go out the back door, now! They haven't seen you"), true);
				}
				TellEverybody(FString::Printf(TEXT("Raid on %s!"), *Place->Name), true);
			}
			return;
		}
	}
	SearchHideout(Name);
}

void UBCEconomySubsystem::TakePictures(IBCFilmInterface& Film, const FBCPlace& Place, FBCStash* Stash) const
{
	// What hangs on the wall hangs in plain sight. What lies under the boards is found unless the floor is a false one.
	TArray<FName> Found;
	Film.SearchWalls(Place.Id, Found);
	for (int32 Index = Stash ? Stash->Items.Num() - 1 : -1; Index >= 0; --Index)
	{
		if (BCFilm::NumberOf(Stash->Items[Index].Item) != INDEX_NONE && Film.IsFilm(Stash->Items[Index].Item))
		{
			Found.AddUnique(Stash->Items[Index].Item);
			Stash->Items.RemoveAt(Index);
		}
	}
	UBCInteractionServiceBase* Things = GetThings();
	const FBCPlace* Station = nullptr;
	for (const FBCPlace& Other : Things->GetPlaces())
	{
		if (Other.Use == TEXT("police") && (!Station || FVector::DistSquared2D(Other.Transform.GetLocation(), Place.Transform.GetLocation()) < FVector::DistSquared2D(Station->Transform.GetLocation(), Place.Transform.GetLocation())))
		{
			Station = &Other;
		}
	}
	if (Found.IsEmpty() || !Station)
	{
		return;
	}
	// They lie in a sack at the station until somebody has developed them. Until then they can be stolen back.
	const FVector Shelf = Station->Transform.GetLocation() + FVector(0.0, 0.0, 60.0);
	FBCBagContents Sack;
	Sack.Source = Station->Id;
	Sack.Weight = 1.f;
	for (const FName Item : Found)
	{
		FBCItemStack& Stack = Sack.Items.AddDefaulted_GetRef();
		Stack.Item = Item;
		Stack.Count = 1;
		Film.Seized(Item, Shelf, Place.LocationId);
	}
	Things->SpawnBag(Sack, Shelf, nullptr);
}

void UBCEconomySubsystem::SearchHideout(FName Name)
{
	const FBCSafehouse* House = GetState()->FindSafehouse(Name);
	FBCStash* Stash = Stashes.Find(Name);
	const FBCPlace* Place = GetThings()->FindPlace(Name);
	if (!House || !Place)
	{
		return;
	}
	int64 Cents = 0;
	int32 Guns = 0;
	int32 Cars = 0;
	if (Stash)
	{
		// The false floor hides money and guns. Cars stand where cars stand, unless the garage is covered.
		if (!(House->Upgrades & BCHideoutBits::Floor))
		{
			Cents = Stash->Cents / 2;
			Stash->Cents -= Cents;
			Guns = (Stash->Guns.Num() + 1) / 2;
			Stash->Guns.SetNum(Stash->Guns.Num() - Guns);
		}
		if (!(House->Upgrades & BCHideoutBits::Garage) && Stash->Cars.Num() > 0)
		{
			Cars = 1;
			Stash->Cars.Pop();
			if (FBCSafehouse* Changed = GetState()->EditSafehouse(Name))
			{
				Changed->Cars = static_cast<uint8>(FMath::Min(255, Stash->Cars.Num()));
				GetState()->MarkSafehouses();
			}
		}
	}
	if (IBCFilmInterface* Film = IBCFilmInterface::Get(this))
	{
		TakePictures(*Film, *Place, (House->Upgrades & BCHideoutBits::Floor) ? nullptr : Stash);
	}
	FString Text = FString::Printf(TEXT("The police searched %s"), *Place->Name);
	if (Cents == 0 && Guns == 0 && Cars == 0)
	{
		Text += TEXT(" and found nothing");
	}
	else
	{
		Text += TEXT(". Gone: ") + BCEconomyTables::Money(Cents);
		Text += Guns > 0 ? FString::Printf(TEXT(", %d %s"), Guns, Guns == 1 ? TEXT("gun") : TEXT("guns")) : FString();
		Text += Cars > 0 ? FString(TEXT(", a car")) : FString();
	}
	TellEverybody(Text, false);
	RefreshPlace(Name);
}

void UBCEconomySubsystem::OnUnlocked(const FBCEvent& Event)
{
	if (Event.Amount < 0.5f)
	{
		GiveSafehouse(Event.Name);
		return;
	}
	// A car as a reward waits at home.
	const UBCEconomyStateComponent* State = GetState();
	if (State && !State->GetSafehouses().IsEmpty())
	{
		const FName Home = State->GetSafehouses()[0].Place;
		FBCVehicleRecord Car;
		Car.Model = Event.Name;
		Car.Owner = TEXT("player");
		Car.Paint = BCEconomyTables::GetPaints()[Random.RandHelper(BCEconomyTables::GetPaints().Num())].Colour;
		Stashes.FindOrAdd(Home).Cars.Add(Car);
		if (FBCSafehouse* House = GetState()->EditSafehouse(Home))
		{
			House->Cars = static_cast<uint8>(FMath::Min(255, Stashes.FindOrAdd(Home).Cars.Num()));
			GetState()->MarkSafehouses();
		}
	}
}

void UBCEconomySubsystem::GiveSafehouse(FName Place)
{
	UBCEconomyStateComponent* State = GetState();
	if (State && IsServer() && !State->FindSafehouse(Place))
	{
		State->GiveSafehouse(Place);
		const UBCInteractionServiceBase* Things = GetThings();
		const FBCPlace* Building = Things ? Things->FindPlace(Place) : nullptr;
		Raise(BCEconomyTags::Safehouse, nullptr, nullptr, Building ? Building->GetDoorLocation() : FVector::ZeroVector, Place, 0.f);
	}
}

// ---------------------------------------------------------------- pockets

float UBCEconomySubsystem::GetPocketLimit(const APawn* By) const
{
	const UBCWalletComponent* Wallet = WalletOf(By);
	float Extra = 0.f;
	if (Wallet)
	{
		for (const FBCItemStack& Stack : Wallet->GetItems())
		{
			const FBCItemDef* Def = BCEconomyTables::FindItem(this, Stack.Item);
			Extra = Def ? FMath::Max(Extra, Def->Effect.Carry) : Extra;
		}
	}
	return (UBCEconomySettings::Get().PocketKilograms + Extra) * Style(By, TEXT("carry"));
}

bool UBCEconomySubsystem::Give(ABCPlayerState* Player, FName Item, int32 Count)
{
	UBCWalletComponent* Wallet = WalletOf(Player);
	APawn* Person = PersonOf(Player);
	if (!Wallet || !IsServer() || Item.IsNone() || Count <= 0)
	{
		return false;
	}
	if (BCEconomyTables::FindGun(Item))
	{
		IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(Person);
		if (!Combatant)
		{
			return false;
		}
		Combatant->GiveWeapon(Item, Count, false);
		return true;
	}
	const FBCItemDef* Def = BCEconomyTables::FindItem(this, Item);
	if (Def && !Def->Effect.Outfit.IsNone())
	{
		Wallet->AddOutfit(Def->Effect.Outfit);
		return true;
	}
	if (Def && !Def->Effect.Ammo.IsNone())
	{
		IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(Person);
		if (Combatant)
		{
			Combatant->GiveAmmo(Def->Effect.Ammo, Def->Effect.Rounds * Count);
		}
		return Combatant != nullptr;
	}
	// Story items always fit: a mission must not fail over a full pocket.
	if (Def && Def->Kind != EBCItemKind::Story && Wallet->GetPocketWeight() + Def->Weight * Count > GetPocketLimit(Person))
	{
		return false;
	}
	return Wallet->AddItem(Item, Count);
}

bool UBCEconomySubsystem::TakeFrom(ABCPlayerState* Player, FName Item, int32 Count)
{
	UBCWalletComponent* Wallet = WalletOf(Player);
	if (!Wallet || !IsServer() || Count <= 0)
	{
		return false;
	}
	if (BCEconomyTables::FindGun(Item))
	{
		IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(PersonOf(Player));
		if (!Combatant || UBCEconomySubsystem::Count(Player, Item) < Count)
		{
			return false;
		}
		const FBCGunOffer* Gun = BCEconomyTables::FindGun(Item);
		if (!Gun->bEach)
		{
			return Combatant->TakeWeapon(Item);
		}
		// Thrown weapons are counted, and combat only takes the whole lot: give back what is left.
		TArray<FBCLoadoutEntry> Loadout;
		Combatant->GetLoadout(Loadout);
		const FName Equipped = Combatant->GetEquipped();
		FBCLoadoutEntry* Entry = Loadout.FindByPredicate([Item](const FBCLoadoutEntry& E) { return E.Weapon == Item; });
		if (!Entry)
		{
			return false;
		}
		Entry->Clip -= Count;
		const bool bGone = Entry->Clip <= 0;
		if (bGone)
		{
			Loadout.RemoveAll([Item](const FBCLoadoutEntry& E) { return E.Weapon == Item; });
		}
		Combatant->SetLoadout(Loadout, bGone && Equipped == Item ? FName(TEXT("fists")) : Equipped);
		return true;
	}
	if (UBCEconomySubsystem::Count(Player, Item) < Count)
	{
		return false;
	}
	// The exact thing first, then what counts as it: a tin of coffee is coffee.
	const int32 Exact = FMath::Min(Count, Wallet->CountItem(Item));
	int32 Left = Count - Exact;
	if (Exact > 0)
	{
		Wallet->RemoveItem(Item, Exact);
	}
	const TArray<FBCItemStack> Pocket = Wallet->GetItems();
	for (const FBCItemStack& Stack : Pocket)
	{
		const FBCItemDef* Other = BCEconomyTables::FindItem(this, Stack.Item);
		if (Left > 0 && Other && Other->As == Item)
		{
			const int32 Part = FMath::Min(Left, Stack.Count);
			Wallet->RemoveItem(Stack.Item, Part);
			Left -= Part;
		}
	}
	return true;
}

int32 UBCEconomySubsystem::Count(const ABCPlayerState* Player, FName Item) const
{
	if (const FBCGunOffer* Gun = BCEconomyTables::FindGun(Item))
	{
		const IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(PersonOf(Player));
		if (Combatant)
		{
			TArray<FBCLoadoutEntry> Loadout;
			Combatant->GetLoadout(Loadout);
			const FBCLoadoutEntry* Entry = Loadout.FindByPredicate([Item](const FBCLoadoutEntry& E) { return E.Weapon == Item; });
			return !Entry ? 0 : Gun->bEach ? Entry->Clip : 1;
		}
		return 0;
	}
	const UBCWalletComponent* Wallet = WalletOf(Player);
	if (!Wallet)
	{
		return 0;
	}
	const FBCItemDef* Def = BCEconomyTables::FindItem(this, Item);
	if (Def && !Def->Effect.Outfit.IsNone())
	{
		return Wallet->GetOutfits().Contains(Def->Effect.Outfit) ? 1 : 0;
	}
	int32 Total = 0;
	for (const FBCItemStack& Stack : Wallet->GetItems())
	{
		const FBCItemDef* Other = Stack.Item == Item ? nullptr : BCEconomyTables::FindItem(this, Stack.Item);
		Total += Stack.Item == Item || (Other && Other->As == Item) ? Stack.Count : 0;
	}
	return Total;
}

FString UBCEconomySubsystem::GetOtherDriver(const APawn* Vehicle, const APawn* By) const
{
	const IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(Vehicle);
	const FName Last = Car ? Car->GetLastDriver() : FName();
	const AGameStateBase* State = GetWorld()->GetGameState();
	if (Last.IsNone() || !State)
	{
		return FString();
	}
	const ABCPlayerState* Mine = PlayerOf(By);
	for (const APlayerState* Other : State->PlayerArray)
	{
		const ABCPlayerState* Player = Cast<ABCPlayerState>(Other);
		if (Player && Player != Mine && !Player->IsInactive() && Player->CastId == Last)
		{
			return FString::Printf(TEXT("That's %s's car"), *BCEconomyTables::GetName(this, Last));
		}
	}
	return FString();
}

APawn* UBCEconomySubsystem::FindCar(const FVector& Near, float Radius, const APawn* By) const
{
	const UBCVehicleServiceBase* Vehicles = UBCVehicleServiceBase::Get(this);
	APawn* Car = Vehicles ? Vehicles->FindVehicle(Near, Radius) : nullptr;
	const IBCVehicleInterface* Interface = Cast<IBCVehicleInterface>(Car);
	if (!Interface)
	{
		return nullptr;
	}
	for (int32 Seat = 0; Seat < Interface->GetNumSeats(); ++Seat)
	{
		const APawn* Sitting = Interface->GetOccupant(Seat);
		if (Sitting && Sitting != By)
		{
			return nullptr;
		}
	}
	return Car;
}

bool UBCEconomySubsystem::UseItem(UBCWalletComponent& Wallet, FName Item, FString& OutText)
{
	APawn* Person = Wallet.GetPerson();
	IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(Person);
	IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(Person);
	const FBCItemDef* Def = BCEconomyTables::FindItem(this, Item);
	if (!Def || !Character || !Combatant || Combatant->GetCondition() != EBCCondition::Able || Wallet.CountItem(Item) <= 0)
	{
		return false;
	}
	const FBCItemEffect& Effect = Def->Effect;
	IBCFilmInterface* Film = IBCFilmInterface::Get(this);
	if (Film && Film->IsFilm(Item))
	{
		return Film->UseItem(Wallet.GetPlayer(), Item, OutText);
	}
	if (Effect.Tool == TEXT("ears"))
	{
		// The same two plugs, in and out, for as long as they last.
		IBCHearingInterface* Hearing = IBCHearingInterface::Get(this);
		OutText = Hearing && Hearing->ToggleCotton(Wallet.GetPlayer()) ? TEXT("You put cotton in your ears. Everything sounds quieter") : TEXT("You took the cotton out of your ears");
		return Hearing != nullptr;
	}
	if (Effect.Heal > 0.f)
	{
		if (Combatant->GetHealth() >= Combatant->GetMaxHealth() - 0.5f)
		{
			OutText = TEXT("You feel fine");
			return false;
		}
		if (!Wallet.RemoveItem(Item, 1))
		{
			return false;
		}
		Combatant->Heal(Effect.Heal * (Def->Kind == EBCItemKind::Medical ? Style(Person, TEXT("healing")) : 1.f));
		Character->PlayClip(Def->Kind == EBCItemKind::Medical ? TEXT("bandage") : Def->Kind == EBCItemKind::Drink ? TEXT("drink") : TEXT("eat"), true, false, 1.f);
		OutText = Def->Name;
		return true;
	}
	if (Effect.Armor > 0.f)
	{
		if (Wallet.Vest > 0.f)
		{
			OutText = TEXT("You're already wearing one");
			return false;
		}
		if (!Wallet.RemoveItem(Item, 1))
		{
			return false;
		}
		Wallet.SetVest(170.f);
		Combatant->SetArmor(Effect.Armor);
		OutText = TEXT("You put on the bulletproof vest. It's heavy, but it stops bullets");
		return true;
	}
	if (Effect.bMask)
	{
		Character->SetMask(Item, !Character->IsMasked());
		return true;
	}
	if (Effect.Fuel > 0.f || Effect.bTyres || Effect.bPlates)
	{
		APawn* Car = FindCar(Person->GetActorLocation(), 450.f, Person);
		FText Message;
		if (!Car)
		{
			OutText = TEXT("There's no car here");
			return false;
		}
		const bool bWorked = RunActor(Car, Person, Wallet, Effect.Fuel > 0.f ? TEXT("eco_can") : Effect.bTyres ? TEXT("eco_tyre") : TEXT("eco_plates"), Message);
		OutText = Message.ToString();
		return bWorked;
	}
	OutText = Def->Text;
	return false;
}

bool UBCEconomySubsystem::HandOver(UBCWalletComponent& From, APlayerState* To, FName Item, int32 Count, FString& OutText)
{
	ABCPlayerState* Friend = Cast<ABCPlayerState>(To);
	const APawn* Mine = From.GetPerson();
	const APawn* Theirs = PersonOf(Friend);
	if (!Friend || Friend == From.GetPlayer() || !Mine || !Theirs || Count <= 0 || FVector::DistSquared(Mine->GetActorLocation(), Theirs->GetActorLocation()) > FMath::Square(450.0))
	{
		OutText = TEXT("Too far away");
		return false;
	}
	if (BCEconomyTables::FindGun(Item) || From.CountItem(Item) < Count)
	{
		return false;
	}
	// First into the other pocket: if it does not fit, nothing has moved.
	if (!Give(Friend, Item, Count))
	{
		OutText = TEXT("Your friend's pockets are full");
		return false;
	}
	From.RemoveItem(Item, Count);
	const FString Name = BCEconomyTables::GetName(this, Item);
	if (UBCWalletComponent* Other = WalletOf(Friend))
	{
		Other->SendReceipt(Item, true, FString::Printf(TEXT("%s gave you: %s"), *From.GetPlayer()->GetPlayerName(), *Name), 0);
	}
	OutText = FString::Printf(TEXT("Handed over: %s"), *Name);
	return true;
}

bool UBCEconomySubsystem::HandMoney(UBCWalletComponent& From, APlayerState* To, int64 Cents, FString& OutText)
{
	ABCPlayerState* Friend = Cast<ABCPlayerState>(To);
	const APawn* Mine = From.GetPerson();
	const APawn* Theirs = PersonOf(Friend);
	if (!Friend || Friend == From.GetPlayer() || !Mine || !Theirs || Cents <= 0 || FVector::DistSquared(Mine->GetActorLocation(), Theirs->GetActorLocation()) > FMath::Square(450.0))
	{
		OutText = TEXT("Too far away");
		return false;
	}
	if (!From.GetPlayer()->AddMoney(-Cents))
	{
		OutText = TEXT("You don't have that much");
		return false;
	}
	Friend->AddMoney(Cents);
	if (UBCWalletComponent* Other = WalletOf(Friend))
	{
		Other->SendReceipt(TEXT("money"), true, FString::Printf(TEXT("%s gave you %s"), *From.GetPlayer()->GetPlayerName(), *BCEconomyTables::Money(Cents)), Cents);
	}
	return true;
}

// ---------------------------------------------------------------- shares

int32 UBCEconomySubsystem::NewJob(const TArray<FBCShare>& Shares)
{
	Jobs.Add(++LastJob, Shares);
	// As in a saved game: who opens the sack of a job longer ago than that keeps it.
	Jobs.Remove(LastJob - 24);
	return LastJob;
}

void UBCEconomySubsystem::SetJobShares(int32 Job, const TArray<FBCShare>& Shares)
{
	if (Job != 0)
	{
		Jobs.Add(Job, Shares);
	}
}

namespace
{
	/** What the money in the pocket is enough for now and was not enough for before. The prices of shops/balance.js, "ladder", and of shops/houses.js. */
	FString NowEnoughFor(int64 Before, int64 After)
	{
		static const TPair<int64, const TCHAR*> Steps[] = {
			TPair<int64, const TCHAR*>(260000, TEXT("forty-three farms, bought back")), TPair<int64, const TCHAR*>(115000, TEXT("Emma's house, paid off")), TPair<int64, const TCHAR*>(65000, TEXT("a new Ford V-8")), TPair<int64, const TCHAR*>(22500, TEXT("a Thompson")),
			TPair<int64, const TCHAR*>(8500, TEXT("a covered garage for a hideout")), TPair<int64, const TCHAR*>(4500, TEXT("a bulletproof vest")), TPair<int64, const TCHAR*>(2500, TEXT("a new color for your car")), TPair<int64, const TCHAR*>(1475, TEXT("a good suit")) };
		for (const TPair<int64, const TCHAR*>& Step : Steps)
		{
			if (After >= Step.Key)
			{
				return Before < Step.Key ? FString::Printf(TEXT(". Now you have enough for %s"), Step.Value) : FString();
			}
		}
		return FString();
	}
}

void UBCEconomySubsystem::Pay(FName CastId, int64 Cents, const FString& Why)
{
	if (Cents <= 0 || CastId.IsNone())
	{
		return;
	}
	for (APlayerState* Entry : GetWorld()->GetGameState()->PlayerArray)
	{
		ABCPlayerState* Player = Cast<ABCPlayerState>(Entry);
		if (Player && !Player->IsInactive() && Player->CastId == CastId)
		{
			const int64 Before = Player->Money;
			Player->AddMoney(Cents);
			if (UBCWalletComponent* Wallet = WalletOf(Player))
			{
				Wallet->SendReceipt(TEXT("share"), true, FString::Printf(TEXT("%s: %s%s"), *Why, *BCEconomyTables::Money(Cents), *NowEnoughFor(Before, Before + Cents)), Cents);
			}
			return;
		}
	}
	OwedTo.FindOrAdd(CastId) += Cents;
}

bool UBCEconomySubsystem::SplitBag(AActor* BagActor, APawn* By, FString& OutText)
{
	IBCBagInterface* Bag = BCInteract::Find<IBCBagInterface>(BagActor);
	ABCPlayerState* Opener = PlayerOf(By);
	FBCBagContents Take;
	// The sack is gone after this line; everything below cannot fail.
	if (!Bag || !Opener || !Bag->TakeBag(Take))
	{
		return false;
	}
	TArray<FBCShare> Shares = Jobs.FindRef(Take.Job);
	Shares.RemoveAll([](const FBCShare& Share) { return Share.Percent <= 0 || Share.CastId.IsNone(); });
	if (Shares.IsEmpty())
	{
		FBCShare Whole;
		Whole.CastId = Opener->CastId;
		Whole.Percent = 100;
		Shares.Add(Whole);
	}
	int32 Percent = 0;
	for (const FBCShare& Share : Shares)
	{
		Percent += Share.Percent;
	}

	// Companions the computer plays want theirs, and remember it.
	int32 Companions = 0;
	for (TActorIterator<APawn> It(GetWorld()); It; ++It)
	{
		const IBCAIPerson* Person = Cast<IBCAIPerson>(*It);
		Companions += Person && Person->GetFaction() == EBCAIFaction::Gang && Person->IsAliveAndUp() && FVector::DistSquared(It->GetActorLocation(), By->GetActorLocation()) < FMath::Square(6000.0) ? 1 : 0;
	}
	const UBCEconomySettings& Settings = UBCEconomySettings::Get();
	const int64 Theirs = Take.Job != 0 ? static_cast<int64>(Take.Cents * FMath::Min(Settings.CompanionShareMost, Settings.CompanionShare * Companions)) : 0;
	const int64 Net = Take.Cents - Theirs;
	int64 Left = Net;
	const FString Why = Take.Job != 0 ? TEXT("Your share") : TEXT("In your pocket");
	for (int32 Index = 0; Index < Shares.Num(); ++Index)
	{
		// The last one gets what rounding left over, so that every cent is paid out once.
		const int64 Part = Index == Shares.Num() - 1 ? Left : Net * Shares[Index].Percent / Percent;
		Left -= Part;
		Pay(Shares[Index].CastId, Part, Why);
	}
	for (const FBCItemStack& Stack : Take.Items)
	{
		// What does not fit lies on the ground instead of vanishing.
		if (!Give(Opener, Stack.Item, Stack.Count))
		{
			if (UBCInteractionServiceBase* Things = GetThings())
			{
				Things->SpawnPickup(NAME_None, Stack.Item, Stack.Count, By->GetActorLocation() + By->GetActorForwardVector() * 60.f - FVector(0.f, 0.f, 75.f), FText::FromString(BCEconomyTables::GetName(this, Stack.Item)));
			}
		}
	}
	if (Take.Job != 0)
	{
		const int64 Each = Companions > 0 ? Theirs / Companions : Net / Shares.Num();
		Raise(BCEconomyTags::Split, Opener, nullptr, By->GetActorLocation(), NAME_None, static_cast<float>(Each));
	}
	OutText = FString::Printf(TEXT("%s shared out"), *BCEconomyTables::Money(Net));
	return true;
}

int64 UBCEconomySubsystem::ShareSacks(FName Place, const TArray<APlayerState*>& Crew)
{
	UBCInteractionServiceBase* Things = GetThings();
	if (!Things || Place.IsNone())
	{
		return 0;
	}
	TArray<AActor*> Sacks;
	Things->GetBags(Sacks);
	int64 Total = 0;
	for (AActor* Sack : Sacks)
	{
		const IBCBagInterface* Bag = BCInteract::Find<IBCBagInterface>(Sack);
		if (!Bag || Bag->GetBagContents().Source != Place || Bag->GetBagContents().Job == 0)
		{
			continue;
		}
		const AActor* Holder = Bag->GetBagHolder();
		const FVector Where = Holder ? Holder->GetActorLocation() : Sack->GetActorLocation();
		APawn* Opener = nullptr;
		double Nearest = FMath::Square(10000.0);
		for (const APlayerState* Player : Crew)
		{
			APawn* Person = PersonOf(Player);
			const double Distance = Person ? FVector::DistSquared(Person->GetActorLocation(), Where) : Nearest;
			if (Distance < Nearest)
			{
				Nearest = Distance;
				Opener = Person;
			}
		}
		if (!Opener)
		{
			continue;
		}
		const int32 Job = Bag->GetBagContents().Job;
		const int64 Cents = Bag->GetBagContents().Cents;
		TArray<FBCShare> Shares = Jobs.FindRef(Job);
		// Everybody of the crew has a part: as large as the average of those who were inside.
		int32 Percent = 0;
		for (const FBCShare& Share : Shares)
		{
			Percent += Share.Percent;
		}
		const int32 Usual = Shares.Num() > 0 ? FMath::Max(1, Percent / Shares.Num()) : 100;
		for (const APlayerState* Player : Crew)
		{
			const ABCPlayerState* Member = Cast<ABCPlayerState>(Player);
			const FName CastId = Member ? Member->CastId : NAME_None;
			if (!CastId.IsNone() && !Shares.ContainsByPredicate([CastId](const FBCShare& Share) { return Share.CastId == CastId; }))
			{
				FBCShare More;
				More.CastId = CastId;
				More.Percent = Usual;
				Shares.Add(More);
			}
		}
		SetJobShares(Job, Shares);
		FString Text;
		if (SplitBag(Sack, Opener, Text))
		{
			Total += Cents;
		}
	}
	return Total;
}

// ---------------------------------------------------------------- prompts

bool UBCEconomySubsystem::IsBusinessMark(const FBCMark& Mark, const FBCPlace& Place) const
{
	if (Mark.Kind == TEXT("counter"))
	{
		return true;
	}
	// Garages, churches and the like have no counter: the first place where somebody works will do.
	for (const FBCMark& Other : Place.Marks)
	{
		if (Other.Kind == TEXT("counter"))
		{
			return false;
		}
	}
	for (const FBCMark& Other : Place.Marks)
	{
		if (Other.Kind == TEXT("work") || Other.Kind == TEXT("register") || Other.Kind == TEXT("stand"))
		{
			return Other.Id == Mark.Id;
		}
	}
	return false;
}

void UBCEconomySubsystem::AddOptions(const FBCInteractTarget& Target, const APawn* By, TArray<FBCInteractOption>& Out) const
{
	const UBCInteractionServiceBase* Things = GetThings();
	if (!Things || !GetState() || !WalletOf(By))
	{
		return;
	}
	if (Target.Fixture != 0)
	{
		if (const FBCMark* Mark = Things->FindMark(Target.Fixture))
		{
			if (const FBCPlace* Place = PlaceOfMark(Mark->Building))
			{
				AddMarkOptions(*Mark, *Place, By, Out);
			}
		}
		else if (const FBCDoorInfo* Door = Things->FindDoor(Target.Fixture))
		{
			if (const FBCPlace* Place = PlaceOfMark(Door->Building))
			{
				AddDoorOptions(*Door, *Place, By, Out);
			}
		}
	}
	else if (IsValid(Target.Actor))
	{
		AddActorOptions(Target.Actor, By, Out);
	}
	if (const UBCRobberySubsystem* Robbery = GetRobbery())
	{
		Robbery->AddOptions(Target, By, Out);
	}
}

namespace
{
	/** Nobody sells to somebody with a gun in the hand. Aimed at them, it is a robbery. */
	bool HoldsGun(const APawn* By)
	{
		const IBCCombatantInterface* Arms = IBCCombatantInterface::Get(By);
		const IBCAITarget* Seen = Cast<IBCAITarget>(By);
		return Arms && Seen && !Arms->IsHolstered() && Seen->IsGunOut();
	}
}

void UBCEconomySubsystem::AddMarkOptions(const FBCMark& Mark, const FBCPlace& Place, const APawn* By, TArray<FBCInteractOption>& Out) const
{
	const UBCEconomyStateComponent* State = GetState();
	const UBCInteractionServiceBase* Things = GetThings();
	const bool bRobbed = State->FindRobbery(Place.Id) != nullptr;
	const FBCTrade* Trade = BCEconomyTables::FindTrade(this, Place);
	// An office, a barber and a shoe store have nothing on the counter that does anything in the small game.
	const bool bEmpty = (Place.Use == TEXT("office") || Place.Use == TEXT("barber") || Place.Use == TEXT("shoes")) && BCTestMap::IsLeftOut(GetWorld(), TEXT("useless_goods"));
	if (Trade && !bEmpty && !bRobbed && IsBusinessMark(Mark, Place) && IsPlaceOpen(Place))
	{
		FBCInteractOption& Shop = Add(Out, TEXT("eco_shop"), Trade->bFence ? TEXT("Sell") : TEXT("Shop"), 0.f, -8);
		Shop.Range = 200.f;
		Shop.Refusal = HoldsGun(By) ? FText::FromString(TEXT("Put your gun away first")) : FText::GetEmpty();
	}
	if (IsHideout(Place.Id))
	{
		if (Mark.Kind == TEXT("wardrobe") || Mark.Kind == TEXT("stash") || Mark.Kind == TEXT("safe") || Mark.Kind == TEXT("car"))
		{
			Add(Out, TEXT("eco_house"), Mark.Kind == TEXT("wardrobe") ? TEXT("Open wardrobe") : Mark.Kind == TEXT("car") ? TEXT("Open garage") : TEXT("Open stash"), 0.f, -6);
		}
		if (Mark.Kind == TEXT("bed"))
		{
			// The only ways, besides playing, in which days go by. They pass for everybody, so everybody has to lie down.
			Add(Out, TEXT("eco_sleep"), TEXT("Sleep"), 1.f, -4).Clip = TEXT("use");
			Add(Out, TEXT("eco_week"), TEXT("Hide a week"), 1.5f, -3).Clip = TEXT("use");
			FBCInteractOption& News = Add(Out, TEXT("eco_news"), TEXT("Wait"), 1.5f, -2);
			const IBCMissionsInterface* Story = IBCMissionsInterface::Get(this);
			if (!Story || Story->GetNextStoryDay() == INDEX_NONE)
			{
				News.Refusal = FText::FromString(TEXT("You can play the next part of the story now"));
			}
		}
		return;
	}
	if (Mark.Kind == TEXT("bed"))
	{
		const UBCWalletComponent* Wallet = WalletOf(By);
		// Only the server knows who paid; the owner's copy says so through the receipt. Offer it in houses that let rooms.
		if (Trade && Trade->Offers(TEXT("room")))
		{
			FBCInteractOption& Bed = Add(Out, TEXT("eco_sleep"), TEXT("Sleep"), 1.f, -4);
			if (IsServer() && Wallet && (Wallet->RoomPlace != Place.Id || Wallet->RoomUntil < GetGameHours()))
			{
				Bed.Refusal = FText::FromString(TEXT("Pay for a room at the desk"));
			}
		}
	}
	else if (Mark.Kind == TEXT("fuel") && Trade && IsPlaceOpen(Place))
	{
		FBCInteractOption& Pump = Add(Out, TEXT("eco_fuel"), TEXT("Fill up"), 2.5f, -5);
		if (!FindCar(Mark.Location, 800.f, By))
		{
			Pump.Refusal = FText::FromString(TEXT("Bring the car to the pump"));
		}
	}
	else if ((Mark.Kind == TEXT("stash") || Mark.Kind == TEXT("loot")) && !(Things->GetMarkBits(Mark.Id) & Emptied))
	{
		const FBCTakeProfile* Profile = BCEconomyTables::FindProfile(this, Place);
		if (!(Profile && Profile->bBank && Mark.RoomKind == TEXT("vault")))
		{
			FBCInteractOption& Look = Add(Out, TEXT("eco_search"), Mark.Kind == TEXT("loot") ? TEXT("Take") : TEXT("Search"), 1.6f / FMath::Sqrt(Style(By, TEXT("robberySpeed"))), 8);
			Look.Clip = TEXT("search");
			Look.Range = 150.f;
			Look.bCrime = !Place.bBoarded && Place.Use != TEXT("ruin");
		}
	}
}

void UBCEconomySubsystem::AddDoorOptions(const FBCDoorInfo& Door, const FBCPlace& Place, const APawn* By, TArray<FBCInteractOption>& Out) const
{
	const UBCInteractionServiceBase* Things = GetThings();
	if (Door.bMain && !IsHideout(Place.Id))
	{
		const FBCHideout* Offer = BCEconomyTables::GetHideouts(this).FindByPredicate([&Place](const FBCHideout& House) { return House.Place == Place.Id; });
		if (Offer && (Offer->Price > 0 || IsHideoutFree(*Offer)))
		{
			const int32 Price = IsHideoutFree(*Offer) ? 0 : FMath::RoundToInt32(Offer->Price * Style(By, TEXT("prices")));
			FBCInteractOption& Buy = Add(Out, TEXT("eco_buy_house"), Price == 0 ? FString(TEXT("Move in")) : Offer->Rent > 0 ? FString::Printf(TEXT("Rent: %s, then %s"), *BCEconomyTables::Money(Price), *BCEconomyTables::Money(Offer->Rent)) : FString::Printf(TEXT("Buy: %s"), *BCEconomyTables::Money(Price)), 1.2f, 12);
			const ABCPlayerState* Player = PlayerOf(By);
			if (!Player || Player->Money < Price)
			{
				Buy.Refusal = FText::FromString(FString::Printf(TEXT("It costs %s"), *BCEconomyTables::Money(Price)));
			}
		}
	}
	if (!Place.bEnter || !Things->IsDoorLocked(Door.Id) || Has(Out, TEXT("open_door")) || Door.Kind == TEXT("vault") || Door.Kind == TEXT("cell"))
	{
		return;
	}
	const UBCWalletComponent* Wallet = WalletOf(By);
	if (!Wallet->FindTool(TEXT("pick")).IsNone() || !Wallet->FindTool(TEXT("pry")).IsNone())
	{
		Out.RemoveAll([](const FBCInteractOption& Option) { return Option.Action == TEXT("locked"); });
	}
	if (!Wallet->FindTool(TEXT("pick")).IsNone())
	{
		const bool bGame = IBCMinigameService::Get(this) != nullptr;
		FBCInteractOption& Pick = Add(Out, bGame ? TEXT("eco_picking") : TEXT("eco_pick"), TEXT("Pick the lock"), bGame ? 0.f : 6.f, 6);
		Pick.Clip = TEXT("pick_lock");
		Pick.Range = 150.f;
		Pick.bCrime = true;
	}
	else if (!Wallet->FindTool(TEXT("pry")).IsNone())
	{
		FBCInteractOption& Pry = Add(Out, TEXT("eco_pry"), TEXT("Pry it open"), 3.f, 7);
		Pry.Clip = TEXT("pry");
		Pry.Range = 150.f;
		Pry.bCrime = true;
	}
}

void UBCEconomySubsystem::AddActorOptions(AActor* Actor, const APawn* By, TArray<FBCInteractOption>& Out) const
{
	const UBCEconomyStateComponent* State = GetState();
	const UBCWalletComponent* Wallet = WalletOf(By);
	if (const IBCBagInterface* Bag = Cast<IBCBagInterface>(Actor))
	{
		if (!Bag->GetBagHolder())
		{
			FBCInteractOption& Split = Add(Out, TEXT("eco_split"), Bag->GetBagContents().Job != 0 ? TEXT("Share it out") : TEXT("Take money"), 2.5f, 10);
			Split.Clip = TEXT("search");
			const IBCLawInterface* Law = IBCLawInterface::Get(this);
			const FBCRobberyView* Job = State->FindRobbery(Bag->GetBagContents().Source);
			if (Job)
			{
				Split.Refusal = FText::FromString(TEXT("Get away first"));
			}
			else if (Law && Law->GetHeat(PlayerOf(By)) >= 1.f && IsKnownHere(By))
			{
				Split.Refusal = FText::FromString(TEXT("Not while the police are looking for you"));
			}
			if (BCTestMap::IsTownGame(GetWorld()))
			{
				// One thing, one action: the money when one can have it now, else the sack itself.
				if (Split.Refusal.IsEmpty())
				{
					Split.Order = -1;
				}
				else
				{
					Out.RemoveAll([](const FBCInteractOption& Option) { return Option.Action == TEXT("eco_split"); });
				}
			}
		}
		return;
	}
	if (const IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(Actor))
	{
		FBCVehicleReadout Readout;
		Car->GetReadout(Readout);
		if (Readout.bWrecked)
		{
			return;
		}
		if (IsAtTrunk(Actor, By) && FMath::Abs(Readout.Speed) < 40.f)
		{
			FBCInteractOption& Trunk = Add(Out, TEXT("eco_trunk"), TEXT("Open trunk"), 1.8f / FMath::Sqrt(Style(By, TEXT("robberySpeed"))), 16);
			Trunk.Range = 280.f;
			Trunk.Clip = TEXT("search");
			// One's own car, and one that is stolen already, may be opened by daylight.
			FBCVehicleRecord Papers;
			Car->WriteRecord(Papers);
			Trunk.bCrime = !Papers.bStolen && (Papers.Owner == TEXT("civilian") || Papers.Owner == TEXT("police"));
		}
		if (Readout.Fuel < 0.4f && Wallet->CountItem(TEXT("jerrycan")) > 0)
		{
			FBCInteractOption& Can = Add(Out, TEXT("eco_can"), TEXT("Fill up"), 3.f, 12);
			Can.Range = 280.f;
			Can.Clip = TEXT("use");
		}
		if (Wallet->CountItem(TEXT("spare_plates")) > 0)
		{
			FBCInteractOption& Plates = Add(Out, TEXT("eco_plates"), TEXT("Change the plates"), 4.f, 14);
			Plates.Range = 280.f;
			Plates.Clip = TEXT("repair");
			Plates.bCrime = true;
		}
		if (Wallet->CountItem(TEXT("tyre_kit")) > 0)
		{
			FBCVehicleRecord Record;
			Car->WriteRecord(Record);
			if (Record.FlatTyres != 0)
			{
				FBCInteractOption& Tyre = Add(Out, TEXT("eco_tyre"), TEXT("Patch the tires"), 5.f / Style(By, TEXT("repairSpeed")), 11);
				Tyre.Range = 280.f;
				Tyre.Clip = TEXT("fix_wheel");
			}
		}
		return;
	}
	const IBCAIPerson* Person = Cast<IBCAIPerson>(Actor);
	const IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(Actor);
	if (!Combatant || Combatant->GetCondition() != EBCCondition::Able)
	{
		return;
	}
	if (Person)
	{
		const UBCInteractionServiceBase* Things = GetThings();
		const FBCPlace* Place = Person->GetAIRole() == EBCAIRole::Clerk ? Things->FindPlaceAt(Actor->GetActorLocation(), 0.f) : nullptr;
		const bool bEmpty = Place && (Place->Use == TEXT("office") || Place->Use == TEXT("barber") || Place->Use == TEXT("shoes")) && BCTestMap::IsLeftOut(GetWorld(), TEXT("useless_goods"));
		const FBCTrade* Trade = Place && !bEmpty && !State->FindRobbery(Place->Id) && IsPlaceOpen(*Place) ? BCEconomyTables::FindTrade(this, *Place) : nullptr;
		if (Trade)
		{
			FBCInteractOption& Shop = Add(Out, TEXT("eco_shop"), Trade->bFence ? TEXT("Sell") : TEXT("Shop"), 0.f, -8);
			Shop.Range = 260.f;
			Shop.Refusal = HoldsGun(By) ? FText::FromString(TEXT("Put your gun away first")) : FText::GetEmpty();
		}
		const IBCLifeInterface* Life = IBCLifeInterface::Get(this);
		if (Life && !BCTestMap::IsLeftOut(GetWorld(), TEXT("gifts")) && Life->IsResident(Person->GetPersonId()) && Person->GetBehavior() != EBCAIBehavior::Combat && Person->GetBehavior() != EBCAIBehavior::Flee)
		{
			Add(Out, TEXT("eco_give"), TEXT("Give"), 0.f, 9);
		}
	}
	else if (PlayerOf(Actor))
	{
		Add(Out, TEXT("eco_give"), TEXT("Give"), 0.f, 9);
	}
}

bool UBCEconomySubsystem::RunAction(const FBCInteractTarget& Target, APawn* By, FName Action, int32 Payload, FText& OutMessage, bool& bOutWorked)
{
	bOutWorked = false;
	if (UBCRobberySubsystem* Robbery = GetRobbery())
	{
		if (Robbery->RunAction(Target, By, Action, OutMessage, bOutWorked))
		{
			return true;
		}
	}
	bool bMine = false;
	for (const TCHAR* Known : MyActions)
	{
		bMine |= Action == Known;
	}
	UBCWalletComponent* Wallet = bMine && IsServer() ? WalletOf(By) : nullptr;
	const UBCInteractionServiceBase* Things = GetThings();
	if (!Wallet || !Things)
	{
		return bMine;
	}
	if (Target.Fixture == 0)
	{
		bOutWorked = IsValid(Target.Actor) && RunActor(Target.Actor, By, *Wallet, Action, OutMessage);
	}
	else if (const FBCMark* Mark = Things->FindMark(Target.Fixture))
	{
		const FBCPlace* Place = PlaceOfMark(Mark->Building);
		bOutWorked = Place && RunMark(*Mark, *Place, By, *Wallet, Action, OutMessage);
	}
	else if (const FBCDoorInfo* Door = Things->FindDoor(Target.Fixture))
	{
		const FBCPlace* Place = PlaceOfMark(Door->Building);
		bOutWorked = Place && RunDoor(*Door, *Place, By, *Wallet, Action, OutMessage);
	}
	return true;
}

bool UBCEconomySubsystem::RunMark(const FBCMark& Mark, const FBCPlace& Place, APawn* By, UBCWalletComponent& Wallet, FName Action, FText& OutMessage)
{
	if (Action == TEXT("eco_shop"))
	{
		OpenCounter(By, TEXT("shop"), Place.Id, Mark.Location, nullptr);
		return true;
	}
	if (Action == TEXT("eco_house"))
	{
		OpenCounter(By, TEXT("safehouse"), Place.Id, Mark.Location, nullptr);
		return true;
	}
	if (Action == TEXT("eco_sleep") || Action == TEXT("eco_week") || Action == TEXT("eco_news"))
	{
		const IBCLawInterface* Law = IBCLawInterface::Get(this);
		if (Law && Law->IsWanted(By) && Law->GetHeat(PlayerOf(By)) >= 2.f && IsKnownHere(By))
		{
			OutMessage = FText::FromString(TEXT("You can't sleep with the police this close"));
			return false;
		}
		const bool bLong = Action != TEXT("eco_sleep");
		if (bLong && !IsHideout(Place.Id))
		{
			return false;
		}
		Wallet.RestFor = !bLong ? 0 : Action == TEXT("eco_week") ? 1 : 2;
		Sleep(Wallet, Place.Id);
		return true;
	}
	if (Action == TEXT("eco_fuel"))
	{
		APawn* Car = FindCar(Mark.Location, 800.f, By);
		IBCVehicleInterface* Vehicle = Cast<IBCVehicleInterface>(Car);
		ABCPlayerState* Player = PlayerOf(By);
		if (!Vehicle || !Player)
		{
			return false;
		}
		FBCVehicleReadout Readout;
		Vehicle->GetReadout(Readout);
		// Fourteen gallons at eighteen cents; as much as the money lasts.
		const float Full = 252.f * GetPriceFactor(Place, By);
		const float Part = FMath::Min(1.f - Readout.Fuel, static_cast<float>(Player->Money) / Full);
		const int64 Price = FMath::Max<int64>(1, FMath::RoundToInt64(Part * Full));
		if (Part < 0.02f || !Player->AddMoney(-Price))
		{
			OutMessage = FText::FromString(Readout.Fuel > 0.97f ? TEXT("The tank is full") : TEXT("You can't afford it"));
			return false;
		}
		Vehicle->AddFuel(Part);
		Vehicle->AddWater(); // the bucket by the pump is free
		Wallet.SendReceipt(TEXT("fuel"), true, FString::Printf(TEXT("Gasoline: %s"), *BCEconomyTables::Money(Price)), -Price);
		Raise(BCEconomyTags::Bought, By, nullptr, Mark.Location, TEXT("fuel"), static_cast<float>(Price));
		return true;
	}
	if (Action == TEXT("eco_search"))
	{
		SearchMark(Mark, Place, By, Wallet, OutMessage);
		return true;
	}
	return false;
}

void UBCEconomySubsystem::SearchMark(const FBCMark& Mark, const FBCPlace& Place, APawn* By, UBCWalletComponent& Wallet, FText& OutMessage)
{
	// Emptied before anything is handed out: two people who open the same drawer cannot both find it.
	UseMark(Mark.Id, Emptied, 6.f);
	ABCPlayerState* Player = Wallet.GetPlayer();
	TArray<FString> Found;
	int64 Cents = 0;
	if (Mark.Item == TEXT("cash"))
	{
		Cents = Random.RandRange(200, 2600);
	}
	else if (Random.FRand() < 0.3f)
	{
		Cents = FMath::RoundToInt32(FMath::Square(Random.FRand()) * (Place.District == TEXT("swiss_avenue") ? 2400.f : Place.Town == TEXT("west_dallas") ? 180.f : 650.f)) + 5;
	}
	const FName Table = !Mark.Item.IsNone() ? Mark.Item : Mark.Role == TEXT("mail") ? FName(TEXT("mail")) : FName(TEXT("shelf"));
	TArray<FBCItemStack> Items;
	BCEconomyTables::RollLoot(this, Table, 0, Random, Items, &Cents);
	if (Items.IsEmpty() && !Wallet.FindTool(TEXT("light")).IsNone() && Random.FRand() < 0.4f)
	{
		BCEconomyTables::RollLoot(this, Table, 0, Random, Items, &Cents); // a lamp finds what a hand misses
	}
	if (Cents > 0)
	{
		Player->AddMoney(Cents);
		Found.Add(BCEconomyTables::Money(Cents));
	}
	for (const FBCItemStack& Stack : Items)
	{
		const int32 Pieces = BCEconomyTables::FindGun(Stack.Item) && !BCEconomyTables::FindGun(Stack.Item)->bEach ? 20 : Stack.Count;
		if (Give(Player, Stack.Item, Pieces))
		{
			const FString Name = BCEconomyTables::GetName(this, Stack.Item);
			Found.Add(Stack.Count > 1 ? FString::Printf(TEXT("%s x%d"), *Name, Stack.Count) : Name);
		}
	}
	OutMessage = FText::FromString(Found.IsEmpty() ? FString(TEXT("Nothing worth having")) : FString::Join(Found, TEXT(", ")));
	const bool bPoor = Place.Town == TEXT("west_dallas") || Place.Use == TEXT("camp");
	if (!Found.IsEmpty() && !Place.bBoarded && Place.Use != TEXT("ruin"))
	{
		if (IBCLawInterface* Law = IBCLawInterface::Get(this))
		{
			FBCCrimeReport Report;
			Report.Crime = TEXT("theft");
			Report.Offender = By;
			Report.Location = Mark.Location;
			Report.Severity = Cents > 1000 ? 1.2f : 0.6f;
			Report.LocationId = Place.LocationId;
			Law->ReportCrime(Report);
		}
		if (IBCMissionsInterface* Story = bPoor ? IBCMissionsInterface::Get(this) : nullptr)
		{
			Story->AddSympathy(-1.f); // stealing from people who have nothing
		}
	}
	Wallet.SendCue(TEXT("cloth"));
}

bool UBCEconomySubsystem::PickLock(const FBCDoorInfo& Door, const FBCPlace& Place, APawn* By, UBCWalletComponent& Wallet, FText& OutMessage)
{
	UBCInteractionServiceBase* Things = GetThings();
	IBCMinigameService* Games = IBCMinigameService::Get(this);
	const UBCBuildingService* Buildings = UBCBuildingService::Get(this);
	AActor* DoorActor = nullptr;
	for (int32 Index = 0; Buildings && Index < Place.Doors.Num(); ++Index)
	{
		DoorActor = Place.Doors[Index].Id == Door.Id ? Buildings->GetDoor(Place.BuildingId, Index) : DoorActor;
	}
	if (Games)
	{
		FBCMinigameRequest Request;
		Request.Game = EBCMinigame::LockPick;
		Request.Players.Add(By);
		Request.Target = DoorActor;
		Request.Transform = FTransform((Door.Location - By->GetActorLocation()).GetSafeNormal2D().Rotation(), Door.Location);
		Request.bPlaced = true;
		Request.Difficulty = Door.Kind == TEXT("steel") ? 4 : 2;
		Request.Label = Place.Name;
		Request.bOpen = false;
		TWeakObjectPtr<UBCEconomySubsystem> Weak(this);
		TWeakObjectPtr<APawn> Picker(By);
		const uint32 Fixture = Door.Id;
		const auto Done = [Weak, Picker, Fixture](const FBCMinigameResult& Result)
		{
			UBCInteractionServiceBase* Service = Weak.IsValid() ? Weak->GetThings() : nullptr;
			if (Service && Result.bSuccess && Picker.IsValid())
			{
				Service->SetDoorOpen(Fixture, true, Picker.Get());
			}
			else if (Weak.IsValid() && Result.bFinished && Picker.IsValid() && Weak->Random.FRand() < 0.35f)
			{
				// A pick breaks now and then.
				if (UBCWalletComponent* Pockets = WalletOf(Picker.Get()))
				{
					Pockets->RemoveItem(Pockets->FindTool(TEXT("pick")), 1);
					Pockets->SendReceipt(TEXT("lockpick"), false, TEXT("The pick snapped"), 0);
				}
			}
		};
		if (Games->StartMinigame(Request, FBCMinigameDone::CreateLambda(Done)))
		{
			return true;
		}
	}
	Things->SetDoorOpen(Door.Id, true, By);
	return true;
}

bool UBCEconomySubsystem::RunDoor(const FBCDoorInfo& Door, const FBCPlace& Place, APawn* By, UBCWalletComponent& Wallet, FName Action, FText& OutMessage)
{
	UBCInteractionServiceBase* Things = GetThings();
	if (Action == TEXT("eco_buy_house"))
	{
		const FBCHideout* Offer = BCEconomyTables::GetHideouts(this).FindByPredicate([&Place](const FBCHideout& House) { return House.Place == Place.Id; });
		const bool bFree = Offer && IsHideoutFree(*Offer);
		const int64 Price = Offer && !bFree ? FMath::RoundToInt32(Offer->Price * Style(By, TEXT("prices"))) : 0;
		if (!Offer || (Price <= 0 && !bFree) || IsHideout(Place.Id) || (Price > 0 && !Wallet.GetPlayer()->AddMoney(-Price)))
		{
			return false;
		}
		GiveSafehouse(Place.Id);
		Stashes.FindOrAdd(Place.Id).PaidUntil = !bFree && Offer->Rent > 0 ? GetToday() + 7 : 0;
		Things->SetDoorLocked(Door.Id, false);
		Wallet.SendReceipt(TEXT("house"), true, FString::Printf(TEXT("%s is ours"), *Place.Name), -Price);
		return true;
	}
	if (Action == TEXT("eco_picking") || Action == TEXT("eco_pick"))
	{
		return PickLock(Door, Place, By, Wallet, OutMessage);
	}
	if (Action == TEXT("eco_pry"))
	{
		Things->BreakDoor(Door.Id, By);
		return true;
	}
	return false;
}

bool UBCEconomySubsystem::RunActor(AActor* Actor, APawn* By, UBCWalletComponent& Wallet, FName Action, FText& OutMessage)
{
	if (Action == TEXT("eco_split"))
	{
		FString Text;
		const bool bWorked = SplitBag(Actor, By, Text);
		OutMessage = FText::FromString(Text);
		return bWorked;
	}
	if (Action == TEXT("eco_give"))
	{
		OpenCounter(By, TEXT("gift"), NAME_None, Actor->GetActorLocation(), Actor);
		return true;
	}
	if (Action == TEXT("eco_shop"))
	{
		const FBCPlace* Place = GetThings()->FindPlaceAt(Actor->GetActorLocation(), 0.f);
		if (Place)
		{
			OpenCounter(By, TEXT("shop"), Place->Id, Actor->GetActorLocation(), nullptr);
		}
		return Place != nullptr;
	}
	IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(Actor);
	if (!Car)
	{
		return false;
	}
	if (Action == TEXT("eco_trunk"))
	{
		return SearchTrunk(Actor, By, Wallet, OutMessage);
	}
	if (Action == TEXT("eco_can"))
	{
		if (!Wallet.RemoveItem(TEXT("jerrycan"), 1))
		{
			return false;
		}
		Car->AddFuel(0.35f);
		return true;
	}
	if (Action == TEXT("eco_tyre"))
	{
		if (!Wallet.RemoveItem(TEXT("tyre_kit"), 1))
		{
			return false;
		}
		for (int32 Wheel = 0; Wheel < 6; ++Wheel)
		{
			Car->FixTyre(Wheel);
		}
		return true;
	}
	if (Action == TEXT("eco_plates"))
	{
		if (!Wallet.RemoveItem(TEXT("spare_plates"), 1))
		{
			return false;
		}
		static const TCHAR* const States[] = { TEXT("TX"), TEXT("LA"), TEXT("AR"), TEXT("OK"), TEXT("MO"), TEXT("KS") };
		Car->SetPlate(FString::Printf(TEXT("%s %d-%d"), States[Random.RandHelper(6)], Random.RandRange(100, 999), Random.RandRange(100, 999)));
		OutMessage = FText::FromString(TEXT("The police are looking for the old number"));
		return true;
	}
	return false;
}

// ---------------------------------------------------------------- save

namespace
{
	TArray<TSharedPtr<FJsonValue>> WriteItems(const TArray<FBCItemStack>& Items)
	{
		TArray<TSharedPtr<FJsonValue>> List;
		for (const FBCItemStack& Stack : Items)
		{
			const TSharedRef<FJsonObject> Entry = MakeShared<FJsonObject>();
			Entry->SetStringField(TEXT("i"), Stack.Item.ToString());
			Entry->SetNumberField(TEXT("n"), Stack.Count);
			List.Add(MakeShared<FJsonValueObject>(Entry));
		}
		return List;
	}

	void ReadItems(const FJsonObject& Root, const TCHAR* Key, TArray<FBCItemStack>& Out)
	{
		const TArray<TSharedPtr<FJsonValue>>* List = nullptr;
		Out.Reset();
		if (!Root.TryGetArrayField(Key, List))
		{
			return;
		}
		for (const TSharedPtr<FJsonValue>& Value : *List)
		{
			const TSharedPtr<FJsonObject>* Entry = nullptr;
			FString Item;
			int32 Count = 0;
			if (Value.IsValid() && Value->TryGetObject(Entry) && (*Entry)->TryGetStringField(TEXT("i"), Item) && (*Entry)->TryGetNumberField(TEXT("n"), Count))
			{
				BCEconomyTables::AddStack(Out, FName(*Item), Count);
			}
		}
	}

	template <class TStruct>
	TArray<TSharedPtr<FJsonValue>> WriteStructs(const TArray<TStruct>& Entries)
	{
		TArray<TSharedPtr<FJsonValue>> List;
		for (const TStruct& Entry : Entries)
		{
			const TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
			if (FJsonObjectConverter::UStructToJsonObject(TStruct::StaticStruct(), &Entry, Object, 0, 0))
			{
				List.Add(MakeShared<FJsonValueObject>(Object));
			}
		}
		return List;
	}

	template <class TStruct>
	void ReadStructs(const FJsonObject& Root, const TCHAR* Key, TArray<TStruct>& Out)
	{
		const TArray<TSharedPtr<FJsonValue>>* List = nullptr;
		Out.Reset();
		if (!Root.TryGetArrayField(Key, List))
		{
			return;
		}
		for (const TSharedPtr<FJsonValue>& Value : *List)
		{
			const TSharedPtr<FJsonObject>* Object = nullptr;
			TStruct Entry;
			if (Value.IsValid() && Value->TryGetObject(Object) && FJsonObjectConverter::JsonObjectToUStruct(Object->ToSharedRef(), TStruct::StaticStruct(), &Entry, 0, 0))
			{
				Out.Add(Entry);
			}
		}
	}

	template <class TFunction>
	void ForEachObject(const FJsonObject& Root, const TCHAR* Key, const TFunction& Function)
	{
		const TArray<TSharedPtr<FJsonValue>>* List = nullptr;
		if (Root.TryGetArrayField(Key, List))
		{
			for (const TSharedPtr<FJsonValue>& Value : *List)
			{
				const TSharedPtr<FJsonObject>* Object = nullptr;
				if (Value.IsValid() && Value->TryGetObject(Object) && Object)
				{
					Function(**Object);
				}
			}
		}
	}

	FString TextOf(const FJsonObject& Object, const TCHAR* Key)
	{
		FString Text;
		Object.TryGetStringField(Key, Text);
		return Text;
	}

	double NumberOf(const FJsonObject& Object, const TCHAR* Key)
	{
		double Number = 0.0;
		Object.TryGetNumberField(Key, Number);
		return Number;
	}
}

void UBCEconomySubsystem::WriteTo(FJsonObject& Root) const
{
	TArray<TSharedPtr<FJsonValue>> List;
	for (const TPair<FName, FBCStash>& Pair : Stashes)
	{
		const TSharedRef<FJsonObject> Entry = MakeShared<FJsonObject>();
		Entry->SetStringField(TEXT("id"), Pair.Key.ToString());
		Entry->SetNumberField(TEXT("cents"), static_cast<double>(Pair.Value.Cents));
		Entry->SetNumberField(TEXT("paid"), Pair.Value.PaidUntil);
		Entry->SetNumberField(TEXT("rent"), static_cast<double>(Pair.Value.RentOwed));
		Entry->SetArrayField(TEXT("items"), WriteItems(Pair.Value.Items));
		Entry->SetArrayField(TEXT("guns"), WriteStructs(Pair.Value.Guns));
		Entry->SetArrayField(TEXT("cars"), WriteStructs(Pair.Value.Cars));
		List.Add(MakeShared<FJsonValueObject>(Entry));
	}
	Root.SetArrayField(TEXT("stashes"), List);

	List.Reset();
	// Old jobs whose sacks were opened long ago are dropped.
	for (const TPair<int32, TArray<FBCShare>>& Pair : Jobs)
	{
		if (Pair.Key <= LastJob - 24)
		{
			continue;
		}
		for (const FBCShare& Share : Pair.Value)
		{
			const TSharedRef<FJsonObject> Entry = MakeShared<FJsonObject>();
			Entry->SetNumberField(TEXT("job"), Pair.Key);
			Entry->SetStringField(TEXT("who"), Share.CastId.ToString());
			Entry->SetNumberField(TEXT("p"), Share.Percent);
			List.Add(MakeShared<FJsonValueObject>(Entry));
		}
	}
	Root.SetArrayField(TEXT("shares"), List);
	Root.SetNumberField(TEXT("lastJob"), LastJob);

	List.Reset();
	for (const TPair<FName, int64>& Pair : OwedTo)
	{
		const TSharedRef<FJsonObject> Entry = MakeShared<FJsonObject>();
		Entry->SetStringField(TEXT("who"), Pair.Key.ToString());
		Entry->SetNumberField(TEXT("cents"), static_cast<double>(Pair.Value));
		List.Add(MakeShared<FJsonValueObject>(Entry));
	}
	Root.SetArrayField(TEXT("owed"), List);

	List.Reset();
	const UBCInteractionServiceBase* Things = GetThings();
	for (const TPair<uint32, int32>& Pair : Used)
	{
		const FBCMark* Mark = Things ? Things->FindMark(Pair.Key) : nullptr;
		const FBCPlace* Place = Mark ? PlaceOfMark(Mark->Building) : nullptr;
		if (Place)
		{
			// By name: the numbers may differ in the next build.
			const TSharedRef<FJsonObject> Entry = MakeShared<FJsonObject>();
			Entry->SetStringField(TEXT("b"), Place->BuildingId.ToString());
			Entry->SetStringField(TEXT("m"), Mark->Name.ToString());
			Entry->SetNumberField(TEXT("d"), Pair.Value);
			Entry->SetNumberField(TEXT("s"), Things->GetMarkBits(Pair.Key));
			List.Add(MakeShared<FJsonValueObject>(Entry));
		}
	}
	Root.SetArrayField(TEXT("used"), List);
	const TSharedRef<FJsonObject> Causes = MakeShared<FJsonObject>();
	for (const TPair<FName, int32>& Pair : Given)
	{
		Causes->SetNumberField(Pair.Key.ToString(), Pair.Value);
	}
	Root.SetObjectField(TEXT("causes"), Causes);

	List.Reset();
	for (const FString& Plate : TrunksSeen)
	{
		List.Add(MakeShared<FJsonValueString>(Plate));
	}
	Root.SetArrayField(TEXT("trunks"), List);
	List.Reset();
	for (const TPair<FName, TMap<FName, int32>>& Book : Books)
	{
		for (const TPair<FName, int32>& Line : Book.Value)
		{
			const TSharedRef<FJsonObject> Entry = MakeShared<FJsonObject>();
			Entry->SetStringField(TEXT("p"), Book.Key.ToString());
			Entry->SetStringField(TEXT("who"), Line.Key.ToString());
			Entry->SetNumberField(TEXT("c"), Line.Value);
			List.Add(MakeShared<FJsonValueObject>(Entry));
		}
	}
	Root.SetArrayField(TEXT("books"), List);
	Root.SetNumberField(TEXT("ownersDue"), static_cast<double>(OwnersDue));
	Root.SetNumberField(TEXT("ownersUntil"), OwnersUntil);
}

void UBCEconomySubsystem::ReadFrom(const FJsonObject& Root)
{
	TrunksSeen.Reset();
	const TArray<TSharedPtr<FJsonValue>>* Plates = nullptr;
	if (Root.TryGetArrayField(TEXT("trunks"), Plates))
	{
		for (const TSharedPtr<FJsonValue>& Value : *Plates)
		{
			FString Plate;
			if (Value.IsValid() && Value->TryGetString(Plate) && TrunksSeen.Num() < 80)
			{
				TrunksSeen.Add(Plate);
			}
		}
	}
	Books.Reset();
	ForEachObject(Root, TEXT("books"), [this](const FJsonObject& Entry)
	{
		Books.FindOrAdd(FName(*TextOf(Entry, TEXT("p")))).Add(FName(*TextOf(Entry, TEXT("who"))), static_cast<int32>(FMath::Clamp(NumberOf(Entry, TEXT("c")), 0.0, 100000.0)));
	});
	OwnersDue = static_cast<int64>(FMath::Max(0.0, NumberOf(Root, TEXT("ownersDue"))));
	OwnersUntil = static_cast<int32>(NumberOf(Root, TEXT("ownersUntil")));
	Given.Reset();
	const TSharedPtr<FJsonObject>* Causes = nullptr;
	if (Root.TryGetObjectField(TEXT("causes"), Causes))
	{
		for (const auto& Pair : (*Causes)->Values)
		{
			double Cents = 0.0;
			if (Pair.Value.IsValid() && Pair.Value->TryGetNumber(Cents))
			{
				Given.Add(FName(*FString(*Pair.Key)), static_cast<int32>(FMath::Clamp(Cents, 0.0, 1.0e9)));
			}
		}
	}
	Stashes.Reset();
	ForEachObject(Root, TEXT("stashes"), [this](const FJsonObject& Entry)
	{
		FBCStash& Stash = Stashes.FindOrAdd(FName(*TextOf(Entry, TEXT("id"))));
		Stash.Cents = static_cast<int64>(FMath::Max(0.0, NumberOf(Entry, TEXT("cents"))));
		Stash.PaidUntil = static_cast<int32>(NumberOf(Entry, TEXT("paid")));
		Stash.RentOwed = static_cast<int64>(FMath::Max(0.0, NumberOf(Entry, TEXT("rent"))));
		ReadItems(Entry, TEXT("items"), Stash.Items);
		ReadStructs(Entry, TEXT("guns"), Stash.Guns);
		ReadStructs(Entry, TEXT("cars"), Stash.Cars);
	});
	Jobs.Reset();
	ForEachObject(Root, TEXT("shares"), [this](const FJsonObject& Entry)
	{
		FBCShare Share;
		Share.CastId = FName(*TextOf(Entry, TEXT("who")));
		Share.Percent = static_cast<int32>(NumberOf(Entry, TEXT("p")));
		Jobs.FindOrAdd(static_cast<int32>(NumberOf(Entry, TEXT("job")))).Add(Share);
	});
	LastJob = static_cast<int32>(NumberOf(Root, TEXT("lastJob")));
	OwedTo.Reset();
	ForEachObject(Root, TEXT("owed"), [this](const FJsonObject& Entry)
	{
		OwedTo.Add(FName(*TextOf(Entry, TEXT("who"))), static_cast<int64>(NumberOf(Entry, TEXT("cents"))));
	});
	UBCInteractionServiceBase* Things = GetThings();
	Used.Reset();
	ForEachObject(Root, TEXT("used"), [this, Things](const FJsonObject& Entry)
	{
		const FBCPlace* Place = Things ? Things->FindPlace(FName(*TextOf(Entry, TEXT("b")))) : nullptr;
		const FName Name(*TextOf(Entry, TEXT("m")));
		const FBCMark* Mark = Place ? Place->Marks.FindByPredicate([Name](const FBCMark& M) { return M.Name == Name; }) : nullptr;
		if (Mark)
		{
			Used.Add(Mark->Id, static_cast<int32>(NumberOf(Entry, TEXT("d"))));
			Things->SetMarkBits(Mark->Id, static_cast<uint8>(NumberOf(Entry, TEXT("s"))));
		}
	});
	UBCEconomyStateComponent* State = GetState();
	for (const TPair<FName, FBCStash>& Pair : Stashes)
	{
		if (FBCSafehouse* House = State ? State->EditSafehouse(Pair.Key) : nullptr)
		{
			House->Cars = static_cast<uint8>(FMath::Min(255, Pair.Value.Cars.Num()));
		}
	}
}

void UBCEconomySubsystem::WritePlayer(const ABCPlayerState& Player, FJsonObject& Root) const
{
	const UBCWalletComponent* Wallet = WalletOf(&Player);
	if (!Wallet)
	{
		return;
	}
	Root.SetArrayField(TEXT("items"), WriteItems(Wallet->GetItems()));
	TArray<TSharedPtr<FJsonValue>> Outfits;
	for (const FName Outfit : Wallet->GetOutfits())
	{
		Outfits.Add(MakeShared<FJsonValueString>(Outfit.ToString()));
	}
	Root.SetArrayField(TEXT("outfits"), Outfits);
	Root.SetNumberField(TEXT("vest"), FMath::RoundToInt32(Wallet->Vest));
	Root.SetNumberField(TEXT("rested"), Wallet->RestedAt);
	if (!Wallet->RoomPlace.IsNone() && Wallet->RoomUntil > GetGameHours())
	{
		Root.SetStringField(TEXT("room"), Wallet->RoomPlace.ToString());
		Root.SetNumberField(TEXT("roomUntil"), Wallet->RoomUntil);
	}
}

void UBCEconomySubsystem::ReadPlayer(ABCPlayerState& Player, const FJsonObject& Root)
{
	UBCWalletComponent* Wallet = WalletOf(&Player);
	if (!Wallet)
	{
		// Saved pockets can arrive before the first look at the players.
		ServerPlayers();
		Wallet = WalletOf(&Player);
	}
	if (!Wallet)
	{
		return;
	}
	TArray<FBCItemStack> Items;
	ReadItems(Root, TEXT("items"), Items);
	TArray<FName> Outfits;
	const TArray<TSharedPtr<FJsonValue>>* List = nullptr;
	if (Root.TryGetArrayField(TEXT("outfits"), List))
	{
		for (const TSharedPtr<FJsonValue>& Value : *List)
		{
			FString Text;
			if (Value.IsValid() && Value->TryGetString(Text))
			{
				Outfits.AddUnique(FName(*Text));
			}
		}
	}
	Wallet->RestoreItems(Items, Outfits, static_cast<float>(NumberOf(Root, TEXT("vest"))));
	Root.TryGetNumberField(TEXT("rested"), Wallet->RestedAt);
	FString Room;
	if (Root.TryGetStringField(TEXT("room"), Room))
	{
		Wallet->RoomPlace = FName(*Room);
		Wallet->RoomUntil = NumberOf(Root, TEXT("roomUntil"));
	}
	Wallet->KnownPerson = nullptr; // puts the vest on again
}
