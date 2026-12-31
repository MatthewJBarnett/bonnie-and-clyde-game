#pragma once

#include "GameFramework/Actor.h"
#include "BCVehicleEffects.generated.h"

class UBCModelAsset;
class UBCVehicleEffectsAsset;
class UInstancedStaticMeshComponent;

/** Smoke, fire, dust, sparks and tyre tracks of every vehicle on this machine, in four draw calls. Local, never replicated; made by UBCVehicleSubsystem. */
UCLASS(NotPlaceable, Transient)
class BCVEHICLES_API ABCVehicleEffects : public AActor
{
	GENERATED_BODY()

public:
	ABCVehicleEffects();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** A soft cloud that grows from Size to EndSize (cm across) and fades. Rise is its upward acceleration. */
	void Smoke(const FVector& Location, const FVector& Velocity, const FLinearColor& Color, float Opacity, float Size, float EndSize, float Life, float Rise, float Glow = 0.f);
	/** Tongues of fire that come out at Root and lick upwards, Width cm across and twice as high. They lean with the wind, and by Out away from the gap they come from. Velocity is that of what burns. */
	void Flame(const FVector& Root, const FVector& Velocity, float Width, float Life, float Opacity = 1.f, const FVector& Out = FVector::ZeroVector);
	/** One glowing flake that goes up with the hot air. */
	void Ember(const FVector& Location, const FVector& Velocity, float Size, float Life);
	/** Falling solid bits. Glow makes sparks of them. */
	void Bits(const FVector& Location, const FVector& Velocity, float Spread, const FLinearColor& Color, float Size, int32 Count, float Life, float Glow);
	/** One stretch of tyre mark from A to B on the ground. */
	void Mark(const FVector& A, const FVector& B, const FVector& Normal, float Width, float Strength, float Mud);
	void Explosion(const FVector& Location, float Scale);

	const UBCVehicleEffectsAsset* GetAsset() const { return Asset; }
	/** The bullet holes as meshes, one part each. Null until they have been imported. */
	const UBCModelAsset* GetHoleArt() const { return HoleArt; }

private:
	/** Behind the curtain: one cloud, one flame, a few bits, so that the first car does not have to wait for them. */
	void ShowOnce(UWorld& World, const FTransform& Eye, TArray<TWeakObjectPtr<AActor>>& Out);

	struct FParticle
	{
		FVector Location = FVector::ZeroVector;
		FVector Velocity = FVector::ZeroVector;
		FLinearColor Color = FLinearColor::White;
		float Opacity = 0.f;
		float Size = 0.f;
		float EndSize = 0.f;
		float Age = 0.f;
		/** 0 is free. */
		float Life = 0.f;
		float Rise = 0.f;
		float Seed = 0.f;
		/** Smoke: light of the fire below it. 0 to 1, above 1 the whole ball burns. */
		float Glow = 0.f;
		FVector Out = FVector::ZeroVector;
		FQuat Spin = FQuat::Identity;
	};

	struct FPool
	{
		TArray<FParticle> Items;
		TArray<FTransform> Poses;
		int32 Next = 0;
		int32 Alive = 0;
	};

	UInstancedStaticMeshComponent* MakeComponent(const TCHAR* Name, int32 CustomFloats);
	void Fill(UInstancedStaticMeshComponent* Component, FPool& Pool, int32 Count);
	FParticle& Take(FPool& Pool);
	void TickClouds(UInstancedStaticMeshComponent* Component, FPool& Pool, float DeltaSeconds, const FVector& Eye, bool bFlame);
	void TickBits(float DeltaSeconds);

	UPROPERTY(Transient) TObjectPtr<UBCVehicleEffectsAsset> Asset;
	UPROPERTY(Transient) TObjectPtr<UBCModelAsset> HoleArt;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> SmokeMesh;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> FlameMesh;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> BitsMesh;
	UPROPERTY() TObjectPtr<UInstancedStaticMeshComponent> TrackMesh;

	FPool SmokePool;
	FPool FlamePool;
	FPool BitsPool;
	int32 NextTrack = 0;
	int32 TrackCount = 0;
	FVector Wind = FVector::ZeroVector;
	double NextWind = 0.0;
};
