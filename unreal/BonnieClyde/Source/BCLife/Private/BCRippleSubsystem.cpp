#include "BCRippleSubsystem.h"

#include "BCCsv.h"
#include "BCDataSubsystem.h"
#include "BCEventSubsystem.h"
#include "BCGameFramework.h"
#include "BCLifeData.h"
#include "BCLifeSubsystem.h"
#include "BCLifeTypes.h"
#include "BCRippleData.h"
#include "BCRippleStateComponent.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"
#include "HAL/PlatformTime.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCEconomyInterface.h"
#include "Interfaces/BCLawInterface.h"
#include "Interfaces/BCLifeInterface.h"
#include "Interfaces/BCMindInterface.h"
#include "Interfaces/BCMissionsInterface.h"
#include "Interfaces/BCRecordInterface.h"
#include "Interfaces/BCWordInterface.h"
#include "Policies/CondensedJsonPrintPolicy.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"
#include "UObject/SoftObjectPath.h"
#include <initializer_list>

namespace
{
	/** Nothing is repaired or refilled while a player is this near. Centimetres. */
	constexpr double WatchedRadius = 12000.0;
	/** A family is known by its door. */
	constexpr double DoorRadius = 12000.0;

	FName RippleLeaf(const FGameplayTag& Tag)
	{
		FString Before;
		FString Leaf;
		return Tag.ToString().Split(TEXT("."), &Before, &Leaf, ESearchCase::CaseSensitive, ESearchDir::FromEnd) ? FName(*Leaf) : NAME_None;
	}

	EBCRippleKind KindOf(FName Word)
	{
		static const FName Words[] = { FName(TEXT("none")), FName(TEXT("rob")), FName(TEXT("bank")), FName(TEXT("fire")), FName(TEXT("kill")), FName(TEXT("mug")), FName(TEXT("car")), FName(TEXT("sold")), FName(TEXT("gift")), FName(TEXT("books")), FName(TEXT("free")) };
		for (int32 Index = 1; Index < UE_ARRAY_COUNT(Words); ++Index)
		{
			if (Words[Index] == Word)
			{
				return static_cast<EBCRippleKind>(Index);
			}
		}
		return EBCRippleKind::None;
	}

	const TCHAR* StageWord(EBCRippleStage Stage)
	{
		static const TCHAR* const Words[] = { TEXT("fine"), TEXT("short"), TEXT("owing"), TEXT("gone"), TEXT("settled"), TEXT("bereaved"), TEXT("kin"), TEXT("lifted") };
		return Words[static_cast<int32>(Stage)];
	}

	using FValues = TArray<TSharedPtr<FJsonValue>>;

	TSharedPtr<FJsonValue> Figure(double Value)
	{
		return MakeShared<FJsonValueNumber>(Value);
	}

	/** The purse and the till, exact enough that nobody notices. */
	double Fine(double Value)
	{
		return FMath::RoundToDouble(Value * 1000.0) / 1000.0;
	}

	/** Entries are [id, number, number...], so that places and families may come and go in the data. */
	void WriteRow(FValues& Out, FName Id, std::initializer_list<double> Values)
	{
		FValues Row;
		Row.Add(MakeShared<FJsonValueString>(Id.ToString()));
		for (const double Number : Values)
		{
			Row.Add(Figure(Number));
		}
		Out.Add(MakeShared<FJsonValueArray>(Row));
	}

	void ReadRows(const FJsonObject& Json, const TCHAR* Field, int32 Length, TFunctionRef<void(FName, const TArray<double>&)> Visit)
	{
		const FValues* Rows = nullptr;
		if (!Json.TryGetArrayField(Field, Rows))
		{
			return;
		}
		for (const TSharedPtr<FJsonValue>& Entry : *Rows)
		{
			const FValues* Row = nullptr;
			if (!Entry.IsValid() || !Entry->TryGetArray(Row) || Row->Num() < Length + 1)
			{
				continue;
			}
			TArray<double> Values;
			for (int32 Index = 1; Index < Row->Num(); ++Index)
			{
				Values.Add((*Row)[Index]->AsNumber());
			}
			Visit(FName(*(*Row)[0]->AsString()), Values);
		}
	}

	double ReadOne(const FJsonObject& Json, const TCHAR* Field, double Otherwise)
	{
		double Value = 0.0;
		return Json.TryGetNumberField(Field, Value) ? Value : Otherwise;
	}

	FName ReadRippleId(const FJsonObject& Json, const TCHAR* Field)
	{
		FString Value;
		return Json.TryGetStringField(Field, Value) && !Value.IsEmpty() ? FName(*Value) : NAME_None;
	}
}

UBCRippleSubsystem::UBCRippleSubsystem() = default;
UBCRippleSubsystem::~UBCRippleSubsystem() = default;

bool UBCRippleSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UBCRippleSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UBCRippleSubsystem, STATGROUP_Tickables);
}

ABCGameState* UBCRippleSubsystem::Clock() const
{
	return GetWorld() ? GetWorld()->GetGameState<ABCGameState>() : nullptr;
}

// ---------------------------------------------------------------- beginning and end

void UBCRippleSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	// Before the game state is made, so that whoever looks for IBCRippleInterface when the world begins finds it.
	ABCGameState::RegisterService(TSoftClassPtr<UActorComponent>(FSoftObjectPath(TEXT("/Script/BCLife.BCRippleStateComponent"))));
}

void UBCRippleSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	StartUp();
}

void UBCRippleSubsystem::StartUp()
{
	UWorld* World = GetWorld();
	ABCGameState* State = Clock();
	// Without the residents and the record there is nobody for anything to happen to: test maps leave them out.
	IBCRecordInterface* Record = IBCRecordInterface::Get(this);
	if (bReady || !World || World->GetNetMode() == NM_Client || !State || !Record || !IBCLifeInterface::Get(this))
	{
		return;
	}
	UBCRippleStateComponent* Component = State->FindComponentByClass<UBCRippleStateComponent>();
	if (!Component)
	{
		Component = NewObject<UBCRippleStateComponent>(State, TEXT("Ripples"));
		Component->SetIsReplicated(true);
		State->AddInstanceComponent(Component);
		Component->RegisterComponent();
	}
	StateComponent = Component;
	Data = &Component->GetData();
	const FBCRippleBook& Book = Data->GetBook();
	if (Book.Places.IsEmpty())
	{
		return;
	}
	bReady = true;
	Web = MakeShared<FBCRippleWeb>();
	Web->Start(&Book, static_cast<uint32>(FMath::Rand()) + 1u);
	Where.Reset();
	const UBCDataSubsystem* Files = UBCDataSubsystem::Get(this);
	for (const FBCRipplePlace& Place : Book.Places)
	{
		const FBCLocation* Location = Files ? Files->FindLocation(Place.Id) : nullptr;
		Where.Add(Location ? Location->Position : FVector::ZeroVector);
	}
	Burnt.Init(false, Book.Places.Num());
	Shut.Init(false, Book.Places.Num());

	RecordHandle = Record->OnDeed().AddUObject(this, &UBCRippleSubsystem::OnRecord);
	Listen(TEXT("BC.Event.Robbery.Books"), &UBCRippleSubsystem::OnBooks);
	Listen(TEXT("BC.Event.Life.Died"), &UBCRippleSubsystem::OnResidentDied);
	Listen(TEXT("BC.Event.AI.Gift"), &UBCRippleSubsystem::OnGoods);
	Listen(TEXT("BC.Event.Economy.Gift"), &UBCRippleSubsystem::OnGoods);
	Listen(TEXT("BC.Event.Economy.Sold"), &UBCRippleSubsystem::OnGoods);
	Listen(TEXT("BC.Event.Economy.Bought"), &UBCRippleSubsystem::OnBought);
	Listen(TEXT("BC.Event.Vehicle.Stolen"), &UBCRippleSubsystem::OnCar);
	Listen(TEXT("BC.Event.Vehicle.Carjacked"), &UBCRippleSubsystem::OnCar);
	Listen(TEXT("BC.Event.Mission"), &UBCRippleSubsystem::OnMission);
	Publish();
}

void UBCRippleSubsystem::Listen(const TCHAR* Tag, void (UBCRippleSubsystem::*Function)(const FBCEvent&))
{
	UBCEventSubsystem* Events = UBCEventSubsystem::Get(this);
	const FGameplayTag Found = FGameplayTag::RequestGameplayTag(FName(Tag), false);
	if (!Events || !Found.IsValid())
	{
		UE_LOG(LogBCLife, Warning, TEXT("Ripples: no tag %s, its events are not noticed."), Tag);
		return;
	}
	FListener Listener;
	Listener.Tag = Found;
	Listener.Handle = Events->Listen(Found, FBCEventDelegate::FDelegate::CreateUObject(this, Function));
	Handles.Add(Listener);
}

void UBCRippleSubsystem::Deinitialize()
{
	if (UBCEventSubsystem* Events = GetWorld() ? GetWorld()->GetSubsystem<UBCEventSubsystem>() : nullptr)
	{
		for (const FListener& Listener : Handles)
		{
			Events->StopListening(Listener.Tag, Listener.Handle);
		}
	}
	Handles.Reset();
	if (IBCRecordInterface* Record = RecordHandle.IsValid() ? IBCRecordInterface::Get(this) : nullptr)
	{
		Record->OnDeed().Remove(RecordHandle);
	}
	RecordHandle.Reset();
	bReady = false;
	Data = nullptr;
	Web.Reset();
	Super::Deinitialize();
}

void UBCRippleSubsystem::Raise(const TCHAR* Tag, AActor* Instigator, const FVector& At, FName Name, float Amount) const
{
	UBCEventSubsystem* Events = UBCEventSubsystem::Get(this);
	const FGameplayTag Found = FGameplayTag::RequestGameplayTag(FName(Tag), false);
	if (Events && Found.IsValid())
	{
		Events->Broadcast(Found, Instigator, nullptr, At, Name, Amount);
	}
}

// ---------------------------------------------------------------- what was done

bool UBCRippleSubsystem::IsCrew(const AActor* Actor) const
{
	const UBCLifeSubsystem* Life = GetWorld() ? GetWorld()->GetSubsystem<UBCLifeSubsystem>() : nullptr;
	return Actor && Life && !Life->CastOf(Actor).IsNone();
}

int32 UBCRippleSubsystem::AreaAt(const FVector& At) const
{
	// The district of whatever is nearest: a robbed stranger, or a shop without a name of its own.
	const FBCRippleBook& Book = Data->GetBook();
	int32 Area = INDEX_NONE;
	double Best = TNumericLimits<double>::Max();
	for (int32 Index = 0; Index < Where.Num(); ++Index)
	{
		const double Distance = FVector::DistSquared2D(Where[Index], At);
		if (Distance < Best)
		{
			Best = Distance;
			Area = Book.Places[Index].Area;
		}
	}
	return Area;
}

float UBCRippleSubsystem::TakeOf(FName Place) const
{
	const int32 Index = bReady ? Data->GetBook().FindPlace(Place) : INDEX_NONE;
	return Index != INDEX_NONE ? static_cast<float>(Web->TakeOf(Index)) : 1.f;
}

bool UBCRippleSubsystem::NameVictim(const FVector& At, FString& OutName, FString& OutWork)
{
	if (!bReady)
	{
		return false;
	}
	const int32 House = Web->FindVictim(AreaAt(At), Web->NextId);
	if (House == INDEX_NONE)
	{
		return false;
	}
	OutName = Data->GetBook().Houses[House].Earner;
	OutWork = Data->GetBook().Houses[House].Job;
	return true;
}

void UBCRippleSubsystem::Act(FBCRippleAct& Deed, FName Place, const FVector& At)
{
	const ABCGameState* State = Clock();
	if (!bReady || !State)
	{
		return;
	}
	const FBCRippleBook& Book = Data->GetBook();
	Deed.Hour = FMath::FloorToInt32(State->GetTotalHours());
	Deed.Place = Place.IsNone() ? INDEX_NONE : Book.FindPlace(Place);
	if (Deed.Place != INDEX_NONE)
	{
		Deed.Area = Book.Places[Deed.Place].Area;
	}
	else
	{
		Deed.Area = AreaAt(At);
	}
	// Carried out in the next second, not here: whoever told us of the deed is still in the middle of writing it down.
	Web->Act(Deed);
}

void UBCRippleSubsystem::Report(const FBCRippleReport& What)
{
	FBCRippleAct Deed;
	Deed.Kind = KindOf(What.Kind);
	Deed.Cents = What.Cents;
	Deed.Item = What.Item;
	Deed.bOthers = What.bOthers;
	if (Deed.Kind == EBCRippleKind::Gift)
	{
		Give(What.Position, What.Place, What.Cents, What.Item);
	}
	else if (Deed.Kind != EBCRippleKind::None)
	{
		Act(Deed, What.Place, What.Position);
	}
}

void UBCRippleSubsystem::OnRecord(int32 Id, bool bNew)
{
	const IBCRecordInterface* Record = IBCRecordInterface::Get(this);
	const FBCDeedRecord* Found = Record ? Record->FindDeed(Id) : nullptr;
	if (!bReady || !Found || Found->Doers.IsEmpty())
	{
		return;
	}
	// A copy: what follows may make other modules write into the record.
	const FBCDeedRecord Deed = *Found;
	FBCRippleAct What;
	What.Cents = FMath::Abs(Deed.Cents);
	// The record is about the crew. Should others ever be written there, their deeds are not the players'.
	const UBCDataSubsystem* Files = UBCDataSubsystem::Get(this);
	What.bOthers = Files && !Files->GetCastIds().Contains(Deed.Doers[0]);
	switch (Deed.Deed)
	{
	case EBCDeed::Robbery:
	case EBCDeed::BankRobbery:
		What.Kind = Deed.Deed == EBCDeed::BankRobbery ? EBCRippleKind::Bank : EBCRippleKind::Rob;
		break;
	case EBCDeed::Mugging:
		// Cars arrive by an event of their own.
		What.Kind = Deed.Detail == TEXT("car_theft") ? EBCRippleKind::None : EBCRippleKind::Mug;
		break;
	case EBCDeed::HostageFreed:
		What.Kind = EBCRippleKind::Free;
		break;
	case EBCDeed::Kindness:
		if (bNew && Deed.Detail != TEXT("mortgages_burned") && !Deed.Place.IsNone() && Deed.Cents >= 100)
		{
			Give(Deed.Position, Deed.Place, Deed.Cents, NAME_None);
		}
		return;
	case EBCDeed::Murder:
	case EBCDeed::OfficerKilled:
	{
		// Residents have a successor of their own: OnResidentDied.
		int32& Before = Counted.FindOrAdd(Id);
		const int32 Dead = Deed.Victim.IsNone() ? FMath::Max(1, Deed.Dead.Num()) : 0;
		for (; Before < Dead; ++Before)
		{
			FBCRippleAct Killed;
			Killed.Kind = EBCRippleKind::Kill;
			Killed.bOthers = What.bOthers;
			// The name in the record decides who grieves. Officers are mourned by the county, and somebody whom others knew by name by those others.
			const FString Name = Deed.Dead.IsValidIndex(Before) ? Deed.Dead[Before] : FString();
			Killed.House = Data->GetBook().Houses.IndexOfByPredicate([&Name](const FBCRippleHouse& Item) { return !Name.IsEmpty() && Item.Earner == Name; });
			// One dead man, one name: a family grieves when it is theirs, and only once.
			Killed.bNamed = Deed.Deed == EBCDeed::OfficerKilled || Killed.House == INDEX_NONE || Web->Houses[Killed.House].bDied;
			Act(Killed, NAME_None, Deed.Position);
		}
		return;
	}
	default:
		return;
	}
	if (bNew && What.Kind != EBCRippleKind::None)
	{
		// Where people have learned to be careful, somebody has written down the numbers.
		const int32 Area = AreaAt(Deed.Position);
		if (What.Kind == EBCRippleKind::Bank && What.Cents >= 30000 && Web->Areas.IsValidIndex(Area) && Web->Areas[Area].bCareful && !What.bOthers)
		{
			for (const FName Doer : Deed.Doers)
			{
				Numbered.Add(FBCNumberedNotes{ Doer, Id, FMath::FloorToInt32(Deed.Hours) });
			}
		}
		Act(What, Deed.Place, Deed.Position);
	}
}

void UBCRippleSubsystem::OnBooks(const FBCEvent& Event)
{
	FBCRippleAct Deed;
	Deed.Kind = EBCRippleKind::Books;
	Act(Deed, Event.Name, Event.Position);
}

void UBCRippleSubsystem::OnBought(const FBCEvent& Event)
{
	// Small change has no number anybody would copy out.
	const UBCLifeSubsystem* Life = GetWorld()->GetSubsystem<UBCLifeSubsystem>();
	IBCWordInterface* Word = IBCWordInterface::Get(this);
	const FName Who = Life ? Life->CastOf(Event.Instigator) : NAME_None;
	if (!bReady || !Word || Who.IsNone() || Event.Amount < 300.f || LastHour - LastNoteFound < 36)
	{
		return;
	}
	Numbered.RemoveAll([this](const FBCNumberedNotes& Item) { return LastHour - Item.Hour > 240; });
	const FBCNumberedNotes* Note = Numbered.FindByPredicate([Who](const FBCNumberedNotes& Item) { return Item.Doer == Who; });
	if (!Note || FBCRippleWeb::Hash(Web->Seed, static_cast<uint32>(Note->Deed * 101 + LastHour)) % 7u != 0u)
	{
		return;
	}
	LastNoteFound = LastHour;
	// A shopkeeper with a list, and nothing else: which bank, and that somebody bought something here. No name, no face.
	FBCWordNote Found;
	Found.Kind = EBCWordKind::Sighting;
	Found.Crime = TEXT("bank_robbery");
	Found.Position = Event.Position;
	Found.Hours = static_cast<float>(LastHour);
	Found.Who = TEXT("a shopkeeper with the bank's list");
	Found.Stars = 1.f;
	Found.Trust = 80;
	Found.Truth.Add(Who);
	Found.Deed = Note->Deed;
	Word->Learn(Found, Word->OfficeAt(Event.Position), EBCWordChannel::Call);
}

void UBCRippleSubsystem::OnResidentDied(const FBCEvent& Event)
{
	const ABCGameState* State = Clock();
	const UBCLifeSubsystem* Life = GetWorld()->GetSubsystem<UBCLifeSubsystem>();
	const FBCResidentState* Dead = bReady && State && Life ? Life->Find(Event.Name) : nullptr;
	if (!Dead)
	{
		return;
	}
	const FBCRippleBook& Book = Data->GetBook();
	const FName Work = Dead->Data->Life.Work.GetId();
	FBCRippleAct Deed;
	Deed.Kind = EBCRippleKind::Kill;
	Deed.bNamed = true;
	Deed.bKeeper = true;
	if (IsCrew(Event.Instigator))
	{
		Act(Deed, Work, Event.Position);
	}
	// Everybody finds a successor, whoever did it. The fewer are left, the sooner.
	const int32 WorkPlace = Book.FindPlace(Work);
	const int32 Area = WorkPlace != INDEX_NONE ? Book.Places[WorkPlace].Area : Deed.Area;
	const int32 Now = FMath::FloorToInt32(State->GetTotalHours());
	int32 Left = 0;
	for (const TSharedPtr<FBCResidentState>& Entry : Life->GetPeople())
	{
		const int32 Place = Book.FindPlace(Entry->Data->Life.Work.GetId());
		if (Place != INDEX_NONE && Book.Places[Place].Area == Area)
		{
			const FBCRippleStand* Stand = Web->FindStand(Entry->Data->Id);
			Left += Entry->IsAlive() || (Stand && Stand->Due <= Now && Entry->Data->Id != Event.Name) ? 1 : 0;
		}
	}
	Web->Died(Event.Name, Now, Area, Left);
	Publish();
}

void UBCRippleSubsystem::OnGoods(const FBCEvent& Event)
{
	FName Item;
	FBCItemInfo Info;
	const IBCEconomyInterface* Economy = IBCEconomyInterface::Get(this);
	if (Economy && !Event.Name.IsNone() && Economy->GetItemInfo(Event.Name, Info))
	{
		Item = Info.Kind == EBCItemKind::Weapon ? FName(TEXT("gun")) : Info.Kind == EBCItemKind::Wear ? FName(TEXT("wear")) : Info.Kind == EBCItemKind::Food ? FName(TEXT("food")) : NAME_None;
	}
	if (RippleLeaf(Event.Id) == TEXT("Gift"))
	{
		if (IsCrew(Event.Instigator))
		{
			Give(Event.Position.IsZero() && Event.Target ? Event.Target->GetActorLocation() : Event.Position, NAME_None, FMath::RoundToInt32(Event.Amount), Item);
		}
	}
	else if (Item == TEXT("gun"))
	{
		FBCRippleAct Deed;
		Deed.Kind = EBCRippleKind::Sold;
		Deed.Item = Item;
		Act(Deed, NAME_None, Event.Position);
	}
}

void UBCRippleSubsystem::Give(const FVector& At, FName Place, int32 Cents, FName Item)
{
	// The same gift is told by an event and by the record.
	const double Seconds = GetWorld()->GetTimeSeconds();
	if (!bReady || Seconds - LastGift < 1.0)
	{
		return;
	}
	LastGift = Seconds;
	FBCRippleAct Deed;
	Deed.Kind = EBCRippleKind::Gift;
	Deed.Cents = Cents;
	Deed.Item = Item;
	// The family at whose door it happened, else whoever in the district needs it most.
	const UBCDataSubsystem* Files = UBCDataSubsystem::Get(this);
	double Best = FMath::Square(DoorRadius);
	const TArray<FBCRippleHouse>& Families = Data->GetBook().Houses;
	for (int32 Index = 0; Index < Families.Num(); ++Index)
	{
		const FBCLocation* Home = Files ? Files->FindLocation(Families[Index].Home) : nullptr;
		const double Distance = Home ? FVector::DistSquared2D(Home->Position, At) : Best;
		if (Distance < Best && Web->Houses[Index].Stage != EBCRippleStage::Bereaved)
		{
			Best = Distance;
			Deed.House = Index;
		}
	}
	Act(Deed, Place, At);
}

void UBCRippleSubsystem::OnCar(const FBCEvent& Event)
{
	if (!IsCrew(Event.Instigator) || (RippleLeaf(Event.Id) == TEXT("Stolen") && Event.Name == TEXT("police")))
	{
		return;
	}
	FBCRippleAct Deed;
	Deed.Kind = EBCRippleKind::Car;
	Act(Deed, NAME_None, Event.Position.IsZero() && Event.Target ? Event.Target->GetActorLocation() : Event.Position);
}

void UBCRippleSubsystem::OnMission(const FBCEvent& Event)
{
	const int32 Return = bReady ? Data->GetBook().Returns.IndexOfByPredicate([&Event](const FBCRippleReturn& Item) { return Item.Scene == Event.Name; }) : INDEX_NONE;
	if (Return == INDEX_NONE)
	{
		return;
	}
	const FName Leaf = RippleLeaf(Event.Id);
	if (Leaf == TEXT("Started"))
	{
		Playing = Return;
		bSeen = false;
	}
	else if (Leaf == TEXT("Stage") && Event.Amount >= 2.f)
	{
		// They have walked up and heard what it is about.
		bSeen = true;
	}
	else if (Leaf == TEXT("Ended"))
	{
		IBCMissionsInterface* Missions = IBCMissionsInterface::Get(this);
		const auto Take = [Missions](const TCHAR* Flag)
		{
			const bool bSet = Missions && !Missions->GetFlag(FName(Flag)).IsEmpty();
			if (bSet)
			{
				Missions->SetFlag(FName(Flag), FString());
			}
			return bSet;
		};
		const bool bMended = Take(TEXT("rip_mend"));
		const bool bWorse = Take(TEXT("rip_worse"));
		const bool bTold = Take(TEXT("rip_told"));
		const bool bMet = Event.Amount > 0.f || bSeen;
		const FName Id = Data->GetBook().Returns[Return].Id;
		Playing = INDEX_NONE;
		Web->Returned(Return, FMath::FloorToInt32(Clock()->GetTotalHours()), bMet, bMended, bWorse);
		CarryOut();
		if (bMet)
		{
			Raise(TEXT("BC.Event.Ripple.Met"), Event.Instigator, Event.Position, Id, 0.f);
		}
		if (bTold)
		{
			Raise(TEXT("BC.Event.Ripple.Told"), Event.Instigator, Event.Position, Id, 0.f);
		}
		Publish();
	}
}

// ---------------------------------------------------------------- the clock

void UBCRippleSubsystem::Tick(float DeltaTime)
{
	CSV_SCOPED_TIMING_STAT(BC, Ripples);
	Super::Tick(DeltaTime);
	SecondsLeft -= DeltaTime;
	if (SecondsLeft > 0.f || !GetWorld() || GetWorld()->GetNetMode() == NM_Client)
	{
		return;
	}
	SecondsLeft = 1.f;
	if (!bReady)
	{
		StartUp();
		return;
	}
	const ABCGameState* State = Clock();
	const UBCLifeSubsystem* Life = GetWorld()->GetSubsystem<UBCLifeSubsystem>();
	if (!State || !Life)
	{
		return;
	}
	// Minutes somebody really played: sleeping for a week does not bring four strangers to the door.
	Web->Play += Life->GetPlayers().Num() > 0 ? 1.0 / 60.0 : 0.0;
	const int32 Now = FMath::FloorToInt32(State->GetTotalHours());
	CarryOut();
	VoiceIn -= Life->GetPlayers().Num() > 0 ? 1.f : 0.f;
	if (VoiceIn <= 0.f)
	{
		Speak();
	}
	if (Now != LastHour)
	{
		StepHours(Now);
	}
}

void UBCRippleSubsystem::StepHours(int32 Now)
{
	const int32 Before = LastHour;
	LastHour = Now;
	if (Before >= 0 && Now > Before)
	{
		// The next four in the morning after Before, and every one up to now.
		int32 Days = 0;
		for (int32 Hour = Before + 1 + (28 - (Before + 1) % 24) % 24; Hour <= Now && Days < 400; Hour += 24, ++Days)
		{
			Web->Day(Hour);
		}
	}
	KeepFloors(Now);
	if (Playing == INDEX_NONE)
	{
		Web->Choose(Now, [this](int32 Return) { return MetresTo(Return); });
	}
	// What had to wait goes first.
	TArray<FBCRippleOrder> Again = MoveTemp(Web->Waiting);
	Web->Waiting.Reset();
	for (const FBCRippleOrder& Order : Again)
	{
		if (!Do(Order))
		{
			Web->Waiting.Add(Order);
		}
	}
	CarryOut();
	Publish();
	if (StateComponent.IsValid() && Web->Stands.ContainsByPredicate([Before, Now](const FBCRippleStand& Stand) { return Stand.Due > Before && Stand.Due <= Now; }))
	{
		StateComponent->AnnounceArrival();
	}
}

void UBCRippleSubsystem::Speak()
{
	// Nobody there, or nothing to say: soon again.
	VoiceIn = 12.f;
	const UBCLifeSubsystem* Life = GetWorld()->GetSubsystem<UBCLifeSubsystem>();
	const TArray<FBCLifePlayer>& Players = Life->GetPlayers();
	if (LastHour < 0 || Players.IsEmpty())
	{
		return;
	}
	const FBCLifePlayer& Ear = Players[EarTurn++ % Players.Num()];
	const int32 Area = AreaAt(Ear.Position);
	const EBCRippleMood Mood = Area != INDEX_NONE ? Web->MoodOf(Area, LastHour) : EBCRippleMood::None;
	static const FName Words[] = { FName(TEXT("fear")), FName(TEXT("need")), FName(TEXT("blood")), FName(TEXT("care")), FName(TEXT("glad")), FName() };
	const TArray<FString>* Lines = Data->FindVoices(Words[static_cast<int32>(Mood)]);
	if (!Lines || Lines->IsEmpty() || Ear.Heat >= 1.f)
	{
		return;
	}
	for (const TSharedPtr<FBCResidentState>& Entry : Life->GetPeople())
	{
		const double Distance = FVector::DistSquared(Entry->Position, Ear.Position);
		if (Entry->IsAlive() && Entry->Body.IsValid() && Entry->Mode == EBCBodyMode::Busy && Entry->BorrowedBy.IsNone() && Distance > FMath::Square(250.0) && Distance < FMath::Square(1300.0))
		{
			// Round the list, from a different place in every world, so that nothing is heard twice before all of it was heard once.
			const uint32 Turn = FBCRippleWeb::Hash(Web->Seed, static_cast<uint32>(Mood)) % 97u + static_cast<uint32>(Spoken);
			Life->SayAloud(*Entry, (*Lines)[static_cast<int32>(Turn % static_cast<uint32>(Lines->Num()))]);
			++Spoken;
			VoiceIn = 300.f + static_cast<float>(FBCRippleWeb::Hash(Web->Seed, static_cast<uint32>(Spoken)) % 240u);
			return;
		}
	}
}

double UBCRippleSubsystem::MetresTo(int32 Return) const
{
	const UBCDataSubsystem* Files = UBCDataSubsystem::Get(this);
	const UBCLifeSubsystem* Life = GetWorld()->GetSubsystem<UBCLifeSubsystem>();
	double Best = 1.0e9;
	for (const FName Id : Data->GetBook().Returns[Return].Near)
	{
		const FBCLocation* Location = Files ? Files->FindLocation(Id) : nullptr;
		if (!Location || !Life)
		{
			continue;
		}
		for (const FBCLifePlayer& Player : Life->GetPlayers())
		{
			Best = FMath::Min(Best, FVector::Dist2D(Location->Position, Player.Position) / 100.0);
		}
	}
	return Best;
}

void UBCRippleSubsystem::KeepFloors(int32 Now)
{
	const IBCLifeInterface* Life = IBCLifeInterface::Get(this);
	const IBCEconomyInterface* Economy = IBCEconomyInterface::Get(this);
	const IBCMissionsInterface* Missions = IBCMissionsInterface::Get(this);
	if (!Life)
	{
		return;
	}
	const FBCRippleBook& Book = Data->GetBook();
	TMap<FName, float> Emptied;
	if (Economy)
	{
		for (const FBCPlaceNote& Note : Economy->GetPlaceNotes())
		{
			Emptied.Add(Note.Place, Note.ClosedUntil);
		}
	}
	TArray<FBCRippleView> View;
	View.SetNum(Book.Places.Num());
	for (int32 Index = 0; Index < Book.Places.Num(); ++Index)
	{
		const FName Id = Book.Places[Index].Id;
		FBCPlaceState Place;
		Life->GetPlaceState(Id, Place);
		const bool bHeld = Missions && Missions->HoldsPlace(Id);
		View[Index].bShut = !bHeld && (Place.bShut || Place.bBoarded || Place.bBurnt);
		View[Index].Price = Place.PricePercent;
		if (const float* Until = Emptied.Find(Id))
		{
			View[Index].Full = *Until;
		}
		if (Place.bBurnt && !Burnt[Index])
		{
			FBCRippleAct Fire;
			Fire.Kind = EBCRippleKind::Fire;
			Fire.Place = Index;
			Fire.Area = Book.Places[Index].Area;
			Fire.Hour = Now;
			Web->Act(Fire);
		}
		Burnt[Index] = Place.bBurnt;
		Shut[Index] = View[Index].bShut;
	}
	Web->Floors(Now, View);
}

// ---------------------------------------------------------------- what comes of it

bool UBCRippleSubsystem::IsBusy(FName Place) const
{
	const UBCLifeSubsystem* Life = GetWorld()->GetSubsystem<UBCLifeSubsystem>();
	const IBCMissionsInterface* Missions = IBCMissionsInterface::Get(this);
	const IBCEconomyInterface* Economy = IBCEconomyInterface::Get(this);
	const UBCDataSubsystem* Files = UBCDataSubsystem::Get(this);
	const FBCLocation* Location = Files ? Files->FindLocation(Place) : nullptr;
	return (Missions && Missions->HoldsPlace(Place)) || (Life && Location && Life->GetPlayers().ContainsByPredicate([Location](const FBCLifePlayer& Player) { return FVector::DistSquared2D(Player.Position, Location->Position) < FMath::Square(WatchedRadius); }))
		|| (Economy && Economy->GetRobberies().ContainsByPredicate([Place](const FBCRobberyView& Robbery) { return Robbery.Place == Place; }));
}

void UBCRippleSubsystem::CarryOut()
{
	// Moved out first: an order may lead to an event, and that to another order.
	for (int32 Round = 0; Round < 4 && Web->Orders.Num() > 0; ++Round)
	{
		const TArray<FBCRippleOrder> Orders = MoveTemp(Web->Orders);
		Web->Orders.Reset();
		for (const FBCRippleOrder& Order : Orders)
		{
			// The same thing is asked for every hour until it is done: it waits once.
			if (!Do(Order) && !Web->Waiting.ContainsByPredicate([&Order](const FBCRippleOrder& Old) { return Old.What == Order.What && Old.Index == Order.Index; }))
			{
				Web->Waiting.Add(Order);
			}
		}
	}
}

FName UBCRippleSubsystem::PaperOf(int32 Area) const
{
	const FBCRippleBook& Book = Data->GetBook();
	return Book.Areas.IsValidIndex(Area) && Book.Areas[Area].Places.Num() > 0 ? BCLife::PaperTownAt(this, Where[Book.Areas[Area].Places[0]]) : NAME_None;
}

bool UBCRippleSubsystem::Do(const FBCRippleOrder& Order)
{
	const FBCRippleBook& Book = Data->GetBook();
	IBCLifeInterface* Life = IBCLifeInterface::Get(this);
	IBCEconomyInterface* Economy = IBCEconomyInterface::Get(this);
	IBCMissionsInterface* Missions = IBCMissionsInterface::Get(this);
	if (!Life)
	{
		return true;
	}
	switch (Order.What)
	{
	case FBCRippleOrder::EWhat::House:
		Raise(TEXT("BC.Event.Ripple.House"), nullptr, FVector::ZeroVector, Book.Houses[Order.Index].Id, static_cast<float>(Order.Value));
		break;
	case FBCRippleOrder::EWhat::Owner:
	case FBCRippleOrder::EWhat::Restore:
		if (IsBusy(Book.Places[Order.Index].Id))
		{
			return false;
		}
		if (Shut[Order.Index])
		{
			Life->RestorePlace(Book.Places[Order.Index].Id);
		}
		if (Order.What == FBCRippleOrder::EWhat::Owner)
		{
			const FName Shop = Book.Places[Order.Index].Id;
			Heirs.Remove(Shop);
			IBCMindInterface* Minds = Book.Places[Order.Index].Keeper.IsNone() ? IBCMindInterface::Get(this) : nullptr;
			const FName Heir = Minds ? Minds->FindHeir(Shop) : NAME_None;
			FBCMindView Buyer;
			if (!Heir.IsNone() && Minds->GetMind(Heir, Buyer))
			{
				// Somebody from here had been saving for it. No need to invent anybody.
				Heirs.Add(Shop, Buyer.Name);
				Minds->TakePlace(Shop, Heir);
			}
			PrintOwner(Order.Index);
			Raise(TEXT("BC.Event.Ripple.Owner"), nullptr, Where[Order.Index], Book.Places[Order.Index].Id, static_cast<float>(Order.Value));
		}
		break;
	case FBCRippleOrder::EWhat::Refill:
		if (IsBusy(Book.Places[Order.Index].Id))
		{
			return false;
		}
		if (Shut[Order.Index])
		{
			Life->RestorePlace(Book.Places[Order.Index].Id);
		}
		if (Economy)
		{
			Economy->ResetRobbery(Book.Places[Order.Index].Id);
		}
		break;
	case FBCRippleOrder::EWhat::Guards:
		if (Order.Value > 0)
		{
			// The three that have most to lose club together. They cannot pay for longer.
			TArray<int32> Rich = Book.Areas[Order.Index].Places;
			Rich.Sort([&Book](int32 A, int32 B) { return Book.Places[A].Value > Book.Places[B].Value; });
			for (int32 Index = 0; Index < FMath::Min(3, Rich.Num()); ++Index)
			{
				Life->GuardPlace(Book.Places[Rich[Index]].Id, 120.f);
			}
		}
		break;
	case FBCRippleOrder::EWhat::Relief:
		for (const int32 Index : Book.Areas[Order.Index].Needs[static_cast<int32>(EBCRippleNeed::Food)])
		{
			// One counter where a hungry district can afford to eat.
			if (Book.Places[Index].Area == Order.Index)
			{
				Life->SetPriceFactor(Book.Places[Index].Id, Order.Value > 0 ? 0.85f : 1.f, TEXT("relief"));
				break;
			}
		}
		break;
	case FBCRippleOrder::EWhat::News:
	{
		const FBCRippleSituation& Situation = Book.Situations[Order.Index];
		Life->PublishStory(Situation.Headline, Situation.Body, PaperOf(Situation.When.Index), 28);
		break;
	}
	case FBCRippleOrder::EWhat::Raise:
	case FBCRippleOrder::EWhat::Drop:
	{
		const bool bRaise = Order.What == FBCRippleOrder::EWhat::Raise;
		if (Missions)
		{
			Missions->SetFlag(Book.Returns[Order.Index].Flag, bRaise ? FString(TEXT("true")) : FString());
		}
		Raise(TEXT("BC.Event.Ripple.Chosen"), nullptr, FVector::ZeroVector, Book.Returns[Order.Index].Id, bRaise ? 1.f : 0.f);
		break;
	}
	default:
		break;
	}
	return true;
}

void UBCRippleSubsystem::PrintOwner(int32 Place)
{
	// At most one such notice in four days: the paper has other things to print.
	IBCLifeInterface* Life = IBCLifeInterface::Get(this);
	const FName Id = Data->GetBook().Places[Place].Id;
	const FString Shop = BCLife::PlaceName(this, Id);
	if (!Life || !StateComponent.IsValid() || Shop.IsEmpty() || LastHour - LastPrintedOwner < 96)
	{
		return;
	}
	Publish();
	FString Name;
	if (StateComponent->GetNewOwner(Id, Name) > 0)
	{
		LastPrintedOwner = LastHour;
		Life->PublishStory(FString::Printf(TEXT("%s CHANGES HANDS"), *Shop.ToUpper()), FString::Printf(TEXT("%s has taken over %s and will keep the usual hours. The new owner hopes that the old customers will come back."), *Name, *BCLife::PlaceText(this, Id)), PaperOf(Data->GetBook().Places[Place].Area), 24);
	}
}

void UBCRippleSubsystem::Publish()
{
	UBCRippleStateComponent* Component = StateComponent.Get();
	if (!Component || !Web.IsValid())
	{
		return;
	}
	const FBCRippleBook& Book = Data->GetBook();
	TArray<FBCRippleStandState> Stands;
	for (const FBCRippleStand& Stand : Web->Stands)
	{
		FBCRippleStandState& Added = Stands.AddDefaulted_GetRef();
		Added.Resident = Stand.Who;
		Added.Generation = static_cast<uint8>(FMath::Clamp(Stand.Generation, 1, 255));
		Added.Due = Stand.Due;
	}
	Component->SetPeople(Stands, Web->Seed);
	TArray<FBCRippleOwnerState> Owners;
	for (int32 Index = 0; Index < Web->Places.Num(); ++Index)
	{
		if (Web->Places[Index].Owner > 0)
		{
			FBCRippleOwnerState& Added = Owners.AddDefaulted_GetRef();
			Added.Place = Book.Places[Index].Id;
			Added.Count = static_cast<uint8>(FMath::Clamp(Web->Places[Index].Owner, 1, 255));
			Added.Heir = Heirs.FindRef(Added.Place);
		}
	}
	Component->SetOwners(Owners);
	TArray<FBCRippleMoodState> Moods;
	for (int32 Index = 0; Index < Web->Areas.Num(); ++Index)
	{
		const auto Tenths = [](double Value) { return static_cast<uint8>(FMath::Clamp(FMath::RoundToInt32(Value * 10.0), 0, 10)); };
		FBCRippleMoodState& Added = Moods.AddDefaulted_GetRef();
		Added.Fear = Tenths(Web->Areas[Index].Fear);
		Added.Blood = Tenths(Web->Areas[Index].Blood);
		Added.Care = Tenths(Web->Areas[Index].Care);
		Added.Talk = static_cast<uint8>(Web->MoodOf(Index, FMath::Max(0, LastHour)));
	}
	Component->SetMoods(Moods);
	TArray<int32> Order;
	for (int32 Index = 0; Index < Web->Used.Num(); ++Index)
	{
		if (Web->Used[Index] != INDEX_NONE)
		{
			Order.Add(Index);
		}
	}
	const TArray<int32>& Used = Web->Used;
	Order.Sort([&Used](int32 A, int32 B) { return Used[A] != Used[B] ? Used[A] < Used[B] : A < B; });
	TArray<FName> Met;
	for (const int32 Index : Order)
	{
		Met.Add(Book.Returns[Index].Id);
	}
	Component->SetMet(Met);
}

// ---------------------------------------------------------------- saving

FString UBCRippleSubsystem::WriteSave() const
{
	if (!bReady)
	{
		return FString();
	}
	const FBCRippleBook& Book = Data->GetBook();
	const FBCRippleWeb& W = *Web;
	const TSharedRef<FJsonObject> Root = MakeShared<FJsonObject>();
	Root->SetNumberField(TEXT("seed"), W.Seed);
	Root->SetNumberField(TEXT("next"), W.NextId);
	Root->SetNumberField(TEXT("hour"), LastHour);
	// Steps of five minutes: with every second in it, all of this would be sent to every guest again and again.
	Root->SetNumberField(TEXT("play"), FMath::FloorToDouble(W.Play / 5.0) * 5.0);
	Root->SetNumberField(TEXT("at"), Fine(W.NextAt));
	Root->SetNumberField(TEXT("printed"), LastPrintedOwner);
	Root->SetNumberField(TEXT("cause"), W.LastCause);
	Root->SetStringField(TEXT("kind"), W.LastKind.ToString());
	Root->SetStringField(TEXT("tone"), W.LastTone.ToString());
	if (W.Pending != INDEX_NONE)
	{
		Root->SetStringField(TEXT("pending"), Book.Returns[W.Pending].Id.ToString());
		Root->SetNumberField(TEXT("since"), W.PendingSince);
		Root->SetNumberField(TEXT("why"), W.PendingCause);
	}
	// Only what is not as it always was.
	FValues Places;
	for (int32 Index = 0; Index < W.Places.Num(); ++Index)
	{
		const FBCRippleWeb::FPlaceState& S = W.Places[Index];
		if (S.Cash < 0.999 || S.Owner > 0 || S.Due > 0 || S.Cause > 0 || S.Hit > 0 || S.Refill > 0 || S.Care > 0.01)
		{
			WriteRow(Places, Book.Places[Index].Id, { Fine(S.Cash), static_cast<double>(S.Owner), static_cast<double>(S.Low), static_cast<double>(S.Due), static_cast<double>(S.Cause), static_cast<double>(S.Hit), static_cast<double>(S.Refill), Fine(S.Care) });
		}
	}
	Root->SetArrayField(TEXT("places"), Places);
	FValues Houses;
	for (int32 Index = 0; Index < W.Houses.Num(); ++Index)
	{
		const FBCRippleWeb::FHouseState& S = W.Houses[Index];
		if (S.Stage != EBCRippleStage::Fine || S.bDied || S.Cause > 0 || FMath::Abs(S.Purse - 1.0) > 0.001)
		{
			WriteRow(Houses, Book.Houses[Index].Id, { Fine(S.Purse), static_cast<double>(S.Stage), static_cast<double>(S.Since), static_cast<double>(S.Cause), static_cast<double>(S.Due), S.bDied ? 1.0 : 0.0 });
		}
	}
	Root->SetArrayField(TEXT("houses"), Houses);
	FValues Traces;
	for (int32 Index = 0; Index < W.Traces.Num(); ++Index)
	{
		if (W.Traces[Index].Cause > 0)
		{
			WriteRow(Traces, Book.Traces[Index].Id, { static_cast<double>(W.Traces[Index].Cause), static_cast<double>(W.Traces[Index].Since) });
		}
	}
	Root->SetArrayField(TEXT("traces"), Traces);
	FValues Areas;
	for (int32 Index = 0; Index < W.Areas.Num(); ++Index)
	{
		const FBCRippleWeb::FAreaState& S = W.Areas[Index];
		WriteRow(Areas, Book.Areas[Index].Id, { Fine(S.Fear), S.bPeak ? 1.0 : 0.0, S.bNeed ? 1.0 : 0.0, static_cast<double>(S.Robberies), Fine(S.Blood), Fine(S.Care), S.bBloody ? 1.0 : 0.0, S.bCareful ? 1.0 : 0.0,
			static_cast<double>(S.By[0]), static_cast<double>(S.By[1]), static_cast<double>(S.By[2]), static_cast<double>(S.By[3]) });
	}
	Root->SetArrayField(TEXT("areas"), Areas);
	FValues Printed;
	for (int32 Index = 0; Index < W.Printed.Num(); ++Index)
	{
		if (W.Printed[Index] >= 0)
		{
			WriteRow(Printed, Book.Situations[Index].Id, { static_cast<double>(W.Printed[Index]) });
		}
	}
	Root->SetArrayField(TEXT("news"), Printed);
	FValues Used;
	for (int32 Index = 0; Index < W.Used.Num(); ++Index)
	{
		if (W.Used[Index] != INDEX_NONE)
		{
			WriteRow(Used, Book.Returns[Index].Id, { static_cast<double>(W.Used[Index]) });
		}
	}
	Root->SetArrayField(TEXT("met"), Used);
	FValues Stands;
	for (const FBCRippleStand& Stand : W.Stands)
	{
		WriteRow(Stands, Stand.Who, { static_cast<double>(Stand.Area), static_cast<double>(Stand.Generation), static_cast<double>(Stand.Due) });
	}
	Root->SetArrayField(TEXT("stands"), Stands);
	TArray<int32> Ids;
	for (const TPair<int32, FBCRippleCause>& Pair : W.Causes)
	{
		Ids.Add(Pair.Key);
	}
	Ids.Sort();
	FValues Causes;
	for (const int32 Id : Ids)
	{
		const FBCRippleCause& S = W.Causes[Id];
		WriteRow(Causes, Book.Places.IsValidIndex(S.Place) ? Book.Places[S.Place].Id : NAME_None, { static_cast<double>(Id), static_cast<double>(S.Hour), static_cast<double>(S.Kind), static_cast<double>(S.Area) });
	}
	Root->SetArrayField(TEXT("causes"), Causes);
	FValues Later;
	for (const FBCRippleOrder& Order : Web->Waiting)
	{
		if (Book.Places.IsValidIndex(Order.Index))
		{
			WriteRow(Later, Book.Places[Order.Index].Id, { static_cast<double>(Order.What), static_cast<double>(Order.Value) });
		}
	}
	Root->SetArrayField(TEXT("waiting"), Later);
	FValues Notes;
	for (const FBCNumberedNotes& Item : Numbered)
	{
		WriteRow(Notes, Item.Doer, { static_cast<double>(Item.Deed), static_cast<double>(Item.Hour) });
	}
	Root->SetArrayField(TEXT("notes"), Notes);
	Root->SetNumberField(TEXT("spoken"), Spoken);
	const TSharedRef<FJsonObject> Buyers = MakeShared<FJsonObject>();
	for (const FBCRipplePlace& Place : Book.Places)
	{
		if (const FString* Heir = Heirs.Find(Place.Id))
		{
			Buyers->SetStringField(Place.Id.ToString(), *Heir);
		}
	}
	Root->SetObjectField(TEXT("heirs"), Buyers);

	FString Out;
	const TSharedRef<TJsonWriter<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>> Writer = TJsonWriterFactory<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>::Create(&Out);
	FJsonSerializer::Serialize(Root, Writer);
	return Out;
}

void UBCRippleSubsystem::ReadSave(const FString& Text, int32 Version)
{
	StartUp();
	TSharedPtr<FJsonObject> Root;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Text);
	if (!bReady || Text.IsEmpty() || !FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
	{
		return;
	}
	const FBCRippleBook& Book = Data->GetBook();
	FBCRippleWeb& W = *Web;
	const auto ReturnBy = [&Book](FName Id) { return Book.Returns.IndexOfByPredicate([Id](const FBCRippleReturn& Item) { return Item.Id == Id; }); };
	const auto AreaOf = [&Book](double Number) { const int32 Index = FMath::RoundToInt32(Number); return Book.Areas.IsValidIndex(Index) ? Index : INDEX_NONE; };
	const auto Int = [](double Number) { return FMath::RoundToInt32(Number); };

	W.Start(&Book, static_cast<uint32>(ReadOne(*Root, TEXT("seed"), 1.0)));
	W.NextId = FMath::Max(1, Int(ReadOne(*Root, TEXT("next"), 1.0)));
	W.Play = ReadOne(*Root, TEXT("play"), 0.0);
	W.NextAt = ReadOne(*Root, TEXT("at"), W.NextAt);
	W.LastCause = Int(ReadOne(*Root, TEXT("cause"), 0.0));
	W.LastKind = ReadRippleId(*Root, TEXT("kind"));
	W.LastTone = ReadRippleId(*Root, TEXT("tone"));
	LastPrintedOwner = Int(ReadOne(*Root, TEXT("printed"), -1000.0));
	LastHour = Int(ReadOne(*Root, TEXT("hour"), -1.0));
	ReadRows(*Root, TEXT("places"), 7, [&](FName Id, const TArray<double>& N)
	{
		const int32 Index = Book.FindPlace(Id);
		if (Index != INDEX_NONE)
		{
			FBCRippleWeb::FPlaceState& S = W.Places[Index];
			S.Cash = FMath::Clamp(N[0], 0.0, 1.0);
			S.Owner = Int(N[1]);
			S.Low = Int(N[2]);
			S.Due = Int(N[3]);
			S.Cause = Int(N[4]);
			S.Hit = Int(N[5]);
			S.Refill = Int(N[6]);
			S.Care = N.Num() > 7 ? FMath::Clamp(N[7], 0.0, 1.0) : 0.0;
		}
	});
	ReadRows(*Root, TEXT("houses"), 5, [&](FName Id, const TArray<double>& N)
	{
		const int32 Index = Book.Houses.IndexOfByPredicate([Id](const FBCRippleHouse& Item) { return Item.Id == Id; });
		if (Index != INDEX_NONE)
		{
			FBCRippleWeb::FHouseState& S = W.Houses[Index];
			S.Purse = FMath::Clamp(N[0], 0.0, 1.6);
			S.Stage = static_cast<EBCRippleStage>(FMath::Clamp(Int(N[1]), 0, static_cast<int32>(EBCRippleStage::Lifted)));
			S.Since = Int(N[2]);
			S.Cause = Int(N[3]);
			S.Due = Int(N[4]);
			S.bDied = N.Num() > 5 && N[5] > 0.5;
		}
	});
	ReadRows(*Root, TEXT("traces"), 2, [&](FName Id, const TArray<double>& N)
	{
		const int32 Index = Book.Traces.IndexOfByPredicate([Id](const FBCRippleTrace& Item) { return Item.Id == Id; });
		if (Index != INDEX_NONE)
		{
			W.Traces[Index].Cause = Int(N[0]);
			W.Traces[Index].Since = Int(N[1]);
		}
	});
	ReadRows(*Root, TEXT("areas"), 4, [&](FName Id, const TArray<double>& N)
	{
		const int32 Index = Book.Areas.IndexOfByPredicate([Id](const FBCRippleArea& Item) { return Item.Id == Id; });
		if (Index != INDEX_NONE)
		{
			FBCRippleWeb::FAreaState& S = W.Areas[Index];
			S.Fear = FMath::Clamp(N[0], 0.0, 1.0);
			S.bPeak = N[1] > 0.5;
			S.bNeed = N[2] > 0.5;
			S.Robberies = Int(N[3]);
			if (N.Num() > 11)
			{
				S.Blood = FMath::Clamp(N[4], 0.0, 1.0);
				S.Care = FMath::Clamp(N[5], 0.0, 1.0);
				S.bBloody = N[6] > 0.5;
				S.bCareful = N[7] > 0.5;
				for (int32 Mood = 0; Mood < 4; ++Mood)
				{
					S.By[Mood] = Int(N[8 + Mood]);
				}
			}
		}
	});
	ReadRows(*Root, TEXT("news"), 1, [&](FName Id, const TArray<double>& N)
	{
		const int32 Index = Book.Situations.IndexOfByPredicate([Id](const FBCRippleSituation& Item) { return Item.Id == Id; });
		if (Index != INDEX_NONE)
		{
			W.Printed[Index] = Int(N[0]);
		}
	});
	ReadRows(*Root, TEXT("met"), 1, [&](FName Id, const TArray<double>& N)
	{
		const int32 Index = ReturnBy(Id);
		if (Index != INDEX_NONE)
		{
			W.Used[Index] = Int(N[0]);
		}
	});
	ReadRows(*Root, TEXT("stands"), 3, [&](FName Id, const TArray<double>& N)
	{
		FBCRippleStand& Stand = W.Stands.AddDefaulted_GetRef();
		Stand.Who = Id;
		Stand.Area = AreaOf(N[0]);
		Stand.Generation = FMath::Max(1, Int(N[1]));
		Stand.Due = Int(N[2]);
	});
	ReadRows(*Root, TEXT("causes"), 4, [&](FName Id, const TArray<double>& N)
	{
		FBCRippleCause& Cause = W.Causes.FindOrAdd(Int(N[0]));
		Cause.Place = Book.FindPlace(Id);
		Cause.Hour = Int(N[1]);
		Cause.Kind = static_cast<EBCRippleKind>(FMath::Clamp(Int(N[2]), 0, static_cast<int32>(EBCRippleKind::Guard)));
		Cause.Area = AreaOf(N[3]);
	});
	Web->Waiting.Reset();
	ReadRows(*Root, TEXT("waiting"), 2, [&](FName Id, const TArray<double>& N)
	{
		FBCRippleOrder Order;
		Order.What = static_cast<FBCRippleOrder::EWhat>(FMath::Clamp(Int(N[0]), 0, static_cast<int32>(FBCRippleOrder::EWhat::Refill)));
		Order.Index = Book.FindPlace(Id);
		Order.Value = Int(N[1]);
		if (Order.Index != INDEX_NONE && (Order.What == FBCRippleOrder::EWhat::Owner || Order.What == FBCRippleOrder::EWhat::Restore || Order.What == FBCRippleOrder::EWhat::Refill))
		{
			Web->Waiting.Add(Order);
		}
	});
	Heirs.Reset();
	const TSharedPtr<FJsonObject>* Buyers = nullptr;
	if (Root->TryGetObjectField(TEXT("heirs"), Buyers))
	{
		for (const FBCRipplePlace& Place : Book.Places)
		{
			FString Heir;
			if ((*Buyers)->TryGetStringField(*Place.Id.ToString(), Heir) && !Heir.IsEmpty())
			{
				Heirs.Add(Place.Id, Heir);
			}
		}
	}
	Numbered.Reset();
	ReadRows(*Root, TEXT("notes"), 2, [&](FName Id, const TArray<double>& N)
	{
		Numbered.Add(FBCNumberedNotes{ Id, Int(N[0]), Int(N[1]) });
	});
	Spoken = FMath::Max(0, Int(ReadOne(*Root, TEXT("spoken"), 0.0)));
	// The flag of a chosen return is saved with the missions.
	W.Pending = ReturnBy(ReadRippleId(*Root, TEXT("pending")));
	W.PendingSince = Int(ReadOne(*Root, TEXT("since"), LastHour));
	W.PendingCause = Int(ReadOne(*Root, TEXT("why"), 0.0));
	Playing = INDEX_NONE;
	// What burned before is not news.
	if (const IBCLifeInterface* Life = IBCLifeInterface::Get(this))
	{
		for (int32 Index = 0; Index < Burnt.Num(); ++Index)
		{
			FBCPlaceState Place;
			Life->GetPlaceState(Book.Places[Index].Id, Place);
			Burnt[Index] = Place.bBurnt;
		}
	}
	Publish();
}

// ---------------------------------------------------------------- for the console

FString UBCRippleSubsystem::Describe() const
{
	const FBCRippleBook& Book = Data->GetBook();
	FString Out = FString::Printf(TEXT("hour %d, %d minutes played, next return from minute %d, waiting: %s\n"), LastHour, FMath::FloorToInt32(Web->Play), FMath::CeilToInt32(Web->NextAt), Web->Pending != INDEX_NONE ? *Book.Returns[Web->Pending].Id.ToString() : TEXT("nobody"));
	for (int32 Index = 0; Index < Book.Areas.Num(); ++Index)
	{
		int32 Dark = 0;
		for (const int32 Place : Book.Areas[Index].Places)
		{
			Dark += Shut[Place] ? 1 : 0;
		}
		Out += FString::Printf(TEXT("%s: fear %.2f, blood %.2f, care %.2f%s%s, %d of %d places shut, %d robberies\n"), *Book.Areas[Index].Name, Web->Areas[Index].Fear, Web->Areas[Index].Blood, Web->Areas[Index].Care, Web->Areas[Index].bPeak ? TEXT(", guards") : TEXT(""), Web->Areas[Index].bNeed ? TEXT(", relief") : TEXT(""), Dark, Book.Areas[Index].Places.Num(), Web->Areas[Index].Robberies);
	}
	for (int32 Index = 0; Index < Book.Houses.Num(); ++Index)
	{
		const FBCRippleWeb::FHouseState& Family = Web->Houses[Index];
		if (Family.Stage != EBCRippleStage::Fine || Family.Cause != 0)
		{
			const FBCRippleCause* Cause = Web->Causes.Find(Family.Cause);
			Out += FString::Printf(TEXT("  %s: %s since hour %d, purse %.2f, because of deed %d at %s\n"), *Book.Houses[Index].Id.ToString(), StageWord(Family.Stage), Family.Since, Family.Purse, Family.Cause, Cause && Book.Places.IsValidIndex(Cause->Place) ? *Book.Places[Cause->Place].Id.ToString() : TEXT("the road"));
		}
	}
	for (int32 Index = 0; Index < Book.Places.Num(); ++Index)
	{
		const FBCRippleWeb::FPlaceState& Place = Web->Places[Index];
		if (Place.Cash < 0.9 || Place.Care > 0.1 || Place.Owner > 0 || Place.Due > 0)
		{
			Out += FString::Printf(TEXT("  %s: till %.2f, %.0f%% of the usual money kept there, owner %d%s\n"), *Book.Places[Index].Id.ToString(), Place.Cash, Web->TakeOf(Index) * 100.0, Place.Owner, Place.Due > 0 ? TEXT(", a new one is coming") : TEXT(""));
		}
	}
	for (int32 Index = 0; Index < Book.Traces.Num(); ++Index)
	{
		if (Web->Traces[Index].Cause != 0)
		{
			Out += FString::Printf(TEXT("  %s: on its way since hour %d\n"), *Book.Traces[Index].Id.ToString(), Web->Traces[Index].Since);
		}
	}
	return Out;
}

bool UBCRippleSubsystem::Bring(FName Return)
{
	const int32 Index = Data->GetBook().Returns.IndexOfByPredicate([Return](const FBCRippleReturn& Item) { return Item.Id == Return; });
	IBCMissionsInterface* Missions = IBCMissionsInterface::Get(this);
	if (Index == INDEX_NONE || !Missions)
	{
		return false;
	}
	Missions->SetFlag(Data->GetBook().Returns[Index].Flag, TEXT("true"));
	return true;
}

FString UBCRippleSubsystem::Trial(int32 Days) const
{
	FBCRippleWeb Copy = *Web;
	const FBCRippleBook& Book = Data->GetBook();
	const int32 Start = FMath::Max(0, LastHour);
	const int32 Before = Copy.Stands.Num();
	int32 Owners = 0;
	int32 Restored = 0;
	int32 Refilled = 0;
	int32 WorstFamilies = 0;
	const double Seconds = FPlatformTime::Seconds();
	for (int32 Hour = Start; Hour < Start + Days * 24; ++Hour)
	{
		// Everything is shut and empty at every hour, a robbery and two killings in each: nobody can do worse.
		FBCRippleAct Rob;
		Rob.Place = static_cast<int32>(FBCRippleWeb::Hash(7u, static_cast<uint32>(Hour)) % static_cast<uint32>(Book.Places.Num()));
		Rob.Area = Book.Places[Rob.Place].Area;
		Rob.Kind = Book.Places[Rob.Place].bBank ? EBCRippleKind::Bank : EBCRippleKind::Rob;
		Rob.Cents = 1000000;
		Rob.Hour = Hour;
		Copy.Act(Rob);
		FBCRippleAct Kill;
		Kill.Kind = EBCRippleKind::Kill;
		Kill.Area = Rob.Area;
		Kill.Hour = Hour;
		Copy.Act(Kill);
		Copy.Act(Kill);
		if (Hour % 24 == 4)
		{
			Copy.Day(Hour);
		}
		TArray<FBCRippleView> View;
		View.SetNum(Book.Places.Num());
		for (FBCRippleView& Place : View)
		{
			Place.bShut = true;
			Place.Full = Hour + 100.0;
		}
		Copy.Floors(Hour, View);
		int32 Bad = 0;
		for (const FBCRippleWeb::FHouseState& Family : Copy.Houses)
		{
			Bad += Family.Stage == EBCRippleStage::Gone || Family.Stage == EBCRippleStage::Bereaved ? 1 : 0;
		}
		WorstFamilies = FMath::Max(WorstFamilies, Bad);
		for (const FBCRippleOrder& Order : Copy.Orders)
		{
			Owners += Order.What == FBCRippleOrder::EWhat::Owner ? 1 : 0;
			Restored += Order.What == FBCRippleOrder::EWhat::Restore ? 1 : 0;
			Refilled += Order.What == FBCRippleOrder::EWhat::Refill ? 1 : 0;
		}
		Copy.Orders.Reset();
	}
	return FString::Printf(TEXT("%d days of the worst crew, on a copy: %d new owners, %d doors opened again, %d safes filled, at most %d of %d families in deep trouble at once, %d successors before, %.2f ms in all."), Days, Owners, Restored, Refilled, WorstFamilies, Book.Houses.Num(), Before, (FPlatformTime::Seconds() - Seconds) * 1000.0);
}
