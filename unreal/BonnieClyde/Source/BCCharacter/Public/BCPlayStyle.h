#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "UObject/Interface.h"
#include "BCPlayStyle.generated.h"

class UAnimationAsset;
class UAnimSequenceBase;
class UGroomAsset;
class UGroomBindingAsset;
class UPhysicsAsset;
class UPoseSearchDatabase;
class USkeletalMesh;
class UStaticMesh;

/** How one member of the cast moves. Speeds in cm/s. Comes from Content/Data/cast.json unless a cast provider says otherwise. */
USTRUCT(BlueprintType)
struct BCCHARACTER_API FBCPlayStyle
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Move") float Walk = 150.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Move") float Run = 390.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Move") float Sprint = 590.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Move") float Crouch = 150.f;
	/** Seconds of sprinting. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Move") float StaminaSeconds = 9.f;
	/** Radians per second at walking pace. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Move") float Turn = 10.f;

	/** 0 to 1 each. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gait") float Limp = 0.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gait") float Sway = 0.3f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gait") float Swagger = 0.2f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Gait") float Stoop = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mods") TMap<FName, float> Mods;

	float Mod(FName Key) const
	{
		const float* Found = Mods.Find(Key);
		return Found ? *Found : 1.f;
	}
};

/** One clip of the animation set. */
USTRUCT(BlueprintType)
struct BCCHARACTER_API FBCClip
{
	GENERATED_BODY()

	/** A sequence made in place, or a montage. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clip") TObjectPtr<UAnimSequenceBase> Animation = nullptr;
	/** Ground speed the feet were animated for, cm/s. 0 for clips that stand still. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clip") float Speed = 0.f;
	/** Walk cycles in one loop, so that different clips stay in step. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clip") int32 Cycles = 1;
};

/** Every movement clip and action clip of one skeleton. Clip names are listed in docs/unreal/character.md. Missing clips are replaced by procedural poses. */
UCLASS(BlueprintType)
class BCCHARACTER_API UBCAnimSet : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation") TMap<FName, FBCClip> Clips;

	/** Motion matching for standing and for crouched movement. Used when set and indexed; Clips otherwise. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation") TObjectPtr<UPoseSearchDatabase> StandingDatabase = nullptr;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Animation") TObjectPtr<UPoseSearchDatabase> CrouchedDatabase = nullptr;

	const FBCClip* Find(FName Name) const
	{
		const FBCClip* Found = Clips.Find(Name);
		return Found && Found->Animation ? Found : nullptr;
	}
};

/** One set of clothes: skinned pieces that follow the body. */
USTRUCT(BlueprintType)
struct BCCHARACTER_API FBCOutfit
{
	GENERATED_BODY()

	/** Skinned to the body skeleton. Cloth painted on a piece (skirts, coat tails) is simulated near the camera. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit") TArray<TSoftObjectPtr<USkeletalMesh>> Pieces;
	/** Material slots of the body that this outfit covers completely; hidden so that skin does not poke through. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Outfit") TArray<FName> HiddenBodySlots;
};

/** Everything needed to show one person. Cast members come from contributor 2; anybody else may make these too. */
UCLASS(BlueprintType)
class BCCHARACTER_API UBCCharacterBody : public UDataAsset
{
	GENERATED_BODY()

public:
	/** Bones as in docs/BLENDER.md: hips spine chest neck head jaw shoulder_l upper_arm_l lower_arm_l hand_l upper_leg_l lower_leg_l foot_l toe_l and _r. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Body") TSoftObjectPtr<USkeletalMesh> Body;
	/** Null when the head is part of Body. Carries the face morph targets. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Body") TSoftObjectPtr<USkeletalMesh> Head;
	/** Null uses the one of the mesh. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Body") TSoftObjectPtr<UPhysicsAsset> Physics;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Body") TSoftObjectPtr<UBCAnimSet> AnimSet;
	/** Standing height divided by 178 cm; scales the mesh only when the model is not already at its real size. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Body") float Scale = 1.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hair") TArray<TSoftObjectPtr<UGroomAsset>> Grooms;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hair") TArray<TSoftObjectPtr<UGroomBindingAsset>> GroomBindings;
	/** Hair as cards or a sculpted mesh, for machines and distances without strands. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hair") TSoftObjectPtr<USkeletalMesh> HairMesh;

	/** The same hair with fewer and wider strands, for level of detail 1, 2 and beyond of the body. The engine's own reduction would make people bald. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Hair") TArray<TSoftObjectPtr<USkeletalMesh>> HairLevels;

	/** The first one is worn when none is named. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clothes") TMap<FName, FBCOutfit> Outfits;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clothes") FName DefaultOutfit;
	/** Rigid, on the head bone (socket "hat" if the skeleton has one). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clothes") TMap<FName, TSoftObjectPtr<UStaticMesh>> Hats;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clothes") FName DefaultHat;
	/** Skinned, over the lower face. The entry "bandana" is used when a mask has no entry of its own. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Clothes") TMap<FName, TSoftObjectPtr<USkeletalMesh>> Masks;
};

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class UBCCastProvider : public UInterface
{
	GENERATED_BODY()
};

/**
 * Where the Cast files plug in. Implement it on a UObject (a UGameInstanceSubsystem works well) and call UBCPlayStyleSubsystem::SetProvider.
 * Every function may return false to keep the default.
 */
class IBCCastProvider
{
	GENERATED_BODY()

public:
	/** Default: Content/Data/cast.json. */
	virtual bool GetPlayStyle(FName CastId, FBCPlayStyle& OutStyle) const = 0;
	/** Default: /Game/Generated/Characters/DA_Body_<id>. */
	virtual bool GetBody(FName CastId, TSoftObjectPtr<UBCCharacterBody>& OutBody) const = 0;
};

/** Looks up play styles and bodies by id. The same on every machine. */
UCLASS()
class BCCHARACTER_API UBCPlayStyleSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static UBCPlayStyleSubsystem* Get(const UObject* WorldContext);

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	void SetProvider(TScriptInterface<IBCCastProvider> NewProvider);

	/** Never fails: unknown ids get an ordinary person. The reference stays valid until the provider changes. */
	const FBCPlayStyle& GetStyle(FName CastId);
	TSoftObjectPtr<UBCCharacterBody> GetBody(FName CastId) const;

	/** The ten ids in cast.json, in order. */
	const TArray<FName>& GetCastIds() const { return CastIds; }
	bool IsCast(FName Id) const { return CastIds.Contains(Id); }

private:
	UPROPERTY() TScriptInterface<IBCCastProvider> Provider;
	/** Pointers, so that growing the map does not move a style somebody still refers to. */
	TMap<FName, TUniquePtr<FBCPlayStyle>> Styles;
	TArray<FName> CastIds;
};
