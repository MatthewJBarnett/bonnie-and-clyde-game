#pragma once

#include "Components/ActorComponent.h"
#include "CoreMinimal.h"
#include "Net/Serialization/FastArraySerializer.h"
#include "BCInteractionStateComponent.generated.h"

/** Bits of a door. A mark uses its eight bits as its owner likes. */
namespace BCDoorBits
{
	constexpr uint8 Open = 1;
	/** Swings towards the building's minus side instead of plus. */
	constexpr uint8 Reverse = 2;
	/** Differs from the building data: somebody unlocked or locked it. */
	constexpr uint8 Unlocked = 4;
	constexpr uint8 Locked = 8;
	/** The lock is gone; it hangs open or shut, whoever pushes. */
	constexpr uint8 Broken = 16;
}

/** A fixture that is not as the building data has it. */
USTRUCT()
struct FBCFixtureState : public FFastArraySerializerItem
{
	GENERATED_BODY()

	UPROPERTY() uint32 Id = 0;
	UPROPERTY() uint8 Bits = 0;

	/** Server. World time of the last change. */
	double Changed = 0.0;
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

/** On the game state: every door that stands open or is broken, every drawer that was emptied. A late joiner gets the whole list. */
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
	/** Server. */
	const TArray<FBCFixtureState>& GetAll() const { return Fixtures.Items; }

protected:
	UFUNCTION() void OnRep_Fixtures();

	UPROPERTY(ReplicatedUsing = OnRep_Fixtures) FBCFixtureStateArray Fixtures;

private:
	TMap<uint32, uint8> Lookup;
};
