#pragma once

#include "CoreMinimal.h"
#include "Engine/NetSerialization.h"
#include "GameFramework/Actor.h"
#include "Interfaces/BCInteractionInterface.h"
#include "BCCarryActors.generated.h"

class USceneComponent;
class USphereComponent;
class UStaticMeshComponent;

/** A short throw. Every machine draws the same arc from it, so nothing needs physics and nothing falls through ground that has not loaded. */
USTRUCT()
struct FBCDropArc
{
	GENERATED_BODY()

	UPROPERTY() FVector_NetQuantize From = FVector_NetQuantize(ForceInitToZero);
	UPROPERTY() FVector_NetQuantize To = FVector_NetQuantize(ForceInitToZero);
	/** Server time. */
	UPROPERTY() float Start = 0.f;
	UPROPERTY() uint8 Yaw = 0;
};

/**
 * A sack of money. It exists once, on the server; what is in it is paid out by destroying it.
 * Held by a person (first one on the back, the next in the arms) or by a car.
 */
UCLASS()
class BCINTERACTION_API ABCBag : public AActor, public IBCBagInterface, public IBCInteractableInterface
{
	GENERATED_BODY()

public:
	ABCBag();

	/** Server, before FinishSpawning. */
	void Setup(const FBCBagContents& InContents, AActor* InHolder);
	/** Server. */
	void SetHolder(AActor* NewHolder);
	int32 GetSlot() const { return Slot; }

	// ---- IBCBagInterface
	virtual const FBCBagContents& GetBagContents() const override { return Contents; }
	virtual AActor* GetBagHolder() const override { return Holder; }
	virtual void AddToBag(const FBCBagContents& More) override;
	virtual bool TakeBag(FBCBagContents& Out) override;
	virtual void DropBag(const FVector& Velocity) override;

	// ---- IBCInteractableInterface
	virtual void GetInteractOptions(const APawn* By, TArray<FBCInteractOption>& Out) const override;
	virtual FText GetInteractName() const override;
	virtual bool OnInteract(APawn* By, FName Action, int32 Payload, FText& OutMessage) override;
	virtual void OnInteractHold(APawn* By, FName Action, bool bHolding) override;

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	UFUNCTION() void OnRep_Holder();
	UFUNCTION() void OnRep_Contents();

	UPROPERTY(VisibleAnywhere, Category = "BC") TObjectPtr<USphereComponent> Touch;
	UPROPERTY(VisibleAnywhere, Category = "BC") TObjectPtr<UStaticMeshComponent> Body;

	UPROPERTY(ReplicatedUsing = OnRep_Contents) FBCBagContents Contents;
	UPROPERTY(ReplicatedUsing = OnRep_Holder) TObjectPtr<AActor> Holder = nullptr;
	/** 0 on the back, 1 and more in the arms. Order in a car. */
	UPROPERTY(ReplicatedUsing = OnRep_Holder) uint8 Slot = 0;
	/** Tells a sack on the ground from one whose bearer this machine does not know about. */
	UPROPERTY(ReplicatedUsing = OnRep_Holder) bool bHeld = false;
	UPROPERTY(ReplicatedUsing = OnRep_Holder) FBCDropArc Drop;

private:
	void ApplyHolder();
	void ServerCheck();
	/** On the ground: a player who walks over it takes it. */
	void LookForFeet();
	void Land(const FVector& Velocity, const AActor* Ignore);

	/** The money has been paid out. */
	bool bSpent = false;
	bool bLanded = false;
	bool bWasHeld = false;
	/** Whoever has put it down does not take it again before they have stepped away. */
	TWeakObjectPtr<AActor> Leaver;
	/** Whoever bends down for it has it when the hand is there, and not before. */
	TWeakObjectPtr<AActor> Reacher;
	float CheckIn = 0.f;
	FVector LastPlace = FVector::ZeroVector;
};

/** Something small on a table or on the ground. Taken once. */
UCLASS()
class BCINTERACTION_API ABCPickup : public AActor, public IBCInteractableInterface
{
	GENERATED_BODY()

public:
	ABCPickup();

	/** Server, before FinishSpawning. */
	void Setup(FName InId, FName InItem, int32 InCount, const FText& InLabel);
	/** Server, before FinishSpawning. It is in this person's right hand for a third of a second, and then flies here. */
	void ThrowFrom(AActor* InThrower);
	virtual void Tick(float DeltaSeconds) override;
	virtual void LifeSpanExpired() override;

	virtual void GetInteractOptions(const APawn* By, TArray<FBCInteractOption>& Out) const override;
	virtual FText GetInteractName() const override { return Label; }
	virtual bool OnInteract(APawn* By, FName Action, int32 Payload, FText& OutMessage) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;

protected:
	UFUNCTION() void OnRep_Item();

	UPROPERTY(VisibleAnywhere, Category = "BC") TObjectPtr<USphereComponent> Touch;
	UPROPERTY(VisibleAnywhere, Category = "BC") TObjectPtr<UStaticMeshComponent> Body;
	/** Walking over it takes it, like a gun's rounds. Not what a job has put there: that has a name, and a button. */
	UFUNCTION() void OnTouched(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);
	void LetTouch();

	UPROPERTY(Replicated) FName PickupId;
	UPROPERTY(ReplicatedUsing = OnRep_Item) FName Item;
	UPROPERTY(Replicated) int32 Count = 1;
	UPROPERTY(Replicated) FText Label;
	/** Time of the server at which the hand had it; negative: it was never thrown. */
	UPROPERTY(Replicated) float ThrownAt = -100.f;
	UPROPERTY(Replicated) TObjectPtr<AActor> Thrower;

private:
	bool IsInTheAir() const;
	/** The actor lies where the thing will land from the start; only what one sees flies. */
	FVector BodyRest = FVector::ZeroVector;
	FVector HandPlace = FVector::ZeroVector;
	bool bTaken = false;
	FTimerHandle TouchTimer;
};

/** A prompt in the air, for missions. */
UCLASS()
class BCINTERACTION_API ABCPromptPoint : public AActor, public IBCInteractableInterface
{
	GENERATED_BODY()

public:
	ABCPromptPoint();

	/** Server, before FinishSpawning. */
	void Setup(FName InId, const FText& InLabel, float InHold, float InRange);

	virtual void GetInteractOptions(const APawn* By, TArray<FBCInteractOption>& Out) const override;
	virtual bool GetInteractLocation(FVector& Out) const override { Out = GetActorLocation(); return true; }
	virtual bool OnInteract(APawn* By, FName Action, int32 Payload, FText& OutMessage) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	UPROPERTY(VisibleAnywhere, Category = "BC") TObjectPtr<USphereComponent> Touch;
	UPROPERTY(Replicated) FName PromptId;
	UPROPERTY(Replicated) FText Label;
	UPROPERTY(Replicated) float Hold = 0.f;
	UPROPERTY(Replicated) float Range = 220.f;
};

/** Holds a helpless person over somebody's shoulder, on every machine. Goes away when they are put down. */
UCLASS()
class BCINTERACTION_API ABCBodyCarry : public AActor
{
	GENERATED_BODY()

public:
	ABCBodyCarry();

	/** Server, before FinishSpawning. */
	void Setup(APawn* InCarrier, APawn* InPerson);
	APawn* GetCarrier() const { return Carrier; }
	APawn* GetPerson() const { return Person; }

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void Tick(float DeltaSeconds) override;

protected:
	UFUNCTION() void OnRep_People();

	UPROPERTY(ReplicatedUsing = OnRep_People) TObjectPtr<APawn> Carrier = nullptr;
	UPROPERTY(ReplicatedUsing = OnRep_People) TObjectPtr<APawn> Person = nullptr;

private:
	void Lift();
	void PutDown();

	bool bLifted = false;
	float CheckIn = 0.f;
	FVector LastPlace = FVector::ZeroVector;
};

/** Something to be attached to while sitting on a chair or a bench. One per occupied seat. */
UCLASS()
class BCINTERACTION_API ABCSeatAnchor : public AActor
{
	GENERATED_BODY()

public:
	ABCSeatAnchor();

	uint32 Fixture = 0;
	TWeakObjectPtr<APawn> Sitter;

	virtual void Tick(float DeltaSeconds) override;

protected:
	UPROPERTY(VisibleAnywhere, Category = "BC") TObjectPtr<USceneComponent> Root;

private:
	float Age = 0.f;
};
