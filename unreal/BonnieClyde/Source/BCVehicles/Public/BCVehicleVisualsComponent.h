#pragma once

#include "BCVehicleTypes.h"
#include "Components/ActorComponent.h"
#include "BCVehicleVisualsComponent.generated.h"

class ABCVehicle;
class ABCVehicleEffects;
class UBCModelAsset;
class UInstancedStaticMeshComponent;
class UPointLightComponent;
class USpotLightComponent;
class UStaticMeshComponent;
class UTextRenderComponent;
struct FStreamableHandle;

/**
 * What a vehicle looks like, on every machine: parts, wheels, doors, glass, dents, holes, lamps, smoke and tracks. Everything follows from the
 * replicated state of ABCVehicle, so a late joiner sees the same wreck. On a server without a screen it only keeps the parts that bullets hit.
 */
UCLASS()
class BCVEHICLES_API UBCVehicleVisualsComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UBCVehicleVisualsComponent();

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Loads the parts of the model named in the look; a stand-in is shown until then. */
	void Build();
	/** Paint, plate, dents, holes and condition again. */
	void Refresh();
	void ConditionChanged();
	void RefreshHoles();
	void RefreshDents();
	void TickVisuals(float DeltaSeconds);

	EBCPart FindPart(const UActorComponent* Component) const;
	bool HasPart(EBCPart Part) const;
	/** World space; the vehicle's own when it has no such part. */
	FTransform GetPartTransform(EBCPart Part) const;
	/** Bounds in vehicle space, at rest. Invalid when there is no such part. */
	FBox GetPartBox(EBCPart Part) const;

private:
	struct FPiece
	{
		TWeakObjectPtr<UStaticMeshComponent> Mesh;
		EBCPart Part = EBCPart::Other;
		/** -1 none, else front, rear, left, right. */
		int32 Pane = INDEX_NONE;
		/** Relative to the parent component, closed and at rest. */
		FTransform Rest;
		/** Relative to the vehicle, closed and at rest. */
		FTransform InCar;
		/** Which way this door or lid swings. */
		float Swing = 0.f;
		float Open = 0.f;
	};

	ABCVehicle* GetVehicle() const;
	ABCVehicleEffects* GetEffects() const;
	void ClearParts();
	void BuildFromArt(const UBCModelAsset& Art);
	void BuildStandIn();
	void AddPiece(UStaticMeshComponent* Mesh, FName Name);
	const FPiece* FindMain(EBCPart Part) const;
	void SetCollision(UStaticMeshComponent& Mesh) const;
	void PushPaint();
	void PaintMesh(UStaticMeshComponent& Mesh, EBCPart Part) const;
	void TickWheels(float DeltaSeconds, float Distance);
	void TickLids(float DeltaSeconds);
	void TickLamps(float DeltaSeconds, float Distance);
	void TickEffects(float DeltaSeconds, float Distance);
	void ThrowPart(const FPiece& Piece);

	TArray<FPiece> Pieces;
	TSharedPtr<FStreamableHandle> Loading;
	FName LoadedModel;
	UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> Meshes;
	UPROPERTY(Transient) TMap<uint8, TObjectPtr<UInstancedStaticMeshComponent>> HoleMeshes;
	UPROPERTY(Transient) TArray<TObjectPtr<USpotLightComponent>> HeadLights;
	UPROPERTY(Transient) TObjectPtr<UPointLightComponent> TailLight;
	UPROPERTY(Transient) TObjectPtr<UTextRenderComponent> PlateText;

	/** What is on show now: changes against it make noise and debris. */
	FBCVehicleCondition Shown;
	bool bLive = false;

	float WheelSpin[4] = { 0.f, 0.f, 0.f, 0.f };
	float WheelLift[4] = { 0.f, 0.f, 0.f, 0.f };
	bool bWheelGround[4] = { false, false, false, false };
	FVector WheelContact[4] = { FVector::ZeroVector, FVector::ZeroVector, FVector::ZeroVector, FVector::ZeroVector };
	FVector WheelNormal[4] = { FVector::UpVector, FVector::UpVector, FVector::UpVector, FVector::UpVector };
	FVector LastMark[4] = { FVector::ZeroVector, FVector::ZeroVector, FVector::ZeroVector, FVector::ZeroVector };
	bool bMarking[4] = { false, false, false, false };
	float Glow = 0.f;
	float TailGlow = 0.f;
	float EffectDebt[6] = { 0.f, 0.f, 0.f, 0.f, 0.f, 0.f };
	float BurntSeconds = 0.f;
};
