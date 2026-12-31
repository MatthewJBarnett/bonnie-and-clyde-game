#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "BCAppearanceComponent.generated.h"

class ABCCharacter;
class UStaticMeshComponent;
class UBCAnimSet;
class UBCStandInBody;
class UBCCharacterBody;
class UMeshComponent;
class USkeletalMesh;
class USkeletalMeshComponent;
struct FBCLook;
struct FStreamableHandle;

/**
 * Turns the replicated look into meshes, on each machine: body, head, clothes, hair, hat and mask. Loads in the background.
 * Dirt, blood, water and wounds go to the materials as custom primitive data:
 * 0 dirt, 1 blood, 2 wet, 3 pallor, then three wounds of four floats from index 4 (position in the reference pose in cm, radius).
 */
UCLASS()
class BCCHARACTER_API UBCAppearanceComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UBCAppearanceComponent();

	void ApplyLook(const FBCLook& NewLook);

	UBCAnimSet* GetAnimSet() const { return AnimSet; }
	/** The mesh with the face morph targets. */
	USkeletalMeshComponent* GetFaceMesh() const;
	const TArray<TObjectPtr<USkeletalMeshComponent>>& GetFaceParts() const { return FaceParts; }
	/** The owner no longer sees his own head, hair and hat; everybody else and the shadows do. */
	void SetFirstPerson(bool bFirstPerson);
	bool IsHeadHidden() const { return bHeadHidden; }
	/** Taken off for a while: under a low roof. Each machine by itself. */
	void SetHatOff(bool bOff);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void LoadBody(FName CastId, bool bFallback);
	void OnBodyAsset(int32 Request, bool bFallback);
	void LoadParts();
	void OnParts(int32 Request);
	void Clear();
	USkeletalMeshComponent* AddFollower(USkeletalMesh* Asset, bool bHeadPart);
	void AddHair();
	/** Shows the hair that fits the level of detail of the body. */
	void PickHair();
	void AddHat();
	void UpdateSurface(float DeltaTime);
	void SetData(int32 Index, float Value);
	/** Somebody without a model is still somebody: visible, with a hat in their own colour. */
	void ShowStandIn();
	ABCCharacter* GetPerson() const;

	UPROPERTY(Transient) TObjectPtr<UBCCharacterBody> Body;
	UPROPERTY(Transient) TObjectPtr<UBCAnimSet> AnimSet;
	UPROPERTY(Transient) TArray<TObjectPtr<UMeshComponent>> Parts;
	UPROPERTY(Transient) TArray<TObjectPtr<UMeshComponent>> HeadParts;
	TWeakObjectPtr<UStaticMeshComponent> HatPart;
	bool bHatOff = false;
	/** Hair as a mesh, from full to thin. One of them is shown. */
	UPROPERTY(Transient) TArray<TObjectPtr<USkeletalMeshComponent>> HairParts;
	UPROPERTY(Transient) TObjectPtr<USkeletalMeshComponent> HeadMesh;
	/** Every skinned part with shapes of the face: head, teeth, beard, brows. */
	UPROPERTY(Transient) TArray<TObjectPtr<USkeletalMeshComponent>> FaceParts;

	UPROPERTY(Transient) TObjectPtr<UBCStandInBody> StandIn;
	/** Seconds without a body, a request for one or a stand-in. */
	float Bare = 0.f;

	FDelegateHandle GraphicsChanged;
	TSharedPtr<FStreamableHandle> Loading;
	FName CastId;
	FName Outfit;
	FName Hat;
	FName Mask;
	bool bMaskOn = false;
	bool bHeadHidden = false;
	/** Raised by every change, so that a late load of an old look is dropped. */
	int32 Current = 0;
	float Wet = 0.f;
	float LastData[16];
};
