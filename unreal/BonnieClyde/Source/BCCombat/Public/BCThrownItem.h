#pragma once

#include "GameFramework/Actor.h"
#include "BCThrownItem.generated.h"

class UProjectileMovementComponent;
class USphereComponent;
class UStaticMeshComponent;

/** Dynamite, a bottle of petrol or a gas bomb in the air or on the ground. The thrower sees a local copy at once, which the real one replaces. */
UCLASS()
class BCCOMBAT_API ABCThrownItem : public AActor
{
	GENERATED_BODY()

public:
	ABCThrownItem();

	/** Server. A zero velocity leaves it lying where it is. */
	static ABCThrownItem* Throw(UWorld* World, uint8 Weapon, const FVector& Location, const FRotator& Rotation, const FVector& Velocity, float Fuse, AActor* Thrower, uint16 ThrowId);
	/** The thrower's machine: looks the same, does nothing. */
	static ABCThrownItem* MakeGhost(UWorld* World, uint8 Weapon, const FVector& Location, const FVector& Velocity, AActor* Thrower);

	/** Server: something lit it. It never makes a fuse longer. */
	void SetOff(AActor* By, float Delay);
	uint8 GetWeapon() const { return Weapon; }

	virtual void Tick(float DeltaTime) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void PostNetReceiveVelocity(const FVector& NewVelocity) override;

protected:
	virtual void BeginPlay() override;

	UFUNCTION() void OnBounce(const FHitResult& Hit, const FVector& OldVelocity);
	UFUNCTION() void OnStop(const FHitResult& Hit);
	UFUNCTION() void OnRep_Resting();
	UFUNCTION() void OnRep_Weapon();

private:
	void ShowModel();
	void IgnoreThrower();
	void Burst(const FVector& Normal);

	UPROPERTY(VisibleAnywhere, Category = "BC") TObjectPtr<USphereComponent> Body;
	UPROPERTY(VisibleAnywhere, Category = "BC") TObjectPtr<UStaticMeshComponent> Model;
	UPROPERTY(VisibleAnywhere, Category = "BC") TObjectPtr<UProjectileMovementComponent> Flight;

	UPROPERTY(ReplicatedUsing = OnRep_Weapon) uint8 Weapon = 0;
	UPROPERTY(Replicated) uint16 ThrowId = 0;
	UPROPERTY(Replicated) TObjectPtr<AActor> Thrower = nullptr;
	/** Server clock. */
	UPROPERTY(Replicated) float FuseEnd = 0.f;
	UPROPERTY(ReplicatedUsing = OnRep_Resting) bool bResting = false;

	FVector StartVelocity = FVector::ZeroVector;
	FVector Spin = FVector::ZeroVector;
	bool bGhost = false;
	bool bBurst = false;
	float FuseDebt = 0.f;
};
