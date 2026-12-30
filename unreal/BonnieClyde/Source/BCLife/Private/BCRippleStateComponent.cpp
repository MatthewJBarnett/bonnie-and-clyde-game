#include "BCRippleStateComponent.h"

#include "BCDataSubsystem.h"
#include "BCLifeTypes.h"
#include "BCRippleData.h"
#include "BCRippleSubsystem.h"
#include "Engine/World.h"
#include "Interfaces/BCLifeInterface.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Net/UnrealNetwork.h"

UBCRippleStateComponent::UBCRippleStateComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UBCRippleStateComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCRippleStateComponent, Stands, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCRippleStateComponent, Owners, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCRippleStateComponent, Moods, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCRippleStateComponent, Met, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCRippleStateComponent, Seed, Params);
}

const FBCRippleData& UBCRippleStateComponent::GetData() const
{
	if (!Data.IsValid())
	{
		Data = MakeShared<FBCRippleData>();
		if (UBCDataSubsystem* Files = UBCDataSubsystem::Get(this))
		{
			Data->Load(*Files);
		}
	}
	return *Data;
}

void UBCRippleStateComponent::OnRep_Ripples()
{
	Changed.Broadcast();
}

void UBCRippleStateComponent::SetPeople(const TArray<FBCRippleStandState>& NewStands, uint32 NewSeed)
{
	if (Seed != NewSeed)
	{
		Seed = NewSeed;
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCRippleStateComponent, Seed, this);
	}
	if (Stands != NewStands)
	{
		Stands = NewStands;
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCRippleStateComponent, Stands, this);
		OnRep_Ripples();
	}
}

void UBCRippleStateComponent::SetOwners(const TArray<FBCRippleOwnerState>& NewOwners)
{
	if (Owners != NewOwners)
	{
		Owners = NewOwners;
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCRippleStateComponent, Owners, this);
		OnRep_Ripples();
	}
}

void UBCRippleStateComponent::SetMoods(const TArray<FBCRippleMoodState>& NewMoods)
{
	if (Moods != NewMoods)
	{
		Moods = NewMoods;
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCRippleStateComponent, Moods, this);
		OnRep_Ripples();
	}
}

void UBCRippleStateComponent::SetMet(const TArray<FName>& NewMet)
{
	if (Met != NewMet)
	{
		Met = NewMet;
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCRippleStateComponent, Met, this);
		OnRep_Ripples();
	}
}

bool UBCRippleStateComponent::GetStandIn(FName ResidentId, FBCStandIn& Out) const
{
	Out = FBCStandIn();
	const FBCRippleStandState* State = Stands.FindByPredicate([ResidentId](const FBCRippleStandState& Item) { return Item.Resident == ResidentId; });
	const FBCRippleSuccessor* Written = State ? GetData().FindSuccessor(ResidentId) : nullptr;
	if (!Written)
	{
		return false;
	}
	const uint32 Own = FBCRippleWeb::Hash(Seed ^ BCLife::HashName(ResidentId), State->Generation);
	Out.Resident = ResidentId;
	Out.Id = FName(*FString::Printf(TEXT("after_%s_%d"), *ResidentId.ToString(), static_cast<int32>(State->Generation)));
	Out.Generation = State->Generation;
	Out.Seed = static_cast<int32>(Own & 0x7FFFFFFFu) | 1;
	Out.bHere = BCLife::TotalHours(this) >= State->Due;
	if (State->Generation <= 1)
	{
		Out.Name = Written->Name;
		Out.bFemale = Written->bFemale;
		Out.Kin = Written->Kin;
		Out.Line = Written->Line;
		return true;
	}
	Out.bFemale = (Own & 1u) != 0;
	Out.Name = GetData().StrangerName(Own, Out.bFemale);
	Out.Kin = GetData().GetStrangerKin();
	Out.Line = GetData().StrangerLine(Own);
	return true;
}

int32 UBCRippleStateComponent::GetNewOwner(FName PlaceId, FString& OutName) const
{
	OutName.Reset();
	const FBCRippleOwnerState* State = Owners.FindByPredicate([PlaceId](const FBCRippleOwnerState& Item) { return Item.Place == PlaceId; });
	if (!State)
	{
		return 0;
	}
	// One counter, one person. Where a resident stands, a robbery only costs them money; where a resident has died, it is their successor.
	const FBCRippleBook& Book = GetData().GetBook();
	const int32 Index = Book.FindPlace(PlaceId);
	if (Index != INDEX_NONE && !Book.Places[Index].Keeper.IsNone())
	{
		FBCStandIn Next;
		if (!GetStandIn(Book.Places[Index].Keeper, Next) || !Next.bHere)
		{
			return 0;
		}
		OutName = Next.Name;
		return Next.Generation;
	}
	if (!State->Heir.IsEmpty())
	{
		OutName = State->Heir;
		return State->Count;
	}
	const uint32 Own = FBCRippleWeb::Hash(Seed ^ BCLife::HashName(PlaceId), State->Count);
	OutName = GetData().StrangerName(Own, (Own & 1u) != 0);
	return State->Count;
}

void UBCRippleStateComponent::GetEpilogue(TArray<FString>& Out) const
{
	for (const FName Id : Met)
	{
		const FBCRippleReturn* Return = GetData().GetBook().Returns.FindByPredicate([Id](const FBCRippleReturn& Item) { return Item.Id == Id; });
		if (Return && !Return->Line.IsEmpty())
		{
			Out.Add(Return->Line);
		}
	}
}

bool UBCRippleStateComponent::GetMood(const FVector& At, FBCRippleMood& Out) const
{
	Out = FBCRippleMood();
	const UBCDataSubsystem* Files = UBCDataSubsystem::Get(this);
	const FBCRippleBook& Book = GetData().GetBook();
	int32 Area = INDEX_NONE;
	double Best = TNumericLimits<double>::Max();
	for (const FBCRipplePlace& Place : Book.Places)
	{
		const FBCLocation* Location = Files ? Files->FindLocation(Place.Id) : nullptr;
		const double Distance = Location ? FVector::DistSquared2D(Location->Position, At) : TNumericLimits<double>::Max();
		if (Distance < Best)
		{
			Best = Distance;
			Area = Place.Area;
		}
	}
	if (!Moods.IsValidIndex(Area))
	{
		return false;
	}
	static const FName Words[] = { FName(TEXT("fear")), FName(TEXT("need")), FName(TEXT("blood")), FName(TEXT("care")), FName(TEXT("glad")) };
	const FBCRippleMoodState& State = Moods[Area];
	Out.Fear = State.Fear / 10.f;
	Out.Blood = State.Blood / 10.f;
	Out.Care = State.Care / 10.f;
	Out.Talk = State.Talk < UE_ARRAY_COUNT(Words) ? Words[State.Talk] : NAME_None;
	return true;
}

// ---------------------------------------------------------------- server

UBCRippleSubsystem* UBCRippleStateComponent::GetServer() const
{
	UBCRippleSubsystem* Ripples = GetWorld() && GetWorld()->GetNetMode() != NM_Client ? GetWorld()->GetSubsystem<UBCRippleSubsystem>() : nullptr;
	return Ripples && Ripples->IsReady() ? Ripples : nullptr;
}

float UBCRippleStateComponent::GetTakeFactor(FName PlaceId) const
{
	const UBCRippleSubsystem* Ripples = GetServer();
	return Ripples ? Ripples->TakeOf(PlaceId) : 1.f;
}

bool UBCRippleStateComponent::NameVictim(const FVector& At, FString& OutName, FString& OutWork)
{
	UBCRippleSubsystem* Ripples = GetServer();
	return Ripples && Ripples->NameVictim(At, OutName, OutWork);
}

void UBCRippleStateComponent::ReportRipple(const FBCRippleReport& Report)
{
	if (UBCRippleSubsystem* Ripples = GetServer())
	{
		Ripples->Report(Report);
	}
}
