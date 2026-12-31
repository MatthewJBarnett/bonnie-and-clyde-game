#pragma once

#include "Async/Future.h"
#include "CollisionQueryParams.h"
#include "CoreMinimal.h"
#include "Interfaces/BCInteractionInterface.h"
#include "GameplayTagContainer.h"
#include "BCInteractionSubsystem.generated.h"

class ABCBag;
class ABCBodyCarry;
class ABCSeatAnchor;
class APlayerController;
class UBCInteractionArt;
class UBCInteractionStateComponent;
class UStaticMesh;
class UStaticMeshComponent;

BCINTERACTION_API DECLARE_LOG_CATEGORY_EXTERN(LogBCInteraction, Log, All);

/** What is read from buildings.json. */
struct FBCPlaceTables
{
	TArray<FBCPlace> Places;
	TMap<FName, int32> PlaceIds;
	/** Squares of 50 m. */
	TMap<FIntPoint, TArray<int32>> Grid;
};

/** The one implementation of the service: building data, doors, what can be done with a target, and carrying. Runs on every machine. */
UCLASS()
class BCINTERACTION_API UBCInteractionSubsystem : public UBCInteractionServiceBase
{
	GENERATED_BODY()

public:
	// ---- UWorldSubsystem
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void OnWorldBeginPlay(UWorld& InWorld) override;
	virtual void Deinitialize() override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	// ---- UBCInteractionServiceBase
	virtual const TArray<FBCPlace>& GetPlaces() const override { return Places; }
	virtual const FBCPlace* FindPlace(FName Id) const override;
	virtual const FBCPlace* FindPlaceAt(const FVector& Location, float Margin) const override;
	virtual void GetPlacesNear(const FVector& Location, float Radius, TArray<const FBCPlace*>& Out) const override;
	virtual const FBCMark* FindMark(uint32 Fixture) const override;
	virtual const FBCDoorInfo* FindDoor(uint32 Fixture) const override;
	virtual uint8 GetMarkBits(uint32 Fixture) const override;
	virtual void SetMarkBits(uint32 Fixture, uint8 Bits) override;
	virtual bool IsDoorOpen(uint32 Fixture) const override;
	virtual bool IsDoorLocked(uint32 Fixture) const override;
	virtual bool IsDoorBroken(uint32 Fixture) const override;
	virtual void SetDoorOpen(uint32 Fixture, bool bOpen, const AActor* By) override;
	virtual void SetDoorLocked(uint32 Fixture, bool bLocked) override;
	virtual void BreakDoor(uint32 Fixture, const AActor* By) override;
	virtual void RegisterProvider(UObject* Provider) override;
	virtual void UnregisterProvider(UObject* Provider) override;
	virtual AActor* SpawnPrompt(FName Id, const FText& Label, const FVector& Location, float HoldSeconds, float Range, AActor* AttachTo) override;
	virtual AActor* SpawnBag(const FBCBagContents& Contents, const FVector& Location, AActor* Holder) override;
	virtual AActor* SpawnPickup(FName Id, FName Item, int32 Count, const FVector& Location, const FText& Label) override;
	virtual AActor* SpawnThrownMoney(AActor* Thrower, int32 Cents, const FVector& Landing, const FText& Label) override;
	virtual void GetCarried(const AActor* Holder, TArray<AActor*>& Out) const override;
	virtual void GetBags(TArray<AActor*>& Out) const override;
	virtual float GetCapacity(const APawn* Pawn) const override;
	virtual void DropEverything(AActor* Holder) override;
	virtual bool CarryPerson(APawn* Carrier, APawn* Person) override;
	virtual void Notify(const APawn* Pawn, const FText& Text, bool bBad) override;

	// ---- for this module
	bool IsServer() const;
	/** Everything By can do with this target now. The same function runs for the prompt and for the server's check. */
	void BuildOptions(const FBCInteractTarget& Target, const APawn* By, TArray<FBCInteractOption>& Out) const;
	/** Where the prompt is, and the name on it. False when the target is gone. */
	/** Any machine: the knob of this door, seen from there. False when the door has not been built here. */
	bool FindHandle(uint32 Fixture, const FVector& From, FVector& Out) const;
	bool DescribeTarget(const FBCInteractTarget& Target, const APawn* By, FVector& OutLocation, FText& OutName) const;
	/** Is this person free to use things: standing, conscious, not in handcuffs. */
	bool CanUse(const APawn* By) const;
	/** Near enough and in sight. Slack in centimetres is for lag. */
	bool CanReach(const FBCInteractTarget& Target, const APawn* By, float Range, float Slack) const;
	virtual bool IsAcrossCounter(const FVector& Customer, const FVector& Clerk) const override;
	/** Server. All checks have been made. */
	bool Run(const FBCInteractTarget& Target, APawn* By, const FBCInteractOption& Option, FText& OutMessage);
	void HoldChanged(const FBCInteractTarget& Target, APawn* By, FName Action, bool bHolding);
	/** Client: the door moves before the server has answered. */
	void PredictDoor(uint32 Fixture, const APawn* By) const;
	void GetFixturesNear(const FVector& Location, float Radius, TArray<uint32>& Out) const;

	void SetState(UBCInteractionStateComponent* InState);
	void AddBag(ABCBag* Bag);
	/** Server: sacks nobody has fetched for hours, the cheapest first, when there are more than a saved game would keep. */
	void TidyBags();
	void RemoveBag(ABCBag* Bag);
	void AddBody(ABCBodyCarry* Body);
	void RemoveBody(ABCBodyCarry* Body);
	bool CanTakeBag(const APawn* By, float Weight) const;
	ABCBodyCarry* FindBodyOn(const AActor* Carrier) const;
	/** Server. Speed and hands after something was picked up or put down. */
	void RefreshLoad(AActor* Holder);
	/** People and cars near a place are not ground. */
	void IgnorePeople(FCollisionQueryParams& Params, const FVector& Near, float Radius) const;
	void ApplyArt(UStaticMeshComponent* Mesh, FName Thing, const FVector& DefaultSize) const;
	bool IsStandIn(const UStaticMesh* Mesh) const { return Mesh && Mesh == Cube; }

	/** The person a controller plays, also while they sit in a car. */
	static APawn* GetPerson(const APlayerController* Controller);

private:
	void LoadPlaces();
	void AddPersonOptions(APawn* Person, const APawn* By, TArray<FBCInteractOption>& Out) const;
	void AddVehicleOptions(AActor* Vehicle, const APawn* By, TArray<FBCInteractOption>& Out) const;
	void AddDoorOptions(const FBCDoorInfo& Door, const APawn* By, TArray<FBCInteractOption>& Out) const;
	void AddMarkOptions(const FBCMark& Mark, const APawn* By, TArray<FBCInteractOption>& Out) const;
	bool RunPerson(APawn* Person, APawn* By, const FBCInteractOption& Option, FText& OutMessage);
	bool RunVehicle(AActor* Vehicle, APawn* By, const FBCInteractOption& Option, FText& OutMessage);
	bool RunDoor(const FBCDoorInfo& Door, APawn* By, const FBCInteractOption& Option, FText& OutMessage);
	bool RunMark(const FBCMark& Mark, APawn* By, const FBCInteractOption& Option, FText& OutMessage);
	/** The door standing in the map, made by the world generator. Null while that part is not loaded here. */
	AActor* FindDoorActor(const FBCDoorInfo& Door) const;
	void OnDoorForced(const FBCDoorInfo& Door, AActor* By);
	void MakeNoise(const FVector& Location, AActor* By, float Radius) const;
	void ServerDoors();
	void ServerPlayers();
	void Raise(const FGameplayTag& Tag, AActor* Instigator, AActor* Target, const FVector& Where, FName Name, float Amount) const;
	const FBCPlace* PlaceOf(uint32 Fixture) const;
	ABCSeatAnchor* FindSeat(uint32 Fixture) const;

	/** Begun when the world is made, picked up when play begins. */
	TFuture<FBCPlaceTables> Reading;
	TArray<FBCPlace> Places;
	TMap<FName, int32> PlaceIds;
	/** Squares of 50 m. */
	TMap<FIntPoint, TArray<int32>> Grid;

	UPROPERTY(Transient) TObjectPtr<UBCInteractionStateComponent> State;
	UPROPERTY(Transient) TArray<TObjectPtr<ABCBag>> Bags;
	UPROPERTY(Transient) TArray<TObjectPtr<ABCBodyCarry>> Bodies;
	UPROPERTY(Transient) TArray<TObjectPtr<ABCSeatAnchor>> Seats;
	UPROPERTY(Transient) TObjectPtr<UBCInteractionArt> Art;
	UPROPERTY(Transient) TObjectPtr<UStaticMesh> Cube;
	TArray<TWeakObjectPtr<UObject>> Providers;

	/** Server. Orders for doors that are not loaded; -1 leaves it as it is. */
	struct FWaitingDoor
	{
		int8 Open = -1;
		int8 Locked = -1;
	};
	TMap<uint32, FWaitingDoor> Waiting;

	float PeopleIn = 0.f;
};
