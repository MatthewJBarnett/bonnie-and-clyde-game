#pragma once

#include "BCBallistics.h"
#include "BCWeaponTypes.h"
#include "GameplayTagContainer.h"
#include "Subsystems/WorldSubsystem.h"
#include "BCCombatFXSubsystem.generated.h"

class UBCCombatVisuals;
class UDecalComponent;
class UInstancedStaticMeshComponent;
class UPointLightComponent;

/** Kinds of particle; each is drawn by one instanced mesh. */
enum class EBCParticle : uint8
{
	Smoke,
	Dust,
	Flame,
	Spark,
	Tracer,
	Flash,
	Gas,
	Blood,
	Chip,
	Glass,
	CasingPistol,
	CasingRifle,
	CasingShotgun,
	Arc,
	Count
};

struct FBCParticle
{
	FVector Location = FVector::ZeroVector;
	FVector Velocity = FVector::ZeroVector;
	FLinearColor Color = FLinearColor::White;
	FQuat Rotation = FQuat::Identity;
	FVector Spin = FVector::ZeroVector;
	float Age = 0.f;
	/** Not drawn yet: what lives for one frame gets that frame, however long it is. */
	bool bFresh = true;
	float Life = 1.f;
	float SizeStart = 10.f;
	float SizeEnd = 10.f;
	/** Length of a streak in centimetres; zero for round ones. */
	float Length = 0.f;
	float Gravity = 0.f;
	float Drag = 0.f;
	float Alpha = 1.f;
	float Seed = 0.f;
	/** Remaining bounces; below zero never collides. */
	int8 Bounces = -1;
	bool bResting = false;
};

/** Everything combat shows. Purely local: each machine draws from replicated state, so nothing here is sent. Absent on a dedicated server. */
UCLASS()
class BCCOMBAT_API UBCCombatFXSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	/** Null on a dedicated server. */
	static UBCCombatFXSubsystem* Get(const UObject* WorldContext);

	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	const UBCCombatVisuals* GetVisuals() const { return Visuals; }

	void Muzzle(const FVector& Location, const FVector& Direction, const FBCWeaponDef& Weapon, const FVector& Carried);
	void Casing(const FVector& Location, const FVector& Velocity, int32 Kind);
	/** Holes, dust, splinters, sparks and blood along the way, the tracer, and the crack past the listener's ear. */
	void Bullet(const FVector& MuzzleLocation, const FBCBulletPath& Path, const FBCWeaponDef& Weapon, bool bTracer, bool bOwnShot);
	void Impact(const FVector& Location, const FVector& Normal, EBCSurface Surface, float Strength, USceneComponent* AttachTo, const FVector& Incoming);
	void Blood(const FVector& Location, const FVector& Direction, float Strength);
	void Explosion(const FVector& Location, float Radius);
	void Scorch(const FVector& Location, float Radius);
	void Break(const FVector& Location, const FVector& Extent, FName Matter, const FVector& Push);
	void Flames(const FVector& Location, float Size, float Strength);
	void GasPuff(const FVector& Location, float Radius);
	void Fuse(const FVector& Location);
	void SetArc(const TArray<FVector>& Points);

	/** A fire keeps its light by asking for it again every frame. */
	void FireLight(int32 Key, const FVector& Location, float Radius, float Strength);
	/** Kick for the local camera from something heavy nearby. */
	void Shake(const FVector& Location, float Radius, float Strength);
	void SetWind(const FVector& InWind) { Wind = InWind; }

private:
	struct FPool
	{
		TArray<FBCParticle> Live;
		TWeakObjectPtr<UInstancedStaticMeshComponent> Mesh;
		int32 Limit = 256;
		/** No material of its own yet. */
		bool bPlain = false;
	};
	struct FLightSlot
	{
		TWeakObjectPtr<UPointLightComponent> Light;
		int32 Key = 0;
		float Left = 0.f;
		float Life = 0.f;
		float Peak = 0.f;
		bool bFresh = false;
	};

	void Add(EBCParticle Kind, const FBCParticle& Particle);
	void MakePools(UWorld& World);
	/** Every gun, scrap, cloud, hole and one flash before the camera behind the curtain: what the first shot needs is made then. */
	void ShowOnce(UWorld& World, const FTransform& Eye, TArray<TWeakObjectPtr<AActor>>& Out);
	void UpdatePool(EBCParticle Kind, float DeltaTime, const FVector& Eye, const FVector& Ahead);
	void Decal(FName Kind, const FVector& Location, const FVector& Normal, float Size, USceneComponent* AttachTo, float Life);
	void Flash(const FVector& Location, float Candela, float Radius, float Seconds, const FLinearColor& Color, int32 Key);
	void Niagara(FName Kind, const FVector& Location, const FVector& Direction, float Scale);
	void Tell(const FGameplayTag& Tag, const FVector& Location, FName Name, float Amount);
	bool GetEye(FVector& Eye, FVector& Ahead) const;

	UPROPERTY() TObjectPtr<const UBCCombatVisuals> Visuals;
	UPROPERTY() TObjectPtr<AActor> Stage;

	FPool Pools[static_cast<int32>(EBCParticle::Count)];
	TArray<FLightSlot> Lights;
	TArray<TWeakObjectPtr<UDecalComponent>> Decals;
	int32 NextDecal = 0;
	FRandomStream Random;
	FVector Wind = FVector(60.f, 20.f, 0.f);
};
