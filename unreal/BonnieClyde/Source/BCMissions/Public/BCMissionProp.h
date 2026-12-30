#pragma once

#include "Engine/DataAsset.h"
#include "GameFramework/Actor.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCInteractionInterface.h"
#include "BCMissionProp.generated.h"

class ABCMissionRun;
class UBCModelAsset;
class UPointLightComponent;
class USphereComponent;
class UStaticMesh;
class UStaticMeshComponent;

/** Meshes for things that only missions use, made by Content/Python/bc/missions.py. */
UCLASS(BlueprintType)
class BCMISSIONS_API UBCMissionLook : public UDataAsset
{
	GENERATED_BODY()

public:
	/** Prop and item names from the mission data. Props that have a model under /Game/Generated/Art/props need no entry. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missions") TMap<FName, TSoftObjectPtr<UStaticMesh>> Things;
	/** Shown for an item nobody has made a picture of. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missions") TSoftObjectPtr<UStaticMesh> AnyItem;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Missions") TSoftObjectPtr<UStaticMesh> AnyProp;
};

UENUM()
enum class EBCMissionPropKind : uint8
{
	/** Something standing there. Can be broken. */
	Thing,
	/** Can be picked up by members. */
	Pickup,
	/** Invisible: a prompt at a place. */
	Prompt
};

/** A thing that belongs to a mission: scenery, something to take, or only a prompt. Members see the prompt, others see the thing. */
UCLASS()
class BCMISSIONS_API ABCMissionProp : public AActor, public IBCInteractableInterface, public IBCDamageableInterface
{
	GENERATED_BODY()

public:
	ABCMissionProp();

	/** Server, before FinishSpawning. */
	void Setup(ABCMissionRun* InRun, EBCMissionPropKind InKind, FName InModel, const FString& InLabel, float InHold, float InRange);
	bool IsBroken() const { return bBroken; }
	EBCMissionPropKind GetKind() const { return Kind; }
	/** Server. */
	void Break(AActor* By);

	// ---- IBCInteractableInterface
	virtual void GetInteractOptions(const APawn* By, TArray<FBCInteractOption>& Out) const override;
	virtual FText GetInteractName() const override;
	virtual bool GetInteractLocation(FVector& Out) const override;
	virtual bool OnInteract(APawn* By, FName Action, int32 Payload, FText& OutMessage) override;

	// ---- IBCDamageableInterface
	virtual float ReceiveCombatDamage(const FBCDamageInfo& Info) override;

	// ---- AActor
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	UFUNCTION() void OnRep_Broken();

	UPROPERTY(Replicated) TObjectPtr<ABCMissionRun> Run;
	UPROPERTY(Replicated) EBCMissionPropKind Kind = EBCMissionPropKind::Thing;
	UPROPERTY(Replicated) FName Model;
	UPROPERTY(Replicated) FString Label;
	UPROPERTY(Replicated) float Hold = 0.f;
	UPROPERTY(Replicated) float Range = 220.f;
	UPROPERTY(ReplicatedUsing = OnRep_Broken) bool bBroken = false;

private:
	void LoadLook();
	void ShowModel(TSoftObjectPtr<UBCModelAsset> Asset);
	void ShowMesh(TSoftObjectPtr<UStaticMesh> Asset);

	UPROPERTY(VisibleAnywhere, Category = "Missions") TObjectPtr<USceneComponent> Base;
	UPROPERTY(VisibleAnywhere, Category = "Missions") TObjectPtr<USphereComponent> UseVolume;
	UPROPERTY(VisibleAnywhere, Category = "Missions") TObjectPtr<UStaticMeshComponent> Mesh;
	UPROPERTY(VisibleAnywhere, Category = "Missions") TObjectPtr<UPointLightComponent> Flame;
	float Health = 70.f;
};
