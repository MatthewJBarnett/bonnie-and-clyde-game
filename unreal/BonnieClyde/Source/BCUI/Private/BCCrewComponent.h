#pragma once

#include "Components/ActorComponent.h"
#include "CoreMinimal.h"
#include "Engine/NetSerialization.h"
#include "Subsystems/WorldSubsystem.h"
#include "BCCrewComponent.generated.h"

class APawn;
class APlayerState;

UENUM()
enum class EBCPing : uint8
{
	Look,
	Danger,
	Loot,
	Car
};

/** A finger pointed at something. Kept as state with its time, so that somebody who joins a second later sees it too. */
USTRUCT()
struct FBCPingRep
{
	GENERATED_BODY()

	UPROPERTY() FVector_NetQuantize Position = FVector_NetQuantize(ForceInitToZero);
	UPROPERTY() EBCPing Kind = EBCPing::Look;
	/** Server time; 0 for never. */
	UPROPERTY() float Time = 0.f;
};

/** A ready-made sentence for people without a microphone. */
USTRUCT()
struct FBCShoutRep
{
	GENERATED_BODY()

	UPROPERTY() uint8 Line = 0;
	UPROPERTY() float Time = 0.f;
};

/**
 * What the crew knows about each player, on their player state: where they are, their ink on the map, their waypoint, what they point at.
 * Player states always reach everyone, so the map is complete across the whole world and for late joiners, also when the car somebody sits in is not.
 */
UCLASS()
class UBCCrewComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UBCCrewComponent();

	static UBCCrewComponent* Get(const APlayerState* Player);
	static const TArray<FString>& Lines();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	/** 0 to 5: colour and number on the map. */
	uint8 GetSlot() const { return Slot; }
	APawn* GetPerson() const { return Person; }
	bool HasPlace() const { return bPlaced; }
	/** Refreshed twice a second. */
	FVector GetPlace() const { return Place; }
	float GetPlaceYaw() const { return PlaceYaw * (360.f / 256.f); }
	bool GetWaypoint(FVector& Out) const;
	const FBCPingRep& GetPing() const { return Ping; }
	const FBCShoutRep& GetShout() const { return Shout; }

	/** Local player: asks the server. */
	void RequestWaypoint(bool bSet, const FVector& Position);
	void RequestPing(EBCPing Kind, const FVector& Position);
	void RequestShout(uint8 Line);

	/** Server, twice a second. */
	void ServerRefresh();
	void ServerRestoreWaypoint(const FVector& Position);
	void ServerSetSlot(uint8 NewSlot);

protected:
	UFUNCTION(Server, Reliable) void ServerWaypoint(bool bSet, FVector_NetQuantize Position);
	UFUNCTION(Server, Reliable) void ServerPing(EBCPing Kind, FVector_NetQuantize Position);
	UFUNCTION(Server, Reliable) void ServerShout(uint8 Line);

private:
	/** At most four requests in three seconds. */
	bool Allow();
	static bool IsInWorld(const FVector& Position);
	float GetServerTime() const;

	UPROPERTY(Replicated) uint8 Slot = 0;
	UPROPERTY(Replicated) uint8 PlaceYaw = 0;
	UPROPERTY(Replicated) bool bPlaced = false;
	UPROPERTY(Replicated) bool bWaypoint = false;
	UPROPERTY(Replicated) FVector_NetQuantize Place = FVector_NetQuantize(ForceInitToZero);
	UPROPERTY(Replicated) FVector_NetQuantize Waypoint = FVector_NetQuantize(ForceInitToZero);
	UPROPERTY(Replicated) TObjectPtr<APawn> Person = nullptr;
	UPROPERTY(Replicated) FBCPingRep Ping;
	UPROPERTY(Replicated) FBCShoutRep Shout;

	float Tokens = 4.f;
	float TokenTime = 0.f;
};

/** Gives every player state its crew component, on the server. */
UCLASS()
class UBCCrewSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

protected:
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;

private:
	struct FMemory
	{
		uint8 Slot = 0;
		bool bWaypoint = false;
		FVector Waypoint = FVector::ZeroVector;
	};
	/** By character. */
	TMap<FName, FMemory> Memory;
	float Wait = 0.f;
};
