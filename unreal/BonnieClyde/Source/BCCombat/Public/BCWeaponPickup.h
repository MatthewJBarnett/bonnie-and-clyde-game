#pragma once

#include "BCWeaponParts.h"
#include "GameFramework/Actor.h"
#include "Interfaces/BCInteractionInterface.h"
#include "BCWeaponPickup.generated.h"

class USphereComponent;
class UStaticMeshComponent;
class UBCCombatComponent;

/** A weapon on the ground. A player who walks over it has it: the rounds, when they have such a gun already. */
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
	void MarkLeftBehind(AActor* By);
	virtual void LifeSpanExpired() override;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void BeginPlay() override;
	UFUNCTION() void OnRep_Weapon();
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	void ShowModel();
	/** Server, five times a second. By distance: the capsules of people do not feel the channel "Pickup". */
	void LookForFeet();
	bool GiveTo(UBCCombatComponent* Taker, bool bOnlyAmmo);

	UPROPERTY(VisibleAnywhere, Category = "BC") TObjectPtr<USphereComponent> Touch;
	UPROPERTY(VisibleAnywhere, Category = "BC") TObjectPtr<UStaticMeshComponent> Model;
	UPROPERTY(ReplicatedUsing = OnRep_Weapon) uint8 Weapon = 0;

	FBCWeaponParts Pieces;
	uint8 Mods = 0;
	int32 Clip = 0;
	int32 Loose = 0;
	bool bLeftBehind = false;
	/** Whoever has put it down does not take it again before they have stepped away. */
	TWeakObjectPtr<AActor> Leaver;
	FTimerHandle FeetTimer;
};
