#pragma once

#include "GameFramework/Actor.h"
#include "BCTrafficVisual.generated.h"

class UBoxComponent;
class UBCPopulationAsset;
class USkeletalMeshComponent;
class USpotLightComponent;
class UStaticMeshComponent;
struct FBCCarView;

/** The picture of a traffic or parked car on this machine. Never replicated; solid, so that people and cars do not pass through it. */
UCLASS(NotPlaceable, Transient)
class BCAI_API ABCTrafficVisual : public AActor
{
	GENERATED_BODY()

public:
	ABCTrafficVisual();

	/** Takes the shape of a model. Cheap when it already has it. */
	void Dress(const FBCCarView& View, const UBCPopulationAsset& Asset);
	void Move(const FBCCarView& View, float DeltaTime, double DistanceToEye, bool bFirst);
	/** Not solid at once, gone a moment later: by then the real vehicle has arrived. */
	void Retire();
	bool IsRetired() const { return RetiredFor > 0.4f; }
	void AgeRetired(float DeltaTime);
	void Reuse();
	/** Same shape: only the paint and the driver are new. */
	bool Fits(const FBCCarView& View) const;
	/** Chooses the mesh for this distance. */
	void SetDetail(const UBCPopulationAsset& Asset, double DistanceToEye);

private:
	UPROPERTY() TObjectPtr<UBoxComponent> Solid;
	UPROPERTY() TObjectPtr<UStaticMeshComponent> Body;
	/** The pieces of a model that has no merged body. */
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Pieces;
	UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Wheels;
	UPROPERTY() TObjectPtr<USkeletalMeshComponent> Driver;
	UPROPERTY() TArray<TObjectPtr<USkeletalMeshComponent>> DriverClothes;
	UPROPERTY() TObjectPtr<USpotLightComponent> Lamps;

	/** Paint, dust and lamps as custom primitive data, in the slots BCVehicles uses for the real ones. */
	void Colour(UStaticMeshComponent& Mesh, FColor Lacquer, float Dirt) const;
	void SetLampGlow(float Glow);
	/** A person is a dozen skinned meshes: made when somebody can see them behind the glass, and hidden again further off. */
	void ShowDriver(bool bShow);

	/** The number of the car: who sits at the wheel. */
	int32 Key = INDEX_NONE;
	int32 Model = INDEX_NONE;
	/** The model that is shown, another one only when this one has no mesh. */
	int32 Drawn = INDEX_NONE;
	float LampGlow = -1.f;
	int32 Paint = INDEX_NONE;
	bool bStandIn = false;
	/** 0 near, 1 to 3 the lighter meshes. */
	int32 FarLevel = 0;
	bool bParked = false;
	/** Shown now; dressed for this paint; there is one at all. */
	bool bDriver = false;
	bool bDriverDressed = false;
	bool bDriven = false;
	float WheelRadius = 36.f;
	float WheelTurn = 0.f;
	float LastSpeed = 0.f;
	float Pitch = 0.f;
	float Bounce = 0.f;
	float RetiredFor = 0.f;
	/** The ground under the front and the rear axle against the lane there: found, and shown. */
	double GroundFound[2] = { 0.0, 0.0 };
	double GroundShown[2] = { 0.0, 0.0 };
	float GroundTimer = 0.f;
	/** Parked, and all four wheels have found the ground. */
	bool bStands = false;
	/** Time of the frames that were left out far away. */
	float Owed = 0.f;
	FVector Offset = FVector::ZeroVector;
	FVector LastTarget = FVector::ZeroVector;
};
