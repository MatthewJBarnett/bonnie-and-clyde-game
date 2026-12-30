#include "BCInteractionStateComponent.h"

#include "BCInteractionSubsystem.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Net/UnrealNetwork.h"

UBCInteractionStateComponent::UBCInteractionStateComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);
}

void UBCInteractionStateComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(UBCInteractionStateComponent, Fixtures);
}

void UBCInteractionStateComponent::BeginPlay()
{
	Super::BeginPlay();
	if (UBCInteractionSubsystem* Service = GetWorld()->GetSubsystem<UBCInteractionSubsystem>())
	{
		Service->SetState(this);
	}
}

void UBCInteractionStateComponent::SetBits(uint32 Id, uint8 Bits)
{
	if (Id == 0 || GetBits(Id) == Bits || !GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}
	const int32 Index = Fixtures.Items.IndexOfByPredicate([Id](const FBCFixtureState& Item) { return Item.Id == Id; });
	if (Bits == 0)
	{
		if (Index != INDEX_NONE)
		{
			Fixtures.Items.RemoveAtSwap(Index);
			Fixtures.MarkArrayDirty();
		}
		Lookup.Remove(Id);
	}
	else
	{
		FBCFixtureState& Item = Index != INDEX_NONE ? Fixtures.Items[Index] : Fixtures.Items.AddDefaulted_GetRef();
		Item.Id = Id;
		Item.Bits = Bits;
		Fixtures.MarkItemDirty(Item);
		Lookup.Add(Id, Bits);
	}
}

void UBCInteractionStateComponent::OnRep_Fixtures()
{
	// Compared as a whole: at most a few hundred entries, and it does not depend on which kind of replication delivered them.
	Lookup.Reset();
	for (const FBCFixtureState& Item : Fixtures.Items)
	{
		Lookup.Add(Item.Id, Item.Bits);
	}
}
