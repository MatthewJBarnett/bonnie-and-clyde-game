#pragma once

#include "BCLawTypes.h"
#include "GameFramework/Actor.h"
#include "Interfaces/BCInteractionInterface.h"
#include "BCLawProps.generated.h"

class UBoxComponent;
class UPointLightComponent;
class APawn;
class UStaticMeshComponent;

/** The terminal box on a wall, or the last pole on the wire out of town. Cutting it silences the telephones behind it for a day. */
UCLASS()
class BCLAW_API ABCLawPhoneBox : public AActor, public IBCInteractableInterface
{
	GENERATED_BODY()

public:
	ABCLawPhoneBox();

	/** Server, before FinishSpawning. */
	void Setup(FName InKey, FName InTown, bool bInPole);
	/** Server. */
	void SetCut(bool bNewCut);

	/** Location id, or trunk_<town>. */
	UPROPERTY(ReplicatedUsing = OnRep_Setup, BlueprintReadOnly, Category = "Law") FName Key;
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Law") FName Town;
	UPROPERTY(ReplicatedUsing = OnRep_Setup, BlueprintReadOnly, Category = "Law") bool bPole = false;
	UPROPERTY(ReplicatedUsing = OnRep_Cut, BlueprintReadOnly, Category = "Law") bool bCut = false;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;

	virtual void GetInteractOptions(const APawn* By, TArray<FBCInteractOption>& Out) const override;
	virtual FText GetInteractName() const override;
	virtual bool GetInteractLocation(FVector& Out) const override;
	virtual bool OnInteract(APawn* By, FName Action, int32 Payload, FText& OutMessage) override;

protected:
	UFUNCTION() void OnRep_Setup();
	UFUNCTION() void OnRep_Cut();

	UPROPERTY(VisibleAnywhere, Category = "Law") TObjectPtr<USceneComponent> Root;
	/** What prompts find: large enough to hit without aiming. */
	UPROPERTY(VisibleAnywhere, Category = "Law") TObjectPtr<UBoxComponent> Reach;
	/** The loose end, shown once cut. */
	UPROPERTY(VisibleAnywhere, Category = "Law") TObjectPtr<UStaticMeshComponent> LooseWire;

private:
	void ApplyLook();
	bool bLookApplied = false;
	bool bWasCut = false;
};

/** Barriers, lanterns and perhaps a nail board across a road. One shoulder is always left open. */
UCLASS()
class BCLAW_API ABCLawRoadblock : public AActor
{
	GENERATED_BODY()

public:
	ABCLawRoadblock();

	/** Server, before FinishSpawning. OpenSide is -1 or 1. */
	void Setup(float InWidth, int32 InOpenSide, bool bInNails);
	int32 GetOpenSide() const { return OpenSide; }
	float GetWidth() const { return Width; }

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	/** Centimetres. */
	UPROPERTY(ReplicatedUsing = OnRep_Layout, BlueprintReadOnly, Category = "Law") float Width = 800.f;
	UPROPERTY(ReplicatedUsing = OnRep_Layout, BlueprintReadOnly, Category = "Law") int32 OpenSide = 1;
	UPROPERTY(ReplicatedUsing = OnRep_Layout, BlueprintReadOnly, Category = "Law") bool bNails = false;
	/** Bit per barrier that a car has gone through. */
	UPROPERTY(ReplicatedUsing = OnRep_Layout, BlueprintReadOnly, Category = "Law") uint8 Broken = 0;

	UFUNCTION() void OnRep_Layout();

	UPROPERTY(VisibleAnywhere, Category = "Law") TObjectPtr<USceneComponent> Root;
	UPROPERTY(VisibleAnywhere, Category = "Law") TArray<TObjectPtr<USceneComponent>> Barriers;
	UPROPERTY(VisibleAnywhere, Category = "Law") TArray<TObjectPtr<UPointLightComponent>> Lanterns;
	UPROPERTY(VisibleAnywhere, Category = "Law") TObjectPtr<USceneComponent> NailBoard;

private:
	/** Relative to the roadblock: X towards the oncoming car, Y across the road. */
	FVector BarrierPlace(int32 Index) const;
	FVector NailPlace() const;

	/** Server: where each car was a moment ago, so that a fast one cannot jump over a barrier between two looks. */
	TMap<TWeakObjectPtr<APawn>, FVector> LastPlaces;
};

/** The barred window at the foot of a jail's front wall, the rope from it to a car, and the hole that is left. There from the first time somebody sits behind it. */
UCLASS()
class BCLAW_API ABCLawBars : public AActor
{
	GENERATED_BODY()

public:
	ABCLawBars();

	/** Server. Null: no rope. */
	void SetRope(AActor* Car);
	/** Server. True: the bars are out. Push is the way the car pulled. */
	void SetOpen(bool bNewOpen, const FVector& Push = FVector::ZeroVector);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	UPROPERTY(ReplicatedUsing = OnRep_Rope, BlueprintReadOnly, Category = "Law") TObjectPtr<AActor> RopeCar = nullptr;
	UPROPERTY(ReplicatedUsing = OnRep_Open, BlueprintReadOnly, Category = "Law") bool bOpen = false;

	UFUNCTION() void OnRep_Rope();
	UFUNCTION() void OnRep_Open();

	UPROPERTY(VisibleAnywhere, Category = "Law") TObjectPtr<USceneComponent> Root;
	/** What is there while the bars hold, and what is there afterwards. */
	UPROPERTY(VisibleAnywhere, Category = "Law") TObjectPtr<USceneComponent> Whole;
	UPROPERTY(VisibleAnywhere, Category = "Law") TObjectPtr<USceneComponent> Broken;
	UPROPERTY(Transient) TArray<TObjectPtr<UStaticMeshComponent>> RopeParts;

private:
	UStaticMeshComponent* AddPart(USceneComponent* Parent, bool bRound, const FVector& Place, const FRotator& Turn, const FVector& Metres, const FLinearColor& Colour);
	/** Server: the broken wall of the combat module. */
	TWeakObjectPtr<AActor> Rim;
};
