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
	const uint8 Old = GetBits(Id);
	if (Id == 0 || Old == Bits || !GetOwner() || !GetOwner()->HasAuthority())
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
		Item.Changed = GetWorld()->GetTimeSeconds();
		Fixtures.MarkItemDirty(Item);
		Lookup.Add(Id, Bits);
	}
	if (UBCInteractionSubsystem* Service = GetWorld()->GetSubsystem<UBCInteractionSubsystem>())
	{
		Service->OnFixtureChanged(Id, Old, Bits);
	}
}

void UBCInteractionStateComponent::OnRep_Fixtures()
{
	// Compared as a whole: at most a few hundred entries, and it does not depend on which kind of replication delivered them.
	TMap<uint32, uint8> New;
	New.Reserve(Fixtures.Items.Num());
	for (const FBCFixtureState& Item : Fixtures.Items)
	{
		New.Add(Item.Id, Item.Bits);
	}
	const TMap<uint32, uint8> Old = MoveTemp(Lookup);
	Lookup = New;

	UBCInteractionSubsystem* Service = GetWorld() ? GetWorld()->GetSubsystem<UBCInteractionSubsystem>() : nullptr;
	if (!Service)
	{
		return;
	}
	for (const TPair<uint32, uint8>& Pair : New)
	{
		const uint8 Before = Old.FindRef(Pair.Key);
		if (Before != Pair.Value)
		{
			Service->OnFixtureChanged(Pair.Key, Before, Pair.Value);
		}
	}
	for (const TPair<uint32, uint8>& Pair : Old)
	{
		if (!New.Contains(Pair.Key))
		{
			Service->OnFixtureChanged(Pair.Key, Pair.Value, 0);
		}
	}
}
