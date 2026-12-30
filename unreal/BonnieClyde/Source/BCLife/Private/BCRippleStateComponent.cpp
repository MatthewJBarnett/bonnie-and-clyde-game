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

void UBCRippleStateComponent::ReportRipple(const FBCRippleReport& Report)
{
	UBCRippleSubsystem* Ripples = GetWorld() && GetWorld()->GetNetMode() != NM_Client ? GetWorld()->GetSubsystem<UBCRippleSubsystem>() : nullptr;
	if (Ripples)
	{
		Ripples->Report(Report);
	}
}
