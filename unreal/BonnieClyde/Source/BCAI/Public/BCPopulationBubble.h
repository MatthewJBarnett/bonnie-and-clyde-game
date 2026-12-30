#pragma once

#include "BCAITypes.h"
#include "GameFramework/Info.h"
#include "Net/Serialization/FastArraySerializer.h"
#include "BCPopulationBubble.generated.h"

namespace BCTrafficFlags
{
	constexpr uint8 Lights = 1;
	constexpr uint8 Horn = 2;
	constexpr uint8 Breakdown = 4;
	constexpr uint8 SignalLeft = 8;
	constexpr uint8 SignalRight = 16;
	constexpr uint8 Braking = 32;
	constexpr uint8 Scared = 64;
}

/** A traffic car as sent: a place on a lane, a speed and a time. The receiver drives it on until told otherwise. */
USTRUCT()
struct FBCNetCar : public FFastArraySerializerItem
{
	GENERATED_BODY()

	UPROPERTY() uint16 Id = 0;
	UPROPERTY() uint16 Lane = 0;
	/** Where it goes at the end of the lane, or 65535. */
	UPROPERTY() uint16 NextLane = 65535;
	/** Decimetres along the lane. */
	UPROPERTY() uint16 Distance = 0;
	/** Server time in fiftieths of a second, wrapping. */
	UPROPERTY() uint16 Stamp = 0;
	UPROPERTY() uint8 Model = 0;
	UPROPERTY() uint8 Paint = 0;
	/** 20 cm/s steps */
	UPROPERTY() uint8 Speed = 0;
	/** To the right, 4 cm steps */
	UPROPERTY() int8 Lateral = 0;
	UPROPERTY() uint8 Flags = 0;
};

USTRUCT()
struct FBCNetCarArray : public FFastArraySerializer
{
	GENERATED_BODY()

	UPROPERTY() TArray<FBCNetCar> Items;

	bool NetDeltaSerialize(FNetDeltaSerializeInfo& Params)
	{
		return FFastArraySerializer::FastArrayDeltaSerialize<FBCNetCar, FBCNetCarArray>(Items, Params, *this);
	}
};

template <>
struct TStructOpsTypeTraits<FBCNetCarArray> : public TStructOpsTypeTraitsBase2<FBCNetCarArray>
{
	enum { WithNetDeltaSerializer = true };
};

/** One per player, seen by that player only: the traffic around them, and the way their orders to people reach the server. */
UCLASS(NotPlaceable, Transient)
class BCAI_API ABCPopulationBubble : public AInfo
{
	GENERATED_BODY()

public:
	ABCPopulationBubble();

	/** The one belonging to the local player. */
	static ABCPopulationBubble* GetLocal(const UObject* WorldContext);

	/** Local: tell companions what to do. With a target they attack or board it, with a companion as target only that one listens. */
	UFUNCTION(BlueprintCallable, Category = "BC|AI")
	void OrderGang(EBCAIOrder Order, AActor* Target, FVector Position);
	/** Local: run one of IBCAIPerson::GetActions on this person. */
	UFUNCTION(BlueprintCallable, Category = "BC|AI")
	void ActOnPerson(AActor* Person, FName Action);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** Server. */
	FBCNetCarArray& EditCars() { return Cars; }
	void CarsChanged();
	const TArray<FBCNetCar>& GetCars() const { return Cars.Items; }

protected:
	UFUNCTION(Server, Reliable) void ServerOrderGang(EBCAIOrder Order, AActor* Target, FVector_NetQuantize Position);
	UFUNCTION(Server, Reliable) void ServerActOnPerson(AActor* Person, FName Action);

	UPROPERTY(Replicated) FBCNetCarArray Cars;

private:
	APawn* GetPlayerCharacter() const;
	/** Refuses floods of requests. */
	bool TakeTurn();
	double NextTurn = 0.0;
	int32 Burst = 0;
};
