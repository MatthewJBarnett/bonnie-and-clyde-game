// What the towns have heard, counted for their signs. Which sign says what when: Content/Data/brand_placements.json, shown by UBCSignSubsystem in BCWorldGen.

#include "BCSignStateComponent.h"

#include "BCLegendBook.h"
#include "BCLegendStateComponent.h"
#include "BCLifeSubsystem.h"
#include "BCRecordComponent.h"
#include "BCWord.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Interfaces/BCLegendInterface.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Net/UnrealNetwork.h"
#include "TimerManager.h"

namespace BCSign
{
	/** Bit of Heard. The towns use the lower ones. */
	constexpr uint8 Vault = 0x80;
	constexpr int32 MostTowns = 7;

	static FName DeedName(EBCDeed Deed)
	{
		static const FName Robbery(TEXT("robbery"));
		static const FName Bank(TEXT("bank_robbery"));
		static const FName Arson(TEXT("arson"));
		static const FName Escape(TEXT("escape"));
		return Deed == EBCDeed::Robbery ? Robbery : Deed == EBCDeed::BankRobbery ? Bank : Deed == EBCDeed::Arson ? Arson : Deed == EBCDeed::Escape ? Escape : FName(NAME_None);
	}

	static void Towns(const FBCLegendBook& Book, TArray<const FBCLegendBook::FNode*>& Out)
	{
		for (const FBCLegendBook::FNode& Node : Book.GetNodes())
		{
			if (Node.Use == TEXT("town") && Out.Num() < MostTowns)
			{
				Out.Add(&Node);
			}
		}
	}
}

UBCSignStateComponent::UBCSignStateComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UBCSignStateComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCSignStateComponent, Counts, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCSignStateComponent, Grief, Params);
}

void UBCSignStateComponent::BeginPlay()
{
	Super::BeginPlay();
	if (GetNetMode() != NM_Client)
	{
		GetWorld()->GetTimerManager().SetTimer(CountTimer, this, &UBCSignStateComponent::Count, 5.f, true);
	}
}

void UBCSignStateComponent::EndPlay(const EEndPlayReason::Type Reason)
{
	if (GetWorld())
	{
		GetWorld()->GetTimerManager().ClearTimer(CountTimer);
	}
	Super::EndPlay(Reason);
}

UBCLifeSubsystem* UBCSignStateComponent::GetServer() const
{
	UBCLifeSubsystem* Life = GetWorld() && GetWorld()->GetNetMode() != NM_Client ? GetWorld()->GetSubsystem<UBCLifeSubsystem>() : nullptr;
	return Life && Life->IsReady() ? Life : nullptr;
}

int32 UBCSignStateComponent::TownAt(const FVector& Where) const
{
	const AActor* State = GetOwner();
	const UBCLegendStateComponent* Legend = State ? State->FindComponentByClass<UBCLegendStateComponent>() : nullptr;
	if (!Legend)
	{
		return INDEX_NONE;
	}
	TArray<const FBCLegendBook::FNode*> List;
	BCSign::Towns(Legend->GetBook(), List);
	int32 Best = INDEX_NONE;
	double Nearest = TNumericLimits<double>::Max();
	for (int32 Index = 0; Index < List.Num(); ++Index)
	{
		const double Distance = FVector::DistSquared2D(List[Index]->Position, Where);
		if (Distance < Nearest)
		{
			Nearest = Distance;
			Best = Index;
		}
	}
	return Best;
}

int32 UBCSignStateComponent::CountKnown(FName Deed, FName Place, const FVector& Where) const
{
	const int32 Town = TownAt(Where);
	int32 Sum = 0;
	for (const FBCSignCount& Row : Counts)
	{
		if (Row.Deed == Deed && (Place.IsNone() || Row.Place == Place) && Row.Known.IsValidIndex(Town))
		{
			Sum += Row.Known[Town];
		}
	}
	return Sum;
}

FName UBCSignStateComponent::GetLegendAt(const FVector& Where) const
{
	const int32 Town = TownAt(Where);
	const bool bHeard = Counts.ContainsByPredicate([Town](const FBCSignCount& Row) { return Row.Known.IsValidIndex(Town) && Row.Known[Town] > 0; });
	const IBCLegendInterface* Legend = bHeard ? IBCLegendInterface::Get(this) : nullptr;
	switch (Legend ? Legend->GetStanding(TEXT("gang")).Kind : EBCLegendKind::Nobody)
	{
	case EBCLegendKind::Hero: return TEXT("hero");
	case EBCLegendKind::Butcher: return TEXT("butcher");
	case EBCLegendKind::Famous: return TEXT("famous");
	case EBCLegendKind::Ghost: return TEXT("ghost");
	default: return NAME_None;
	}
}

void UBCSignStateComponent::AddTo(FName Deed, FName Place, uint8 Towns)
{
	FBCSignCount* Row = Counts.FindByPredicate([Deed, Place](const FBCSignCount& Other) { return Other.Deed == Deed && Other.Place == Place; });
	if (!Row)
	{
		Row = &Counts.AddDefaulted_GetRef();
		Row->Deed = Deed;
		Row->Place = Place;
	}
	Row->Known.SetNumZeroed(FMath::Max(Row->Known.Num(), BCSign::MostTowns));
	for (int32 Town = 0; Town < BCSign::MostTowns; ++Town)
	{
		Row->Known[Town] = static_cast<uint8>(FMath::Min(250, Row->Known[Town] + ((Towns >> Town) & 1)));
	}
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCSignStateComponent, Counts, this);
}

void UBCSignStateComponent::Count()
{
	const UBCLifeSubsystem* Life = GetServer();
	const UBCRecordComponent* Record = Life ? Life->Record() : nullptr;
	if (!Record || !Life->LegendState())
	{
		return;
	}
	TArray<const FBCLegendBook::FNode*> List;
	BCSign::Towns(Life->LegendState()->GetBook(), List);
	const uint8 All = static_cast<uint8>((1 << List.Num()) - 1);
	const TArray<FBCDeedRecord>& Deeds = Record->GetDeeds();
	for (const FBCDeedRecord& Deed : Deeds)
	{
		if (Deed.Dead.Num() > 0 && !Deed.Place.IsNone() && !Grief.Contains(Deed.Place))
		{
			Grief.Add(Deed.Place);
			MARK_PROPERTY_DIRTY_FROM_NAME(UBCSignStateComponent, Grief, this);
		}
		const FName Name = BCSign::DeedName(Deed.Deed);
		uint8& Before = Heard.FindOrAdd(Deed.Id);
		if (Name.IsNone() || (Before & All) == All)
		{
			continue;
		}
		uint8 Now = 0;
		for (int32 Town = 0; Town < List.Num(); ++Town)
		{
			Now |= (Before & (1 << Town)) == 0 && Life->Word().HasDeed(List[Town]->Id, Deed.Id) ? static_cast<uint8>(1 << Town) : 0;
		}
		if (Now == 0)
		{
			continue;
		}
		Before |= Now;
		AddTo(Name, Deed.Place, Now);
		// Whoever hears of a bank hears what was left of the safe.
		const FBCLifeFact* Fact = Life->FindFact(Deed.Id);
		if ((Fact && Fact->Public.Detail == TEXT("vault_blown")) || (Before & BCSign::Vault) != 0)
		{
			Before |= BCSign::Vault;
			AddTo(TEXT("vault_blown"), Deed.Place, Now);
		}
	}
	for (auto It = Heard.CreateIterator(); It; ++It)
	{
		const int32 Id = It.Key();
		if (!Deeds.ContainsByPredicate([Id](const FBCDeedRecord& Deed) { return Deed.Id == Id; }))
		{
			It.RemoveCurrent();
		}
	}
}

void UBCSignStateComponent::Pretend(FName Deed, FName Place)
{
	AddTo(Deed, Place, 0x7F);
}

// ---------------------------------------------------------------- save: three lines, words divided by blanks

FString UBCSignStateComponent::WriteSave() const
{
	FString Rows;
	for (const FBCSignCount& Row : Counts)
	{
		Rows += Row.Deed.ToString() + TEXT(" ") + Row.Place.ToString();
		for (const uint8 Times : Row.Known)
		{
			Rows += FString::Printf(TEXT(" %d"), static_cast<int32>(Times));
		}
		Rows += TEXT(";");
	}
	FString Sad;
	for (const FName Place : Grief)
	{
		Sad += Place.ToString() + TEXT(" ");
	}
	TArray<int32> Ids;
	Heard.GetKeys(Ids);
	Ids.Sort();
	FString Known;
	for (const int32 Id : Ids)
	{
		const uint8 Towns = Heard[Id];
		Known += Towns != 0 ? FString::Printf(TEXT("%d %d "), Id, static_cast<int32>(Towns)) : FString();
	}
	return Rows + TEXT("|") + Sad + TEXT("|") + Known;
}

void UBCSignStateComponent::ReadSave(const FString& Text, int32 Version)
{
	Counts.Reset();
	Grief.Reset();
	Heard.Reset();
	TArray<FString> Parts;
	Text.ParseIntoArray(Parts, TEXT("|"), false);
	if (Parts.Num() == 3)
	{
		TArray<FString> Rows;
		Parts[0].ParseIntoArray(Rows, TEXT(";"));
		for (const FString& Line : Rows)
		{
			TArray<FString> Words;
			Line.ParseIntoArray(Words, TEXT(" "));
			if (Words.Num() < 3)
			{
				continue;
			}
			FBCSignCount& Row = Counts.AddDefaulted_GetRef();
			Row.Deed = FName(*Words[0]);
			Row.Place = FName(*Words[1]);
			for (int32 Index = 2; Index < FMath::Min(Words.Num(), 2 + BCSign::MostTowns); ++Index)
			{
				Row.Known.Add(static_cast<uint8>(FMath::Clamp(FCString::Atoi(*Words[Index]), 0, 250)));
			}
		}
		TArray<FString> Words;
		Parts[1].ParseIntoArray(Words, TEXT(" "));
		for (const FString& Word : Words)
		{
			Grief.AddUnique(FName(*Word));
		}
		Words.Reset();
		Parts[2].ParseIntoArray(Words, TEXT(" "));
		for (int32 Index = 0; Index + 1 < Words.Num(); Index += 2)
		{
			Heard.Add(FCString::Atoi(*Words[Index]), static_cast<uint8>(FCString::Atoi(*Words[Index + 1])));
		}
	}
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCSignStateComponent, Counts, this);
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCSignStateComponent, Grief, this);
}

#if !UE_BUILD_SHIPPING

static void BCRunSignDeed(const TArray<FString>& Args, UWorld* World)
{
	const AGameStateBase* State = World && World->GetNetMode() != NM_Client ? World->GetGameState() : nullptr;
	UBCSignStateComponent* Signs = State ? State->FindComponentByClass<UBCSignStateComponent>() : nullptr;
	if (Signs && Args.Num() > 0)
	{
		Signs->Pretend(FName(*Args[0]), Args.Num() > 1 ? FName(*Args[1]) : FName(NAME_None));
	}
}

static FAutoConsoleCommandWithWorldAndArgs BCSignDeedCommand(TEXT("BC.SignDeed"), TEXT("BC.SignDeed bank_robbery dallas_bank: every town has heard of one more. For looking at signs; it changes nothing else."), FConsoleCommandWithWorldAndArgsDelegate::CreateStatic(&BCRunSignDeed));

#endif
