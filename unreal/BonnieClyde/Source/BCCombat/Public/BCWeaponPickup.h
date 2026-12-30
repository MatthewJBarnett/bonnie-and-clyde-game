#pragma once

#include "BCWeaponParts.h"
#include "GameFramework/Actor.h"
#include "Interfaces/BCInteractionInterface.h"
#include "BCWeaponPickup.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UBCCombatComponent;

/** A weapon on the ground. Walking over it takes the ammunition for a gun one already has; anything else is taken on request. */
UCLASS()
class BCCOMBAT_API ABCWeaponPickup : public AActor, public IBCInteractableInterface
{
	GENERATED_BODY()

public:
	ABCWeaponPickup();

	/** Server. */
	static ABCWeaponPickup* Drop(UWorld* World, uint8 Weapon, uint8 Mods, int32 Clip, int32 Loose, const FVector& Location, float Yaw);
	/** Server. The nearest one within two metres. */
	static bool TakeNearest(UBCCombatComponent* Taker);

	UFUNCTION(BlueprintPure, Category = "BC") FName GetWeaponId() const;

	// ---- IBCInteractableInterface
	virtual void GetInteractOptions(const APawn* By, TArray<FBCInteractOption>& Out) const override;
	virtual FText GetInteractName() const override;
	virtual bool OnInteract(APawn* By, FName Action, int32 Payload, FText& OutMessage) override;

	/** Left behind by the crew. If nobody comes back for it, somebody else has found it. */
	void MarkLeftBehind();
	virtual void LifeSpanExpired() override;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void BeginPlay() override;
	UFUNCTION() void OnRep_Weapon();
	UFUNCTION() void OnTouched(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

private:
	void ShowModel();
	bool GiveTo(UBCCombatComponent* Taker, bool bOnlyAmmo);

	UPROPERTY(VisibleAnywhere, Category = "BC") TObjectPtr<USphereComponent> Touch;
	UPROPERTY(VisibleAnywhere, Category = "BC") TObjectPtr<UStaticMeshComponent> Model;
	UPROPERTY(ReplicatedUsing = OnRep_Weapon) uint8 Weapon = 0;

	FBCWeaponParts Pieces;
	uint8 Mods = 0;
	int32 Clip = 0;
	int32 Loose = 0;
	bool bLeftBehind = false;
};
