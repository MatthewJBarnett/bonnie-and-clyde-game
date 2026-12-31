#pragma once

#include "Components/ActorComponent.h"
#include "Engine/NetSerialization.h"
#include "GameplayTagContainer.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCOnlineInterface.h"
#include "Net/Serialization/FastArraySerializer.h"
#include "BCCombatWorldComponent.generated.h"

class UBCCombatWorldComponent;

UENUM()
enum class EBCHazardKind : uint8
{
	Fire,
	Gas,
	/** An explosion. Fresh ones are shown going off; old ones only as a scorched patch. */
	Blast
};

/** One burning, gassed or blasted place. */
USTRUCT()
struct FBCHazard : public FFastArraySerializerItem
{
	GENERATED_BODY()

	UPROPERTY() EBCHazardKind Kind = EBCHazardKind::Fire;
	UPROPERTY() FVector_NetQuantize Location = FVector::ZeroVector;
	/** Centimetres. */
	UPROPERTY() float Radius = 100.f;
	/** Server clock. */
	UPROPERTY() float Start = 0.f;
	UPROPERTY() float Life = 10.f;

	/** Server only. */
	TWeakObjectPtr<AActor> Instigator;
	/** How many times it has already jumped from the first fire. */
	int32 Generation = 0;
	float NextSpread = 0.f;
};

USTRUCT()
struct FBCHazardArray : public FFastArraySerializer
{
	GENERATED_BODY()

	UPROPERTY() TArray<FBCHazard> Items;

	/** Not replicated: whom to tell about additions. */
	UPROPERTY(NotReplicated) TObjectPtr<UBCCombatWorldComponent> Owner = nullptr;

	void PostReplicatedAdd(const TArrayView<int32>& AddedIndices, int32 FinalSize);

	bool NetDeltaSerialize(FNetDeltaSerializeInfo& DeltaParms)
	{
		return FFastArraySerializer::FastArrayDeltaSerialize<FBCHazard, FBCHazardArray>(Items, DeltaParms, *this);
	}
};

template <>
struct TStructOpsTypeTraits<FBCHazardArray> : public TStructOpsTypeTraitsBase2<FBCHazardArray>
{
	enum
	{
		WithNetDeltaSerializer = true
	};
};

/** On the game state: every fire, gas cloud and blast in the world, for everyone including those who join later. Damage to anything goes through here. */
UCLASS()
class BCCOMBAT_API UBCCombatWorldComponent : public UActorComponent, public IBCCombatWorldInterface, public IBCSaveable
{
	GENERATED_BODY()

public:
	UBCCombatWorldComponent();

	static UBCCombatWorldComponent* Find(const UWorld* World);

	virtual void OnRegister() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	// IBCCombatWorldInterface
	virtual void Explode(const FVector& Location, float Radius, float Damage, AActor* Instigator, FName Weapon) override;
	virtual void StartFire(const FVector& Location, float Radius, float Seconds, AActor* Instigator) override;
	virtual void ReleaseGas(const FVector& Location, float Radius, float Seconds, AActor* Instigator) override;
	virtual void PutOutFires(const FVector& Location, float Radius) override;
	virtual AActor* BreakWall(const FTransform& Where, const FVector& HalfExtent, const FVector& Push) override;
	virtual AActor* PlantDynamite(const FVector& Location, const FRotator& Rotation, float Fuse, AActor* Instigator) override;
	virtual float DealDamage(AActor* Target, const FBCDamageInfo& Info) override;
	virtual void SetWeather(float InWetness, const FVector& InWind) override;
	virtual void SetFriendlyFire(bool bEnabled) override;
	virtual bool GetFriendlyFire() const override { return bFriendlyFire; }
	virtual bool IsBurning(const FVector& Location) const override;
	virtual bool IsGassed(const FVector& Location) const override;

	// IBCSaveable: the rules of this game
	virtual FName GetSaveName() const override { return FName(TEXT("combat")); }
	virtual FString WriteSave() const override;
	virtual void ReadSave(const FString& Text, int32 Version) override;

	bool IsFriendlyFire() const { return bFriendlyFire; }
	void OnHazardArrived(const FBCHazard& Hazard);
	/** Raises an event on the bus of this machine. Combat.* only on the server, CombatFX.* everywhere. */
	static void Raise(const UWorld* World, const FGameplayTag& Tag, AActor* Instigator, AActor* Target, const FVector& Location, FName Name, float Amount);

private:
	/** A blast that will reach its target when the shock wave gets there. */
	struct FPendingBlast
	{
		FVector Location = FVector::ZeroVector;
		float Radius = 0.f;
		float Damage = 0.f;
		double Time = 0.0;
		TWeakObjectPtr<AActor> Instigator;
		FName Weapon;
	};

	void AddHazard(EBCHazardKind Kind, const FVector& Location, float Radius, float Seconds, AActor* Instigator, int32 Generation);
	void Detonate(const FPendingBlast& Blast);
	void ServerStep(double Time);
	void Spread(int32 Index, double Time);
	void Draw(float DeltaTime, double Time);
	float GetGasRadius(const FBCHazard& Gas, double Time) const;

	UPROPERTY(Replicated) FBCHazardArray Hazards;
	/** Wind carries smoke and gas the same way on every screen. */
	UPROPERTY(Replicated) FVector_NetQuantize Wind = FVector(60.f, 20.f, 0.f);
	UPROPERTY(Replicated) float Wetness = 0.f;
	UPROPERTY(Replicated) bool bFriendlyFire = true;

	TArray<FPendingBlast> Pending;
	TMap<int32, float> DrawDebt;
	double NextStep = 0.0;
};
