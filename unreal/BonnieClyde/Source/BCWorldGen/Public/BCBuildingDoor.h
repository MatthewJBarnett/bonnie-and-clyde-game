#pragma once

#include "CoreMinimal.h"
#include "Engine/HitResult.h"
#include "Engine/TimerHandle.h"
#include "GameFramework/Actor.h"
#include "Interfaces/BCBuildingInterface.h"
#include "Interfaces/BCCombatInterface.h"
#include "BCBuildingDoor.generated.h"

class UMaterialInstanceDynamic;
class UTextRenderComponent;
class UBoxComponent;
class UMaterialInterface;
class UPrimitiveComponent;
class UStaticMesh;
class UStaticMeshComponent;

UENUM(BlueprintType)
enum class EBCDoorPose : uint8
{
	Closed,
	/** Swung towards room B, or slid aside. */
	OpenB,
	/** Swung towards room A. */
	OpenA,
	/** Off its lock and one hinge. Cannot be closed. */
	Broken
};

/** All that is ever sent about a door. */
USTRUCT()
struct FBCDoorState
{
	GENERATED_BODY()

	UPROPERTY() EBCDoorPose Pose = EBCDoorPose::Closed;
	UPROPERTY() bool bLocked = false;

	bool operator==(const FBCDoorState& Other) const { return Pose == Other.Pose && bLocked == Other.bLocked; }
};

USTRUCT(BlueprintType)
struct BCWORLDGEN_API FBCDoorSetup
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door") FName Building;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door") int32 Index = 0;
	/** inner front back double garage barn dock cell steel vault hidden ... */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door") FName Kind;
	/** The door's own X axis points into room B. None = outdoors. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door") FName RoomA;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door") FName RoomB;
	/** Clear opening, centimetres. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door") float Width = 90.f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door") float Height = 210.f;
	/** 1 easy, 2 stout, 3 vault. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door") int32 LockLevel = 1;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door") bool bLocked = false;
	/** Leads outdoors: shut to customers outside business hours. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door") bool bOutside = false;
	/** Slides along the wall instead of swinging. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Door") bool bSlides = false;
};

USTRUCT()
struct FBCDoorLeaf
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, Category = "Door") TObjectPtr<UStaticMeshComponent> Mesh = nullptr;
	/** Closed, relative to the door. */
	UPROPERTY(VisibleAnywhere, Category = "Door") FTransform Closed;
	UPROPERTY(VisibleAnywhere, Category = "Door") FVector Hinge = FVector::ZeroVector;
	/** 1 when the hinge is on the left of the opening (low Y), -1 on the right. */
	UPROPERTY(VisibleAnywhere, Category = "Door") float Side = 1.f;
};

/**
 * One door of the building plan. It stands in the map, so nothing is sent until somebody touches it; then two bytes go out and it sleeps again.
 * The angle is worked out by each machine. The client that opens a door sees it move at once (PredictUse).
 */
UCLASS()
class BCWORLDGEN_API ABCBuildingDoor : public AActor, public IBCDoorInterface, public IBCDamageableInterface
{
	GENERATED_BODY()

public:
	ABCBuildingDoor();

	/** Editor scripts. The actor stands in the middle of the opening on the floor, X at right angles to the wall. */
	UFUNCTION(BlueprintCallable, Category = "Door") void SetupDoor(const FBCDoorSetup& NewSetup);
	/** Editor scripts. Hinge: where the leaf turns, relative to the door. Glass and hardware are extra leaves with the same hinge. Materials: slot order, empty entries keep the mesh's own. */
	UFUNCTION(BlueprintCallable, Category = "Door") void AddLeaf(UStaticMesh* Mesh, const FTransform& ClosedAt, FVector Hinge, float HingeSide, const TArray<UMaterialInterface*>& Materials);

	// IBCDoorInterface
	virtual bool IsDoorOpen() const override;
	virtual bool IsDoorLocked() const override;
	virtual int32 GetLockLevel() const override { return Setup.LockLevel; }
	virtual FName GetDoorBuilding() const override { return Setup.Building; }
	virtual int32 GetDoorIndex() const override { return Setup.Index; }
	virtual FName GetRoomBehind(const FVector& From) const override;
	virtual FVector GetHandlePosition(const FVector& From) const override;
	virtual void PredictUse(const AActor* By) override;
	virtual bool UseDoor(AActor* By) override;
	virtual void SetDoorLocked(bool bLocked) override;
	virtual void UnlockDoor(AActor* By, bool bOpen) override;
	virtual bool KickDoor(AActor* By, float Strength) override;
	virtual bool CanBeKicked() const override { return !IsStrong() && !Setup.bSlides; }

	// IBCDamageableInterface
	virtual float ReceiveCombatDamage(const FBCDamageInfo& Info) override;

	const FBCDoorState& GetDoorState() const { return State; }
	bool IsOutsideDoor() const { return Setup.bOutside; }
	/** Server: a save was loaded while the door was standing here. */
	void RestoreDoor(const FBCDoorState& Saved);

	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION() void OnRep_State();
	UFUNCTION() void OnSensorBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

private:
	/** Server: the only way the state changes. */
	void ChangeState(const FBCDoorState& NewState, AActor* By, FName What);
	/** Starts the movement towards a pose; at once when bInstant. */
	void MoveTo(EBCDoorPose Pose, bool bInstant);
	void PlaceLeaves();
	void SetPawnsBlocked(bool bBlocked);
	bool IsAnyoneInTheWay() const;
	EBCDoorPose OpenAwayFrom(const AActor* By) const;
	bool CanOpen(const AActor* By) const;
	bool IsStrong() const { return Setup.LockLevel >= 3; }
	void CloseAfterPeople();
	/** Nothing of the building or its furniture stands where the leaves would swing. */
	bool HasRoom(EBCDoorPose Pose) const;
	/** Server: opens it for somebody of the town, when they may. */
	bool LetThrough(const APawn* Person);
	void WatchWaiting();
	void LookForWaiting();
	void EndPrediction();
	/** The card at the door of a shop: OPEN or CLOSED, looked at every few seconds. Every machine makes its own, so nothing of it is in the map or on the line. */
	void MakeCard();
	void TurnCard();
	/** A local event for the sound module. */
	void Announce(FName What, AActor* By) const;

	UPROPERTY(EditAnywhere, Category = "Door") FBCDoorSetup Setup;
	UPROPERTY(VisibleAnywhere, Category = "Door") TArray<FBCDoorLeaf> Leaves;
	/** Computer-controlled people open doors by walking up to them. Only listens on the server. */
	UPROPERTY(VisibleAnywhere, Category = "Door") TObjectPtr<UBoxComponent> Sensor;

	UPROPERTY(ReplicatedUsing = OnRep_State) FBCDoorState State;

	/** What the leaves are showing or moving towards. */
	EBCDoorPose ShownPose = EBCDoorPose::Closed;
	/** Signed: 1 = fully towards B, -1 = fully towards A. */
	float Swing = 0.f;
	float Target = 0.f;
	float Health = 260.f;
	bool bPredicting = false;
	bool bPawnsBlocked = true;
	FTimerHandle PredictionTimer;
	FTimerHandle CloseTimer;
	FTimerHandle WaitTimer;
	FTimerHandle CardTimer;
	FTimerHandle BlockTimer;
	/** Server: seconds for which a player has stood here with a car before the door. */
	int32 BlockedFor = 0;
	void WatchCar();
	/** Server: until then a press of the key does not shut the door, because it has just opened by itself. */
	double KeepOpenUntil = 0.0;
	UPROPERTY(Transient) TObjectPtr<UTextRenderComponent> CardText;
	UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> CardPaint;
	/** -1: nothing written yet. */
	int32 CardSays = -1;
};
