#pragma once

#include "Components/ActorComponent.h"
#include "CoreMinimal.h"
#include "Net/Serialization/FastArraySerializer.h"
#include "BCInteractionStateComponent.generated.h"

/** Doors keep their own state (IBCDoorInterface). One bit is remembered here so that prompts know. A mark uses its eight bits as its owner likes. */
namespace BCDoorBits
{
	constexpr uint8 Broken = 1;
	/** Somebody has knocked at a house that nobody ever opens. */
	constexpr uint8 Knocked = 2;
}

/** A fixture that is not as the building data has it. */
USTRUCT()
struct FBCFixtureState : public FFastArraySerializerItem
{
	GENERATED_BODY()

	UPROPERTY() uint32 Id = 0;
	UPROPERTY() uint8 Bits = 0;
};

USTRUCT()
struct FBCFixtureStateArray : public FFastArraySerializer
{
	GENERATED_BODY()

	UPROPERTY() TArray<FBCFixtureState> Items;

	bool NetDeltaSerialize(FNetDeltaSerializeInfo& Params)
	{
		return FFastArraySerializer::FastArrayDeltaSerialize<FBCFixtureState, FBCFixtureStateArray>(Items, Params, *this);
	}
};

template <>
struct TStructOpsTypeTraits<FBCFixtureStateArray> : public TStructOpsTypeTraitsBase2<FBCFixtureStateArray>
{
	enum { WithNetDeltaSerializer = true };
};

/** On the game state: every drawer that was emptied, every door that was kicked in. A late joiner gets the whole list. */
UCLASS()
class BCINTERACTION_API UBCInteractionStateComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UBCInteractionStateComponent();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;

	uint8 GetBits(uint32 Id) const { return Lookup.FindRef(Id); }
	/** Server. 0 removes the entry. */
	void SetBits(uint32 Id, uint8 Bits);
	const TArray<FBCFixtureState>& GetAll() const { return Fixtures.Items; }

protected:
	UFUNCTION() void OnRep_Fixtures();

	UPROPERTY(ReplicatedUsing = OnRep_Fixtures) FBCFixtureStateArray Fixtures;

private:
	TMap<uint32, uint8> Lookup;
};
