#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interfaces/BCCombatInterface.h"
#include "BCBuildingDoors.generated.h"

class USceneComponent;
class UStaticMeshComponent;

/**
 * The moving doors of one building. Not replicated: each machine makes them for the buildings near its players from the same data, and moves
 * them by the replicated bits in UBCInteractionStateComponent.
 */
UCLASS(NotPlaceable, Transient)
class BCINTERACTION_API ABCBuildingDoors : public AActor, public IBCDamageableInterface
{
	GENERATED_BODY()

public:
	ABCBuildingDoors();

	/** Place index in the service. */
	void Setup(int32 InPlace);
	/** Inner doors only exist while somebody is near. */
	void SetInner(bool bOn);
	/** The replicated bits of a door changed. */
	void Refresh(int32 Door, bool bAnimate);
	int32 GetPlace() const { return Place; }

	virtual float ReceiveCombatDamage(const FBCDamageInfo& Info) override;
	virtual void Tick(float DeltaSeconds) override;

private:
	struct FLeaf
	{
		TWeakObjectPtr<UStaticMeshComponent> Mesh;
		/** Hinge, relative to the building; X runs along the closed leaf. */
		FTransform Hinge;
		/** Fits the mesh to the leaf. */
		FTransform Fit;
		/** 1, or -1 for the other half of a double door. */
		float Side = 1.f;
	};
	struct FDoor
	{
		int32 Index = 0;
		TArray<FLeaf> Leaves;
		/** 0 shut, 1 open, -1 open the other way. */
		float Now = 0.f;
		float Goal = 0.f;
		/** Seconds until a shut door stops people again. */
		float SolidIn = 0.f;
		bool bSolid = true;
		float Damage = 0.f;
	};

	void Build(int32 DoorIndex);
	void Pose(const FDoor& Door);
	void SetSolid(FDoor& Door, bool bSolid);
	bool IsSomebodyIn(const FDoor& Door) const;

	UPROPERTY(VisibleAnywhere, Category = "BC") TObjectPtr<USceneComponent> Root;
	UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> Components;

	int32 Place = INDEX_NONE;
	bool bInner = false;
	TArray<FDoor> Doors;
};
