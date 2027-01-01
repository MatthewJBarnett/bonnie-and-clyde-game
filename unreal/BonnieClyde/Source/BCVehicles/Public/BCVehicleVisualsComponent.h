#pragma once

#include "BCVehicleTypes.h"
#include "Components/ActorComponent.h"
#include "BCVehicleVisualsComponent.generated.h"

class ABCVehicle;
class ABCVehicleEffects;
class UBCTeamComponent;
class UBCModelAsset;
class UInstancedStaticMeshComponent;
class UPointLightComponent;
class USpotLightComponent;
class UStaticMeshComponent;
class UTextRenderComponent;
struct FBCModelPart;
struct FHitResult;
struct FStreamableHandle;
class UStaticMesh;

/**
 * What a vehicle looks like, on every machine: parts, wheels, doors, glass, dents, holes, lamps, smoke and tracks. Everything follows from the
 * replicated state of ABCVehicle, so a late joiner sees the same wreck. On a server without a screen it only keeps the parts that bullets hit.
 */
UCLASS()
class BCVEHICLES_API UBCVehicleVisualsComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	/** Size of the fire that is shown, 0 to 1. */
	float GetFire() const { return FireNow; }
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
	/** A point of the car at rest, in vehicle space, carried along by this part: where it is now in the world. False when the part is not on show. */
	bool GetPointOnPart(EBCPart Part, const FVector& AtRest, FVector& OutWorld) const;
	/** Bounds in vehicle space, at rest. Invalid when there is no such part. */
	FBox GetPartBox(EBCPart Part) const;
	/** Server: the first sheet of this car that a line meets, used from the far side to find where a bullet comes out. */
	bool TraceBack(const FVector& From, const FVector& To, FHitResult& OutHit, EBCPart& OutPart) const;

	/** By its name in the model, such as "tongue". Null when the model has none or is still on its way. */
	UStaticMeshComponent* FindNamedPart(const TCHAR* Name) const;
	/** A marked point of the model at rest, in vehicle space: hitch_l, seat_0. */
	bool GetMark(FName Name, FTransform& OutPose) const;
	/** One of the far models is on show, whose parts do not move except for the wheels. */
	bool IsFar() const { return FarLevel > 0; }
	/** Its real model is on show, not the boxes. */
	bool HasModel() const { return Art != nullptr; }

private:
	static constexpr int32 FarLevels = 3;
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
		/** As in the model: fender_fl, door_fl_glass, hood_l. */
		FString Name;
		/** The sound mesh, its bounds in vehicle space, and what stands in its place now: nothing, d1, d1r, d2. */
		TWeakObjectPtr<UStaticMesh> Whole;
		FBox Box = FBox(ForceInit);
		FString Broken;
		/** 0 sound, 1 hurt, 2 ruined. */
		int32 Step = 0;
		/** Cracks and splinters of a pane: solid, so they are a mesh of their own. */
		TWeakObjectPtr<UStaticMeshComponent> Cracks;
		/** False when it is lost or shot out. Distance hides parts as well, see ApplyVisibility. */
		bool bShown = true;
	};
	/** Rust and lime of a radiator that has boiled over, on top of a part. */
	struct FStain
	{
		TWeakObjectPtr<UStaticMeshComponent> Mesh;
		int32 Host = INDEX_NONE;
	};

	ABCVehicle* GetVehicle() const;
	ABCVehicleEffects* GetEffects() const;
	void ClearParts();
	void BuildFromArt(const UBCModelAsset& Art);
	void BuildStandIn();
	/** Gives a wagon its team, and takes it from anything else. */
	void BuildTeam();
	/** Nobody should see boxes while the real model is on its way. */
	void HideStandIn(bool bHide);
	/** Waits for the model that is on its way. */
	void TakeNow();
	/** Shows this model, or the whole one most like it when a part or a material of it is missing. */
	void Ask(FName Car);
	/** The model that was asked for has been loaded, or has failed. */
	void Arrived();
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

	/** Loads a model of this car in the background. False when it does not exist: then everything stays as it was without it. */
	bool Fetch(const FString& Model, TFunction<void(UBCVehicleVisualsComponent&, const UBCModelAsset&)> Then);
	UStaticMeshComponent* AddExtra(UStaticMesh* Mesh, USceneComponent* Parent, const FTransform& Pose, EBCPart Paint);
	/** The meshes for hurt and ruined parts, from dents, glass, lamps and tyres. The same on every machine. */
	void RefreshSteps();
	/** The best mesh there is for a part: <part>_<suffix>. */
	const FBCModelPart* FindBroken(const FPiece& Piece, const FString& Suffix) const;
	void PushDents();
	void RefreshStains();
	/** A firm's name on the doors of vans that carry none in their model. */
	void RefreshLetters();
	/** Whole model near, one mesh and wheels far away. */
	void UpdateDetail(float Distance);
	void ShowFar(int32 Level);
	void ApplyVisibility();
	/** Asked for with RefreshHoles, done at most once a frame and only while somebody is near enough to see them. */
	void RebuildHoles();
	int32 PlaceOfDirt() const;

	TArray<FPiece> Pieces;
	TSharedPtr<FStreamableHandle> Loading;
	FName LoadedModel;
	/** The model that is shown. Another one than LoadedModel only when that is broken. */
	FName Drawn;
	/** Its boxes are hidden, and its model is on the way. */
	bool bUnseen = false;
	UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> Meshes;
	/** Part in the low byte (255: all parts that never move by themselves), mesh in the high one (255: the painted hole on a plane). */
	UPROPERTY(Transient) TMap<uint16, TObjectPtr<UInstancedStaticMeshComponent>> HoleMeshes;
	/** Held so that the meshes that are not shown at the moment stay loaded. */
	UPROPERTY(Transient) TObjectPtr<const UBCModelAsset> Art;
	UPROPERTY(Transient) TObjectPtr<const UBCModelAsset> DamageArt;
	UPROPERTY(Transient) TObjectPtr<const UBCModelAsset> BurntArt;
	UPROPERTY(Transient) TArray<TObjectPtr<const UBCModelAsset>> FarArt;
	/** The body and up to four wheels for the distance. */
	UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> FarMeshes;
	UPROPERTY(Transient) TArray<TObjectPtr<USpotLightComponent>> HeadLights;
	UPROPERTY(Transient) TObjectPtr<UPointLightComponent> TailLight;
	UPROPERTY(Transient) TObjectPtr<UPointLightComponent> DashLight;
	UPROPERTY(Transient) TObjectPtr<UTextRenderComponent> PlateText;
	/** Horses or mules, for a wagon. */
	UPROPERTY(Transient) TObjectPtr<UBCTeamComponent> Team;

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
	float EffectDebt[8] = { 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f, 0.f };
	/** Fire on the car, its smoke, sparks and light. Strength 0 to 1 comes from how far it has burnt, not from a clock. */
	void TickFire(class ABCVehicleEffects& Effects, float DeltaSeconds, float Distance);
	void ClearSoot();
	void TickSoot(const FVector& Bay, double HoodTop, double Wide);
	UPROPERTY(Transient) TObjectPtr<class UPointLightComponent> FireLight;
	/** Blackened paint round the gaps, on while the car is not burnt out. */
	UPROPERTY(Transient) TArray<TObjectPtr<class UDecalComponent>> Soot;
	/** 0 to 1, follows what is wanted within seconds: no fire is there at once, and none goes out at once. */
	float FireNow = 0.f;
	float BurntSeconds = 0.f;

	TArray<TSharedPtr<FStreamableHandle>> Fetching;
	TArray<FStain> Stains;
	struct FLetter
	{
		TWeakObjectPtr<UInstancedStaticMeshComponent> Paint;
		int32 Host = INDEX_NONE;
	};
	TArray<FLetter> Letters;
	FTransform FarRest[5];
	int32 FarLevel = 0;
	/** Within 40 m: seats, engine, steering wheel, plate and bullet holes. */
	bool bNear = true;
	bool bFarAsked = false;
	bool bDamageAsked = false;
	bool bBurntAsked = false;
	/** The burnt-out model is on show. */
	bool bBurnt = false;
	bool bBoiled = false;
	bool bHolesDirty = false;
	bool bRolling[4] = { false, false, false, false };
	/** Hub above the road on a flat tyre, from its mesh. 0: unknown. */
	float FlatHeight[4] = { 0.f, 0.f, 0.f, 0.f };
	float WreckLift = 0.f;
	int32 DirtPlace = INDEX_NONE;
	uint8 DirtThen = 0;
};
